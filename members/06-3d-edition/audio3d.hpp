#pragma once
#include <vector>
#include "raylib.h"

// Âm thanh của bản 3D: toàn bộ được tổng hợp bằng code (sóng vuông, tam giác, nhiễu),
// không cần file âm thanh ngoài. Nhạc nền 8-bit được dựng thành WAV trong bộ nhớ rồi phát lặp.
namespace caro::view3d {

enum class Sfx { PlaceX, PlaceO, Click, Hover, Win, Lose, Draw, Warn, Undo, Firework };

class Audio {
public:
    bool sfxOn{true};
    bool musicOn{true};
    void init();
    void shutdown();
    void update();   // gọi mỗi khung hình để bơm dữ liệu nhạc nền
    void play(Sfx s, float pitch = 1.0f);
    bool ready() const { return ok; }
private:
    bool ok{false};
    Sound sounds[10]{};
    Music music{};
    bool musicLoaded{false};
    std::vector<unsigned char> musicWav; // phải sống lâu hơn music stream
};

} // namespace caro::view3d
