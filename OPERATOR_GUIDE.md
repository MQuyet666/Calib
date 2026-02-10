# TÀI LIỆU BÀN GIAO & HƯỚNG DẪN SỬ DỤNG
## BÀN HIỆU CHUẨN MODULE SMOKE DETECTION

---

## 1. THÔNG TIN TÀI LIỆU

| Thông tin | Nội dung |
|-----------|----------|
| **Tên thiết bị** | Smoke Calibration Bench (Bàn Hiệu chuẩn Khói) |
| **Phiên bản** | V1.0 |
| **Ngày** | 09/02/2026 |
| **Đối tượng** | Operator / Test Engineer / Technician |
| **MCU** | STM32L431RCTx |
| **Số kênh** | 3 kênh độc lập |

---

## 2. GIỚI THIỆU

### 2.1 Mục đích
Thiết bị hiệu chuẩn tự động cho module cảm biến khói. Hỗ trợ 2 chế độ:
- **External Calibration:** Hiệu chuẩn trong môi trường sạch (baseline)
- **Internal Calibration:** Hiệu chuẩn trong môi trường có khói (threshold)

### 2.2 Tính năng chính
- Hiệu chuẩn đồng thời tối đa 3 module
- Mỗi module hoạt động độc lập
- Hiển thị kết quả trực quan qua LED
- Gửi log chi tiết qua RS485 (tùy chọn)
- Thời gian: 5-20 giây/module

---

## 3. AN TOÀN VẬN HÀNH

### 3.1 Cảnh báo quan trọng

**ĐIỆN ÁP:**
- Nguồn 24VDC, 2A. Không tháo dỡ khi đang cấp nguồn.
- Kiểm tra cáp nguồn trước khi sử dụng.

**KHÓI:**
- Khi chạy Internal Calib: đảm bảo thông gió tốt.
- Sử dụng nguồn khói chuẩn, không hít trực tiếp.

**MODULE:**
- Cầm nhẹ nhàng, tránh va đập.
- Lắp đúng hướng trước khi bật nguồn.

### 3.2 Không được phép

- Tháo module khi LED đang nhấp nháy (đang calib)
- Vận hành ngoài nhiệt độ 15-35°C
- Làm sạch bằng nước/dung môi
- Thay đổi tham số firmware

### 3.3 PPE khuyến nghị

- Găng tay ESD
- Khẩu trang (khi có khói)

---

## 4. TỔNG QUAN THIẾT BỊ

### 4.1 Thông số kỹ thuật

- **Số kênh:** 3 kênh độc lập
- **Chế độ:** External / Internal Calibration
- **Thời gian:** 5-20 giây/module
- **Giao tiếp:** UART 9600 (detector), RS485 115200 (PC)
- **Nguồn:** 24VDC, 2A
- **MCU:** STM32L431RCTx

### 4.2 Thành phần chính

```
[MẶT TRƯỚC]
┌─────────────────────────────────────┐
│  Det 0: [●]Green [●]Red             │
│  Det 1: [●]Green [●]Red             │
│  Det 2: [●]Green [●]Red             │
│                                     │
│  [Button 1]      [Button 2]         │
│   External        Internal          │
│                                     │
│  [Socket 0] [Socket 1] [Socket 2]  │
│  [  Buồng hiệu chuẩn - Nắp đậy  ]  │
└─────────────────────────────────────┘

[MẶT SAU]
[POWER 24V] [RS485: A,B,GND] [Debug UART]
```

### 4.3 Ý nghĩa LED

| Trạng thái LED | Ý nghĩa | Hành động tiếp theo |
|----------------|---------|---------------------|
| **Cả 2 LED tắt** | Module đang chờ phản hồi ACK từ detector | Chờ (~2 giây) |
| **Green nhấp nháy chậm (2Hz)** | Đang thực hiện hiệu chuẩn | Không tháo module, chờ kết quả |
| **Green sáng liên tục** | Hiệu chuẩn THÀNH CÔNG | Có thể tháo module |
| **Red sáng liên tục** | Hiệu chuẩn THẤT BẠI | Kiểm tra module, có thể calib lại |
| **Red nhấp nháy nhanh (5Hz)** | Lỗi timeout (không nhận được phản hồi) | Kiểm tra kết nối, khởi động lại |

**Lưu ý:** Mỗi detector hoạt động độc lập. Trạng thái LED của Detector 0 không ảnh hưởng đến Detector 1 hoặc 2.

---

## 5. PRE-OPERATION CHECKLIST (KIỂM TRA TRƯỚC VẬN HÀNH)

### 5.1 Checklist tình trạng thiết bị

Trước khi bắt đầu vận hành, thực hiện các bước kiểm tra sau:

**☐ Bước 1: Kiểm tra nguồn cung cấp**
- Nguồn 24VDC đã được kết nối chắc chắn
- Đèn báo nguồn (nếu có) sáng ổn định
- Không có tiếng kêu bất thường từ nguồn

**☐ Bước 2: Kiểm tra kết nối**
- Cáp RS485 đã kết nối đến PC (nếu cần giám sát)
- Không có dây bị đứt, bong tróc cách điện
- Các đầu nối chắc chắn, không lỏng lẻo

**☐ Bước 3: Kiểm tra socket module**
- Socket sạch sẽ, không có bụi bẩn hoặc mảnh vụn
- Chân tiếp xúc không bị gỉ, cong vênh
- Cơ chế khóa hoạt động tốt

**☐ Bước 4: Kiểm tra buồng hiệu chuẩn**
- Buồng sạch sẽ, không có cặn khói cũ
- Nắp đậy khít, không bị nứt vỡ
- Hệ thống phun khói hoạt động (test thử nếu cần)

**☐ Bước 5: Kiểm tra hoạt động LED**
- Bật nguồn, quan sát tất cả LED
- Ban đầu tất cả LED phải tắt (trạng thái IDLE)
- Nếu có LED sáng bất thường, khởi động lại thiết bị

### 5.2 Điều kiện môi trường làm việc

Thiết bị chỉ hoạt động chính xác trong điều kiện sau:

| Tham số | Yêu cầu | Cách kiểm tra |
|---------|---------|---------------|
| Nhiệt độ | 20°C - 30°C | Nhiệt kế điện tử |
| Độ ẩm | 40% - 70% RH | Ẩm kế |
| Thông gió | Tốt, không có khí ô nhiễm | Quan sát trực quan |
| Ánh sáng | Đủ để quan sát LED | Đèn chiếu sáng bàn làm việc |
| Nguồn điện | Ổn định, không nhảy pha | Đồng hồ đo điện |

**Lưu ý môi trường đặc biệt:**
- Nếu nhiệt độ phòng < 20°C: Cần khởi động thiết bị trước 10 phút để ổn định nhiệt
- Nếu độ ẩm > 70%: Có thể ảnh hưởng đến độ nhạy cảm biến khói
- Môi trường bụi bặm: Tăng tần suất vệ sinh buồng calib

### 5.3 Chuẩn bị module cần hiệu chuẩn

**Module phải đáp ứng:**
- Có firmware hỗ trợ hiệu chuẩn qua UART (xác nhận với R&D)
- Chân connector sạch, không bị oxy hóa
- Không có vết nứt, cháy xém trên PCB
- Đã qua kiểm tra chức năng cơ bản (nếu có)

**Số lượng module:**
- Có thể calib từ 1 đến 3 module cùng lúc
- Module có thể lắp vào bất cứ socket nào (0, 1, hoặc 2)
- Không bắt buộc phải lắp đầy 3 socket

### 5.4 Chuẩn bị công cụ hỗ trợ (tùy chọn)

