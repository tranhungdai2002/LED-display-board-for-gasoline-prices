# Giải pháp điều khiển tập trung hệ thống bảng LED hiển thị giá xăng dầu

Đồ án tốt nghiệp tại Đại học Bách khoa Hà Nội. Hệ thống cho phép người vận hành nhập giá xăng dầu trên dashboard và cập nhật bảng LED từ xa. Node-RED lưu lịch sử giá vào MySQL và gửi dữ liệu qua MQTT. Gateway ESP32 chuyển tiếp dữ liệu qua LoRa đến ESP32 điều khiển bảng LED P5.

[Hướng dẫn cài đặt và chạy thử](San_pham/README.md) · [Thiết kế phần cứng](Mạch_mô_phỏng/) · [Báo cáo đồ án](Bao_cao_ĐATNCN_20241_TrieuHoangQuan_TranHungDai.pdf)

## Demo

![Nguyên mẫu bảng LED P5 hiển thị giá nhiên liệu bằng chữ đỏ dạng cuộn](docs/images/bang-led-hien-thi-gia.jpg)

*Bảng LED của nguyên mẫu đang hiển thị giá. Nguồn ảnh là Hình 5.4, trang 77 của báo cáo đồ án.*

Các Hình 5.1–5.3 trong [Chương 5 của báo cáo](Bao_cao_ĐATNCN_20241_TrieuHoangQuan_TranHungDai.pdf#page=86) ghi lại màn hình đăng nhập, giao diện quản lý trạm, lịch sử cập nhật giá và khu vực theo dõi phản hồi của bảng LED. Đây là ảnh từ buổi thử nghiệm được ghi trong báo cáo. Độ trễ cập nhật, tầm truyền và tỷ lệ nhận gói chưa có bảng số liệu trong chương này.

## Kiến trúc hệ thống

```mermaid
flowchart LR
    Operator["Người vận hành"] --> Dashboard["Dashboard Node-RED"]
    Dashboard <--> Database[("MySQL")]
    Dashboard <--> Broker["MQTT broker"]
    Broker <-->|"Wi-Fi / MQTT"| Gateway["ESP32 gateway"]
    Gateway <-->|"LoRa 433 MHz"| DisplayNode["ESP32 bảng giá"]
    DisplayNode -->|"HUB75 / DMA"| Panel["Bảng LED P5"]
```

1. Người vận hành chọn trạm, nhập mã nhiên liệu và giá trên dashboard. Flow ghi bản ghi vào MySQL và lấy các giá mới nhất để gửi qua MQTT.
2. Gateway nhận JSON, ghép mã nhiên liệu với giá thành chuỗi hiển thị rồi gửi LoRa đến địa chỉ bảng giá.
3. Node LED lưu chuỗi trong bộ nhớ khi đang chạy, hiển thị chữ cuộn và gửi phản hồi nhận dữ liệu qua LoRa.
4. Gateway chuyển phản hồi lên MQTT. Node-RED dùng các thông điệp nhận được để cập nhật đèn trạng thái và ghi các thông báo lỗi mà flow nhận diện.

## Tính năng trong repo

| Thành phần | Chức năng |
| --- | --- |
| Dashboard Node-RED | Thêm, sửa, xóa trạm. Nhập giá, xem lịch sử giá, quản lý danh sách bảng LED, xem trạng thái phản hồi và nhật ký lỗi. |
| MySQL | Lưu trạm, lịch sử giá, bảng LED và nhật ký lỗi. Schema có bảng `Users`. Flow đăng nhập demo hiện kiểm tra tài khoản trong chính flow. |
| ESP32 gateway | Nhận lệnh qua MQTT, định tuyến theo loại dữ liệu, truyền LoRa và đưa phản hồi từ node LED lên MQTT. |
| ESP32 bảng giá | Nhận gói LoRa tại địa chỉ `0x02`, điều khiển chuỗi panel HUB75 và hiển thị giá dạng chữ cuộn. |
| Bảng thông báo | Dashboard có form gửi thông báo và gateway có nhánh định tuyến đến `0x03`. Firmware cho bảng thông báo chưa có trong repo. |

## Phần cứng

| Thiết bị | Cấu hình nguyên mẫu |
| --- | --- |
| Vi điều khiển | Hai ESP32 DevKit V1, một cho gateway và một cho bảng giá. |
| Vô tuyến | Một module LoRa Ra-02 cho mỗi ESP32, giao tiếp qua SPI. Cả hai sketch cấu hình `433 MHz`, `SF7`, băng thông `125 kHz` và sync word `0xF3`. |
| Hiển thị | Panel P5 RGB `64 × 32` dùng HUB75. Sketch bảng giá cấu hình nối tiếp ba panel, cho vùng hiển thị `192 × 32`. |
| Thiết kế mạch | Project Altium, schematic và PCB trong `Mạch_mô_phỏng/`. Xem Chương 3–4 của báo cáo để biết sơ đồ khối, nguyên lý và ảnh thiết kế. |

Bảng GPIO cho LoRa và HUB75, cùng lưu ý về nguồn panel, nằm trong [hướng dẫn cài đặt](San_pham/README.md).

## Cấu trúc repo

| Tệp hoặc thư mục | Nội dung |
| --- | --- |
| [`San_pham/masterV1/masterV1.ino`](San_pham/masterV1/masterV1.ino) | Firmware gateway Wi-Fi/MQTT ↔ LoRa. |
| [`San_pham/slaveV1/slaveV1.ino`](San_pham/slaveV1/slaveV1.ino) | Firmware node LoRa điều khiển bảng giá HUB75. |
| [`San_pham/flows (6).json`](San_pham/flows%20%286%29.json) | Flow Node-RED gồm dashboard, truy vấn MySQL và các node MQTT. |
| [`San_pham/gas_stations.sql`](San_pham/gas_stations.sql) | Schema MySQL cho nguyên mẫu. |
| [`Mạch_mô_phỏng/LED_LORA.PrjPcb`](Mạch_mô_phỏng/LED_LORA.PrjPcb) | Điểm mở project trong Altium Designer. |
| [`Mạch_mô_phỏng/Sheet1.SchDoc`](Mạch_mô_phỏng/Sheet1.SchDoc) · [`PCB1.PcbDoc`](Mạch_mô_phỏng/PCB1.PcbDoc) | Schematic và PCB. |
| [Báo cáo đồ án](Bao_cao_ĐATNCN_20241_TrieuHoangQuan_TranHungDai.pdf) | Mục tiêu, thiết kế, thi công và kết quả thử nghiệm. |

## Chạy thử

1. Chuẩn bị MySQL và sửa hai lệnh đầu trong bản sao schema theo [hướng dẫn cài đặt](San_pham/README.md).
2. Cài các gói Node-RED, import flow và cấu hình MySQL, MQTT bằng thông tin của môi trường thử nghiệm.
3. Đấu nối phần cứng, nạp `slaveV1` cho ESP32 bảng giá và `masterV1` cho ESP32 gateway.
4. Thêm một trạm trên dashboard, nhập một giá thử và kiểm tra lần lượt MySQL, MQTT, Serial Monitor và nội dung trên bảng LED.

Repo lưu cấu hình từ nguyên mẫu. Trước khi chạy, thay thông tin Wi-Fi, MQTT, API và tài khoản demo bằng cấu hình riêng. Thu hồi thông tin xác thực đã commit nếu chúng còn hiệu lực. Hướng dẫn này dùng dữ liệu nhập tay và một broker thử nghiệm do người chạy cấu hình.

## Giới hạn của nguyên mẫu

- Flow chọn giá mới nhất theo loại nhiên liệu và gateway định tuyến theo địa chỉ LoRa cố định. Trường mã trạm phục vụ dữ liệu dashboard. Việc gửi giá riêng cho từng trạm cần bổ sung ánh xạ trạm với node LED.
- Phản hồi từ node cho biết firmware đã nhận nội dung. Giao thức hiện chưa có mã bản tin để ghép phản hồi với từng lần cập nhật. Chỉ báo nhận dữ liệu trên dashboard thay đổi theo bản tin mới nhất.
- Gateway chưa có cơ chế tự kết nối lại MQTT trong vòng lặp chính và có thể chờ bản tin mới sau khi nhận phản hồi. Cuộn chữ và gửi phản hồi lặp lại trên node LED cũng có thể trì hoãn việc đọc gói kế tiếp.
- Flow dùng dòng [Node-RED Dashboard đã ngừng duy trì](https://flows.nodered.org/node/node-red-dashboard). Repo chưa ghi lại bộ phiên bản công cụ và thư viện đã dùng trong buổi thử nghiệm.

## Nhóm thực hiện

- **Sinh viên** — Trần Hưng Đại, Triệu Hoàng Quân.
- **Giảng viên hướng dẫn** — ThS. Phương Xuân Quang.
- **Đơn vị** — Khoa Điện tử, Trường Điện – Điện tử, Đại học Bách khoa Hà Nội.

Sketch node LED ghi nhận mã mẫu Arduino LoRa được tham khảo từ [Random Nerd Tutorials](https://randomnerdtutorials.com/esp32-lora-rfm95-transceiver-arduino-ide/).
