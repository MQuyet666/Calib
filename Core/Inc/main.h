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
#include "stm32l4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "event_queue.h"
#include "device_fsm.h"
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
/* UART initialization functions (called from uart_service for reinit) */
void MX_USART1_UART_Init(void);
void MX_USART2_UART_Init(void);
void MX_USART3_UART_Init(void);
/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/

/* USER CODE BEGIN Private defines */

/* Pin Definitions -----------------------------------------------------------*/
/* Button pins (GPIOC, input pull-up, active-low) */
#define BUTTON1_PIN                     GPIO_PIN_10
#define BUTTON1_GPIO_PORT              GPIOC
#define BUTTON2_PIN                     GPIO_PIN_11
#define BUTTON2_GPIO_PORT              GPIOC

/* LED pins (GPIOC, output push-pull) */
/* Detector 0 */
#define LED_D0_GREEN_PIN               GPIO_PIN_4
#define LED_D0_GREEN_GPIO_PORT         GPIOC
#define LED_D0_RED_PIN                 GPIO_PIN_5
#define LED_D0_RED_GPIO_PORT           GPIOC

/* Detector 1 */
#define LED_D1_GREEN_PIN               GPIO_PIN_8
#define LED_D1_GREEN_GPIO_PORT         GPIOC
#define LED_D1_RED_PIN                 GPIO_PIN_9
#define LED_D1_RED_GPIO_PORT           GPIOC

/* Detector 2 */
#define LED_D2_GREEN_PIN               GPIO_PIN_6
#define LED_D2_GREEN_GPIO_PORT         GPIOC
#define LED_D2_RED_PIN                 GPIO_PIN_7
#define LED_D2_RED_GPIO_PORT           GPIOC

/* RS485 Driver Enable pin (GPIOC, output push-pull) */
#define RS485_DE_PIN                   GPIO_PIN_2
#define RS485_DE_GPIO_PORT             GPIOC

/* UART pins are configured in MX_USARTx_UART_Init() */
/* USART1 (Detector 0): TX=PA9, RX=PA10 */
/* USART2 (Detector 1): TX=PA2, RX=PA3 */
/* USART3 (Detector 2): TX=PB10, RX=PB11 */
/* LPUART1 (PC comm): TX=PC1, RX=PC0 */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
