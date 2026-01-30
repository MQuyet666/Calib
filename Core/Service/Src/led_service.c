/**
*   @file    led_service.c
*   @version 1.0.0
*   @brief   LED service implementation.
*   @details LED control with blink timing.
*/

#ifdef __cplusplus
extern "C"{
#endif

/*==================================================================================================
*                                      INCLUDE FILES
==================================================================================================*/
#include "led_service.h"

/*==================================================================================================
*                              SOURCE FILE VERSION INFORMATION
==================================================================================================*/
#define LED_SERVICE_SW_MAJOR_VERSION_C               1
#define LED_SERVICE_SW_MINOR_VERSION_C               0
#define LED_SERVICE_SW_PATCH_VERSION_C               0

/*==================================================================================================
*                                     FILE VERSION CHECKS
==================================================================================================*/
#if ((LED_SERVICE_SW_MAJOR_VERSION_C != LED_SERVICE_SW_MAJOR_VERSION) || \
     (LED_SERVICE_SW_MINOR_VERSION_C != LED_SERVICE_SW_MINOR_VERSION) || \
     (LED_SERVICE_SW_PATCH_VERSION_C != LED_SERVICE_SW_PATCH_VERSION))
    #error "Software Version Numbers of led_service.c and led_service.h are different"
#endif

/*==================================================================================================
*                          LOCAL TYPEDEFS (STRUCTURES, UNIONS, ENUMS)
==================================================================================================*/

/*==================================================================================================
*                                       LOCAL MACROS
==================================================================================================*/
#define NUM_DETECTORS    3u

/*==================================================================================================
*                                      LOCAL CONSTANTS
==================================================================================================*/

/*==================================================================================================
*                                      LOCAL VARIABLES
==================================================================================================*/

static LEDControl_t led_controls[NUM_DETECTORS];

/*==================================================================================================
*                                      GLOBAL CONSTANTS
==================================================================================================*/

/*==================================================================================================
*                                      GLOBAL VARIABLES
==================================================================================================*/

/*==================================================================================================
*                                   LOCAL FUNCTION PROTOTYPES
==================================================================================================*/

static void led_init_gpio(void);
static void led_update_blink(LEDControl_t *led);
static void led_set_hardware(LEDControl_t *led);

/*==================================================================================================
*                                       LOCAL FUNCTIONS
==================================================================================================*/

/**
* @brief   Initialize GPIO for all LEDs.
*/
static void led_init_gpio(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    /* Enable GPIOC clock */
    __HAL_RCC_GPIOC_CLK_ENABLE();
    
    /* Configure PC4-PC9 (GLED_1-3, RLED_1-3) */
    GPIO_InitStruct.Pin = GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | 
                          GPIO_PIN_7 | GPIO_PIN_8 | GPIO_PIN_9;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
    
    /* Initialize all LEDs to OFF */
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | 
                      GPIO_PIN_7 | GPIO_PIN_8 | GPIO_PIN_9, GPIO_PIN_RESET);
}

/**
* @brief   Update LED blinking for one detector.
*/
static void led_update_blink(LEDControl_t *led)
{
    uint32_t current_tick = HAL_GetTick();
    uint32_t blink_period = 0;
    
    /* Determine blink period based on state */
    switch (led->state) {
        case LED_GREEN_BLINK_2HZ:
        case LED_RED_BLINK_2HZ:
            blink_period = LED_BLINK_2HZ_MS;
            break;
            
        case LED_RED_BLINK_5HZ:
            blink_period = LED_BLINK_5HZ_MS;
            break;
            
        default:
            return;  /* Not a blinking state */
    }
    
    /* Check if it's time to toggle */
    if ((current_tick - led->last_toggle_tick) >= blink_period) {
        led->blink_state = !led->blink_state;
        led->last_toggle_tick = current_tick;
        led_set_hardware(led);
    }
}

/**
* @brief   Set hardware LED states based on current mode.
*/
static void led_set_hardware(LEDControl_t *led)
{
    switch (led->state) {
        case LED_OFF:
            HAL_GPIO_WritePin(led->green_port, led->green_pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(led->red_port, led->red_pin, GPIO_PIN_RESET);
            break;
            
        case LED_GREEN_ON:
            HAL_GPIO_WritePin(led->green_port, led->green_pin, GPIO_PIN_SET);
            HAL_GPIO_WritePin(led->red_port, led->red_pin, GPIO_PIN_RESET);
            break;
            
        case LED_GREEN_BLINK_2HZ:
            HAL_GPIO_WritePin(led->green_port, led->green_pin, 
                             led->blink_state ? GPIO_PIN_SET : GPIO_PIN_RESET);
            HAL_GPIO_WritePin(led->red_port, led->red_pin, GPIO_PIN_RESET);
            break;
            
        case LED_RED_ON:
            HAL_GPIO_WritePin(led->green_port, led->green_pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(led->red_port, led->red_pin, GPIO_PIN_SET);
            break;
            
        case LED_RED_BLINK_2HZ:
        case LED_RED_BLINK_5HZ:
            HAL_GPIO_WritePin(led->green_port, led->green_pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(led->red_port, led->red_pin, 
                             led->blink_state ? GPIO_PIN_SET : GPIO_PIN_RESET);
            break;
            
        default:
            break;
    }
}

/*==================================================================================================
*                                       GLOBAL FUNCTIONS
==================================================================================================*/

/**
* @brief   Initialize LED service.
*/
void LEDService_Init(void)
{
    /* Initialize GPIO */
    led_init_gpio();
    
    /* Initialize detector 0 (GLED_1: PC4, RLED_1: PC5) */
    led_controls[0].green_port = GPIOC;
    led_controls[0].green_pin = GPIO_PIN_4;
    led_controls[0].red_port = GPIOC;
    led_controls[0].red_pin = GPIO_PIN_5;
    led_controls[0].state = LED_OFF;
    led_controls[0].last_toggle_tick = 0;
    led_controls[0].blink_state = 0;
    
    /* Initialize detector 1 (GLED_2: PC6, RLED_2: PC7) */
    led_controls[1].green_port = GPIOC;
    led_controls[1].green_pin = GPIO_PIN_6;
    led_controls[1].red_port = GPIOC;
    led_controls[1].red_pin = GPIO_PIN_7;
    led_controls[1].state = LED_OFF;
    led_controls[1].last_toggle_tick = 0;
    led_controls[1].blink_state = 0;
    
    /* Initialize detector 2 (GLED_3: PC8, RLED_3: PC9) */
    led_controls[2].green_port = GPIOC;
    led_controls[2].green_pin = GPIO_PIN_8;
    led_controls[2].red_port = GPIOC;
    led_controls[2].red_pin = GPIO_PIN_9;
    led_controls[2].state = LED_OFF;
    led_controls[2].last_toggle_tick = 0;
    led_controls[2].blink_state = 0;
}

/**
* @brief   Set LED state for a detector.
*/
void LEDService_SetState(uint8_t detector_id, LEDState_t state)
{
    if (detector_id >= NUM_DETECTORS) {
        return;  /* Invalid detector ID */
    }
    
    LEDControl_t *led = &led_controls[detector_id];
    
    /* If state changes, reset blink timing */
    if (led->state != state) {
        led->state = state;
        led->last_toggle_tick = HAL_GetTick();
        led->blink_state = 0;
        led_set_hardware(led);
    }
}

/**
* @brief   Update LED blinking.
*/
void LEDService_Run(void)
{
    for (uint8_t i = 0; i < NUM_DETECTORS; i++) {
        led_update_blink(&led_controls[i]);
    }
}

#ifdef __cplusplus
}
#endif
