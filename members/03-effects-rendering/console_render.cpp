#include "console_render.hpp"
#include <algorithm>
#include <iomanip>
#include <sstream>

namespace caro::ui {
namespace {
Layout layout;
using console::Color;
std::string centered(const std::string& s, int width) {
    return s.size() >= static_cast<std::size_t>(width) ? s.substr(0,width) :
        std::string((width-s.size())/2,' ') + s;
}
}
Layout calculateLayout(console::WindowSize window, int rows, int cols) {
    Layout l;
    l.window = window;
    if (rows <= 0 || cols <= 0 || window.cols < 1 || window.rows < 1) return l;
    // Prefer roomy cells; compact 2-char cells and single-line rows on smaller screens.
    for (int cw : {4,3,2}) {
        for (int ch : {2,1}) {
            int bw = cols*cw+1;
            int bh = rows*ch+1+(ch==1 ? 1 : 0);
            int content = std::max(bh, 10);
            int bx = (window.cols-bw)/2;
            if (bx-3-l.panelWidth < 1 || bx+bw+3+l.panelWidth >= window.cols-1 ||
                content+8 > window.rows) continue;
            l.cellWidth=cw; l.cellHeight=ch; l.boardWidth=bw; l.boardHeight=bh;
            l.boardX=bx; l.boardY=3+(window.rows-8-content)/2;
            l.leftX=bx-3-l.panelWidth; l.rightX=bx+bw+3;
            l.panelY=l.boardY+(content-10)/2;
            l.promptY=l.boardY+content+1;
            l.fits=true;
            return l;
        }
    }
    return l;
}
const Layout& currentLayout() { return layout; }
void drawCellStyled(int row, int col, const std::string& chars, Color fg, Color bg) {
    if (!layout.fits || !console::SameSize(layout.window,console::GetWindowSize())) return;
    int width=layout.cellWidth-1;
    std::string content=chars;
    if (width < 3) {
        const char sym=chars.size()>1 ? chars[1] : ' ';
        content=std::string(1,sym);
        if (width==2) content += ' ';
    }
    content.resize(width,' ');
    console::WriteAt(layout.boardX+col*layout.cellWidth+1,
        layout.boardY+row*layout.cellHeight+1,content,fg,bg);
}
void drawCell(const core::GameState& s,int row,int col,bool cursor) {
    if (!core::isValidPosition(s,row,col)) return;
    const auto cell=core::getCell(s,row,col);
    const bool last=s.lastMove==core::Position{row,col};
    char sym=cell==core::Cell::X?'X':cell==core::Cell::O?'O':cursor?'+':' ';
    std::string content=last && cell!=core::Cell::Empty ? std::string("[")+sym+"]" : std::string(" ")+sym+" ";
    Color fg=cell==core::Cell::X?Color::Red:cell==core::Cell::O?Color::Blue:Color::Black;
    Color bg=cursor?Color::BrightYellow:last?Color::BrightCyan:Color::Black;
    drawCellStyled(row,col,content,fg,bg);
}
void drawCursor(const core::GameState& s,core::Position old,core::Position next) {
    if (old!=next) drawCell(s,old.row,old.col,false);
    drawCell(s,next.row,next.col,true);
}
void drawBoardFrame(const core::GameState& s,core::Position cursor) {
    layout=calculateLayout(console::GetWindowSize(),s.rows,s.cols);
    if (!layout.fits) {
        console::WriteAt(0,0,"CARO - Cua so qua nho",Color::Red);
        console::WriteAt(0,1,"Phong to cua so de tiep tuc.");
        console::WriteAt(0,2,"Esc: Tam dung / ve menu");
        return;
    }
    auto& l=layout;
    const std::string title="C A R O  |  "+std::to_string(s.rows)+" x "+std::to_string(s.cols)+"  |  NHOM 10";
    console::WriteAt(std::max(0,(l.window.cols-static_cast<int>(title.size()))/2),1,title,Color::Blue);
    std::string horizontal="+";
    for(int c=0;c<s.cols;++c) horizontal+=std::string(l.cellWidth-1,'-')+"+";
    for(int c=0;c<s.cols;++c) {
        const std::string label=s.cols<=26?std::string(1,static_cast<char>('A'+c)):std::to_string(c+1);
        console::WriteAt(l.boardX+c*l.cellWidth+1,l.boardY-1,centered(label,l.cellWidth-1),Color::Blue);
    }
    console::WriteAt(l.boardX,l.boardY,horizontal,Color::Gray);
    for(int r=0;r<s.rows;++r) {
        const int y=l.boardY+r*l.cellHeight+1;
        if(l.cellHeight==2 && r>0) console::WriteAt(l.boardX,y-1,horizontal,Color::Gray);
        const std::string row=std::to_string(r+1);
        console::WriteAt(l.boardX-1-static_cast<int>(row.size()),y,row,Color::Blue);
        std::string vertical="|";
        for(int c=0;c<s.cols;++c) vertical+=std::string(l.cellWidth-1,' ')+"|";
        console::WriteAt(l.boardX,y,vertical,Color::Gray);
        for(int c=0;c<s.cols;++c) drawCell(s,r,c,cursor==core::Position{r,c});
    }
    console::WriteAt(l.boardX,l.boardY+l.boardHeight-1,horizontal,Color::Gray);
}
void clearPromptArea(int y,int lines,int width) {
    if (!layout.fits) return;
    if (y<0) y=layout.promptY;
    if (width<0) width=layout.window.cols-2;
    for(int i=0;i<lines && y+i<layout.window.rows-1;++i)
        console::WriteAt(1,y+i,std::string(std::max(0,width),' '));
}
void drawPrompt(const std::string& text,int line,Color color) {
    if (!layout.fits || !console::SameSize(layout.window,console::GetWindowSize())) return;
    const int y=layout.promptY+line;
    if (y>=layout.window.rows-1) return;
    console::WriteAt(1,y,std::string(layout.window.cols-2,' '));
    console::WriteAt(1,y,text,color);
}
} // namespace caro::ui
