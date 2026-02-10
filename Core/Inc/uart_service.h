/*
 * uart_service.h
 * UART service for detector communication and PC reporting
 */

#ifndef UART_SERVICE_H
#define UART_SERVICE_H

#include <stdint.h>
#include <stdbool.h>
#include "stm32l4xx_hal.h"

// UART handles (defined in main.c)
extern UART_HandleTypeDef huart1;  // Detector 0
extern UART_HandleTypeDef huart2;  // Detector 1
extern UART_HandleTypeDef huart3;  // Detector 2
extern UART_HandleTypeDef hlpuart1; // RS485 to PC

// UART service functions
void uart_service_init(void);
void uart_send_command(uint8_t detector_id, uint8_t cmd);
void uart_send_to_pc(uint8_t detector_id, uint8_t* data, uint16_t len);
UART_HandleTypeDef* uart_get_handle(uint8_t detector_id);

// UART power management
void uart_detectors_deinit(void);
void uart_detectors_reinit(void);
bool uart_detectors_are_initialized(void);

// Called from UART RX interrupt
void uart_rx_callback(UART_HandleTypeDef* huart);

#endif // UART_SERVICE_H
