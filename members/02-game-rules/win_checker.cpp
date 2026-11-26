#include "win_checker.hpp"

namespace caro::rules {

std::vector<caro::core::Position> findWinningLine(
    const caro::core::GameState& state,
    caro::core::Position last,
    const Settings& settings) {
    if (!core::isValidPosition(state, last.row, last.col)) {
        return {};
    }

    const core::Cell target = core::getCell(state, last.row, last.col);
    if (target == core::Cell::Empty) {
        return {};
    }

    const core::Cell opponent = (target == core::Cell::X) ? core::Cell::O : core::Cell::X;

    constexpr int DIRECTIONS[4][2] = {
        {0, 1},   // Ngang
        {1, 0},   // Dọc
        {1, 1},   // Chéo chính (\)
        {1, -1}   // Chéo phụ (/)
    };

    for (const auto& dir : DIRECTIONS) {
        const int dr = dir[0];
        const int dc = dir[1];

        int startRow = last.row;
        int startCol = last.col;
        while (core::isValidPosition(state, startRow - dr, startCol - dc) &&
               core::getCell(state, startRow - dr, startCol - dc) == target) {
            startRow -= dr;
            startCol -= dc;
        }

        std::vector<core::Position> line;
        int r = startRow;
        int c = startCol;
        while (core::isValidPosition(state, r, c) &&
               core::getCell(state, r, c) == target) {
            line.push_back({r, c});
            r += dr;
            c += dc;
        }

        if (static_cast<int>(line.size()) >= WIN_LENGTH) {
            if (settings.blockBothEnds) {
                const int beforeRow = startRow - dr;
                const int beforeCol = startCol - dc;
                const int afterRow = r;
                const int afterCol = c;

                const bool blockedStart =
                    core::isValidPosition(state, beforeRow, beforeCol) &&
                    core::getCell(state, beforeRow, beforeCol) == opponent;
                const bool blockedEnd =
                    core::isValidPosition(state, afterRow, afterCol) &&
                    core::getCell(state, afterRow, afterCol) == opponent;

                if (blockedStart && blockedEnd) {
                    continue;
                }
            }
            return line;
        }
    }

    return {};
}

bool hasWinningLine(
    const caro::core::GameState& state,
    caro::core::Cell stone,
    const Settings& settings) {
    if (stone == core::Cell::Empty) {
        return false;
    }

    for (int r = 0; r < state.rows; ++r) {
        for (int c = 0; c < state.cols; ++c) {
            if (core::getCell(state, r, c) == stone) {
                if (!findWinningLine(state, {r, c}, settings).empty()) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool isBoardFull(const caro::core::GameState& state) {
    if (state.rows <= 0 || state.cols <= 0 ||
        static_cast<int>(state.board.size()) != state.rows) {
        return false;
    }

    for (int r = 0; r < state.rows; ++r) {
        if (static_cast<int>(state.board[r].size()) != state.cols) {
            return false;
        }
        for (int c = 0; c < state.cols; ++c) {
            if (state.board[r][c] == core::Cell::Empty) {
                return false;
            }
        }
    }
    return true;
}

int countStones(const caro::core::GameState& state, caro::core::Cell stone) {
    int count = 0;
    for (int r = 0; r < state.rows && r < static_cast<int>(state.board.size()); ++r) {
        for (int c = 0; c < state.cols && c < static_cast<int>(state.board[r].size()); ++c) {
            if (state.board[r][c] == stone) {
                ++count;
            }
        }
    }
    return count;
}

} // namespace caro::rules
