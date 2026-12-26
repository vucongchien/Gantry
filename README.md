# Gantry

Điều khiển hai đầu ray bằng 6 nút trên ESP32-S3. CargoDemo hiển thị kiện hàng từ trên xuống để bạn thấy mỗi đầu di chuyển và lệch nhau thế nào.

## Chạy thử

**Mở nhanh** [CargoDemo/index.html](CargoDemo/index.html) bằng Chrome hoặc Edge sau khi tải cả dự án. Bản này chạy logic C++ ngoại tuyến, không cần cài công cụ.

**Chạy hai ESP32-S3 ảo** cần Python 3, Arduino CLI và gói bo ESP32 3.3.1. Tại thư mục dự án, chạy lệnh sau rồi mở [localhost:8787](http://127.0.0.1:8787/).

```sh
python run_emu.py
```

Lần đầu cần mạng để tải ESP-EMU và có thể mất vài phút để biên dịch. Chờ **Sẵn sàng**. Hai bo chạy `Remote.ino` và `Receiver.ino`. UART ảo chuyển gói giữa hai bo. GPIO 4–7 của bo nhận quyết định hướng chuyển động.

## Điều khiển

Giữ nút để di chuyển, nhả để dừng. Có thể giữ nhiều nút cùng lúc.

| Điều khiển | Trái | Phải |
|---|---|---|
| Đầu trước | Q | W |
| Đầu sau | A | S |
| Cả hai | Z hoặc ← | X hoặc → |

- Giữ **Z**, rồi thêm **W**. Đầu trước dừng do xung đột, đầu sau vẫn sang trái.
- Giữ **X** và chọn **Ngắt tín hiệu**. Sau 250 ms kể từ gói hợp lệ cuối, cả hai dừng. Khi nối lại, thả hết nút rồi nhấn lại.
- **Đặt lại** đưa hai đầu về giữa và khởi động lại mô phỏng.

**Giới hạn** — Vị trí và độ lệch chỉ là minh họa. Bản ảo chưa kiểm tra sóng ESP-NOW. Firmware trên bo thật hiện chỉ dùng để thử LED, chưa dùng để chạy động cơ hoặc tải.

[Xây dựng và kiểm thử](docs/development.md) · [Đấu nút, LED và nạp bo thật](docs/hardware.md)
