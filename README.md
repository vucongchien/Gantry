# Gantry

Gantry dùng **hai ESP32-S3 riêng**. Tay điều khiển **TX** có 6 nút. Bộ nhận **RX** nhận lệnh qua ESP-NOW và bật 4 LED để báo hướng của hai đầu ray.

## Chạy ngay trên web

Mở một trong hai link dưới đây, không cần cài phần mềm hay đăng nhập.

| Bản chạy thử | Cách thử |
|---|---|
| **[CargoDemo · 2 ESP32-S3 ảo](https://vucongchien.github.io/Gantry/)** | Chờ **Sẵn sàng**, giữ **Z** để kiện hàng đi trái hoặc **X** để đi phải. Hai firmware truyền gói qua UART ảo. |
| **[Wokwi Web · 1 ESP32-S3](https://wokwi.com/projects/484460747477354497)** | Bấm **▶**, chờ bo khởi động rồi giữ **Z** để sáng hai LED xanh lá, **X** để sáng hai LED xanh dương. Nhả nút để tắt. |

**Khi lắp thật, dùng [sơ đồ hai bo](docs/hardware.md#sơ-đồ-đấu-thử).** Wokwi Web gộp TX và RX nên LED dùng GPIO 42, 41, 40, 39. Trên bộ nhận riêng, LED dùng GPIO 4, 5, 6, 7. Để thử [ESP-NOW giữa hai bo](https://docs.wokwi.com/guides/esp32-wifi#esp-now), dùng [Wokwi trong VS Code](#wokwi).

## Chạy trên máy Windows

| Bạn muốn làm gì? | Bắt đầu ở đâu? |
|---|---|
| Xem kiện hàng di chuyển trên ray ngay | [Mở CargoDemo bằng trình duyệt](#cargodemo) |
| Xem cách nối dây, bấm nút trên TX và nhìn LED trên RX | [Mở Wokwi trong VS Code](#wokwi) |
| Cho hai ESP32-S3 ảo điều khiển kiện hàng | [Chạy CargoDemo với hai firmware](#hai-bo) |

**Mở lại Wokwi trên máy đã cài** — Trong VS Code, chọn **File → Open Folder…** rồi mở thư mục Gantry. Chọn `diagram.json` để xem dây hoặc nhấn **F1 → Wokwi: Start Simulator** để chạy. Bấm vào sơ đồ rồi giữ **Z** để thử hai đèn xanh lá.

## Tải dự án về máy

1. Mở [Gantry trên GitHub](https://github.com/vucongchien/Gantry).
2. Chọn nút **Code** màu xanh → **Download ZIP**. Bấm chuột phải vào tệp ZIP → **Extract All…** để giải nén.
3. Mở thư mục vừa giải nén. Đi vào trong đến khi thấy `README.md`, `build.py`, `diagram.json` và thư mục `CargoDemo` nằm cạnh nhau. Đây là **thư mục gốc**.

<a name="cargodemo"></a>

## Mở CargoDemo bằng trình duyệt

Mở thư mục `CargoDemo`, bấm đúp vào `index.html` và chọn Edge hoặc Chrome. Giữ nguyên các tệp bên cạnh `index.html`. Bản này chạy logic C++ đã biên dịch sẵn, dùng được ngoại tuyến.

Chờ **Sẵn sàng**, giữ **Z** để cả hai đầu đi sang trái rồi nhả để dừng. Bạn cũng có thể nhấn giữ các nút trên màn hình.

| Điều khiển | Sang trái | Sang phải |
|---|:---:|:---:|
| Đầu trước | Q | W |
| Đầu sau | A | S |
| Cả hai đầu | Z | X |

Thử giữ **Z** rồi nhấn thêm **W**. Đầu trước nhận hai lệnh ngược nhau nên dừng, đầu sau vẫn đi trái. Chọn **Đặt lại** để đưa kiện hàng về giữa.

<a name="wokwi"></a>

## Mở Wokwi trong VS Code

### Cài lần đầu trên Windows

1. Cài [VS Code](https://code.visualstudio.com/download). Mở VS Code → nhấn **Ctrl+Shift+X** → tìm `Wokwi.wokwi-vscode` → chọn [Wokwi Simulator](https://marketplace.visualstudio.com/items?itemName=Wokwi.wokwi-vscode) phiên bản 5 trở lên → **Install**.
2. Nhấn **F1** → chọn **Wokwi: Request a New License** → **Open**. Đăng nhập Wokwi nếu được hỏi, chọn **GET YOUR LICENSE** → **Open Visual Studio Code** → **Open**. Chờ thông báo **License activated**. Xem [hướng dẫn kích hoạt](https://docs.wokwi.com/vscode/getting-started).
3. Trong VS Code, chọn **File → Open Folder…** rồi chọn **thư mục gốc** của Gantry. Mở [diagram.json](diagram.json) trong cột bên trái để xem sơ đồ. Bên trái hình là TX với 6 nút, bên phải là RX với 4 LED và 4 điện trở 330 Ω. Các nhãn ghi số chân GPIO. Dây đen nối về GND của từng bo.

**Nếu chỉ cần xem cách đấu dây, bạn có thể dừng ở đây.** Để bấm nút và thấy đèn sáng, làm tiếp các bước bên dưới.

<a name="cong-cu"></a>

### Cài công cụ tạo firmware cho hai bo

1. Cài [Python cho Windows](https://www.python.org/downloads/windows/) phiên bản 3.10 trở lên. Nếu dùng bản **Windows installer (64-bit)**, đánh dấu **Add python.exe to PATH** trước khi chọn **Install Now**.
2. Cài [Arduino IDE 2](https://www.arduino.cc/en/software/) cho tài khoản hiện tại (**Only for me**) ở thư mục mặc định. Gantry sẽ tự tìm Arduino CLI đi kèm.
3. Mở Arduino IDE → **File → Preferences**. Thêm dòng dưới vào **Additional boards manager URLs**, giữ lại các địa chỉ đã có rồi nhấn **OK**.

   ```text
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```

4. Trong Arduino IDE, chọn **Tools → Board → Boards Manager…**. Tìm `esp32`, chọn **esp32 by Espressif Systems** → phiên bản **3.3.1** → **Install**. Chờ cài xong. [Hướng dẫn của Espressif](https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html).
5. Đóng rồi mở lại VS Code để nhận Python. Mở lại thư mục gốc của Gantry. Chọn **Terminal → New Terminal** để mở cửa sổ nhập lệnh bên dưới.

### Biên dịch firmware cho Wokwi

Gõ từng lệnh dưới đây trong Terminal và nhấn **Enter** sau mỗi dòng.

```powershell
python --version
python build.py sim
```

Lệnh đầu in phiên bản Python. Lệnh sau biên dịch lần lượt `sim / Remote` và `sim / Receiver` vào `.build/sim/`. Lần đầu có thể mất vài phút. Chờ cả hai hoàn tất và dòng nhập lệnh xuất hiện lại. Không cần cắm bo hay chọn cổng COM.

### Chạy và kiểm tra đèn

1. Trong VS Code, nhấn **F1** → **Wokwi: Start Simulator**. Nếu được hỏi cấu hình, chọn [wokwi.toml](wokwi.toml) ở thư mục gốc.
2. Thả hết nút. Nếu khung Terminal đang ẩn, nhấn **Ctrl+J** để mở. Chọn **Wokwi Terminal: rx** và chờ `READY | FRONT=STOP REAR=STOP`.
3. Bấm vào vùng trống của sơ đồ để nhận phím. Nhấn **F** để xem vừa màn hình. Giữ **Z** thì hai LED xanh lá sáng, giữ **X** thì hai LED xanh dương sáng. Nhả nút thì đèn tắt. Các phím **Q, W, A, S** điều khiển từng LED theo bảng trên.

Chạy lại `python build.py sim` sau khi sửa firmware hoặc khi tải bản dự án mới.

<a name="hai-bo"></a>

## Chạy CargoDemo với hai firmware

Cài [VS Code](https://code.visualstudio.com/download) và [công cụ tạo firmware](#cong-cu). Bạn có thể bỏ qua phần Wokwi và lệnh `python build.py sim`. Trong VS Code, chọn **File → Open Folder…** mở thư mục gốc, chọn **Terminal → New Terminal** rồi chạy lệnh sau.

```powershell
python run_emu.py
```

Lần đầu cần Internet để tải ESP-EMU và biên dịch hai firmware. Khi Terminal in địa chỉ, mở [http://127.0.0.1:8787/](http://127.0.0.1:8787/) bằng Edge hoặc Chrome. Giữ Terminal mở trong lúc chạy thử. Nhấn **Ctrl+C** trong Terminal để dừng máy chủ.

Hai bo chạy `Remote.ino` và `Receiver.ino`. Gói lệnh đi qua UART ảo. CargoDemo đọc GPIO 4–7 của RX để di chuyển kiện hàng. Thử giữ **X** rồi chọn **Ngắt tín hiệu**. RX dừng sau 250 ms kể từ gói hợp lệ cuối. Chọn **Nối lại tín hiệu**, thả hết nút rồi nhấn lại.

## Nếu gặp lỗi

| Hiện tượng | Cách xử lý |
|---|---|
| Gõ `python` mở Microsoft Store hoặc báo không tìm thấy lệnh | Thử `py -3 --version`. Nếu hiện phiên bản, thay `python` bằng `py -3` trong các lệnh, ví dụ `py -3 build.py sim`. |
| Không tìm thấy `build.py` hoặc `wokwi.toml` | Dùng **File → Open Folder…** chọn đúng thư mục chứa cả hai tệp rồi mở Terminal mới. |
| Mở `diagram.json` chỉ thấy chữ | Bấm chuột phải vào tab `diagram.json` → **Reopen Editor With… → Wokwi Diagram Editor**. |
| Thiếu Arduino CLI hoặc nền tảng `esp32:esp32` | Kiểm tra Arduino IDE 2 đã cài cho tài khoản hiện tại và gói **esp32 by Espressif Systems 3.3.1** đã hiện **Installed**. [Cách cài bằng CLI](docs/development.md#hai-bo-ảo). |
| Wokwi báo thiếu `.bin` hoặc `.elf` | Chạy `python build.py sim` và kiểm tra cả hai bo biên dịch thành công. Thư mục `.build` được tạo trên máy của bạn. |
| Wokwi báo `INVALID LICENSE` | Nhấn **F1 → Wokwi: Request a New License**, kích hoạt rồi đóng và mở lại tab sơ đồ. |
| Đèn không sáng | Thả hết nút, chờ RX báo `READY`, bấm vào sơ đồ rồi giữ **Z**. Nếu hiện `NO LINK` liên tục, khởi động lại mô phỏng và kiểm tra cả hai firmware. |

**Khi lắp bo thật**, xem [cách đấu nút, LED, ghép cặp và nạp firmware](docs/hardware.md). Bản thử chỉ điều khiển LED. Không nạp bản mô phỏng lên phần cứng hoặc dùng để chạy động cơ, kéo tải.

[Hướng dẫn phát triển và kiểm thử](docs/development.md)
