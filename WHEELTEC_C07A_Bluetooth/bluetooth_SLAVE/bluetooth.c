/**
 * ============================================================
 *  bluetooth.c  —  HC-05 蓝牙模块实现
 * ============================================================
 *
 *  依赖: TI MSPM0 DriverLib (ti_msp_dl_config.h / board.h)
 *
 *  如果要使用本模块替代原有的分散式调用, 请在 Keil 工程中:
 *    移除 uart_callback.c (本模块已包含其全部功能)
 *    保留 control.c     (PID 控制器 / Get_Velocity_From_Encoder 等)
 *    保留 show.c        (oled_show 显示函数, 如果不用 OLED 可移除)
 */

#include "board.h"
#include "bluetooth.h"

/* ============================================================
 *  内部常量
 * ============================================================ */

#define BT_PACKET_SIZE    (200)
#define PI                (3.1415926f)

/* ============================================================
 *  全局变量定义
 *
 *  以下变量匹配 board.h 和 uart_callback.h 中的 extern 声明。
 *  本模块集中定义，替代原来分散在 empty.c 和 uart_callback.c 的定义。
 *
 *  使用本模块前需从 Keil 编译中排除 uart_callback.c
 *  (否则 Flag_Left 等会发生重复定义)。
 * ============================================================ */

/* -- DMA 缓冲区 (模块内部使用) -- */
static volatile uint8_t gBTPacket[BT_PACKET_SIZE];
static volatile uint8_t gBTCount = 0;

/* -- 控制标志位: uart_callback.h 中的 extern -- */
int   Flag_Direction  = 0;
int   Flag_Left       = 0;
int   Flag_Right      = 0;
int   Turn_Flag       = 0;

/* -- 速度/运动学: board.h 中的 extern -- */
float RC_Velocity     = 200;    /* 目标线速度 mm/s */
u8    PID_Send        = 0;
float Move_X          = 0;      /* 线速度 m/s */
float Move_Y          = 0;
float Move_Z          = 0;      /* 角速度 rad/s */

/* -- PID 参数: control.h 中的 extern, 但本模块也会写入 -- */
/*    (control.c 中有初始值 Velocity_KP=400, Velocity_KI=300,
 *     本模块不再重复定义, 通过 extern 引用 control.c 的实例) */

/* ============================================================
 *  DMA 通道配置 (内部函数)
 * ============================================================ */
static void BT_DAMConfig(void)
{
    DL_DMA_disableChannel(DMA, DMA_CH0_CHAN_ID);
    DL_DMA_setSrcAddr(DMA, DMA_CH0_CHAN_ID, (uint32_t)(&UART_1_INST->RXDATA));
    DL_DMA_setDestAddr(DMA, DMA_CH0_CHAN_ID, (uint32_t)&gBTPacket[0]);
    DL_DMA_setTransferSize(DMA, DMA_CH0_CHAN_ID, BT_PACKET_SIZE);
    DL_DMA_enableChannel(DMA, DMA_CH0_CHAN_ID);
}

/* ============================================================
 *  蓝牙协议解析器 (内部函数)
 *
 *  每收到一个字节调用一次, 内部维护状态机。
 *  解析结果写入内部静态变量。
 *
 *  协议指令:
 *    0x41~0x48 (A~H)  → 8 方向
 *    1~8              → 8 方向 (数字方式)
 *    0x4B (K)         → 进入转向模式
 *    0x49/0x4A (I/J)  → 进入方向(摇杆)模式
 *    0x43 (C)         → 右自转 (转向模式)
 *    0x47 (G)         → 左自转 (转向模式)
 *    0x58 (X)         → 加速 +100mm/s
 *    0x59 (Y)         → 减速 -100mm/s
 *    0x7B ({)         → PID 参数帧起始
 *    0x7D (})         → PID 参数帧结束
 * ============================================================ */
