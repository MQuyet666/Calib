# System Design - Calibration Board (Bàn Calib)

## 1. Tổng Quan Hệ Thống

Bàn calib (Calibration Board) là hệ thống điều khiển và giám sát quá trình hiệu chuẩn cho 3 detector (đầu báo khói). Hệ thống sử dụng MCU STM32L431RCTX để điều phối giao tiếp với các detector và PC, đồng thời hiển thị trạng thái qua LED.

### 1.1. Mục Đích
- Tự động hóa quá trình hiệu chuẩn cho 3 detector
- Giám sát và báo cáo trạng thái hiệu chuẩn
- Giao tiếp với PC để nhận lệnh và gửi kết quả

### 1.2. Thành Phần Chính
- **MCU**: STM32L431RCTX (64-pin LQFP)
- **Communication**: 3 UART (3 Detectors), 1 RS485 (PC)
- **Input**: 4 buttons (SW1, SW2, SW3, SW4)
- **Output**: 8 LEDs (4 green: GLED_1~3, L_GRN1; 4 red: RLED_1~3, L_RED1)
- **Storage**: EEPROM (I2C)
- **Power**: 12V input, 3.3V logic

---

## 2. Kiến Trúc Phần Cứng

### 2.1. UART Configuration

| Chức năng | UART | TX Pin | RX Pin | DE Pin | Baudrate | Mô tả |
|-----------|------|--------|--------|--------|----------|-------|
| PC Communication (RS485) | LPUART1 | PC1 | PC0 | PC2 | 115200 | Giao tiếp RS485 với máy tính |
| Detector 1 | USART1 | PA9 | PA10 | - | 9600 | Đầu báo khói số 1 (SD_TXD1/RXD1) |
| Detector 2 | USART2 | PA2 | PA3 | - | 9600 | Đầu báo khói số 2 (SD_TXD2/RXD2) |
| Detector 3 | USART3 | PB10 | PB11 | - | 9600 | Đầu báo khói số 3 (SD_TXD3/RXD3) |

**Note**: RS485 DE (Driver Enable) pin PC2 điều khiển chế độ TX/RX cho transceiver.

### 2.2. LED Status Indicators

| Detector | LED Green | LED Red | Mô tả |
|----------|-----------|---------|-------|
| Detector 1 | PC4 (GLED_1) | PC5 (RLED_1) | Hiển thị trạng thái Detector 1 |
| Detector 2 | PC6 (GLED_2) | PC7 (RLED_2) | Hiển thị trạng thái Detector 2 |
| Detector 3 | PC8 (GLED_3) | PC9 (RLED_3) | Hiển thị trạng thái Detector 3 |

### 2.3. Button Interface

| Button | Pin | Port | Cấu hình | Chức năng |
|--------|-----|------|----------|-----------|
| Button 1 | PC10 | GPIOC | Input, Pull-up, Polled (10ms) | Command Calib ngoài (0x01) |
| Button 2 | PC11 | GPIOC | Input, Pull-up, Polled (10ms) | Command Calib trong (0x02) |

---

## 3. Giao Thức Truyền Thông

### 3.1. Communication với Detector (Smoke Detector - SD)

#### 3.1.1. Command Format (CB -> SD)
```
Click button 1: Command Calib ngoài
- Length: 1 byte
- Data: 0x01 (CMD_CALIB_EXTERNAL)

Click button 2: Command Calib trong
- Length: 1 byte
- Data: 0x02 (CMD_CALIB_INTERNAL)
```

#### 3.1.2. ACK Response (SD -> CB)
```
- Length: 1 byte
- Data: 0xA0 (ACK)
```

#### 3.1.3. Result Response (SD -> CB)
```
- Length: 6 bytes (ĐÚNG)
- Format: Serial + Result + Calib_threshold + CRC
  - Serial: 1 byte
  - Result: 1 byte (0xAA: SUCCESS, 0xAF: FAIL)
  - Calib_threshold: 2 bytes
  - CRC: 2 bytes
```

### 3.2. Communication với PC

#### 3.2.1. Command Format (CB -> PC)
```
- Format: CMD + Serial + Result + Calib_threshold + CRC
- Total length: 1 + 1 + 1 + 2 + 2 = 7 bytes
- Example: 01 01 02 03 04 05 06 AA FA FA + CRC
```

#### 3.2.2. Response Codes
```
CMD_CALIB_EXTERNAL  0x01
CMD_CALIB_INTERNAL  0x02

RESP_SUCCESS        0xAA
RESP_FAIL           0xAF
RESP_TIMEOUT        0xFF
```

---

## 4. State Machine Design

### 4.1. System States (Simplified - Debug Friendly)

#### Timeout Summary
| State | Timeout Value | On Timeout → Next State | Retry Logic |
|-------|---------------|------------------------|-------------|
| TABLE_WAIT_ACK | 3s | Tự động retry nội bộ 1 lần → TABLE_TIMEOUT | 1 lần retry (tích hợp sẵn) |
| TABLE_CALIBRATING | 20s | TABLE_TIMEOUT | Không retry |
| TABLE_IDLE | - | - | - |
| TABLE_BUSY | - | Auto → TABLE_WAIT_ACK | - |
| TABLE_SUCCESS | - | Auto → TABLE_IDLE sau 2s | - |
| TABLE_ERROR | - | Auto → TABLE_IDLE sau 2s | - |
| TABLE_TIMEOUT | - | Auto → TABLE_IDLE sau 2s | - |

### 4.2. State Descriptions (Debug Friendly)

| State | Mô tả | Điều kiện chuyển | LED | Timeout |
|-------|-------|------------------|-----|---------|
| **TABLE_IDLE** | Trạng thái sẵn sàng, UART đã disable | Button press → TABLE_BUSY | Giữ nguyên trạng thái trước | - |
| **TABLE_BUSY** | Khởi tạo UART và gửi command | Auto → TABLE_WAIT_ACK | OFF | - |
| **TABLE_WAIT_ACK** | Chờ ACK với retry tự động | ACK received → CALIBRATING<br>Timeout (có retry) → **TIMEOUT** | OFF | 3s (retry 1 lần) |
| **TABLE_CALIBRATING** | Đang hiệu chuẩn, chờ result | Nhận 6 bytes hợp lệ:<br>- Result=0xAA → SUCCESS<br>- Result=0xAF → **ERROR**<br>- CRC error → **ERROR**<br>- Timeout 20s → **TIMEOUT** | Xanh nhấp 2Hz | 20s |
| **TABLE_SUCCESS** | Hiệu chuẩn thành công | Auto → IDLE sau 2s | Xanh sáng | 2s |
| **TABLE_ERROR** | Lỗi logic (Calib fail, CRC error) | Auto → IDLE sau 2s | Đỏ nhấp 2Hz | 2s |
| **TABLE_TIMEOUT** | Timeout (ACK/Calib) | Auto → IDLE sau 2s | **Đỏ nhấp 5Hz** | 2s |

### 4.3. State Transition Actions (Simplified)

#### TABLE_IDLE
```
1. UART disabled, GPIO pins = OUTPUT LOW (tiết kiệm điện)
2. LED giữ nguyên trạng thái trước
3. Khi button pressed → chuyển TABLE_BUSY
```

#### TABLE_BUSY
```
1. Enable UART
2. Gửi 1 byte command (0x01 hoặc 0x02)
3. Khởi động timeout counter
4. Chuyển ngay TABLE_WAIT_ACK
```

