/*
 * device_fsm.c
 * Finite State Machine implementation for each detector
 */

#include "device_fsm.h"
#include "uart_service.h"
#include "led_service.h"
#include <string.h>

// Global detector array
static Detector detectors[NUM_DETECTORS];

// Forward declarations
static void handle_button_event(Detector* det, uint8_t detector_id, Event* event);
static void handle_uart_rx_event(Detector* det, uint8_t detector_id, Event* event);
static void handle_timeout_ack(Detector* det, uint8_t detector_id);
static void handle_timeout_calib(Detector* det, uint8_t detector_id);
static void transition_to_wait_ack(Detector* det, uint8_t detector_id, uint8_t cmd);
static void transition_to_calibrating(Detector* det, uint8_t detector_id);
static void transition_to_idle(Detector* det, uint8_t detector_id);
static void process_result_frame(Detector* det, uint8_t detector_id);
static uint16_t calculate_crc16_modbus(uint8_t *data, uint16_t length);
static bool all_detectors_idle(void);

void fsm_init(void) {
    for (int i = 0; i < NUM_DETECTORS; i++) {
        detectors[i].state = STATE_IDLE;
        detectors[i].cmd_type = 0;
        detectors[i].retry_count = 0;
        detectors[i].timeout_counter = 0;
        detectors[i].rx_index = 0;
        memset(detectors[i].rx_buffer, 0, RESULT_FRAME_SIZE);
    }
}

void fsm_handle_event(Detector* det, uint8_t detector_id, Event* event) {
    switch (event->type) {
        case EVENT_BUTTON1_PRESSED:
        case EVENT_BUTTON2_PRESSED:
            handle_button_event(det, detector_id, event);
            break;
            
        case EVENT_UART_RX:
            handle_uart_rx_event(det, detector_id, event);
            break;
            
        case EVENT_TIMEOUT_ACK:
            handle_timeout_ack(det, detector_id);
            break;
            
        case EVENT_TIMEOUT_CALIB:
            handle_timeout_calib(det, detector_id);
            break;
    }
}

void fsm_timer_tick(void) {
    for (int i = 0; i < NUM_DETECTORS; i++) {
        Detector* det = &detectors[i];
        
        if (det->state == STATE_IDLE) {
            continue;
        }
        
        det->timeout_counter++;
        
        // Check for ACK timeout
        if (det->state == STATE_WAIT_ACK && det->timeout_counter >= ACK_TIMEOUT_MS) {
            Event timeout_event = {
                .type = EVENT_TIMEOUT_ACK,
                .detector_id = i,
                .data_len = 0
            };
            event_queue_push(&timeout_event);
            det->timeout_counter = 0;  // Reset for retry
        }
        
        // Check for calibration timeout
        if (det->state == STATE_CALIBRATING && det->timeout_counter >= CALIB_TIMEOUT_MS) {
            Event timeout_event = {
                .type = EVENT_TIMEOUT_CALIB,
                .detector_id = i,
                .data_len = 0
            };
            event_queue_push(&timeout_event);
            det->timeout_counter = 0;
        }
    }
}

Detector* fsm_get_detector(uint8_t detector_id) {
    if (detector_id < NUM_DETECTORS) {
        return &detectors[detector_id];
    }
    return NULL;
}

const char* fsm_get_state_name(DetectorState state) {
    switch (state) {
        case STATE_IDLE:        return "IDLE";
        case STATE_WAIT_ACK:    return "WAIT_ACK";
        case STATE_CALIBRATING: return "CALIBRATING";
        default:                return "UNKNOWN";
    }
}

// ========== Private Functions ==========

static void handle_button_event(Detector* det, uint8_t detector_id, Event* event) {
    if (det->state != STATE_IDLE) {
        return;  // Only process button in IDLE state
    }
    
    // NOTE: UART reinit is handled once in main loop before broadcast
    // to avoid multiple reinit calls and delays
    
    uint8_t cmd = (event->type == EVENT_BUTTON1_PRESSED) ? 
                   CMD_CALIB_EXTERNAL : CMD_CALIB_INTERNAL;
    
    transition_to_wait_ack(det, detector_id, cmd);
}

static void handle_uart_rx_event(Detector* det, uint8_t detector_id, Event* event) {
    if (det->state == STATE_WAIT_ACK) {
        // Check for ACK byte
        if (event->data_len == 1 && event->data[0] == ACK_BYTE) {
            transition_to_calibrating(det, detector_id);
        }
    } 
    else if (det->state == STATE_CALIBRATING) {
        // Receiving result frame (12 bytes)
        if (event->data_len == RESULT_FRAME_SIZE) {
            memcpy(det->rx_buffer, event->data, RESULT_FRAME_SIZE);
            process_result_frame(det, detector_id);
        }
    }
}

static void handle_timeout_ack(Detector* det, uint8_t detector_id) {
    if (det->state != STATE_WAIT_ACK) {
        return;
    }
    
    if (det->retry_count < 1) {
        // Retry: resend command
        det->retry_count++;
        uart_send_command(detector_id, det->cmd_type);
        det->timeout_counter = 0;
    } else {
        // Max retries reached: report error
        uart_send_to_pc(detector_id, (uint8_t*)"ACK timeout\r\n", 13);
        led_set_error(detector_id, true);  // Red blink 5Hz
        transition_to_idle(det, detector_id);
    }
}

