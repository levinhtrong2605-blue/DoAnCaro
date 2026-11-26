# DÀN Ý & NỘI DUNG CHI TIẾT BÁO CÁO CUỐI KỲ ĐỒ ÁN CỜ CARO
> **Môn học:** Cơ sở lập trình – Khoa Công nghệ Thông tin, Trường ĐH Khoa học Tự nhiên, ĐHQG-HCM  
> **Nhóm thực hiện:** Nhóm 10

---

## CHƯƠNG 1. THÔNG TIN NHÓM & TỈ LỆ ĐÓNG GÓP

| STT | Vai trò | Họ và tên / MSSV *(nhóm điền)* | Module phụ trách | Công việc hoàn thành | Tỉ lệ |
|---:|---|---|---|---|---:|
| 1 | TV01 | *(Điền tên & MSSV TV01)* | `01-core-save-load` | Thiết kế `GameState`, `initGame`, `resetGame`, `isValidGameState`; cài đặt `saveGame`/`loadGame` định dạng `.caro`, làm sạch dữ liệu & viết unit test lưu/tải | **20%** |
| 2 | TV02 | *(Điền tên & MSSV TV02)* | `02-game-rules` | Cài đặt `placeMove`, `findWinningLine` 4 hướng, tùy chọn chặn 2 đầu, `isBoardFull`, `countStones` & bộ unit test luật chơi | **20%** |
| 3 | TV03 | *(Điền tên & MSSV TV03)* | `03-effects-rendering` | Cài đặt `drawBoardFrame`, `drawCell`, `drawCursor` không nhấp nháy; thiết kế hiệu ứng nhấp nháy chuỗi thắng & banner ASCII `playResultEffect` | **20%** |
| 4 | TV04 | *(Điền tên & MSSV TV04)* | `04-gameplay-ui-stats` | Thiết kế bảng `drawHud` hiển thị tên, lượt tô màu, số quân, tỉ số phiên, phím tắt, thông báo; cài đặt `recordResult` | **20%** |
| 5 | TV05 | *(Điền tên & MSSV TV05)* | `05-menu-integration` & `common/` | Xây dựng lớp `console` đa nền tảng, `ShowMainMenu`, `Settings`, `Help`, vòng lặp máy trạng thái `ApplicationRun`, tích hợp CMake/Makefile & kiểm thử hệ thống | **20%** |
| **Tổng** | | | | | **100%** |

---

## CHƯƠNG 2. TỔNG QUAN YÊU CẦU ĐỀ BÀI

### 2.1. Yêu cầu nền tảng bắt buộc
- Ngôn ngữ **C++17**, chạy trên môi trường **Windows Console** (đồng thời tương thích POSIX/macOS để cả nhóm phát triển).
- Bàn cờ kích thước **12 x 12**, 2 người chơi luân phiên đánh quân `X` và `O` (`X` đi trước).
- Điều khiển bằng bàn phím: `W`/`A`/`S`/`D` di chuyển con trỏ, `Enter` đặt quân, `L` lưu ván, `T` tải ván, `Esc` hỏi lưu rồi về Menu.
- Kiểm tra thắng / thua / hòa ngay sau mỗi nước hợp lệ; khi kết thúc hiển thị hiệu ứng sinh động rồi cho chọn Chơi tiếp (`Y`) / Về Menu (`M`/`Esc`) / Thoát (`Q`/`N`).

### 2.2. Năm chức năng nâng cao hoàn thiện
1. **Lưu / Tải ván cờ (`Save/Load`):** Định dạng văn bản có nhãn `CARO_SAVE` + `VERSION 1`, kiểm tra tên tệp an toàn, hỏi ghi đè, chống nạp tệp hỏng hoặc gian lận trạng thái.
2. **Nhận biết Thắng / Thua / Hòa chuẩn xác:** Duyệt 4 hướng từ nước đi vừa đánh (`>= 5` quân liên tiếp), hỗ trợ tùy chọn **Luật chặn 2 đầu**, xử hòa khi đầy 144 ô.
3. **Hiệu ứng kết quả sinh động:** Nhấp nháy đổi màu trực tiếp trên chuỗi ô thắng 6 chu kỳ kết hợp banner ASCII lớn `"X WINS"` / `"O WINS"` kèm tên hoặc `"HAI BEN HOA NHAU"`, cho phép nhấn phím bất kỳ để bỏ qua.
4. **Bảng HUD thông số 2 người chơi:** Cập nhật tức thời tên người chơi, lượt hiện hành tô màu, số quân mỗi bên, tỉ số thắng/hòa trong phiên và khu vực thông báo 2 dòng.
5. **Menu chính đầy đủ:** Điều hướng `W`/`S` + `Enter` với 5 chức năng: `New Game`, `Load Game`, `Settings`, `Help`, `Exit`.

