# KẾ HOẠCH KIỂM THỬ HỆ THỐNG (`KE_HOACH_KIEM_THU.md`)
> **Đồ án Cơ sở lập trình – Nhóm 10 (KHTN ĐHQG-HCM)**

Tài liệu gồm **20 kịch bản kiểm thử thủ công (TC01 – TC20)** bao phủ toàn bộ luồng Menu, Điều khiển, Luật thắng/hòa, Lưu/Tải tệp, HUD/Thống kê và Hiệu ứng, đi kèm bộ **503 phép kiểm thử tự động (`./tests`)**.

---

## 1. Bảng 20 kịch bản kiểm thử thủ công

| Mã TC | Hạng mục | Các bước thực hiện | Kết quả mong đợi | Kết quả |
|---|---|---|---|---|
| **TC01** | Khởi động & Menu | Chạy `./caro` (hoặc `caro.exe`), bấm `S` / `W` và phím mũi tên Lên/Xuống | Hiển thị logo ASCII, 5 mục (`New Game`, `Load Game`, `Settings`, `Help`, `Exit`), thanh sáng di chuyển mượt và vòng tròn giữa mục đầu/cuối | PASS |
| **TC02** | New Game – Tên mặc định | Chọn `New Game`, nhấn `Enter` bỏ trống cả tên Người chơi 1 và Người chơi 2 | Bàn cờ 12x12 khởi tạo sạch, HUD hiện `[X] Player 1` và `[O] Player 2`, lượt đầu của `X`, tỉ số `0 - 0` | PASS |
| **TC03** | New Game – Giới hạn tên | Chọn `New Game`, nhập tên dài hơn 25 ký tự cho P1, nhập `"   "` cho P2 | Tên P1 tự động cắt còn tối đa 20 ký tự, không làm tràn viền khung HUD; tên P2 tự động nhận `"Player 2"` | PASS |
| **TC04** | Di chuyển biên & không nhấp nháy | Trong màn hình chơi, giữ/nhấn liên tục `W`, `A`, `S`, `D` tới sát 4 góc `(0,0)`, `(0,11)`, `(11,0)`, `(11,11)` | Con trỏ nền vàng dừng đúng tại biên `0..11`, không vượt ra ngoài mảng, khung bàn cờ không bị xóa lại nên hoàn toàn không nhấp nháy | PASS |
| **TC05** | Đặt quân & đổi lượt | Tại `(6,6)` nhấn `Enter`, di chuyển sang `(6,7)` nhấn `Enter` | Ô `(6,6)` hiện `[X]` màu đỏ, lượt chuyển sang `O`; ô `(6,7)` hiện `[O]` màu xanh dương, ô `(6,6)` bỏ ngoặc thành ` X `, số nước HUD tăng `X:1, O:1` | PASS |
| **TC06** | Đánh trùng ô đã có quân | Đưa con trỏ quay lại ô `(6,6)` đã có `X`, nhấn `Enter` | Phát tiếng cảnh báo (nếu bật âm), từ chối đặt quân, không tăng `moveCount`, không đổi lượt, HUD báo `"Nuoc di khong hop le: O (6, 6) da co quan!"` | PASS |
| **TC07** | Thắng hàng ngang (`X`) | Lần lượt đánh cho `X` tạo 5 quân liên tiếp tại `(4,2)..(4,6)`, `O` đánh ở hàng 8 | Ngay khi `X` đặt quân thứ 5, chuỗi 5 ô `*X*` nhấp nháy đổi màu 6 nhịp, hiện banner lớn `"X WINS"` kèm tên P1, tỉ số thắng của P1 tăng đúng `+1` | PASS |
| **TC08** | Thắng cột dọc sát mép (`O`) | Cho `O` đánh đủ 5 quân dọc ở cột biên phải `(0,11)..(4,11)` | Nhận diện chính xác chiến thắng của `O` sát biên, nhấp nháy 5 ô dọc, hiện banner `"O WINS"` kèm tên P2, điểm thắng P2 tăng `+1` | PASS |
| **TC09** | Thắng chéo chính & chéo phụ | Ván 1: tạo 5 quân chéo chính `(0,0)..(4,4)`. Ván 2: tạo 5 quân chéo phụ `(0,11)..(4,7)` | Cả hai hướng đường chéo đều nhận biết thắng chính xác ngay tại nước thứ 5, bao gồm ô góc bàn cờ | PASS |
| **TC10** | Chuỗi 4 chưa thắng & chuỗi 6 vẫn thắng | Tạo hai cụm `X` tại `(3,1)..(3,2)` và `(3,4)..(3,6)`, sau đó đánh `X` vào `(3,3)` | Khi mới có 3 hoặc 4 quân liên tiếp ván vẫn tiếp tục; khi đánh vào `(3,3)` nối thành 6 quân liên tiếp thì báo `X` thắng và tô sáng cả 6 ô | PASS |
| **TC11** | Luật chặn 2 đầu (Settings BẬT/TẮT) | Vào `Settings`, bật `[ BAT ]` cho Luật chặn 2 đầu. Vào trận tạo thế `O` ở `(5,1)` và `(5,7)`, `X` đánh đủ 5 quân `(5,2)..(5,6)` | Khi bật chặn 2 đầu, chuỗi `O-XXXXX-O` chưa được xử thắng, lượt chuyển sang `O`. Khi tắt trong `Settings`, thế cờ tương tự xử `X` thắng ngay | PASS |
| **TC12** | Ván cờ Hòa & hiệu ứng riêng | Đánh kín 144 ô không có chuỗi `>= 5` (hoặc nạp tệp mẫu gần đầy rồi đánh ô cuối không tạo chuỗi 5) | Báo kết quả Hòa, phát hiệu ứng sóng màu riêng cùng banner `"HAI BEN HOA NHAU"`, chỉ số `So van hoa` tăng `+1` | PASS |
| **TC13** | Bỏ qua hiệu ứng bằng phím bất kỳ | Ngay khi chuỗi thắng bắt đầu nhấp nháy, nhấn phím bất kỳ (ví dụ `Space`) | Hiệu ứng dừng ngay lập tức không bắt chờ hết 6 nhịp, màu sắc console được khôi phục chuẩn và hiện ngay dòng nhắc sau trận | PASS |
| **TC14** | Chơi tiếp (`Y`) giữ tỉ số phiên | Ở màn hình kết thúc ván (`Result`), nhấn `Y` | Bàn cờ 12x12 được xóa sạch quân để bắt đầu ván mới với `X` đi trước, giữ nguyên tên 2 người chơi và cộng dồn tỉ số các ván trước | PASS |
| **TC15** | Lưu ván (`L`) & hỏi ghi đè tệp cũ | Trong trận nhấn `L`, nhập `van_dau_01`. Sau đó nhấn `L` nhập lại `van_dau_01`, thử chọn `N` rồi thử chọn `Y` | Lần 1 tạo `saves/van_dau_01.caro` và báo thành công trên HUD. Lần 2 hỏi `"Tep 'van_dau_01.caro' da ton tai! Ghi de? (Y/N)"`; chọn `N` hủy an toàn, chọn `Y` ghi đè thành công | PASS |
| **TC16** | Từ chối tên tệp không hợp lệ | Nhấn `L`, lần lượt thử nhập `"."`, `".caro"`, `"../hack"`, `"ten co dau cach"`, và chuỗi 31 ký tự | Tất cả đều bị từ chối với thông báo lỗi rõ ràng trên HUD, không tạo tệp ngoài thư mục `saves/`, ván đang chơi giữ nguyên | PASS |
| **TC17** | Tải ván trong trận (`T`) | Đánh thêm vài nước khác, nhấn `T`, nhập `van_dau_01` | Toàn bộ khung bàn cờ 12x12 và bảng HUD được vẽ lại khớp 100% với thời điểm lưu (quân cờ, nước đi cuối `[X]`/`[O]`, lượt đi, số quân, tỉ số) | PASS |
| **TC18** | Tải ván từ Menu & xử lý tệp lỗi | Sửa tay một tệp `.caro` (thêm chữ rác cuối bàn cờ hoặc sửa `STATUS 1` khi chưa đủ 5 quân), vào Menu -> `Load Game` chọn tệp đó | Không làm sập chương trình; từ chối nạp tệp gian lận/hỏng và quay trở về Menu chính kèm thông báo lỗi cụ thể màu đỏ | PASS |
| **TC19** | Phím `Esc` trong trận | Đang chơi nhấn `Esc`: thử nhấn `Esc` lần nữa để hủy; nhấn lại `Esc` chọn `Y` để lưu rồi thoát; thử `Esc` chọn `N` | Nhấn `Esc` hủy sẽ ở lại trận; chọn `Y` lưu xong mới về Menu; chọn `N` quay thẳng về Menu chính không lưu | PASS |
| **TC20** | Màn hình `Help` & `Exit` | Từ Menu chọn `Help` xem hướng dẫn, nhấn phím bất kỳ quay lại, sau đó chọn `Exit` | Màn hình `Help` hiển thị đầy đủ luật và phím tắt; chọn `Exit` khôi phục màu sắc + con trỏ console và kết thúc với mã thoát `0` | PASS |

