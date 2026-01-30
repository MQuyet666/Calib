# PROGRAM FLOW - CALIBRATION BOARD V2

## 📋 TỔNG QUAN HỆ THỐNG

Hệ thống STM32L4 điều khiển 3 detector độc lập, thực hiện calibration và báo cáo kết quả về PC qua RS485.

**MCU:** STM32L431RCTx  
**Kiến trúc:** Event-driven FSM (Finite State Machine)  
**Giao tiếp:**
- 3x UART (USART1, 2, 3) cho 3 detectors
- 1x LPUART1 (RS485) cho PC communication
- 2x Buttons (PC10, PC11)
- 6x LEDs (PC4-PC9: 3 Green + 3 Red)

---

## 🏗️ KIẾN TRÚC PHẦN MỀM

### Mô hình Event-Driven FSM

```
┌─────────────────────────────────────────────────────────────┐
│                       MAIN LOOP                              │
│  ┌───────────────────────────────────────────────────────┐  │
│  │  while(1) {                                           │  │
│  │    ButtonService_Run(&event_queue);  // Scan buttons │  │
│  │    UARTService_Run(&event_queue);    // Poll UART    │  │
│  │    DeviceFSM_Run(&event_queue);      // Process FSM  │  │
│  │  }                                                     │  │
│  └───────────────────────────────────────────────────────┘  │
└─────────────────────────────────────────────────────────────┘
```

### Các thành phần chính:

1. **Event Queue** - FIFO buffer 16 events
2. **Button Service** - Polling với debouncing
3. **UART Service** - UART polling, timeout, CRC validation
4. **LED Service** - Điều khiển LED với blink patterns
5. **PC Comm Service** - RS485 communication
6. **Device FSM** - State machine dispatcher

---

## 📊 STATE MACHINE (Device FSM)

### Sơ đồ trạng thái cho mỗi Detector:

```
                    ┌──────────────┐
                    │   IDLE       │◄────────────────┐
                    │ (UART OFF)   │                 │
                    └──────┬───────┘                 │
                           │                         │
                BUTTON PRESS (0x01/0x02)             │
                           │                         │
                           ▼                         │
                    ┌──────────────┐                 │
                    │  WAIT_ACK    │                 │
                    │ (Timeout 3s) │                 │
                    └──────┬───────┘                 │
                           │                         │
              ┌────────────┼────────────┐            │
              │ ACK OK     │ TIMEOUT    │            │
              ▼            ▼            ▼            │
       ┌──────────┐  (Retry once)  ┌──────────┐     │
       │CALIBRATE │                 │ TIMEOUT  │     │
       │(Timeout  │                 │(Display  │     │
       │  20s)    │                 │   2s)    │     │
       └────┬─────┘                 └────┬─────┘     │
            │                            │           │
    ┌───────┼────────┐                   │           │
    │ DATA OK│TIMEOUT │                   │           │
    ▼        ▼        ▼                   │           │
┌────────┐┌────────┐┌────────┐           │           │
│SUCCESS ││ ERROR  ││TIMEOUT │           │           │
│(Green) ││(Red 2Hz)│(Red 5Hz)│           │           │
│(2s)    ││(2s)    ││(2s)    │           │           │
└────┬───┘└────┬───┘└────┬───┘           │           │
     └─────────┴─────────┴───────────────┴───────────┘
              AUTO RETURN IDLE (2 seconds)
```

---

## 🔄 FLOW CHI TIẾT

### 1. KHỞI ĐỘNG SYSTEM (main.c)

```c
main() {
    // 1. Hardware Initialization
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_USART1_UART_Init();  // Detector 0
    
    // 2. Service Initialization
    EventQueue_Init(&g_event_queue);
    ButtonService_Init();      // Setup buttons PC10, PC11
    LEDService_Init();         // Setup LEDs PC4-PC9
    UARTService_Init();        // Setup 3 UARTs + LPUART
    PCComm_Init();             // Setup RS485 DE pin
    DeviceFSM_Init();          // Reset FSM states
    
    // 3. Main Loop
    while(1) {
        ButtonService_Run(&g_event_queue);
        UARTService_Run(&g_event_queue);
        DeviceFSM_Run(&g_event_queue);
    }
}
```

