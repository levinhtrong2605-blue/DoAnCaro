#pragma once
// Phần dùng chung nội bộ giữa scene3d.cpp và world3d.cpp (không phải API công khai).
#include "scene3d.hpp"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace caro::view3d::detail {

constexpr float BOARD_TOP = 0.0f;
constexpr float GROUND_Y = -4.0f;
constexpr float WATER_Y = GROUND_Y - 0.62f;
constexpr float BOARD_MARGIN = 0.62f;  // lề gỗ quanh lưới (chỗ khắc toạ độ)

// "Ngoại hình" của từng chủ đề cho phần dựng hình: bầu trời, ánh sáng tuyến tính, sương mù, mây.
struct Look {
    Color zenith, horizon, below, fog;
    Vector3 sunVis;            // vị trí mặt trời/trăng hiển thị trên vòm trời
    Color sunColor, halo; float sunSize;
    Color light; float lightPower;
    Color skyAmb, groundAmb; float ambPower;
    Color cloudLit, cloudShade; float cloudCover, cloudSpeed;
    float exposure, fogDensity, stars, flare;
    bool night;
};
const Look& look(ThemeId id);

inline Vector3 lin(Color c, float k = 1.0f) {
    return {std::pow(c.r / 255.0f, 2.2f) * k, std::pow(c.g / 255.0f, 2.2f) * k, std::pow(c.b / 255.0f, 2.2f) * k};
}
inline Vector3 srgb(Color c) { return {c.r / 255.0f, c.g / 255.0f, c.b / 255.0f}; }
inline Color mixColor(Color a, Color b, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return {static_cast<unsigned char>(a.r + (b.r - a.r) * t), static_cast<unsigned char>(a.g + (b.g - a.g) * t),
            static_cast<unsigned char>(a.b + (b.b - a.b) * t), static_cast<unsigned char>(a.a + (b.a - a.a) * t)};
}
inline Color withAlpha(Color c, float a) { c.a = static_cast<unsigned char>(std::clamp(a, 0.0f, 1.0f) * 255); return c; }
inline Matrix trs(Vector3 pos, float yaw, Vector3 scale, Matrix extra = MatrixIdentity()) {
    return MatrixMultiply(MatrixMultiply(MatrixMultiply(MatrixScale(scale.x, scale.y, scale.z), extra), MatrixRotateY(yaw)),
                          MatrixTranslate(pos.x, pos.y, pos.z));
}

} // namespace caro::view3d::detail
