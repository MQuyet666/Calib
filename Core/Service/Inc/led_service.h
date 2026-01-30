/**
*   @file    led_service.h
*   @version 1.0.0
*   @brief   LED service interface.
*   @details LED control with blink timing support.
*/

#ifndef LED_SERVICE_H
#define LED_SERVICE_H

#ifdef __cplusplus
extern "C"{
#endif

/*==================================================================================================
*                                        INCLUDE FILES
==================================================================================================*/
#include "stm32l4xx_hal.h"

/*==================================================================================================
*                              SOURCE FILE VERSION INFORMATION
==================================================================================================*/
#define LED_SERVICE_SW_MAJOR_VERSION             1
#define LED_SERVICE_SW_MINOR_VERSION             0
#define LED_SERVICE_SW_PATCH_VERSION             0

/*==================================================================================================
*                                          CONSTANTS
==================================================================================================*/
#define LED_BLINK_2HZ_MS        250u    /**< @brief Toggle period for 2Hz blink */
#define LED_BLINK_5HZ_MS        100u    /**< @brief Toggle period for 5Hz blink */

/*==================================================================================================
*                                      DEFINES AND MACROS
==================================================================================================*/

/*==================================================================================================
*                                             ENUMS
==================================================================================================*/

/**
* @brief   LED state enumeration.
* @details Defines LED control modes with different blink patterns.
*/
typedef enum {
    LED_OFF = 0,                 /**< @brief Both LEDs off */
    LED_GREEN_ON,                /**< @brief Green LED on (success) */
    LED_GREEN_BLINK_2HZ,         /**< @brief Green LED blinking 2Hz (calibrating) */
    LED_RED_ON,                  /**< @brief Red LED on (fail result) */
    LED_RED_BLINK_2HZ,           /**< @brief Red LED blinking 2Hz (error) */
    LED_RED_BLINK_5HZ            /**< @brief Red LED blinking 5Hz (timeout) */
} LEDState_t;

/*==================================================================================================
*                                STRUCTURES AND OTHER TYPEDEFS
==================================================================================================*/

/**
* @brief   LED control structure for one detector.
*/
typedef struct {
    GPIO_TypeDef *green_port;        /**< @brief Green LED GPIO port */
    uint16_t green_pin;              /**< @brief Green LED GPIO pin */
    GPIO_TypeDef *red_port;          /**< @brief Red LED GPIO port */
    uint16_t red_pin;                /**< @brief Red LED GPIO pin */
    LEDState_t state;                /**< @brief Current LED state */
    uint32_t last_toggle_tick;       /**< @brief Last toggle timestamp */
    uint8_t blink_state;             /**< @brief Current blink on/off state */
} LEDControl_t;

/*==================================================================================================
*                                GLOBAL VARIABLE DECLARATIONS
==================================================================================================*/

/*==================================================================================================
*                                    FUNCTION PROTOTYPES
==================================================================================================*/

/**
* @brief          Initialize LED service.
* @details        Configures GPIO pins for all detector LEDs.
*
* @return         None
*
* @pre            HAL_Init() and SystemClock_Config() must be called first.
*/
void LEDService_Init(void);

/**
* @brief          Set LED state for a detector.
* @details        Changes LED mode (off, on, blink patterns).
*
* @param[in]      detector_id  Detector ID (0, 1, 2).
* @param[in]      state        New LED state.
*
* @return         None
*/
void LEDService_SetState(uint8_t detector_id, LEDState_t state);

/**
* @brief          Update LED blinking.
* @details        Handles LED toggling for blink patterns.
*                 Should be called periodically from main loop.
*
* @return         None
*
* @note           Call rate: every main loop iteration.
*/
void LEDService_Run(void);

#ifdef __cplusplus
}
#endif

#endif /* LED_SERVICE_H */