#### TABLE_WAIT_ACK
```
1. Poll UART tìm byte 0xA0 (ACK)
2. Nếu nhận 0xA0 → Clear timeout, chuyển CALIBRATING
3. Nếu timeout:
   - Lần 1: Gửi lại command, reset timeout
   - Lần 2: Chuyển TABLE_ERROR
```

#### TABLE_CALIBRATING
```
1. LED xanh nhấp 2Hz (báo đang calib)
2. Poll UART thu 6 bytes vào buffer
3. Khi đủ 6 bytes:
   - Validate CRC
   - Check result field (0xAA/0xAF)
   - CRC OK + result=0xAA → TABLE_SUCCESS
   - CRC OK + result=0xAF → TABLE_ERROR (set error_type=ERROR_CALIB_FAIL)
   - CRC sai → TABLE_ERROR (set error_type=ERROR_CRC)
4. Timeout 20s → TABLE_TIMEOUT (set error_type=ERROR_CALIB_TIMEOUT)
```

#### TABLE_SUCCESS
```
1. LED xanh sáng (không nhấp)
2. Lưu result data
3. Gửi về PC: CMD + Serial + 0xAA + Threshold + CRC
4. Sau 2s tự động → TABLE_IDLE
```

#### TABLE_ERROR
```
1. LED đỏ nhấp 2Hz
2. Gửi về PC theo error_type:
   - ERROR_CALIB_FAIL: CMD + Serial + 0xAF + Threshold + CRC
   - ERROR_CRC: CMD + Serial + 0xFF + CRC
3. Sau 2s tự động → TABLE_IDLE
```

#### TABLE_TIMEOUT
```
1. LED đỏ nhấp 5Hz (phân biệt với ERROR)
2. Gửi về PC theo error_type:
   - ERROR_ACK_TIMEOUT: CMD + Serial + 0xFF + CRC
   - ERROR_CALIB_TIMEOUT: CMD + Serial + 0xFF + CRC
3. Sau 2s tự động → TABLE_IDLE
```

---

## 5. LED Status Indicators

### 5.1. LED States

| Trạng thái | LED Green | LED Red | Mô tả |
|------------|-----------|---------|-------|
| Idle | Theo trạng thái trước | Theo trạng thái trước | Giữ trạng thái hiển thị result |
| Busy / Wait ACK | OFF | OFF | Đang gửi lệnh và chờ ACK |
| Calibrating | Nhấp 2Hz | OFF | Đang hiệu chuẩn |
| Success | ON (sáng) | OFF | Thành công - Hiển thị 2s |
| Error | OFF | Nhấp 2Hz | Lỗi logic (fail/CRC) - Hiển thị 2s |
| Timeout | OFF | **Nhấp 5Hz** | Timeout (ACK/Calib) - Hiển thị 2s - **DỄ PHÂN BIỆT** |

### 5.2. LED Control Modes (Debug Friendly)

```c
typedef enum {
    LED_OFF,              // Tắt cả 2 LED
    LED_GREEN_ON,         // Xanh sáng (success)
    LED_GREEN_BLINK_2HZ,  // Xanh nhấp 2Hz (calibrating)
    LED_RED_BLINK_2HZ,    // Đỏ nhấp 2Hz (error/fail)
    LED_RED_BLINK_5HZ     // Đỏ nhấp 5Hz (timeout) - DỄ PHÂN BIỆT
} LEDState_t;
```

---

## 6. Timing Requirements

### 6.1. Timeout Values (Optimized)

| Operation | Timeout | Retry | Mô tả |
|-----------|---------|-------|-------|
| Wait ACK | 3s | 1 lần | Thời gian chờ ACK (giảm từ 5s) |
| Calibrating | 20s | Không | Thời gian tối đa cho quá trình hiệu chuẩn |
| Result display | 2s | - | Thời gian hiển thị SUCCESS/ERROR trước khi về IDLE |

### 6.2. LED Blink Frequencies (Debug Friendly)

| Frequency | Period | ON Time | OFF Time | Usage |
|-----------|--------|---------|----------|-------|
| 2Hz | 500ms | 250ms | 250ms | Calibrating (green), Error/Fail (red) |
| 5Hz | 200ms | 100ms | 100ms | Timeout (red) - PHÂN BIỆT TIMEOUT |

---

## 7. Error Handling

### 7.1. Error Handling (Debug Friendly - 2 Categories)

#### A. TIMEOUT Errors (LED đỏ 5Hz) → TABLE_TIMEOUT

1. **ACK Timeout** (ERROR_ACK_TIMEOUT)
   - Retry 1 lần tự động trong WAIT_ACK
   - Vẫn không nhận được ACK → TIMEOUT
   - Gửi 0xFF về PC

2. **Calibration Timeout** (ERROR_CALIB_TIMEOUT)
   - Không nhận được response trong 20s
   - Không retry
   - Gửi 0xFF về PC

#### B. LOGIC Errors (LED đỏ 2Hz) → TABLE_ERROR

3. **Calibration Fail** (ERROR_CALIB_FAIL)
   - Nhận được result=0xAF từ detector
   - Gửi 0xAF về PC

4. **CRC Error** (ERROR_CRC)
   - CRC không hợp lệ
   - Gửi 0xFF về PC

**Tự động recovery:** Sau 2s ở ERROR/TIMEOUT state, tự động về IDLE

**Debug benefit:** Nhìn LED biết ngay timeout (5Hz) hay lỗi logic (2Hz)

---

## 8. Data Structures

### 8.1. State Machine Structure (Debug Friendly)

```c
typedef enum {
    TABLE_IDLE,         // Sẵn sàng, UART disabled
    TABLE_BUSY,         // Đang gửi command
    TABLE_WAIT_ACK,     // Chờ ACK (có retry tự động)
    TABLE_CALIBRATING,  // Đang hiệu chuẩn
    TABLE_SUCCESS,      // Thành công
    TABLE_ERROR,        // Lỗi logic (fail/CRC) - LED 2Hz
    TABLE_TIMEOUT       // Timeout (ACK/Calib) - LED 5Hz
} TABLEState_t;

// Error type for debugging
typedef enum {
    ERROR_NONE = 0,
    ERROR_ACK_TIMEOUT,      // Không nhận được ACK
    ERROR_CALIB_TIMEOUT,    // Timeout trong calibration
    ERROR_CALIB_FAIL,       // Detector báo fail (0xAF)
    ERROR_CRC               // CRC không hợp lệ
} ErrorType_t;
```

### 8.2. Detector Control Structure (Optimized)

```c
typedef struct {
    // Hardware
    UART_HandleTypeDef *huart;
    GPIO_TypeDef *led_green_port;
    uint16_t led_green_pin;
    GPIO_TypeDef *led_red_port;
    uint16_t led_red_pin;
    
    // State machine
    TABLEState_t state;
    ErrorType_t error_type;          // Debug: lưu loại lỗi
    uint8_t command;                 // 0x01 hoặc 0x02
    uint8_t retry_count;             // 0 hoặc 1
    
    // RX data
    uint8_t rx_buffer[6];            // Buffer 6 bytes
    uint8_t rx_index;                // Index hiện tại
    
    // Timing
    uint32_t timeout_start;          // Dùng chung cho ACK và Calib timeout
    uint32_t led_toggle_tick;        // Thời điểm toggle LED gần nhất
    
    // LED control  
    LEDState_t led_state;
    
    // Result
    uint8_t result_data[6];          // Serial + Result + Threshold + CRC
    uint8_t result_ready;            // Flag result sẵn sàng gửi PC
} DetectorControl_t;
```

