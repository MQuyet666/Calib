/*
 * device_fsm.h
 * Finite State Machine for each detector (parallel independent operation)
 */

#ifndef DEVICE_FSM_H
#define DEVICE_FSM_H

#include <stdint.h>
#include <stdbool.h>
#include "event_queue.h"

// Number of detectors
#define NUM_DETECTORS 3

// Detector states
typedef enum {
    STATE_IDLE = 0,
    STATE_WAIT_ACK,
    STATE_CALIBRATING,
} DetectorState;

// Calibration commands
#define CMD_CALIB_EXTERNAL  0x01
#define CMD_CALIB_INTERNAL  0x02
#define ACK_BYTE            0xA0

// Response codes (2 bytes, little-endian)
#define RESP_SUCCESS        0xAAAA
#define RESP_FAIL           0xAFAF
#define RESP_TIMEOUT        0xFFFF

// Timeouts (in milliseconds)
#define ACK_TIMEOUT_MS      2000
#define CALIB_TIMEOUT_MS    20000

// Result frame structure: [Serial(6)] [Result(2)] [Threshold(2)] [CRC16(2)] = 12 bytes
#define RESULT_FRAME_SIZE   12

// Detector structure
typedef struct {
    DetectorState state;
    uint8_t cmd_type;           // CMD_CALIB_EXTERNAL or CMD_CALIB_INTERNAL
    uint8_t retry_count;        // Max 1 retry
    uint32_t timeout_counter;   // Milliseconds counter
    uint8_t rx_buffer[RESULT_FRAME_SIZE];
    uint16_t rx_index;
} Detector;

// FSM functions
void fsm_init(void);
void fsm_handle_event(Detector* det, uint8_t detector_id, Event* event);
void fsm_timer_tick(void);  // Called every 1ms from timer ISR
Detector* fsm_get_detector(uint8_t detector_id);
const char* fsm_get_state_name(DetectorState state);

#endif // DEVICE_FSM_H
