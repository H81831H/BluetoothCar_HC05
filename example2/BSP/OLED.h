#ifndef __OLED_H
#define __OLED_H

#include "ti_msp_dl_config.h"
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

// OLED尺寸定义
#define OLED_WIDTH  128
#define OLED_HEIGHT 64
#define OLED_PAGES  (OLED_HEIGHT / 8)

// 引脚定义见 ti_msp_dl_config.h（OLED_SCL/SDA_PORT/PIN/IOMUX）

// GPIO操作宏
#define OLED_SCL_H()  DL_GPIO_setPins(OLED_SCL_PORT, OLED_SCL_PIN)
#define OLED_SCL_L()  DL_GPIO_clearPins(OLED_SCL_PORT, OLED_SCL_PIN)
#define OLED_SDA_H()  DL_GPIO_setPins(OLED_SDA_PORT, OLED_SDA_PIN)
#define OLED_SDA_L()  DL_GPIO_clearPins(OLED_SDA_PORT, OLED_SDA_PIN)

// 外部显存
extern uint8_t OLED_GRAM[OLED_WIDTH][OLED_PAGES];

// 函数声明
void OLED_Init(void);
void OLED_Clear(void);
void OLED_Refresh(void);
void OLED_DrawPoint(uint8_t x, uint8_t y);
void OLED_DrawLine(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, uint8_t color);
void OLED_ShowChar(uint8_t x, uint8_t y, char chr);
void OLED_ShowString(uint8_t x, uint8_t y, const char *str);
void OLED_ShowNum(uint8_t x, uint8_t y, uint32_t num, uint8_t len);

#endif
