/**
*   @file    uart_service.c
*   @version 1.0.0
*   @brief   UART service implementation.
*   @details UART polling, timeout detection, CRC validation.
*/

#ifdef __cplusplus
extern "C"{
#endif

/*==================================================================================================
*                                      INCLUDE FILES
==================================================================================================*/
#include "uart_service.h"
#include "main.h"
#include <string.h>

/*==================================================================================================
*                              SOURCE FILE VERSION INFORMATION
==================================================================================================*/
#define UART_SERVICE_SW_MAJOR_VERSION_C               1
#define UART_SERVICE_SW_MINOR_VERSION_C               0
#define UART_SERVICE_SW_PATCH_VERSION_C               0

/*==================================================================================================
*                                     FILE VERSION CHECKS
==================================================================================================*/
#if ((UART_SERVICE_SW_MAJOR_VERSION_C != UART_SERVICE_SW_MAJOR_VERSION) || \
     (UART_SERVICE_SW_MINOR_VERSION_C != UART_SERVICE_SW_MINOR_VERSION) || \
     (UART_SERVICE_SW_PATCH_VERSION_C != UART_SERVICE_SW_PATCH_VERSION))
    #error "Software Version Numbers of uart_service.c and uart_service.h are different"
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

static DetectorControl_t detectors[NUM_DETECTORS];

/*==================================================================================================
*                                      GLOBAL CONSTANTS
==================================================================================================*/

/*==================================================================================================
*                                      GLOBAL VARIABLES
==================================================================================================*/

/*==================================================================================================
*                                   LOCAL FUNCTION PROTOTYPES
==================================================================================================*/

static void uart_poll_rx(DetectorControl_t *det, EventQueue_t *event_queue);
static void uart_check_timeout(DetectorControl_t *det, EventQueue_t *event_queue);
static bool uart_validate_crc(const uint8_t *data, uint8_t len);
static uint16_t uart_calculate_crc(const uint8_t *data, uint8_t len);

/*==================================================================================================
*                                       LOCAL FUNCTIONS
==================================================================================================*/

/**
* @brief   Poll UART RX for one detector.
*/
static void uart_poll_rx(DetectorControl_t *det, EventQueue_t *event_queue)
{
    /* Check if UART has data */
    if (__HAL_UART_GET_FLAG(det->huart, UART_FLAG_RXNE)) {
        uint8_t byte;
        
        if (HAL_UART_Receive(det->huart, &byte, 1, 0) == HAL_OK) {
            
            /* Handle ACK in WAIT_ACK state */
            if (det->state == TABLE_WAIT_ACK && byte == ACK_BYTE) {
                Event_t event;
                event.type = EVENT_UART_ACK_RECEIVED;
                event.detector_id = det->detector_id;
                EventQueue_Push(event_queue, &event);
            }
            /* Handle result data in CALIBRATING state */
            else if (det->state == TABLE_CALIBRATING) {
                det->rx_buffer[det->rx_index++] = byte;
                
                /* Check if 12 bytes received */
                if (det->rx_index >= 12) {
                    Event_t event;
                    event.type = EVENT_UART_DATA_RECEIVED;
                    event.detector_id = det->detector_id;
                    memcpy(event.data, det->rx_buffer, 12);
                    EventQueue_Push(event_queue, &event);
                    
                    det->rx_index = 0;  /* Reset for next frame */
                }
            }
        }
    }
}

/**
* @brief   Check timeout for one detector.
*/
static void uart_check_timeout(DetectorControl_t *det, EventQueue_t *event_queue)
{
    uint32_t elapsed = HAL_GetTick() - det->timeout_start;
    
    /* Check ACK timeout */
    if (det->state == TABLE_WAIT_ACK && elapsed >= ACK_TIMEOUT_MS) {
        Event_t event;
        event.type = EVENT_TIMEOUT_ACK;
        event.detector_id = det->detector_id;
        EventQueue_Push(event_queue, &event);
    }
    
    /* Check calibration timeout */
    if (det->state == TABLE_CALIBRATING && elapsed >= CALIB_TIMEOUT_MS) {
        Event_t event;
        event.type = EVENT_TIMEOUT_CALIB;
        event.detector_id = det->detector_id;
        EventQueue_Push(event_queue, &event);
    }
}

/**
* @brief   Validate CRC of received data.
*/
static bool uart_validate_crc(const uint8_t *data, uint8_t len)
{
    if (len != 12) {
        return false;
    }
    
    /* Extract CRC from last 2 bytes (bytes 10-11) - Little Endian (LSB first) */
    uint16_t received_crc = (uint16_t)data[10] | ((uint16_t)data[11] << 8);
    
    /* Calculate CRC on first 10 bytes (Serial[6] + Result[2] + Value[2]) */
    uint16_t calculated_crc = uart_calculate_crc(data, 10);
    
    return (received_crc == calculated_crc);
}

