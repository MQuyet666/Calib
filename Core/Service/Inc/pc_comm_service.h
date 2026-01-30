/**
*   @file    pc_comm_service.h
*   @version 1.0.0
*   @brief   PC communication service interface.
*   @details RS485 communication with PC via LPUART1.
*/

#ifndef PC_COMM_SERVICE_H
#define PC_COMM_SERVICE_H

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
#define PC_COMM_SERVICE_SW_MAJOR_VERSION             1
#define PC_COMM_SERVICE_SW_MINOR_VERSION             0
#define PC_COMM_SERVICE_SW_PATCH_VERSION             0

/*==================================================================================================
*                                          CONSTANTS
==================================================================================================*/

/*==================================================================================================
*                                      DEFINES AND MACROS
==================================================================================================*/
#define RS485_DE_PORT       GPIOC
#define RS485_DE_PIN        GPIO_PIN_2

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
* @brief          Initialize PC communication service.
* @details        Configures RS485 DE pin and initializes LPUART1.
*
* @return         None
*
* @pre            HAL_Init() and SystemClock_Config() must be called first.
*/
void PCComm_Init(void);

/**
* @brief          Send calibration result to PC.
* @details        Sends: CMD + Serial + Result + Threshold + CRC.
*
* @param[in]      detector_id  Detector ID (0, 1, 2).
*
* @return         None
*/
void PCComm_SendResult(uint8_t detector_id);

/**
* @brief          Send error code to PC.
* @details        Sends: CMD + Serial + Error + CRC.
*
* @param[in]      detector_id  Detector ID (0, 1, 2).
* @param[in]      error_code   Error code (0xFF for timeout/CRC error).
*
* @return         None
*/
void PCComm_SendError(uint8_t detector_id, uint8_t error_code);

#ifdef __cplusplus
}
#endif

#endif /* PC_COMM_SERVICE_H */
