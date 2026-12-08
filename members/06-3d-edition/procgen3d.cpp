#include "procgen3d.hpp"
#include "raymath.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <random>
#include <string>

namespace caro::view3d::gen {

// ====================================================================== nhiễu
float hash2(int x, int y, int seed) {
    std::uint32_t h = static_cast<std::uint32_t>(x) * 374761393u + static_cast<std::uint32_t>(y) * 668265263u +
                      static_cast<std::uint32_t>(seed) * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return (h & 0xFFFFFF) / static_cast<float>(0xFFFFFF);
}
static float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static float fade(float t) { return t * t * (3.0f - 2.0f * t); }
float noise2(float x, float y, int seed) {
    const int xi = static_cast<int>(std::floor(x)), yi = static_cast<int>(std::floor(y));
    const float fx = fade(x - xi), fy = fade(y - yi);
    return lerpf(lerpf(hash2(xi, yi, seed), hash2(xi + 1, yi, seed), fx), lerpf(hash2(xi, yi + 1, seed), hash2(xi + 1, yi + 1, seed), fx), fy);
}
float fbm2(float x, float y, int octaves, int seed) {
    float s = 0, a = 0.5f, norm = 0;
    for (int i = 0; i < octaves; ++i) { s += a * noise2(x, y, seed + i * 17); norm += a; x *= 2.03f; y *= 2.03f; a *= 0.5f; }
    return s / norm;
}
float tileNoise(float x, float y, int period, int seed) {
    const int xi = static_cast<int>(std::floor(x)), yi = static_cast<int>(std::floor(y));
    const float fx = fade(x - xi), fy = fade(y - yi);
    auto h = [&](int a, int b) { return hash2(((a % period) + period) % period, ((b % period) + period) % period, seed); };
    return lerpf(lerpf(h(xi, yi), h(xi + 1, yi), fx), lerpf(h(xi, yi + 1), h(xi + 1, yi + 1), fx), fy);
}
float tileFbm(float x, float y, int period, int octaves, int seed) {
    float s = 0, a = 0.5f, norm = 0;
    for (int i = 0; i < octaves; ++i) { s += a * tileNoise(x, y, period, seed + i * 31); norm += a; x *= 2; y *= 2; period *= 2; a *= 0.5f; }
    return s / norm;
}
float smooth01(float e0, float e1, float x) { float t = std::clamp((x - e0) / (e1 - e0), 0.0f, 1.0f); return t * t * (3 - 2 * t); }

// ====================================================================== mesh builder
void MeshBuilder::vertex(Vector3 p, Vector3 n, Vector2 t, Color c) {
    pos.insert(pos.end(), {p.x, p.y, p.z});
    nor.insert(nor.end(), {n.x, n.y, n.z});
    uv.insert(uv.end(), {t.x, t.y});
    col.insert(col.end(), {c.r, c.g, c.b, c.a});
}
void MeshBuilder::triangle(Vector3 a, Vector3 b, Vector3 c, Vector2 ta, Vector2 tb, Vector2 tc, Color cl, bool flat, Vector3 na, Vector3 nb, Vector3 nc) {
    Vector3 fn = Vector3CrossProduct(Vector3Subtract(b, a), Vector3Subtract(c, a));
    if (Vector3LengthSqr(fn) < 1e-14f) return;
    fn = Vector3Normalize(fn);
    if (flat) { na = nb = nc = fn; }
    else if (Vector3DotProduct(fn, Vector3Add(Vector3Add(na, nb), nc)) < 0) { // giữ chiều mặt trước khớp pháp tuyến
        std::swap(b, c); std::swap(tb, tc); std::swap(nb, nc);
    }
    vertex(a, na, ta, cl); vertex(b, nb, tb, cl); vertex(c, nc, tc, cl);
}
void MeshBuilder::quad(Vector3 a, Vector3 b, Vector3 c, Vector3 d, Vector2 ta, Vector2 tb, Vector2 tc, Vector2 td, Color cl) {
    triangle(a, b, c, ta, tb, tc, cl);
    triangle(a, c, d, ta, tc, td, cl);
}
void MeshBuilder::quadN(Vector3 a, Vector3 b, Vector3 c, Vector3 d, Vector3 n, Vector2 ta, Vector2 tb, Vector2 tc, Vector2 td, Color cl) {
    triangle(a, b, c, ta, tb, tc, cl, false, n, n, n);
    triangle(a, c, d, ta, tc, td, cl, false, n, n, n);
}
void MeshBuilder::append(const MeshBuilder& o, Matrix m) {
    Matrix nm = m; nm.m12 = nm.m13 = nm.m14 = 0;
    for (std::size_t i = 0; i < o.pos.size() / 3; ++i) {
        Vector3 p = Vector3Transform({o.pos[i * 3], o.pos[i * 3 + 1], o.pos[i * 3 + 2]}, m);
        Vector3 n = Vector3Normalize(Vector3Transform({o.nor[i * 3], o.nor[i * 3 + 1], o.nor[i * 3 + 2]}, nm));
        vertex(p, n, {o.uv[i * 2], o.uv[i * 2 + 1]}, {o.col[i * 4], o.col[i * 4 + 1], o.col[i * 4 + 2], o.col[i * 4 + 3]});
    }
}
Mesh MeshBuilder::build() const {
    Mesh m{};
    m.vertexCount = count();
    m.triangleCount = m.vertexCount / 3;
    m.vertices = static_cast<float*>(MemAlloc(sizeof(float) * pos.size()));
    m.normals = static_cast<float*>(MemAlloc(sizeof(float) * nor.size()));
    m.texcoords = static_cast<float*>(MemAlloc(sizeof(float) * uv.size()));
    m.colors = static_cast<unsigned char*>(MemAlloc(col.size()));
    std::memcpy(m.vertices, pos.data(), sizeof(float) * pos.size());
    std::memcpy(m.normals, nor.data(), sizeof(float) * nor.size());
    std::memcpy(m.texcoords, uv.data(), sizeof(float) * uv.size());
    std::memcpy(m.colors, col.data(), col.size());
    UploadMesh(&m, false);
    return m;
}

void tube(MeshBuilder& b, const std::vector<Vector3>& pts, const std::vector<float>& radii, int segs, Color c, float vRepeat, bool capTop) {
    const int n = static_cast<int>(pts.size());
    if (n < 2) return;
    std::vector<Vector3> T(n), N(n), B(n);
    for (int i = 0; i < n; ++i) T[i] = Vector3Normalize(Vector3Subtract(pts[std::min(i + 1, n - 1)], pts[std::max(i - 1, 0)]));
    Vector3 ref = std::fabs(T[0].x) < 0.9f ? Vector3{1, 0, 0} : Vector3{0, 0, 1};
    N[0] = Vector3Normalize(Vector3CrossProduct(T[0], ref));
    for (int i = 1; i < n; ++i) { // vận chuyển song song: không bị xoắn
        Vector3 v = Vector3Subtract(N[i - 1], Vector3Scale(T[i], Vector3DotProduct(N[i - 1], T[i])));
        N[i] = Vector3LengthSqr(v) > 1e-8f ? Vector3Normalize(v) : N[i - 1];
    }
    for (int i = 0; i < n; ++i) B[i] = Vector3CrossProduct(T[i], N[i]);
    std::vector<float> len(n, 0.0f);
    for (int i = 1; i < n; ++i) len[i] = len[i - 1] + Vector3Distance(pts[i], pts[i - 1]);
    auto ring = [&](int i, int s) {
        const float a = 2 * PI * s / segs;
        Vector3 dir = Vector3Add(Vector3Scale(N[i], std::cos(a)), Vector3Scale(B[i], std::sin(a)));
        return std::make_pair(Vector3Add(pts[i], Vector3Scale(dir, radii[i])), dir);
    };
    for (int i = 0; i + 1 < n; ++i)
        for (int s = 0; s < segs; ++s) {
            auto p00 = ring(i, s), p01 = ring(i, s + 1), p10 = ring(i + 1, s), p11 = ring(i + 1, s + 1);
            const float u0 = static_cast<float>(s) / segs, u1 = static_cast<float>(s + 1) / segs;
            const float v0 = len[i] * vRepeat, v1 = len[i + 1] * vRepeat;
            b.triangle(p00.first, p01.first, p11.first, {u0, v0}, {u1, v0}, {u1, v1}, c, false, p00.second, p01.second, p11.second);
            b.triangle(p00.first, p11.first, p10.first, {u0, v0}, {u1, v1}, {u0, v1}, c, false, p00.second, p11.second, p10.second);
        }
    if (capTop) {
        for (int s = 0; s < segs; ++s) {
            auto a = ring(n - 1, s), d = ring(n - 1, s + 1);
            b.triangle(pts[n - 1], a.first, d.first, {0.5f, 0.5f}, {0.5f, 0.5f}, {0.5f, 0.5f}, c, false, T[n - 1], T[n - 1], T[n - 1]);
        }
    }
}

void card(MeshBuilder& b, Vector3 base, Vector3 along, Vector3 side, float length, float width, Color c, Vector3 nh, float droop, Rectangle r) {
    const Vector3 down{0, -1, 0};
    Vector3 pts[3];
    for (int k = 0; k < 3; ++k) {
        const float s = k / 2.0f;
        pts[k] = Vector3Add(Vector3Add(base, Vector3Scale(along, length * s)), Vector3Scale(down, droop * s * s));
    }
    const Vector3 hs = Vector3Scale(side, width * 0.5f);
    nh = Vector3Normalize(nh);
    for (int k = 0; k < 2; ++k) {
        const float v0 = r.y + r.height * k / 2.0f, v1 = r.y + r.height * (k + 1) / 2.0f;
        Vector3 a = Vector3Subtract(pts[k], hs), bb = Vector3Add(pts[k], hs), cc = Vector3Add(pts[k + 1], hs), d = Vector3Subtract(pts[k + 1], hs);
        b.triangle(a, bb, cc, {r.x, v0}, {r.x + r.width, v0}, {r.x + r.width, v1}, c, false, nh, nh, nh);
        b.triangle(a, cc, d, {r.x, v0}, {r.x + r.width, v1}, {r.x, v1}, c, false, nh, nh, nh);
    }
}

// ====================================================================== quân X vát cạnh
Mesh stoneX(float L, float w, float h, float bev) {
    std::vector<Vector2> p = {{w, L}, {w, w}, {L, w}, {L, -w}, {w, -w}, {w, -L}, {-w, -L}, {-w, -w}, {-L, -w}, {-L, w}, {-w, w}, {-w, L}};
    float area = 0;
    for (std::size_t i = 0; i < p.size(); ++i) { auto a = p[i], c = p[(i + 1) % p.size()]; area += a.x * c.y - c.x * a.y; }
    if (area < 0) std::reverse(p.begin(), p.end());
    const float rot = PI / 4;
    for (auto& v : p) v = {v.x * std::cos(rot) - v.y * std::sin(rot), v.x * std::sin(rot) + v.y * std::cos(rot)};
    const int n = static_cast<int>(p.size());
    auto edgeN = [&](int i) { Vector2 a = p[i], c = p[(i + 1) % n]; Vector2 d = Vector2Normalize(Vector2Subtract(c, a)); return Vector2{d.y, -d.x}; };
    auto inset = [&](float d) {
        std::vector<Vector2> out(n);
        for (int i = 0; i < n; ++i) {
            Vector2 n1 = edgeN((i + n - 1) % n), n2 = edgeN(i);
            Vector2 m = Vector2Scale(Vector2Add(n1, n2), d / (1.0f + Vector2DotProduct(n1, n2)));
            out[i] = Vector2Subtract(p[i], m);
        }
        return out;
    };
    const std::vector<Vector2> layers[4] = {inset(bev), p, p, inset(bev)};
    const float ys[4] = {0.0f, bev, h - bev, h};
    MeshBuilder b;
    const Color c = WHITE;
    auto P = [&](int layer, int i) { return Vector3{layers[layer][i].x, ys[layer], layers[layer][i].y}; };
    for (int k = 0; k < 3; ++k)
        for (int i = 0; i < n; ++i) {
            const int j = (i + 1) % n;
            Vector2 en = edgeN(i);
            Vector3 hint{en.x, k == 0 ? -0.7f : k == 2 ? 0.7f : 0.0f, en.y};
            Vector3 a = P(k, i), bb = P(k, j), cc = P(k + 1, j), d = P(k + 1, i);
            Vector3 fn = Vector3CrossProduct(Vector3Subtract(bb, a), Vector3Subtract(cc, a));
            if (Vector3DotProduct(fn, hint) < 0) { std::swap(a, bb); std::swap(cc, d); }
            b.quad(a, bb, cc, d, {0, 0}, {1, 0}, {1, 1}, {0, 1}, c);
        }
    for (int i = 0; i < n; ++i) {
        const int j = (i + 1) % n;
        Vector3 top{0, h, 0}, bot{0, 0, 0};
        Vector3 a = P(3, i), bb = P(3, j);
        Vector3 fn = Vector3CrossProduct(Vector3Subtract(a, top), Vector3Subtract(bb, top));
        if (fn.y < 0) std::swap(a, bb);
        b.triangle(top, a, bb, {0.5f, 0.5f}, {0, 0}, {1, 0}, c);
        Vector3 a2 = P(0, i), b2 = P(0, j);
        fn = Vector3CrossProduct(Vector3Subtract(a2, bot), Vector3Subtract(b2, bot));
        if (fn.y > 0) std::swap(a2, b2);
        b.triangle(bot, a2, b2, {0.5f, 0.5f}, {0, 0}, {1, 0}, c);
    }
    return b.build();
}

// ====================================================================== khung bàn cờ vát cạnh, ghép góc 45°
Mesh beveledFrame(float hx, float hz, const std::vector<Vector2>& prof) {
    MeshBuilder b;
    auto cornerA = [&](int s, float d) -> Vector2 { // đầu cạnh
        switch (s) { case 0: return {-(hx + d), -(hz + d)}; case 1: return {hx + d, -(hz + d)}; case 2: return {hx + d, hz + d}; default: return {-(hx + d), hz + d}; }
    };
    auto cornerB = [&](int s, float d) -> Vector2 { return cornerA((s + 1) % 4, d); };
    const Vector2 outward[4] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    std::vector<float> plen(prof.size(), 0.0f);
    for (std::size_t j = 1; j < prof.size(); ++j) plen[j] = plen[j - 1] + Vector2Distance(prof[j], prof[j - 1]);
    for (int s = 0; s < 4; ++s)
        for (std::size_t j = 0; j + 1 < prof.size(); ++j) {
            const Vector2 p0 = prof[j], p1 = prof[j + 1];
            Vector2 a2 = cornerA(s, p0.x), b2 = cornerB(s, p0.x), c2 = cornerB(s, p1.x), d2 = cornerA(s, p1.x);
            Vector3 a{a2.x, p0.y, a2.y}, bb{b2.x, p0.y, b2.y}, cc{c2.x, p1.y, c2.y}, d{d2.x, p1.y, d2.y};
            const float dd = p1.x - p0.x, dy = p1.y - p0.y;
            Vector3 hint{outward[s].x * dy, -dd, outward[s].y * dy}; // pháp tuyến bên ngoài mặt cắt
            hint = Vector3Negate(hint);
            Vector3 fn = Vector3CrossProduct(Vector3Subtract(bb, a), Vector3Subtract(cc, a));
            const float lenA = (s % 2 == 0 ? hx : hz) * 2;
            Vector2 ta{0, plen[j]}, tb{lenA * 0.5f, plen[j]}, tc{lenA * 0.5f, plen[j + 1]}, td{0, plen[j + 1]};
            if (Vector3DotProduct(fn, hint) < 0) { std::swap(a, bb); std::swap(cc, d); std::swap(ta, tb); std::swap(tc, td); }
            b.quad(a, bb, cc, d, ta, tb, tc, td, WHITE);
        }
    return b.build();
}

// ====================================================================== địa hình, nước
Mesh terrain(float E, int res, const std::function<float(float, float)>& H, const std::function<Color(float, float, float)>& C, float tile) {
    MeshBuilder b;
    const float step = E / (res - 1);
    std::vector<Vector3> P(res * res), N(res * res);
    std::vector<Color> K(res * res);
    for (int i = 0; i < res; ++i)
        for (int j = 0; j < res; ++j) {
            const float x = -E / 2 + j * step, z = -E / 2 + i * step;
            const float h = H(x, z);
            P[i * res + j] = {x, h, z};
            N[i * res + j] = Vector3Normalize({H(x - 0.5f, z) - H(x + 0.5f, z), 1.0f, H(x, z - 0.5f) - H(x, z + 0.5f)});
            K[i * res + j] = C(x, z, h);
        }
    auto V = [&](int i, int j) { const int k = i * res + j; b.vertex(P[k], N[k], {P[k].x / tile, P[k].z / tile}, K[k]); };
    for (int i = 0; i + 1 < res; ++i)
        for (int j = 0; j + 1 < res; ++j) { // (i,j) (i+1,j) (i,j+1): hướng lên trên
            V(i, j); V(i + 1, j); V(i, j + 1);
            V(i, j + 1); V(i + 1, j); V(i + 1, j + 1);
        }
    return b.build();
}
Mesh waterGrid(float E, int res) {
    return terrain(E, res, [](float, float) { return 0.0f; }, [](float, float, float) { return WHITE; }, 1.0f);
}

// ====================================================================== đá
Mesh rock(int seed, float rough) {
    MeshBuilder b;
    const int R = 16, S = 26;
    auto P = [&](int i, int s) {
        const float th = PI * i / R, ph = 2 * PI * s / S;
        Vector3 d{std::sin(th) * std::cos(ph), std::cos(th), std::sin(th) * std::sin(ph)};
        float r = 1.0f + rough * (fbm2(d.x * 1.7f + 5, d.y * 1.7f + d.z * 1.3f, 5, seed) - 0.5f) * 1.8f;
        r += rough * 0.18f * (std::fabs(noise2(d.x * 6.0f + d.z * 2.0f, d.y * 6.0f, seed + 4) - 0.5f) - 0.25f); // gờ nứt
        r *= 1.0f - 0.25f * std::max(0.0f, -d.y); // đáy phẳng hơn
        return Vector3{d.x * r, d.y * r * 0.8f, d.z * r};
    };
    for (int i = 0; i < R; ++i)
        for (int s = 0; s < S; ++s) {
            Vector3 a = P(i, s), bb = P(i, s + 1), c = P(i + 1, s + 1), d = P(i + 1, s);
            const float u0 = static_cast<float>(s) / S, u1 = static_cast<float>(s + 1) / S, v0 = static_cast<float>(i) / R, v1 = static_cast<float>(i + 1) / R;
            Vector3 mid = Vector3Scale(Vector3Add(Vector3Add(a, bb), Vector3Add(c, d)), 0.25f);
            auto tri = [&](Vector3 x, Vector3 y, Vector3 z, Vector2 tx, Vector2 ty, Vector2 tz) {
                Vector3 fn = Vector3CrossProduct(Vector3Subtract(y, x), Vector3Subtract(z, x));
                if (Vector3DotProduct(fn, mid) < 0) { std::swap(y, z); std::swap(ty, tz); }
                b.triangle(x, y, z, tx, ty, tz, WHITE);
            };
            tri(a, bb, c, {u0 * 3, v0 * 2}, {u1 * 3, v0 * 2}, {u1 * 3, v1 * 2});
            tri(a, c, d, {u0 * 3, v0 * 2}, {u1 * 3, v1 * 2}, {u0 * 3, v1 * 2});
        }
    return b.build();
}

// ====================================================================== cây
Mesh pine(int seed, float H, float R) {
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> u(0, 1);
    MeshBuilder b;
    const int tiers = 14 + static_cast<int>(u(rng) * 3);
    const Vector3 up{0, 1, 0};
    for (int t = 0; t < tiers; ++t) {
        const float k = static_cast<float>(t) / tiers;
        const float y = H * 0.14f + k * H * 0.8f;
        const float r = R * std::pow(1.0f - k, 0.85f) + 0.3f;
        const int K = 8 + static_cast<int>(u(rng) * 3);
        for (int i = 0; i < K; ++i) {
            const float a = (i + u(rng) * 0.5f) / K * 2 * PI + t * 0.9f;
            const Vector3 out{std::cos(a), 0, std::sin(a)};
            const Vector3 along = Vector3Normalize({out.x, -0.22f - 0.18f * u(rng), out.z});
            const Vector3 side = Vector3Normalize(Vector3CrossProduct(along, up));
            const Vector3 vert = Vector3Normalize(Vector3CrossProduct(side, along));
            const unsigned char g = static_cast<unsigned char>(205 + u(rng) * 50);
            const Color tint{static_cast<unsigned char>(g * 0.92f), g, static_cast<unsigned char>(g * 0.9f), 255};
            const Vector3 nh = Vector3Add(Vector3Scale(out, 0.75f), Vector3Scale(up, 0.65f));
            const Vector3 base{out.x * 0.1f, y, out.z * 0.1f};
            const float len = r * (1.05f + 0.15f * u(rng)), wid = r * 0.8f;
            card(b, base, along, side, len, wid, tint, nh, r * 0.22f);
            card(b, base, along, vert, len * 0.92f, wid * 0.6f, tint, nh, r * 0.2f);
        }
    }
    for (int i = 0; i < 3; ++i) { // ngọn
        const float a = i * PI / 3;
        card(b, {0, H * 0.84f, 0}, {0, 1, 0}, {std::cos(a), 0, std::sin(a)}, H * 0.15f, 1.5f, {205, 220, 200, 255}, {std::cos(a), 0.6f, std::sin(a)});
    }
    return b.build();
}
Mesh pineTrunk(int seed, float H, float R) {
    MeshBuilder b;
    std::vector<Vector3> p;
    std::vector<float> r;
    for (int i = 0; i <= 8; ++i) {
        const float k = i / 8.0f;
        p.push_back({0.04f * std::sin(seed + k * 3), k * H * 0.82f - 0.3f, 0.04f * std::cos(seed * 2 + k * 2)});
        r.push_back(R * (1.0f - 0.85f * k) * (i == 0 ? 1.45f : i == 1 ? 1.12f : 1.0f));
    }
    tube(b, p, r, 10, WHITE, 0.35f);
    return b.build();
}
Mesh broadleafCrown(int seed, float H, float R, const std::vector<Color>& tints) {
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> u(0, 1);
    MeshBuilder b;
    const Vector3 center{0, H * 0.68f, 0};
    const int clumps = 10;
    for (int c = 0; c < clumps; ++c) {
        const float a = u(rng) * 2 * PI, e = (u(rng) - 0.35f) * 1.2f;
        const float d = R * (0.45f + 0.45f * u(rng));
        const Vector3 cc = Vector3Add(center, {std::cos(a) * d * std::cos(e), d * 0.75f * std::sin(e), std::sin(a) * d * std::cos(e)});
        const Color base = tints[static_cast<std::size_t>(u(rng) * tints.size()) % tints.size()];
        for (int k = 0; k < 13; ++k) {
            Vector3 along = Vector3Normalize({u(rng) - 0.5f, u(rng) - 0.5f, u(rng) - 0.5f});
            Vector3 side = Vector3Normalize(Vector3CrossProduct(along, Vector3Normalize({u(rng) - 0.5f, u(rng) - 0.5f + 0.01f, u(rng) - 0.5f})));
            const float size = R * (0.55f + 0.3f * u(rng));
            const Vector3 start = Vector3Subtract(Vector3Add(cc, {(u(rng) - 0.5f) * 0.6f, (u(rng) - 0.5f) * 0.5f, (u(rng) - 0.5f) * 0.6f}), Vector3Scale(along, size * 0.5f));
            const float j = 0.85f + 0.3f * u(rng);
            const Color tint{static_cast<unsigned char>(std::min(255.0f, base.r * j)), static_cast<unsigned char>(std::min(255.0f, base.g * j)),
                             static_cast<unsigned char>(std::min(255.0f, base.b * j)), 255};
            const Vector3 nh = Vector3Add(Vector3Normalize(Vector3Subtract(cc, center)), {0, 0.5f, 0});
            card(b, start, along, side, size, size, tint, nh);
        }
    }
    return b.build();
}
Mesh broadleafTrunk(int seed, float H) {
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> u(0, 1);
    MeshBuilder b;
    tube(b, {{0, -0.3f, 0}, {0, H * 0.25f, 0}, {0.1f, H * 0.5f, 0.05f}, {0.05f, H * 0.72f, 0}}, {0.42f, 0.3f, 0.24f, 0.12f}, 10, WHITE, 0.4f);
    for (int i = 0; i < 5; ++i) {
        const float a = i * 2 * PI / 5 + u(rng);
        const float y = H * (0.42f + 0.15f * u(rng));
        const Vector3 s{0, y, 0}, m{std::cos(a) * 0.9f, y + 0.8f, std::sin(a) * 0.9f}, e{std::cos(a) * 1.8f, y + 1.9f + u(rng), std::sin(a) * 1.8f};
        tube(b, {s, m, e}, {0.14f, 0.09f, 0.03f}, 6, WHITE, 0.4f);
    }
    return b.build();
}
Mesh palmTrunk(int seed, float H, Vector3& top) {
    MeshBuilder b;
    std::vector<Vector3> p;
    std::vector<float> r;
    const int n = 22;
    const float lean = 0.22f + 0.08f * std::sin(static_cast<float>(seed));
    for (int i = 0; i <= n; ++i) {
        const float k = static_cast<float>(i) / n;
        p.push_back({lean * H * k * k, k * H - 0.2f, 0.0f});
        r.push_back(0.3f * (1.0f - 0.32f * k) * (i % 2 ? 1.07f : 0.97f) * (i == 0 ? 1.35f : 1.0f));
    }
    top = p.back();
    tube(b, p, r, 12, WHITE, 0.5f);
    return b.build();
}
Mesh palmCrown(int seed, int fronds, float L) {
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> u(0, 1);
    MeshBuilder b;
    const Vector3 up{0, 1, 0};
    const Color young{176, 226, 96, 255}, dark{38, 112, 52, 255};
    for (int f = 0; f < fronds; ++f) {
        const float a = (f + u(rng) * 0.4f) / fronds * 2 * PI;
        const float lift = 0.25f + 0.5f * u(rng), len = L * (0.8f + 0.3f * u(rng));
        const Vector3 h{std::cos(a), 0, std::sin(a)};
        const int S = 10;
        std::vector<Vector3> c(S + 1);
        for (int j = 0; j <= S; ++j) {
            const float s = static_cast<float>(j) / S;
            c[j] = Vector3Add(Vector3Scale(h, len * s), Vector3Scale(up, len * (lift * std::sin(PI * s * 0.8f) - 0.55f * s * s)));
        }
        const float colorT = u(rng);
        for (int j = 0; j < S; ++j) {
            const float s0 = static_cast<float>(j) / S, s1 = static_cast<float>(j + 1) / S;
            auto width = [&](float s) { return len * 0.24f * std::pow(std::sin(PI * std::min(1.0f, s * 1.02f + 0.05f)), 0.55f); };
            const Vector3 t0 = Vector3Normalize(Vector3Subtract(c[j + 1], c[j]));
            const Vector3 side = Vector3Normalize(Vector3CrossProduct(t0, up));
            auto edge = [&](int k, float s, float sign) {
                return Vector3Add(Vector3Add(c[k], Vector3Scale(side, sign * width(s))), Vector3Scale(up, -width(s) * 0.28f));
            };
            const Color c0 = ColorLerp(young, dark, std::clamp(s0 * 0.8f + colorT * 0.4f, 0.0f, 1.0f));
            const Color c1 = ColorLerp(young, dark, std::clamp(s1 * 0.8f + colorT * 0.4f, 0.0f, 1.0f));
            const Vector3 nl = Vector3Normalize(Vector3Add(up, Vector3Scale(side, -0.4f))), nr = Vector3Normalize(Vector3Add(up, Vector3Scale(side, 0.4f)));
            // nửa trái (u 0 → 0.5) và nửa phải (0.5 → 1), gân lá ở giữa: lá gập hình chữ V.
            b.triangle(edge(j, s0, -1), c[j], c[j + 1], {0, s0}, {0.5f, s0}, {0.5f, s1}, c0, false, nl, nl, nl);
            b.triangle(edge(j, s0, -1), c[j + 1], edge(j + 1, s1, -1), {0, s0}, {0.5f, s1}, {0, s1}, c1, false, nl, nl, nl);
            b.triangle(c[j], edge(j, s0, 1), edge(j + 1, s1, 1), {0.5f, s0}, {1, s0}, {1, s1}, c0, false, nr, nr, nr);
            b.triangle(c[j], edge(j + 1, s1, 1), c[j + 1], {0.5f, s0}, {1, s1}, {0.5f, s1}, c1, false, nr, nr, nr);
        }
    }
    return b.build();
}
Mesh fernBush(int seed, int fronds, float L, Color tint) {
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> u(0, 1);
    MeshBuilder b;
    const Vector3 up{0, 1, 0};
    for (int f = 0; f < fronds; ++f) {
        const float a = (f + u(rng) * 0.6f) / fronds * 2 * PI;
        const Vector3 h{std::cos(a), 0, std::sin(a)};
        const float len = L * (0.7f + 0.4f * u(rng));
        const Vector3 along = Vector3Normalize(Vector3Add(Vector3Scale(h, 0.75f), Vector3Scale(up, 0.6f + 0.3f * u(rng))));
        const Vector3 side = Vector3Normalize(Vector3CrossProduct(along, up));
        const float j = 0.85f + 0.3f * u(rng);
        card(b, {0, 0, 0}, along, side, len, len * 0.42f,
             {static_cast<unsigned char>(std::min(255.0f, tint.r * j)), static_cast<unsigned char>(std::min(255.0f, tint.g * j)), static_cast<unsigned char>(std::min(255.0f, tint.b * j)), 255},
             Vector3Add(h, up), len * 0.55f);
    }
    return b.build();
}
Mesh lathe(const std::vector<Vector2>& prof, int segs, Color c) {
    MeshBuilder b;
    std::vector<Vector3> p;
    std::vector<float> r;
    for (auto& q : prof) { p.push_back({0, q.x, 0}); r.push_back(q.y); }
    tube(b, p, r, segs, c, 1.0f);
    return b.build();
}

// ====================================================================== động vật
Mesh birdBody() {
    MeshBuilder b;
    tube(b, {{0, 0, -0.45f}, {0, 0, -0.2f}, {0, 0.02f, 0.1f}, {0, 0.05f, 0.3f}, {0, 0.05f, 0.42f}}, {0.02f, 0.09f, 0.11f, 0.07f, 0.02f}, 8, WHITE, 1.0f);
    return b.build();
}
Mesh birdWing(bool outer) {
    MeshBuilder b;
    const Vector3 n{0, 1, 0};
    if (!outer) b.quadN({0, 0, -0.12f}, {0, 0, 0.14f}, {0.55f, 0, 0.1f}, {0.55f, 0, -0.16f}, n, {0, 0}, {0, 1}, {1, 1}, {1, 0}, WHITE);
    else b.quadN({0, 0, -0.16f}, {0, 0, 0.1f}, {0.6f, 0, -0.05f}, {0.62f, 0, -0.22f}, n, {0, 0}, {0, 1}, {1, 1}, {1, 0}, WHITE);
    return b.build();
}
Mesh dolphin() {
    MeshBuilder b;
    const float zs[] = {-1.25f, -1.05f, -0.7f, -0.3f, 0.1f, 0.45f, 0.75f, 0.92f, 1.05f, 1.22f};
    const float rs[] = {0.03f, 0.07f, 0.17f, 0.28f, 0.33f, 0.3f, 0.22f, 0.12f, 0.07f, 0.03f};
    std::vector<Vector3> p;
    std::vector<float> r;
    for (int i = 0; i < 10; ++i) { p.push_back({0, 0, zs[i]}); r.push_back(rs[i]); }
    MeshBuilder body;
    tube(body, p, r, 14, WHITE, 1.0f);
    // Bụng sáng màu hơn lưng.
    for (std::size_t i = 0; i < body.pos.size() / 3; ++i) {
        const float ny = body.nor[i * 3 + 1];
        const Color c = ny < -0.2f ? Color{214, 222, 230, 255} : Color{92, 112, 136, 255};
        body.col[i * 4] = c.r; body.col[i * 4 + 1] = c.g; body.col[i * 4 + 2] = c.b;
    }
    b.append(body, MatrixIdentity());
    const Color fin{84, 102, 126, 255};
    b.triangle({0, 0.25f, -0.25f}, {0, 0.25f, 0.2f}, {0, 0.62f, -0.32f}, {0, 0}, {1, 0}, {0, 1}, fin);
    b.triangle({0, 0.25f, 0.2f}, {0, 0.25f, -0.25f}, {0, 0.62f, -0.32f}, {0, 0}, {1, 0}, {0, 1}, fin);
    for (int s = -1; s <= 1; s += 2) {
        b.triangle({0, 0, -1.15f}, {s * 0.42f, 0, -1.45f}, {s * 0.08f, 0, -1.3f}, {0, 0}, {1, 0}, {0, 1}, fin);
        b.triangle({0, 0, -1.15f}, {s * 0.08f, 0, -1.3f}, {s * 0.42f, 0, -1.45f}, {0, 0}, {1, 0}, {0, 1}, fin);
        b.triangle({s * 0.2f, -0.12f, 0.35f}, {s * 0.48f, -0.25f, 0.1f}, {s * 0.2f, -0.12f, 0.12f}, {0, 0}, {1, 0}, {0, 1}, fin);
        b.triangle({s * 0.2f, -0.12f, 0.35f}, {s * 0.2f, -0.12f, 0.12f}, {s * 0.48f, -0.25f, 0.1f}, {0, 0}, {1, 0}, {0, 1}, fin);
    }
    return b.build();
}
Mesh starfish() {
    MeshBuilder b;
    const Vector3 top{0, 0.07f, 0};
    for (int i = 0; i < 10; ++i) {
        const float a0 = i * PI / 5, a1 = (i + 1) * PI / 5;
        const float r0 = i % 2 ? 0.16f : 0.45f, r1 = (i + 1) % 2 ? 0.16f : 0.45f;
        Vector3 p0{std::cos(a0) * r0, 0, std::sin(a0) * r0}, p1{std::cos(a1) * r1, 0, std::sin(a1) * r1};
        Vector3 fn = Vector3CrossProduct(Vector3Subtract(p0, top), Vector3Subtract(p1, top));
        if (fn.y < 0) std::swap(p0, p1);
        b.triangle(top, p0, p1, {0.5f, 0.5f}, {0, 0}, {1, 0}, WHITE);
    }
    return b.build();
}

// ====================================================================== texture
namespace {
struct Canvas {
    int w, h;
    std::vector<Color> px;
    Canvas(int W, int H, Color c) : w(W), h(H), px(static_cast<std::size_t>(W) * H, c) {}
    Color& at(int x, int y) { x = ((x % w) + w) % w; y = ((y % h) + h) % h; return px[static_cast<std::size_t>(y) * w + x]; }
    void blend(int x, int y, Color c, float a, bool wrap = true) {
        if (!wrap && (x < 0 || y < 0 || x >= w || y >= h)) return;
        Color& d = at(x, y);
        a = std::clamp(a * c.a / 255.0f, 0.0f, 1.0f);
        const float da = d.a / 255.0f;
        const float oa = a + da * (1 - a);
        if (oa <= 0) return;
        d.r = static_cast<unsigned char>((c.r * a + d.r * da * (1 - a)) / oa);
        d.g = static_cast<unsigned char>((c.g * a + d.g * da * (1 - a)) / oa);
        d.b = static_cast<unsigned char>((c.b * a + d.b * da * (1 - a)) / oa);
        d.a = static_cast<unsigned char>(oa * 255);
    }
    void line(float x0, float y0, float x1, float y1, float th, Color c, bool wrap = true) {
        const float len = std::max(1.0f, std::hypot(x1 - x0, y1 - y0));
        const int steps = static_cast<int>(len * 1.5f);
        for (int i = 0; i <= steps; ++i) {
            const float t = static_cast<float>(i) / steps;
            const float x = x0 + (x1 - x0) * t, y = y0 + (y1 - y0) * t;
            const float r = th * 0.5f;
            for (int yy = static_cast<int>(std::floor(y - r - 1)); yy <= static_cast<int>(std::ceil(y + r + 1)); ++yy)
                for (int xx = static_cast<int>(std::floor(x - r - 1)); xx <= static_cast<int>(std::ceil(x + r + 1)); ++xx) {
                    const float d = std::hypot(xx + 0.5f - x, yy + 0.5f - y);
                    const float a = std::clamp(r + 0.5f - d, 0.0f, 1.0f);
                    if (a > 0) blend(xx, yy, c, a, wrap);
                }
        }
    }
    void ellipse(float cx, float cy, float rx, float ry, float rot, Color c, bool wrap = true) {
        const float R = std::max(rx, ry) + 1;
        const float cs = std::cos(rot), sn = std::sin(rot);
        for (int yy = static_cast<int>(cy - R); yy <= static_cast<int>(cy + R); ++yy)
            for (int xx = static_cast<int>(cx - R); xx <= static_cast<int>(cx + R); ++xx) {
                const float dx = xx + 0.5f - cx, dy = yy + 0.5f - cy;
                const float lx = dx * cs + dy * sn, ly = -dx * sn + dy * cs;
                const float d = std::sqrt((lx * lx) / (rx * rx) + (ly * ly) / (ry * ry));
                const float a = std::clamp((1.0f - d) * std::min(rx, ry) + 0.5f, 0.0f, 1.0f);
                if (a > 0) blend(xx, yy, c, a, wrap);
            }
    }
    Image image() const {
        Image img = GenImageColor(w, h, BLANK);
        std::memcpy(img.data, px.data(), px.size() * sizeof(Color));
        return img;
    }
};
Color mixC(Color a, Color b, float t) { return ColorLerp(a, b, std::clamp(t, 0.0f, 1.0f)); }
Color scaleC(Color c, float k) { return {static_cast<unsigned char>(std::clamp(c.r * k, 0.0f, 255.0f)), static_cast<unsigned char>(std::clamp(c.g * k, 0.0f, 255.0f)), static_cast<unsigned char>(std::clamp(c.b * k, 0.0f, 255.0f)), c.a}; }
Color woodAt(float u, float v, Color light, Color dark, float rings, int seed) {
    const float n = fbm2(u * 3.0f, v * 14.0f, 4, seed) * 0.9f;
    const float g = 0.5f + 0.5f * std::sin((v * rings + n * 2.2f) * PI);
    const float fine = 0.9f + 0.1f * noise2(u * 220.0f, v * 7.0f, seed + 3);
    const float knots = std::pow(std::max(0.0f, fbm2(u * 2.0f, v * 4.0f, 2, seed + 9) - 0.62f) * 4.0f, 2.0f);
    return scaleC(mixC(light, dark, 0.3f * g + 0.7f * g * g * g + knots * 0.6f), fine);
}
} // namespace

Image woodImage(int w, int h, Color light, Color dark, float rings, int seed) {
    Canvas c(w, h, BLANK);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) c.px[static_cast<std::size_t>(y) * w + x] = woodAt(static_cast<float>(x) / w, static_cast<float>(y) / h, light, dark, rings, seed);
    return c.image();
}

