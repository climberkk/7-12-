#include "stm32f4xx.h"

GPIO_InitTypeDef GPIO_InitStructure;

// 延时函数
void delay_us(uint16_t nus)
{
    uint16_t i;
    while (nus--)
    {
        i = 31;
        while (i--);
    }
}

void delay_ms(uint16_t nms)
{
    uint16_t i;
    while (nms--)
    {
        i = 33800;
        while (i--);
    }
}

int main(void)
{
    // LED初始化
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_5 | GPIO_Pin_0 | GPIO_Pin_1;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_25MHz;
    GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;

    GPIO_SetBits(GPIOB, GPIO_Pin_5 | GPIO_Pin_0 | GPIO_Pin_1);
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    // 蜂鸣器初始化
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_8;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_25MHz;
    GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;

    GPIO_SetBits(GPIOA, GPIO_Pin_8);
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    while (1)
    {
        // LED闪烁：LED1亮500ms，灭500ms
        GPIO_ResetBits(GPIOB, GPIO_Pin_5);
        delay_ms(500);
        GPIO_SetBits(GPIOB, GPIO_Pin_5);
        delay_ms(500);

        // 流水灯：从左到右（LED1 → LED2 → LED3）
        GPIO_ResetBits(GPIOB, GPIO_Pin_5);
        GPIO_SetBits(GPIOB, GPIO_Pin_0 | GPIO_Pin_1);
        delay_ms(500);

        GPIO_ResetBits(GPIOB, GPIO_Pin_0);
        GPIO_SetBits(GPIOB, GPIO_Pin_5 | GPIO_Pin_1);
        delay_ms(500);

        GPIO_ResetBits(GPIOB, GPIO_Pin_1);
        GPIO_SetBits(GPIOB, GPIO_Pin_5 | GPIO_Pin_0);
        delay_ms(500);

        // 扩展：向左流水灯（LED3 → LED2 → LED1），LED1亮时蜂鸣器响
        GPIO_ResetBits(GPIOB, GPIO_Pin_1);
        GPIO_SetBits(GPIOB, GPIO_Pin_5 | GPIO_Pin_0);
        GPIO_SetBits(GPIOA, GPIO_Pin_8);
        delay_ms(500);

        GPIO_ResetBits(GPIOB, GPIO_Pin_0);
        GPIO_SetBits(GPIOB, GPIO_Pin_5 | GPIO_Pin_1);
        GPIO_SetBits(GPIOA, GPIO_Pin_8);
        delay_ms(500);

        GPIO_ResetBits(GPIOB, GPIO_Pin_5);
        GPIO_SetBits(GPIOB, GPIO_Pin_0 | GPIO_Pin_1);
        GPIO_ResetBits(GPIOA, GPIO_Pin_8);
        delay_ms(500);
    }
}