---

## 2. Kiểm thử đơn vị tự động (`tests`)

Chạy lệnh:
```bash
make test
# hoặc qua CMake:
cmake -B build && cmake --build build && ./build/tests
```

- **Module 01 (`test_save_load.cpp`):** `73 / 73` phép kiểm `CHECK` PASS (khởi tạo, lưu/tải tròn vòng, lọc tên người chơi chứa `\r\n` / dài quá 20 ký tự / rỗng, kiểm tra `isValidFilename`, phát hiện dữ liệu rác sau `BOARD`, xác thực `XWon`/`OWon`/`Draw`, bảo toàn trạng thái khi tệp hỏng, kiểm chứng cả khi bật `-DNDEBUG`).
- **Module 02 & 04 (`test_game_rules.cpp`):** `430 / 430` phép kiểm `CHECK` PASS (thắng ngang/dọc/2 chéo, biên và 4 góc, chuỗi 4 và chuỗi 6, luật chặn 2 đầu bật/tắt, bàn đầy 144 nước hòa, nước cuối đầy bàn tạo chuỗi thắng, đánh ô đã có quân, đánh sau khi kết thúc, `recordResult` cộng điểm đúng 1 lần mỗi ván).
- **Tổng cộng:** **`503 / 503` phép kiểm PASS (0 lỗi, 0 cảnh báo biên dịch).**
