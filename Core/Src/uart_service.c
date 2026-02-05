/*
 * uart_service.c
 * UART service implementation
 */

#include "uart_service.h"
#include "event_queue.h"
#include "device_fsm.h"
#include "main.h"
#include <string.h>

// RX buffers for each detector (single byte at a time)
static uint8_t rx_byte[3];

// RS485 RX buffer (for PC commands)
static uint8_t rs485_rx_byte;

// RS485 DE pin control
#define RS485_DE_PIN    GPIO_PIN_2
#define RS485_DE_PORT   GPIOC

void uart_service_init(void) {
    // Start receiving on all detector UARTs (interrupt mode)
    HAL_UART_Receive_IT(&huart1, &rx_byte[0], 1);
    HAL_UART_Receive_IT(&huart2, &rx_byte[1], 1);
    HAL_UART_Receive_IT(&huart3, &rx_byte[2], 1);
    
    // Start receiving from PC via RS485
    HAL_UART_Receive_IT(&hlpuart1, &rs485_rx_byte, 1);
}

void uart_send_command(uint8_t detector_id, uint8_t cmd) {
    UART_HandleTypeDef* huart = uart_get_handle(detector_id);
    if (huart != NULL) {
        HAL_UART_Transmit(huart, &cmd, 1, 100);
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
        case 0: return &huart1;
        case 1: return &huart3;
        case 2: return &huart2;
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
        detector_id = 0;
    } else if (huart == &huart3) {
        detector_id = 1;
    } else if (huart == &huart2) {
        detector_id = 2;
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
