#ifndef __LCD_ST7789_H
#define __LCD_ST7789_H

#include "main.h"
#include "spi.h"

// ================== 1. 屏幕参数 (横屏模式) ==================
// 物理分辨率 170x320 -> 横屏变为 320x170
#define LCD_W 320
#define LCD_H 170

// 偏移量修正
// 如果横屏后发现画面上下有黑边或者没居中，调整 Y_OFFSET
// 常见组合: X=0, Y=0 或 X=0, Y=35
#define LCD_X_OFFSET 0
#define LCD_Y_OFFSET 35

// 常用颜色
#define WHITE   0xFFFF
#define BLACK   0x0000
#define BLUE    0x001F
#define RED     0xF800
#define GREEN   0x07E0

// ================== 2. 引脚控制宏 (新接线) ==================

// RES (PB0)
#define LCD_RES_Clr() HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET)
#define LCD_RES_Set() HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET)

// DC (PB1)
#define LCD_DC_Clr()  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET)
#define LCD_DC_Set()  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET)

// CS (PA11) - 新位置！
#define LCD_CS_Clr()  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_11, GPIO_PIN_RESET)
#define LCD_CS_Set()  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_11, GPIO_PIN_SET)

// BL (PA12) - 新位置！(保持 Low=灭, High=亮 的逻辑)
#define LCD_BLK_Set() HAL_GPIO_WritePin(GPIOA, GPIO_PIN_12, GPIO_PIN_SET)
#define LCD_BLK_Clr() HAL_GPIO_WritePin(GPIOA, GPIO_PIN_12, GPIO_PIN_RESET)

// ================== 3. 函数声明 ==================
void LCD_Init(void);
void LCD_WR_REG(uint8_t dat);
void LCD_WR_DATA(uint16_t dat); // 这就是你刚才缺少的
void LCD_WR_DATA8(uint8_t dat);
void LCD_Address_Set(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2); // 这也是你缺少的
void LCD_Fill(uint16_t xsta, uint16_t ysta, uint16_t xend, uint16_t yend, uint16_t color);

#endif