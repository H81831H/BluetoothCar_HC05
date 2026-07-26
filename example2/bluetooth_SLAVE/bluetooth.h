/**
 * ============================================================
 *  bluetooth.h  —  HC-05 蓝牙从机模块接口
 * ============================================================
 *
 *  UART2 (PB15=TX, PB16=RX) @9600 + DMA RX → HC-05(从模式)
 *
 *  使用方法:
 *    Bluetooth_Init();           // main 中 SYSCFG_DL_init 之后
 *    Bluetooth_Process();        // 主循环中调用
 *    Bluetooth_UpdateMotion();   // 定时中断中调用 (200Hz)
 */

#ifndef __BLUETOOTH_H
#define __BLUETOOTH_H

#include "ti_msp_dl_config.h"

/* ============================================================
 *  1. 初始化 & 周期调用
 * ============================================================ */

void Bluetooth_Init(void);
void Bluetooth_Process(void);
void Bluetooth_UpdateMotion(void);

/* ============================================================
 *  2. 控制指令 Getter
 * ============================================================ */

int   Bluetooth_GetDirection(void);
int   Bluetooth_IsTurningLeft(void);
int   Bluetooth_IsTurningRight(void);
int   Bluetooth_IsTurnMode(void);
float Bluetooth_GetTargetSpeed(void);

/* ============================================================
 *  3. 运动学输出
 * ============================================================ */

float Bluetooth_GetMoveX(void);
float Bluetooth_GetMoveZ(void);

/* ============================================================
 *  4. PID 参数
 * ============================================================ */

float Bluetooth_GetKP(void);
float Bluetooth_GetKI(void);
int   Bluetooth_IsPIDSendRequested(void);
void  Bluetooth_ClearPIDSendFlag(void);

/* ============================================================
 *  5. 数据回传 (printf → UART2 → HC-05 → APP)
 * ============================================================ */

void Bluetooth_SendMainData(int leftSpeed, int rightSpeed,
                             int battery, int angle);
void Bluetooth_SendScopeData(int val1, int val2, int val3);
void Bluetooth_SendPIDParams(int kp, int ki, int speed);

/* ============================================================
 *  6. 测试用: 获取原始接收数据
 * ============================================================ */
int     Bluetooth_HasNewData(void);
uint8_t Bluetooth_GetTestLen(void);
void    Bluetooth_CopyTestData(uint8_t *dst, uint8_t maxLen);

/* ============================================================
 *  7. 按钮测试: 最后收到的按钮字节 '0'~'3'
 * ============================================================ */
uint8_t Bluetooth_GetLastBtn(void);

#endif /* __BLUETOOTH_H */
