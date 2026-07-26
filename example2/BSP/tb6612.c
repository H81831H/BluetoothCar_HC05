/**************************************************************************
 * tb6612.c — TB6612 双路电机驱动 (MSPM0G3507)
 *
 *   左轮: TIMA1_CCP0 → PB2 (PWMA), 方向 PA13/PA12
 *   右轮: TIMG6_CCP1 → PB3 (PWMB), 方向 PB17/PA17
 *
 * PWM 参数: 20kHz, period=1599 (0~1599 占空比)
 **************************************************************************/

#include "tb6612.h"

/**************************************************************************
 * 初始化电机: 启动两路 PWM 定时器
 **************************************************************************/
void init_motor(void)
{
    DL_TimerA_startCounter(PWM_L_INST);
    DL_TimerG_startCounter(PWM_R_INST);
}

/**************************************************************************
 * 左轮电机控制 (A 通道, TIMA1)
 *   speed > 0 → 正转  (AIN1=H, AIN2=L, PWMA=duty)
 *   speed < 0 → 反转  (AIN1=L, AIN2=H, PWMA=duty)
 *   speed = 0 → 停止  (AIN1=L, AIN2=L, PWMA=0)
 **************************************************************************/
void Motor_Left(int16_t speed)
{
    uint16_t pwm_val;

    if (speed > 7200)  speed = 7200;
    if (speed < -7200) speed = -7200;

    speed = -speed;

    if (speed > 0)
    {
        DL_GPIO_setPins(GPIO_AIN1_PORT, GPIO_AIN1_PIN);
        DL_GPIO_clearPins(GPIO_AIN2_PORT, GPIO_AIN2_PIN);
        pwm_val = (uint16_t)((uint32_t)speed * PWM_PERIOD / 7200);
    }
    else if (speed < 0)
    {
        DL_GPIO_clearPins(GPIO_AIN1_PORT, GPIO_AIN1_PIN);
        DL_GPIO_setPins(GPIO_AIN2_PORT, GPIO_AIN2_PIN);
        pwm_val = (uint16_t)((uint32_t)(-speed) * PWM_PERIOD / 7200);
    }
    else
    {
        DL_GPIO_clearPins(GPIO_AIN1_PORT, GPIO_AIN1_PIN);
        DL_GPIO_clearPins(GPIO_AIN2_PORT, GPIO_AIN2_PIN);
        pwm_val = 0;
    }

    DL_TimerA_setCaptureCompareValue(PWM_L_INST, pwm_val, DL_TIMER_CC_0_INDEX);
}

/**************************************************************************
 * 右轮电机控制 (B 通道, TIMG6)
 *   speed > 0 → 正转  (BIN1=H, BIN2=L, PWMB=duty)
 *   speed < 0 → 反转  (BIN1=L, BIN2=H, PWMB=duty)
 *   speed = 0 → 停止
 **************************************************************************/
void Motor_Right(int16_t speed)
{
    uint16_t pwm_val;

    if (speed > 7200)  speed = 7200;
    if (speed < -7200) speed = -7200;

    if (speed > 0)
    {
        DL_GPIO_setPins(GPIO_BIN1_PORT, GPIO_BIN1_PIN);
        DL_GPIO_clearPins(GPIO_BIN2_PORT, GPIO_BIN2_PIN);
        pwm_val = (uint16_t)((uint32_t)speed * PWM_PERIOD / 7200);
    }
    else if (speed < 0)
    {
        DL_GPIO_clearPins(GPIO_BIN1_PORT, GPIO_BIN1_PIN);
        DL_GPIO_setPins(GPIO_BIN2_PORT, GPIO_BIN2_PIN);
        pwm_val = (uint16_t)((uint32_t)(-speed) * PWM_PERIOD / 7200);
    }
    else
    {
        DL_GPIO_clearPins(GPIO_BIN1_PORT, GPIO_BIN1_PIN);
        DL_GPIO_clearPins(GPIO_BIN2_PORT, GPIO_BIN2_PIN);
        pwm_val = 0;
    }

    DL_TimerG_setCaptureCompareValue(PWM_R_INST, pwm_val, DL_TIMER_CC_1_INDEX);
}
