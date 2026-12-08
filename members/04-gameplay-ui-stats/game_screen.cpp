#include "game_screen.hpp"
#include "console_render.hpp"
#include "win_checker.hpp"
#include "statistics.hpp"
#include <algorithm>
#include <string>

namespace caro::ui {
namespace {
using console::Color;
// Truncate to a complete UTF-8 sequence before padding. Byte width is conservative.
std::string clip(const std::string& s, std::size_t n) {
    if(s.size()<=n) return s;
    while(n>0 && (static_cast<unsigned char>(s[n])&0xC0)==0x80) --n;
    return s.substr(0,n);
}
std::string clockLabel(const core::GameState& s,bool x) {
    const auto& c=s.clock;
    if(c.mode==core::TimerMode::None) return "Gio: --:--";
    const auto ms=c.mode==core::TimerMode::WholeMatch?c.sharedMs:x?c.xMs:c.oMs;
    const auto seconds=(ms+999)/1000;
    const auto mins=seconds/60, secs=seconds%60;
    return std::string(c.mode==core::TimerMode::WholeMatch?"Chung: ":"Gio: ")+
           (mins<10?"0":"")+std::to_string(mins)+":"+(secs<10?"0":"")+std::to_string(secs);
}
void panel(int x,int y,int width,Color accent,const std::string& name,
           bool active,int stones,int wins,int losses,int draws,const std::string& time) {
    const std::string border="+"+std::string(width-2,'-')+"+";
    console::WriteAt(x,y,border,accent);
    auto line=[&](int offset,const std::string& s,Color fg=Color::Black,Color bg=Color::Black){
        console::WriteAt(x,y+offset,std::string(width,' '));
        console::WriteAt(x,y+offset,"|",accent);
        console::WriteAt(x+1,y+offset,std::string(width-2,' '),fg,bg);
        console::WriteAt(x+2,y+offset,clip(s,width-4),fg,bg);
        console::WriteAt(x+width-1,y+offset,"|",accent);
    };
    line(1,name,accent);
    line(2,active?"> DANG DEN LUOT":"   ",Color::Black,active?Color::BrightYellow:Color::Black);
    line(3,"----------------");
    line(4,"Quan: "+std::to_string(stones));
    line(5,"Thang: "+std::to_string(wins));
    line(6,"Thua: "+std::to_string(losses));
    line(7,"Hoa: "+std::to_string(draws));
    line(8,time,Color::Black);
    console::WriteAt(x,y+9,border,accent);
}
}
void drawHud(const core::GameState& s,const std::string& message) {
    const auto& l=currentLayout();
    if(!l.fits || !console::SameSize(l.window,console::GetWindowSize())) return;
    bool playing=s.status==core::GameStatus::Playing;
    panel(l.leftX,l.panelY,l.panelWidth,Color::Red,"X: "+s.player1Name,
          playing && s.currentTurn==core::Player::PlayerX,rules::countStones(s,core::Cell::X),
          s.scorePlayer1,s.scorePlayer2,s.scoreDraw,clockLabel(s,true));
    panel(l.rightX,l.panelY,l.panelWidth,Color::Blue,"O: "+s.player2Name,
          playing && s.currentTurn==core::Player::PlayerO,rules::countStones(s,core::Cell::O),
          s.scorePlayer2,s.scorePlayer1,s.scoreDraw,clockLabel(s,false));
    drawPrompt("WASD: Di | Enter: Danh | L: Luu | T: Tai | R: Hang | H: Hoa | P/Esc: Dung",0,Color::Blue);
    drawPrompt("Nuoc: "+std::to_string(s.moveCount)+"/"+std::to_string(s.rows*s.cols)+"  |  "+
               (playing?"Luot "+std::string(s.currentTurn==core::Player::PlayerX?"X":"O"):core::statusToString(s.status)),1);
    drawPrompt(message.empty()?"San sang.":message,2);
    if(playing) drawPrompt("U: Hoan tac | I: Lich su | V: Xem lai | "+stats::seriesSummary(s),3,Color::Blue);
}
} // namespace caro::ui
