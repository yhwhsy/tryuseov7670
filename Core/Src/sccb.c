#include "sccb.h"
#include "delay.h"
#include "main.h" 

// =================================================================
// 宏定义：请根据你的接线修改 (建议 PB6/PB7)
// =================================================================
#define I2C_SCL_PIN     GPIO_PIN_6
#define I2C_SDA_PIN     GPIO_PIN_7
#define I2C_GPIO_PORT   GPIOB

// 直接寄存器操作以提高效率
#define SCL_H()     I2C_GPIO_PORT->BSRR = I2C_SCL_PIN
#define SCL_L()     I2C_GPIO_PORT->BRR  = I2C_SCL_PIN
#define SDA_H()     I2C_GPIO_PORT->BSRR = I2C_SDA_PIN
#define SDA_L()     I2C_GPIO_PORT->BRR  = I2C_SDA_PIN
#define SDA_READ()  ((I2C_GPIO_PORT->IDR & I2C_SDA_PIN) ? 1 : 0)

// 延时设置：72MHz 主频下，10us 保证 I2C 稳定
#define I2C_DELAY() delay_us(10)

// =================================================================
// 底层 GPIO 配置
// =================================================================
void I2C_SW_Init(void)
{
    // 1. 开启时钟
    __HAL_RCC_GPIOB_CLK_ENABLE();
    
    // 2. 配置 PB6(SCL) 和 PB7(SDA) 为 开漏输出 (Open-Drain)
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = I2C_SCL_PIN | I2C_SDA_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD; // 开漏输出
    GPIO_InitStruct.Pull = GPIO_PULLUP;         // 内部上拉
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(I2C_GPIO_PORT, &GPIO_InitStruct);

    // 3. 空闲状态：SCL=1, SDA=1
    SCL_H();
    SDA_H();
}

// 【新增】SCCB_Init 包装函数
// 这是一个“别名”，为了兼容 ov7670.c 中的调用
void SCCB_Init(void)
{
    I2C_SW_Init();
}

// =================================================================
// 标准 I2C 协议层
// =================================================================

void I2C_Start(void)
{
    SDA_H();
    SCL_H();
    I2C_DELAY(); 
    SDA_L();     
    I2C_DELAY(); 
    SCL_L();     
}

void I2C_Stop(void)
{
    SCL_L();
    SDA_L();
    I2C_DELAY();
    SCL_H();
    I2C_DELAY(); 
    SDA_H();     
    I2C_DELAY();
}

// 等待应答信号 (ACK)
// 返回值: 1=接收到ACK(成功), 0=无ACK(失败)
uint8_t I2C_Wait_Ack(void)
{
    uint8_t ack = 0;
    
    SDA_H();     // 释放SDA
    I2C_DELAY();
    SCL_H();     // SCL拉高
    I2C_DELAY();
    
    if (SDA_READ()) // 读到高电平 = NACK
        ack = 0;
    else            // 读到低电平 = ACK
        ack = 1;
        
    SCL_L();     
    return ack;
}

// 发送一个字节
void I2C_Send_Byte(uint8_t txd)
{
    uint8_t t;
    for (t = 0; t < 8; t++)
    {
        if (txd & 0x80) SDA_H();
        else            SDA_L();
        txd <<= 1;
        
        I2C_DELAY(); 
        SCL_H();     
        I2C_DELAY(); 
        SCL_L();     
    }
}

// =================================================================
// OV7670 寄存器操作 (SCCB接口)
// =================================================================

// 写寄存器：严格检查 ACK
// 返回值: 0=成功, 1/2/3=失败
uint8_t SCCB_WR_Reg(uint8_t reg, uint8_t data)
{
    I2C_Start();
    
    I2C_Send_Byte(0x42); // 写设备地址 (OV7670写地址)
    if (!I2C_Wait_Ack()) { I2C_Stop(); return 1; } 
    
    I2C_Send_Byte(reg);  // 写寄存器地址
    if (!I2C_Wait_Ack()) { I2C_Stop(); return 2; } 
    
    I2C_Send_Byte(data); // 写数据
    if (!I2C_Wait_Ack()) { I2C_Stop(); return 3; } 
    
    I2C_Stop();
    return 0; // 成功
}

// 备用的严格初始化函数 (可选)
uint8_t OV7670_Init_Strict(void)
{
    SCCB_Init();   // 改用统一的初始化接口
    delay_ms(20);  
    
    // 软件复位
    if(SCCB_WR_Reg(0x12, 0x80) != 0) 
        return 1; 
        
    delay_ms(50); 
    
    // 基础设置 (QVGA RGB565)
    SCCB_WR_Reg(0x12, 0x14); 
    SCCB_WR_Reg(0x8C, 0x00); 
    SCCB_WR_Reg(0x40, 0xD0); 
    SCCB_WR_Reg(0x3A, 0x04); 

    // 解决 PCLK 扫描线
    SCCB_WR_Reg(0x11, 0x01); 

    return 0; 
}