static void bt_control(uint8_t recv)
{
    static uint8_t Flag_PID = 0;
    static uint8_t i = 0, j = 0;
    static uint8_t Receive[50];
    static float   Data = 0;

    /* ---- 模式切换 ---- */
    if (recv == 0x4B)                    /* 'K' 转向模式 */
        Turn_Flag = 1;
    else if (recv == 0x49 || recv == 0x4A)  /* 'I'/'J' 方向模式 */
        Turn_Flag = 0;

    /* ---- 方向控制 (摇杆模式) ---- */
    if (Turn_Flag == 0) {
        if (recv >= 0x41 && recv <= 0x48)        /* A~H */
            Flag_Direction = recv - 0x40;
        else if (recv <= 8)                       /* 1~8 */
            Flag_Direction = recv;
        else
            Flag_Direction = 0;
    }

    /* ---- 转向控制 ---- */
    else if (Turn_Flag == 1) {
        if (recv == 0x43)                         /* 'C' 右转 */
            { Flag_Left = 0; Flag_Right = 1; }
        else if (recv == 0x47)                    /* 'G' 左转 */
            { Flag_Left = 1; Flag_Right = 0; }
        else
            { Flag_Left = 0; Flag_Right = 0; }

        if (recv == 0x41 || recv == 0x45)         /* 前/后 */
            Flag_Direction = recv - 0x40;
        else
            Flag_Direction = 0;
    }

    /* ---- 加减速 ---- */
    if (recv == 0x58)   RC_Velocity += 100;       /* 'X' */
    if (recv == 0x59)   RC_Velocity -= 100;       /* 'Y' */

    /* ---- PID 参数帧 ---- */
    if (recv == 0x7B)   { Flag_PID = 1; }         /* '{' 开始收集 */
    if (recv == 0x7D)   { Flag_PID = 2; }         /* '}' 停止收集 */

    if (Flag_PID == 1) {
        Receive[i] = recv;
        i++;
    }

    if (Flag_PID == 2) {
        if (Receive[3] == 0x50) {                  /* 'P' = 回读请求 */
            PID_Send = 1;
        }
        else if (Receive[1] != 0x23) {             /* 非 '#' 帧头 */
            for (j = i; j >= 4; j--) {
                Data += (Receive[j - 1] - 48) * pow(10, i - j);
            }
            switch (Receive[1]) {
                case 0x30:  Velocity_KP  = Data;  break;
                case 0x31:  Velocity_KI  = Data;  break;
                case 0x32:  RC_Velocity  = Data;  break;
                case 0x33:  break;   /* 预留 */
                case 0x34:  break;   /* 预留 */
                case 0x35:  break;   /* 预留 */
                case 0x36:  break;   /* 预留 */
                case 0x37:  break;   /* 预留 */
                case 0x38:  break;   /* 预留 */
            }
        }
        Flag_PID = 0;
        i = 0;  j = 0;  Data = 0;
        memset(Receive, 0, sizeof(Receive));
    }
}

/* ============================================================
 *  DMA 缓冲轮询 + 超时判帧 (内部函数)
 *
 *  在主循环 while(1) 中持续调用。
 *  检测 DMA 接收进度, 数据停止增长超过 1ms 后批量解析。
 * ============================================================ */
static void BTBufferHandler(void)
{
    static uint32_t tick       = 0;
    static uint8_t  handling    = 0;
    static uint8_t  handlePos   = 0;
    static uint8_t  lastSize    = 0;

    uint8_t recvsize = BT_PACKET_SIZE
                     - DL_DMA_getTransferSize(DMA, DMA_CH0_CHAN_ID);

    if (recvsize != lastSize) {
        handling = 1;
        tick     = Systick_getTick();
    } else {
        if (((tick - Systick_getTick()) & SysTickMAX_COUNT) >= SysTick_MS(1)
            && handling == 1) {
            handling = 0;

            for (uint8_t i = handlePos; i < recvsize; i++) {
                bt_control(gBTPacket[i]);
            }

            handlePos = recvsize;

            if (recvsize >= BT_PACKET_SIZE / 2) {
                recvsize  = 0;
                handlePos = 0;
                lastSize  = 0;
                BT_DAMConfig();
            }
        }
    }
    lastSize = recvsize;
}

/* ============================================================
 *  标志位 → 运动学指令 (内部函数)
 *
 *  Flag_Direction / Flag_Left / Flag_Right / Turn_Flag / RC_Velocity
 *      ↓
 *  Move_X (m/s), Move_Z (rad/s)
 *
 *  方向映射:
 *    1: 前       2: 前左     3: 左       4: 后左
 *    5: 后       6: 后右     7: 右       8: 前右
 * ============================================================ */
