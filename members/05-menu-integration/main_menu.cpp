#include "main_menu.hpp"
#include "console.hpp"
#include "game_state.hpp"
#include "save_load.hpp"
#include <algorithm>
#include <string>
#include <vector>

namespace caro::app {
namespace {
using console::Color;
bool isUp(int key){return key==console::KEY_UP || key=='w' || key=='W';}
bool isDown(int key){return key==console::KEY_DOWN || key=='s' || key=='S';}
std::string center(const std::string& s,int w){
    if(static_cast<int>(s.size())>=w) return s.substr(0,w);
    return std::string((w-s.size())/2,' ')+s;
}
void title(const std::string& text, console::WindowSize size){
    console::WriteAt(0,1,center("C A R O   /   NHOM 10",std::max(0,size.cols-1)),Color::Blue);
    console::WriteAt(0,3,center(text,std::max(0,size.cols-1)),Color::Black);
}
// All menu pages share a compact, width-aware renderer; navigation never requires fullscreen.
void renderList(const std::string& heading,const std::vector<std::string>& options,int selected,
                const std::string& notice,console::WindowSize sz) {
    console::ClearScreen();
    if(sz.cols<30 || sz.rows<11) {
        console::WriteAt(0,0,"Cua so qua nho.",Color::Red);
        console::WriteAt(0,1,"Phong to hoac Esc.");
        return;
    }
    title(heading,sz);
    int width=std::min(68,sz.cols-4), x=(sz.cols-width)/2;
    int capacity=std::min(static_cast<int>(options.size()),sz.rows-9);
    int first=std::max(0,std::min(selected-capacity+1,static_cast<int>(options.size())-capacity));
    int top=5;
    const std::string border="+"+std::string(width-2,'-')+"+";
    console::WriteAt(x,top,border,Color::Blue);
    for(int j=0;j<capacity;++j){
        int i=first+j, y=top+j+1;
        bool active=i==selected;
        const auto bg=active?Color::BrightYellow:Color::Black;
        console::WriteAt(x,y,"|",Color::Blue);
        console::WriteAt(x+1,y,std::string(width-2,' '),Color::Black,bg);
        std::string label=(active?" > ":"   ")+options[i];
        console::WriteAt(x+1,y,label.substr(0,width-2),Color::Black,bg);
        console::WriteAt(x+width-1,y,"|",Color::Blue);
    }
    console::WriteAt(x,top+capacity+1,border,Color::Blue);
    console::WriteAt(x,top+capacity+2,"W/S / Mui ten | Enter | Esc",Color::Blue);
    console::WriteAt(x,top+capacity+3,notice,Color::Red);
}
int select(const std::string& heading,const std::vector<std::string>& items,int selected,
           const std::string& notice="",bool numeric=false){
    selected=std::max(0,std::min(selected,static_cast<int>(items.size())-1));
    console::HideCursor();
    console::WindowSize prev{0,0};
    bool dirty=true;
    while(true){
        auto sz=console::GetWindowSize();
        if(dirty || !console::SameSize(sz,prev)){
            renderList(heading,items,selected,notice,sz); prev=sz; dirty=false;
        }
        const int key=console::PollKey();
        if(key==console::KEY_NONE){console::SleepMs(35);continue;}
        if(key==console::KEY_ESC || key==console::KEY_EOF) return -1;
        if(sz.cols<30 || sz.rows<11) continue;
        if(isUp(key)){selected=(selected+static_cast<int>(items.size())-1)%static_cast<int>(items.size());dirty=true;}
        else if(isDown(key)){selected=(selected+1)%static_cast<int>(items.size());dirty=true;}
        else if(key==console::KEY_ENTER) return selected;
        else if(numeric && key>='1' && key<='9' && key-'1'<static_cast<int>(items.size())) return key-'1';
    }
}
std::string inputPage(const std::string& heading,const std::string& label){
    return console::ReadLineResponsive(7,[&](console::WindowSize sz){
        title(heading,sz);
        console::WriteAt(1,5,label,Color::Blue);
        console::WriteAt(1,6,"Enter: Xac nhan | Esc: Xoa va dung nhap");
    });
}
} // namespace

MenuAction ShowMainMenu(int& selectedIndex,const std::string& notice){
    int idx=select("MENU CHINH",{"1. New Game - Bat dau phien moi","2. Load Game - Tai van co",
        "3. Settings - Cai dat","4. Help - Luat va phim tat","5. Exit - Thoat"},selectedIndex,notice,true);
    if(idx<0)return MenuAction::Exit;
    selectedIndex=idx;
    return static_cast<MenuAction>(idx);
}
int PromptBoardSize(int currentSize){
    const int sizes[]={7,9,11,13};
    int selected=3;
    for(int i=0;i<4;++i) if(sizes[i]==currentSize)selected=i;
    const int idx=select("NEW GAME / KICH THUOC BAN CO",{"7 x 7","9 x 9","11 x 11","13 x 13"},selected);
    return idx<0?0:sizes[idx];
}
bool PromptGameMode(core::AiDifficulty& difficulty,core::Player& humanSide) {
    const int mode=select("NEW GAME / CHE DO CHOI",{"2 nguoi - PvP","1 nguoi - Dau voi may"},0);
    if(mode<0)return false;
    if(mode==0){difficulty=core::AiDifficulty::None;humanSide=core::Player::PlayerX;return true;}
    const int level=select("NEW GAME / DO KHO",{"De - Ngau nhien","Vua - Danh gia va chan","Kho - Tim kiem Alpha-Beta"},1);
    if(level<0)return false;
    const int side=select("NEW GAME / CHON QUAN",{"Nguoi choi X (di truoc)","Nguoi choi O (may di truoc)"},0);
    if(side<0)return false;
    difficulty=static_cast<core::AiDifficulty>(level+1);
    humanSide=side==0?core::Player::PlayerX:core::Player::PlayerO;
    return true;
}
void PromptAiPlayerName(core::AiDifficulty difficulty,core::Player humanSide,std::string& p1,std::string& p2) {
    const auto human=core::sanitizePlayerName(inputPage("NEW GAME / NGUOI CHOI","Ten cua ban (Enter: Player)"),"Player");
    const std::string ai=difficulty==core::AiDifficulty::Easy?"May (De)":difficulty==core::AiDifficulty::Medium?"May (Vua)":"May (Kho)";
    p1=humanSide==core::Player::PlayerX?human:ai;
    p2=humanSide==core::Player::PlayerO?human:ai;
}
bool PromptMatchClock(core::MatchClock& clock) {
    const int mode=select("NEW GAME / DONG HO",{"Khong gioi han","Thoi gian toan van","Thoi gian rieng moi nguoi","Thoi gian moi luot"},0);
    if(mode<0) return false;
    core::MatchClock c;
    c.mode=static_cast<core::TimerMode>(mode);
    if(mode!=0) {
        const std::vector<int> values=mode==3?std::vector<int>{10,15,30,60,120}:std::vector<int>{1,3,5,10,15,20,30};
        std::vector<std::string> labels;
        for(int n:values) labels.push_back(std::to_string(n)+(mode==3?" giay":" phut"));
        const int time=select("NEW GAME / THOI LUONG",labels,2);
        if(time<0)return false;
        c.limitMs=static_cast<std::int64_t>(values[time])*(mode==3?1000:60000);
        if(mode==3) {
            const int option=select("NEW GAME / HET GIO",{"Xu thua","Mat luot"},0);
            if(option<0)return false;
            c.skipOnTimeout=option==1;
        }
    }
    clock=c;
    return true;
}
int PromptSeries(){
    const int idx=select("NEW GAME / SO VAN",{"Choi tu do","Best of 3","Best of 5","Best of 7"},0);
    const int limits[]={0,3,5,7};
    return idx<0?-1:limits[idx];
}
void PromptPlayerNames(std::string& p1,std::string& p2){
    p1=core::sanitizePlayerName(inputPage("NEW GAME / X","Ten nguoi choi X (Enter: Player 1)"),"Player 1");
    p2=core::sanitizePlayerName(inputPage("NEW GAME / O","Ten nguoi choi O (Enter: Player 2)"),"Player 2");
}
std::string PromptLoadFilenameFromMenu(){
    auto files=storage::listSavedGames();
    auto options=files;
    options.push_back("Nhap ten tep thu cong...");
    options.push_back("Quay lai");
    int idx=select("LOAD GAME",options,0);
    if(idx<0 || idx==static_cast<int>(files.size())+1)return "";
    if(idx==static_cast<int>(files.size()))return inputPage("LOAD GAME","Nhap ten tep .caro:");
    return files[idx];
}
void ShowSettingsMenu(rules::Settings& settings){
    int idx=0;
    while(true){
        idx=select("SETTINGS",{std::string("Luat chan 2 dau: ")+(settings.blockBothEnds?"BAT":"TAT"),
            std::string("Am thanh: ")+(settings.soundEnabled?"BAT":"TAT"),"Quay lai"},idx);
        if(idx<0 || idx==2)return;
        if(idx==0)settings.blockBothEnds=!settings.blockBothEnds;
        if(idx==1)settings.soundEnabled=!settings.soundEnabled;
        console::Beep(660,50,settings.soundEnabled);
    }
}
void ShowHelpScreen(){
    select("HELP / LUAT CHOI",{"X di truoc, X va O luan phien.","1 nguoi: De, Vua, Kho; chon X hoac O.","Ban co: 7, 9, 11, 13 (cu: 12).","Thang khi >=5 quan lien tiep.",
        "Tuy chon: chan 2 dau khong thang.","Hoa khi ban co day va khong co nguoi thang.",
        "WASD / Mui ten: di chuyen.","Enter: danh co. L: luu. T: tai.","R: Dau hang | H: Xin hoa | P: Tam dung.",
        "U: Hoan tac | I: Lich su | V: Xem lai.",
        "Ket qua: Y van moi | B doi X/O va choi tiep.",
        "Best of: Hoa tinh 1 van; thang som neu chac chan.",
        "Esc: Tam dung / luu va ve menu.",
        "Thoat ve menu: tu luu vao _autosave.",
        "Dong ho dung khi tam dung/luu/tai/cua so qua nho.","Quay lai"},0);
}
} // namespace caro::app
