#include "win_checker.h"

namespace caro::game {
    int countConsecutive(int row, int col, int custom, int dr, int dc) {
        int count = 0;

        // 1. Quét theo hướng tiến (dr, dc)
        int r = row + dr;
        int c = col + dc;
        while (r >= 0 && r < BoardWidth && c >= 0 && c < BoardHeight && Board[r][c] == custom) {
            count++;
            r += dr;
            c += dc;
        }

        // 2. Quét theo hướng ngược lại (-dr, -dc)
        r = row - dr;
        c = col - dc;
        while (r >= 0 && r < BoardWidth && c >= 0 && c < BoardHeight && Board[r][c] == custom) {
            count++;
            r -= dr;
            c -= dc;
        }

        return count; // Tổng số quân liên tiếp cùng loại (không tính quân vừa đặt)
    }

    bool CheckWin(int row, int col, int custom) {
        int hor = 1 + countConsecutive(row, col, custom, 0, 1);
        int vert = 1 + countConsecutive(row, col, custom, 1, 0);
        int diag1 = 1 + countConsecutive(row, col, custom, 1, 1);
        int diag2 = 1 + countConsecutive(row, col, custom, 1, -1);

        if (hor >= 5 || vert >= 5 || diag1 >= 5 || diag2 >= 5) return true;

        return false;
    }

    void evaluateAfterMove(Player& player, GameState& state, int row, int col, int Turns) {
        state = GameState::Playing;
        if (player == Player::PlayerX) {
            if (CheckWin(row, col, Cell::X)) {
                state = GameState::XWon;
            }
            else if (Turns == 144) {
                state = GameState::Draw;
            }
        }
        else if (player == Player::PlayerO) {
            if (CheckWin(row, col, Cell::O)) {
                state = GameState::OWon;
            }
            else if (Turns == 144) {
                state = GameState::Draw;
            }
        }
    }
}