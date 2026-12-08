#include "scene3d.hpp"
#include "procgen3d.hpp"
#include "scene3d_detail.hpp"
#include "shaders3d.hpp"
#include "rlgl.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <ctime>
#include <random>

namespace caro::view3d {
using namespace core;
using namespace detail;

namespace {
constexpr int SHADOW_SIZE = 2048;
constexpr int SHADOW_SLOT = 10;

// Màu HUD: nền panel đậm, viền sáng mảnh, chữ phụ đủ sáng để đọc trên mọi nền.
const Theme THEMES[THEME_COUNT] = {
    {"Đêm rừng", {10, 16, 44, 255}, {58, 52, 110, 255}, {28, 34, 62, 255}, {26, 46, 38, 255}, {165, 182, 235, 255},
     {72, 80, 112, 255}, {255, 214, 102, 255}, {10, 15, 30, 236}, {150, 178, 236, 255}, {240, 244, 255, 255},
     {178, 192, 226, 255}, {0.35f, -0.78f, 0.55f}, 0.010f, true},
    {"Bình minh", {70, 86, 170, 255}, {255, 170, 110, 255}, {236, 170, 140, 255}, {98, 122, 72, 255},
     {255, 206, 160, 255}, {118, 96, 108, 255}, {255, 160, 96, 255}, {38, 22, 40, 238}, {255, 196, 160, 255},
     {255, 248, 240, 255}, {238, 208, 198, 255}, {-0.72f, -0.36f, 0.62f}, 0.008f, false},
    {"Tuyết", {84, 132, 200, 255}, {200, 214, 232, 255}, {196, 208, 226, 255}, {236, 241, 248, 255},
     {206, 212, 230, 255}, {116, 124, 146, 255}, {96, 170, 255, 255}, {16, 28, 50, 240}, {196, 222, 255, 255},
     {246, 250, 255, 255}, {196, 214, 238, 255}, {-0.5f, -0.72f, 0.5f}, 0.011f, false},
    {"Biển", {30, 110, 215, 255}, {170, 220, 250, 255}, {175, 214, 240, 255}, {224, 204, 152, 255},
     {232, 222, 200, 255}, {100, 112, 128, 255}, {255, 206, 72, 255}, {6, 30, 58, 240}, {150, 222, 255, 255},
     {244, 252, 255, 255}, {188, 222, 244, 255}, {0.52f, -0.8f, 0.48f}, 0.005f, false},
};

Vector3 nrm(float x, float y, float z) { return Vector3Normalize({x, y, z}); }

const Look LOOKS[THEME_COUNT] = {
    // Đêm rừng: trời xanh thẫm -> tím lam chân trời, trăng lạnh, sao + ngân hà.
    {{8, 14, 40, 255}, {62, 56, 118, 255}, {14, 18, 32, 255}, {26, 30, 58, 255}, nrm(0.3f, 0.15f, -0.95f),
     {176, 178, 172, 255}, {96, 120, 200, 255}, 0.05f, {150, 176, 245, 255}, 0.8f, {56, 70, 128, 255},
     {26, 28, 36, 255}, 0.5f, {88, 98, 150, 255}, {24, 28, 52, 255}, 0.30f, 0.004f, 1.35f, 0.0105f, 1.0f, 0.0f, true},
    // Bình minh: tím xanh trên cao -> cam đào, vàng rực chân trời; mặt trời thấp, nắng ấm.
    {{62, 78, 168, 255}, {255, 168, 104, 255}, {160, 112, 96, 255}, {232, 164, 132, 255}, nrm(0.78f, 0.075f, -0.62f),
     {255, 226, 170, 255}, {255, 136, 64, 255}, 0.05f, {255, 192, 132, 255}, 1.6f, {136, 140, 204, 255},
     {130, 96, 72, 255}, 0.5f, {255, 196, 168, 255}, {150, 96, 128, 255}, 0.46f, 0.006f, 1.0f, 0.0075f, 0.0f, 0.9f, false},
    // Tuyết: xanh lam lạnh -> xám bạc; nắng lạnh dịu, bóng xanh lam nhạt.
    {{82, 128, 196, 255}, {204, 216, 232, 255}, {196, 206, 222, 255}, {194, 206, 224, 255}, nrm(0.6f, 0.2f, -0.78f),
     {255, 250, 236, 255}, {214, 226, 255, 255}, 0.042f, {255, 244, 226, 255}, 1.05f, {150, 182, 236, 255},
     {176, 186, 206, 255}, 0.5f, {242, 246, 252, 255}, {148, 160, 186, 255}, 0.56f, 0.003f, 0.95f, 0.0105f, 0.0f, 0.45f, false},
    // Biển: trời xanh trong, nắng trưa, mây cụm trắng.
    {{26, 104, 212, 255}, {168, 218, 250, 255}, {120, 186, 220, 255}, {176, 214, 240, 255}, nrm(-0.62f, 0.26f, -0.74f),
     {255, 250, 232, 255}, {255, 236, 196, 255}, 0.045f, {255, 244, 224, 255}, 1.25f, {160, 192, 236, 255},
     {206, 186, 146, 255}, 0.45f, {255, 255, 255, 255}, {150, 168, 200, 255}, 0.5f, 0.0045f, 1.0f, 0.0048f, 0.0f, 0.8f, false},
};

float easeFallBounce(float t, float height, float& squash) {
    // Rơi tự do tới lần chạm đầu (t=0.36), sau đó nảy nhẹ hai lần rồi nằm yên.
    squash = 0.0f;
    if (t < 0.36f) { float k = t / 0.36f; return height * (1.0f - k * k); }
    if (t < 0.68f) { float k = (t - 0.36f) / 0.32f; squash = std::max(0.0f, 1.0f - k * 6.0f); return 0.34f * std::sin(k * PI); }
    if (t < 0.86f) { float k = (t - 0.68f) / 0.18f; return 0.08f * std::sin(k * PI); }
    return 0.0f;
}
void flush() { rlDrawRenderBatchActive(); }

Texture2D upload(Image img, bool mip, bool clampEdge = false) {
    Texture2D t = LoadTextureFromImage(img);
    UnloadImage(img);
    if (mip) {
        GenTextureMipmaps(&t);
        SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR);
        SetTextureFilter(t, TEXTURE_FILTER_ANISOTROPIC_16X); // giữ vân gỗ/cát/tuyết sắc nét ở góc nhìn xiên
    } else {
        SetTextureFilter(t, TEXTURE_FILTER_BILINEAR);
    }
    SetTextureWrap(t, clampEdge ? TEXTURE_WRAP_CLAMP : TEXTURE_WRAP_REPEAT);
    return t;
}
} // namespace

