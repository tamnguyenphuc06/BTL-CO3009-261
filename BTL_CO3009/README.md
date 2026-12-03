
# BÀI TẬP LỚN VI XỬ LÝ – VI ĐIỀU KHIỂN (CO3009)

## Đề tài: Hệ thống đèn giao thông 2 tuyến đường trên mạch XNUCLEO-F103RB

- **Học kỳ:** HK1 / 2026–2027
- **Giảng viên hướng dẫn:** TS. Nguyễn Hòa Hưng
- **Lớp:** L02
- **Nhóm:** 

---

## 1. Thành viên nhóm & phân công nhiệm vụ

| STT | Họ và tên | MSSV | Vai trò / nhiệm vụ phụ trách |
| :---: | :--- | :---: | :--- |
| 1 | **Nguyễn Phúc Tâm** | 2413065 | **Kiến trúc phần mềm & logic:** thiết kế Scheduler O(1), hiện thực 3 FSM Automatic, Manual, Tuning; tích hợp hệ thống, xử lý tình huống biên và cấu hình CubeMX. |
| 2 | **Nguyễn Đức Phước** | 2412805 | **Phần cứng & driver ngoại vi:** hiện thực Button, Traffic Light, LCD, DHT20 và Software Timer; kiểm thử phần cứng và hỗ trợ tích hợp. |

---

## 2. Tổng quan dự án

Hệ thống điều khiển đèn giao thông cho hai tuyến đường sử dụng vi điều khiển **STM32F103RB** trên board **XNUCLEO-F103RB**.

Hệ thống có ba chế độ hoạt động: Automatic, Manual và Tuning; đồng thời tích hợp cảm biến DHT20 và LCD 16×2 để giám sát thông tin môi trường và trạng thái vận hành.

### Các chức năng chính

- **Automatic Mode:** điều khiển hai tuyến đèn luân phiên qua bốn pha tín hiệu.
- **Manual Mode:** chuyển quyền ưu tiên giữa hai tuyến thông qua BTN2; việc chuyển tuyến phải đi qua pha Vàng.
- **Tuning Mode:** chọn màu đèn, tăng thời gian cài đặt và lưu giá trị khi thỏa mãn ràng buộc.
- **Scheduler và Software Timer:** điều phối tác vụ và quản lý thời gian.
- **Giám sát môi trường:** đọc nhiệt độ, độ ẩm từ DHT20 và hiển thị lên LCD 16×2 qua I2C1.

---

## 3. Kiến trúc phần mềm và luồng thực thi

Chương trình được tổ chức theo mô hình Scheduler hợp tác. Ngắt TIM2 tạo nhịp thời gian nền 10 ms; Scheduler lần lượt gọi các tác vụ đã đăng ký.

| Tác vụ | Chu kỳ thực thi | Chức năng |
| :--- | :---: | :--- |
| `Button_Reading` | 10 ms | Quét nút nhấn, nhận diện sự kiện nhấn và nhấn giữ |
| `SoftwareTimer_Update` | 10 ms | Cập nhật bộ đếm thời gian phần mềm |
| `System_FSM_Run` | 10 ms | Xử lý BTN1 và gọi FSM hiện tại |
| `DHT20_Task_Run` | 100 ms | Đọc dữ liệu cảm biến |
| `LCD_Task_Run` | 250 ms | Cập nhật LCD |

Ba FSM được tách thành các module riêng:

- `fsm_automatic.c`
- `fsm_manual.c`
- `fsm_tuning.c`

Module `traffic_light.c` chịu trách nhiệm ánh xạ trạng thái đèn thành hai tín hiệu điều khiển phần cứng.

---

## 4. Kiểm thử phần cứng và thiết kế máy trạng thái

### 4.1. Bảng tổ hợp tín hiệu đèn

Mỗi module đèn giao thông được điều khiển bằng hai tín hiệu `A` và `B`.

Hàm `TrafficLight_Set()` trong `BTL_CO3009/Core/Src/traffic_light.c` quy định mức logic đầu ra cho từng trạng thái.

| Tín hiệu A | Tín hiệu B | Trạng thái đèn |
| :---: | :---: | :--- |
| 0 | 0 | Tắt (OFF) |
| 0 | 1 | Vàng (YELLOW) |
| 1 | 0 | Xanh (GREEN) |
| 1 | 1 | Đỏ (RED) |

**Lưu ý:** Bảng trên mô tả ánh xạ logic trong mã nguồn. Cần kiểm thử trực tiếp trên cả hai module đèn để xác nhận màu sắc thực tế.

### 4.2. Thiết kế máy trạng thái

Hệ thống được tổ chức thành một máy trạng thái cấp hệ thống để chuyển đổi chế độ và ba máy trạng thái chức năng tương ứng với Automatic, Manual và Tuning.

### 4.2.1. Sơ đồ chuyển đổi chế độ

