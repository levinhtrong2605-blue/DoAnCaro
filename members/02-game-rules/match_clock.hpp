#pragma once
#include "game_state.hpp"
#include <algorithm>

namespace caro::rules {
// Pure clock operations; application supplies elapsed steady_clock milliseconds.
// Non-blocking input and clock polling live in TV05, not in the game rules.
enum class TickResult { NoChange, Skipped, Finished };
inline void resign(core::GameState& s) {
    if (s.status != core::GameStatus::Playing) return;
    s.status = s.currentTurn == core::Player::PlayerX ? core::GameStatus::OWon : core::GameStatus::XWon;
    s.endReason = core::EndReason::Resignation;
}
inline void agreeDraw(core::GameState& s) {
    if (s.status != core::GameStatus::Playing) return;
    s.status = core::GameStatus::Draw;
    s.endReason = core::EndReason::AgreedDraw;
}
inline TickResult tickClock(core::GameState& s, std::int64_t elapsedMs) {
    using namespace core;
    auto& c = s.clock;
    if (elapsedMs <= 0 || s.status != GameStatus::Playing || c.mode == TimerMode::None)
        return TickResult::NoChange;
    auto& remaining = c.mode == TimerMode::WholeMatch ? c.sharedMs :
        s.currentTurn == Player::PlayerX ? c.xMs : c.oMs;
    if (elapsedMs < remaining) { remaining -= elapsedMs; return TickResult::NoChange; }
    remaining = 0;
    if (c.mode == TimerMode::PerTurn && c.skipOnTimeout) {
        // One expiry per poll. Do not charge the next player for scheduler latency.
        auto& skips = s.currentTurn == Player::PlayerX ? s.skippedX : s.skippedO;
        if (skips < 1000000000) {
            ++skips;
            switchTurn(s);
            resetClock(s);
            return TickResult::Skipped;
        }
        // At the defensive counter limit, end the match rather than overflow.
    }
    s.status = c.mode == TimerMode::WholeMatch ? GameStatus::Draw :
        s.currentTurn == Player::PlayerX ? GameStatus::OWon : GameStatus::XWon;
    s.endReason = EndReason::Timeout;
    return TickResult::Finished;
}
} // namespace caro::rules
