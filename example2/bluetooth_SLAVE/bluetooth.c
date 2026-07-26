/**
 * ============================================================
 *  bluetooth.c  —  HC-05 蓝牙从机模块实现
 * ============================================================
 *
 *  UART2 (PB15=TX, PB16=RX) @9600, DMA CH0 RX
 *
 *  APP → HC-05(从) → UART2 DMA → bt_control() 解析
 *    ↓
 *  Flag_Direction / Flag_Left / Flag_Right / Turn_Flag / RC_Velocity
 *    ↓
 *  Bluetooth_UpdateMotion() → Move_X (m/s), Move_Z (rad/s)
 *    ↓
 *  上层 PID 控制器 → 电机 PWM
 *
 *  依赖: board.h (类型/SysTick), ti_msp_dl_config.h (UART2/DMA)
 */

#include "board.h"
#include "bluetooth.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

/* ============================================================
 *  内部常量
 * ============================================================ */

#define BT_PACKET_SIZE    (200)
#define BT_FRAME_GAP_MS   (3U)
#define PI                (3.1415926f)

/* ============================================================
 *  全局变量定义 — 匹配 board.h 和 control.h 的 extern 声明
 * ============================================================ */

static volatile uint8_t gBTPacket[BT_PACKET_SIZE];
static volatile uint8_t gBTCount = 0;

int   Flag_Direction  = 0;
int   Flag_Left       = 0;
int   Flag_Right      = 0;
int   Turn_Flag       = 0;

float RC_Velocity     = 200;
u8    PID_Send        = 0;
float Move_X          = 0;
float Move_Y          = 0;
float Move_Z          = 0;

/* ---- 测试用: 原始接收字节缓冲区 ---- */
#define TEST_BUF_SIZE   32
static uint8_t gTestBuf[TEST_BUF_SIZE];
static uint8_t gTestLen  = 0;
static uint8_t gTestNew  = 0;   /* 新数据标志 */
static uint8_t gLastBtn  = '0'; /* 最新按钮字节 '0'~'3' */

/* ============================================================
 *  DMA 通道配置 (内部)
 * ============================================================ */
static void BT_DAMConfig(void)
{
    DL_DMA_disableChannel(DMA, BT_DMA_CHAN_ID);
    DL_DMA_setSrcAddr(DMA, BT_DMA_CHAN_ID,
        (uint32_t)(&BT_UART->RXDATA));
    DL_DMA_setDestAddr(DMA, BT_DMA_CHAN_ID,
        (uint32_t)&gBTPacket[0]);
    DL_DMA_setTransferSize(DMA, BT_DMA_CHAN_ID, BT_PACKET_SIZE);
    DL_DMA_enableChannel(DMA, BT_DMA_CHAN_ID);
}

/* ============================================================
 *  bt_control - 蓝牙协议解析器 (内部)
 *
 *  协议指令:
 *    0x41~0x48 (A~H)  → 8 方向
 *    1~8              → 8 方向 (数字)
 *    0x4B (K)         → 转向模式
 *    0x49/0x4A (I/J)  → 方向(摇杆)模式
 *    0x43 (C)         → 右自转
 *    0x47 (G)         → 左自转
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
                case 0x33:  break;
                case 0x34:  break;
                case 0x35:  break;
                case 0x36:  break;
                case 0x37:  break;
                case 0x38:  break;
            }
        }
        Flag_PID = 0;
        i = 0;  j = 0;  Data = 0;
        memset(Receive, 0, sizeof(Receive));
    }
}

/* ============================================================
 *  BTBufferHandler - DMA 缓冲轮询 + 超时判帧 (内部)
 *
 *  在主循环 while(1) 中持续调用。
 *  数据停止增长超过 BT_FRAME_GAP_MS 后批量解析。
 * ============================================================ */
