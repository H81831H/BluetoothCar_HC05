/**************************************************************************
 * enconder.c — 双路编码器驱动（GPIO 中断 + 软件正交解码）
 *
 * 引脚:
 *   编码器 A (左轮): PA26 = A相, PA25 = B相  → GPIOA 中断
 *   编码器 B (右轮): PB24 = A相, PB20 = B相  → GPIOB 中断
 *
 * 原理:
 *   每路编码器的 A/B 相均配置为 GPIO 上升沿中断，
 *   在 ISR 中根据另一相的电平判断转动方向，软件累计脉冲。
 *
 * 全局变量:
 *   gEncoderCount_L1 — 编码器A 累计脉冲（左轮, 正=正转, 负=反转）
 *   gEncoderCount_L2 — 编码器B 累计脉冲（右轮, 正=正转, 负=反转）
 *
 * 注意: GPIO 初始化和中断使能已在 ti_msp_dl_config.c 中完成
 **************************************************************************/

#include "enconder.h"

volatile uint32_t g_gpio_int_status;
volatile int32_t  gEncoderCount_L1 = 0;
volatile int32_t  gEncoderCount_L2 = 0;

void GROUP1_IRQHandler(void)
{
    /* ---- 处理 GPIOA 中断 (编码器A: PA26=A, PA25=B) ---- */
    g_gpio_int_status = DL_GPIO_getEnabledInterruptStatus(GPIOA,
        ENC_A_A_PIN | ENC_A_B_PIN);

    if ((g_gpio_int_status & ENC_A_A_PIN) == ENC_A_A_PIN)
    {
        /* PA26 上升沿：看 PA25 电平判断方向 */
        if (!DL_GPIO_readPins(GPIOA, ENC_A_B_PIN))
            gEncoderCount_L1--;  /* B=低 → 反转 */
        else
            gEncoderCount_L1++;  /* B=高 → 正转 */
    }
    else if ((g_gpio_int_status & ENC_A_B_PIN) == ENC_A_B_PIN)
    {
        /* PA25 上升沿：看 PA26 电平判断方向 */
        if (!DL_GPIO_readPins(GPIOA, ENC_A_A_PIN))
            gEncoderCount_L1++;  /* A=低 → 正转 */
        else
            gEncoderCount_L1--;  /* A=高 → 反转 */
    }

    DL_GPIO_clearInterruptStatus(GPIOA, ENC_A_A_PIN | ENC_A_B_PIN);

    /* ---- 处理 GPIOB 中断 (编码器B: PB24=A, PB20=B) ---- */
    g_gpio_int_status = DL_GPIO_getEnabledInterruptStatus(GPIOB,
        ENC_B_A_PIN | ENC_B_B_PIN);

    if ((g_gpio_int_status & ENC_B_A_PIN) == ENC_B_A_PIN)
    {
        /* PB24 上升沿：看 PB20 电平判断方向 */
        if (!DL_GPIO_readPins(GPIOB, ENC_B_B_PIN))
            gEncoderCount_L2--;  /* B=低 → 反转 */
        else
            gEncoderCount_L2++;  /* B=高 → 正转 */
    }
    else if ((g_gpio_int_status & ENC_B_B_PIN) == ENC_B_B_PIN)
    {
        /* PB20 上升沿：看 PB24 电平判断方向 */
        if (!DL_GPIO_readPins(GPIOB, ENC_B_A_PIN))
            gEncoderCount_L2++;  /* A=低 → 正转 */
        else
            gEncoderCount_L2--;  /* A=高 → 反转 */
    }

    DL_GPIO_clearInterruptStatus(GPIOB, ENC_B_A_PIN | ENC_B_B_PIN);
}
