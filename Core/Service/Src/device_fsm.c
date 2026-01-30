/**
*   @file    device_fsm.c
*   @version 1.0.0
*   @brief   Device FSM dispatcher implementation.
*   @details State machine event handlers for detector calibration.
*/

#ifdef __cplusplus
extern "C"{
#endif

/*==================================================================================================
*                                      INCLUDE FILES
==================================================================================================*/
#include "device_fsm.h"
#include "led_service.h"
#include "pc_comm_service.h"
#include <string.h>

/*==================================================================================================
*                              SOURCE FILE VERSION INFORMATION
==================================================================================================*/

/*==================================================================================================
*                                     FILE VERSION CHECKS
==================================================================================================*/

/*==================================================================================================
*                          LOCAL TYPEDEFS (STRUCTURES, UNIONS, ENUMS)
==================================================================================================*/

/*==================================================================================================
*                                       LOCAL MACROS
==================================================================================================*/

/*==================================================================================================
*                                      LOCAL CONSTANTS
==================================================================================================*/

/*==================================================================================================
*                                      LOCAL VARIABLES
==================================================================================================*/

static uint8_t current_detector_id = 0xFF;  /* Currently calibrating detector */

/*==================================================================================================
*                                      GLOBAL CONSTANTS
==================================================================================================*/

/*==================================================================================================
*                                      GLOBAL VARIABLES
==================================================================================================*/

/*==================================================================================================
*                                   LOCAL FUNCTION PROTOTYPES
==================================================================================================*/

static void fsm_idle_handler(uint8_t detector_id, const Event_t *event);
static void fsm_wait_ack_handler(uint8_t detector_id, const Event_t *event);
static void fsm_calibrating_handler(uint8_t detector_id, const Event_t *event);

/*==================================================================================================
*                                       LOCAL FUNCTIONS
==================================================================================================*/

/**
* @brief   Handle events in IDLE state.
*/
static void fsm_idle_handler(uint8_t detector_id, const Event_t *event)
{
    if (event->type == EVENT_BUTTON1_PRESSED) {
        /* Start external calibration */
        UARTService_SetCommand(detector_id, CMD_CALIB_EXTERNAL);
        UARTService_SendCommand(detector_id, CMD_CALIB_EXTERNAL);
        UARTService_SetState(detector_id, TABLE_WAIT_ACK);
        UARTService_ResetRetry(detector_id);
        UARTService_UpdateTimeout(detector_id);
        LEDService_SetState(detector_id, LED_OFF);
        current_detector_id = detector_id;
    }
    else if (event->type == EVENT_BUTTON2_PRESSED) {
        /* Start internal calibration */
        UARTService_SetCommand(detector_id, CMD_CALIB_INTERNAL);
        UARTService_SendCommand(detector_id, CMD_CALIB_INTERNAL);
        UARTService_SetState(detector_id, TABLE_WAIT_ACK);
        UARTService_ResetRetry(detector_id);
        UARTService_UpdateTimeout(detector_id);
        LEDService_SetState(detector_id, LED_OFF);
        current_detector_id = detector_id;
    }
}

/**
* @brief   Handle events in WAIT_ACK state.
*/
static void fsm_wait_ack_handler(uint8_t detector_id, const Event_t *event)
{
    if (event->type == EVENT_UART_ACK_RECEIVED) {
        /* ACK received, start calibration */
        UARTService_SetState(detector_id, TABLE_CALIBRATING);
        UARTService_UpdateTimeout(detector_id);
        LEDService_SetState(detector_id, LED_GREEN_BLINK_2HZ);
    }
    else if (event->type == EVENT_TIMEOUT_ACK) {
        /* ACK timeout - retry logic */
        if (UARTService_GetRetryCount(detector_id) == 0) {
            /* First timeout - retry */
            UARTService_IncrementRetry(detector_id);
            uint8_t command = UARTService_GetCommand(detector_id);
            UARTService_SendCommand(detector_id, command);
            UARTService_UpdateTimeout(detector_id);
        } else {
            /* Second timeout - give up */
            UARTService_SetErrorType(detector_id, ERROR_ACK_TIMEOUT);
            LEDService_SetState(detector_id, LED_RED_BLINK_5HZ);
            PCComm_SendError(detector_id, 0xFF);
            UARTService_SetState(detector_id, TABLE_IDLE);
            if (current_detector_id == detector_id) {
                current_detector_id = 0xFF;
            }
        }
    }
}

/**
* @brief   Handle events in CALIBRATING state.
*/
static void fsm_calibrating_handler(uint8_t detector_id, const Event_t *event)
{
    if (event->type == EVENT_UART_DATA_RECEIVED) {
        /* Validate CRC and process result */
        if (UARTService_ValidateData(detector_id, event->data)) {
            /* Success */
            LEDService_SetState(detector_id, LED_GREEN_ON);
            PCComm_SendResult(detector_id);
            UARTService_SetState(detector_id, TABLE_IDLE);
            if (current_detector_id == detector_id) {
                current_detector_id = 0xFF;
            }
        } else {
            /* Fail or CRC error */
            ErrorType_t error = UARTService_GetErrorType(detector_id);
            if (error == ERROR_CALIB_FAIL) {
                LEDService_SetState(detector_id, LED_RED_ON);
                PCComm_SendResult(detector_id);
                UARTService_SetState(detector_id, TABLE_IDLE);
                if (current_detector_id == detector_id) {
                    current_detector_id = 0xFF;
                }
            } else {
                UARTService_SetErrorType(detector_id, ERROR_CRC);
                LEDService_SetState(detector_id, LED_RED_BLINK_2HZ);
                PCComm_SendError(detector_id, 0xFF);
                UARTService_SetState(detector_id, TABLE_IDLE);
                if (current_detector_id == detector_id) {
                    current_detector_id = 0xFF;
                }
            }
        }
    }
    else if (event->type == EVENT_TIMEOUT_CALIB) {
        /* Calibration timeout */
        UARTService_SetErrorType(detector_id, ERROR_CALIB_TIMEOUT);
        LEDService_SetState(detector_id, LED_RED_BLINK_5HZ);
        PCComm_SendError(detector_id, 0xFF);
        UARTService_SetState(detector_id, TABLE_IDLE);
        if (current_detector_id == detector_id) {
            current_detector_id = 0xFF;
        }
    }
}



/*==================================================================================================
*                                       GLOBAL FUNCTIONS
==================================================================================================*/

/**
* @brief   Initialize device FSM.
*/
void DeviceFSM_Init(void)
{
    /* Initialize all detectors to IDLE state */
    for (uint8_t i = 0; i < 3; i++) {
        UARTService_SetState(i, TABLE_IDLE);
        UARTService_SetErrorType(i, ERROR_NONE);
        UARTService_ResetRetry(i);
    }
    
    current_detector_id = 0xFF;
}

/**
* @brief   Run device FSM.
*/
void DeviceFSM_Run(EventQueue_t *event_queue)
{
    Event_t event;
    
    /* Process all events in queue */
    while (EventQueue_Pop(event_queue, &event)) {
        uint8_t detector_id = event.detector_id;
        
        /* Handle button events - assign to next available detector */
        if (event.type == EVENT_BUTTON1_PRESSED || event.type == EVENT_BUTTON2_PRESSED) {
            /* Find first IDLE detector */
            for (uint8_t i = 0; i < 3; i++) {
                if (UARTService_GetState(i) == TABLE_IDLE) {
                    detector_id = i;
                    break;
                }
            }
            
            /* If all busy, skip this event */
            if (detector_id == 0xFF) {
                continue;
            }
        }
        
        /* Dispatch event based on current state */
        DetectorState_t state = UARTService_GetState(detector_id);
        
        switch (state) {
            case TABLE_IDLE:
                fsm_idle_handler(detector_id, &event);
                break;
                
            case TABLE_WAIT_ACK:
                fsm_wait_ack_handler(detector_id, &event);
                break;
                
            case TABLE_CALIBRATING:
                fsm_calibrating_handler(detector_id, &event);
                break;
                
            default:
                break;
        }
    }
    
    /* Update LED blinking */
    LEDService_Run();
}

#ifdef __cplusplus
}
#endif