/**
* @brief   Calculate CRC16-MODBUS (matching detector implementation).
* @details CRC16-MODBUS: Polynomial 0xA001, Initial value 0xFFFF, LSB first.
*          This matches the RL78 Little Endian implementation.
*/
static uint16_t uart_calculate_crc(const uint8_t *data, uint8_t len)
{
    uint16_t crc = 0xFFFF;
    
    for (uint8_t i = 0; i < len; i++) {
        crc ^= (uint16_t)data[i];
        
        for (uint8_t j = 0; j < 8; j++) {
            if (crc & 0x0001) {
                crc = (crc >> 1) ^ 0xA001;
            } else {
                crc >>= 1;
            }
        }
    }
    
    return crc;
}

/*==================================================================================================
*                                       GLOBAL FUNCTIONS
==================================================================================================*/

/**
* @brief   Initialize UART service.
*/
void UARTService_Init(void)
{
    /* Initialize UART peripherals (generated by CubeMX) */
    MX_USART1_UART_Init();   /* Detector 0 */
    MX_USART2_UART_Init();   /* Detector 1 */
    MX_USART3_UART_Init();   /* Detector 2 */
    MX_LPUART1_UART_Init();  /* PC communication */
    
    /* Initialize detector 0 (USART1) */
    detectors[0].huart = &huart1;
    detectors[0].detector_id = 0;
    detectors[0].state = TABLE_IDLE;
    detectors[0].error_type = ERROR_NONE;
    detectors[0].command = 0;
    detectors[0].retry_count = 0;
    detectors[0].rx_index = 0;
    detectors[0].timeout_start = 0;
    detectors[0].result_ready = 0;
    memset(detectors[0].rx_buffer, 0, sizeof(detectors[0].rx_buffer));
    memset(detectors[0].result_data, 0, sizeof(detectors[0].result_data));
    
    /* Initialize detector 1 (USART2) */
    detectors[1].huart = &huart2;
    detectors[1].detector_id = 1;
    detectors[1].state = TABLE_IDLE;
    detectors[1].error_type = ERROR_NONE;
    detectors[1].command = 0;
    detectors[1].retry_count = 0;
    detectors[1].rx_index = 0;
    detectors[1].timeout_start = 0;
    detectors[1].result_ready = 0;
    memset(detectors[1].rx_buffer, 0, sizeof(detectors[1].rx_buffer));
    memset(detectors[1].result_data, 0, sizeof(detectors[1].result_data));
    
    /* Initialize detector 2 (USART3) */
    detectors[2].huart = &huart3;
    detectors[2].detector_id = 2;
    detectors[2].state = TABLE_IDLE;
    detectors[2].error_type = ERROR_NONE;
    detectors[2].command = 0;
    detectors[2].retry_count = 0;
    detectors[2].rx_index = 0;
    detectors[2].timeout_start = 0;
    detectors[2].result_ready = 0;
    memset(detectors[2].rx_buffer, 0, sizeof(detectors[2].rx_buffer));
    memset(detectors[2].result_data, 0, sizeof(detectors[2].result_data));
    
    /* Disable all UARTs initially for power saving */
    for (uint8_t i = 0; i < NUM_DETECTORS; i++) {
        UARTService_DisableUART(i);
    }
}

/**
* @brief   Run UART service.
*/
void UARTService_Run(EventQueue_t *event_queue)
{
    for (uint8_t i = 0; i < NUM_DETECTORS; i++) {
        DetectorControl_t *det = &detectors[i];
        
        /* Poll RX only if not IDLE */
        if (det->state != TABLE_IDLE) {
            uart_poll_rx(det, event_queue);
            uart_check_timeout(det, event_queue);
        }
    }
}

/**
* @brief   Send command to detector.
*/
void UARTService_SendCommand(uint8_t detector_id, uint8_t command)
{
    if (detector_id >= NUM_DETECTORS) {
        return;
    }
    
    DetectorControl_t *det = &detectors[detector_id];
    
    /* Enable UART if disabled */
    if (det->huart->gState == HAL_UART_STATE_RESET) {
        HAL_UART_Init(det->huart);
    }
    
    /* Send command byte */
    HAL_UART_Transmit(det->huart, &command, 1, 100);
    
    /* Update detector control */
    det->command = command;
    det->rx_index = 0;
    det->timeout_start = HAL_GetTick();
}

/**
* @brief   Disable UART for power saving.
*/
void UARTService_DisableUART(uint8_t detector_id)
{
    if (detector_id >= NUM_DETECTORS) {
        return;
    }
    
    DetectorControl_t *det = &detectors[detector_id];
    
    /* Deinitialize UART */
    HAL_UART_DeInit(det->huart);
    
    /* Set GPIO pins to OUTPUT LOW for power saving */
    /* Note: This requires manual GPIO configuration */
}

