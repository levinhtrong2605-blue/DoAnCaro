// Thành viên 06 (bản 3D): cảnh quan theo chủ đề — địa hình, cây cối, đá, nước, sinh vật, bầu trời.
#include "procgen3d.hpp"
#include "scene3d.hpp"
#include "scene3d_detail.hpp"
#include "rlgl.h"
#include <algorithm>
#include <cmath>
#include <random>

namespace caro::view3d {
using namespace detail;
namespace g = gen;

namespace {
Texture2D uploadTex(Image img, bool mip) {
    Texture2D t = LoadTextureFromImage(img);
    UnloadImage(img);
    if (mip) {
        GenTextureMipmaps(&t);
        SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR);
        SetTextureFilter(t, TEXTURE_FILTER_ANISOTROPIC_16X);
    } else {
        SetTextureFilter(t, TEXTURE_FILTER_BILINEAR);
    }
    return t;
}
float smoothstep(float e0, float e1, float x) { return g::smooth01(e0, e1, x); }

// Nấm phát sáng: thân trắng ngà + mũ nấm màu ngọc (vertex color).
Mesh mushroomCluster(int seed) {
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> u(0, 1);
    g::MeshBuilder b;
    const int n = 3 + static_cast<int>(u(rng) * 3);
    for (int i = 0; i < n; ++i) {
        const float a = u(rng) * 6.28f, r = u(rng) * 0.35f, s = 0.6f + 0.6f * u(rng);
        const Vector3 o{std::cos(a) * r, 0, std::sin(a) * r};
        g::tube(b, {o, Vector3Add(o, {0.01f, 0.12f * s, 0}), Vector3Add(o, {0.0f, 0.24f * s, 0.01f})}, {0.035f * s, 0.03f * s, 0.028f * s}, 8,
                {236, 230, 206, 255}, 1.0f);
        const Color cap = u(rng) < 0.5f ? Color{90, 236, 226, 255} : Color{140, 210, 255, 255};
        g::tube(b, {Vector3Add(o, {0, 0.2f * s, 0}), Vector3Add(o, {0, 0.23f * s, 0}), Vector3Add(o, {0, 0.27f * s, 0}), Vector3Add(o, {0, 0.3f * s, 0})},
                {0.04f * s, 0.15f * s, 0.12f * s, 0.05f * s}, 14, cap, 1.0f, true);
    }
    return b.build();
}
// Bụi hoa dại / hoa nhiệt đới: cánh hoa phẳng hình sao trên cuống mảnh.
Mesh flowerPatch(int seed, const std::vector<Color>& palette, float size) {
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> u(0, 1);
    g::MeshBuilder b;
    const Color stem{70, 120, 50, 255};
    for (int i = 0; i < 22; ++i) {
        const float a = u(rng) * 6.28f, r = std::sqrt(u(rng)) * 1.3f;
        const Vector3 base{std::cos(a) * r, 0, std::sin(a) * r};
        const float h = (0.2f + 0.25f * u(rng)) * size;
        const Vector3 top = Vector3Add(base, {0.03f * (u(rng) - 0.5f), h, 0.03f * (u(rng) - 0.5f)});
        g::card(b, base, {0, 1, 0}, {std::cos(a), 0, std::sin(a)}, h, 0.025f * size, stem, {std::cos(a), 0.5f, std::sin(a)});
        const Color pc = palette[static_cast<std::size_t>(u(rng) * palette.size()) % palette.size()];
        const float pr = (0.06f + 0.04f * u(rng)) * size;
        const float rot = u(rng) * 6.28f;
        for (int p = 0; p < 5; ++p) {
            const float a0 = rot + p * 6.28f / 5, a1 = a0 + 0.45f, a2 = a0 - 0.45f;
            const Vector3 tip = Vector3Add(top, {std::cos(a0) * pr, pr * 0.25f, std::sin(a0) * pr});
            const Vector3 s1 = Vector3Add(top, {std::cos(a1) * pr * 0.45f, pr * 0.1f, std::sin(a1) * pr * 0.45f});
            const Vector3 s2 = Vector3Add(top, {std::cos(a2) * pr * 0.45f, pr * 0.1f, std::sin(a2) * pr * 0.45f});
            b.triangle(top, s1, tip, {0.5f, 0.5f}, {0.5f, 0.5f}, {0.5f, 0.5f}, pc, false, {0, 1, 0}, {0, 1, 0}, {0, 1, 0});
            b.triangle(top, tip, s2, {0.5f, 0.5f}, {0.5f, 0.5f}, {0.5f, 0.5f}, pc, false, {0, 1, 0}, {0, 1, 0}, {0, 1, 0});
        }
        g::tube(b, {Vector3Add(top, {0, -0.01f, 0}), Vector3Add(top, {0, pr * 0.25f, 0})}, {pr * 0.22f, pr * 0.12f}, 6, {255, 214, 80, 255}, 1.0f, true);
    }
    return b.build();
}
// Hàng rào gỗ: cọc + hai thanh ngang quanh một hình vuông.
Mesh fenceRing(float half, float spacing) {
    g::MeshBuilder b;
    const int n = static_cast<int>(half * 2 / spacing);
    for (int side = 0; side < 4; ++side)
        for (int i = 0; i < n; ++i) {
            const float t = -half + i * spacing;
            Vector3 p = side == 0 ? Vector3{t, 0, -half} : side == 1 ? Vector3{half, 0, t} : side == 2 ? Vector3{-t, 0, half} : Vector3{-half, 0, -t};
            g::tube(b, {p, Vector3Add(p, {0, 1.25f, 0}), Vector3Add(p, {0, 1.38f, 0})}, {0.13f, 0.12f, 0.06f}, 8, WHITE, 0.6f);
            Vector3 q = side == 0 ? Vector3{t + spacing, 0, -half} : side == 1 ? Vector3{half, 0, t + spacing} : side == 2 ? Vector3{-t - spacing, 0, half}
                                                                                                                : Vector3{-half, 0, -t - spacing};
            for (float y : {0.45f, 0.95f}) g::tube(b, {Vector3Add(p, {0, y, 0}), Vector3Add(q, {0, y, 0})}, {0.06f, 0.06f}, 6, WHITE, 0.5f);
        }
    return b.build();
}
// Sàn gỗ (hiên) có mép dày.
Mesh deckSlab(float half, float thick) {
    g::MeshBuilder b;
    const float t = half / 4.0f; // lặp texture mỗi 8 đơn vị
    b.quadN({-half, 0, -half}, {-half, 0, half}, {half, 0, half}, {half, 0, -half}, {0, 1, 0}, {0, 0}, {0, t}, {t, t}, {t, 0}, WHITE);
    const Vector3 n[4] = {{0, 0, -1}, {1, 0, 0}, {0, 0, 1}, {-1, 0, 0}};
    const Vector3 c[4] = {{-half, 0, -half}, {half, 0, -half}, {half, 0, half}, {-half, 0, half}};
    for (int s = 0; s < 4; ++s) {
        const Vector3 a = c[s], d = c[(s + 1) % 4];
        b.quadN(a, Vector3Add(a, {0, -thick, 0}), Vector3Add(d, {0, -thick, 0}), d, n[s], {0, 0}, {0, 0.05f}, {t, 0.05f}, {t, 0}, {200, 190, 180, 255});
    }
    return b.build();
}
} // namespace

