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
#include "stm32wbxx_hal.h"

#include "app_conf.h"
#include "app_entry.h"
#include "app_common.h"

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
#define CAN_CS_Pin GPIO_PIN_4
#define CAN_CS_GPIO_Port GPIOA
#define TURN_L_N_Pin GPIO_PIN_8
#define TURN_L_N_GPIO_Port GPIOA
#define TURN_L_N_EXTI_IRQn EXTI9_5_IRQn
#define RPM_Pin GPIO_PIN_1
#define RPM_GPIO_Port GPIOA
#define SPI_MISO_Pin GPIO_PIN_6
#define SPI_MISO_GPIO_Port GPIOA
#define AUX_IO_Pin GPIO_PIN_2
#define AUX_IO_GPIO_Port GPIOA
#define HIBEAM_N_Pin GPIO_PIN_8
#define HIBEAM_N_GPIO_Port GPIOB
#define TURN_R_N_Pin GPIO_PIN_7
#define TURN_R_N_GPIO_Port GPIOB
#define TURN_R_N_EXTI_IRQn EXTI9_5_IRQn
#define FLASH_CS_Pin GPIO_PIN_5
#define FLASH_CS_GPIO_Port GPIOB
#define UART_TX_Pin GPIO_PIN_6
#define UART_TX_GPIO_Port GPIOB
#define OILT_SENSE_Pin GPIO_PIN_3
#define OILT_SENSE_GPIO_Port GPIOA
#define SPI_MOSI_Pin GPIO_PIN_7
#define SPI_MOSI_GPIO_Port GPIOA
#define CAN_INT_Pin GPIO_PIN_12
#define CAN_INT_GPIO_Port GPIOA
#define CAN_INT_EXTI_IRQn EXTI15_10_IRQn
#define OIL_LOW_Pin GPIO_PIN_11
#define OIL_LOW_GPIO_Port GPIOA
#define FRAM_CS_Pin GPIO_PIN_4
#define FRAM_CS_GPIO_Port GPIOB
#define SWCLK_Pin GPIO_PIN_14
#define SWCLK_GPIO_Port GPIOA
#define SWDIO_Pin GPIO_PIN_13
#define SWDIO_GPIO_Port GPIOA
#define NEUTRAL_Pin GPIO_PIN_10
#define NEUTRAL_GPIO_Port GPIOA
#define SPEED_N_Pin GPIO_PIN_0
#define SPEED_N_GPIO_Port GPIOA
#define VIN_SENSE_Pin GPIO_PIN_9
#define VIN_SENSE_GPIO_Port GPIOA
#define SPI_SCK_Pin GPIO_PIN_5
#define SPI_SCK_GPIO_Port GPIOA
#define STATUS_LED_Pin GPIO_PIN_0
#define STATUS_LED_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
