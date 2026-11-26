#include "statistics.hpp"

namespace caro::stats {

void recordResult(caro::core::GameState& state) {
    switch (state.status) {
        case core::GameStatus::XWon:
            ++state.scorePlayer1;
            break;
        case core::GameStatus::OWon:
            ++state.scorePlayer2;
            break;
        case core::GameStatus::Draw:
            ++state.scoreDraw;
            break;
        case core::GameStatus::Playing:
        default:
            break;
    }
}

bool recordResult(caro::core::GameState& state, bool& resultRecorded) {
    if (resultRecorded || state.status == core::GameStatus::Playing) {
        return false;
    }
    recordResult(state);
    resultRecorded = true;
    return true;
}

} // namespace caro::stats