<p align="center">
  <img src="docs/images/01_chuyen_che_do.png" width="850">
</p>

Hệ thống sử dụng `BTN1` để chuyển chế độ theo chu trình:

**AUTOMATIC → MANUAL → TUNING → AUTOMATIC**

Khi nhận sự kiện `BTN1`, chương trình dừng timer thuộc chế độ cũ, gọi hàm khởi tạo chế độ mới và xóa các sự kiện nút nhấn còn tồn đọng bằng `Button_ClearEvents()`.

| Chế độ hiện tại | Sự kiện | Chế độ kế tiếp | Hàm xử lý |
| :--- | :---: | :--- | :--- |
| Automatic | `BTN1` | Manual | `FSM_Manual_Init()` |
| Manual | `BTN1` | Tuning | `FSM_Tuning_Init()` |
| Tuning | `BTN1` | Automatic | `FSM_Tuning_Exit()` và `FSM_Automatic_Init()` |

Trạng thái đầu ra khi khởi tạo:

| Chế độ | Trạng thái ban đầu |
| :--- | :--- |
| Automatic | W1 Đỏ, W2 Xanh |
| Manual | W1 Xanh, W2 Đỏ |
| Tuning | W1 Tắt ban đầu rồi nhấp nháy màu Đỏ; W2 luôn Đỏ |

### 4.2.2. FSM Automatic

<p align="center">
  <img src="docs/images/02_fsm_automatic.png" width="850">
</p>

Trong chế độ Automatic, hai tuyến đèn hoạt động luân phiên theo bốn trạng thái:

1. `AUTO_RED_GREEN`: Tuyến 1 Đỏ, tuyến 2 Xanh.
2. `AUTO_RED_YELLOW`: Tuyến 1 Đỏ, tuyến 2 Vàng.
3. `AUTO_GREEN_RED`: Tuyến 1 Xanh, tuyến 2 Đỏ.
4. `AUTO_YELLOW_RED`: Tuyến 1 Vàng, tuyến 2 Đỏ.

Khi bộ đếm của tuyến đang Xanh hoặc Vàng về 0, FSM chuyển sang trạng thái kế tiếp.

**Thời gian khởi tạo mặc định:**

| Màu đèn | Biến thời gian | Giá trị |
| :--- | :--- | :---: |
| Đỏ | `time_red` | 5 giây |
| Xanh | `time_green` | 3 giây |
| Vàng | `time_yellow` | 2 giây |

Chu trình được lặp liên tục cho đến khi người dùng chuyển sang chế độ khác bằng `BTN1`.

### 4.2.3. FSM Manual

<p align="center">
  <img src="docs/images/03_fsm_manual.png" width="750">
</p>

Chế độ Manual cho phép thay đổi quyền ưu tiên giữa hai tuyến thông qua `BTN2`.

Máy trạng thái gồm bốn trạng thái:

| Trạng thái | Tuyến 1 (W1) | Tuyến 2 (W2) | Sự kiện chuyển trạng thái |
| :--- | :--- | :--- | :--- |
| `MANUAL_WAY1_PRIORITY` | Xanh | Đỏ | `BTN2` → `MANUAL_WAY1_YELLOW` |
| `MANUAL_WAY1_YELLOW` | Vàng | Đỏ | Timer hết hạn → `MANUAL_WAY2_PRIORITY` |
| `MANUAL_WAY2_PRIORITY` | Đỏ | Xanh | `BTN2` → `MANUAL_WAY2_YELLOW` |
| `MANUAL_WAY2_YELLOW` | Đỏ | Vàng | Timer hết hạn → `MANUAL_WAY1_PRIORITY` |

**Nguyên tắc hoạt động:**

- Khi vào Manual, hệ thống mặc định ưu tiên tuyến 1.
- `BTN2` chỉ có tác dụng tại hai trạng thái PRIORITY.
- Khi tuyến đang Xanh nhận yêu cầu chuyển quyền ưu tiên, tuyến đó chuyển sang Vàng và khởi động `SOFT_TIMER_MANUAL_YELLOW`.
- Khi timer hết hạn, tuyến đang Vàng chuyển Đỏ trước, sau đó tuyến còn lại mới được bật Xanh.
- Nếu nhấn `BTN2` trong pha Vàng, sự kiện được bỏ qua.
- `BTN1` chuyển hệ thống từ Manual sang Tuning.

### 4.2.4. FSM Tuning

<p align="center">
  <img src="docs/images/04_fsm_tuning.png" width="800">
</p>

Chế độ Tuning cho phép điều chỉnh thời gian Đỏ, Vàng và Xanh.

Ba trạng thái lựa chọn màu:

- `TUNING_RED`: Điều chỉnh thời gian đèn Đỏ.
- `TUNING_YELLOW`: Điều chỉnh thời gian đèn Vàng.
- `TUNING_GREEN`: Điều chỉnh thời gian đèn Xanh.