---

## CHƯƠNG 3. KIẾN TRÚC PHẦN MỀM & CẤU TRÚC DỮ LIỆU

### 3.1. Nguyên tắc thiết kế
- **Phân tách mối quan tâm (Separation of Concerns):** Tầng dữ liệu (`caro::core`), lưu trữ (`caro::storage`) và luật chơi (`caro::rules`) hoàn toàn độc lập với giao diện console (không gọi `std::cout` hay hàm vẽ).
- **Duy nhất một nguồn trạng thái (`GameState`):** Toàn bộ module dùng chung `caro::core::GameState`, không sao chép cấu trúc bàn cờ dư thừa.
- **Không dùng biến toàn cục khả biến:** Mọi trạng thái phiên làm việc được quản lý cục bộ trong `ApplicationRun()` và truyền qua tham chiếu tường minh.

### 3.2. Các cấu trúc dữ liệu cốt lõi
- `enum class Cell : int8_t { Empty, X, O }`: biểu diễn ô cờ tiết kiệm bộ nhớ.
- `enum class Player : int8_t { PlayerX, PlayerO }`: người chơi đang giữ lượt.
- `enum class GameStatus : int8_t { Playing, XWon, OWon, Draw }`: trạng thái ván cờ.
- `struct Position { int row; int col; }`: tọa độ ô cờ kèm toán tử `==`, `!=`.
- `struct GameState`: lưu `rows`, `cols`, `board` (`vector<vector<Cell>>`), `currentTurn`, `moveCount`, `status`, `lastMove`, `player1Name`, `player2Name`, `scorePlayer1`, `scorePlayer2`, `scoreDraw`.
- `struct Settings { bool blockBothEnds; bool soundEnabled; }`: cấu hình luật chặn 2 đầu và âm thanh.
- `struct SaveResult` / `struct LoadResult`: đóng gói mã kết quả (`SaveCode` / `LoadCode`) kèm chuỗi `message` mô tả chi tiết cho tầng giao diện.

---

## CHƯƠNG 4. MÃ GIẢ (PSEUDOCODE) TỪNG MODULE

### 4.1. Module 01 – Lưu và Tải ván cờ (`LoadGame`)

```text
FUNCTION LoadGame(filename, REF outState) -> LoadResult:
    IF NOT isValidFilename(filename) THEN
        RETURN {InvalidFilename, "Ten tap tin khong hop le"}

    fullPath <- "saves/" + normalizeFilename(filename)
    IF NOT FileExists(fullPath) THEN
        RETURN {FileNotFound, "Tap tin khong ton tai"}

    OPEN inFile(fullPath)
    IF NOT inFile.isOpen() THEN RETURN {CannotOpenFile, "Khong mo duoc tep"}

    tempState <- Empty GameState
    READ magic, versionTag, version
    IF magic != "CARO_SAVE" OR versionTag != "VERSION" THEN RETURN {CorruptedHeader, ...}
    IF version != 1 THEN RETURN {UnsupportedVersion, ...}

    READ dimensions, currentTurn, moveCount, status, lastMove, scores INTO tempState
    READ lineP1, lineP2
    IF player1Name OR player2Name IS EMPTY OR LENGTH > 20 THEN
        RETURN {InvalidData, "Ten nguoi choi khong hop le"}

    READ tag "BOARD"
    FOR r = 0 TO tempState.rows - 1:
        FOR c = 0 TO tempState.cols - 1:
            READ symbol ('.' -> Empty, 'X' -> Cell::X, 'O' -> Cell::O)
            IF EOF THEN RETURN {UnexpectedEOF, ...}
            IF symbol INVALID THEN RETURN {InvalidData, ...}

    IF inFile STILL HAS NON-WHITESPACE TOKEN THEN
        RETURN {InvalidData, "Du lieu du thua sau ban co"}

    IF NOT isValidGameState(tempState) THEN
        RETURN {InvalidData, "Mau thuan logic so quan va luot di"}

    // Xac thuc trang thai ket thuc qua checker cua TV02
    IF tempState.status == XWon AND NOT HasWinningLine(tempState, Cell::X) THEN
        RETURN {InvalidData, "Trang thai XWon khong khop ban co"}
    IF tempState.status == OWon AND NOT HasWinningLine(tempState, Cell::O) THEN
        RETURN {InvalidData, "Trang thai OWon khong khop ban co"}
    IF tempState.status == Draw AND NOT isBoardFull(tempState) THEN
        RETURN {InvalidData, "Trang thai Draw nhung ban chua day"}

    outState <- tempState
    RETURN {Success, "Tai van co thanh cong"}
```

