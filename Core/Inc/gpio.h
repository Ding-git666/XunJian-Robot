/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    gpio.h
  * @brief   This file contains all the function prototypes for
  *          the gpio.c file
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
#ifndef __GPIO_H__
#define __GPIO_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* USER CODE BEGIN Private defines */

// Relay pins
#define PA5_Pin        GPIO_PIN_5
#define PA5_GPIO_Port  GPIOA

#define PB0_Pin        GPIO_PIN_0
#define PB0_GPIO_Port  GPIOB

#define PB1_Pin        GPIO_PIN_1
#define PB1_GPIO_Port  GPIOB

#define PC0_Pin        GPIO_PIN_0
#define PC0_GPIO_Port  GPIOC

#define PD8_Pin        GPIO_PIN_8
#define PD8_GPIO_Port  GPIOD

// Sensor pin
#define PA3_Pin        GPIO_PIN_3
#define PA3_GPIO_Port  GPIOA

/* USER CODE END Private defines */

void MX_GPIO_Init(void);

/* USER CODE BEGIN Prototypes */

/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif
#endif /* __GPIO_H__ */
