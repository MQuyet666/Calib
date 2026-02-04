# System Design - Event-Driven Multi-Detector Calibration

## 1. Kiến trúc tổng quan

```
┌─────────────────────────────────────────────────────────────┐
│                    INTERRUPT LAYER                           │
├─────────┬──────────┬──────────┬──────────┬──────────────────┤
│ GPIO    │ USART1   │ USART2   │ USART3   │ TIM (1ms tick)   │
│ (Button)│ (Det 0)  │ (Det 1)  │ (Det 2)  │ (Timeout)        │
└────┬────┴─────┬────┴─────┬────┴─────┬────┴──────┬───────────┘
     │          │          │          │           │
     └──────────┴──────────┴──────────┴───────────┘
                         ▼
              ┌──────────────────────┐
              │    EVENT QUEUE       │
              │   (FIFO ring buffer) │
              └──────────┬───────────┘
                         ▼
              ┌──────────────────────┐
              │   MAIN LOOP          │
              │ - Dequeue event      │
              │ - Dispatch to FSM    │
              └──────────┬───────────┘
                         ▼
        ┌────────────────┼────────────────┐
        │                │                │
        ▼                ▼                ▼
   ┌─────────┐     ┌─────────┐     ┌─────────┐
   │ FSM [0] │     │ FSM [1] │     │ FSM [2] │
   │  IDLE   │     │  IDLE   │     │  IDLE   │
   └─────────┘     └─────────┘     └─────────┘
```

---

## 2. Event Queue (thread-safe FIFO)

### 2.1 Cấu trúc event
```c
typedef enum {
    EVENT_BUTTON1_PRESSED,      // Button external calib
    EVENT_BUTTON2_PRESSED,      // Button internal calib
    EVENT_UART_RX,              // UART nhận data
    EVENT_TIMEOUT_ACK,          // Timeout chờ ACK
    EVENT_TIMEOUT_CALIB,        // Timeout chờ result
} EventType;

typedef struct {
    EventType type;
    uint8_t detector_id;        // 0..2 (hoặc 0xFF = broadcast)
    uint8_t data[12];           // Buffer UART (ACK hoặc result frame)
    uint16_t data_len;
} Event;
```

### 2.2 Queue operations
- **Enqueue (từ ISR)**: `event_queue_push()` - atomic, không block
- **Dequeue (từ main loop)**: `event_queue_pop()` - FIFO
- Kích thước: 16 events (đủ cho burst case)

---

## 3. Interrupt Sources → Event Generation

### 3.1 GPIO EXTI (Button)
```
PC10/PC11 rising edge (active-low → release) 
    ↓
EXTI10_15_IRQHandler()
    ↓
debounce (50ms)
    ↓
Push EVENT_BUTTON1_PRESSED hoặc EVENT_BUTTON2_PRESSED
detector_id = 0xFF (broadcast)
```

### 3.2 USART RX (Detector response)
```
USART1/2/3 RXNE interrupt
    ↓
USARTx_IRQHandler()
    ↓
Đọc byte → Lưu vào rx_buffer[detector_id]
    ↓
Nếu nhận đủ 1 byte (ACK) hoặc 12 bytes (result):
    Push EVENT_UART_RX với detector_id = 0/1/2
```

**Note:** Mỗi UART có buffer riêng, không xung đột.

### 3.3 Timer (1ms tick)
```
TIM6 (hoặc SysTick)
    ↓
Mỗi 1ms: detector[i].timeout_counter++
    ↓
Nếu timeout_counter >= ACK_TIMEOUT_MS (2000):
    Push EVENT_TIMEOUT_ACK (detector_id = i)
Nếu timeout_counter >= CALIB_TIMEOUT_MS (20000):
    Push EVENT_TIMEOUT_CALIB (detector_id = i)
```

---

## 4. FSM per Detector (State Machine)

### 4.1 Struct detector
```c
typedef struct {
    uint8_t state;              // IDLE, WAIT_ACK, CALIBRATING
    uint8_t cmd_type;           // 0x01 (external) hoặc 0x02 (internal)
    uint8_t retry_count;        // Số lần retry (max 1 lần)
    uint32_t timeout_counter;   // Đếm ms (reset khi chuyển state)
    uint8_t rx_buffer[12];      // Buffer nhận data từ UART
    uint16_t rx_index;          // Vị trí hiện tại trong buffer
} Detector;

Detector detectors[3];
```

