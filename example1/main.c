/**
 * ============================================================
 *  HOST main.c  —  遥控器: 三按钮 → 蓝牙
 * ============================================================
 *
 *  BTN1(PA28) 按住 → 发 '1'  |  松开 → 发 '0'
 *  BTN2(PA2)  按住 → 发 '2'  |  松开 → 发 '0'
 *  BTN3(PA31) 按住 → 发 '3'  |  松开 → 发 '0'
 *
 *  状态变化时才发送 (不重复), 消抖 ~30ms.
 *  5ms 控制节拍 (TIMG12), 优先级 BTN1 > BTN2 > BTN3.
 */

#include "ti_msp_dl_config.h"
#include "delay.h"
#include "bluetooth_HOST/bluetooth_HOST.h"

#define DEBOUNCE_TICKS  6   /* 30ms */

/* ---- 读取三个按钮 (低电平=按下) ---- */
static int ReadButtons(void)
{
    int b1 = (DL_GPIO_readPins(BTN1_PORT, BTN1_PIN) == 0);
    int b2 = (DL_GPIO_readPins(BTN2_PORT, BTN2_PIN) == 0);
    int b3 = (DL_GPIO_readPins(BTN3_PORT, BTN3_PIN) == 0);

    if (b1) return 1;
    if (b2) return 2;
    if (b3) return 3;
    return 0;
}

/* ============================================================
 *  main
 * ============================================================ */

int main(void)
{
    int last_btn   = 0;
    int stable_btn = 0;
    int stable_cnt = 0;

    SYSCFG_DL_init();
    delay_ms(10);
    Bluetooth_Host_Init();

    /* 上电测试: 延时1秒后连续发5次 '1', 验证蓝牙链路 */
    delay_ms(1000);
    for (int i = 0; i < 5; i++) {
        Bluetooth_Host_SendByte('1');
        delay_ms(100);
    }

    while (1)
    {
        while (!g_ctrl_tick);
        g_ctrl_tick = 0;

        int raw = ReadButtons();

        /* 消抖: 相同状态持续 DEBOUNCE_TICKS 次才确认 */
        if (raw == stable_btn) {
            stable_cnt++;
            if (stable_cnt >= DEBOUNCE_TICKS && stable_btn != last_btn) {
                /* 状态确认变化, 发送 */
                Bluetooth_Host_SendByte((uint8_t)('0' + stable_btn));
                last_btn = stable_btn;
            }
        } else {
            stable_btn = raw;
            stable_cnt = 1;
        }
    }
}
