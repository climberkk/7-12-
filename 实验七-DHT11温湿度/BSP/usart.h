/**
 * 【实验七】UART2 调试串口 — 接口头文件
 * 波特率可配置，用于 printf 重定向输出温湿度数据
 */

#ifndef __USART_H__
#define __USART_H__

#include "stm32f4xx.h"

void UART2_Init(u32 bound);

#endif /* __USART_H__ */
