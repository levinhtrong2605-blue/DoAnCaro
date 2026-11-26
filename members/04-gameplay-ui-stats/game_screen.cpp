#include "game_screen.hpp"
#include "console.hpp"
#include "console_render.hpp"
#include "win_checker.hpp"
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

namespace caro::ui {

namespace {

constexpr std::size_t HUD_INNER_WIDTH = 50;

std::string padRight(const std::string& text, std::size_t width) {
    if (text.size() >= width) {
        return text.substr(0, width);
    }
    return text + std::string(width - text.size(), ' ');
}

void drawBoxLine(int x, int y, const std::string& content, console::Color textColor) {
    console::GotoXY(x, y);
    console::SetColor(console::Color::Gray, console::Color::Black);
    std::cout << "|";
    console::SetColor(textColor, console::Color::Black);
    std::cout << padRight(" " + content, HUD_INNER_WIDTH);
    console::SetColor(console::Color::Gray, console::Color::Black);
    std::cout << "|";
}

void splitMessageTwoLines(const std::string& msg, std::string& line1, std::string& line2) {
    constexpr std::size_t MAX_LINE = HUD_INNER_WIDTH - 2;
    if (msg.size() <= MAX_LINE) {
        line1 = msg;
        line2.clear();
        return;
    }

    std::size_t splitPos = msg.rfind(' ', MAX_LINE);
    if (splitPos == std::string::npos || splitPos == 0) {
        splitPos = MAX_LINE;
        line1 = msg.substr(0, splitPos);
        line2 = msg.substr(splitPos, MAX_LINE);
    } else {
        line1 = msg.substr(0, splitPos);
        line2 = msg.substr(splitPos + 1, MAX_LINE);
    }
}

} // namespace

void drawHud(const caro::core::GameState& state, const std::string& message) {
    const int x = HUD_ORIGIN_X;
    int y = HUD_ORIGIN_Y;

    const std::string border = "+" + std::string(HUD_INNER_WIDTH, '-') + "+";
    const int stonesX = rules::countStones(state, core::Cell::X);
    const int stonesO = rules::countStones(state, core::Cell::O);

    // Viền trên HUD
    console::GotoXY(x, y++);
    console::SetColor(console::Color::BrightCyan, console::Color::Black);
    std::cout << border;

    drawBoxLine(x, y++, "THONG TIN TRAN DAU & THONG KE PHIEN", console::Color::BrightYellow);

    console::GotoXY(x, y++);
    console::SetColor(console::Color::Gray, console::Color::Black);
    std::cout << border;

    // Thông tin Người chơi 1 (X)
    {
        std::ostringstream oss;
        oss << "[X] " << std::left << std::setw(20) << state.player1Name.substr(0, 20)
            << " | Nuoc: " << std::setw(3) << stonesX
            << " | Thang: " << state.scorePlayer1;
        drawBoxLine(x, y++, oss.str(), console::Color::BrightRed);
    }

    // Thông tin Người chơi 2 (O)
    {
        std::ostringstream oss;
        oss << "[O] " << std::left << std::setw(20) << state.player2Name.substr(0, 20)
            << " | Nuoc: " << std::setw(3) << stonesO
            << " | Thang: " << state.scorePlayer2;
        drawBoxLine(x, y++, oss.str(), console::Color::BrightBlue);
    }

    // Tỉ số hòa & tổng nước đi
    {
        std::ostringstream oss;
        oss << "So van hoa: " << std::setw(4) << state.scoreDraw
            << " | Tong nuoc di: " << state.moveCount << "/" << (state.rows * state.cols);
        drawBoxLine(x, y++, oss.str(), console::Color::BrightWhite);
    }

    // Lượt hiện tại (tô màu nổi bật theo người chơi)
    console::GotoXY(x, y++);
    console::SetColor(console::Color::Gray, console::Color::Black);
    std::cout << "| ";
    if (state.status == core::GameStatus::Playing) {
        std::cout << "Luot hien tai: ";
        if (state.currentTurn == core::Player::PlayerX) {
            console::SetColor(console::Color::BrightRed, console::Color::Black);
            const std::string turnTxt = "[X] " + state.player1Name;
            std::cout << padRight(turnTxt, HUD_INNER_WIDTH - 16);
        } else {
            console::SetColor(console::Color::BrightBlue, console::Color::Black);
            const std::string turnTxt = "[O] " + state.player2Name;
            std::cout << padRight(turnTxt, HUD_INNER_WIDTH - 16);
        }
    } else {
        console::SetColor(console::Color::BrightGreen, console::Color::Black);
        const std::string statusTxt = "Ket qua: " + core::statusToString(state.status);
        std::cout << padRight(statusTxt, HUD_INNER_WIDTH - 1);
    }
    console::SetColor(console::Color::Gray, console::Color::Black);
    std::cout << "|";

    console::GotoXY(x, y++);
    std::cout << border;

    // Bảng phím tắt
    drawBoxLine(x, y++, "PHIM TAT DIEU KHIEN:", console::Color::BrightYellow);
    drawBoxLine(x, y++, "W/A/S/D (Mui ten): Di chuyen   Enter: Danh co", console::Color::White);
    drawBoxLine(x, y++, "L: Luu van co      T: Tai van  Esc  : Ve Menu", console::Color::White);

    console::GotoXY(x, y++);
    console::SetColor(console::Color::Gray, console::Color::Black);
    std::cout << border;

    // Dòng thông báo trạng thái (2 dòng để hiển thị trọn vẹn lỗi tải / đường dẫn lưu)
    drawBoxLine(x, y++, "THONG BAO:", console::Color::BrightCyan);
    std::string msgLine1;
    std::string msgLine2;
    const std::string effectiveMsg = message.empty() ? "San sang. Dung W/A/S/D va Enter de danh." : message;
    splitMessageTwoLines(effectiveMsg, msgLine1, msgLine2);
    drawBoxLine(x, y++, msgLine1, console::Color::BrightWhite);
    drawBoxLine(x, y++, msgLine2, console::Color::BrightWhite);

    console::GotoXY(x, y++);
    console::SetColor(console::Color::BrightCyan, console::Color::Black);
    std::cout << border << std::flush;
    console::ResetColor();
}

} // namespace caro::ui