- **PC với phần mềm giám sát:** Để theo dõi log RS485
- **Nguồn khói chuẩn:** Cho Internal Calibration (nếu hệ thống không tự động)
- **Form ghi nhận kết quả:** Để lưu lại serial number và kết quả hiệu chuẩn
- **Ẩm kế/Nhiệt kế:** Để monitoring môi trường

---

## 6. SETUP & CONNECTION (LÁP RÁP & KẾT NỐI)

### 6.1 Quy trình lắp module (DUT - Device Under Test)

**Bước 1: Xác định loại module và hướng lắp**
- Xác nhận đúng loại module smoke detection tương thích
- Quan sát hướng chân 1 trên module (thường đánh dấu hình chấm hoặc tam giác)
- Đối chiếu với hướng dẫn trên socket (ký hiệu tam giác hoặc nhãn "PIN 1")

**Bước 2: Đặt module vào socket**
- Cầm module ở hai cạnh bên (tránh chạm vào bề mặt cảm biến)
- Đặt module thẳng góc với socket, đảm bảo hướng chân 1 chính xác
- Ấn nhẹ nhàng xuống cho đến khi chân module chạm đế socket

**Lưu ý quan trọng:**
- KHÔNG ấn quá mạnh, có thể làm cong chân
- KIỂM TRA kỹ: tất cả các chân phải thẳng hàng và chui vào socket
- Nếu cảm thấy kháng lực bất thường, tháo ra và kiểm tra lại

**Bước 3: Khóa module (nếu có cơ chế khóa)**
- Xoay hoặc ấn cơ chế khóa để giữ chặt module
- Đảm bảo module không bị lung lay

**Bước 4: Kiểm tra lắp thành công**
- Quan sát LED của detector vừa lắp
- Ban đầu LED sẽ tắt (IDLE state)
- Nếu thấy LED red nhấp nháy ngay, có thể module bị lỗi hoặc lắp sai

### 6.2 Kết nối nguồn

**Bước 1: Kiểm tra nguồn**
- Nguồn 24VDC đã chuẩn bị
- Cực tính đúng: (+) → Đỏ, (-) → Đen / Xanh dương

**Bước 2: Cắm nguồn vào thiết bị**
- Cắm đầu nối nguồn vào jack POWER ở mặt sau thiết bị
- Đảm bảo kết nối chắc chắn

**Bước 3: Bật nguồn**
- Bật công tắc nguồn (nếu có)
- Quan sát:
  - Đèn nguồn sáng (nếu có)
  - Tất cả LED detector tắt (trạng thái IDLE)
  - Không có tiếng kêu bất thường

**Nếu có lỗi ngay khi bật nguồn:**
- Tắt nguồn ngay lập tức
- Kiểm tra cực tính nguồn
- Kiểm tra module có bị chập chưa
- Liên hệ kỹ sư hỗ trợ

### 6.3 Kết nối RS485 với PC (Tùy chọn - cho giám sát)

**Khi nào cần kết nối PC:**
- Muốn xem log chi tiết quá trình hiệu chuẩn
- Debug lỗi khi module không hoạt động đúng
- Lưu trữ dữ liệu hiệu chuẩn (serial number, threshold value)

**Sơ đồ kết nối:**
```
[Bàn Calib - RS485 Terminal]        [PC - USB to RS485 Converter]
         A ----------------------------- A (D+)
         B ----------------------------- B (D-)
       GND ----------------------------- GND
```

**Bước 1: Kết nối dây**
- Nối dây RS485 từ terminal block (A, B, GND) đến USB-RS485 converter
- Đảm bảo A nối A, B nối B (không đảo)

**Bước 2: Cài đặt phần mềm trên PC**
- Sử dụng Serial Terminal (PuTTY, Tera Term, RealTerm, hoặc tương tự)
- Cấu hình:
  - Baud rate: 115200
  - Data bits: 8
  - Parity: None
  - Stop bits: 1
  - Flow control: None

**Bước 3: Mở kết nối Serial**
- Chọn đúng COM port của USB-RS485 converter
- Mở kết nối
- Khởi động lại bàn calib (hoặc reset)
- Phải thấy thông báo: `System initialized. Ready for calibration.`

**Nếu không thấy thông báo:**
- Kiểm tra dây A, B có bị đảo
- Kiểm tra cấu hình COM port đúng chưa
- Kiểm tra driver USB-RS485 đã cài đặt

### 6.4 Xác nhận kết nối thành công

**Checklist xác nhận hệ thống sẵn sàng:**

☐ Nguồn 24VDC ổn định  
☐ Tất cả LED detector ở trạng thái tắt (IDLE)  
☐ Module đã được lắp chắc chắn vào socket  
☐ Nếu có RS485: Thấy message `System initialized` trên PC  
☐ Button 1 và Button 2 sẵn sàng bấm  
☐ Buồng hiệu chuẩn sạch sẽ, nắp đậy chưa đóng (đóng trước khi bấm button)  

**Nếu tất cả OK:** Thiết bị đã sẵn sàng vận hành, chuyển sang phần Operating Procedure.

---

## 7. OPERATING PROCEDURE (QUY TRÌNH VẬN HÀNH)

### 7.1 Tổng quan quy trình

Quy trình hiệu chuẩn gồm 6 bước chính:

```
[1. Khởi động] → [2. Ổn định] → [3. Thiết lập] → 
[4. Hiệu chuẩn] → [5. Kiểm tra kết quả] → [6. Kết thúc]
```

**Thời gian ước tính:**
- External Calibration: ~5-10 giây/module
- Internal Calibration: ~10-20 giây/module
- Tổng thời gian (bao gồm chuẩn bị): ~3-5 phút/lô (3 module)

### 7.2 Step 1: Khởi động bàn calib

**Hành động:**
- Bật nguồn thiết bị
- Đợi hệ thống khởi động (khoảng 2-3 giây)

**Quan sát:**
- Tất cả LED detector tắt → Hệ thống ở trạng thái IDLE (sẵn sàng)
- Nếu có PC kết nối: Thấy message `System initialized. Ready for calibration.`

**Khi LED không tắt:**
- Tắt nguồn, đợi 5 giây, bật lại
- Nếu vẫn còn LED sáng: Module có thể bị lỗi, tháo ra kiểm tra

**Thời gian:** 5-10 giây

### 7.3 Step 2: Ổn định môi trường

**Hành động:**
- Đợi thiết bị ổn định nhiệt độ (nếu môi trường lạnh)
- Kiểm tra buồng hiệu chuẩn sạch sẽ, không có khói cũ

**Đối với External Calibration (môi trường sạch):**
- Mở nắp buồng calib, để thông gió 1-2 phút
- Đảm bảo không có khói hoặc bụi trong buồng
- Đóng nắp buồng kín

**Đối với Internal Calibration (môi trường khói):**
- Chuẩn bị nguồn khói chuẩn (nếu hệ thống không tự động)
- Đảm bảo nguồn khói đủ để lấp đầy buồng
- Nắp buồng vẫn để mở (đóng sau khi phun khói)

**Quan sát:**
- Môi trường phòng ổn định (không có gió mạnh, nhiệt độ ổn)
- Tất cả module đã lắp chắc chắn

**Thời gian:** 1-3 phút

### 7.4 Step 3: Thiết lập tham số calib

**Xác định loại hiệu chuẩn cần thực hiện:**

**Option A: External Calibration (Button 1)**
- Mục đích: Đo ngưỡng phát hiện trong môi trường sạch (baseline)
- Điều kiện: Không có khói trong buồng calib
- Button: Bấm Button 1 (External)

**Option B: Internal Calibration (Button 2)**
- Mục đích: Đo ngưỡng phát hiện trong môi trường có khói
- Điều kiện: Phun khói vào buồng calib trước khi bấm
- Button: Bấm Button 2 (Internal)

