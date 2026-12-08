# Báo cáo nhóm — nâng cấp Caro 3.0 Pixel Edition

**Mục tiêu:** giữ lõi xử lý đồ án C++17 và 5 module, bổ sung giao diện trò chơi 2D độc lập. Console vẫn được bảo toàn. Đây là checkpoint phát triển, không thay thế nhánh GitHub chính.

## Kiến trúc và phân công kỹ thuật

| Module | Trách nhiệm | Điểm nâng cấp 3.0 |
|---|---|---|
| 01 Core / Save Load | GameState, bàn cờ, xác thực, đọc ghi tệp | Dùng lại định dạng v4, đọc v1–v4 |
| 02 Rules | Luật thắng 4 hướng, AI, thời gian, lịch sử | Dùng lại engine, không phụ thuộc giao diện |
| 03 Effects / Rendering | Vẽ bảng và hiệu ứng | pixel_layout, pixel_painter: ba cảnh, responsive, hover, last move |
| 04 Gameplay / Stats | Điều phối trận, thống kê | pixel_session: cấu hình, AI, gọi luật, ghi điểm một lần, sửa lỗi chuyển chế độ |
| 05 Menu / Integration | Menu, input, vòng lặp | pixel_main: cửa sổ, click, Tab/Enter, modal, đồng hồ |

`common/pixel_window` đóng gói Win32/GDI trên Windows và Xlib trên Linux, độc lập với luật chơi. Không gán lại phần trăm đóng góp hoặc tên thành viên: nhóm điền dựa trên công việc thực tế và ghi rõ có hỗ trợ AI nếu quy định môn yêu cầu.

## Thuật toán cần trình bày

- Tọa độ ảo 1200×760. Scale = min(width/1200, height/760). Căn giữa phần hiển thị; dùng chung View cho vẽ và kiểm tra tọa độ chuột. Tìm ô qua biên đã làm tròn, tránh lệch ô sau resize.
- Khi người chơi click ô hợp lệ, `Session::move` gọi `recordedMove` rồi `placeMove`; kiểm tra ô trống, đặt quân, dò 4 trục từ vị trí mới, cập nhật kết quả hoặc đổi lượt. Không để giao diện sửa trực tiếp bàn cờ.
- AI Easy chọn nước hợp lệ (ưu tiên thắng tức thì), Medium dùng heuristic tấn công/phòng thủ, Hard dùng negamax/alpha-beta có giới hạn node/thời gian. Không khẳng định AI tối ưu tuyệt đối.
- Thời gian dùng `steady_clock`; trừ thời gian ngay trước sự kiện và khi AI tính toán. Tạm dừng trong modal, timeout có thể thua hoặc bỏ lượt. Hết giờ bỏ lượt vẫn được lưu vào history.
- Replay tái dựng trạng thái từ lịch sử có thật, không đoán thứ tự nước đi cũ; Undo phục hồi sự kiện và đồng hồ. Đọc save v1–v4, lưu v4; kiểm tra trạng thái trước khi áp dụng.
- Double buffer và cache nền: vẽ cảnh tĩnh một lần mỗi kích thước/theme, sao chép nền sang buffer rồi vẽ bảng, HUD, nút. Không dùng file ảnh/font trả phí hoặc engine tải ngoài.

## Kịch bản demo 3 phút

1. Mở GUI, đổi ba theme trong Cài đặt, trở lại menu. Bắt đầu 9×9 BO3 hai người.
2. Rê chuột cho thấy quân mờ; click, thử click trùng, resize, hoàn tác. Lưu, tải và xem lại lịch sử.
3. Tạo trận AI, chọn O, AI tự mở đầu. Chọn đồng hồ mỗi lượt; mở Tạm dừng và kiểm tra thời gian không giảm. Thử đầu hàng/hòa, đổi quân và tiếp tục ván mới.
4. Giới thiệu bảo toàn console, C++17, bộ test, khả năng tái sử dụng engine. Nói rõ Linux GUI đã chạy thực tế, Windows GUI chưa được nghiệm thu tại thời điểm checkpoint 02.

## Kết quả QA (không tuyên bố quá mức)

6/6 bộ CTest Linux Release; 17.729 kiểm tra GUI layout/session, gồm cả lỗi AI O -> local -> save/reload. Smoke X11 thực tế: local, AI đủ 3 mức, timer, pause, resize, save/load, history/replay, keyboard, timeout bỏ lượt và xác nhận thoát. Windows cần build và kiểm tra hiển thị, Unicode, fullscreen, màu và tệp lưu. Không tuyên bố bản Windows đã chạy hoặc đảm bảo điểm số.