int Scene::addMesh(Mesh m) {
    envMeshes.push_back(m);
    return static_cast<int>(envMeshes.size()) - 1;
}

void Scene::clearEnvironment() {
    for (auto& m : envMeshes) UnloadMesh(m);
    envMeshes.clear();
    props.clear();
    rockFoam.clear();
    fireflies.clear();
    flakes.clear();
    birds.clear();
    dolphins.clear();
    terrainMesh = deckMesh = gullBody = gullWingIn = gullWingOut = dolphinMesh = -1;
    if (tex[T_HEIGHT].id) { UnloadTexture(tex[T_HEIGHT]); tex[T_HEIGHT] = Texture2D{}; }
}

// ---------------------------------------------------------------- địa hình theo chủ đề
float Scene::groundHeight(float x, float z) const {
    const float r = std::sqrt(x * x + z * z);
    // Khu vực quanh bàn cờ phẳng; cảnh có hiên gỗ (Tuyết, Biển) giữ phẳng rộng hơn để mặt đất không xuyên qua sàn.
    const bool decked = current == ThemeId::Snow || current == ThemeId::Sea;
    const float m = decked ? smoothstep(18.5f, 34.0f, r) : smoothstep(13.0f, 30.0f, r);
    const float far = smoothstep(70.0f, 140.0f, r);
    switch (current) {
    case ThemeId::NightForest: {
        const float roll = (g::fbm2(x * 0.045f, z * 0.045f, 4, 11) - 0.45f) * 5.5f;
        const float bumps = (g::noise2(x * 0.35f, z * 0.35f, 12) - 0.5f) * 0.35f;
        return GROUND_Y + m * (roll + bumps) + far * 16.0f * g::fbm2(x * 0.018f, z * 0.018f, 4, 13);
    }
    case ThemeId::Dawn: {
        const float roll = (g::fbm2(x * 0.035f, z * 0.035f, 4, 21) - 0.42f) * 8.0f;
        return GROUND_Y + m * roll + far * 22.0f * g::fbm2(x * 0.012f, z * 0.012f, 4, 23);
    }
    case ThemeId::Snow: {
        const float roll = (g::fbm2(x * 0.04f, z * 0.04f, 5, 31) - 0.42f) * 8.5f;
        const float drift = 0.25f * std::sin(x * 0.4f + std::sin(z * 0.3f) * 2.0f) * m;
        const float ridge = 1.0f - std::fabs(g::fbm2(x * 0.01f, z * 0.01f, 5, 33) * 2.0f - 1.0f);
        return GROUND_Y + m * roll + drift + far * 38.0f * ridge * ridge;
    }
    case ThemeId::Sea:
    default: {
        // Bãi cát cong thoải ra phía trước (-z); đất liền phía sau có đồi xanh.
        const float s = z + 0.008f * x * x + 3.0f * std::sin(x * 0.07f);
        const float d = s + 24.0f;
        float h = WATER_Y + 0.13f * d;
        h = std::min(h, GROUND_Y - 0.08f + 0.18f * smoothstep(8.0f, 30.0f, d) * g::fbm2(x * 0.08f, z * 0.08f, 3, 41));
        h = std::max(h, WATER_Y - 7.5f + 1.5f * g::fbm2(x * 0.03f, z * 0.03f, 3, 42));
        h += 0.04f * std::sin(x * 1.7f + z * 0.6f) * smoothstep(-1.0f, 3.0f, d); // gợn cát
        h += smoothstep(40.0f, 110.0f, z) * 14.0f * g::fbm2(x * 0.02f, z * 0.02f, 4, 43);
        return std::min(h, GROUND_Y - 0.12f) * (1.0f - m) + h * m;
    }
    }
}

