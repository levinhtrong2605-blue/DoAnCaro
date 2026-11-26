# QUYẾT ĐỊNH LUẬT CHƠI VÀ QUY ƯỚC ĐIỀU KHIỂN
> **Đồ án Cơ sở lập trình – Nhóm 10 (Trường ĐH Khoa học Tự nhiên, ĐHQG-HCM)**

Tài liệu này chốt thống nhất luật chơi Caro, quy tắc xử lý tình huống biên và bảng phím điều khiển cho cả 5 thành viên trong nhóm.

---

## 1. Quy chuẩn bàn cờ và lượt đi
- **Kích thước bàn cờ tiêu chuẩn:** `12 x 12` (144 ô, tọa độ hàng `0..11`, cột `0..11`).
- **Số người chơi:** 2 người chơi đối kháng trên cùng máy (`Player 1` cầm quân `X`, `Player 2` cầm quân `O`).
- **Quyền đi trước:** Quân **`X` luôn đi trước** khi bắt đầu ván mới (`New Game`) hoặc chơi tiếp ván mới (`Play Again`).
- **Đổi lượt:** Sau mỗi nước đặt quân hợp lệ vào ô trống, nếu ván đấu chưa kết thúc (`status == GameStatus::Playing`) thì mới chuyển lượt sang đối phương. Nếu nước đi làm ván cờ kết thúc (`XWon`, `OWon`, `Draw`) thì giữ nguyên trạng thái kết thúc, không đổi lượt.

---

## 2. Luật thắng / thua
- **Điều kiện thắng mặc định:** Người chơi tạo được chuỗi **từ 5 quân liên tiếp trở lên (`>= 5`)** cùng loại theo một trong 4 hướng đi qua nước vừa đánh:
  1. Hàng ngang (`Horizontal`: `(0, 1)`)
  2. Cột dọc (`Vertical`: `(1, 0)`)
  3. Đường chéo chính (`Main Diagonal \`: `(1, 1)`)
  4. Đường chéo phụ (`Anti-Diagonal /`: `(1, -1)`)
- **Chuỗi dài hơn 5 (overline):** Chuỗi 6, 7,... quân liên tiếp **vẫn tính thắng** (trừ khi bật tùy chọn chặn 2 đầu và cả 2 đầu chuỗi đều bị quân đối phương khóa kín).
- **Tùy chọn "Luật chặn 2 đầu" (`Settings::blockBothEnds`, mặc định: `TẮT`):**
  - Khi **TẮT** (mặc định): Cứ đủ `>= 5` quân liên tiếp là thắng, bất kể hai đầu có quân đối phương hay không.
  - Khi **BẬT** (trong mục `Settings` ở Menu chính): Nếu ngay sát trước điểm đầu **và** ngay sát sau điểm cuối của chuỗi `>= 5` quân đều là quân của đối phương (ví dụ `O X X X X X O`), chuỗi đó **chưa được tính thắng**.
  - **Lưu ý mép bàn cờ:** Cạnh biên bàn cờ **không** bị tính là quân đối phương chặn (ví dụ chuỗi `|X X X X X O` chạm biên trái và bị `O` chặn đầu phải vẫn tính **thắng**).

---

## 3. Luật hòa
- Ván đấu được xử **Hòa (`GameStatus::Draw`)** khi toàn bộ `12 x 12 = 144` ô trên bàn cờ đều đã có quân và không có chuỗi thắng hợp lệ.
- **Thứ tự ưu tiên ở nước thứ 144:** Kiểm tra thắng **trước**, kiểm tra đầy bàn **sau**. Nếu nước đi cuối cùng vừa lấp đầy ô trống thứ 144 vừa tạo thành chuỗi `>= 5` quân hợp lệ thì người vừa đánh được xử **Thắng**, không xử Hòa.

---

## 4. Quy định Lưu / Tải ván cờ (`saves/*.caro`)
- Tệp lưu luôn nằm trong thư mục `saves/` với phần mở rộng `.caro` (tự động thêm đuôi `.caro` nếu người dùng chưa gõ).
- **Quy tắc tên tệp (`isValidFilename`):**
  - Chỉ chấp nhận các ký tự chữ cái không dấu, chữ số, gạch dưới và gạch nối: `[A-Za-z0-9_-]`.
  - Độ dài phần tên gốc từ **1 đến 30 ký tự**.
  - Từ chối chuỗi rỗng, khoảng trắng, `"."`, `".."`, `".caro"`, chuỗi chỉ gồm dấu chấm hoặc ký tự đường dẫn (`/`, `\`, `:`).
- **Quy tắc tên người chơi:** Tự động loại bỏ `\r`, `\n`, cắt khoảng trắng thừa hai đầu, giới hạn tối đa **20 ký tự**, nếu bỏ trống sẽ lấy mặc định `"Player 1"` / `"Player 2"`.
- **Kiểm chứng an toàn khi tải (`loadGame`):** Đọc toàn bộ vào biến tạm `tempState`, từ chối nếu còn dữ liệu rác sau ma trận bàn cờ, kiểm tra cân bằng số quân `X`/`O`, và xác thực trạng thái `XWon` / `OWon` / `Draw` qua bộ kiểm tra luật của TV02 trước khi ghi đè ván hiện hành.

---

## 5. Bảng phím điều khiển chuẩn

| Ngữ cảnh | Phím | Chức năng |
|---|---|---|
| **Menu chính** | `W` / `S` (hoặc `↑` / `↓`) | Di chuyển thanh sáng chọn mục menu |
| **Menu chính** | `Enter` (hoặc phím `1`–`5`) | Xác nhận mục đang chọn |
| **Menu chính** | `Esc` | Thoát chương trình |
| **Trong trận (`Playing`)** | `W` / `A` / `S` / `D` (hoặc phím mũi tên) | Di chuyển con trỏ chọn ô trên bàn cờ 12x12 |
| **Trong trận (`Playing`)** | `Enter` | Đặt quân `X` hoặc `O` vào ô đang chọn |
| **Trong trận (`Playing`)** | `L` | Lưu ván cờ hiện tại (nhập tên tệp; hỏi `Y/N` nếu trùng tên) |
| **Trong trận (`Playing`)** | `T` | Tải ván cờ từ `saves/` và vẽ lại toàn bộ bàn cờ + HUD |
| **Trong trận (`Playing`)** | `Esc` | Hỏi `"Lưu trước khi thoát? (Y/N, Esc = Hủy)"` rồi về Menu |
| **Hiệu ứng kết quả** | Phím bất kỳ | Bỏ qua ngay hiệu ứng nhấp nháy kết thúc ván |
| **Sau khi kết thúc (`Result`)** | `Y` | Chơi tiếp ván mới (giữ nguyên tên và tỉ số phiên) |
| **Sau khi kết thúc (`Result`)** | `M` hoặc `Esc` | Quay về Menu chính |
| **Sau khi kết thúc (`Result`)** | `Q` hoặc `N` | Thoát hẳn chương trình |
