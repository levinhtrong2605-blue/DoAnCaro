#include "pixel_painter.hpp"
#include "win_checker.hpp"
#include <cmath>
namespace caro::pixel {
namespace {
Color mix(Color a,Color b,double t){t=std::clamp(t,0.0,1.0);Color out=0;for(int shift:{0,8,16}){auto x=(a>>shift)&255,y=(b>>shift)&255;out|=static_cast<Color>(std::lround(x*(1-t)+y*t))<<shift;}return out;}
}

Palette palette(int theme){if(theme==1)return {0x29263f,0x49405b,0x3b354d,0x282a40,0x1c2034,0xd5b6e9,0x202136,0x34324b,0xf3eafa,0xbfb7d4,0xcbbdd0,0x94859d};if(theme==2)return {0x555060,0x8a6c75,0x6c5361,0x474555,0x343447,0xf2bf92,0x302d3f,0x494255,0xf8eee5,0xd5c7c8,0xd5bea4,0xa38c75};return {0x294b50,0x4a7270,0x365a56,0x24433f,0x17352f,0xc9e0ad,0x192f30,0x304947,0xf1ecd9,0xb4cbc0,0xd0c9ac,0x9b967c};}
void Painter::center(Rect r,const std::string& s,int px,Color c,bool bold){int tw=w.textWidth(s,v.px(px),bold);int limit=std::max(1,v.map(r).w-v.px(8));while(px>8&&tw>limit){--px;tw=w.textWidth(s,v.px(px),bold);}w.text(v.x(r.x)+(v.map(r).w-tw)/2,v.y(r.y+(r.h-px)/2),s,v.px(px),c,bold);}
void Painter::border(Rect r,Color c,int t){fill({r.x,r.y,r.w,t},c);fill({r.x,r.y+r.h-t,r.w,t},c);fill({r.x,r.y,t,r.h},c);fill({r.x+r.w-t,r.y,t,r.h},c);}
void Painter::panel(Rect r){fill({r.x+4,r.y+6,r.w,r.h},0x112326);fill(r,p.panel);border(r,p.panel2,2);fill({r.x+2,r.y+2,r.w-4,3},p.far);for(int x:{r.x+5,r.x+r.w-11})for(int y:{r.y+5,r.y+r.h-11})fill({x,y,6,6},p.far);}
void Painter::background(){ // Original procedural pixel art, drawn with square steps.
    if(w.restoreBackground(theme,p.ground))return;
    fill({0,0,1200,760},p.sky);
    // Restrained stepped gradient, not an image or a licensed external resource.
    for(int y=0;y<460;y+=8)fill({0,y,1200,8},mix(p.sky,p.far,y/680.0));
    auto disc=[&](int cx,int cy,int radius,int step,Color color){
        for(int j=-radius;j<=radius;++j){const int half=static_cast<int>(std::sqrt(radius*radius-j*j));fill({cx-half*step,cy+j*step,(half*2+1)*step,step},color);}
    };
    auto ridge=[&](Color color,int base,int amp,double phase,int spacing){
        for(int x=0;x<1200;x+=spacing){double a=x/111.0+phase;int y=base+static_cast<int>(amp*(0.65*std::sin(a)+0.24*std::sin(a*2.73+1.4)+0.11*std::sin(a*6.7)));y=y/spacing*spacing;fill({x,y,spacing,760-y},color);}
    };
    if(theme==1){ // Cosmic night: planet, rings, stars and a barren moon horizon.
        for(int i=0;i<90;++i){int x=(i*197+31)%1200,y=(i*79+13)%430;Color c=i%7==0?0xb9a9cb:0x6c627f;fill({x,y,2+i%3,2+i%3},c);if(i%17==0){fill({x-3,y+1,10,2},c);fill({x+1,y-3,2,10},c);}}
        disc(1000,120,17,6,0x83749b);disc(980,101,13,6,0xa899ba);
        // Pixel-stepped diagonal ring, behind and in front of the planet.
        for(int i=-22;i<=22;++i){int x=1000+i*8,y=122+i*2+static_cast<int>(15*std::cos(i/22.0*1.57));fill({x,y,9,4},0xb6a3c9);}
        disc(155,142,5,6,0x6d6489);
        ridge(p.far,403,89,0.1,12);ridge(p.mid,490,73,1.9,10);ridge(p.near,596,54,3.2,8);fill({0,685,1200,75},p.ground);
        for(int i=0;i<28;++i){int x=(i*149)%1200,y=640+(i*37)%105;fill({x,y,14+(i%5)*8,3},p.mid);fill({x+4,y+3,10,4},p.ground);}
    }else if(theme==2){ // Warm mountain sunset: stepped clouds, peaks, lake reflections.
        for(int i=0;i<6;++i)fill({0,70+i*33,1200,33},static_cast<Color>((0x5b+i*5)<<16|(0x53+i*3)<<8|(0x61+i*2)));
        disc(1000,136,13,7,0xe9b88f);
        for(int i=0;i<7;++i){int x=26+i*181,y=76+(i*31)%130;fill({x,y,100+(i%3)*30,8},0x9e7881);fill({x+28,y-8,64,8},0x9e7881);}
        ridge(p.far,315,101,0.3,10);ridge(p.mid,430,80,2.7,10);ridge(p.near,510,44,3.7,8);
        fill({0,542,1200,218},0x4e495d);
        for(int i=0;i<70;++i){int x=(i*127+31)%1200,y=550+(i*29)%200;fill({x,y,14+(i%5)*13,3},i%4?0x65576a:0x9f7880);}
        for(int i=0;i<15;++i){int x=i*95-40,y=680+(i*19)%52;fill({x,y,112,760-y},p.ground);}
    }else{ // Forest dusk: layered foothills, evergreens, quiet grassy foreground.
        disc(975,85,13,7,0x506f68);disc(975,85,10,7,0x779487);disc(975,85,8,7,0xc7d1ac);disc(954,66,3,7,0xa9bb9b);
        for(int i=0;i<5;++i){int x=60+i*243,y=105+(i*37)%90;fill({x,y,80,5},0x466b69);fill({x+18,y-5,42,5},0x466b69);fill({x+32,y+5,95,5},0x466b69);}
        for(int i=0;i<40;++i){int x=(i*137+29)%1200,y=(i*53+17)%230;fill({x,y,3+(i%3==0?2:0),3},0x779b91);}
        ridge(p.far,215,70,0,12);ridge(p.mid,350,84,2.3,12);ridge(p.near,505,66,4.6,12);
        auto pine=[&](int x,int y,int h,int half,Color c,Color light){
            fill({x-3,y+h-10,7,760-y-h+10},c);
            for(int tier=0;tier<4;++tier){int top=y+tier*h/6;int ht=h/2;int spread=half*(tier+3)/6;for(int j=0;j<ht;j+=5){int k=std::max(3,spread*j/ht);fill({x-k,top+j,2*k+2,5},c);if(tier%2==0&&j>ht/3&&j<ht*3/4)fill({x-k,top+j,3,5},light);}}
        };
        for(int i=0;i<38;++i){int x=i*33-13,y=384+(i*47)%105,h=92+(i*37)%88;pine(x,y,h,26,0x32564f,0x3f6257);}
        for(int i=0;i<21;++i){int x=i*63-28,y=455+(i*43)%96,h=142+(i*37)%94;pine(x,y,h,47,i%2?p.ground:0x23473e,0x32584a);}
        fill({0,680,1200,80},p.ground);for(int i=0;i<70;++i){int x=(i*107)%1200,y=684+(i*19)%70;fill({x,y,6+(i%4)*5,3},p.near);if(i%5==0){fill({x+3,y-6,3,6},p.near);fill({x+6,y-9,3,9},p.near);}}
        for(int i=0;i<18;++i){int x=(i*179+70)%1200,y=470+(i*53)%188;fill({x,y,3,3},0x8caa79);}
    }
    w.cacheBackground(theme);
}
void Painter::button(Rect r,const std::string& s,bool selected,bool enabled){selected=selected&&enabled;bool hover=enabled&&v.hit(r,mx,my);fill({r.x+2,r.y+3,r.w,r.h},0x102124);fill(r,!enabled?p.panel:selected?p.accent:hover?p.far:p.panel2);border(r,selected||hover?p.accent:p.far,1);if(selected||hover)fill({r.x+2,r.y+r.h-4,r.w-4,2},selected?p.panel2:p.accent);center(r,s,17,selected?p.panel:enabled?p.ink:p.muted,true);}
void Painter::themeSwatch(Rect r,int t){auto q=palette(t);fill(r,q.sky);ellipse({r.x+r.w*3/4,r.y+4,12,12},q.accent);for(int x=0;x<r.w;x+=4){int y=r.h/2+static_cast<int>(std::sin(x/9.0+t)*5);fill({r.x+x,r.y+y,std::min(4,r.w-x),r.h-y},q.far);int near=r.h*3/4+static_cast<int>(std::sin(x/6.0+t)*3);fill({r.x+x,r.y+near,std::min(4,r.w-x),r.h-near},q.ground);}border(r,q.accent,1);}
void Painter::board(const core::GameState& s,core::Position cursor,bool interact,double animation){BoardLayout b(s.rows,s.cols);auto br=b.board;panel({br.x-18,br.y-18,br.w+36,br.h+36});fill(br,p.board);auto hover=interact?b.pick(v,mx,my):core::Position{-1,-1};auto win=(s.endReason==core::EndReason::FiveInRow||s.endReason==core::EndReason::None)&&s.status!=core::GameStatus::Playing?rules::findWinningLine(s,s.lastMove,{s.blockBothEnds,s.soundEnabled}):std::vector<core::Position>{};
    for(int r=0;r<s.rows;++r)for(int c=0;c<s.cols;++c){Rect q=b.square(r,c);core::Position pos{r,c};auto stone=core::getCell(s,r,c);if((r+c)%2)fill(q,theme==1?0xc4b5ca:theme==2?0xcdb79e:0xc8c0a4);if(pos==s.lastMove)fill(q,0xe5bd79);if(std::find(win.begin(),win.end(),pos)!=win.end())fill(q,0xb9d194);if(interact&&pos==hover&&stone==core::Cell::Empty)fill(q,0xb9cda7);if(interact&&pos==cursor)border({q.x+2,q.y+2,q.w-4,q.h-4},0x7a9469,2);border(q,p.grid,1);
        bool ghost=interact&&pos==hover&&stone==core::Cell::Empty;if(ghost)stone=s.currentTurn==core::Player::PlayerX?core::Cell::X:core::Cell::O;
        if(stone!=core::Cell::Empty){int m=std::max(3,b.cell*24/100),t=std::max(2,b.cell/10);Color col=stone==core::Cell::X?(ghost?0xb18b7e:0xa63e3d):(ghost?0x789e9d:0x285d8b);if(stone==core::Cell::X){line(q.x+m,q.y+m,q.x+q.w-m,q.y+q.h-m,col,t);line(q.x+q.w-m,q.y+m,q.x+m,q.y+q.h-m,col,t);}else ellipse({q.x+m,q.y+m,q.w-2*m,q.h-2*m},col,t);}
    }
    // Coordinate ticks stay in the board frame and are shared across all board sizes.
    if(b.cell>=27){for(int c=0;c<s.cols;++c)center({br.x+c*b.cell,br.y-17,b.cell,16},std::to_string(c+1),11,p.muted);for(int r=0;r<s.rows;++r)center({br.x-18,br.y+r*b.cell,18,b.cell},std::to_string(r+1),11,p.muted);}
    // A quiet highlight across the winning chain; do not obscure the pieces.
    if(win.size()>=5){for(const auto& pos:win){auto q=b.square(pos.row,pos.col);border({q.x+2,q.y+2,q.w-4,q.h-4},0x587946,2);}}
    if(animation<1.0&&core::isValidPosition(s,s.lastMove.row,s.lastMove.col)){auto q=b.square(s.lastMove.row,s.lastMove.col);int inset=std::max(2,static_cast<int>((1.0-animation)*q.w*0.28));border({q.x+inset,q.y+inset,q.w-2*inset,q.h-2*inset},mix(0xf9df9d,p.grid,animation),2);}
}
}
