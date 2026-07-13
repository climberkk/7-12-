/**
 * 【实验5-1】时钟配置和定时器一般定时实验
 * TIM3溢出中断控制LED1闪烁
 *
 * 溢出时间: (4999+1) × (8400) / 84MHz = 0.5秒
 * LED周期: 亮0.5s + 灭0.5s = 1.0秒
 */

#include "stm32f4xx.h"

typedef unsigned char  u8;
typedef unsigned short u16;
typedef unsigned int   u32;

/* ———— 初始化结构体 ———— */
GPIO_InitTypeDef       GPIO_InitStructure;
TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
NVIC_InitTypeDef        NVIC_InitStructure;

int main(void)
{
    /* ---- 步骤2: 初始化LED1 (PB5) ---- */
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_5;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_SetBits(GPIOB, GPIO_Pin_5);
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    /* ---- 步骤3: 初始化TIM3 ---- */
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);

    TIM_TimeBaseInitStructure.TIM_Period    = 4999;
    TIM_TimeBaseInitStructure.TIM_Prescaler = 8400;
    TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM3, &TIM_TimeBaseInitStructure);

    TIM_ClearFlag(TIM3, TIM_FLAG_Update);
    TIM_ITConfig(TIM3, TIM_IT_Update, ENABLE);

    /* ---- 步骤4: 配置NVIC ---- */
    NVIC_InitStructure.NVIC_IRQChannel                   = TIM3_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority  = 0x01;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority         = 0x03;
    NVIC_InitStructure.NVIC_IRQChannelCmd                 = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    /* ---- 步骤5: 启动定时器 ---- */
    TIM_Cmd(TIM3, ENABLE);

    /* 主循环无内容，LED闪烁完全由中断驱动 */
    while(1)
    {
    }
}

/* ———— 步骤6: TIM3中断服务函数 ———— */
void TIM3_IRQHandler(void)
{
    static u8 i;

    if(TIM_GetITStatus(TIM3, TIM_IT_Update) == SET)
    {
        if(i)
        {
            i = 0;
            GPIO_ResetBits(GPIOB, GPIO_Pin_5);  // 点亮LED1
        }
        else
        {
            i = 1;
            GPIO_SetBits(GPIOB, GPIO_Pin_5);    // 熄灭LED1
        }
    }

    TIM_ClearITPendingBit(TIM3, TIM_IT_Update);
}