---

### 2. BUTTON SERVICE (button_service.c)

**Chức năng:** Scan buttons mỗi 10ms, debounce 50ms

```
┌─────────────────────────────────────────────────┐
│ ButtonService_Run()                             │
├─────────────────────────────────────────────────┤
│ 1. Đọc GPIO pins (PC10, PC11)                   │
│ 2. Detect state change                          │
│ 3. Wait DEBOUNCE_TIME (50ms)                    │
│ 4. If stable PRESSED && not posted:             │
│    - Create EVENT_BUTTON1_PRESSED/2             │
│    - Push to event_queue                        │
│    - Set event_posted flag                      │
└─────────────────────────────────────────────────┘
```

**Events sinh ra:**
- `EVENT_BUTTON1_PRESSED` - Calib external
- `EVENT_BUTTON2_PRESSED` - Calib internal

---

### 3. UART SERVICE (uart_service.c)

**Chức năng:** 
- Quản lý 3 UART cho 3 detectors
- Polling RX data
- Timeout detection
- CRC validation

#### 3.1 UART Polling

```
┌─────────────────────────────────────────────────┐
│ UARTService_Run()                               │
├─────────────────────────────────────────────────┤
│ FOR each detector:                              │
│   IF state != IDLE:                             │
│     1. uart_poll_rx()                           │
│        - Check RXNE flag                        │
│        - If WAIT_ACK && byte == 0xA0:           │
│          → EVENT_UART_ACK_RECEIVED              │
│        - If CALIBRATING && 11 bytes received:   │
│          → EVENT_UART_DATA_RECEIVED             │
│                                                  │
│     2. uart_check_timeout()                     │
│        - If WAIT_ACK && elapsed >= 3s:          │
│          → EVENT_TIMEOUT_ACK                    │
│        - If CALIBRATING && elapsed >= 20s:      │
│          → EVENT_TIMEOUT_CALIB                  │
└─────────────────────────────────────────────────┘
```

#### 3.2 CRC Validation (CRC16-CCITT)

```c
Polynomial: 0x1021
Initial: 0xFFFF

validate_crc(data[11]):
    received_crc = data[9:10]  // Last 2 bytes
    calculated_crc = crc16_ccitt(data[0:8])
    return received_crc == calculated_crc
```

---

### 4. DEVICE FSM (device_fsm.c)

**Chức năng:** Xử lý events và điều khiển state transitions

#### 4.1 FSM Event Processing

```
┌──────────────────────────────────────────────────────────┐
│ DeviceFSM_Run(event_queue)                               │
├──────────────────────────────────────────────────────────┤
│ 1. Process all events in queue:                          │
│    while (EventQueue_Pop(&event)) {                      │
│      detector_id = assign_detector(event)                │
│      current_state = GetState(detector_id)               │
│                                                           │
│      SWITCH (current_state) {                            │
│        CASE IDLE:         → fsm_idle_handler()           │
│        CASE WAIT_ACK:     → fsm_wait_ack_handler()       │
│        CASE CALIBRATING:  → fsm_calibrating_handler()    │
│        CASE SUCCESS/ERROR → fsm_result_handler()         │
│      }                                                    │
│    }                                                      │
│                                                           │
│ 2. Auto-return check:                                    │
│    FOR each detector in result states:                   │
│      IF elapsed >= 2s:                                   │
│        Generate EVENT_AUTO_RETURN_IDLE                   │
└──────────────────────────────────────────────────────────┘
```

#### 4.2 State Handlers Chi Tiết

##### A. IDLE State Handler

```
EVENT_BUTTON1_PRESSED / EVENT_BUTTON2_PRESSED
├─ Find first IDLE detector
├─ Send command (0x01/0x02) via UART
├─ Set state = WAIT_ACK
├─ Reset retry counter
├─ Start timeout timer
└─ LED = OFF
```

