# THÀNH VIÊN 01 - CORE DATA VÀ SAVE/LOAD

## Vai trò

Chịu trách nhiệm nền dữ liệu dùng chung và yêu cầu 4.1 của đề. Đây là module mà tất cả thành viên khác phụ thuộc, nên ưu tiên ổn định giao diện sớm.

## Phạm vi sở hữu

- `include/core/`, `src/core/`
- `include/storage/`, `src/storage/`
- `saves/` và đặc tả định dạng tệp
- Bản đầu của `docs/INTERFACES.md`

Không tự sửa thuật toán thắng hoặc code vẽ console; trao đổi với TV02/TV03 qua giao diện chung.

## File khung trong thư mục này

| File | Xử lý |
|---|---|
| `game_state.hpp` | Khai báo dữ liệu nền: ô cờ, kết quả, người chơi và trạng thái ván. |
| `game_state.cpp` | Khởi tạo/reset và kiểm tra tính hợp lệ của trạng thái. |
| `save_load.hpp` | Khai báo giao diện lưu/tải và cách trả lỗi cho UI. |
| `save_load.cpp` | Đọc/ghi, kiểm tra phiên bản và xác thực file save. |

Các file hiện là khung có chú thích, chưa cài đặt chức năng.

## Đầu ra phải bàn giao

1. `GameState`/kiểu dữ liệu tương đương, không gắn logic với tọa độ console.
2. Hàm tạo/reset ván mới.
3. Hàm validate trạng thái.
4. Save game khi người dùng nhấn `L` và nhập tên tệp.
5. Load game khi người dùng nhấn `T` và nhập tên tệp.
6. Mô tả định dạng save để người khác đọc/kiểm thử được.

## To-Do List

### Thiết kế

- [x] Đọc `docs/QUYET_DINH_LUAT.md`; không code trước khi chốt kích thước và luật.
- [x] Đề xuất `Cell`, `GameState`, thông tin lượt, số nước và thống kê cần lưu.
- [x] Chốt với TV02 dữ liệu tối thiểu để kiểm tra thắng.
- [x] Chốt với TV04 dữ liệu HUD/thống kê cần đọc.
- [x] Cập nhật `docs/INTERFACES.md` và báo nhóm review.

### Core

- [x] Tạo trạng thái bàn cờ rỗng hợp lệ.
- [x] Reset đầy đủ bàn cờ, lượt, số nước và trạng thái kết thúc.
- [x] Viết hàm kiểm tra kích thước, giá trị ô, lượt và số nước hợp lệ.
- [x] Đảm bảo không truy cập ngoài mảng.

### Save/load

- [x] Chọn định dạng có `magic/version` để nhận biết file hợp lệ.
- [x] Lưu: phiên bản, kích thước, lượt, số nước, bàn cờ và dữ liệu đã thống nhất.
- [x] Tự động dùng thư mục `saves/`; chuẩn hóa phần mở rộng.
- [x] Từ chối tên rỗng và ký tự đường dẫn nguy hiểm.
- [x] Kiểm tra lỗi mở/ghi/đóng tệp; không báo thành công giả.
- [x] Hỏi xác nhận trước khi ghi đè.
- [x] Load vào biến tạm, validate hoàn toàn rồi mới thay state hiện hành.
- [x] Từ chối file thiếu dữ liệu, dư dữ liệu bất thường hoặc giá trị ô sai.
- [x] Trả lỗi dạng dữ liệu để TV05/TV04 hiển thị, không in trực tiếp trong storage.

### Kiểm thử và bàn giao

- [x] Chạy D01-D08 trong `docs/KE_HOACH_KIEM_THU.md`.
- [x] So sánh state trước save và sau load.
- [x] Kiểm thử file không tồn tại, file rỗng, file sửa tay và file sai kích thước.
- [x] Nhờ TV02 kiểm tra state tải lên vẫn đánh và xét thắng đúng.
- [x] Nhờ TV04 kiểm tra HUD sau load.
- [x] Ghi hướng dẫn định dạng save và ví dụ.

## Tiêu chí nghiệm thu cá nhân

- Tải ván khôi phục chính xác từng ô và đúng lượt.
- File lỗi không làm mất ván đang chơi và không làm chương trình crash.
- Save/load không chứa lời gọi UI/console.
- Có ít nhất 8 ca test save/load, gồm 4 ca lỗi.

## Nhật ký

| Ngày | Việc đã làm | File/commit | Kết quả test | Vướng mắc |
|---|---|---|---|---|
| 28/10/2026 | Chốt cấu trúc dữ liệu, cài đặt Core & Save/Load, viết bộ test D01-D08 | game_state.hpp/cpp, save_load.hpp/cpp, test_save_load.cpp | PASS 8/8 ca kiểm thử D01-D08 | Không |

## Bàn giao cuối

- [x] Danh sách tệp đã hoàn thành: `game_state.hpp`, `game_state.cpp`, `save_load.hpp`, `save_load.cpp`, `test_save_load.cpp`
- [x] Test đã PASS: D01 - D08 (100% PASS)
- [x] Lỗi còn lại/giới hạn: Không
- [ ] Người review: TV02, TV05

