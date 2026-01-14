#ifndef __SCCB_H
#define __SCCB_H

#include "main.h"

// 定义引脚操作宏 (PC13=SCL, PC14=SDA)
#define SIO_C_H()     HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET)
#define SIO_C_L()     HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET)

#define SIO_D_H()     HAL_GPIO_WritePin(GPIOC, GPIO_PIN_14, GPIO_PIN_SET)
#define SIO_D_L()     HAL_GPIO_WritePin(GPIOC, GPIO_PIN_14, GPIO_PIN_RESET)

// 读取 SDA (PC14)
#define SIO_D_READ()  HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_14)

// 设置 SDA 方向 (输入/输出切换)
void SCCB_SDA_IN(void);
void SCCB_SDA_OUT(void);

// 核心函数
void SCCB_Init(void);
void SCCB_Start(void);
void SCCB_Stop(void);
void SCCB_No_Ack(void);
uint8_t SCCB_WR_Byte(uint8_t dat);
uint8_t SCCB_RD_Byte(void);
uint8_t SCCB_WR_Reg(uint8_t reg, uint8_t data);

#endif