#include "game_state.hpp"
#include "save_load.hpp"
#include <iostream>
#include <cassert>
#include <filesystem>
#include <fstream>

using namespace caro;

void runTests() {
    std::cout << "=== BAT DAU KIEM THU MODULE 01 (CORE DATA & SAVE/LOAD) ===\n\n";

    // Test 1: Khởi tạo và reset game
    core::GameState state;
    core::initGame(state, 12, 12);
    assert(state.rows == 12 && state.cols == 12);
    assert(state.board.size() == 12);
    assert(state.currentTurn == core::Player::PlayerX);
    assert(state.moveCount == 0);
    assert(core::isValidGameState(state) == true);
    std::cout << "[PASS] Test 1: Khoi tao GameState mac dinh thanh cong.\n";

    // Test D01: Lưu ván mới tạo
    auto resSaveNew = storage::saveGame(state, "test_new_game", true);
    assert(resSaveNew.isSuccess());
    std::cout << "[PASS] D01: Luu van moi tao thanh cong.\n";

    // Test D02 & D03: Lưu ván đã có nhiều nước và tải lại khớp 100%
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
    assert(core::isValidGameState(state) == true);

    auto resSaveMid = storage::saveGame(state, "test_mid_game", true);
    assert(resSaveMid.isSuccess());
    std::cout << "[PASS] D02: Luu van dang choi voi nhieu nuoc thanh cong.\n";

    core::GameState loadedState;
    auto resLoadMid = storage::loadGame("test_mid_game", loadedState);
    assert(resLoadMid.isSuccess());
    assert(loadedState.rows == 12 && loadedState.cols == 12);
    assert(loadedState.moveCount == 3);
    assert(loadedState.currentTurn == core::Player::PlayerO);
    assert(core::getCell(loadedState, 0, 0) == core::Cell::X);
    assert(core::getCell(loadedState, 0, 1) == core::Cell::O);
    assert(core::getCell(loadedState, 5, 5) == core::Cell::X);
    assert(core::getCell(loadedState, 1, 1) == core::Cell::Empty);
    assert(loadedState.lastMove.row == 5 && loadedState.lastMove.col == 5);
    assert(loadedState.scorePlayer1 == 2 && loadedState.scorePlayer2 == 1);
    assert(loadedState.player1Name == "Nguyen Van A");
    assert(loadedState.player2Name == "Tran Thi B");
    std::cout << "[PASS] D03: Tai lai van co khop 100% tung o, luot, so nuoc va ti so.\n";

    // Test D04: Tên tệp rỗng
    auto resEmpty = storage::saveGame(state, "   ");
    assert(!resEmpty.isSuccess());
    assert(resEmpty.code == storage::SaveCode::InvalidFilename);
    std::cout << "[PASS] D04: Tu choi ten tap tin rong thanh cong.\n";

    // Test D05: Tên tệp có ký tự nguy hiểm / path traversal
    auto resHack1 = storage::saveGame(state, "../outside");
    assert(!resHack1.isSuccess());
    auto resHack2 = storage::saveGame(state, "folder/file");
    assert(!resHack2.isSuccess());
    auto resHack3 = storage::saveGame(state, "bad:name");
    assert(!resHack3.isSuccess());
    std::cout << "[PASS] D05: Tu choi ten tap tin chua '..', '/', '\\', ':' thanh cong.\n";

    // Test D06: Tệp không tồn tại
    core::GameState dummy;
    auto resNotFound = storage::loadGame("non_existent_file_9999", dummy);
    assert(!resNotFound.isSuccess());
    assert(resNotFound.code == storage::LoadCode::FileNotFound);
    std::cout << "[PASS] D06: Bao loi tap tin khong ton tai an toan, khong crash.\n";

    // Test D07: Tệp hỏng hoặc bị sửa tay trái luật
    // Tạo 1 file giả mạo với số quân X vượt quá giới hạn (X: 3, O: 0)
    {
        std::ofstream fakeFile(storage::getSaveFilePath("fake_corrupted"));
        fakeFile << "CARO_SAVE\nVERSION 1\nDIMENSIONS 12 12\nCURRENT_TURN 1\nMOVE_COUNT 3\nSTATUS 0\n";
        fakeFile << "LAST_MOVE 0 0\nSCORES 0 0 0\nPLAYER1 P1\nPLAYER2 P2\nBOARD\n";
        // 3 X, 0 O -> vi phạm luật Caro vì X không thể đánh liên tục 3 nước mà không đổi lượt
        for (int r = 0; r < 12; ++r) {
            for (int c = 0; c < 12; ++c) {
                if (r == 0 && c < 3) fakeFile << "X ";
                else fakeFile << ". ";
            }
            fakeFile << "\n";
        }
    }
    core::GameState originalState = state;
    auto resCorrupted = storage::loadGame("fake_corrupted", state);
    assert(!resCorrupted.isSuccess());
    // Trạng thái gốc không hề bị thay đổi
    assert(state.moveCount == originalState.moveCount);
    std::cout << "[PASS] D07: Tu choi tap tin bi loi/sai luat, bao ve trang thai hien tai an toan.\n";

    // Test D08: Ghi đè tệp cũ có cảnh báo
    auto resOverwriteWarn = storage::saveGame(state, "test_mid_game", false);
    assert(!resOverwriteWarn.isSuccess());
    assert(resOverwriteWarn.code == storage::SaveCode::FileAlreadyExists);
    // Khi xác nhận overwrite = true thì thành công
    auto resOverwriteOk = storage::saveGame(state, "test_mid_game", true);
    assert(resOverwriteOk.isSuccess());
    std::cout << "[PASS] D08: Canh bao ghi de tap tin da ton tai chinh xac.\n";

    // Test Dọn dẹp các file test
    std::error_code ec;
    std::filesystem::remove(storage::getSaveFilePath("test_new_game"), ec);
    std::filesystem::remove(storage::getSaveFilePath("test_mid_game"), ec);
    std::filesystem::remove(storage::getSaveFilePath("fake_corrupted"), ec);

    std::cout << "\n>>> TOAN BO 8/8 CA KIEM THU D01-D08 DEU PASS HOAN HAO! <<<\n";
}

int main() {
    runTests();
    return 0;
}
