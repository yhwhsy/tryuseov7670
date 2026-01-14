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
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "lcd_st7789.h"
#include "lcd_st7789.h"
#include "ov7670.h"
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

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_SPI1_Init();
  /* USER CODE BEGIN 2 */
  
  LCD_Init();          // 初始化屏幕并打开背光
  LCD_Fill(0, 0, 320, 240, BLACK); // 清屏黑色
  cam_status = OV7670_Init();
  // 检查摄像头是否初始化成功
  if(cam_status == 0) {
      // 初始化成功，显示绿色方块提示
      LCD_Fill(0, 0, 20, 20, GREEN); 
  } else {
      // 初始化失败，显示红色方块提示 (检查 SCCB 接线！)
      LCD_Fill(0, 0, 20, 20, RED); 
      // 可以在这里死循环卡住，方便查错
  }
  
  HAL_Delay(1000); // 等待摄像头图像稳定
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    FIFO_WRST_L(); // 写指针复位
    FIFO_WRST_H();
    
    // 等待 VSYNC (帧同步)
    // VSYNC 为高电平脉冲，表示一帧结束。我们要等待它跳变。
    // 逻辑：等待低 -> 等待高 -> 等待低 (抓取完整的一帧)
    
    // 1. 如果当前已经是高电平，先死等它变低 (防止半路插入)
    while(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_6) == GPIO_PIN_SET);
    
    // 2. 等待 VSYNC 变高 (帧开始信号)
    while(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_6) == GPIO_PIN_RESET);
    
    // 3. 开始写入 FIFO
    FIFO_WR_L(); // 允许写入
    
    // 4. 等待 VSYNC 变低 (这一帧数据正在传输中...)
    while(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_6) == GPIO_PIN_SET);
    
    // 5. 等待 VSYNC 再次变高 (这一帧传输结束)
    while(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_6) == GPIO_PIN_RESET);
    
    // 6. 停止写入
    FIFO_WR_H(); // 禁止写入
    // ================= 阶段 B: 搬运 (FIFO -> TFT) =================
    
    FIFO_RRST_L(); // 复位读指针
    FIFO_RCK_L(); FIFO_RCK_H(); // 产生时钟生效
    FIFO_RRST_H();
    FIFO_OE_L();   // 允许输出
    
    // 1. 设置屏幕窗口：只写 320 x 170
    LCD_Address_Set(0, 0, 320-1, 170-1);
    
    LCD_CS_Clr();
    LCD_DC_Set(); // 写数据
    
    // 2. 双重循环搬运数据 (按行处理)
    // 摄像头输出 QVGA: 320 宽 x 240 高
    for(int y = 0; y < 240; y++)
    {
        // 每一行有 320 个像素
        for(int x = 0; x < 320; x++)
        {
            uint8_t h_data, l_data;
            uint16_t color;
            
            // 从 FIFO 读取 1个像素 (2字节)
            FIFO_RCK_L(); h_data = OV7670_DATA_READ(); FIFO_RCK_H();
            FIFO_RCK_L(); l_data = OV7670_DATA_READ(); FIFO_RCK_H();
            
            // --- 关键剪裁逻辑 ---
            // 只有当行数 y 小于 170 时，才发给屏幕
            // 超过 170 行的数据 (y=170~239)，虽然读出来了，但不发给屏幕
            if(y < 170)
            {
                color = (h_data << 8) | l_data;
                LCD_WR_DATA(color); 
            }
        }
    }
    
    LCD_CS_Set();
    FIFO_OE_H();
    
    // 稍微延时，或者直接进入下一帧
     HAL_Delay(10);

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
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV2;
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
