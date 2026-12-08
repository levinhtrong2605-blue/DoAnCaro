// Caro Pixel Edition - macOS backend (Cocoa + Core Graphics).
// Same public interface as pixel_window.cpp (Win32/GDI, X11). Compiled only on Apple.
// Coordinates are in points (top-left origin); the backing bitmap uses the Retina
// scale factor so drawing stays sharp. Text uses the system font with full UTF-8
// (Vietnamese is rendered with diacritics, unlike the X11 Latin-1 fallback).
#include "pixel_window.hpp"
#import <Cocoa/Cocoa.h>
#import <QuartzCore/QuartzCore.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <utility>
#include <vector>

#if !__has_feature(objc_arc)
#error "pixel_window_mac.mm must be compiled with -fobjc-arc"
#endif

namespace caro::pixel { struct MacBridge; }

@interface CaroPixelView : NSView
@property(nonatomic, assign) caro::pixel::MacBridge* bridge;
@end
@interface CaroPixelDelegate : NSObject <NSWindowDelegate>
@property(nonatomic, assign) caro::pixel::MacBridge* bridge;
- (void)requestClose:(id)sender;
@end

namespace caro::pixel {
namespace {
CGFloat red(Color c){return ((c>>16)&255)/255.0;} CGFloat green(Color c){return ((c>>8)&255)/255.0;} CGFloat blue(Color c){return (c&255)/255.0;}
NSString* ns(const std::string& s){NSString* r=[[NSString alloc] initWithBytes:s.data() length:s.size() encoding:NSUTF8StringEncoding];return r?r:@"";}
struct Bitmap {
    CGContextRef ctx{}; NSGraphicsContext* gfx{}; int w{},h{}; CGFloat scale{1};
    void release(){gfx=nil;if(ctx)CGContextRelease(ctx);ctx=nullptr;w=h=0;}
    bool create(int pw,int ph,CGFloat s){
        release();if(pw<=0||ph<=0)return false;
        auto space=CGColorSpaceCreateDeviceRGB();
        ctx=CGBitmapContextCreate(nullptr,static_cast<size_t>(std::lround(pw*s)),static_cast<size_t>(std::lround(ph*s)),8,0,space,
                                  kCGImageAlphaPremultipliedFirst|kCGBitmapByteOrder32Host);
        CGColorSpaceRelease(space);if(!ctx)return false;
        // Top-left origin in points, like GDI and X11.
        CGContextTranslateCTM(ctx,0,ph*s);CGContextScaleCTM(ctx,s,-s);
        CGContextSetShouldAntialias(ctx,false); // crisp "pixel" shapes; text turns it on locally
        gfx=[NSGraphicsContext graphicsContextWithCGContext:ctx flipped:YES];
        w=pw;h=ph;scale=s;return true;
    }
    bool copyFrom(const Bitmap& o){
        if(!ctx||!o.ctx||CGBitmapContextGetHeight(ctx)!=CGBitmapContextGetHeight(o.ctx)||CGBitmapContextGetBytesPerRow(ctx)!=CGBitmapContextGetBytesPerRow(o.ctx))return false;
        std::memcpy(CGBitmapContextGetData(ctx),CGBitmapContextGetData(o.ctx),CGBitmapContextGetBytesPerRow(ctx)*CGBitmapContextGetHeight(ctx));return true;
    }
};
}
struct MacBridge {
    std::vector<Event> events; int w{},h{},mx{-1},my{-1};
    void push(Event e){events.push_back(e);}
};
}

@implementation CaroPixelView
- (BOOL)acceptsFirstResponder { return YES; }
- (BOOL)acceptsFirstMouse:(NSEvent*)event { (void)event; return YES; }
- (BOOL)isFlipped { return YES; }
- (BOOL)wantsUpdateLayer { return YES; }
- (void)updateLayer {} // contents are set directly by Window::present()
- (void)mouseDown:(NSEvent*)e {
    if(!self.bridge)return; NSPoint p=[self convertPoint:e.locationInWindow fromView:nil];
    self.bridge->push({caro::pixel::EventType::Click,static_cast<int>(p.x),static_cast<int>(p.y),0});
}
- (void)keyDown:(NSEvent*)e {
    using namespace caro::pixel; if(!self.bridge)return; int k=0;
    switch(e.keyCode){
        case 123:k=Left;break; case 124:k=Right;break; case 125:k=Down;break; case 126:k=Up;break;
        case 36: case 76:k=Enter;break; case 53:k=Escape;break; case 51:k=Backspace;break;
        case 103:k=F11;break; case 48:k=Tab;break;
        default:{
            // Ctrl+Cmd+F is the standard macOS full-screen shortcut (F11 is often taken by the system).
            if((e.modifierFlags&NSEventModifierFlagCommand)&&(e.modifierFlags&NSEventModifierFlagControl)&&e.keyCode==3){k=F11;break;}
            if(e.modifierFlags&NSEventModifierFlagCommand)return;
            NSString* c=e.characters; if(c.length==1){unichar u=[c characterAtIndex:0];if(u>=32&&u<=126)k=u;}
        }
    }
    if(k)self.bridge->push({EventType::Key,0,0,k});
}
@end