/**
* @brief   Get detector state.
*/
DetectorState_t UARTService_GetState(uint8_t detector_id)
{
    if (detector_id >= NUM_DETECTORS) {
        return TABLE_IDLE;
    }
    
    return detectors[detector_id].state;
}

/**
* @brief   Get detector result data.
*/
const uint8_t* UARTService_GetResultData(uint8_t detector_id)
{
    if (detector_id >= NUM_DETECTORS) {
        return NULL;
    }
    
    return detectors[detector_id].result_data;
}

/**
* @brief   Validate and process UART data (called from FSM).
*/
bool UARTService_ValidateData(uint8_t detector_id, const uint8_t *data)
{
    if (detector_id >= NUM_DETECTORS || data == NULL) {
        return false;
    }
    
    /* Validate CRC (12 bytes: Serial[6] + Result[2] + Value[2] + CRC[2]) */
    if (!uart_validate_crc(data, 12)) {
        detectors[detector_id].error_type = ERROR_CRC;
        return false;
    }
    
    /* Copy to result data */
    memcpy(detectors[detector_id].result_data, data, 12);
    detectors[detector_id].result_ready = 1;
    
    /* Check result bytes (index 6-7: after 6 bytes serial) - Little Endian */
    uint16_t result = (uint16_t)data[6] | ((uint16_t)data[7] << 8);
    if (result == 0xAAAA) {  /* 0xAAAA = Success */
        return true;
    } else if (result == 0xAFAF) {  /* 0xAFAF = Fail */
        detectors[detector_id].error_type = ERROR_CALIB_FAIL;
        return false;
    } else if (result == 0xFFFF) {  /* 0xFFFF = Timeout */
        detectors[detector_id].error_type = ERROR_CALIB_TIMEOUT;
        return false;
    }
    
    return false;
}

/**
* @brief   Update detector state (called from FSM).
*/
void UARTService_SetState(uint8_t detector_id, DetectorState_t state)
{
    if (detector_id >= NUM_DETECTORS) {
        return;
    }
    
    detectors[detector_id].state = state;
}

/**
* @brief   Get detector error type.
*/
ErrorType_t UARTService_GetErrorType(uint8_t detector_id)
{
    if (detector_id >= NUM_DETECTORS) {
        return ERROR_NONE;
    }
    
    return detectors[detector_id].error_type;
}

/**
* @brief   Set detector error type.
*/
void UARTService_SetErrorType(uint8_t detector_id, ErrorType_t error_type)
{
    if (detector_id >= NUM_DETECTORS) {
        return;
    }
    
    detectors[detector_id].error_type = error_type;
}

/**
* @brief   Increment retry count.
*/
void UARTService_IncrementRetry(uint8_t detector_id)
{
    if (detector_id >= NUM_DETECTORS) {
        return;
    }
    
    detectors[detector_id].retry_count++;
}

/**
* @brief   Get retry count.
*/
uint8_t UARTService_GetRetryCount(uint8_t detector_id)
{
    if (detector_id >= NUM_DETECTORS) {
        return 0;
    }
    
    return detectors[detector_id].retry_count;
}

/**
* @brief   Reset retry count.
*/
void UARTService_ResetRetry(uint8_t detector_id)
{
    if (detector_id >= NUM_DETECTORS) {
        return;
    }
    
    detectors[detector_id].retry_count = 0;
}

/**
* @brief   Update timeout start.
*/
void UARTService_UpdateTimeout(uint8_t detector_id)
{
    if (detector_id >= NUM_DETECTORS) {
        return;
    }
    
    detectors[detector_id].timeout_start = HAL_GetTick();
}

/**
* @brief   Get detector command.
*/
uint8_t UARTService_GetCommand(uint8_t detector_id)
{
    if (detector_id >= NUM_DETECTORS) {
        return 0;
    }
    
    return detectors[detector_id].command;
}

/**
* @brief   Set detector command.
*/
void UARTService_SetCommand(uint8_t detector_id, uint8_t command)
{
    if (detector_id >= NUM_DETECTORS) {
        return;
    }
    
    detectors[detector_id].command = command;
}

/**
* @brief   Send data back to detector immediately.
* @details Sends data buffer to detector UART (echo function).
*/
void UARTService_SendData(uint8_t detector_id, const uint8_t *data, uint8_t len)
{
    if (detector_id >= NUM_DETECTORS || data == NULL || len == 0) {
        return;
    }
    
    DetectorControl_t *det = &detectors[detector_id];
    
    /* Enable UART if disabled */
    if (det->huart->gState == HAL_UART_STATE_RESET) {
        HAL_UART_Init(det->huart);
    }
    
    /* Send data immediately */
    HAL_UART_Transmit(det->huart, (uint8_t*)data, len, 100);
}

#ifdef __cplusplus
}
#endif
