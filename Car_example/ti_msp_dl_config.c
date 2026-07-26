/*
 *  ============ ti_msp_dl_config.c =============
 *  MSPM0G350X 外围初始化 —— 循迹小车版 (TB6612)
 */

#include "ti_msp_dl_config.h"

/* =====================================================================
 *  SYSCFG_DL_init - 总初始化入口
 *  ===================================================================== */
SYSCONFIG_WEAK void SYSCFG_DL_init(void)
{
    SYSCFG_DL_initPower();
    SYSCFG_DL_GPIO_init();
    SYSCFG_DL_SYSCTL_init();
    SYSCFG_DL_PWM_L_init();   /* 左轮 TIMA1 */
    SYSCFG_DL_PWM_R_init();   /* 右轮 TIMG6 */
    SYSCFG_DL_CTRL_TIMER_init();

    /* 使能编码器 GPIO 中断 (GPIOA + GPIOB) */
    NVIC_EnableIRQ(GPIOA_INT_IRQN);
    NVIC_EnableIRQ(GPIOB_INT_IRQN);
}

/* =====================================================================
 *  SYSCFG_DL_initPower - 时钟/电源初始化
 *  ===================================================================== */
SYSCONFIG_WEAK void SYSCFG_DL_initPower(void)
{
    DL_GPIO_reset(GPIOA);
    DL_GPIO_reset(GPIOB);
    DL_TimerA_reset(PWM_L_INST);
    DL_TimerG_reset(PWM_R_INST);
    DL_TimerG_reset(CTRL_TIMER_INST);

    DL_GPIO_enablePower(GPIOA);
    DL_GPIO_enablePower(GPIOB);
    DL_TimerA_enablePower(PWM_L_INST);
    DL_TimerG_enablePower(PWM_R_INST);
    DL_TimerG_enablePower(CTRL_TIMER_INST);

    delay_cycles(POWER_STARTUP_DELAY);
}

/* =====================================================================
 *  SYSCFG_DL_GPIO_init - GPIO 引脚功能配置
 *  ===================================================================== */
