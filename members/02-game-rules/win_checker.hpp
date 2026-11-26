#pragma once

#include "game_state.hpp"
#include <vector>

namespace caro::rules {

constexpr int WIN_LENGTH = 5;

struct Settings {
    bool blockBothEnds{false};
    bool soundEnabled{true};
};

// Tìm chuỗi thắng (>= 5 quân liên tiếp) đi qua nước vừa đánh `last`.
// Trả về danh sách tọa độ chuỗi thắng, hoặc vector rỗng nếu chưa thắng.
std::vector<caro::core::Position> findWinningLine(
    const caro::core::GameState& state,
    caro::core::Position last,
    const Settings& settings = Settings{});

// Kiểm tra xem loại quân `stone` có bất kỳ chuỗi thắng nào trên bàn cờ hay không (hỗ trợ validate file save).
bool hasWinningLine(
    const caro::core::GameState& state,
    caro::core::Cell stone,
    const Settings& settings = Settings{});

// Kiểm tra bàn cờ đã đầy kín quân hay chưa.
bool isBoardFull(const caro::core::GameState& state);

// Đếm tổng số quân `stone` (Cell::X hoặc Cell::O) trên bàn cờ (hỗ trợ HUD).
int countStones(const caro::core::GameState& state, caro::core::Cell stone);

} // namespace caro::rules
