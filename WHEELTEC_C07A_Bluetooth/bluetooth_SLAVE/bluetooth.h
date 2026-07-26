/**
 * ============================================================
 *  bluetooth.h  —  HC-05 蓝牙模块接口
 * ============================================================
 *
 *  封装了蓝牙 UART+DMA 接收、APP 协议解析、运动学翻译、
 *  以及数据回传的全部逻辑。
 *
 *  使用方法:
 *
 *    // 1. 初始化 (main 函数中, 在 SYSCFG_DL_init 之后)
 *    Bluetooth_Init();
 *
 *    // 2. 主循环调用
 *    while (1) {
 *        Bluetooth_Process();
 *        // 读取控制指令, 驱动你的设备...
 *    }
 *
 *    // 3. 定时中断中调用 (200Hz 控制节拍)
 *    Bluetooth_UpdateMotion();
 *    float vx = Bluetooth_GetMoveX();  // 线速度 m/s
 *    float vz = Bluetooth_GetMoveZ();  // 角速度 rad/s
 *
 *  依赖: TI MSPM0 DriverLib (ti_msp_dl_config.h)
 */

#ifndef __BLUETOOTH_H
#define __BLUETOOTH_H

#include "ti_msp_dl_config.h"

/* ============================================================
 *  1. 初始化 & 周期调用
 * ============================================================ */

/** 配置 UART1 DMA 接收 + 使能 UART1 中断 (不包含时钟初始化) */
void Bluetooth_Init(void);

/** 主循环中调用: DMA 缓冲轮询 → 超时判帧 → 协议解析 */
void Bluetooth_Process(void);

/** 定时中断中调用: 标志位 → 运动学指令 (Move_X, Move_Z) */
void Bluetooth_UpdateMotion(void);

/* ============================================================
 *  2. 控制指令 Getter
 * ============================================================ */

/** 方向: 0=停止, 1~8=八个方向 (前/前左/左/后左/后/后右/右/前右) */
int      Bluetooth_GetDirection(void);

/** 左自转标志 (转向模式下有效) */
int      Bluetooth_IsTurningLeft(void);

/** 右自转标志 (转向模式下有效) */
int      Bluetooth_IsTurningRight(void);

/** 控制模式: 0=方向(摇杆)模式, 1=转向模式 */
int      Bluetooth_IsTurnMode(void);

/** 目标线速度 (mm/s), 默认 200, 可通过 APP 加减速按键调整 */
float    Bluetooth_GetTargetSpeed(void);

/* ============================================================
 *  3. 运动学输出 (调用 Bluetooth_UpdateMotion 后有效)
 * ============================================================ */

/** 车身线速度 (m/s) */
float    Bluetooth_GetMoveX(void);

/** 车身角速度 (rad/s) */
float    Bluetooth_GetMoveZ(void);

/* ============================================================
 *  4. PID 参数
 * ============================================================ */

float    Bluetooth_GetKP(void);
float    Bluetooth_GetKI(void);

/** APP 请求回读 PID 参数时返回 1, 处理完后调 Clear 复位 */
int      Bluetooth_IsPIDSendRequested(void);
void     Bluetooth_ClearPIDSendFlag(void);

/* ============================================================
 *  5. 数据回传 (printf → UART → HC-05 → APP)
 * ============================================================ */

/**
 * 发送主页数据:
 *  leftSpeed/rightSpeed = 左右轮速度值, battery = 电池(0~100), angle = 角度
 */
void Bluetooth_SendMainData(int leftSpeed, int rightSpeed,
                            int battery, int angle);

/**
 * 发送波形数据 (给 APP 示波器界面显示)
 */
void Bluetooth_SendScopeData(int val1, int val2, int val3);

/**
 * 发送 PID 参数回读 (响应 APP 的 PID 查询请求)
 */
void Bluetooth_SendPIDParams(int kp, int ki, int speed);

#endif /* __BLUETOOTH_H */
