/**
 * ============================================================
 *  board.h  —  蓝牙小车板级支撑 (MSPM0G3507, 例程适配)
 * ============================================================
 *
 *  提供: 类型别名、SysTick 宏、ABS 宏、全局变量声明
 */

#ifndef _BOARD_H_
#define _BOARD_H_

#include <stdio.h>
#include <string.h>
#include "ti_msp_dl_config.h"

/* ---- OLED (BSP/ 目录) ---- */
#include "OLED.h"

/* ---- 类型别名 ---- */
typedef int32_t   s32;
typedef int16_t   s16;
typedef int8_t    s8;

typedef const int32_t  sc32;
typedef const int16_t  sc16;
typedef const int8_t   sc8;

typedef __IO int32_t   vs32;
typedef __IO int16_t   vs16;
typedef __IO int8_t    vs8;

typedef __I int32_t    vsc32;
typedef __I int16_t    vsc16;
typedef __I int8_t     vsc8;

typedef uint32_t  u32;
typedef uint16_t  u16;
typedef uint8_t   u8;

typedef const uint32_t uc32;
typedef const uint16_t uc16;
typedef const uint8_t  uc8;

typedef __IO uint32_t   vu32;
typedef __IO uint16_t   vu16;
typedef __IO uint8_t    vu8;

typedef __I uint32_t    vuc32;
typedef __I uint16_t    vuc16;
typedef __I uint8_t     vuc8;

/* ---- 便捷宏 ---- */
#define ABS(a)      ((a) > 0 ? (a) : (-(a)))

/* ---- 车型枚举 ---- */
typedef enum {
    Mec_Car = 0,
    Omni_Car,
    Akm_Car,
    Diff_Car,
    FourWheel_Car,
    Tank_Car
} CarMode;

/* ---- SysTick 时钟 ---- */
#define SysTickMAX_COUNT  0xFFFFFF
#define SysTickFre        CPUCLK_FREQ
#define SysTick_MS(x)     ((SysTickFre / 1000U) * (uint32_t)(x))
#define SysTick_US(x)     ((SysTickFre / 1000000U) * (uint32_t)(x))

uint32_t Systick_getTick(void);

/* ---- 蓝牙控制标志 (由 bluetooth.c 定义) ---- */
extern int   Flag_Left, Flag_Right, Flag_Direction, Turn_Flag;
extern float RC_Velocity, Move_X, Move_Y, Move_Z;
extern u8    PID_Send;

/* ---- PID 参数 (由 control.c 定义) ---- */
extern float Velocity_KP, Velocity_KI;

#endif /* _BOARD_H_ */
