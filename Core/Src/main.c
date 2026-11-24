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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include "st7735.h"
#include "fonts.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
 SPI_HandleTypeDef hspi1;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_SPI1_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/* USER CODE BEGIN 0 */

/* --- 螢幕與網格尺寸定義 --- */
#define LCD_W  160
#define LCD_H  128

/* 7x5 網格計算：每個格子寬約 22 px、高約 25 px */
#define CELL_W 23  // 22
#define CELL_H 26  // 25

/* 將網格座標 (gx, gy) 換算成該格左上角的螢幕像素 (px, py) */
#define GET_PX(gx) ((gx) * CELL_W)
#define GET_PY(gy) ((gy) * CELL_H)

/* --- 繪圖函式實作 --- */

/* 繪製我方戰機（機頭朝右） */
void LCD_Draw_Player(uint8_t gx, uint8_t gy) {
    uint16_t px = GET_PX(gx);
    uint16_t py = GET_PY(gy);
    uint16_t mid_y = py + (CELL_H / 2);

    // 1. 上下機翼（白色，靠近左側）
    ST7735_FillRectangleFast(px + 2, py + 3, 6, CELL_H - 6, ST7735_WHITE);
    // 2. 主機身（青藍色，橫向）
    ST7735_FillRectangleFast(px + 4, mid_y - 3, CELL_W - 8, 6, ST7735_CYAN);
    // 3. 機頭尖端（白色）
    ST7735_FillRectangleFast(px + CELL_W - 5, mid_y - 1, 4, 3, ST7735_WHITE);
}

/* 繪製敵方戰機（固定在 6, 2，機頭朝左） */
void LCD_Draw_Enemy(uint8_t gx, uint8_t gy) {
    uint16_t px = GET_PX(gx);
    uint16_t py = GET_PY(gy);
    uint16_t mid_y = py + (CELL_H / 2);

    // 1. 敵機厚重機翼（紅色）
    ST7735_FillRectangleFast(px + 8, py + 2, 10, CELL_H - 4, ST7735_RED);
    // 2. 朝左雙炮管（紅色）
    ST7735_FillRectangleFast(px + 2, py + 5, 8, 3, ST7735_RED);
    ST7735_FillRectangleFast(px + 2, py + CELL_H - 8, 8, 3, ST7735_RED);
    // 3. 中央能量核心（亮黃色）
    ST7735_FillRectangleFast(px + 10, mid_y - 3, 6, 6, ST7735_YELLOW);
}

/* 繪製敵方子彈 */
void LCD_Draw_Bullet(uint8_t gx, uint8_t gy) {
    uint16_t px = GET_PX(gx);
    uint16_t py = GET_PY(gy);
    uint16_t cx = px + (CELL_W / 2);
    uint16_t cy = py + (CELL_H / 2);

    // 內外圈兩色相疊，橘紅色外框 + 黃色內核 (沒有定義橘色，這裡用紅色代替)
    ST7735_FillRectangleFast(cx - 4, cy - 4, 8, 8, ST7735_RED);
    ST7735_FillRectangleFast(cx - 2, cy - 2, 4, 4, ST7735_YELLOW);
}

/* 繪製測試用棋盤格背景 */
void LCD_Draw_Checkerboard(void) {
    // 定義一個深灰色當作淺色格 (RGB565: 0x4208)
    uint16_t COLOR_DARK_GRAY = ST7735_COLOR565(64, 64, 64);

    for (uint8_t x = 0; x < 7; x++) {
        for (uint8_t y = 0; y < 5; y++) {
            uint16_t px = GET_PX(x);
            uint16_t py = GET_PY(y);

            // 灰黑相間
            if ((x + y) % 2 == 0) {
                ST7735_FillRectangleFast(px, py, CELL_W, CELL_H, COLOR_DARK_GRAY);
            } else {
                ST7735_FillRectangleFast(px, py, CELL_W, CELL_H, ST7735_BLACK);
            }
        }
    }
}

/* USER CODE END 0 */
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
  /* USER CODE BEGIN 2 */

    /* 1. 初始化螢幕 */
    ST7735_Init();

    /* 2. 畫出背景格線 (方便除錯，正式遊戲可改為 ST7735_FillScreenFast(ST7735_BLACK)) */
    LCD_Draw_Checkerboard();

    /* 3. 畫出我方戰機：左側中央 (x=0, y=2) */
    LCD_Draw_Player(0, 2);

    /* 4. 畫出敵方戰機：右側中央 (x=6, y=2) */
    LCD_Draw_Enemy(6, 2);

    /* 5. 畫出幾顆測試用子彈 (隨機挑選幾個格子) */
    LCD_Draw_Bullet(2, 0); // 上方子彈
    LCD_Draw_Bullet(4, 2); // 中間子彈 (朝向我方)
    LCD_Draw_Bullet(3, 4); // 下方子彈

    /* USER CODE END 2 */
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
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

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLLMUL_4;
  RCC_OscInitStruct.PLL.PLLDIV = RCC_PLLDIV_2;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_2;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 7;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2, GPIO_PIN_RESET);

  /*Configure GPIO pins : PB0 PB1 PB2 */
  GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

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

#ifdef  USE_FULL_ASSERT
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
