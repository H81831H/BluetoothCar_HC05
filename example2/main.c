/**
 * ============================================================
 *  SLAVE main.c  —  蓝牙遥控 + 电机驱动测试
 * ============================================================
 *
 *  KEY1(主机PA28)按下 → 左自转(逆时针)
 *  KEY2(主机PA2) 按下 → 直行
 *  KEY3(主机PA31)按下 → 右自转(顺时针)
 *  松手              → 电机停止
 *
 *  消抖及边沿检测在主机(example1)端完成:
 *    下降沿(按下) → 发 '1'/'2'/'3' → 电机动作
 *    低电平(按住) → 不重发          → 电机保持
 *    上升沿(松手) → 发 '0'          → 电机停
 */

#include "ti_msp_dl_config.h"
#include "delay.h"
#include "OLED.h"
#include "tb6612.h"
#include "bluetooth_SLAVE/bluetooth.h"

#define FWD_SPEED    3200    /* 直行速度 */
#define TURN_SPEED   2000    /* 自转速度 */

/* ---- 固定标签 ---- */
static void DrawLabels(void)
{
    OLED_Clear();
    OLED_ShowString(0, 0, "CMD:");
    OLED_ShowString(0, 16, "MOTOR:");
    OLED_Refresh();
}

/* ---- 清除显示区域 ---- */
static void ClearCmd(void)   { OLED_ShowString(30, 0,  "    "); }
static void ClearMotor(void) { OLED_ShowString(42, 16, "     "); }

/* ============================================================
 *  main
 * ============================================================ */

int main(void)
{
    uint8_t last = 0;

    SYSCFG_DL_init();
    delay_ms(10);

    init_motor();
    OLED_Init();
    Bluetooth_Init();

    DrawLabels();

    while (1)
    {
        Bluetooth_Process();

        uint8_t now = Bluetooth_GetLastBtn();

        if (now != last) {
            last = now;

            ClearCmd();
            ClearMotor();

            if (now == '1') {
                /* KEY1 按下 → 左自转(逆时针): 左轮后转, 右轮前转 */
                OLED_ShowString(30, 0,  "L-TRN");
                OLED_ShowString(42, 16, "RUN");
                Motor_Left(-TURN_SPEED);
                Motor_Right(TURN_SPEED);
            } else if (now == '2') {
                /* KEY2 按下 → 直行: 两轮正转 */
                OLED_ShowString(30, 0,  "FWD");
                OLED_ShowString(42, 16, "RUN");
                Motor_Left(FWD_SPEED);
                Motor_Right(FWD_SPEED);
            } else if (now == '3') {
                /* KEY3 按下 → 右自转(顺时针): 左轮前转, 右轮后转 */
                OLED_ShowString(30, 0,  "R-TRN");
                OLED_ShowString(42, 16, "RUN");
                Motor_Left(TURN_SPEED);
                Motor_Right(-TURN_SPEED);
            } else {
                /* '0' 松手 → 停止 */
                OLED_ShowString(30, 0, "STOP");
                Motor_Left(0);
                Motor_Right(0);
            }

            OLED_Refresh();
        }
    }
}
