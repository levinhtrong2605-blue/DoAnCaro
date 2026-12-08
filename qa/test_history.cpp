#include "match_history.hpp"
#include "save_load.hpp"
#include "statistics.hpp"
#include "test_framework.hpp"
#include <filesystem>
#include <fstream>
#include <random>
using namespace caro;
using namespace core;
using namespace rules;
int main(){
    test::TestSuite suite;
    const Settings settings{false,false};
    const std::string name="qa_history_test";
    GameState loaded,frame;
    auto make=[&](TimerMode mode=TimerMode::None,bool skip=false){GameState s;s.clock.mode=mode;s.clock.limitMs=mode==TimerMode::None?0:10000;s.clock.skipOnTimeout=skip;initGame(s,7,7);beginHistory(s);return s;};
    auto check=[&](const GameState& s){
        CHECK(validateHistory(s));CHECK(storage::saveGame(s,name,true).isSuccess());
        CHECK(storage::loadGame(name,loaded).isSuccess());CHECK(loaded.board==s.board);
        CHECK(loaded.history.size()==s.history.size());CHECK(loaded.seriesLimit==s.seriesLimit);
        CHECK(loaded.currentTurn==s.currentTurn && loaded.lastMove==s.lastMove);
        CHECK(replayFrame(s,s.history.size(),frame));CHECK(frame.board==s.board && frame.status==s.status);
    };
    auto s=make();CHECK(!undoMove(s));check(s);
    CHECK(recordedMove(s,0,0,settings)==MoveResult::Ok);CHECK(recordedMove(s,0,0,settings)==MoveResult::Occupied);
    CHECK(recordedMove(s,1,0,settings)==MoveResult::Ok);CHECK(s.history.size()==2);check(s);
    CHECK(replayFrame(s,0,frame));CHECK(frame.moveCount==0);CHECK(replayFrame(s,1,frame));CHECK(frame.moveCount==1 && getCell(frame,0,0)==Cell::X);CHECK(s.moveCount==2);
    CHECK(undoMove(s));CHECK(s.moveCount==1 && s.currentTurn==Player::PlayerO && s.lastMove==Position{0,0});check(s);
    CHECK(undoMove(s));CHECK(s.moveCount==0 && s.lastMove==Position{-1,-1});CHECK(!undoMove(s));check(s);
    s=make(TimerMode::PerTurn,true);
    CHECK(recordedTick(s,10000)==TickResult::Skipped);CHECK(recordedTick(s,2000)==TickResult::NoChange);
    CHECK(recordedMove(s,2,2,settings)==MoveResult::Ok);CHECK(recordedTick(s,10000)==TickResult::Skipped);check(s);
    CHECK(undoMove(s));CHECK(s.moveCount==0 && s.skippedX==1 && s.skippedO==0 && s.currentTurn==Player::PlayerO && s.clock.oMs==8000);check(s);CHECK(!undoMove(s));
    s=make(TimerMode::PerPlayer);s.aiDifficulty=AiDifficulty::Hard;s.humanSide=Player::PlayerO;
    recordedMove(s,3,3,settings);CHECK(!undoMove(s));recordedTick(s,1234);recordedMove(s,3,4,settings);recordedTick(s,900);recordedMove(s,4,3,settings);recordedTick(s,500);check(s);
    CHECK(undoMove(s));CHECK(s.moveCount==1 && s.currentTurn==Player::PlayerO && s.clock.oMs==8766 && s.clock.xMs==10000);check(s);CHECK(!undoMove(s));
    s=make();for(int i=0;i<4;++i){recordedMove(s,0,i,settings);recordedMove(s,2,i,settings);}recordedMove(s,0,4,settings);CHECK(s.status==GameStatus::XWon);CHECK(!undoMove(s));check(s);
    // Even without a timeline, a v4 explicit win must identify the winning last move.
    auto falseWin=s;falseWin.historyEnabled=false;falseWin.history.clear();falseWin.historyBaseLast={-1,-1};
    falseWin.lastMove={2,3};CHECK(storage::saveGame(falseWin,name,true).isSuccess());CHECK(!storage::loadGame(name,loaded).isSuccess());
    falseWin.lastMove={0,4};falseWin.currentTurn=Player::PlayerO;CHECK(storage::saveGame(falseWin,name,true).isSuccess());CHECK(!storage::loadGame(name,loaded).isSuccess());
    CHECK(replayFrame(s,8,frame));CHECK(frame.status==GameStatus::Playing);CHECK(frame.moveCount==8);
    s=make(TimerMode::WholeMatch);recordedMove(s,1,1,settings);recordedTick(s,10000);CHECK(s.status==GameStatus::Draw);check(s);
    // Old save: baseline is the actual loaded board, not an invented sequence.
    s=make();s.historyEnabled=false;placeMove(s,0,0,settings);beginHistory(s);CHECK(!undoMove(s));recordedMove(s,0,1,settings);check(s);CHECK(replayFrame(s,0,frame));CHECK(frame.moveCount==1 && frame.lastMove==Position{0,0});CHECK(undoMove(s));CHECK(s.moveCount==1 && !undoMove(s));check(s);
    // Invalid history must not replace destination state.
    s=make();recordedMove(s,0,0,settings);recordedMove(s,0,1,settings);check(s);auto bad=s;bad.history[1].position={0,0};CHECK(!validateHistory(bad));CHECK(storage::saveGame(bad,name,true).isSuccess());CHECK(!storage::loadGame(name,loaded).isSuccess());CHECK(loaded.board==s.board);
    bad=s;bad.history[0].player=Player::PlayerO;CHECK(!validateHistory(bad));
    bad=s;bad.historyBaseLast={5,5};CHECK(!validateHistory(bad));
    // Series scores follow names across a color exchange and survive reload.
    for(int limit:{3,5,7}){
        s=make();s.seriesLimit=limit;s.aiDifficulty=AiDifficulty::Easy;s.humanSide=Player::PlayerX;s.player1Name="Alice";s.player2Name="CPU";
        agreeDraw(s);bool done=false;CHECK(stats::recordResult(s,done));CHECK(!stats::recordResult(s,done));CHECK(!stats::seriesFinished(s));check(s);
        stats::nextRound(s,true);CHECK(s.player2Name=="Alice" && s.humanSide==Player::PlayerO && s.scoreDraw==1 && s.history.empty());check(s);
        // O wins every remaining round (X resigns); early clinch if no rival can catch up.
        while(!stats::seriesFinished(s)){resign(s);done=false;CHECK(stats::recordResult(s,done));check(s);if(!stats::seriesFinished(s))stats::nextRound(s,false);}
        CHECK(stats::seriesSummary(s).find("Alice thang chung cuoc")!=std::string::npos);CHECK(stats::roundsPlayed(s)<=limit);
        stats::nextRound(s,true);CHECK(s.scorePlayer1==0 && s.scorePlayer2==0 && s.scoreDraw==0 && s.humanSide==Player::PlayerX && s.player1Name=="Alice");check(s);
    }
    s=make();s.seriesLimit=3;for(int i=0;i<3;++i){agreeDraw(s);bool done=false;stats::recordResult(s,done);if(i<2)stats::nextRound(s,false);}CHECK(stats::seriesFinished(s));CHECK(stats::seriesSummary(s).find("Hoa chung cuoc")!=std::string::npos);check(s);
    // Randomized timeline with clock, skip, replay and undo, in all timer modes.
    std::mt19937 rng(2026);
    for(auto mode:{TimerMode::None,TimerMode::WholeMatch,TimerMode::PerPlayer,TimerMode::PerTurn})for(int run=0;run<10;++run){
        s=make(mode,mode==TimerMode::PerTurn);
        for(int i=0;i<30 && s.status==GameStatus::Playing;++i){
            recordedTick(s,rng()%3000);
            if(s.status!=GameStatus::Playing)break;
            if(rng()%6==0)undoMove(s);else recordedMove(s,rng()%7,rng()%7,settings);
            CHECK(validateHistory(s));
        }
        check(s);
    }
    std::filesystem::remove(storage::getSaveFilePath(name));
    std::cout<<"History/undo/replay/series: "<<suite.passed<<" passed, "<<suite.failed<<" failed\n";
    return suite.failed?1:0;
}