**Chuẩn bị:**
- Đảm bảo nắp buồng calib đóng kín (hoặc sẽ đóng ngay sau khi phun khói)
- Tay đặt sẵn gần button cần bấm

**Thời gian:** 10-30 giây

### 7.5 Step 4: Thực hiện hiệu chuẩn

**Bước 4.1: Bấm button khởi động**
- Bấm Button 1 (External) hoặc Button 2 (Internal)
- Bấm một lần, không cần giữ

**Phản ứng ngay lập tức:**
- Tất cả LED của module đang IDLE sẽ **TẮT** trong 1-2 giây
- Lệnh hiệu chuẩn được gửi đến tất cả module cùng lúc

**Lưu ý:**
- Nếu chỉ lắp 1 module, chỉ có 1 kênh phản ứng (các kênh khác giữ nguyên trạng thái)
- Nếu có module đang trong quá trình calib, bấm button không ảnh hưởng đến module đó

**Bước 4.2: Đợi ACK từ module (2 giây)**
- Trong 2 giây đầu, module sẽ gửi tín hiệu ACK (0xA0) xác nhận đã nhận lệnh
- LED vẫn tắt trong quá trình chờ ACK

**Khi nhận được ACK:**
- LED **Green bắt đầu nhấp nháy chậm (2Hz)** → Trạng thái CALIBRATING
- Đây là dấu hiệu module đã bắt đầu tiến hành hiệu chuẩn

**Khi KHÔNG nhận được ACK (timeout 2s):**
- Hệ thống tự động gửi lại lệnh lần 2
- Nếu lần 2 vẫn không có ACK (thêm 2s nữa):
  - LED **Red nhấp nháy nhanh (5Hz)** → Lỗi ACK timeout
  - Nguyên nhân: Module không phản hồi, kết nối UART lỗi

**Bước 4.3: Đợi kết quả hiệu chuẩn (5-20 giây)**
- Module thực hiện hiệu chuẩn nội bộ
- LED Green tiếp tục nhấp nháy 2Hz
- **KHÔNG tháo module trong giai đoạn này**

**Quan sát:**
- Nếu có nhiều module, mỗi module có tốc độ hiệu chuẩn khác nhau
- Detector 0 có thể xong trước, Detector 1 vẫn đang calib → Hoàn toàn bình thường

**Timeout hiệu chuẩn (20 giây):**
- Nếu sau 20 giây module không gửi kết quả:
  - LED **Red nhấp nháy nhanh (5Hz)** → Lỗi Calib timeout
  - Nguyên nhân: Module bị treo, thuật toán calib lỗi

**Thời gian bước 4:** 5-25 giây (tùy tốc độ module)

### 7.6 Step 5: Kiểm tra kết quả

**Bước 5.1: Đọc LED indicator**

Sau khi module gửi kết quả về, LED sẽ chuyển sang một trong các trạng thái sau:

| Trạng thái LED | Kết quả | Ý nghĩa | Hành động |
|----------------|---------|---------|-----------|
| **Green ON** | SUCCESS | Hiệu chuẩn thành công | Module đạt, có thể tháo |
| **Red ON** | FAIL | Hiệu chuẩn thất bại | Kiểm tra module, calib lại |
| **Red blink 5Hz** | TIMEOUT | Không nhận kết quả | Kiểm tra kết nối, reset |

**Lưu ý:**
- Kết quả của mỗi module độc lập. Detector 0 SUCCESS không đảm bảo Detector 1 cũng SUCCESS
- Chỉ module có LED Green ON mới được coi là đạt yêu cầu

**Bước 5.2: Kiểm tra log trên PC (nếu có kết nối RS485)**

Ví dụ log thành công:
```
CMD 0x01: External calibration started
[Det 0] ACK received
[Det 0] Calibration SUCCESS - SN: 123456 - Threshold: 1024
```

Ví dụ log thất bại:
```
CMD 0x02: Internal calibration started
[Det 1] ACK received
[Det 1] Calibration FAIL - SN: 654321 - Threshold: 0
```

Ví dụ log timeout:
```
[Det 2] ACK timeout - no response from detector
```

**Bước 5.3: Ghi nhận kết quả**

Điền vào form ghi nhận:
- Serial Number module (đọc từ log RS485 hoặc dán trên module)
- Loại hiệu chuẩn: External / Internal
- Kết quả: PASS / FAIL
- Giá trị Threshold (nếu có log RS485)
- Thời gian hiệu chuẩn
- Tên người thực hiện

**Thời gian bước 5:** 1-2 phút

### 7.7 Step 6: Kết thúc & tháo DUT

**Bước 6.1: Xác nhận đã ghi nhận kết quả**
- Đảm bảo tất cả module có kết quả đã được ghi vào form
- Kiểm tra lại trạng thái LED lần cuối

**Bước 6.2: Tháo module**
- Mở khóa socket (nếu có)
- Dùng hai tay cầm hai bên module, nhấc thẳng lên
- **KHÔNG kéo xiên hoặc lắc mạnh**

**Bước 6.3: Phân loại module**
- Module PASS (LED Green ON): Cho vào khay đạt yêu cầu
- Module FAIL (LED Red ON/blink): Cho vào khay không đạt, chuyển kiểm tra lại

**Bước 6.4: Chuẩn bị cho lần chạy tiếp theo**
- Làm sạch socket (nếu cần)
- Kiểm tra buồng calib (xả khói nếu làm Internal Calib)
- Để hệ thống ổn định 10-20 giây trước khi lắp module mới

**Lưu ý khi tháo module:**
- Module vừa hiệu chuẩn có thể hơi nóng (nếu chạy lâu), cầm cẩn thận
- Không chạm vào bề mặt cảm biến khói
- Đặt module vào khay chống tĩnh điện (ESD tray)

**Thời gian bước 6:** 1-2 phút

---

## 8. CALIBRATION MODES (CHẾ ĐỘ HIỆU CHUẨN)

### 8.1 External Calibration (Hiệu chuẩn môi trường sạch)

**Mục đích:**
Đo và thiết lập ngưỡng baseline (giá trị nền) của cảm biến trong điều kiện không có khói.

**Nguyên lý:**
Module sẽ đo tín hiệu quang điện trong môi trường sạch và lưu giá trị này làm ngưỡng tham chiếu. Khi hoạt động thực tế, nếu tín hiệu vượt quá ngưỡng này một lượng xác định, sẽ kích hoạt báo động khói.

**Điều kiện môi trường:**
- Không có khói, bụi trong buồng calib
- Buồng calib phải **kín** để tránh ánh sáng ngoài
- Nhiệt độ ổn định 20-30°C
- Độ ẩm 40-70% RH

**Quy trình:**
1. Làm sạch buồng calib
2. Lắp module vào socket
3. Đóng nắp buồng kín
4. Đợi 30 giây để ổn định
5. Bấm **Button 1 (External Calibration)**
6. Đợi LED Green ON (thành công) hoặc Red (thất bại)
7. Tháo module

**Thời gian:** ~5-10 giây (sau khi bấm button)

**Khi nào cần thực hiện:**
- Module mới sản xuất lần đầu
- Sau khi thay thế cảm biến quang điện
- Định kỳ 6 tháng (theo yêu cầu QC)
- Khi module báo lỗi baseline không hợp lệ

**Tiêu chuẩn PASS:**
- LED Green ON
- Log RS485 hiển thị: `Calibration SUCCESS`
- Giá trị threshold nằm trong khoảng cho phép (xem phần 9.3)

### 8.2 Internal Calibration (Hiệu chuẩn môi trường khói)

**Mục đích:**
Đo và thiết lập ngưỡng kích hoạt báo động của cảm biến trong điều kiện có khói chuẩn.