namespace detail {
const Look& look(ThemeId id) { return LOOKS[std::clamp(static_cast<int>(id), 0, THEME_COUNT - 1)]; }
} // namespace detail

const Theme& theme(ThemeId id) { return THEMES[std::clamp(static_cast<int>(id), 0, THEME_COUNT - 1)]; }

ThemeId themeForClock() {
    std::time_t now = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    const int h = local.tm_hour, month = local.tm_mon + 1;
    if ((h >= 5 && h < 8) || (h >= 17 && h < 19)) return ThemeId::Dawn;
    if (h >= 8 && h < 17) return (month == 12 || month <= 2) ? ThemeId::Snow : ThemeId::Sea;
    return ThemeId::NightForest;
}

Color stoneColor(Cell c) { return c == Cell::X ? Color{232, 76, 64, 255} : Color{58, 136, 236, 255}; }

// ---------------------------------------------------------------- camera
void CameraRig::reset(int boardSize, bool snap) {
    boardSpan = static_cast<float>(boardSize);
    tYaw = 0.0f;
    tPitch = 0.92f;
    tDist = boardSpan * 1.36f + 5.2f;
    tLift = 0.0f;
    if (snap) { yaw = tYaw; pitch = tPitch; dist = tDist; lift = tLift; }
}
void CameraRig::topView() { tPitch = 1.50f; tYaw = std::round(tYaw / (PI / 2)) * (PI / 2); }
void CameraRig::orbit(float dYaw, float dPitch) { tYaw += dYaw; tPitch = std::clamp(tPitch + dPitch, 0.12f, 1.50f); }
void CameraRig::zoom(float factor) { tDist = std::clamp(tDist * factor, 6.0f, 48.0f); }
void CameraRig::update(float dt) {
    const float k = 1.0f - std::exp(-dt * 9.0f);
    yaw += (tYaw - yaw) * k;
    pitch += (tPitch - pitch) * k;
    dist += (tDist - dist) * k;
    lift += (tLift - lift) * k;
    const Vector3 target{0.0f, -0.3f + lift, 0.35f};
    cam.target = target;
    cam.position = {target.x + dist * std::cos(pitch) * std::sin(yaw), target.y + dist * std::sin(pitch),
                    target.z + dist * std::cos(pitch) * std::cos(yaw)};
    // Không cho camera chui xuống dưới mặt đất khi xoay thấp.
    cam.position.y = std::max(cam.position.y, GROUND_Y + 2.0f);
    cam.up = {0, 1, 0};
    cam.fovy = 45.0f;
    cam.projection = CAMERA_PERSPECTIVE;
}

// ---------------------------------------------------------------- loading
void Scene::load(const std::string& dir) {
    assetDir = dir;
    lit = LoadShaderFromMemory(shaders::LIT_VS, shaders::LIT_FS);
    lit.locs[SHADER_LOC_MATRIX_MODEL] = GetShaderLocation(lit, "matModel");
    lit.locs[SHADER_LOC_MATRIX_NORMAL] = GetShaderLocation(lit, "matNormal");
    lit.locs[SHADER_LOC_VERTEX_COLOR] = GetShaderLocationAttrib(lit, "vertexColor");
    auto loc = [&](const char* n) { return GetShaderLocation(lit, n); };
    L = {loc("viewPos"), loc("lightDir"), loc("lightColor"), loc("skyAmbient"), loc("groundAmbient"), loc("fogColor"),
         loc("fogDensity"), loc("exposure"), loc("matA"), loc("matB"), loc("coverColor"), loc("time"),
         loc("shadowMap"), loc("shadowOn"), loc("lightVP"), loc("shadowTexel"), loc("shadowRange"), loc("pointPos"), loc("pointColor")};
    depth = LoadShaderFromMemory(shaders::DEPTH_VS, shaders::DEPTH_FS);
    depth.locs[SHADER_LOC_VERTEX_COLOR] = GetShaderLocationAttrib(depth, "vertexColor");
    depthCutoffLoc = GetShaderLocation(depth, "alphaCutoff");
    sky = LoadShaderFromMemory(shaders::SKY_VS, shaders::SKY_FS);
    water = LoadShaderFromMemory(shaders::WATER_VS, shaders::WATER_FS);
    water.locs[SHADER_LOC_MATRIX_MODEL] = GetShaderLocation(water, "matModel");
    material = LoadMaterialDefault();

    // Shadow map: framebuffer chỉ có depth texture 2048x2048.
    shadowFbo = rlLoadFramebuffer();
    if (shadowFbo > 0) {
        rlEnableFramebuffer(shadowFbo);
        shadowDepth.id = rlLoadTextureDepth(SHADOW_SIZE, SHADOW_SIZE, false);
        shadowDepth.width = shadowDepth.height = SHADOW_SIZE;
        shadowDepth.format = 19;
        shadowDepth.mipmaps = 1;
        rlFramebufferAttach(shadowFbo, shadowDepth.id, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_TEXTURE2D, 0);
        if (!rlFramebufferComplete(shadowFbo)) { rlUnloadFramebuffer(shadowFbo); shadowFbo = 0; }
        rlDisableFramebuffer();
    }

    // Texture procedural độ phân giải cao.
    tex[T_WHITE] = upload(GenImageColor(4, 4, WHITE), false);
    tex[T_WOOD] = upload(gen::woodImage(1024, 1024, {226, 184, 128, 255}, {184, 132, 80, 255}, 16.0f, 3), true);
    tex[T_DARKWOOD] = upload(gen::woodImage(1024, 1024, {128, 80, 48, 255}, {70, 40, 24, 255}, 24.0f, 7), true);
    tex[T_DECK] = upload(gen::deckImage(1024), true);
    tex[T_BARK] = upload(gen::barkImage(512, {120, 92, 72, 255}, false), true);
    tex[T_PALMBARK] = upload(gen::barkImage(512, {168, 134, 96, 255}, true), true);
    tex[T_ROCK] = upload(gen::rockImage(512), true);
    tex[T_PINE] = upload(gen::pineBoughImage(256, 512), true, true);
    tex[T_LEAF] = upload(gen::leafClusterImage(512), true, true);
    tex[T_FROND] = upload(gen::palmFrondImage(256, 1024), true, true);
    tex[T_FERN] = upload(gen::fernImage(256, 512), true, true);
    tex[T_GLOW] = upload(gen::radialImage(128, 2.2f), false, true);
    tex[T_RING] = upload(gen::ringImage(256, 0.78f, 0.075f), false, true);
    tex[T_FRAME] = upload(gen::frameImage(256), false, true);
    tex[T_FRAMEEDGE] = upload(gen::frameImage(256, 0.0f), false, true);

    const std::string fontPath = assetDir + "/fonts/DejaVuSans-Bold.ttf";
    if (!assetDir.empty() && FileExists(fontPath.c_str())) { labelFont = LoadFontEx(fontPath.c_str(), 64, nullptr, 0); labelFontOwned = true; }
    else labelFont = GetFontDefault();

    skyDome = GenMeshSphere(1.0f, 32, 48);
    cubeMesh = GenMeshCube(1, 1, 1);
    stoneXMesh = gen::stoneX(0.43f, 0.1f, 0.2f, 0.045f);
    stoneOMesh = GenMeshTorus(0.3f, 0.62f, 56, 28);
    coneMesh = GenMeshCone(1.0f, 1.0f, 24);
    sphereMesh = GenMeshSphere(1.0f, 18, 24);
    cylMesh = GenMeshCylinder(1.0f, 1.0f, 20);
    // Chân bàn tiện tròn.
    legMesh = gen::lathe({{0.0f, 0.34f}, {0.18f, 0.36f}, {0.3f, 0.27f}, {0.8f, 0.22f}, {2.3f, 0.2f}, {2.6f, 0.27f}, {2.85f, 0.31f}, {3.05f, 0.25f},
                          {3.38f, 0.3f}}, 20, WHITE);
    // Cọc tiêu chỉ nước vừa đi: giọt nước mũi nhọn quay xuống.
    pinMesh = gen::lathe({{0.0f, 0.0f}, {0.04f, 0.035f}, {0.2f, 0.09f}, {0.34f, 0.135f}, {0.44f, 0.165f}, {0.54f, 0.17f}, {0.63f, 0.14f},
                          {0.7f, 0.08f}, {0.73f, 0.0f}}, 24, WHITE);
    waterMesh = gen::waterGrid(320.0f, 150);
    loaded = true;
    setTheme(current);
}

