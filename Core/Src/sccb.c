#include "sccb.h"

// ================================================================
// 函数名称: SCCB_SDA_OUT
// 功能描述: 设置 SDA (PB7) 为推挽输出模式
// ================================================================
void SCCB_SDA_OUT(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    GPIO_InitStruct.Pin = GPIO_PIN_7;      // PB7
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;    // 上拉增强信号
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}

// ================================================================
// 函数名称: SCCB_SDA_IN
// 功能描述: 设置 SDA (PB7) 为浮空/上拉输入模式
// ================================================================
void SCCB_SDA_IN(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    GPIO_InitStruct.Pin = GPIO_PIN_7;      // PB7
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;    // 上拉防止读取浮空噪点
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}

// ================================================================
// 函数名称: SCCB_Init
// 功能描述: 初始化 SCCB 接口 (PB6=SCL, PB7=SDA)
// ================================================================
void SCCB_Init(void)
{
    // 1. 强制开启 GPIOB 时钟 (防止 main.c 里没开)
    __HAL_RCC_GPIOB_CLK_ENABLE();
    
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    // 2. 初始化 SCL (PB6) -> 始终为输出
    GPIO_InitStruct.Pin = GPIO_PIN_6;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    // 3. 初始化 SDA (PB7) -> 初始为输出
    SCCB_SDA_OUT();

    // 4. 拉高总线 (空闲状态)
    SIO_C_H();
    SIO_D_H();
}

// ================================================================
// 以下是 SCCB 时序控制函数
// 包含延时以适配杜邦线
// ================================================================

// 简单的微秒级延时，用于产生时序波形
// 如果主频是 72MHz，500次循环大约延时几微秒，足够 OV7670 反应
static void SCCB_Delay(void)
{
    volatile int t = 500; 
    while(t--);
}

void SCCB_Start(void)
{
    SIO_D_H();
    SIO_C_H();
    SCCB_Delay();
    SIO_D_L();
    SCCB_Delay();
    SIO_C_L();
}

void SCCB_Stop(void)
{
    SIO_D_L();
    SCCB_Delay();
    SIO_C_H();
    SCCB_Delay();
    SIO_D_H();
    SCCB_Delay();
}

void SCCB_No_Ack(void)
{
    SIO_D_H();
    SIO_C_H();
    SCCB_Delay();
    SIO_C_L();
}

// ================================================================
// 函数名称: SCCB_WR_Byte
// 功能描述: 写入一个字节
// 返回值: 1=成功(ACK), 0=失败(NACK)
// ================================================================
uint8_t SCCB_WR_Byte(uint8_t dat)
{
    uint8_t i, res;
    for(i = 0; i < 8; i++)
    {
        if(dat & 0x80) SIO_D_H();
        else           SIO_D_L();
        dat <<= 1;
        
        SCCB_Delay(); // 数据建立时间
        SIO_C_H();    // SCL 拉高，通知摄像头读数据
        SCCB_Delay(); // 保持高电平
        SIO_C_L();    // SCL 拉低，准备下一位
    }
    
    // --- 接收应答 (ACK) ---
    SCCB_SDA_IN(); // 切换 SDA 为输入
    SIO_C_H();     // 拉高 SCL，读取摄像头的回应
    SCCB_Delay();
    
    if(SIO_D_READ()) res = 0; // 读到高电平 = NACK (失败)
    else             res = 1; // 读到低电平 = ACK (成功)
    
    SIO_C_L();
    SCCB_SDA_OUT(); // 恢复 SDA 为输出
    return res;
}

// ================================================================
// 函数名称: SCCB_WR_Reg
// 功能描述: 写寄存器 (设备地址 + 寄存器地址 + 数据)
// ================================================================
uint8_t SCCB_WR_Reg(uint8_t reg, uint8_t data)
{
    uint8_t res = 0;
    
    SCCB_Start();
    if(SCCB_WR_Byte(0x42)) // 写设备地址 (0x42)
    {
        if(SCCB_WR_Byte(reg)) // 写寄存器地址
        {
            if(SCCB_WR_Byte(data)) // 写数据
            {
                res = 1; // 全部成功
            }
        }
    }
    SCCB_Stop();
    
    return res;
}