/*
 * event_queue.c
 * Thread-safe FIFO event queue implementation
 */

#include "event_queue.h"
#include "stm32l4xx_hal.h"
#include <string.h>

// Ring buffer
static Event queue[EVENT_QUEUE_SIZE];
static volatile uint16_t write_index = 0;
static volatile uint16_t read_index = 0;
static volatile uint16_t count = 0;

void event_queue_init(void) {
    write_index = 0;
    read_index = 0;
    count = 0;
}

bool event_queue_push(Event* event) {
    if (count >= EVENT_QUEUE_SIZE) {
        return false;  // Queue full
    }
    
    // Critical section: protect write operation
    __disable_irq();
    
    memcpy(&queue[write_index], event, sizeof(Event));
    write_index = (write_index + 1) % EVENT_QUEUE_SIZE;
    count++;
    
    __enable_irq();
    
    return true;
}

bool event_queue_pop(Event* event) {
    if (count == 0) {
        return false;  // Queue empty
    }
    
    // Critical section: protect read operation
    __disable_irq();
    
    memcpy(event, &queue[read_index], sizeof(Event));
    read_index = (read_index + 1) % EVENT_QUEUE_SIZE;
    count--;
    
    __enable_irq();
    
    return true;
}

bool event_queue_is_empty(void) {
    return (count == 0);
}

uint16_t event_queue_count(void) {
    return count;
}
