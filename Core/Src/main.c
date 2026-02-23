/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "spi.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "lcd_st7789.h"
#include "ov7670.h"
#include "sccb.h"
#include "delay.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
// 用于调试，看初始化是否成功
uint8_t cam_status = 0; // 0: 未初始化 1: 初始化成功 2: 初始化失败
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
// 强制修正为 QVGA RGB565 格式
void OV7670_Force_RGB565(void)
{
    // 1. 核心色彩模式寄存器
    SCCB_WR_Reg(0x12, 0x14); // COM7: QVGA + RGB
    HAL_Delay(10);
    SCCB_WR_Reg(0x8C, 0x00); // RGB444 disable
    SCCB_WR_Reg(0x40, 0xD0); // COM15: RGB565, 00-FF range
    HAL_Delay(10);

    // 2. 修正色彩矩阵 (这一堆是为了让颜色正常，否则会偏色)
    // 很多时候 YUV 转 RGB 失败就是因为这一块没写进去
    SCCB_WR_Reg(0x3a, 0x04); // TSLB: UVY format
    SCCB_WR_Reg(0x11, 0x01); // CLKRC: Prescaler /2 (根据需要调整)
}

void I2C_Fix_Bus(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    // 1. 临时配置 SCL/SDA 为普通推挽输出 (用来手动打节拍)
    __HAL_RCC_GPIOB_CLK_ENABLE();
    GPIO_InitStruct.Pin = GPIO_PIN_6 | GPIO_PIN_7; // SCL=PB6, SDA=PB7
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    // 2. 尝试解锁
    // 保持 SDA 高电平，然后疯狂打 SCL 时钟
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_SET); // SDA 拉高 (释放)
    
    for(int i=0; i<10; i++)
    {
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_SET); // SCL 高
        delay_us(10);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_RESET); // SCL 低
        delay_us(10);
    }
    
    // 3. 发送一个 STOP 信号善后
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_RESET);
    delay_us(10);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_SET);
    delay_us(10);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_SET);
    
    // 4. 修复完成，后续 I2C_SW_Init 会重新把引脚配置回开漏模式
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */
  //delay_init(36);
  delay_init(72);
  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_SPI1_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
  HAL_Delay(1000); // 等待系统稳定
  I2C_Fix_Bus();
  I2C_SW_Init();
  LCD_Init(); 
  LCD_Fill(0, 0, 320, 170, BLACK); // 先清屏
  HAL_Delay(100);
  uint8_t retry = 3;
  uint8_t status = 1;
  while(retry > 0)
  {
      status = OV7670_Init();
      if(status == 0) break;
      retry--;
      HAL_Delay(50);
  }
  // 确保写指针归零
  FIFO_WR_H();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  uint8_t pixel_buf[2];
  HAL_GPIO_WritePin(FIFO_OE_GPIO_Port, FIFO_OE_Pin, GPIO_PIN_SET);
  // 2. 确保 LCD 片选默认拉高
  LCD_CS_Set();
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
// ================== 阶段 1: 录制 (OV7670 -> FIFO) ==================
    // 此时不需要屏幕操作，只看 VSYNC 和 FIFO
    
    // 1. 停止写入
    FIFO_WR_H(); 

    // 2. 等待 VSYNC 信号同步 (寻找帧的开始)
    // 如果当前是高电平，死等它变低 (避开脉冲中间)
    while(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_6) == GPIO_PIN_SET);
    // 死等它变高 (捕捉上升沿，表示新的一帧开始了)
    while(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_6) == GPIO_PIN_RESET);

    // 3. 开始录制
    FIFO_WRST_L(); // 写指针复位 (必须先复位)
    FIFO_WRST_H();
    FIFO_WR_L();   // 拉低 WR，开始允许 FIFO 写入数据

    // 4. 等待一帧录完
    // 等待 VSYNC 脉冲结束 (变低)
    while(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_6) == GPIO_PIN_SET);
    // 等待下一次 VSYNC 到来 (变高，表示这一帧结束了)
    while(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_6) == GPIO_PIN_RESET);
    
    FIFO_WR_H(); // 拉高 WR，停止写入 (锁存图像)
    
    // ================== 阶段 2: 显示 (FIFO -> STM32 -> LCD) ==================
    
    // 【关键修复1】打开 FIFO 输出 (OE = 0)
    // 只有拉低 PA4，FIFO 才会把数据放到 PB8-PB15 上！
    HAL_GPIO_WritePin(FIFO_OE_GPIO_Port, FIFO_OE_Pin, GPIO_PIN_RESET);

    // 1. 复位读指针 (RRST)
    FIFO_RRST_L();
    FIFO_RCK_L(); FIFO_RCK_H(); // 打一个时钟脉冲让复位生效
    FIFO_RRST_H();
    
    // 2. 设置 LCD 显示窗口 (全屏)
    LCD_Address_Set(0, 0, 319, 169); 
    
    // 3. 手动接管 CS 控制权 (防止 72MHz 下频繁跳变重启)
    LCD_CS_Clr(); // 拉低片选，开始传图
    LCD_DC_Set(); // 设置为数据模式

    // 4. 循环读取并发送像素
    // 进一步优化：调整FIFO读取时序，确保在时钟上升沿后读取
    for(int y = 0; y < 170; y++)
    {
        for(int x = 0; x < 320; x++)
        {
            // --- 读取高字节 ---
            FIFO_RCK_L();              // 拉低时钟
            delay_us(3);              // 等待数据建立
            FIFO_RCK_H();              // 拉高时钟（上升沿锁存）
            delay_us(2);              // 等待数据稳定
            pixel_buf[0] = (uint8_t)((GPIOB->IDR & 0xFF00) >> 8); 
            
            // --- 读取低字节 ---
            FIFO_RCK_L(); 
            delay_us(3);
            FIFO_RCK_H();
            delay_us(2);
            pixel_buf[1] = (uint8_t)((GPIOB->IDR & 0xFF00) >> 8); 
            
            // --- SPI 发送 ---
            HAL_SPI_Transmit(&hspi1, pixel_buf, 2, 10);
        }
    }
    
    // 5. 传输结束，释放 CS
    LCD_CS_Set();

    // 【关键修复2】关闭 FIFO 输出 (OE = 1)
    // 读完必须关掉，防止它干扰下一次录制或干扰其他引脚
    HAL_GPIO_WritePin(FIFO_OE_GPIO_Port, FIFO_OE_Pin, GPIO_PIN_SET);
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
