#ifndef __SCCB_H
#define __SCCB_H

#include "main.h"
#include    "delay.h"
// ================================================================
// 引脚配置区 (PB6 / PB7)
// ================================================================

// SCL = PB6
#define SIO_C_H()     HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_SET)
#define SIO_C_L()     HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_RESET)

// SDA = PB7
#define SIO_D_H()     HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_SET)
#define SIO_D_L()     HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_RESET)

// 读取 SDA (PB7)
#define SIO_D_READ()  HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_7)

#define I2C_PORT      GPIOB
#define I2C_SCL_PIN   GPIO_PIN_6
#define I2C_SDA_PIN   GPIO_PIN_7
// ================================================================
// 函数声明
// ================================================================
void I2C_SW_Init(void);
void SCCB_Init(void);
void SCCB_Start(void);
void SCCB_Stop(void);
void SCCB_No_Ack(void);
uint8_t SCCB_WR_Byte(uint8_t dat);
uint8_t SCCB_WR_Reg(uint8_t reg, uint8_t data);
void SCCB_SDA_IN(void);
void SCCB_SDA_OUT(void);

uint8_t OV7670_Init_Strict(void);
#endif