### 8.3. Response Structure

```c
typedef struct {
    uint8_t serial;                  // Serial number
    uint8_t result;                  // Result (0xAA, 0xAF)
    uint16_t calib_threshold;        // Calibration threshold
    uint16_t crc;                    // CRC checksum
} TABLEResponse_t;
```

### 8.4. Task Scheduler Structure

```c
// Event types for FSM
typedef enum {
    EVENT_NONE = 0,
    EVENT_BUTTON1_PRESSED,       // Button 1 (Calib external)
    EVENT_BUTTON2_PRESSED,       // Button 2 (Calib internal)
    EVENT_UART_ACK_RECEIVED,     // ACK received from detector
    EVENT_UART_DATA_RECEIVED,    // Result data received
    EVENT_TIMEOUT_ACK,           // ACK timeout
    EVENT_TIMEOUT_CALIB,         // Calibration timeout
    EVENT_CRC_ERROR,             // CRC validation error
    EVENT_AUTO_RETURN_IDLE       // Auto return to IDLE after 2s
} EventType_t;

// Event structure
typedef struct {
    EventType_t type;
    uint8_t detector_id;             // 0, 1, 2 for detector 1-3
    uint8_t data[6];                 // Event data (if any)
} Event_t;

// Event queue
#define EVENT_QUEUE_SIZE 16
typedef struct {
    Event_t events[EVENT_QUEUE_SIZE];
    uint8_t head;
    uint8_t tail;
    uint8_t count;
} EventQueue_t;
```

---

## 9. Main Loop Architecture

### 9.1. Event-Driven Service Architecture

**Architecture Overview:**
- **Method**: Event-driven with service polling
- **Event Queue**: FIFO queue for event buffering
- **FSM Dispatcher**: Processes events from queue
- **Services**: Independent modules that generate events
- **Tick Source**: SysTick timer (1ms) for timing only

**Service List:**

| Service | Function | Description |
|---------|----------|-------------|
| Button Service | button_service_run() | Poll buttons, generate button events |
| UART Service | uart_service_run() | Poll UART RX, generate UART/timeout events |
| LED Service | led_service_run() | Update LED states (called from FSM) |
| PC Comm Service | pc_comm_service_run() | Send results to PC (called from FSM) |

**Main Loop Structure:**

```c
int main(void) {
    // Initialize HAL and peripherals
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_USART1_UART_Init();  // Note: Called once here, but services manage their UARTs
    
    // Initialize event queue
    EventQueue_Init(&g_event_queue);
    
    // Initialize application services
    ButtonService_Init();
    LEDService_Init();
    UARTService_Init();      // This will initialize USART2, USART3, LPUART1
    PCComm_Init();
    DeviceFSM_Init();
    
    // Main loop - Event-driven polling architecture
    while(1) {
        /* Run services - Generate events and push to queue */
        ButtonService_Run(&g_event_queue);
        UARTService_Run(&g_event_queue);
        
        /* Dispatch queued events via device FSM */
        DeviceFSM_Run(&g_event_queue);
    }
}
```

### 9.2. Service Initialization

**Nguyên tắc:** Mỗi service tự quản lý peripheral initialization của mình
- Tránh gọi MX_*_Init() trực tiếp trong main() (trừ GPIO và USART1 được CubeMX tạo)
- Encapsulation: Service biết hardware nào nó cần
- Dễ test: Mock service_init() không cần mock nhiều MX functions

**main.c declares all UART handles as non-static:**
```c
// In main.c - global scope
UART_HandleTypeDef huart1;    // For detector 0
UART_HandleTypeDef huart2;    // For detector 1
UART_HandleTypeDef huart3;    // For detector 2
UART_HandleTypeDef hlpuart1;  // For RS485 PC communication
```

**main.h exports handles and init functions:**
```c
// In main.h
extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart2;
extern UART_HandleTypeDef huart3;
extern UART_HandleTypeDef hlpuart1;

void MX_USART1_UART_Init(void);
void MX_USART2_UART_Init(void);
void MX_USART3_UART_Init(void);
void MX_LPUART1_UART_Init(void);
```

#### ButtonService_Init()
```c
void ButtonService_Init(void) {
    // Initialize GPIO for buttons (PC10, PC11)
    // Note: Assumes MX_GPIO_Init() already called in main()
    
    // Initialize debounce state
    button_state[0].last_state = BUTTON_RELEASED;
    button_state[0].debounce_counter = 0;
    button_state[1].last_state = BUTTON_RELEASED;
    button_state[1].debounce_counter = 0;
}
```

#### LEDService_Init()
```c
void LEDService_Init(void) {
    // Initialize LED service - assumes GPIO already configured by MX_GPIO_Init()
    
    // Initialize LED states to OFF for all 3 detectors
    for (uint8_t i = 0; i < 3; i++) {
        LEDService_SetState(i, LED_OFF);
    }
}
```

#### UARTService_Init()
```c
void UARTService_Init(void) {
    // Initialize all UART peripherals by calling MX init functions
    MX_USART1_UART_Init();   // Detector 0 - 9600 baud
    MX_USART2_UART_Init();   // Detector 1 - 9600 baud
    MX_USART3_UART_Init();   // Detector 2 - 9600 baud
    MX_LPUART1_UART_Init();  // PC communication (RS485) - 115200 baud
    
    // Initialize detector control structures with UART handles from main.c
    detectors[0].huart = &huart1;
    detectors[0].green_led_port = GPIOC;
    detectors[0].green_led_pin = GPIO_PIN_4;
    detectors[0].red_led_port = GPIOC;
    detectors[0].red_led_pin = GPIO_PIN_5;
    detectors[0].state = TABLE_IDLE;
    detectors[0].error_type = ERROR_NONE;
    detectors[0].retry_count = 0;
    detectors[0].rx_index = 0;
    
    detectors[1].huart = &huart2;
    detectors[1].green_led_port = GPIOC;
    detectors[1].green_led_pin = GPIO_PIN_6;
    detectors[1].red_led_port = GPIOC;
    detectors[1].red_led_pin = GPIO_PIN_7;
    detectors[1].state = TABLE_IDLE;
    detectors[1].error_type = ERROR_NONE;
    detectors[1].retry_count = 0;
    detectors[1].rx_index = 0;
    
    detectors[2].huart = &huart3;
    detectors[2].green_led_port = GPIOC;
    detectors[2].green_led_pin = GPIO_PIN_8;
    detectors[2].red_led_port = GPIOC;
    detectors[2].red_led_pin = GPIO_PIN_9;
    detectors[2].state = TABLE_IDLE;
    detectors[2].error_type = ERROR_NONE;
    detectors[2].retry_count = 0;
    detectors[2].rx_index = 0;
}
```

#### PCComm_Init()
```c
void PCComm_Init(void) {
    // Initialize RS485 communication with PC
    // LPUART1 already initialized by UARTService_Init()
    
    // Configure DE pin (PC2) for RS485 direction control
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    __HAL_RCC_GPIOC_CLK_ENABLE();
    
    GPIO_InitStruct.Pin = GPIO_PIN_2;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
    
    // Default to receive mode
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_RESET);
}
```

#### DeviceFSM_Init()
```c
void DeviceFSM_Init(void) {
    // Event queue already initialized in main()
    
    // All detector states already initialized in UARTService_Init()
}
```

### 9.3. Service Functions (Event Generators)

