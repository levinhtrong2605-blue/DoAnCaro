#include "statistics.hpp"
#include <algorithm>
#include <limits>
#include <utility>

namespace caro::stats {

void recordResult(caro::core::GameState& state) {
    switch (state.status) {
        case core::GameStatus::XWon:
            if(state.scorePlayer1<std::numeric_limits<int>::max()) ++state.scorePlayer1;
            break;
        case core::GameStatus::OWon:
            if(state.scorePlayer2<std::numeric_limits<int>::max()) ++state.scorePlayer2;
            break;
        case core::GameStatus::Draw:
            if(state.scoreDraw<std::numeric_limits<int>::max()) ++state.scoreDraw;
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

int roundsPlayed(const core::GameState& s) {
    const auto n=static_cast<std::int64_t>(s.scorePlayer1)+s.scorePlayer2+s.scoreDraw;
    return static_cast<int>(std::min<std::int64_t>(n,std::numeric_limits<int>::max()));
}
bool seriesFinished(const core::GameState& s) {
    if(!s.seriesLimit)return false;
    const int remaining=std::max(0,s.seriesLimit-roundsPlayed(s));
    const auto diff=static_cast<std::int64_t>(s.scorePlayer1)-s.scorePlayer2;
    return remaining==0 || diff>remaining || -diff>remaining;
}
std::string seriesSummary(const core::GameState& s) {
    if(!s.seriesLimit)return "Choi tu do";
    const std::string tag="BO"+std::to_string(s.seriesLimit)+" | ";
    if(seriesFinished(s)){
        if(s.scorePlayer1==s.scorePlayer2)return tag+"Hoa chung cuoc";
        return tag+(s.scorePlayer1>s.scorePlayer2?s.player1Name:s.player2Name)+" thang chung cuoc";
    }
    return tag+"Van "+std::to_string(roundsPlayed(s)+(s.status==core::GameStatus::Playing?1:0))+"/"+std::to_string(s.seriesLimit);
}
void nextRound(core::GameState& s,bool swapSides){
    if(seriesFinished(s))core::resetScores(s);
    if(swapSides){
        std::swap(s.player1Name,s.player2Name);
        std::swap(s.scorePlayer1,s.scorePlayer2);
        if(s.aiDifficulty!=core::AiDifficulty::None)s.humanSide=core::getOpponent(s.humanSide);
    }
    core::resetGame(s);
}
} // namespace caro::stats