### 4.2 State transition (xử lý trong main loop)
```
┌──────────────┐
│     IDLE     │◄──────────────────────────┐
└──────┬───────┘                           │
       │ EVENT_BUTTON1/2 (broadcast)       │
       │ → Gửi CMD qua UART                │
       │ → LED OFF                         │
       ▼                                   │
┌──────────────┐                           │
│  WAIT_ACK    │                           │
│ timeout=2s   │                           │
└──┬───────┬───┘                           │
   │       │                               │
   │       └─ EVENT_TIMEOUT_ACK            │
   │          retry=0: resend CMD          │
   │          retry=1: LED red blink 5Hz ──┤
   │                                       │
   └─ EVENT_UART_RX (ACK = 0xA0)          │
      → LED green blink 2Hz                │
      ▼                                    │
┌──────────────┐                           │
│ CALIBRATING  │                           │
│ timeout=20s  │                           │
└──┬───────┬───┘                           │
   │       │                               │
   │       └─ EVENT_TIMEOUT_CALIB          │
   │          → LED red blink 5Hz ─────────┤
   │                                       │
   └─ EVENT_UART_RX (12 bytes)            │
      Check CRC:                           │
      - OK & result=1: LED green ON ───────┤
      - OK & result=0: LED red ON ─────────┤
      - CRC fail: LED red ON ──────────────┘
```

---

## 5. Main Loop (Event Processing)

```c
int main(void) {
    HAL_Init();
    SystemClock_Config();
    
    // Init peripherals
    GPIO_Init();     // Button + LED
    UART_Init();     // USART1/2/3 + LPUART1
    Timer_Init();    // TIM6 1ms tick
    EventQueue_Init();
    FSM_Init();      // detectors[] = IDLE
    
    while (1) {
        Event event;
        
        if (event_queue_pop(&event)) {
            // Dispatch event tới FSM
            if (event.detector_id == 0xFF) {
                // Broadcast: gửi tới tất cả detector IDLE
                for (int i = 0; i < 3; i++) {
                    if (detectors[i].state == STATE_IDLE) {
                        fsm_handle_event(&detectors[i], i, &event);
                    }
                }
            } else {
                // Event riêng cho 1 detector
                fsm_handle_event(&detectors[event.detector_id], 
                                 event.detector_id, &event);
            }
        }
        
        // Update LED (blink theo state)
        led_update();
    }
}
```

---

## 6. Xử lý song song (Parallel Processing)

### 6.1 Độc lập hoàn toàn
- **Mỗi detector có FSM riêng**: `detectors[0]`, `detectors[1]`, `detectors[2]`
- **Event có `detector_id`**: UART/timeout event chỉ ảnh hưởng 1 detector
- **LED riêng**: Mỗi detector 2 LED (green + red)

### 6.2 Ví dụ timeline
```
t=0s:    Button1 pressed → Broadcast CMD 0x01 tới cả 3
         Det[0]=WAIT_ACK, Det[1]=WAIT_ACK, Det[2]=WAIT_ACK

t=0.5s:  Det[0] nhận ACK → Det[0]=CALIBRATING (green blink)
         Det[1], Det[2] vẫn WAIT_ACK

t=1s:    Det[1] nhận ACK → Det[1]=CALIBRATING (green blink)
         Det[2] vẫn WAIT_ACK

t=2s:    Det[2] timeout → Retry gửi CMD

t=4s:    Det[2] timeout lần 2 → IDLE (red blink 5Hz)

t=10s:   Det[0] nhận result SUCCESS → IDLE (green ON)

t=15s:   Det[1] nhận result FAIL → IDLE (red ON)
```

---

## 7. Critical Section Protection

### 7.1 Event Queue
```c
void event_queue_push(Event* event) {
    __disable_irq();  // Protect write_index
    queue[write_index++] = *event;
    write_index %= QUEUE_SIZE;
    __enable_irq();
}
```

### 7.2 UART RX Buffer
- Mỗi detector có `rx_buffer` riêng → không cần lock
- ISR chỉ ghi vào buffer, main loop chỉ đọc (single producer/consumer)

### 7.3 Timeout Counter
- ISR (timer) chỉ tăng counter
- Main loop reset counter khi chuyển state
- Không cần atomic (uint32_t read/write là atomic trên Cortex-M4)

---

## 8. Tóm tắt ưu điểm thiết kế

1. **Event-driven**: Không poll, tiết kiệm CPU
2. **Interrupt-based**: Response time < 1ms
3. **Parallel FSM**: 3 detector hoạt động độc lập, không block lẫn nhau
4. **Scalable**: Dễ thêm detector thứ 4, 5...
5. **Debuggable**: LED hiển thị trực quan trạng thái mỗi detector
6. **Thread-safe**: Event queue có protection, UART buffer không conflict
