// Kiểm thử phần gợi ý "nước nguy hiểm" của bản 3D (thuần logic, không cần raylib).
#include "threat_hints.hpp"
#include "game_rules.hpp"
#include "test_framework.hpp"
#include <algorithm>
#include <iostream>

using namespace caro;
using namespace core;

namespace {
bool has(const std::vector<hints::Hint>& v, int r, int c, hints::Level lv) {
    return std::any_of(v.begin(), v.end(), [&](const hints::Hint& h) { return h.pos == Position{r, c} && h.level == lv; });
}
GameState board(int n) { GameState s; initGame(s, n, n); return s; }
} // namespace

int main() {
    test::TestSuite suite;
    const rules::Settings free{};

    // 1. Đối thủ (O) có 4 quân liền: hai đầu phải được đánh dấu "chặn ngay".
    {
        GameState s = board(11);
        for (int c = 2; c <= 5; ++c) s.board[4][c] = Cell::O;
        s.board[8][0] = Cell::X; s.board[8][2] = Cell::X; s.board[9][9] = Cell::X; s.board[0][10] = Cell::X;
        s.moveCount = 8; s.currentTurn = Player::PlayerX;
        const auto h = hints::analyze(s, free);
        CHECK(has(h, 4, 1, hints::Level::BlockFive));
        CHECK(has(h, 4, 6, hints::Level::BlockFive));
        CHECK(s.board[4][1] == Cell::Empty); // không làm thay đổi bàn cờ
    }
    // 2. Người đang đi có 4 quân: ô hoàn thành 5 là OwnWin và được xếp đầu danh sách.
    {
        GameState s = board(11);
        for (int r = 1; r <= 4; ++r) s.board[r][3] = Cell::X;
        for (int c = 6; c <= 8; ++c) s.board[9][c] = Cell::O;
        s.board[0][0] = Cell::O;
        s.moveCount = 8; s.currentTurn = Player::PlayerX;
        const auto h = hints::analyze(s, free);
        CHECK(!h.empty() && h.front().level == hints::Level::OwnWin);
        CHECK(has(h, 0, 3, hints::Level::OwnWin) || has(h, 5, 3, hints::Level::OwnWin));
    }
    // 3. Đối thủ có 3 quân mở hai đầu: ô kéo dài thành 4 mở là BlockOpenFour.
    {
        GameState s = board(13);
        for (int c = 5; c <= 7; ++c) s.board[6][c] = Cell::O;
        s.board[0][0] = Cell::X; s.board[12][12] = Cell::X; s.board[0][12] = Cell::X;
        s.moveCount = 6; s.currentTurn = Player::PlayerX;
        const auto h = hints::analyze(s, free);
        CHECK(has(h, 6, 4, hints::Level::BlockOpenFour));
        CHECK(has(h, 6, 8, hints::Level::BlockOpenFour));
    }
    // 4. Hai quân mở: ô tạo 3 mở được đánh dấu mức thấp.
    {
        GameState s = board(13);
        s.board[6][6] = Cell::O; s.board[6][7] = Cell::O;
        s.board[0][0] = Cell::X; s.board[12][12] = Cell::X;
        s.moveCount = 4; s.currentTurn = Player::PlayerX;
        const auto h = hints::analyze(s, free);
        CHECK(has(h, 6, 5, hints::Level::BlockOpenThree));
        CHECK(has(h, 6, 8, hints::Level::BlockOpenThree));
    }
    // 5. Ván đã kết thúc: không gợi ý gì.
    {
        GameState s = board(9);
        s.status = GameStatus::XWon;
        CHECK(hints::analyze(s, free).empty());
    }
    // 6. Độ dài chuỗi & số đầu mở.
    {
        GameState s = board(9);
        s.board[4][3] = Cell::X; s.board[4][5] = Cell::X; s.board[4][6] = Cell::O;
        const auto run = hints::runThrough(s, 4, 4, 0, 1, Cell::X);
        CHECK(run.length == 3);
        CHECK(run.openEnds == 1);
    }

    std::cout << "Threat hint tests: " << suite.passed << " passed, " << suite.failed << " failed\n";
    return suite.failed == 0 ? 0 : 1;
}
