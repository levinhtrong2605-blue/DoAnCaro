#pragma once
#include "console.hpp"
#include "game_state.hpp"
#include <string>

namespace caro::ui {
// Layout coordinates are in visible character cells, never the scrollback buffer.
struct Layout {
    console::WindowSize window{0,0};
    int boardX{0}, boardY{0}, boardWidth{0}, boardHeight{0};
    int cellWidth{4}, cellHeight{2};
    int leftX{0}, rightX{0}, panelY{0}, panelWidth{20};
    int promptY{0};
    bool fits{false};
};
Layout calculateLayout(console::WindowSize window, int rows, int cols);
const Layout& currentLayout();
void drawBoardFrame(const core::GameState& state, core::Position cursor = {-1,-1});
void drawCell(const core::GameState& state, int row, int col, bool isCursor = false);
void drawCursor(const core::GameState& state, core::Position oldCursor, core::Position newCursor);
void drawCellStyled(int row, int col, const std::string& threeChars,
                    console::Color fg, console::Color bg);
void clearPromptArea(int startY = -1, int lineCount = 4, int width = -1);
void drawPrompt(const std::string& text, int line = 0, console::Color color = console::Color::Black);
} // namespace caro::ui