void Scene::unload() {
    if (!loaded) return;
    clearEnvironment();
    for (Mesh* m : {&skyDome, &cubeMesh, &stoneXMesh, &stoneOMesh, &frameMesh, &boardTopMesh, &legMesh, &coneMesh, &sphereMesh, &pinMesh,
                    &cylMesh, &waterMesh})
        if (m->vaoId || m->vertices) { UnloadMesh(*m); *m = Mesh{}; }
    for (int i = 0; i < T_COUNT; ++i) if (tex[i].id && i != T_GROUND && i != T_HEIGHT) UnloadTexture(tex[i]);
    if (tex[T_HEIGHT].id) UnloadTexture(tex[T_HEIGHT]);
    for (auto& g : groundCache) if (g.id) { UnloadTexture(g); g = Texture2D{}; }
    if (labelFontOwned) UnloadFont(labelFont);
    if (shadowFbo) { rlUnloadFramebuffer(shadowFbo); rlUnloadTexture(shadowDepth.id); shadowFbo = 0; }
    MemFree(material.maps);
    material = Material{};
    UnloadShader(lit);
    UnloadShader(depth);
    UnloadShader(sky);
    UnloadShader(water);
    loaded = false;
}

void Scene::setTheme(ThemeId id) {
    current = id;
    particles.clear();
    pendingFireworks = 0.0f;
    if (loaded) buildEnvironment();
}

// ---------------------------------------------------------------- board state
Vector3 Scene::cellCenter(int row, int col) const {
    return {col - cols / 2.0f + 0.5f, BOARD_TOP, row - rows / 2.0f + 0.5f};
}

void Scene::syncBoard(const GameState& s, bool animate) {
    if (s.rows != rows || s.cols != cols || drawn.size() != static_cast<std::size_t>(s.rows * s.cols)) {
        rows = s.rows; cols = s.cols;
        drawn.assign(rows * cols, Cell::Empty);
        anims.assign(rows * cols, {-100.0f, true});
    }
    int added = 0;
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < cols; ++c)
            if (s.board[r][c] != Cell::Empty && drawn[r * cols + c] != s.board[r][c]) ++added;
    const bool drop = animate && added <= 2; // tải ván / ván mới: không thả hàng loạt
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            const int i = r * cols + c;
            const Cell now = s.board[r][c];
            if (now == drawn[i]) continue;
            drawn[i] = now;
            anims[i] = now != Cell::Empty && drop ? StoneAnim{time, false} : StoneAnim{-100.0f, true};
        }
    }
}

bool Scene::stonesSettled() const {
    for (const auto& a : anims) if (time - a.start < 0.7f) return false;
    return true;
}

bool Scene::pick(const Camera3D& cam, Vector2 mouse, Position& out) const {
    // `mouse` ở toạ độ logic (GetMousePosition); GetScreenToWorldRay cũng dùng kích thước logic nên đúng cả khi bật HiDPI.
    out = {-1, -1};
    if (rows <= 0) return false;
    Ray ray = GetScreenToWorldRay(mouse, cam);
    if (ray.direction.y >= -1e-4f) return false;
    const float t = (BOARD_TOP - ray.position.y) / ray.direction.y;
    const Vector3 p = Vector3Add(ray.position, Vector3Scale(ray.direction, t));
    const int col = static_cast<int>(std::floor(p.x + cols / 2.0f));
    const int row = static_cast<int>(std::floor(p.z + rows / 2.0f));
    if (row < 0 || col < 0 || row >= rows || col >= cols) return false;
    out = {row, col};
    return true;
}

// ---------------------------------------------------------------- particles
void Scene::burst(Vector3 at, Color c, int count, float speed) {
    std::uniform_real_distribution<float> u(-1.0f, 1.0f);
    static std::mt19937 rng(99);
    for (int i = 0; i < count; ++i) {
        Vector3 d = Vector3Normalize({u(rng), std::fabs(u(rng)) + 0.3f, u(rng)});
        float sp = speed * (0.5f + 0.5f * std::fabs(u(rng)));
        particles.push_back({at, Vector3Scale(d, sp), c, 0.6f + 0.4f * std::fabs(u(rng)), 1.0f, 0.12f + 0.1f * std::fabs(u(rng)), -6.0f, 2.0f, 0.0f, 0});
        particles.back().maxLife = particles.back().life;
    }
}