**Nguyên lý:**
Module sẽ đo tín hiệu quang điện trong môi trường khói với nồng độ chuẩn và lưu giá trị này làm ngưỡng kích hoạt. Khi hoạt động thực tế, nếu tín hiệu đạt đến ngưỡng này, sẽ kích hoạt báo động.

**Điều kiện môi trường:**
- Phun khói chuẩn vào buồng calib đến nồng độ quy định
- Buồng calib phải **kín** để giữ nồng độ khói ổn định
- Nhiệt độ ổn định 20-30°C
- Loại khói: Khói nhang, khói chuẩn UL268 hoặc theo spec sản phẩm

**Quy trình:**
1. Làm sạch buồng calib (nếu có cặn khói cũ)
2. Lắp module vào socket
3. Phun khói vào buồng đến nồng độ chuẩn (quan sát qua cửa sổ hoặc cảm biến khói tham chiếu)
4. Đóng nắp buồng kín ngay lập tức
5. Bấm **Button 2 (Internal Calibration)** trong vòng 5 giây
6. Đợi LED Green ON (thành công) hoặc Red (thất bại)
7. Mở nắp, xả khói ra ngoài
8. Tháo module

**Thời gian:** ~10-20 giây (sau khi bấm button)

**Khi nào cần thực hiện:**
- Module mới sản xuất lần đầu (sau External Calib)
- Sau khi thay đổi thuật toán phát hiện khói
- Khi cần verify độ nhạy của cảm biến
- Theo yêu cầu kiểm tra định kỳ

**Tiêu chuẩn PASS:**
- LED Green ON
- Log RS485 hiển thị: `Calibration SUCCESS`
- Giá trị threshold cao hơn External Calib (xem phần 9.3)

**Lưu ý đặc biệt:**
- Nồng độ khói phải ổn định trong suốt quá trình calib (10-20s)
- Nếu khói quá loãng hoặc quá đặc, kết quả sẽ không chính xác
- Sau Internal Calib, cần vệ sinh buồng để tránh ảnh hưởng lần hiệu chuẩn sau

### 8.3 Re-Calibration (Hiệu chuẩn lại)

**Khi nào cần hiệu chuẩn lại:**
- Kết quả lần đầu FAIL (LED Red ON)
- Timeout xảy ra (LED Red blink 5Hz)
- Giá trị threshold nằm ngoài khoảng cho phép
- Nghi ngờ kết quả không chính xác

**Quy trình Re-Calibration:**
1. Tháo module ra khỏi socket
2. Kiểm tra:
   - Chân connector có bị cong, gỉ không
   - Bề mặt cảm biến có bụi, vết bẩn không
   - Socket có tiếp xúc tốt không
3. Làm sạch (nếu cần)
4. Lắp lại module
5. Thực hiện lại quy trình hiệu chuẩn từ đầu

**Số lần Re-Calib tối đa:**
- Nếu sau **3 lần** vẫn FAIL: Module có vấn đề nghiêm trọng, chuyển phân tích lỗi
- Không nên re-calib liên tục mà không kiểm tra nguyên nhân

### 8.4 Verification (Kiểm tra xác nhận - Tùy chọn)

**Mục đích:**
Kiểm tra lại module đã được hiệu chuẩn để xác nhận ngưỡng vẫn chính xác.

**Khi nào thực hiện:**
- Sau khi module đã qua External + Internal Calib
- Kiểm tra định kỳ (hàng tháng/quý)
- Trước khi lắp vào sản phẩm cuối

**Quy trình:**
- Giống như quy trình hiệu chuẩn bình thường
- Kết quả SUCCESS → Module vẫn tốt
- Kết quả FAIL → Module bị lệch ngưỡng, cần re-calib

---

## 9. PARAMETER SETTING GUIDE (HƯỚNG DẪN THAM SỐ)

### 9.1 Các tham số hệ thống

Bàn hiệu chuẩn có các tham số hệ thống được cài đặt sẵn, **người vận hành không cần thay đổi**:

| Tham số | Giá trị | Mô tả |
|---------|---------|-------|
| **ACK_TIMEOUT** | 2000 ms | Thời gian chờ module phản hồi ACK |
| **CALIB_TIMEOUT** | 20000 ms | Thời gian tối đa cho quá trình hiệu chuẩn |
| **Retry Count** | 1 lần | Số lần gửi lại lệnh khi không nhận được ACK |
| **UART Baud Rate (Detector)** | 9600 | Tốc độ truyền UART với module |
| **RS485 Baud Rate (PC)** | 115200 | Tốc độ truyền RS485 lên PC |

**Lưu ý:** Các tham số này được lập trình trong firmware, không thể thay đổi bằng cách vận hành thông thường.

### 9.2 Các tham số người dùng không cần nhập

Hệ thống hoạt động tự động, **KHÔNG YÊU CẦU** người vận hành nhập tham số thủ công:
- Loại hiệu chuẩn: Chọn bằng cách bấm Button 1 hoặc Button 2
- Detector ID: Tự động nhận dạng module nào đang lắp
- Serial Number: Module tự gửi về trong frame kết quả
- Threshold Value: Module tự tính toán và gửi về

**Ưu điểm:** Giảm thiểu lỗi người dùng, tăng tốc độ vận hành.

### 9.3 Khoảng giá trị Threshold hợp lệ (Tham khảo)

**Lưu ý:** Các giá trị dưới đây chỉ mang tính tham khảo. Giá trị thực tế phụ thuộc vào thiết kế module và yêu cầu sản phẩm. **Cần xác nhận với R&D trước khi sử dụng.**

| Loại Calibration | Khoảng Threshold hợp lệ | Ý nghĩa |
|------------------|-------------------------|---------|
| **External (môi trường sạch)** | 500 - 1500 | Giá trị baseline, thường thấp |
| **Internal (môi trường khói)** | 1500 - 4000 | Giá trị kích hoạt, cao hơn baseline |

**Cách kiểm tra:**
- Xem giá trị Threshold trong log RS485
- Nếu giá trị nằm ngoài khoảng trên:
  - Kiểm tra lại môi trường hiệu chuẩn
  - Kiểm tra module có lỗi phần cứng
  - Re-calib

**Ví dụ đánh giá:**
```
[Det 0] Calibration SUCCESS - SN: 123456 - Threshold: 1024
→ External Calib, giá trị 1024 → Nằm trong khoảng 500-1500 → OK

[Det 1] Calibration SUCCESS - SN: 654321 - Threshold: 2800
→ Internal Calib, giá trị 2800 → Nằm trong khoảng 1500-4000 → OK

[Det 2] Calibration SUCCESS - SN: 789012 - Threshold: 250
→ External Calib, giá trị 250 → Thấp hơn 500 → NG, cần kiểm tra
```

### 9.4 Lỗi thường gặp khi tham số không hợp lệ

| Triệu chứng | Nguyên nhân có thể | Cách xử lý |
|-------------|-------------------|------------|
| Threshold quá thấp (< 500) | Module hỏng cảm biến quang, bụi bẩn | Làm sạch cảm biến, re-calib |
| Threshold quá cao (> 4000) | Ánh sáng ngoài lọt vào, khói quá đặc | Kiểm tra buồng kín, nồng độ khói |
| External ≈ Internal | Môi trường không đúng, khói không đủ | Kiểm tra lại điều kiện môi trường |
| Threshold = 0 | Module không thực hiện calib, firmware lỗi | Kiểm tra firmware, liên hệ R&D |

---

## 10. RESULT INTERPRETATION (ĐÁNH GIÁ KẾT QUẢ)

### 10.1 Cách đọc kết quả từ LED

**Bảng tóm tắt:**

