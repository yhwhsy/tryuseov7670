#include "sccb.h" // 或者是 sccb_i2c.h
#include "delay.h"
#include "main.h" // 包含 GPIO 定义

// =================================================================
// 宏定义：请根据你的接线修改 (建议 PB6/PB7)
// =================================================================
#define I2C_SCL_PIN     GPIO_PIN_6
#define I2C_SDA_PIN     GPIO_PIN_7
#define I2C_GPIO_PORT   GPIOB

// 直接寄存器操作以提高效率 (适配 PB6/PB7)
#define SCL_H()     I2C_GPIO_PORT->BSRR = I2C_SCL_PIN
#define SCL_L()     I2C_GPIO_PORT->BRR  = I2C_SCL_PIN
#define SDA_H()     I2C_GPIO_PORT->BSRR = I2C_SDA_PIN
#define SDA_L()     I2C_GPIO_PORT->BRR  = I2C_SDA_PIN
#define SDA_READ()  ((I2C_GPIO_PORT->IDR & I2C_SDA_PIN) ? 1 : 0)

// 严谨的延时设置 (基于 36MHz HCLK)
// 5us 对应 100kHz 速率，极其稳定
//#define I2C_DELAY() delay_us(5)
//基于72MHz主频，适当加大延时
#define I2C_DELAY() delay_us(10)
// =================================================================
// 底层 GPIO 配置
// =================================================================
void I2C_SW_Init(void)
{
    // 1. 开启时钟
    __HAL_RCC_GPIOB_CLK_ENABLE();
    
    // 2. 配置 PB6(SCL) 和 PB7(SDA) 为 开漏输出 (Open-Drain)
    // I2C 标准要求开漏 + 上拉。杜邦线长时，开漏比推挽更安全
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


uint8_t OV7670_Init_Strict(void)
{
    I2C_SW_Init(); // 初始化 GPIO
    delay_ms(20);  // 上电等待
    
    // 1. 软件复位 (Register 0x12, Bit 7 = 1)
    if(SCCB_WR_Reg(0x12, 0x80) != 0) 
        return 1; // 复位失败，直接报错
        
    delay_ms(50); // 必须等待复位完成
    
    // 2. 核心配置 (RGB565, QVGA)
    // 失败任何一步都可能导致花屏，所以虽然不check每一步，但要有信心
    
    // 基础设置
    SCCB_WR_Reg(0x12, 0x14); // COM7: QVGA + RGB [cite: 445]
    SCCB_WR_Reg(0x8C, 0x00); // RGB444 disable [cite: 522]
    SCCB_WR_Reg(0x40, 0xD0); // COM15: RGB565 (Range 00-FF) [cite: 477]
    SCCB_WR_Reg(0x3A, 0x04); // TSLB: UV输出顺序控制 (配合RGB565) [cite: 471]

    // 3. 解决颜色错误 (紫色/绿色反转) - 色彩矩阵 [cite: 485]
    // 这一步必须写，否则 YUV 转 RGB 颜色会错乱
    SCCB_WR_Reg(0x4F, 0x80); // Matrix Coefficients
    SCCB_WR_Reg(0x50, 0x80);
    SCCB_WR_Reg(0x51, 0x00);
    SCCB_WR_Reg(0x52, 0x22);
    SCCB_WR_Reg(0x53, 0x5E);
    SCCB_WR_Reg(0x54, 0x80);

    // 4. 解决扫描线 (PCLK/HREF 设置)
    // 根据你的36MHz主频，可能不需要太激进的分频
    SCCB_WR_Reg(0x11, 0x01); // CLKRC: 内部时钟分频 (Prescaler) [cite: 445]
    //SCCB_WR_Reg(0x11, 0x1F);
    // 5. 解决噪点
    SCCB_WR_Reg(0x13, 0xE7); // 打开自动增益/白平衡 [cite: 445]

    return 0; // 成功
}
// =================================================================
// 标准 I2C 协议层 (严格遵循 Page 7 图4)
// =================================================================

void I2C_Start(void)
{
    SDA_H();
    SCL_H();
    I2C_DELAY(); // t_BUF
    SDA_L();     // START: SCL高时，SDA下降沿
    I2C_DELAY(); // t_HD:STA
    SCL_L();     // 钳住总线
}

void I2C_Stop(void)
{
    SCL_L();
    SDA_L();
    I2C_DELAY();
    SCL_H();
    I2C_DELAY(); // t_SU:STO
    SDA_H();     // STOP: SCL高时，SDA上升沿
    I2C_DELAY();
}

// 等待应答信号 (ACK)
// 返回值: 1=接收到ACK(成功), 0=无ACK(失败)
uint8_t I2C_Wait_Ack(void)
{
    uint8_t ack = 0;
    
    SDA_H();     // 释放SDA，让从机控制
    I2C_DELAY();
    SCL_H();     // SCL拉高，读取ACK
    I2C_DELAY();
    
    if (SDA_READ()) // 读到高电平 = NACK
        ack = 0;
    else            // 读到低电平 = ACK
        ack = 1;
        
    SCL_L();     // 时钟结束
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
        
        I2C_DELAY(); // 数据建立 t_SU:DAT
        SCL_H();     // 时钟高
        I2C_DELAY(); // 数据保持 t_HIGH
        SCL_L();     // 时钟低
        // I2C_DELAY(); // t_LOW (循环头部已有)
    }
}

// =================================================================
// OV7670 寄存器操作
// =================================================================

// 写寄存器：严格检查 ACK
// 返回值: 0=成功, 1=失败
uint8_t SCCB_WR_Reg(uint8_t reg, uint8_t data)
{
    I2C_Start();
    
    I2C_Send_Byte(0x42); // 写设备地址
    if (!I2C_Wait_Ack()) { I2C_Stop(); return 1; } // Error 1: 地址无响应
    
    I2C_Send_Byte(reg);  // 写寄存器地址
    if (!I2C_Wait_Ack()) { I2C_Stop(); return 2; } // Error 2: 寄存器无响应
    
    I2C_Send_Byte(data); // 写数据
    if (!I2C_Wait_Ack()) { I2C_Stop(); return 3; } // Error 3: 数据写入失败
    
    I2C_Stop();
    return 0; // 成功
}