void Scene::buildEnvironment() {
    clearEnvironment();
    std::mt19937 rng(1234u + static_cast<unsigned>(current) * 77u);
    auto uni = [&](float a, float b) { return std::uniform_real_distribution<float>(a, b)(rng); };
    const int ci = static_cast<int>(current);
    const bool night = current == ThemeId::NightForest, dawn = current == ThemeId::Dawn, snow = current == ThemeId::Snow, sea = current == ThemeId::Sea;

    // Texture mặt đất (sinh một lần cho mỗi chủ đề, giữ lại khi đổi qua lại).
    if (!groundCache[ci].id) groundCache[ci] = uploadTex(g::groundImage(1024, night ? 0 : dawn ? 1 : snow ? 2 : 3), true);
    tex[T_GROUND] = groundCache[ci];

    terrainExtent = 320.0f;
    auto H = [this](float x, float z) { return groundHeight(x, z); };
    auto C = [&](float x, float z, float h) -> Color {
        const float n = g::fbm2(x * 0.06f, z * 0.06f, 3, 77);
        if (night) return mixColor({150, 160, 140, 255}, {220, 230, 205, 255}, n);
        if (dawn) return mixColor({190, 210, 150, 255}, {255, 236, 170, 255}, smoothstep(0.35f, 0.7f, n));
        if (snow) return mixColor({214, 226, 250, 255}, {255, 255, 255, 255}, smoothstep(GROUND_Y - 1.5f, GROUND_Y + 1.5f, h) * 0.6f + n * 0.4f);
        // Biển: cát ướt sẫm màu sát mép nước, cát khô sáng phía trong.
        Color c = mixColor({150, 128, 96, 255}, {255, 248, 236, 255}, smoothstep(WATER_Y - 0.1f, WATER_Y + 0.55f, h));
        return mixColor(c, {170, 200, 120, 255}, smoothstep(30.0f, 60.0f, z) * 0.7f);
    };
    terrainMesh = addMesh(g::terrain(terrainExtent, 200, H, C, 7.0f));

    shadowCenter = {0, -2.0f, 0};
    shadowRange = 27.0f;

    // Đặt vật trang trí tại (x,z) trên mặt đất.
    auto at = [&](float x, float z, float sink = 0.1f) { return Vector3{x, groundHeight(x, z) - sink, z}; };
    auto ringPos = [&](float rMin, float rMax, float& x, float& z) {
        const float a = uni(0, 2 * PI), r = std::sqrt(uni(rMin * rMin, rMax * rMax));
        x = std::cos(a) * r; z = std::sin(a) * r;
    };
    Mat matte; matte.spec = 0.03f; matte.shininess = 8.0f; matte.fresnel = 0.02f;
    Mat leaves = matte; leaves.sss = 0.6f; leaves.cutoff = 0.45f; leaves.spec = 0.05f; leaves.shininess = 14.0f;
    Mat bark = matte;
    Mat stone = matte; stone.spec = 0.06f; stone.shininess = 14.0f;
    Mat wood; wood.spec = 0.18f; wood.shininess = 28.0f; wood.fresnel = 0.04f;
    if (snow) {
        for (Mat* m : {&leaves, &bark, &stone, &wood}) { m->cover = 1.0f; m->coverColor = {246, 249, 255, 255}; }
        leaves.cover = 0.8f;
        bark.cover = 0.15f;
        stone.sparkle = 0.6f;
    }
    if (night) { stone.cover = 0.5f; stone.coverColor = {52, 84, 44, 255}; } // đá phủ rêu

    // ---- Thông nhiều tầng cành lá kim (Đêm rừng, Bình minh, Tuyết).
    if (!sea) {
        int pineCrown[4], pineTrunk[4];
        for (int v = 0; v < 4; ++v) {
            pineCrown[v] = addMesh(g::pine(100 + v * 7 + ci * 31, 11.0f + v * 0.8f, 3.1f + v * 0.25f));
            pineTrunk[v] = addMesh(g::pineTrunk(200 + v, 11.0f + v * 0.8f, 0.42f));
        }
        const int count = night ? 95 : dawn ? 30 : 90;
        const Color needle = night ? Color{120, 170, 140, 255} : snow ? Color{110, 160, 130, 255} : Color{150, 190, 130, 255};
        for (int i = 0; i < count; ++i) {
            float x, z;
            ringPos(i < 14 ? 19.0f : 26.0f, i < 14 ? 26.0f : 95.0f, x, z);
            if (i < 14 && z > 8.0f && std::fabs(x) < 20.0f) z = -z; // không che camera mặc định
            const int v = i % 4;
            const float s = uni(0.75f, 1.35f), yaw = uni(0, 6.28f), ph = uni(0, 6.28f);
            const Vector3 p = at(x, z, 0.2f);
            const bool near = std::sqrt(x * x + z * z) < 40.0f;
            props.push_back({pineTrunk[v], T_BARK, bark, p, yaw, {s, s, s}, {255, 255, 255, 255}, 0.012f, ph, near});
            const unsigned char k = static_cast<unsigned char>(uni(200, 255));
            props.push_back({pineCrown[v], T_PINE, leaves, p, yaw, {s, s, s}, {static_cast<unsigned char>(needle.r * k / 255), static_cast<unsigned char>(needle.g * k / 255),
                                                                         static_cast<unsigned char>(needle.b * k / 255), 255}, 0.02f, ph, near});
        }
    }
    // ---- Cây lá rộng mùa thu (Bình minh).
    if (dawn) {
        int crowns[4], trunks[4];
        const std::vector<Color> tints[4] = {{{232, 120, 48, 255}, {240, 176, 64, 255}, {204, 84, 44, 255}},
                                             {{246, 190, 70, 255}, {226, 150, 52, 255}, {150, 150, 64, 255}},
                                             {{128, 148, 62, 255}, {170, 168, 70, 255}, {226, 160, 60, 255}},
                                             {{214, 96, 52, 255}, {240, 140, 60, 255}, {250, 200, 90, 255}}};
        for (int v = 0; v < 4; ++v) {
            crowns[v] = addMesh(g::broadleafCrown(300 + v * 13, 8.5f + v * 0.6f, 3.4f + v * 0.3f, tints[v]));
            trunks[v] = addMesh(g::broadleafTrunk(400 + v, 8.5f + v * 0.6f));
        }
        for (int i = 0; i < 60; ++i) {
            float x, z;
            ringPos(i < 12 ? 19.0f : 26.0f, i < 12 ? 26.0f : 95.0f, x, z);
            if (i < 12 && z > 8.0f && std::fabs(x) < 20.0f) z = -z;
            const int v = i % 4;
            const float s = uni(0.8f, 1.3f), yaw = uni(0, 6.28f), ph = uni(0, 6.28f);
            const Vector3 p = at(x, z, 0.2f);
            const bool near = std::sqrt(x * x + z * z) < 40.0f;
            props.push_back({trunks[v], T_BARK, bark, p, yaw, {s, s, s}, {255, 240, 230, 255}, 0.01f, ph, near});
            props.push_back({crowns[v], T_LEAF, leaves, p, yaw, {s, s, s}, WHITE, 0.025f, ph, near});
        }
    }
    // ---- Đá / tảng đá.
    {
        int rockM[4];
        for (int v = 0; v < 4; ++v) rockM[v] = addMesh(g::rock(500 + v * 3 + ci, sea ? 0.55f : 0.4f));
        const Color rockTint = dawn ? Color{232, 196, 164, 255} : night ? Color{150, 150, 160, 255} : snow ? Color{170, 172, 180, 255} : Color{176, 164, 150, 255};
        const int count = sea ? 0 : 26;
        for (int i = 0; i < count; ++i) {
            float x, z;
            ringPos(13.0f, 55.0f, x, z);
            if (std::sqrt(x * x + z * z) < 21.0f && z > 6.0f && std::fabs(x) < 14.0f) continue;
            const float s = uni(0.5f, 1.8f);
            props.push_back({rockM[i % 4], T_ROCK, stone, at(x, z, s * 0.25f), uni(0, 6.28f), {s * uni(1.0f, 1.6f), s, s * uni(0.9f, 1.4f)}, rockTint, 0, 0, true});
        }
        if (sea) {
            // Ghềnh đá nứt gồ ghề ven mép nước (một phần ngập nước) + bọt sóng quanh chân đá.
            const float spots[][2] = {{-26.0f, 0.0f}, {-13.0f, 1.0f}, {19.0f, -0.5f}, {33.0f, 0.5f}};
            for (auto& sp : spots) {
                const float x0 = sp[0];
                const float zShore = -24.0f - 0.008f * x0 * x0 - 3.0f * std::sin(x0 * 0.07f) + sp[1];
                const int n = 3 + static_cast<int>(uni(0, 3));
                for (int k = 0; k < n; ++k) {
                    const float x = x0 + uni(-2.5f, 2.5f), z = zShore + uni(-3.0f, 1.0f);
                    const float s = uni(0.8f, 2.0f);
                    props.push_back({rockM[k % 4], T_ROCK, stone, {x, WATER_Y - 0.35f + s * 0.25f, z}, uni(0, 6.28f), {s * 1.3f, s, s * 1.1f},
                                     rockTint, 0, 0, true});
                    if (rockFoam.size() < 12) rockFoam.push_back({x, z, s * 1.05f, 0});
                }
            }
        }
    }
    // ---- Dương xỉ / bụi cỏ quanh gốc cây.
    if (!snow) {
        int fernM[3];
        const Color fernTint = night ? Color{70, 130, 74, 255} : dawn ? Color{150, 170, 70, 255} : Color{70, 160, 70, 255};
        for (int v = 0; v < 3; ++v) fernM[v] = addMesh(g::fernBush(600 + v, 9 + v * 2, 1.1f + v * 0.25f, fernTint));
        const int count = sea ? 14 : 46;
        Mat fern = leaves; fern.cutoff = 0.4f; fern.cover = 0.0f;
        for (int i = 0; i < count; ++i) {
            float x, z;
            ringPos(sea ? 15.0f : 12.5f, sea ? 30.0f : 34.0f, x, z);
            if (sea && groundHeight(x, z) < WATER_Y + 0.4f) continue;
            const float s = uni(0.8f, 1.6f);
            props.push_back({fernM[i % 3], T_FERN, fern, at(x, z, 0.05f), uni(0, 6.28f), {s, s, s}, WHITE, 0.03f, uni(0, 6.28f), true});
        }
    }
    // ---- Hoa dại (Bình minh) / hoa nhiệt đới (Biển).
    if (dawn || sea) {
        const std::vector<Color> pal = dawn ? std::vector<Color>{{170, 120, 230, 255}, {255, 230, 90, 255}, {250, 250, 245, 255}, {255, 140, 170, 255}}
                                            : std::vector<Color>{{240, 40, 70, 255}, {255, 110, 150, 255}, {255, 170, 40, 255}, {255, 245, 245, 255}};
        int fm[2] = {addMesh(flowerPatch(700, pal, sea ? 1.6f : 1.0f)), addMesh(flowerPatch(701, pal, sea ? 1.6f : 1.0f))};
        Mat petal = matte; petal.sss = 0.35f;
        const int count = dawn ? 34 : 10;
        for (int i = 0; i < count; ++i) {
            float x, z;
            ringPos(13.0f, 36.0f, x, z);
            if (sea && groundHeight(x, z) < WATER_Y + 0.6f) continue;
            props.push_back({fm[i % 2], T_WHITE, petal, at(x, z, 0.0f), uni(0, 6.28f), {1, 1, 1}, WHITE, 0.02f, uni(0, 6.28f), false});
        }
    }
    // ---- Nấm phát sáng (Đêm rừng).
    if (night) {
        int mm[2] = {addMesh(mushroomCluster(800)), addMesh(mushroomCluster(801))};
        Mat glow = matte; glow.emissive = 0.18f;
        for (int i = 0; i < 16; ++i) {
            float x, z;
            ringPos(12.0f, 24.0f, x, z);
            const float s = uni(1.2f, 2.0f);
            props.push_back({mm[i % 2], T_WHITE, glow, at(x, z, 0.0f), uni(0, 6.28f), {s, s, s}, WHITE, 0, 0, false});
        }
    }
    // ---- Hiên gỗ: Biển (sàn ven bãi cát) và Tuyết (hiên có rào gỗ).
    if (sea || snow) {
        const float half = sea ? 12.5f : 12.0f;
        deckMesh = addMesh(deckSlab(half, 0.45f));
        Mat deckMat = wood; deckMat.cover = snow ? 0.0f : 0.0f;
        props.push_back({deckMesh, T_DECK, deckMat, {0, GROUND_Y + 0.02f, 0}, 0, {1, 1, 1}, {226, 214, 204, 255}, 0, 0, true});
        const int post = addMesh(g::lathe({{-2.5f, 0.24f}, {0.4f, 0.24f}, {0.5f, 0.2f}}, 12, WHITE));
        for (int i = -2; i <= 2; ++i)
            for (int s = 0; s < 4; ++s) {
                const float t = i * half / 2.2f;
                const Vector3 p = s == 0 ? Vector3{t, 0, -half} : s == 1 ? Vector3{t, 0, half} : s == 2 ? Vector3{-half, 0, t} : Vector3{half, 0, t};
                props.push_back({post, T_DARKWOOD, wood, {p.x, GROUND_Y - 0.4f, p.z}, 0, {1, 1, 1}, {200, 190, 180, 255}, 0, 0, true});
            }
        if (snow) {
            const int fence = addMesh(fenceRing(half + 0.2f, 2.4f));
            props.push_back({fence, T_DARKWOOD, wood, {0, GROUND_Y + 0.02f, 0}, 0, {1, 1, 1}, {214, 200, 190, 255}, 0, 0, true});
        }
    }
    // ---- Cây dừa thân cong + tàu lá lông chim, trái dừa, sao biển (Biển).
    if (sea) {
        const float spots[][3] = {{-15.0f, -9.0f, 1.0f}, {16.5f, -12.0f, 1.1f}, {-17.5f, 7.0f, 0.95f}, {18.0f, 5.0f, 1.05f},
                                  {-32.0f, -6.0f, 1.2f}, {36.0f, -2.0f, 1.15f}, {-26.0f, 22.0f, 1.0f}, {28.0f, 24.0f, 1.2f},
                                  {-45.0f, 10.0f, 1.25f}, {48.0f, 14.0f, 1.1f}};
        Mat frond = leaves; frond.cutoff = 0.42f; frond.sss = 0.7f;
        Mat palmBark = bark;
        const int coconut = addMesh(GenMeshSphere(0.26f, 10, 12));
        int k = 0;
        for (auto& sp : spots) {
            Vector3 top;
            const int trunk = addMesh(g::palmTrunk(900 + k, 9.5f + (k % 3) * 1.2f, top));
            const int crown = addMesh(g::palmCrown(950 + k, 16 + (k % 3), 4.6f + 0.3f * (k % 2)));
            const float yaw = std::atan2(-sp[0], -sp[1]) + PI / 2 + uni(-0.5f, 0.5f); // thân nghiêng ra phía ngoài
            const Vector3 base = at(sp[0], sp[1], 0.2f);
            const float s = sp[2];
            const bool near = std::sqrt(sp[0] * sp[0] + sp[1] * sp[1]) < 35.0f;
            props.push_back({trunk, T_PALMBARK, palmBark, base, yaw, {s, s, s}, WHITE, 0.012f, k * 1.3f, near});
            // Tán lá đặt tại ngọn thân (đã xoay theo yaw thân).
            const Vector3 topW = Vector3Add(base, Vector3Scale(Vector3RotateByAxisAngle(top, {0, 1, 0}, yaw), s));
            props.push_back({crown, T_FROND, frond, topW, uni(0, 6.28f), {s, s, s}, WHITE, 0.03f, k * 1.3f, near});
            for (int c = 0; c < 3; ++c) {
                const float a = c * 2.1f + k;
                props.push_back({coconut, T_WHITE, stone, Vector3Add(topW, {std::cos(a) * 0.3f * s, -0.35f * s, std::sin(a) * 0.3f * s}), 0, {s, s, s},
                                 {110, 78, 40, 255}, 0.012f, k * 1.3f, false});
            }
            ++k;
        }
        for (int i = 0; i < 4; ++i) props.push_back({coconut, T_WHITE, stone, at(uni(-12, 12), -15.0f - uni(0, 4), -0.18f), 0, {1, 1, 1}, {110, 78, 40, 255}, 0, 0, true});
        const int star = addMesh(g::starfish());
        const Color starC[] = {{240, 110, 60, 255}, {230, 70, 80, 255}, {255, 160, 70, 255}};
        for (int i = 0; i < 7; ++i) {
            const float x = uni(-28, 28);
            const float zShore = -24.0f - 0.008f * x * x - 3.0f * std::sin(x * 0.07f);
            const float z = zShore + uni(1.5f, 6.0f);
            props.push_back({star, T_WHITE, matte, at(x, z, -0.02f), uni(0, 6.28f), {0.9f, 0.9f, 0.9f}, starC[i % 3], 0, 0, false});
        }
        // Hải âu cánh cong chữ M + cá heo nhảy vòng cung.
        gullBody = addMesh(g::birdBody());
        gullWingIn = addMesh(g::birdWing(false));
        gullWingOut = addMesh(g::birdWing(true));
        for (int i = 0; i < 6; ++i) birds.push_back({uni(16, 34), uni(9, 16), uni(0, 6.28f), uni(0.12f, 0.22f), uni(0, 6.28f), {uni(-10, 10), 0, uni(-30, -12)}});
        dolphinMesh = addMesh(g::dolphin());
        dolphins.push_back({{-18.0f, 0, -62.0f}, 1.2f, 7.0f, 0.0f, 16.0f, -10.0f});
        dolphins.push_back({{14.0f, 0, -74.0f}, -1.9f, 8.5f, 3.1f, 18.0f, -10.0f});
        // Bản đồ độ cao cho shader nước (độ sâu -> màu nước, bọt sóng).
        const int N = 256;
        heightMin = WATER_Y - 8.0f;
        heightMax = WATER_Y + 1.0f;
        Image img = GenImageColor(N, N, BLACK);
        auto* px = static_cast<Color*>(img.data);
        for (int j = 0; j < N; ++j)
            for (int i = 0; i < N; ++i) {
                const float x = ((i + 0.5f) / N - 0.5f) * terrainExtent, z = ((j + 0.5f) / N - 0.5f) * terrainExtent;
                const float h = std::clamp((groundHeight(x, z) - heightMin) / (heightMax - heightMin), 0.0f, 1.0f);
                const unsigned char v = static_cast<unsigned char>(h * 255);
                px[j * N + i] = {v, v, v, 255};
            }
        tex[T_HEIGHT] = uploadTex(img, false);
        SetTextureWrap(tex[T_HEIGHT], TEXTURE_WRAP_CLAMP);
    }
    if (dawn) {
        gullBody = addMesh(g::birdBody());
        gullWingIn = addMesh(g::birdWing(false));
        gullWingOut = addMesh(g::birdWing(true));
        // Đàn chim bay hình chữ V ngang bầu trời bình minh.
        for (int i = 0; i < 9; ++i) {
            const float row = static_cast<float>((i + 1) / 2), side = (i % 2) ? 1.0f : -1.0f;
            birds.push_back({60.0f, 20.0f - row * 0.4f, 0.0f, 0.05f, row * 1.6f * side, {row * 1.4f, 0, 0}});
        }
    }

    // ---- Hiệu ứng sống động: đom đóm nhiều tầng sâu / phấn hoa / tuyết rơi nhiều lớp.
    if (night || dawn) {
        const int n = night ? 110 : 40;
        for (int i = 0; i < n; ++i) {
            const float layer = i < n / 3 ? 0.0f : i < 2 * n / 3 ? 1.0f : 2.0f;
            float x, z;
            ringPos(layer == 0 ? 9.0f : layer == 1 ? 16.0f : 30.0f, layer == 0 ? 16.0f : layer == 1 ? 30.0f : 60.0f, x, z);
            const float gy = groundHeight(x, z);
            fireflies.push_back({{x, 0, z}, uni(1.0f, 3.0f), uni(0, 6.28f), uni(0.2f, 0.6f), gy + uni(0.6f, 4.5f), layer == 0 ? uni(0.9f, 1.4f) : layer == 1 ? uni(0.6f, 0.9f) : uni(0.8f, 1.2f)});
        }
    }
    if (snow) {
        for (int i = 0; i < 1500; ++i) {
            const int layer = i % 3;
            const float ext = layer == 0 ? 16.0f : layer == 1 ? 45.0f : 95.0f;
            flakes.push_back({{uni(-ext, ext), uni(-4, 28), uni(-ext, ext)}, uni(1.0f, 2.2f) * (layer == 0 ? 1.3f : 1.0f), uni(0, 6.28f),
                              layer == 0 ? uni(0.1f, 0.17f) : layer == 1 ? uni(0.17f, 0.26f) : uni(0.35f, 0.55f)});
        }
    }
}

