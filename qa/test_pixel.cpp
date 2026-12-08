#include "pixel_layout.hpp"
#include "pixel_text.hpp"
#include "pixel_preferences.hpp"
#include "pixel_session.hpp"
#include "statistics.hpp"
#include "save_load.hpp"
#include <filesystem>
#include <iostream>
#include <stdexcept>
using namespace caro;
int checks=0;
#define CHECK(x) do {++checks; if(!(x)) throw std::runtime_error(std::string(#x)+" line "+std::to_string(__LINE__));} while(0)
int main(){try{
    CHECK(pixel::asciiText("Cờ Caro - ĐỎ, XANH, HÒA") == "Co Caro - DO, XANH, HOA");
    CHECK(pixel::asciiText("Nguyễn Lê Vĩnh Trọng") == "Nguyen Le Vinh Trong");
    CHECK(pixel::asciiText("a\xCC\x81") == "a");
    CHECK(pixel::asciiText("\xFF") == "?");
    for(auto wh:{std::pair<int,int>{1200,760},{800,560},{1920,1080},{2560,1440},{1024,768},{901,577}})for(int size:{7,9,11,12,13,30}){
        pixel::View v(wh.first,wh.second);pixel::BoardLayout b(size,size);auto br=v.map(b.board);
        CHECK(br.x>=0&&br.y>=0&&br.x+br.w<=wh.first&&br.y+br.h<=wh.second);
        CHECK(b.pick(v,br.x-1,br.y)==(core::Position{-1,-1}));CHECK(b.pick(v,br.x+br.w,br.y)==(core::Position{-1,-1}));
        for(int r=0;r<size;++r)for(int c=0;c<size;++c){auto q=v.map(b.square(r,c));CHECK(b.pick(v,q.x,q.y)==(core::Position{r,c}));CHECK(b.pick(v,q.x+q.w-1,q.y+q.h-1)==(core::Position{r,c}));}
    }
    pixel::Session s;pixel::Config cfg;cfg.size=7;cfg.series=3;cfg.xName="Alice";cfg.oName="Bob";s.start(cfg);
    CHECK(s.state.rows==7&&s.state.historyEnabled&&s.active);CHECK(s.move(-1,0)==rules::MoveResult::OutOfBounds);
    for(int i=0;i<4;++i){CHECK(s.move(0,i)==rules::MoveResult::Ok);CHECK(s.move(1,i)==rules::MoveResult::Ok);}
    CHECK(s.move(0,0)==rules::MoveResult::Occupied);CHECK(s.move(0,4)==rules::MoveResult::Ok);CHECK(s.state.status==core::GameStatus::XWon);CHECK(s.state.scorePlayer1==1);s.finish();CHECK(s.state.scorePlayer1==1);
    core::GameState frame;CHECK(rules::replayFrame(s.state,3,frame));CHECK(frame.moveCount==3);CHECK(s.state.moveCount==9);
    auto old=std::filesystem::current_path();auto temp=std::filesystem::temp_directory_path()/("caro_pixel_test_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));std::filesystem::create_directories(temp);std::filesystem::current_path(temp);
    CHECK(s.save("test",true));pixel::Session loaded;CHECK(loaded.load("test"));CHECK(loaded.state.scorePlayer1==1&&loaded.recorded);loaded.finish();CHECK(loaded.state.scorePlayer1==1);
    CHECK(!loaded.load("does_not_exist"));CHECK(loaded.state.moveCount==9);loaded.next(true);CHECK(loaded.state.player2Name=="Alice"&&loaded.state.scorePlayer2==1);CHECK(loaded.state.status==core::GameStatus::Playing);
    CHECK(loaded.move(3,3)==rules::MoveResult::Ok);CHECK(loaded.undo());CHECK(loaded.state.moveCount==0);loaded.resign();CHECK(loaded.state.scorePlayer2==2);CHECK(stats::seriesFinished(loaded.state));loaded.next(false);CHECK(loaded.state.scorePlayer2==0);
    cfg.timer=core::TimerMode::WholeMatch;cfg.seconds=60;s.start(cfg);CHECK(s.tick(60000)==rules::TickResult::Finished);CHECK(s.state.status==core::GameStatus::Draw&&s.state.scoreDraw==1);
    cfg.timer=core::TimerMode::PerPlayer;s.start(cfg);CHECK(s.tick(60000)==rules::TickResult::Finished);CHECK(s.state.status==core::GameStatus::OWon&&s.state.scorePlayer2==1);
    cfg.timer=core::TimerMode::PerTurn;cfg.seconds=10;cfg.skip=true;s.start(cfg);CHECK(s.tick(10000)==rules::TickResult::Skipped);CHECK(s.state.currentTurn==core::Player::PlayerO&&s.state.skippedX==1);CHECK(rules::validateHistory(s.state));
    cfg.timer=core::TimerMode::None;cfg.ai=core::AiDifficulty::Easy;cfg.human=core::Player::PlayerO;s.start(cfg);CHECK(s.aiTurn());CHECK(s.move(0,0)==rules::MoveResult::GameOver);std::mt19937 rng(123);CHECK(s.playAi(rng));CHECK(!s.aiTurn()&&s.state.moveCount==1);s.draw();CHECK(s.state.status==core::GameStatus::Draw);
    // Regression: setup remembers previous AI human side; local mode must normalize it.
    cfg.ai=core::AiDifficulty::None;cfg.human=core::Player::PlayerO;cfg.timer=core::TimerMode::PerTurn;cfg.skip=true;cfg.seconds=10;s.start(cfg);
    CHECK(s.state.humanSide==core::Player::PlayerX);CHECK(core::isValidGameState(s.state));CHECK(s.save("local_after_ai",true));CHECK(loaded.load("local_after_ai"));CHECK(loaded.state.aiDifficulty==core::AiDifficulty::None&&loaded.state.humanSide==core::Player::PlayerX);
    // A failed/cancelled replacement must not destroy the live match. A valid
    // replacement writes a new recovery file, including when loading _autosave.
    CHECK(loaded.move(1,1)==rules::MoveResult::Ok);CHECK(loaded.save("_autosave",true));
    CHECK(loaded.move(2,2)==rules::MoveResult::Ok);std::string recovery;
    CHECK(!loaded.replaceFromSave("missing",recovery));CHECK(recovery.empty()&&loaded.state.moveCount==2);
    CHECK(loaded.replaceFromSave("_autosave",recovery));CHECK(!recovery.empty()&&loaded.state.moveCount==1);
    core::GameState recovered;CHECK(storage::loadGame(recovery,recovered).isSuccess());CHECK(recovered.moveCount==2);
    CHECK(storage::loadGame("_autosave",recovered).isSuccess());CHECK(recovered.moveCount==1);
    CHECK(loaded.move(3,3)==rules::MoveResult::Ok);std::string second;
    CHECK(loaded.replaceFromSave("_autosave",second));CHECK(second!=recovery&&storage::fileExists(recovery));
    auto prefs=pixel::readPreferences();CHECK(prefs.theme==0&&!prefs.block&&prefs.sound);
    CHECK(pixel::writePreferences({2,true,false}));prefs=pixel::readPreferences();CHECK(prefs.theme==2&&prefs.block&&!prefs.sound);
    CHECK(pixel::writePreferences({1,false,true}));prefs=pixel::readPreferences();CHECK(prefs.theme==1&&!prefs.block&&prefs.sound);
    CHECK(!pixel::writePreferences({3,false,true}));CHECK(pixel::readPreferences().theme==1);
    {std::ofstream out("pixel_settings.dat");out<<"CARO_PIXEL_SETTINGS 1 1 0 1 garbage";}
    CHECK(pixel::readPreferences().theme==0);CHECK(!pixel::writePreferences({1,false,true},"missing/settings.dat"));
    std::filesystem::current_path(old);std::filesystem::remove_all(temp);
    std::cout<<checks<<" pixel layout/session checks passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