Image boardTopImage(int cols, int rows, float m, int PX, Font font, Color light, Color dark) {
    const int W = static_cast<int>((cols + 2 * m) * PX), H = static_cast<int>((rows + 2 * m) * PX);
    Canvas c(W, H, BLANK);
    const float gw = PX * 0.019f;       // nửa bề rộng rãnh
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            const float ux = (x + 0.5f) / PX - m, uy = (y + 0.5f) / PX - m; // toạ độ theo ô
            Color col = woodAt(ux / (cols + 2 * m) * 0.7f, (uy + 0.12f * ux) / (rows + 2 * m) * 0.45f, light, dark, 34.0f, 5);
            float shade = 1.0f;
            const bool inX = ux > -0.02f && ux < cols + 0.02f, inY = uy > -0.02f && uy < rows + 0.02f;
            if (inX && inY) {
                const float lx = std::round(ux), ly = std::round(uy);
                const float dx = (ux - lx) * PX, dy = (uy - ly) * PX;
                const bool vx = lx >= 0 && lx <= cols, vy = ly >= 0 && ly <= rows;
                float groove = 0.0f, rim = 0.0f;
                if (vx) { groove = std::max(groove, smooth01(gw + 0.9f, gw - 0.9f, std::fabs(dx))); if (dx > gw && dx < gw + 2.2f) rim = std::max(rim, 1.0f - (dx - gw) / 2.2f); }
                if (vy) { groove = std::max(groove, smooth01(gw + 0.9f, gw - 0.9f, std::fabs(dy))); if (dy > gw && dy < gw + 2.2f) rim = std::max(rim, 1.0f - (dy - gw) / 2.2f); }
                // Rãnh khắc: lòng rãnh tối, mép dưới-phải bắt sáng.
                col = mixC(col, {62, 34, 16, 255}, 0.86f * groove);
                shade *= 1.0f + 0.2f * rim * (1.0f - groove);
            }
            // Viền khắc quanh vùng chơi.
            const float bx = std::min(std::fabs(ux + 0.18f), std::fabs(ux - cols - 0.18f));
            const float by = std::min(std::fabs(uy + 0.18f), std::fabs(uy - rows - 0.18f));
            if ((bx * PX < 1.6f && uy > -0.2f && uy < rows + 0.2f) || (by * PX < 1.6f && ux > -0.2f && ux < cols + 0.2f)) shade *= 0.62f;
            c.px[static_cast<std::size_t>(y) * W + x] = scaleC(col, shade);
        }
    // Hoshi: 4 điểm sao tại giao điểm + điểm giữa.
    const int k = cols >= 13 ? 3 : 2;
    const float hr = PX * 0.085f;
    const Color ink{58, 32, 16, 255};
    for (auto p : {Vector2{static_cast<float>(k), static_cast<float>(k)}, Vector2{static_cast<float>(cols - k), static_cast<float>(k)},
                   Vector2{static_cast<float>(k), static_cast<float>(rows - k)}, Vector2{static_cast<float>(cols - k), static_cast<float>(rows - k)},
                   Vector2{cols / 2.0f, rows / 2.0f}}) {
        const float cx = (p.x + m) * PX, cy = (p.y + m) * PX;
        c.ellipse(cx, cy, hr, hr, 0, ink, false);
    }
    Image img = c.image();
    // Toạ độ A.. (cột) và 1.. (hàng) dọc viền, chữ khắc: nét sáng lệch 1px rồi nét tối.
    const float fs = PX * 0.42f;
    auto stamp = [&](const std::string& s, float cx, float cy) {
        const Vector2 sz = MeasureTextEx(font, s.c_str(), fs, 0);
        const Vector2 p{cx - sz.x / 2, cy - sz.y / 2};
        ImageDrawTextEx(&img, font, s.c_str(), {p.x + 1.5f, p.y + 1.5f}, fs, 0, {255, 236, 200, 120});
        ImageDrawTextEx(&img, font, s.c_str(), p, fs, 0, {52, 26, 10, 255});
    };
    for (int col = 0; col < cols; ++col) {
        const std::string s(1, static_cast<char>('A' + col));
        stamp(s, (col + 0.5f + m) * PX, m * 0.42f * PX);
        stamp(s, (col + 0.5f + m) * PX, (rows + m + m * 0.58f) * PX);
    }
    for (int r = 0; r < rows; ++r) {
        const std::string s = std::to_string(r + 1);
        stamp(s, m * 0.45f * PX, (r + 0.5f + m) * PX);
        stamp(s, (cols + m + m * 0.55f) * PX, (r + 0.5f + m) * PX);
    }
    return img;
}

