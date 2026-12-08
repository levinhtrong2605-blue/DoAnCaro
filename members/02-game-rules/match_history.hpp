#pragma once
#include "game_rules.hpp"
#include "match_clock.hpp"
#include <cstddef>
#include <utility>

namespace caro::rules {
// Legacy games start at their loaded board; no fabricated move order.
inline constexpr std::size_t MAX_HISTORY_EVENTS = 100000;
inline void beginHistory(core::GameState& s) {
    s.historyEnabled=true; s.history.clear(); s.historyBaseLast=s.lastMove;
}
inline core::TurnEvent captureTurn(const core::GameState& s,core::Position p) {
    return {p,s.currentTurn,s.clock.xMs,s.clock.oMs,s.clock.sharedMs};
}
inline void appendEvent(core::GameState& s,const core::TurnEvent& e) {
    if(!s.historyEnabled)return;
    // Bound save size even if a player repeatedly lets a skip timer expire.
    if(s.history.size()>=MAX_HISTORY_EVENTS){beginHistory(s);return;}
    s.history.push_back(e);
}
inline MoveResult recordedMove(core::GameState& s,int row,int col,const Settings& settings) {
    auto e=captureTurn(s,{row,col});
    auto result=placeMove(s,row,col,settings);
    if(result==MoveResult::Ok)appendEvent(s,e);
    return result;
}
inline TickResult recordedTick(core::GameState& s,std::int64_t ms) {
    auto e=captureTurn(s,{-1,-1});
    auto result=tickClock(s,ms);
    if(result==TickResult::Skipped)appendEvent(s,e);
    return result;
}
inline bool isSkip(const core::TurnEvent& e){return e.position==core::Position{-1,-1};}
inline void restoreClock(core::GameState& s,const core::TurnEvent& e){
    s.clock.xMs=e.xMs;s.clock.oMs=e.oMs;s.clock.sharedMs=e.sharedMs;
}
inline bool reverseEvent(core::GameState& s,const core::TurnEvent& e){
    using namespace core;
    if(e.player!=Player::PlayerX && e.player!=Player::PlayerO)return false;
    if(isSkip(e)){
        auto& n=e.player==Player::PlayerX?s.skippedX:s.skippedO;
        if(n<=0)return false;
        --n;
    }else{
        if(!isValidPosition(s,e.position.row,e.position.col) ||
           getCell(s,e.position.row,e.position.col)!=playerToCell(e.player) || s.moveCount<=0)return false;
        setCell(s,e.position.row,e.position.col,Cell::Empty);--s.moveCount;
    }
    s.status=GameStatus::Playing;s.endReason=EndReason::None;s.currentTurn=e.player;restoreClock(s,e);
    return true;
}
inline bool historyBase(const core::GameState& s,core::GameState& base){
    using namespace core;
    if(!s.historyEnabled || s.history.size()>MAX_HISTORY_EVENTS)return false;
    base=s;base.history.clear();base.historyEnabled=false;
    for(auto it=s.history.rbegin();it!=s.history.rend();++it)if(!reverseEvent(base,*it))return false;
    if(!s.history.empty())base.lastMove=s.historyBaseLast;
    else if(s.historyBaseLast!=s.lastMove)return false;
    // A terminal snapshot with no history can be displayed, not rewound.
    // Series scores may already include the current result; do not treat the
    // historical playing frame as a new series round for validation.
    base.seriesLimit=0;
    return isValidGameState(base);
}
inline bool applyEvent(core::GameState& s,const core::TurnEvent& e,const Settings& settings){
    using namespace core;
    if(s.status!=GameStatus::Playing || s.currentTurn!=e.player)return false;
    // Time can only decrease between two events, and only on the active clock.
    const auto& c=s.clock;
    if(e.xMs>c.xMs || e.oMs>c.oMs || e.sharedMs>c.sharedMs ||
       (c.mode!=TimerMode::WholeMatch && e.sharedMs!=c.sharedMs) ||
       (c.mode==TimerMode::WholeMatch && (e.xMs!=c.xMs || e.oMs!=c.oMs)) ||
       (e.player==Player::PlayerX && e.oMs!=c.oMs) ||
       (e.player==Player::PlayerO && e.xMs!=c.xMs))return false;
    restoreClock(s,e);
    if(!isValidClock(s))return false;
    if(isSkip(e)){
        if(c.mode!=TimerMode::PerTurn || !c.skipOnTimeout)return false;
        return tickClock(s,e.player==Player::PlayerX?e.xMs:e.oMs)==TickResult::Skipped;
    }
    return placeMove(s,e.position.row,e.position.col,settings)==MoveResult::Ok;
}
inline bool validateHistory(const core::GameState& s){
    using namespace core;
    if(!s.historyEnabled)return s.history.empty() && s.historyBaseLast==Position{-1,-1};
    GameState base;
    if(!historyBase(s,base))return false;
    const Settings settings{s.blockBothEnds,s.soundEnabled};
    for(const auto& e:s.history)if(!applyEvent(base,e,settings))return false;
    if(base.board!=s.board || base.moveCount!=s.moveCount || base.lastMove!=s.lastMove ||
       base.skippedX!=s.skippedX || base.skippedO!=s.skippedO || base.currentTurn!=s.currentTurn)return false;
    if(base.status!=GameStatus::Playing && (base.status!=s.status || base.endReason!=s.endReason))return false;
    if(!s.history.empty()){
        const auto& a=base.clock;const auto& b=s.clock;
        if(b.xMs>a.xMs || b.oMs>a.oMs || b.sharedMs>a.sharedMs ||
           (s.currentTurn==Player::PlayerX && b.oMs!=a.oMs) ||
           (s.currentTurn==Player::PlayerO && b.xMs!=a.xMs))return false;
    }
    return true;
}
inline bool undoMove(core::GameState& s){
    using namespace core;
    if(s.status!=GameStatus::Playing || !s.historyEnabled)return false;
    std::size_t target=s.history.size();
    while(target>0){--target;const auto& e=s.history[target];
        if(!isSkip(e) && (s.aiDifficulty==AiDifficulty::None || e.player==s.humanSide))break;
    }
    if(s.history.empty() || isSkip(s.history[target]) ||
       (s.aiDifficulty!=AiDifficulty::None && s.history[target].player!=s.humanSide))return false;
    GameState restored=s;
    for(std::size_t i=s.history.size();i>target;--i)if(!reverseEvent(restored,s.history[i-1]))return false;
    restored.history.resize(target);
    restored.lastMove=restored.historyBaseLast;
    for(auto it=restored.history.rbegin();it!=restored.history.rend();++it)if(!isSkip(*it)){restored.lastMove=it->position;break;}
    if(!isValidGameState(restored))return false;
    s=std::move(restored);return true;
}
inline bool replayFrame(const core::GameState& s,std::size_t count,core::GameState& frame){
    if(count>s.history.size() || !historyBase(s,frame))return false;
    if(count==s.history.size()){frame=s;frame.history.clear();frame.historyEnabled=false;return true;}
    const Settings settings{s.blockBothEnds,s.soundEnabled};
    for(std::size_t i=0;i<count;++i)if(!applyEvent(frame,s.history[i],settings))return false;
    return true;
}
} // namespace caro::rules
