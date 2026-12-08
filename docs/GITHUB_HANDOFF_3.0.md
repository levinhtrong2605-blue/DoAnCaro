# Caro 3.0 Pixel Edition — nhánh chia sẻ với nhóm

Nhánh: `caro-3.0-pixel` trong `levinhtrong2605-blue/DoAnCaro`.
Nguồn: `Caro_3.0_QA_verified.zip` đã bàn giao, SHA-256
`d15adf66f22e0af8880ad378a9030f2a92edf96c57e4a5b20307f586cc02c0ed`.
Nhánh được tạo từ `main` tại `44cfc7890679222d741bbde8e7808d8346225166`,
rồi nhập snapshot 3.0 để nhóm xem/sửa. Chưa merge vào `main`.

## Lấy mã nguồn để sửa

```sh
git clone --branch caro-3.0-pixel https://github.com/levinhtrong2605-blue/DoAnCaro.git DoAnCaro_3.0
cd DoAnCaro_3.0
git switch -c fix/ten-cua-ban
```

Clone này có `CMakeLists.txt` ngay tại thư mục gốc; không có lớp `DoAnCaro` lồng thêm như ZIP.
Sau khi sửa và kiểm tra, commit/push nhánh của mình rồi mở Pull Request với nhánh đích
`caro-3.0-pixel`. Cần quyền ghi để push vào repo này; nếu chưa có quyền, fork repo và
mở Pull Request từ fork. Không cần chép đè thư mục đồ án cũ.

## Chạy Windows

Trong CMD tại thư mục gốc repo:

```cmd
build_pixel.cmd
```

Các lần sau dùng `PLAY_CARO.cmd`. Cần CMake và compiler C++17.
Chạy `caro_pixel.exe` là giao diện Pixel; `caro.exe` là bản Console.

## Chạy Linux

Cần CMake, compiler C++17 và thư viện/header X11 để build GUI:

```sh
cmake -S . -B build_pixel -DCMAKE_BUILD_TYPE=Release
cmake --build build_pixel --parallel 2
(cd build_pixel && ctest --output-on-failure)
./build_pixel/caro_pixel
```

## macOS và phạm vi của nhánh

**Đây là bản 3.0, chưa có backend GUI macOS.** Không chứa phần AppKit đang thử nghiệm
của bản 3.1 và không có `build_mac.sh`. Không dùng kết quả kiểm thử Linux để kết luận
Windows/macOS đã chạy tốt. Phần nhập Console POSIX của 3.0 cũng chưa chứa bản sửa echo
mới ở 3.1; nếu cần port Mac, nhóm nên thực hiện ở nhánh riêng.

## Xác minh khi đưa lên GitHub

- Kiểm tra CRC ZIP: đạt; 146 tệp nguồn/tài liệu/ảnh được nhập.
- Giữ nguyên mã C++/header/script/ảnh của archive; Git chuẩn hóa CRLF thành LF khi lưu text.
- Chỉ thêm ghi chú đầu README và tài liệu bàn giao/kiểm thử của lượt push.
- GCC 14.2, `-std=c++17 -O2 -Wall -Wextra`: build Console và sáu executable test thành công.
- Sáu bộ test chạy trực tiếp: 6/6 đạt. Log: [TEST_GITHUB_IMPORT_3.0.txt](TEST_GITHUB_IMPORT_3.0.txt).
- Môi trường lượt push không có CMake hoặc header X11, nên không chạy lại CMake/GUI.
  Kết quả GUI/sanitizer từ các lượt trước được giữ nguyên trong tài liệu lịch sử.
- Chưa build/chạy Windows trong lượt này. Không thêm workflow hoặc dịch vụ có phí.

## Tài liệu để nhóm đọc trước

- [README](../README.md): cách build và sử dụng.
- [Báo cáo kỹ thuật](BAO_CAO_PIXEL_FINAL.md): kiến trúc năm module và nội dung trình bày.
- [Kịch bản demo](PIXEL_DEMO.md): thao tác trình diễn.
- [Nguồn tài nguyên](PIXEL_CREDITS.md): nền procedural và quyết định giấy phép.