Image deckImage(int size) {
    Canvas c(size, size, BLANK);
    const int planks = 6;
    for (int y = 0; y < size; ++y)
        for (int x = 0; x < size; ++x) {
            const float v = static_cast<float>(y) / size * planks;
            const int p = static_cast<int>(v);
            const float f = v - p;
            Color col = woodAt(static_cast<float>(x) / size + p * 0.37f, f * 0.2f + p * 0.13f, {196, 150, 104, 255}, {150, 104, 66, 255}, 9.0f, 11 + p);
            col = scaleC(col, 0.9f + 0.2f * hash2(p, 3, 7));
            if (f < 0.035f || f > 0.965f) col = scaleC(col, 0.35f);
            else if (f < 0.07f) col = scaleC(col, 1.12f);
            c.px[static_cast<std::size_t>(y) * size + x] = col;
        }
    return c.image();
}

Image barkImage(int size, Color base, bool rings) {
    Canvas c(size, size, BLANK);
    for (int y = 0; y < size; ++y)
        for (int x = 0; x < size; ++x) {
            const float u = static_cast<float>(x) / size, v = static_cast<float>(y) / size;
            float k;
            if (!rings) {
                const float f = tileFbm(u * 8, v * 3, 8, 4, 21);
                const float ridge = 1.0f - std::fabs(tileNoise(u * 12 + f * 2, v * 2, 12, 22) * 2 - 1);
                k = 0.55f + 0.45f * std::pow(ridge, 3.0f) + 0.2f * (f - 0.5f);
                if (tileNoise(u * 10, v * 30, 10, 23) > 0.8f) k *= 0.6f;
            } else {
                const float band = std::fmod(v * 8.0f + tileNoise(u * 6, v * 8, 6, 24) * 0.25f, 1.0f);
                k = 0.75f + 0.25f * tileFbm(u * 6, v * 16, 6, 3, 25) - (band < 0.1f ? 0.35f : 0.0f) + (band > 0.1f && band < 0.2f ? 0.12f : 0.0f);
            }
            c.px[static_cast<std::size_t>(y) * size + x] = scaleC(base, k);
        }
    return c.image();
}

