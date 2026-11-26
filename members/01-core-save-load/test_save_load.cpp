#include "game_state.hpp"
#include "save_load.hpp"
#include "test_framework.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace caro;

// Khai báo hàm kiểm thử TV02 (định nghĩa tại test_game_rules.cpp ở Bước 3, hoặc mặc định trả 0 nếu chưa thêm)
#if __has_include("game_rules_test_entry.hpp")
#include "game_rules_test_entry.hpp"
#endif

namespace {

// Tạo bàn cờ 6x6 đầy quân không có chuỗi 5 liên tiếp (dùng để test trạng thái Draw hợp lệ)
void fillDrawBoard6x6(core::GameState& st) {
    core::initGame(st, 6, 6);
    // Mẫu 6x6: mỗi hàng và cột không có 5 quân trùng nhau, 18 X và 18 O
    const char pattern[6][7] = {
        "XXOOXX",
        "OOXXOO",
        "XXOOXX",
        "OOXXOO",
        "XOXOXO",
        "OXOXOX"
    };
    int moves = 0;
    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 6; ++c) {
            core::setCell(st, r, c, pattern[r][c] == 'X' ? core::Cell::X : core::Cell::O);
            ++moves;
        }
    }
    st.moveCount = moves;
    st.lastMove = {5, 5};
    st.currentTurn = core::Player::PlayerX;
    st.status = core::GameStatus::Draw;
}

