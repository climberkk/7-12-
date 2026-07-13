/**
 * 【实验七】DHT11 温湿度传感器 — 测试主程序
 *
 * 功能：每 10 秒读取一次 DHT11 温湿度数据，通过串口打印
 *
 * 硬件连接（AU100 开发板）：
 *   DHT11 DATA → GPIOE_Pin_6
 *   UART2  TX   → PA2（CH340 → PC 串口助手）
 *   UART2  RX   → PA3
 *
 * 使用方法：
 *   1. 用 USB Type-C 线连接 CH340 口到 PC
 *   2. 打开串口助手（QCOM_V1.6），波特率 115200，8N1
 *   3. 编译下载，观察温湿度输出
 *   4. 用手捏住 DHT11 → 温度升高，放开 → 逐渐恢复
 */

#include <stdio.h>
#include "stm32f4xx.h"
#include "dht11.h"
#include "usart.h"
#include "delay.h"

int main(void)
{
    DHT11_Data Data;   // 存放温湿度数据的结构体

    /* ---- 1. 初始化调试串口 UART2（115200 bps） ---- */
    UART2_Init(115200);

    /* ---- 2. 初始化 DHT11 ---- */
    DHT11_Init();

    /* ---- 3. 打印初始化成功信息 ---- */
    printf("DHT11 Init OK\r\n");

    /* ---- 4. 等待 DHT11 稳定（上电后需 1s） ---- */
    delay_ms(1000);

    /* ---- 5. 主循环：每 10 秒读一次并打印 ---- */
    while(1)
    {
        if(DHT11_ReadData(&Data) == 0)
        {
            /* 读取成功：输出温湿度 */
            printf("HUMI:%d.%d  TEMP:%d.%d\r\n",
                   Data.humi_int, Data.humi_deci,
                   Data.temp_int, Data.temp_deci);
        }
        else
        {
            /* 读取失败：输出错误信息 */
            printf("Read DHT11 ERROR!\r\n");
        }

        delay_ms(10000);   // 每隔 10 秒读取一次
    }
}