Image groundImage(int size, int kind) {
    Canvas c(size, size, BLANK);
    std::mt19937 rng(100 + kind);
    std::uniform_real_distribution<float> u(0, 1);
    for (int y = 0; y < size; ++y)
        for (int x = 0; x < size; ++x) {
            const float s = static_cast<float>(x) / size, t = static_cast<float>(y) / size;
            const float f = tileFbm(s * 4, t * 4, 4, 5, 40 + kind), g = tileNoise(s * 64, t * 64, 64, 41);
            Color col;
            switch (kind) {
            case 0: col = mixC({48, 38, 30, 255}, {40, 66, 40, 255}, smooth01(0.4f, 0.65f, f)); col = scaleC(col, 0.85f + 0.3f * g); break;
            case 1: col = mixC({84, 128, 50, 255}, {160, 162, 72, 255}, smooth01(0.35f, 0.75f, f)); col = scaleC(col, 0.85f + 0.25f * g); break;
            case 2: {
                const float rip = 0.5f + 0.5f * std::sin(2 * PI * (3 * s + 5 * t) + f * 6.0f);
                col = mixC({206, 220, 240, 255}, {246, 249, 255, 255}, 0.35f + 0.5f * f + 0.15f * rip);
                break;
            }
            default: {
                const float rip = 0.5f + 0.5f * std::sin(2 * PI * (6 * s + 2 * t) + tileFbm(s * 3, t * 3, 3, 3, 44) * 7.0f);
                col = mixC({214, 182, 128, 255}, {240, 214, 160, 255}, 0.3f + 0.45f * rip + 0.25f * f);
                col = scaleC(col, 0.92f + 0.14f * tileNoise(s * 160, t * 160, 160, 45));
                break;
            }
            }
            c.px[static_cast<std::size_t>(y) * size + x] = col;
        }
    if (kind == 0) { // lá kim rụng + đốm rêu
        for (int i = 0; i < 1600; ++i) {
            const float x = u(rng) * size, y = u(rng) * size, a = u(rng) * 2 * PI, l = 4 + u(rng) * 8;
            c.line(x, y, x + std::cos(a) * l, y + std::sin(a) * l, 1.0f, u(rng) < 0.5f ? Color{120, 76, 40, 200} : Color{70, 96, 46, 200});
        }
    } else if (kind == 1) { // ngọn cỏ
        for (int i = 0; i < 5000; ++i) {
            const float x = u(rng) * size, y = u(rng) * size, a = -PI / 2 + (u(rng) - 0.5f) * 1.2f, l = 5 + u(rng) * 9;
            const Color g = u(rng) < 0.3f ? Color{196, 190, 92, 210} : u(rng) < 0.5f ? Color{70, 120, 44, 210} : Color{112, 158, 64, 210};
            c.line(x, y, x + std::cos(a) * l, y + std::sin(a) * l, 1.1f, g);
        }
    } else if (kind == 3) { // vỏ sò vụn
        for (int i = 0; i < 260; ++i) c.ellipse(u(rng) * size, u(rng) * size, 1.2f + u(rng) * 1.6f, 1.0f + u(rng), u(rng) * 3, u(rng) < 0.5f ? Color{250, 238, 220, 200} : Color{180, 150, 110, 160});
    }
    return c.image();
}