#### ButtonService_Run()
```c
void ButtonService_Run(EventQueue_t *queue) {
    static uint32_t last_scan_tick = 0;
    
    // Debounce interval: 50ms
    if (HAL_GetTick() - last_scan_tick < 50) {
        return;
    }
    last_scan_tick = HAL_GetTick();
    
    // Poll Button 1 (PC10) - Calib External
    GPIO_PinState btn1_state = HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_10);
    if (btn1_state == GPIO_PIN_RESET) {  // Active LOW (pull-up)
        if (button_state[0].last_state == BUTTON_RELEASED) {
            button_state[0].debounce_counter++;
            if (button_state[0].debounce_counter >= DEBOUNCE_THRESHOLD) {
                // Button press confirmed
                Event_t event = {
                    .type = EVENT_BUTTON1_PRESSED,
                    .detector_id = 0xFF  // Will be assigned by app layer
                };
                EventQueue_Push(queue, &event);
                button_state[0].last_state = BUTTON_PRESSED;
                button_state[0].debounce_counter = 0;
            }
        }
    } else {
        button_state[0].last_state = BUTTON_RELEASED;
        button_state[0].debounce_counter = 0;
    }
    
    // Poll Button 2 (PC11) - Calib Internal (same logic)
    // ...
}
```

#### UARTService_Run()
```c
void UARTService_Run(EventQueue_t *queue) {
    // Poll UART for all 3 detectors
    for (uint8_t i = 0; i < 3; i++) {
        DetectorControl_t *det = &detectors[i];
        
        // Check for UART data
        if (__HAL_UART_GET_FLAG(det->huart, UART_FLAG_RXNE)) {
            uint8_t byte;
            if (HAL_UART_Receive(det->huart, &byte, 1, 0) == HAL_OK) {
                
                // ACK received
                if (det->state == TABLE_WAIT_ACK && byte == 0xA0) {
                    Event_t event = {
                        .type = EVENT_UART_ACK_RECEIVED,
                        .detector_id = i
                    };
                    EventQueue_Push(queue, &event);
                }
                // Result data
                else if (det->state == TABLE_CALIBRATING) {
                    det->rx_buffer[det->rx_index++] = byte;
                    if (det->rx_index >= 6) {  // 6 bytes complete
                        Event_t event = {
                            .type = EVENT_UART_DATA_RECEIVED,
                            .detector_id = i
                        };
                        memcpy(event.data, det->rx_buffer, 6);
                        EventQueue_Push(queue, &event);
                        det->rx_index = 0;
                    }
                }
            }
        }
        
        // Check timeouts
        uint32_t elapsed = HAL_GetTick() - det->timeout_start;
        
        if (det->state == TABLE_WAIT_ACK && elapsed >= ACK_TIMEOUT_MS) {
            Event_t event = {
                .type = EVENT_TIMEOUT_ACK,
                .detector_id = i
            };
            EventQueue_Push(queue, &event);
        }
        
        if (det->state == TABLE_CALIBRATING && elapsed >= CALIB_TIMEOUT_MS) {
            Event_t event = {
                .type = EVENT_TIMEOUT_CALIB,
                .detector_id = i
            };
            EventQueue_Push(queue, &event);
        }
    }
}
```

### 9.4. Application Layer

#### app_collect_and_post_events()
```c
void app_collect_and_post_events(void) {
    // This function can be used for additional event filtering,
    // priority handling, or event transformation if needed.
    // For simple cases, services directly push to queue.
    // Currently: No additional processing needed.
}
```

### 9.5. FSM Dispatcher

#### device_fsm_run()
```c
void device_fsm_run(void) {
    Event_t event;
    
    // Process all events in queue
    while (event_queue_pop(&g_event_queue, &event)) {
        DetectorControl_t *det = &g_detectors[event.detector_id];
        
        // Dispatch event based on current state
        switch (det->state) {
            case TABLE_IDLE:
                fsm_idle_handler(det, &event);
                break;
                
            case TABLE_BUSY:
                fsm_busy_handler(det, &event);
                break;
                
            case TABLE_WAIT_ACK:
                fsm_wait_ack_handler(det, &event);
                break;
                
            case TABLE_CALIBRATING:
                fsm_calibrating_handler(det, &event);
                break;
                
            case TABLE_SUCCESS:
            case TABLE_ERROR:
            case TABLE_TIMEOUT:
                fsm_result_handler(det, &event);
                break;
                
            default:
                break;
        }
    }
    
    // Update LED blinking (independent of events)
    LEDService_Run();
}
```

### 9.6. FSM Event Handlers

#### fsm_idle_handler()
```c
void fsm_idle_handler(DetectorControl_t *det, Event_t *event) {
    if (event->type == EVENT_BUTTON1_PRESSED) {
        det->command = CMD_CALIB_EXTERNAL;
        det->state = TABLE_BUSY;
        det->retry_count = 0;
        UARTService_SendCommand(det, det->command);
        det->timeout_start = HAL_GetTick();
        det->state = TABLE_WAIT_ACK;
        LEDService_SetState(det->detector_id, LED_OFF);
    }
    else if (event->type == EVENT_BUTTON2_PRESSED) {
        det->command = CMD_CALIB_INTERNAL;
        det->state = TABLE_BUSY;
        det->retry_count = 0;
        UARTService_SendCommand(det, det->command);
        det->timeout_start = HAL_GetTick();
        det->state = TABLE_WAIT_ACK;
        LEDService_SetState(det->detector_id, LED_OFF);
    }
}
```

#### fsm_wait_ack_handler()
```c
void fsm_wait_ack_handler(DetectorControl_t *det, Event_t *event) {
    if (event->type == EVENT_UART_ACK_RECEIVED) {
        // ACK received, start calibration
        det->state = TABLE_CALIBRATING;
        det->timeout_start = HAL_GetTick();
        det->rx_index = 0;
        LEDService_SetState(det->detector_id, LED_GREEN_BLINK_2HZ);
    }
    else if (event->type == EVENT_TIMEOUT_ACK) {
        // Retry logic
        if (det->retry_count == 0) {
            det->retry_count = 1;
            UARTService_SendCommand(det, det->command);
            det->timeout_start = HAL_GetTick();
        } else {
            // Timeout after retry
            det->state = TABLE_TIMEOUT;
            det->error_type = ERROR_ACK_TIMEOUT;
            det->timeout_start = HAL_GetTick();
            LEDService_SetState(det->detector_id, LED_RED_BLINK_5HZ);
            PCComm_SendError(det->detector_id, 0xFF);
        }
    }
}
```

#### fsm_calibrating_handler()
```c
void fsm_calibrating_handler(DetectorControl_t *det, Event_t *event) {
    if (event->type == EVENT_UART_DATA_RECEIVED) {
        // Validate CRC
        if (UARTService_ValidateData(event->data, 6)) {
            uint8_t result = event->data[1];  // Result byte
            memcpy(det->result_data, event->data, 6);
            
            if (result == 0xAA) {
                det->state = TABLE_SUCCESS;
                LEDService_SetState(det->detector_id, LED_GREEN_ON);
                PCComm_SendResult(det->detector_id, det->result_data);
            } else {
                det->state = TABLE_ERROR;
                det->error_type = ERROR_CALIB_FAIL;
                LEDService_SetState(det->detector_id, LED_RED_BLINK_2HZ);
                PCComm_SendResult(det->detector_id, det->result_data);
            }
            det->timeout_start = HAL_GetTick();  // Start 2s timer
        } else {
            // CRC error
            det->state = TABLE_ERROR;
            det->error_type = ERROR_CRC;
            LEDService_SetState(det->detector_id, LED_RED_BLINK_2HZ);
            PCComm_SendError(det->detector_id, 0xFF);
            det->timeout_start = HAL_GetTick();
        }
    }
    else if (event->type == EVENT_TIMEOUT_CALIB) {
        det->state = TABLE_TIMEOUT;
        det->error_type = ERROR_CALIB_TIMEOUT;
        LEDService_SetState(det->detector_id, LED_RED_BLINK_5HZ);
        PCComm_SendError(det->detector_id, 0xFF);
        det->timeout_start = HAL_GetTick();
    }
}
```

