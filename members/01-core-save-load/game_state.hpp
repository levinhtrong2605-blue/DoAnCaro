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

// The clock stores durations only; wall-clock timestamps never enter a save file.
enum class AiDifficulty { None, Easy, Medium, Hard };
enum class TimerMode { None, WholeMatch, PerPlayer, PerTurn };
enum class EndReason { None, FiveInRow, BoardFull, Timeout, Resignation, AgreedDraw };
struct MatchClock {
    TimerMode mode{TimerMode::None};
    bool skipOnTimeout{false};
    std::int64_t limitMs{0};
    std::int64_t xMs{0};
    std::int64_t oMs{0};
    std::int64_t sharedMs{0};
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

// A turn event stores the clock immediately before a move or timeout skip.
// Negative coordinates denote a skipped turn (not a placed stone).
struct TurnEvent {
    Position position;
    Player player{Player::PlayerX};
    std::int64_t xMs{0}, oMs{0}, sharedMs{0};
};

struct GameState {
    int rows{DEFAULT_BOARD_SIZE};
    int cols{DEFAULT_BOARD_SIZE};
    std::vector<std::vector<Cell>> board;

    Player currentTurn{Player::PlayerX};
    int moveCount{0};
    GameStatus status{GameStatus::Playing};
    Position lastMove{-1, -1};

    AiDifficulty aiDifficulty{AiDifficulty::None};
    Player humanSide{Player::PlayerX};
    MatchClock clock;
    EndReason endReason{EndReason::None};
    bool blockBothEnds{false};
    bool soundEnabled{true};
    // A skipped turn is a turn without a stone. Keep parity even after skips.
    int skippedX{0};
    int skippedO{0};

    bool historyEnabled{false};
    Position historyBaseLast{-1,-1};
    std::vector<TurnEvent> history;
    int seriesLimit{0}; // 0 = free play; otherwise maximum number of rounds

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
void resetClock(GameState& state);
bool isValidClock(const GameState& state);
std::string endReasonToString(EndReason reason);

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