Image rockImage(int size) {
    Canvas c(size, size, BLANK);
    for (int y = 0; y < size; ++y)
        for (int x = 0; x < size; ++x) {
            const float s = static_cast<float>(x) / size, t = static_cast<float>(y) / size;
            const float f = tileFbm(s * 4, t * 4, 4, 5, 60);
            const float crack = std::fabs(tileFbm(s * 3, t * 3, 3, 4, 61) - 0.5f);
            float k = 0.72f + 0.5f * (f - 0.5f) + 0.12f * tileNoise(s * 128, t * 128, 128, 62);
            if (crack < 0.012f) k *= 0.45f;
            Color col = scaleC({142, 136, 128, 255}, k);
            if (tileNoise(s * 20, t * 20, 20, 63) > 0.82f) col = mixC(col, {170, 160, 90, 255}, 0.4f);
            c.px[static_cast<std::size_t>(y) * size + x] = col;
        }
    return c.image();
}

Image pineBoughImage(int w, int h) {
    Canvas c(w, h, {40, 80, 50, 0});
    std::mt19937 rng(7);
    std::uniform_real_distribution<float> u(0, 1);
    const float cx = w * 0.5f;
    // Cành phụ hai bên, mỗi cành phủ lá kim -> viền răng cưa tự nhiên.
    for (int i = 0; i < 26; ++i) {
        const float t = 0.04f + i / 26.0f * 0.92f;
        const float y = t * h;
        const float span = w * 0.46f * std::sin(PI * (0.12f + 0.88f * t)) * (0.8f + 0.2f * u(rng));
        for (int s = -1; s <= 1; s += 2) {
            const float ex = cx + s * span, ey = y + span * 0.55f;
            c.line(cx, y, ex, ey, 2.0f, {60, 44, 30, 255}, false);
            c.ellipse((cx + ex) * 0.5f, (y + ey) * 0.5f, span * 0.42f, span * 0.16f, std::atan2(ey - y, ex - cx), {34, 74, 44, 255}, false);
            for (int k = 0; k < 18; ++k) {
                const float q = k / 18.0f;
                const float px = cx + (ex - cx) * q, py = y + (ey - y) * q;
                const float nl = (10 + u(rng) * 8) * (1.0f - 0.5f * q) * (w / 256.0f);
                for (int side = -1; side <= 1; side += 2) {
                    const float a = std::atan2(ey - y, ex - cx) + side * (0.9f + u(rng) * 0.3f);
                    const Color nc = mixC({28, 66, 40, 255}, {86, 134, 70, 255}, q * 0.7f + u(rng) * 0.3f);
                    c.line(px, py, px + std::cos(a) * nl, py + std::sin(a) * nl, 2.2f, nc, false);
                }
            }
        }
    }
    c.line(cx, 0, cx, h * 0.96f, 3.0f, {70, 50, 34, 255}, false);
    return c.image();
}

