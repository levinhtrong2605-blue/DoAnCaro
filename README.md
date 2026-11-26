# ĐỒ ÁN CƠ SỞ LẬP TRÌNH – CỜ CARO CONSOLE (C++17)
> **Nhóm 10 – Khoa Công nghệ Thông tin, Trường ĐH Khoa học Tự nhiên, ĐHQG-HCM**

Ứng dụng trò chơi **Cờ Caro 2 người chơi (`X` / `O`) trên bàn cờ `12 x 12`** chạy trên Windows Console (tương thích biên dịch & chạy thử trên macOS / Linux qua lớp trừu tượng nền tảng), tuân thủ chuẩn **C++17** với kiến trúc phân tầng rõ ràng và không dùng biến toàn cục khả biến.

---

## 1. Tính năng nổi bật

- **Bàn cờ 12x12 không nhấp nháy (Flicker-free Rendering):** Vẽ khung lưới một lần duy nhất; mỗi thao tác di chuyển con trỏ chỉ cập nhật 2 ô thay đổi bằng `GotoXY` + `SetColor`. Quân `X` đỏ, quân `O` xanh dương, con trỏ nền vàng sáng, đánh dấu nước đi gần nhất `[X]` / `[O]`.
- **Luật chơi đầy đủ & tùy biến:** Kiểm tra thắng/thua theo 4 hướng (`>= 5` quân liên tiếp), hỗ trợ bật/tắt **Luật chặn 2 đầu** ngay trong `Settings`, xử hòa khi đầy 144 ô (ưu tiên thắng nếu nước cuối cùng tạo chuỗi 5).
- **Lưu & Tải ván cờ an toàn (`saves/*.caro`):** Kiểm tra tên tệp nghiêm ngặt (`[A-Za-z0-9_-]`, 1–30 ký tự), hỏi xác nhận trước khi ghi đè, làm sạch tên người chơi, đọc vào biến tạm và xác thực tính toàn vẹn trạng thái trước khi áp dụng.
- **Bảng HUD & Thống kê phiên đấu:** Hiển thị trực tiếp tên 2 người chơi, lượt hiện tại tô màu, số quân `X`/`O` trên bàn, tỉ số Thắng/Hòa tích lũy trong phiên, bảng phím tắt và thông báo trạng thái.
- **Hiệu ứng kết thúc sinh động:** Nhấp nháy đổi màu chuỗi ô thắng 6 nhịp kết hợp banner ASCII lớn `"X WINS"` / `"O WINS"` kèm tên người thắng hoặc `"HAI BEN HOA NHAU"`, hỗ trợ nhấn phím bất kỳ để bỏ qua ngay.
- **Menu chính trực quan:** Điều hướng `W`/`S` + `Enter` gồm `New Game`, `Load Game` (chọn từ danh sách tệp hoặc nhập tay), `Settings`, `Help`, `Exit`.

---

## 2. Hướng dẫn Biên dịch & Chạy chương trình

### 2.1. Trên Windows (Bản nộp chính thức)

#### Cách 1: Dùng MinGW-w64 (`g++` >= 9.0)
Mở **Command Prompt** hoặc **PowerShell** tại thư mục gốc `DoAnCaro`:

```bat
:: Biên dịch chương trình chính caro.exe
g++ -std=c++17 -Wall -Wextra -I. -Icommon -Imembers/01-core-save-load -Imembers/02-game-rules -Imembers/03-effects-rendering -Imembers/04-gameplay-ui-stats -Imembers/05-menu-integration common/console.cpp members/01-core-save-load/game_state.cpp members/01-core-save-load/save_load.cpp members/02-game-rules/win_checker.cpp members/02-game-rules/game_rules.cpp members/03-effects-rendering/console_render.cpp members/03-effects-rendering/effect.cpp members/04-gameplay-ui-stats/game_screen.cpp members/04-gameplay-ui-stats/statistics.cpp members/05-menu-integration/main_menu.cpp members/05-menu-integration/application.cpp members/05-menu-integration/main.cpp -o caro.exe

:: Chạy trò chơi
.\caro.exe

:: Biên dịch và chạy bộ kiểm thử tự động tests.exe
g++ -std=c++17 -Wall -Wextra -I. -Icommon -Imembers/01-core-save-load -Imembers/02-game-rules -Imembers/04-gameplay-ui-stats members/01-core-save-load/game_state.cpp members/01-core-save-load/save_load.cpp members/02-game-rules/win_checker.cpp members/02-game-rules/game_rules.cpp members/04-gameplay-ui-stats/statistics.cpp members/01-core-save-load/test_save_load.cpp members/02-game-rules/test_game_rules.cpp -o tests.exe
.\tests.exe
```

#### Cách 2: Dùng CMake + Visual Studio 2019/2022 (MSVC) hoặc MinGW
```bat
cmake -B build
cmake --build build --config Release

:: Chạy game (Visual Studio multi-config generator):
.\build\Release\caro.exe
.\build\Release\tests.exe
```
*(Hoặc mở trực tiếp thư mục `DoAnCaro` bằng chức năng **Open a local folder** của Visual Studio 2022, chọn target `caro.exe` và nhấn `F5`).*

---

### 2.2. Trên macOS / Linux (Môi trường phát triển & kiểm thử đa nền tảng)

