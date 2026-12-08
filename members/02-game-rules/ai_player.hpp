#pragma once
#include "game_state.hpp"
#include "win_checker.hpp"
#include <chrono>
#include <random>

namespace caro::rules {
// Returns {-1,-1} if no legal move exists or the match is not in progress.
// The input GameState is never mutated. Easy uses the supplied RNG; other levels
// are deterministic except when a time budget interrupts a search iteration.
core::Position chooseAiMove(const core::GameState& state, const Settings& settings,
                            std::mt19937& rng,
                            std::chrono::milliseconds budget = std::chrono::milliseconds{180});
} // namespace caro::rules