SYSCONFIG_WEAK void SYSCFG_DL_GPIO_init(void)
{
    /* ---- TB6612 方向引脚 (推挽输出) ---- */
    DL_GPIO_initDigitalOutput(GPIO_AIN1_IOMUX);   /* AIN1 → PA13 */
    DL_GPIO_enableOutput(GPIO_AIN1_PORT, GPIO_AIN1_PIN);

    DL_GPIO_initDigitalOutput(GPIO_AIN2_IOMUX);   /* AIN2 → PA12 */
    DL_GPIO_enableOutput(GPIO_AIN2_PORT, GPIO_AIN2_PIN);

    DL_GPIO_initDigitalOutput(GPIO_BIN1_IOMUX);   /* BIN1 → PB17 */
    DL_GPIO_enableOutput(GPIO_BIN1_PORT, GPIO_BIN1_PIN);

    DL_GPIO_initDigitalOutput(GPIO_BIN2_IOMUX);   /* BIN2 → PA17 */
    DL_GPIO_enableOutput(GPIO_BIN2_PORT, GPIO_BIN2_PIN);

    /* 初始状态: 全低 → 电机制动 */
    DL_GPIO_clearPins(GPIO_AIN1_PORT, GPIO_AIN1_PIN);
    DL_GPIO_clearPins(GPIO_AIN2_PORT, GPIO_AIN2_PIN);
    DL_GPIO_clearPins(GPIO_BIN1_PORT, GPIO_BIN1_PIN);
    DL_GPIO_clearPins(GPIO_BIN2_PORT, GPIO_BIN2_PIN);

    /* ---- TB6612 PWM 引脚 (外设输出) ---- */
    DL_GPIO_initPeripheralOutputFunction(GPIO_PWM_A_IOMUX, GPIO_PWM_A_IOMUX_FUNC);
    DL_GPIO_enableOutput(GPIO_PWM_A_PORT, GPIO_PWM_A_PIN);

    DL_GPIO_initPeripheralOutputFunction(GPIO_PWM_B_IOMUX, GPIO_PWM_B_IOMUX_FUNC);
    DL_GPIO_enableOutput(GPIO_PWM_B_PORT, GPIO_PWM_B_PIN);

    /* ---- 灰度传感器 - AD0/AD1/AD2 推挽输出 ---- */
    DL_GPIO_initDigitalOutput(GRAY_AD0_IOMUX);
    DL_GPIO_initDigitalOutput(GRAY_AD1_IOMUX);
    DL_GPIO_initDigitalOutput(GRAY_AD2_IOMUX);

    DL_GPIO_enableOutput(GRAY_AD0_PORT, GRAY_AD0_PIN);
    DL_GPIO_enableOutput(GRAY_AD1_PORT, GRAY_AD1_PIN);
    DL_GPIO_enableOutput(GRAY_AD2_PORT, GRAY_AD2_PIN);

    DL_GPIO_clearPins(GRAY_AD0_PORT, GRAY_AD0_PIN);
    DL_GPIO_clearPins(GRAY_AD1_PORT, GRAY_AD1_PIN);
    DL_GPIO_clearPins(GRAY_AD2_PORT, GRAY_AD2_PIN);

    /* ---- 灰度传感器 - OUT 浮空输入 ---- */
    DL_GPIO_initDigitalInput(GRAY_OUT_IOMUX);

    /* ---- 编码器 A (左轮) - GPIO 输入 + 中断: PA26=A相, PA25=B相 ---- */
    DL_GPIO_initDigitalInput(ENC_A_A_IOMUX);
    DL_GPIO_initDigitalInput(ENC_A_B_IOMUX);

    DL_GPIO_setUpperPinsPolarity(GPIOA,
        DL_GPIO_PIN_25_EDGE_RISE | DL_GPIO_PIN_26_EDGE_RISE);
    DL_GPIO_clearInterruptStatus(GPIOA,
        ENC_A_A_PIN | ENC_A_B_PIN);
    DL_GPIO_enableInterrupt(GPIOA,
        ENC_A_A_PIN | ENC_A_B_PIN);

    /* ---- 编码器 B (右轮) - GPIO 输入 + 中断: PB24=A相, PB20=B相 ---- */
    DL_GPIO_initDigitalInput(ENC_B_A_IOMUX);
    DL_GPIO_initDigitalInput(ENC_B_B_IOMUX);

    DL_GPIO_setUpperPinsPolarity(GPIOB,
        DL_GPIO_PIN_20_EDGE_RISE | DL_GPIO_PIN_24_EDGE_RISE);
    DL_GPIO_clearInterruptStatus(GPIOB,
        ENC_B_A_PIN | ENC_B_B_PIN);
    DL_GPIO_enableInterrupt(GPIOB,
        ENC_B_A_PIN | ENC_B_B_PIN);
}

/* =====================================================================
 *  SYSCFG_DL_SYSCTL_init - 系统控制初始化
 *  ===================================================================== */
SYSCONFIG_WEAK void SYSCFG_DL_SYSCTL_init(void)
{
    DL_SYSCTL_setBORThreshold(DL_SYSCTL_BOR_THRESHOLD_LEVEL_0);
    DL_SYSCTL_setSYSOSCFreq(DL_SYSCTL_SYSOSC_FREQ_BASE);
    DL_SYSCTL_disableHFXT();
    DL_SYSCTL_disableSYSPLL();
    DL_SYSCTL_setULPCLKDivider(DL_SYSCTL_ULPCLK_DIV_1);
    DL_SYSCTL_setMCLKDivider(DL_SYSCTL_MCLK_DIVIDER_DISABLE);
}

/* =====================================================================
 *  SYSCFG_DL_PWM_L_init - 左轮 PWM (TIMA1, 20kHz, PB2=CCP0)
 *  ===================================================================== */
static const DL_TimerA_ClockConfig gPWML_ClockConfig = {
    .clockSel    = DL_TIMER_CLOCK_BUSCLK,
    .divideRatio = DL_TIMER_CLOCK_DIVIDE_1,
    .prescale    = 0U
};

static const DL_TimerA_PWMConfig gPWML_Config = {
    .pwmMode    = DL_TIMER_PWM_MODE_EDGE_ALIGN,
    .period     = PWM_PERIOD,
    .isTimerWithFourCC = false,
    .startTimer = DL_TIMER_STOP,
};