// ---------------------------------------------------------------- cập nhật
void Scene::updateWorld(float dt) {
    for (auto& f : flakes) {
        f.pos.y -= f.speed * dt;
        f.pos.x += (0.9f + std::sin(time * 0.6f + f.phase) * 0.6f) * dt;
        f.pos.z += std::cos(time * 0.5f + f.phase * 1.3f) * 0.3f * dt;
        if (f.pos.y < GROUND_Y - 0.5f) f.pos.y = 28.0f;
        if (f.pos.x > 95.0f) f.pos.x -= 190.0f;
    }
    for (auto& d : dolphins) {
        const float cyc = std::fmod(time + d.phase, d.period) / d.period;
        const float u = cyc / 0.4f;
        const float y = u <= 1.0f ? WATER_Y - 0.9f + 3.3f * std::sin(PI * u) : WATER_Y - 3.0f;
        if ((d.prevY < WATER_Y) != (y < WATER_Y) && u <= 1.0f) {
            const Vector3 dir{std::sin(d.heading), 0, std::cos(d.heading)};
            const Vector3 p = Vector3Add(d.start, Vector3Scale(dir, u * d.length - d.length / 2));
            static std::mt19937 rng(11);
            std::uniform_real_distribution<float> r(-1.0f, 1.0f);
            for (int k = 0; k < 40; ++k)
                particles.push_back({{p.x + r(rng) * 0.5f, WATER_Y + 0.1f, p.z + r(rng) * 0.5f}, {r(rng) * 1.6f, 2.5f + 2.0f * std::fabs(r(rng)), r(rng) * 1.6f},
                                     {245, 250, 255, 255}, 0.9f, 0.9f, 0.35f, -7.0f, 1.0f, 0, 3});
        }
        d.prevY = y;
    }
}