##### B. WAIT_ACK State Handler

```
EVENT_UART_ACK_RECEIVED (0xA0)
├─ Set state = CALIBRATING
├─ Update timeout timer (20s)
└─ LED = GREEN_BLINK_2HZ

EVENT_TIMEOUT_ACK (3 seconds)
├─ IF retry_count == 0:
│  ├─ Increment retry_count
│  ├─ Resend command
│  └─ Restart timeout timer
├─ ELSE (2nd timeout):
│  ├─ Set state = TIMEOUT
│  ├─ Set error = ERROR_ACK_TIMEOUT
│  ├─ LED = RED_BLINK_5HZ
│  └─ PCComm_SendError(0xFF)
```

##### C. CALIBRATING State Handler

```
EVENT_UART_DATA_RECEIVED (11 bytes)
├─ Validate CRC
├─ IF CRC valid:
│  ├─ Parse result byte
│  ├─ IF result == 0xAA (SUCCESS):
│  │  ├─ Set state = SUCCESS
│  │  ├─ LED = GREEN_ON
│  │  └─ PCComm_SendResult()
│  ├─ ELSE IF result == 0xAF (FAIL):
│  │  ├─ Set state = ERROR
│  │  ├─ LED = RED_BLINK_2HZ
│  │  └─ PCComm_SendResult()
├─ ELSE (CRC error):
│  ├─ Set state = ERROR
│  ├─ Set error = ERROR_CRC
│  ├─ LED = RED_BLINK_2HZ
│  └─ PCComm_SendError(0xFF)

EVENT_TIMEOUT_CALIB (20 seconds)
├─ Set state = TIMEOUT
├─ Set error = ERROR_CALIB_TIMEOUT
├─ LED = RED_BLINK_5HZ
└─ PCComm_SendError(0xFF)
```

##### D. Result State Handler

```
EVENT_AUTO_RETURN_IDLE (after 2s display)
├─ Set state = IDLE
├─ Disable UART (power saving)
└─ Keep LED state (preserved)
```

---

### 5. LED SERVICE (led_service.c)

**Chức năng:** Điều khiển 6 LEDs (3 Green + 3 Red) cho 3 detectors

#### 5.1 LED Mapping

| Detector | Green LED | Red LED |
|----------|-----------|---------|
| 0        | PC4       | PC7     |
| 1        | PC5       | PC8     |
| 2        | PC6       | PC9     |

#### 5.2 LED States

```
┌─────────────────────────────────────────────────┐
│ LED State           │ Pattern    │ Meaning      │
├─────────────────────┼────────────┼──────────────┤
│ LED_OFF             │ Both OFF   │ Idle/Ready   │
│ LED_GREEN_ON        │ Green ON   │ Success      │
│ LED_GREEN_BLINK_2HZ │ Green 2Hz  │ Calibrating  │
│ LED_RED_BLINK_2HZ   │ Red 2Hz    │ Logic Error  │
│ LED_RED_BLINK_5HZ   │ Red 5Hz    │ Timeout      │
└─────────────────────────────────────────────────┘

Blink timing:
- 2Hz: Toggle every 250ms (T = 500ms)
- 5Hz: Toggle every 100ms (T = 200ms)
```

#### 5.3 LED Update Flow

```
LEDService_Run()
├─ FOR each detector LED:
│  ├─ IF blinking state:
│  │  ├─ Check elapsed time
│  │  ├─ IF >= toggle_period:
│  │  │  ├─ Toggle blink_state
│  │  │  └─ Update GPIO
│  └─ ELSE: Keep current state
```

---

### 6. PC COMM SERVICE (pc_comm_service.c)

**Chức năng:** Gửi kết quả về PC qua RS485 (LPUART1)

#### 6.1 RS485 Control

```
RS485 DE Pin: PC2 (Direction Enable)
- HIGH = Transmit mode
- LOW  = Receive mode

rs485_transmit():
├─ Set DE = HIGH (TX mode)
├─ Delay 10us (transceiver switch time)
├─ HAL_UART_Transmit(data)
├─ Delay 10us (last byte complete)
└─ Set DE = LOW (RX mode)
```