static void BTBufferHandler(void)
{
    static uint32_t tick       = 0;
    static uint8_t  handling    = 0;
    static uint8_t  handlePos   = 0;
    static uint8_t  lastSize    = 0;

    uint8_t recvsize = BT_PACKET_SIZE
                     - DL_DMA_getTransferSize(DMA, BT_DMA_CHAN_ID);

    if (recvsize != lastSize) {
        handling = 1;
        tick     = Systick_getTick();
    } else {
        if (((tick - Systick_getTick()) & SysTickMAX_COUNT) >=
                SysTick_MS(BT_FRAME_GAP_MS)
            && handling == 1) {
            handling = 0;

            for (uint8_t i = handlePos; i < recvsize; i++) {
                uint8_t b = gBTPacket[i];
                bt_control(b);

                /* 捕获到测试缓冲区 */
                if (gTestLen < TEST_BUF_SIZE) {
                    gTestBuf[gTestLen++] = b;
                    gTestNew = 1;
                }

                /* 按钮测试字节 '0'~'3' */
                if (b >= '0' && b <= '3') {
                    gLastBtn = b;
                }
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
 *  Get_RC - 标志位 → 运动学指令 (内部)
 *
 *  Flag_Direction / Flag_Left / Flag_Right / Turn_Flag / RC_Velocity
 *      ↓
 *  Move_X (m/s), Move_Z (rad/s)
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
 *  UART2 中断服务函数
 *
 *  RX 中断用于 DMA 未覆盖的单字节, DMA_DONE_RX 用于重配 DMA
 * ============================================================ */
void BT_UART_INST_IRQHandler(void)
{
    switch (DL_UART_Main_getPendingInterrupt(BT_UART)) {
        case DL_UART_IIDX_RX:
            gBTPacket[gBTCount++] = DL_UART_Main_receiveData(BT_UART);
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

void Bluetooth_Init(void)
{
    BT_DAMConfig();
    NVIC_ClearPendingIRQ(BT_UART_INST_INT_IRQN);
    NVIC_EnableIRQ(BT_UART_INST_INT_IRQN);
}

void Bluetooth_Process(void)
{
    BTBufferHandler();
}

void Bluetooth_UpdateMotion(void)
{
    Get_RC();
}

/* ---- 控制指令 Getter ---- */

int Bluetooth_GetDirection(void)    { return Flag_Direction; }
int Bluetooth_IsTurningLeft(void)   { return Flag_Left; }
int Bluetooth_IsTurningRight(void)  { return Flag_Right; }
int Bluetooth_IsTurnMode(void)      { return Turn_Flag; }
float Bluetooth_GetTargetSpeed(void){ return RC_Velocity; }

/* ---- 运动学输出 ---- */

float Bluetooth_GetMoveX(void)      { return Move_X; }
float Bluetooth_GetMoveZ(void)      { return Move_Z; }

/* ---- PID 参数 ---- */

float Bluetooth_GetKP(void)         { return Velocity_KP; }
float Bluetooth_GetKI(void)         { return Velocity_KI; }
int   Bluetooth_IsPIDSendRequested(void) { return PID_Send; }
void  Bluetooth_ClearPIDSendFlag(void)   { PID_Send = 0; }

/* ---- 数据回传 (printf → UART2 → HC-05 → APP) ---- */

void Bluetooth_SendMainData(int leftSpeed, int rightSpeed,
                            int battery, int angle)
{
    printf("{A%d:%d:%d:%d}$", leftSpeed, rightSpeed, battery, angle);
}

void Bluetooth_SendScopeData(int val1, int val2, int val3)
{
    printf("{B%d:%d:%d}$", val1, val2, val3);
}

void Bluetooth_SendPIDParams(int kp, int ki, int speed)
{
    printf("{C%d:%d:%d:%d:%d:%d:%d:%d:%d}$",
           kp, ki, speed, 0, 0, 0, 0, 0, 0);
}

/* ============================================================
 *  6. 测试用: 获取原始接收数据 (OLED 显示)
 * ============================================================ */

int Bluetooth_HasNewData(void)
{
    return gTestNew;
}

uint8_t Bluetooth_GetTestLen(void)
{
    return gTestLen;
}

void Bluetooth_CopyTestData(uint8_t *dst, uint8_t maxLen)
{
    uint8_t n = gTestLen < maxLen ? gTestLen : maxLen;
    for (uint8_t i = 0; i < n; i++) {
        dst[i] = gTestBuf[i];
    }
    gTestLen = 0;
    gTestNew = 0;
}

/* ============================================================
 *  7. 按钮测试: 获取最后收到的按钮字节
 * ============================================================ */
uint8_t Bluetooth_GetLastBtn(void)
{
    return gLastBtn;
}
