#include "OLED.h"
#include "OLEDFONT.h"
#include "ti_msp_dl_config.h"
#include <string.h>
#include <stdlib.h>



/* IOMUX寄存器基址和偏移（MSPM0G3507）*/
#define IOMUX_BASE_ADDR  0x40428000UL
#define PINCM_REG(idx)   (*(volatile uint32_t *)(IOMUX_BASE_ADDR + (idx) * 4))
#define PINCM_OD_BIT     (1 << 8)    /* 开漏模式控制位 */

/* 毫秒级延时函数 */
static void delay_ms(unsigned int ms)
{
    unsigned int i;
    for (i = 0; i < ms; i++) {
        delay_cycles(CPUCLK_FREQ / 1000);  /* 常量参数，每次延时1ms */
    }
}

uint8_t OLED_GRAM[OLED_WIDTH][OLED_PAGES];

/* ========== I2C底层函数 ========== */
#define I2C_DELAY_CNT 50

static void I2C_Delay(void)
{
    delay_cycles(I2C_DELAY_CNT);
}

/* SCL/SDA控制（开漏模式：set=释放(上拉高)，clear=拉低）*/
static void I2C_SCL(uint8_t v)
{
    if (v) DL_GPIO_setPins(OLED_SCL_PORT, OLED_SCL_PIN);
    else   DL_GPIO_clearPins(OLED_SCL_PORT, OLED_SCL_PIN);
}

static void I2C_SDA(uint8_t v)
{
    if (v) DL_GPIO_setPins(OLED_SDA_PORT, OLED_SDA_PIN);
    else   DL_GPIO_clearPins(OLED_SDA_PORT, OLED_SDA_PIN);
}

static void I2C_Start(void)
{
    I2C_SDA(1); I2C_SCL(1); I2C_Delay();
    I2C_SDA(0); I2C_Delay();
    I2C_SCL(0); I2C_Delay();
}

static void I2C_Stop(void)
{
    I2C_SDA(0); I2C_SCL(1); I2C_Delay();
    I2C_SDA(1); I2C_Delay();
}

/* 发送字节，返回ACK状态(0=ACK, 1=NACK) */
static uint8_t I2C_SendByte(uint8_t dat)
{
    uint8_t i, ack;
    for (i = 0; i < 8; i++)
    {
        if (dat & 0x80) I2C_SDA(1); else I2C_SDA(0);
        dat <<= 1; I2C_Delay();
        I2C_SCL(1); I2C_Delay();
        I2C_SCL(0); I2C_Delay();
    }
    /* 第9时钟：开漏模式下释放SDA，从机可拉低ACK */
    I2C_SDA(1); I2C_Delay();
    I2C_SCL(1); I2C_Delay();
    ack = (DL_GPIO_readPins(OLED_SDA_PORT, OLED_SDA_PIN) == 0) ? 0 : 1;
    I2C_SCL(0); I2C_Delay();
    return ack;
}
static void OLED_WriteCmd(uint8_t cmd)
{
    I2C_Start(); I2C_SendByte(0x78);
    I2C_SendByte(0x00); I2C_SendByte(cmd);
    I2C_Stop();
}

static void OLED_WriteData(uint8_t dat)
{
    I2C_Start(); I2C_SendByte(0x78);
    I2C_SendByte(0x40); I2C_SendByte(dat);
    I2C_Stop();
}

/* ========== GPIO初始化（开漏模式） ========== */
static void OLED_GPIO_Init(void)
{
    DL_GPIO_initDigitalOutput(OLED_SCL_IOMUX);
    DL_GPIO_initDigitalOutput(OLED_SDA_IOMUX);

    /* 手动设置IOMUX的OD位，切换为开漏输出 */
    PINCM_REG(OLED_SCL_IOMUX) |= PINCM_OD_BIT;
    PINCM_REG(OLED_SDA_IOMUX) |= PINCM_OD_BIT;

    /* 先设高电平，再使能输出（和 SysConfig 顺序一致）*/
    DL_GPIO_setPins(OLED_SCL_PORT, OLED_SCL_PIN | OLED_SDA_PIN);
    DL_GPIO_enableOutput(OLED_SCL_PORT, OLED_SCL_PIN | OLED_SDA_PIN);
}

