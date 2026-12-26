# Phát triển Gantry

Chạy các lệnh từ thư mục gốc. Các tệp tạo ra nằm trong `.build/`. Script không nạp firmware lên bo.

## Cấu trúc

- [firmware/](../firmware/) chứa hai sketch Arduino. [Control.h](../firmware/Control.h) xử lý nút, lịch phát, gói tin và khóa bộ nhận. [Radio.h](../firmware/Radio.h) cấu hình ESP-NOW.
- [CargoDemo/app.js](../CargoDemo/app.js) nhận trạng thái từ bộ mô phỏng, đọc nút và vẽ hai đầu ray. [runtime.js](../CargoDemo/runtime.js) chạy bản C++ ngoại tuyến. Khi chạy hai bo, máy chủ thay tệp này bằng [emu/client.js](../CargoDemo/emu/client.js).
- [tests/](../tests/) kiểm tra C++, WebAssembly và ảnh flash ESP32-S3.

## Hai bo ảo

Cài Python 3.10 trở lên và Arduino CLI. Trên Windows, script cũng tìm CLI đi kèm Arduino IDE 2. Cài **esp32 by Espressif Systems 3.3.1** trong Boards Manager hoặc chạy các lệnh dưới đây nếu đã có Arduino CLI trên PATH.

```sh
arduino-cli core update-index --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core install esp32:esp32@3.3.1 --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
python run_emu.py
```

Mở [127.0.0.1:8787](http://127.0.0.1:8787/). Mỗi tab chạy một cặp bo. Ẩn tab sẽ tạm dừng mô phỏng. Dùng Ctrl+C để dừng máy chủ. Lệnh `python run_emu.py --rebuild` buộc biên dịch lại.

```text
6 nút → GPIO TX → Remote.ino → UART ảo → onFrame
      → hàng đợi → Receiver.ino → GPIO RX 4–7 → CargoDemo
```

[ESP-EMU 1.6.0](https://github.com/espressif/esp-emulator/releases/tag/v1.6.0) chạy hai ảnh flash Xtensa trên trình duyệt. Bản `emu` liên kết thêm [Bridge.cpp](../CargoDemo/emu/Bridge.cpp). Khi `esp_now_send` trả về ESP_OK, cầu nối chuyển MAC nguồn, MAC đích và gói 12 byte qua UART đến callback nhận. Bộ đếm hiển thị số gói đã chuyển qua cầu nối trên tổng số gói phát. Mô phỏng này chưa đo được sóng, nhiễu hay độ trễ RF.

Vị trí tính theo phần trăm hành trình, bắt đầu ở 50%. Thanh nối trên hình thay đổi chiều dài để minh họa hai lệnh độc lập. Giới hạn mép chỉ áp dụng trên hình. Thời gian chờ 250 ms tính theo đồng hồ của bo ảo.

## Kiểm thử và đóng gói

| Lệnh | Mục đích |
|---|---|
| `python test.py` | Test C++ bằng g++, clang++ hoặc Zig. Nếu có Node.js, chạy thêm test WebAssembly. |
| `python run_emu.py --test` | Test cả hai bo ảo với Node.js 22 và Arduino CLI. |
| `python build.py check` | Kiểm tra biên dịch nhánh phần cứng với cấu hình ghép đôi trống. |
| `python build.py demo` | Biên dịch lại WebAssembly bằng Zig 0.13.0 sau khi sửa Control.h hoặc CargoDemo/control.cpp. |
| `python build.py bundle` | Gộp bản ngoại tuyến vào một tệp `.build/CargoDemo.html` để chép sang máy khác. |
| `python run_emu.py --offline` | Mở bản logic ngoại tuyến qua [cổng 8786](http://127.0.0.1:8786/). |

Trên Windows có thể cài Zig cục bộ bằng `python -m pip install --target .build/tools ziglang==0.13.0`.

## Xuất CargoDemo cho GitHub Pages

Chạy `python run_emu.py --export` để tạo trang tĩnh trong `.build/pages/`. Lệnh này dùng cùng danh sách tệp với máy chủ hai bo, gồm hai bản firmware `emu`, ESP-EMU và giấy phép của nó. GitHub Pages phục vụ thư mục gốc của nhánh `gh-pages`. Khi cập nhật trang, chỉ đưa nội dung bản xuất này lên nhánh đó. Không đưa toàn bộ `.build/` lên GitHub.

## Wokwi

- **VS Code** — Chạy `python build.py sim`, mở thư mục gốc trong VS Code có Wokwi rồi chọn **Wokwi: Start Simulator**. Cấu hình hai bo nằm trong [wokwi.toml](../wokwi.toml).
- **[Bản web một bo](https://wokwi.com/projects/484460747477354497)** — Chạy `python build.py export` rồi chép ba tệp trong `.build/wokwi/Gantry/` vào dự án ESP32-S3 trên Wokwi. [Sketch và sơ đồ](../wokwi-web/) dùng chung [Control.h](../firmware/Control.h) với firmware. Hai vai trò trao đổi gói ngay trong bộ nhớ. Bản này chỉ minh họa nút và LED.
- **Thử từng vai trò qua Serial** — Lệnh export cũng tạo hai thư mục `Remote/` và `Receiver/` trong `.build/wokwi/`. Chép mỗi thư mục vào một dự án ESP32-S3 riêng. Dùng `python build.py web` để biên dịch thử hai bản này. Hai tab độc lập, nhập `0` vào Serial của Receiver để mở khóa, sau đó nhập số `mask` từ Remote. Gửi `x` để ngắt tín hiệu và `0` để nhả hết nút.

Sửa sơ đồ chung tại [diagram.json](../diagram.json). Khi thử bo thật, xem [hướng dẫn đấu LED và ghép cặp](hardware.md).
