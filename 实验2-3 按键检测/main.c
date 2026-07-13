#include "stm32f4xx.h"

GPIO_InitTypeDef GPIO_InitStructure;
uint8_t key1, key2, key3, key4;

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
    // 按键初始化（PA0, PC13, PC6, PC7 上拉输入）
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA | RCC_AHB1Periph_GPIOC, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_0;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_13 | GPIO_Pin_6 | GPIO_Pin_7;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;
    GPIO_Init(GPIOC, &GPIO_InitStructure);

    // LED初始化
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_5 | GPIO_Pin_0 | GPIO_Pin_1;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_25MHz;
    GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;

    GPIO_SetBits(GPIOB, GPIO_Pin_5 | GPIO_Pin_0 | GPIO_Pin_1);
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    while (1)
    {
        // 第一次读取四个按键
        key1 = GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0);
        key2 = GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_13);
        key3 = GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_6);
        key4 = GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_7);

        if (key1 == 0 || key2 == 0 || key3 == 0 || key4 == 0)
        {
            delay_ms(20);  // 消抖动

            key1 = GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0);
            key2 = GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_13);
            key3 = GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_6);
            key4 = GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_7);

            // 扩展：等待按键释放再执行
            uint8_t pressed = 0;
            if (key1 == 0)      pressed = 1;
            else if (key2 == 0) pressed = 2;
            else if (key3 == 0) pressed = 3;
            else if (key4 == 0) pressed = 4;

            if (pressed)
            {
                uint16_t pin;
                GPIO_TypeDef* port;

                if (pressed == 1)      { port = GPIOA; pin = GPIO_Pin_0; }
                else if (pressed == 2) { port = GPIOC; pin = GPIO_Pin_13; }
                else if (pressed == 3) { port = GPIOC; pin = GPIO_Pin_6; }
                else                   { port = GPIOC; pin = GPIO_Pin_7; }

                while (GPIO_ReadInputDataBit(port, pin) == 0);

                if (pressed == 1)
                    GPIO_ResetBits(GPIOB, GPIO_Pin_5);
                else if (pressed == 2)
                    GPIO_ResetBits(GPIOB, GPIO_Pin_0);
                else if (pressed == 3)
                    GPIO_ResetBits(GPIOB, GPIO_Pin_1);
                else
                {
                    GPIO_SetBits(GPIOB, GPIO_Pin_5);
                    GPIO_SetBits(GPIOB, GPIO_Pin_0);
                    GPIO_SetBits(GPIOB, GPIO_Pin_1);
                }
            }
        }
    }
}