/* ========== SSD1306 初始化 ========== */
void OLED_Init(void)
{
    OLED_GPIO_Init();
    delay_ms(100);

    /* 初始化序列 */
    OLED_WriteCmd(0xAE);
    OLED_WriteCmd(0x20); OLED_WriteCmd(0x02);  /* 页寻址 */
    OLED_WriteCmd(0xB0);   /* 页0 */
    OLED_WriteCmd(0x00); OLED_WriteCmd(0x10);  /* 列=0 */
    OLED_WriteCmd(0x40);   /* 起始行0 */
    OLED_WriteCmd(0x81); OLED_WriteCmd(0xCF);  /* 对比度 */
    OLED_WriteCmd(0xA1);   /* 段重映射 */
    OLED_WriteCmd(0xA6);   /* 正常显示 */
    OLED_WriteCmd(0xA8); OLED_WriteCmd(0x3F);  /* 多路复用比 64 */
    OLED_WriteCmd(0xC8);   /* COM扫描方向 */
    OLED_WriteCmd(0xD3); OLED_WriteCmd(0x00);  /* 显示偏移0 */
    OLED_WriteCmd(0xD5); OLED_WriteCmd(0x80);  /* 振荡器 */
    OLED_WriteCmd(0xD9); OLED_WriteCmd(0xF1);  /* 预充电 */
    OLED_WriteCmd(0xDA); OLED_WriteCmd(0x12);  /* COM引脚 */
    OLED_WriteCmd(0xDB); OLED_WriteCmd(0x40);  /* VCOMH */
    OLED_WriteCmd(0x8D); OLED_WriteCmd(0x14);  /* 电荷泵 */
    OLED_WriteCmd(0xA4);   /* 全局显示关闭 */
    OLED_WriteCmd(0xAF);   /* 开启显示 */

    delay_ms(50);
    OLED_Clear();
}

/* ========== 清屏 ========== */
void OLED_Clear(void)
{
    memset(OLED_GRAM, 0x00, sizeof(OLED_GRAM));
    OLED_Refresh();
}

/* ========== 刷新显存到屏幕 ========== */
void OLED_Refresh(void)
{
    uint8_t page, col;
    for(page = 0; page < OLED_PAGES; page++)
    {
        OLED_WriteCmd(0xB0 + page);
        OLED_WriteCmd(0x00);
        OLED_WriteCmd(0x10);
        for(col = 0; col < OLED_WIDTH; col++)
            OLED_WriteData(OLED_GRAM[col][page]);
    }
}

/* ========== 画点 ========== */
void OLED_DrawPoint(uint8_t x, uint8_t y)
{
    if(x >= OLED_WIDTH || y >= OLED_HEIGHT) return;
    OLED_GRAM[x][y / 8] |= (1 << (y % 8));
}

/* ========== 画线 ========== */
void OLED_DrawLine(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, uint8_t color)
{
    int16_t dx = abs((int16_t)x2 - (int16_t)x1);
    int16_t dy = abs((int16_t)y2 - (int16_t)y1);
    int16_t sx = (x1 < x2) ? 1 : -1;
    int16_t sy = (y1 < y2) ? 1 : -1;
    int16_t err = dx - dy;
    int16_t e2;
    while(1)
    {
        if(color) OLED_DrawPoint(x1, y1);
        else if(x1 < OLED_WIDTH && y1 < OLED_HEIGHT)
            OLED_GRAM[x1][y1 / 8] &= ~(1 << (y1 % 8));
        if(x1 == x2 && y1 == y2) break;
        e2 = 2 * err;
        if(e2 > -dy) { err -= dy; x1 += sx; }
        if(e2 < dx)  { err += dx; y1 += sy; }
    }
}

/* ========== 显示字符 (6x8字体) ========== */
void OLED_ShowChar(uint8_t x, uint8_t y, char chr)
{
    uint8_t i, j, temp, index;
    if(x > OLED_WIDTH - 6 || y > OLED_HEIGHT - 8) return;

    /* 先擦除该字符区域，避免残影重叠 */
    for(i = 0; i < 6; i++)
        for(j = 0; j < 8; j++)
            if(x + i < OLED_WIDTH && y + j < OLED_HEIGHT)
                OLED_GRAM[x + i][(y + j) / 8] &= ~(1 << ((y + j) % 8));

    index = (uint8_t)(chr - ' ');
    if(index >= 95) return;
    for(i = 0; i < 6; i++)
    {
        temp = F6x8[index][i];
        for(j = 0; j < 8; j++)
            if(temp & (1 << j)) OLED_DrawPoint(x + i, y + j);
    }
}

/* ========== 显示字符串 ========== */
void OLED_ShowString(uint8_t x, uint8_t y, const char *str)
{
    while(*str)
    {
        OLED_ShowChar(x, y, *str);
        x += 6;
        if(x > OLED_WIDTH - 6) { x = 0; y += 8; }
        str++;
    }
}

/* ========== 显示数字 ========== */
void OLED_ShowNum(uint8_t x, uint8_t y, uint32_t num, uint8_t len)
{
    char buf[12];
    uint8_t i;
    for(i = 0; i < len; i++) { buf[len - 1 - i] = (num % 10) + '0'; num /= 10; }
    buf[len] = '\0';
    OLED_ShowString(x, y, buf);
}