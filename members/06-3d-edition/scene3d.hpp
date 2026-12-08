#pragma once
#include "game_state.hpp"
#include "threat_hints.hpp"
#include "raylib.h"
#include <functional>
#include <string>
#include <vector>

// Thành viên 06 (bản 3D) sở hữu file này.
//
// Mục đích:
// - Dựng toàn bộ thế giới 3D: bàn cờ gỗ, quân X/O, ánh sáng (shader), sương mù, môi trường theo chủ đề.
// - Hiệu ứng: quân rơi nảy, đường thắng phát sáng, pháo hoa, hạt sáng, đom đóm, tuyết, sóng biển...
// - Chọn ô bằng chuột (tia từ camera giao với mặt bàn cờ).
// - Không chứa luật chơi: mọi thay đổi bàn cờ đi qua pixel::Session (dùng chung với bản Pixel 2D).

namespace caro::view3d {

enum class ThemeId { NightForest = 0, Dawn = 1, Snow = 2, Sea = 3 };
constexpr int THEME_COUNT = 4;

struct Theme {
    const char* name;
    Color skyTop, skyBottom, fog, ground, light, ambient, accent, panel, panelEdge, text, muted;
    Vector3 lightDir;
    float fogDensity;
    bool night;
};
const Theme& theme(ThemeId id);
// Chọn chủ đề theo giờ thật trên máy: 5h-8h bình minh, 8h-17h biển (mùa đông: tuyết), 17h-19h bình minh, còn lại đêm rừng.
ThemeId themeForClock();

struct CameraRig {
    float yaw{0.0f}, pitch{0.95f}, dist{20.0f};
    float tYaw{0.0f}, tPitch{0.95f}, tDist{20.0f};
    float lift{0.0f}, tLift{0.0f};      // nâng điểm nhìn (màn hình menu: thấy nhiều bầu trời hơn)
    Camera3D cam{};
    float boardSpan{13.0f};
    void reset(int boardSize, bool snap = false);
    void topView();
    void orbit(float dYaw, float dPitch);
    void zoom(float factor);
    void update(float dt);
};

struct BoardView {
    const core::GameState* state{nullptr};
    core::Position hover{-1, -1};      // ô chuột đang trỏ
    core::Position cursor{-1, -1};     // ô con trỏ bàn phím
    bool showCursor{false};
    bool canPlace{false};              // đang là lượt người chơi
    core::Cell ghost{core::Cell::Empty};
    std::vector<core::Position> winLine;
    float winStart{-1.0f};
    const std::vector<hints::Hint>* hints{nullptr};
};

class Scene {
public:
    float time{0.0f};
    std::function<void()> onFireworkBurst; // để ứng dụng phát âm thanh
    std::function<void(core::Cell)> onStoneLand;

    void load(const std::string& assetDir);
    void unload();
    void setTheme(ThemeId id);
    ThemeId themeId() const { return current; }
    void update(float dt, const Camera3D& cam);
    // So sánh với bàn cờ đã vẽ trước đó: quân mới thì cho rơi xuống, quân bị hoàn tác thì xoá.
    void syncBoard(const core::GameState& s, bool animate);
    void drawSky(int width, int height) const;  // nền trời 2D, gọi trước BeginMode3D
    void draw(const Camera3D& cam, const BoardView& view);
    bool pick(const Camera3D& cam, Vector2 mouse, core::Position& out) const;
    Vector3 cellCenter(int row, int col) const;
    bool stonesSettled() const;

    void celebrate(const std::vector<core::Position>& line, bool bigShow, bool confetti = true);
    void burst(Vector3 at, Color c, int count, float speed = 3.0f);

    // Gọi sau BeginDrawing(), trước BeginMode3D(): vẽ shadow map 2048x2048 từ hướng nắng/trăng.
    void renderShadows(const BoardView& view);
    // Gọi sau EndMode3D(): lens flare tinh tế cho các cảnh ban ngày.
    void drawOverlay(const Camera3D& cam, int width, int height) const;

    // Vật liệu theo đối tượng (đẩy vào shader lit).
    struct Mat {
        float spec{0.08f}, shininess{12.0f}, fresnel{0.04f}, sss{0.0f};
        float sparkle{0.0f}, cutoff{0.0f}, cover{0.0f}, emissive{0.0f};
        Color coverColor{255, 255, 255, 255};
    };

private:
    struct StoneAnim { float start; bool landed; };
    struct Particle {
        Vector3 pos, vel; Color color; float life, maxLife, size, gravity, drag, spin;
        int kind; // 0 tia sáng (cộng màu), 1 giấy màu, 2 pháo thăng thiên, 3 bụi / bọt nước
    };
    // Một vật trang trí tĩnh (cây, đá, bụi dương xỉ...) dùng mesh dùng chung.
    struct Prop {
        int mesh; int tex; Mat mat; Vector3 pos; float yaw; Vector3 scale; Color tint;
        float sway; float phase; bool caster;
    };
    struct Firefly { Vector3 center; float radius, phase, speed, height, size; };
    struct Flake { Vector3 pos; float speed, phase, size; };
    struct Bird { float radius, height, phase, speed, offset; Vector3 center; };
    struct Dolphin { Vector3 start; float heading, period, phase, length; float prevY; };
    struct StoneDraw { core::Cell cell; Matrix world; Color tint; float glow; Vector3 pos; float lift; };

