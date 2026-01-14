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
  HAL_Delay(1000); // 等待系统稳定
/* USER CODE BEGIN 2 */
  
  LCD_Init(); 
  LCD_Fill(0, 0, 320, 170, BLACK); // 先清屏
  
  // 1. 初始化摄像头
  cam_status = OV7670_Init();
  
  if(cam_status == 0) {
      LCD_Fill(0, 0, 20, 20, GREEN); // 确保这里是绿色！
      
      // 【新增】强制刷入 RGB565 配置
      OV7670_Force_RGB565();
      LCD_Fill(20, 0, 40, 20, BLUE); // 刷个蓝块提示配置完成
  }
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
   /* USER CODE BEGIN 3 */

    // ============================================================
    // 阶段 1: 完美的帧同步录制 (解决斜线问题)
    // ============================================================
    
    // 1. 允许写入，但先不复位指针
    FIFO_WR_L(); 
    
    // 2. 等待 VSYNC 变高 (上一帧结束，新一帧即将开始的空隙)
    //    OV7670 的 VSYNC 是正脉冲：平时低，帧同步时变高
    while(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_6) == GPIO_PIN_RESET);
    
    // 3. 【关键操作】在 VSYNC 高电平期间复位写指针
    //    确保写指针严格停在 0 位置，等待数据到来
    FIFO_WRST_L();
    FIFO_WRST_H(); // 指针归零完成
    
    // 4. 等待 VSYNC 变低 (新的一帧图像数据开始输出)
    while(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_6) == GPIO_PIN_SET);
    
    // --- 此时摄像头正在疯狂往 FIFO 写数据 ---
    
    // 5. 等待 VSYNC 再次变高 (这一帧录制结束)
    while(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_6) == GPIO_PIN_RESET);
    
    // 6. 立刻停止写入，锁定图像
    FIFO_WR_H();

    // ============================================================
    // 阶段 2: 稳定的数据搬运 (解决紫色/花屏问题)
    // ============================================================
    
    // 1. 复位读指针 (让 STM32 从头开始读)
    FIFO_RRST_L();
    FIFO_RCK_L();   // 产生一个时钟让复位生效
    FIFO_RCK_H();
    FIFO_RRST_H();
    
    // 2. 【核心修复】拉低 OE，把数据推到总线上！
    //    如果这一步没做，或者接触不良，读到的就是悬空紫色
    FIFO_OE_L(); 
    
    // 3. 设置屏幕窗口
    LCD_Address_Set(0, 0, 320-1, 170-1);
    LCD_CS_Clr();
    LCD_DC_Set();
    
    // 4. 读取数据
    // OV7670 QVGA = 320x240，我们需要读完这 240 行，但只显示前 170 行
    for(int y = 0; y < 240; y++)
    {
        for(int x = 0; x < 320; x++)
        {
            uint8_t h_data, l_data;
            
            // 读高字节
            FIFO_RCK_L();
            h_data = OV7670_DATA_READ(); // 读取 PB8-PB15
            FIFO_RCK_H();
            
            // 读低字节
            FIFO_RCK_L();
            l_data = OV7670_DATA_READ();
            FIFO_RCK_H();
            
            // 剪裁显示：只发送前 170 行
            if(y < 170)
            {
                // 组合颜色并发送
                LCD_WR_DATA((h_data << 8) | l_data);
            }
        }
    }
    
    LCD_CS_Set();
    
    // 5. 【重要】读完后关闭 OE，防止干扰下一帧录制
    FIFO_OE_H();
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

    // ============================================================
    // 阶段 1: 完美的帧同步录制 (解决斜线问题)
    // ============================================================
    
    // 1. 允许写入，但先不复位指针
    FIFO_WR_L(); 
    
    // 2. 等待 VSYNC 变高 (上一帧结束，新一帧即将开始的空隙)
    //    OV7670 的 VSYNC 是正脉冲：平时低，帧同步时变高
    while(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_6) == GPIO_PIN_RESET);
    
    // 3. 【关键操作】在 VSYNC 高电平期间复位写指针
    //    确保写指针严格停在 0 位置，等待数据到来
    FIFO_WRST_L();
    FIFO_WRST_H(); // 指针归零完成
    
    // 4. 等待 VSYNC 变低 (新的一帧图像数据开始输出)
    while(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_6) == GPIO_PIN_SET);
    
    // --- 此时摄像头正在疯狂往 FIFO 写数据 ---
    
    // 5. 等待 VSYNC 再次变高 (这一帧录制结束)
    while(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_6) == GPIO_PIN_RESET);
    
    // 6. 立刻停止写入，锁定图像
    FIFO_WR_H();

    // ============================================================
    // 阶段 2: 稳定的数据搬运 (解决紫色/花屏问题)
    // ============================================================
    
    // 1. 复位读指针 (让 STM32 从头开始读)
    FIFO_RRST_L();
    FIFO_RCK_L();   // 产生一个时钟让复位生效
    FIFO_RCK_H();
    FIFO_RRST_H();
    
    // 2. 【核心修复】拉低 OE，把数据推到总线上！
    //    如果这一步没做，或者接触不良，读到的就是悬空紫色
    FIFO_OE_L(); 
    
    // 3. 设置屏幕窗口
    LCD_Address_Set(0, 0, 320-1, 170-1);
    LCD_CS_Clr();
    LCD_DC_Set();
    
    // 4. 读取数据
    // OV7670 QVGA = 320x240，我们需要读完这 240 行，但只显示前 170 行
    for(int y = 0; y < 240; y++)
    {
        for(int x = 0; x < 320; x++)
        {
            uint8_t h_data, l_data;
            
            // 读高字节
            FIFO_RCK_L();
            h_data = OV7670_DATA_READ(); // 读取 PB8-PB15
            FIFO_RCK_H();
            
            // 读低字节
            FIFO_RCK_L();
            l_data = OV7670_DATA_READ();
            FIFO_RCK_H();
            
            // 剪裁显示：只发送前 170 行
            if(y < 170)
            {
                // 组合颜色并发送
                LCD_WR_DATA((h_data << 8) | l_data);
            }
        }
    }
    
    LCD_CS_Set();
    
    // 5. 【重要】读完后关闭 OE，防止干扰下一帧录制
    FIFO_OE_H();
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