void Scene::celebrate(const std::vector<Position>& line, bool bigShow, bool withConfetti) {
    static std::mt19937 rng(7);
    std::uniform_real_distribution<float> u(-1.0f, 1.0f);
    const Color confetti[] = {{255, 90, 90, 255}, {255, 210, 80, 255}, {90, 200, 255, 255}, {120, 230, 120, 255}, {230, 120, 255, 255}};
    for (const auto& p : line) burst(Vector3Add(cellCenter(p.row, p.col), {0, 0.3f, 0}), {255, 215, 110, 255}, 22, 4.5f);
    for (int i = 0; withConfetti && i < 220; ++i) {
        Vector3 pos{u(rng) * cols * 0.6f, 7.0f + u(rng) * 2.0f, u(rng) * rows * 0.6f};
        particles.push_back({pos, {u(rng) * 1.5f, -0.5f, u(rng) * 1.5f}, confetti[i % 5], 4.0f + u(rng), 5.0f, 0.22f, -1.6f, 1.6f, u(rng) * 400, 1});
    }
    if (bigShow) { pendingFireworks = 4.2f; nextRocket = 0.0f; }
}

void Scene::launchRocket() {
    static std::mt19937 rng(31);
    std::uniform_real_distribution<float> u(-1.0f, 1.0f);
    const float a = u(rng) * PI, r = 8.0f + std::fabs(u(rng)) * 7.0f;
    Vector3 pos{std::cos(a) * r, -0.5f, std::sin(a) * r - 4.0f};
    particles.push_back({pos, {u(rng) * 1.2f, 13.0f + u(rng) * 2.5f, u(rng) * 1.2f}, {255, 230, 180, 255}, 0.9f + 0.25f * u(rng), 1.0f, 0.35f, -9.0f, 0.2f, 0, 2});
}

// ---------------------------------------------------------------- update
void Scene::update(float dt, const Camera3D&) {
    time += dt;
    if (pendingFireworks > 0.0f) {
        pendingFireworks -= dt;
        nextRocket -= dt;
        if (nextRocket <= 0.0f) { launchRocket(); nextRocket = 0.32f; }
    }
    // Quân vừa chạm bàn: bụi gỗ + tia sáng màu quân.
    for (int i = 0; i < static_cast<int>(anims.size()); ++i) {
        auto& a = anims[i];
        if (!a.landed && time - a.start >= 0.36f * 0.6f) {
            a.landed = true;
            const Vector3 c = cellCenter(i / cols, i % cols);
            burst(Vector3Add(c, {0, 0.05f, 0}), stoneColor(drawn[i]), 12, 2.4f);
            static std::mt19937 rng(5);
            std::uniform_real_distribution<float> u(-1.0f, 1.0f);
            for (int k = 0; k < 10; ++k)
                particles.push_back({Vector3Add(c, {u(rng) * 0.3f, 0.02f, u(rng) * 0.3f}), {u(rng) * 1.6f, 0.6f + 0.6f * std::fabs(u(rng)), u(rng) * 1.6f},
                                     {205, 170, 120, 255}, 0.7f, 0.7f, 0.16f, -2.5f, 3.0f, 0, 3});
            if (onStoneLand) onStoneLand(drawn[i]);
        }
    }
    std::vector<Particle> spawned;
    static std::mt19937 rng(17);
    std::uniform_real_distribution<float> u(-1.0f, 1.0f);
    const Color fw[] = {{255, 80, 80, 255}, {255, 200, 60, 255}, {80, 200, 255, 255}, {140, 255, 120, 255}, {255, 120, 240, 255}, {255, 255, 255, 255}};
    for (auto& p : particles) {
        p.vel.y += p.gravity * dt;
        const float drag = std::max(0.0f, 1.0f - p.drag * dt);
        p.vel = Vector3Scale(p.vel, drag);
        p.pos = Vector3Add(p.pos, Vector3Scale(p.vel, dt));
        p.spin += dt * 180.0f;
        p.life -= dt;
        if (p.kind == 2) {
            spawned.push_back({p.pos, {u(rng) * 0.4f, -1.0f, u(rng) * 0.4f}, {255, 190, 120, 255}, 0.35f, 0.35f, 0.18f, -2.0f, 1.0f, 0, 0});
            if (p.life <= 0.0f) {
                const Color c1 = fw[static_cast<int>((u(rng) + 1) * 2.99f) % 6], c2 = fw[static_cast<int>((u(rng) + 1) * 2.99f) % 6];
                for (int k = 0; k < 110; ++k) {
                    Vector3 d = Vector3Normalize({u(rng), u(rng), u(rng)});
                    float sp = 6.5f + 1.5f * u(rng);
                    spawned.push_back({p.pos, Vector3Scale(d, sp), k % 3 ? c1 : c2, 1.5f + 0.4f * u(rng), 1.9f, 0.26f, -3.2f, 1.6f, 0, 0});
                }
                if (onFireworkBurst) onFireworkBurst();
            }
        }
    }
    particles.erase(std::remove_if(particles.begin(), particles.end(), [](const Particle& p) { return p.life <= 0.0f; }), particles.end());
    particles.insert(particles.end(), spawned.begin(), spawned.end());
    if (particles.size() > 6000) particles.erase(particles.begin(), particles.begin() + (particles.size() - 6000));
    updateWorld(dt);
}

// ---------------------------------------------------------------- vẽ: tiện ích
void Scene::setMat(const Mat& m) {
    if (lastMatValid && std::memcmp(&m, &lastMat, sizeof(Mat)) == 0) return;
    lastMat = m;
    lastMatValid = true;
    const float a[4] = {m.spec, m.shininess, m.fresnel, m.sss};
    const float b[4] = {m.sparkle, m.cutoff, m.cover, m.emissive};
    const Vector3 cc = srgb(m.coverColor);
    SetShaderValue(lit, L.matA, a, SHADER_UNIFORM_VEC4);
    SetShaderValue(lit, L.matB, b, SHADER_UNIFORM_VEC4);
    SetShaderValue(lit, L.coverColor, &cc, SHADER_UNIFORM_VEC3);
}

void Scene::drawMesh(const Mesh& mesh, Texture2D t, const Mat& m, Matrix world, Color tint) {
    if (depthPass) {
        const float cut = m.cutoff > 0.0f ? m.cutoff : 0.02f;
        SetShaderValue(depth, depthCutoffLoc, &cut, SHADER_UNIFORM_FLOAT);
        material.shader = depth;
    } else {
        setMat(m);
        material.shader = lit;
    }
    material.maps[MATERIAL_MAP_DIFFUSE].texture = t.id ? t : tex[T_WHITE];
    material.maps[MATERIAL_MAP_DIFFUSE].color = tint;
    DrawMesh(mesh, material, world);
}

