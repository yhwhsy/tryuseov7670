#include "lcd_st7789.h"

// === 微小延时函数 ===
// 解决 GCC 优化下 GPIO 翻转过快的问题
// 如果屏幕花屏，尝试增加这里的循环次数 (如改到 10 或 20)
static void LCD_Delay_us(volatile uint32_t num) {
    for(volatile uint32_t i=0; i<num*5; i++) __NOP();
}

// === 模拟 SPI 写字节 (Mode 0: SCL空闲低，上升沿采样) ===
static void LCD_Writ_Bus(uint8_t dat)
{
    for (uint8_t i = 0; i < 8; i++)
    {
        LCD_SCL_Clr(); // 拉低时钟
        LCD_Delay_us(1); 

        // 准备数据
        if (dat & 0x80) LCD_SDA_Set();
        else LCD_SDA_Clr();
        LCD_Delay_us(1);

        LCD_SCL_Set(); // 拉高时钟 (上升沿，屏幕采样)
        LCD_Delay_us(1);

        dat <<= 1;
    }
    LCD_SCL_Clr(); // 恢复低电平
}

// 写 8位 数据
void LCD_WR_DATA8(uint8_t dat)
{
    LCD_CS_Clr();
    LCD_DC_Set(); // DC=1 数据
    LCD_Writ_Bus(dat);
    LCD_CS_Set();
}

// 写 16位 数据
void LCD_WR_DATA(uint16_t dat)
{
    LCD_CS_Clr();
    LCD_DC_Set(); // DC=1 数据
    LCD_Writ_Bus(dat >> 8);
    LCD_Writ_Bus(dat & 0xFF);
    LCD_CS_Set();
}

// 写命令
void LCD_WR_REG(uint8_t dat)
{
    LCD_CS_Clr();
    LCD_DC_Clr(); // DC=0 命令
    LCD_Writ_Bus(dat);
    LCD_CS_Set();
}

// 设置显示窗口 (包含 170x320 的偏移处理)
void LCD_Address_Set(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2)
{
    LCD_WR_REG(0x2a); // 列地址设置
    LCD_WR_DATA((x1 + LCD_X_OFFSET) >> 8);
    LCD_WR_DATA((x1 + LCD_X_OFFSET) & 0xff);
    LCD_WR_DATA((x2 + LCD_X_OFFSET) >> 8);
    LCD_WR_DATA((x2 + LCD_X_OFFSET) & 0xff);

    LCD_WR_REG(0x2b); // 行地址设置
    LCD_WR_DATA((y1 + LCD_Y_OFFSET) >> 8);
    LCD_WR_DATA((y1 + LCD_Y_OFFSET) & 0xff);
    LCD_WR_DATA((y2 + LCD_Y_OFFSET) >> 8);
    LCD_WR_DATA((y2 + LCD_Y_OFFSET) & 0xff);

    LCD_WR_REG(0x2c); // 准备写显存
}

// === 核心初始化函数 ===
void LCD_Init(void)
{
    // 1. 端口状态初始化
    LCD_CS_Set();
    LCD_SCL_Clr();
    LCD_BLK_Clr(); // 先关背光，防闪烁

    // 2. 硬件复位 (Reset)
    LCD_RES_Clr();
    HAL_Delay(50);  // 保持低电平足够久
    LCD_RES_Set();
    HAL_Delay(150);// 复位后等待足够久 [cite: 147]

    // 3. 退出睡眠 (Sleep Out)
    LCD_WR_REG(0x11);
    HAL_Delay(120);// 必须等待 120ms [cite: 43]

    // 4. 显存方向设置 (Madctl)
    // 0x00: 正常竖屏 (引脚在下)
    LCD_WR_REG(0x36);
    LCD_WR_DATA8(0x00);

    // 5. 像素格式 (Color Mode)
    // 0x55 = 16-bit/pixel (RGB565)
    LCD_WR_REG(0x3A);
    LCD_WR_DATA8(0x55);

    // 6. 电源与伽马设置 (使用标准参数增强兼容性)
    LCD_WR_REG(0xB2); LCD_WR_DATA8(0x0C); LCD_WR_DATA8(0x0C); LCD_WR_DATA8(0x00); LCD_WR_DATA8(0x33); LCD_WR_DATA8(0x33);
    LCD_WR_REG(0xB7); LCD_WR_DATA8(0x35);
    LCD_WR_REG(0xBB); LCD_WR_DATA8(0x19);
    LCD_WR_REG(0xC0); LCD_WR_DATA8(0x2C);
    LCD_WR_REG(0xC2); LCD_WR_DATA8(0x01);
    LCD_WR_REG(0xC3); LCD_WR_DATA8(0x12);
    LCD_WR_REG(0xC4); LCD_WR_DATA8(0x20);
    LCD_WR_REG(0xC6); LCD_WR_DATA8(0x0F);
    LCD_WR_REG(0xD0); LCD_WR_DATA8(0xA4); LCD_WR_DATA8(0xA1);

    // 7. 开启反色 (若颜色正常可注释掉此行)
    // ST7789 经常需要开启反色 (0x21) 才能显示正确颜色
    LCD_WR_REG(0x21); 

    // 8. 开启显示 (Display On)
    LCD_WR_REG(0x29);
    HAL_Delay(20);

    // 9. 打开背光
    LCD_BLK_Set();
    
    // 10. 初始清屏
    LCD_Fill(0, 0, LCD_W, LCD_H, RED); // 默认刷红
}

// === 矩形填充 (优化版：连续传输) ===
void LCD_Fill(uint16_t xsta, uint16_t ysta, uint16_t xend, uint16_t yend, uint16_t color)
{
    uint32_t size = (uint32_t)(xend - xsta) * (yend - ysta);
    
    LCD_Address_Set(xsta, ysta, xend-1, yend-1); // 设置窗口

    LCD_CS_Clr(); // 选中片选
    LCD_DC_Set(); // 数据模式
    
    uint8_t dataH = color >> 8;
    uint8_t dataL = color & 0xFF;

    while(size--)
    {
        // 直接调用底层写字节，不频繁开关 CS
        LCD_Writ_Bus(dataH);
        LCD_Writ_Bus(dataL);
    }
    
    LCD_CS_Set(); // 传输结束，释放片选
}

void LCD_DrawPoint(uint16_t x, uint16_t y, uint16_t color)
{
    LCD_Address_Set(x, y, x, y);
    LCD_WR_DATA(color);
}