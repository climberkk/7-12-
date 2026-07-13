/**
 * 【实验6-2】DAC递减电压输出实验（改写版）
 * DAC_CH1 (PA4) 输出递减电压: 3.3V → 0V 循环
 *
 * 改写说明：采用递减模式（原版为递增）
 *          初始值4095(3.3V), 每次减248(约0.2V)
 *          用 if(DacValue>=248) 防止u16下溢
 *          步长248 ≈ 4095×0.2/3.3, 每周期约17步
 */

#include "stm32f4xx.h"

typedef unsigned char  u8;
typedef unsigned short u16;
typedef unsigned int   u32;

u16 DacValue = 4095;

GPIO_InitTypeDef GPIO_InitStructure;
DAC_InitTypeDef  DAC_InitType;

void delay_ms(u32 ms)
{
    u32 i, j;
    for(i = 0; i < ms; i++)
        for(j = 0; j < 33800; j++);
}

int main(void)
{
    /* ---- 步骤1: 使能GPIOA和DAC时钟，配置PA4为模拟模式 ---- */
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_DAC, ENABLE);

    GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_4;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AN;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* ---- 步骤2: 初始化DAC通道1 ---- */
    DAC_InitType.DAC_Trigger        = DAC_Trigger_None;
    DAC_InitType.DAC_WaveGeneration = DAC_WaveGeneration_None;
    DAC_InitType.DAC_OutputBuffer   = DAC_OutputBuffer_Disable;
    DAC_Init(DAC_Channel_1, &DAC_InitType);

    DAC_Cmd(DAC_Channel_1, ENABLE);

    /* 初始值4095 → 约3.3V */
    DAC_SetChannel1Data(DAC_Align_12b_R, 4095);

    /* ---- 步骤3: 主循环，递减输出 ---- */
    while(1)
    {
        DAC_SetChannel1Data(DAC_Align_12b_R, DacValue);

        if(DacValue >= 248)
            DacValue -= 248;        // 递减约0.2V
        else
            DacValue = 4095;        // 降到最低后回到3.3V

        delay_ms(1000);             // 每秒一步
    }
}