void Scene::drawFlat(Texture2D t, Vector3 c, float w, float d, Color col, float angle) const {
    const float cs = std::cos(angle), sn = std::sin(angle);
    auto P = [&](float x, float z) { rlVertex3f(c.x + x * cs - z * sn, c.y, c.z + x * sn + z * cs); };
    rlSetTexture(t.id);
    rlBegin(RL_QUADS);
    rlColor4ub(col.r, col.g, col.b, col.a);
    rlNormal3f(0, 1, 0);
    rlTexCoord2f(0, 0); P(-w / 2, -d / 2);
    rlTexCoord2f(0, 1); P(-w / 2, d / 2);
    rlTexCoord2f(1, 1); P(w / 2, d / 2);
    rlTexCoord2f(1, 0); P(w / 2, -d / 2);
    rlEnd();
    rlSetTexture(0);
}

void Scene::setFrameUniforms(const Camera3D& cam) {
    const Theme& th = theme(current);
    const Look& lk = look(current);
    const Vector3 lightDir = Vector3Normalize(th.lightDir);
    const Vector3 light = lin(lk.light, lk.lightPower), skyA = lin(lk.skyAmb, lk.ambPower), groundA = lin(lk.groundAmb, lk.ambPower);
    const Vector3 fog = lin(lk.fog);
    SetShaderValue(lit, L.viewPos, &cam.position, SHADER_UNIFORM_VEC3);
    SetShaderValue(lit, L.lightDir, &lightDir, SHADER_UNIFORM_VEC3);
    SetShaderValue(lit, L.lightColor, &light, SHADER_UNIFORM_VEC3);
    SetShaderValue(lit, L.skyAmb, &skyA, SHADER_UNIFORM_VEC3);
    SetShaderValue(lit, L.groundAmb, &groundA, SHADER_UNIFORM_VEC3);
    SetShaderValue(lit, L.fogColor, &fog, SHADER_UNIFORM_VEC3);
    SetShaderValue(lit, L.fogDensity, &lk.fogDensity, SHADER_UNIFORM_FLOAT);
    SetShaderValue(lit, L.exposure, &lk.exposure, SHADER_UNIFORM_FLOAT);
    SetShaderValue(lit, L.time, &time, SHADER_UNIFORM_FLOAT);
    // Đèn lồng ấm cạnh bàn cờ (chỉ cảnh đêm): giữ bàn gỗ ấm áp giữa rừng xanh lạnh.
    const bool lantern = lk.night && rows > 0;
    const Vector3 lp = lanternPos();
    const float flick = 1.0f + 0.06f * std::sin(time * 9.0f) + 0.04f * std::sin(time * 23.0f);
    const Vector3 pc = lantern ? Vector3Scale(lin({255, 170, 90, 255}), 7.5f * flick) : Vector3{0, 0, 0};
    SetShaderValue(lit, L.pointPos, &lp, SHADER_UNIFORM_VEC3);
    SetShaderValue(lit, L.pointColor, &pc, SHADER_UNIFORM_VEC3);
    const int on = shadowReady ? 1 : 0;
    SetShaderValue(lit, L.shadowOn, &on, SHADER_UNIFORM_INT);
    if (shadowReady) {
        const float texel = 1.0f / SHADOW_SIZE, range = shadowRange * 2.0f;
        const int slot = SHADOW_SLOT;
        SetShaderValueMatrix(lit, L.lightVP, lightVP);
        SetShaderValue(lit, L.shadowTexel, &texel, SHADER_UNIFORM_FLOAT);
        SetShaderValue(lit, L.shadowRange, &range, SHADER_UNIFORM_FLOAT);
        SetShaderValue(lit, L.shadowMap, &slot, SHADER_UNIFORM_INT);
        rlActiveTextureSlot(SHADOW_SLOT);
        rlEnableTexture(shadowDepth.id);
        rlActiveTextureSlot(0);
    }
    lastMatValid = false;
}

// ---------------------------------------------------------------- bàn cờ
Vector3 Scene::lanternPos() const {
    const float hx = std::max(cols, 9) / 2.0f + BOARD_MARGIN, hz = std::max(rows, 9) / 2.0f + BOARD_MARGIN;
    return {-(hx + 0.75f), 2.3f, -(hz + 0.75f)};
}

void Scene::ensureBoardTexture() {
    if (rows <= 0 || cols <= 0 || (rows == boardTexRows && cols == boardTexCols && tex[T_BOARD].id)) return;
    if (tex[T_BOARD].id) UnloadTexture(tex[T_BOARD]);
    if (boardTopMesh.vaoId) UnloadMesh(boardTopMesh);
    if (frameMesh.vaoId) UnloadMesh(frameMesh);
    boardTexRows = rows;
    boardTexCols = cols;
    const int px = std::clamp(1900 / (std::max(rows, cols) + 2), 64, 160);
    tex[T_BOARD] = upload(gen::boardTopImage(cols, rows, BOARD_MARGIN, px, labelFont, {214, 166, 108, 255}, {184, 132, 78, 255}), true, true);
    const float hx = cols / 2.0f + BOARD_MARGIN, hz = rows / 2.0f + BOARD_MARGIN;
    gen::MeshBuilder b;
    b.quadN({-hx, 0, -hz}, {-hx, 0, hz}, {hx, 0, hz}, {hx, 0, -hz}, {0, 1, 0}, {0, 0}, {0, 1}, {1, 1}, {1, 0}, WHITE);
    boardTopMesh = b.build();
    // Khung vát cạnh: gờ trong -> vát -> mặt trên -> vát ngoài -> hông -> đáy.
    frameMesh = gen::beveledFrame(hx, hz, {{0.0f, -0.02f}, {0.0f, 0.085f}, {0.05f, 0.15f}, {0.1f, 0.165f}, {0.4f, 0.165f}, {0.46f, 0.14f},
                                           {0.5f, 0.09f}, {0.5f, -0.33f}, {0.42f, -0.36f}});
}

