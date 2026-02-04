/*
 * event_queue.h
 * Thread-safe FIFO event queue for interrupt-to-main-loop communication
 */

#ifndef EVENT_QUEUE_H
#define EVENT_QUEUE_H

#include <stdint.h>
#include <stdbool.h>

// Event types
typedef enum {
    EVENT_BUTTON1_PRESSED,      // External calibration button
    EVENT_BUTTON2_PRESSED,      // Internal calibration button
    EVENT_PC_COMMAND,           // Command from PC via RS485
    EVENT_UART_RX,              // UART received data (ACK or result frame)
    EVENT_TIMEOUT_ACK,          // Timeout waiting for ACK
    EVENT_TIMEOUT_CALIB,        // Timeout waiting for calibration result
} EventType;

// Event structure
typedef struct {
    EventType type;
    uint8_t detector_id;        // 0..2 or 0xFF for broadcast
    uint8_t data[12];           // UART buffer (ACK or result frame)
    uint16_t data_len;          // Length of data
} Event;

// Queue configuration
#define EVENT_QUEUE_SIZE 16

// Queue functions
void event_queue_init(void);
bool event_queue_push(Event* event);        // Called from ISR - thread-safe
bool event_queue_pop(Event* event);         // Called from main loop
bool event_queue_is_empty(void);
uint16_t event_queue_count(void);

#endif // EVENT_QUEUE_H
