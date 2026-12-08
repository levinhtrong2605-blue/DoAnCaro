#include "avatar3d.hpp"
#include <cmath>

namespace caro::view3d {
namespace {
struct Grid {
    Rectangle box;
    float cell;
    void px(int x, int y, Color c) const {
        if (x < 0 || y < 0 || x > 15 || y > 15) return;
        DrawRectangleRec({box.x + x * cell, box.y + y * cell, cell + 0.5f, cell + 0.5f}, c);
    }
    void row(int y, int x0, int x1, Color c) const { for (int x = x0; x <= x1; ++x) px(x, y, c); }
};

void human(const Grid& g, bool isX, Mood mood, float t) {
    const Color skin{250, 212, 170, 255}, skinDark{222, 170, 128, 255}, ink{48, 32, 32, 255};
    const Color shirt = isX ? Color{214, 62, 54, 255} : Color{48, 112, 214, 255};
    // Áo + cổ.
    g.row(14, 3, 12, shirt); g.row(15, 2, 13, shirt); g.px(7, 14, skinDark); g.px(8, 14, skinDark);
    // Khuôn mặt.
    const int widths[10][2] = {{5, 10}, {4, 11}, {3, 12}, {3, 12}, {3, 12}, {3, 12}, {3, 12}, {3, 12}, {4, 11}, {5, 10}};
    for (int r = 0; r < 10; ++r) g.row(4 + r, widths[r][0], widths[r][1], skin);
    g.px(2, 8, skin); g.px(13, 8, skin); g.px(2, 9, skinDark); g.px(13, 9, skinDark);
    if (isX) { // tóc đỏ dựng
        const Color hair{222, 86, 40, 255}, hi{255, 140, 70, 255};
        g.px(4, 1, hair); g.px(7, 0, hair); g.px(10, 1, hair); g.px(12, 2, hair);
        g.row(2, 4, 5, hair); g.row(2, 7, 8, hair); g.row(2, 10, 11, hair);
        g.row(3, 3, 12, hair); g.row(4, 3, 12, hair); g.px(3, 5, hair); g.px(4, 5, hair); g.px(12, 5, hair); g.px(11, 5, hair);
        g.px(7, 1, hi); g.px(6, 3, hi); g.px(9, 3, hi);
    } else { // mũ lưỡi trai xanh
        const Color cap{36, 100, 210, 255}, capDark{24, 70, 160, 255};
        g.row(2, 5, 10, cap); g.row(3, 4, 11, cap); g.row(4, 3, 12, cap); g.row(5, 3, 14, capDark);
        g.px(7, 3, {255, 255, 255, 255}); g.px(8, 3, {255, 220, 80, 255});
        g.px(3, 6, {90, 60, 40, 255}); g.px(12, 6, {90, 60, 40, 255});
    }
    // Mắt (chớp mắt mỗi ~3.7 giây).
    const bool blink = std::fmod(t + (isX ? 0.0f : 1.3f), 3.7f) < 0.13f;
    int ey = 8, lx = 6, rx = 9;
    if (mood == Mood::Thinking) { ey = 7; lx = 7; rx = 10; }
    if (mood == Mood::Happy || mood == Mood::Smug) {
        g.px(lx - 1, ey + 1, ink); g.px(lx, ey, ink); g.px(lx + 1, ey + 1, ink);
        g.px(rx - 1, ey + 1, ink); g.px(rx, ey, ink); g.px(rx + 1, ey + 1, ink);
        g.px(4, 10, {255, 150, 150, 255}); g.px(11, 10, {255, 150, 150, 255});
    } else if (blink) {
        g.px(lx, ey + 1, ink); g.px(rx, ey + 1, ink);
    } else {
        g.px(lx, ey, ink); g.px(lx, ey + 1, ink); g.px(rx, ey, ink); g.px(rx, ey + 1, ink);
        if (mood == Mood::Surprised) { g.px(lx + 1, ey, ink); g.px(rx + 1, ey, ink); }
    }
    if (mood == Mood::Sad) { g.px(5, 6, ink); g.px(6, 7, ink); g.px(10, 6, ink); g.px(9, 7, ink); }
    // Miệng.
    switch (mood) {
    case Mood::Happy: g.px(6, 11, ink); g.row(12, 7, 8, ink); g.px(9, 11, ink); break;
    case Mood::Smug: g.row(11, 7, 9, ink); g.px(10, 10, ink); break;
    case Mood::Sad: g.px(6, 12, ink); g.row(11, 7, 8, ink); g.px(9, 12, ink); break;
    case Mood::Surprised: g.row(11, 7, 8, ink); g.row(12, 7, 8, ink); break;
    case Mood::Thinking: g.row(11, 8, 9, ink); break;
    default: g.row(11, 7, 8, ink); break;
    }
    if (mood == Mood::Sad) { // giọt nước mắt rơi
        const int drop = static_cast<int>(std::fmod(t * 4.0f, 4.0f));
        g.px(10, 9 + drop, {120, 190, 255, 255});
    }
    if (mood == Mood::Thinking) { // dấu "..." nhấp nháy
        const int n = static_cast<int>(std::fmod(t * 3.0f, 4.0f));
        for (int k = 0; k < n; ++k) g.px(12 + k, 1, {255, 255, 255, 255});
    }
}

void robot(const Grid& g, int level, Mood mood, float t) {
    const Color metal{176, 186, 202, 255}, edge{104, 114, 134, 255}, visor{18, 22, 34, 255};
    const Color eye = level == 0 ? Color{100, 240, 140, 255} : level == 1 ? Color{255, 210, 80, 255} : Color{255, 70, 60, 255};
    // Ăng-ten với đèn nháy theo độ khó (khó thì nháy nhanh).
    const float speed = level == 0 ? 1.5f : level == 1 ? 3.0f : 6.0f;
    const bool on = std::sin(t * speed) > -0.2f;
    g.px(7, 0, on ? eye : edge); g.px(8, 0, on ? eye : edge);
    g.px(7, 1, edge); g.px(8, 2, edge); g.px(7, 2, edge);
    if (level == 2) { g.px(3, 2, {200, 50, 50, 255}); g.px(12, 2, {200, 50, 50, 255}); g.px(4, 2, {150, 40, 40, 255}); g.px(11, 2, {150, 40, 40, 255}); }
    // Đầu.
    g.row(3, 3, 12, edge);
    for (int y = 4; y <= 13; ++y) { g.row(y, 3, 12, metal); g.px(2, y, edge); g.px(13, y, edge); }
    g.row(14, 3, 12, edge);
    g.row(7, 1, 1, edge); g.row(8, 0, 1, edge); g.row(9, 1, 1, edge);
    g.row(7, 14, 14, edge); g.row(8, 14, 15, edge); g.row(9, 14, 14, edge);
    g.px(4, 4, {230, 236, 245, 255}); g.px(5, 4, {230, 236, 245, 255});
    if (level == 1) { g.px(11, 12, {255, 210, 80, 255}); } // ốc vít vàng
    // Kính mắt.
    for (int y = 5; y <= 9; ++y) g.row(y, 4, 11, visor);
    const bool blink = std::fmod(t + level * 0.9f, 4.2f) < 0.12f;
    Mood m = mood;
    if (m == Mood::Neutral) m = level == 0 ? Mood::Happy : Mood::Neutral;
    if (m == Mood::Thinking) {
        const int x = 4 + static_cast<int>((std::sin(t * 5.0f) * 0.5f + 0.5f) * 6.0f);
        g.px(x, 7, eye); g.px(x + 1, 7, eye); g.px(x, 6, {eye.r, eye.g, eye.b, 120}); g.px(x + 1, 6, {eye.r, eye.g, eye.b, 120});
    } else if (blink) {
        g.row(7, 5, 6, eye); g.row(7, 9, 10, eye);
    } else if (m == Mood::Happy || m == Mood::Smug) {
        g.px(5, 7, eye); g.px(6, 6, eye); g.px(7, 7, eye); g.px(8, 7, eye); g.px(9, 6, eye); g.px(10, 7, eye);
    } else if (m == Mood::Sad) {
        g.px(7, 6, eye); g.px(6, 7, eye); g.px(5, 7, eye); g.px(8, 6, eye); g.px(9, 7, eye); g.px(10, 7, eye);
        g.px(12, 6 + static_cast<int>(std::fmod(t * 3.0f, 5.0f)), {120, 190, 255, 255});
    } else if (m == Mood::Surprised) {
        g.row(6, 5, 6, eye); g.row(7, 5, 6, eye); g.row(8, 5, 6, eye); g.row(6, 9, 10, eye); g.row(7, 9, 10, eye); g.row(8, 9, 10, eye);
    } else if (level == 2) { // giận dữ: mắt xếch vào trong
        g.px(5, 6, eye); g.px(6, 7, eye); g.px(7, 7, eye); g.px(10, 6, eye); g.px(9, 7, eye); g.px(8, 7, eye);
        g.px(6, 8, eye); g.px(9, 8, eye);
    } else {
        g.row(6, 5, 6, eye); g.row(7, 5, 6, eye); g.row(6, 9, 10, eye); g.row(7, 9, 10, eye);
    }
    // Miệng / loa.
    const Color grill{70, 78, 96, 255};
    switch (m) {
    case Mood::Smug: case Mood::Happy:
        g.px(5, 11, grill); g.row(12, 6, 9, grill); g.px(10, 11, grill); g.row(11, 6, 9, eye); break;
    case Mood::Sad: g.px(5, 12, grill); g.row(11, 6, 9, grill); g.px(10, 12, grill); break;
    case Mood::Surprised: g.row(11, 7, 8, grill); g.row(12, 7, 8, grill); break;
    default:
        for (int x = 5; x <= 10; ++x) g.px(x, 11 + (x % 2), grill);
        if (level == 2) g.row(12, 5, 10, {150, 40, 40, 255});
        break;
    }
}
} // namespace

void drawAvatar(Rectangle box, AvatarKind kind, Mood mood, float time, bool active) {
    const bool isRobot = kind == AvatarKind::AiEasy || kind == AvatarKind::AiMedium || kind == AvatarKind::AiHard;
    const Color bg = kind == AvatarKind::PlayerX ? Color{255, 226, 214, 255} : kind == AvatarKind::PlayerO ? Color{214, 232, 255, 255}
                   : kind == AvatarKind::AiEasy ? Color{40, 70, 56, 255} : kind == AvatarKind::AiMedium ? Color{70, 60, 34, 255} : Color{74, 30, 34, 255};
    if (active) {
        const float pulse = 0.5f + 0.5f * std::sin(time * 5.0f);
        DrawRectangleRounded({box.x - 4, box.y - 4, box.width + 8, box.height + 8}, 0.2f, 6, {255, 220, 110, static_cast<unsigned char>(120 + 120 * pulse)});
    }
    DrawRectangleRounded(box, 0.15f, 6, bg);
    Grid g{{box.x + box.width * 0.03f, box.y + box.height * 0.03f, box.width * 0.94f, box.height * 0.94f}, box.width * 0.94f / 16.0f};
    // Nhún nhẹ khi đang tới lượt.
    if (active) g.box.y -= std::fabs(std::sin(time * 4.0f)) * g.cell * 0.6f;
    if (isRobot) robot(g, kind == AvatarKind::AiEasy ? 0 : kind == AvatarKind::AiMedium ? 1 : 2, mood, time);
    else human(g, kind == AvatarKind::PlayerX, mood, time);
    if (!active) DrawRectangleRounded(box, 0.15f, 6, {0, 0, 0, 70});
}

} // namespace caro::view3d
