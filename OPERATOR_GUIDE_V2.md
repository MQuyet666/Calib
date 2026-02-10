# BÀN HIỆU CHUẨN MODULE KHÓI
## Tài liệu Bàn giao & Hướng dẫn Vận hành

---

## 1. THÔNG TIN

| Thông tin | Nội dung |
|-----------|----------|
| **Thiết bị** | Smoke Calibration Bench |
| **MCU** | STM32L431RCTx |
| **Phiên bản** | V1.0 |
| **Ngày** | 09/02/2026 |
| **Người dùng** | Operator / Test Engineer / Technician |

---

## 2. TỔNG QUAN

### 2.1 Chức năng
Hiệu chuẩn tự động module cảm biến khói với 2 chế độ:
- **External Calibration (Button 1):** Hiệu chuẩn môi trường sạch
- **Internal Calibration (Button 2):** Hiệu chuẩn môi trường có khói

### 2.2 Đặc điểm
- 3 kênh độc lập, hiệu chuẩn đồng thời
- Thời gian: 5-20 giây/module
- Giao tiếp: UART 9600 baud (detector), RS485 115200 baud (PC)
- Nguồn: 12VDC, 2A

### 2.3 Sơ đồ thiết bị

```
┌─── MẶT TRƯỚC ───────────────────────┐
│  LED: Det0[●●] Det1[●●] Det2[●●]   │
│       Green/Red                     │
│                                     │
│  [Button 1]      [Button 2]         │
│   External        Internal          │
│                                     │
│  [Socket 0] [Socket 1] [Socket 2]  │
│  [    Buồng hiệu chuẩn - Nắp     ] │
└─────────────────────────────────────┘

MẶT SAU: [POWER 12V] [RS485] [Debug]
```

---

## 3. Ý NGHĨA LED

| LED | Ý nghĩa | Hành động |
|-----|---------|-----------|
| **Cả 2 tắt** | Chờ ACK | Đợi 2s |
| **Green blink 2Hz** | Đang calib | KH NG tháo |
| **Green ON** | SUCCESS ✓ | Tháo OK |
| **Red ON** | FAIL ✗ | Kiểm tra lại |
| **Red blink 5Hz** | TIMEOUT ⚠ | Kiểm tra kết nối |

**Lưu ý:** Mỗi detector độc lập, không ảnh hưởng lẫn nhau.

---

## 4. QUY TRÌNH VẬN HÀNH (6 BƯỚC)

### Bước 1: Khởi động
- Bật nguồn 12VDC
- Kiểm tra tất cả LED tắt (IDLE)
- RS485 (nếu có): Thấy `System initialized`

### Bước 2: Ổn định môi trường
**External Calib:**
- Nắp đầu báo lên khay
- Đợi khoảng 3s sau khi nắp lên khay

**Internal Calib:**
- Thực hiện quá trình Ex calib trước
- Đưa đầu báo vào trong buồng khói
- Đợi 3s cho đầu báo ổn định rồi thực hiện quá trình calib

### Bước 3: Chạy hiệu chuẩn
1. **Bấm Button:**
   - Button 1: External Calib
   - Button 2: Internal Calib

2. **LED tắt 1-2s** → Chờ ACK

3. **LED Green blink 2Hz** → Đang calib (5-20s)
   - **KHÔNG tháo module**
   - Mỗi detector có tốc độ khác nhau

4. **Kết quả:**
   - Green ON → SUCCESS
   - Red ON → FAIL
   - Red blink 5Hz → TIMEOUT

### Bước 4: Đọc kết quả

**Từ LED:**
- Green ON = PASS → Module đạt
- Red ON/blink = FAIL → Module không đạt

**Từ RS485 Log (nếu có):**
```
[Det 0] Calibration SUCCESS - SN: 123456 - Threshold: 1024
[Det 1] Calibration FAIL - SN: 654321 - Threshold: 0
[Det 2] ACK timeout
```

**Tiêu chí PASS:**
- LED Green ON
- Threshold trong khoảng cho phép:
  - External: 500-1500
  - Internal: 1500-4000

### Bước 6: Kết thúc
- Ghi nhận Serial Number và kết quả
- Tháo module (cầm 2 bên, nhấc thẳng lên)
- Phân loại: PASS → Khay đạt / FAIL → Khay sửa

---

## 5. XỬ LÝ LỖI

| Lỗi | Triệu chứng | Xử lý |
|-----|-------------|-------|
| **Không phản ứng** | Bấm button, LED không đổi | Reset thiết bị |
| **Green blink mãi** | >30s vẫn blink | Đợi timeout → re-calib |
| **Red blink 5Hz** | TIMEOUT | Kiểm tra kết nối socket → re-calib |
| **Red ON** | FAIL | Kiểm tra môi trường → re-calib (max 3 lần) |
| **Nhiều module FAIL cùng lúc** | Cả lô không đạt | Kiểm tra buồng calib, nguồn khói |
| **Không có RS485 log** | PC không nhận | Đảo dây A-B, kiểm tra COM port |

