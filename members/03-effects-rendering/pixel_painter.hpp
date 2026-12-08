#pragma once
#include "pixel_layout.hpp"
#include <string>
#include <vector>
namespace caro::pixel {
struct Palette {Color sky,far,mid,near,ground,accent,panel,panel2,ink,muted,board,grid;};
Palette palette(int theme);
struct Painter {
    Window& w; View v; Palette p; int theme; int mx,my;
    Painter(Window& window,int t):w(window),v(w.width(),w.height()),p(palette(t)),theme(t),mx(w.mouseX()),my(w.mouseY()){}
    void fill(Rect r,Color c){w.fill(v.map(r),c);} void line(int x,int y,int x2,int y2,Color c,int t=1){w.line(v.x(x),v.y(y),v.x(x2),v.y(y2),c,v.px(t));}
    void ellipse(Rect r,Color c,int t=0){w.ellipse(v.map(r),c,t?v.px(t):0);}
    void text(int x,int y,const std::string& s,int px,Color c,bool bold=false){w.text(v.x(x),v.y(y),s,v.px(px),c,bold);}
    void center(Rect r,const std::string& s,int px,Color c,bool bold=false);
    void border(Rect r,Color c,int t=1); void panel(Rect r); void background();
    void button(Rect r,const std::string& text,bool selected=false,bool enabled=true);
    void board(const core::GameState& s,core::Position cursor,bool interact,double animation=1.0);
    void themeSwatch(Rect r,int t);
};
}
