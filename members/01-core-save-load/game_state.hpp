#pragma once

#include <vector> // Giúp tạo mảng 2 chiều co giãn
#include <string>
#include <cstdint> //Dùng kiểu số nguyên giúp tiết kiệm bộ nhớ

// Thành viên 01 sở hữu file này.
//
// Mục đích:
// - Khai báo các kiểu dữ liệu nền của trò chơi: Cell, Player, GameStatus, Position và GameState.
// - Khai báo các hàm khởi tạo, reset và kiểm tra tính hợp lệ của trạng thái ván cờ.
// - Chỉ mô tả dữ liệu; không đọc bàn phím, không in console và không chứa hiệu ứng.

namespace caro::core { //Namespace tự định nghĩa, giúp phân định rõ ràng nên gọi hàm nào hoặc tránh bị collision khi merge code
// Dùng constexpr giúp cho kích thước của bàn cờ được xác định ngay tại thời điểm biên dịch và giúp tói ưu bộ nhớ hơn
constexpr int DEFAULT_BOARD_SIZE = 12; // Thiết lập kích thước tiêu chuẩn
constexpr int MIN_BOARD_SIZE = 5;   // kích thuớc tối thiểu cho một bàn cờ
constexpr int MAX_BOARD_SIZE = 30;  // Kích thước tối đa giúp tránh tràn màn hình console

// Trạng thái của một ô cờ
// Ô cờ sẽ có ba giá trị 
// Dùng enum class để đảm bảo compiler chỉ được nhận các giá trị định sẵn
enum class Cell : int8_t {
    Empty = 0, // trống
    X = 1, // đại diện cho X 
    O = 2  // đại diện cho O
};

// Người chơi
enum class Player : int8_t {
    PlayerX = 1, // Đại diện cho người đánh X
    PlayerO = 2  // Đại diện cho người đánh O
};

// Trạng thái kết quả của ván cờ
enum class GameStatus : int8_t {
    Playing = 0,
    XWon = 1,
    OWon = 2,
    Draw = 3
};

// Tọa độ trên bàn cờ
struct Position {
    // Thiết lập mặc định là chưa có nước đi nào
    int row{-1};
    int col{-1};
    // Sử dụng hai con trỏ: this và other
    // This: con trỏ đại diện cho đối tượng hiện tại 
    // Other: con trỏ đại diện cho đối tượng khác so sánh với đối tượng hiện tại 
    bool operator==(const Position& other) const {
        return row == other.row && col == other.col;
    }
    bool operator!=(const Position& other) const {
        return !(*this == other);
    }
};

// Trạng thái toàn vẹn của một ván cờ
struct GameState {
    int rows{DEFAULT_BOARD_SIZE};
    int cols{DEFAULT_BOARD_SIZE};
    std::vector<std::vector<Cell>> board;

    Player currentTurn{Player::PlayerX}; // Thiết lập X đi trước
    int moveCount{0};
    GameStatus status{GameStatus::Playing};// Kiểm tra xem là ván cờ còn đang chơi hay đã xong
    Position lastMove{-1, -1}; // Nước đi trước đó của người chơi

    // Thông tin người chơi & Thống kê phiên thi đấu (đồng bộ với TV04)
    std::string player1Name{"Player 1"};
    std::string player2Name{"Player 2"};
    int scorePlayer1{0}; // Số ván P1 thắng
    int scorePlayer2{0}; // Số ván P2 thắng
    int scoreDraw{0};    // Số ván hòa
};

// --- Các hàm thao tác với GameState ---

// Khởi tạo bàn cờ mới với kích thước rows x cols (mặc định 12 x 12)
void initGame(GameState& state, int rows = DEFAULT_BOARD_SIZE, int cols = DEFAULT_BOARD_SIZE);

// Reset ván cờ hiện tại về trạng thái ban đầu nhưng giữ nguyên kích thước và tên/điểm số
void resetGame(GameState& state);

// Reset cả điểm số của phiên chơi về 0
void resetScores(GameState& state);

// Kiểm tra tọa độ (row, col) có nằm trong biên bàn cờ không
bool isValidPosition(const GameState& state, int row, int col);

// Lấy giá trị ô cờ an toàn (nếu ra ngoài biên trả về Cell::Empty)
Cell getCell(const GameState& state, int row, int col);

// Đặt giá trị ô cờ an toàn
bool setCell(GameState& state, int row, int col, Cell value);

// Kiểm tra tính nhất quán và hợp lệ của GameState (số quân X/O, lượt, kích thước)
bool isValidGameState(const GameState& state);

// Đổi lượt người chơi
void switchTurn(GameState& state);

// Lấy đối thủ của người chơi hiện tại
Player getOpponent(Player player);

// Chuyển đổi giữa Player và Cell
Cell playerToCell(Player player);
Player cellToPlayer(Cell cell);

// Chuyển Cell thành ký tự hiển thị (' ', 'X', 'O')
char cellToChar(Cell cell);

// Chuyển chuỗi trạng thái thành văn bản tiếng Việt
std::string statusToString(GameStatus status);

} // namespace caro::core
