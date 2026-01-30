/**
*   @file    device_fsm.h
*   @version 1.0.0
*   @brief   Device FSM dispatcher interface.
*   @details Finite state machine for detector calibration process.
*/

#ifndef DEVICE_FSM_H
#define DEVICE_FSM_H

#ifdef __cplusplus
extern "C"{
#endif

/*==================================================================================================
*                                        INCLUDE FILES
==================================================================================================*/
#include "stm32l4xx_hal.h"
#include "app_events.h"
#include "event_queue.h"
#include "uart_service.h"

/*==================================================================================================
*                              SOURCE FILE VERSION INFORMATION
==================================================================================================*/
#define DEVICE_FSM_SW_MAJOR_VERSION             1
#define DEVICE_FSM_SW_MINOR_VERSION             0
#define DEVICE_FSM_SW_PATCH_VERSION             0

/*==================================================================================================
*                                          CONSTANTS
==================================================================================================*/

/*==================================================================================================
*                                      DEFINES AND MACROS
==================================================================================================*/

/*==================================================================================================
*                                             ENUMS
==================================================================================================*/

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
* @brief          Initialize device FSM.
* @details        Initializes event queue and detector states.
*
* @return         None
*
* @pre            UARTService_Init() must be called first.
*/
void DeviceFSM_Init(void);

/**
* @brief          Run device FSM.
* @details        Dispatches all queued events to appropriate state handlers.
*                 Should be called periodically from main loop.
*
* @param[in,out]  event_queue  Pointer to event queue.
*
* @return         None
*
* @note           Call rate: every main loop iteration.
*/
void DeviceFSM_Run(EventQueue_t *event_queue);

#ifdef __cplusplus
}
#endif

#endif /* DEVICE_FSM_H */
