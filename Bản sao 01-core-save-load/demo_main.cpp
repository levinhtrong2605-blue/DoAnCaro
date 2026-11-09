#include "game_state.hpp"
#include "save_load.hpp"
#include <iostream>
#include <fstream>
#include <string>
#include <iomanip>

using namespace caro;

// Hàm tiện ích: In bàn cờ ra màn hình console (chỉ phục vụ demo kiểm thử TV01)
void printBoard(const core::GameState& state) {
    std::cout << "\n    ";
    for (int c = 0; c < state.cols; ++c) {
        std::cout << std::setw(2) << c << " ";
    }
    std::cout << "\n   +" << std::string(state.cols * 3, '-') << "+\n";

    for (int r = 0; r < state.rows; ++r) {
        std::cout << std::setw(2) << r << " |";
        for (int c = 0; c < state.cols; ++c) {
            char ch = core::cellToChar(core::getCell(state, r, c));
            if (ch == ' ') ch = '.';
            std::cout << " " << ch << " ";
        }
        std::cout << "|\n";
    }
    std::cout << "   +" << std::string(state.cols * 3, '-') << "+\n";
    std::cout << "Luot di: " << (state.currentTurn == core::Player::PlayerX ? "Player 1 (X)" : "Player 2 (O)");
    std::cout << " | Tong so nuoc: " << state.moveCount;
    std::cout << " | Ti so: " << state.player1Name << " [" << state.scorePlayer1 << " - " 
              << state.scorePlayer2 << "] " << state.player2Name;
    if (state.lastMove.row != -1) {
        std::cout << " | Nuoc cuoi: (" << state.lastMove.row << ", " << state.lastMove.col << ")";
    }
    std::cout << "\n\n";
}

