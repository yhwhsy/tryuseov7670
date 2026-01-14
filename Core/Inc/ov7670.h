#ifndef __OV7670_H
#define __OV7670_H

#include "main.h"
#include "sccb.h"

// 硬件控制宏 (FIFO操作)
#define FIFO_WR_L()    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_RESET)
#define FIFO_WR_H()    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_SET)

#define FIFO_WRST_L()  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_2, GPIO_PIN_RESET)
#define FIFO_WRST_H()  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_2, GPIO_PIN_SET)

#define FIFO_RRST_L()  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_3, GPIO_PIN_RESET)
#define FIFO_RRST_H()  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_3, GPIO_PIN_SET)

#define FIFO_OE_L()    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET)
#define FIFO_OE_H()    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET)

// 极速读取时钟宏 (直接操作寄存器)
#define FIFO_RCK_L()   GPIOA->BRR = GPIO_PIN_1
#define FIFO_RCK_H()   GPIOA->BSRR = GPIO_PIN_1

// 极速读取数据宏 (PB8-PB15 -> D0-D7)
// 原理：读 GPIOB 整个端口，右移8位，取低8位
#define OV7670_DATA_READ() ((uint8_t)((GPIOB->IDR & 0xFF00) >> 8))

// 函数声明
uint8_t OV7670_Init(void);
void OV7670_Config_Window(uint16_t sx,uint16_t sy,uint16_t width,uint16_t height);

#endif