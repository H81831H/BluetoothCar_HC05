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
    SYSCFG_DL_UART_2_init();  /* HC-05 蓝牙 (PB15/PB16) */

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
    DL_UART_Main_reset(BT_UART);

    DL_GPIO_enablePower(GPIOA);
    DL_GPIO_enablePower(GPIOB);
    DL_TimerA_enablePower(PWM_L_INST);
    DL_TimerG_enablePower(PWM_R_INST);
    DL_TimerG_enablePower(CTRL_TIMER_INST);
    DL_UART_Main_enablePower(BT_UART);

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

    /* ---- HC-05 蓝牙 UART2 (PB15=TX, PB16=RX) ---- */
    DL_GPIO_initPeripheralOutputFunction(
        GPIO_BT_UART_IOMUX_TX, GPIO_BT_UART_IOMUX_TX_FUNC);
    DL_GPIO_initPeripheralInputFunction(
        GPIO_BT_UART_IOMUX_RX, GPIO_BT_UART_IOMUX_RX_FUNC);

    /* ---- 外接按钮 BTN1(PA28), BTN2(PA2), BTN3(PA31) 内部上拉, 按下=低 ---- */
    DL_GPIO_initDigitalInputFeatures(BTN1_IOMUX,
        DL_GPIO_INVERSION_DISABLE, DL_GPIO_RESISTOR_PULL_UP,
        DL_GPIO_HYSTERESIS_DISABLE, DL_GPIO_WAKEUP_DISABLE);

    DL_GPIO_initDigitalInputFeatures(BTN2_IOMUX,
        DL_GPIO_INVERSION_DISABLE, DL_GPIO_RESISTOR_PULL_UP,
        DL_GPIO_HYSTERESIS_DISABLE, DL_GPIO_WAKEUP_DISABLE);

    DL_GPIO_initDigitalInputFeatures(BTN3_IOMUX,
        DL_GPIO_INVERSION_DISABLE, DL_GPIO_RESISTOR_PULL_UP,
        DL_GPIO_HYSTERESIS_DISABLE, DL_GPIO_WAKEUP_DISABLE);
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

/* =====================================================================
 *  SYSCFG_DL_UART_2_init - HC-05 蓝牙 UART2 (PB15=TX, PB16=RX) @9600
 *  ===================================================================== */
static const DL_UART_Main_ClockConfig gBT_UART_ClockConfig = {
    .clockSel    = DL_UART_MAIN_CLOCK_BUSCLK,
    .divideRatio = DL_UART_MAIN_CLOCK_DIVIDE_RATIO_1
};

static const DL_UART_Main_Config gBT_UART_Config = {
    .mode        = DL_UART_MAIN_MODE_NORMAL,
    .direction   = DL_UART_MAIN_DIRECTION_TX_RX,
    .flowControl = DL_UART_MAIN_FLOW_CONTROL_NONE,
    .parity      = DL_UART_MAIN_PARITY_NONE,
    .wordLength  = DL_UART_MAIN_WORD_LENGTH_8_BITS,
    .stopBits    = DL_UART_MAIN_STOP_BITS_ONE
};

SYSCONFIG_WEAK void SYSCFG_DL_UART_2_init(void)
{
    DL_UART_Main_setClockConfig(BT_UART,
        (DL_UART_Main_ClockConfig *)&gBT_UART_ClockConfig);

    DL_UART_Main_init(BT_UART,
        (DL_UART_Main_Config *)&gBT_UART_Config);

    /* 9600 baud @ 32MHz BUSCLK, 16x oversampling */
    DL_UART_Main_setOversampling(BT_UART, DL_UART_OVERSAMPLING_RATE_16X);
    DL_UART_Main_setBaudRateDivisor(BT_UART,
        BT_UART_IBRD_32M_9600, BT_UART_FBRD_32M_9600);

    DL_UART_Main_enable(BT_UART);
}