#### 6.2 Protocol Formats

##### Success/Fail Result:

```
┌──────────────────────────────────────────────────┐
│ Byte │ Field         │ Description               │
├──────┼───────────────┼───────────────────────────┤
│ 0    │ CMD           │ 0xFF                      │
│ 1-6  │ Serial        │ Detector serial (6 bytes) │
│ 7    │ Result        │ 0xAA=OK, 0xAF=Fail        │
│ 8-9  │ Threshold     │ Threshold value (2 bytes) │
│ 10-11│ CRC           │ CRC16-CCITT               │
└──────────────────────────────────────────────────┘
Total: 12 bytes
```

##### Error Message:

```
┌──────────────────────────────────────────────────┐
│ Byte │ Field         │ Description               │
├──────┼───────────────┼───────────────────────────┤
│ 0    │ CMD           │ 0xFF                      │
│ 1    │ Serial        │ Detector ID (0/1/2)       │
│ 2    │ Error Code    │ 0xFF = Timeout/CRC error  │
│ 3-4  │ Threshold     │ 0x0000                    │
│ 5-6  │ CRC           │ CRC16-CCITT               │
└──────────────────────────────────────────────────┘
Total: 7 bytes
```

---

## 🎯 LUỒNG HOẠT ĐỘNG HOÀN CHỈNH

### Scenario: Calibration Success

```
User presses Button 1 (PC10)
    │
    ▼
[ButtonService] Detects BUTTON1_PRESSED
    │
    ├─ Debounce 50ms
    ├─ Push EVENT_BUTTON1_PRESSED to queue
    │
    ▼
[DeviceFSM] Process event
    │
    ├─ Find first IDLE detector (e.g., Detector 0)
    ├─ Call UARTService_SendCommand(0, 0x01)
    │   └─ USART1 transmits: 0x01
    ├─ Set state[0] = WAIT_ACK
    ├─ Start timeout timer (3s)
    └─ LEDService_SetState(0, LED_OFF)
    │
    ▼
[UARTService] Polls USART1
    │
    ├─ Receives byte: 0xA0 (ACK)
    ├─ Push EVENT_UART_ACK_RECEIVED to queue
    │
    ▼
[DeviceFSM] Process ACK event
    │
    ├─ Set state[0] = CALIBRATING
    ├─ Update timeout timer (20s)
    └─ LEDService_SetState(0, LED_GREEN_BLINK_2HZ)
        └─ Green LED blinks 2Hz
    │
    ▼
[UARTService] Receives data (15 seconds later)
    │
    ├─ Byte 0: Serial[0]
    ├─ Byte 1: Serial[1]
    ├─ ...
    ├─ Byte 10: CRC[1]
    ├─ Buffer full (11 bytes)
    ├─ Push EVENT_UART_DATA_RECEIVED to queue
    │
    ▼
[DeviceFSM] Process data event
    │
    ├─ Call UARTService_ValidateData(0, data)
    │   ├─ Calculate CRC16-CCITT
    │   ├─ Compare with received CRC
    │   ├─ Parse result byte: 0xAA (SUCCESS)
    │   └─ Return true
    ├─ Set state[0] = SUCCESS
    ├─ LEDService_SetState(0, LED_GREEN_ON)
    │   └─ Green LED ON solid
    └─ Call PCComm_SendResult(0)
        └─ RS485 transmits 12 bytes to PC
    │
    ▼
[Wait 2 seconds]
    │
    ▼
[DeviceFSM] Auto-return check
    │
    ├─ Generate EVENT_AUTO_RETURN_IDLE
    ├─ Set state[0] = IDLE
    ├─ Disable UART (power saving)
    └─ Keep LED state (Green ON preserved)
    │
    ▼
System ready for next calibration
```

### Scenario: Timeout Error

