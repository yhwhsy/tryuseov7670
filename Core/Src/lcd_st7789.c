#include "lcd_st7789.h"

// 引用 spi.c 中的句柄
extern SPI_HandleTypeDef hspi1;

// ================== 底层 SPI 发送函数 ==================
static void LCD_SPI_Send(uint8_t *data, uint16_t size)
{
    HAL_SPI_Transmit(&hspi1, data, size, 100);
}

// ================== 写命令函数 ==================
void LCD_WR_REG(uint8_t dat)
{
    LCD_CS_Clr();
    LCD_DC_Clr(); // 命令模式
    LCD_SPI_Send(&dat, 1);
    LCD_CS_Set();
}

// ================== 写 8位 数据函数 ==================
void LCD_WR_DATA8(uint8_t dat)
{
    LCD_CS_Clr();
    LCD_DC_Set(); // 数据模式
    LCD_SPI_Send(&dat, 1);
    LCD_CS_Set();
}

// ================== [你缺失的] 写 16位 数据函数 ==================
// 用于发送颜色值 (RGB565)
void LCD_WR_DATA(uint16_t dat)
{
    uint8_t data[2];
    data[0] = dat >> 8;   // 高8位
    data[1] = dat & 0xFF; // 低8位
    
    LCD_CS_Clr();
    LCD_DC_Set(); // 数据模式
    LCD_SPI_Send(data, 2);
    LCD_CS_Set();
}

// ================== [你缺失的] 设置显示窗口函数 ==================
// 核心逻辑：设置列地址(0x2A) 和 行地址(0x2B)，准备写显存(0x2C)
void LCD_Address_Set(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2)
{
    // 加偏移量 (适配 ST7789 在不同分辨率下的显存对齐)
    LCD_WR_REG(0x2a); 
    LCD_WR_DATA(x1 + LCD_X_OFFSET);
    LCD_WR_DATA(x2 + LCD_X_OFFSET);

    LCD_WR_REG(0x2b); 
    LCD_WR_DATA(y1 + LCD_Y_OFFSET);
    LCD_WR_DATA(y2 + LCD_Y_OFFSET);

    LCD_WR_REG(0x2c); 
}

// ================== 初始化函数 ==================
void LCD_Init(void)
{
    // 1. 硬件复位
    LCD_CS_Set();
    LCD_RES_Clr();
    HAL_Delay(50);
    LCD_RES_Set();
    HAL_Delay(150);

    // 2. 常用初始化序列
    LCD_WR_REG(0x11); HAL_Delay(120); // Sleep Out

    // 3. 显存方向设置 (横屏模式)
    // 0xA0 或 0x70 通常用于横屏，如果画面反了请改这里
    LCD_WR_REG(0x36); 
    LCD_WR_DATA8(0xA0); 

    // 4. 像素格式 (RGB565)
    LCD_WR_REG(0x3A); 
    LCD_WR_DATA8(0x55);

    // 5. 开启反色 (ST7789 IPS 屏通常需要)
    LCD_WR_REG(0x21); 

    // 6. 开启显示
    LCD_WR_REG(0x29); 
    
    // 7. 打开背光
    LCD_BLK_Set();
}

// ================== 清屏/填充函数 ==================
void LCD_Fill(uint16_t xsta, uint16_t ysta, uint16_t xend, uint16_t yend, uint16_t color)
{
    uint32_t size = (uint32_t)(xend - xsta) * (yend - ysta);
    
    LCD_Address_Set(xsta, ysta, xend-1, yend-1);
    
    LCD_CS_Clr();
    LCD_DC_Set();
    
    uint8_t data[2] = {color >> 8, color & 0xFF};
    
    // 循环发送数据
    while(size > 0)
    {
        LCD_SPI_Send(data, 2);
        size--;
    }
    LCD_CS_Set();
}