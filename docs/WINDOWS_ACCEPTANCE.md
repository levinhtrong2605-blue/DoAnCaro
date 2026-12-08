# Nghiệm thu trên Windows — chưa thực hiện

Môi trường hiện tại chỉ có Linux. Dưới đây là checklist để xác nhận thực tế bằng Windows Terminal và Console Host nếu có. Không đánh dấu PASS khi chưa chạy.

| Kiểm tra | Kỳ vọng | Trạng thái |
|---|---|---|
| Build g++/MSVC bằng CMD theo README | Biên dịch C++17, chạy được | Chưa chạy |
| CTest 6 bộ | Không lỗi | Chưa chạy |
| Menu và bàn 7/9/11/13 | Nền sáng, X đỏ/O xanh, HUD hai bên | Chưa chạy |
| Maximize, F11 (nếu terminal hỗ trợ), restore, resize nhỏ rồi lớn | Không chồng màn hình; cửa sổ quá nhỏ không nhận nước đánh | Chưa chạy |
| Resize khi nhập tên/tên tệp; thử tên tiếng Việt, Backspace và Enter | Giữ văn bản, không lỗi hiển thị hoặc ký tự | Chưa chạy |
| Resize trong pause/đầu hàng/xin hòa/ghi đè | Hộp thoại vẽ lại, không chạy đồng hồ | Chưa chạy |
| Save hai lần cùng tên, từ chối rồi đồng ý ghi đè | Giữ bản cũ khi từ chối, tải bản mới khi đồng ý | Chưa chạy |
| Tải save v1 bàn 12×12, lưu lại v4 | Giữ bàn/điểm, lịch sử chỉ từ mốc tải | Chưa chạy |
| Đồng hồ 4 chế độ, hết giờ và tạm dừng | Đúng luật, không cộng điểm hai lần khi tải kết quả | Chưa chạy |
| AI cả 3 mức, chọn X/O | Nước hợp lệ, máy chỉ đi lượt của mình | Chưa chạy |
| Undo/Replay/BO3/5/7/đổi bên | Đúng lịch sử, đồng hồ và điểm | Chưa chạy |
| Thoát về menu, tự lưu, tải lại | Không còn bàn/HUD cũ, giữ dữ liệu | Chưa chạy |

Lưu ý: trình nhập tên/tên file đã được chuyển sang vẽ lại theo kích thước; kiểm thử POSIX đã đạt, nhánh Win32 dùng sự kiện Unicode vẫn chưa được biên dịch/chạy trực tiếp trên Windows. Bảng màu phụ thuộc cấu hình terminal, cần kiểm tra tương phản thực tế. Không cần cài phần mềm trả phí.

## GUI Pixel Edition - bổ sung checkpoint 03 (tất cả chưa chạy Windows)

| Kiểm tra | Kỳ vọng |
|---|---|
| `build_pixel.cmd` | Build và chạy 6 CTest, mở cửa sổ `caro_pixel.exe` |
| F11 / maximize / restore | Hit-test đúng, bàn không tràn |
| Alt+Tab / thu nhỏ | Pause tự động, chỉ chạy đồng hồ khi bấm Tiếp tục |
| Load khi đang chơi, hủy / tệp hỏng / hợp lệ | Giữ trận khi hủy/lỗi; tạo recovery riêng trước khi tải thành công |
| Cài đặt rồi khởi động lại | Theme, âm thanh, luật mặc định được giữ |
| Tiếng Việt có dấu | Nhãn Segoe UI không lỗi; nhập tên/tệp GUI hiện giới hạn ASCII |
| BO3 hai lần thắng | Báo người thắng chung cuộc, reset điểm khi Loạt mới |

## Bản bàn giao 08/12/2026
Linux Openbox đã đạt fullscreen, restore, maximize/unmaximize và đánh đúng 3 ô sau chuyển trạng thái. Đây không phải nghiệm thu Windows. `PLAY_CARO.cmd` mở lại executable đã build, hoặc gọi `build_pixel.cmd` nếu chưa có. Cả hai script CMD vẫn chưa chạy trên Windows.
