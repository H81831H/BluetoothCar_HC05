#ifndef __BSP_ENCONDER_H_
#define __BSP_ENCONDER_H_

#include "ti_msp_dl_config.h"

/* 编码器脉冲计数器（GPIO 中断驱动，软件正交解码）*/
extern volatile int32_t gEncoderCount_L1;  /* 编码器1 累计脉冲 */
extern volatile int32_t gEncoderCount_L2;  /* 编码器2 累计脉冲 */

#endif
