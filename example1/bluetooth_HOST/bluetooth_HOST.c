/**
 * ============================================================
 *  bluetooth_HOST.c  —  HC-05 蓝牙主机模块实现
 * ============================================================
 *
 *  UART2 (PB15=TX, PB16=RX) @9600 → HC-05(主模式)
 *
 *  HC-05 主从配对后就是透传, 主机往 UART 写什么, 从机就收到什么。
 *  本模块的指令码与从机 bluetooth_SLAVE 的 bt_control() 完全对接。
 */

#include "bluetooth_HOST.h"
#include <stdio.h>
#include <string.h>

/* ============================================================
 *  底层发送
 * ============================================================ */

void Bluetooth_Host_SendByte(uint8_t byte)
{
    DL_UART_Main_transmitDataBlocking(BT_UART, byte);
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
    /* UART2 初始化由 SYSCFG_DL_UART_2_init() 完成。
     * HC-05 默认 9600, UART2 已配置为 9600。
     */
}

/* ---- 方向 ---- */

void Bluetooth_Host_SendDirection(int dir)
{
    if (dir >= 1 && dir <= 8) {
        Bluetooth_Host_SendByte(0x40 + dir);
    } else {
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
    Bluetooth_Host_SendByte(HOST_CMD_STOP);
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

void Bluetooth_Host_SendPIDParams(int kp, int ki, int speed)
{
    /* KP */
    Bluetooth_Host_SendByte(HOST_CMD_PID_START);
    Bluetooth_Host_SendByte('0');
    Bluetooth_Host_SendByte(' ');
    SendInt(kp);
    Bluetooth_Host_SendByte(HOST_CMD_PID_END);

    /* KI */
    Bluetooth_Host_SendByte(HOST_CMD_PID_START);
    Bluetooth_Host_SendByte('1');
    Bluetooth_Host_SendByte(' ');
    SendInt(ki);
    Bluetooth_Host_SendByte(HOST_CMD_PID_END);

    /* Speed */
    Bluetooth_Host_SendByte(HOST_CMD_PID_START);
    Bluetooth_Host_SendByte('2');
    Bluetooth_Host_SendByte(' ');
    SendInt(speed);
    Bluetooth_Host_SendByte(HOST_CMD_PID_END);
}
