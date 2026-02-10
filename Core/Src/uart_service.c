/*
 * uart_service.c
 * UART service implementation
 */

#include "uart_service.h"
#include "event_queue.h"
#include "device_fsm.h"
#include "main.h"
#include <string.h>
#include <stdio.h>

// RX buffers for each detector (single byte at a time)
static uint8_t rx_byte[3];

// RS485 RX buffer (for PC commands)
static uint8_t rs485_rx_byte;

// RS485 DE pin control
#define RS485_DE_PIN    GPIO_PIN_2
#define RS485_DE_PORT   GPIOC

// UART initialization state
static bool detectors_uart_initialized = false;

void uart_service_init(void) {
    // Do NOT initialize detector UARTs at startup (power saving)
    // They will be initialized when needed (on button/RS485 command)
    detectors_uart_initialized = false;
    
    // Start receiving from PC via RS485 only
    HAL_UART_Receive_IT(&hlpuart1, &rs485_rx_byte, 1);
}

void uart_send_command(uint8_t detector_id, uint8_t cmd) {
    UART_HandleTypeDef* huart = uart_get_handle(detector_id);
    if (huart != NULL) {
        // Debug: Verify UART is initialized
        if (!detectors_uart_initialized) {
            char msg[60];
            snprintf(msg, sizeof(msg), "ERROR: UART not init before sending cmd 0x%02X!\r\n", cmd);
            HAL_GPIO_WritePin(RS485_DE_PORT, RS485_DE_PIN, GPIO_PIN_SET);
            HAL_UART_Transmit(&hlpuart1, (uint8_t*)msg, strlen(msg), 100);
            HAL_GPIO_WritePin(RS485_DE_PORT, RS485_DE_PIN, GPIO_PIN_RESET);
            return;
        }
        
        HAL_UART_Transmit(huart, &cmd, 1, 100);
        
        // Debug: Log command sent
        char msg[50];
        snprintf(msg, sizeof(msg), "Sent cmd 0x%02X\r\n", cmd);
        uart_send_to_pc(detector_id, (uint8_t*)msg, strlen(msg));
    }
}

void uart_send_to_pc(uint8_t detector_id, uint8_t* data, uint16_t len) {
    // RS485 requires DE pin high during transmission
    HAL_GPIO_WritePin(RS485_DE_PORT, RS485_DE_PIN, GPIO_PIN_SET);
    
    // Prefix message with detector ID
    char prefix[20];
    uint16_t prefix_len = snprintf(prefix, sizeof(prefix), "[Det %d] ", detector_id);
    HAL_UART_Transmit(&hlpuart1, (uint8_t*)prefix, prefix_len, 100);
    
    // Send data
    HAL_UART_Transmit(&hlpuart1, data, len, 500);
    
    // RS485 DE pin low after transmission
    HAL_Delay(1);  // Small delay to ensure TX complete
    HAL_GPIO_WritePin(RS485_DE_PORT, RS485_DE_PIN, GPIO_PIN_RESET);
}

UART_HandleTypeDef* uart_get_handle(uint8_t detector_id) {
    switch (detector_id) {
        case 0: return &huart1;  // USART1: PA9, PA10
        case 1: return &huart2;  // USART2: PA2, PA3
        case 2: return &huart3;  // USART3: PB10, PB11
        default: return NULL;
    }
}

