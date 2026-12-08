#include "game_rules.hpp"

namespace caro::rules {

MoveResult placeMove(
    caro::core::GameState& state,
    int row,
    int col,
    const Settings& settings) {
    if (state.status != core::GameStatus::Playing) {
        return MoveResult::GameOver;
    }

    if (!core::isValidPosition(state, row, col)) {
        return MoveResult::OutOfBounds;
    }

    if (core::getCell(state, row, col) != core::Cell::Empty) {
        return MoveResult::Occupied;
    }

    state.blockBothEnds = settings.blockBothEnds;
    state.soundEnabled = settings.soundEnabled;
    const core::Cell currentStone = core::playerToCell(state.currentTurn);
    core::setCell(state, row, col, currentStone);
    state.moveCount++;
    state.lastMove = {row, col};

    const auto winningLine = findWinningLine(state, state.lastMove, settings);
    if (!winningLine.empty()) {
        state.endReason = core::EndReason::FiveInRow;
        state.status = (state.currentTurn == core::Player::PlayerX)
                           ? core::GameStatus::XWon
                           : core::GameStatus::OWon;
    } else if (isBoardFull(state)) {
        state.status = core::GameStatus::Draw;
        state.endReason = core::EndReason::BoardFull;
    } else {
        state.status = core::GameStatus::Playing;
        core::switchTurn(state);
        if (state.clock.mode == core::TimerMode::PerTurn)
            core::resetClock(state);
    }

    return MoveResult::Ok;
}

} // namespace caro::rules
