/*
 *  ============ ti_msp_dl_config.h =============
 *  MSPM0G350X 外围配置 —— 循迹小车版 (TB6612)
 *
 *  电机驱动 TB6612 (TIMG6 PWM, 20kHz):
 *    PWMA → PB2(TIMG6_CCP0), PWMB → PB3(TIMG6_CCP1)
 *    AIN1→PA13, AIN2→PA12, BIN1→PB17, BIN2→PA17 (GPIO方向)
 *  灰度传感器:
 *    AD0→PA10, AD1→PA11, AD2→PB12, OUT→PB4
 *  编码器 (GPIO中断+软件正交解码):
 *    电机A(L): A相=PA26, B相=PA25 → GPIOA
 *    电机B(R): A相=PB24, B相=PB20 → GPIOB
 */

#ifndef ti_msp_dl_config_h
#define ti_msp_dl_config_h

#define CONFIG_MSPM0G350X

#if defined(__ti_version__) || defined(__TI_COMPILER_VERSION__)
#define SYSCONFIG_WEAK __attribute__((weak))
#elif defined(__IAR_SYSTEMS_ICC__)
#define SYSCONFIG_WEAK __weak
#elif defined(__GNUC__)
#define SYSCONFIG_WEAK __attribute__((weak))
#endif

#include <ti/devices/msp/msp.h>
#include <ti/driverlib/driverlib.h>
#include <ti/driverlib/m0p/dl_core.h>

