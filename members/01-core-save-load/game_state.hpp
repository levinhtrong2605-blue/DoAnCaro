#pragma once

#include <vector> // Giúp tạo mảng 2 chiều co giãn
#include <string>
#include <cstdint> // Dùng kiểu số nguyên giúp tiết kiệm bộ nhớ

// Thành viên 01 sở hữu file này.
//
// Mục đích:
// - Khai báo các kiểu dữ liệu nền của trò chơi: Cell, Player, GameStatus, Position và GameState.
// - Khai báo các hàm khởi tạo, reset và kiểm tra tính hợp lệ của trạng thái ván cờ.
// - Chỉ mô tả dữ liệu; không đọc bàn phím, không in console và không chứa hiệu ứng.

namespace caro::core {

constexpr int DEFAULT_BOARD_SIZE = 12;
constexpr int MIN_BOARD_SIZE = 5;
constexpr int MAX_BOARD_SIZE = 30;
constexpr std::size_t MAX_PLAYER_NAME_LENGTH = 20;

enum class Cell : int8_t {
    Empty = 0,
    X = 1,
    O = 2
};

enum class Player : int8_t {
    PlayerX = 1,
    PlayerO = 2
};

enum class GameStatus : int8_t {
    Playing = 0,
    XWon = 1,
    OWon = 2,
    Draw = 3
};

struct Position {
    int row{-1};
    int col{-1};

    bool operator==(const Position& other) const {
        return row == other.row && col == other.col;
    }
    bool operator!=(const Position& other) const {
        return !(*this == other);
    }
};

struct GameState {
    int rows{DEFAULT_BOARD_SIZE};
    int cols{DEFAULT_BOARD_SIZE};
    std::vector<std::vector<Cell>> board;

    Player currentTurn{Player::PlayerX};
    int moveCount{0};
    GameStatus status{GameStatus::Playing};
    Position lastMove{-1, -1};

    // Thông tin người chơi & Thống kê phiên thi đấu (đồng bộ với TV04)
    std::string player1Name{"Player 1"};
    std::string player2Name{"Player 2"};
    int scorePlayer1{0};
    int scorePlayer2{0};
    int scoreDraw{0};
};

// --- Các hàm thao tác với GameState ---

void initGame(GameState& state, int rows = DEFAULT_BOARD_SIZE, int cols = DEFAULT_BOARD_SIZE);
void resetGame(GameState& state);
void resetScores(GameState& state);

bool isValidPosition(const GameState& state, int row, int col);
Cell getCell(const GameState& state, int row, int col);
bool setCell(GameState& state, int row, int col, Cell value);
bool isValidGameState(const GameState& state);

void switchTurn(GameState& state);
Player getOpponent(Player player);
Cell playerToCell(Player player);
Player cellToPlayer(Cell cell);
char cellToChar(Cell cell);
std::string statusToString(GameStatus status);

// Làm sạch tên người chơi: loại bỏ \r \n, cắt khoảng trắng hai đầu, giới hạn 20 ký tự, không để rỗng
std::string sanitizePlayerName(const std::string& rawName, const std::string& fallback = "Player");

} // namespace caro::core