void Scene::collectStones(const BoardView& v) {
    stoneDraws.clear();
    if (!v.state || rows <= 0) return;
    std::vector<char> win(rows * cols, 0);
    const float winAge = v.winStart >= 0 ? time - v.winStart : -1.0f;
    for (const auto& p : v.winLine) if (p.row >= 0 && p.row < rows && p.col >= 0 && p.col < cols) win[p.row * cols + p.col] = 1;
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < cols; ++c) {
            const int i = r * cols + c;
            const Cell cell = drawn[i];
            if (cell == Cell::Empty) continue;
            const float t = std::clamp((time - anims[i].start) / 0.6f, 0.0f, 1.0f);
            float squash = 0.0f;
            const float lift = easeFallBounce(t, 3.4f, squash);
            const float spin = (1.0f - std::min(1.0f, t * 1.7f)) * 260.0f;
            Vector3 pos = cellCenter(r, c);
            const Vector3 ground = pos;
            pos.y += lift;
            Color tint = stoneColor(cell);
            float glow = 0.0f;
            if (win[i] && winAge >= 0) {
                const float pulse = 0.5f + 0.5f * std::sin(time * 7.0f - (r + c) * 0.6f);
                tint = mixColor(tint, {255, 210, 90, 255}, 0.12f + 0.12f * pulse);
                glow = 0.1f + 0.22f * pulse * std::min(1.0f, winAge * 2.0f);
                pos.y += 0.12f * pulse * std::min(1.0f, winAge);
            }
            const Vector3 sc{1.0f + squash * 0.08f, 1.0f - squash * 0.2f, 1.0f + squash * 0.08f};
            Matrix local = cell == Cell::O ? MatrixMultiply(MatrixRotateX(PI / 2), MatrixTranslate(0, 0.095f, 0)) : MatrixIdentity();
            const Matrix world = MatrixMultiply(local, trs(pos, spin * DEG2RAD, sc));
            stoneDraws.push_back({cell, world, tint, glow, ground, lift});
        }
}

void Scene::drawBoardSet(bool depthOnly) {
    if (rows <= 0) { rows = cols = 13; drawn.assign(rows * cols, Cell::Empty); anims.assign(rows * cols, {-100.0f, true}); }
    ensureBoardTexture();
    const float hx = cols / 2.0f + BOARD_MARGIN, hz = rows / 2.0f + BOARD_MARGIN;
    Mat satin; satin.spec = 0.32f; satin.shininess = 38.0f; satin.fresnel = 0.06f;
    Mat top = satin; top.spec = 0.26f; top.shininess = 46.0f;
    // Bàn gỗ sẫm + chân tiện.
    const float tx = hx + 1.25f, tz = hz + 1.25f;
    drawMesh(cubeMesh, tex[T_DARKWOOD], satin, trs({0, -0.62f, 0}, 0, {tx * 2, 0.26f, tz * 2}), {226, 214, 206, 255});
    drawMesh(cubeMesh, tex[T_DARKWOOD], satin, trs({0, -0.82f, 0}, 0, {tx * 2 - 0.5f, 0.16f, tz * 2 - 0.5f}), {170, 160, 155, 255});
    for (int i = -1; i <= 1; i += 2)
        for (int j = -1; j <= 1; j += 2)
            drawMesh(legMesh, tex[T_DARKWOOD], satin, trs({i * (tx - 0.75f), GROUND_Y - 0.15f, j * (tz - 0.75f)}, 0, {1, 1.0f, 1}), {200, 186, 178, 255});
    // Thân bàn cờ (mặt trên hạ thấp 4mm so với mặt in lưới: không z-fighting).
    drawMesh(cubeMesh, tex[T_WOOD], top, trs({0, -0.19f, 0}, 0, {hx * 2, 0.37f, hz * 2}), {236, 226, 214, 255});
    drawMesh(frameMesh, tex[T_DARKWOOD], satin, MatrixIdentity(), WHITE);
    if (!depthOnly) drawMesh(boardTopMesh, tex[T_BOARD], top, MatrixTranslate(0, BOARD_TOP + 0.004f, 0), WHITE);
    if (look(current).night) {
        // Cột đèn gỗ gắn ở góc bàn + lồng đèn phát sáng.
        const Vector3 lp = lanternPos();
        drawMesh(cylMesh, tex[T_DARKWOOD], satin, trs({lp.x, -0.75f, lp.z}, 0, {0.07f, lp.y + 0.45f, 0.07f}), {170, 150, 140, 255});
        drawMesh(cubeMesh, tex[T_DARKWOOD], satin, trs({lp.x, lp.y + 0.36f, lp.z}, 0, {0.5f, 0.07f, 0.5f}), {150, 130, 120, 255});
        if (!depthOnly) {
            Mat glass; glass.emissive = 1.2f; glass.spec = 0.4f; glass.shininess = 40.0f;
            drawMesh(cubeMesh, tex[T_WHITE], glass, trs(lp, time * 0.0f, {0.36f, 0.56f, 0.36f}), {255, 196, 110, 255});
        }
    }
}

void Scene::drawStonesSolid() {
    Mat lacquer; lacquer.spec = 0.65f; lacquer.shininess = 150.0f; lacquer.fresnel = 0.28f;
    for (const auto& s : stoneDraws) {
        Mat m = lacquer;
        m.emissive = s.glow;
        drawMesh(s.cell == Cell::X ? stoneXMesh : stoneOMesh, tex[T_WHITE], m, s.world, s.tint);
    }
}