// ---------------------------------------------------------------- vẽ
void Scene::drawSkyDome(const Camera3D& cam) {
    const Look& lk = look(current);
    auto set3 = [&](const char* n, Vector3 v) { SetShaderValue(sky, GetShaderLocation(sky, n), &v, SHADER_UNIFORM_VEC3); };
    auto set1 = [&](const char* n, float v) { SetShaderValue(sky, GetShaderLocation(sky, n), &v, SHADER_UNIFORM_FLOAT); };
    set3("zenith", lin(lk.zenith));
    set3("horizon", lin(lk.horizon));
    set3("below", lin(lk.below));
    set3("fogColor", lin(lk.fog));
    set3("sunDir", lk.sunVis);
    set3("sunColor", lin(lk.sunColor));
    set3("haloColor", lin(lk.halo));
    set3("cloudLit", lin(lk.cloudLit));
    set3("cloudShade", lin(lk.cloudShade));
    set1("sunSize", lk.sunSize);
    set1("starAmount", lk.stars);
    set1("time", time);
    set1("exposure", lk.exposure);
    set1("cloudCover", lk.cloudCover);
    set1("cloudSpeed", lk.cloudSpeed);
    const int nightFlag = lk.night ? 1 : 0;
    SetShaderValue(sky, GetShaderLocation(sky, "night"), &nightFlag, SHADER_UNIFORM_INT);
    rlDrawRenderBatchActive();
    rlDisableDepthMask();
    rlDisableDepthTest();
    material.shader = sky;
    material.maps[MATERIAL_MAP_DIFFUSE].texture = tex[T_WHITE];
    material.maps[MATERIAL_MAP_DIFFUSE].color = WHITE;
    DrawMesh(skyDome, material, trs(cam.position, 0, {420, 420, 420}));
    rlEnableDepthTest();
    rlEnableDepthMask();
}

