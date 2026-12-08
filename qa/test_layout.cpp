#include "console_render.hpp"
#include <cstdlib>
#define assert(expr) do { if (!(expr)) { std::cerr << "Layout check failed: " << #expr << "\n"; std::abort(); } } while(false)
#include <iostream>
int main() {
    int layouts=0, checks=0, supported=0;
    for (int n : {7,9,11,12,13,30}) {
        for(int cols=20; cols<=180; cols+=2) for(int rows=10; rows<=60; rows+=2) {
            auto l=caro::ui::calculateLayout({cols,rows},n,n);
            ++layouts;
            if(!l.fits) continue;
            ++supported;
            assert(l.leftX>=1); ++checks;
            assert(l.leftX+l.panelWidth<=l.boardX-3); ++checks;
            assert(l.rightX>=l.boardX+l.boardWidth+3); ++checks;
            assert(l.rightX+l.panelWidth<cols-1); ++checks;
            assert(l.boardY>=3); ++checks;
            assert(l.boardY+l.boardHeight<=l.promptY); ++checks;
            assert(l.panelY+10<=l.promptY); ++checks;
            assert(l.promptY+3<rows); ++checks;
            assert(l.boardWidth==n*l.cellWidth+1); ++checks;
            assert(l.boardHeight==n*l.cellHeight+1+(l.cellHeight==1)); ++checks;
            assert((cols-l.boardWidth)/2==l.boardX); ++checks;
            assert(l.boardY+(n-1)*l.cellHeight+1 < l.boardY+l.boardHeight-1); ++checks;
        }
        if(n<=13) {
            assert(caro::ui::calculateLayout({80,24},n,n).fits); ++checks;
            assert(caro::ui::calculateLayout({120,40},n,n).fits); ++checks;
        }
        assert(!caro::ui::calculateLayout({20,10},n,n).fits); ++checks;
    }
    std::cout<<"Layout cases: "<<layouts<<", fitting: "<<supported<<", assertions passed: "<<checks<<"\n";
}
