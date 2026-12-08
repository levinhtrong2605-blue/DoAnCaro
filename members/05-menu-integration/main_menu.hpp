#pragma once

#include "win_checker.hpp"
#include <string>

namespace caro::app {

enum class MenuAction {
    NewGame,
    LoadGame,
    Settings,
    Help,
    Exit
};

// Hiển thị Menu chính điều hướng bằng W/S (hoặc mũi tên Lên/Xuống) + Enter; mục đang chọn được tô sáng.
// Nếu `notice` không rỗng (ví dụ lỗi tải file), hiển thị nổi bật bên dưới menu.
MenuAction ShowMainMenu(int& selectedIndex, const std::string& notice = "");

// Hộp thoại nhập tên hai người chơi cho ván mới (nhấn Enter để lấy tên mặc định Player 1 / Player 2).
// New games support 7/9/11/13; return 0 on cancel.
int PromptBoardSize(int currentSize = 13);

bool PromptGameMode(core::AiDifficulty& difficulty, core::Player& humanSide);
void PromptAiPlayerName(core::AiDifficulty difficulty, core::Player humanSide, std::string& outPlayer1, std::string& outPlayer2);

bool PromptMatchClock(core::MatchClock& clock);
int PromptSeries();

void PromptPlayerNames(std::string& outPlayer1, std::string& outPlayer2);

// Màn hình Load Game từ Menu: liệt kê listSavedGames() để chọn bằng W/S + Enter hoặc chọn nhập tên tệp thủ công.
// Trả về chuỗi rỗng nếu người dùng nhấn Esc hủy bỏ.
std::string PromptLoadFilenameFromMenu();

// Màn hình Settings: bật/tắt Luật chặn 2 đầu và Âm thanh Beep.
void ShowSettingsMenu(caro::rules::Settings& settings);

// Màn hình Help: hiển thị luật chơi và bảng phím điều khiển.
void ShowHelpScreen();

} // namespace caro::app