void uart_rx_callback(UART_HandleTypeDef* huart) {
    // Handle RS485 (PC commands)
    if (huart == &hlpuart1) {
        // Check if received byte is a valid command (0x01 or 0x02)
        if (rs485_rx_byte == 0x01 || rs485_rx_byte == 0x02) {
            Event event = {
                .type = EVENT_PC_COMMAND,
                .detector_id = 0xFF,  // Broadcast to all detectors
                .data_len = 1
            };
            event.data[0] = rs485_rx_byte;
            event_queue_push(&event);
        }
        
        // Restart receiving for next command
        HAL_UART_Receive_IT(&hlpuart1, &rs485_rx_byte, 1);
        return;
    }
    
    uint8_t detector_id = 0xFF;
    
    // Determine which detector sent data
    if (huart == &huart1) {
        detector_id = 0;  // USART1
    } else if (huart == &huart2) {
        detector_id = 1;  // USART2
    } else if (huart == &huart3) {
        detector_id = 2;  // USART3
    } else {
        return;  // Unknown UART
    }
    
    Detector* det = fsm_get_detector(detector_id);
    if (det == NULL) {
        return;
    }
    
    uint8_t received_byte = rx_byte[detector_id];
    
    if (det->state == STATE_WAIT_ACK) {
        // Expecting ACK byte (0xA0)
        if (received_byte == ACK_BYTE) {
            Event event = {
                .type = EVENT_UART_RX,
                .detector_id = detector_id,
                .data_len = 1
            };
            event.data[0] = received_byte;
            event_queue_push(&event);
        } else {
            // Debug: Log unexpected byte while waiting for ACK
            char debug_msg[50];
            snprintf(debug_msg, sizeof(debug_msg), "Expected ACK(0xA0), got 0x%02X\r\n", received_byte);
            uart_send_to_pc(detector_id, (uint8_t*)debug_msg, strlen(debug_msg));
        }
    } 
    else if (det->state == STATE_CALIBRATING) {
        // Accumulate result frame bytes (12 bytes total)
        det->rx_buffer[det->rx_index++] = received_byte;
        
        if (det->rx_index >= RESULT_FRAME_SIZE) {
            // Complete frame received
            Event event = {
                .type = EVENT_UART_RX,
                .detector_id = detector_id,
                .data_len = RESULT_FRAME_SIZE
            };
            memcpy(event.data, det->rx_buffer, RESULT_FRAME_SIZE);
            event_queue_push(&event);
            
            det->rx_index = 0;  // Reset for next frame
        }
    }
    
    // Restart receiving for next byte
    HAL_UART_Receive_IT(huart, &rx_byte[detector_id], 1);
}

/**
 * @brief Deinitialize detector UARTs and pull TX/RX pins LOW
 *        to save power when idle
 */
void uart_detectors_deinit(void) {
    if (!detectors_uart_initialized) {
        return;  // Already deinitialized
    }
    
    // Deinitialize UART peripherals
    HAL_UART_DeInit(&huart1);
    HAL_UART_DeInit(&huart2);
    HAL_UART_DeInit(&huart3);
    
    // Configure TX/RX pins as GPIO output LOW to save power
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    // USART1: PA9 (TX), PA10 (RX) - Detector 0
    GPIO_InitStruct.Pin = GPIO_PIN_9 | GPIO_PIN_10;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_9 | GPIO_PIN_10, GPIO_PIN_RESET);
    
    // USART2: PA2 (TX), PA3 (RX) - Detector 2
    GPIO_InitStruct.Pin = GPIO_PIN_2 | GPIO_PIN_3;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_2 | GPIO_PIN_3, GPIO_PIN_RESET);
    
    // USART3: PB10 (TX), PB11 (RX) - Detector 1
    GPIO_InitStruct.Pin = GPIO_PIN_10 | GPIO_PIN_11;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10 | GPIO_PIN_11, GPIO_PIN_RESET);
    
    detectors_uart_initialized = false;
}

/**
 * @brief Reinitialize detector UARTs for communication
 */
void uart_detectors_reinit(void) {
    if (detectors_uart_initialized) {
        return;  // Already initialized
    }
    
    // Debug: Log reinit
    const char* msg = "[UART] Reinitializing detector UARTs...\r\n";
    HAL_GPIO_WritePin(RS485_DE_PORT, RS485_DE_PIN, GPIO_PIN_SET);
    HAL_UART_Transmit(&hlpuart1, (uint8_t*)msg, strlen(msg), 100);
    HAL_GPIO_WritePin(RS485_DE_PORT, RS485_DE_PIN, GPIO_PIN_RESET);
    
    // External declarations for init functions
    extern void MX_USART1_UART_Init(void);
    extern void MX_USART2_UART_Init(void);
    extern void MX_USART3_UART_Init(void);
    
    // Reinitialize UART peripherals
    MX_USART1_UART_Init();
    MX_USART2_UART_Init();
    MX_USART3_UART_Init();
    
    // Start receiving on all detector UARTs
    HAL_UART_Receive_IT(&huart1, &rx_byte[0], 1);
    HAL_UART_Receive_IT(&huart2, &rx_byte[1], 1);
    HAL_UART_Receive_IT(&huart3, &rx_byte[2], 1);
    
    detectors_uart_initialized = true;
}

/**
 * @brief Check if detector UARTs are initialized
 * @return true if initialized, false otherwise
 */
bool uart_detectors_are_initialized(void) {
    return detectors_uart_initialized;
}