### 4.2. Module 02 – Kiểm tra chuỗi thắng (`findWinningLine`) & Đặt quân (`placeMove`)

```text
FUNCTION findWinningLine(state, last, settings) -> Vector<Position>:
    IF NOT isValidPosition(state, last.row, last.col) THEN RETURN []
    target <- getCell(state, last.row, last.col)
    IF target == Empty THEN RETURN []
    opponent <- (target == X) ? O : X

    DIRECTIONS <- [(0, 1), (1, 0), (1, 1), (1, -1)]
    FOR EACH (dr, dc) IN DIRECTIONS:
        // Lui ve dau chuoi cung mau
        (startR, startC) <- (last.row, last.col)
        WHILE getCell(state, startR - dr, startC - dc) == target:
            startR <- startR - dr; startC <- startC - dc

        // Thu thap toan bo quan lien tiep theo huong (dr, dc)
        line <- []
        (r, c) <- (startR, startC)
        WHILE getCell(state, r, c) == target:
            line.append((r, c))
            r <- r + dr; c <- c + dc

        IF line.size() >= 5 THEN
            IF settings.blockBothEnds == TRUE THEN
                blockedStart <- isValidPosition(startR - dr, startC - dc) AND
                                getCell(startR - dr, startC - dc) == opponent
                blockedEnd   <- isValidPosition(r, c) AND getCell(r, c) == opponent
                IF blockedStart AND blockedEnd THEN
                    CONTINUE // Thu kiem tra cac huong con lai
            RETURN line

    RETURN []

FUNCTION placeMove(REF state, row, col, settings) -> MoveResult:
    IF state.status != Playing THEN RETURN GameOver
    IF NOT isValidPosition(state, row, col) THEN RETURN OutOfBounds
    IF getCell(state, row, col) != Empty THEN RETURN Occupied

    setCell(state, row, col, playerToCell(state.currentTurn))
    state.moveCount <- state.moveCount + 1
    state.lastMove <- {row, col}

    IF NOT findWinningLine(state, state.lastMove, settings).empty() THEN
        state.status <- (state.currentTurn == PlayerX) ? XWon : OWon
    ELSE IF isBoardFull(state) THEN
        state.status <- Draw
    ELSE
        switchTurn(state)

    RETURN Ok
```

### 4.3. Module 03 – Render không nhấp nháy & Hiệu ứng (`drawCursor` & `playResultEffect`)

```text
FUNCTION drawCursor(state, oldCursor, newCursor):
    IF oldCursor != newCursor THEN
        drawCell(state, oldCursor.row, oldCursor.col, isCursor = FALSE)
    drawCell(state, newCursor.row, newCursor.col, isCursor = TRUE)

FUNCTION playResultEffect(state, winningLine, soundEnabled):
    IF state.status IN {XWon, OWon} THEN
        FOR step = 0 TO 5:
            FOR EACH pos IN winningLine:
                drawCellStyled(pos.row, pos.col, "*X*"/"*O*", Black, CYCLE_BG[step])
            drawBannerBox("X WINS" / "O WINS", winnerName, CYCLE_COLOR[step])
            IF sleepInterruptible(160ms) THEN BREAK // Phim bat ky de bo qua
    ELSE IF state.status == Draw THEN
        FOR step = 0 TO 5:
            drawBannerBox("HAI BEN HOA NHAU", subtitle, WAVE_COLOR[step])
            IF sleepInterruptible(140ms) THEN BREAK
    ResetColor()
```

### 4.4. Module 04 – Vẽ HUD thông số (`drawHud`) & Thống kê (`recordResult`)

```text
FUNCTION drawHud(state, message):
    stonesX <- countStones(state, Cell::X)
    stonesO <- countStones(state, Cell::O)
    GotoXY(HUD_ORIGIN_X, HUD_ORIGIN_Y)
    DrawHeader("THONG TIN TRAN DAU & THONG KE PHIEN")
    DrawPlayerRow("[X] " + state.player1Name, stonesX, state.scorePlayer1, BrightRed)
    DrawPlayerRow("[O] " + state.player2Name, stonesO, state.scorePlayer2, BrightBlue)
    DrawDrawAndTotalMoves(state.scoreDraw, state.moveCount)
    IF state.status == Playing THEN
        DrawColoredCurrentTurn(state.currentTurn)
    ELSE
        DrawGameStatus(state.status)
    DrawHotkeyTable("W/A/S/D, Enter, L, T, Esc")
    SplitTwoLines(message -> line1, line2)
    DrawNotificationBox(line1, line2)
    ResetColor()
```

