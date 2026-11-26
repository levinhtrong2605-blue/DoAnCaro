#include "console_render.hpp"
#include <iomanip>
#include <iostream>

namespace caro::ui {

void drawCellStyled(
    int row,
    int col,
    const std::string& threeChars,
    caro::console::Color fg,
    caro::console::Color bg) {
    const int screenX = BOARD_ORIGIN_X + col * CELL_WIDTH + 1;
    const int screenY = BOARD_ORIGIN_Y + row * CELL_HEIGHT + 1;

    console::GotoXY(screenX, screenY);
    console::SetColor(fg, bg);
    if (threeChars.size() >= 3) {
        std::cout << threeChars.substr(0, 3);
    } else {
        std::cout << std::left << std::setw(3) << threeChars;
    }
    console::ResetColor();
}

void drawCell(const caro::core::GameState& state, int row, int col, bool isCursor) {
    if (!core::isValidPosition(state, row, col)) {
        return;
    }

    const core::Cell cell = core::getCell(state, row, col);
    const bool isLast = (state.lastMove.row == row && state.lastMove.col == col);

    char sym = ' ';
    if (cell == core::Cell::X) {
        sym = 'X';
    } else if (cell == core::Cell::O) {
        sym = 'O';
    }

    std::string content = "   ";
    if (cell != core::Cell::Empty) {
        if (isLast) {
            content = std::string("[") + sym + "]";
        } else {
            content = std::string(" ") + sym + " ";
        }
    } else if (isCursor) {
        content = " + ";
    }

    console::Color fg = console::Color::White;
    console::Color bg = console::Color::Black;

    if (isCursor) {
        bg = console::Color::BrightYellow;
        if (cell == core::Cell::X) {
            fg = console::Color::Red;
        } else if (cell == core::Cell::O) {
            fg = console::Color::Blue;
        } else {
            fg = console::Color::Black;
        }
    } else {
        bg = console::Color::Black;
        if (cell == core::Cell::X) {
            fg = console::Color::BrightRed;
        } else if (cell == core::Cell::O) {
            fg = console::Color::BrightBlue;
        } else {
            fg = console::Color::Gray;
        }
    }

    drawCellStyled(row, col, content, fg, bg);
}

void drawCursor(
    const caro::core::GameState& state,
    caro::core::Position oldCursor,
    caro::core::Position newCursor) {
    if (oldCursor != newCursor && core::isValidPosition(state, oldCursor.row, oldCursor.col)) {
        drawCell(state, oldCursor.row, oldCursor.col, false);
    }
    if (core::isValidPosition(state, newCursor.row, newCursor.col)) {
        drawCell(state, newCursor.row, newCursor.col, true);
    }
}

void drawBoardFrame(const caro::core::GameState& state, caro::core::Position cursor) {
    // Tiêu đề phía trên bàn cờ
    console::GotoXY(BOARD_ORIGIN_X, 0);
    console::SetColor(console::Color::BrightCyan, console::Color::Black);
    std::cout << "=== CO CARO CONSOLE 12x12 (NHOM 10 - CSLT) ===";

    // Chỉ số cột (0 .. cols-1)
    console::GotoXY(BOARD_ORIGIN_X, BOARD_ORIGIN_Y - 1);
    console::SetColor(console::Color::BrightYellow, console::Color::Black);
    for (int c = 0; c < state.cols; ++c) {
        std::cout << " " << std::setw(2) << c << " ";
    }

    // Lưới ngang + dọc
    std::string horizontalBorder = "+";
    for (int c = 0; c < state.cols; ++c) {
        horizontalBorder += "---+";
    }

    for (int r = 0; r < state.rows; ++r) {
        const int borderY = BOARD_ORIGIN_Y + r * CELL_HEIGHT;
        const int cellY = borderY + 1;

        console::GotoXY(BOARD_ORIGIN_X, borderY);
        console::SetColor(console::Color::Gray, console::Color::Black);
        std::cout << horizontalBorder;

        // Chỉ số hàng bên trái
        console::GotoXY(1, cellY);
        console::SetColor(console::Color::BrightYellow, console::Color::Black);
        std::cout << std::setw(2) << r << " ";

        // Các vách dọc '|'
        console::SetColor(console::Color::Gray, console::Color::Black);
        for (int c = 0; c <= state.cols; ++c) {
            console::GotoXY(BOARD_ORIGIN_X + c * CELL_WIDTH, cellY);
            std::cout << "|";
        }
    }

    // Đường biên đáy bàn cờ
    console::GotoXY(BOARD_ORIGIN_X, BOARD_ORIGIN_Y + state.rows * CELL_HEIGHT);
    console::SetColor(console::Color::Gray, console::Color::Black);
    std::cout << horizontalBorder;
    console::ResetColor();

    // Vẽ toàn bộ lòng ô
    for (int r = 0; r < state.rows; ++r) {
        for (int c = 0; c < state.cols; ++c) {
            const bool isCur = (cursor.row == r && cursor.col == c);
            drawCell(state, r, c, isCur);
        }
    }
}

void clearPromptArea(int startY, int lineCount, int width) {
    console::ResetColor();
    const std::string blank(static_cast<std::size_t>(width), ' ');
    for (int i = 0; i < lineCount; ++i) {
        console::GotoXY(PROMPT_ORIGIN_X, startY + i);
        std::cout << blank;
    }
    std::cout << std::flush;
}

} // namespace caro::ui
