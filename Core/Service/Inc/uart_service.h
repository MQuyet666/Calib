/**
*   @file    uart_service.h
*   @version 1.0.0
*   @brief   UART service interface.
*   @details UART polling, timeout detection, and event generation.
*/

#ifndef UART_SERVICE_H
#define UART_SERVICE_H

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
#define UART_SERVICE_SW_MAJOR_VERSION             1
#define UART_SERVICE_SW_MINOR_VERSION             0
#define UART_SERVICE_SW_PATCH_VERSION             0

/*==================================================================================================
*                                          CONSTANTS
==================================================================================================*/
#define ACK_TIMEOUT_MS          3000u     /**< @brief ACK timeout (3 seconds) */
#define CALIB_TIMEOUT_MS        20000u    /**< @brief Calibration timeout (20 seconds) */
#define RESULT_DISPLAY_MS       2000u     /**< @brief Result display time (2 seconds) */

#define CMD_CALIB_EXTERNAL      0x01      /**< @brief External calibration command */
#define CMD_CALIB_INTERNAL      0x02      /**< @brief Internal calibration command */

#define ACK_BYTE                0xA0      /**< @brief ACK response byte */
#define RESULT_SUCCESS          0xAA      /**< @brief Success result code */
#define RESULT_FAIL             0xAF      /**< @brief Fail result code */

/*==================================================================================================
*                                      DEFINES AND MACROS
==================================================================================================*/

/*==================================================================================================
*                                             ENUMS
==================================================================================================*/

/**
* @brief   Detector state machine states.
*/
typedef enum {
    TABLE_IDLE = 0,         /**< @brief Ready, UART disabled */
    TABLE_BUSY,             /**< @brief Sending command */
    TABLE_WAIT_ACK,         /**< @brief Waiting for ACK */
    TABLE_CALIBRATING,      /**< @brief Calibrating */
    TABLE_SUCCESS,          /**< @brief Success */
    TABLE_ERROR,            /**< @brief Error (logic/CRC) */
    TABLE_TIMEOUT           /**< @brief Timeout (ACK/Calib) */
} DetectorState_t;

/**
* @brief   Error type enumeration.
*/
typedef enum {
    ERROR_NONE = 0,         /**< @brief No error */
    ERROR_ACK_TIMEOUT,      /**< @brief ACK timeout */
    ERROR_CALIB_TIMEOUT,    /**< @brief Calibration timeout */
    ERROR_CALIB_FAIL,       /**< @brief Calibration failed */
    ERROR_CRC               /**< @brief CRC error */
} ErrorType_t;

/*==================================================================================================
*                                STRUCTURES AND OTHER TYPEDEFS
==================================================================================================*/

/**
* @brief   Detector control structure.
*/
typedef struct {
    UART_HandleTypeDef *huart;       /**< @brief UART handle */
    uint8_t detector_id;             /**< @brief Detector ID (0, 1, 2) */
    
    /* State machine */
    DetectorState_t state;           /**< @brief Current state */
    ErrorType_t error_type;          /**< @brief Error type for debugging */
    uint8_t command;                 /**< @brief Current command (0x01 or 0x02) */
    uint8_t retry_count;             /**< @brief Retry counter (0 or 1) */
    
    /* RX data */
    uint8_t rx_buffer[12];           /**< @brief RX buffer (12 bytes) */
    uint8_t rx_index;                /**< @brief Current RX index */
    
    /* Timing */
    uint32_t timeout_start;          /**< @brief Timeout start tick */
    
    /* Result */
    uint8_t result_data[12];         /**< @brief Result data (Serial[6] + Result[2] + Value[2] + CRC[2]) */
    uint8_t result_ready;            /**< @brief Result ready flag */
} DetectorControl_t;

/*==================================================================================================
*                                GLOBAL VARIABLE DECLARATIONS
==================================================================================================*/

/*==================================================================================================
*                                    FUNCTION PROTOTYPES
==================================================================================================*/

/**
* @brief          Initialize UART service.
* @details        Initializes all UART peripherals and detector control structures.
*
* @return         None
*
* @pre            HAL_Init() and SystemClock_Config() must be called first.
*/
void UARTService_Init(void);

/**
* @brief          Run UART service.
* @details        Polls UART RX, checks timeouts, generates events.
*                 Should be called periodically from main loop.
*
* @param[in,out]  event_queue  Pointer to event queue for posting events.
*
* @return         None
*
* @note           Call rate: every main loop iteration.
*/
void UARTService_Run(EventQueue_t *event_queue);

/**
* @brief          Send command to detector.
* @details        Enables UART and sends calibration command.
*
* @param[in]      detector_id  Detector ID (0, 1, 2).
* @param[in]      command      Command byte (0x01 or 0x02).
*
* @return         None
*/
void UARTService_SendCommand(uint8_t detector_id, uint8_t command);

/**
* @brief          Disable UART for power saving.
* @details        Disables UART peripheral and sets GPIO to low.
*
* @param[in]      detector_id  Detector ID (0, 1, 2).
*
* @return         None
*/
void UARTService_DisableUART(uint8_t detector_id);

/**
* @brief          Get detector state.
* @details        Returns current state of detector FSM.
*
* @param[in]      detector_id  Detector ID (0, 1, 2).
*
* @return         Current detector state
*/
DetectorState_t UARTService_GetState(uint8_t detector_id);

/**
* @brief          Get detector result data.
* @details        Returns pointer to result data.
*
* @param[in]      detector_id  Detector ID (0, 1, 2).
*
* @return         Pointer to result data (6 bytes)
*/
const uint8_t* UARTService_GetResultData(uint8_t detector_id);

/**
 * @brief Set detector state
 */
void UARTService_SetState(uint8_t detector_id, DetectorState_t state);

/**
 * @brief Reset retry counter
 */
void UARTService_ResetRetry(uint8_t detector_id);

/**
 * @brief Update timeout timestamp
 */
void UARTService_UpdateTimeout(uint8_t detector_id);

/**
 * @brief Get retry count
 */
uint8_t UARTService_GetRetryCount(uint8_t detector_id);

/**
 * @brief Increment retry counter
 */
void UARTService_IncrementRetry(uint8_t detector_id);

/**
 * @brief Set error type
 */
void UARTService_SetErrorType(uint8_t detector_id, ErrorType_t error);

/**
 * @brief Validate received data (CRC check)
 */
bool UARTService_ValidateData(uint8_t detector_id, const uint8_t *data);

/**
 * @brief Get error type
 */
ErrorType_t UARTService_GetErrorType(uint8_t detector_id);

/**
 * @brief Get detector command
 */
uint8_t UARTService_GetCommand(uint8_t detector_id);

/**
 * @brief Set detector command
 */
void UARTService_SetCommand(uint8_t detector_id, uint8_t command);

/**
 * @brief Send data back to detector immediately (echo)
 * @param[in] detector_id Detector ID (0, 1, 2)
 * @param[in] data Pointer to data buffer to send
 * @param[in] len Length of data to send
 */
void UARTService_SendData(uint8_t detector_id, const uint8_t *data, uint8_t len);

#ifdef __cplusplus
}
#endif

#endif /* UART_SERVICE_H */
