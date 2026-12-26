# Thử nút và LED với hai ESP32-S3

Bản thử chỉ xuất tín hiệu LED. Không nối trực tiếp sang driver động cơ.

## Sơ đồ đấu thử

Mỗi bo có GND riêng, không cần dây giữa hai bo. Có thể cấp nguồn từng bo qua cổng USB-UART khi thử trên bàn. Không đưa điện áp động lực vào GPIO.

```text
TAY ĐIỀU KHIỂN                          BỘ NHẬN
GPIO4  ──[ FL thường hở ]──┐            GPIO4 ──[330 Ω]── A|>|K ──┐ FL
GPIO5  ──[ FR thường hở ]──┤            GPIO5 ──[330 Ω]── A|>|K ──┤ FR
GPIO6  ──[ RL thường hở ]──┤            GPIO6 ──[330 Ω]── A|>|K ──┤ RL
GPIO7  ──[ RR thường hở ]──┤            GPIO7 ──[330 Ω]── A|>|K ──┤ RR
GPIO15 ──[ BL thường hở ]──┤                                     └── GND RX
GPIO16 ──[ BR thường hở ]──┘── GND TX
```

Nút dùng `INPUT_PULLUP`, nhấn đọc LOW. Với nút bốn chân, chọn hai nhóm tiếp điểm khác nhau, kiểm tra thông mạch khi nhấn. LED có điện trở riêng, cực A về GPIO qua điện trở, cực K về GND. Dùng màu xanh lá cho trái và xanh dương cho phải. Khi dừng, cả hai LED của đầu đó tắt.

## GPIO, phím tắt và ca thử đơn

| Nút | Phím | GPIO TX | Giá trị thập phân | LED GPIO RX | Trước / Sau khi giữ |
|---|---|---:|---:|---:|---|
| FRONT LEFT (FL) | Q | 4 | 1 | 4 | Trái / Dừng |
| FRONT RIGHT (FR) | W | 5 | 2 | 5 | Phải / Dừng |
| REAR LEFT (RL) | A | 6 | 4 | 6 | Dừng / Trái |
| REAR RIGHT (RR) | S | 7 | 8 | 7 | Dừng / Phải |
| BOTH LEFT (BL) | Z | 15 | 16 | 4 và 6 | Trái / Trái |
| BOTH RIGHT (BR) | X | 16 | 32 | 5 và 7 | Phải / Phải |

