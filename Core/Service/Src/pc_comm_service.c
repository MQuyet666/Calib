/**
*   @file    pc_comm_service.c
*   @version 1.0.0
*   @brief   PC communication service implementation.
*   @details RS485 communication with CRC calculation.
*/

#ifdef __cplusplus
extern "C"{
#endif

/*==================================================================================================
*                                      INCLUDE FILES
==================================================================================================*/
#include "pc_comm_service.h"
#include "uart_service.h"
#include "main.h"
#include <string.h>

/*==================================================================================================
*                              SOURCE FILE VERSION INFORMATION
==================================================================================================*/
#define PC_COMM_SERVICE_SW_MAJOR_VERSION_C               1
#define PC_COMM_SERVICE_SW_MINOR_VERSION_C               0
#define PC_COMM_SERVICE_SW_PATCH_VERSION_C               0

/*==================================================================================================
*                                     FILE VERSION CHECKS
==================================================================================================*/
#if ((PC_COMM_SERVICE_SW_MAJOR_VERSION_C != PC_COMM_SERVICE_SW_MAJOR_VERSION) || \
     (PC_COMM_SERVICE_SW_MINOR_VERSION_C != PC_COMM_SERVICE_SW_MINOR_VERSION) || \
     (PC_COMM_SERVICE_SW_PATCH_VERSION_C != PC_COMM_SERVICE_SW_PATCH_VERSION))
    #error "Software Version Numbers of pc_comm_service.c and pc_comm_service.h are different"
#endif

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

/*==================================================================================================
*                                      GLOBAL CONSTANTS
==================================================================================================*/

/*==================================================================================================
*                                      GLOBAL VARIABLES
==================================================================================================*/

/*==================================================================================================
*                                   LOCAL FUNCTION PROTOTYPES
==================================================================================================*/

static void rs485_enable_tx(void);
static void rs485_enable_rx(void);
static void rs485_transmit(const uint8_t *data, uint16_t len);
static uint16_t calculate_crc(const uint8_t *data, uint8_t len);

/*==================================================================================================
*                                       LOCAL FUNCTIONS
==================================================================================================*/

/**
* @brief   Enable RS485 transmit mode.
*/
static void rs485_enable_tx(void)
{
    HAL_GPIO_WritePin(RS485_DE_PORT, RS485_DE_PIN, GPIO_PIN_SET);
    /* Wait for transceiver to switch (10us minimum) */
    for (volatile uint32_t i = 0; i < 100; i++);
}

/**
* @brief   Enable RS485 receive mode.
*/
static void rs485_enable_rx(void)
{
    /* Wait for last byte to complete (10us minimum) */
    for (volatile uint32_t i = 0; i < 100; i++);
    HAL_GPIO_WritePin(RS485_DE_PORT, RS485_DE_PIN, GPIO_PIN_RESET);
}

/**
* @brief   Transmit data via RS485.
*/
static void rs485_transmit(const uint8_t *data, uint16_t len)
{
    rs485_enable_tx();
    HAL_UART_Transmit(&hlpuart1, (uint8_t*)data, len, 1000);
    rs485_enable_rx();
}

/**
* @brief   Calculate CRC16-CCITT.
*/
static uint16_t calculate_crc(const uint8_t *data, uint8_t len)
{
    uint16_t crc = 0xFFFF;
    
    for (uint8_t i = 0; i < len; i++) {
        crc ^= (uint16_t)data[i] << 8;
        
        for (uint8_t j = 0; j < 8; j++) {
            if (crc & 0x8000) {
                crc = (crc << 1) ^ 0x1021;
            } else {
                crc = crc << 1;
            }
        }
    }
    
    return crc;
}

/*==================================================================================================
*                                       GLOBAL FUNCTIONS
==================================================================================================*/

/**
* @brief   Initialize PC communication service.
*/
void PCComm_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    /* Enable GPIOC clock */
    __HAL_RCC_GPIOC_CLK_ENABLE();
    
    /* Configure PC2 as output for RS485 DE control */
    GPIO_InitStruct.Pin = RS485_DE_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(RS485_DE_PORT, &GPIO_InitStruct);
    
    /* Set to receive mode initially */
    rs485_enable_rx();
}

/**
* @brief   Send calibration result to PC.
*/
void PCComm_SendResult(uint8_t detector_id)
{
    if (detector_id >= 3) {
        return;
    }
    
    const uint8_t *result_data = UARTService_GetResultData(detector_id);
    if (result_data == NULL) {
        return;
    }
    
    uint8_t tx_buffer[13];  /* CMD + Serial[6] + Result + Unused + ResultValue[2] + CRC[2] */
    
    /* Get command from UART service (0x01 or 0x02) */
    uint8_t command = UARTService_GetCommand(detector_id);
    
    /* Format: CMD + Serial + Result + Unused + ResultValue + NEW_CRC */
    tx_buffer[0] = command;                      /* CMD (0x01 or 0x02) */
    memcpy(&tx_buffer[1], &result_data[0], 6);  /* Serial (6 bytes) */
    tx_buffer[7] = result_data[6];               /* Result */
    tx_buffer[8] = result_data[7];               /* Unused byte */
    tx_buffer[9] = result_data[8];               /* Result value high byte */
    tx_buffer[10] = result_data[9];              /* Result value low byte */
    
    /* Calculate CRC for first 11 bytes */
    uint16_t crc = calculate_crc(tx_buffer, 11);
    tx_buffer[11] = (crc >> 8) & 0xFF;  /* CRC high byte */
    tx_buffer[12] = crc & 0xFF;         /* CRC low byte */
    
    /* Transmit via RS485 */
    rs485_transmit(tx_buffer, 13);
}

/**
* @brief   Send error code to PC.
*/
void PCComm_SendError(uint8_t detector_id, uint8_t error_code)
{
    if (detector_id >= 3) {
        return;
    }
    
    uint8_t tx_buffer[7];  /* CMD + Serial + Error + Threshold + CRC */
    
    /* Format error message */
    tx_buffer[0] = error_code;      /* CMD = 0xFF */
    tx_buffer[1] = detector_id;     /* Serial = detector_id */
    tx_buffer[2] = error_code;      /* Result = error_code */
    tx_buffer[3] = 0x00;            /* Threshold = 0 */
    tx_buffer[4] = 0x00;
    
    /* Calculate CRC */
    uint16_t crc = calculate_crc(tx_buffer, 5);
    tx_buffer[5] = (crc >> 8) & 0xFF;
    tx_buffer[6] = crc & 0xFF;
    
    /* Transmit via RS485 */
    rs485_transmit(tx_buffer, 7);
}

#ifdef __cplusplus
}
#endif
