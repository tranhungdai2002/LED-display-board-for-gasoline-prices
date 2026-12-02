# Cài đặt và chạy thử hệ thống bảng LED giá xăng dầu

[Xem tổng quan dự án](../README.md)

Quy trình dưới đây dùng một gateway ESP32, một node LED và giá nhập tay từ dashboard. Chuẩn bị hai ESP32 DevKit V1, hai module LoRa Ra-02 có anten, panel P5 HUB75 và một máy chạy Node-RED, MySQL. Node-RED và gateway phải truy cập được cùng một MQTT broker.

> [!IMPORTANT]
> Flow và sketch gốc có giá trị cấu hình từ nguyên mẫu. Thay Wi-Fi, MQTT và tài khoản demo trong bản cấu hình thử nghiệm. Giữ các giá trị mới ngoài Git và thu hồi những thông tin xác thực đã commit nếu còn hiệu lực. Chạy dashboard trong mạng thử nghiệm riêng vì form đăng nhập của flow dùng dữ liệu demo.

## 1. Chuẩn bị MySQL

1. Tạo bản sao `gas_stations.local.sql` từ [gas_stations.sql](gas_stations.sql) trong thư mục thử nghiệm. Thay hai dòng đầu bằng hai câu lệnh hoàn chỉnh dưới đây và giữ phần tạo bảng phía sau.

   ```sql
   CREATE DATABASE IF NOT EXISTS gas_stations;
   USE gas_stations;
   ```

