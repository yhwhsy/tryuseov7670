#include "lcd_st7789.h"

// 引用 spi.c 中生成的句柄
extern SPI_HandleTypeDef hspi1;

// ================== 核心传输函数 (硬件SPI) ==================
// 使用 HAL_SPI_Transmit 直接发送，速度极快
static void LCD_SPI_Send(uint8_t *data, uint16_t size)
{
    HAL_SPI_Transmit(&hspi1, data, size, 1000);
}

// 写命令
void LCD_WR_REG(uint8_t dat)
{
    LCD_CS_Clr();      // 选中
    LCD_DC_Clr();      // 命令模式
    LCD_SPI_Send(&dat, 1);
    LCD_CS_Set();      // 释放
}

// 写 8位 数据
void LCD_WR_DATA8(uint8_t dat)
{
    LCD_CS_Clr();
    LCD_DC_Set();      // 数据模式
    LCD_SPI_Send(&dat, 1);
    LCD_CS_Set();
}

// 写 16位 数据 (拆分为两个 8位 发送)
void LCD_WR_DATA(uint16_t dat)
{
    uint8_t data[2];
    data[0] = dat >> 8;
    data[1] = dat & 0xFF;
    
    LCD_CS_Clr();
    LCD_DC_Set();      // 数据模式
    LCD_SPI_Send(data, 2);
    LCD_CS_Set();
}

// ================== 辅助功能函数 ==================

// 设置显示窗口 (包含偏移量修正)
void LCD_Address_Set(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2)
{
    LCD_WR_REG(0x2a); // 列地址
    LCD_WR_DATA(x1 + LCD_X_OFFSET);
    LCD_WR_DATA(x2 + LCD_X_OFFSET);

    LCD_WR_REG(0x2b); // 行地址
    LCD_WR_DATA(y1 + LCD_Y_OFFSET);
    LCD_WR_DATA(y2 + LCD_Y_OFFSET);

    LCD_WR_REG(0x2c); // 开始写入显存
}

// ================== 初始化函数 ==================
void LCD_Init(void)
{
    // 1. 初始状态
    LCD_CS_Set();
    LCD_BLK_Clr(); // 先关背光

    // 2. 硬件复位
    LCD_RES_Clr();
    HAL_Delay(50);
    LCD_RES_Set();
    HAL_Delay(150);

    // 3. 常用初始化命令序列 (参考 ST7789 标准)
    LCD_WR_REG(0x11); // Sleep Out
    HAL_Delay(120);   // 必须等待

    // 显存访问控制 (方向)
    // 0x00: 正常竖屏
    // 0x70, 0xA0, 0xC0: 旋转方向，根据需要修改
    LCD_WR_REG(0x36); 
    LCD_WR_DATA8(0x00);

    // 像素格式
    // 0x55: 16-bit RGB565 (最常用)
    LCD_WR_REG(0x3A); 
    LCD_WR_DATA8(0x55);

    // 开启反色 (ST7789 IPS 屏通常需要反色才能显示正确颜色)
    // 如果红色变成了蓝色/青色，请注释掉这一行
    LCD_WR_REG(0x21); 

    // 电源与帧率设置 (使用通用参数)
    LCD_WR_REG(0xB2); LCD_WR_DATA8(0x0C); LCD_WR_DATA8(0x0C); LCD_WR_DATA8(0x00); LCD_WR_DATA8(0x33); LCD_WR_DATA8(0x33);
    LCD_WR_REG(0xB7); LCD_WR_DATA8(0x35); 
    LCD_WR_REG(0xBB); LCD_WR_DATA8(0x19);
    LCD_WR_REG(0xC0); LCD_WR_DATA8(0x2C);
    LCD_WR_REG(0xC2); LCD_WR_DATA8(0x01);
    LCD_WR_REG(0xC3); LCD_WR_DATA8(0x12);
    LCD_WR_REG(0xC4); LCD_WR_DATA8(0x20);
    LCD_WR_REG(0xC6); LCD_WR_DATA8(0x0F);
    LCD_WR_REG(0xD0); LCD_WR_DATA8(0xA4); LCD_WR_DATA8(0xA1);

    // 4. 开启显示
    LCD_WR_REG(0x29); 
    HAL_Delay(50);
    
    // 5. 打开背光
    LCD_BLK_Set();
    
    // 6. 默认清屏红色，确认是否正常
    LCD_Fill(0, 0, LCD_W, LCD_H, RED);
}

// ================== 矩形填充 (刷屏) ==================
void LCD_Fill(uint16_t xsta, uint16_t ysta, uint16_t xend, uint16_t yend, uint16_t color)
{
    uint32_t size = (uint32_t)(xend - xsta) * (yend - ysta);
    
    LCD_Address_Set(xsta, ysta, xend-1, yend-1);
    
    LCD_CS_Clr();
    LCD_DC_Set();

    // 优化：使用小数组循环发送，比每次发1个字节快
    uint8_t data[2] = {color >> 8, color & 0xFF};
    
    while(size > 0)
    {
        // 这里的 1000 是超时时间，不是延时
        if (HAL_SPI_Transmit(&hspi1, data, 2, 100) != HAL_OK)
        {
             break; // 防止死锁
        }
        size--;
    }
    
    LCD_CS_Set();
}

void LCD_DrawPoint(uint16_t x, uint16_t y, uint16_t color)
{
    LCD_Address_Set(x, y, x, y);
    LCD_WR_DATA(color);
}