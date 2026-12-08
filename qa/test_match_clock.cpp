#include "game_state.hpp"
#include "game_rules.hpp"
#include "match_clock.hpp"
#include "save_load.hpp"
#include "statistics.hpp"
#include "test_framework.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <chrono>

using namespace caro;
using namespace core;
namespace {
GameState game(TimerMode mode, bool skip=false) {
    GameState s;
    s.clock.mode=mode;
    s.clock.limitMs=mode==TimerMode::None?0:10000;
    s.clock.skipOnTimeout=skip;
    initGame(s,7,7);
    return s;
}
}
int main(){
    test::TestSuite suite;
    using rules::TickResult;
    GameState loaded;
    const std::string name="qa_v2_clock_test";
    auto roundTrip=[&](const GameState& s){
        CHECK(storage::saveGame(s,name,true).isSuccess());
        CHECK(storage::loadGame(name,loaded).isSuccess());
        CHECK(loaded.board==s.board);
        CHECK(loaded.currentTurn==s.currentTurn);
        CHECK(loaded.status==s.status);
        CHECK(loaded.endReason==s.endReason);
        CHECK(loaded.skippedX==s.skippedX && loaded.skippedO==s.skippedO);
        CHECK(loaded.clock.mode==s.clock.mode && loaded.clock.skipOnTimeout==s.clock.skipOnTimeout);
        CHECK(loaded.clock.limitMs==s.clock.limitMs);
        CHECK(loaded.clock.xMs==s.clock.xMs && loaded.clock.oMs==s.clock.oMs && loaded.clock.sharedMs==s.clock.sharedMs);
        CHECK(loaded.blockBothEnds==s.blockBothEnds && loaded.soundEnabled==s.soundEnabled);
        CHECK(loaded.scorePlayer1==s.scorePlayer1 && loaded.scorePlayer2==s.scorePlayer2 && loaded.scoreDraw==s.scoreDraw);
        CHECK(isValidGameState(loaded));
    };
    auto s=game(TimerMode::None);
    CHECK(rules::tickClock(s,50000)==TickResult::NoChange);
    CHECK(s.status==GameStatus::Playing);roundTrip(s);
    s=game(TimerMode::WholeMatch);
    CHECK(rules::tickClock(s,4000)==TickResult::NoChange);
    CHECK(s.clock.sharedMs==6000);
    CHECK(rules::placeMove(s,0,0)==rules::MoveResult::Ok);
    CHECK(s.clock.sharedMs==6000);
    CHECK(rules::tickClock(s,5999)==TickResult::NoChange);
    CHECK(s.clock.sharedMs==1);roundTrip(s);
    CHECK(rules::tickClock(s,1)==TickResult::Finished);
    CHECK(s.status==GameStatus::Draw && s.endReason==EndReason::Timeout);
    CHECK(rules::tickClock(s,10000)==TickResult::NoChange);roundTrip(s);
    bool recorded=false;
    CHECK(stats::recordResult(s,recorded));CHECK(!stats::recordResult(s,recorded));CHECK(s.scoreDraw==1);
    roundTrip(s);resetGame(s);CHECK(s.clock.sharedMs==10000 && s.endReason==EndReason::None && s.scoreDraw==1);
    s=game(TimerMode::PerPlayer);
    CHECK(rules::tickClock(s,2500)==TickResult::NoChange);CHECK(s.clock.xMs==7500 && s.clock.oMs==10000);
    CHECK(rules::placeMove(s,1,1)==rules::MoveResult::Ok);
    CHECK(rules::tickClock(s,1000)==TickResult::NoChange);CHECK(s.clock.xMs==7500 && s.clock.oMs==9000);roundTrip(s);
    CHECK(rules::tickClock(s,9000)==TickResult::Finished);CHECK(s.status==GameStatus::XWon && s.endReason==EndReason::Timeout);roundTrip(s);
    s=game(TimerMode::PerPlayer);
    CHECK(rules::tickClock(s,15000)==TickResult::Finished);CHECK(s.status==GameStatus::OWon && s.clock.xMs==0);roundTrip(s);
    s=game(TimerMode::PerTurn);
    CHECK(rules::tickClock(s,2222)==TickResult::NoChange);
    CHECK(rules::placeMove(s,-1,0)==rules::MoveResult::OutOfBounds);CHECK(s.clock.xMs==7778);
    CHECK(rules::placeMove(s,0,0)==rules::MoveResult::Ok);CHECK(s.clock.xMs==10000 && s.clock.oMs==10000);
    CHECK(rules::tickClock(s,3210)==TickResult::NoChange);
    CHECK(rules::placeMove(s,0,0)==rules::MoveResult::Occupied);CHECK(s.clock.oMs==6790);
    CHECK(rules::tickClock(s,6790)==TickResult::Finished);CHECK(s.status==GameStatus::XWon);roundTrip(s);
    s=game(TimerMode::PerTurn,true);
    CHECK(rules::tickClock(s,10000)==TickResult::Skipped);CHECK(s.currentTurn==Player::PlayerO && s.skippedX==1 && s.moveCount==0);
    CHECK(s.clock.xMs==10000 && s.clock.oMs==10000);roundTrip(s);
    CHECK(rules::placeMove(s,1,1)==rules::MoveResult::Ok);CHECK(s.currentTurn==Player::PlayerX && s.moveCount==1);roundTrip(s);
    CHECK(rules::tickClock(s,10000)==TickResult::Skipped);CHECK(s.skippedX==2 && s.currentTurn==Player::PlayerO);
    CHECK(rules::placeMove(s,1,2)==rules::MoveResult::Ok);CHECK(isValidGameState(s));roundTrip(s);
    CHECK(rules::tickClock(s,10000)==TickResult::Skipped);CHECK(s.skippedX==3);
    CHECK(rules::tickClock(s,10000)==TickResult::Skipped);CHECK(s.skippedO==1 && s.currentTurn==Player::PlayerX);roundTrip(s);
    rules::resign(s);CHECK(s.status==GameStatus::OWon && s.endReason==EndReason::Resignation);roundTrip(s);
    rules::agreeDraw(s);CHECK(s.status==GameStatus::OWon); // cannot change result after finish
    resetGame(s);CHECK(s.skippedX==0 && s.skippedO==0 && s.moveCount==0 && s.endReason==EndReason::None);
    s=game(TimerMode::None);rules::agreeDraw(s);CHECK(s.status==GameStatus::Draw);roundTrip(s);
    s=game(TimerMode::None);rules::resign(s);CHECK(s.status==GameStatus::OWon);roundTrip(s);
    s=game(TimerMode::None);
    CHECK(rules::placeMove(s,0,0,{true,false})==rules::MoveResult::Ok);roundTrip(s);
    CHECK(loaded.blockBothEnds && !loaded.soundEnabled);
    // Corrupt state must be rejected without overwriting the destination.
    auto bad=s;bad.clock.mode=TimerMode::PerTurn;bad.clock.limitMs=10000;bad.clock.xMs=-1;bad.clock.oMs=10000;
    CHECK(storage::saveGame(bad,name,true).isSuccess());CHECK(!storage::loadGame(name,loaded).isSuccess());CHECK(loaded.board==s.board);
    bad=s;bad.status=GameStatus::XWon;bad.endReason=EndReason::Timeout;
    CHECK(storage::saveGame(bad,name,true).isSuccess());CHECK(!storage::loadGame(name,loaded).isSuccess());
    bad=s;bad.status=GameStatus::OWon;bad.endReason=EndReason::Resignation; // O to move cannot resign into O winning
    CHECK(storage::saveGame(bad,name,true).isSuccess());CHECK(!storage::loadGame(name,loaded).isSuccess());
    bad=s;bad.skippedX=1;CHECK(storage::saveGame(bad,name,true).isSuccess());CHECK(!storage::loadGame(name,loaded).isSuccess());
    bad=s;bad.clock.mode=TimerMode::WholeMatch;bad.clock.limitMs=10000;CHECK(storage::saveGame(bad,name,true).isSuccess());CHECK(!storage::loadGame(name,loaded).isSuccess());
    // A per-turn clock never spends the inactive player's budget.
    bad=game(TimerMode::PerTurn);bad.clock.oMs=9999;
    CHECK(storage::saveGame(bad,name,true).isSuccess());CHECK(!storage::loadGame(name,loaded).isSuccess());
    bad=game(TimerMode::PerPlayer);rules::resign(bad);bad.clock.xMs=0;
    CHECK(storage::saveGame(bad,name,true).isSuccess());CHECK(!storage::loadGame(name,loaded).isSuccess());
    bad=game(TimerMode::WholeMatch);rules::agreeDraw(bad);bad.clock.sharedMs=0;
    CHECK(storage::saveGame(bad,name,true).isSuccess());CHECK(!storage::loadGame(name,loaded).isSuccess());
    bad=game(TimerMode::PerPlayer);rules::tickClock(bad,10000);bad.clock.oMs=0;
    CHECK(storage::saveGame(bad,name,true).isSuccess());CHECK(!storage::loadGame(name,loaded).isSuccess());
    // Real V1 legacy 12x12 remains loadable with safe default options.
    {
        std::ofstream f(storage::getSaveFilePath(name));
        f<<"CARO_SAVE\nVERSION 1\nDIMENSIONS 12 12\nCURRENT_TURN 1\nMOVE_COUNT 0\nSTATUS 0\nLAST_MOVE -1 -1\nSCORES 0 0 0\nPLAYER1 Old X\nPLAYER2 Old O\nBOARD\n";
        for(int r=0;r<12;++r){for(int c=0;c<12;++c)f<<". ";f<<'\n';}
    }
    CHECK(storage::loadGame(name,loaded).isSuccess());CHECK(loaded.rows==12 && loaded.cols==12 && loaded.clock.mode==TimerMode::None);
    roundTrip(loaded);
    std::filesystem::remove(storage::getSaveFilePath(name));
    // Portable Windows file names and UTF-8 player-name byte limit.
    for(const std::string invalid : {"CON", "nul.caro", "prn", "AUX.CARO", "COM1", "lpt9", "COM0"})
        CHECK(!storage::isValidFilename(invalid));
    CHECK(storage::isValidFilename("CON_player"));
    CHECK(storage::isValidFilename("COM10"));
    const std::string utf8 = std::string(19,'a') + "\xE1\xBB\x8D";
    CHECK(sanitizePlayerName(utf8,"Player") == std::string(19,'a'));
    CHECK(sanitizePlayerName(std::string(17,'a')+"\xE1\xBB\x8D","Player").size()==20);
    // A non-directory saves path must not crash the load menu or overwrite it.
    namespace fs = std::filesystem;
    const auto oldDir=fs::current_path();
    const auto badDir=oldDir / ("qa_bad_save_dir_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directory(badDir);fs::current_path(badDir);
    {std::ofstream f("saves");f<<"keep";}
    CHECK(storage::listSavedGames().empty());
    CHECK(!storage::saveGame(game(TimerMode::None),"test",true).isSuccess());
    CHECK(fs::is_regular_file("saves"));
    fs::current_path(oldDir);fs::remove_all(badDir);
    std::cout<<"Clock/save V2 tests: "<<suite.passed<<" passed, "<<suite.failed<<" failed\n";
    return suite.failed?1:0;
}
