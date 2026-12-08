#include "ai_player.hpp"
#include "game_rules.hpp"
#include "game_state.hpp"
#include "save_load.hpp"
#include "test_framework.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>

using namespace caro;
using namespace core;
using namespace rules;
namespace {
GameState start(int size,AiDifficulty d) {
    GameState s; s.aiDifficulty=d; s.humanSide=Player::PlayerO; initGame(s,size,size); return s;
}
}
int main(){
    test::TestSuite suite;
    std::mt19937 rng(20261208);
    auto legal=[&](const GameState& s,Position p){return isValidPosition(s,p.row,p.col) && getCell(s,p.row,p.col)==Cell::Empty;};
    auto play=[&](GameState& s,int r,int c,Settings settings=Settings{}){CHECK(placeMove(s,r,c,settings)==MoveResult::Ok);};
    for(auto d:{AiDifficulty::Easy,AiDifficulty::Medium,AiDifficulty::Hard}){
        auto s=start(7,d);
        for(int c=0;c<4;++c){play(s,0,c);play(s,3,c);}
        const auto before=s;
        const auto win=chooseAiMove(s,{},rng);
        CHECK(win==Position{0,4});CHECK(s.board==before.board && s.currentTurn==before.currentTurn && s.moveCount==before.moveCount);
        play(s,win.row,win.col);CHECK(s.status==GameStatus::XWon);CHECK(chooseAiMove(s,{},rng)==Position{-1,-1});
    }
    for(auto d:{AiDifficulty::Medium,AiDifficulty::Hard}){
        auto s=start(9,d);
        for(int c=0;c<3;++c){play(s,0,c);play(s,4,c*2);}
        play(s,0,3);
        CHECK(s.currentTurn==Player::PlayerO);
        CHECK(chooseAiMove(s,{},rng)==Position{0,4});
    }
    {
        // The original blocked-end rule: completing X at (2,5) is not a win
        // because O is on both ends, whereas X at (0,4) is a valid edge win.
        auto s=start(9,AiDifficulty::Hard);
        const Settings blocked{true,false};
        const Position xs[]={{2,1},{2,2},{2,3},{2,4},{0,0},{0,1},{0,2},{0,3}};
        const Position os[]={{2,0},{2,6},{5,0},{5,2},{5,4},{5,6},{7,1},{7,3}};
        for(int i=0;i<8;++i){play(s,xs[i].row,xs[i].col,blocked);play(s,os[i].row,os[i].col,blocked);}
        auto check=s;play(check,2,5,blocked);CHECK(check.status==GameStatus::Playing);
        CHECK(chooseAiMove(s,blocked,rng)==Position{0,4});
    }
    long long maxMicros=0;int selfplayMoves=0;
    for(int size:{7,9,11,13}) for(auto level:{AiDifficulty::Easy,AiDifficulty::Medium,AiDifficulty::Hard}) for(bool blocked:{false,true}) {
        auto s=start(size,level);const Settings settings{blocked,false};
        for(int step=0;step<24 && s.status==GameStatus::Playing;++step){
            const auto before=s;
            auto begin=std::chrono::steady_clock::now();
            auto p=chooseAiMove(s,settings,rng,std::chrono::milliseconds{25});
            auto us=std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-begin).count();
            maxMicros=std::max(maxMicros,static_cast<long long>(us));
            CHECK(legal(s,p));CHECK(s.board==before.board && s.lastMove==before.lastMove && s.currentTurn==before.currentTurn);
            if(!legal(s,p))break;
            play(s,p.row,p.col,settings);CHECK(isValidGameState(s));++selfplayMoves;
        }
    }
    {
        auto s=start(13,AiDifficulty::Hard);play(s,6,6);
        const auto p=chooseAiMove(s,{},rng,std::chrono::milliseconds{0});CHECK(legal(s,p));
        s.aiDifficulty=AiDifficulty::None;s.humanSide=Player::PlayerX;CHECK(chooseAiMove(s,{},rng)==Position{-1,-1});
    }
    // V3 keeps the mode and human side; V2 files migrate to local mode.
    const std::string name="qa_ai_config";
    auto s=start(7,AiDifficulty::Hard);play(s,3,3);
    CHECK(storage::saveGame(s,name,true).isSuccess());GameState loaded;
    CHECK(storage::loadGame(name,loaded).isSuccess());CHECK(loaded.aiDifficulty==AiDifficulty::Hard && loaded.humanSide==Player::PlayerO);
    CHECK(loaded.currentTurn==Player::PlayerO && loaded.board==s.board);
    resetGame(loaded);CHECK(loaded.aiDifficulty==AiDifficulty::Hard && loaded.humanSide==Player::PlayerO);
    const auto path=storage::getSaveFilePath(name);
    std::string data;{std::ifstream f(path);data.assign(std::istreambuf_iterator<char>(f),{});}
    data.replace(data.find("VERSION 4"),9,"VERSION 2");data.erase(data.find("AI "));
    {std::ofstream f(path);f<<data;}
    CHECK(storage::loadGame(name,loaded).isSuccess());CHECK(loaded.aiDifficulty==AiDifficulty::None && loaded.humanSide==Player::PlayerX);
    data.replace(data.find("VERSION 2"),9,"VERSION 3");data+="AI 9 1\n";
    {std::ofstream f(path);f<<data;}
    CHECK(!storage::loadGame(name,loaded).isSuccess());CHECK(loaded.aiDifficulty==AiDifficulty::None);
    std::filesystem::remove(path);
    std::cout<<"AI: "<<suite.passed<<" passed, "<<suite.failed<<" failed; "<<selfplayMoves
             <<" self-play moves; max observed search (25 ms budget): "<<maxMicros/1000.0<<" ms\n";
    return suite.failed?1:0;
}
