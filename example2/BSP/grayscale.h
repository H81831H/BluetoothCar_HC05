#ifndef __GRAYSCALE_H
#define __GRAYSCALE_H

#include "ti_msp_dl_config.h"

/**************************************************************************
 * 八路灰度传感器驱动
 * 通过 3 根地址线 (AD0/AD1/AD2) 选通 8 个通道
 * 读取 OUT 引脚获取灰度值（数字量: 0=白, 1=黑）
 *
 * 引脚分配:
 *   AD0 → PB8   (推挽输出)
 *   AD1 → PA8   (推挽输出)
 *   AD2 → PA24  (推挽输出)
 *   OUT → PB9   (浮空输入)
 **************************************************************************/

#define GRAYSCALE_CHANNELS  8


void Grayscale_Init(void);                           //初始化
void Grayscale_Read_All(uint16_t *sensor_values);    //Grayscale_Read_All - 读取全部 8 通道灰度值
uint16_t Grayscale_Read_Single(uint8_t channel);     //Grayscale_Read_Single - 读取单个通道的灰度值

#endif
