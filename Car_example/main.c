/******************************************************************************
 * 循迹+电机驱动整合 —— MSPM0G3507 版
 *
 * 功能:
 *   八路灰度传感器循迹 + 双路电机 PD 控制 + 直角转弯 + 电池电压监测
 *   上电即运行
 *
 * 直角转弯策略:
 *   检测条件: 最外侧传感器+至少另一个传感器见黑 → 锁存 → 8个全白 → 触发转弯
 *   流程:    直行车身距离 → 内轮锁死/外轮转90° → 外沿抓到线恢复PD
 *
 * 引脚:
 *   左轮电机: PA13(IN1), PA12(IN2), PB2(PWMA)  [TB6612 + TIMG6]
 *   右轮电机: PB17(IN1), PA17(IN2), PB3(PWMB)  [TB6612 + TIMG6]
 *   灰度传感器: AD0=PB8, AD1=PA8, AD2=PA24, OUT=PB9
 ******************************************************************************/

#include "ti_msp_dl_config.h"                /* TI MSPM0 底层驱动配置 */
#include "delay.h"        /* 延时函数 */
#include "tb6612.h"       /* TB6612 电机驱动 */
#include "grayscale.h"    /* 灰度传感器 */
#include "enconder.h" /* 编码器（GPIO中断+软件正交解码）*/


/* =====================================================================
 *  循迹 PID 参数（弧线行驶用）
 *  ===================================================================== */
#define KP          5
#define KD          3
#define BASE_SPEED  1200    /* 基础速度 (0~7200) */

/* =====================================================================
 *  车体物理参数（编码器测距用）
 *  ===================================================================== */
#define WHEEL_CIRCUMFERENCE_MM  204U     /* 65mm × π */
#define ENCODER_PPR             1560U    /* 13线×30减速×4倍频 */
#define TRACK_WIDTH_MM          72U      /* 左右轮中心距 */
#define STRAIGHT_DIST_MM        169U     /* 传感器到驱动轮轴距 D */

/* 直行161mm需要的编码器脉冲: 169×1560÷204 = xxxx */
#define STRAIGHT_TICKS          350U
/* 外轮画90°弧长: π×72÷2×1560÷204 = 864 */
#define PIVOT_ARC_TICKS         864U

/* =====================================================================
 *  直角转弯参数
 *  ===================================================================== */
#define PIVOT_SPEED      2000    /* 转弯时外轮速度 (0~7200) */
#define LATCH_TIMEOUT    850     /* 锁存超时(ms)，防止弧线误触发 */
#define RECOVER_MAX_TICKS 2000U  /* RECOVER最大编码器脉冲，超时切回PD */

/* =====================================================================
 *  传感器编号: 0=最左, 7=最右
 *  ===================================================================== */
#define SENSOR_LEFT_INNER_0   0
#define SENSOR_LEFT_INNER_1   1
#define SENSOR_LEFT_INNER_3   3
#define SENSOR_RIGHT_INNER_4  4
#define SENSOR_RIGHT_INNER_6  6
#define SENSOR_RIGHT_INNER_7  7


/* =====================================================================
 *  全局变量
 *  ===================================================================== */
static uint16_t g_sensor_data[GRAYSCALE_CHANNELS]; /* 8路灰度传感器数据 */
static int      g_last_error    = 0;               /* 上一次位置偏差（PD微分用）*/
static int      g_right_angle   = 0;               /* 直角方向: 0=无, 1=左转, 2=右转 */
static int      g_turn_phase    = 0;               /* 转弯阶段: 0=未触发, 1=直行, 2=旋转 */

/* =====================================================================
 *  计算循迹位置偏差（加权平均法）
 *  返回: 负=偏左, 正=偏右
 *  ===================================================================== */
static int Calc_Position_error(uint16_t *sensor_values)
{
    int position   = 0;
    int weight_sum = 0;
    int i;

    const int weights[GRAYSCALE_CHANNELS] = {
        -500, -270, -150, -50, 50, 150, 270, 500
    };

    for (i = 0; i < GRAYSCALE_CHANNELS; i++)
    {
        position   += (int)sensor_values[i] * weights[i];
        weight_sum += (int)sensor_values[i];
    }

    if (weight_sum == 0)
        return g_last_error;

    return position / weight_sum;
}

/* =====================================================================
 *  循迹 PD 控制（弧线直线行驶）
 *  ===================================================================== */
static void Tracking_Control(int error)
{
    int derivative  = error - g_last_error;
    int correction  = KP * error + KD * derivative;
    int motor_left, motor_right;

    g_last_error = error;

    motor_left  = (BASE_SPEED + correction);
    motor_right = (BASE_SPEED - correction) + 20;

    if (motor_left  >  7200) motor_left  =  7200;
    if (motor_left  < -7200) motor_left  = -7200;
    if (motor_right >  7200) motor_right =  7200;
    if (motor_right < -7200) motor_right = -7200;

    Motor_Left(motor_left);
    Motor_Right(motor_right);
}


/* =====================================================================
 *  stop_test - 直角弯检测（内侧 3/4 传感器见黑即触发）
 *
 *  判断逻辑:
 *    左侧4个传感器 (sensor[0~3]) 有 ≥3 个见黑 → 直角 → 返回 1
 *    右侧4个传感器 (sensor[4~7]) 有 ≥3 个见黑 → 直角 → 返回 1
 *    否则 → 返回 0
 *
 *  参数: right_angle - 保留参数（当前未使用，直角结果通过返回值+全局变量传递）
 *  返回: 1 = 检测到直角, 0 = 未检测到
 *  全局: g_right_angle = 1 时表示检测到直角
 *
 *  注意: 参数 right_angle 是值传递，函数内修改不影响外部。
 *        直角检测结果请使用返回值或在调用后读取 g_right_angle。
 *  =====================================================================  */
