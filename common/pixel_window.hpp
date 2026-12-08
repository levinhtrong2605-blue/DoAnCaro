#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
namespace caro::pixel {
using Color=std::uint32_t; // 0xRRGGBB
struct Rect {int x{},y{},w{},h{}; bool contains(int a,int b) const {return a>=x&&b>=y&&a<x+w&&b<y+h;}};
enum class EventType {Click, Key, Close, Deactivate};
enum Key { Left=256,Right,Up,Down,Enter,Escape,Backspace,F11,Tab };
struct Event {EventType type; int x{},y{},key{};};
class Window {
    struct Impl; std::unique_ptr<Impl> p;
public:
    Window(int width,int height,const char* title); ~Window();
    Window(const Window&)=delete; Window& operator=(const Window&)=delete;
    bool valid() const; int width() const; int height() const; int mouseX() const; int mouseY() const;
    std::vector<Event> poll(); void fullscreen(); void bell();
    void begin(Color color); void present();
    // Cached static scene; invalidated automatically on client-size or theme change.
    bool restoreBackground(int theme,Color clear); void cacheBackground(int theme);
    void fill(Rect r,Color c); void line(int x,int y,int x2,int y2,Color c,int thickness=1);
    void ellipse(Rect r,Color c,int thickness=0); // filled when thickness=0
    void text(int x,int y,const std::string& s,int px,Color c,bool bold=false);
    int textWidth(const std::string& s,int px,bool bold=false);
};
}