Image leafClusterImage(int size) {
    Canvas c(size, size, {200, 200, 200, 0});
    std::mt19937 rng(9);
    std::uniform_real_distribution<float> u(0, 1);
    for (int i = 0; i < 95; ++i) {
        const float a = u(rng) * 2 * PI, r = std::sqrt(u(rng)) * size * 0.4f;
        const float x = size / 2 + std::cos(a) * r, y = size / 2 + std::sin(a) * r;
        const float k = 0.7f + 0.3f * u(rng);
        const float rot = u(rng) * PI;
        const float L = size * (0.05f + 0.03f * u(rng));
        c.ellipse(x, y, L, L * 0.45f, rot, scaleC({255, 255, 255, 255}, k), false);
        c.line(x - std::cos(rot) * L * 0.8f, y - std::sin(rot) * L * 0.8f, x + std::cos(rot) * L * 0.8f, y + std::sin(rot) * L * 0.8f, 1.0f, scaleC({255, 255, 255, 255}, k * 0.7f), false);
    }
    return c.image();
}

Image palmFrondImage(int w, int h) {
    Canvas c(w, h, {60, 120, 50, 0});
    std::mt19937 rng(13);
    std::uniform_real_distribution<float> u(0, 1);
    const float cx = w * 0.5f;
    for (int i = 0; i < 60; ++i) {
        const float t = 0.03f + i / 60.0f * 0.95f;
        const float y = t * h;
        const float len = w * 0.5f * (0.75f + 0.25f * u(rng));
        for (int s = -1; s <= 1; s += 2) {
            const float ex = cx + s * len, ey = y + h * 0.07f;
            const Color lc = mixC({255, 255, 255, 255}, {200, 210, 190, 255}, u(rng));
            c.ellipse((cx + ex) * 0.5f, (y + ey) * 0.5f, len * 0.5f, 4.2f, std::atan2(ey - y, ex - cx), lc, false);
        }
    }
    c.line(cx, 0, cx, static_cast<float>(h), 4.0f, {214, 200, 140, 255}, false);
    return c.image();
}