### 4.5. Module 05 – Menu chính (`ShowMainMenu`) & Vòng lặp ứng dụng (`ApplicationRun`)

```text
FUNCTION ShowMainMenu(REF selectedIndex, notice) -> MenuAction:
    ClearScreen(); HideCursor()
    DrawLogoASCII()
    RenderMenuItems(selectedIndex, notice)
    LOOP:
        key <- ReadKey()
        IF key IN {'W', KEY_UP} THEN
            selectedIndex <- (selectedIndex + 4) MOD 5
            RenderMenuItems(selectedIndex, notice)
        ELSE IF key IN {'S', KEY_DOWN} THEN
            selectedIndex <- (selectedIndex + 1) MOD 5
            RenderMenuItems(selectedIndex, notice)
        ELSE IF key == KEY_ENTER THEN
            RETURN ActionAt(selectedIndex)
        ELSE IF key == KEY_ESC THEN
            RETURN Exit

FUNCTION ApplicationRun() -> int:
    FixConsoleWindow(112, 34); HideCursor()
    initGame(state, 12, 12)
    screen <- Menu; resultRecorded <- FALSE

    WHILE screen != Exit:
        SWITCH screen:
            CASE Menu:
                action <- ShowMainMenu(menuIndex, menuNotice)
                HANDLE NewGame / LoadGame (loi -> quay ve Menu kem menuNotice) / Settings / Help / Exit
            CASE Playing:
                IF needsFullRedraw THEN drawBoardFrame(state, cursor); drawHud(state, hudMsg)
                key <- ReadKey()
                HANDLE W/A/S/D (drawCursor), Enter (placeMove), L (saveGame + hoi ghi de),
                       T (loadGame + redraw ban + HUD), Esc (hoi luu Y/N truoc khi ve Menu)
            CASE Result:
                recordResult(state, resultRecorded) // Chi cong diem dung 1 lan
                drawHud(state, statusToString(state.status))
                playResultEffect(state, winningLine, settings.soundEnabled)
                WAIT FOR CHOICE: 'Y' -> resetGame & Playing | 'M'/Esc -> Menu | 'Q'/'N' -> Exit

    ResetColor(); ShowCursor(); ClearScreen()
    RETURN 0
```

---

## CHƯƠNG 5. MINH HỌA GIAO DIỆN CHƯƠNG TRÌNH CHẠY THẬT

*(Khi xuất bản Word/PDF nộp cuối kỳ, nhóm chụp ảnh cửa sổ Windows Console tại 5 thời điểm dưới đây để chèn vào báo cáo):*

1. **Hình 5.1 – Màn hình Menu chính:** Logo ASCII `CARO CONSOLE`, thanh sáng màu vàng tại mục `1. New Game`, dòng thông báo bên dưới khi thử tải tệp lỗi.
2. **Hình 5.2 – Màn hình trong trận (`Playing`):** Bên trái là lưới bàn cờ `12 x 12` (quân `X` đỏ, quân `O` xanh dương, nước cuối `[O]`, con trỏ nền sáng ` + `); bên phải là bảng HUD hiện tên 2 người chơi, lượt đi, số nước, tỉ số và bảng phím tắt.
3. **Hình 5.3 – Thao tác Lưu (`L`) & Cảnh báo ghi đè (`Y/N`):** Thanh nhắc bên dưới bàn cờ yêu cầu xác nhận trước khi ghi đè tệp `.caro` đã tồn tại.
4. **Hình 5.4 – Hiệu ứng Chiến thắng (`X WINS` / `O WINS`):** 5 ô chuỗi thắng nổi bật `*X*` cùng khung banner ASCII lớn chúc mừng tên người thắng và tỉ số HUD cập nhật ngay lập tức.
5. **Hình 5.5 – Hiệu ứng Hòa cờ (`HAI BEN HOA NHAU`) & Màn hình `Settings` / `Help`:** Bàn cờ kín quân cùng khung thông báo hòa và màn hình bật/tắt luật chặn 2 đầu.

### Bố cục hiển thị thực tế khi chạy chương trình:

