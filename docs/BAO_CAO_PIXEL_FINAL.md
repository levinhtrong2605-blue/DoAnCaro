# Caro 3.0 Pixel Edition — nội dung báo cáo nhóm 10

## Mục tiêu
Khắc phục giới hạn của giao diện CMD: nhỏ, chói, khó chọn ô. Xây dựng cửa sổ đồ họa 2D native hỗ trợ chuột, bàn co giãn, hình nền pixel, HUD và bàn phím dự phòng. Giữ nguyên engine C++17 và tổ chức 5 module; không phải viết lại đồ án từ đầu.

## Phân hệ và trách nhiệm kỹ thuật
| Module | Trách nhiệm |
|---|---|
| 01 | GameState và Save/Load v1-v4; đọc vào biến tạm, kiểm tra trước khi thay trạng thái |
| 02 | Luật thắng theo 4 hướng, 3 AI, timer, lịch sử, undo/replay |
| 03 | Layout, Painter, vẽ X/O, hiệu ứng, hình nền pixel tự vẽ |
| 04 | Session nối giao diện với engine, HUD, thống kê và Best-of |
| 05 | Menu, thiết lập, event loop, chuột/phím, các hộp thoại, quản lý màn hình |

Đây là ánh xạ kỹ thuật của code, không phải thay đổi phân công nhân sự đã chốt. Tầng `common` bọc API đồ họa Win32/GDI / X11; `caro_pixel` và `caro` là hai target chung engine.

## Các điểm có thể giải thích khi thầy hỏi
- Tọa độ ảo 1200x760, scale = min(W/1200,H/760), căn giữa. Vẽ và nhận click dùng cùng phép biến đổi; chuyển tọa độ click sang hàng/cột; kiểm tra lượt, biên, ô trống trước khi đánh. Không cần dùng WASD.
- Luật thắng: xét ngang, dọc, hai đường chéo từ nước mới; từ 5 quân liên tiếp, tùy chọn chặn cả hai đầu. GUI không tự quyết định thắng.
- AI dễ ưu tiên nước thắng, còn lại chọn hợp lệ; vừa ưu tiên thắng/chặn, heuristic; khó dùng Negamax + Alpha-Beta có giới hạn. Không tuyên bố AI bất bại.
- `steady_clock` đo thời gian thực, cập nhật clock khi đang chơi. Pause, hộp thoại, cửa sổ quá nhỏ và mất focus dừng timer. AI chịu thời gian tìm nước.
- `replaceFromSave`: kiểm tra save mới trước; nếu hợp lệ, lưu trận cũ sang tên recovery duy nhất, sau đó mới thay Session. Không ghi đè bản người dùng đang tải. Đọc được v1-v4, lịch sử thiếu chỉ bắt đầu từ mốc tải.
- BO3/5/7 tính ván hòa vào tổng ván, dừng khi đối phương không thể bắt kịp; đổi X/O giữ điểm theo người, loạt mới reset điểm.
- Win32/GDI có sẵn trên Windows, X11 trên Linux; chọn thay raylib vì môi trường không tải được. Không thêm phí. Double buffer và cache nền theo kích thước/theme giúp hạn chế nhấp nháy. Nền procedural do chương trình tự vẽ; không phân phối asset chưa rõ quyền.

## Kịch bản trình diễn
1. Mở GUI độc lập, đổi theme trong Cài đặt, bắt đầu 7x7 hoặc 13x13, BO3.
2. Rê chuột để xem quân mờ; click ô, click lại ô đã có quân, resize/F11 nếu Windows đã nghiệm thu.
3. Chơi vài nước; undo, history, replay. Tạo bản lưu, đánh thêm nước rồi Load: hủy, sau đó xác nhận để thấy bản phục hồi.
4. Bật timer, chuyển cửa sổ để game pause. Trình diễn AI ba mức và lựa chọn X/O.
5. Thắng liên tiếp 2 ván BO3; xem chuỗi thắng và người thắng chung cuộc. Loạt mới reset điểm. Về menu, mở autosave.

## Kết quả và giới hạn (08/12/2026)
- Linux Release: 6/6 CTest; 17.752 kiểm tra pixel/layout/session; Clang ASan/UBSan: 6/6 CTest.
- Sáu kịch bản GUI X11 đạt, gồm fullscreen và maximize/restore qua Openbox, chuột đúng ô khi thay đổi kích thước. Có ảnh minh chứng trong `pixel_preview/final/`.
- Console PTY: 4 script resize/menu, AI, history, nhập liệu/resize và 2 kịch bản đồng hồ đều đạt. Không còn lượt kiểm thử timer bị bỏ dở ở bản này.
- GUI fullscreen và recovery cũng đạt khi chạy executable có ASan/UBSan; không có thông báo lỗi sanitizer trong các lượt này.
- Windows chưa có toolchain/runtime để build/test; không trình bày là đã nghiệm thu Windows. Nhãn Linux không dấu; tên/tệp GUI nhập ASCII. Tài nguyên itch.io chưa tải được do DNS, ba nền procedural tự vẽ. Chi phí 0 đồng. Không thay repo gốc.

## Tài liệu nộp và trình diễn
- `README.md`: cài đặt, build, chạy và fallback console.
- `docs/PIXEL_TEST_FINAL.txt`: kết quả kiểm thử thực tế.
- `docs/WINDOWS_ACCEPTANCE.md`: checklist cần làm trên Windows trước khi khẳng định tương thích.
- `docs/PIXEL_CREDITS.md`: nguồn tài nguyên và quyền sử dụng.
- `PROGRESS.md`: nhật ký phát triển từ 2.0 đến 3.0.
