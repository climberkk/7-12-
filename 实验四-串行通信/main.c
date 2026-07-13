/**
 * 【实验4-1】串行通信
 * STM32F407 USART2 + CH340 串口帧通信
 * 中断接收 \r\n 帧，解析 BEEP/LED1/LED2/LED3 指令
 */

#include "stm32f4xx.h"

typedef unsigned char  u8;
typedef unsigned short u16;
typedef unsigned int   u32;

/* ———— 指令字符宏 ———— */
#define B 'B'
#define E 'E'
#define P 'P'
#define L 'L'
#define D 'D'

/* ———— 全局变量 ———— */
u8  OD_Flag       = 0;
u8  Rx_Frame_Flag = 0;
u8  Rx_Buf[64];
u8  Rx_Con        = 0;
u8  Rx_Len        = 0;
u8  Error         = 0;

GPIO_InitTypeDef   GPIO_InitStructure;
USART_InitTypeDef  USART_InitStructure;
NVIC_InitTypeDef   NVIC_InitStructure;

/* ———— 函数声明 ———— */
void USART2_Send_Frame(u8 *data, u8 len);
void delay_ms(u32 ms);
void delay_us(u32 us);

/* ———— 主函数 ———— */
int main(void)
{
    /* ---- 步骤2: 初始化LED1~3（PB5/PB0/PB1）和蜂鸣器（PA8）---- */
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_5 | GPIO_Pin_0 | GPIO_Pin_1;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_SetBits(GPIOB, GPIO_Pin_5 | GPIO_Pin_0 | GPIO_Pin_1);
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_8;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_SetBits(GPIOA, GPIO_Pin_8);
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* ---- 步骤3: 初始化USART2 ---- */
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);

    GPIO_PinAFConfig(GPIOA, GPIO_PinSource2, GPIO_AF_USART2);
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource3, GPIO_AF_USART2);

    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_2 | GPIO_Pin_3;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    USART_InitStructure.USART_BaudRate            = 115200;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART2, &USART_InitStructure);

    USART_Cmd(USART2, ENABLE);
    USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);

    /* ---- 步骤4: 配置NVIC ---- */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_0);

    NVIC_InitStructure.NVIC_IRQChannel                   = USART2_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority  = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority         = 3;
    NVIC_InitStructure.NVIC_IRQChannelCmd                 = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    /* 上电发送测试帧 */
    USART2_Send_Frame((u8 *)"Hello Everyone!\r\n", 16);

    /* ---- 步骤7: 主循环指令解析 ---- */
    while(1)
    {
        if(Rx_Frame_Flag)
        {
            Rx_Frame_Flag = 0;

            if(4 == Rx_Len)
            {
                /* BEEP 指令 */
                if(B == Rx_Buf[0] && E == Rx_Buf[1] &&
                   E == Rx_Buf[2] && P == Rx_Buf[3])
                {
                    GPIO_ResetBits(GPIOA, GPIO_Pin_8);
                    delay_ms(50);
                    GPIO_SetBits(GPIOA, GPIO_Pin_8);
                    USART2_Send_Frame((u8 *)"蜂鸣器\r\n", 8);
                }
                /* LEDx 指令 */
                else if(L == Rx_Buf[0] && E == Rx_Buf[1] && D == Rx_Buf[2])
                {
                    if(1 == Rx_Buf[3])
                    {
                        GPIO_ResetBits(GPIOB, GPIO_Pin_5);   // LED1亮
                        USART2_Send_Frame((u8 *)"LED1\r\n", 6);
                    }
                    else if(2 == Rx_Buf[3])
                    {
                        GPIO_ResetBits(GPIOB, GPIO_Pin_0);   // LED2亮
                        USART2_Send_Frame((u8 *)"LED2\r\n", 6);
                    }
                    else if(3 == Rx_Buf[3])
                    {
                        GPIO_ResetBits(GPIOB, GPIO_Pin_1);   // LED3亮
                        USART2_Send_Frame((u8 *)"LED3\r\n", 6);
                    }
                    else
                        Error = 1;

                    delay_ms(200);
                    GPIO_SetBits(GPIOB, GPIO_Pin_5 | GPIO_Pin_0 | GPIO_Pin_1);
                }
                else
                    Error = 1;
            }
            else
                Error = 1;

            if(Error)
            {
                Error = 0;
                USART2_Send_Frame((u8 *)"指令错误！\r\n", 12);
            }
        }
    }
}

/* ———— 步骤5: USART2中断服务函数 ———— */
void USART2_IRQHandler(void)
{
    u8 res = USART_ReceiveData(USART2);

    if(OD_Flag)
    {
        if(res == 0x0A)
        {
            Rx_Frame_Flag = 1;
            Rx_Len        = Rx_Con;
            Rx_Con        = 0;
            OD_Flag       = 0;
        }
    }
    else
    {
        if(res == 0x0D)
            OD_Flag = 1;
        else
        {
            Rx_Buf[Rx_Con] = res;
            Rx_Con++;
        }
    }
}

/* ———— 步骤6: 串口帧发送函数 ———— */
void USART2_Send_Frame(u8 *data, u8 len)
{
    u8 i;
    for(i = 0; i < len; i++)
    {
        while(USART_GetFlagStatus(USART2, USART_FLAG_TC) == RESET);
        USART_SendData(USART2, data[i]);
    }
}

/* ———— 简单延时函数 ———— */
void delay_ms(u32 ms)
{
    u32 i, j;
    for(i = 0; i < ms; i++)
        for(j = 0; j < 33800; j++);
}

void delay_us(u32 us)
{
    u32 i;
    for(i = 0; i < us * 31; i++);
}
