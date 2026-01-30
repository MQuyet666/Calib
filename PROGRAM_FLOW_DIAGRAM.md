# PROGRAM FLOW DIAGRAMS - CALIBRATION BOARD V2

> Visualized using Mermaid diagrams for better understanding

## 📐 1. KIẾN TRÚC TỔNG QUAN

```mermaid
graph TB
    subgraph Hardware["🔧 HARDWARE"]
        BTN1[Button 1<br/>PC10]
        BTN2[Button 2<br/>PC11]
        LED1[LEDs 1<br/>PC4, PC7]
        LED2[LEDs 2<br/>PC5, PC8]
        LED3[LEDs 3<br/>PC6, PC9]
        UART1[USART1<br/>115200]
        UART2[USART2<br/>9600]
        UART3[USART3<br/>9600]
        RS485[RS485<br/>LPUART1]
    end

    subgraph Services["⚙️ SERVICES"]
        ButtonSvc[Button Service]
        UARTSvc[UART Service]
        LEDSvc[LED Service]
        PCSvc[PC Comm Service]
    end

    subgraph Core["🧠 CORE"]
        EventQ[Event Queue<br/>FIFO 16]
        FSM[Device FSM]
    end

    subgraph External["🌐 EXTERNAL"]
        DET1[Detector 0]
        DET2[Detector 1]
        DET3[Detector 2]
        PC[PC/Host]
    end

    BTN1 --> ButtonSvc
    BTN2 --> ButtonSvc
    ButtonSvc -->|Events| EventQ
    
    UART1 -.->|Serial| DET1
    UART2 -.->|Serial| DET2
    UART3 -.->|Serial| DET3
    DET1 -.->|Data| UART1
    DET2 -.->|Data| UART2
    DET3 -.->|Data| UART3
    
    UART1 --> UARTSvc
    UART2 --> UARTSvc
    UART3 --> UARTSvc
    UARTSvc -->|Events| EventQ
    
    EventQ --> FSM
    FSM -->|Commands| UARTSvc
    FSM -->|Control| LEDSvc
    FSM -->|Results| PCSvc
    
    LEDSvc --> LED1
    LEDSvc --> LED2
    LEDSvc --> LED3
    
    PCSvc --> RS485
    RS485 -.->|RS485| PC

    style FSM fill:#ff9999
    style EventQ fill:#99ccff
    style ButtonSvc fill:#99ff99
    style UARTSvc fill:#99ff99
    style LEDSvc fill:#99ff99
    style PCSvc fill:#99ff99
```

---

## 🔄 2. STATE MACHINE - Detector FSM

```mermaid
stateDiagram-v2
    [*] --> IDLE
    
    IDLE --> WAIT_ACK : Button Press<br/>(Send 0x01/0x02)
    
    WAIT_ACK --> CALIBRATING : ACK Received<br/>(0xA0)
    WAIT_ACK --> WAIT_ACK : Timeout 1st<br/>(Retry)
    WAIT_ACK --> TIMEOUT : Timeout 2nd<br/>(Give up)
    
    CALIBRATING --> SUCCESS : Data OK<br/>(Result=0xAA)
    CALIBRATING --> ERROR : Data Fail<br/>(Result=0xAF)
    CALIBRATING --> ERROR : CRC Error
    CALIBRATING --> TIMEOUT : Timeout 20s
    
    SUCCESS --> IDLE : After 2s<br/>(Auto return)
    ERROR --> IDLE : After 2s<br/>(Auto return)
    TIMEOUT --> IDLE : After 2s<br/>(Auto return)
    
    note right of IDLE
        LED: OFF
        UART: Disabled
    end note
    
    note right of WAIT_ACK
        LED: OFF
        Timeout: 3s
        Retry: 1x
    end note
    
    note right of CALIBRATING
        LED: Green Blink 2Hz
        Timeout: 20s
    end note
    
    note right of SUCCESS
        LED: Green Solid
        Display: 2s
    end note
    
    note right of ERROR
        LED: Red Blink 2Hz
        Display: 2s
    end note
    
    note right of TIMEOUT
        LED: Red Blink 5Hz
        Display: 2s
    end note
```

---

## 📋 3. EVENT FLOW - Button to Result

