#include "game_rules_test_entry.hpp"
#include "game_rules.hpp"
#include "statistics.hpp"
#include "test_framework.hpp"
#include <iostream>

namespace caro::rules {

int runGameRulesTests() {
    test::TestSuite suite;
    std::cout << "=== KIEM THU MODULE 02 (GAME RULES & WIN CHECKER) ===\n";

    // 1. Kiểm tra đánh ngoài biên & ô đã có quân
    {
        core::GameState st;
        core::initGame(st, 12, 12);
        CHECK(placeMove(st, -1, 0) == MoveResult::OutOfBounds);
        CHECK(placeMove(st, 0, -1) == MoveResult::OutOfBounds);
        CHECK(placeMove(st, 12, 5) == MoveResult::OutOfBounds);
        CHECK(placeMove(st, 5, 12) == MoveResult::OutOfBounds);
        CHECK(st.moveCount == 0 && st.currentTurn == core::Player::PlayerX);

        CHECK(placeMove(st, 5, 5) == MoveResult::Ok);
        CHECK(st.moveCount == 1 && st.currentTurn == core::Player::PlayerO);
        CHECK(countStones(st, core::Cell::X) == 1);
        CHECK(countStones(st, core::Cell::O) == 0);

        // Đánh trùng ô (5, 5) -> Occupied, không đổi lượt
        CHECK(placeMove(st, 5, 5) == MoveResult::Occupied);
        CHECK(st.moveCount == 1 && st.currentTurn == core::Player::PlayerO);
    }

    // 2. Chuỗi 4 chưa thắng; quân thứ 5 thắng ngang (Horizontal) & đánh sau khi kết thúc trả GameOver
    {
        core::GameState st;
        core::initGame(st, 12, 12);
        for (int c = 0; c < 4; ++c) {
            CHECK(placeMove(st, 4, c) == MoveResult::Ok); // X
            CHECK(placeMove(st, 5, c) == MoveResult::Ok); // O
        }
        CHECK(st.status == core::GameStatus::Playing);
        CHECK(findWinningLine(st, {4, 3}).empty());

        // Nước thứ 5 của X tại (4, 4) -> X thắng ngang
        CHECK(placeMove(st, 4, 4) == MoveResult::Ok);
        CHECK(st.status == core::GameStatus::XWon);
        // Không đổi lượt khi đã thắng
        CHECK(st.currentTurn == core::Player::PlayerX);
        auto line = findWinningLine(st, st.lastMove);
        CHECK(line.size() == 5);
        CHECK(countStones(st, core::Cell::X) == 5);
        CHECK(countStones(st, core::Cell::O) == 4);

        // Đánh tiếp sau khi GameOver
        CHECK(placeMove(st, 0, 0) == MoveResult::GameOver);
    }

    // 3. O thắng dọc (Vertical) sát biên phải (cột 11)
    {
        core::GameState st;
        core::initGame(st, 12, 12);
        CHECK(placeMove(st, 11, 0) == MoveResult::Ok); // X đi nước rời
        for (int r = 0; r < 4; ++r) {
            CHECK(placeMove(st, r, 11) == MoveResult::Ok); // O cột 11
            CHECK(placeMove(st, r, 2) == MoveResult::Ok);  // X cột 2 (mới 4 quân)
        }
        CHECK(placeMove(st, 4, 11) == MoveResult::Ok); // O hoàn thành 5 quân dọc ở mép phải
        CHECK(st.status == core::GameStatus::OWon);
        CHECK(st.currentTurn == core::Player::PlayerO);
        CHECK(findWinningLine(st, {4, 11}).size() == 5);
    }

    // 4. Thắng chéo chính (\) bắt đầu từ góc (0, 0)
    {
        core::GameState st;
        core::initGame(st, 12, 12);
        for (int i = 0; i < 4; ++i) {
            CHECK(placeMove(st, i, i) == MoveResult::Ok);     // X: (0,0)..(3,3)
            CHECK(placeMove(st, i, i + 2) == MoveResult::Ok); // O
        }
        CHECK(placeMove(st, 4, 4) == MoveResult::Ok); // X: (4,4)
        CHECK(st.status == core::GameStatus::XWon);
        auto line = findWinningLine(st, {4, 4});
        CHECK(line.size() == 5);
        CHECK(line.front() == core::Position{0, 0});
        CHECK(line.back() == core::Position{4, 4});
    }

    // 5. Thắng chéo phụ (/) ở góc dưới phải / góc trên phải (0, 11) -> (4, 7)
    {
        core::GameState st;
        core::initGame(st, 12, 12);
        for (int i = 0; i < 4; ++i) {
            CHECK(placeMove(st, i, 11 - i) == MoveResult::Ok); // X
            CHECK(placeMove(st, 10, i) == MoveResult::Ok);     // O
        }
        CHECK(placeMove(st, 4, 7) == MoveResult::Ok); // X hoàn tất chéo phụ từ góc (0,11)
        CHECK(st.status == core::GameStatus::XWon);
        CHECK(findWinningLine(st, {4, 7}).size() == 5);
    }

    // 6. Thắng ở mép dưới cùng (hàng 11, góc (11, 7)..(11, 11))
    {
        core::GameState st;
        core::initGame(st, 12, 12);
        for (int i = 0; i < 4; ++i) {
            CHECK(placeMove(st, 11, 7 + i) == MoveResult::Ok); // X
            CHECK(placeMove(st, 0, i) == MoveResult::Ok);      // O
        }
        CHECK(placeMove(st, 11, 11) == MoveResult::Ok); // X đánh góc dưới phải
        CHECK(st.status == core::GameStatus::XWon);
        CHECK(findWinningLine(st, {11, 11}).size() == 5);
    }

    // 7. Chuỗi 6 liên tiếp (overline) vẫn tính thắng khi nối 2 đoạn 2 + 3 bằng nước ở giữa
    {
        core::GameState st;
        core::initGame(st, 12, 12);
        // Đặt sẵn X tại cột 1,2 và 4,5,6; đánh vào (3,3) tạo chuỗi 6 quân liên tiếp cột 1..6
        const int xCols[] = {1, 2, 4, 5, 6};
        for (int idx = 0; idx < 5; ++idx) {
            CHECK(placeMove(st, 3, xCols[idx]) == MoveResult::Ok); // X
            CHECK(placeMove(st, 8 + (idx / 4), idx % 4) == MoveResult::Ok); // O rời rạc
        }
        CHECK(st.status == core::GameStatus::Playing);
        CHECK(placeMove(st, 3, 3) == MoveResult::Ok); // X nối thành chuỗi 6
        CHECK(st.status == core::GameStatus::XWon);
        auto line = findWinningLine(st, {3, 3});
        CHECK(line.size() == 6);
    }

    // 8. Luật chặn 2 đầu (blockBothEnds bật / tắt)
    {
        // Chuẩn bị thế cờ: O tại (5,1) và (5,7); X tại (5,2), (5,3), (5,4), (5,5); X chuẩn bị đánh (5,6)
        auto buildBlockedSetup = []() {
            core::GameState st;
            core::initGame(st, 12, 12);
            placeMove(st, 5, 2); // X
            placeMove(st, 5, 1); // O chặn đầu trái
            placeMove(st, 5, 3); // X
            placeMove(st, 5, 7); // O chặn đầu phải
            placeMove(st, 5, 4); // X
            placeMove(st, 0, 0); // O nước phụ
            placeMove(st, 5, 5); // X
            placeMove(st, 0, 1); // O nước phụ
            return st;
        };

        // 8a. Mặc định tắt chặn 2 đầu -> X đánh (5,6) THẮNG
        Settings offSettings{false, false};
        core::GameState stOff = buildBlockedSetup();
        CHECK(placeMove(stOff, 5, 6, offSettings) == MoveResult::Ok);
        CHECK(stOff.status == core::GameStatus::XWon);

        // 8b. Bật chặn 2 đầu -> X đánh (5,6) bị O chặn cả (5,1) và (5,7) nên CHƯA THẮNG, đổi sang lượt O
        Settings onSettings{true, false};
        core::GameState stOn = buildBlockedSetup();
        CHECK(placeMove(stOn, 5, 6, onSettings) == MoveResult::Ok);
        CHECK(stOn.status == core::GameStatus::Playing);
        CHECK(stOn.currentTurn == core::Player::PlayerO);

        // 8c. Bật chặn 2 đầu nhưng chỉ bị chặn 1 đầu (hoặc chạm mép bàn + chặn 1 đầu) -> VẪN THẮNG
        core::GameState stEdge;
        core::initGame(stEdge, 12, 12);
        placeMove(stEdge, 0, 0, onSettings); // X sát mép trái
        placeMove(stEdge, 0, 5, onSettings); // O chặn đầu phải
        placeMove(stEdge, 0, 1, onSettings); // X
        placeMove(stEdge, 2, 0, onSettings); // O
        placeMove(stEdge, 0, 2, onSettings); // X
        placeMove(stEdge, 2, 1, onSettings); // O
        placeMove(stEdge, 0, 3, onSettings); // X
        placeMove(stEdge, 2, 2, onSettings); // O
        CHECK(placeMove(stEdge, 0, 4, onSettings) == MoveResult::Ok); // X hoàn thành (0,0)..(0,4)
        CHECK(stEdge.status == core::GameStatus::XWon);
    }

    // 9. Hòa khi đầy bàn (12x12 = 144 nước không có chuỗi 5 liên tiếp)
    {
        core::GameState st;
        core::initGame(st, 12, 12);
        // Mẫu không quá 2 quân liên tiếp theo cả 4 hướng:
        // Hàng r%4 < 2: X O X O ...; Hàng r%4 >= 2: O X O X ...
        std::vector<core::Position> xPositions;
        std::vector<core::Position> oPositions;
        for (int r = 0; r < 12; ++r) {
            for (int c = 0; c < 12; ++c) {
                const bool isX = ((r % 4 < 2) ? (c % 2 == 0) : (c % 2 == 1));
                if (isX) {
                    xPositions.push_back({r, c});
                } else {
                    oPositions.push_back({r, c});
                }
            }
        }
        CHECK(xPositions.size() == 72 && oPositions.size() == 72);

        for (std::size_t i = 0; i < 72; ++i) {
            CHECK(placeMove(st, xPositions[i].row, xPositions[i].col) == MoveResult::Ok);
            CHECK(st.status == core::GameStatus::Playing);
            CHECK(placeMove(st, oPositions[i].row, oPositions[i].col) == MoveResult::Ok);
            if (i < 71) {
                CHECK(st.status == core::GameStatus::Playing);
            }
        }
        CHECK(isBoardFull(st));
        CHECK(st.moveCount == 144);
        CHECK(st.status == core::GameStatus::Draw);
        CHECK(placeMove(st, 0, 0) == MoveResult::GameOver);
        CHECK(placeMove(st, 5, 5) == MoveResult::GameOver);
    }

    // 10. Nước đi cuối vừa làm đầy bàn vừa tạo chuỗi 5 -> Ưu tiên tính THẮNG (không tính hòa)
    {
        core::GameState st;
        core::initGame(st, 5, 5); // 25 ô, X đi nước thứ 25 cuối cùng
        // Ma trận 5x5 với 13 X và 12 O, chỉ tạo đúng 1 chuỗi 5 của X ở hàng 0 khi đánh ô cuối (0, 4)
        const char targetGrid[5][6] = {
            "XXXXX",
            "OOXXO",
            "XXOOX",
            "OOXXO",
            "OOXOO"
        };
        std::vector<core::Position> xMoves;
        std::vector<core::Position> oMoves;
        for (int r = 0; r < 5; ++r) {
            for (int c = 0; c < 5; ++c) {
                if (r == 0 && c == 4) continue; // Đợi nước thứ 25
                if (targetGrid[r][c] == 'X') xMoves.push_back({r, c});
                else oMoves.push_back({r, c});
            }
        }
        CHECK(xMoves.size() == 12 && oMoves.size() == 12);
        for (std::size_t i = 0; i < 12; ++i) {
            CHECK(placeMove(st, xMoves[i].row, xMoves[i].col) == MoveResult::Ok);
            CHECK(placeMove(st, oMoves[i].row, oMoves[i].col) == MoveResult::Ok);
        }
        CHECK(st.status == core::GameStatus::Playing);
        CHECK(placeMove(st, 0, 4) == MoveResult::Ok); // Nước thứ 25 làm đầy bàn + đủ 5 quân X
        CHECK(isBoardFull(st));
        CHECK(st.status == core::GameStatus::XWon);
    }

    // 11. Thống kê phiên đấu TV04: recordResult chỉ cộng điểm đúng 1 lần mỗi ván
    {
        core::GameState st;
        core::initGame(st, 12, 12);
        bool resultRecorded = false;

        // Khi đang Playing thì không cộng điểm
        CHECK(!stats::recordResult(st, resultRecorded));
        CHECK(!resultRecorded && st.scorePlayer1 == 0 && st.scorePlayer2 == 0 && st.scoreDraw == 0);

        // X thắng -> cộng đúng 1 lần dù gọi lặp lại
        st.status = core::GameStatus::XWon;
        CHECK(stats::recordResult(st, resultRecorded));
        CHECK(resultRecorded && st.scorePlayer1 == 1);
        CHECK(!stats::recordResult(st, resultRecorded));
        CHECK(st.scorePlayer1 == 1);

        // Reset sang ván mới -> O thắng -> cộng 1 lần
        core::resetGame(st);
        resultRecorded = false;
        st.status = core::GameStatus::OWon;
        CHECK(stats::recordResult(st, resultRecorded));
        CHECK(st.scorePlayer1 == 1 && st.scorePlayer2 == 1 && st.scoreDraw == 0);
        CHECK(!stats::recordResult(st, resultRecorded));

        // Ván hòa -> cộng 1 lần
        core::resetGame(st);
        resultRecorded = false;
        st.status = core::GameStatus::Draw;
        CHECK(stats::recordResult(st, resultRecorded));
        CHECK(st.scorePlayer1 == 1 && st.scorePlayer2 == 1 && st.scoreDraw == 1);
    }

    std::cout << "[TV02 Game Rules & TV04 Stats] Passed: " << suite.passed
              << ", Failed: " << suite.failed << "\n";
    return suite.failed;
}

} // namespace caro::rules