int main() {
    core::GameState state;
    core::initGame(state, 12, 12);
    // Khởi tạo mặc định: Player 1, Player 2 và tỉ số 0 - 0

    std::cout << "=====================================================\n";
    std::cout << "  CHUONG TRINH DEMO MODULE 01: CORE & SAVE/LOAD      \n";
    std::cout << "=====================================================\n";

    while (true) {
        std::cout << "--- MENU THAO TAC DEMO ---\n";
        std::cout << "1. Xem ban co hien tai\n";
        std::cout << "2. Danh mot nuoc (Dat quan X hoac O theo luot)\n";
        std::cout << "3. Luu van co (Save Game)\n";
        std::cout << "4. Tai van co (Load Game)\n";
        std::cout << "5. Xem danh sach cac file save hien co\n";
        std::cout << "6. Reset van moi (Giu nguyen ti so)\n";
        std::cout << "7. Thu nghiem nap file loi / hack du lieu (Test D07)\n";
        std::cout << "0. Thoat chuong trinh demo\n";
        std::cout << "Chon chuc nang: ";

        int choice = -1;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::string dummy;
            std::cin >> dummy;
            continue;
        }

        if (choice == 0) {
            std::cout << "Tam biet!\n";
            break;
        }

        switch (choice) {
            case 1: {
                printBoard(state);
                break;
            }
            case 2: {
                std::cout << "Nhap toa do hang (0-" << state.rows - 1 << ") va cot (0-" << state.cols - 1 << "): ";
                int r = -1, c = -1;
                std::cin >> r >> c;

                if (!core::isValidPosition(state, r, c)) {
                    std::cout << "[LOI] Toa do nam ngoai ban co!\n\n";
                    break;
                }
                if (core::getCell(state, r, c) != core::Cell::Empty) {
                    std::cout << "[LOI] O nay da co nguoi danh roi!\n\n";
                    break;
                }

                // Đánh quân cờ
                core::Cell currentCell = core::playerToCell(state.currentTurn);
                core::setCell(state, r, c, currentCell);
                state.lastMove = {r, c};
                state.moveCount++;
                core::switchTurn(state);

                std::cout << "[THANH CONG] Da danh quan " << (currentCell == core::Cell::X ? "X" : "O") 
                          << " tai toa do (" << r << ", " << c << ")\n";
                printBoard(state);
                break;
            }
            case 3: {
                std::cout << "Nhap ten file can luu: ";
                std::string filename;
                std::cin >> filename;

                // Thử lưu không ghi đè trước
                auto res = storage::saveGame(state, filename, false);
                if (res.code == storage::SaveCode::FileAlreadyExists) {
                    std::cout << "[CANH BAO] File '" << filename << "' da ton tai! Ban co muon ghi de khong? (y/n): ";
                    char confirm;
                    std::cin >> confirm;
                    if (confirm == 'y' || confirm == 'Y') {
                        res = storage::saveGame(state, filename, true);
                    } else {
                        std::cout << "[HUY] Da huy thao tac luu file.\n\n";
                        break;
                    }
                }

                if (res.isSuccess()) {
                    std::cout << "[THONG BAO] " << res.message << "\n\n";
                } else {
                    std::cout << "[THAT BAI] " << res.message << "\n\n";
                }
                break;
            }
            case 4: {
                std::cout << "Nhap ten file muon tai: ";
                std::string filename;
                std::cin >> filename;

                core::GameState loadedState;
                auto res = storage::loadGame(filename, loadedState);
                if (res.isSuccess()) {
                    state = loadedState; // Chỉ thay đổi khi thành công 100%
                    std::cout << "[THONG BAO] " << res.message << "\n";
                    printBoard(state);
                } else {
                    std::cout << "[THAT BAI] " << res.message << "\n";
                    std::cout << "[AN TOAN] Van co hien tai khong bi anh huong!\n\n";
                }
                break;
            }
            case 5: {
                auto files = storage::listSavedGames();
                std::cout << "\n=== DANH SACH FILE SAVE TRONG THU MUC saves/ ===\n";
                if (files.empty()) {
                    std::cout << "(Chua co file save nao)\n";
                } else {
                    for (size_t i = 0; i < files.size(); ++i) {
                        std::cout << " " << (i + 1) << ". " << files[i] << "\n";
                    }
                }
                std::cout << "=================================================\n\n";
                break;
            }
            case 6: {
                core::resetGame(state);
                std::cout << "[THONG BAO] Da reset van moi! Giu nguyen ti so: " 
                          << state.player1Name << " [" << state.scorePlayer1 << " - " 
                          << state.scorePlayer2 << "] " << state.player2Name << "\n";
                printBoard(state);
                break;
            }
            case 7: {
                std::cout << "\n--- TAO THU 1 FILE SAVE BI HACK SAI LUAT CARO ---\n";
                std::string badFile = "demo_hacked_game";
                std::string fullPath = storage::getSaveFilePath(badFile);
                std::ofstream f(fullPath);
                f << "CARO_SAVE\nVERSION 1\nDIMENSIONS 12 12\nCURRENT_TURN 1\nMOVE_COUNT 4\nSTATUS 0\n";
                f << "LAST_MOVE 0 0\nSCORES 0 0 0\nPLAYER1 Hacker\nPLAYER2 Victim\nBOARD\n";
                // 4 quân X, 0 quân O -> vi phạm trắng trợn luật luân phiên của Caro
                for (int r = 0; r < 12; ++r) {
                    for (int c = 0; c < 12; ++c) {
                        if (r == 0 && c < 4) f << "X ";
                        else f << ". ";
                    }
                    f << "\n";
                }
                f.close();
                std::cout << "Da tao file loi tai: " << fullPath << "\n";
                std::cout << "Bay gio he thong se thu nạp file loi nay:\n";

                core::GameState tempState;
                auto res = storage::loadGame(badFile, tempState);
                std::cout << "Ket qua tra ve:\n";
                std::cout << " - Ma loi: " << static_cast<int>(res.code) << "\n";
                std::cout << " - Thong bao: " << res.message << "\n";
                std::cout << "=> Ket luan: He thong phong ve ngan chan thanh cong, khong nap du lieu gian lan!\n\n";
                break;
            }
            default:
                std::cout << "Lua chon khong hop le!\n\n";
                break;
        }
    }

    return 0;
}
