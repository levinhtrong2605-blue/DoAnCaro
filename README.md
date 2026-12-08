# ĐỒ ÁN CƠ SỞ LẬP TRÌNH – CARO 3.0 PIXEL EDITION (C++17)
> **Nhóm 10 – Khoa Công nghệ Thông tin, Trường ĐH Khoa học Tự nhiên, ĐHQG-HCM**

**Caro 3.0 — bản bàn giao mã nguồn, 08/12/2026.** Game đồ họa native chạy trên Windows (Win32/GDI), Linux (X11) và macOS (Cocoa), dùng chuột và bàn phím, ba hình nền pixel tự vẽ. Giữ nguyên 5 module C++17 và bản console 2.0 dự phòng. Không cần tải engine hoặc tài nguyên trả phí.

## Bản 3D (Caro 3D Edition) – mới

Bản đồ hoạ 3D thật dùng [raylib 5.5](https://www.raylib.com) (OpenGL 3.3): bàn cờ gỗ 3D xoay được, ánh sáng và sương mù bằng shader, 4 chủ đề cảnh sống động, hiệu ứng rơi/nảy/pháo hoa, nhạc nền 8-bit, avatar pixel và gợi ý nước nguy hiểm. Dùng chung luật, AI, đồng hồ và file lưu (`saves/`) với bản Console và Pixel. Bản Pixel 2D vẫn build như cũ; bản 3D chỉ build khi bật `CARO_BUILD_3D`.

| Hệ điều hành | Cách chạy (lần đầu tự tải raylib, cần internet một lần) |
|---|---|
| Windows | `build_3d.cmd` (cần CMake + Visual Studio C++ hoặc MSYS2 MinGW); lần sau: `PLAY_CARO_3D.cmd` |
| macOS | `sh build_3d.sh` hoặc bấm đúp `PLAY_CARO_3D.command` (cần Xcode CLT + `brew install cmake`) |
| Linux | `sudo apt install build-essential cmake git libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev` rồi `sh build_3d.sh` |

Đã có raylib cài sẵn (`brew install raylib`, MSYS2 `mingw-w64-x86_64-raylib`) thì CMake dùng luôn, hoặc build bằng Makefile: `make 3d && ./caro_3d`. Chi tiết tính năng, phím tắt và cấu trúc mã: [docs/CARO_3D.md](docs/CARO_3D.md). Ảnh chụp: [docs/3d_preview](docs/3d_preview).

![Caro 3D – thắng ván, pháo hoa](docs/3d_preview/04_win_fireworks.png)

## Chạy nhanh bản đồ họa (Windows CMD)
Giải nén vào thư mục mới, không ghi đè 2.0, rồi chạy:

```cmd
cd /d D:\Caro_3.0\DoAnCaro
build_pixel.cmd
```

Script cần CMake và compiler C++17 đã có trên máy; build, chạy 7 CTest, rồi mở cửa sổ game. Sau khi build thành công, dùng `PLAY_CARO.cmd` để mở lại nhanh, giữ thư mục làm việc đúng nơi lưu game. Nếu sửa code, chạy lại `build_pixel.cmd`. Hướng dẫn và kết quả thực tế: [PIXEL_DEMO](docs/PIXEL_DEMO.md), [PIXEL_TEST_FINAL](docs/PIXEL_TEST_FINAL.txt), [Báo cáo nhóm](docs/BAO_CAO_PIXEL_FINAL.md). **Chưa kiểm thử trực tiếp Windows.** Phần 1–6 bên dưới mô tả bản Console 2.0 dự phòng (vẫn được giữ), không phải giao diện Pixel.

## Chạy nhanh bản đồ họa (macOS / Linux)

Cần trình biên dịch C++17 và CMake:

- **macOS:** `xcode-select --install` (Command Line Tools) và `brew install cmake`. Không cần XQuartz.
- **Linux (Ubuntu/Debian):** `sudo apt install build-essential cmake pkg-config libx11-dev libxft-dev` (libxft-dev không bắt buộc, nhưng có nó thì chữ tiếng Việt hiện đủ dấu).

```sh
cd ~/DoAnCaro
sh build_pixel.sh        # build, chạy 7 CTest, mở game
sh play_caro.sh          # các lần sau: mở lại nhanh
```

Trên macOS có thể bấm đúp `PLAY_CARO.command` trong Finder (lần đầu chạy `chmod +x PLAY_CARO.command` nếu bị chặn). Không có CMake thì dùng Makefile: `make pixel && ./caro_pixel` (`make test-pixel` để chạy test giao diện). Toàn màn hình trên macOS: nút xanh của cửa sổ, nút "F11 / Toàn màn" hoặc Ctrl+Cmd+F; Cmd+Q hỏi xác nhận như nút Thoát.

| Hệ điều hành | Backend đồ họa | Tệp mã nguồn |
|---|---|---|
| Windows | Win32 + GDI | `common/pixel_window.cpp` |
| Linux | X11 (+ Xft cho chữ có dấu, nếu có) | `common/pixel_window.cpp` |
| macOS | Cocoa + Core Graphics (Retina, hiển thị đủ dấu tiếng Việt) | `common/pixel_window_mac.mm` |

Logic game, AI, lưu/tải và giao diện vẽ dùng chung cho cả ba hệ điều hành; chỉ lớp `Window` khác nhau. Đã build và chạy thật trên macOS (Apple Silicon, Apple clang 17): 6/6 CTest pass, giao diện Retina, chữ có dấu, bấm chuột đặt quân đúng ô. Trên Linux: build bằng CMake và Makefile, 6/6 CTest pass, các smoke test GUI X11 (x11, series, extended) pass, chữ có dấu qua Xft. Windows: mã Win32 giữ nguyên, chưa chạy lại trên máy Windows.

## 1. Tính năng

- Giao diện sáng, X đỏ/O xanh, bàn cờ căn giữa và HUD hai bên. Căn lại khi kích thước vùng hiển thị thay đổi; cảnh báo nếu cửa sổ quá nhỏ. Nước gần nhất được đánh dấu; con trỏ nền vàng.
- Bàn mới 7×7, 9×9, 11×11, 13×13. X đi trước; thắng khi có ít nhất 5 quân liên tiếp theo 4 hướng. Tùy chọn luật chặn hai đầu trong Settings. Hòa nếu đầy bàn mà không có người thắng.
- Hai người chơi local hoặc một người đấu máy: Dễ (chọn ngẫu nhiên có ưu tiên nước thắng), Vừa (đánh giá và chặn), Khó (Negamax + Alpha-Beta, giới hạn thời gian/nút). Chọn X/O khi đấu máy.
- Đồng hồ: không giới hạn, toàn ván, riêng từng người hoặc mỗi lượt; chọn thời lượng. Hết giờ toàn ván: hòa; hết giờ riêng: thua; hết giờ mỗi lượt: tùy chọn thua hoặc mất lượt. Đồng hồ ngừng khi xem menu phụ, lưu/tải, tạm dừng hoặc cửa sổ quá nhỏ.
- Đầu hàng có xác nhận, xin hòa (PvP: người còn lại xác nhận; PvE: máy chấp nhận), tự lưu khi thoát, hoàn tác, lịch sử nước đi và xem lại từng bước.
- Chơi tự do hoặc Best of 3/5/7. Ván hòa vẫn tính vào tổng số ván. Dừng sớm khi đối phương không thể bắt kịp; nếu hết số ván và điểm bằng nhau, hòa chung cuộc. Đổi X/O giữa các ván giữ điểm theo tên người chơi; X luôn đi trước.

## 2. Biên dịch và chạy (Windows CMD)

Giải nén ZIP để có thư mục `DoAnCaro`. Mở CMD tại thư mục đó. Ví dụ nếu giải nén vào thư mục mới `D:\Caro_3.0`:

```bat
cd /d D:\Caro_3.0\DoAnCaro
g++ --version
```

Cần MinGW-w64 có `g++` hỗ trợ C++17 (khuyến nghị GCC 9 trở lên) hoặc Visual Studio 2019/2022 + CMake.

### Cách 1 – g++ trực tiếp, không cần Make

```bat
g++ -std=c++17 -Wall -Wextra -I. -Icommon -Imembers/01-core-save-load -Imembers/02-game-rules -Imembers/03-effects-rendering -Imembers/04-gameplay-ui-stats -Imembers/05-menu-integration common/console.cpp members/01-core-save-load/game_state.cpp members/01-core-save-load/save_load.cpp members/02-game-rules/win_checker.cpp members/02-game-rules/game_rules.cpp members/02-game-rules/ai_player.cpp members/03-effects-rendering/console_render.cpp members/03-effects-rendering/effect.cpp members/04-gameplay-ui-stats/game_screen.cpp members/04-gameplay-ui-stats/statistics.cpp members/05-menu-integration/main_menu.cpp members/05-menu-integration/application.cpp members/05-menu-integration/main.cpp -o caro.exe
caro.exe
```

Nếu `g++` không được nhận diện, kiểm tra việc cài compiler và PATH. Không chạy game từ thư mục khác nếu muốn giữ `saves/` cùng dự án.

### Cách 2 – CMake

```bat
cmake -S . -B build
cmake --build build --config Release
build\Release\caro.exe
build\Release\tests.exe
build\Release\layout_tests.exe
build\Release\clock_tests.exe
build\Release\ai_tests.exe
build\Release\history_tests.exe
```

Có thể chạy đồng thời năm bộ test bằng `ctest --test-dir build -C Release --output-on-failure`.

Các đường dẫn `build\Release\` dành cho Visual Studio (multi-config). Với generator single-config, dùng `build\caro.exe`, `build\tests.exe`, v.v. Thư mục làm việc khi chạy vẫn là thư mục gốc dự án. Nếu dùng MinGW và muốn chỉ định generator, cấu hình một thư mục build mới bằng `cmake -S . -B build-mingw -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release`.

Khuyến nghị cửa sổ terminal ít nhất 112 cột × 34 hàng để bố cục rộng. Nếu thấy cảnh báo nhỏ quá, phóng to cửa sổ hoặc giảm kích thước font Console. Không có yêu cầu bật toàn màn hình.

### Linux/macOS

```sh
make -j2 all
./tests
make test-layout test-clock test-ai test-history
./caro
```

Các script `qa/smoke_*.py` cần Python 3 và POSIX PTY (không phải bài kiểm thử Windows). Có thể chạy từng script từ thư mục gốc sau khi build `caro`.

## 3. Điều khiển

| Màn hình | Phím | Tác dụng |
|---|---|---|
| Menu | W/S hoặc ↑/↓, Enter | Chọn và xác nhận |
| Menu chính | 1–5 | New Game, Load Game, Settings, Help, Exit |
| Đang chơi | WASD hoặc mũi tên, Enter | Di chuyển, đánh quân |
| Đang chơi | L / T | Lưu / tải |
| Đang chơi | R / H | Đầu hàng / xin hòa, Y/N xác nhận |
| Đang chơi | P hoặc Esc | Tạm dừng; P/Esc tiếp tục; Y lưu tên riêng và về menu; N tự lưu rồi về menu |
| Đang chơi | U | Hoàn tác một nước và các lượt mất sau đó; PvE hoàn tác về trước nước của người, gồm phản hồi của máy |
| Đang chơi hoặc kết quả | I | Xem lịch sử (W/S cuộn, I/Esc quay lại) |
| Đang chơi hoặc kết quả | V | Xem lại (A/D lùi/tiến, V/Esc quay lại) |
| Kết quả | Y / B | Ván tiếp theo / đổi bên và chơi tiếp; nếu series đã kết thúc, bắt đầu series mới |
| Kết quả | M / Esc, Q / N | Tự lưu rồi về menu / thoát |

Hoàn tác chỉ cho phép khi ván đang chơi và khôi phục đồng hồ ngay trước nước được hoàn tác. Không hoàn tác riêng nước mở đầu của máy. Lịch sử và replay chỉ thuộc ván hiện tại, không thay đổi bàn đang chơi.

## 4. Cấu trúc dự án

```text
DoAnCaro/
  common/                     Console Win32 + ANSI/termios, test framework
  members/
    01-core-save-load/         GameState, lưu/tải
    02-game-rules/             Luật, kiểm tra thắng, timer, AI, lịch sử/undo
    03-effects-rendering/      Bố cục động, vẽ bàn, hiệu ứng
    04-gameplay-ui-stats/       HUD, tỉ số và series
    05-menu-integration/       Menu, vòng lặp ứng dụng
  docs/                       Tài liệu gốc và nhật ký kiểm thử
  qa/                         Kiểm thử bổ sung
  saves/                      Tệp .caro, tự tạo khi lưu
  CMakeLists.txt
  Makefile
  README.md
  CHANGELOG.md
  PROGRESS.md
```

## 5. Lưu và tải

Tên tệp gồm A-Z, a-z, 0-9, `_`, `-`, dài 1–30 ký tự (có thể nhập thêm `.caro`); không dùng tên thiết bị dành riêng của Windows như CON, NUL, PRN, AUX, COM0–COM9, LPT0–LPT9. Tên người chơi giới hạn 20 byte UTF-8, không cắt giữa một ký tự UTF-8 hợp lệ. Hộp nhập tên/tên tệp giữ nội dung khi đổi kích thước; Backspace xóa ký tự cuối, Enter xác nhận, Esc xóa nội dung và kết thúc nhập (tên người chơi rỗng dùng tên mặc định). Tự lưu vào `saves/_autosave.caro` khi thoát ván bình thường; không bảo đảm khôi phục sau mất điện hoặc buộc tắt tiến trình. Lưu qua tệp tạm, đọc và kiểm tra đầy đủ vào biến tạm trước khi thay trạng thái.

Save v4 bổ sung series và các lượt đã ghi (nước đánh hoặc mất lượt, trạng thái đồng hồ trước lượt); đọc được v1–v3, gồm bàn 12×12 cũ. Ván tải từ bản cũ không có thứ tự nước đi: dùng chính bàn được tải làm mốc, không dựng lại lịch sử giả. Chỉ các nước sau mốc có thể xem lại/hoàn tác. Lịch sử được giới hạn 100.000 sự kiện; nếu vượt giới hạn sẽ lấy trạng thái hiện tại làm mốc mới. Bản executable cũ không đọc được save v4.

## 6. Kiểm thử và giới hạn

Các test gốc vẫn được giữ. Xem `PROGRESS.md`, `docs/TEST_RELEASE_2.0.txt` để biết những kiểm thử thực sự đã chạy. AI Khó tìm kiếm có giới hạn nên không bảo đảm bất bại. Kiểm thử trên Linux không thay thế kiểm thử giao diện Windows, đặc biệt là màu sắc, thao tác resize và lưu đè. Các tài liệu báo cáo/thiết kế v1 trong `docs/` và README của từng thành viên là tài liệu lịch sử, có thể chứa thông số cũ.

Danh sách nghiệm thu thủ công Windows (chưa chạy): `docs/WINDOWS_ACCEPTANCE.md`.

# Caro 3.0 - Pixel Edition (bản bàn giao)

Phien ban GUI native C++17 duoc bo sung song song voi console 2.0. Khong can tai
raylib tren Windows: su dung Win32/GDI; Linux su dung X11 neu co header/library.
Xem [huong dan build va demo Pixel Edition](docs/PIXEL_DEMO.md),
[credits](docs/PIXEL_CREDITS.md) va [test](docs/PIXEL_TEST_FINAL.txt).

Windows CMD (trong thu muc moi chua CMakeLists.txt):

```cmd
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
build\caro_pixel.exe
```

Neu dung Visual Studio, chay `build\Release\caro_pixel.exe`.
`caro.exe` console van duoc giu. Dung `ctest --test-dir build -C Release --output-on-failure`.
Windows GUI chua duoc build/kiem tra tren may Windows; Linux GUI da duoc chay that qua Xvfb va Openbox (fullscreen, maximize/restore).

Cách nhanh: mở CMD tại thư mục mới và chạy `build_pixel.cmd` (tự build, test rồi mở GUI). Script chưa được chạy trên Windows ở môi trường kiểm thử hiện tại.

Checkpoint 03: tải trong trận cần xác nhận và tạo `recovery_*.caro` riêng; chuyển cửa sổ tự tạm dừng; mặc định theme/âm thanh/luật lưu trong `pixel_settings.dat`. Giữ save v1-v4 tương thích theo hướng nâng cấp. Không bao gồm executable Windows đã build.
