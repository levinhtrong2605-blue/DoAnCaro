# Changelog — Caro 2.0

## 3.2.0 — Nâng cấp đồ hoạ Caro 3D (08/12/2026)
- Luật chơi, API giữa Scene và Session, phím tắt và chế độ `--shot` giữ nguyên.
- Shader mới (GLSL 330): ánh sáng tuyến tính + ACES Filmic, bóng đổ thật bằng shadow map 2048×2048 lọc PCF, vật liệu riêng cho quân (sơn mài), gỗ (satin), thiên nhiên (nhám), lá (xuyên sáng), tuyết/rêu phủ theo hướng mặt.
- Vòm trời shader có mây cụm hai lớp, mặt trời/trăng có quầng, sao + ngân hà, lens flare ở cảnh ban ngày; mặt biển shader đổi màu theo độ sâu, caustics, bọt sóng.
- Bàn cờ khung vát cạnh, rãnh lưới khắc sắc nét, Hoshi, toạ độ A–M / 1–13; quân X vát cạnh liền khối, quân O mịn hơn; cọc tiêu, ô hover, con trỏ và ô gợi ý có viền tối để nổi trên mọi nền.
- Cảnh quan chi tiết cho cả 4 chủ đề (địa hình nhấp nhô, thông nhiều tầng, cây lá rộng mùa thu, dừa, đá, dương xỉ, hoa, nấm phát sáng, hiên gỗ, hàng rào, hải âu, cá heo, đàn chim, tuyết rơi ba lớp, đèn lồng đêm).
- Texture có mipmap + lọc anisotropic 16x; HiDPI trên macOS; HUD tương phản cao, chú thích gợi ý có chấm màu; font UI atlas lớn hơn có mipmap.

## 3.1.0 — Caro 3D Edition (08/12/2026)
- Thêm bản đồ hoạ 3D `caro_3d` (thư mục `members/06-3d-edition/`) dùng raylib 5.5 / OpenGL 3.3, build trên Windows, Linux, macOS bằng `-DCARO_BUILD_3D=ON` hoặc `build_3d.sh` / `build_3d.cmd`.
- Bàn cờ gỗ 3D, camera xoay/phóng to, shader ánh sáng + sương mù, chọn ô bằng tia chuột, chơi được bằng bàn phím theo hướng camera.
- Hiệu ứng: quân rơi rồi nảy nhẹ, bụi gỗ khi chạm bàn, đường 5 quân phát sáng, giấy màu và pháo hoa khi thắng, chuyển cảnh mờ dần.
- 4 chủ đề (Đêm rừng, Bình minh, Tuyết, Biển) và chế độ đổi cảnh theo giờ máy; nền sống động: sao nhấp nháy, trăng/mặt trời di chuyển, mây trôi, cây lắc, đom đóm, tuyết rơi, sóng biển, chim bay.
- Gợi ý nước nguy hiểm (`threat_hints.cpp`, có bộ test `threat_hint_tests`), ô sáng khi rê chuột, bóng mờ quân sắp đặt, mũi tên đánh dấu nước vừa đi.
- Âm thanh tổng hợp bằng code: tiếng đặt quân, nhạc nền 8-bit tự soạn, âm thắng/thua/hoà, pháo hoa.
- Avatar pixel cho người chơi; robot AI đổi màu mắt/đèn và biểu cảm theo độ khó và diễn biến ván.
- Bản Console và Pixel không đổi; CTest mặc định thêm `threat_hint_tests` (7 bộ).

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