```mermaid
sequenceDiagram
    participant User
    participant Button as Button Service
    participant Queue as Event Queue
    participant FSM as Device FSM
    participant UART as UART Service
    participant LED as LED Service
    participant PC as PC Comm
    participant Det as Detector

    User->>Button: Press Button 1
    activate Button
    Button->>Button: Debounce 50ms
    Button->>Queue: EVENT_BUTTON1_PRESSED
    deactivate Button
    
    Queue->>FSM: Pop Event
    activate FSM
    FSM->>FSM: Find IDLE Detector (0)
    FSM->>UART: SendCommand(0, 0x01)
    FSM->>LED: SetState(0, LED_OFF)
    FSM->>FSM: State = WAIT_ACK
    deactivate FSM
    
    UART->>Det: TX: 0x01
    activate Det
    Note over Det: Processing...
    Det->>UART: RX: 0xA0 (ACK)
    deactivate Det
    
    UART->>Queue: EVENT_UART_ACK_RECEIVED
    Queue->>FSM: Pop Event
    activate FSM
    FSM->>LED: SetState(0, GREEN_BLINK_2Hz)
    FSM->>FSM: State = CALIBRATING
    deactivate FSM
    
    activate Det
    Note over Det: Calibrating...<br/>15 seconds
    Det->>UART: RX: 11 bytes data
    deactivate Det
    
    UART->>UART: Validate CRC
    UART->>Queue: EVENT_UART_DATA_RECEIVED
    Queue->>FSM: Pop Event
    
    activate FSM
    FSM->>UART: ValidateData()
    UART-->>FSM: Success (0xAA)
    FSM->>LED: SetState(0, GREEN_ON)
    FSM->>PC: SendResult(0)
    FSM->>FSM: State = SUCCESS
    deactivate FSM
    
    PC->>PC: TX via RS485
    
    Note over FSM: Wait 2 seconds...
    
    FSM->>FSM: Auto Return to IDLE
    FSM->>UART: DisableUART(0)
```

---

## ⚡ 4. EVENT TYPES & FLOW

```mermaid
graph LR
    subgraph Input["📥 INPUT EVENTS"]
        E1[EVENT_BUTTON1_PRESSED]
        E2[EVENT_BUTTON2_PRESSED]
        E3[EVENT_UART_ACK_RECEIVED]
        E4[EVENT_UART_DATA_RECEIVED]
    end
    
    subgraph Timeout["⏱️ TIMEOUT EVENTS"]
        T1[EVENT_TIMEOUT_ACK]
        T2[EVENT_TIMEOUT_CALIB]
    end
    
    subgraph Internal["🔄 INTERNAL EVENTS"]
        I1[EVENT_AUTO_RETURN_IDLE]
        I2[EVENT_CRC_ERROR]
    end
    
    subgraph Queue["📦 EVENT QUEUE"]
        Q[FIFO Buffer<br/>Max: 16 events]
    end
    
    E1 --> Q
    E2 --> Q
    E3 --> Q
    E4 --> Q
    T1 --> Q
    T2 --> Q
    I1 --> Q
    I2 --> Q
    
    Q --> FSM[Device FSM<br/>Dispatcher]
    
    FSM --> S1[IDLE Handler]
    FSM --> S2[WAIT_ACK Handler]
    FSM --> S3[CALIBRATING Handler]
    FSM --> S4[RESULT Handler]

    style Q fill:#ffd700
    style FSM fill:#ff6b6b
```

---

## 🔀 5. MAIN LOOP EXECUTION

```mermaid
graph TD
    Start([Start Main Loop]) --> Init[Initialize Services]
    Init --> Loop{Main Loop}
    
    Loop --> Step1[ButtonService_Run]
    Step1 --> Check1{Button Pressed?}
    Check1 -->|Yes| Push1[Push Button Event]
    Check1 -->|No| Step2
    Push1 --> Step2
    
    Step2[UARTService_Run] --> Check2{UART Data?}
    Check2 -->|Yes| Push2[Push UART Event]
    Check2 -->|No| Check3{Timeout?}
    Check3 -->|Yes| Push3[Push Timeout Event]
    Check3 -->|No| Step3
    Push2 --> Step3
    Push3 --> Step3
    
    Step3[DeviceFSM_Run] --> PopEvent{Pop Event?}
    PopEvent -->|Yes| Process[Process Event<br/>by State Handler]
    Process --> PopEvent
    PopEvent -->|No| UpdateLED[LEDService_Run<br/>Update Blink]
    
    UpdateLED --> Loop

    style Start fill:#90EE90
    style Loop fill:#87CEEB
    style Process fill:#FFB6C1
```

---

## 🎯 6. CALIBRATION SUCCESS FLOW

