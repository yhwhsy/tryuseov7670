#include "lcd_st7789.h"
#include "spi.h" // 引入 CubeMX 生成的 spi.h

// ================== 引脚操作宏 (对应新接线) ==================
// SCL/SDA 由硬件 SPI 托管，不需要宏控制
#define LCD_RES_Clr() HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET)
#define LCD_RES_Set() HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET)

#define LCD_DC_Clr()  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET)
#define LCD_DC_Set()  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET)

// CS 移到了 PB6
#define LCD_CS_Clr()  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_RESET)
#define LCD_CS_Set()  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_SET)

// BL 移到了 PB7
#define LCD_BLK_Clr() HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_RESET)
#define LCD_BLK_Set() HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_SET)

// ================== 核心 SPI 发送函数 ==================
// 使用 HAL 库的硬件发送，速度极快且稳定
static void LCD_SPI_Send(uint8_t *data, uint16_t size)
{
    HAL_SPI_Transmit(&hspi1, data, size, 100);
}

// 写命令
void LCD_WR_REG(uint8_t dat)
{
    LCD_CS_Clr();
    LCD_DC_Clr(); // 命令模式
    LCD_SPI_Send(&dat, 1);
    LCD_CS_Set();
}

// 写 8位 数据
void LCD_WR_DATA8(uint8_t dat)
{
    LCD_CS_Clr();
    LCD_DC_Set(); // 数据模式
    LCD_SPI_Send(&dat, 1);
    LCD_CS_Set();
}

// 写 16位 数据
void LCD_WR_DATA(uint16_t dat)
{
    uint8_t data[2];
    data[0] = dat >> 8;
    data[1] = dat & 0xFF;
    
    LCD_CS_Clr();
    LCD_DC_Set(); // 数据模式
    LCD_SPI_Send(data, 2);
    LCD_CS_Set();
}

// ================== 初始化与设置 ==================
// 设置显示窗口
void LCD_Address_Set(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2)
{
    LCD_WR_REG(0x2a);
    LCD_WR_DATA(x1 + LCD_X_OFFSET);
    LCD_WR_DATA(x2 + LCD_X_OFFSET);

    LCD_WR_REG(0x2b);
    LCD_WR_DATA(y1 + LCD_Y_OFFSET);
    LCD_WR_DATA(y2 + LCD_Y_OFFSET);

    LCD_WR_REG(0x2c);
}

void LCD_Init(void)
{
    // 初始化引脚状态
    LCD_CS_Set();
    LCD_BLK_Clr(); 

    // 硬件复位
    LCD_RES_Clr();
    HAL_Delay(100);
    LCD_RES_Set();
    HAL_Delay(100);

    // 标准初始化命令
    LCD_WR_REG(0x11); HAL_Delay(120); // Sleep Out

    LCD_WR_REG(0x36); LCD_WR_DATA8(0x00); // Direction
    LCD_WR_REG(0x3A); LCD_WR_DATA8(0x55); // RGB565

    LCD_WR_REG(0x29); HAL_Delay(50);  // Display On
    
    LCD_BLK_Set(); // 开背光
    
    // 刷红测试
    LCD_Fill(0, 0, LCD_W, LCD_H, RED);
}

// 优化的全屏填充
void LCD_Fill(uint16_t xsta, uint16_t ysta, uint16_t xend, uint16_t yend, uint16_t color)
{
    uint32_t size = (xend - xsta) * (yend - ysta);
    LCD_Address_Set(xsta, ysta, xend-1, yend-1);
    
    LCD_CS_Clr();
    LCD_DC_Set();

    // 小技巧：为了加快速度，这里可以做一个 buffer 或者直接循环发送
    // 简单起见，循环发送
    uint8_t data[2] = {color >> 8, color & 0xFF};
    
    while(size--)
    {
        LCD_SPI_Send(data, 2);
    }
    
    LCD_CS_Set();
}