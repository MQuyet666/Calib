/*
 * led_service.h
 * LED control service for visual status indication
 */

#ifndef LED_SERVICE_H
#define LED_SERVICE_H

#include <stdint.h>
#include <stdbool.h>
#include "stm32l4xx_hal.h"

// LED states corresponding to detector states
typedef enum {
    LED_STATE_OFF,              // Both LEDs off (WAIT_ACK)
    LED_STATE_CALIBRATING,      // Green blink 2Hz
    LED_STATE_SUCCESS,          // Green solid ON
    LED_STATE_FAIL,             // Red solid ON
    LED_STATE_ERROR,            // Red blink 5Hz (timeout)
} LedState;

// LED pin definitions (GPIOC)
// Detector 0: Green PC4, Red PC5
// Detector 1: Green PC6, Red PC7
// Detector 2: Green PC8, Red PC9

// LED service functions
void led_service_init(void);
void led_set_state(uint8_t detector_id, LedState state);
void led_set_error(uint8_t detector_id, bool error);
void led_update(void);  // Called from main loop to handle blinking

#endif // LED_SERVICE_H
