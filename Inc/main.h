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
#define E22_BUSY_Pin GPIO_PIN_0
#define E22_BUSY_GPIO_Port GPIOC
#define E22_DIO1_Pin GPIO_PIN_1
#define E22_DIO1_GPIO_Port GPIOC
#define E22_DIO2_Pin GPIO_PIN_2
#define E22_DIO2_GPIO_Port GPIOC
#define E22_RXEN_Pin GPIO_PIN_3
#define E22_RXEN_GPIO_Port GPIOC
#define USER_LED1_Pin GPIO_PIN_0
#define USER_LED1_GPIO_Port GPIOA
#define USER_LED2_Pin GPIO_PIN_1
#define USER_LED2_GPIO_Port GPIOA
#define SPI1_NSS_Pin GPIO_PIN_4
#define SPI1_NSS_GPIO_Port GPIOA
#define IO1_98W_Pin GPIO_PIN_5
#define IO1_98W_GPIO_Port GPIOC
#define RESET_RFM98W_Pin GPIO_PIN_0
#define RESET_RFM98W_GPIO_Port GPIOB
#define SPI2_NSS_Pin GPIO_PIN_12
#define SPI2_NSS_GPIO_Port GPIOB
#define E22_TXEN_Pin GPIO_PIN_6
#define E22_TXEN_GPIO_Port GPIOC
#define RST_E22_900_Pin GPIO_PIN_7
#define RST_E22_900_GPIO_Port GPIOC
#define BUZZER_Pin GPIO_PIN_9
#define BUZZER_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
