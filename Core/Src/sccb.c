#include "sccb.h"

// 改变 SDA 引脚方向：输出模式
void SCCB_SDA_OUT(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = GPIO_PIN_14;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
}

// 改变 SDA 引脚方向：输入模式
void SCCB_SDA_IN(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = GPIO_PIN_14;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
}

void SCCB_Init(void)
{
    SCCB_SDA_OUT();
    SIO_C_H();
    SIO_D_H();
}

void SCCB_Start(void)
{
    SIO_D_H();
    SIO_C_H();
    HAL_Delay(1); // 稍微延时保证稳定
    SIO_D_L();
    HAL_Delay(1);
    SIO_C_L();
}

void SCCB_Stop(void)
{
    SIO_D_L();
    HAL_Delay(1);
    SIO_C_H();
    HAL_Delay(1);
    SIO_D_H();
    HAL_Delay(1);
}

void SCCB_No_Ack(void)
{
    SIO_D_H();
    SIO_C_H();
    HAL_Delay(1);
    SIO_C_L();
}

// 写一个字节，返回 1=成功(ACK), 0=失败
uint8_t SCCB_WR_Byte(uint8_t dat)
{
    uint8_t i, res;
    for(i = 0; i < 8; i++)
    {
        if(dat & 0x80) SIO_D_H();
        else           SIO_D_L();
        dat <<= 1;
        HAL_Delay(1); // 这里的延时可以根据主频微调，太快可能导致通信失败
        SIO_C_H();
        HAL_Delay(1);
        SIO_C_L();
    }
    SCCB_SDA_IN(); // 设置为输入以接收 ACK
    SIO_C_H();
    HAL_Delay(1);
    if(SIO_D_READ()) res = 0; // NACK (失败)
    else             res = 1; // ACK (成功)
    SIO_C_L();
    SCCB_SDA_OUT(); // 恢复为输出
    return res;
}

// 写寄存器：寄存器地址 + 数据
uint8_t SCCB_WR_Reg(uint8_t reg, uint8_t data)
{
    uint8_t res = 0;
    SCCB_Start();
    if(SCCB_WR_Byte(0x42)) // OV7670 写地址
    {
        if(SCCB_WR_Byte(reg))
        {
            if(SCCB_WR_Byte(data)) res = 1;
        }
    }
    SCCB_Stop();
    return res;
}