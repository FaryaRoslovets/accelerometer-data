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
#include "crc.h"
#include "i2c.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include "ei_main.h"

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

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
#define MPU_ADDR (0x68 << 1)   // адрес датчика

// mpu_restart (моё) — сбросить связь с датчиком и заново его настроить
static void mpu_restart(void)
{
  // 1. выключить блок I2C
  HAL_I2C_DeInit(&hi2c1);

  // 2. сделать PB8 (провод SCL) обычной ножкой и 9 раз дёрнуть её
  GPIO_InitTypeDef pin = {0};
  pin.Pin   = GPIO_PIN_8;
  pin.Mode  = GPIO_MODE_OUTPUT_OD;
  pin.Pull  = GPIO_NOPULL;
  pin.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &pin);
  for (int i = 0; i < 9; i++) {
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_RESET);  // SCL вниз
    HAL_Delay(1);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_SET);    // SCL вверх
    HAL_Delay(1);
  }

  // 3. включить I2C заново
  MX_I2C1_Init();

  // 4. разбудить и настроить датчик
  uint8_t wake = 0, range = 0x08, filter = 4;
  HAL_I2C_Mem_Write(&hi2c1, MPU_ADDR, 0x6B, I2C_MEMADD_SIZE_8BIT, &wake, 1, 100);
  HAL_I2C_Mem_Write(&hi2c1, MPU_ADDR, 0x1C, I2C_MEMADD_SIZE_8BIT, &range, 1, 100);
  HAL_I2C_Mem_Write(&hi2c1, MPU_ADDR, 0x1A, I2C_MEMADD_SIZE_8BIT, &filter, 1, 100);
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
  MX_USART2_UART_Init();
  MX_I2C1_Init();
  MX_CRC_Init();
  /* USER CODE BEGIN 2 */
  GPIO_InitTypeDef led = {0};          // завести переменную под настройки
  led.Pin   = GPIO_PIN_5;              // какой вывод: 5
  led.Mode  = GPIO_MODE_OUTPUT_PP;     // режим: выход             // подтяжка: нет
  led.Speed = GPIO_SPEED_FREQ_LOW;     // скорость: низкая
  HAL_GPIO_Init(GPIOA, &led);          // применить к группе A


  HAL_Delay(100);   // дать датчику запуститься после включения
  mpu_restart();    // настроить датчик

  uint8_t b[6];                    // 6 байт от датчика: по 2 на ось
  char text[64];                   // строка для компьютера
  uint32_t next = HAL_GetTick();   // когда делать следующий замер

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	  while ((int32_t)(HAL_GetTick() - next) < 0) {}   // ждать своего момента
	  next += 16;                                       // каждые 16 мс

	  int n;   // длина строки
	  int r = 0;   // ответ модели: 0 — окно не полное, 1 — результат готов, -1 — ошибка
	  HAL_StatusTypeDef st = HAL_I2C_Mem_Read(&hi2c1, MPU_ADDR, 0x3B,
	                                          I2C_MEMADD_SIZE_8BIT, b, 6, 10);
	  int zeros = (b[0] | b[1] | b[2] | b[3] | b[4] | b[5]) == 0;
	  if (st == HAL_OK && !zeros)
	  {
	    float k = 9.80665f / 8192;
	    float x = (int16_t)(b[0] << 8 | b[1]) * k;
	    float y = (int16_t)(b[2] << 8 | b[3]) * k;
	    float z = (int16_t)(b[4] << 8 | b[5]) * k;
	    n = snprintf(text, sizeof text, "%.3f,%.3f,%.3f\r\n", x, y, z);

	    r = ei_add_sample(x, y, z);   // замер в модель
	  }
	  else
	  {
	    if (st != HAL_OK)
	      n = snprintf(text, sizeof text, "I2C error %d\r\n", st);
	    else
	      n = snprintf(text, sizeof text, "MPU zeros\r\n");
	    mpu_restart();
	    next = HAL_GetTick();

	  }

	  HAL_UART_Transmit(&huart2, (uint8_t *)text, n, 20);

	  if (r == 1)   // окно набралось — печатаем 4 вероятности
	  		  {
	  		    for (int i = 0; i < ei_label_count(); i++)
	  		    {
	  		      n = snprintf(text, sizeof text, "R,%s,%.2f\r\n", ei_label(i), ei_value(i));
	  		      HAL_UART_Transmit(&huart2, (uint8_t *)text, n, 20);
	  		    }
	  		  }
	  		  else if (r < 0)
	  		  {
	  		    n = snprintf(text, sizeof text, "R,error\r\n");
	  		    HAL_UART_Transmit(&huart2, (uint8_t *)text, n, 20);
	  		  }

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
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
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