#ifdef __cplusplus
extern "C" {
#endif

/* clang-format off */

#define POWER_STARTUP_DELAY                                                (16)
#define CPUCLK_FREQ                                                     32000000

/* =====================================================================
 *  TB6612 电机 PWM
 *  左轮: TIMA1, 20kHz, PB2(CCP0)
 *  右轮: TIMG6, 20kHz, PB3(CCP1)
 *  BUSCLK=32MHz, prescale=0 → 32MHz, period=1599 → 20kHz
 *  ===================================================================== */
#define PWM_L_INST                                                         TIMA1
#define PWM_R_INST                                                         TIMG6
#define PWM_PERIOD                                                         1599U

/* PWMA (左轮速度) → PB2 = TIMA1_CCP0 (PINCM15 PF8) */
#define GPIO_PWM_A_PORT                                                   GPIOB
#define GPIO_PWM_A_PIN                                            DL_GPIO_PIN_2
#define GPIO_PWM_A_IOMUX                                       (IOMUX_PINCM15)
#define GPIO_PWM_A_IOMUX_FUNC                      IOMUX_PINCM15_PF_TIMA1_CCP0
#define GPIO_PWM_A_IDX                                     DL_TIMER_CC_0_INDEX

/* PWMB (右轮速度) → PB3 = TIMG6_CCP1 (PINCM16 PF7) */
#define GPIO_PWM_B_PORT                                                   GPIOB
#define GPIO_PWM_B_PIN                                            DL_GPIO_PIN_3
#define GPIO_PWM_B_IOMUX                                       (IOMUX_PINCM16)
#define GPIO_PWM_B_IOMUX_FUNC                      IOMUX_PINCM16_PF_TIMG6_CCP1
#define GPIO_PWM_B_IDX                                     DL_TIMER_CC_1_INDEX

/* ---- TB6612 方向引脚 (GPIO 推挽输出) ---- */
/* AIN1 (左轮方向1) → PA13 */
#define GPIO_AIN1_PORT                                                    GPIOA
#define GPIO_AIN1_PIN                                             DL_GPIO_PIN_13
#define GPIO_AIN1_IOMUX                                        (IOMUX_PINCM35)

/* AIN2 (左轮方向2) → PA12 */
#define GPIO_AIN2_PORT                                                    GPIOA
#define GPIO_AIN2_PIN                                             DL_GPIO_PIN_12
#define GPIO_AIN2_IOMUX                                        (IOMUX_PINCM34)

/* BIN1 (右轮方向1) → PB17 */
#define GPIO_BIN1_PORT                                                    GPIOB
#define GPIO_BIN1_PIN                                             DL_GPIO_PIN_17
#define GPIO_BIN1_IOMUX                                        (IOMUX_PINCM43)

/* BIN2 (右轮方向2) → PA17 (PINCM39) */
#define GPIO_BIN2_PORT                                                    GPIOA
#define GPIO_BIN2_PIN                                             DL_GPIO_PIN_17
#define GPIO_BIN2_IOMUX                                        (IOMUX_PINCM39)

/* =====================================================================
 *  编码器 (GPIO 中断 + 软件正交解码)
 *  电机A(左): PA26=A相, PA25=B相  → GPIOA 中断
 *  电机B(右): PB24=A相, PB20=B相  → GPIOB 中断
 *  ===================================================================== */
#define GPIOA_INT_IRQN                                             (GPIOA_INT_IRQn)
#define GPIOB_INT_IRQN                                             (GPIOB_INT_IRQn)

/* 编码器 A (左轮): PA26(PINCM59), PA25(PINCM55) */
#define ENC_A_A_PIN                                             DL_GPIO_PIN_26
#define ENC_A_A_IOMUX                                          (IOMUX_PINCM59)
#define ENC_A_B_PIN                                             DL_GPIO_PIN_25
#define ENC_A_B_IOMUX                                          (IOMUX_PINCM55)

/* 编码器 B (右轮): PB24(PINCM52), PB20(PINCM48) */
#define ENC_B_A_PIN                                             DL_GPIO_PIN_24
#define ENC_B_A_IOMUX                                          (IOMUX_PINCM52)
#define ENC_B_B_PIN                                             DL_GPIO_PIN_20
#define ENC_B_B_IOMUX                                          (IOMUX_PINCM48)

/* =====================================================================
 *  灰度传感器 GPIO
 *  AD0→PB8, AD1→PA8, AD2→PA24 (推挽输出)
 *  OUT→PB9 (浮空输入)
 *  ===================================================================== */
#define GRAY_AD0_PORT                                                      GPIOB
#define GRAY_AD0_PIN                                                DL_GPIO_PIN_8
#define GRAY_AD0_IOMUX                                            (IOMUX_PINCM25)

#define GRAY_AD1_PORT                                                      GPIOA
#define GRAY_AD1_PIN                                                DL_GPIO_PIN_8
#define GRAY_AD1_IOMUX                                            (IOMUX_PINCM19)

#define GRAY_AD2_PORT                                                      GPIOA
#define GRAY_AD2_PIN                                               DL_GPIO_PIN_24
#define GRAY_AD2_IOMUX                                            (IOMUX_PINCM54)

#define GRAY_OUT_PORT                                                      GPIOB
#define GRAY_OUT_PIN                                                DL_GPIO_PIN_9
#define GRAY_OUT_IOMUX                                            (IOMUX_PINCM26)

/* =====================================================================
 *  控制周期定时器 (TIMG12, 200Hz = 5ms)
 *  BUSCLK=32MHz, prescale=159 → 200kHz, period=999 → 5ms
 *  ===================================================================== */
#define CTRL_TIMER_INST                                                    TIMG12
#define CTRL_TIMER_IRQHandler                                   TIMG12_IRQHandler
#define CTRL_TIMER_INT_IRQN                                     (TIMG12_INT_IRQn)

/* =====================================================================
 *  HC-05 蓝牙 UART2 (PB15=TX, PB16=RX) @9600 + DMA RX
 *  IOMUX: PINCM32 PF2=UART2_TX, PINCM33 PF2=UART2_RX
 *  DMA: CH0, UART2_RX trigger=21
 *  ===================================================================== */
#define BT_UART                                                             UART2
#define BT_UART_INST_IRQHandler                                   UART2_IRQHandler
#define BT_UART_INST_INT_IRQN                                     (UART2_INT_IRQn)
#define GPIO_BT_UART_RX_PORT                                               GPIOB
#define GPIO_BT_UART_TX_PORT                                               GPIOB
#define GPIO_BT_UART_RX_PIN                                       DL_GPIO_PIN_16
#define GPIO_BT_UART_TX_PIN                                       DL_GPIO_PIN_15
#define GPIO_BT_UART_IOMUX_RX                                    (IOMUX_PINCM33)
#define GPIO_BT_UART_IOMUX_TX                                    (IOMUX_PINCM32)
#define GPIO_BT_UART_IOMUX_RX_FUNC                     IOMUX_PINCM33_PF_UART2_RX
#define GPIO_BT_UART_IOMUX_TX_FUNC                     IOMUX_PINCM32_PF_UART2_TX
#define BT_UART_BAUD_RATE                                                  (9600)
#define BT_UART_IBRD_32M_9600                                               (208)
#define BT_UART_FBRD_32M_9600                                                (21)

/* DMA CH0 用于 UART2 RX */
#define BT_DMA_CHAN_ID                                                        (0)
#define BT_UART_DMA_TRIGGER                                   (DMA_UART2_RX_TRIG)

/* =====================================================================
 *  OLED I2C 引脚 (PA3=SDA, PA4=SCL)
 *  ===================================================================== */
#define OLED_SCL_PORT                                                     GPIOA
#define OLED_SCL_PIN                                              DL_GPIO_PIN_4
#define OLED_SCL_IOMUX                                          (IOMUX_PINCM9)

#define OLED_SDA_PORT                                                     GPIOA
#define OLED_SDA_PIN                                              DL_GPIO_PIN_3
#define OLED_SDA_IOMUX                                          (IOMUX_PINCM8)

/* clang-format on */

/* ---- 系统初始化函数 ---- */
void SYSCFG_DL_init(void);
void SYSCFG_DL_initPower(void);
void SYSCFG_DL_GPIO_init(void);
void SYSCFG_DL_SYSCTL_init(void);
void SYSCFG_DL_PWM_L_init(void);
void SYSCFG_DL_PWM_R_init(void);
void SYSCFG_DL_CTRL_TIMER_init(void);
void SYSCFG_DL_UART_2_init(void);
void SYSCFG_DL_DMA_init(void);
void SYSCFG_DL_SYSTICK_init(void);

/* ---- 全局变量 ---- */
extern volatile uint8_t g_ctrl_tick;
extern volatile int32_t gEncoderCount_L1;
extern volatile int32_t gEncoderCount_L2;

#ifdef __cplusplus
}
#endif

#endif /* ti_msp_dl_config_h */