#### fsm_result_handler()
```c
void fsm_result_handler(DetectorControl_t *det, Event_t *event) {
    // Auto return to IDLE after 2 seconds
    if (HAL_GetTick() - det->timeout_start >= RESULT_DISPLAY_MS) {
        det->state = TABLE_IDLE;
        // LED state is preserved (shown in IDLE)
    }
}
```

### 9.7. Event Queue Operations

#### EventQueue_Init()
```c
void EventQueue_Init(EventQueue_t *queue) {
    queue->head = 0;
    queue->tail = 0;
    queue->count = 0;
}
```

#### EventQueue_Push()
```c
bool EventQueue_Push(EventQueue_t *queue, Event_t *event) {
    if (queue->count >= EVENT_QUEUE_SIZE) {
        return false;  // Queue full
    }
    
    queue->events[queue->tail] = *event;
    queue->tail = (queue->tail + 1) % EVENT_QUEUE_SIZE;
    queue->count++;
    return true;
}
```

#### EventQueue_Pop()
```c
bool EventQueue_Pop(EventQueue_t *queue, Event_t *event) {
    if (queue->count == 0) {
        return false;  // Queue empty
    }
    
    *event = queue->events[queue->head];
    queue->head = (queue->head + 1) % EVENT_QUEUE_SIZE;
    queue->count--;
    return true;
}
```

---

## 10. Implementation Notes

### 10.0. Code Structure

**Service Files (Event-Driven Modular Design):**
```
Core/Inc/
├── event_queue.h          // Event queue implementation
├── device_fsm.h           // FSM dispatcher and event handlers
├── app_events.h           // Event types and structures
├── button_service.h       // Button polling, generate button events
├── uart_service.h         // UART polling, generate UART/timeout events
├── led_service.h          // LED control (called from FSM)
├── pc_comm_service.h      // PC communication (called from FSM)
└── eeprom_service.h       // I2C EEPROM storage (optional)

Core/Src/
├── event_queue.c          // FIFO queue operations
├── device_fsm.c           // FSM state handlers
├── button_service.c       // Button service implementation
├── uart_service.c         // UART service implementation
├── led_service.c          // LED service implementation
├── pc_comm_service.c      // PC communication implementation
├── eeprom_service.c       // EEPROM service implementation
├── main.c                 // Main loop: service run + FSM dispatch
├── stm32l4xx_it.c         // Only SysTick interrupt handler
└── stm32l4xx_hal_msp.c    // MSP init for peripherals (no NVIC)
```

**Main Loop Structure (Event-Driven):**
```c
int main(void) {
  // System initialization
  HAL_Init();
  SystemClock_Config();
  
  // Application services initialization
  // Each service handles its own peripheral initialization
  button_service_init();     // GPIO for buttons
  led_service_init();        // GPIO for LEDs
  uart_service_init();       // USART1/2/3, LPUART1
  device_fsm_init();         // FSM + Event queue
  
  // Main loop - event-driven
  while(1) {
    /* Run services - Generate events */
    button_service_run();
    uart_service_run();
    
    /* Collect all events from services and post to device FSM queue */
    app_collect_and_post_events();
    
    /* Dispatch queued events via device FSM */
    device_fsm_run();
  }
}
```

## 10. Implementation Details

### 10.1. UART Configuration

**Mode:**
- RX: Polling mode (HAL_UART_Receive with timeout=0 for non-blocking)
- TX: Polling mode (HAL_UART_Transmit with timeout)
- Buffer size: 16 bytes per detector (circular buffer for RX data)
- Polling frequency: 5ms (Task_UARTRxPoll)

**MSP Initialization (HAL_UART_MspInit):**
- Enable peripheral clock (USART1/2/3, LPUART1)
- Enable GPIO clocks (GPIOA/B/C)
- Configure GPIO pins as Alternate Function
- Set appropriate alternate function (AF7 for USART, AF8 for LPUART)
- **No NVIC interrupt configuration** (polling mode only)
- For LPUART1: Configure PC2 as output for RS485 DE control

**MSP De-initialization (HAL_UART_MspDeInit):**
- Disable peripheral clock
- De-initialize GPIO pins
- Called when UART_Disable() is executed in IDLE state

**Initialization Order:**
1. MX_GPIO_Init() - Initialize GPIO clocks and button pins
2. MX_USARTx_UART_Init() - Initialize UARTs (calls MSP init)
3. Detector_Init() - Initialize detectors, disable UARTs for power saving

### 10.2. GPIO Configuration

**LEDs:** Output, Push-Pull, No Pull, Low Speed
- Detector 1: PC4 (GLED_1), PC5 (RLED_1)
- Detector 2: PC6 (GLED_2), PC7 (RLED_2)
- Detector 3: PC8 (GLED_3), PC9 (RLED_3)

**Buttons:** Input, Pull-Up, Polled (no external interrupt)
- Button 1: PC10 → Polled by Task_ButtonScan() every 10ms
- Button 2: PC11 → Polled by Task_ButtonScan() every 10ms
- Debounce: Software debouncing with 50ms threshold

**UART Pins:** Configured by HAL_UART_MspInit
- USART1: PA9 (TX), PA10 (RX) - AF7
- USART2: PA2 (TX), PA3 (RX) - AF7
- USART3: PB10 (TX), PB11 (RX) - AF7
- LPUART1: PC1 (TX), PC0 (RX), PC2 (DE) - AF8

**I2C Pins:** Configured by HAL_I2C_MspInit
- I2C1: PB6 (SCL), PB7 (SDA) - AF4

**Other Pins:**
- RS485_DE: PC2 - Output, Push-Pull (RS485 Driver Enable)
- MCU_RST: PB2 - Input (Reset)
- BOOT0: R22-47k to GND (Boot mode selection)

### 10.3. RS485 Communication Control

**DE (Driver Enable) Pin Control:**
- Pin: PC2 (RS485_DE - 485_DE)
- Function: Controls RS485 transceiver direction
  - HIGH: Transmit mode (driver enabled)
  - LOW: Receive mode (receiver enabled)

**Timing Requirements:**
```c
// Before transmitting
HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_SET);  // Enable TX
HAL_Delay_us(10);  // Wait for transceiver to switch

// Transmit data
HAL_UART_Transmit(&hlpuart1, data, length, timeout);

// After transmitting
HAL_Delay_us(10);  // Wait for last byte to complete
HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_RESET);  // Enable RX
```

**RS485 Protocol Notes:**
- Half-duplex communication
- Master-slave topology (Board is master)
- Auto-direction control via DE pin
- Bus idle state: DE = LOW (receive mode)

### 10.4. Timer Configuration - SysTick Management