void Scene::drawWorld(const Camera3D& cam, bool depthOnly) {
    const bool snow = current == ThemeId::Snow;
    if (!depthOnly && terrainMesh >= 0) {
        Mat ground; ground.spec = snow ? 0.12f : 0.03f; ground.shininess = snow ? 18.0f : 8.0f; ground.fresnel = snow ? 0.08f : 0.02f;
        ground.sparkle = snow ? 1.0f : 0.0f;
        drawMesh(envMeshes[terrainMesh], tex[T_GROUND], ground, MatrixIdentity(), WHITE);
    }
    const float maxDist = 150.0f;
    for (const auto& p : props) {
        if (depthOnly) {
            if (!p.caster) continue;
            if (std::fabs(p.pos.x) > shadowRange + 14.0f || std::fabs(p.pos.z) > shadowRange + 14.0f) continue;
        } else if (Vector3DistanceSqr(p.pos, cam.position) > maxDist * maxDist) {
            continue;
        }
        Matrix extra = MatrixIdentity();
        if (p.sway > 0.0f) {
            const float a = p.sway * (std::sin(time * 1.1f + p.phase) + 0.35f * std::sin(time * 2.3f + p.phase * 1.7f));
            extra = MatrixRotate({std::cos(p.phase), 0, std::sin(p.phase)}, a);
        }
        drawMesh(envMeshes[p.mesh], tex[p.tex], p.mat, trs(p.pos, p.yaw, p.scale, extra), p.tint);
    }
}