| Trạng thái LED | Kết quả | Hành động tiếp theo |
|----------------|---------|---------------------|
| **Green ON, Red OFF** | PASS - Hiệu chuẩn thành công | ✓ Module đạt, cho qua công đoạn tiếp theo |
| **Red ON, Green OFF** | FAIL - Hiệu chuẩn thất bại | ✗ Module không đạt, kiểm tra lại hoặc loại bỏ |
| **Red blink 5Hz** | TIMEOUT - Không nhận phản hồi | ✗ Lỗi giao tiếp, kiểm tra kết nối, re-calib |
| **Green blink 2Hz (mãi)** | PROCESS - Đang calib | ⏳ Đợi thêm, nếu quá 25s chưa xong → có vấn đề |
| **Cả 2 OFF** | IDLE hoặc đang chờ ACK | ⏳ Chờ 2-3 giây, nếu không chuyển trạng thái → lỗi |

### 10.2 Tiêu chí PASS / FAIL

**Module được coi là PASS khi:**
- LED Green ON sau khi kết thúc hiệu chuẩn
- Log RS485 hiển thị: `Calibration SUCCESS`
- Giá trị Threshold nằm trong khoảng cho phép (nếu có yêu cầu kiểm tra)
- Thời gian hoàn thành < 20 giây

**Module được coi là FAIL khi:**
- LED Red ON → Module tự báo hiệu chuẩn thất bại
- LED Red blink 5Hz → Timeout (ACK hoặc Calib)
- Log RS485 hiển thị: `Calibration FAIL` hoặc `Timeout`
- Giá trị Threshold = 0 hoặc nằm ngoài khoảng cho phép

**Trường hợp đặc biệt:**
- **CRC Error:** Log hiển thị `CRC error`, LED Red ON → Dữ liệu truyền bị lỗi
  - Nguyên nhân: Nhiễu UART, module gửi frame sai format
  - Xử lý: Re-calib, kiểm tra kết nối UART

### 10.3 Đánh giá kết quả từ log RS485 (Nếu có)

**Log SUCCESS (ví dụ):**
```
CMD 0x01: External calibration started
[Det 0] ACK received
[Det 0] Calibration SUCCESS - SN: 123456 - Threshold: 1024
```
**Phân tích:**
- `CMD 0x01`: Lệnh External Calib đã gửi đi
- `[Det 0] ACK received`: Detector 0 đã phản hồi ACK
- `SUCCESS`: Module hoàn thành hiệu chuẩn thành công
- `SN: 123456`: Serial Number của module
- `Threshold: 1024`: Ngưỡng hiệu chuẩn được lưu vào module

→ **Kết luận: Module PASS**

**Log FAIL (ví dụ):**
```
CMD 0x02: Internal calibration started
[Det 1] ACK received
[Det 1] Calibration FAIL - SN: 654321 - Threshold: 0
```
**Phân tích:**
- Module đã nhận lệnh và phản hồi ACK
- Nhưng kết quả hiệu chuẩn thất bại
- Threshold = 0 → Module không tính toán được giá trị

→ **Kết luận: Module FAIL** - Cần kiểm tra:
  - Môi trường hiệu chuẩn (khói có đủ không?)
  - Module có lỗi cảm biến không?
  - Firmware có vấn đề không?

**Log TIMEOUT (ví dụ):**
```
CMD 0x01: External calibration started
[Det 2] ACK timeout - no response from detector
```
**Phân tích:**
- Lệnh đã gửi đi
- Sau 2 lần retry (tổng 4 giây), module không phản hồi ACK

→ **Kết luận: Module FAIL / Lỗi giao tiếp** - Cần kiểm tra:
  - Module có được lắp đúng không?
  - UART có kết nối tốt không?
  - Module có nguồn không?

### 10.4 Các trường hợp cần hiệu chuẩn lại

**Bắt buộc phải re-calib:**
- Kết quả FAIL hoặc TIMEOUT lần đầu
- Giá trị Threshold = 0 hoặc quá thấp/cao bất thường
- CRC Error xuất hiện

**Nên re-calib (tùy chọn):**
- Kết quả PASS nhưng Threshold nằm gần biên giới hạn
- Module có biểu hiện bất thường trước đó (LED nhấp nháy lạ)
- Cần verify lại kết quả (QC yêu cầu)

**Không cần re-calib:**
- Kết quả PASS, Threshold nằm giữa khoảng cho phép
- Không có cảnh báo lỗi nào

**Giới hạn re-calib:**
- Tối đa 3 lần re-calib cho cùng 1 module
- Nếu lần thứ 3 vẫn FAIL → Loại bỏ module, chuyển phân tích lỗi

---

## 11. TROUBLESHOOTING GUIDE (XỬ LÝ LỖI)

### 11.1 Lỗi LED không phản ứng sau khi bấm button

**Triệu chứng:**
- Bấm Button 1 hoặc Button 2
- Tất cả LED vẫn tắt, không có phản ứng

**Nguyên nhân có thể:**
- Không có module nào ở trạng thái IDLE (tất cả đang bận)
- Button bị lỗi, không gửi được tín hiệu
- Firmware bị treo

**Cách xử lý:**
1. Kiểm tra xem có module nào đang ở trạng thái IDLE (LED tắt) không
2. Nếu tất cả module đang calib (LED Green blink) → Đợi xong rồi bấm lại
3. Nếu vẫn không phản ứng → Reset thiết bị (tắt nguồn 5s, bật lại)
4. Nếu vẫn lỗi → Liên hệ kỹ sư bảo trì

### 11.2 Lỗi LED Green nhấp nháy mãi, không dừng

**Triệu chứng:**
- LED Green nhấp nháy 2Hz liên tục > 25 giây
- Không chuyển sang Green ON hoặc Red

**Nguyên nhân có thể:**
- Module không gửi frame kết quả 12 bytes
- Frame bị gửi sai format, MCU không nhận dạng được
- Module bị treo trong quá trình calib

**Cách xử lý:**
1. Đợi thêm 5-10 giây (có thể module calib chậm)
2. Nếu quá 30 giây vẫn blink → Hệ thống sẽ tự động timeout → LED Red blink 5Hz
3. Tháo module ra, kiểm tra:
   - Firmware module có phiên bản mới nhất không?
   - Module có bị lỗi phần cứng không?
4. Lắp lại và re-calib
5. Nếu vẫn lỗi → Báo R&D kiểm tra module

### 11.3 Lỗi LED Red nhấp nháy nhanh (5Hz) - Timeout

**Triệu chứng:**
- LED Red nhấp nháy rất nhanh (5 lần/giây)
- Log RS485 hiển thị `Timeout`

**Nguyên nhân có thể:**

**Lỗi ACK timeout (2s):**
- Module không phản hồi ACK
- Kết nối UART bị lỗi
- Module không có nguồn hoặc đang reset

**Lỗi Calib timeout (20s):**
- Module nhận lệnh nhưng không gửi kết quả
- Module bị treo trong quá trình calib
- Frame kết quả bị mất trên đường truyền

**Cách xử lý:**
1. **Kiểm tra kết nối:**
   - Tháo module ra, kiểm tra chân connector
   - Làm sạch socket nếu có oxy hóa
   - Lắp lại module, đảm bảo chắc chắn

2. **Kiểm tra nguồn:**
   - Đo điện áp nguồn tại socket (phải có 3.3V hoặc 5V tùy thiết kế)
   - Nếu không có nguồn → Kiểm tra mạch nguồn

3. **Re-calib:**
   - Lắp lại module
   - Thực hiện calib lại từ đầu

4. **Nếu vẫn lỗi sau 2 lần:**
   - Module có thể bị lỗi phần cứng hoặc firmware
   - Chuyển module sang phân tích lỗi
   - Thay module khác thử nghiệm