#### 10.4.1. SysTick Configuration
- **Frequency**: 1ms (1kHz) - default HAL configuration
- **Function**: `HAL_GetTick()` returns millisecond counter
- **Usage**: All timing operations use SysTick

#### 10.4.2. Timeout Implementation
```c
// Start timeout
uint32_t timeout_tick = HAL_GetTick();

// Check timeout (example: 2000ms)
if (HAL_GetTick() - timeout_tick >= 2000) {
    // Timeout occurred
}
```

#### 10.4.3. Timeout Tracking Variables
```c
typedef struct {
    uint32_t ack_timeout_start;      // Start time for ACK timeout (2s)
    uint32_t calib_timeout_start;    // Start time for Calibration timeout (20s)
    uint32_t led_blink_tick;         // Last LED toggle time
} TimingControl_t;
```

#### 10.4.4. LED Blink Timing
- **2Hz Blink**: Toggle every 250ms (500ms period)
- **5Hz Blink**: Toggle every 100ms (200ms period)

```c
// LED blink implementation
void Update_LED_Blink(DetectorControl_t *det) {
    uint32_t current_tick = HAL_GetTick();
    uint32_t blink_interval;
    
    if (det->led_state == LED_GREEN_BLINK_2HZ || 
        det->led_state == LED_RED_BLINK_2HZ) {
        blink_interval = 250;  // 2Hz = 250ms toggle
    } else if (det->led_state == LED_RED_BLINK_5HZ) {
        blink_interval = 100;  // 5Hz = 100ms toggle
    } else {
        return;  // No blink needed
    }
    
    if (current_tick - det->timing.led_blink_tick >= blink_interval) {
        HAL_GPIO_TogglePin(det->led_port, det->led_pin);
        det->timing.led_blink_tick = current_tick;
    }
}
```

#### 10.4.5. Timeout Constants (Debug Friendly)
```c
#define ACK_TIMEOUT_MS          3000   // 3 seconds (giảm từ 5s)
#define CALIB_TIMEOUT_MS        20000  // 20 seconds
#define RESULT_DISPLAY_MS       2000   // 2 seconds (hiển thị result)
#define LED_BLINK_2HZ_MS        250    // Toggle every 250ms (2Hz)
#define LED_BLINK_5HZ_MS        100    // Toggle every 100ms (5Hz - TIMEOUT)
```

#### 10.4.6. Timing Considerations
- **Overflow handling**: `HAL_GetTick()` overflows after ~49.7 days
  - Use subtraction method: `(current - start)` handles overflow correctly
  - Example: If start=0xFFFFFFF0, current=0x00000010, then (0x10 - 0xFFF0) = 0x20 = 32ms ✓
- **Interrupt priority**: Only SysTick interrupt enabled (highest priority)
- **Jitter**: ±1ms acceptable for timeout checking (5s ACK timeout and 20s calibration timeout)
- **Task jitter**: Task execution may vary by ±1-2ms depending on previous task duration

#### 10.4.7. Task Scheduler Implementation

```c
void TaskScheduler_Init(void) {
    for (uint8_t i = 0; i < TASK_MAX; i++) {
        scheduler.tasks[i].func = NULL;
        scheduler.tasks[i].period_ms = 0;
        scheduler.tasks[i].last_run_tick = 0;
        scheduler.tasks[i].enabled = 0;
    }
    scheduler.num_tasks = 0;
}

void TaskScheduler_RegisterTask(TaskID_t id, TaskFunc_t func, uint32_t period_ms) {
    if (id < TASK_MAX) {
        scheduler.tasks[id].func = func;
        scheduler.tasks[id].period_ms = period_ms;
        scheduler.tasks[id].last_run_tick = HAL_GetTick();
        scheduler.tasks[id].enabled = 1;
        scheduler.num_tasks++;
    }
}

void TaskScheduler_Run(void) {
    uint32_t current_tick = HAL_GetTick();
    
    for (uint8_t i = 0; i < TASK_MAX; i++) {
        if (scheduler.tasks[i].enabled && scheduler.tasks[i].func != NULL) {
            // Check if task period has elapsed
            if ((current_tick - scheduler.tasks[i].last_run_tick) >= scheduler.tasks[i].period_ms) {
                scheduler.tasks[i].func();  // Execute task
                scheduler.tasks[i].last_run_tick = current_tick;  // Update last run time
            }
        }
    }
}
```

**Task Execution Order:**
1. Tasks are checked in order (TASK_BUTTON_SCAN → TASK_PC_COMM)
2. Only tasks whose period has elapsed are executed
3. Tasks execute sequentially (not preemptive)
4. Total execution time per loop should be < 50ms (longest task period)

### 10.5. Power Management
- UART disable khi không sử dụng (TABLE_IDLE)
- GPIO LOW để tiết kiệm năng lượng
- EN_VCC pin (PB15) control external power
- Low-power mode support with LPUART1

### 10.6. EEPROM Storage (I2C1)

**Configuration:**
- Interface: I2C1 (PB6-SCL, PB7-SDA)
- Speed: 100kHz (Standard mode)
- Address: 0x50 (7-bit, depends on EEPROM chip)
- Pull-up resistors: External on SCL/SDA lines

**Usage:**
- Store calibration results
- Save system configuration
- Log calibration history
- Non-volatile parameter storage

**Functions:**
```c
HAL_StatusTypeDef EEPROM_Write(uint16_t addr, uint8_t *data, uint16_t len);
HAL_StatusTypeDef EEPROM_Read(uint16_t addr, uint8_t *data, uint16_t len);
```

---

## 11. Testing & Validation

### 11.1. Unit Tests
- Test từng state transition
- Test timeout mechanism
- Test CRC validation
- Test UART communication

### 11.2. Integration Tests
- Test toàn bộ flow: Button → Command → ACK → Calibration → Result
- Test error cases: timeout, CRC error, fail response
- Test LED indicators
- Test PC communication

### 11.3. System Tests
- Test với 3 detectors đồng thời
- Test stability (long run test)
- Test power consumption

---

## 12. Coding Standards & Templates

### 12.1. File Header Template

Tất cả source files (.c) và header files (.h) phải tuân theo template chuẩn.

#### Header File Template (template_h.h)

```c
/**
*   @file    module_name.h
*   @version 1.0.0
*   @brief   Brief file description (one line).
*   @details Detailed file description (can be multiple lines).
*/

#ifndef MODULE_NAME_H
#define MODULE_NAME_H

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
#define MODULE_NAME_SW_MAJOR_VERSION             1
#define MODULE_NAME_SW_MINOR_VERSION             0
#define MODULE_NAME_SW_PATCH_VERSION             0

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

#ifdef __cplusplus
}
#endif

#endif /* MODULE_NAME_H */
```

#### Source File Template (template_c.c)

```c
/**
*   @file    module_name.c
*   @version 1.0.0
*   @brief   Brief file description (one line).
*   @details Detailed file description (can be multiple lines).
*/

#ifdef __cplusplus
extern "C"{
#endif

/*==================================================================================================
*                                      INCLUDE FILES
==================================================================================================*/
#include "module_name.h"

/*==================================================================================================
*                              SOURCE FILE VERSION INFORMATION
==================================================================================================*/
#define MODULE_NAME_SW_MAJOR_VERSION_C               1
#define MODULE_NAME_SW_MINOR_VERSION_C               0
#define MODULE_NAME_SW_PATCH_VERSION_C               0

/*==================================================================================================
*                                     FILE VERSION CHECKS
==================================================================================================*/
/* Check if current file and header file are of the same Software version */
#if ((MODULE_NAME_SW_MAJOR_VERSION_C != MODULE_NAME_SW_MAJOR_VERSION) || \
     (MODULE_NAME_SW_MINOR_VERSION_C != MODULE_NAME_SW_MINOR_VERSION) || \
     (MODULE_NAME_SW_PATCH_VERSION_C != MODULE_NAME_SW_PATCH_VERSION))
    #error "Software Version Numbers of module_name.c and module_name.h are different"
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

/*==================================================================================================
*                                       LOCAL FUNCTIONS
==================================================================================================*/

/*==================================================================================================
*                                       GLOBAL FUNCTIONS
==================================================================================================*/

#ifdef __cplusplus
}
#endif
```

