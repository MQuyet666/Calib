- `TABLE_IDLE`
- `TABLE_WAIT_ACK`
- `TABLE_CALIBRATING`

### 2.1 Flow theo event

**KHI BẤM NÚT (broadcast tới tất cả detector IDLE):**
- `EVENT_BUTTON1_PRESSED` hoặc `EVENT_BUTTON2_PRESSED`
  - Gửi lệnh `CMD_CALIB_EXTERNAL (0x01)` hoặc `CMD_CALIB_INTERNAL (0x02)` tới **TẤT CẢ** detector đang IDLE
  - Chuyển tất cả detector nhận lệnh sang WAIT_ACK
  - Turn off LED của các detector đó

**SAU ĐÓ, MỖI DETECTOR HOẠT ĐỘNG ĐỘC LẬP:**

- **WAIT_ACK** (riêng từng detector):
  - Detector X nhận byte `ACK (0xA0)` → detector X sang CALIBRATING (các detector khác không ảnh hưởng)
  - Timeout 2s (`ACK_TIMEOUT_MS=2000`):
    - Lần 1: retry gửi lại command
    - Lần 2: detector X báo lỗi ACK timeout → về IDLE

- **CALIBRATING** (riêng từng detector):
  - Detector Y nhận đủ **12 bytes** result frame → check CRC16 MODBUS → báo Success/Fail/CRC error → detector Y về IDLE
  - Timeout 20s (`CALIB_TIMEOUT_MS=20000`) → detector Y báo lỗi calib timeout → về IDLE

### 2.2 Frame format (Result từ detector → MCU)

**Cấu trúc 12 bytes:**
```
[Serial Number (6 bytes)] [Result (2 bytes)] [Calib Threshold (2 bytes)] [CRC16 (2 bytes)]
```

**Chi tiết:**
- **Serial Number**: 6 bytes - số serial của detector
- **Result**: 2 bytes - mã kết quả calibration:
  - `0xAAAA` = `RESP_SUCCESS` (calibration thành công)
  - `0xAFAF` = `RESP_FAIL` (calibration thất bại)
  - `0xFFFF` = `RESP_TIMEOUT` (timeout trong quá trình calibration)
- **Calib Threshold**: 2 bytes - ngưỡng calibration (little-endian)
- **CRC16**: 2 bytes - CRC16 MODBUS checksum của 10 bytes đầu (polynomial 0xA001, init 0xFFFF, little-endian)

**VÍ DỤ FLOW THỰC TẾ:**
1. Bấm button 1
2. Cả 3 detector đang IDLE → gửi CMD 0x01 cho cả 3 → cả 3 chuyển WAIT_ACK
3. Detector 0 trả ACK sau 500ms → detector 0 sang CALIBRATING (LED green blink)
4. Detector 1 trả ACK sau 1s → detector 1 sang CALIBRATING (LED green blink)
5. Detector 2 không trả ACK timeout 2s → resent 0x02 -> timeout 2s → detector 2 báo lỗi (LED red blink 5Hz)
6. Detector 0 trả result sau 10s → Success → detector 0 về IDLE (LED green ON)
7. Detector 1 trả result sau 15s → Fail → detector 1 về IDLE (LED red ON)

1. Bấm button 2
2. Cả 3 detector đang IDLE → gửi CMD 0x02 cho cả 3 → cả 3 chuyển WAIT_ACK
3. Detector 0 trả ACK sau 500ms → detector 0 sang CALIBRATING (LED green blink)
4. Detector 2 trả ACK sau 1s → detector 2 sang CALIBRATING (LED green blink)
5. Detector 1 không trả ACK timeout 2s → resent 0x02 -> timeout 2s → detector 1 báo lỗi (LED red blink 5Hz)
6. Detector 0 trả result sau 10s → Success → detector 0 về IDLE (LED green ON)
7. Detector 2 trả result sau 15s → Fail → detector 2 về IDLE (LED red ON)

### 2.3 Broadcast logic
- **Tất cả detector IDLE nhận lệnh đồng thời** khi bấm nút
- Mỗi detector tự quản lý trạng thái riêng hoàn toàn độc lập
- Event UART (ACK, data, timeout) có `detector_id` cụ thể từng detector

---

## 3) LED = trạng thái (cách đọc nhanh nhất)
Mỗi detector có 2 LED: **Green** và **Red**.

| Trạng thái (ý nghĩa) | LED hiển thị |
|---|---|
| Bắt đầu lệnh (vừa bấm nút) / WAIT_ACK | Cả 2 OFF |
| CALIBRATING | Green blink 2Hz |
| SUCCESS | Green ON |
| FAIL (kết quả từ detector) | Red ON |
| TIMEOUT (ACK/CALIB) | Red blink 5Hz |
| CRC error (frame sai CRC) | Red ON (và gửi error lên PC) |

Gợi ý debug bằng mắt:
- **Green blink 2Hz mãi** → thường là detector không gửi frame 12 bytes đúng format.
- **Red blink 5Hz** → timeout (ACK hoặc calib).

---

## 4) Pin map (chân được code “hard-code” trong service/MSP)
### 4.1 Nút bấm
- Button1 (external calib): `PC10` (input pull-up, active-low)
- Button2 (internal calib): `PC11` (input pull-up, active-low)

### 4.2 LED
GPIOC output push-pull:
- Detector 0: Green `PC4`, Red `PC5`
- Detector 1: Green `PC8`, Red `PC9`
- Detector 2: Green `PC6`, Red `PC7`

### 4.3 UART tới detector (9600 8N1)
- Detector 0 = `USART1`: TX `PA9`, RX `PA10`
- Detector 1 = `USART2`: TX `PA2`, RX `PA3`
- Detector 2 = `USART3`: TX `PB10`, RX `PB11`

### 4.4 RS485 tới PC (115200 8N1)
- `LPUART1`: RX `PC0`, TX `PC1`
- RS485 DE (driver enable): `PC2`