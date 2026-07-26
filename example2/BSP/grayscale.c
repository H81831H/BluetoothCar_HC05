#include "grayscale.h"
#include "delay.h"

/**************************************************************************
 * 选通传感器通道（设置 AD0~AD2）
 **************************************************************************/
static void Grayscale_SelectChannel(uint8_t channel)
{
    if (channel & 0x01)
        DL_GPIO_setPins(GRAY_AD0_PORT, GRAY_AD0_PIN);
    else
        DL_GPIO_clearPins(GRAY_AD0_PORT, GRAY_AD0_PIN);

    if (channel & 0x02)
        DL_GPIO_setPins(GRAY_AD1_PORT, GRAY_AD1_PIN);
    else
        DL_GPIO_clearPins(GRAY_AD1_PORT, GRAY_AD1_PIN);

    if (channel & 0x04)
        DL_GPIO_setPins(GRAY_AD2_PORT, GRAY_AD2_PIN);
    else
        DL_GPIO_clearPins(GRAY_AD2_PORT, GRAY_AD2_PIN);
}

/**************************************************************************
 * 读取 OUT 引脚（返回 0 或 1）
 **************************************************************************/
static uint16_t Grayscale_ReadOUT(void)
{
    return (DL_GPIO_readPins(GRAY_OUT_PORT, GRAY_OUT_PIN) & GRAY_OUT_PIN) ? 1 : 0;
}

/**************************************************************************
 * 初始化灰度传感器 GPIO
 *   AD0~AD2 推挽输出, OUT 浮空输入
 *   注意: GPIO 已在 SYSCFG_DL_GPIO_init() 中配置，
 *   此函数保留用于可能的额外初始化
 **************************************************************************/
void Grayscale_Init(void)
{
    // GPIO 初始化在 ti_msp_dl_config.c 的 SYSCFG_DL_GPIO_init() 中完成
    // 不需额外操作
}

/**************************************************************************
 * 读取全部 8 通道灰度值
 * sensor_values[0..7]: 0=白线, 1=黑线
 **************************************************************************/
void Grayscale_Read_All(uint16_t *sensor_values)
{
    uint8_t i;
    for (i = 0; i < GRAYSCALE_CHANNELS; i++)
    {
        Grayscale_SelectChannel(i);
        delay_us(50);                         // 等待信号稳定
        sensor_values[i] = Grayscale_ReadOUT();
    }
}

/**************************************************************************
 * 读取单个通道
 **************************************************************************/
uint16_t Grayscale_Read_Single(uint8_t channel)
{
    if (channel >= GRAYSCALE_CHANNELS)
        return 0;
    Grayscale_SelectChannel(channel);
    delay_us(50);
    return Grayscale_ReadOUT();
}
