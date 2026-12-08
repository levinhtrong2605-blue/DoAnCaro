# Changelog — Caro 2.0

## 3.0.1 — Đa nền tảng (08/12/2026)
- Thêm backend đồ họa macOS `common/pixel_window_mac.mm` (Cocoa + Core Graphics, Retina, chữ tiếng Việt có dấu).
- CMake build `caro_pixel` trên Windows, Linux và macOS (yêu cầu CMake ≥ 3.16).
- Makefile tự nhận hệ điều hành; thêm `make pixel`, `make test-pixel`. Sửa lỗi `make caro` trên Linux bị lỗi link X11.
- Linux: tự dùng Xft (nếu cài libxft-dev) để hiện chữ tiếng Việt có dấu; không có Xft thì giữ cách cũ.
- Thêm `build_pixel.sh`, `play_caro.sh`, `PLAY_CARO.command` cho Linux/macOS; `.gitattributes` giữ đúng kiểu xuống dòng.

## 2.0.0 — Bàn giao 08/12/2026
- Giữ nguyên mã nguồn chương trình checkpoint 07; không thêm tính năng ngoài phạm vi.
- Chạy lại 5 bộ kiểm thử Release và ASan/UBSan trên Linux; kiểm thử tương tác qua POSIX PTY.
- Đóng gói mã nguồn sạch, giữ tài liệu, cấu trúc 5 module và thư mục saves rỗng.
- Nghiệm thu Windows vẫn chưa thực hiện; xem docs/WINDOWS_ACCEPTANCE.md.

## Checkpoint 07 — Input and portability QA
- Hộp nhập tên/tên tệp giữ văn bản khi resize; Backspace hoạt động cả khi nhập nhanh trên POSIX.
- Không cắt giữa ký tự UTF-8 ở giới hạn tên; từ chối tên thiết bị Windows và xử lý lỗi liệt kê tệp lưu.
- Chặn thao tác chuyển ván/replay ẩn khi cửa sổ quá nhỏ ở màn hình kết quả.
- Kiểm thử thêm bằng GCC và Clang, giữ nguyên test gốc.

## Checkpoint 06 — QA and hardening
- Hộp thoại tạm dừng, đầu hàng, xin hòa và xác nhận ghi đè tự vẽ lại khi đổi kích thước cửa sổ.
- Từ chối dữ liệu đồng hồ hoặc kết quả cuối mâu thuẫn; bổ sung kiểm thử hồi quy.
- CMake 2.0.0, đăng ký 5 bộ test với CTest; chạy ASan/UBSan và kiểm thử terminal Linux.

## Checkpoint 05 — History and series
- Lịch sử lượt đánh/mất lượt, hoàn tác, replay từng bước, giao diện xem lịch sử có cuộn.
- Best of 3/5/7, đổi bên X/O giữa các ván, giữ điểm theo người chơi; hòa tính một ván, dừng sớm nếu không thể bắt kịp.
- Save v4: SERIES và HISTORY/TURN, tương thích đọc v1–v3; xác thực lịch sử trước khi áp dụng.
- Thêm test-history, smoke_history; cập nhật hướng dẫn chạy Windows CMD và phím tắt.

## Checkpoint 04 — Computer opponent
- PvP/PvE, ba độ khó, chọn quân, lưu/tải AI v3.

## Checkpoint 03 — Match clock and controls
- Bốn chế độ thời gian, đầu hàng, xin hòa, tạm dừng và autosave; save v2 giữ clock/rule/end reason.

## Checkpoint 01–02 — Console and layout
- Nền sáng, bàn cờ giữa, HUD hai bên, xử lý kích thước hiển thị, lựa chọn bàn mới 7/9/11/13.

## 3.0.0 checkpoint 01 (2026-12-08)

- Native GUI target `caro_pixel`: C++17, Win32/GDI on Windows, X11 on Linux.
- Shared engine, save format v4 and console target unchanged.
- Responsive board, clickable controls, keyboard gameplay, three original procedural pixel backgrounds.
- New game config, AI, all clock modes, undo, replay/history, save/load, series, resign/draw/pause integrated via shared engine.
- Added session/layout unit suite and X11 smoke test. Windows branch not yet verified.

## 3.0.0 checkpoint 02 (2026-12-08)

- Việt hóa giao diện; Windows dự kiến có dấu, X11 fallback không dấu.
- Cảnh pixel, bảng màu dịu hơn, tọa độ hàng/cột, quân xem trước khi rê chuột, hiệu ứng nước đi, đồng hồ cảnh báo.
- Cache nền theo kích thước/theme, điều hướng Tab/Enter, text tự co, tính thời gian ngay trước sự kiện.
- Sửa lỗi lưu/tải khi chuyển AI (người chơi O) sang hai người; định dạng v4 không đổi.
- Thêm smoke test GUI AI 3 mức, timer, keyboard, tải lại, xác nhận thoát. 6/6 CTest Linux đạt.
- Script build_pixel.cmd và hướng dẫn báo cáo; Windows vẫn cần kiểm thử trực tiếp.

## 3.0 Pixel Edition - checkpoint 03 (2026-12-08)
- Safe in-game Load confirmation with independent recovery snapshot; cancellation and invalid saves keep live state.
- Automatic pause on focus loss, persistent UI defaults, timer progress bar, AI difficulty label, explicit BO winner and result badges.
- Added GUI recovery and five-in-row/BO3 regressions and sanitizer checks. Windows execution remains unverified.

## 3.0.0 - bàn giao mã nguồn (08/12/2026)
- QA cuối: bổ sung smoke fullscreen/maximize/restore qua Openbox; kiểm thử hồi quy console/GUI và sanitizer. Không thay luật hay định dạng save.
- Sửa script CTest dùng thư mục làm việc để không phụ thuộc tùy chọn --test-dir của CMake mới; thêm PLAY_CARO.cmd mở nhanh sau build. Windows chưa nghiệm thu.