int runSaveLoadTests() {
    test::TestSuite suite;
    std::cout << "=== KIEM THU MODULE 01 (CORE DATA & SAVE/LOAD) ===\n";

    std::vector<std::string> tempFiles;
    auto registerTemp = [&](const std::string& name) {
        tempFiles.push_back(name);
        return name;
    };

    // 1. Khởi tạo và reset game
    core::GameState state;
    core::initGame(state, 12, 12);
    CHECK(state.rows == 12 && state.cols == 12);
    CHECK(state.board.size() == 12);
    CHECK(state.currentTurn == core::Player::PlayerX);
    CHECK(state.moveCount == 0);
    CHECK(core::isValidGameState(state));

    // 2. D01: Lưu ván mới tạo
    auto resSaveNew = storage::saveGame(state, registerTemp("test_new_game"), true);
    CHECK(resSaveNew.isSuccess());

    // 3. D02 & D03: Lưu ván đang chơi và tải lại khớp 100%
    core::setCell(state, 0, 0, core::Cell::X);
    core::setCell(state, 0, 1, core::Cell::O);
    core::setCell(state, 5, 5, core::Cell::X);
    state.moveCount = 3;
    state.currentTurn = core::Player::PlayerO;
    state.lastMove = {5, 5};
    state.scorePlayer1 = 2;
    state.scorePlayer2 = 1;
    state.scoreDraw = 0;
    state.player1Name = "Nguyen Van A";
    state.player2Name = "Tran Thi B";
    CHECK(core::isValidGameState(state));

    auto resSaveMid = storage::saveGame(state, registerTemp("test_mid_game"), true);
    CHECK(resSaveMid.isSuccess());

    core::GameState loadedState;
    auto resLoadMid = storage::loadGame("test_mid_game", loadedState);
    CHECK(resLoadMid.isSuccess());
    CHECK(loadedState.rows == 12 && loadedState.cols == 12);
    CHECK(loadedState.moveCount == 3);
    CHECK(loadedState.currentTurn == core::Player::PlayerO);
    CHECK(core::getCell(loadedState, 0, 0) == core::Cell::X);
    CHECK(core::getCell(loadedState, 0, 1) == core::Cell::O);
    CHECK(core::getCell(loadedState, 5, 5) == core::Cell::X);
    CHECK(core::getCell(loadedState, 1, 1) == core::Cell::Empty);
    CHECK(loadedState.lastMove == core::Position{5, 5});
    CHECK(loadedState.scorePlayer1 == 2 && loadedState.scorePlayer2 == 1);
    CHECK(loadedState.player1Name == "Nguyen Van A");
    CHECK(loadedState.player2Name == "Tran Thi B");

    // 4. Kiểm tra isValidFilename nghiêm ngặt ([A-Za-z0-9_-], 1..30 ký tự, từ chối ".", ".caro", toàn dấu chấm)
    CHECK(!storage::isValidFilename(""));
    CHECK(!storage::isValidFilename("   "));
    CHECK(!storage::isValidFilename("."));
    CHECK(!storage::isValidFilename(".."));
    CHECK(!storage::isValidFilename("...."));
    CHECK(!storage::isValidFilename(".caro"));
    CHECK(!storage::isValidFilename(".CARO"));
    CHECK(!storage::isValidFilename("..caro"));
    CHECK(!storage::isValidFilename("....caro"));
    CHECK(!storage::isValidFilename("../outside"));
    CHECK(!storage::isValidFilename("folder/file"));
    CHECK(!storage::isValidFilename("folder\\file"));
    CHECK(!storage::isValidFilename("bad:name"));
    CHECK(!storage::isValidFilename("has space"));
    CHECK(!storage::isValidFilename("a.b"));
    CHECK(!storage::isValidFilename("a.b.caro"));
    CHECK(!storage::isValidFilename(std::string(31, 'a')));

    CHECK(storage::isValidFilename("a"));
    CHECK(storage::isValidFilename(std::string(30, 'z')));
    CHECK(storage::isValidFilename("Save_Game-01"));
    CHECK(storage::isValidFilename("Save_Game-01.caro"));

    auto resDot = storage::saveGame(state, ".");
    CHECK(!resDot.isSuccess() && resDot.code == storage::SaveCode::InvalidFilename);
    auto resDotCaro = storage::saveGame(state, ".caro");
    CHECK(!resDotCaro.isSuccess() && resDotCaro.code == storage::SaveCode::InvalidFilename);

    // 5. Làm sạch tên người chơi khi lưu (bỏ \r \n, giới hạn 20 ký tự, không để rỗng)
    core::GameState dirtyNameState = state;
    dirtyNameState.player1Name = "Alice\r\nInjectedLine_ExtraCharacters999";
    dirtyNameState.player2Name = "   \r\n   ";
    auto resDirtySave = storage::saveGame(dirtyNameState, registerTemp("test_dirty_names"), true);
    CHECK(resDirtySave.isSuccess());

    core::GameState loadedDirty;
    auto resDirtyLoad = storage::loadGame("test_dirty_names", loadedDirty);
    CHECK(resDirtyLoad.isSuccess());
    CHECK(loadedDirty.player1Name.find('\r') == std::string::npos);
    CHECK(loadedDirty.player1Name.find('\n') == std::string::npos);
    CHECK(loadedDirty.player1Name.size() <= core::MAX_PLAYER_NAME_LENGTH);
    CHECK(loadedDirty.player1Name == "AliceInjectedLine_Ex");
    CHECK(!loadedDirty.player2Name.empty());
    CHECK(loadedDirty.player2Name == "Player 2");

    // Từ chối file save bị sửa tay có tên người chơi rỗng
    {
        std::ofstream f(storage::getSaveFilePath(registerTemp("bad_empty_name")));
        f << "CARO_SAVE\nVERSION 1\nDIMENSIONS 12 12\nCURRENT_TURN 1\nMOVE_COUNT 0\nSTATUS 0\n";
        f << "LAST_MOVE -1 -1\nSCORES 0 0 0\nPLAYER1    \nPLAYER2 Bob\nBOARD\n";
        for (int r = 0; r < 12; ++r) {
            for (int c = 0; c < 12; ++c) f << ". ";
            f << "\n";
        }
    }
    core::GameState dummy;
    auto resEmptyPlayerFile = storage::loadGame("bad_empty_name", dummy);
    CHECK(!resEmptyPlayerFile.isSuccess() && resEmptyPlayerFile.code == storage::LoadCode::InvalidData);

    // 6. loadGame: từ chối nếu còn dữ liệu không phải khoảng trắng sau bàn cờ
    {
        std::ofstream f(storage::getSaveFilePath(registerTemp("bad_trailing_data")));
        f << "CARO_SAVE\nVERSION 1\nDIMENSIONS 12 12\nCURRENT_TURN 1\nMOVE_COUNT 0\nSTATUS 0\n";
        f << "LAST_MOVE -1 -1\nSCORES 0 0 0\nPLAYER1 P1\nPLAYER2 P2\nBOARD\n";
        for (int r = 0; r < 12; ++r) {
            for (int c = 0; c < 12; ++c) f << ". ";
            f << "\n";
        }
        f << "EXTRA_GARBAGE_TOKEN\n";
    }
    auto resTrailing = storage::loadGame("bad_trailing_data", dummy);
    CHECK(!resTrailing.isSuccess() && resTrailing.code == storage::LoadCode::InvalidData);

    // Khoảng trắng thừa cuối file vẫn hợp lệ
    {
        std::ofstream f(storage::getSaveFilePath(registerTemp("ok_trailing_spaces")));
        f << "CARO_SAVE\nVERSION 1\nDIMENSIONS 12 12\nCURRENT_TURN 1\nMOVE_COUNT 0\nSTATUS 0\n";
        f << "LAST_MOVE -1 -1\nSCORES 0 0 0\nPLAYER1 P1\nPLAYER2 P2\nBOARD\n";
        for (int r = 0; r < 12; ++r) {
            for (int c = 0; c < 12; ++c) f << ". ";
            f << "\n";
        }
        f << "   \n\t  \r\n";
    }
    auto resTrailingWs = storage::loadGame("ok_trailing_spaces", dummy);
    CHECK(resTrailingWs.isSuccess());

    // 7. loadGame: kiểm tra STATUS XWon / OWon / Draw qua checker của TV02
    // 7a. Giả mạo XWon khi trên bàn chưa có chuỗi 5 của X -> bị từ chối
    {
        core::GameState fakeXWin;
        core::initGame(fakeXWin, 12, 12);
        core::setCell(fakeXWin, 0, 0, core::Cell::X);
        fakeXWin.moveCount = 1;
        fakeXWin.lastMove = {0, 0};
        fakeXWin.currentTurn = core::Player::PlayerX;
        fakeXWin.status = core::GameStatus::XWon;
        CHECK(storage::saveGame(fakeXWin, registerTemp("fake_xwon"), true).isSuccess());

        auto resFakeXWin = storage::loadGame("fake_xwon", dummy);
        CHECK(!resFakeXWin.isSuccess() && resFakeXWin.code == storage::LoadCode::InvalidData);
    }

    // 7b. XWon thật sự có 5 quân X liên tiếp -> tải thành công
    {
        core::GameState realXWin;
        core::initGame(realXWin, 12, 12);
        for (int c = 0; c < 5; ++c) {
            core::setCell(realXWin, 2, c, core::Cell::X);
        }
        for (int c = 0; c < 4; ++c) {
            core::setCell(realXWin, 3, c, core::Cell::O);
        }
        realXWin.moveCount = 9;
        realXWin.lastMove = {2, 4};
        realXWin.currentTurn = core::Player::PlayerX;
        realXWin.status = core::GameStatus::XWon;
        CHECK(storage::saveGame(realXWin, registerTemp("real_xwon"), true).isSuccess());

        auto resRealXWin = storage::loadGame("real_xwon", dummy);
        CHECK(resRealXWin.isSuccess());
        CHECK(dummy.status == core::GameStatus::XWon);
    }

    // 7c. Giả mạo OWon khi chưa đủ 5 quân O -> bị từ chối; OWon đủ 5 quân -> thành công
    {
        core::GameState fakeOWin;
        core::initGame(fakeOWin, 12, 12);
        core::setCell(fakeOWin, 0, 0, core::Cell::X);
        core::setCell(fakeOWin, 1, 0, core::Cell::O);
        fakeOWin.moveCount = 2;
        fakeOWin.lastMove = {1, 0};
        fakeOWin.status = core::GameStatus::OWon;
        CHECK(storage::saveGame(fakeOWin, registerTemp("fake_owon"), true).isSuccess());
        CHECK(!storage::loadGame("fake_owon", dummy).isSuccess());

        core::GameState realOWin;
        core::initGame(realOWin, 12, 12);
        for (int r = 0; r < 5; ++r) {
            core::setCell(realOWin, r, 0, core::Cell::X);
            core::setCell(realOWin, r, 1, core::Cell::O);
        }
        // Xóa chuỗi 5 của X bằng cách đổi quân thứ 5 của X sang vị trí tách rời
        core::setCell(realOWin, 4, 0, core::Cell::Empty);
        core::setCell(realOWin, 8, 8, core::Cell::X);
        realOWin.moveCount = 10;
        realOWin.lastMove = {4, 1};
        realOWin.currentTurn = core::Player::PlayerO;
        realOWin.status = core::GameStatus::OWon;
        CHECK(storage::saveGame(realOWin, registerTemp("real_owon"), true).isSuccess());
        CHECK(storage::loadGame("real_owon", dummy).isSuccess());
    }

    // 7d. Giả mạo Draw khi bàn chưa đầy -> bị từ chối; Draw khi bàn đầy -> thành công
    {
        core::GameState fakeDraw;
        core::initGame(fakeDraw, 12, 12);
        core::setCell(fakeDraw, 0, 0, core::Cell::X);
        core::setCell(fakeDraw, 0, 1, core::Cell::O);
        fakeDraw.moveCount = 2;
        fakeDraw.lastMove = {0, 1};
        fakeDraw.status = core::GameStatus::Draw;
        CHECK(storage::saveGame(fakeDraw, registerTemp("fake_draw"), true).isSuccess());
        auto resFakeDraw = storage::loadGame("fake_draw", dummy);
        CHECK(!resFakeDraw.isSuccess() && resFakeDraw.code == storage::LoadCode::InvalidData);

        core::GameState realDraw;
        fillDrawBoard6x6(realDraw);
        CHECK(storage::saveGame(realDraw, registerTemp("real_draw"), true).isSuccess());
        auto resRealDraw = storage::loadGame("real_draw", dummy);
        CHECK(resRealDraw.isSuccess());
        CHECK(dummy.status == core::GameStatus::Draw);
    }

    // 8. D06, D07, D08: Tệp không tồn tại, tệp sai cân bằng quân, cảnh báo ghi đè
    auto resNotFound = storage::loadGame("non_existent_9999", dummy);
    CHECK(!resNotFound.isSuccess() && resNotFound.code == storage::LoadCode::FileNotFound);

    {
        std::ofstream f(storage::getSaveFilePath(registerTemp("fake_corrupted")));
        f << "CARO_SAVE\nVERSION 1\nDIMENSIONS 12 12\nCURRENT_TURN 1\nMOVE_COUNT 3\nSTATUS 0\n";
        f << "LAST_MOVE 0 0\nSCORES 0 0 0\nPLAYER1 P1\nPLAYER2 P2\nBOARD\n";
        for (int r = 0; r < 12; ++r) {
            for (int c = 0; c < 12; ++c) {
                f << ((r == 0 && c < 3) ? "X " : ". ");
            }
            f << "\n";
        }
    }
    const int prevMoves = state.moveCount;
    auto resCorrupted = storage::loadGame("fake_corrupted", state);
    CHECK(!resCorrupted.isSuccess());
    CHECK(state.moveCount == prevMoves);

    auto resOverwriteWarn = storage::saveGame(state, "test_mid_game", false);
    CHECK(!resOverwriteWarn.isSuccess() && resOverwriteWarn.code == storage::SaveCode::FileAlreadyExists);
    CHECK(storage::saveGame(state, "test_mid_game", true).isSuccess());

    // Dọn dẹp file test
    std::error_code ec;
    for (const auto& f : tempFiles) {
        std::filesystem::remove(storage::getSaveFilePath(f), ec);
    }

    std::cout << "[TV01 Core & Save/Load] Passed: " << suite.passed
              << ", Failed: " << suite.failed << "\n";
    return suite.failed;
}

} // namespace

int main() {
    int totalFailed = 0;
    totalFailed += runSaveLoadTests();
#if __has_include("game_rules_test_entry.hpp")
    totalFailed += caro::rules::runGameRulesTests();
#endif

    if (totalFailed == 0) {
        std::cout << "\n>>> TAT CA KIEM THU DEU PASS! <<<\n";
        return 0;
    }
    std::cerr << "\n>>> CO " << totalFailed << " KIEM THU THAT BAI! <<<\n";
    return 1;
}