**Quy tắc re-calib:**
- Tối đa 3 lần
- Nếu lần 3 vẫn FAIL → Loại bỏ module

---

## 6. TECHNICAL CODE REFERENCE (Bàn giao Kỹ thuật)

> **Phần này dành cho kỹ sư bảo trì, debug và bàn giao kỹ thuật.**

### 6.1 Kiến trúc FSM (Finite State Machine)

Mỗi detector có 1 FSM độc lập với 3 trạng thái:

```
┌──────────┐
│   IDLE   │◄──────────────────────┐
└────┬─────┘                       │
     │ Button pressed              │
     │ → Send CMD                  │
     ▼                             │
┌──────────┐                       │
│ WAIT_ACK │                       │
│ timeout  │                       │
│  2s×2    │                       │
└─┬──────┬─┘                       │
  │      │                         │
  │      └─ Timeout → Retry → FAIL─┤
  │                                │
  └─ Receive ACK                   │
     ▼                             │
┌──────────┐                       │
│CALIBRAT- │                       │
│  ING     │                       │
│ timeout  │                       │
│   20s    │                       │
└─┬──────┬─┘                       │
  │      │                         │
  │      └─ Timeout → FAIL ────────┤
  │                                │
  └─ Receive 12 bytes → SUCCESS/FAIL┘
```

**State Codes trong firmware:**
```c
typedef enum {
    STATE_IDLE = 0,         // Sẵn sàng nhận lệnh
    STATE_WAIT_ACK = 1,     // Đang chờ ACK (0xA0)
    STATE_CALIBRATING = 2   // Đang chạy calib, chờ result
} DetectorState;
```

### 6.2 Command Codes (MCU → Detector)

| Command | Hex Code | Mô tả | Button |
|---------|----------|-------|--------|
| **External Calibration** | `0x01` | Calib môi trường sạch | Button 1 |
| **Internal Calibration** | `0x02` | Calib môi trường khói | Button 2 |

**Gửi:** 1 byte qua UART 9600 baud

### 6.3 Response Codes (Detector → MCU)

#### 6.3.1 ACK Response
| Response | Hex Code | Mô tả |
|----------|----------|-------|
| **ACK** | `0xA0` | Detector xác nhận đã nhận lệnh |

**Timeout:** 2000ms, retry 1 lần (tổng 4s)

#### 6.3.2 Result Frame (12 bytes)

**Cấu trúc:**
```
[Serial Number (6 bytes)] [Result (2 bytes)] [Threshold (2 bytes)] [CRC16 (2 bytes)]
```

**Chi tiết:**
- **Serial Number:** 6 bytes - Số serial module (ví dụ: 0x01 0x02 0x03 0x04 0x05 0x06)
- **Result Code:** 2 bytes - Mã kết quả hiệu chuẩn
  - `0xAAAA` = SUCCESS (hiệu chuẩn thành công)
  - `0xAFAF` = FAIL (hiệu chuẩn thất bại)
  - `0xFFFF` = TIMEOUT (timeout trong quá trình calib)
- **Threshold:** 2 bytes - Ngưỡng hiệu chuẩn (little-endian)
  - Ví dụ: `0x00 0x04` = 1024
- **CRC16:** 2 bytes - CRC16 MODBUS của 10 bytes đầu
  - Polynomial: 0xA001
  - Init value: 0xFFFF
  - Little-endian

**Timeout:** 20000ms (không retry)

**Ví dụ frame SUCCESS:**
```
Serial: 12 34 56 78 9A BC
Result: AA AA (SUCCESS)
Threshold: 00 04 (1024 decimal)
CRC16: XX YY
```

### 6.4 Event Types (Internal)

```c
typedef enum {
    EVENT_BUTTON1_PRESSED,   // Button 1 bấm → External Calib
    EVENT_BUTTON2_PRESSED,   // Button 2 bấm → Internal Calib
    EVENT_UART_RX,           // Nhận data từ UART (ACK hoặc Result)
    EVENT_TIMEOUT_ACK,       // Timeout chờ ACK (2s)
    EVENT_TIMEOUT_CALIB,     // Timeout chờ result (20s)
    EVENT_PC_COMMAND         // Lệnh từ PC qua RS485 (0x01/0x02)
} EventType;
```

**Detector ID:**
- `0`, `1`, `2`: Detector cụ thể
- `0xFF`: Broadcast (tất cả detector IDLE)

### 6.5 Timeout Values

```c
#define ACK_TIMEOUT_MS      2000   // Timeout chờ ACK
#define CALIB_TIMEOUT_MS    20000  // Timeout chờ result
#define MAX_RETRY_COUNT     1      // Số lần retry gửi lại CMD
```

### 6.6 UART Configuration

**Detector UART (USART1/2/3):**
- Baud rate: 9600
- Data bits: 8
- Parity: None
- Stop bits: 1
- Flow control: None

**Pin mapping:**
- USART1 (Det 0): TX=PA9, RX=PA10
- USART2 (Det 1): TX=PA2, RX=PA3
- USART3 (Det 2): TX=PB10, RX=PB11

