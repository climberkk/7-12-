/**
 * 【实验5-2】定时器PWM呼吸灯功能实验
 * TIM3_CH2 (PB5) PWM输出, KEY1/KEY2 调节LED亮度
 *
 * PWM: 预分频=84, 周期=499 → 1MHz/500 = 2KHz
 * KEY1(PA0)=增加亮度, KEY2(PC13)=减小亮度
 */

#include "stm32f4xx.h"

typedef unsigned char  u8;
typedef unsigned short u16;
typedef unsigned int   u32;

u16 PWM_Value = 0;

GPIO_InitTypeDef       GPIO_InitStructure;
TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
TIM_OCInitTypeDef       TIM_OCInitStructure;

void delay_ms(u32 ms)
{
    u32 i, j;
    for(i = 0; i < ms; i++)
        for(j = 0; j < 33800; j++);
}

int main(void)
{
    /* ---- 步骤1: 配置KEY1(PA0)和KEY2(PC13)为输入上拉 ---- */
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);

    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN;
    GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;

    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_0;   // KEY1
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_13;  // KEY2
    GPIO_Init(GPIOC, &GPIO_InitStructure);

    /* ---- 步骤2: 初始化TIM3 PWM输出 (PB5) ---- */
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);

    GPIO_PinAFConfig(GPIOB, GPIO_PinSource5, GPIO_AF_TIM3);

    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_5;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    /* ---- 步骤3: 配置TIM3时基 ---- */
    TIM_TimeBaseStructure.TIM_Prescaler   = 84;                  // 1MHz计数
    TIM_TimeBaseStructure.TIM_Period      = 500 - 1;             // PWM=2KHz
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM3, &TIM_TimeBaseStructure);

    /* ---- 步骤4: 配置PWM模式 ---- */
    TIM_OCInitStructure.TIM_OCMode      = TIM_OCMode_PWM1;
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStructure.TIM_OCPolarity  = TIM_OCPolarity_Low;
    TIM_OC2Init(TIM3, &TIM_OCInitStructure);

    TIM_OC2PreloadConfig(TIM3, TIM_OCPreload_Enable);
    TIM_ARRPreloadConfig(TIM3, ENABLE);
    TIM_Cmd(TIM3, ENABLE);

    /* ---- 步骤5: 测试四种占空比 ---- */
    TIM_SetCompare2(TIM3, 499);
    delay_ms(500);
    TIM_SetCompare2(TIM3, 300);
    delay_ms(500);
    TIM_SetCompare2(TIM3, 100);
    delay_ms(500);
    TIM_SetCompare2(TIM3, 0);

    /* ---- 步骤6: 按键检测与亮度调节 ---- */
    while(1)
    {
        if(0 == GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0))   // KEY1
        {
            if(PWM_Value < 500)
            {
                PWM_Value++;
                TIM_SetCompare2(TIM3, PWM_Value);
            }
        }
        else if(0 == GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_13))  // KEY2
        {
            if(PWM_Value > 0)
            {
                PWM_Value--;
                TIM_SetCompare2(TIM3, PWM_Value);
            }
        }

        delay_ms(20);   // 20ms检测间隔，约10秒走完全程
    }
}
