/**
 * 【实验七】DHT11 温湿度传感器 — 对外接口头文件
 * 单总线数字温湿度传感器驱动
 *
 * 数据格式（40bit，高位先出）：
 *   8bit 湿度整数 + 8bit 湿度小数 + 8bit 温度整数
 * + 8bit 温度小数   + 8bit 校验和
 *   校验和 = 前4字节之和（低8位）
 */

#ifndef __DHT11_H__
#define __DHT11_H__

#include "stm32f4xx.h"

/* ———— DHT11 数据结构体 ———— */
typedef struct {
    uint8_t humi_int;   // 湿度整数部分
    uint8_t humi_deci;  // 湿度小数部分
    uint8_t temp_int;   // 温度整数部分
    uint8_t temp_deci;  // 温度小数部分
    uint8_t check_sum;  // 校验和
} DHT11_Data;

/* ———— 对外接口 ———— */
void   DHT11_Init(void);
int8_t DHT11_ReadData(DHT11_Data *pData);

#endif /* __DHT11_H__ */
