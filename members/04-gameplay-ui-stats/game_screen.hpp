#pragma once

#include "game_state.hpp"
#include <string>

namespace caro::ui {

// Vẽ hai bảng thông tin HUD hai bên bàn cờ:
// - Tên 2 người chơi, lượt hiện tại (tô màu), số nước từng bên X/O, tỉ số phiên đấu,
// - Bảng phím tắt điều khiển, và dòng thông báo trạng thái `message`.
void drawHud(const caro::core::GameState& state, const std::string& message = "");

} // namespace caro::ui