```mermaid
graph TD
    A[🖱️ User Press Button 1] --> B{Find IDLE<br/>Detector}
    B -->|Found: Det 0| C[Send CMD 0x01]
    B -->|All Busy| Z[Ignore Event]
    
    C --> D[State = WAIT_ACK<br/>LED = OFF<br/>Timeout = 3s]
    D --> E{Wait for<br/>ACK}
    
    E -->|Received 0xA0| F[State = CALIBRATING<br/>LED = Green Blink 2Hz<br/>Timeout = 20s]
    E -->|Timeout 1st| G[Retry Send CMD]
    E -->|Timeout 2nd| H[State = TIMEOUT<br/>LED = Red Blink 5Hz]
    
    G --> E
    
    F --> I{Wait for<br/>Data}
    I -->|11 bytes| J{Validate<br/>CRC}
    I -->|Timeout 20s| H
    
    J -->|CRC OK| K{Check<br/>Result}
    J -->|CRC Fail| L[State = ERROR<br/>LED = Red Blink 2Hz<br/>Error: CRC]
    
    K -->|0xAA Success| M[State = SUCCESS<br/>LED = Green ON<br/>Send to PC]
    K -->|0xAF Fail| N[State = ERROR<br/>LED = Red Blink 2Hz<br/>Send to PC]
    
    M --> O[Wait 2 seconds]
    N --> O
    L --> O
    H --> O
    
    O --> P[State = IDLE<br/>UART Disabled<br/>LED Preserved]
    P --> Q[✅ Ready for Next]

    style A fill:#90EE90
    style M fill:#98FB98
    style N fill:#FFB6C1
    style L fill:#FFB6C1
    style H fill:#FF6B6B
    style Q fill:#87CEEB
```

---

## 🛠️ 7. UART SERVICE - Data Flow

```mermaid
graph TB
    subgraph Polling["🔄 UART Polling Loop"]
        P1[Check USART1 RXNE]
        P2[Check USART2 RXNE]
        P3[Check USART3 RXNE]
    end
    
    P1 --> Det1{Detector 0<br/>State?}
    P2 --> Det2{Detector 1<br/>State?}
    P3 --> Det3{Detector 2<br/>State?}
    
    Det1 -->|WAIT_ACK| ACK1{Byte = 0xA0?}
    Det1 -->|CALIBRATING| DATA1[Buffer Data<br/>11 bytes]
    
    ACK1 -->|Yes| EACK1[EVENT_UART_ACK_RECEIVED]
    ACK1 -->|No| SKIP1[Ignore]
    
    DATA1 --> FULL1{Buffer Full?}
    FULL1 -->|Yes| EDATA1[EVENT_UART_DATA_RECEIVED]
    FULL1 -->|No| WAIT1[Wait More Bytes]
    
    Det2 & Det3 --> Similar[Similar Logic...]
    
    subgraph Timeout["⏱️ Timeout Check"]
        T1[Check Elapsed Time]
        T2{State?}
        T2 -->|WAIT_ACK & >3s| TO1[EVENT_TIMEOUT_ACK]
        T2 -->|CALIBRATING & >20s| TO2[EVENT_TIMEOUT_CALIB]
    end
    
    T1 --> T2
    
    EACK1 --> EQ[Event Queue]
    EDATA1 --> EQ
    TO1 --> EQ
    TO2 --> EQ

    style EQ fill:#FFD700
    style EACK1 fill:#98FB98
    style EDATA1 fill:#87CEEB
    style TO1 fill:#FFB6C1
    style TO2 fill:#FF6B6B
```

---

## 🔐 8. CRC VALIDATION FLOW

```mermaid
graph LR
    A[Receive 11 Bytes] --> B[Extract Data<br/>Bytes 0-8]
    B --> C[Extract CRC<br/>Bytes 9-10]
    
    B --> D[Calculate CRC16-CCITT<br/>Polynomial: 0x1021<br/>Init: 0xFFFF]
    
    D --> E{Compare<br/>CRCs}
    C --> E
    
    E -->|Match| F[✅ Valid Data<br/>Parse Result]
    E -->|Mismatch| G[❌ CRC Error<br/>Reject Data]
    
    F --> H{Result<br/>Byte?}
    H -->|0xAA| I[Success]
    H -->|0xAF| J[Fail]
    
    G --> K[Set ERROR_CRC]

    style F fill:#90EE90
    style I fill:#98FB98
    style J fill:#FFD700
    style G fill:#FF6B6B
    style K fill:#FFB6C1
```

---