SYSCONFIG_WEAK void SYSCFG_DL_PWM_L_init(void)
{
    DL_TimerA_setClockConfig(PWM_L_INST,
        (DL_TimerA_ClockConfig *)&gPWML_ClockConfig);

    DL_TimerA_initPWMMode(PWM_L_INST,
        (DL_TimerA_PWMConfig *)&gPWML_Config);

    DL_TimerA_setCaptureCompareValue(PWM_L_INST, 0, DL_TIMER_CC_0_INDEX);
    DL_TimerA_setCaptureCompareOutCtl(PWM_L_INST,
        DL_TIMER_CC_OCTL_INIT_VAL_LOW,
        DL_TIMER_CC_OCTL_INV_OUT_ENABLED,
        DL_TIMER_CC_OCTL_SRC_FUNCVAL,
        DL_TIMER_CC_0_INDEX);

    DL_TimerA_enableClock(PWM_L_INST);
    DL_TimerA_setCCPDirection(PWM_L_INST, DL_TIMER_CC0_OUTPUT);
}

/* =====================================================================
 *  SYSCFG_DL_PWM_R_init - 右轮 PWM (TIMG6, 20kHz, PB3=CCP1)
 *  ===================================================================== */
static const DL_TimerG_ClockConfig gPWMR_ClockConfig = {
    .clockSel    = DL_TIMER_CLOCK_BUSCLK,
    .divideRatio = DL_TIMER_CLOCK_DIVIDE_1,
    .prescale    = 0U
};

static const DL_TimerG_PWMConfig gPWMR_Config = {
    .pwmMode    = DL_TIMER_PWM_MODE_EDGE_ALIGN,
    .period     = PWM_PERIOD,
    .startTimer = DL_TIMER_STOP,
};

SYSCONFIG_WEAK void SYSCFG_DL_PWM_R_init(void)
{
    DL_TimerG_setClockConfig(PWM_R_INST,
        (DL_TimerG_ClockConfig *)&gPWMR_ClockConfig);

    DL_TimerG_initPWMMode(PWM_R_INST,
        (DL_TimerG_PWMConfig *)&gPWMR_Config);

    DL_TimerG_setCaptureCompareValue(PWM_R_INST, 0, DL_TIMER_CC_1_INDEX);
    DL_TimerG_setCaptureCompareOutCtl(PWM_R_INST,
        DL_TIMER_CC_OCTL_INIT_VAL_LOW,
        DL_TIMER_CC_OCTL_INV_OUT_ENABLED,
        DL_TIMER_CC_OCTL_SRC_FUNCVAL,
        DL_TIMERG_CAPTURE_COMPARE_1_INDEX);

    DL_TimerG_enableClock(PWM_R_INST);
    DL_TimerG_setCCPDirection(PWM_R_INST, DL_TIMER_CC1_OUTPUT);
}

/* =====================================================================
 *  控制周期定时器 - TIMG12 200Hz (5ms)
 *  ===================================================================== */
volatile uint8_t g_ctrl_tick = 0;

SYSCONFIG_WEAK void SYSCFG_DL_CTRL_TIMER_init(void)
{
    static const DL_TimerG_ClockConfig ctrlClockCfg = {
        .clockSel    = DL_TIMER_CLOCK_BUSCLK,
        .divideRatio = DL_TIMER_CLOCK_DIVIDE_1,
        .prescale    = 159U
    };
    DL_TimerG_setClockConfig(CTRL_TIMER_INST,
        (DL_TimerG_ClockConfig *)&ctrlClockCfg);

    DL_Timer_TimerConfig timerCfg = {
        .timerMode    = DL_TIMER_TIMER_MODE_PERIODIC,
        .period       = 999,
        .startTimer   = DL_TIMER_START,
        .genIntermInt = DL_TIMER_INTERM_INT_DISABLED,
        .counterVal   = 0
    };
    DL_Timer_initTimerMode(CTRL_TIMER_INST, &timerCfg);

    DL_TimerG_enableInterrupt(CTRL_TIMER_INST, DL_TIMER_INTERRUPT_ZERO_EVENT);
    DL_TimerG_enableClock(CTRL_TIMER_INST);
    NVIC_EnableIRQ(CTRL_TIMER_INT_IRQN);
}

void CTRL_TIMER_IRQHandler(void)
{
    DL_TimerG_clearInterruptStatus(CTRL_TIMER_INST,
        DL_TIMER_INTERRUPT_ZERO_EVENT);
    g_ctrl_tick = 1;
}
