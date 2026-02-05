# Build Instructions

## Prerequisites
- STM32CubeIDE or ARM GCC toolchain
- STM32L431RCTx target board
- ST-Link debugger

## Project Structure
```
Core/
├── Inc/
│   ├── main.h
│   ├── event_queue.h
│   ├── device_fsm.h
│   ├── uart_service.h
│   ├── led_service.h
│   └── button_service.h
└── Src/
    ├── main.c
    ├── event_queue.c
    ├── device_fsm.c
    ├── uart_service.c
    ├── led_service.c
    ├── button_service.c
    ├── stm32l4xx_hal_msp_new.c
    └── stm32l4xx_it.c
```

## Compilation

### Using STM32CubeIDE
1. Import project
2. Build → Build Project (Ctrl+B)
3. Flash → Run/Debug

### Using Makefile
```bash
cd Debug
make clean
make -j8
```

## Hardware Connections

### Buttons (Input, Pull-up, Active-low)
- Button 1 (External calib): PC10
- Button 2 (Internal calib): PC11

### LEDs (Output, Push-pull)
- Detector 0: Green=PC4, Red=PC5
- Detector 1: Green=PC6, Red=PC7
- Detector 2: Green=PC8, Red=PC9

### UART (9600 baud, 8N1)
- USART1 (Det 0): TX=PA9, RX=PA10
- USART2 (Det 1): TX=PA2, RX=PA3
- USART3 (Det 2): TX=PB10, RX=PB11

### RS485 (115200 baud, 8N1)
- LPUART1: TX=PC1, RX=PC0
- DE (Driver Enable): PC2

## Operation Flow

1. **Press Button 1 or 2**
   - Broadcast command to all IDLE detectors
   - All LEDs turn OFF
   - State: IDLE → WAIT_ACK

2. **Wait for ACK (2s timeout)**
   - Each detector responds independently
   - On ACK: State → CALIBRATING (Green blink 2Hz)
   - On timeout: Retry once, then error (Red blink 5Hz)

3. **Calibration (20s timeout)**
   - Detector sends 12-byte result frame
   - Success: Green LED ON
   - Fail: Red LED ON
   - CRC error: Red LED ON

## Debug via RS485
All status messages are sent to PC via LPUART1 (RS485).
Format: `[Det X] <message>\r\n`

Example output:
```
System initialized. Ready for calibration.
[Det 0] Calibration SUCCESS
[Det 1] Calibration FAIL
[Det 2] ACK timeout
```

## Troubleshooting

### Green blink forever
- Detector not sending 12-byte frame
- Check UART connection and baud rate

### Red blink 5Hz
- ACK or calibration timeout
- Check detector response time

### No response
- Check button debounce (50ms)
- Verify GPIO interrupt enabled
- Check event queue size (16 events)