### 11.4 Lỗi LED Red sáng liên tục - FAIL

**Triệu chứng:**
- Sau quá trình calib, LED Red ON (không nhấp nháy)
- Log RS485 hiển thị `Calibration FAIL`

**Nguyên nhân có thể:**
- Module tự phát hiện hiệu chuẩn không đạt tiêu chuẩn
- Threshold nằm ngoài khoảng cho phép (quá cao/thấp)
- Cảm biến quang bị lỗi hoặc bẩn
- Môi trường hiệu chuẩn không đúng

**Cách xử lý:**

**1. Kiểm tra môi trường:**
- **External Calib FAIL:**
  - Buồng calib có sạch không? (không có khói cũ)
  - Nắp có kín không? (ánh sáng ngoài có lọt vào không?)
  - Thử làm sạch buồng, calib lại

- **Internal Calib FAIL:**
  - Khói có đủ đậm đặc không? (quan sát qua cửa sổ)
  - Khói có phân bố đều không?
  - Thử tăng/giảm lượng khói, calib lại

**2. Kiểm tra module:**
- Làm sạch bề mặt cảm biến quang bằng khí nén (không dùng vải)
- Kiểm tra cảm biến có bị mờ, xước không
- Thử module trên socket khác (để loại trừ lỗi socket)

**3. Re-calib:**
- Sau khi xử lý, calib lại tối đa 2 lần
- Nếu vẫn FAIL → Module có vấn đề, loại bỏ

**4. Kiểm tra Threshold value (nếu có log RS485):**
- Nếu Threshold = 0 → Module không tính được
- Nếu Threshold quá thấp (< 500) → Cảm biến yếu
- Nếu Threshold quá cao (> 4000) → Môi trường không đúng

### 11.5 Lỗi CRC Error

**Triệu chứng:**
- Log RS485 hiển thị `CRC error`
- LED Red ON

**Nguyên nhân:**
- Frame 12 bytes từ module có CRC sai
- Dữ liệu bị nhiễu trên đường truyền UART
- Module gửi sai format frame

**Cách xử lý:**
1. Re-calib (có thể là nhiễu ngẫu nhiên)
2. Kiểm tra cáp UART, kết nối (nếu dùng cáp nối dài)
3. Kiểm tra nguồn ổn định (nhiễu nguồn có thể gây lỗi UART)
4. Nếu lỗi lặp lại nhiều lần → Module có thể gửi sai frame → Báo R&D

### 11.6 Lỗi không có log RS485 trên PC

**Triệu chứng:**
- Bàn calib hoạt động bình thường (LED phản ứng)
- Nhưng PC không nhận được log

**Nguyên nhân:**
- Cáp RS485 chưa kết nối hoặc kết nối sai
- Cấu hình COM port trên PC sai
- Dây A, B bị đảo ngược

**Cách xử lý:**
1. Kiểm tra đèn LED trên USB-RS485 converter (phải sáng)
2. Kiểm tra Device Manager → COM port có xuất hiện không?
3. Kiểm tra cấu hình Serial Terminal:
   - Baud: 115200
   - Data: 8 bit
   - Parity: None
   - Stop: 1
4. Đảo dấu A và B, thử lại
5. Reset bàn calib, xem có message `System initialized` không

### 11.7 Lỗi nhiều module cùng FAIL

**Triệu chứng:**
- Lắp 3 module cùng lúc
- Cả 3 LED đều Red ON hoặc Red blink

**Nguyên nhân có thể:**
- Môi trường hiệu chuẩn không đúng (ảnh hưởng hết các module)
- Buồng calib có vấn đề (không kín, khói phân bố không đều)
- Nguồn khói không đúng chuẩn
- Lô module có lỗi chung (chất lượng sản xuất)

**Cách xử lý:**
1. Kiểm tra lại buồng calib
2. Thử calib từng module riêng lẻ
3. Thử calib module đã biết OK trước đó (để verify bàn calib còn hoạt động tốt)
4. Nếu module đã OK vẫn calib được → Lô module mới có vấn đề
5. Nếu module đã OK cũng FAIL → Bàn calib có vấn đề → Liên hệ bảo trì

### 11.8 Bảng tóm tắt lỗi & xử lý nhanh

| Lỗi | Triệu chứng | Xử lý nhanh |
|-----|-------------|-------------|
| **Không phản ứng** | Bấm button, LED không đổi | Reset thiết bị |
| **Green blink mãi** | > 30s vẫn blink | Đợi timeout → re-calib |
| **Red blink 5Hz** | Nhấp nháy nhanh | Kiểm tra kết nối → re-calib |
| **Red ON** | Sáng liên tục | Kiểm tra môi trường → re-calib |
| **CRC Error** | Log báo CRC | Re-calib 1 lần |
| **No RS485 log** | PC không nhận | Kiểm tra cáp RS485 |
| **Nhiều module FAIL** | Cả lô không đạt | Kiểm tra buồng calib |

---

## 12. SHUTDOWN & STORAGE (TẮT THIẾT BỊ & BẢO QUẢN)

### 12.1 Trình tự tắt thiết bị sau ca làm việc

**Bước 1: Đảm bảo không còn module đang hiệu chuẩn**
- Kiểm tra tất cả LED: phải ở trạng thái ON hoặc OFF (không blink)
- Nếu có LED blink → Đợi quá trình calib hoàn tất
- Không tắt nguồn khi module đang calib (có thể làm hỏng firmware module)

**Bước 2: Tháo tất cả module**
- Tháo từng module ra khỏi socket
- Đặt module vào khay ESD, đóng nắp

**Bước 3: Làm sạch buồng hiệu chuẩn**
- Mở nắp buồng calib
- Dùng khí nén thổi sạch bụi, cặn khói (nếu có)
- Không dùng nước, dung môi hóa học
- Để nắp mở trong 5-10 phút cho thông gió

**Bước 4: Đóng nắp buồng calib**
- Đóng nắp kín để tránh bụi bẩn tích tụ

**Bước 5: Tắt nguồn**
- Tắt công tắc nguồn (nếu có)
- Rút phích cắm nguồn 24VDC
- Rút cáp RS485 (nếu đã kết nối PC)

**Bước 6: Ghi nhận**
- Ghi vào sổ vận hành:
  - Số lượng module đã calib
  - Số module PASS / FAIL
  - Thời gian làm việc
  - Tình trạng thiết bị (normal / có lỗi)

### 12.2 Bảo quản thiết bị

**Môi trường bảo quản:**
- Nhiệt độ: 10°C - 40°C
- Độ ẩm: < 80% RH (không ngưng tụ)
- Tránh ánh nắng trực tiếp
- Tránh bụi bặm, hóa chất ăn mòn

**Che phủ:**
- Đậy nắp chống bụi khi không sử dụng
- Không để vật nặng đè lên thiết bị

**Nguồn điện:**
- Rút phích cắm nguồn khi không sử dụng lâu (> 1 ngày)
- Tránh để thiết bị cắm nguồn liên tục khi không dùng

### 12.3 Vệ sinh sau khi sử dụng

**Hằng ngày (sau mỗi ca):**
- Thổi sạch bụi trong buồng calib bằng khí nén
- Lau sạch bề mặt panel điều khiển bằng khăn khô

**Hằng tuần:**
- Kiểm tra socket, làm sạch nếu có oxy hóa
- Kiểm tra cáp nguồn, cáp RS485 có bị mài mòn

**Lưu ý:**
- **KHÔNG** dùng nước, cồn, dung môi để lau mạch điện
- **KHÔNG** dùng vải ẩm để lau buồng calib (gây ẩm ướt)
- **CHỈ DÙNG** khí nén hoặc khăn sạch, khô