2. Schema có tên bảng viết hoa chữ đầu, trong khi flow dùng cả dạng viết hoa và viết thường. Nếu máy chủ phân biệt hoa/thường, thống nhất tên trong schema và mọi truy vấn tương ứng của flow trước khi triển khai. Có thể chọn `stations`, `gasprice`, `leddisplays` và `errorlogs` cho cả hai. [Quy tắc tên định danh của MySQL](https://dev.mysql.com/doc/refman/8.4/en/identifier-case-sensitivity.html)
3. Trên một cơ sở dữ liệu thử nghiệm mới, chạy bản sao schema bằng MySQL Workbench hoặc MySQL CLI. Đổi `your_mysql_user` thành tài khoản có quyền tạo schema.

   ```bash
   mysql -u your_mysql_user -p < gas_stations.local.sql
   ```

4. Kiểm tra các bảng trạm, giá, bảng LED, nhật ký lỗi và người dùng đã được tạo. Node-RED cần tài khoản có quyền đọc và ghi dữ liệu trên `gas_stations`.

## 2. Cấu hình Node-RED và MQTT

1. Trong Node-RED, mở **Menu → Manage palette → Install** và cài các gói sau.

   | Gói | Vai trò trong flow |
   | --- | --- |
   | `node-red-dashboard` | Widget và giao diện dashboard của đồ án. |
   | `node-red-node-mysql` | Đọc và ghi MySQL. |
   | `node-red-node-ui-table` | Hiển thị danh sách trạm, lịch sử giá và nhật ký. |
   | `node-red-contrib-ui-led` | Hiển thị đèn trạng thái. |
   | `node-red-contrib-aedes` | Cung cấp node broker Aedes có trong file export. |

   Flow dùng [Node-RED Dashboard đời đầu](https://flows.nodered.org/node/node-red-dashboard), hiện đã ngừng duy trì. Repo chưa ghi phiên bản Node-RED, Node.js hoặc các gói đã dùng để chạy nguyên mẫu.

2. Chọn **Menu → Import**, mở [`flows (6).json`](flows%20%286%29.json) và import vào một workspace thử nghiệm. [Hướng dẫn import của Node-RED](https://nodered.org/docs/user-guide/editor/workspace/import-export)
3. Mở cấu hình **MySQLdatabase** và nhập host, cổng, tên cơ sở dữ liệu `gas_stations` và tài khoản MySQL thử nghiệm.
4. Mở cấu hình MQTT **`MQTT1`** từ một node `mqtt in` hoặc `mqtt out`. Đặt lại địa chỉ broker, cổng, TLS và thông tin đăng nhập. File flow cấu hình `MQTT1` dùng TLS qua cổng `8883`. Khi dùng broker riêng, có thể tắt node Aedes đã import nếu không sử dụng.
5. Trong node **Account Verification**, thay tài khoản mặc định bằng tài khoản demo riêng cho phiên chạy. Tắt node Debug nối trực tiếp với form đăng nhập để tránh ghi nội dung form ra nhật ký. Nhánh **Prepare Request → HTTP Request** chỉ cần khi thử nguồn giá từ API. Có thể để nhánh này ngoài bài thử nhập tay.
6. Bấm **Deploy**. Mở `http://localhost:1880/ui` nếu Node-RED đang chạy trên máy của bạn với cổng và đường dẫn mặc định. Thay host và cổng theo địa chỉ đã cấu hình.

## 3. Đấu nối phần cứng

### LoRa Ra-02 trên cả hai ESP32

| Chân LoRa | ESP32 |
| --- | --- |
| `VCC` | `3.3 V` |
| `GND` | `GND` |
| `NSS` / `CS` | `GPIO5` |
| `RESET` | `GPIO13` |
| `DIO0` | `GPIO2` |
| `SCK` | `GPIO18` với SPI mặc định |
| `MISO` | `GPIO19` với SPI mặc định |
| `MOSI` | `GPIO23` với SPI mặc định |

Hai sketch gọi `LoRa.setPins(5, 13, 2)` và dùng chân SPI mặc định của bo. Bảng trên theo cấu hình VSPI mặc định trên ESP32. Mục 3.4.2 của báo cáo ghi `GPIO15` cho `SCK`, vì vậy hãy đối chiếu chân SPI trên bo hoặc PCB thực tế trước khi đấu. [Tài liệu SPI của Espressif](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/spi.html)

### HUB75 trên ESP32 bảng giá

| Nhóm tín hiệu | Ánh xạ GPIO trong `slaveV1` |
| --- | --- |
| RGB nửa trên | `R1=32`, `G1=21`, `B1=33` |
| RGB nửa dưới | `R2=25`, `G2=17`, `B2=26` |
| Địa chỉ hàng | `A=27`, `B=16`, `C=12`, `D=4`, `E` bỏ trống |
| Điều khiển | `LAT=15`, `OE=22`, `CLK=14` |

Đưa tín hiệu từ ESP32 vào cổng `IN` của panel đầu. Nối cổng `OUT` của mỗi panel đến cổng `IN` của panel kế tiếp và nối chung GND giữa ESP32 với nguồn panel. Cấp `5 V` cho panel từ bộ nguồn phù hợp với tổng dòng tải của các panel đang dùng. Sketch cấu hình ba panel `64 × 32`. Nếu số tấm thực tế khác, cập nhật `PANEL_CHAIN` trước khi nạp.

## 4. Biên dịch và nạp firmware

1. Cài board package **esp32 by Espressif Systems** bằng Boards Manager. Chọn profile tương ứng với ESP32 DevKit V1 và cổng nối tiếp của từng bo. [Hướng dẫn cài Arduino-ESP32](https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html)
2. Cài thư viện cho từng sketch. `WiFi`, `WiFiClientSecure` và `SPI` đi cùng Arduino-ESP32.

   | Sketch | Thư viện cần cài |
   | --- | --- |
   | `masterV1` | `LoRa` của Sandeep Mistry, `PubSubClient`, `ArduinoJson`, `Adafruit GFX Library`, `Adafruit SSD1306`. Hai thư viện Adafruit vẫn được include trong sketch gateway. |
   | `slaveV1` | `LoRa` của Sandeep Mistry và thư viện [ESP32-HUB75-MatrixPanel-DMA](https://github.com/mrcodetastic/ESP32-HUB75-MatrixPanel-DMA). |

3. Mở [slaveV1.ino](slaveV1/slaveV1.ino) và nạp vào ESP32 gắn với bảng LED. Khi khởi động, sketch hiển thị lần lượt trắng, đỏ, xanh lá và xanh dương. Serial Monitor ở `115200` baud sẽ báo `LoRa Initializing OK!` khi khởi tạo LoRa thành công.
4. Mở [masterV1.ino](masterV1/masterV1.ino) và điền `ssid`, `password`, `mqtt_server`, `mqtt_port`, `mqtt_id`, `mqtt_username` và `mqtt_password` trong bản cục bộ. Gateway và Node-RED dùng cùng broker. Mỗi gateway kết nối broker cần một `mqtt_id` riêng.
5. Sketch gốc gọi `client.setInsecure()`, tức là bỏ qua xác minh danh tính broker. Trước khi kết nối bằng tài khoản của bạn, thay bằng `client.setCACert(...)` với chứng chỉ CA phù hợp cho broker và cấu hình TLS tương ứng ở Node-RED.
6. Nạp gateway và mở Serial Monitor ở `115200` baud. Kiểm tra lần lượt `Connected to Wifi`, `Connected to mqtt` và `LoRa Initializing OK!`. Nếu gateway dừng trước khi khởi tạo LoRa, kiểm tra kết nối Wi-Fi và MQTT trước.

## 5. Gửi một giá thử

1. Đăng nhập dashboard bằng tài khoản demo đã cấu hình. Trong **Thêm trạm xăng**, tạo một trạm và ghi lại `id` được cấp.
2. Trong **Điều chỉnh giá xăng**, nhập `id` của trạm, mã `RON95` và giá thử `23000`. Bấm **Cập nhật**.
3. Kiểm tra bản ghi trong **Lịch sử giá** hoặc bảng `GasPrice`. Nếu giá đã được lưu nhưng LED chưa nhận, kiểm tra bản tin trên MQTT topic `to-esp8266` và log gateway.
4. Bảng LED sẽ cuộn nội dung giá khi nhận được gói cho `0x02`. Kiểm tra log ở ESP32 bảng giá và phản hồi trên MQTT topic `from-esp8266`. Phản hồi xác nhận đã nhận gói trên thiết bị. Quan sát bảng LED để xác nhận nội dung hiển thị.

Để kiểm tra riêng đường MQTT → LoRa → LED, có thể nối một node `Inject` kiểu JSON với node MQTT Out có topic `to-esp8266` trên broker thử nghiệm và gửi dữ liệu mẫu dưới đây. Đường kiểm tra này đi thẳng vào gateway nên không tạo bản ghi MySQL.

```json
[
  { "type": "price", "code": "RON95", "price": "23000" }
]
```

### Topic MQTT và địa chỉ LoRa

| Giao tiếp | Định dạng hiện tại |
| --- | --- |
| `to-esp8266` | Node-RED gửi mảng JSON cho `type: "price"`, hoặc đối tượng chứa `type: "infor"`, `station` và `data`. Hai topic giữ tên `esp8266` dù sketch chạy trên ESP32. |
| `from-esp8266` | Gateway gửi `Hello Server` khi kết nối và chuyển tiếp phản hồi của bảng LED, ví dụ `Slave 1 da nhan duoc`. |
| LoRa từ gateway | Một byte địa chỉ đích, tiếp theo là chuỗi văn bản. Bảng giá dùng `0x02` và bảng thông báo được dành `0x03`. |
| LoRa từ bảng giá | Một byte địa chỉ gateway `0x01`, một byte địa chỉ nguồn `0x02`, tiếp theo là chuỗi phản hồi. |

### Lỗi thường gặp khi chạy thử

| Dấu hiệu | Kiểm tra |
| --- | --- |
| Node-RED báo thiếu node | So khớp các gói trong **Manage palette** với danh sách ở bước 2. |
| MySQL báo thiếu bảng | Đối chiếu tên bảng và chữ hoa/thường giữa schema với truy vấn trong flow. Kiểm tra cả database đích trong cấu hình `MySQLdatabase`. |
| Gateway kết nối Wi-Fi nhưng chưa vào MQTT | Kiểm tra host, cổng, thông tin đăng nhập, cấu hình chứng chỉ và quyền publish/subscribe trên hai topic. |
| Một bo báo lỗi khởi tạo LoRa | Kiểm tra nguồn `3.3 V`, GND, CS, reset và chân SPI mặc định. |
| Hai bo khởi tạo LoRa thành công nhưng bảng LED chưa hiện giá | Đối chiếu tần số, SF, băng thông, sync word trên hai sketch. Kiểm tra JSON, địa chỉ đích, đầu `IN` của panel và số panel đã khai báo. |
| Bảng LED đã chạy màu kiểm tra nhưng cập nhật sau bị chậm | Quan sát log ở cả hai bo. Gateway có vòng chờ thông điệp mới sau phản hồi và node LED xử lý cuộn chữ trong vòng lặp chặn. |
