/**
*   @file    button_service.c
*   @version 1.0.0
*   @brief   Button service implementation.
*   @details Button polling with debouncing and event generation.
*/

#ifdef __cplusplus
extern "C"{
#endif

/*==================================================================================================
*                                      INCLUDE FILES
==================================================================================================*/
#include "button_service.h"

/*==================================================================================================
*                              SOURCE FILE VERSION INFORMATION
==================================================================================================*/
#define BUTTON_SERVICE_SW_MAJOR_VERSION_C               1
#define BUTTON_SERVICE_SW_MINOR_VERSION_C               0
#define BUTTON_SERVICE_SW_PATCH_VERSION_C               0

/*==================================================================================================
*                                     FILE VERSION CHECKS
==================================================================================================*/
#if ((BUTTON_SERVICE_SW_MAJOR_VERSION_C != BUTTON_SERVICE_SW_MAJOR_VERSION) || \
     (BUTTON_SERVICE_SW_MINOR_VERSION_C != BUTTON_SERVICE_SW_MINOR_VERSION) || \
     (BUTTON_SERVICE_SW_PATCH_VERSION_C != BUTTON_SERVICE_SW_PATCH_VERSION))
    #error "Software Version Numbers of button_service.c and button_service.h are different"
#endif

/*==================================================================================================
*                          LOCAL TYPEDEFS (STRUCTURES, UNIONS, ENUMS)
==================================================================================================*/

/**
* @brief   Button control structure.
*/
typedef struct {
    GPIO_TypeDef *port;              /**< @brief GPIO port */
    uint16_t pin;                    /**< @brief GPIO pin */
    ButtonState_t state;             /**< @brief Current state */
    ButtonState_t last_state;        /**< @brief Previous state */
    uint32_t last_change_tick;       /**< @brief Last state change timestamp */
    uint8_t event_posted;            /**< @brief Flag: event already posted */
} ButtonControl_t;

/*==================================================================================================
*                                       LOCAL MACROS
==================================================================================================*/

/*==================================================================================================
*                                      LOCAL CONSTANTS
==================================================================================================*/

/*==================================================================================================
*                                      LOCAL VARIABLES
==================================================================================================*/

static ButtonControl_t button1_ctrl;
static ButtonControl_t button2_ctrl;
static uint32_t last_scan_tick = 0;

/*==================================================================================================
*                                      GLOBAL CONSTANTS
==================================================================================================*/

/*==================================================================================================
*                                      GLOBAL VARIABLES
==================================================================================================*/

/*==================================================================================================
*                                   LOCAL FUNCTION PROTOTYPES
==================================================================================================*/

static void button_init_gpio(void);
static void button_process(ButtonControl_t *btn, EventType_t event_type, EventQueue_t *event_queue);

/*==================================================================================================
*                                       LOCAL FUNCTIONS
==================================================================================================*/

/**
* @brief   Initialize GPIO for buttons.
*/
static void button_init_gpio(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    /* Enable GPIOC clock */
    __HAL_RCC_GPIOC_CLK_ENABLE();
    
    /* Configure PC10 (Button 1) and PC11 (Button 2) */
    GPIO_InitStruct.Pin = BUTTON_1_PIN | BUTTON_2_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
}

/**
* @brief   Process button with debouncing and event generation.
*/
static void button_process(ButtonControl_t *btn, EventType_t event_type, EventQueue_t *event_queue)
{
    uint32_t current_tick = HAL_GetTick();
    GPIO_PinState pin_state = HAL_GPIO_ReadPin(btn->port, btn->pin);
    
    /* Active low: GPIO_PIN_RESET = pressed */
    ButtonState_t current_state = (pin_state == GPIO_PIN_RESET) ? BUTTON_STATE_PRESSED : BUTTON_STATE_RELEASED;
    
    /* Detect state change */
    if (current_state != btn->last_state) {
        btn->last_state = current_state;
        btn->last_change_tick = current_tick;
        btn->event_posted = 0;  /* Reset event flag on state change */
    }
    
    /* Check debounce time */
    if ((current_tick - btn->last_change_tick) >= BUTTON_DEBOUNCE_MS) {
        /* Stable state after debounce */
        if (current_state == BUTTON_STATE_PRESSED && btn->event_posted == 0) {
            /* Button pressed and event not yet posted */
            Event_t event;
            event.type = event_type;
            event.detector_id = 0xFF;  /* Will be assigned by FSM layer */
            
            if (EventQueue_Push(event_queue, &event)) {
                btn->event_posted = 1;  /* Mark event as posted */
            }
        }
    }
    
    btn->state = current_state;
}

/*==================================================================================================
*                                       GLOBAL FUNCTIONS
==================================================================================================*/

/**
* @brief   Initialize button service.
*/
void ButtonService_Init(void)
{
    /* Initialize GPIO */
    button_init_gpio();
    
    /* Initialize button 1 control structure */
    button1_ctrl.port = BUTTON_1_PORT;
    button1_ctrl.pin = BUTTON_1_PIN;
    button1_ctrl.state = BUTTON_STATE_RELEASED;
    button1_ctrl.last_state = BUTTON_STATE_RELEASED;
    button1_ctrl.last_change_tick = 0;
    button1_ctrl.event_posted = 0;
    
    /* Initialize button 2 control structure */
    button2_ctrl.port = BUTTON_2_PORT;
    button2_ctrl.pin = BUTTON_2_PIN;
    button2_ctrl.state = BUTTON_STATE_RELEASED;
    button2_ctrl.last_state = BUTTON_STATE_RELEASED;
    button2_ctrl.last_change_tick = 0;
    button2_ctrl.event_posted = 0;
    
    last_scan_tick = HAL_GetTick();
}

/**
* @brief   Run button service.
*/
void ButtonService_Run(EventQueue_t *event_queue)
{
    uint32_t current_tick = HAL_GetTick();
    
    /* Throttle scan rate to BUTTON_SCAN_PERIOD_MS */
    if ((current_tick - last_scan_tick) < BUTTON_SCAN_PERIOD_MS) {
        return;
    }
    last_scan_tick = current_tick;
    
    /* Process buttons */
    button_process(&button1_ctrl, EVENT_BUTTON1_PRESSED, event_queue);
    button_process(&button2_ctrl, EVENT_BUTTON2_PRESSED, event_queue);
}

#ifdef __cplusplus
}
#endif
