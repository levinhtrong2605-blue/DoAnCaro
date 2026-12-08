#include "pixel_session.hpp"
#include "ai_player.hpp"
#include "save_load.hpp"
#include "statistics.hpp"
#include <utility>
namespace caro::pixel {
using namespace core;
bool Session::aiTurn()const{return active&&state.status==GameStatus::Playing&&state.aiDifficulty!=AiDifficulty::None&&state.currentTurn!=state.humanSide;}
void Session::start(const Config& c){state=GameState{};state.aiDifficulty=c.ai;state.humanSide=c.ai==AiDifficulty::None?Player::PlayerX:c.human;state.blockBothEnds=c.block;state.soundEnabled=c.sound;state.seriesLimit=c.series;state.clock.mode=c.timer;state.clock.limitMs=c.timer==TimerMode::None?0:static_cast<std::int64_t>(c.seconds)*1000;state.clock.skipOnTimeout=c.timer==TimerMode::PerTurn&&c.skip;state.player1Name=c.xName;state.player2Name=c.oName;if(c.ai!=AiDifficulty::None){if(c.human==Player::PlayerX)state.player2Name="Computer";else state.player1Name="Computer";}initGame(state,c.size,c.size);resetScores(state);rules::beginHistory(state);cursor={state.rows/2,state.cols/2};active=true;recorded=false;message="Ván mới. X đi trước.";}
void Session::finish(){stats::recordResult(state,recorded);if(state.status!=GameStatus::Playing)message=statusToString(state.status)+" / "+endReasonToString(state.endReason);}
rules::MoveResult Session::move(int row,int col,bool fromAi){if(!active||state.status!=GameStatus::Playing||aiTurn()!=fromAi)return rules::MoveResult::GameOver;auto res=rules::recordedMove(state,row,col,settings());if(res==rules::MoveResult::Ok){cursor={row,col};message="Nước "+std::to_string(state.moveCount)+" đã đánh.";finish();}else if(res==rules::MoveResult::Occupied)message="Ô này đã có quân.";return res;}
rules::TickResult Session::tick(std::int64_t ms){if(!active)return rules::TickResult::NoChange;auto r=rules::recordedTick(state,ms);if(r==rules::TickResult::Skipped)message="Hết giờ. Đã bỏ lượt.";else if(r==rules::TickResult::Finished)finish();return r;}
bool Session::playAi(std::mt19937& rng){if(!aiTurn())return false;auto before=std::chrono::steady_clock::now();auto p=rules::chooseAiMove(state,settings(),rng);auto elapsed=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-before).count();if(tick(elapsed)!=rules::TickResult::NoChange)return false;return move(p.row,p.col,true)==rules::MoveResult::Ok;}
bool Session::undo(){if(!active||!rules::undoMove(state)){message="Không có nước đi để hoàn tác.";return false;}cursor=isValidPosition(state,state.lastMove.row,state.lastMove.col)?state.lastMove:Position{state.rows/2,state.cols/2};message="Đã hoàn tác.";return true;}
void Session::resign(){if(!active||aiTurn()||state.status!=GameStatus::Playing)return;rules::resign(state);finish();}
void Session::draw(){if(!active||aiTurn()||state.status!=GameStatus::Playing)return;rules::agreeDraw(state);finish();}
void Session::next(bool swap){if(!active||state.status==GameStatus::Playing)return;stats::nextRound(state,swap);rules::beginHistory(state);recorded=false;cursor={state.rows/2,state.cols/2};message="Ván mới. X đi trước.";}
bool Session::save(const std::string& name,bool overwrite){if(!active)return false;finish();auto r=storage::saveGame(state,name,overwrite);message=r.message;return r.isSuccess();}
bool Session::load(const std::string& name){GameState temp;auto r=storage::loadGame(name,temp);message=r.message;if(!r.isSuccess())return false;state=std::move(temp);if(!state.historyEnabled)rules::beginHistory(state);recorded=state.status!=GameStatus::Playing;active=true;cursor=isValidPosition(state,state.lastMove.row,state.lastMove.col)?state.lastMove:Position{state.rows/2,state.cols/2};return true;}
bool Session::replaceFromSave(const std::string& name, std::string& recovery){
    recovery.clear();
    Session candidate;
    if(!candidate.load(name)){message=candidate.message;return false;}
    if(active){
        // Never overwrite either the selected save or an earlier recovery.
        const auto stamp=std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        const std::string base="recovery_"+std::to_string(stamp);
        bool saved=false;
        for(int i=0;i<100;++i){
            auto backup=base+(i?"_"+std::to_string(i):"");
            auto result=storage::saveGame(state,backup,false);
            if(result.isSuccess()){recovery=backup;saved=true;break;}
            if(result.code!=storage::SaveCode::FileAlreadyExists){message=result.message;return false;}
        }
        if(!saved){message="Không thể tạo bản lưu phục hồi.";return false;}
    }
    *this=std::move(candidate);
    return true;
}

}