**PC RS485 (LPUART1):**
- Baud rate: 115200
- Data bits: 8
- Parity: None
- Stop bits: 1
- Pin: TX=PC1, RX=PC0, DE=PC2

### 6.7 LED Control (GPIO Output)

| Detector | Green LED | Red LED |
|----------|-----------|---------|
| **Det 0** | PC4 | PC5 |
| **Det 1** | PC8 | PC9 |
| **Det 2** | PC6 | PC7 |

**LED Pattern:**
- OFF: GPIO LOW
- ON: GPIO HIGH
- Blink 2Hz: Toggle mỗi 250ms (CALIBRATING)
- Blink 5Hz: Toggle mỗi 100ms (TIMEOUT)

### 6.8 Button Input (GPIO EXTI)

| Button | Pin | Trigger | Mode |
|--------|-----|---------|------|
| **Button 1** | PC10 | Falling edge | Pull-up |
| **Button 2** | PC11 | Falling edge | Pull-up |

Debounce: 50ms (software)

### 6.9 RS485 Message Format

**Startup:**
```
System initialized. Ready for calibration.\r\n
```

**Command sent:**
```
CMD 0x01: External calibration started\r\n
CMD 0x02: Internal calibration started\r\n
```

**ACK received:**
```
[Det X] ACK received\r\n
```

**Result:**
```
[Det X] Calibration SUCCESS - SN: XXXXXX - Threshold: YYYY\r\n
[Det X] Calibration FAIL - SN: XXXXXX - Threshold: 0\r\n
[Det X] ACK timeout - no response from detector\r\n
[Det X] Calibration timeout\r\n
[Det X] CRC error\r\n
```

### 6.10 Threshold Value Range (Tham khảo)

| Calibration Type | Expected Range | Unit |
|------------------|----------------|------|
| **External** | 500 - 1500 | ADC count |
| **Internal** | 1500 - 4000 | ADC count |

**Lưu ý:** 
- Giá trị ngoài range → Module có vấn đề
- Threshold = 0 → Module không tính được
- External ≈ Internal → Môi trường không đúng

### 6.11 Debug via RS485

**Công cụ:**
- Serial Terminal: PuTTY, Tera Term, RealTerm
- COM port: USB-RS485 Converter
- Config: 115200 8N1

**Kết nối:**
```
[Bàn Calib RS485]    [PC USB-RS485]
    A  ----------------  D+ (A)
    B  ----------------  D- (B)
   GND ----------------  GND
```

**Các lệnh debug (tùy chọn - nếu firmware hỗ trợ):**
- Gửi `0x01` qua RS485 → Trigger External Calib
- Gửi `0x02` qua RS485 → Trigger Internal Calib

### 6.12 Firmware Version & Update

**Kiểm tra version:**
- Xem RS485 log khi khởi động: `Firmware vX.X`
- Hoặc kiểm tra file firmware: `SMOKECALIB_BOARD_vX_X.hex`

**Cập nhật firmware:**
1. Nối ST-Link Debugger vào header SWD
2. Dùng STM32CubeProgrammer
3. Load file `.hex` hoặc `.bin`
4. Flash vào MCU
5. Reset thiết bị

**Backup cấu hình:**
- Không có cấu hình lưu trong Flash
- Tất cả tham số hardcode trong firmware

---

## 7. LIÊN HỆ HỖ TRỢ

| Vai trò | Tên | Liên hệ |
|---------|-----|---------|
| **Kỹ sư thiết kế** | | |
| **Kỹ sư bảo trì** | | |
| **Quản lý dự án** | | |

---

## PHỤ LỤC

### A. Bảng thuật ngữ

| Thuật ngữ | Viết tắt | Giải thích |
|-----------|----------|------------|
| Device Under Test | DUT | Module đang được hiệu chuẩn |
| Acknowledgment | ACK | Tín hiệu xác nhận (0xA0) |
| Finite State Machine | FSM | Máy trạng thái hữu hạn |
| Cyclic Redundancy Check | CRC | Mã kiểm tra lỗi dữ liệu |
| Golden Sample | - | Module chuẩn để kiểm tra thiết bị |

### B. Thông số kỹ thuật tóm tắt

- **Model:** Smoke Calibration Bench V1.0
- **MCU:** STM32L431RCTx (80 MHz, ARM Cortex-M4)
- **Kênh:** 3 kênh UART độc lập
- **Nguồn:** 12VDC ± 10%, 2A
- **Nhiệt độ:** 20-30°C (tối ưu), 15-35°C (cho phép)
- **Độ ẩm:** 40-70% RH (tối ưu), < 80% RH (cho phép)

### C. Lịch sử phiên bản

| Version | Ngày | Nội dung |
|---------|------|----------|
| V1.0 | 09/02/2026 | Phát hành lần đầu |

---

**KẾT THÚC TÀI LIỆU**

*Tài liệu này là tài sản của công ty. Vui lòng bảo mật và không sao chép/phân phối nếu không có sự cho phép.*
