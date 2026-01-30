/**
*   @file    app_events.h
*   @version 1.0.0
*   @brief   Application event types and structures.
*   @details Defines all event types used in the system FSM.
*/

#ifndef APP_EVENTS_H
#define APP_EVENTS_H

#ifdef __cplusplus
extern "C"{
#endif

/*==================================================================================================
*                                        INCLUDE FILES
==================================================================================================*/
#include <stdint.h>
#include <stdbool.h>

/*==================================================================================================
*                              SOURCE FILE VERSION INFORMATION
==================================================================================================*/

/*==================================================================================================
*                                          CONSTANTS
==================================================================================================*/

/*==================================================================================================
*                                      DEFINES AND MACROS
==================================================================================================*/

/*==================================================================================================
*                                             ENUMS
==================================================================================================*/

/**
* @brief   Event types for FSM.
* @details Defines all possible events that can trigger state transitions.
*/
typedef enum {
    EVENT_NONE = 0,              /**< @brief No event */
    EVENT_BUTTON1_PRESSED,       /**< @brief Button 1 pressed (Calib external) */
    EVENT_BUTTON2_PRESSED,       /**< @brief Button 2 pressed (Calib internal) */
    EVENT_UART_ACK_RECEIVED,     /**< @brief ACK (0xA0) received from detector */
    EVENT_UART_DATA_RECEIVED,    /**< @brief Result data (6 bytes) received */
    EVENT_TIMEOUT_ACK,           /**< @brief ACK timeout */
    EVENT_TIMEOUT_CALIB,         /**< @brief Calibration timeout */
    EVENT_CRC_ERROR,             /**< @brief CRC validation error */
    EVENT_AUTO_RETURN_IDLE       /**< @brief Auto return to IDLE after 2s */
} EventType_t;

/*==================================================================================================
*                                STRUCTURES AND OTHER TYPEDEFS
==================================================================================================*/

/**
* @brief   Event structure.
* @details Contains event type, detector ID, and optional data payload.
*/
typedef struct {
    EventType_t type;                /**< @brief Event type */
    uint8_t detector_id;             /**< @brief Detector ID: 0, 1, 2 (or 0xFF for unassigned) */
    uint8_t data[12];                /**< @brief Event data payload (for UART data) */
} Event_t;

/*==================================================================================================
*                                GLOBAL VARIABLE DECLARATIONS
==================================================================================================*/

/*==================================================================================================
*                                    FUNCTION PROTOTYPES
==================================================================================================*/

#ifdef __cplusplus
}
#endif

#endif /* APP_EVENTS_H */
