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
#include "stdbool.h"
#include "stdlib.h"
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

volatile uint8_t volume = 0;

uint8_t step1 = 5;
uint8_t step2 = 10;
uint8_t step3 = 20;

volatile uint8_t touch_queue[16];
volatile uint8_t queue_head = 0;
volatile uint8_t queue_tail = 0;

uint8_t active_mask = 0;

uint8_t origin_key = 0;
uint8_t last_key = 0;
uint8_t base_volume = 0;

bool gesture_active = false;
bool release_pending = false;

uint32_t release_tick = 0;

volatile uint32_t rising_count[4] = {0};
volatile uint32_t falling_count[4] = {0};

volatile uint32_t processed_count = 0;

volatile uint32_t queue_overflow_count = 0;

uint16_t increment_ms = 300;
uint32_t increment_tick = 0;

uint32_t notify_tick = 0;
uint16_t notify_ms = 50;

bool notify_active = false;

int16_t repeat_step = 0;
uint8_t repeat_key = 0;

bool repeat_active = false;


/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void set_step1(uint8_t val){
	if (val<100){
		step1 = val;
	}
}

void set_step2(uint8_t val){
	if (val<100){
		step2 = val;
	}
}

void set_step3(uint8_t val){
	if (val<100){
		step3 = val;
	}
}

void NotifyVolumeChange(void)
{
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_3, GPIO_PIN_SET);
    notify_tick = HAL_GetTick();
    notify_active = true;
}


void ProcessTouch(uint8_t key)
{
    if (!gesture_active)
    {
        origin_key = key;
        last_key = key;
        base_volume = volume;
        gesture_active = true;

        repeat_active = false;
        repeat_step = 0;
        repeat_key = 0;

        processed_count++;
        return;
    }

    if (key == last_key)
        return;

    int8_t distance = (int8_t)key - (int8_t)origin_key;
    int16_t delta = 0;

    switch (abs(distance))
    {
        case 1: delta = step1; break;
        case 2: delta = step2; break;
        case 3: delta = step3; break;
    }

    if (distance < 0)
        delta = -delta;

    int16_t result = (int16_t)base_volume + delta;

    if (result > 100) result = 100;
    if (result < 0) result = 0;

    if (volume != (uint8_t)result)
    {
        volume = (uint8_t)result;
        NotifyVolumeChange();
    }

    repeat_step = delta;
    repeat_key = key;
    repeat_active = (delta != 0);
    increment_tick = HAL_GetTick();

    last_key = key;
    processed_count++;
}

void QueueTouchEvent(uint8_t event)
{
    uint8_t next = (queue_head + 1) & 0x0F;

    if (next != queue_tail)
    {
        touch_queue[queue_head] = event;
        queue_head = next;
    }
    else
    {
        queue_overflow_count++;
    }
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
  /* USER CODE BEGIN 2 */

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	  while (queue_tail != queue_head)
	  {
		  uint8_t event = touch_queue[queue_tail];
		  queue_tail = (queue_tail + 1) & 0x0F;

		  uint8_t key = event & 0x0F;
		  uint8_t mask = 1U << (key - 1);

		  if (event < 16)
		  {
			  active_mask |= mask;
			  release_pending = false;

			  ProcessTouch(key);
		  }
		  else
		  {
			  active_mask &= ~mask;

			  if (active_mask == 0 && gesture_active)
			  {
				  release_tick = HAL_GetTick();
				  release_pending = true;
			  }
		  }
	  }

	  if (repeat_active)
	  {
	      uint8_t repeat_mask = 1U << (repeat_key - 1);

	      if (active_mask & repeat_mask)
	      {
	          uint32_t current_tick = HAL_GetTick();

	          if (current_tick - increment_tick >= increment_ms)
	          {
	              increment_tick = current_tick;

	              int16_t result = (int16_t)volume + repeat_step;

	              if (result > 100) result = 100;
	              if (result < 0) result = 0;

	              if (volume != (uint8_t)result)
	              {
	                  volume = (uint8_t)result;
	                  NotifyVolumeChange();
	              }
	          }
	      }
	      else
	      {
	          repeat_active = false;
	      }
	  }

	  if (release_pending &&
	      HAL_GetTick() - release_tick >= 200)
	  {
	      gesture_active = false;
	      release_pending = false;
	      origin_key = 0;
	      last_key = 0;

	      repeat_active = false;
	      repeat_step = 0;
	      repeat_key = 0;
	  }

	  if (notify_active &&
	      HAL_GetTick() - notify_tick >= notify_ms)
	  {
	      HAL_GPIO_WritePin(GPIOA, GPIO_PIN_3, GPIO_PIN_RESET);
	      notify_active = false;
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
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSIDiv = RCC_HSI_DIV1;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV1;
  RCC_OscInitStruct.PLL.PLLN = 8;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_3, GPIO_PIN_RESET);

  /*Configure GPIO pin : PA3 */
  GPIO_InitStruct.Pin = GPIO_PIN_3;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : PA4 PA5 PA6 PA7 */
  GPIO_InitStruct.Pin = GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_7;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING_FALLING;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI4_15_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI4_15_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

void HAL_GPIO_EXTI_Rising_Callback(uint16_t GPIO_Pin)
{
    switch (GPIO_Pin)
    {
        case GPIO_PIN_4:
            rising_count[0]++;
            QueueTouchEvent(1);
            break;

        case GPIO_PIN_5:
            rising_count[1]++;
            QueueTouchEvent(2);
            break;

        case GPIO_PIN_6:
            rising_count[2]++;
            QueueTouchEvent(3);
            break;

        case GPIO_PIN_7:
            rising_count[3]++;
            QueueTouchEvent(4);
            break;
    }
}

void HAL_GPIO_EXTI_Falling_Callback(uint16_t GPIO_Pin)
{
    switch (GPIO_Pin)
    {
        case GPIO_PIN_4:
            falling_count[0]++;
            QueueTouchEvent(17);
            break;

        case GPIO_PIN_5:
        	falling_count[1]++;
            QueueTouchEvent(18);
            break;

        case GPIO_PIN_6:
        	falling_count[2]++;
            QueueTouchEvent(19);
            break;

        case GPIO_PIN_7:
        	falling_count[3]++;
            QueueTouchEvent(20);
            break;
    }
}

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
