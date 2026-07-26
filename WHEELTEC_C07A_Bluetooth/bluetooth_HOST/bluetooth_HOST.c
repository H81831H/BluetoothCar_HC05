/**
 * ============================================================
 *  bluetooth_HOST.c  —  HC-05 蓝牙主机模块实现
 * ============================================================
 *
 *  功能: 通过 UART TX → HC-05(主模式) 发送指令字节到从机。
 *
 *  HC-05 主从配对好后就是透传, 主机往 UART 写什么, 从机就收到什么。
 *  本模块的指令码与从机 bluetooth_SLAVE 的 bt_control() 完全对接。
 *
 *  移植: 只需替换 Bluetooth_Host_SendByte() 里的 UART TX 调用。
 *        其余函数都是纯逻辑, 直接可用。
 */

#include "bluetooth_HOST.h"
#include <stdio.h>
#include <string.h>

/* ============================================================
 *  配置: 修改下面的宏以匹配你的硬件
 * ============================================================ */

/* HC-05 主机模块连接的 UART (默认 UART_0) */
#define HOST_UART          UART_0_INST

/* ============================================================
 *  底层发送 — [移植时只改这个函数]
 * ============================================================ */

void Bluetooth_Host_SendByte(uint8_t byte)
{
    /* TI MSPM0 阻塞发送 */
    DL_UART_Main_transmitDataBlocking(HOST_UART, byte);
}

/* ============================================================
 *  发送字符串 (内部辅助)
 * ============================================================ */

static void SendString(const char *str)
{
    while (*str) {
        Bluetooth_Host_SendByte((uint8_t)*str);
        str++;
    }
}

/* ============================================================
 *  发送 int 的 ASCII 表示 (内部辅助, 用于 PID 帧拼接)
 * ============================================================ */

static void SendInt(int val)
{
    char buf[16];
    int len = 0;
    int v = val;

    if (v < 0) {
        Bluetooth_Host_SendByte('-');
        v = -v;
    }
    if (v == 0) {
        Bluetooth_Host_SendByte('0');
        return;
    }
    while (v > 0) {
        buf[len++] = '0' + (v % 10);
        v /= 10;
    }
    while (len > 0) {
        Bluetooth_Host_SendByte((uint8_t)buf[--len]);
    }
}

/* ============================================================
 *  公开接口实现
 * ============================================================ */

void Bluetooth_Host_Init(void)
{
    /* UART 初始化由 SYSCFG_DL_init() 完成。
     * 这里可以补充配置 HC-05 波特率匹配等。
     * HC-05 默认 9600, 如 UART_0 已配置为 115200,
     * 需在 SysConfig 中改为 9600 或额外初始化一个匹配的 UART。
     */
}

/* ---- 方向 ---- */

void Bluetooth_Host_SendDirection(int dir)
{
    if (dir >= 1 && dir <= 8) {
        /* 发送字母编码 (0x41~0x48) — bt_control 识别 */
        Bluetooth_Host_SendByte(0x40 + dir);
    } else {
        /* dir=0 或其他 → 停止 */
        Bluetooth_Host_SendByte(HOST_CMD_STOP);
    }
}

/* ---- 自转 ---- */

void Bluetooth_Host_SendTurnLeft(void)
{
    Bluetooth_Host_SendByte(HOST_CMD_DIR_RIGHT);   /* 0x47 'G' → Flag_Left=1 */
}

void Bluetooth_Host_SendTurnRight(void)
{
    Bluetooth_Host_SendByte(HOST_CMD_DIR_LEFT);    /* 0x43 'C' → Flag_Right=1 */
}

/* ---- 停止 ---- */

void Bluetooth_Host_SendStop(void)
{
    Bluetooth_Host_SendByte(HOST_CMD_STOP);        /* 0x00 → Flag_Direction=0 */
}

/* ---- 加减速 ---- */

void Bluetooth_Host_SendSpeedUp(void)
{
    Bluetooth_Host_SendByte(HOST_CMD_SPEED_UP);    /* 0x58 'X' → +100mm/s */
}

void Bluetooth_Host_SendSpeedDown(void)
{
    Bluetooth_Host_SendByte(HOST_CMD_SPEED_DOWN);  /* 0x59 'Y' → -100mm/s */
}

/* ---- 模式切换 ---- */

void Bluetooth_Host_SendTurnMode(void)
{
    Bluetooth_Host_SendByte(HOST_CMD_TURN_MODE);   /* 0x4B 'K' */
}

void Bluetooth_Host_SendDirMode(void)
{
    Bluetooth_Host_SendByte(HOST_CMD_DIR_MODE_I);  /* 0x49 'I' */
}

/* ---- PID 参数设置 ---- */

/**
 * 发送 PID 参数到从机。
 *
 * 协议格式 (从机 bt_control 解析):
 *   {0 <kp>}   → Velocity_KP
 *   {1 <ki>}   → Velocity_KI
 *   {2 <speed>} → RC_Velocity
 *
 * 帧格式说明:
 *   '{' (0x7B) = PID 帧起始
 *   参数ID: 0x30=KP, 0x31=KI, 0x32=速度
 *   ' ' 分隔符
 *   ASCII 数字值
 *   '}' (0x7D) = PID 帧结束
 */
void Bluetooth_Host_SendPIDParams(int kp, int ki, int speed)
{
    /* KP */
    Bluetooth_Host_SendByte(HOST_CMD_PID_START);   /* '{' */
    Bluetooth_Host_SendByte('0');                   /* 参数ID: KP */
    Bluetooth_Host_SendByte(' ');                   /* 分隔符 */
    SendInt(kp);
    Bluetooth_Host_SendByte(HOST_CMD_PID_END);     /* '}' */

    /* KI */
    Bluetooth_Host_SendByte(HOST_CMD_PID_START);
    Bluetooth_Host_SendByte('1');                   /* 参数ID: KI */
    Bluetooth_Host_SendByte(' ');
    SendInt(ki);
    Bluetooth_Host_SendByte(HOST_CMD_PID_END);

    /* Speed */
    Bluetooth_Host_SendByte(HOST_CMD_PID_START);
    Bluetooth_Host_SendByte('2');                   /* 参数ID: 速度 */
    Bluetooth_Host_SendByte(' ');
    SendInt(speed);
    Bluetooth_Host_SendByte(HOST_CMD_PID_END);
}