@implementation CaroPixelDelegate
- (BOOL)windowShouldClose:(NSWindow*)sender { (void)sender; if(self.bridge)self.bridge->push({caro::pixel::EventType::Close}); return NO; }
- (void)requestClose:(id)sender { (void)sender; if(self.bridge)self.bridge->push({caro::pixel::EventType::Close}); }
- (void)windowDidResignKey:(NSNotification*)n { (void)n; if(self.bridge)self.bridge->push({caro::pixel::EventType::Deactivate}); }
- (void)windowDidMiniaturize:(NSNotification*)n { (void)n; if(self.bridge)self.bridge->push({caro::pixel::EventType::Deactivate}); }
@end

namespace caro::pixel {
struct Window::Impl {
    MacBridge bridge; NSWindow* window{}; CaroPixelView* view{}; CaroPixelDelegate* delegate{};
    Bitmap buffer,bg; int bgTheme{-1};
    std::map<std::pair<int,bool>,NSFont*> fonts;
    NSFont* font(int px,bool bold){
        auto key=std::make_pair(px,bold);auto it=fonts.find(key);if(it!=fonts.end())return it->second;
        NSFont* f=[NSFont systemFontOfSize:std::max(1,px) weight:bold?NSFontWeightBold:NSFontWeightRegular];fonts[key]=f;return f;
    }
    void syncSize(){NSSize s=view.bounds.size;bridge.w=static_cast<int>(s.width);bridge.h=static_cast<int>(s.height);}
    CGFloat scale() const {return window?window.backingScaleFactor:1;}
    void ensureBuffer(){syncSize();if(buffer.ctx&&buffer.w==bridge.w&&buffer.h==bridge.h&&buffer.scale==scale())return;buffer.create(bridge.w,bridge.h,scale());}
};

Window::Window(int w,int h,const char* title):p(new Impl){
    @autoreleasepool{
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
        p->delegate=[CaroPixelDelegate new];p->delegate.bridge=&p->bridge;
        // Minimal menu so Cmd+Q asks the game to close (with its confirmation) instead of killing it.
        NSMenu* bar=[NSMenu new];NSMenuItem* appItem=[NSMenuItem new];[bar addItem:appItem];
        NSMenu* appMenu=[NSMenu new];
        NSMenuItem* quit=[[NSMenuItem alloc] initWithTitle:@"Quit Caro" action:@selector(requestClose:) keyEquivalent:@"q"];
        quit.target=p->delegate;[appMenu addItem:quit];appItem.submenu=appMenu;[NSApp setMainMenu:bar];
        NSRect frame=NSMakeRect(0,0,w,h);
        p->window=[[NSWindow alloc] initWithContentRect:frame
            styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskMiniaturizable|NSWindowStyleMaskResizable
            backing:NSBackingStoreBuffered defer:NO];
        if(!p->window)return;
        p->window.releasedWhenClosed=NO;
        p->window.title=ns(title?title:"");
        p->window.contentMinSize=NSMakeSize(800,560);
        p->window.collectionBehavior=NSWindowCollectionBehaviorFullScreenPrimary;
        p->window.delegate=p->delegate;
        p->view=[[CaroPixelView alloc] initWithFrame:frame];p->view.bridge=&p->bridge;p->view.wantsLayer=YES;
        p->view.layer.contentsGravity=kCAGravityResize;
        p->window.contentView=p->view;
        [p->window center];[p->window makeKeyAndOrderFront:nil];[p->window makeFirstResponder:p->view];
        [NSApp finishLaunching];
        if(@available(macOS 14.0,*))[NSApp activate];else [NSApp activateIgnoringOtherApps:YES];
        p->syncSize();
    }
}
Window::~Window(){
    @autoreleasepool{
        p->buffer.release();p->bg.release();
        if(p->view)p->view.bridge=nullptr; if(p->delegate)p->delegate.bridge=nullptr;
        if(p->window){p->window.delegate=nil;[p->window orderOut:nil];[p->window close];}
        p->window=nil;p->view=nil;p->delegate=nil;p->fonts.clear();
    }
}
bool Window::valid()const{return p->window!=nil;}
int Window::width()const{return p->bridge.w;} int Window::height()const{return p->bridge.h;}
int Window::mouseX()const{return p->bridge.mx;} int Window::mouseY()const{return p->bridge.my;}
std::vector<Event> Window::poll(){
    @autoreleasepool{
        NSEvent* e;
        while((e=[NSApp nextEventMatchingMask:NSEventMaskAny untilDate:[NSDate distantPast] inMode:NSDefaultRunLoopMode dequeue:YES]))[NSApp sendEvent:e];
        [NSApp updateWindows];
        p->syncSize();
        NSPoint m=[p->view convertPoint:p->window.mouseLocationOutsideOfEventStream fromView:nil];
        if(p->window.isVisible&&!p->window.isMiniaturized&&m.x>=0&&m.y>=0&&m.x<p->bridge.w&&m.y<p->bridge.h){p->bridge.mx=static_cast<int>(m.x);p->bridge.my=static_cast<int>(m.y);}
        else p->bridge.mx=p->bridge.my=-1;
    }
    std::vector<Event> out;out.swap(p->bridge.events);return out;
}
void Window::fullscreen(){[p->window toggleFullScreen:nil];}
void Window::bell(){NSBeep();}
void Window::begin(Color c){p->ensureBuffer();fill({0,0,p->bridge.w,p->bridge.h},c);}
void Window::present(){
    if(!p->buffer.ctx)return;
    @autoreleasepool{
        CGImageRef img=CGBitmapContextCreateImage(p->buffer.ctx);if(!img)return;
        [CATransaction begin];[CATransaction setDisableActions:YES];
        p->view.layer.contentsScale=p->buffer.scale;
        p->view.layer.contents=(__bridge id)img;
        [CATransaction commit];
        CGImageRelease(img);
    }
}
bool Window::restoreBackground(int theme,Color clear){
    p->ensureBuffer();
    if(p->bg.ctx&&p->bgTheme==theme&&p->bg.w==p->buffer.w&&p->bg.h==p->buffer.h&&p->bg.scale==p->buffer.scale&&p->buffer.copyFrom(p->bg))return true;
    fill({0,0,p->bridge.w,p->bridge.h},clear);return false;
}
void Window::cacheBackground(int theme){
    if(!p->buffer.ctx)return;
    if(!(p->bg.ctx&&p->bg.w==p->buffer.w&&p->bg.h==p->buffer.h&&p->bg.scale==p->buffer.scale))p->bg.create(p->buffer.w,p->buffer.h,p->buffer.scale);
    p->bgTheme=p->bg.copyFrom(p->buffer)?theme:-1;
}
void Window::fill(Rect r,Color c){
    if(!p->buffer.ctx||r.w<=0||r.h<=0)return;
    CGContextSetRGBFillColor(p->buffer.ctx,red(c),green(c),blue(c),1);CGContextFillRect(p->buffer.ctx,CGRectMake(r.x,r.y,r.w,r.h));
}
void Window::line(int x,int y,int x2,int y2,Color c,int t){
    auto ctx=p->buffer.ctx;if(!ctx)return;
    CGContextSetRGBStrokeColor(ctx,red(c),green(c),blue(c),1);CGContextSetLineWidth(ctx,std::max(1,t));CGContextSetLineCap(ctx,kCGLineCapRound);
    CGContextBeginPath(ctx);CGContextMoveToPoint(ctx,x+0.5,y+0.5);CGContextAddLineToPoint(ctx,x2+0.5,y2+0.5);CGContextStrokePath(ctx);
}
void Window::ellipse(Rect r,Color c,int t){
    auto ctx=p->buffer.ctx;if(!ctx||r.w<=0||r.h<=0)return;
    CGContextSaveGState(ctx);CGContextSetShouldAntialias(ctx,true);
    if(t){CGContextSetRGBStrokeColor(ctx,red(c),green(c),blue(c),1);CGContextSetLineWidth(ctx,t);CGContextStrokeEllipseInRect(ctx,CGRectInset(CGRectMake(r.x,r.y,r.w,r.h),t/2.0,t/2.0));}
    else{CGContextSetRGBFillColor(ctx,red(c),green(c),blue(c),1);CGContextFillEllipseInRect(ctx,CGRectMake(r.x,r.y,r.w,r.h));}
    CGContextRestoreGState(ctx);
}
void Window::text(int x,int y,const std::string& s,int px,Color c,bool bold){
    if(!p->buffer.ctx||s.empty())return;
    @autoreleasepool{
        NSDictionary* attrs=@{NSFontAttributeName:p->font(px,bold),
                              NSForegroundColorAttributeName:[NSColor colorWithSRGBRed:red(c) green:green(c) blue:blue(c) alpha:1]};
        [NSGraphicsContext saveGraphicsState];NSGraphicsContext.currentContext=p->buffer.gfx;
        CGContextSetShouldAntialias(p->buffer.ctx,true);
        [ns(s) drawAtPoint:NSMakePoint(x,y) withAttributes:attrs];
        CGContextSetShouldAntialias(p->buffer.ctx,false);
        [NSGraphicsContext restoreGraphicsState];
    }
}
int Window::textWidth(const std::string& s,int px,bool bold){
    @autoreleasepool{return static_cast<int>(std::ceil([ns(s) sizeWithAttributes:@{NSFontAttributeName:p->font(px,bold)}].width));}
}
}