void Scene::drawStoneOverlays(const Camera3D& cam, const BoardView& v) {
    const GameState& s = *v.state;
    const float winAge = v.winStart >= 0 ? time - v.winStart : -1.0f;
    // Lớp trong suốt trên mặt bàn: bóng tiếp xúc mềm, ô gợi ý, nước vừa đi, con trỏ, ô hover.
    flush();
    rlDisableDepthMask();
    for (const auto& st : stoneDraws) {
        const float k = 1.0f / (1.0f + st.lift * 0.7f);
        drawFlat(tex[T_GLOW], {st.pos.x + 0.03f, 0.008f, st.pos.z + 0.04f}, 0.98f / k * 0.92f, 0.98f / k * 0.92f, withAlpha(BLACK, 0.5f * k));
        drawFlat(tex[T_GLOW], {st.pos.x, 0.009f, st.pos.z}, 0.62f, 0.62f, withAlpha(BLACK, 0.45f * k));
    }
    const Color dark{12, 8, 6, 255};
    if (v.hints) {
        for (const auto& h : *v.hints) {
            const Vector3 c = cellCenter(h.pos.row, h.pos.col);
            const float pulse = 0.5f + 0.5f * std::sin(time * (h.level == hints::Level::BlockFive ? 8.0f : 4.0f));
            Color col = h.level == hints::Level::OwnWin ? Color{70, 240, 110, 255} : h.level == hints::Level::BlockFive ? Color{255, 50, 50, 255}
                      : h.level == hints::Level::BlockOpenFour ? Color{255, 140, 30, 255} : Color{255, 222, 60, 255};
            const float strength = 1.0f;
            // Viền tối mảnh bên ngoài + dải màu dày bên trong: nổi rõ trên gỗ sáng lẫn trong cảnh tối.
            drawFlat(tex[T_FRAMEEDGE], {c.x, 0.012f, c.z}, 1.05f, 1.05f, withAlpha(dark, 0.8f));
            drawFlat(tex[T_FRAMEEDGE], {c.x, 0.0125f, c.z}, 0.86f, 0.86f, withAlpha(dark, 0.45f));
            drawFlat(tex[T_GLOW], {c.x, 0.013f, c.z}, 0.9f, 0.9f, withAlpha(col, 0.22f * strength * (0.6f + 0.4f * pulse)));
            for (float k : {0.975f, 0.95f, 0.925f, 0.9f})
                drawFlat(tex[T_FRAMEEDGE], {c.x, 0.016f, c.z}, k, k, withAlpha(col, strength * (0.85f + 0.15f * pulse)));
        }
    }
    const Position last = s.lastMove;
    const bool lastValid = last.row >= 0 && last.row < rows && last.col >= 0 && last.col < cols && drawn[last.row * cols + last.col] != Cell::Empty;
    if (lastValid) {
        const Vector3 c = cellCenter(last.row, last.col);
        const float pulse = 0.5f + 0.5f * std::sin(time * 4.0f);
        const float sz = 1.02f + 0.1f * pulse;
        drawFlat(tex[T_RING], {c.x, 0.018f, c.z}, sz * 1.08f, sz * 1.08f, withAlpha(dark, 0.6f));
        drawFlat(tex[T_RING], {c.x, 0.02f, c.z}, sz, sz, {255, 214, 80, static_cast<unsigned char>(190 + 65 * pulse)});
    }
    if (v.showCursor && v.cursor.row >= 0) {
        const Vector3 c = cellCenter(v.cursor.row, v.cursor.col);
        drawFlat(tex[T_FRAMEEDGE], {c.x, 0.021f, c.z}, 1.08f, 1.08f, withAlpha(dark, 0.75f));
        drawFlat(tex[T_FRAME], {c.x, 0.022f, c.z}, 1.0f, 1.0f, {255, 255, 255, 235});
    }
    const bool hoverValid = v.hover.row >= 0 && v.hover.row < rows && v.hover.col >= 0 && v.hover.col < cols;
    if (hoverValid && v.canPlace) {
        const Vector3 c = cellCenter(v.hover.row, v.hover.col);
        const bool free = s.board[v.hover.row][v.hover.col] == Cell::Empty;
        const Color col = free ? stoneColor(v.ghost) : Color{255, 70, 70, 255};
        drawFlat(tex[T_GLOW], {c.x, 0.018f, c.z}, 1.6f, 1.6f, withAlpha(col, 0.38f));
        drawFlat(tex[T_FRAMEEDGE], {c.x, 0.023f, c.z}, 1.08f, 1.08f, withAlpha(dark, 0.75f));
        drawFlat(tex[T_FRAME], {c.x, 0.024f, c.z}, 1.0f, 1.0f, withAlpha(col, 0.95f));
    }
    flush();
    rlEnableDepthMask();

    // Cọc tiêu vàng lơ lửng chỉ nước vừa đi, có viền tối để nổi trên mọi nền.
    if (lastValid && time - anims[last.row * cols + last.col].start > 0.5f && v.winLine.empty()) {
        const Vector3 c = cellCenter(last.row, last.col);
        const float bob = 0.1f * std::sin(time * 3.0f);
        const Matrix pin = trs({c.x, 0.5f + bob, c.z}, time * 1.5f, {1, 1, 1});
        Mat outline; outline.spec = 0; outline.fresnel = 0;
        rlEnableBackfaceCulling();
        rlSetCullFace(RL_CULL_FACE_FRONT); // vỏ ngược (inverted hull) = viền
        drawMesh(pinMesh, tex[T_WHITE], outline, MatrixMultiply(MatrixMultiply(MatrixTranslate(0, -0.36f, 0), MatrixScale(1.22f, 1.12f, 1.22f)),
                                                                MatrixMultiply(MatrixTranslate(0, 0.36f, 0), pin)), {20, 14, 8, 255});
        rlSetCullFace(RL_CULL_FACE_BACK);
        rlDisableBackfaceCulling();
        Mat gold; gold.spec = 0.9f; gold.shininess = 80.0f; gold.fresnel = 0.3f; gold.emissive = 0.22f;
        drawMesh(pinMesh, tex[T_WHITE], gold, pin, {255, 200, 64, 255});
    }

    // Bóng mờ của quân sắp đặt.
    if (hoverValid && v.canPlace && s.board[v.hover.row][v.hover.col] == Cell::Empty && v.ghost != Cell::Empty) {
        Vector3 c = cellCenter(v.hover.row, v.hover.col);
        c.y += 0.18f + 0.06f * std::sin(time * 4.0f);
        Matrix local = v.ghost == Cell::O ? MatrixMultiply(MatrixRotateX(PI / 2), MatrixTranslate(0, 0.095f, 0)) : MatrixIdentity();
        Mat ghost; ghost.spec = 0.6f; ghost.shininess = 60.0f; ghost.emissive = 0.3f;
        drawMesh(v.ghost == Cell::X ? stoneXMesh : stoneOMesh, tex[T_WHITE], ghost, MatrixMultiply(local, trs(c, time * 0.7f, {1, 1, 1})),
                 withAlpha(stoneColor(v.ghost), 0.5f));
    }

    // Đường nối 5 quân thắng: chùm sáng chạy từ đầu tới cuối.
    if (v.winLine.size() >= 2 && winAge >= 0) {
        auto line = v.winLine;
        std::sort(line.begin(), line.end(), [](const Position& a, const Position& b) { return a.row != b.row ? a.row < b.row : a.col < b.col; });
        Vector3 a = cellCenter(line.front().row, line.front().col), b = cellCenter(line.back().row, line.back().col);
        a.y = b.y = 0.42f;
        const float prog = std::clamp(winAge / 0.7f, 0.0f, 1.0f);
        const Vector3 end = Vector3Lerp(a, b, prog);
        DrawCylinderEx(a, end, 0.05f, 0.05f, 10, {255, 236, 160, 255});
        flush();
        rlDisableDepthMask();
        BeginBlendMode(BLEND_ADDITIVE);
        const float len = Vector3Distance(a, end);
        const int steps = std::max(1, static_cast<int>(len / 0.22f));
        for (int k = 0; k <= steps; ++k) {
            const Vector3 p = Vector3Lerp(a, end, static_cast<float>(k) / steps);
            const float w = 0.75f + 0.25f * std::sin(time * 9.0f + k * 0.7f);
            DrawBillboard(cam, tex[T_GLOW], p, 0.9f * w, {255, 200, 90, 150});
        }
        DrawBillboard(cam, tex[T_GLOW], end, 1.8f, {255, 240, 200, 220});
        EndBlendMode();
        flush();
        rlEnableDepthMask();
    }
}

