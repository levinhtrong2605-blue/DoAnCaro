#pragma once

#include "game_state.hpp"
#include "win_checker.hpp"

namespace caro::rules {

enum class MoveResult {
    Ok,
    OutOfBounds,
    Occupied,
    GameOver
};

// Thực hiện đặt quân tại (row, col) cho người chơi hiện tại:
// - Kiểm tra ván còn đang Playing, tọa độ hợp lệ, ô trống.
// - Đặt quân, tăng moveCount, cập nhật lastMove.
// - Đánh giá thắng / hòa; chỉ đổi lượt khi trạng thái còn là Playing.
MoveResult placeMove(
    caro::core::GameState& state,
    int row,
    int col,
    const Settings& settings = Settings{});

} // namespace caro::rules
