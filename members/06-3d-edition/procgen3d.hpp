#pragma once
#include "raylib.h"
#include <functional>
#include <vector>

// Thành viên 06 (bản 3D): sinh hình học và texture bằng code (procedural), không cần file asset 3D.
namespace caro::view3d::gen {

// ---------------------------------------------------------------- nhiễu
float hash2(int x, int y, int seed = 0);
float noise2(float x, float y, int seed = 0);                         // value noise, không lặp
float fbm2(float x, float y, int octaves, int seed = 0);
float tileNoise(float x, float y, int period, int seed = 0);          // lặp lại sau `period`
float tileFbm(float x, float y, int period, int octaves, int seed = 0);
float smooth01(float e0, float e1, float x);

// ---------------------------------------------------------------- dựng mesh
struct MeshBuilder {
    std::vector<float> pos, nor, uv;
    std::vector<unsigned char> col;
    void vertex(Vector3 p, Vector3 n, Vector2 t, Color c);
    void triangle(Vector3 a, Vector3 b, Vector3 c, Vector2 ta, Vector2 tb, Vector2 tc, Color col, bool flat = true,
                  Vector3 na = {0, 1, 0}, Vector3 nb = {0, 1, 0}, Vector3 nc = {0, 1, 0});
    // Tứ giác a-b-c-d (ngược chiều kim đồng hồ khi nhìn từ phía pháp tuyến).
    void quad(Vector3 a, Vector3 b, Vector3 c, Vector3 d, Vector2 ta, Vector2 tb, Vector2 tc, Vector2 td, Color col);
    void quadN(Vector3 a, Vector3 b, Vector3 c, Vector3 d, Vector3 n, Vector2 ta, Vector2 tb, Vector2 tc, Vector2 td, Color col);
    void append(const MeshBuilder& o, Matrix m);
    int count() const { return static_cast<int>(pos.size() / 3); }
    Mesh build() const; // tải lên GPU
};

// Ống tròn chạy theo một đường cong (thân cây, cành, thân dừa); radii cùng số phần tử với points.
void tube(MeshBuilder& b, const std::vector<Vector3>& points, const std::vector<float>& radii, int segments, Color c,
          float vRepeat, bool capTop = false);
// Thẻ (card) hình chữ nhật từ `base` theo hướng `along`, rộng theo `side`; pháp tuyến pha trộn với `bendNormal`.
void card(MeshBuilder& b, Vector3 base, Vector3 along, Vector3 side, float length, float width, Color c,
          Vector3 normalHint, float droop = 0.0f, Rectangle uvRect = {0, 0, 1, 1});

Mesh stoneX(float armHalf, float armHalfWidth, float height, float bevel);       // quân X liền khối, vát cạnh
Mesh beveledFrame(float innerHalfX, float innerHalfZ, const std::vector<Vector2>& profile); // khung bàn cờ ghép góc 45°
Mesh terrain(float extent, int res, const std::function<float(float, float)>& height,
             const std::function<Color(float, float, float)>& color, float uvTile);
Mesh waterGrid(float extent, int res);
Mesh rock(int seed, float roughness);
Mesh pine(int seed, float height, float radius);                        // tán lá kim nhiều tầng (alpha-cutout)
Mesh pineTrunk(int seed, float height, float radius);
Mesh broadleafCrown(int seed, float height, float radius, const std::vector<Color>& tints);
Mesh broadleafTrunk(int seed, float height);
Mesh palmTrunk(int seed, float height, Vector3& topOut);
Mesh palmCrown(int seed, int fronds, float length);
Mesh fernBush(int seed, int fronds, float length, Color tint);
Mesh birdBody();
Mesh birdWing(bool outer);
Mesh dolphin();
Mesh lathe(const std::vector<Vector2>& profile, int segments, Color c); // profile: (y, r)
Mesh starfish();

// ---------------------------------------------------------------- texture (ảnh CPU)
Image woodImage(int w, int h, Color light, Color dark, float rings, int seed);
Image boardTopImage(int cols, int rows, float margin, int pxPerUnit, Font font, Color light, Color dark);
Image deckImage(int size);
Image barkImage(int size, Color base, bool rings);
Image groundImage(int size, int kind); // 0 rừng đêm (rêu + đất), 1 cỏ nắng, 2 tuyết, 3 cát gợn sóng
Image rockImage(int size);
Image pineBoughImage(int w, int h);
Image leafClusterImage(int size);
Image palmFrondImage(int w, int h);
Image fernImage(int w, int h);
Image radialImage(int size, float power);
Image ringImage(int size, float radius, float width);
Image frameImage(int size, float fill = 0.2f);

} // namespace caro::view3d::gen
