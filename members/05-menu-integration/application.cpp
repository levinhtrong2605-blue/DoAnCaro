#include "application.hpp"
#include "console.hpp"
#include "console_render.hpp"
#include "effect.hpp"
#include "game_rules.hpp"
#include "game_screen.hpp"
#include "game_state.hpp"
#include "main_menu.hpp"
#include "save_load.hpp"
#include "statistics.hpp"
#include <iostream>
#include <string>
#include <vector>

namespace caro::app {

namespace {

enum class ScreenState {
    Menu,
    Playing,
    Result,
    Exit
};

// Hộp thoại lưu ván cờ ở thanh nhắc phía dưới bàn cờ (hỗ trợ xác nhận ghi đè Y/N)
storage::SaveResult interactiveSavePrompt(const core::GameState& state) {
    ui::clearPromptArea();
    console::GotoXY(ui::PROMPT_ORIGIN_X, ui::PROMPT_ORIGIN_Y);
    console::SetColor(console::Color::BrightYellow, console::Color::Black);
    const std::string filename = console::ReadLine(
        "[LUU VAN CO] Nhap ten tep (chi dung A-Z, a-z, 0-9, _, -, 1-30 ky tu): ");
    console::ResetColor();

    auto res = storage::saveGame(state, filename, false);
    if (res.code == storage::SaveCode::FileAlreadyExists) {
        console::GotoXY(ui::PROMPT_ORIGIN_X, ui::PROMPT_ORIGIN_Y + 1);
        console::SetColor(console::Color::BrightRed, console::Color::Black);
        std::cout << "Tep '" << storage::normalizeFilename(filename)
                  << "' da ton tai! Ghi de? (Y/N): " << std::flush;
        console::ResetColor();

        while (true) {
            const int confirm = console::ReadKey();
            if (confirm == 'y' || confirm == 'Y') {
                res = storage::saveGame(state, filename, true);
                break;
            }
            if (confirm == 'n' || confirm == 'N' ||
                confirm == console::KEY_ESC || confirm == console::KEY_EOF) {
                res = {storage::SaveCode::FileAlreadyExists, "Da huy thao tac ghi de tep luu."};
                break;
            }
        }
    }

    ui::clearPromptArea();
    return res;
}

// Hộp thoại tải ván cờ ngay trong màn hình Playing (phím T)
storage::LoadResult interactiveLoadInPlaying(core::GameState& state) {
    ui::clearPromptArea();
    const auto files = storage::listSavedGames();
    console::GotoXY(ui::PROMPT_ORIGIN_X, ui::PROMPT_ORIGIN_Y);
    console::SetColor(console::Color::BrightCyan, console::Color::Black);
    if (files.empty()) {
        std::cout << "Thu muc saves/ hien chua co tep nao.";
    } else {
        std::cout << "Cac tep hien co: ";
        const std::size_t limit = files.size() > 5 ? 5 : files.size();
        for (std::size_t i = 0; i < limit; ++i) {
            std::cout << files[i] << (i + 1 < limit ? ", " : "");
        }
        if (files.size() > limit) {
            std::cout << " ...";
        }
    }

    console::GotoXY(ui::PROMPT_ORIGIN_X, ui::PROMPT_ORIGIN_Y + 1);
    console::SetColor(console::Color::BrightYellow, console::Color::Black);
    const std::string filename = console::ReadLine("[TAI VAN CO] Nhap ten tep can tai: ");
    console::ResetColor();

    ui::clearPromptArea();
    return storage::loadGame(filename, state);
}

} // namespace

int ApplicationRun() {
    console::FixConsoleWindow(112, 34);
    console::HideCursor();

    core::GameState state;
    core::initGame(state, core::DEFAULT_BOARD_SIZE, core::DEFAULT_BOARD_SIZE);
    rules::Settings settings{};

    ScreenState screen = ScreenState::Menu;
    int menuIndex = 0;
    std::string menuNotice;
    std::string hudMessage;
    core::Position cursor{core::DEFAULT_BOARD_SIZE / 2, core::DEFAULT_BOARD_SIZE / 2};
    bool needsFullRedraw = true;
    bool resultRecorded = false;

    while (screen != ScreenState::Exit) {
        if (screen == ScreenState::Menu) {
            const MenuAction action = ShowMainMenu(menuIndex, menuNotice);
            menuNotice.clear();

            switch (action) {
                case MenuAction::NewGame: {
                    std::string p1;
                    std::string p2;
                    PromptPlayerNames(p1, p2);
                    state.player1Name = p1;
                    state.player2Name = p2;
                    core::initGame(state, core::DEFAULT_BOARD_SIZE, core::DEFAULT_BOARD_SIZE);
                    core::resetScores(state);
                    cursor = {state.rows / 2, state.cols / 2};
                    resultRecorded = false;
                    needsFullRedraw = true;
                    hudMessage = "Bat dau van moi! Luot cua " + state.player1Name + " [X].";
                    screen = ScreenState::Playing;
                    break;
                }
                case MenuAction::LoadGame: {
                    const std::string filename = PromptLoadFilenameFromMenu();
                    if (filename.empty()) {
                        // Người dùng nhấn Esc hủy tải -> ở lại Menu không báo lỗi
                        break;
                    }
                    const auto loadRes = storage::loadGame(filename, state);
                    if (!loadRes.isSuccess()) {
                        console::Beep(260, 120, settings.soundEnabled);
                        menuNotice = loadRes.message;
                        screen = ScreenState::Menu;
                    } else {
                        cursor = core::isValidPosition(state, state.lastMove.row, state.lastMove.col)
                                     ? state.lastMove
                                     : core::Position{state.rows / 2, state.cols / 2};
                        resultRecorded = (state.status != core::GameStatus::Playing);
                        needsFullRedraw = true;
                        hudMessage = loadRes.message;
                        screen = (state.status == core::GameStatus::Playing)
                                     ? ScreenState::Playing
                                     : ScreenState::Result;
                    }
                    break;
                }
                case MenuAction::Settings: {
                    ShowSettingsMenu(settings);
                    break;
                }
                case MenuAction::Help: {
                    ShowHelpScreen();
                    break;
                }
                case MenuAction::Exit: {
                    screen = ScreenState::Exit;
                    break;
                }
            }
        } else if (screen == ScreenState::Playing) {
            if (needsFullRedraw) {
                console::ClearScreen();
                ui::drawBoardFrame(state, cursor);
                ui::drawHud(state, hudMessage);
                needsFullRedraw = false;
            }

            // Khi người chơi phóng to / thu nhỏ cửa sổ, vẽ lại bàn cờ ở giữa cửa sổ mới
            const int key = console::ReadKeyWithResize([&]() {
                console::ClearScreen();
                ui::drawBoardFrame(state, cursor);
                ui::drawHud(state, hudMessage);
            });
            if (key == console::KEY_EOF) {
                screen = ScreenState::Exit;
                continue;
            }

            if (key == 'w' || key == 'W' || key == console::KEY_UP) {
                if (cursor.row > 0) {
                    const core::Position prev = cursor;
                    --cursor.row;
                    ui::drawCursor(state, prev, cursor);
                }
            } else if (key == 's' || key == 'S' || key == console::KEY_DOWN) {
                if (cursor.row + 1 < state.rows) {
                    const core::Position prev = cursor;
                    ++cursor.row;
                    ui::drawCursor(state, prev, cursor);
                }
            } else if (key == 'a' || key == 'A' || key == console::KEY_LEFT) {
                if (cursor.col > 0) {
                    const core::Position prev = cursor;
                    --cursor.col;
                    ui::drawCursor(state, prev, cursor);
                }
            } else if (key == 'd' || key == 'D' || key == console::KEY_RIGHT) {
                if (cursor.col + 1 < state.cols) {
                    const core::Position prev = cursor;
                    ++cursor.col;
                    ui::drawCursor(state, prev, cursor);
                }
            } else if (key == console::KEY_ENTER) {
                const core::Position prevLastMove = state.lastMove;
                const rules::MoveResult moveRes =
                    rules::placeMove(state, cursor.row, cursor.col, settings);

                if (moveRes == rules::MoveResult::Ok) {
                    console::Beep(660, 50, settings.soundEnabled);
                    if (core::isValidPosition(state, prevLastMove.row, prevLastMove.col) &&
                        prevLastMove != cursor) {
                        ui::drawCell(state, prevLastMove.row, prevLastMove.col, false);
                    }
                    ui::drawCell(state, cursor.row, cursor.col, true);

                    if (state.status != core::GameStatus::Playing) {
                        screen = ScreenState::Result;
                    } else {
                        const std::string nextName =
                            (state.currentTurn == core::Player::PlayerX)
                                ? (state.player1Name + " [X]")
                                : (state.player2Name + " [O]");
                        hudMessage = "Da danh tai (" + std::to_string(cursor.row) + ", " +
                                     std::to_string(cursor.col) + "). Den luot " + nextName + ".";
                        ui::drawHud(state, hudMessage);
                    }
                } else if (moveRes == rules::MoveResult::Occupied) {
                    console::Beep(260, 90, settings.soundEnabled);
                    hudMessage = "Nuoc di khong hop le: O (" + std::to_string(cursor.row) +
                                 ", " + std::to_string(cursor.col) + ") da co quan!";
                    ui::drawHud(state, hudMessage);
                } else if (moveRes == rules::MoveResult::OutOfBounds) {
                    console::Beep(260, 90, settings.soundEnabled);
                    hudMessage = "Toa do nam ngoai pham vi ban co!";
                    ui::drawHud(state, hudMessage);
                } else {
                    hudMessage = "Van co da ket thuc!";
                    ui::drawHud(state, hudMessage);
                }
            } else if (key == 'l' || key == 'L') {
                const auto saveRes = interactiveSavePrompt(state);
                if (!saveRes.isSuccess()) {
                    console::Beep(260, 90, settings.soundEnabled);
                } else {
                    console::Beep(880, 70, settings.soundEnabled);
                }
                hudMessage = saveRes.message;
                ui::drawHud(state, hudMessage);
            } else if (key == 't' || key == 'T') {
                const auto loadRes = interactiveLoadInPlaying(state);
                if (loadRes.isSuccess()) {
                    console::Beep(880, 70, settings.soundEnabled);
                    cursor = core::isValidPosition(state, state.lastMove.row, state.lastMove.col)
                                 ? state.lastMove
                                 : core::Position{state.rows / 2, state.cols / 2};
                    resultRecorded = (state.status != core::GameStatus::Playing);
                    hudMessage = loadRes.message;
                    console::ClearScreen();
                    ui::drawBoardFrame(state, cursor);
                    ui::drawHud(state, hudMessage);
                    needsFullRedraw = false;
                    if (state.status != core::GameStatus::Playing) {
                        screen = ScreenState::Result;
                    }
                } else {
                    console::Beep(260, 90, settings.soundEnabled);
                    hudMessage = loadRes.message;
                    ui::drawHud(state, hudMessage);
                }
            } else if (key == console::KEY_ESC) {
                ui::clearPromptArea();
                console::GotoXY(ui::PROMPT_ORIGIN_X, ui::PROMPT_ORIGIN_Y);
                console::SetColor(console::Color::BrightYellow, console::Color::Black);
                std::cout << "Luu truoc khi thoat? (Y/N, Esc = Huy): " << std::flush;
                console::ResetColor();

                while (true) {
                    const int ans = console::ReadKey();
                    if (ans == console::KEY_EOF) {
                        screen = ScreenState::Exit;
                        break;
                    }
                    if (ans == 'y' || ans == 'Y') {
                        const auto saveRes = interactiveSavePrompt(state);
                        if (saveRes.isSuccess()) {
                            menuNotice = saveRes.message;
                            screen = ScreenState::Menu;
                        } else {
                            hudMessage = saveRes.message + " (Chua thoat de tranh mat van choi)";
                            ui::drawHud(state, hudMessage);
                        }
                        break;
                    }
                    if (ans == 'n' || ans == 'N') {
                        ui::clearPromptArea();
                        screen = ScreenState::Menu;
                        break;
                    }
                    if (ans == console::KEY_ESC) {
                        ui::clearPromptArea();
                        ui::drawHud(state, "Da huy thoat. Tiep tuc van choi.");
                        break;
                    }
                }
            }
        } else if (screen == ScreenState::Result) {
            if (needsFullRedraw) {
                console::ClearScreen();
                ui::drawBoardFrame(state, {-1, -1});
                needsFullRedraw = false;
            } else {
                // Bỏ highlight con trỏ để chuỗi thắng hiển thị rõ
                ui::drawCell(state, cursor.row, cursor.col, false);
            }

            stats::recordResult(state, resultRecorded);
            ui::drawHud(state, "Van co ket thuc: " + core::statusToString(state.status));

            std::vector<core::Position> winningLine;
            if (state.status == core::GameStatus::XWon || state.status == core::GameStatus::OWon) {
                winningLine = rules::findWinningLine(state, state.lastMove, settings);
            }

            ui::playResultEffect(state, winningLine, settings.soundEnabled);

            ui::clearPromptArea();
            console::GotoXY(ui::PROMPT_ORIGIN_X, ui::PROMPT_ORIGIN_Y);
            console::SetColor(console::Color::BrightYellow, console::Color::Black);
            std::cout << "Ket thuc van! [Y] Choi tiep  |  [M / Esc] Ve Menu chinh  |  [Q / N] Thoat game"
                      << std::flush;
            console::ResetColor();

            while (true) {
                const int choice = console::ReadKey();
                if (choice == console::KEY_EOF ||
                    choice == 'q' || choice == 'Q' ||
                    choice == 'n' || choice == 'N') {
                    screen = ScreenState::Exit;
                    break;
                }
                if (choice == 'y' || choice == 'Y') {
                    core::resetGame(state);
                    cursor = {state.rows / 2, state.cols / 2};
                    resultRecorded = false;
                    needsFullRedraw = true;
                    hudMessage = "Van moi bat dau! Ti so phien duoc giu nguyen.";
                    screen = ScreenState::Playing;
                    break;
                }
                if (choice == 'm' || choice == 'M' || choice == console::KEY_ESC) {
                    screen = ScreenState::Menu;
                    break;
                }
            }
        }
    }

    console::ResetColor();
    console::ShowCursor();
    console::ClearScreen();
    return 0;
}

} // namespace caro::app