Nhấn `BTN2` để chuyển lần lượt:

**RED → YELLOW → GREEN → RED**

**Chức năng các nút nhấn:**

| Nút / Sự kiện | Chức năng |
| :--- | :--- |
| `BTN1` | Thoát Tuning và chuyển về Automatic |
| `BTN2` | Chọn màu cần điều chỉnh tiếp theo |
| `BTN3` | Tăng giá trị thời gian tạm; hỗ trợ nhấn giữ |
| `BTN4` | Kiểm tra điều kiện và cập nhật giá trị hợp lệ |
| `SOFT_TIMER_TUNING_BLINK` | Đảo trạng thái sáng/tắt của màu đang chọn trên W1 mỗi 250 ms |

Giá trị tạm tăng từ 1 đến 99; khi vượt quá 99, giá trị quay về 1.

Timer nhấp nháy sử dụng 25 tick, với mỗi tick bằng 10 ms, nên trạng thái sáng/tắt được đảo mỗi 250 ms.

**Điều kiện cập nhật thời gian:**

Các giá trị phải nằm trong khoảng 1–99 giây và thỏa mãn:

\[
time\_red = time\_green + time\_yellow
\]

Khi điều chỉnh Đỏ, chương trình tính lại Xanh theo:

`time_green = time_red - time_yellow`

Khi điều chỉnh Vàng hoặc Xanh, chương trình tính tổng Đỏ và chỉ chấp nhận nếu tổng không vượt quá 99.

Nếu không hợp lệ, giá trị tạm được khôi phục về giá trị đã lưu trước đó. Các giá trị được cập nhật trong RAM.

---

## 5. Cấu trúc thư mục dự án

```text

├── BTL_CO3009/
│    ├── Core/                              # Mã nguồn chính của hệ thống
│      ├── Inc/                           # Các file khai báo header
│      │   ├── global.h                   # Khai báo biến và trạng thái toàn cục
│      │   ├── scheduler.h                # Khai báo cấu trúc và API Scheduler O(1)
│      │   ├── software_timer.h           # Khai báo bộ định thời phần mềm
│      │   ├── button.h                   # Khai báo driver xử lý nút nhấn
│      │   ├── traffic_light.h            # Khai báo điều khiển các cụm đèn
│      │   ├── dht20.h                    # Khai báo giao tiếp cảm biến DHT20
│      │   ├── lcd.h                      # Khai báo giao tiếp màn hình LCD
│      │   ├── fsm_automatic.h            # Khai báo FSM chế độ tự động
│      │   ├── fsm_manual.h               # Khai báo FSM chế độ điều khiển bằng tay
│      │   ├── fsm_tuning.h               # Khai báo FSM chế độ điều chỉnh thời gian
│      │   └── uart_reading.h             # Khai báo chức năng đọc dữ liệu UART
│      │
│      └── Src/                           # Các file hiện thực chương trình
│      │   ├── main.c                     # Khởi tạo hệ thống và vòng lặp chính
│      │   ├── global.c                   # Định nghĩa các biến toàn cục
│      │   ├── scheduler.c                # Hiện thực bộ lập lịch tác vụ
│      │   ├── software_timer.c            # Hiện thực bộ định thời phần mềm
│      │   ├── button.c                   # Xử lý nút nhấn và chống dội
│      │   ├── traffic_light.c            # Điều khiển trạng thái các cụm đèn
│      │   ├── dht20.c                    # Đọc dữ liệu cảm biến DHT20
│      │   ├── lcd.c                      # Hiện thực chức năng hiển thị LCD
│      │   ├── fsm_automatic.c            # Hiện thực FSM Automatic
│      │   ├── fsm_manual.c               # Hiện thực FSM Manual
│      │   ├── fsm_tuning.c               # Hiện thực FSM Tuning
│      │   └── uart_reading.c             # Hiện thực chức năng đọc dữ liệu UART
│      │
│      ├── docs/                          # Tài liệu và hình ảnh minh họa của dự án
│      │
│      ├── Drivers/                       # Thư viện CMSIS và STM32F1xx HAL Driver   
├── BTL_CO3009.ioc                        # File cấu hình phần cứng STM32CubeMX
└── README.md                             # Tài liệu giới thiệu và hướng dẫn dự án
```

## 6. Build và nạp chương trình

1. Clone repository:

   ```bash
   git clone https://github.com/tamnguyenphuc06/BTL-CO3009-261.git
   ```

2. Mở **STM32CubeIDE**, chọn **File → Open Projects from File System** và trỏ đến thư mục `BTL_CO3009` có chứa tệp `.project`.

3. Kết nối board XNUCLEO-F103RB qua ST-LINK.

4. Chọn **Build Project** để biên dịch.

5. Khi build thành công, chọn **Run** hoặc **Debug** để nạp chương trình lên board.