---

## 13. MAINTENANCE & PERIODIC CHECK (BẢO TRÌ & KIỂM TRA ĐỊNH KỲ)

### 13.1 Bảo trì cơ bản cho người vận hành

**Mỗi ngày:**
- Vệ sinh buồng calib (khí nén)
- Quan sát LED, button có hoạt động bình thường

**Mỗi tuần:**
- Làm sạch socket bằng bàn chải lông mềm
- Kiểm tra cáp nguồn, cáp RS485

**Mỗi tháng:**
- Kiểm tra cơ chế khóa socket (còn chắc chắn không)
- Kiểm tra nắp buồng calib (còn kín không)
- Thổi bụi toàn bộ thiết bị

### 13.2 Khi nào cần gọi kỹ sư bảo trì

**Gọi ngay lập tức khi:**
- Thiết bị bị chập điện, có mùi cháy
- Nguồn không hoạt động, không có điện
- Tất cả kênh đều không hoạt động (LED không sáng)
- Button bị hỏng, không phản hồi
- Buồng calib bị vỡ, nứt

**Gọi khi có thời gian:**
- Tỷ lệ FAIL tăng cao bất thường (> 20% module)
- LED nhấp nháy bất thường (không theo pattern quen thuộc)
- RS485 không kết nối được dù đã thử nhiều cách
- Module đã biết OK nhưng calib lại FAIL

### 13.3 Kiểm tra định kỳ (Preventive Maintenance)

**Mỗi 3 tháng:**
- Kiểm tra hiệu chuẩn bàn calib bằng module chuẩn (Golden Sample)
- Làm sạch sâu buồng calib, kiểm tra hệ thống phun khói (nếu có)
- Kiểm tra chất lượng kết nối UART (test loopback nếu có chức năng)

**Mỗi 6 tháng:**
- Kiểm tra tổng thể hệ thống bởi kỹ sư bảo trì
- Cập nhật firmware nếu có phiên bản mới
- Thay thế các linh kiện tiêu hao (nếu có)

**Mỗi năm:**
- Hiệu chuẩn lại thiết bị đo (nếu có cảm biến tham chiếu)
- Kiểm tra an toàn điện
- Đánh giá tổng thể và lập kế hoạch nâng cấp (nếu cần)

### 13.4 Lưu trữ hồ sơ bảo trì

**Thông tin cần ghi nhận:**
- Ngày bảo trì
- Người thực hiện
- Nội dung bảo trì (vệ sinh, sửa chữa, thay thế)
- Tình trạng thiết bị (OK / Có lỗi)
- Phụ tùng thay thế (nếu có)

**Mục đích:**
- Theo dõi lịch sử bảo trì
- Dự đoán thời điểm thay thế linh kiện
- Đảm bảo đáp ứng yêu cầu ISO, IATF (nếu có)

---

## 14. LIMITATIONS & NOTES (GIỚI HẠN VÀ LƯU Ý)

### 14.1 Giới hạn kỹ thuật

**Số lượng module:**
- Tối đa: 3 module cùng lúc
- Không hỗ trợ mở rộng thêm kênh mà không thay đổi phần cứng

**Loại module hỗ trợ:**
- Chỉ hỗ trợ module có firmware tương thích giao tiếp UART 9600 baud
- Không hỗ trợ module giao tiếp I2C, SPI hoặc giao thức khác
- Module phải tuân thủ format frame 12 bytes quy định

**Thời gian hiệu chuẩn:**
- Tối thiểu: ~5 giây/module
- Tối đa: 20 giây/module (quá 20s sẽ timeout)
- Không thể thay đổi timeout bằng cách vận hành thông thường

**Môi trường làm việc:**
- Nhiệt độ: 20-30°C (hoạt động tốt nhất)
- Độ ẩm: 40-70% RH
- Ngoài phạm vi này, độ chính xác giảm, không khuyến nghị sử dụng

### 14.2 Những điều không nên làm

**Về vận hành:**
- KHÔNG tháo module khi LED Green đang blink (đang calib)
- KHÔNG bấm button liên tục nhiều lần (gây quá tải event queue)
- KHÔNG lắp module sai hướng (có thể chập mạch)
- KHÔNG sử dụng module không phải từ nguồn chính thống

**Về môi trường:**
- KHÔNG sử dụng trong môi trường bụi nặng, ẩm ướt
- KHÔNG để ánh nắng chiếu trực tiếp lên thiết bị
- KHÔNG đặt gần nguồn nhiệt (lò, máy sưởi)
- KHÔNG để thiết bị tiếp xúc với nước hoặc hóa chất

**Về bảo trì:**
- KHÔNG tự ý tháo rời vỏ thiết bị khi chưa được đào tạo
- KHÔNG sử dụng nước, dung môi để vệ sinh mạch điện
- KHÔNG tự thay đổi tham số hệ thống trong firmware

### 14.3 Trường hợp không nên sử dụng bàn calib

**Khi thiết bị có lỗi:**
- LED hiển thị bất thường (nhấp nháy không theo pattern)
- Có mùi cháy, khét
- Nguồn điện không ổn định
- Button không phản hồi

→ **Dừng sử dụng, liên hệ bảo trì ngay**

**Khi môi trường không đạt:**
- Nhiệt độ < 15°C hoặc > 35°C
- Độ ẩm > 80% RH
- Môi trường có khói, bụi nặng (ảnh hưởng đến kết quả)

→ **Dừng hiệu chuẩn, chờ môi trường cải thiện**

**Khi module không rõ nguồn gốc:**
- Module không có nhãn Serial Number
- Module nghi ngờ đã qua sửa chữa, thay thế linh kiện
- Module không có tài liệu kỹ thuật

→ **Không nên calib, báo QC/R&D xác nhận**

### 14.4 Lưu ý đặc biệt

**Về an toàn:**
- Thiết bị có chứa vi mạch điều khiển nhạy cảm. Tránh va đập mạnh.
- Khi vận hành Internal Calib, đảm bảo thông gió tốt (tránh hít khói).
- Không để trẻ em hoặc người không được đào tạo tiếp cận thiết bị.

**Về độ chính xác:**
- Độ chính xác hiệu chuẩn phụ thuộc vào:
  - Chất lượng module
  - Môi trường vận hành
  - Tình trạng bảo trì thiết bị
- Khuyến nghị kiểm tra lại bằng Golden Sample mỗi tháng.

**Về lưu trữ dữ liệu:**
- Bàn calib KHÔNG lưu trữ dữ liệu hiệu chuẩn dài hạn
- Nếu cần lưu trữ, phải kết nối PC qua RS485 và lưu log
- Khuyến nghị ghi nhận serial number và kết quả vào form giấy hoặc hệ thống quản lý

---

## 15. HANDOVER CHECKLIST (DANH SÁCH BÀN GIAO)

### 15.1 Checklist thiết bị

| STT | Hạng mục | Trạng thái | Ghi chú |
|-----|----------|-----------|---------|
| 1 | **Thiết bị chính - Bàn Hiệu chuẩn Khói** | ☐ Đã bàn giao | Serial Number: _______ |
| 2 | **Nguồn cung cấp 24VDC, 2A** | ☐ Đã bàn giao | Kèm dây nguồn |
| 3 | **Cáp RS485** | ☐ Đã bàn giao | Chiều dài: _______ m |
| 4 | **USB to RS485 Converter** | ☐ Đã bàn giao | Kèm driver CD |
| 5 | **Golden Sample (Module chuẩn)** | ☐ Đã bàn giao | SN: _______ |
| 6 | **Nguồn khói chuẩn (nếu có)** | ☐ Đã bàn giao | Loại: _______ |
| 7 | **Khay ESD để module** | ☐ Đã bàn giao | Số lượng: _______ |