```text
    === CO CARO CONSOLE 12x12 (NHOM 10 - CSLT) ===
     0   1   2   3   4   5   6   7   8   9  10  11    +--------------------------------------------------+
    +---+---+---+---+---+---+---+---+---+---+---+---+  | THONG TIN TRAN DAU & THONG KE PHIEN              |
  0 |   |   |   |   |   |   |   |   |   |   |   |   |  +--------------------------------------------------+
    +---+---+---+---+---+---+---+---+---+---+---+---+  | [X] Alice                | Nuoc: 5   | Thang: 1  |
  ...                                                  | [O] Bob                  | Nuoc: 4   | Thang: 0  |
  6 |   |   |   |   |   |   |*X*|*X*|*X*|*X*|*X*|   |  | So van hoa: 0    | Tong nuoc di: 9/144           |
    +---+---+---+---+---+---+---+---+---+---+---+---+  | Ket qua: Nguoi choi X thang                      |
  7 |   |   |   |   |   |   | O | O | O | O |   |   |  +--------------------------------------------------+
    +---+---+---+---+---+---+---+---+---+---+---+---+  | PHIM TAT DIEU KHIEN:                             |
  ...                                                  | W/A/S/D (Mui ten): Di chuyen   Enter: Danh co    |
                                                       | L: Luu van co      T: Tai van  Esc  : Ve Menu    |
                                                       +--------------------------------------------------+
                                                       | +==============================================+ |
                                                       | |      __   __  __        ___ _   _ ____       | |
                                                       | |      \ \ / /  \ \      / (_) \ | / ___|      | |
                                                       | |       \ V /    \ \ /\ / /| |  \| \___ \      | |
                                                       | |       / . \     \ V  V / | | |\  |___) |     | |
                                                       | |      /_/ \_\     \_/\_/  |_|_| \_|____/      | |
                                                       | |    CHUC MUNG: Alice [X] CHIEN THANG!         | |
                                                       | +==============================================+ |
  Ket thuc van! [Y] Choi tiep  |  [M / Esc] Ve Menu chinh  |  [Q / N] Thoat game
```

---

## CHƯƠNG 6. KẾT QUẢ KIỂM THỬ

- **Biên dịch kiểm tra cảnh báo:** Biên dịch hoàn toàn sạch (`0 errors, 0 warnings`) với cờ nghiêm ngặt `g++ -std=c++17 -Wall -Wextra` và CMake (bao gồm cả cấu hình bật `-DNDEBUG -O2`).
- **Kiểm thử tự động (`./tests`):**
  - Module 01 (`Core & Save/Load`): **73 / 73** phép kiểm `CHECK` PASS.
  - Module 02 & 04 (`Game Rules & Session Statistics`): **430 / 430** phép kiểm `CHECK` PASS.
  - Tổng cộng: **503 / 503 PASS (100%)**.
- **Kiểm thử thủ công (`docs/KE_HOACH_KIEM_THU.md`):** Hoàn thành **20 / 20** kịch bản kiểm thử tích hợp (`TC01 – TC20`) đạt trạng thái `PASS`.

---

## CHƯƠNG 7. HẠN CHẾ HIỆN TẠI & HƯỚNG PHÁT TRIỂN

### 7.1. Hạn chế hiện tại
- Chế độ chơi hiện hỗ trợ 2 người trên cùng một máy tính (PvP nội bộ), chưa có chế độ đấu với máy (PvE).
- Giao diện phụ thuộc vào kích thước phông chữ của cửa sổ Console (yêu cầu cửa sổ rộng tối thiểu ~112 cột, cao ~34 dòng để hiển thị đẹp nhất).
- Chưa có chức năng đi lại nước vừa đánh (`Undo` / `Redo`) hoặc đồng hồ giới hạn thời gian suy nghĩ mỗi lượt.

### 7.2. Hướng phát triển tiếp theo
1. **Chế độ Đấu với Máy (AI):** Tích hợp thuật toán **Minimax kết hợp cắt tỉa Alpha-Beta** và bảng lượng giá mẫu tấn công/phòng thủ 4 hướng với 3 mức độ Dễ / Trung bình / Khó.
2. **Hoàn tác & Xem lại lịch sử ván đấu (`Undo/Redo & Replay`):** Lưu danh sách các `Position` theo thứ tự thời gian trong tệp `.caro` để cho phép xem lại từng nước cờ của ván đấu.
3. **Đồng hồ đếm ngược mỗi lượt:** Sử dụng luồng thời gian không chặn (`PollKey` kết hợp `std::chrono::steady_clock`) giới hạn 15–30 giây mỗi nước.
4. **Thi đấu qua mạng LAN:** Bổ sung tầng Socket TCP/IP cho phép hai máy tính trong cùng phòng thực hành kết nối thi đấu trực tiếp.
5. **Nâng cấp đồ họa GUI:** Nhờ kiến trúc tách rời hoàn toàn `caro::core`, `caro::storage` và `caro::rules` khỏi console, nhóm có thể tái sử dụng nguyên vẹn tầng lõi để gắn giao diện đồ họa **SFML** hoặc **SDL2**.