    ThemeId current{ThemeId::NightForest};
    bool loaded{false};
    std::string assetDir;

    // Shader + vị trí uniform.
    Shader lit{}, depth{}, sky{}, water{};
    struct LitLocs {
        int viewPos, lightDir, lightColor, skyAmb, groundAmb, fogColor, fogDensity, exposure, matA, matB, coverColor, time,
            shadowMap, shadowOn, lightVP, shadowTexel, shadowRange, pointPos, pointColor;
    } L{};
    int depthCutoffLoc{-1};
    Material material{};          // vật liệu raylib dùng lại cho mọi DrawMesh
    bool depthPass{false};
    Mat lastMat{};
    bool lastMatValid{false};

    // Shadow map.
    unsigned int shadowFbo{0};
    Texture2D shadowDepth{};
    Matrix lightVP{};
    bool shadowReady{false};
    float shadowRange{30.0f};
    Vector3 shadowCenter{0, 0, 0};

    // Texture dùng chung (sinh bằng code).
    enum Tex { T_WHITE, T_WOOD, T_DARKWOOD, T_BOARD, T_DECK, T_BARK, T_PALMBARK, T_ROCK, T_PINE, T_LEAF, T_FROND, T_FERN,
               T_GROUND, T_GLOW, T_RING, T_FRAME, T_FRAMEEDGE, T_HEIGHT, T_COUNT };
    Texture2D tex[T_COUNT]{};
    Texture2D groundCache[THEME_COUNT]{};
    Font labelFont{};
    bool labelFontOwned{false};
    int boardTexRows{0}, boardTexCols{0};

    // Mesh cố định.
    Mesh skyDome{}, cubeMesh{}, stoneXMesh{}, stoneOMesh{}, frameMesh{}, boardTopMesh{}, legMesh{}, coneMesh{}, sphereMesh{},
        pinMesh{}, cylMesh{}, waterMesh{};
    // Mesh theo chủ đề (giải phóng khi đổi chủ đề).
    std::vector<Mesh> envMeshes;
    int terrainMesh{-1}, deckMesh{-1};
    std::vector<Prop> props;
    std::vector<Vector4> rockFoam;      // xz + bán kính: bọt sóng quanh ghềnh đá
    float heightMin{0}, heightMax{1}, terrainExtent{300};
    int gullBody{-1}, gullWingIn{-1}, gullWingOut{-1}, dolphinMesh{-1};

    std::vector<core::Cell> drawn;
    std::vector<StoneAnim> anims;
    int rows{0}, cols{0};
    std::vector<Particle> particles;
    std::vector<Firefly> fireflies;
    std::vector<Flake> flakes;
    std::vector<Bird> birds;
    std::vector<Dolphin> dolphins;
    std::vector<StoneDraw> stoneDraws;
    float pendingFireworks{0.0f}, nextRocket{0.0f};

    // ---- scene3d.cpp
    void setMat(const Mat& m);
    void drawMesh(const Mesh& mesh, Texture2D t, const Mat& m, Matrix world, Color tint);
    void setFrameUniforms(const Camera3D& cam);
    Vector3 lanternPos() const;
    void ensureBoardTexture();
    void collectStones(const BoardView& v);
    void drawBoardSet(bool depthOnly);
    void drawStonesSolid();
    void drawStoneOverlays(const Camera3D& cam, const BoardView& v);
    void drawFlat(Texture2D t, Vector3 center, float w, float d, Color c, float angle = 0.0f) const;
    void drawParticles(const Camera3D& cam);
    void launchRocket();
    // ---- world3d.cpp
    void buildEnvironment();
    void clearEnvironment();
    int addMesh(Mesh m);
    float groundHeight(float x, float z) const;
    void drawSkyDome(const Camera3D& cam);
    void drawWorld(const Camera3D& cam, bool depthOnly);
    void drawWater(const Camera3D& cam);
    void drawCreatures(bool depthOnly);
    void drawAmbient(const Camera3D& cam);
    void updateWorld(float dt);
};

Color stoneColor(core::Cell c);

} // namespace caro::view3d