Image fernImage(int w, int h) {
    Canvas c(w, h, {60, 120, 50, 0});
    const float cx = w * 0.5f;
    for (int i = 0; i < 22; ++i) {
        const float t = 0.05f + i / 22.0f * 0.9f;
        const float y = t * h;
        const float len = w * 0.48f * std::sin(PI * (0.1f + 0.9f * t));
        for (int s = -1; s <= 1; s += 2)
            for (int k = 0; k < 6; ++k) {
                const float q = k / 6.0f;
                c.ellipse(cx + s * len * (0.15f + q * 0.8f), y + len * 0.25f * q, len * 0.12f, len * 0.07f, s * 0.6f, {255, 255, 255, 255}, false);
            }
    }
    c.line(cx, 0, cx, static_cast<float>(h), 2.5f, {220, 230, 200, 255}, false);
    return c.image();
}

Image radialImage(int size, float power) {
    Canvas c(size, size, BLANK);
    for (int y = 0; y < size; ++y)
        for (int x = 0; x < size; ++x) {
            const float d = std::hypot((x + 0.5f) / size - 0.5f, (y + 0.5f) / size - 0.5f) * 2.0f;
            const float a = std::pow(std::max(0.0f, 1.0f - d), power);
            c.px[static_cast<std::size_t>(y) * size + x] = {255, 255, 255, static_cast<unsigned char>(a * 255)};
        }
    return c.image();
}
Image ringImage(int size, float radius, float width) {
    Canvas c(size, size, BLANK);
    for (int y = 0; y < size; ++y)
        for (int x = 0; x < size; ++x) {
            const float d = std::hypot((x + 0.5f) / size - 0.5f, (y + 0.5f) / size - 0.5f) * 2.0f;
            const float a = std::exp(-std::pow((d - radius) / width, 2.0f));
            c.px[static_cast<std::size_t>(y) * size + x] = {255, 255, 255, static_cast<unsigned char>(a * 255)};
        }
    return c.image();
}
Image frameImage(int size, float fillAlpha) {
    Canvas c(size, size, BLANK);
    for (int y = 0; y < size; ++y)
        for (int x = 0; x < size; ++x) {
            const float dx = std::fabs((x + 0.5f) / size - 0.5f) * 2.0f, dy = std::fabs((y + 0.5f) / size - 0.5f) * 2.0f;
            const float corner = std::hypot(std::max(0.0f, dx - 0.72f), std::max(0.0f, dy - 0.72f));
            const float d = std::max(dx, dy) <= 0.72f ? std::max(dx, dy) : 0.72f + corner;
            const float edge = std::clamp(1.0f - std::fabs(d - 0.86f) / 0.045f, 0.0f, 1.0f);
            const float fill = d < 0.86f ? fillAlpha : 0.0f;
            c.px[static_cast<std::size_t>(y) * size + x] = {255, 255, 255, static_cast<unsigned char>(std::min(1.0f, edge + fill) * 255)};
        }
    return c.image();
}

} // namespace caro::view3d::gen