void Scene::drawCreatures(bool depthOnly) {
    if (depthOnly) return;
    // Chim / hải âu: thân + cánh trong + cánh ngoài gập chữ M.
    if (gullBody >= 0) {
        const bool sea = current == ThemeId::Sea;
        Mat feather; feather.spec = 0.05f; feather.shininess = 10.0f; feather.sss = 0.2f;
        const Color body = sea ? Color{246, 246, 244, 255} : Color{46, 36, 44, 255};
        const Color wingTip = sea ? Color{70, 76, 86, 255} : Color{40, 30, 38, 255};
        for (const auto& b : birds) {
            Vector3 pos;
            float heading, bank = 0.0f;
            if (sea) {
                const float a = time * b.speed + b.phase;
                pos = {b.center.x + std::cos(a) * b.radius, b.height + std::sin(time * 0.7f + b.phase), b.center.z + std::sin(a) * b.radius};
                heading = -a; // tiếp tuyến vòng bay
                bank = 0.35f;
            } else {
                const float span = 220.0f;
                const float x = std::fmod(time * 4.5f + b.offset * 0.0f + 110.0f, span) - span / 2;
                pos = {x - b.center.x, b.height, -70.0f + b.offset};
                heading = PI / 2;
            }
            const float flap = std::sin(time * (sea ? 5.0f : 7.5f) + b.phase * 3.0f + b.offset);
            const float inner = 0.25f + 0.45f * flap, outer = -0.55f - 0.35f * flap;
            const Matrix root = MatrixMultiply(MatrixMultiply(MatrixRotateZ(bank), MatrixRotateY(heading)), MatrixTranslate(pos.x, pos.y, pos.z));
            const float S = sea ? 1.5f : 1.3f;
            const Matrix scale = MatrixScale(S, S, S);
            drawMesh(envMeshes[gullBody], tex[T_WHITE], feather, MatrixMultiply(scale, root), body);
            for (int side = -1; side <= 1; side += 2) {
                const Matrix mirror = MatrixScale(static_cast<float>(side), 1, 1);
                const Matrix innerM = MatrixMultiply(MatrixRotateZ(inner), mirror);
                drawMesh(envMeshes[gullWingIn], tex[T_WHITE], feather, MatrixMultiply(MatrixMultiply(scale, innerM), root), body);
                const Matrix outerM = MatrixMultiply(MatrixMultiply(MatrixRotateZ(outer), MatrixTranslate(0.55f, 0, 0)), innerM);
                drawMesh(envMeshes[gullWingOut], tex[T_WHITE], feather, MatrixMultiply(MatrixMultiply(scale, outerM), root), wingTip);
            }
        }
    }
    // Cá heo nhảy vòng cung.
    if (dolphinMesh >= 0) {
        Mat skin; skin.spec = 0.7f; skin.shininess = 60.0f; skin.fresnel = 0.25f;
        for (const auto& d : dolphins) {
            const float cyc = std::fmod(time + d.phase, d.period) / d.period;
            const float u = cyc / 0.4f;
            if (u > 1.0f) continue;
            const Vector3 dir{std::sin(d.heading), 0, std::cos(d.heading)};
            Vector3 p = Vector3Add(d.start, Vector3Scale(dir, u * d.length - d.length / 2));
            p.y = WATER_Y - 0.9f + 3.3f * std::sin(PI * u);
            const float slope = 3.3f * PI * std::cos(PI * u) / d.length;
            const float pitch = std::atan(slope);
            const Matrix m = MatrixMultiply(MatrixMultiply(MatrixMultiply(MatrixScale(1.5f, 1.5f, 1.5f), MatrixRotateX(-pitch)), MatrixRotateY(d.heading)),
                                            MatrixTranslate(p.x, p.y, p.z));
            drawMesh(envMeshes[dolphinMesh], tex[T_WHITE], skin, m, WHITE);
        }
    }
}