## 💡 9. LED CONTROL FLOW

```mermaid
graph TD
    subgraph States["LED States"]
        S1[LED_OFF]
        S2[LED_GREEN_ON]
        S3[LED_GREEN_BLINK_2HZ]
        S4[LED_RED_BLINK_2HZ]
        S5[LED_RED_BLINK_5HZ]
    end
    
    subgraph Hardware["Hardware Control"]
        H1[PC4/5/6: Green LEDs]
        H2[PC7/8/9: Red LEDs]
    end
    
    FSM[FSM State Change] --> SetState{Set LED State}
    
    SetState --> S1
    SetState --> S2
    SetState --> S3
    SetState --> S4
    SetState --> S5
    
    S1 -->|Both OFF| H1 & H2
    S2 -->|Green ON| H1
    S2 -->|Red OFF| H2
    
    S3 --> Blink1[Toggle every 250ms]
    S4 --> Blink2[Toggle every 250ms]
    S5 --> Blink3[Toggle every 100ms]
    
    Blink1 -->|Timer Check| H1
    Blink2 -->|Timer Check| H2
    Blink3 -->|Timer Check| H2
    
    subgraph Timing["Blink Timing"]
        T1[2Hz = 250ms period]
        T2[5Hz = 100ms period]
    end

    style S1 fill:#D3D3D3
    style S2 fill:#90EE90
    style S3 fill:#98FB98
    style S4 fill:#FFB6C1
    style S5 fill:#FF6B6B
```

---

## 📡 10. PC COMMUNICATION PROTOCOL

```mermaid
sequenceDiagram
    participant FSM as Device FSM
    participant PC as PC Comm Service
    participant RS485 as RS485 Driver
    participant Host as PC/Host

    Note over FSM: Calibration Complete

    alt Success or Fail (with data)
        FSM->>PC: SendResult(detector_id)
        activate PC
        PC->>PC: Get Result Data (11 bytes)
        PC->>PC: Format Message:<br/>CMD(1) + Serial(6) +<br/>Result(1) + Threshold(2)
        PC->>PC: Calculate CRC16
        PC->>PC: Append CRC (2 bytes)
        Note over PC: Total: 12 bytes
        PC->>RS485: Set DE=HIGH (TX mode)
        RS485->>Host: Transmit 12 bytes
        RS485->>PC: Set DE=LOW (RX mode)
        deactivate PC
    else Timeout or CRC Error
        FSM->>PC: SendError(detector_id, 0xFF)
        activate PC
        PC->>PC: Format Error:<br/>CMD(0xFF) + ID(1) +<br/>Error(0xFF) + Pad(2)
        PC->>PC: Calculate CRC16
        PC->>PC: Append CRC (2 bytes)
        Note over PC: Total: 7 bytes
        PC->>RS485: Set DE=HIGH (TX mode)
        RS485->>Host: Transmit 7 bytes
        RS485->>PC: Set DE=LOW (RX mode)
        deactivate PC
    end

    Note over Host: Process Result/Error
```

---

## 📊 11. MULTI-DETECTOR SCENARIO

```mermaid
gantt
    title 3 Detectors Working Simultaneously
    dateFormat  ss
    axisFormat  %S s

    section Detector 0
    Button Press    :milestone, 00, 0s
    WAIT_ACK       :active, 00, 3s
    CALIBRATING    :active, 03, 15s
    SUCCESS        :crit, 18, 2s
    IDLE           :done, 20, 5s

    section Detector 1
    Idle           :done, 00, 5s
    Button Press   :milestone, 05, 0s
    WAIT_ACK       :active, 05, 3s
    CALIBRATING    :active, 08, 12s
    SUCCESS        :crit, 20, 2s
    IDLE           :done, 22, 3s

    section Detector 2
    Idle           :done, 00, 10s
    Button Press   :milestone, 10, 0s
    WAIT_ACK       :active, 10, 3s
    CALIBRATING    :active, 13, 10s
    ERROR          :crit, 23, 2s
    IDLE           :done, 25, 0s
```

---

## 🔍 12. ERROR HANDLING DECISION TREE