static void Get_RC(void)
{
    switch (Flag_Direction) {
        case 1:  Move_X = +RC_Velocity;  Move_Z =  0;       break;
        case 2:  Move_X = +RC_Velocity;  Move_Z = -PI / 2;  break;
        case 3:  Move_X =  0;            Move_Z = -PI / 2;  break;
        case 4:  Move_X = -RC_Velocity;  Move_Z = -PI / 2;  break;
        case 5:  Move_X = -RC_Velocity;  Move_Z =  0;       break;
        case 6:  Move_X = -RC_Velocity;  Move_Z = +PI / 2;  break;
        case 7:  Move_X =  0;            Move_Z = +PI / 2;  break;
        case 8:  Move_X = +RC_Velocity;  Move_Z = +PI / 2;  break;
        default: Move_X =  0;            Move_Z =  0;       break;
    }

    if (Flag_Left  == 1)  Move_Z =  PI / 2;
    if (Flag_Right == 1)  Move_Z = -PI / 2;

    Move_X = Move_X / 1000;    /* mm/s → m/s */
    Move_Y = Move_Y / 1000;
}

/* ============================================================
 *  UART1 中断服务函数
 *
 *  注意: 如果你的工程同时编译了 uart_callback.c 和本文件,
 *  会发生 ISR 重复定义。请从编译中排除 uart_callback.c。
 * ============================================================ */
void UART_1_INST_IRQHandler(void)
{
    switch (DL_UART_Main_getPendingInterrupt(UART_1_INST)) {
        case DL_UART_IIDX_RX:
            gBTPacket[gBTCount++] = DL_UART_Main_receiveData(UART_1_INST);
            break;
        case DL_UART_MAIN_IIDX_DMA_DONE_RX:
            BT_DAMConfig();
            break;
        default:
            break;
    }
}

/* ============================================================
 *  公开接口实现
 * ============================================================ */

/**
 * 初始化: 配置 UART1 DMA + 使能 UART1 中断
 * 必须在 SYSCFG_DL_init() 之后调用
 */
void Bluetooth_Init(void)
{
    BT_DAMConfig();
    NVIC_ClearPendingIRQ(UART_1_INST_INT_IRQN);
    NVIC_EnableIRQ(UART_1_INST_INT_IRQN);
}

/**
 * 主循环调用: DMA 缓冲轮询 → 超时判帧 → bt_control() 解析
 * 替换原有的 BTBufferHandler() 调用
 */
void Bluetooth_Process(void)
{
    BTBufferHandler();
}

/**
 * 定时中断调用: 标志位 → 运动学指令
 * 替换原有的 Get_RC() 调用
 */
void Bluetooth_UpdateMotion(void)
{
    Get_RC();
}

/* ---- 控制指令 Getter ---- */

int Bluetooth_GetDirection(void)
{
    return Flag_Direction;
}

int Bluetooth_IsTurningLeft(void)
{
    return Flag_Left;
}

int Bluetooth_IsTurningRight(void)
{
    return Flag_Right;
}

int Bluetooth_IsTurnMode(void)
{
    return Turn_Flag;
}

float Bluetooth_GetTargetSpeed(void)
{
    return RC_Velocity;
}

/* ---- 运动学输出 ---- */

float Bluetooth_GetMoveX(void)
{
    return Move_X;
}

float Bluetooth_GetMoveZ(void)
{
    return Move_Z;
}

/* ---- PID 参数 ---- */

float Bluetooth_GetKP(void)
{
    return Velocity_KP;
}

float Bluetooth_GetKI(void)
{
    return Velocity_KI;
}

int Bluetooth_IsPIDSendRequested(void)
{
    return PID_Send;
}

void Bluetooth_ClearPIDSendFlag(void)
{
    PID_Send = 0;
}

/* ---- 数据回传 ---- */

/**
 * 发送主页数据帧到 APP
 * 格式: {A<左速>:<右速>:<电池>:<角度>}$
 */
void Bluetooth_SendMainData(int leftSpeed, int rightSpeed,
                            int battery, int angle)
{
    printf("{A%d:%d:%d:%d}$", leftSpeed, rightSpeed, battery, angle);
}

/**
 * 发送波形数据帧到 APP
 * 格式: {B<val1>:<val2>:<val3>}$
 */
void Bluetooth_SendScopeData(int val1, int val2, int val3)
{
    printf("{B%d:%d:%d}$", val1, val2, val3);
}

/**
 * 发送 PID 参数回读帧到 APP
 * 格式: {C<KP>:<KI>:<Speed>:<预留>...}$
 */
void Bluetooth_SendPIDParams(int kp, int ki, int speed)
{
    printf("{C%d:%d:%d:%d:%d:%d:%d:%d:%d}$",
           kp, ki, speed, 0, 0, 0, 0, 0, 0);
}
