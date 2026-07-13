/**
 * 【实验七】DHT11 驱动实现源码
 *
 * 硬件连接：AU100开发板 DHT11 → GPIOE_Pin_6
 *
 * DHT11 单总线协议时序（主机视角）：
 *   1. 主机发起始信号：拉低 18ms → 拉高 30us
 *   2. DHT11 响应：拉低 80us → 拉高 80us
 *   3. DHT11 发 40bit 数据（每 bit 以 50us 低电平开始）
 *      - 数据 0：高电平约 28us
 *      - 数据 1：高电平约 70us
 *   4. 主机拉高总线，结束通信
 */

#include <stddef.h>
#include "dht11.h"
#include "delay.h"

/* ———— DHT11 硬件引脚定义 ———— */
#define DHT11_PORT      GPIOE
#define DHT11_PIN       GPIO_Pin_6

/* ———— 延时宏（复用 delay.h 中的函数） ———— */
#define DHT11_DELAY_US(us)  delay_us(us)
#define DHT11_DELAY_MS(ms)  delay_ms(ms)

/* ———— 内部函数声明 ———— */
static void   DHT11_Mode_IN(void);
static void   DHT11_Mode_OUT(void);
static int8_t DHT11_WaitFor(BitAction bitValue, uint32_t max_us);
static int8_t DHT11_ReadBit(void);
static uint8_t DHT11_ReadByte(void);

// ================================================================
//   GPIO 模式切换
// ================================================================

/**
 * 将 DHT11-DATA 引脚切换为输入模式（读取数据时使用）
 */
static void DHT11_Mode_IN(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;

    GPIO_InitStruct.GPIO_Pin   = DHT11_PIN;
    GPIO_InitStruct.GPIO_Mode  = GPIO_Mode_IN;        // 输入模式
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_PuPd  = GPIO_PuPd_NOPULL;    // 无上下拉
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_25MHz;
    GPIO_Init(DHT11_PORT, &GPIO_InitStruct);
}

/**
 * 将 DHT11-DATA 引脚切换为推挽输出模式（发送信号时使用）
 */
static void DHT11_Mode_OUT(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;

    GPIO_InitStruct.GPIO_Pin   = DHT11_PIN;
    GPIO_InitStruct.GPIO_Mode  = GPIO_Mode_OUT;       // 输出模式
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;       // 推挽输出
    GPIO_InitStruct.GPIO_PuPd  = GPIO_PuPd_NOPULL;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_25MHz;
    GPIO_Init(DHT11_PORT, &GPIO_InitStruct);
}

// ================================================================
//   初始化
// ================================================================

/**
 * DHT11 初始化：开启 GPIOE 时钟，配置为输出，拉高总线
 */
void DHT11_Init(void)
{
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);

    DHT11_Mode_OUT();
    GPIO_SetBits(DHT11_PORT, DHT11_PIN);  // 空闲时总线保持高电平
}

// ================================================================
//   超时等待函数
// ================================================================

/**
 * 循环等待 DHT11-DATA 引脚变为指定电平
 * @param bitValue : 期望的电平值（Bit_SET 或 Bit_RESET）
 * @param max_us   : 最大等待次数（每次 1us），防止死等
 * @return 0=成功, -1=超时
 */
static int8_t DHT11_WaitFor(BitAction bitValue, uint32_t max_us)
{
    uint8_t try_num = 0;

    while((GPIO_ReadInputDataBit(DHT11_PORT, DHT11_PIN) != bitValue)
           && try_num < max_us)
    {
        try_num++;
        DHT11_DELAY_US(1);
    }

    if(try_num >= max_us)   // 超时未等到 → 出错
        return -1;

    return 0;
}

// ================================================================
//   位读取
// ================================================================

/**
 * 从 DHT11 读取 1 个数据位
 *
 * 时序：
 *   - 每 bit 以 50us 低电平开始 → 先等低电平，再等高电平
 *   - 高电平 ~28us → 数据 0
 *   - 高电平 ~70us → 数据 1
 *   - 延时 40us 后读取电平：高=1，低=0
 */
static int8_t DHT11_ReadBit(void)
{
    // 等待电平变低（数据位开始传输）
    if(DHT11_WaitFor(Bit_RESET, 100) < 0)
        return -1;

    // 等待电平变高（进入 0/1 区分时段）
    if(DHT11_WaitFor(Bit_SET, 100) < 0)
        return -1;

    // 延时 40us 后，数据 0 已经变低，数据 1 仍为高
    DHT11_DELAY_US(40);

    if(GPIO_ReadInputDataBit(DHT11_PORT, DHT11_PIN) == Bit_SET)
        return 1;
    else
        return 0;
}

// ================================================================
//   字节读取
// ================================================================

/**
 * 从 DHT11 读取 1 个字节（MSB 先行）
 */
static uint8_t DHT11_ReadByte(void)
{
    uint8_t byte = 0;
    uint8_t i;

    for(i = 0; i < 8; i++)
    {
        byte <<= 1;
        byte |= DHT11_ReadBit();
    }

    return byte;
}

// ================================================================
//   完整数据读取（对外接口）
// ================================================================

/**
 * 触发一次 DHT11 测量并读取温湿度数据
 *
 * 流程：起始信号 → 响应检测 → 读 5 字节 → 校验
 *
 * @param pData : 存放读取结果的结构体指针
 * @return 0=成功, -1=失败（超时或校验错）
 */
int8_t DHT11_ReadData(DHT11_Data *pData)
{
    if(pData == NULL)
        return -1;

    /* ---- 1. 主机发起始信号 ---- */
    DHT11_Mode_OUT();
    GPIO_SetBits(DHT11_PORT, DHT11_PIN);     // 先拉高
    GPIO_ResetBits(DHT11_PORT, DHT11_PIN);   // 拉低 18ms
    DHT11_DELAY_MS(18);
    GPIO_SetBits(DHT11_PORT, DHT11_PIN);     // 拉高 30us → 起始信号结束
    DHT11_DELAY_US(30);

    /* ---- 2. 切换输入，等待 DHT11 响应 ---- */
    DHT11_Mode_IN();

    // 等待 DHT11 拉低（响应信号前半段，约 80us）
    if(DHT11_WaitFor(Bit_RESET, 200) < 0)
        return -1;

    // 等待 DHT11 拉高（响应信号后半段，约 80us）
    if(DHT11_WaitFor(Bit_SET, 100) < 0)
        return -1;

    // 跳过响应信号剩余部分（此时已在高电平段）
    DHT11_DELAY_US(80);

    /* ---- 3. 读取 5 字节数据 ---- */
    pData->humi_int  = DHT11_ReadByte();   // 湿度整数
    pData->humi_deci = DHT11_ReadByte();   // 湿度小数
    pData->temp_int  = DHT11_ReadByte();   // 温度整数
    pData->temp_deci = DHT11_ReadByte();   // 温度小数
    pData->check_sum = DHT11_ReadByte();   // 校验和

    /* ---- 4. 校验 ---- */
    if(pData->check_sum !=
       (uint8_t)(pData->humi_int + pData->humi_deci +
                 pData->temp_int + pData->temp_deci))
    {
        return -1;   // 校验失败
    }

    return 0;   // 读取成功
}
