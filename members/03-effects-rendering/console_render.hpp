#pragma once

#include "console.hpp"
#include "game_state.hpp"
#include <string>

namespace caro::ui {

// Hằng số bố cục màn hình: bàn cờ 12x12 bên trái (mỗi ô rộng 4 ký tự, cao 2 dòng), HUD bên phải
constexpr int BOARD_ORIGIN_X = 4;
constexpr int BOARD_ORIGIN_Y = 2;
constexpr int CELL_WIDTH = 4;   // 1 ký tự vách '|' + 3 ký tự lòng ô
constexpr int CELL_HEIGHT = 2;  // 1 dòng lưới '+---' + 1 dòng nội dung
constexpr int HUD_ORIGIN_X = 56;
constexpr int HUD_ORIGIN_Y = 1;
constexpr int PROMPT_ORIGIN_X = 2;
constexpr int PROMPT_ORIGIN_Y = 28;

// Vẽ khung lưới bàn cờ, tiêu đề hàng/cột và toàn bộ các ô (chỉ gọi 1 lần khi vào trận hoặc sau khi tải file)
void drawBoardFrame(const caro::core::GameState& state, caro::core::Position cursor = {-1, -1});

// Vẽ duy nhất lòng ô (row, col) rộng 3 ký tự: X đỏ, O xanh dương, con trỏ nền sáng, nước cuối có ngoặc [X]/[O]
void drawCell(const caro::core::GameState& state, int row, int col, bool isCursor = false);

// Chỉ cập nhật 2 ô khi người chơi di chuyển con trỏ (không xóa màn hình -> không nhấp nháy)
void drawCursor(
    const caro::core::GameState& state,
    caro::core::Position oldCursor,
    caro::core::Position newCursor);

// Vẽ nội dung tùy biến vào lòng ô (row, col) phục vụ hiệu ứng nhấp nháy chuỗi thắng
void drawCellStyled(
    int row,
    int col,
    const std::string& threeChars,
    caro::console::Color fg,
    caro::console::Color bg);

// Xóa sạch vùng dòng nhắc nhập liệu bên dưới bàn cờ
void clearPromptArea(int startY = PROMPT_ORIGIN_Y, int lineCount = 5, int width = 106);

} // namespace caro::ui