### 15.2 Checklist tài liệu

| STT | Tài liệu | Trạng thái | Ghi chú |
|-----|----------|-----------|---------|
| 1 | **Tài liệu bàn giao & Hướng dẫn vận hành** (file này) | ☐ Đã bàn giao | Bản in + file PDF |
| 2 | **System Design Document** | ☐ Đã bàn giao | Dành cho kỹ sư |
| 3 | **Build Instructions** | ☐ Đã bàn giao | Dành cho FW developer |
| 4 | **Sơ đồ mạch điện (Schematic)** | ☐ Đã bàn giao | File PDF/Altium |
| 5 | **Form ghi nhận kết quả hiệu chuẩn** | ☐ Đã bàn giao | Template Excel/Word |
| 6 | **Danh sách linh kiện thay thế** | ☐ Đã bàn giao | Spare parts list |
| 7 | **Firmware (file .hex/.bin)** | ☐ Đã bàn giao | Phiên bản: _______ |

### 15.3 Checklist đào tạo

| STT | Nội dung đào tạo | Trạng thái | Người được đào tạo |
|-----|------------------|-----------|-------------------|
| 1 | **Giới thiệu tổng quan thiết bị** | ☐ Đã đào tạo |  |
| 2 | **An toàn lao động khi vận hành** | ☐ Đã đào tạo |  |
| 3 | **Quy trình lắp/tháo module** | ☐ Đã đào tạo |  |
| 4 | **Quy trình hiệu chuẩn External** | ☐ Đã đào tạo |  |
| 5 | **Quy trình hiệu chuẩn Internal** | ☐ Đã đào tạo |  |
| 6 | **Đọc kết quả từ LED & RS485 log** | ☐ Đã đào tạo |  |
| 7 | **Xử lý lỗi thường gặp** | ☐ Đã đào tạo |  |
| 8 | **Bảo trì cơ bản hằng ngày** | ☐ Đã đào tạo |  |
| 9 | **Thực hành vận hành có giám sát** | ☐ Đã đào tạo |  |
| 10 | **Vận hành độc lập & đánh giá** | ☐ Đã đào tạo |  |

### 15.4 Checklist kiểm tra nghiệm thu

| STT | Hạng mục kiểm tra | Kết quả | Ghi chú |
|-----|-------------------|---------|---------|
| 1 | **Thiết bị không có vết hư hỏng ngoại quan** | ☐ OK | |
| 2 | **Nguồn 24VDC hoạt động ổn định** | ☐ OK | Đo: _______ VDC |
| 3 | **Button 1, Button 2 phản hồi tốt** | ☐ OK | |
| 4 | **Tất cả LED hoạt động (6 LED)** | ☐ OK | |
| 5 | **Socket module tiếp xúc tốt** | ☐ OK | Test cả 3 socket |
| 6 | **Buồng calib kín, nắp đóng chắc chắn** | ☐ OK | |
| 7 | **Kết nối RS485 hoạt động** | ☐ OK | Thấy log `System initialized` |
| 8 | **Hiệu chuẩn External thành công** | ☐ OK | Test với Golden Sample |
| 9 | **Hiệu chuẩn Internal thành công** | ☐ OK | Test với Golden Sample |
| 10 | **3 kênh hoạt động độc lập** | ☐ OK | Test đồng thời 3 module |
| 11 | **Timeout và retry hoạt động đúng** | ☐ OK | Test cố ý tháo module giữa chừng |
| 12 | **Không có lỗi bất thường trong 1 giờ vận hành** | ☐ OK | Chạy ít nhất 20 module |

### 15.5 Thông tin liên hệ hỗ trợ

| Vai trò | Tên | Email / Số điện thoại | Ghi chú |
|---------|-----|----------------------|---------|
| **Kỹ sư thiết kế** | _____________ | _____________ | Hỗ trợ kỹ thuật hardware/firmware |
| **Kỹ sư bảo trì** | _____________ | _____________ | Sửa chữa, bảo trì định kỳ |
| **Quản lý dự án** | _____________ | _____________ | Phối hợp chung, cung cấp tài liệu |
| **Quality Engineer** | _____________ | _____________ | Xác nhận tiêu chuẩn hiệu chuẩn |

### 15.6 Xác nhận bàn giao

**Bên bàn giao (Engineering Team):**
- Họ tên: _______________________________
- Chức vụ: _______________________________
- Ngày: _______________________________
- Chữ ký: _______________________________

**Bên nhận bàn giao (Production / QC Team):**
- Họ tên: _______________________________
- Chức vụ: _______________________________
- Ngày: _______________________________
- Chữ ký: _______________________________

**Xác nhận:**
Bên nhận bàn giao xác nhận đã:
- Nhận đủ thiết bị, tài liệu theo danh sách
- Được đào tạo đầy đủ về quy trình vận hành và an toàn
- Hiểu rõ giới hạn và lưu ý khi sử dụng
- Biết cách liên hệ hỗ trợ khi cần thiết
- Có khả năng vận hành độc lập và an toàn

---

## PHỤ LỤC

### A. Bảng thuật ngữ

| Thuật ngữ | Viết tắt | Giải thích |
|-----------|----------|------------|
| **Device Under Test** | DUT | Module đang được hiệu chuẩn |
| **Acknowledgment** | ACK | Tín hiệu xác nhận (0xA0) |
| **Finite State Machine** | FSM | Máy trạng thái hữu hạn (logic điều khiển) |
| **Universal Asynchronous Receiver-Transmitter** | UART | Chuẩn truyền thông nối tiếp |
| **RS485** | - | Chuẩn truyền thông nối tiếp công nghiệp |
| **Cyclic Redundancy Check** | CRC | Mã kiểm tra lỗi dữ liệu |
| **Light Emitting Diode** | LED | Đèn LED chỉ thị trạng thái |
| **Golden Sample** | - | Module chuẩn dùng để kiểm tra thiết bị |
| **Electrostatic Discharge** | ESD | Xả tĩnh điện |
| **Personal Protective Equipment** | PPE | Thiết bị bảo hộ cá nhân |

### B. Thông số kỹ thuật tóm tắt

| Thông số | Giá trị |
|----------|---------|
| **Model** | Smoke Calibration Bench V1.0 |
| **MCU** | STM32L431RCTx |
| **Số kênh** | 3 kênh độc lập |
| **Nguồn cung cấp** | 24VDC ± 10%, 2A |
| **UART Detector** | 9600 baud, 8N1 |
| **RS485 PC** | 115200 baud, 8N1 |
| **Nhiệt độ hoạt động** | 20-30°C (tối ưu), 15-35°C (cho phép) |
| **Độ ẩm hoạt động** | 40-70% RH (tối ưu), < 80% RH (cho phép) |
| **Thời gian calib** | 5-20 giây/module |
| **Timeout ACK** | 2 giây (retry 1 lần) |
| **Timeout Calib** | 20 giây |

### C. Lịch sử thay đổi tài liệu

| Phiên bản | Ngày | Nội dung thay đổi | Người thực hiện |
|-----------|------|-------------------|-----------------|
| V1.0 | 09/02/2026 | Phát hành lần đầu | Engineering Team |
| | | | |
| | | | |

---

## KẾT THÚC TÀI LIỆU

**Cảm ơn bạn đã đọc tài liệu này.**

Nếu có thắc mắc hoặc cần hỗ trợ, vui lòng liên hệ bộ phận kỹ thuật.

**Chúc bạn vận hành an toàn và hiệu quả!**

---

*Tài liệu này là tài sản của công ty. Không được sao chép, phân phối mà không có sự cho phép.*
