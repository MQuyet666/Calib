/*
 * button_service.c
 * Button debounce and event generation implementation
 */

#include "button_service.h"
#include "event_queue.h"
#include "main.h"

// Debounce state
static uint32_t last_press_time[2] = {0, 0};  // [0]=button1, [1]=button2

void button_service_init(void) {
    last_press_time[0] = 0;
    last_press_time[1] = 0;
}

void button_gpio_callback(uint16_t GPIO_Pin) {
    uint32_t current_time = HAL_GetTick();
    
    if (GPIO_Pin == BUTTON1_PIN) {
        // Check debounce
        if (current_time - last_press_time[0] < BUTTON_DEBOUNCE_MS) {
            return;  // Ignore bounce
        }
        last_press_time[0] = current_time;
        
        // Verify button is actually pressed (active-low, should read LOW)
        if (HAL_GPIO_ReadPin(BUTTON1_PORT, BUTTON1_PIN) == GPIO_PIN_RESET) {
            // Button pressed: push event (broadcast to all detectors)
            Event event = {
                .type = EVENT_BUTTON1_PRESSED,
                .detector_id = 0xFF,  // Broadcast
                .data_len = 0
            };
            event_queue_push(&event);
        }
    }
    else if (GPIO_Pin == BUTTON2_PIN) {
        // Check debounce
        if (current_time - last_press_time[1] < BUTTON_DEBOUNCE_MS) {
            return;  // Ignore bounce
        }
        last_press_time[1] = current_time;
        
        // Verify button is actually pressed (active-low, should read LOW)
        if (HAL_GPIO_ReadPin(BUTTON2_PORT, BUTTON2_PIN) == GPIO_PIN_RESET) {
            // Button pressed: push event (broadcast to all detectors)
            Event event = {
                .type = EVENT_BUTTON2_PRESSED,
                .detector_id = 0xFF,  // Broadcast
                .data_len = 0
            };
            event_queue_push(&event);
        }
    }
}
