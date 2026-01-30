/**
*   @file    button_service.h
*   @version 1.0.0
*   @brief   Button service interface.
*   @details Button polling and event generation service.
*/

#ifndef BUTTON_SERVICE_H
#define BUTTON_SERVICE_H

#ifdef __cplusplus
extern "C"{
#endif

/*==================================================================================================
*                                        INCLUDE FILES
==================================================================================================*/
#include "stm32l4xx_hal.h"
#include "app_events.h"
#include "event_queue.h"

/*==================================================================================================
*                              SOURCE FILE VERSION INFORMATION
==================================================================================================*/
#define BUTTON_SERVICE_SW_MAJOR_VERSION             1
#define BUTTON_SERVICE_SW_MINOR_VERSION             0
#define BUTTON_SERVICE_SW_PATCH_VERSION             0

/*==================================================================================================
*                                          CONSTANTS
==================================================================================================*/
#define BUTTON_DEBOUNCE_MS      50u    /**< @brief Debounce delay in milliseconds */
#define BUTTON_SCAN_PERIOD_MS   10u    /**< @brief Button scan period */

/*==================================================================================================
*                                      DEFINES AND MACROS
==================================================================================================*/
#define BUTTON_1_PORT           GPIOC
#define BUTTON_1_PIN            GPIO_PIN_10

#define BUTTON_2_PORT           GPIOC
#define BUTTON_2_PIN            GPIO_PIN_11

/*==================================================================================================
*                                             ENUMS
==================================================================================================*/

/**
* @brief   Button state enumeration.
*/
typedef enum {
    BUTTON_STATE_RELEASED = 0,    /**< @brief Button is released */
    BUTTON_STATE_PRESSED  = 1     /**< @brief Button is pressed */
} ButtonState_t;

/*==================================================================================================
*                                STRUCTURES AND OTHER TYPEDEFS
==================================================================================================*/

/*==================================================================================================
*                                GLOBAL VARIABLE DECLARATIONS
==================================================================================================*/

/*==================================================================================================
*                                    FUNCTION PROTOTYPES
==================================================================================================*/

/**
* @brief          Initialize button service.
* @details        Configures GPIO pins for buttons and initializes debounce state.
*
* @return         None
*
* @pre            HAL_Init() and SystemClock_Config() must be called first.
*/
void ButtonService_Init(void);

/**
* @brief          Run button service.
* @details        Polls button states and generates events for button presses.
*                 Should be called periodically from main loop.
*
* @param[in,out]  event_queue  Pointer to event queue for posting events.
*
* @return         None
*
* @note           Call rate: every loop iteration (will self-throttle to 10ms).
*/
void ButtonService_Run(EventQueue_t *event_queue);

#ifdef __cplusplus
}
#endif

#endif /* BUTTON_SERVICE_H */
