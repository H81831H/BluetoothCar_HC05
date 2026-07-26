/*
 * Copyright (c) 2021, Texas Instruments Incorporated
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * *  Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * *  Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * *  Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
#include "board.h"
#include "bluetooth_SLAVE/bluetooth.h"

u8  Car_Mode      = Diff_Car;
float RC_Turn_Velocity, PS2_ON_Flag;
float Velocity_Left, Velocity_Right;
u16  test_num, show_cnt;

int main(void)
{
	SYSCFG_DL_init();

	/* ---- 编码器中断 ---- */
	NVIC_ClearPendingIRQ(ENCODERA_INT_IRQN);
	NVIC_ClearPendingIRQ(ENCODERB_INT_IRQN);
	NVIC_EnableIRQ(ENCODERA_INT_IRQN);
	NVIC_EnableIRQ(ENCODERB_INT_IRQN);

	/* ---- 蓝牙初始化 (UART1 DMA + 中断) ---- */
	Bluetooth_Init();

	/* ---- OLED ---- */
	OLED_Init();

	/* ---- 控制定时器 200Hz ---- */
	NVIC_ClearPendingIRQ(TIMER_0_INST_INT_IRQN);
	NVIC_EnableIRQ(TIMER_0_INST_INT_IRQN);

	while (1)
	{
		/* ---- 蓝牙数据处理 ---- */
		Bluetooth_Process();

		/* ---- OLED 显示 ---- */
		oled_show();

		/* ---- APP 数据回传 ---- */
		{
			static u8 show_flag;
			int left_spd  = (int)(MotorA.Current_Encoder * 1000);
			int right_spd = (int)(MotorB.Current_Encoder * 1000);

			if (left_spd  < 0) left_spd  = -left_spd;
			if (right_spd < 0) right_spd = -right_spd;

			if (Bluetooth_IsPIDSendRequested()) {
				Bluetooth_SendPIDParams(
					(int)Bluetooth_GetKP(),
					(int)Bluetooth_GetKI(),
					(int)Bluetooth_GetTargetSpeed());
				Bluetooth_ClearPIDSendFlag();
			} else if (show_flag == 0) {
				Bluetooth_SendMainData(left_spd, right_spd, 0, 0);
			} else {
				Bluetooth_SendScopeData(left_spd, right_spd, 0);
			}
			show_flag = !show_flag;
		}
	}
}


void TIMER_0_INST_IRQHandler(void)
{
	if (DL_TimerA_getPendingInterrupt(TIMER_0_INST))
	{
		if (DL_TIMER_IIDX_ZERO)
		{
			LED_Flash(100);
			Get_Velocity_From_Encoder(Get_Encoder_countA, Get_Encoder_countB);
			Get_Encoder_countA = Get_Encoder_countB = 0;

			/* ---- 蓝牙: 标志位 → 运动学指令 ---- */
			Bluetooth_UpdateMotion();

			/* ---- 运动学逆解: 车身速度 → 左右轮目标速度 ---- */
			Get_Target_Encoder(Bluetooth_GetMoveX(), Bluetooth_GetMoveZ());

			/* ---- 速度闭环 PI 控制 ---- */
			MotorA.Motor_Pwm = Incremental_PI_Left(
				MotorA.Current_Encoder, MotorA.Target_Encoder);
			MotorB.Motor_Pwm = Incremental_PI_Right(
				MotorB.Current_Encoder, MotorB.Target_Encoder);
			Set_PWM(MotorA.Motor_Pwm, MotorB.Motor_Pwm);
		}
	}
}