### 12.2. Function Documentation Template

```c
/**
* @brief          Brief function description (one line).
* @details        Detailed description of what the function does,
*                 can span multiple lines.
*
* @param[in]      param1      Description of input parameter.
* @param[out]     result_ptr  Description of output parameter.
* @param[in,out]  buffer      Description of input/output parameter.
*
* @return         Description of return value
* @retval HAL_OK       Operation successful
* @retval HAL_ERROR    Operation failed
* @retval HAL_TIMEOUT  Operation timed out
*
* @pre            Function preconditions (e.g., must call Init() first).
* @post           Function postconditions (e.g., state changed to IDLE).
*
* @note           Additional notes or warnings.
* @warning        Important warnings about function usage.
*/
HAL_StatusTypeDef FunctionName(uint8_t param1, uint8_t *result_ptr, uint8_t *buffer)
{
    // Function implementation
}
```

### 12.3. Naming Conventions

#### File Names
- **Module files**: `module_name.c`, `module_name.h` (lowercase with underscore)
- **Service files**: `service_name_service.c`, `service_name_service.h`
- **Example**: `button_module.c`, `button_module.h`, `detector_service.c`

#### Variable Names
```c
// Local variables: lowercase with underscore
uint8_t local_variable;
uint32_t timeout_counter;

// Global variables: prefix with module name
uint8_t ButtonModule_State;
uint32_t DetectorService_Timeout;

// Constants: uppercase with underscore
#define MAX_BUFFER_SIZE     256
#define TIMEOUT_MS          2000
```

#### Function Names
```c
// Module layer: ModuleName_FunctionName
void ButtonModule_Init(void);
HAL_StatusTypeDef UARTModule_Transmit(uint8_t *data, uint16_t len);

// Service layer: ServiceName_FunctionName
void ButtonService_ProcessEvents(void);
uint8_t DetectorService_GetState(DetectorControl_t *det);

// Application layer: App_FunctionName
void App_Init(void);
void App_Run(void);

// Static functions: lowercase with underscore
static void process_button_event(void);
static uint8_t validate_crc(uint8_t *data, uint16_t len);
```

#### Type Names
```c
// Enums: UPPERCASE_T
typedef enum {
    STATE_IDLE,
    STATE_RUNNING,
    STATE_ERROR
} STATE_T;

// Structs: PascalCase_t or UPPERCASE_T
typedef struct {
    uint8_t state;
    uint32_t timeout;
} DetectorControl_t;

// Or
typedef struct {
    uint8_t state;
    uint32_t timeout;
} DETECTOR_CONTROL_T;
```

### 12.4. Code Style Guidelines

#### Indentation & Spacing
```c
// Use 4 spaces for indentation (no tabs)
void FunctionName(void)
{
    if (condition) {
        // Code block
        statement1;
        statement2;
    } else {
        // Code block
        statement3;
    }
}

// Spaces around operators
result = (value1 + value2) * factor;

// No space before semicolon
statement;

// Space after comma
FunctionCall(param1, param2, param3);
```

#### Braces
```c
// Braces on new line for functions
void FunctionName(void)
{
    // Function body
}

// Same line for control structures (optional, be consistent)
if (condition) {
    // Code
} else {
    // Code
}

// Always use braces, even for single statements
if (error) {
    return HAL_ERROR;
}
```

#### Comments
```c
// Single line comment for brief explanations

/*
 * Multi-line comment for detailed explanations
 * that span multiple lines
 */

/**
 * Doxygen-style comment for documentation
 * @brief Brief description
 * @details Detailed description
 */
```

### 12.5. Module Structure Example

#### button_module.h
```c
/**
*   @file    button_module.h
*   @version 1.0.0
*   @brief   Button hardware abstraction module.
*   @details Provides low-level button GPIO operations and interrupt configuration.
*/

#ifndef BUTTON_MODULE_H
#define BUTTON_MODULE_H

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
#define BUTTON_MODULE_SW_MAJOR_VERSION             1
#define BUTTON_MODULE_SW_MINOR_VERSION             0
#define BUTTON_MODULE_SW_PATCH_VERSION             0

/*==================================================================================================
*                                          CONSTANTS
==================================================================================================*/
#define BUTTON_DEBOUNCE_MS      50u    /**< @brief Debounce delay in milliseconds */

/*==================================================================================================
*                                      DEFINES AND MACROS
==================================================================================================*/
#define BUTTON_PRESSED          GPIO_PIN_RESET
#define BUTTON_RELEASED         GPIO_PIN_SET

/*==================================================================================================
*                                             ENUMS
==================================================================================================*/
/**
* @brief   Button state enumeration.
* @details Represents the current state of a button.
*/
typedef enum {
    BUTTON_STATE_RELEASED = 0,    /**< @brief Button is released */
    BUTTON_STATE_PRESSED  = 1,    /**< @brief Button is pressed */
    BUTTON_STATE_DEBOUNCE = 2     /**< @brief Button is in debounce period */
} ButtonState_t;

/*==================================================================================================
*                                STRUCTURES AND OTHER TYPEDEFS
==================================================================================================*/
/**
* @brief   Button configuration structure.
* @details Contains GPIO port, pin, and state information for a button.
*/
typedef struct {
    GPIO_TypeDef  *port;          /**< @brief GPIO port (e.g., GPIOC) */
    uint16_t       pin;           /**< @brief GPIO pin (e.g., GPIO_PIN_10) */
    ButtonState_t  state;         /**< @brief Current button state */
    uint32_t       last_tick;     /**< @brief Last debounce timestamp */
} ButtonConfig_t;

/*==================================================================================================
*                                GLOBAL VARIABLE DECLARATIONS
==================================================================================================*/

/*==================================================================================================
*                                    FUNCTION PROTOTYPES
==================================================================================================*/

/**
* @brief          Initialize a button GPIO pin.
* @details        Configures the specified GPIO pin as input with pull-up resistor.
*
* @param[in,out]  button  Pointer to button configuration structure.
*
* @return         None
*
* @pre            HAL_Init() must be called first.
* @post           Button GPIO is configured and ready to use.
*/
void ButtonModule_Init(ButtonConfig_t *button);

/**
* @brief          Read button state with debouncing.
* @details        Reads the GPIO pin state and applies software debouncing.
*
* @param[in,out]  button  Pointer to button configuration structure.
*
* @return         Current button state after debouncing.
* @retval BUTTON_STATE_PRESSED    Button is pressed
* @retval BUTTON_STATE_RELEASED   Button is released
* @retval BUTTON_STATE_DEBOUNCE   Button is in debounce period
*/
ButtonState_t ButtonModule_Read(ButtonConfig_t *button);

/**
* @brief          Enable external interrupt for button.
* @details        Configures NVIC and enables EXTI interrupt for the button pin.
*
* @param[in]      pin       GPIO pin number (e.g., GPIO_PIN_10).
* @param[in]      priority  Interrupt priority (0-15, lower is higher priority).
*
* @return         None
*
* @pre            ButtonModule_Init() must be called first.
*/
void ButtonModule_EnableInterrupt(uint16_t pin, uint32_t priority);

#ifdef __cplusplus
}
#endif

#endif /* BUTTON_MODULE_H */
```

