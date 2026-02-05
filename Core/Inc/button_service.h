/*
 * button_service.h
 * Button debounce and event generation service
 */

#ifndef BUTTON_SERVICE_H
#define BUTTON_SERVICE_H

#include <stdint.h>
#include <stdbool.h>
#include "stm32l4xx_hal.h"

// Button pin definitions
// Button 1 (External calib): PC10
// Button 2 (Internal calib): PC11

#define BUTTON1_PIN     GPIO_PIN_10
#define BUTTON1_PORT    GPIOC
#define BUTTON2_PIN     GPIO_PIN_11
#define BUTTON2_PORT    GPIOC

// Debounce time in milliseconds
#define BUTTON_DEBOUNCE_MS  50

// Button service functions
void button_service_init(void);
void button_gpio_callback(uint16_t GPIO_Pin);  // Called from GPIO EXTI interrupt

#endif // BUTTON_SERVICE_H
