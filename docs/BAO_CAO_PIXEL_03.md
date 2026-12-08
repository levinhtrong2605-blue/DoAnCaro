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

## Kết quả và giới hạn
Release Linux CTest 6/6; 17.752 kiểm tra pixel/layout/session; Clang ASan/UBSan CTest 6/6 và GUI recovery flow đạt. Các smoke GUI trên X11 chạy thật, có ảnh. Console PTY resize/AI/history đạt; smoke_clock lần chạy dài bị giới hạn thời gian, chưa có kết quả mới. Windows chưa build/test thực tế; không trình bày là đã nghiệm thu Windows. Nhãn Linux không dấu; tên/tệp GUI ASCII. Chi phí 0 đồng. Không thay repo gốc.