```mermaid
graph TD
    Start[Error Detected] --> Type{Error Type?}
    
    Type -->|ACK Timeout| ACK{Retry<br/>Count?}
    ACK -->|0| Retry[Increment Retry<br/>Resend Command<br/>Restart Timer]
    ACK -->|1| Fail1[State = TIMEOUT<br/>LED = Red Blink 5Hz<br/>Send Error 0xFF]
    
    Type -->|Calib Timeout| Fail2[State = TIMEOUT<br/>LED = Red Blink 5Hz<br/>Send Error 0xFF]
    
    Type -->|CRC Error| Fail3[State = ERROR<br/>LED = Red Blink 2Hz<br/>Send Error 0xFF]
    
    Type -->|Calib Fail<br/>Result=0xAF| Fail4[State = ERROR<br/>LED = Red Blink 2Hz<br/>Send Result Data]
    
    Retry --> Wait[Wait for ACK...]
    Wait -->|Success| Continue[Continue Normal Flow]
    Wait -->|Timeout Again| Fail1
    
    Fail1 --> Display[Display 2s]
    Fail2 --> Display
    Fail3 --> Display
    Fail4 --> Display
    
    Display --> Return[Auto Return<br/>to IDLE]
    
    Continue --> Success[Normal Completion]

    style Start fill:#FFD700
    style Fail1 fill:#FF6B6B
    style Fail2 fill:#FF6B6B
    style Fail3 fill:#FFB6C1
    style Fail4 fill:#FFB6C1
    style Success fill:#90EE90
    style Return fill:#87CEEB
```

---

## 📈 13. TIMING DIAGRAM

```mermaid
graph LR
    subgraph Timeline["⏰ TIMING SPECIFICATIONS"]
        T1[Button Debounce: 50ms]
        T2[Button Scan: 10ms]
        T3[ACK Timeout: 3s]
        T4[Calib Timeout: 20s]
        T5[Result Display: 2s]
        T6[LED Blink 2Hz: 250ms toggle]
        T7[LED Blink 5Hz: 100ms toggle]
        T8[RS485 Switch: 10μs]
    end
    
    subgraph Critical["🔴 Critical Paths"]
        C1[Total Calib Time:<br/>Min: 3s ACK + Data time<br/>Max: 3s + 20s = 23s]
        C2[Retry Sequence:<br/>Max: 6s two ACK timeouts]
        C3[Full Cycle with Display:<br/>Max: 23s + 2s = 25s]
    end
    
    T1 --> T2
    T3 --> C1
    T4 --> C1
    C1 --> C3
    T3 --> C2

    style C1 fill:#FFD700
    style C2 fill:#FFB6C1
    style C3 fill:#FF6B6B
```

---

## 🎨 LEGEND

```mermaid
graph LR
    subgraph States["State Colors"]
        IDLE[IDLE/Ready]
        ACTIVE[Active/Processing]
        SUCCESS[Success]
        ERROR[Error/Fail]
        CRITICAL[Critical/Timeout]
    end
    
    subgraph Events["Event Types"]
        INPUT[Input Event]
        TIMEOUT[Timeout Event]
        DATA[Data Event]
        INTERNAL[Internal Event]
    end

    style IDLE fill:#87CEEB
    style ACTIVE fill:#98FB98
    style SUCCESS fill:#90EE90
    style ERROR fill:#FFB6C1
    style CRITICAL fill:#FF6B6B
    
    style INPUT fill:#90EE90
    style TIMEOUT fill:#FFB6C1
    style DATA fill:#87CEEB
    style INTERNAL fill:#FFD700
```

---

## 📚 REFERENCE LINKS

| Diagram | Description | Key Concepts |
|---------|-------------|--------------|
| 1. Architecture | System overview | Hardware, Services, Core |
| 2. State Machine | FSM states & transitions | 6 states, auto-return |
| 3. Event Flow | Sequence diagram | Button → Result flow |
| 4. Event Types | Event categorization | 8 event types |
| 5. Main Loop | Execution order | Polling sequence |
| 6. Calibration | Success scenario | Happy path flow |
| 7. UART Service | Data polling | RX handling, timeout |
| 8. CRC Validation | Data integrity | CRC16-CCITT algorithm |
| 9. LED Control | Visual feedback | 5 LED patterns |
| 10. PC Protocol | RS485 communication | Message formats |
| 11. Multi-Detector | Parallel operation | 3 independent FSMs |
| 12. Error Handling | Error recovery | Retry & reporting |
| 13. Timing | Time specifications | Timeouts & periods |

---

**🔧 How to View:**
- **GitHub:** Automatically rendered
- **VS Code:** Install "Markdown Preview Mermaid Support" extension
- **Online:** Copy to [Mermaid Live Editor](https://mermaid.live/)

**📝 Document Version:** 1.0  
**📅 Date:** 2026-01-30  
**✨ Format:** Mermaid Diagrams
