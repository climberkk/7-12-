/**
 * 【实验6-1】ADC电位器控制LED闪烁频率（改写版）
 * ADC1_CH11 (PC1) 读取电位器 → 延时映射 → GPIO翻转LED
 *
 * 改写说明：去除PWM配置，LED1改为普通GPIO推挽输出
 *          ADC值映射为延时时间控制闪烁频率，不使用TIM3
 * 映射: Delay = 100 + ADC×1900/4095 → 100ms~2000ms
 */

#include "stm32f4xx.h"

typedef unsigned char  u8;
typedef unsigned short u16;
typedef unsigned int   u32;

u16 Adc;
u16 Delay_Time;

GPIO_InitTypeDef       GPIO_InitStructure;
ADC_InitTypeDef         ADC_InitStructure;
ADC_CommonInitTypeDef   ADC_CommonInitStructure;

void delay_ms(u32 ms)
{
    u32 i, j;
    for(i = 0; i < ms; i++)
        for(j = 0; j < 33800; j++);
}

/* ———— ADC单次转换 ———— */
uint16_t Get_Adc(u8 ch)
{
    ADC_RegularChannelConfig(ADC1, ch, 1, ADC_SampleTime_480Cycles);
    ADC_SoftwareStartConv(ADC1);
    while(!ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC));
    return ADC_GetConversionValue(ADC1);
}

/* ———— ADC多次采样取平均 ———— */
uint16_t Get_Adc_Average(u8 ch, u8 times)
{
    u32 temp_val = 0;
    u8 i;

    for(i = 0; i < times; i++)
    {
        temp_val += Get_Adc(ch);
        delay_ms(5);
    }

    return (u16)(temp_val / times);
}

int main(void)
{
    /* ---- 步骤1: 初始化LED1 GPIO (PB5)，普通推挽输出 ---- */
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_5;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_SetBits(GPIOB, GPIO_Pin_5);
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    /* ---- 步骤2: 初始化ADC1 (PC1) ---- */
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);

    GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_1;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AN;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_Init(GPIOC, &GPIO_InitStructure);

    /* ADC复位 */
    RCC_APB2PeriphResetCmd(RCC_APB2Periph_ADC1, ENABLE);
    RCC_APB2PeriphResetCmd(RCC_APB2Periph_ADC1, DISABLE);

    /* ADC Common: 独立模式, 5采样间隔, 无DMA, 6分频(14MHz) */
    ADC_CommonInitStructure.ADC_Mode             = ADC_Mode_Independent;
    ADC_CommonInitStructure.ADC_TwoSamplingDelay = ADC_TwoSamplingDelay_5Cycles;
    ADC_CommonInitStructure.ADC_DMAAccessMode    = ADC_DMAAccessMode_Disabled;
    ADC_CommonInitStructure.ADC_Prescaler         = ADC_Prescaler_Div6;
    ADC_CommonInit(&ADC_CommonInitStructure);

    /* ADC1: 12bit, 非扫描, 非连续, 无触发, 右对齐 */
    ADC_InitStructure.ADC_Resolution          = ADC_Resolution_12b;
    ADC_InitStructure.ADC_ScanConvMode        = DISABLE;
    ADC_InitStructure.ADC_ContinuousConvMode  = DISABLE;
    ADC_InitStructure.ADC_ExternalTrigConvEdge = ADC_ExternalTrigConvEdge_None;
    ADC_InitStructure.ADC_DataAlign           = ADC_DataAlign_Right;
    ADC_InitStructure.ADC_NbrOfConversion     = 1;
    ADC_Init(ADC1, &ADC_InitStructure);

    ADC_Cmd(ADC1, ENABLE);

    /* ---- 步骤5: 主循环，ADC→延时映射→GPIO翻转 ---- */
    while(1)
    {
        Adc = Get_Adc_Average(ADC_Channel_11, 10);
        Delay_Time = 100 + (u16)((u32)Adc * 1900 / 4095);

        GPIO_ResetBits(GPIOB, GPIO_Pin_5);
        delay_ms(Delay_Time);
        GPIO_SetBits(GPIOB, GPIO_Pin_5);
        delay_ms(Delay_Time);
    }
}