static void handle_timeout_calib(Detector* det, uint8_t detector_id) {
    if (det->state != STATE_CALIBRATING) {
        return;
    }
    
    // Calibration timeout
    uart_send_to_pc(detector_id, (uint8_t*)"Calib timeout\r\n", 15);
    led_set_error(detector_id, true);  // Red blink 5Hz
    transition_to_idle(det, detector_id);
}

static void transition_to_wait_ack(Detector* det, uint8_t detector_id, uint8_t cmd) {
    det->state = STATE_WAIT_ACK;
    det->cmd_type = cmd;
    det->retry_count = 0;
    det->timeout_counter = 0;
    det->rx_index = 0;
    
    // Send command to detector immediately (no blocking delay)
    // UART RX interrupt is already active from reinit
    uart_send_command(detector_id, cmd);
    
    // Turn off LEDs
    led_set_state(detector_id, LED_STATE_OFF);
}

static void transition_to_calibrating(Detector* det, uint8_t detector_id) {
    det->state = STATE_CALIBRATING;
    det->timeout_counter = 0;
    det->rx_index = 0;
    
    // Green blink 2Hz
    led_set_state(detector_id, LED_STATE_CALIBRATING);
}

static void transition_to_idle(Detector* det, uint8_t detector_id) {
    det->state = STATE_IDLE;
    det->cmd_type = 0;
    det->retry_count = 0;
    det->timeout_counter = 0;
    det->rx_index = 0;
    
    // Check if all detectors are idle, if so deinitialize UARTs to save power
    if (all_detectors_idle()) {
        uart_detectors_deinit();
    }
}

static void process_result_frame(Detector* det, uint8_t detector_id) {
    // Frame format: [Serial(6)] [Result(2)] [Threshold(2)] [CRC16(2)]
    // Total: 12 bytes
    
    // Check CRC16 MODBUS (bytes 10-11: CRC_L, CRC_H) of first 10 bytes
    uint16_t calculated_crc = calculate_crc16_modbus(det->rx_buffer, 10);
    uint16_t received_crc = det->rx_buffer[10] | (det->rx_buffer[11] << 8);
    if (calculated_crc != received_crc) {
        uart_send_to_pc(detector_id, (uint8_t*)"CRC16 error\r\n", 14);
        led_set_state(detector_id, LED_STATE_FAIL);
        transition_to_idle(det, detector_id);
        return;
    }
    
    // Extract result code (bytes 6-7, little-endian)
    uint16_t result_code = det->rx_buffer[6] | (det->rx_buffer[7] << 8);
    
    // Extract calibration threshold (bytes 8-9, little-endian)
    uint16_t calib_threshold = det->rx_buffer[8] | (det->rx_buffer[9] << 8);
    (void)calib_threshold; // Reserved for future logging/debugging
    
    // Check result code
    if (result_code == RESP_SUCCESS) {
        uart_send_to_pc(detector_id, (uint8_t*)"Calibration SUCCESS\r\n", 21);
        led_set_state(detector_id, LED_STATE_SUCCESS);
    } else if (result_code == RESP_FAIL) {
        uart_send_to_pc(detector_id, (uint8_t*)"Calibration FAIL\r\n", 18);
        led_set_state(detector_id, LED_STATE_FAIL);
    } else if (result_code == RESP_TIMEOUT) {
        uart_send_to_pc(detector_id, (uint8_t*)"Calibration TIMEOUT\r\n", 21);
        led_set_state(detector_id, LED_STATE_ERROR);
    } else {
        uart_send_to_pc(detector_id, (uint8_t*)"Unknown result code\r\n", 21);
        led_set_state(detector_id, LED_STATE_FAIL);
    }
    
    // Send full frame to PC for logging
    uart_send_to_pc(detector_id, det->rx_buffer, RESULT_FRAME_SIZE);
    uart_send_to_pc(detector_id, (uint8_t*)"\r\n", 2);
    
    transition_to_idle(det, detector_id);
}

/**
 * @brief          Calculate CRC16 MODBUS checksum
 * @details        Calculate CRC16 MODBUS for data integrity verification
 *                 Polynomial: 0xA001 (reversed 0x8005)
 *                 Initial value: 0xFFFF
 * @param[in]      data - pointer to data buffer
 * @param[in]      length - length of data in bytes
 * @return         16-bit CRC value
 */
static uint16_t calculate_crc16_modbus(uint8_t *data, uint16_t length) {
    uint16_t crc = 0xFFFF;

    for (uint16_t i = 0; i < length; i++) {
        crc ^= data[i];
        for (uint8_t j = 0; j < 8; j++) {
            if (crc & 0x0001) {
                crc = (crc >> 1) ^ 0xA001;
            } else {
                crc >>= 1;
            }
        }
    }

    return crc;
}

/**
 * @brief Check if all detectors are in IDLE state
 * @return true if all detectors are idle, false otherwise
 */
static bool all_detectors_idle(void) {
    for (int i = 0; i < NUM_DETECTORS; i++) {
        if (detectors[i].state != STATE_IDLE) {
            return false;
        }
    }
    return true;
}
