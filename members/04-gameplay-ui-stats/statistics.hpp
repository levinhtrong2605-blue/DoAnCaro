#pragma once

#include "game_state.hpp"

namespace caro::stats {

// Cộng điểm kết quả ván cờ vào scorePlayer1 / scorePlayer2 / scoreDraw.
void recordResult(caro::core::GameState& state);

// Phiên bản có cờ `resultRecorded` của vòng lặp ứng dụng để đảm bảo mỗi ván chỉ cộng điểm đúng 1 lần.
bool recordResult(caro::core::GameState& state, bool& resultRecorded);

// Series scores remain attached to player names when colors are exchanged.
int roundsPlayed(const core::GameState& state);
bool seriesFinished(const core::GameState& state);
std::string seriesSummary(const core::GameState& state);
void nextRound(core::GameState& state, bool swapSides);

} // namespace caro::stats