static int Right_angle_judgment(int right_angle)                
{
    uint8_t i;
    uint8_t left_black  = 0;  /* 左侧传感器见黑计数 (sensor[0~3]) */
    uint8_t right_black = 0;  /* 右侧传感器见黑计数 (sensor[4~7]) */

    /* 统计左侧 4 个传感器 (0=最左, 3=左内) */
    for (i = 0; i < 4; i++)
    {
        if (g_sensor_data[i] != 0)
            left_black++;
    }

    /* 统计右侧 4 个传感器 (4=右内, 7=最右) */
    for (i = 4; i < 8; i++)
    {
        if (g_sensor_data[i] != 0)
            right_black++;
    }

    /* 左侧 ≥3 见黑 → 左转, 右侧 ≥3 见黑 → 右转 */
    if (left_black >= 3)
    {
        g_right_angle = 1;
        return 1;
    }
    if (right_black >= 3)
    {
        g_right_angle = 2;
        return 2;
    }

    g_right_angle = 0;
    return 0;
}


/* =====================================================================
 *  Distance_measure - 编码器测距（走完车身距离后返回 1）
 *
 *  首次调用时记录当前编码器计数值作为起点，
 *  之后每次调用比较累计脉冲是否 ≥ STRAIGHT_TICKS。
 *
 *  返回: 0 = 距离未到, 1 = 已走完车身距离（同时内部复位，可复用）
 *
 *  用法: 检测到直角后，每 5ms 循环调用一次，直行直到返回 1:
 *          if (Distance_measure())
 *  ===================================================================== */
static int Encoder_distance_measure(void)
{
    static int32_t  start_count = 0;   /* 起始编码器计数值 */
    static uint8_t  is_first    = 1;   /* 首次调用标志 */
    int32_t         delta;

    /* 首次调用：记录起点 */
    if (is_first)
    {
        start_count = gEncoderCount_L1;
        is_first    = 0;
        return 0;
    }

    /* 计算走过的脉冲数（取绝对值，兼容正反转）*/
    delta = gEncoderCount_L1 - start_count;
    if (delta < 0) delta = -delta;

    /* 达到目标距离 → 复位并返回 1 */
    if ((uint32_t)delta >= STRAIGHT_TICKS)
    {
        is_first = 1;   /* 复位，下次调用重新记录起点 */
        return 1;
    }

    return 0;
}


/* =====================================================================
 *  Turn_complete_check - 旋转到位检测（中心传感器抓线即停止）
 *  原地旋转过程中，当中心两个传感器 [3] 和 [4] 同时检测到黑线，
 *  说明车体已转过直角弯、传感器重新对准轨道，转弯完成。
 *  返回: 1 = 中心传感器抓到线, 0 = 未抓到
 *  ===================================================================== */
static int Turn_complete_check(void)
{
    if (g_sensor_data[SENSOR_LEFT_INNER_1]  != 0 ||
        g_sensor_data[SENSOR_RIGHT_INNER_6] != 0)
        return 1;

    return 0;
}

/* =====================================================================
 *  Fixed_point_turn - 原地旋转（两轮反转）
 *  g_right_angle=1(左转): 左轮反转, 右轮正转 → 车体逆时针旋转
 *  g_right_angle=2(右转): 左轮正转, 右轮反转 → 车体顺时针旋转
 *  ===================================================================== */
static void Fixed_point_turn(void)
{
    if (g_right_angle == 1)
    {
        Motor_Left(-PIVOT_SPEED);
        Motor_Right(PIVOT_SPEED);
    }
    else  /* g_right_angle == 2 */
    {
        Motor_Left(PIVOT_SPEED);
        Motor_Right(-PIVOT_SPEED);
    }
}


/* =====================================================================
 *  main
 *  ===================================================================== */
int main(void)
{
    int  position_error;

    SYSCFG_DL_init();
    delay_ms(10);
    init_motor();
    Grayscale_Init();

    while(1)
    {
        while (!g_ctrl_tick);
        g_ctrl_tick = 0;

        Grayscale_Read_All(g_sensor_data);

        /* ---- 检测到直角 → 分阶段执行 ---- */
        if (g_right_angle)
        {
            if (g_turn_phase == 0)
                g_turn_phase = 1;   /* 首次进入，初始化阶段 */

            if (g_turn_phase == 1)
            {
                /* 阶段①: 直行车身距离 */
                Motor_Left(BASE_SPEED);
                Motor_Right(BASE_SPEED);

                if (Encoder_distance_measure())
                    g_turn_phase = 2;   /* 进入旋转阶段 */
            }
            else  /* g_turn_phase == 2 */
            {
                /* 阶段②: 原地旋转 */
                Fixed_point_turn();

                if (Turn_complete_check())
                {
                    /* 旋转到位，恢复循迹 */
                    g_right_angle = 0;
                    g_turn_phase  = 0;
                    g_last_error  = 0;
                }
            }
        }
        else
        {
            /* 检测直角 */
            Right_angle_judgment(0);

            /* 正常循迹 */
            position_error = Calc_Position_error(g_sensor_data);
            Tracking_Control(position_error);
        }
    }
}