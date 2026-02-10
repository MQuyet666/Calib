/*
 * led_service.c
 * LED control service implementation
 */

#include "led_service.h"
#include "main.h"

// LED GPIO configuration
typedef struct {
    GPIO_TypeDef* green_port;
    uint16_t green_pin;
    GPIO_TypeDef* red_port;
    uint16_t red_pin;
} LedPins;

static const LedPins led_pins[3] = {
    {GPIOC, GPIO_PIN_4, GPIOC, GPIO_PIN_5},  // Detector 0: Green PC4, Red PC5
    {GPIOC, GPIO_PIN_8, GPIOC, GPIO_PIN_9},  // Detector 1: Green PC8, Red PC9
    {GPIOC, GPIO_PIN_6, GPIOC, GPIO_PIN_7},  // Detector 2: Green PC6, Red PC7
};

// LED state tracking
static LedState led_states[3];
static uint32_t last_blink_time[3] = {0, 0, 0};
static bool blink_state[3] = {false, false, false};

// Forward declarations
static void led_set_green(uint8_t detector_id, bool on);
static void led_set_red(uint8_t detector_id, bool on);

void led_service_init(void) {
    // Initialize all LEDs to OFF
    for (int i = 0; i < 3; i++) {
        led_states[i] = LED_STATE_OFF;
        led_set_green(i, false);
        led_set_red(i, false);
        last_blink_time[i] = 0;
        blink_state[i] = false;
    }
}

void led_set_state(uint8_t detector_id, LedState state) {
    if (detector_id >= 3) {
        return;
    }
    
    led_states[detector_id] = state;
    
    // Reset blink timing when changing state
    last_blink_time[detector_id] = HAL_GetTick();
    blink_state[detector_id] = false;
    
    // Immediately set LED for non-blinking states
    switch (state) {
        case LED_STATE_OFF:
            led_set_green(detector_id, false);
            led_set_red(detector_id, false);
            break;
            
        case LED_STATE_SUCCESS:
            led_set_green(detector_id, true);
            led_set_red(detector_id, false);
            break;
            
        case LED_STATE_FAIL:
            led_set_green(detector_id, false);
            led_set_red(detector_id, true);
            break;
            
        case LED_STATE_CALIBRATING:
        case LED_STATE_ERROR:
            // Start blinking immediately
            led_set_green(detector_id, false);
            led_set_red(detector_id, false);
            break;
    }
}

void led_set_error(uint8_t detector_id, bool error) {
    if (error) {
        led_set_state(detector_id, LED_STATE_ERROR);
    }
}

void led_update(void) {
    uint32_t current_time = HAL_GetTick();
    
    for (int i = 0; i < 3; i++) {
        uint32_t elapsed = current_time - last_blink_time[i];
        
        switch (led_states[i]) {
            case LED_STATE_CALIBRATING:
                // Green blink 2Hz (toggle every 250ms)
                if (elapsed >= 250) {
                    blink_state[i] = !blink_state[i];
                    led_set_green(i, blink_state[i]);
                    led_set_red(i, false);
                    last_blink_time[i] = current_time;
                }
                break;
                
            case LED_STATE_ERROR:
                // Red blink 5Hz (toggle every 100ms)
                if (elapsed >= 100) {
                    blink_state[i] = !blink_state[i];
                    led_set_red(i, blink_state[i]);
                    led_set_green(i, false);
                    last_blink_time[i] = current_time;
                }
                break;
                
            default:
                // Non-blinking states handled in led_set_state()
                break;
        }
    }
}

// ========== Private Functions ==========

static void led_set_green(uint8_t detector_id, bool on) {
    if (detector_id >= 3) {
        return;
    }
    
    HAL_GPIO_WritePin(led_pins[detector_id].green_port,
                      led_pins[detector_id].green_pin,
                      on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void led_set_red(uint8_t detector_id, bool on) {
    if (detector_id >= 3) {
        return;
    }
    
    HAL_GPIO_WritePin(led_pins[detector_id].red_port,
                      led_pins[detector_id].red_pin,
                      on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}
