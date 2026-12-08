#pragma once
#include "game_state.hpp"
#include "game_rules.hpp"
#include "match_history.hpp"
#include <chrono>
#include <random>
#include <string>
namespace caro::pixel {
struct Config {
    int size{13}; core::AiDifficulty ai{core::AiDifficulty::None}; core::Player human{core::Player::PlayerX};
    core::TimerMode timer{core::TimerMode::None}; int seconds{300}; bool skip{false}; int series{0};
    std::string xName{"Player 1"},oName{"Player 2"}; bool block{false},sound{true};
};
class Session {
public:
    core::GameState state;
    core::Position cursor{-1,-1};
    std::string message;
    bool active{false},recorded{false};
    bool aiTurn() const;
    rules::Settings settings() const {return {state.blockBothEnds,state.soundEnabled};}
    void start(const Config& cfg);
    rules::MoveResult move(int row,int col,bool fromAi=false);
    rules::TickResult tick(std::int64_t ms);
    bool playAi(std::mt19937& rng);
    void finish(); bool undo(); void resign(); void draw(); void next(bool swap);
    bool save(const std::string& name,bool overwrite=false);
    bool load(const std::string& name);
    // Validate candidate first, then preserve the current match under a unique name.
    bool replaceFromSave(const std::string& name, std::string& recovery);
};
}