Đây là số GPIO, không phải thứ tự chân trên hàng cắm. Kiểm tra ký hiệu trên đúng bản bo mua. Cách chọn này chừa UART0, USB và các chân có thể dành cho bộ nhớ trên bản Octal. Xem [sơ đồ DevKitC-1 của Espressif](https://docs.espressif.com/projects/esp-idf/en/v4.4.3/esp32s3/hw-reference/esp32s3/user-guide-devkitc-1.html) và [tài liệu các phiên bản bo](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp-dev-kits-en-master-esp32s3.pdf#page=10).

## Ghép và nạp hai bo

1. Cắm riêng từng bo vào USB-UART. Lấy địa chỉ MAC STA của từng bo, chẳng hạn qua dòng MAC của esptool khi nạp hoặc dùng sketch Arduino in `WiFi.macAddress()` sau `WiFi.mode(WIFI_STA)`. Ghi rõ vai trò từng bo.
2. Chạy `python build.py pair MAC_TX MAC_RX` thay hai tham số bằng địa chỉ thật dạng `AA:BB:CC:DD:EE:FF`. Chạy một lần để tạo cặp khóa ngẫu nhiên trong `Pairing.h`. Chương trình từ chối ghi đè tệp đã có. Giữ kín tệp và thư mục `.build/bench/`.
3. Chạy `python build.py bench`. Cấu hình S3, flash 16 MB, OPI PSRAM 8 MB. Mở lần lượt `.build/bench/Remote/Remote.ino` và `.build/bench/Receiver/Receiver.ino` trong Arduino IDE, chọn ESP32S3 Dev Module, 16 MB, OPI PSRAM, phân vùng 16M Flash 3MB APP, USB CDC On Boot Disabled cho cổng UART. Nạp đúng bo. Script chỉ biên dịch.
4. Mở Serial ở 115200. Kiểm tra MAC, chờ READY, thử sáu nút, tắt nguồn TX khi đang giữ nút, thử cấp nguồn lại khi nút vẫn bị giữ. Kiểm tra cả trường hợp reset RX. Nếu khóa hoặc MAC sai, phải không có điều khiển. Đo độ trễ, tầm phủ và ảnh hưởng của vật cản tại điểm sử dụng. Không dùng bản `emu`, `sim`, `web` hay `check` cho phần cứng. `check` chỉ biên dịch nhánh phần cứng bằng địa chỉ và khóa trống, không thể ghép bo.

## Trạng thái bộ nhận

| Serial | Ý nghĩa |
|---|---|
| NO LINK | Chưa có gói hợp lệ hoặc đã hết hạn, dừng cả hai |
| RELEASE ALL | Đã thấy tín hiệu, cần thả cả sáu nút |
| READY | Đã nhận trạng thái không nhấn, chấp nhận lần nhấn kế tiếp |

Mất liên lạc, khởi động bộ nhận hoặc đổi phiên tay điều khiển đều yêu cầu gói `mask=0` trước khi cho bật LED hướng. Nhấn hai nút đối nhau tạo STOP nhưng vẫn có bit nhấn nên không mở khóa được.

## Trước khi thử động cơ

**250 ms là tham số thử cho LED.** Khi mất hẳn tín hiệu, RX yêu cầu dừng ở lần kiểm tra đầu tiên từ 250 ms sau gói hợp lệ cuối. Nếu thả nút trong điều kiện bình thường, TX gửi trạng thái mới sau lọc dội, không chờ hết timeout. Khi CPU treo, chương trình không tự đảm bảo tắt ngõ ra.

Ví dụ minh họa tại 0,2 m/s, riêng 0,25 s chờ đã tương ứng 50 mm chuyển động nếu tốc độ giữ nguyên. Còn phải cộng quãng đường trong thời gian xử lý, đáp ứng của truyền động và quá trình hãm. Đo trên máy thật ở điều kiện bất lợi nhất để chọn tốc độ, khoảng dự phòng cuối ray và timeout. Không suy ra khoảng dừng an toàn từ mô phỏng.

Hai đầu chạy ngược chiều có thể làm vặn thanh nối. Trước khi chạy tải cần kiểm tra các mục sau.

- Đánh giá độ bền thanh gỗ, liên kết, chống trật bánh, vùng kẹp/nghiền và che chắn. Dự kiến giới hạn hành trình ở cả hai đầu mỗi ray, chặn cơ khí và giám sát sai lệch hai đầu. Số lượng và loại cảm biến an toàn phải chốt theo đánh giá rủi ro.
- Thiết kế mạch dừng khẩn cấp độc lập ESP32 và đường radio, cơ cấu cắt mô-men phù hợp, phương án hãm và giữ khi mất điện, bảo vệ quá dòng từng nhánh. Chỉ ngắt điện có thể để xe trôi. Nhả dừng khẩn hoặc có điện lại không được tự chạy.
- Đánh giá cả đứt dây, nút kẹt, một động cơ mất lực, một bánh trượt, mất nguồn điều khiển, kẹt phần mềm và lỗi driver. Cần người có chuyên môn xác nhận thiết kế và thử nghiệm theo cấp tải trong vùng được kiểm soát trước vận hành. Tham khảo [HSE về an toàn máy](https://www.hse.gov.uk/work-equipment-machinery/introduction.htm), [IEC 60204-1](https://webstore.iec.ch/en/publication/71256) và [nguyên tắc dừng, khởi động lại tại Phụ lục III, mục 1.2](https://eur-lex.europa.eu/eli/reg/2023/1230/oj). Đây là tham khảo thiết kế, không phải xác nhận tuân thủ hay chứng nhận an toàn.
