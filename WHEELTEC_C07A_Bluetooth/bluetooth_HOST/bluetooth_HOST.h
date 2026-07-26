/**
 * ============================================================
 *  bluetooth_HOST.h  —  HC-05 蓝牙主机模块接口
 * ============================================================
 *
 *  功能: 通过 UART TX → HC-05(主模式) 无线发送指令字节到从机。
 *
 *  从机端 bluetooth_SLAVE 的 bt_control() 会解析这些字节,
 *  协议指令码必须与从机完全一致。
 *
 *  使用方法:
 *
 *    Bluetooth_Host_Init();                     // 初始化 UART TX
 *    Bluetooth_Host_SendDirection(1);           // 从机前进
 *    Bluetooth_Host_SendSpeedUp();              // 从机加速
 *    Bluetooth_Host_SendPIDParams(400, 300, 200); // 设置从机 PID
 *
 *  依赖: TI MSPM0 DriverLib (仅 UART TX)
 *  移植: 替换 Bluetooth_Host_SendByte() 内的 UART TX 调用即可
 */

#ifndef __BLUETOOTH_HOST_H
#define __BLUETOOTH_HOST_H

#include "ti_msp_dl_config.h"

/* ============================================================
 *  1. 初始化
 * ============================================================ */

/** 初始化 UART TX (用于连接 HC-05 主模块) */
void Bluetooth_Host_Init(void);

/* ============================================================
 *  2. 协议指令字节 (与从机 bt_control 完全一致, 不可随意改动)
 * ============================================================ */

#define HOST_CMD_DIR_UP         0x41   /* A → 前进        dir=1 */
#define HOST_CMD_DIR_UP_LEFT    0x42   /* B → 前进+左转   dir=2 */
#define HOST_CMD_DIR_LEFT       0x43   /* C → 左转        dir=3 */
#define HOST_CMD_DIR_DOWN_LEFT  0x44   /* D → 后退+左转   dir=4 */
#define HOST_CMD_DIR_DOWN       0x45   /* E → 后退        dir=5 */
#define HOST_CMD_DIR_DOWN_RIGHT 0x46   /* F → 后退+右转   dir=6 */
#define HOST_CMD_DIR_RIGHT      0x47   /* G → 右转        dir=7 */
#define HOST_CMD_DIR_UP_RIGHT   0x48   /* H → 前进+右转   dir=8 */

#define HOST_CMD_TURN_MODE      0x4B   /* K → 转向模式 */
#define HOST_CMD_DIR_MODE_I     0x49   /* I → 方向(摇杆)模式 */
#define HOST_CMD_DIR_MODE_J     0x4A   /* J → 方向(摇杆)模式 */

#define HOST_CMD_SPEED_UP       0x58   /* X → 加速 +100mm/s */
#define HOST_CMD_SPEED_DOWN     0x59   /* Y → 减速 -100mm/s */

#define HOST_CMD_STOP           0x00   /* 停止 (发 0 即 Flag_Direction=0) */

#define HOST_CMD_PID_START      0x7B   /* { → PID 参数帧起始 */
#define HOST_CMD_PID_END        0x7D   /* } → PID 参数帧结束 */

/* ============================================================
 *  3. 发送函数
 * ============================================================ */

/** 底层: 阻塞发送单个字节 */
void Bluetooth_Host_SendByte(uint8_t byte);

/**
 * 发送方向 (兼容从机两套编码: 0x41~0x48 和 1~8)
 * dir: 0=停止, 1=前, 2=前左, 3=左, 4=后左,
 *      5=后, 6=后右, 7=右, 8=前右
 */
void Bluetooth_Host_SendDirection(int dir);

/** 左自转 / 右自转 (需先在转向模式) */
void Bluetooth_Host_SendTurnLeft(void);
void Bluetooth_Host_SendTurnRight(void);

/** 停止 */
void Bluetooth_Host_SendStop(void);

/** 加减速 (每次 +/-100mm/s) */
void Bluetooth_Host_SendSpeedUp(void);
void Bluetooth_Host_SendSpeedDown(void);

/** 切换控制模式 */
void Bluetooth_Host_SendTurnMode(void);
void Bluetooth_Host_SendDirMode(void);

/**
 * 设置从机 PID 参数
 * 发送三帧: {0<kp>} {1<ki>} {2<speed>}
 * 从机 bt_control() 会解析并更新 Velocity_KP / Velocity_KI / RC_Velocity
 */
void Bluetooth_Host_SendPIDParams(int kp, int ki, int speed);

#endif /* __BLUETOOTH_HOST_H */
