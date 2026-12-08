#include "threat_hints.hpp"
#include <algorithm>

namespace caro::hints {
using namespace core;

Run runThrough(const GameState& s, int row, int col, int dr, int dc, Cell stone) {
    Run run;
    run.length = 1;
    for (int dir = -1; dir <= 1; dir += 2) {
        int r = row + dr * dir, c = col + dc * dir;
        while (isValidPosition(s, r, c) && s.board[r][c] == stone) {
            ++run.length;
            r += dr * dir;
            c += dc * dir;
        }
        if (isValidPosition(s, r, c) && s.board[r][c] == Cell::Empty) ++run.openEnds;
    }
    return run;
}

std::vector<Hint> analyze(const GameState& state, const rules::Settings& settings) {
    std::vector<Hint> out;
    if (state.status != GameStatus::Playing || state.board.empty()) return out;
    const Cell mine = playerToCell(state.currentTurn);
    const Cell theirs = playerToCell(getOpponent(state.currentTurn));
    static const int dirs[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};

    GameState probe = state; // bản sao để thử đặt quân, không đụng tới state thật
    for (int r = 0; r < state.rows; ++r) {
        for (int c = 0; c < state.cols; ++c) {
            if (state.board[r][c] != Cell::Empty) continue;
            const Position p{r, c};

            probe.board[r][c] = mine;
            const bool ownWin = !rules::findWinningLine(probe, p, settings).empty();
            probe.board[r][c] = theirs;
            const bool theirWin = !rules::findWinningLine(probe, p, settings).empty();
            probe.board[r][c] = Cell::Empty;

            if (ownWin) { out.push_back({p, Level::OwnWin}); continue; }
            if (theirWin) { out.push_back({p, Level::BlockFive}); continue; }

            Level best = Level::BlockOpenThree;
            bool found = false;
            for (const auto& d : dirs) {
                const Run run = runThrough(state, r, c, d[0], d[1], theirs);
                if (run.length == 4 && run.openEnds == 2) { best = Level::BlockOpenFour; found = true; break; }
                if (run.length == 3 && run.openEnds == 2) { found = true; }
            }
            if (found) out.push_back({p, best});
        }
    }
    std::stable_sort(out.begin(), out.end(), [](const Hint& a, const Hint& b) { return a.level < b.level; });
    return out;
}

} // namespace caro::hints
