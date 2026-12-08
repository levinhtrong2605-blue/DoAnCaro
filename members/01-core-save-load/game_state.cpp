#include "game_state.hpp"

namespace caro::core {

std::string sanitizePlayerName(const std::string& rawName, const std::string& fallback) {
    std::string cleaned;
    cleaned.reserve(rawName.size());
    for (char ch : rawName) {
        if (ch == '\r' || ch == '\n') {
            continue;
        }
        if (ch == '\t') {
            cleaned.push_back(' ');
        } else {
            cleaned.push_back(ch);
        }
    }

    const auto first = cleaned.find_first_not_of(' ');
    if (first == std::string::npos) {
        return fallback.empty() ? "Player" : fallback.substr(0, MAX_PLAYER_NAME_LENGTH);
    }
    const auto last = cleaned.find_last_not_of(' ');
    cleaned = cleaned.substr(first, last - first + 1);

    if (cleaned.size() > MAX_PLAYER_NAME_LENGTH) {
        // Preserve complete UTF-8 sequences at the existing byte limit.
        std::size_t end = MAX_PLAYER_NAME_LENGTH;
        while (end > 0 && (static_cast<unsigned char>(cleaned[end]) & 0xC0) == 0x80) --end;
        cleaned.resize(end);
        const auto trimEnd = cleaned.find_last_not_of(' ');
        if (trimEnd == std::string::npos) {
            return fallback.empty() ? "Player" : fallback.substr(0, MAX_PLAYER_NAME_LENGTH);
        }
        cleaned.resize(trimEnd + 1);
    }

    return cleaned;
}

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
    state.endReason = EndReason::None;
    state.skippedX = state.skippedO = 0;
    state.history.clear();
    state.historyBaseLast = {-1,-1};
    resetClock(state);

    state.player1Name = sanitizePlayerName(state.player1Name, "Player 1");
    state.player2Name = sanitizePlayerName(state.player2Name, "Player 2");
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
    state.endReason = EndReason::None;
    state.skippedX = state.skippedO = 0;
    state.history.clear();
    state.historyBaseLast = {-1,-1};
    resetClock(state);

    state.player1Name = sanitizePlayerName(state.player1Name, "Player 1");
    state.player2Name = sanitizePlayerName(state.player2Name, "Player 2");
}

void resetClock(GameState& state) {
    auto& c = state.clock;
    c.xMs = c.oMs = c.mode == TimerMode::PerPlayer || c.mode == TimerMode::PerTurn ? c.limitMs : 0;
    c.sharedMs = c.mode == TimerMode::WholeMatch ? c.limitMs : 0;
}

bool isValidClock(const GameState& state) {
    const auto& c = state.clock;
    if (c.limitMs < 0 || c.limitMs > 1800000 || c.xMs < 0 || c.oMs < 0 || c.sharedMs < 0 ||
        c.xMs > c.limitMs || c.oMs > c.limitMs || c.sharedMs > c.limitMs) return false;
    if (c.mode == TimerMode::None)
        return c.limitMs == 0 && !c.skipOnTimeout;
    if (c.limitMs < 1000 || (c.skipOnTimeout && c.mode != TimerMode::PerTurn)) return false;
    if (c.mode == TimerMode::WholeMatch) {
        if (c.xMs || c.oMs) return false;
        if (state.status == GameStatus::Playing && c.sharedMs == 0) return false;
    } else if (c.mode == TimerMode::PerPlayer || c.mode == TimerMode::PerTurn) {
        if (c.sharedMs) return false;
        if (state.status == GameStatus::Playing && (c.xMs == 0 || c.oMs == 0)) return false;
    } else return false;
    // Only a real timeout may leave an exhausted clock in a terminal state.
    if(c.mode==TimerMode::WholeMatch && c.sharedMs==0 && state.endReason!=EndReason::Timeout) return false;
    if(c.mode==TimerMode::PerPlayer || c.mode==TimerMode::PerTurn) {
        const auto active=state.currentTurn==Player::PlayerX?c.xMs:c.oMs;
        const auto inactive=state.currentTurn==Player::PlayerX?c.oMs:c.xMs;
        if(inactive==0 || (active==0 && state.endReason!=EndReason::Timeout)) return false;
        if(c.mode==TimerMode::PerTurn && inactive!=c.limitMs) return false;
    }
    return true;
}

