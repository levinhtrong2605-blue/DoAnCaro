# CARO 3.0 PIXEL EDITION - DEMO (bản bàn giao)

## Chay tren Windows (CMD)

Giai nen ZIP vao thu muc moi, vi du `D:\Caro_3.0\DoAnCaro`. Khong giai nen de len
D:\Caro hay D:\Caro_2.0. Mo CMD tai thu muc co CMakeLists.txt.

```cmd
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Ninja / MinGW single config: `build\caro_pixel.exe`
Visual Studio multi config: `build\Release\caro_pixel.exe`

Hoac double-click file exe sau build. Native Win32 GUI target dung Windows subsystem,
khong yeu cau CMD de choi va khong phu thuoc raylib. Neu gap loi build, chay ban
console `build\caro.exe` (hoac `build\Release\caro.exe`) de du phong.
Chay `ctest --test-dir build -C Release --output-on-failure` de test.

Linux: `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j4`
va `./build/caro_pixel` trong moi truong X11. Neu khong co X11 development headers,
console target van duoc build. Khong tu cai package hay tra phi.

**Chua co kiem thu tren Windows**. Build va smoke test GUI da chay tren Linux/Xvfb.

## Demo 2-3 phut voi nhom

1. Menu chinh -> Settings -> Forest dusk / Cosmic night / Mountain sunset.
2. New game -> 9x9 -> 2 players -> BO3 -> Start game. Bam vao o de danh, thu bam
   lai o da co quan. Thu keo thay doi kich thuoc cua so, nut F11 tren Windows de full screen.
3. Undo, History, Replay. Mo Pause; dong ho dung. Save named match, ve menu va Load.
4. New game -> AI easy/medium/hard -> chon quan X/O. Chon dong ho rieng moi nguoi
   hoac moi luot, thoi luong va quy tac timeout. Thu dau hang/xin hoa; BO3 tiep tuc
   van moi hoac doi ben X/O.
5. Khi ve menu / thoat match, tu luu `_autosave.caro`. Tiep tuc bang Load.

## Diem de trinh bay trong bao cao

- Ngon ngu C++17; van giu 5 module (du lieu/save-load; luat+AI+clock/history;
  render/effects; gameplay/stats; menu/integration). `common/pixel_window.*` dong goi
  API do hoa native. `pixel_session` goi thang cac ham core/rules/stats/storage;
  khong viet lai engine luat cho GUI.
- `pixel_layout.hpp`: toa do ao 1200x760, scale min(W/1200,H/760), letterbox,
  vi tri board va hit-test chia theo bien o. Dung chung transform ve va nhan chuot.
- `pixel_painter.cpp`: ve ban co, HUD, nut, quan X/O, last move / winning line,
  3 canh pixel do C++ ve. Double buffer tranh nhap nhay.
- `pixel_main.cpp`: vong lap su kien chuot/phim, menu/modal, steady_clock, auto-save,
  ket noi AI va replay. Timer ngung trong modal; AI tinh gio tim nuoc di.
- `CMakeLists.txt`: `caro` console, `caro_pixel` GUI va 6 test suites.
- Dinh dang save v4 khong doi, giu reader v1-v4 tu 2.0. Khong bat buoc migrate.
- Ket qua test cua ban ban giao xem `PIXEL_TEST_FINAL.txt`; khong noi da kiem tren Windows.

## Phim tat trong gameplay

WASD / mui ten + Enter hoac click chuot: danh co. U: Undo; P/Esc: Pause; L: Save;
T: Load; I: History; V: Replay; H: Draw; R: Resign. Ket qua: Y tiep, B doi ben,
M/Esc ve menu. F11: toggle fullscreen (can Windows acceptance).

## Nâng cấp checkpoint 02

- Cách nhanh trên CMD: chạy `build_pixel.cmd` trong thư mục có `CMakeLists.txt`; script build vào `build_pixel`, chạy 6 CTest rồi mở game. Nếu có lỗi, giữ nguyên thông báo và dùng bản console cũ.
- Giao diện được dịch sang tiếng Việt. Windows dùng Segoe UI và UTF-16 để vẽ dấu; chưa nghiệm thu Windows. Linux X11 core font chuyển về tiếng Việt không dấu. Tên người chơi/tệp nhập bằng ASCII.
- Tab để chọn nút, Enter xác nhận; mũi tên lên/xuống điều hướng menu. Trong bàn cờ, dùng mũi tên/WASD và Enter, hoặc chuột. Esc hủy/đóng hộp thoại.
- Cache hình nền theo theme và kích thước cửa sổ; bố cục hit-test không thay đổi. Quân mờ khi rê chuột chỉ là xem trước, chưa tính là nước đi.
- Kiểm thử lỗi chuyển từ AI người chơi O về hai người: bản lưu giờ có AI 0 1 hợp lệ.

## Checkpoint 03 - trình diễn bổ sung

- Trong ván đang chơi, bấm Tải, chọn bản lưu, hủy để giữ nguyên ván. Xác nhận "Lưu phục hồi và tải" sẽ tạo một file riêng `recovery_*.caro` trước khi thay ván. Tệp hỏng không thay ván.
- Chuyển sang cửa sổ khác khi đang chơi: game tự mở tạm dừng; bấm Tiếp tục để chạy lại đồng hồ. Thử trực tiếp Windows trong nghiệm thu.
- Đổi theme, luật mặc định, âm thanh ở Cài đặt; đóng/mở game: mặc định được giữ. Trong ván hiện tại không thay luật đã lưu.
- Kết quả BO3: đánh thắng hai ván, màn hình báo người thắng chung cuộc; Loạt mới reset điểm. Hình minh chứng thực tế trong `pixel_preview/checkpoint03/`.
- Log mới: `PIXEL_TEST_03.txt`. `PIXEL_TEST_02.txt` là lịch sử.

## Bản bàn giao cuối

- Lần đầu chạy `build_pixel.cmd`; các lần sau có thể dùng `PLAY_CARO.cmd`. Khi sửa mã, chạy lại `build_pixel.cmd`.
- Linux đã kiểm thử F11, nút toàn màn hình, maximize/restore và click đúng ô qua Openbox ở 1600×1000. Windows vẫn cần nghiệm thu.
- Minh chứng mới: `pixel_preview/final/`, gồm ảnh từ chương trình thực tế.
