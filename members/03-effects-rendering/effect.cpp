#include "effect.hpp"
#include "console.hpp"
#include "console_render.hpp"
#include <iomanip>
#include <iostream>
#include <string>

namespace caro::ui {

namespace {

// Ngủ có kiểm tra phím không chặn để nhấn bất kỳ phím nào cũng bỏ qua ngay hiệu ứng
bool sleepInterruptible(int totalMs) {
    constexpr int SLICE_MS = 25;
    int elapsed = 0;
    while (elapsed < totalMs) {
        if (console::PollKey() != console::KEY_NONE) {
            return true;
        }
        const int step = (totalMs - elapsed < SLICE_MS) ? (totalMs - elapsed) : SLICE_MS;
        console::SleepMs(step);
        elapsed += step;
    }
    return console::PollKey() != console::KEY_NONE;
}

std::string centerText(const std::string& text, std::size_t width) {
    if (text.size() >= width) {
        return text.substr(0, width);
    }
    const std::size_t leftPad = (width - text.size()) / 2;
    const std::size_t rightPad = width - text.size() - leftPad;
    return std::string(leftPad, ' ') + text + std::string(rightPad, ' ');
}

void drawBannerBox(
    int originX,
    int originY,
    const char* const bannerLines[],
    int lineCount,
    const std::string& subtitle,
    console::Color borderColor,
    console::Color bannerColor) {
    constexpr std::size_t INNER_WIDTH = 50;
    const std::string horizontal = "+" + std::string(INNER_WIDTH, '=') + "+";

    console::GotoXY(originX, originY);
    console::SetColor(borderColor, console::Color::Black);
    std::cout << horizontal;

    for (int i = 0; i < lineCount; ++i) {
        console::GotoXY(originX, originY + 1 + i);
        console::SetColor(borderColor, console::Color::Black);
        std::cout << "|";
        console::SetColor(bannerColor, console::Color::Black);
        std::cout << centerText(bannerLines[i], INNER_WIDTH);
        console::SetColor(borderColor, console::Color::Black);
        std::cout << "|";
    }

    console::GotoXY(originX, originY + 1 + lineCount);
    console::SetColor(borderColor, console::Color::Black);
    std::cout << "|";
    console::SetColor(console::Color::BrightWhite, console::Color::Black);
    std::cout << centerText(subtitle, INNER_WIDTH);
    console::SetColor(borderColor, console::Color::Black);
    std::cout << "|";

    console::GotoXY(originX, originY + 2 + lineCount);
    console::SetColor(borderColor, console::Color::Black);
    std::cout << "|";
    console::SetColor(console::Color::Gray, console::Color::Black);
    std::cout << centerText("(Nhan phim bat ky de bo qua hieu ung)", INNER_WIDTH);
    console::SetColor(borderColor, console::Color::Black);
    std::cout << "|";

    console::GotoXY(originX, originY + 3 + lineCount);
    console::SetColor(borderColor, console::Color::Black);
    std::cout << horizontal << std::flush;
}

} // namespace

void playResultEffect(
    const caro::core::GameState& state,
    const std::vector<caro::core::Position>& winningLine,
    bool soundEnabled) {
    constexpr int BANNER_X = HUD_ORIGIN_X;
    constexpr int BANNER_Y = 19;

    if (state.status == core::GameStatus::XWon || state.status == core::GameStatus::OWon) {
        const bool isX = (state.status == core::GameStatus::XWon);
        const char* const xBanner[5] = {
            "__   __  __        ___ _   _ ____  ",
            "\\ \\ / /  \\ \\      / (_) \\ | / ___| ",
            " \\ V /    \\ \\ /\\ / /| |  \\| \\___ \\ ",
            " / . \\     \\ V  V / | | |\\  |___) |",
            "/_/ \\_\\     \\_/\\_/  |_|_| \\_|____/ "
        };
        const char* const oBanner[5] = {
            "  ___    __        ___ _   _ ____  ",
            " / _ \\   \\ \\      / (_) \\ | / ___| ",
            "| | | |   \\ \\ /\\ / /| |  \\| \\___ \\ ",
            "| |_| |    \\ V  V / | | |\\  |___) |",
            " \\___/      \\_/\\_/  |_|_| \\_|____/ "
        };

        const std::string winnerName = isX ? state.player1Name : state.player2Name;
        const std::string subtitle =
            "CHUC MUNG: " + winnerName + (isX ? " [X] CHIEN THANG!" : " [O] CHIEN THANG!");
        const std::string winSymbol = isX ? "*X*" : "*O*";

        constexpr console::Color CYCLE_BG[6] = {
            console::Color::BrightYellow,
            console::Color::BrightCyan,
            console::Color::BrightGreen,
            console::Color::BrightMagenta,
            console::Color::BrightWhite,
            console::Color::Yellow
        };
        constexpr console::Color CYCLE_BANNER[6] = {
            console::Color::BrightYellow,
            console::Color::BrightRed,
            console::Color::BrightGreen,
            console::Color::BrightCyan,
            console::Color::BrightMagenta,
            console::Color::BrightWhite
        };

        console::Beep(880, 90, soundEnabled);

        bool skipped = false;
        for (int step = 0; step < 6 && !skipped; ++step) {
            const console::Color cellBg = CYCLE_BG[step];
            const console::Color cellFg = console::Color::Black;
            for (const auto& pos : winningLine) {
                drawCellStyled(pos.row, pos.col, winSymbol, cellFg, cellBg);
            }

            const console::Color borderCol =
                isX ? console::Color::BrightRed : console::Color::BrightBlue;
            drawBannerBox(
                BANNER_X,
                BANNER_Y,
                isX ? xBanner : oBanner,
                5,
                subtitle,
                borderCol,
                CYCLE_BANNER[step]);

            if (step == 2) {
                console::Beep(1175, 90, soundEnabled);
            }
            skipped = sleepInterruptible(160);
        }

        // Giữ trạng thái nổi bật của chuỗi thắng sau khi kết thúc nhấp nháy
        const console::Color finalBg = isX ? console::Color::Red : console::Color::Blue;
        for (const auto& pos : winningLine) {
            drawCellStyled(pos.row, pos.col, winSymbol, console::Color::BrightWhite, finalBg);
        }
        drawBannerBox(
            BANNER_X,
            BANNER_Y,
            isX ? xBanner : oBanner,
            5,
            subtitle,
            isX ? console::Color::BrightRed : console::Color::BrightBlue,
            console::Color::BrightYellow);

    } else if (state.status == core::GameStatus::Draw) {
        const char* const drawBanner[4] = {
            "==========================================",
            "        * * * HAI BEN HOA NHAU * * *      ",
            "     BAN CO DA DAY - KHONG AI THANG!      ",
            "=========================================="
        };
        const std::string subtitle = state.player1Name + " [X]  1/2 - 1/2  " + state.player2Name + " [O]";

        constexpr console::Color WAVE_COLORS[6] = {
            console::Color::BrightCyan,
            console::Color::BrightYellow,
            console::Color::BrightWhite,
            console::Color::BrightGreen,
            console::Color::BrightMagenta,
            console::Color::BrightYellow
        };

        console::Beep(523, 100, soundEnabled);
        for (int step = 0; step < 6; ++step) {
            drawBannerBox(
                BANNER_X,
                BANNER_Y,
                drawBanner,
                4,
                subtitle,
                WAVE_COLORS[step],
                WAVE_COLORS[(step + 1) % 6]);
            if (sleepInterruptible(140)) {
                break;
            }
        }
        drawBannerBox(
            BANNER_X,
            BANNER_Y,
            drawBanner,
            4,
            subtitle,
            console::Color::BrightYellow,
            console::Color::BrightCyan);
    }

    console::ResetColor();
}

} // namespace caro::ui