std::string endReasonToString(EndReason reason) {
    switch(reason) {
        case EndReason::FiveInRow: return "5 quan lien tiep";
        case EndReason::BoardFull: return "Ban co day";
        case EndReason::Timeout: return "Het gio";
        case EndReason::Resignation: return "Dau hang";
        case EndReason::AgreedDraw: return "Dong y hoa";
        default: return "";
    }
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

    // 2. Kiểm tra tên người chơi không rỗng
    if (state.player1Name.find_first_not_of(" \t\r\n") == std::string::npos ||
        state.player2Name.find_first_not_of(" \t\r\n") == std::string::npos) {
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
                return false;
            }
        }
    }

    // 3. Kiểm tra tính cân bằng nước đi giữa X và O (X luôn đi trước)
    if (state.aiDifficulty < AiDifficulty::None || state.aiDifficulty > AiDifficulty::Hard ||
        (state.humanSide != Player::PlayerX && state.humanSide != Player::PlayerO) ||
        (state.aiDifficulty == AiDifficulty::None && state.humanSide != Player::PlayerX)) return false;
    if (!isValidClock(state) || state.skippedX < 0 || state.skippedO < 0 ||
        state.skippedX > 1000000000 || state.skippedO > 1000000000 ||
        ((state.skippedX || state.skippedO) && !state.clock.skipOnTimeout)) return false;
    const auto turnsX = static_cast<std::int64_t>(countX) + state.skippedX;
    const auto turnsO = static_cast<std::int64_t>(countO) + state.skippedO;
    if (turnsX != turnsO && turnsX != turnsO + 1) {
        return false;
    }

    // 4. Kiểm tra số nước đi đã đếm
    if (state.moveCount != (countX + countO)) {
        return false;
    }

    // 5. Nếu ván đang chơi, kiểm tra lượt hiện tại khớp số quân
    if (state.status == GameStatus::Playing) {
        if (turnsX == turnsO && state.currentTurn != Player::PlayerX) {
            return false;
        }
        if (turnsX == turnsO + 1 && state.currentTurn != Player::PlayerO) {
            return false;
        }
    }

    // 6. Điểm số thống kê không âm
    if (state.scorePlayer1 < 0 || state.scorePlayer2 < 0 || state.scoreDraw < 0) {
        return false;
    }

    if (state.seriesLimit != 0 && state.seriesLimit != 3 && state.seriesLimit != 5 && state.seriesLimit != 7) return false;
    const auto rounds=static_cast<std::int64_t>(state.scorePlayer1)+state.scorePlayer2+state.scoreDraw;
    if (state.seriesLimit && (rounds > state.seriesLimit ||
        (state.status==GameStatus::Playing && (rounds>=state.seriesLimit ||
        static_cast<std::int64_t>(state.scorePlayer1)-state.scorePlayer2>state.seriesLimit-rounds ||
        static_cast<std::int64_t>(state.scorePlayer2)-state.scorePlayer1>state.seriesLimit-rounds)))) return false;
    // 7. Tọa độ nước đi gần nhất nếu có
    if (state.lastMove.row != -1 || state.lastMove.col != -1) {
        if (!isValidPosition(state, state.lastMove.row, state.lastMove.col)) {
            return false;
        }
        if (state.board[state.lastMove.row][state.lastMove.col] == Cell::Empty) {
            return false;
        }
    } else if (state.moveCount > 0) {
        // Nếu đã có nước đi trên bàn thì lastMove phải hợp lệ
        return false;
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
