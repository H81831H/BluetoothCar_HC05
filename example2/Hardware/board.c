/**
 * ============================================================
 *  board.c  —  蓝牙小车板级支撑 (MSPM0G3507, 例程适配)
 * ============================================================
 *
 *  提供: Systick_getTick()、printf 重定向到 HC-05 (UART2)
 */

#include "board.h"

/* ============================================================
 *  Systick_getTick - 读取 SysTick 当前计数值
 *  用于蓝牙 DMA 缓冲超时判帧 (BTBufferHandler)
 * ============================================================ */
uint32_t Systick_getTick(void)
{
    return (SysTick->VAL);
}

/* ============================================================
 *  fputc - printf 重定向到 HC-05 UART2 (PB15=TX)
 *
 *  Bluetooth_SendMainData/SendScopeData/SendPIDParams
 *  内部调用的 printf 会输出到 UART2 → HC-05 → APP
 * ============================================================ */
int fputc(int ch, FILE *stream)
{
    while (DL_UART_isBusy(BT_UART) == true);
    DL_UART_Main_transmitDataBlocking(BT_UART, ch);
    return ch;
}

/* ============================================================
 *  PID 参数占位定义 (bluetooth.c bt_control 中写入,
 *  正式使用时由 control.c 定义, 此处为测试提供链接)
 * ============================================================ */
float Velocity_KP = 400;
float Velocity_KI = 300;
