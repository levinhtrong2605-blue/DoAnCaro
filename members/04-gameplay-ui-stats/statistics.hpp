#pragma once

#include "game_state.hpp"

namespace caro::stats {

// Cộng điểm kết quả ván cờ vào scorePlayer1 / scorePlayer2 / scoreDraw.
void recordResult(caro::core::GameState& state);

// Phiên bản có cờ `resultRecorded` của vòng lặp ứng dụng để đảm bảo mỗi ván chỉ cộng điểm đúng 1 lần.
bool recordResult(caro::core::GameState& state, bool& resultRecorded);

} // namespace caro::stats
