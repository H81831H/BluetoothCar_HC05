/**
 * ============================================================
 *  bluetooth_HOST.h  —  HC-05 蓝牙主机模块接口
 * ============================================================
 *
 *  UART2 (PB15=TX, PB16=RX) @9600 → HC-05(主模式)
 *
 *  使用方法:
 *    Bluetooth_Host_Init();
 *    Bluetooth_Host_SendDirection(1);      // 前进
 *    Bluetooth_Host_SendSpeedUp();         // 加速
 *    Bluetooth_Host_SendPIDParams(400,300,200);
 */

#ifndef __BLUETOOTH_HOST_H
#define __BLUETOOTH_HOST_H

#include "ti_msp_dl_config.h"

/* ============================================================
 *  1. 初始化
 * ============================================================ */

void Bluetooth_Host_Init(void);

/* ============================================================
 *  2. 协议指令字节 (与从机 bt_control 完全一致)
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

#define HOST_CMD_STOP           0x00   /* 停止 */

#define HOST_CMD_PID_START      0x7B   /* { → PID 参数帧起始 */
#define HOST_CMD_PID_END        0x7D   /* } → PID 参数帧结束 */

/* ============================================================
 *  3. 发送函数
 * ============================================================ */

void Bluetooth_Host_SendByte(uint8_t byte);

void Bluetooth_Host_SendDirection(int dir);

void Bluetooth_Host_SendTurnLeft(void);
void Bluetooth_Host_SendTurnRight(void);
void Bluetooth_Host_SendStop(void);

void Bluetooth_Host_SendSpeedUp(void);
void Bluetooth_Host_SendSpeedDown(void);

void Bluetooth_Host_SendTurnMode(void);
void Bluetooth_Host_SendDirMode(void);

void Bluetooth_Host_SendPIDParams(int kp, int ki, int speed);

#endif /* __BLUETOOTH_HOST_H */
