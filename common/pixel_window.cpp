#include "pixel_window.hpp"
#include <algorithm>
#include <map>
#include <utility>
#include "pixel_text.hpp"
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>
namespace caro::pixel {
namespace { COLORREF rgb(Color c){return RGB(c>>16,(c>>8)&255,c&255);} std::wstring wide(const std::string& s){if(s.empty())return {};int n=MultiByteToWideChar(CP_UTF8,0,s.data(),static_cast<int>(s.size()),nullptr,0);std::wstring w(n,L' ');MultiByteToWideChar(CP_UTF8,0,s.data(),static_cast<int>(s.size()),w.data(),n);return w;} }
struct Window::Impl {
    HWND hwnd{}; HDC dc{},bgdc{}; HBITMAP bitmap{}, oldBitmap{},bgBitmap{},bgOld{}; int bgTheme{-1},bgW{},bgH{}; int w{},h{},bw{},bh{},mx{-1},my{-1}; bool full{}; WINDOWPLACEMENT oldPlacement{sizeof(WINDOWPLACEMENT)}; DWORD oldStyle{}; std::vector<Event> events; std::map<std::pair<int,bool>,HFONT> fonts;
    static LRESULT CALLBACK proc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
        auto* s=reinterpret_cast<Impl*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
        if(msg==WM_NCCREATE){s=static_cast<Impl*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);SetWindowLongPtrW(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(s));}
        if(!s)return DefWindowProcW(hwnd,msg,wp,lp);
        switch(msg){
        case WM_SIZE:s->w=LOWORD(lp);s->h=HIWORD(lp);if(wp==SIZE_MINIMIZED)s->events.push_back({EventType::Deactivate});return 0;
        case WM_ACTIVATE:if(LOWORD(wp)==WA_INACTIVE)s->events.push_back({EventType::Deactivate});return 0;
        case WM_GETMINMAXINFO:reinterpret_cast<MINMAXINFO*>(lp)->ptMinTrackSize={800,560};return 0;
        case WM_MOUSEMOVE:{s->mx=GET_X_LPARAM(lp);s->my=GET_Y_LPARAM(lp);TRACKMOUSEEVENT tracking{sizeof(TRACKMOUSEEVENT),TME_LEAVE,hwnd,0};TrackMouseEvent(&tracking);return 0;}
        case WM_MOUSELEAVE:s->mx=s->my=-1;return 0;
        case WM_LBUTTONDOWN:s->events.push_back({EventType::Click,GET_X_LPARAM(lp),GET_Y_LPARAM(lp),0});return 0;
        case WM_CLOSE:s->events.push_back({EventType::Close});return 0;
        case WM_ERASEBKGND:return 1;
        case WM_PAINT:{PAINTSTRUCT ps;auto hd=BeginPaint(hwnd,&ps);if(s->dc&&s->bitmap)BitBlt(hd,0,0,std::min(s->w,s->bw),std::min(s->h,s->bh),s->dc,0,0,SRCCOPY);EndPaint(hwnd,&ps);return 0;}
        case WM_KEYDOWN:{int k=0;switch(wp){case VK_LEFT:k=Left;break;case VK_RIGHT:k=Right;break;case VK_UP:k=Up;break;case VK_DOWN:k=Down;break;case VK_RETURN:k=Enter;break;case VK_ESCAPE:k=Escape;break;case VK_BACK:k=Backspace;break;case VK_F11:k=F11;break;case VK_TAB:k=Tab;break;}if(k)s->events.push_back({EventType::Key,0,0,k});return 0;}
        case WM_CHAR:if(wp>=32&&wp<=126)s->events.push_back({EventType::Key,0,0,static_cast<int>(wp)});return 0;
        default:return DefWindowProcW(hwnd,msg,wp,lp);
        }
    }
    HFONT font(int px,bool bold){auto key=std::make_pair(px,bold);auto it=fonts.find(key);if(it!=fonts.end())return it->second;auto f=CreateFontW(-px,0,0,0,bold?FW_BOLD:FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_SWISS,L"Segoe UI");fonts[key]=f;return f;}
    void buffer(){if(w<=0||h<=0|| (w==bw&&h==bh&&bitmap))return;auto screen=GetDC(hwnd);if(!dc)dc=CreateCompatibleDC(screen);if(bitmap){SelectObject(dc,oldBitmap);DeleteObject(bitmap);}bitmap=CreateCompatibleBitmap(screen,w,h);oldBitmap=static_cast<HBITMAP>(SelectObject(dc,bitmap));ReleaseDC(hwnd,screen);bw=w;bh=h;SetBkMode(dc,TRANSPARENT);}
};
Window::Window(int w,int h,const char* title):p(new Impl){SetProcessDPIAware();WNDCLASSW wc{};wc.lpfnWndProc=Impl::proc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"CaroPixelWindow";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);RegisterClassW(&wc);RECT r{0,0,w,h};AdjustWindowRect(&r,WS_OVERLAPPEDWINDOW,FALSE);p->hwnd=CreateWindowW(wc.lpszClassName,wide(title).c_str(),WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,wc.hInstance,p.get());if(p->hwnd){ShowWindow(p->hwnd,SW_SHOW);UpdateWindow(p->hwnd);}}
Window::~Window(){if(p->bgdc){if(p->bgBitmap){SelectObject(p->bgdc,p->bgOld);DeleteObject(p->bgBitmap);}DeleteDC(p->bgdc);}if(p->dc){if(p->bitmap){SelectObject(p->dc,p->oldBitmap);DeleteObject(p->bitmap);}DeleteDC(p->dc);}for(auto& item:p->fonts)DeleteObject(item.second);if(p->hwnd)DestroyWindow(p->hwnd);}
bool Window::valid()const{return p->hwnd!=nullptr;} int Window::width()const{return p->w;} int Window::height()const{return p->h;} int Window::mouseX()const{return p->mx;} int Window::mouseY()const{return p->my;}
std::vector<Event> Window::poll(){MSG m;while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}std::vector<Event> out;out.swap(p->events);return out;}
void Window::fullscreen(){if(!p->full){p->oldStyle=GetWindowLongW(p->hwnd,GWL_STYLE);GetWindowPlacement(p->hwnd,&p->oldPlacement);MONITORINFO mi{sizeof(mi)};GetMonitorInfoW(MonitorFromWindow(p->hwnd,MONITOR_DEFAULTTONEAREST),&mi);SetWindowLongW(p->hwnd,GWL_STYLE,p->oldStyle&~WS_OVERLAPPEDWINDOW);SetWindowPos(p->hwnd,HWND_TOP,mi.rcMonitor.left,mi.rcMonitor.top,mi.rcMonitor.right-mi.rcMonitor.left,mi.rcMonitor.bottom-mi.rcMonitor.top,SWP_FRAMECHANGED);}else{SetWindowLongW(p->hwnd,GWL_STYLE,p->oldStyle);SetWindowPlacement(p->hwnd,&p->oldPlacement);SetWindowPos(p->hwnd,nullptr,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_FRAMECHANGED);}p->full=!p->full;}
void Window::bell(){MessageBeep(MB_OK);}
void Window::begin(Color c){p->buffer();fill({0,0,p->w,p->h},c);} void Window::present(){if(!p->bitmap)return;auto hd=GetDC(p->hwnd);BitBlt(hd,0,0,p->w,p->h,p->dc,0,0,SRCCOPY);ReleaseDC(p->hwnd,hd);}
bool Window::restoreBackground(int theme,Color clear){p->buffer();if(p->bgBitmap&&p->bgTheme==theme&&p->bgW==p->w&&p->bgH==p->h){BitBlt(p->dc,0,0,p->w,p->h,p->bgdc,0,0,SRCCOPY);return true;}fill({0,0,p->w,p->h},clear);return false;}
void Window::cacheBackground(int theme){if(!p->dc||!p->bitmap||p->w<=0||p->h<=0)return;if(!p->bgdc)p->bgdc=CreateCompatibleDC(p->dc);if(!p->bgdc)return;if(p->bgBitmap&&(p->bgW!=p->w||p->bgH!=p->h)){SelectObject(p->bgdc,p->bgOld);DeleteObject(p->bgBitmap);p->bgBitmap=nullptr;}if(!p->bgBitmap){p->bgBitmap=CreateCompatibleBitmap(p->dc,p->w,p->h);if(!p->bgBitmap){p->bgTheme=-1;return;}p->bgOld=static_cast<HBITMAP>(SelectObject(p->bgdc,p->bgBitmap));}if(BitBlt(p->bgdc,0,0,p->w,p->h,p->dc,0,0,SRCCOPY)){p->bgTheme=theme;p->bgW=p->w;p->bgH=p->h;}else p->bgTheme=-1;}
void Window::fill(Rect r,Color c){if(!p->dc||r.w<=0||r.h<=0)return;RECT rr{r.x,r.y,r.x+r.w,r.y+r.h};auto b=CreateSolidBrush(rgb(c));FillRect(p->dc,&rr,b);DeleteObject(b);}
void Window::line(int x,int y,int x2,int y2,Color c,int t){auto pen=CreatePen(PS_SOLID,std::max(1,t),rgb(c));auto old=SelectObject(p->dc,pen);MoveToEx(p->dc,x,y,nullptr);LineTo(p->dc,x2,y2);SelectObject(p->dc,old);DeleteObject(pen);}
void Window::ellipse(Rect r,Color c,int t){if(r.w<=0||r.h<=0)return;auto pen=t?CreatePen(PS_SOLID,t,rgb(c)):nullptr;auto brush=t?nullptr:CreateSolidBrush(rgb(c));auto op=SelectObject(p->dc,t?static_cast<HGDIOBJ>(pen):GetStockObject(NULL_PEN));auto ob=SelectObject(p->dc,t?GetStockObject(NULL_BRUSH):static_cast<HGDIOBJ>(brush));Ellipse(p->dc,r.x,r.y,r.x+r.w,r.y+r.h);SelectObject(p->dc,op);SelectObject(p->dc,ob);if(pen)DeleteObject(pen);if(brush)DeleteObject(brush);}
void Window::text(int x,int y,const std::string& s,int px,Color c,bool bold){auto old=SelectObject(p->dc,p->font(px,bold));SetTextColor(p->dc,rgb(c));auto w=wide(s);TextOutW(p->dc,x,y,w.data(),static_cast<int>(w.size()));SelectObject(p->dc,old);}
int Window::textWidth(const std::string& s,int px,bool bold){auto old=SelectObject(p->dc,p->font(px,bold));SIZE size{};auto w=wide(s);GetTextExtentPoint32W(p->dc,w.data(),static_cast<int>(w.size()),&size);SelectObject(p->dc,old);return size.cx;}
}
#elif defined(__APPLE__) && !defined(CARO_PIXEL_X11)
// macOS uses the native Cocoa backend in pixel_window_mac.mm (define CARO_PIXEL_X11 to use XQuartz instead).
#else
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#ifdef CARO_PIXEL_XFT
// Optional: Xft draws anti-aliased UTF-8 text, so Vietnamese keeps its diacritics on Linux.
#include <X11/Xft/Xft.h>
#endif
namespace caro::pixel {
struct Window::Impl {
#ifdef CARO_PIXEL_XFT
    XftDraw* xdraw{}; std::map<std::pair<int,bool>,XftFont*> xfonts;
    XftFont* xfont(int px,bool bold){auto k=std::make_pair(px,bold);auto it=xfonts.find(k);if(it!=xfonts.end())return it->second;std::string name="sans-serif:pixelsize="+std::to_string(std::max(1,px))+(bold?":weight=bold":"");auto f=XftFontOpenName(d,DefaultScreen(d),name.c_str());xfonts[k]=f;return f;}
    void resetDraw(){if(xdraw)XftDrawDestroy(xdraw);xdraw=buffer?XftDrawCreate(d,buffer,DefaultVisual(d,DefaultScreen(d)),DefaultColormap(d,DefaultScreen(d))):nullptr;}
#endif
    Display* d{}; ::Window win{}; GC gc{}; Pixmap buffer{},bg{}; int bgTheme{-1},bgW{},bgH{}; Atom close{}; int w{},h{},bw{},bh{},mx{-1},my{-1}; std::map<std::pair<int,bool>,XFontStruct*> fonts;
    XFontStruct* font(int px,bool bold){auto k=std::make_pair(px,bold);auto it=fonts.find(k);if(it!=fonts.end())return it->second;std::string pattern="-*-helvetica-"+std::string(bold?"bold":"medium")+"-r-normal--"+std::to_string(px)+"-*-*-*-*-*-iso8859-1";auto f=XLoadQueryFont(d,pattern.c_str());if(!f){pattern="-*-helvetica-"+std::string(bold?"bold":"medium")+"-r-normal--0-"+std::to_string(px*10)+"-*-*-*-*-iso8859-1";f=XLoadQueryFont(d,pattern.c_str());}if(!f)f=XLoadQueryFont(d,"fixed");fonts[k]=f;return f;}
};
Window::Window(int w,int h,const char* title):p(new Impl){p->d=XOpenDisplay(nullptr);if(!p->d)return;auto d=p->d;int sc=DefaultScreen(d);p->w=w;p->h=h;p->win=XCreateSimpleWindow(d,RootWindow(d,sc),20,20,w,h,0,0,0);XStoreName(d,p->win,title);XSelectInput(d,p->win,ExposureMask|StructureNotifyMask|ButtonPressMask|PointerMotionMask|KeyPressMask|LeaveWindowMask|FocusChangeMask);p->close=XInternAtom(d,"WM_DELETE_WINDOW",False);XSetWMProtocols(d,p->win,&p->close,1);XSizeHints hints{};hints.flags=PMinSize;hints.min_width=780;hints.min_height=520;XSetWMNormalHints(d,p->win,&hints);p->gc=XCreateGC(d,p->win,0,nullptr);XMapWindow(d,p->win);XFlush(d);}
Window::~Window(){if(!p->d)return;
#ifdef CARO_PIXEL_XFT
    if(p->xdraw){XftDrawDestroy(p->xdraw);}
    for(auto& item:p->xfonts){if(item.second)XftFontClose(p->d,item.second);}
#endif
    {}for(auto& item:p->fonts)if(item.second)XFreeFont(p->d,item.second);if(p->buffer)XFreePixmap(p->d,p->buffer);if(p->bg)XFreePixmap(p->d,p->bg);XFreeGC(p->d,p->gc);XDestroyWindow(p->d,p->win);XCloseDisplay(p->d);}
bool Window::valid()const{return p->d!=nullptr;} int Window::width()const{return p->w;} int Window::height()const{return p->h;} int Window::mouseX()const{return p->mx;} int Window::mouseY()const{return p->my;}
std::vector<Event> Window::poll(){std::vector<Event> out;while(XPending(p->d)){XEvent e;XNextEvent(p->d,&e);switch(e.type){case FocusOut:if(e.xfocus.mode==NotifyNormal&&e.xfocus.detail!=NotifyInferior)out.push_back({EventType::Deactivate});break;case UnmapNotify:out.push_back({EventType::Deactivate});break;case ConfigureNotify:p->w=e.xconfigure.width;p->h=e.xconfigure.height;break;case MotionNotify:p->mx=e.xmotion.x;p->my=e.xmotion.y;break;case LeaveNotify:p->mx=p->my=-1;break;case ButtonPress:if(e.xbutton.button==Button1)out.push_back({EventType::Click,e.xbutton.x,e.xbutton.y,0});break;case ClientMessage:if(static_cast<Atom>(e.xclient.data.l[0])==p->close)out.push_back({EventType::Close});break;case KeyPress:{KeySym sym;char buf[8]{};int n=XLookupString(&e.xkey,buf,sizeof(buf),&sym,nullptr);int k=0;switch(sym){case XK_Left:k=Left;break;case XK_Right:k=Right;break;case XK_Up:k=Up;break;case XK_Down:k=Down;break;case XK_Return:case XK_KP_Enter:k=Enter;break;case XK_Escape:k=Escape;break;case XK_BackSpace:k=Backspace;break;case XK_F11:k=F11;break;case XK_Tab:k=Tab;break;default:if(n==1&&buf[0]>=32&&buf[0]<=126)k=buf[0];}if(k)out.push_back({EventType::Key,0,0,k});break;}default:break;}}return out;}
void Window::fullscreen(){auto d=p->d;XEvent e{};e.type=ClientMessage;e.xclient.window=p->win;e.xclient.message_type=XInternAtom(d,"_NET_WM_STATE",False);e.xclient.format=32;e.xclient.data.l[0]=2; // EWMH toggle: window manager owns the fullscreen state.
    e.xclient.data.l[1]=XInternAtom(d,"_NET_WM_STATE_FULLSCREEN",False);e.xclient.data.l[3]=1;XSendEvent(d,DefaultRootWindow(d),False,SubstructureRedirectMask|SubstructureNotifyMask,&e);XFlush(d);}
void Window::bell(){XBell(p->d,0);}
void Window::begin(Color c){if(p->w!=p->bw||p->h!=p->bh||!p->buffer){if(p->buffer)XFreePixmap(p->d,p->buffer);p->buffer=XCreatePixmap(p->d,p->win,std::max(1,p->w),std::max(1,p->h),DefaultDepth(p->d,DefaultScreen(p->d)));p->bw=p->w;p->bh=p->h;
#ifdef CARO_PIXEL_XFT
    p->resetDraw();
#endif
    }fill({0,0,p->w,p->h},c);}
void Window::present(){XCopyArea(p->d,p->buffer,p->win,p->gc,0,0,p->w,p->h,0,0);XFlush(p->d);}
bool Window::restoreBackground(int theme,Color clear){if(p->w!=p->bw||p->h!=p->bh||!p->buffer)begin(clear);if(p->bg&&p->bgTheme==theme&&p->bgW==p->w&&p->bgH==p->h){XCopyArea(p->d,p->bg,p->buffer,p->gc,0,0,p->w,p->h,0,0);return true;}fill({0,0,p->w,p->h},clear);return false;}
void Window::cacheBackground(int theme){if(p->w<=0||p->h<=0||!p->buffer)return;if(p->bg&&(p->bgW!=p->w||p->bgH!=p->h)){XFreePixmap(p->d,p->bg);p->bg=0;}if(!p->bg)p->bg=XCreatePixmap(p->d,p->win,p->w,p->h,DefaultDepth(p->d,DefaultScreen(p->d)));if(p->bg){XCopyArea(p->d,p->buffer,p->bg,p->gc,0,0,p->w,p->h,0,0);p->bgTheme=theme;p->bgW=p->w;p->bgH=p->h;}}
void Window::fill(Rect r,Color c){if(r.w<=0||r.h<=0)return;XSetForeground(p->d,p->gc,c);XFillRectangle(p->d,p->buffer,p->gc,r.x,r.y,r.w,r.h);}
void Window::line(int x,int y,int x2,int y2,Color c,int t){XSetForeground(p->d,p->gc,c);XSetLineAttributes(p->d,p->gc,std::max(1,t),LineSolid,CapRound,JoinRound);XDrawLine(p->d,p->buffer,p->gc,x,y,x2,y2);}
void Window::ellipse(Rect r,Color c,int t){if(r.w<=0||r.h<=0)return;XSetForeground(p->d,p->gc,c);if(t){XSetLineAttributes(p->d,p->gc,t,LineSolid,CapRound,JoinRound);XDrawArc(p->d,p->buffer,p->gc,r.x,r.y,r.w,r.h,0,360*64);}else XFillArc(p->d,p->buffer,p->gc,r.x,r.y,r.w,r.h,0,360*64);}
void Window::text(int x,int y,const std::string& s,int px,Color c,bool bold){
#ifdef CARO_PIXEL_XFT
    if(auto f=p->xfont(px,bold);f&&p->xdraw){XRenderColor rc{static_cast<unsigned short>(((c>>16)&255)*257),static_cast<unsigned short>(((c>>8)&255)*257),static_cast<unsigned short>((c&255)*257),0xffff};XftColor col;if(XftColorAllocValue(p->d,DefaultVisual(p->d,DefaultScreen(p->d)),DefaultColormap(p->d,DefaultScreen(p->d)),&rc,&col)){XftDrawStringUtf8(p->xdraw,&col,f,x,y+f->ascent,reinterpret_cast<const FcChar8*>(s.data()),static_cast<int>(s.size()));XftColorFree(p->d,DefaultVisual(p->d,DefaultScreen(p->d)),DefaultColormap(p->d,DefaultScreen(p->d)),&col);}return;}
#endif
    auto f=p->font(px,bold);if(!f)return;auto label=asciiText(s);XSetFont(p->d,p->gc,f->fid);XSetForeground(p->d,p->gc,c);XDrawString(p->d,p->buffer,p->gc,x,y+f->ascent,label.data(),static_cast<int>(label.size()));}
int Window::textWidth(const std::string& s,int px,bool bold){
#ifdef CARO_PIXEL_XFT
    if(auto f=p->xfont(px,bold)){XGlyphInfo g{};XftTextExtentsUtf8(p->d,f,reinterpret_cast<const FcChar8*>(s.data()),static_cast<int>(s.size()),&g);return g.xOff;}
#endif
    auto f=p->font(px,bold);auto label=asciiText(s);return f?XTextWidth(f,label.data(),static_cast<int>(label.size())):static_cast<int>(label.size())*px/2;}
}
#endif
