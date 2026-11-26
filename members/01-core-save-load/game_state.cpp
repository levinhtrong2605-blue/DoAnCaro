#include "game_state.hpp"

namespace caro::core {

void initGame(GameState& state, int rows, int cols) {
    if (rows < MIN_BOARD_SIZE || rows > MAX_BOARD_SIZE) {
        rows = DEFAULT_BOARD_SIZE;
    }
    if (cols < MIN_BOARD_SIZE || cols > MAX_BOARD_SIZE) {
        cols = DEFAULT_BOARD_SIZE;
    }

    state.rows = rows;
    state.cols = cols;
    state.board.assign(rows, std::vector<Cell>(cols, Cell::Empty));

    state.currentTurn = Player::PlayerX;
    state.moveCount = 0;
    state.status = GameStatus::Playing;
    state.lastMove = {-1, -1};

    if (state.player1Name.empty()) {
        state.player1Name = "Player 1";
    }
    if (state.player2Name.empty()) {
        state.player2Name = "Player 2";
    }
}

void resetGame(GameState& state) {
    if (state.rows < MIN_BOARD_SIZE || state.rows > MAX_BOARD_SIZE ||
        state.cols < MIN_BOARD_SIZE || state.cols > MAX_BOARD_SIZE) {
        state.rows = DEFAULT_BOARD_SIZE;
        state.cols = DEFAULT_BOARD_SIZE;
    }

    state.board.assign(state.rows, std::vector<Cell>(state.cols, Cell::Empty));
    state.currentTurn = Player::PlayerX;
    state.moveCount = 0;
    state.status = GameStatus::Playing;
    state.lastMove = {-1, -1};
}

void resetScores(GameState& state) {
    state.scorePlayer1 = 0;
    state.scorePlayer2 = 0;
    state.scoreDraw = 0;
}

bool isValidPosition(const GameState& state, int row, int col) {
    return row >= 0 && row < state.rows && col >= 0 && col < state.cols;
}

Cell getCell(const GameState& state, int row, int col) {
    if (!isValidPosition(state, row, col)) {
        return Cell::Empty;
    }
    return state.board[row][col];
}

bool setCell(GameState& state, int row, int col, Cell value) {
    if (!isValidPosition(state, row, col)) {
        return false;
    }
    state.board[row][col] = value;
    return true;
}

bool isValidGameState(const GameState& state) {
    // 1. Kiểm tra kích thước bàn cờ
    if (state.rows < MIN_BOARD_SIZE || state.rows > MAX_BOARD_SIZE ||
        state.cols < MIN_BOARD_SIZE || state.cols > MAX_BOARD_SIZE) {
        return false;
    }

    if (static_cast<int>(state.board.size()) != state.rows) {
        return false;
    }

    int countX = 0;
    int countO = 0;

    for (int r = 0; r < state.rows; ++r) {
        if (static_cast<int>(state.board[r].size()) != state.cols) {
            return false;
        }
        for (int c = 0; c < state.cols; ++c) {
            Cell cell = state.board[r][c];
            if (cell == Cell::X) {
                countX++;
            } else if (cell == Cell::O) {
                countO++;
            } else if (cell != Cell::Empty) {
                // Giá trị ô cờ không hợp lệ
                return false;
            }
        }
    }

    // 2. Kiểm tra tính cân bằng nước đi giữa X và O (X luôn đi trước)
    // countX chỉ có thể bằng countO (lượt kế tiếp là X) hoặc bằng countO + 1 (lượt kế tiếp là O)
    if (countX != countO && countX != countO + 1) {
        return false;
    }

    // 3. Kiểm tra số nước đi đã đếm
    if (state.moveCount != (countX + countO)) {
        return false;
    }

    // 4. Nếu ván đang chơi, kiểm tra lượt hiện tại có khớp với số quân không
    if (state.status == GameStatus::Playing) {
        if (countX == countO && state.currentTurn != Player::PlayerX) {
            return false;
        }
        if (countX == countO + 1 && state.currentTurn != Player::PlayerO) {
            return false;
        }
    }

    // 5. Kiểm tra điểm số thống kê không âm
    if (state.scorePlayer1 < 0 || state.scorePlayer2 < 0 || state.scoreDraw < 0) {
        return false;
    }

    // 6. Kiểm tra tọa độ nước đi gần nhất nếu có
    if (state.lastMove.row != -1 || state.lastMove.col != -1) {
        if (!isValidPosition(state, state.lastMove.row, state.lastMove.col)) {
            return false;
        }
        if (state.board[state.lastMove.row][state.lastMove.col] == Cell::Empty) {
            return false;
        }
    }

    return true;
}

void switchTurn(GameState& state) {
    state.currentTurn = (state.currentTurn == Player::PlayerX) ? Player::PlayerO : Player::PlayerX;
}

Player getOpponent(Player player) {
    return (player == Player::PlayerX) ? Player::PlayerO : Player::PlayerX;
}

Cell playerToCell(Player player) {
    return (player == Player::PlayerX) ? Cell::X : Cell::O;
}

Player cellToPlayer(Cell cell) {
    return (cell == Cell::O) ? Player::PlayerO : Player::PlayerX;
}

char cellToChar(Cell cell) {
    switch (cell) {
        case Cell::X: return 'X';
        case Cell::O: return 'O';
        default:      return ' ';
    }
}

std::string statusToString(GameStatus status) {
    switch (status) {
        case GameStatus::Playing: return "Dang choi";
        case GameStatus::XWon:    return "Nguoi choi X thang";
        case GameStatus::OWon:    return "Nguoi choi O thang";
        case GameStatus::Draw:    return "Hoa co";
        default:                  return "Khong xac dinh";
    }
}

} // namespace caro::core