void Scene::drawWater(const Camera3D& cam) {
    if (current != ThemeId::Sea || !tex[T_HEIGHT].id) return;
    const Look& lk = look(current);
    const Theme& th = theme(current);
    auto set3 = [&](const char* n, Vector3 v) { SetShaderValue(water, GetShaderLocation(water, n), &v, SHADER_UNIFORM_VEC3); };
    auto set1 = [&](const char* n, float v) { SetShaderValue(water, GetShaderLocation(water, n), &v, SHADER_UNIFORM_FLOAT); };
    const float info[4] = {terrainExtent, heightMin, heightMax, WATER_Y};
    SetShaderValue(water, GetShaderLocation(water, "heightInfo"), info, SHADER_UNIFORM_VEC4);
    set3("viewPos", cam.position);
    set3("lightDir", Vector3Normalize(th.lightDir));
    set3("lightColor", lin(lk.light, lk.lightPower * 0.75f));
    set3("skyZenith", srgb(lk.zenith));
    set3("skyHorizon", srgb(lk.horizon));
    set3("sandColor", srgb({232, 206, 150, 255}));
    set3("fogColor", lin(lk.fog));
    set1("fogDensity", lk.fogDensity);
    set1("exposure", lk.exposure);
    set1("time", time);
    const int rc = static_cast<int>(rockFoam.size());
    if (rc > 0) SetShaderValueV(water, GetShaderLocation(water, "rocks"), rockFoam.data(), SHADER_UNIFORM_VEC4, rc);
    SetShaderValue(water, GetShaderLocation(water, "rockCount"), &rc, SHADER_UNIFORM_INT);
    rlDrawRenderBatchActive();
    material.shader = water;
    material.maps[MATERIAL_MAP_DIFFUSE].texture = tex[T_HEIGHT];
    material.maps[MATERIAL_MAP_DIFFUSE].color = WHITE;
    DrawMesh(waterMesh, material, MatrixTranslate(0, WATER_Y, 0));
}

void Scene::drawAmbient(const Camera3D& cam) {
    rlDrawRenderBatchActive();
    rlDisableDepthMask();
    const bool night = current == ThemeId::NightForest;
    BeginBlendMode(BLEND_ADDITIVE);
    // Đom đóm (đêm) / hạt phấn bay trong nắng (bình minh): ba tầng sâu, gần to mềm như bokeh.
    for (const auto& f : fireflies) {
        const float t = time * f.speed + f.phase;
        const Vector3 p{f.center.x + std::sin(t * 1.3f) * f.radius, f.height + 1.2f * std::sin(t * 0.9f + f.phase), f.center.z + std::cos(t * 0.8f) * f.radius};
        const float blink = night ? std::pow(0.5f + 0.5f * std::sin(time * 2.2f + f.phase * 5.0f), 2.0f) : 0.55f;
        const float s = f.size;
        if (night) {
            DrawBillboard(cam, tex[T_GLOW], p, 1.6f * s, {255, 200, 90, static_cast<unsigned char>(70 * blink)});
            DrawBillboard(cam, tex[T_GLOW], p, 0.55f * s, {210, 255, 120, static_cast<unsigned char>(200 * blink)});
            DrawBillboard(cam, tex[T_GLOW], p, 0.18f * s, {255, 255, 220, static_cast<unsigned char>(255 * blink)});
        } else {
            DrawBillboard(cam, tex[T_GLOW], p, 0.35f * s, {255, 214, 150, static_cast<unsigned char>(150 * blink)});
        }
    }
    // Quầng sáng của nấm phát sáng.
    if (night) {
        for (const auto& p : props) {
            if (p.mat.emissive <= 0.0f) continue;
            const float pulse = 0.75f + 0.25f * std::sin(time * 1.3f + p.pos.x);
            DrawBillboard(cam, tex[T_GLOW], Vector3Add(p.pos, {0, 0.3f * p.scale.y, 0}), 1.0f * p.scale.x, {60, 200, 220, static_cast<unsigned char>(45 * pulse)});
        }
    }
    if (night && rows > 0) {
        const Vector3 lp = lanternPos();
        const float flick = 0.9f + 0.1f * std::sin(time * 9.0f);
        DrawBillboard(cam, tex[T_GLOW], lp, 3.2f * flick, {255, 170, 80, 90});
        DrawBillboard(cam, tex[T_GLOW], lp, 1.1f, {255, 230, 170, 200});
    }
    EndBlendMode();
    // Tuyết rơi nhiều lớp chiều sâu.
    if (!flakes.empty()) {
        for (const auto& f : flakes) {
            const float d2 = Vector3DistanceSqr(f.pos, cam.position);
            if (d2 > 140.0f * 140.0f) continue;
            DrawBillboard(cam, tex[T_GLOW], f.pos, f.size * (1.0f + 0.15f * std::sin(f.phase + time)), {255, 255, 255, 235});
        }
    }
    rlDrawRenderBatchActive();
    rlEnableDepthMask();
}

} // namespace caro::view3d