void Scene::drawParticles(const Camera3D& cam) {
    flush();
    rlDisableDepthMask();
    BeginBlendMode(BLEND_ADDITIVE);
    for (const auto& p : particles) {
        if (p.kind != 0 && p.kind != 2) continue;
        const float a = std::clamp(p.life / p.maxLife, 0.0f, 1.0f);
        DrawBillboard(cam, tex[T_GLOW], p.pos, p.size * (p.kind == 2 ? 2.0f : 1.6f) * (0.5f + 0.5f * a), withAlpha(p.color, a));
    }
    EndBlendMode();
    for (const auto& p : particles) {
        const float a = std::clamp(p.life / p.maxLife, 0.0f, 1.0f);
        if (p.kind == 3) DrawBillboard(cam, tex[T_GLOW], p.pos, p.size * (1.6f - a), withAlpha(p.color, a * 0.7f));
    }
    flush();
    rlEnableDepthMask();
    for (const auto& p : particles) {
        if (p.kind != 1) continue;
        const float a = std::clamp(p.life, 0.0f, 1.0f);
        const float flip = std::fabs(std::cos(p.spin * DEG2RAD * 2.0f)) * 0.8f + 0.2f;
        DrawBillboardPro(cam, tex[T_WHITE], {0, 0, 4, 4}, p.pos, {0, 1, 0}, {p.size, p.size * 0.55f * flip}, {p.size / 2, p.size * 0.27f * flip}, p.spin, withAlpha(p.color, a));
    }
    flush();
}

// ---------------------------------------------------------------- các pass
void Scene::renderShadows(const BoardView& v) {
    shadowReady = false;
    if (!loaded || !shadowFbo) return;
    collectStones(v);
    const Vector3 l = Vector3Normalize(theme(current).lightDir);
    Camera3D lc{};
    lc.target = shadowCenter;
    lc.position = Vector3Subtract(shadowCenter, Vector3Scale(l, 80.0f));
    lc.up = std::fabs(l.y) > 0.99f ? Vector3{0, 0, 1} : Vector3{0, 1, 0};
    lc.fovy = shadowRange * 2.0f;
    lc.projection = CAMERA_ORTHOGRAPHIC;
    RenderTexture2D rt{};
    rt.id = shadowFbo;
    rt.texture.width = rt.texture.height = SHADOW_SIZE;
    rt.depth = shadowDepth;
    BeginTextureMode(rt);
    rlClearColor(255, 255, 255, 255);
    rlClearScreenBuffers();
    BeginMode3D(lc);
    rlMatrixMode(RL_PROJECTION);
    rlLoadIdentity();
    rlOrtho(-shadowRange, shadowRange, -shadowRange, shadowRange, 1.0, 170.0);
    rlMatrixMode(RL_MODELVIEW);
    const Matrix lv = rlGetMatrixModelview(), lp = rlGetMatrixProjection();
    depthPass = true;
    rlDisableBackfaceCulling();
    drawWorld(lc, true);
    drawBoardSet(true);
    for (const auto& s : stoneDraws) drawMesh(s.cell == Cell::X ? stoneXMesh : stoneOMesh, tex[T_WHITE], Mat{}, s.world, WHITE);
    drawCreatures(true);
    rlEnableBackfaceCulling();
    depthPass = false;
    EndMode3D();
    EndTextureMode();
    lightVP = MatrixMultiply(lv, lp);
    shadowReady = true;
}

void Scene::drawSky(int width, int height) const {
    const Look& lk = look(current);
    DrawRectangleGradientV(0, 0, width, height, lk.zenith, lk.horizon);
}

void Scene::draw(const Camera3D& cam, const BoardView& v) {
    if (!loaded) return;
    collectStones(v);
    setFrameUniforms(cam);
    flush();
    rlDisableBackfaceCulling(); // lá cây / thẻ cỏ hai mặt; shader tự lật pháp tuyến mặt sau
    drawSkyDome(cam);
    drawWorld(cam, false);
    drawBoardSet(false);
    if (v.state && rows > 0) {
        drawStonesSolid();
        drawStoneOverlays(cam, v);
    }
    drawCreatures(false);
    drawWater(cam);
    drawAmbient(cam);
    drawParticles(cam);
    flush();
    rlEnableBackfaceCulling();
    if (shadowReady) {
        rlActiveTextureSlot(SHADOW_SLOT);
        rlDisableTexture();
        rlActiveTextureSlot(0);
    }
    shadowReady = false;
}

void Scene::drawOverlay(const Camera3D& cam, int width, int height) const {
    const Look& lk = look(current);
    if (lk.flare <= 0.0f || !loaded) return;
    const Vector3 fwd = Vector3Normalize(Vector3Subtract(cam.target, cam.position));
    const float facing = Vector3DotProduct(fwd, lk.sunVis);
    if (facing < 0.35f) return;
    const Vector2 sp = GetWorldToScreen(Vector3Add(cam.position, Vector3Scale(lk.sunVis, 200.0f)), cam);
    const float margin = 0.15f * width;
    if (sp.x < -margin || sp.x > width + margin || sp.y < -margin || sp.y > height + margin) return;
    const float edge = std::clamp(std::min({sp.x + margin, width + margin - sp.x, sp.y + margin, height + margin - sp.y}) / margin, 0.0f, 1.0f);
    const float k = lk.flare * edge * std::clamp((facing - 0.35f) / 0.3f, 0.0f, 1.0f);
    const Vector2 c{width * 0.5f, height * 0.5f};
    const Vector2 d = Vector2Subtract(c, sp);
    const float base = static_cast<float>(std::min(width, height));
    auto blob = [&](Texture2D t, float along, float size, Color col, float a) {
        const Vector2 p = Vector2Add(sp, Vector2Scale(d, along));
        const float s = base * size;
        DrawTexturePro(t, {0, 0, static_cast<float>(t.width), static_cast<float>(t.height)}, {p.x, p.y, s, s}, {s / 2, s / 2}, 0, withAlpha(col, a * k));
    };
    BeginBlendMode(BLEND_ADDITIVE);
    blob(tex[T_GLOW], 0.0f, 0.42f, lk.halo, 0.22f);
    blob(tex[T_GLOW], 0.0f, 0.12f, {255, 250, 235, 255}, 0.35f);
    blob(tex[T_RING], 0.55f, 0.09f, {150, 220, 255, 255}, 0.16f);
    blob(tex[T_GLOW], 0.8f, 0.05f, {255, 210, 140, 255}, 0.2f);
    blob(tex[T_GLOW], 1.25f, 0.13f, {140, 255, 200, 255}, 0.09f);
    blob(tex[T_RING], 1.6f, 0.24f, {255, 180, 120, 255}, 0.08f);
    EndBlendMode();
}

} // namespace caro::view3d
