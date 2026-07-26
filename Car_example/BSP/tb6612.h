#ifndef __TB6612_H
#define __TB6612_H

#include "ti_msp_dl_config.h"

/**************************************************************************
 * TB6612 双路电机驱动（循迹小车版）
 *
 * 左轮(A): AIN1→PA13, AIN2→PA12, PWMA→PB2(TIMG6_CCP0)
 * 右轮(B): BIN1→PB17, BIN2→PA17, PWMB→PB3(TIMG6_CCP1)
 *
 * 控制逻辑:
 *   正转: IN1=H, IN2=L, PWM=duty
 *   反转: IN1=L, IN2=H, PWM=duty
 *   停止: IN1=L, IN2=L 或 PWM=0
 *
 * speed 范围: ±7200 → PWM 0~1599
 **************************************************************************/

void init_motor(void);
void Motor_Left(int16_t speed);
void Motor_Right(int16_t speed);



#endif
