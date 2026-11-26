#pragma once

#include "game_state.hpp"
#include <vector>

namespace caro::ui {

// Phát hiệu ứng kết thúc ván cờ:
// - XWon / OWon: chuỗi thắng nhấp nháy đổi màu ~6 lần + banner ASCII lớn "X WINS" / "O WINS" kèm tên người thắng.
// - Draw: hiệu ứng đổi màu khung + banner ASCII "HAI BEN HOA NHAU".
// - Nhấn phím bất kỳ để bỏ qua hiệu ứng ngay lập tức; luôn khôi phục màu mặc định trước khi thoát hàm.
void playResultEffect(
    const caro::core::GameState& state,
    const std::vector<caro::core::Position>& winningLine,
    bool soundEnabled = true);

} // namespace caro::ui