```bash
# Cách 1: Sử dụng Makefile
make all
./tests    # Chạy 503 unit tests tự động
./caro     # Chạy trò chơi trên Terminal (khuyến nghị cửa sổ >= 112x34)

# Cách 2: Sử dụng CMake
cmake -B build && cmake --build build
./build/tests
./build/caro
```

---

## 3. Bảng phím điều khiển

| Màn hình | Phím | Tác dụng |
|---|---|---|
| **Menu chính / Settings / Load** | `W` / `S` hoặc `↑` / `↓` | Di chuyển mục đang chọn |
| **Menu chính / Settings / Load** | `Enter` | Xác nhận mục đang chọn / Bật-tắt tùy chọn |
| **Trong trận (`Playing`)** | `W` / `A` / `S` / `D` (hoặc mũi tên) | Di chuyển con trỏ trên bàn cờ 12x12 |
| **Trong trận (`Playing`)** | `Enter` | Đánh quân `X` hoặc `O` theo lượt |
| **Trong trận (`Playing`)** | `L` | Lưu ván hiện tại vào `saves/<ten>.caro` |
| **Trong trận (`Playing`)** | `T` | Tải ván cờ từ `saves/` và vẽ lại bàn cờ + HUD |
| **Trong trận (`Playing`)** | `Esc` | Hỏi lưu ván trước khi thoát về Menu chính (`Y/N`) |
| **Hiệu ứng kết thúc** | Phím bất kỳ | Bỏ qua nhanh hiệu ứng kết quả |
| **Kết thúc ván (`Result`)** | `Y` | Chơi tiếp ván mới (giữ tỉ số phiên) |
| **Kết thúc ván (`Result`)** | `M` hoặc `Esc` | Quay về Menu chính |
| **Kết thúc ván (`Result`)** | `Q` hoặc `N` | Thoát chương trình |

---

## 4. Cấu trúc thư mục

```text
DoAnCaro/
├── CMakeLists.txt                       # Cấu hình CMake cho target `caro` và `tests`
├── Makefile                             # Makefile nhanh cho g++ / clang++
├── README.md                            # Hướng dẫn biên dịch, chạy và tổng quan dự án
├── common/
│   ├── console.hpp / console.cpp        # Lớp trừu tượng Console (Win32 API + ANSI/termios)
│   └── test_framework.hpp               # Macro kiểm thử CHECK không phụ thuộc NDEBUG
├── members/
│   ├── 01-core-save-load/               # TV01: GameState & Lưu/Tải tệp .caro
│   │   ├── game_state.hpp / .cpp
│   │   ├── save_load.hpp / .cpp
│   │   └── test_save_load.cpp
│   ├── 02-game-rules/                   # TV02: Luật đặt quân & Kiểm tra thắng/hòa 4 hướng
│   │   ├── win_checker.hpp / .cpp
│   │   ├── game_rules.hpp / .cpp
│   │   ├── game_rules_test_entry.hpp
│   │   └── test_game_rules.cpp
│   ├── 03-effects-rendering/            # TV03: Vẽ bàn cờ không nhấp nháy & Hiệu ứng ASCII
│   │   ├── console_render.hpp / .cpp
│   │   └── effect.hpp / .cpp
│   ├── 04-gameplay-ui-stats/            # TV04: Bảng HUD thông số & Thống kê tỉ số phiên
│   │   ├── game_screen.hpp / .cpp
│   │   └── statistics.hpp / .cpp
│   └── 05-menu-integration/             # TV05: Menu chính, Settings, Help & ApplicationRun
│       ├── main_menu.hpp / .cpp
│       ├── application.hpp / .cpp
│       └── main.cpp
└── docs/
    ├── QUYET_DINH_LUAT.md               # Đặc tả luật chơi & phím điều khiển
    ├── INTERFACES.md                    # Hợp đồng API giữa các module
    ├── KE_HOACH_KIEM_THU.md             # 20 kịch bản kiểm thử thủ công & kết quả unit test
    └── DAN_Y_BAO_CAO_CUOI.md            # Dàn ý chi tiết Báo cáo tổng kết đồ án Nhóm 10
```

---

## 5. Phân công nhiệm vụ Nhóm 10

| Mã TV | Phụ trách hạng mục | Module sở hữu | Tỉ lệ đóng góp |
|---|---|---|---:|
| **TV01** | Cấu trúc dữ liệu `GameState`, khởi tạo/validate trạng thái, Lưu & Tải tệp `.caro`, kiểm thử lưu trữ | `members/01-core-save-load/` | 20% |
| **TV02** | Luật đặt quân `placeMove`, duyệt chuỗi thắng 4 hướng `findWinningLine`, luật chặn 2 đầu, kiểm tra hòa | `members/02-game-rules/` | 20% |
| **TV03** | Render khung bàn cờ 12x12 không nhấp nháy, đánh dấu con trỏ/nước cuối, hiệu ứng ASCII thắng/hòa | `members/03-effects-rendering/` | 20% |
| **TV04** | Thiết kế HUD bên phải bàn cờ, đếm quân từng bên, quản lý tỉ số phiên `recordResult` | `members/04-gameplay-ui-stats/` | 20% |
| **TV05** | Platform layer `console`, Menu chính, Settings, Help, máy trạng thái `ApplicationRun`, tích hợp & QA | `common/`, `members/05-menu-integration/`, `docs/` | 20% |
