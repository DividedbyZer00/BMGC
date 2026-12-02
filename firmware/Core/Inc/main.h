/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define L_SW_Pin GPIO_PIN_3
#define L_SW_GPIO_Port GPIOC
#define JOYL_Y_Pin GPIO_PIN_0
#define JOYL_Y_GPIO_Port GPIOA
#define JOYL_X_Pin GPIO_PIN_4
#define JOYL_X_GPIO_Port GPIOA
#define R_SW_Pin GPIO_PIN_7
#define R_SW_GPIO_Port GPIOA
#define JOYR_Y_Pin GPIO_PIN_5
#define JOYR_Y_GPIO_Port GPIOC
#define JOYR_X_Pin GPIO_PIN_1
#define JOYR_X_GPIO_Port GPIOB
#define BTN_Y_Pin GPIO_PIN_12
#define BTN_Y_GPIO_Port GPIOB
#define BTN_A_Pin GPIO_PIN_14
#define BTN_A_GPIO_Port GPIOB
#define BTN_B_Pin GPIO_PIN_6
#define BTN_B_GPIO_Port GPIOC
#define BTN_X_Pin GPIO_PIN_8
#define BTN_X_GPIO_Port GPIOC

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
