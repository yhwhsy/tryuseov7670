#ifndef __LCD_ST7789_H
#define __LCD_ST7789_H

#include "main.h"
<<<<<<< HEAD
#include "spi.h" // 必须包含，因为要用 hspi1 句柄
=======
#include "spi.h" // 必须引入 spi.h，因为 .c 文件要用 hspi1
>>>>>>> 7e569ad (02)

// ================== 1. 屏幕参数 ==================
#define LCD_W 170
#define LCD_H 320
<<<<<<< HEAD

// 偏移量修正：(240 - 170) / 2 = 35
// 如果显示内容偏左/偏右，请调整此值 (0, 35, 70)
#define LCD_X_OFFSET 35
#define LCD_Y_OFFSET 0

// 常用颜色 (RGB565)
=======
#define LCD_X_OFFSET 35 
#define LCD_Y_OFFSET 0

// 颜色定义
>>>>>>> 7e569ad (02)
#define WHITE   0xFFFF
#define BLACK   0x0000
#define BLUE    0x001F
#define RED     0xF800
#define GREEN   0x07E0

<<<<<<< HEAD
// ================== 2. 引脚控制宏 (硬件SPI版) ==================

// SCL(PA5) 和 SDA(PA7) 由硬件 SPI 自动控制，不需要宏

// RES 复位 -> PB0
#define LCD_RES_Clr() HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET)
#define LCD_RES_Set() HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET)

// DC 数据/命令 -> PB1
#define LCD_DC_Clr()  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET)
#define LCD_DC_Set()  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET)

// CS 片选 -> PB6 (注意：已移至 PB6)
#define LCD_CS_Clr()  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_RESET)
#define LCD_CS_Set()  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_SET)

// BL 背光 -> PB7 (注意：已移至 PB7)
=======
// ================== 2. 引脚定义 (硬件SPI版) ==================

// [变化] SCL 和 SDA 已经被硬件 SPI 接管，代码中不再直接操作 GPIO
// 所以这里不需要定义 LCD_SCL_xxx 和 LCD_SDA_xxx

// [变化] RES (复位) -> 保持 PB0 不变
#define LCD_RES_Clr() HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET)
#define LCD_RES_Set() HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET)

// [变化] DC (数据/命令) -> 保持 PB1 不变
#define LCD_DC_Clr()  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET)
#define LCD_DC_Set()  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET)

// [变化] CS (片选) -> 现在移到了 PB6 !!!
// 请确保 CubeMX 中 PB6 的 Label 设为了 CS，或者直接用代码控制：
#define LCD_CS_Clr()  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_RESET)
#define LCD_CS_Set()  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_SET)

// [变化] BL (背光) -> 现在移到了 PB7 !!!
>>>>>>> 7e569ad (02)
#define LCD_BLK_Clr() HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_RESET)
#define LCD_BLK_Set() HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_SET)

// ================== 3. 函数声明 ==================
void LCD_Init(void);
void LCD_Fill(uint16_t xsta, uint16_t ysta, uint16_t xend, uint16_t yend, uint16_t color);

#endif