### 12.6. Error Handling Patterns

```c
// Check return values
HAL_StatusTypeDef status;

status = HAL_UART_Transmit(&huart1, data, len, timeout);
if (status != HAL_OK) {
    // Handle error
    return HAL_ERROR;
}

// Use assertions for critical checks (debug only)
assert(ptr != NULL);
assert(len > 0 && len <= MAX_BUFFER_SIZE);

// Validate parameters at function entry
if (buffer == NULL || len == 0) {
    return HAL_ERROR;
}

// Use goto for cleanup on error (acceptable pattern)
result = AllocateResource();
if (result == NULL) {
    goto cleanup_and_exit;
}

// ... do work ...

cleanup_and_exit:
    FreeResource(result);
    return status;
```

### 12.7. Best Practices

1. **Keep functions short**: Max 50-100 lines per function
2. **Single responsibility**: Each function does one thing well
3. **Const correctness**: Use `const` for read-only parameters
4. **Magic numbers**: Define as named constants
5. **Global variables**: Minimize usage, document clearly
6. **Header guards**: Always use include guards (#ifndef/#define/#endif)
7. **Version tracking**: Update version numbers when modifying files
8. **Documentation**: Document all public APIs with Doxygen comments
9. **Error handling**: Always check return values of HAL functions
10. **Testing**: Write unit tests for all service layer functions

---

## 13. Revision History

| Version | Date | Author | Description |
|---------|------|--------|-------------|
| 1.0 | 2026-01-21 | System Design | Initial system design document |
| 1.1 | 2026-01-21 | Implementation | Updated with actual implementation details |
|     |            |                | - Button 2 changed from PC14 to PD7 |
|     |            |                | - Added MSP init implementation details |
|     |            |                | - Added code structure and service files |
|     |            |                | - Updated interrupt handlers (EXTI9_5 for PD7) |
| 2.0 | 2026-01-23 | Hardware Update | Migration to STM32L431RCTX |
|     |            |                | - MCU changed from STM32H743ZI2 to STM32L431RCTX |
|     |            |                | - Updated all pin assignments per new schematic |
|     |            |                | - Changed PC communication to RS485 (USART2) |
|     |            |                | - Added LPUART1 for Detector 2 |
|     |            |                | - Added I2C1 EEPROM interface |
|     |            |                | - Updated from 2 buttons to 4 buttons (SW1-SW4) |
| 2.1 | 2026-01-23 | Implementation | Completed code implementation |
|     |            |                | - Created all service modules (button, LED, UART, FSM, PC comm) |
|     |            |                | - Implemented event-driven architecture with FIFO queue |
|     |            |                | - Updated main.c with event-driven polling loop |
|     |            |                | - UART handles declared in main.c (non-static) |
|     |            |                | - Exported UART handles and init functions in main.h |
|     |            |                | - Button debounce changed to 50ms |
|     |            |                | - Services call MX_*_Init() functions for UART initialization |
|     |            |                | - Simplified main loop: ButtonService_Run + UARTService_Run + DeviceFSM_Run |
|     |            |                | - All function names updated to PascalCase (ButtonService_Init, etc.) |

---

## 14. Implementation Files Summary

### Core Application Files

| File | Purpose | Key Functions |
|------|---------|---------------|
| `app_events.h` | Event type definitions | Event types and Event_t structure |
| `event_queue.h/c` | FIFO event queue | EventQueue_Init, Push, Pop |
| `button_service.h/c` | Button polling and debouncing | ButtonService_Init, ButtonService_Run |
| `led_service.h/c` | LED control with blink patterns | LEDService_Init, SetState, Run |
| `uart_service.h/c` | UART communication and timeouts | UARTService_Init, Run, SendCommand, ValidateData |
| `device_fsm.h/c` | FSM dispatcher and state handlers | DeviceFSM_Init, Run, fsm_*_handler functions |
| `pc_comm_service.h/c` | RS485 PC communication | PCComm_Init, SendResult, SendError |
| `main.c` | Main loop and HAL initialization | main(), MX_*_Init() functions |
| `main.h` | Global exports and declarations | UART handle externs, init function prototypes |

### Key Implementation Details

**UART Configuration in main.c:**
```c
// Global UART handles (non-static for external access)
UART_HandleTypeDef huart1;    // Detector 0 - USART1 - 9600 baud
UART_HandleTypeDef huart2;    // Detector 1 - USART2 - 9600 baud  
UART_HandleTypeDef huart3;    // Detector 2 - USART3 - 9600 baud
UART_HandleTypeDef hlpuart1;  // PC RS485 - LPUART1 - 115200 baud

// Init functions (non-static for service access)
void MX_USART1_UART_Init(void);
void MX_USART2_UART_Init(void);
void MX_USART3_UART_Init(void);
void MX_LPUART1_UART_Init(void);
```

**Event Queue:**
- Size: 16 events
- FIFO circular buffer with overflow protection
- Thread-safe for single-threaded polling (no interrupts)

**Button Debouncing:**
- Poll interval: 50ms
- Active LOW with internal pull-up
- Generates EVENT_BUTTON1_PRESSED and EVENT_BUTTON2_PRESSED

**LED Timing:**
- 2Hz blink: 250ms toggle (500ms period) - Calibrating/Error
- 5Hz blink: 100ms toggle (200ms period) - Timeout

**CRC Validation:**
- Algorithm: CRC16-CCITT
- Polynomial: 0x1021
- Initial value: 0xFFFF
- Applied to 6-byte detector response packets

**RS485 Control:**
- DE pin: PC2
- TX mode: DE HIGH with 10μs settling time
- RX mode: DE LOW (default)
- Auto-direction control before/after transmission
|     |            |                | - Updated LED assignments (8 LEDs total) |
|     |            |                | - Added EN_VCC power control pin |
| 2.1 | 2026-01-23 | Documentation  | Added Coding Standards & Templates section |
|     |            |                | - Added file header templates (.c and .h) |
|     |            |                | - Added function documentation template |
|     |            |                | - Added naming conventions |
|     |            |                | - Added code style guidelines |
|     |            |                | - Added module structure example |
|     |            |                | - Added error handling patterns |
|     |            |                | - Added best practices |
| 2.2 | 2026-01-23 | Architecture   | Changed to polling-based architecture |
|     |            |                | - Removed interrupt-based UART RX (changed to polling) |
|     |            |                | - Removed button interrupts (changed to polling) |
|     |            |                | - Added Task Scheduler using SysTick |
|     |            |                | - Added task management structure |
|     |            |                | - Updated main loop to task-based architecture |
|     |            |                | - Defined 5 main tasks with periods |
|     |            |                | - Updated UART/GPIO configuration for polling |
|     |            |                | - Only SysTick interrupt remains active |

---

## 14. References

- STM32L431xx Reference Manual (RM0394)
- STM32L4 HAL Driver Documentation
- Detector Communication Protocol Specification
- RS485 Communication Protocol
- Project Requirements Document (attachments)
- Schematic: STM32L431RCTX Calibration Board
