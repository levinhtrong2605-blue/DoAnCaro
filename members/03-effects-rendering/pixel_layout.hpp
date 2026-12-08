#pragma once
#include "pixel_window.hpp"
#include "game_state.hpp"
#include <algorithm>
#include <cmath>
namespace caro::pixel {
// All drawing and hit testing use exactly the same virtual coordinate transform.
struct View {
    double scale{1}; int ox{},oy{}; static constexpr int W=1200,H=760;
    View(int w,int h){scale=std::max(0.01,std::min(w/double(W),h/double(H)));ox=static_cast<int>((w-W*scale)/2);oy=static_cast<int>((h-H*scale)/2);}
    int x(int a)const{return ox+static_cast<int>(std::lround(a*scale));} int y(int a)const{return oy+static_cast<int>(std::lround(a*scale));}
    int px(int a)const{return std::max(1,static_cast<int>(std::lround(a*scale)));}
    Rect map(Rect r)const{return {x(r.x),y(r.y),x(r.x+r.w)-x(r.x),y(r.y+r.h)-y(r.y)};}
    bool hit(Rect r,int mx,int my)const{return map(r).contains(mx,my);}
};
struct BoardLayout {
    int cell{},rows{},cols{}; Rect board{};
    BoardLayout(int r,int c):rows(std::max(1,r)),cols(std::max(1,c)){cell=std::max(1,std::min(552/rows,610/cols));board={600-cell*cols/2,92+(552-cell*rows)/2,cell*cols,cell*rows};}
    Rect square(int r,int c)const{return {board.x+c*cell,board.y+r*cell,cell,cell};}
    core::Position pick(const View& v,int x,int y)const {
        if(!v.hit(board,x,y))return {-1,-1};
        // Use actual mapped edges so rounding cannot misclassify a boundary pixel.
        int r=0,c=0;while(r+1<rows&&y>=v.y(board.y+(r+1)*cell))++r;while(c+1<cols&&x>=v.x(board.x+(c+1)*cell))++c;return {r,c};
    }
};
}