```
Button pressed → Command sent → Wait ACK
    │
    ├─ 3 seconds pass... no ACK
    │
    ▼
[UARTService] Detects timeout
    │
    ├─ Push EVENT_TIMEOUT_ACK to queue
    │
    ▼
[DeviceFSM] Retry logic
    │
    ├─ IF retry_count == 0:
    │   ├─ Increment retry_count
    │   ├─ Resend command (0x01)
    │   └─ Restart timer
    │
    ├─ 3 more seconds... still no ACK
    │
    ▼
[UARTService] Timeout again
    │
    ├─ Push EVENT_TIMEOUT_ACK to queue
    │
    ▼
[DeviceFSM] Give up
    │
    ├─ Set state = TIMEOUT
    ├─ Set error = ERROR_ACK_TIMEOUT
    ├─ LEDService_SetState(RED_BLINK_5HZ)
    │   └─ Red LED blinks fast (5Hz)
    └─ PCComm_SendError(0xFF)
        └─ Send error to PC
    │
    ▼
[After 2s] Auto-return to IDLE
```

---

## ⚙️ CẤU HÌNH PHẦN CỨNG

### UART Configuration

| UART    | Baudrate | Detector/Function |
|---------|----------|-------------------|
| USART1  | 115200   | Detector 0        |
| USART2  | 9600     | Detector 1        |
| USART3  | 9600     | Detector 2        |
| LPUART1 | 115200   | PC Communication  |

### GPIO Mapping

```
Buttons:
├─ PC10: Button 1 (Calib External)
└─ PC11: Button 2 (Calib Internal)

LEDs:
├─ PC4: Detector 0 Green
├─ PC5: Detector 1 Green
├─ PC6: Detector 2 Green
├─ PC7: Detector 0 Red
├─ PC8: Detector 1 Red
└─ PC9: Detector 2 Red

RS485:
└─ PC2: DE (Direction Enable)
```

---

## 🔧 CÁC TÍNH NĂNG ĐẶC BIỆT

### 1. Multi-Detector Support
- 3 detectors hoạt động **độc lập** và **đồng thời**
- Mỗi detector có FSM riêng
- Button event tự động assign cho detector IDLE đầu tiên

### 2. Power Saving
- UART disabled ở IDLE state
- Chỉ enable khi cần calibrate
- GPIO set LOW khi UART off

### 3. Error Handling
- ACK timeout: Retry 1 lần
- CRC validation: Reject invalid data
- Calibration timeout: 20 seconds max
- Error reporting qua RS485

### 4. Event-Driven Architecture
- Non-blocking operation
- Event queue buffer (16 events)
- Priority: Button → UART → FSM

---

## 📝 TIMEOUT & RETRY LOGIC

```
┌───────────────────────────────────────────────────┐
│ State         │ Timeout │ Retry │ Action          │
├───────────────┼─────────┼───────┼─────────────────┤
│ WAIT_ACK      │ 3s      │ 1x    │ Resend command  │
│ CALIBRATING   │ 20s     │ No    │ Report timeout  │
│ SUCCESS/ERROR │ 2s      │ No    │ Return to IDLE  │
└───────────────────────────────────────────────────┘
```

---

## 🔍 DEBUGGING TIPS

### Check State
```c
DetectorState_t state = UARTService_GetState(detector_id);
ErrorType_t error = UARTService_GetErrorType(detector_id);
```

### Monitor Events
- Set breakpoint in `EventQueue_Push()`
- Check `event.type` and `event.detector_id`

### LED Indicators
- OFF: Idle
- Green solid: Success
- Green blink 2Hz: Calibrating
- Red blink 2Hz: Logic error
- Red blink 5Hz: Timeout

---

## 📚 TÀI LIỆU THAM KHẢO

- `SYSTEM_DESIGN2.md` - System design document
- `app_events.h` - Event type definitions
- `device_fsm.c` - FSM implementation
- `uart_service.c` - UART & CRC implementation

---

**Document Version:** 1.0  
**Date:** 2026-01-30  
**Author:** Auto-generated from source code analysis
