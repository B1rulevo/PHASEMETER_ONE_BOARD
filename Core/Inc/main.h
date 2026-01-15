/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include "stm32h7xx_hal.h"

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
#define DEBUG_MODE   1

#define u8   uint8_t
#define u16  uint16_t
#define u32  uint32_t

#define i8   int8_t
#define i16  int16_t
#define i32  int32_t
/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define SPI4_INT_Pin GPIO_PIN_3
#define SPI4_INT_GPIO_Port GPIOE
#define SPI4_INT_EXTI_IRQn EXTI3_IRQn
#define SPI4_CS_Pin GPIO_PIN_4
#define SPI4_CS_GPIO_Port GPIOE
#define SPI2_CS_Pin GPIO_PIN_0
#define SPI2_CS_GPIO_Port GPIOC
#define TRIG_Pin GPIO_PIN_2
#define TRIG_GPIO_Port GPIOA
#define TRIG_EXTI_IRQn EXTI2_IRQn
#define ERR_LED_Pin GPIO_PIN_13
#define ERR_LED_GPIO_Port GPIOD
#define USR_LED_Pin GPIO_PIN_14
#define USR_LED_GPIO_Port GPIOD
#define SPI3_CS_Pin GPIO_PIN_12
#define SPI3_CS_GPIO_Port GPIOC
#define SPI3_LED_Pin GPIO_PIN_0
#define SPI3_LED_GPIO_Port GPIOD
#define SPI3_RES_Pin GPIO_PIN_1
#define SPI3_RES_GPIO_Port GPIOD
#define SPI3_DC_Pin GPIO_PIN_2
#define SPI3_DC_GPIO_Port GPIOD
#define SPI1_CS_Pin GPIO_PIN_6
#define SPI1_CS_GPIO_Port GPIOB
#define SPI1_INT_Pin GPIO_PIN_7
#define SPI1_INT_GPIO_Port GPIOB
#define SPI1_INT_EXTI_IRQn EXTI9_5_IRQn

/* USER CODE BEGIN Private defines */
#define USR_LED_ON      HAL_GPIO_WritePin(USR_LED_GPIO_Port, USR_LED_Pin, GPIO_PIN_SET)
#define USR_LED_OFF     HAL_GPIO_WritePin(USR_LED_GPIO_Port, USR_LED_Pin, GPIO_PIN_RESET)
#define USR_LED_TOGGLE  HAL_GPIO_TogglePin(USR_LED_GPIO_Port, USR_LED_Pin)

#define ERR_LED_ON      HAL_GPIO_WritePin(ERR_LED_GPIO_Port, ERR_LED_Pin, GPIO_PIN_SET)
#define ERR_LED_OFF     HAL_GPIO_WritePin(ERR_LED_GPIO_Port, ERR_LED_Pin, GPIO_PIN_RESET)
#define ERR_LED_TOGGLE  HAL_GPIO_TogglePin(ERR_LED_GPIO_Port, ERR_LED_Pin)
/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
