#ifndef __LCD_ST7789_H
#define __LCD_ST7789_H

#include "main.h"

// ================== 1. 参数配置区 ==================
#define LCD_W 170
#define LCD_H 320

// 1.9寸 170x320 屏幕通常是从 240x320 裁剪中间部分
// 所以 X 轴偏移量通常是 (240-170)/2 = 35
#define LCD_X_OFFSET 35 
#define LCD_Y_OFFSET 0

// 颜色定义 (RGB565)
#define WHITE   0xFFFF
#define BLACK   0x0000
#define BLUE    0x001F
#define RED     0xF800
#define GREEN   0x07E0
#define YELLOW  0xFFE0

// ================== 2. 引脚定义 (对应 CubeMX) ==================
// SCL (Clock) -> PB6
#define LCD_SCL_Clr() HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_RESET)
#define LCD_SCL_Set() HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_SET)

// SDA (Data) -> PB7
#define LCD_SDA_Clr() HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_RESET)
#define LCD_SDA_Set() HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_SET)

// RES (Reset) -> PB0
#define LCD_RES_Clr() HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET)
#define LCD_RES_Set() HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET)

// DC (Data/Command) -> PB1 (排线 Pin 8)
#define LCD_DC_Clr()  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET)
#define LCD_DC_Set()  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET)

// CS (Chip Select) -> PA5
#define LCD_CS_Clr()  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET)
#define LCD_CS_Set()  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET)

// BL (Backlight) -> PA7
#define LCD_BLK_Clr() HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_RESET)
#define LCD_BLK_Set() HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_SET)

// ================== 3. 函数声明 ==================
void LCD_Init(void);
void LCD_Fill(uint16_t xsta, uint16_t ysta, uint16_t xend, uint16_t yend, uint16_t color);
void LCD_DrawPoint(uint16_t x, uint16_t y, uint16_t color);

#endif