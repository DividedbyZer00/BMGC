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
#include "usb_device.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include "usbd_custom_hid_if.h"
extern USBD_HandleTypeDef hUsbDeviceFS;
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define ADC_MIN       0
#define ADC_MAX       4095

#define JOYL_X_CENTER 2040
#define JOYL_Y_CENTER 2010
#define JOYR_X_CENTER 2040
#define JOYR_Y_CENTER 2010

#define DEADZONE      50

#define INVERT_JOYL_X 1
#define INVERT_JOYL_Y 1
#define INVERT_JOYR_X 1
#define INVERT_JOYR_Y 1

#define DEBUG_UART
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
/* Raw ADC values */
volatile uint32_t joyl_x_raw = 0;
volatile uint32_t joyl_y_raw = 0;
volatile uint32_t joyr_x_raw = 0;
volatile uint32_t joyr_y_raw = 0;

/* Mapped axis values: -127 to +127 */
volatile int32_t joyl_x_axis = 0;
volatile int32_t joyl_y_axis = 0;
volatile int32_t joyr_x_axis = 0;
volatile int32_t joyr_y_axis = 0;

/* Button states: 1 = released, 0 = pressed */
volatile GPIO_PinState l_sw_state;
volatile GPIO_PinState r_sw_state;
volatile GPIO_PinState btn_a_state;
volatile GPIO_PinState btn_b_state;
volatile GPIO_PinState btn_x_state;
volatile GPIO_PinState btn_y_state;

/* Button bitmask for future HID report */
volatile uint8_t button_mask = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_ADC1_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
int32_t map_axis(uint32_t raw, uint32_t center, uint32_t min_val, uint32_t max_val, uint8_t invert)
{
  int32_t output = 0;

  if (raw > center + DEADZONE)
  {
    output = ((int32_t)(raw - center) * 127) / (int32_t)(max_val - center);
  }
  else if (raw < center - DEADZONE)
  {
    output = -((int32_t)(center - raw) * 127) / (int32_t)(center - min_val);
  }
  else
  {
    output = 0;
  }

  if (output > 127) output = 127;
  if (output < -127) output = -127;

  if (invert)
  {
    output = -output;
  }

  return output;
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
  MX_ADC1_Init();
  MX_USB_DEVICE_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
#ifdef DEBUG_UART
  char uart_buf[80];
  uint32_t last_print = 0;
#endif
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	  /* Start 4-channel ADC scan */
	  HAL_ADC_Start(&hadc1);

	  /* Rank 1: Channel 0 / PA0 / JOYL_Y */
	  HAL_ADC_PollForConversion(&hadc1, HAL_MAX_DELAY);
	  joyl_y_raw = HAL_ADC_GetValue(&hadc1);

	  /* Rank 2: Channel 4 / PA4 / JOYL_X */
	  HAL_ADC_PollForConversion(&hadc1, HAL_MAX_DELAY);
	  joyl_x_raw = HAL_ADC_GetValue(&hadc1);

	  /* Rank 3: Channel 9 / PB1 / JOYR_X */
	  HAL_ADC_PollForConversion(&hadc1, HAL_MAX_DELAY);
	  joyr_x_raw = HAL_ADC_GetValue(&hadc1);

	  /* Rank 4: Channel 15 / PC5 / JOYR_Y */
	  HAL_ADC_PollForConversion(&hadc1, HAL_MAX_DELAY);
	  joyr_y_raw = HAL_ADC_GetValue(&hadc1);

	  HAL_ADC_Stop(&hadc1);

	  /* Map raw ADC values to -127 to +127 */
	  joyl_x_axis = map_axis(joyl_x_raw, JOYL_X_CENTER, ADC_MIN, ADC_MAX, INVERT_JOYL_X);
	  joyl_y_axis = map_axis(joyl_y_raw, JOYL_Y_CENTER, ADC_MIN, ADC_MAX, INVERT_JOYL_Y);
	  joyr_x_axis = map_axis(joyr_x_raw, JOYR_X_CENTER, ADC_MIN, ADC_MAX, INVERT_JOYR_X);
	  joyr_y_axis = map_axis(joyr_y_raw, JOYR_Y_CENTER, ADC_MIN, ADC_MAX, INVERT_JOYR_Y);


	  /* Read switches/buttons */
	  r_sw_state   = HAL_GPIO_ReadPin(R_SW_GPIO_Port, R_SW_Pin);
	  l_sw_state   = HAL_GPIO_ReadPin(L_SW_GPIO_Port, L_SW_Pin);
	  btn_a_state  = HAL_GPIO_ReadPin(BTN_A_GPIO_Port, BTN_A_Pin);
	  btn_b_state  = HAL_GPIO_ReadPin(BTN_B_GPIO_Port, BTN_B_Pin);
	  btn_x_state  = HAL_GPIO_ReadPin(BTN_X_GPIO_Port, BTN_X_Pin);
	  btn_y_state  = HAL_GPIO_ReadPin(BTN_Y_GPIO_Port, BTN_Y_Pin);

	  /* Build button mask: bit = 1 means pressed */
	  button_mask = 0;

	  if (btn_a_state == GPIO_PIN_RESET) button_mask |= (1 << 0);
	  if (btn_b_state == GPIO_PIN_RESET) button_mask |= (1 << 1);
	  if (btn_x_state == GPIO_PIN_RESET) button_mask |= (1 << 2);
	  if (btn_y_state == GPIO_PIN_RESET) button_mask |= (1 << 3);
	  if (l_sw_state  == GPIO_PIN_RESET) button_mask |= (1 << 4);
	  if (r_sw_state  == GPIO_PIN_RESET) button_mask |= (1 << 5);

#ifdef DEBUG_UART
	  if (HAL_GetTick() - last_print >= 100)   /* every 100 ms */
	  	  {
	  	    last_print = HAL_GetTick();
	  	    int len = snprintf(uart_buf, sizeof(uart_buf),
	  	                       "LX:%ld LY:%ld RX:%ld RY:%ld BTN:%02X\r\n",
	  	                       joyl_x_axis, joyl_y_axis,
	  	                       joyr_x_axis, joyr_y_axis,
	  	                       button_mask);
	  	    HAL_UART_Transmit(&huart2, (uint8_t *)uart_buf, (uint16_t)len, 20);
	  	  }
#endif

	  uint8_t report[5];

	  // Pack data into HID report
	  report[0] = button_mask;
	  report[1] = (int8_t)joyl_x_axis;
	  report[2] = (int8_t)joyl_y_axis;
	  report[3] = (int8_t)joyr_x_axis;
	  report[4] = (int8_t)joyr_y_axis;

	  // Send over USB
	  if (hUsbDeviceFS.dev_state == USBD_STATE_CONFIGURED)
	  {
	      USBD_CUSTOM_HID_SendReport(&hUsbDeviceFS, report, 5);
	  }

	  HAL_Delay(1);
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
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
  RCC_OscInitStruct.PLL.PLLQ = 7;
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

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion)
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = ENABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 4;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_0;
  sConfig.Rank = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_480CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_4;
  sConfig.Rank = 2;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_9;
  sConfig.Rank = 3;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_15;
  sConfig.Rank = 4;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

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
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pins : L_SW_Pin BTN_B_Pin BTN_X_Pin */
  GPIO_InitStruct.Pin = L_SW_Pin|BTN_B_Pin|BTN_X_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : R_SW_Pin */
  GPIO_InitStruct.Pin = R_SW_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(R_SW_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : BTN_Y_Pin BTN_A_Pin */
  GPIO_InitStruct.Pin = BTN_Y_Pin|BTN_A_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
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
