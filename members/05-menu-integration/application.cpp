#include "application.hpp"
#include "console.hpp"
#include "console_render.hpp"
#include "effect.hpp"
#include "game_rules.hpp"
#include "game_screen.hpp"
#include "game_state.hpp"
#include "main_menu.hpp"
#include "save_load.hpp"
#include "statistics.hpp"
#include "match_clock.hpp"
#include "match_history.hpp"
#include <algorithm>
#include "ai_player.hpp"
#include <random>
#include <chrono>
#include <array>
#include <iostream>
#include <string>
#include <vector>

namespace caro::app {

namespace {

enum class ScreenState {
    Menu,
    Playing,
    Result,
    Exit
};

// Redraw key-only modal dialogs after a terminal resize; no clock ticks here.
template<class Render, class Accept>
int modalKey(Render render, Accept accept) {
    console::WindowSize previous{0,0};
    while(true) {
        const auto size=console::GetWindowSize();
        if(!console::SameSize(size,previous)) {
            console::ClearScreen(); render(); previous=size;
        }
        const int key=console::PollKey();
        if(key==console::KEY_EOF || accept(key)) return key;
        if(key==console::KEY_NONE) console::SleepMs(35);
    }
}

// Hộp thoại lưu ván cờ ở thanh nhắc phía dưới bàn cờ (hỗ trợ xác nhận ghi đè Y/N)
storage::SaveResult interactiveSavePrompt(const core::GameState& state) {
    const std::string filename = console::ReadLineResponsive(5,[](console::WindowSize){
        console::WriteAt(1,1,"LUU VAN CO",console::Color::Blue);
        console::WriteAt(1,3,"Ten tep: A-Z, a-z, 0-9, _, - (1-30 ky tu)");
        console::WriteAt(1,4,"Enter: Xac nhan | Esc: Huy");
    });

    auto res = storage::saveGame(state, filename, false);
    if (res.code == storage::SaveCode::FileAlreadyExists) {
        const int confirm=modalKey([&]{
            console::WriteAt(1,1,"LUU VAN CO",console::Color::Blue);
            console::WriteAt(1,3,"Tep da ton tai! Ghi de? (Y/N)",console::Color::Red);
        },[](int k){return k=='y'||k=='Y'||k=='n'||k=='N'||k==console::KEY_ESC;});
        if(confirm=='y'||confirm=='Y') res=storage::saveGame(state,filename,true);
        else res={storage::SaveCode::FileAlreadyExists,"Da huy thao tac ghi de tep luu."};
    }

    return res;
}

// Hộp thoại tải ván cờ ngay trong màn hình Playing (phím T)
storage::LoadResult interactiveLoadInPlaying(core::GameState& state) {
    const std::string filename = PromptLoadFilenameFromMenu();
    if (filename.empty()) return {storage::LoadCode::InvalidFilename,"Da huy tai van co."};
    return storage::loadGame(filename, state);
}

// Confirmations deliberately pause clocks. In local PvP, H requires the other player to agree.
bool confirmAction(const std::string& title, const std::string& detail) {
    const int key=modalKey([&]{
        console::WriteAt(1,1,title,console::Color::Blue);
        console::WriteAt(1,3,detail);
        console::WriteAt(1,5,"Y: Dong y | N / Esc: Huy");
    },[](int k){return k=='y'||k=='Y'||k=='n'||k=='N'||k==console::KEY_ESC;});
    return key=='y'||key=='Y';
}
std::array<std::int64_t,3> clockSeconds(const core::GameState& s) {
    return {(s.clock.xMs+999)/1000,(s.clock.oMs+999)/1000,(s.clock.sharedMs+999)/1000};
}
void redrawGame(const core::GameState& state, core::Position cursor, const std::string& message) {
    console::ClearScreen();
    ui::drawBoardFrame(state,cursor);
    ui::drawHud(state,message);
}

// History and replay are read-only modal screens. The application pauses the
// live clock and redraws the actual state when returning.
std::string eventLabel(const core::TurnEvent& event){
    const std::string side=event.player==core::Player::PlayerX?"X":"O";
    if(rules::isSkip(event))return side+": Het gio - mat luot";
    return side+": Hang "+std::to_string(event.position.row+1)+" / Cot "+std::to_string(event.position.col+1);
}
void showHistory(const core::GameState& s){
    std::size_t first=0;
    console::WindowSize prev{0,0};bool dirty=true;
    while(true){
        const auto sz=console::GetWindowSize();
        const std::size_t page=static_cast<std::size_t>(std::max(1,sz.rows-6));
        if(dirty || !console::SameSize(prev,sz)){
            prev=sz;dirty=false;console::ClearScreen();
            console::WriteAt(1,1,"LICH SU NUOC DI",console::Color::Blue);
            console::WriteAt(1,2,"Chi ghi cac luot tu moc bat dau / tai file cu.");
            for(std::size_t j=0;j<page && first+j<s.history.size();++j)
                console::WriteAt(1,static_cast<int>(j)+3,std::to_string(first+j+1)+". "+eventLabel(s.history[first+j]));
            if(s.history.empty())console::WriteAt(1,3,"Chua co lich su nuoc di.");
            console::WriteAt(1,std::max(0,sz.rows-2),"W/S: Len/Xuong | Esc/I: Quay lai",console::Color::Blue);
        }
        const int k=console::PollKey();
        if(k==console::KEY_EOF || k==console::KEY_ESC || k=='i'||k=='I')return;
        if((k=='w'||k=='W'||k==console::KEY_UP)&&first>0){--first;dirty=true;}
        if((k=='s'||k=='S'||k==console::KEY_DOWN)&&first+page<s.history.size()){++first;dirty=true;}
        if(k==console::KEY_NONE)console::SleepMs(35);
    }
}
void showReplay(const core::GameState& s){
    std::size_t index=0;bool dirty=true;console::WindowSize prev{0,0};
    while(true){
        const auto sz=console::GetWindowSize();
        if(dirty || !console::SameSize(prev,sz)){
            core::GameState frame;
            if(!rules::replayFrame(s,index,frame))return;
            const std::string detail=index?eventLabel(s.history[index-1]):"Moc dau (file cu: ban co tai ve)";
            redrawGame(frame,{-1,-1},"XEM LAI "+std::to_string(index)+"/"+std::to_string(s.history.size())+" | "+detail);
            ui::drawPrompt("A/D: Lui/Tien | Esc/V: Quay lai",3,console::Color::Blue);
            prev=sz;dirty=false;
        }
        const int k=console::PollKey();
        if(k==console::KEY_ESC||k==console::KEY_EOF||k=='v'||k=='V')return;
        if((k=='a'||k=='A'||k==console::KEY_LEFT)&&index>0){--index;dirty=true;}
        if((k=='d'||k=='D'||k==console::KEY_RIGHT)&&index<s.history.size()){++index;dirty=true;}
        if(k==console::KEY_NONE)console::SleepMs(35);
    }
}
} // namespace

int ApplicationRun() {
    console::FixConsoleWindow(112, 34);
    console::HideCursor();

    core::GameState state;
    core::initGame(state, core::DEFAULT_BOARD_SIZE, core::DEFAULT_BOARD_SIZE);
    rules::Settings settings{};

    ScreenState screen = ScreenState::Menu;
    int menuIndex = 0;
    int newBoardSize = 13;
    std::string menuNotice;
    std::string hudMessage;
    core::Position cursor{core::DEFAULT_BOARD_SIZE / 2, core::DEFAULT_BOARD_SIZE / 2};
    bool needsFullRedraw = true;
    bool resultRecorded = false;
    using Clock=std::chrono::steady_clock;
    auto lastTick=Clock::now();
    bool clockRunning=false;
    std::mt19937 rng(static_cast<unsigned>(Clock::now().time_since_epoch().count()));
    auto syncSettings=[&](){settings={state.blockBothEnds,state.soundEnabled};};
    auto stopClock=[&](){clockRunning=false;lastTick=Clock::now();};

    while (screen != ScreenState::Exit) {
        if (screen == ScreenState::Menu) {
            const MenuAction action = ShowMainMenu(menuIndex, menuNotice);
            menuNotice.clear();

            switch (action) {
                case MenuAction::NewGame: {
                    const int selectedSize = PromptBoardSize(newBoardSize);
                    if (selectedSize == 0) break;
                    newBoardSize = selectedSize;
                    std::string p1;
                    std::string p2;
                    core::AiDifficulty difficulty;
                    core::Player humanSide;
                    if(!PromptGameMode(difficulty,humanSide))break;
                    if(difficulty==core::AiDifficulty::None) PromptPlayerNames(p1,p2);
                    else PromptAiPlayerName(difficulty,humanSide,p1,p2);
                    core::MatchClock selectedClock;
                    if(!PromptMatchClock(selectedClock)) break;
                    const int series=PromptSeries();
                    if(series<0)break;
                    state.seriesLimit=series;
                    state.aiDifficulty=difficulty;
                    state.humanSide=humanSide;
                    state.clock=selectedClock;
                    state.blockBothEnds=settings.blockBothEnds;
                    state.soundEnabled=settings.soundEnabled;
                    state.player1Name = p1;
                    state.player2Name = p2;
                    core::initGame(state, newBoardSize, newBoardSize);
                    core::resetScores(state);
                    rules::beginHistory(state);
                    cursor = {state.rows / 2, state.cols / 2};
                    resultRecorded = false;
                    needsFullRedraw = true;
                    hudMessage = "Bat dau van moi! Luot cua " + state.player1Name + " [X].";
                    stopClock();
                    screen = ScreenState::Playing;
                    break;
                }
                case MenuAction::LoadGame: {
                    const std::string filename = PromptLoadFilenameFromMenu();
                    if (filename.empty()) {
                        // Người dùng nhấn Esc hủy tải -> ở lại Menu không báo lỗi
                        break;
                    }
                    const auto loadRes = storage::loadGame(filename, state);
                    if (!loadRes.isSuccess()) {
                        console::Beep(260, 120, settings.soundEnabled);
                        menuNotice = loadRes.message;
                        screen = ScreenState::Menu;
                    } else {
                        syncSettings();
                        if(!state.historyEnabled)rules::beginHistory(state);
                        stopClock();
                        cursor = core::isValidPosition(state, state.lastMove.row, state.lastMove.col)
                                     ? state.lastMove
                                     : core::Position{state.rows / 2, state.cols / 2};
                        resultRecorded = (state.status != core::GameStatus::Playing);
                        needsFullRedraw = true;
                        hudMessage = loadRes.message;
                        screen = (state.status == core::GameStatus::Playing)
                                     ? ScreenState::Playing
                                     : ScreenState::Result;
                    }
                    break;
                }
                case MenuAction::Settings: {
                    ShowSettingsMenu(settings);
                    break;
                }
                case MenuAction::Help: {
                    ShowHelpScreen();
                    break;
                }
                case MenuAction::Exit: {
                    screen = ScreenState::Exit;
                    break;
                }
            }
        } else if (screen == ScreenState::Playing) {
            const auto now=Clock::now();
            const bool fitsNow=ui::calculateLayout(console::GetWindowSize(),state.rows,state.cols).fits;
            const auto before=clockSeconds(state);
            if(clockRunning && fitsNow) {
                const auto elapsed=std::chrono::duration_cast<std::chrono::milliseconds>(now-lastTick);
                lastTick+=elapsed;
                const auto tick=rules::recordedTick(state,elapsed.count());
                if(tick==rules::TickResult::Finished){screen=ScreenState::Result;stopClock();continue;}
                if(tick==rules::TickResult::Skipped){
                    hudMessage="Het gio - mat luot. Den luot "+std::string(state.currentTurn==core::Player::PlayerX?"X":"O");
                    needsFullRedraw=true;
                }
            } else lastTick=now;
            clockRunning=fitsNow;
            if (needsFullRedraw || !console::SameSize(ui::currentLayout().window,console::GetWindowSize())) {
                redrawGame(state,cursor,hudMessage);
                needsFullRedraw = false;
            } else if(before!=clockSeconds(state)) ui::drawHud(state,hudMessage);

            // AI acts only for its own side. Its search is bounded and uses the same
            // rules and active clock as a human move; the AI never modifies live state.
            if(ui::currentLayout().fits && state.aiDifficulty!=core::AiDifficulty::None && state.currentTurn!=state.humanSide) {
                ui::drawPrompt("May dang suy nghi...",2,console::Color::Blue);
                const auto move=rules::chooseAiMove(state,settings,rng);
                const auto after=Clock::now();
                const auto elapsed=std::chrono::duration_cast<std::chrono::milliseconds>(after-lastTick);
                lastTick+=elapsed;
                const auto tick=rules::recordedTick(state,elapsed.count());
                if(tick==rules::TickResult::Finished){screen=ScreenState::Result;stopClock();continue;}
                if(tick==rules::TickResult::Skipped){hudMessage="May het gio - mat luot.";needsFullRedraw=true;continue;}
                if(!ui::calculateLayout(console::GetWindowSize(),state.rows,state.cols).fits) {stopClock();needsFullRedraw=true;continue;}
                if(rules::recordedMove(state,move.row,move.col,settings)!=rules::MoveResult::Ok) {
                    // Should be unreachable for a validated playing board; never loop on invalid AI.
                    const auto saved=storage::saveGame(state,"_autosave",true);
                    menuNotice="May khong tim duoc nuoc hop le. "+saved.message;
                    screen=ScreenState::Menu;stopClock();continue;
                }
                stopClock();
                console::Beep(550,50,settings.soundEnabled);
                hudMessage="May danh tai "+std::string(1,static_cast<char>('A'+move.col))+std::to_string(move.row+1)+". Den luot ban.";
                needsFullRedraw=true;
                if(state.status!=core::GameStatus::Playing)screen=ScreenState::Result;
                continue;
            }

            const int key = console::PollKey();
            if (key == console::KEY_NONE) { console::SleepMs(35); continue; }
            if (!ui::currentLayout().fits && key != console::KEY_ESC && key != console::KEY_EOF) continue;
            if (key == console::KEY_EOF) {
                storage::saveGame(state,"_autosave",true);
                screen = ScreenState::Exit;
                continue;
            }

            if (key == 'w' || key == 'W' || key == console::KEY_UP) {
                if (cursor.row > 0) {
                    const core::Position prev = cursor;
                    --cursor.row;
                    ui::drawCursor(state, prev, cursor);
                }
            } else if (key == 's' || key == 'S' || key == console::KEY_DOWN) {
                if (cursor.row + 1 < state.rows) {
                    const core::Position prev = cursor;
                    ++cursor.row;
                    ui::drawCursor(state, prev, cursor);
                }
            } else if (key == 'a' || key == 'A' || key == console::KEY_LEFT) {
                if (cursor.col > 0) {
                    const core::Position prev = cursor;
                    --cursor.col;
                    ui::drawCursor(state, prev, cursor);
                }
            } else if (key == 'd' || key == 'D' || key == console::KEY_RIGHT) {
                if (cursor.col + 1 < state.cols) {
                    const core::Position prev = cursor;
                    ++cursor.col;
                    ui::drawCursor(state, prev, cursor);
                }
            } else if (key == console::KEY_ENTER) {
                const core::Position prevLastMove = state.lastMove;
                const rules::MoveResult moveRes =
                    rules::recordedMove(state, cursor.row, cursor.col, settings);

                if (moveRes == rules::MoveResult::Ok) {
                    stopClock();
                    console::Beep(660, 50, settings.soundEnabled);
                    if (core::isValidPosition(state, prevLastMove.row, prevLastMove.col) &&
                        prevLastMove != cursor) {
                        ui::drawCell(state, prevLastMove.row, prevLastMove.col, false);
                    }
                    ui::drawCell(state, cursor.row, cursor.col, true);

                    if (state.status != core::GameStatus::Playing) {
                        screen = ScreenState::Result;
                    } else {
                        const std::string nextName =
                            (state.currentTurn == core::Player::PlayerX)
                                ? (state.player1Name + " [X]")
                                : (state.player2Name + " [O]");
                        hudMessage = "Da danh tai (" + std::to_string(cursor.row) + ", " +
                                     std::to_string(cursor.col) + "). Den luot " + nextName + ".";
                        ui::drawHud(state, hudMessage);
                    }
                } else if (moveRes == rules::MoveResult::Occupied) {
                    console::Beep(260, 90, settings.soundEnabled);
                    hudMessage = "Nuoc di khong hop le: O (" + std::to_string(cursor.row) +
                                 ", " + std::to_string(cursor.col) + ") da co quan!";
                    ui::drawHud(state, hudMessage);
                } else if (moveRes == rules::MoveResult::OutOfBounds) {
                    console::Beep(260, 90, settings.soundEnabled);
                    hudMessage = "Toa do nam ngoai pham vi ban co!";
                    ui::drawHud(state, hudMessage);
                } else {
                    hudMessage = "Van co da ket thuc!";
                    ui::drawHud(state, hudMessage);
                }
            } else if (key=='u'||key=='U') {
                if(rules::undoMove(state)){
                    cursor=core::isValidPosition(state,state.lastMove.row,state.lastMove.col)?state.lastMove:core::Position{state.rows/2,state.cols/2};
                    hudMessage="Da hoan tac nuoc di.";
                }else hudMessage="Khong co nuoc di co the hoan tac.";
                stopClock();needsFullRedraw=true;
            } else if(key=='i'||key=='I'||key=='v'||key=='V'){
                if(key=='i'||key=='I')showHistory(state);else showReplay(state);
                stopClock();needsFullRedraw=true;
            } else if (key == 'r' || key == 'R') {
                const std::string who=state.currentTurn==core::Player::PlayerX?state.player1Name:state.player2Name;
                if(confirmAction("DAU HANG",who+" chap nhan thua van nay?")) {
                    rules::resign(state);
                    screen=ScreenState::Result;
                } else {hudMessage="Da huy dau hang.";needsFullRedraw=true;}
                stopClock();
            } else if (key == 'h' || key == 'H') {
                const std::string other=state.currentTurn==core::Player::PlayerX?state.player2Name:state.player1Name;
                if(confirmAction("XIN HOA",state.aiDifficulty==core::AiDifficulty::None?other+", ban co dong y hoa?":"May dong y hoa. Ban xac nhan?")) {
                    rules::agreeDraw(state);
                    screen=ScreenState::Result;
                } else {hudMessage="Tu choi hoa. Tiep tuc.";needsFullRedraw=true;}
                stopClock();
            } else if (key == 'l' || key == 'L') {
                const auto saveRes = interactiveSavePrompt(state);
                if (!saveRes.isSuccess()) {
                    console::Beep(260, 90, settings.soundEnabled);
                } else {
                    console::Beep(880, 70, settings.soundEnabled);
                }
                hudMessage = saveRes.message;
                stopClock();
                needsFullRedraw = true;
            } else if (key == 't' || key == 'T') {
                const auto loadRes = interactiveLoadInPlaying(state);
                stopClock();
                if (loadRes.isSuccess()) {
                    syncSettings();
                    if(!state.historyEnabled)rules::beginHistory(state);
                    console::Beep(880, 70, settings.soundEnabled);
                    cursor = core::isValidPosition(state, state.lastMove.row, state.lastMove.col)
                                 ? state.lastMove
                                 : core::Position{state.rows / 2, state.cols / 2};
                    resultRecorded = (state.status != core::GameStatus::Playing);
                    hudMessage = loadRes.message;
                    console::ClearScreen();
                    ui::drawBoardFrame(state, cursor);
                    ui::drawHud(state, hudMessage);
                    needsFullRedraw = false;
                    if (state.status != core::GameStatus::Playing) {
                        screen = ScreenState::Result;
                    }
                } else {
                    console::Beep(260, 90, settings.soundEnabled);
                    hudMessage = loadRes.message;
                    needsFullRedraw = true;
                }
            } else if (key == console::KEY_ESC || key=='p' || key=='P') {
                needsFullRedraw=true;
                const int ans=modalKey([]{
                    console::WriteAt(1,1,"TAM DUNG - Luu truoc khi thoat?",console::Color::Blue);
                    console::WriteAt(1,3,"Esc / P: Tiep tuc | Y: Luu ten rieng va ve menu");
                    console::WriteAt(1,4,"N: Tu luu (_autosave) va ve menu");
                },[](int k){return k=='y'||k=='Y'||k=='n'||k=='N'||k==console::KEY_ESC||k=='p'||k=='P';});
                if(ans==console::KEY_EOF){storage::saveGame(state,"_autosave",true);screen=ScreenState::Exit;}
                else if(ans=='y'||ans=='Y'||ans=='n'||ans=='N') {
                    const auto saveRes=(ans=='y'||ans=='Y')?interactiveSavePrompt(state):storage::saveGame(state,"_autosave",true);
                    if(saveRes.isSuccess()){menuNotice=saveRes.message;screen=ScreenState::Menu;}
                    else hudMessage=saveRes.message+" (Chua thoat de tranh mat van choi)";
                } else hudMessage="Tiep tuc van choi.";
                stopClock();
            }
        } else if (screen == ScreenState::Result) {
            stats::recordResult(state, resultRecorded);
            stopClock();
            const std::string why=core::endReasonToString(state.endReason);
            const std::string resultMessage="Van co ket thuc: "+core::statusToString(state.status)+(why.empty()?"":" - "+why);
            std::vector<core::Position> winningLine;
            if ((state.endReason==core::EndReason::None || state.endReason==core::EndReason::FiveInRow) &&
                (state.status==core::GameStatus::XWon || state.status==core::GameStatus::OWon))
                winningLine=rules::findWinningLine(state,state.lastMove,settings);
            redrawGame(state,{-1,-1},resultMessage);
            ui::playResultEffect(state,winningLine,settings.soundEnabled);
            ui::drawPrompt(resultMessage,2);
            auto renderResultOptions=[&](){
                if (!ui::currentLayout().fits) {
                    console::WriteAt(0,2,"Esc: Menu | Q: Thoat");
                    return;
                }
                const bool isX=state.status==core::GameStatus::XWon;
                for (const auto& pos:winningLine)
                    ui::drawCellStyled(pos.row,pos.col,isX?"*X*":"*O*",console::Color::BrightWhite,
                        isX?console::Color::Red:console::Color::Blue);
                ui::drawPrompt(stats::seriesSummary(state),1,console::Color::Blue);
                ui::drawPrompt(resultMessage,2);
                ui::drawPrompt(stats::seriesFinished(state)?"Y: Phien moi | B: Doi ben | I/V: Lich su/Xem lai | M: Menu | Q: Thoat":"Y: Choi tiep | B: Doi ben | I/V: Lich su/Xem lai | M: Menu | Q: Thoat",3,console::Color::Blue);
            };
            renderResultOptions();
            while (true) {
                if(!console::SameSize(ui::currentLayout().window,console::GetWindowSize())) {
                    redrawGame(state,{-1,-1},resultMessage);
                    renderResultOptions();
                }
                const int choice=console::PollKey();
                if(choice==console::KEY_NONE){console::SleepMs(35);continue;}
                if (choice == console::KEY_EOF ||
                    choice == 'q' || choice == 'Q' ||
                    choice == 'n' || choice == 'N') {
                    const auto saved=storage::saveGame(state,"_autosave",true);
                    if(!saved.isSuccess() && choice!=console::KEY_EOF){ui::drawPrompt(saved.message,2);continue;}
                    screen = ScreenState::Exit;
                    break;
                }
                if(!ui::currentLayout().fits && choice!=console::KEY_ESC) continue;
                if(choice=='i'||choice=='I'||choice=='v'||choice=='V'){
                    if(choice=='i'||choice=='I')showHistory(state);else showReplay(state);
                    redrawGame(state,{-1,-1},resultMessage);renderResultOptions();continue;
                }
                if (choice == 'y' || choice == 'Y' || choice=='b'||choice=='B') {
                    const bool finished=stats::seriesFinished(state);
                    stats::nextRound(state,choice=='b'||choice=='B');
                    rules::beginHistory(state);
                    cursor = {state.rows / 2, state.cols / 2};
                    resultRecorded = false;
                    needsFullRedraw = true;
                    hudMessage = finished?"Van moi bat dau! Phien moi - ti so da reset.":"Van moi bat dau! Ti so phien duoc giu nguyen.";
                    screen = ScreenState::Playing;
                    break;
                }
                if (choice == 'm' || choice == 'M' || choice == console::KEY_ESC) {
                    const auto saved=storage::saveGame(state,"_autosave",true);
                    if(!saved.isSuccess()){ui::drawPrompt(saved.message,2);continue;}
                    menuNotice=saved.message;
                    screen = ScreenState::Menu;
                    break;
                }
            }
        }
    }

    console::ResetColor();
    console::ShowCursor();
    console::ClearScreen();
    return 0;
}

} // namespace caro::app
