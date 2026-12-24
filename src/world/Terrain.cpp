#include "Terrain.h"
#include "Ground.h"
#include "Roads.h"
#include "Water.h"
#include "../render/Renderer.h"
#include "../render/Png.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <thread>

namespace pm {
namespace {

// The sea bed is only drawn this far past the shore at full mesh density.
constexpr float kFineCell = 190.0f * 2.0f / 360.0f;

double nowSec() {
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}

template <class F> void parallel(int n, F f) {
    const int nt = (int)std::max(1u, std::min(std::thread::hardware_concurrency(), 16u));
    if (nt == 1 || n < 4) { for (int i = 0; i < n; ++i) f(i); return; }
    std::atomic<int> k(0);
    std::vector<std::thread> t;
    t.reserve((size_t)nt);
    for (int i = 0; i < nt; ++i)
        t.emplace_back([&] { for (;;) { const int j = k++; if (j >= n) break; f(j); } });
    for (std::thread& x : t) x.join();
}

// ------------------------------------------------------------------- noise ---
uint32_t hash2(int x, int y, int s) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)s * 2147483647u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    h *= 2246822519u;
    return h ^ (h >> 13);
}
float hashf(int x, int y, int s) { return (float)(hash2(x, y, s) & 0xffffff) / (float)0xffffff; }

float gradNoise(float x, float y, int seed, int period = 0) {
    const int xi = (int)std::floor(x), yi = (int)std::floor(y);
    const float fx = x - (float)xi, fy = y - (float)yi;
    const float u = smootherstep01(fx), v = smootherstep01(fy);
    auto wrap = [&](int a) { if (!period) return a; a %= period; return a < 0 ? a + period : a; };
    auto g = [&](int i, int j) {
        const float a = hashf(wrap(xi + i), wrap(yi + j), seed) * TWO_PI;
        return std::cos(a) * (fx - (float)i) + std::sin(a) * (fy - (float)j);
    };
    return lerpf(lerpf(g(0, 0), g(1, 0), u), lerpf(g(0, 1), g(1, 1), u), v) * 1.4f;
}
float fbm(float x, float y, int oct, int seed, int period = 0) {
    float s = 0.0f, a = 1.0f, n = 0.0f;
    for (int i = 0; i < oct; ++i) {
        s += a * gradNoise(x, y, seed + i * 19, period);
        n += a;
        a *= 0.5f; x *= 2.0f; y *= 2.0f; period *= 2;
    }
    return s / n;
}
float smooth(float a, float b, float x) { return smoothstep01((x - a) / (b - a)); }

struct Rand {
    uint32_t s;
    explicit Rand(uint32_t seed) : s(seed * 2654435761u + 0x9E3779B9u) {}
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s * 2685821657u; }
    float f() { return (float)(next() >> 8) / 16777216.0f; }
    float r(float a, float b) { return a + (b - a) * f(); }
};

float boxSdf(float dx, float dz, float hx, float hz) {
    const float qx = std::fabs(dx) - hx, qz = std::fabs(dz) - hz;
    const float ox = std::max(qx, 0.0f), oz = std::max(qz, 0.0f);
    return std::sqrt(ox * ox + oz * oz) + std::min(std::max(qx, qz), 0.0f);
}

int16_t s16(float v) { return (int16_t)(clampf(v, -1.0f, 1.0f) * 32767.0f); }
uint8_t u8(float v) { return (uint8_t)(saturate(v) * 255.0f + 0.5f); }

// Distance ranges the signed channels are stored in, mirrored in terrain.hlsl.
constexpr float kPathRange = 1.5f, kHardRange = 4.0f, kPropRange = 2.0f;

// ---------------------------------------------------------------- the sets ---
// Order is the texture array's, and terrain.hlsl knows it by the same names.
struct LayerDef {
    const char* name;
    float tileX, tileY;     // metres the set covers
    float relief;           // metres from the lowest to the highest texel
    float mean[3];          // linear mean of the colour map
};
const LayerDef kLayers[] = {
    { "soil",     1.20f, 1.2000f, 0.0123f, { 0.052f, 0.030f, 0.017f } },
    { "dirt",     1.60f, 1.6000f, 0.0060f, { 0.181f, 0.122f, 0.071f } },
    { "gravel",   1.00f, 1.0000f, 0.0221f, { 0.178f, 0.156f, 0.129f } },
    { "litter",   1.40f, 1.4000f, 0.0288f, { 0.080f, 0.048f, 0.024f } },
    { "turf",     1.30f, 1.3000f, 0.0323f, { 0.061f, 0.088f, 0.014f } },
    { "hexpaver", 1.60f, 1.7321f, 0.0078f, { 0.121f, 0.116f, 0.110f } },
    { "sett",     1.28f, 0.9200f, 0.0179f, { 0.180f, 0.165f, 0.150f } },
    { "sand_dry", 1.80f, 1.8000f, 0.0107f, { 0.425f, 0.320f, 0.184f } },
    { "sand_wet", 1.80f, 1.8000f, 0.0040f, { 0.204f, 0.143f, 0.079f } },
};
constexpr int kLayerCount = (int)(sizeof(kLayers) / sizeof(kLayers[0]));

struct CBTerrain {
    float map[4];                    // x 1/(2 half), y turf LOD, zw plaza centre
    float plaza[4];                  // x radius, y has a plaza, z sand from, w sand full
    float range[4];                  // path, hard, prop, 1 / grass draw distance
    float layer[16][4];              // xy tiles per metre, z relief, w unused
    float mean[16][4];
};

} // namespace

template <class T> static void safeRelease(T*& p) { if (p) { p->Release(); p = nullptr; } }

struct CityTerrain::Gpu {
    GpuMesh    mesh;
    GpuProgram scene, prepass;
    ID3D11Texture2D *albedoTex = nullptr, *surfTex = nullptr, *c0Tex = nullptr, *c1Tex = nullptr, *noiseTex = nullptr;
    ID3D11ShaderResourceView *albedo = nullptr, *surf = nullptr, *c0 = nullptr, *c1 = nullptr, *noise = nullptr;
    ID3D11SamplerState *wrap = nullptr, *clamp = nullptr;
    ID3D11Buffer* cb = nullptr;
    void release() {
        mesh.release(); scene.release(); prepass.release();
        safeRelease(albedo); safeRelease(surf); safeRelease(c0); safeRelease(c1); safeRelease(noise);
        safeRelease(albedoTex); safeRelease(surfTex); safeRelease(c0Tex); safeRelease(c1Tex); safeRelease(noiseTex);
        safeRelease(wrap); safeRelease(clamp); safeRelease(cb);
    }
};

CityTerrain::~CityTerrain() { releaseGpu(); }

void CityTerrain::clear() {
    m_solids.clear(); m_trees.clear(); m_trails.clear();
    m_c0.clear(); m_c1.clear();
}

void CityTerrain::addSolid(const Vec3& center, const Vec3& half, float yaw) {
    if (center.y - half.y > 0.6f) return;            // a cornice shades the ground, it does not stand on it
    m_solids.push_back(Solid{ center, half, yaw });
}
void CityTerrain::addTree(const Vec3& base, float crownRadius, float trunkRadius) {
    m_trees.push_back(Tree{ base, crownRadius, trunkRadius });
}
void CityTerrain::addTrail(const Vec3& a, const Vec3& b, float width, float strength) {
    m_trails.push_back(Trail{ a, b, width, strength });
}

float CityTerrain::shoreDistance(float x, float z) const {
    return m_water ? m_water->shoreDistance(x, z) : -100.0f;
}

float CityTerrain::heightAt(float x, float z) const {
    return m_water ? m_water->bedHeight(x, z) : 0.0f;
}

// =================================== masks ===================================
// People do not walk round a lawn. The trails are chords between two points on
// the walks, taken when most of the chord is on grass - which is exactly the set
// of short cuts a park has - bent a little and trodden unevenly.
void CityTerrain::makeTrails(const std::vector<float>& path, std::vector<float>& wear, int N, float cell) const {
    const float H = settings.halfSize;
    auto at = [&](float x, float z) {
        const int i = (int)((x + H) / cell), j = (int)((z + H) / cell);
        if (i < 1 || j < 1 || i >= N - 1 || j >= N - 1) return kPathRange;
        return path[(size_t)j * N + i];
    };
    auto stroke = [&](const Vec3& a, const Vec3& b, float width, float strength, uint32_t seed) {
        const float len = lengthXZ(b - a);
        if (len < 0.5f) return;
        const Vec3 d = (b - a) * (1.0f / len), side(-d.z, 0.0f, d.x);
        const float bow = (hashf((int)seed, 1, 7) - 0.5f) * 0.16f * len;
        const int steps = (int)(len / (cell * 0.7f)) + 2;
        for (int s = 0; s <= steps; ++s) {
            const float t = (float)s / (float)steps;
            const float off = bow * 4.0f * t * (1.0f - t) + 0.35f * gradNoise(t * len * 0.22f, (float)seed * 3.1f, 91);
            const Vec3 p = a + d * (t * len) + side * off;
            const float w = width * (1.0f + 0.45f * gradNoise(t * len * 0.5f, (float)seed, 93));
            const float k = strength * saturate(0.80f + 0.55f * gradNoise(t * len * 0.35f, (float)seed + 5.0f, 95));
            const int r = (int)(w * 2.2f / cell) + 2;
            const int ci = (int)((p.x + H) / cell), cj = (int)((p.z + H) / cell);
            for (int j = cj - r; j <= cj + r; ++j) for (int i = ci - r; i <= ci + r; ++i) {
                if (i < 0 || j < 0 || i >= N || j >= N) continue;
                const float dx = ((float)i + 0.5f) * cell - H - p.x, dz = ((float)j + 0.5f) * cell - H - p.z;
                const float q = std::sqrt(dx * dx + dz * dz) / w;
                float& o = wear[(size_t)j * N + i];
                o = std::max(o, k * smooth(1.9f, 0.25f, q));
            }
        }
    };
    for (size_t i = 0; i < m_trails.size(); ++i)
        stroke(m_trails[i].a, m_trails[i].b, m_trails[i].w, m_trails[i].s, 500u + (uint32_t)i);

    if (!m_ground || settings.trails <= 0) return;
    Rand g(0x7A11u);
    for (const Ground::Area& L : m_ground->lawns()) {
        std::vector<Vec3> rim;
        for (int tries = 0; tries < 6000 && rim.size() < 260; ++tries) {
            Vec3 p(g.r(L.x0, L.x1), 0.0f, g.r(L.z0, L.z1));
            if (std::fabs(at(p.x, p.z)) > 1.0f) continue;
            for (int k = 0; k < 6; ++k) {
                const float e = cell;
                const Vec3 gr(at(p.x + e, p.z) - at(p.x - e, p.z), 0.0f, at(p.x, p.z + e) - at(p.x, p.z - e));
                const float gl = lengthXZ(gr);
                if (gl < 1e-5f) break;
                p = p - gr * (at(p.x, p.z) / gl * 0.8f);
            }
            if (std::fabs(at(p.x, p.z)) < 0.15f) rim.push_back(p);
        }
        std::vector<Vec3> mids;
        for (int tries = 0; tries < 3000 && (int)mids.size() < settings.trails && rim.size() > 8; ++tries) {
            const Vec3 a = rim[(size_t)(g.f() * ((float)rim.size() - 0.01f))], b = rim[(size_t)(g.f() * ((float)rim.size() - 0.01f))];
            const float len = lengthXZ(b - a);
            if (len < 5.0f || len > 17.0f) continue;
            int off = 0;
            for (int k = 1; k < 16; ++k) {
                const Vec3 p = lerp(a, b, (float)k / 16.0f);
                if (at(p.x, p.z) > 0.6f) ++off;
            }
            if (off < 11) continue;
            const Vec3 m = (a + b) * 0.5f;
            bool crowded = false;
            for (const Vec3& o : mids) if (lengthXZ(o - m) < 4.2f) crowded = true;
            if (crowded) continue;
            stroke(a, b, g.r(0.22f, 0.42f), g.r(0.55f, 0.95f), 40u + (uint32_t)mids.size());
            mids.push_back(m);
        }
    }
}

void CityTerrain::bake() {
    const double t0 = nowSec();
    const int N = settings.maskSize;
    const float H = settings.halfSize, cell = 2.0f * H / (float)N;
    const size_t T = (size_t)N * (size_t)N;

    std::vector<float> path(T, kPathRange), hard(T, kHardRange), prop(T, kPropRange), bulk(T, kHardRange);
    std::vector<float> shade(T, 0.0f), wear(T, 0.0f);

    auto raster = [&](std::vector<float>& dst, float cx, float cz, float hx, float hz, float yaw, float range, float grow) {
        const float ca = std::cos(yaw), sa = std::sin(yaw);
        const float ex = std::fabs(ca) * hx + std::fabs(sa) * hz + range + grow;
        const float ez = std::fabs(sa) * hx + std::fabs(ca) * hz + range + grow;
        const int i0 = std::max(0, (int)((cx - ex + H) / cell)), i1 = std::min(N - 1, (int)((cx + ex + H) / cell));
        const int j0 = std::max(0, (int)((cz - ez + H) / cell)), j1 = std::min(N - 1, (int)((cz + ez + H) / cell));
        for (int j = j0; j <= j1; ++j) {
            const float dz = ((float)j + 0.5f) * cell - H - cz;
            float* row = dst.data() + (size_t)j * (size_t)N;
            for (int i = i0; i <= i1; ++i) {
                const float dx = ((float)i + 0.5f) * cell - H - cx;
                const float d = boxSdf(dx * ca - dz * sa, dx * sa + dz * ca, hx, hz) - grow;
                if (d < row[i]) row[i] = std::max(d, -range);
            }
        }
    };

    // ---- walks: the union of the rects Ground was given, and then the corners
    // of that union rounded off. A diagonal walk arrives as a staircase of
    // squares; blurring the distance is what makes it a diagonal again, and does
    // nothing at all to an edge that was straight to begin with.
    if (m_ground) {
        float x0 = 1e9f, z0 = 1e9f, x1 = -1e9f, z1 = -1e9f;
        for (const Ground::Area& r : m_ground->paths()) {
            raster(path, (r.x0 + r.x1) * 0.5f, (r.z0 + r.z1) * 0.5f, (r.x1 - r.x0) * 0.5f, (r.z1 - r.z0) * 0.5f, 0.0f, kPathRange, 0.0f);
            x0 = std::min(x0, r.x0); z0 = std::min(z0, r.z0); x1 = std::max(x1, r.x1); z1 = std::max(z1, r.z1);
        }
        if (x1 > x0) {
            const int i0 = std::max(0, (int)((x0 - 4.0f + H) / cell)), i1 = std::min(N - 1, (int)((x1 + 4.0f + H) / cell));
            const int j0 = std::max(0, (int)((z0 - 4.0f + H) / cell)), j1 = std::min(N - 1, (int)((z1 + 4.0f + H) / cell));
            const float sigma = 0.60f / cell;
            const int R = (int)(sigma * 2.6f) + 1;
            std::vector<float> k((size_t)R + 1);
            float sum = 0.0f;
            for (int i = 0; i <= R; ++i) { k[(size_t)i] = std::exp(-0.5f * sq((float)i / sigma)); sum += k[(size_t)i] * (i ? 2.0f : 1.0f); }
            for (float& v : k) v /= sum;
            std::vector<float> tmp = path;
            parallel(j1 - j0 + 1, [&](int jj) {
                const int j = j0 + jj;
                for (int i = i0; i <= i1; ++i) {
                    float s = 0.0f;
                    for (int q = -R; q <= R; ++q) s += k[(size_t)std::abs(q)] * path[(size_t)j * N + (size_t)std::min(std::max(i + q, 0), N - 1)];
                    tmp[(size_t)j * N + i] = s;
                }
            });
            parallel(j1 - j0 + 1, [&](int jj) {
                const int j = j0 + jj;
                for (int i = i0; i <= i1; ++i) {
                    float s = 0.0f;
                    for (int q = -R; q <= R; ++q) s += k[(size_t)std::abs(q)] * tmp[(size_t)std::min(std::max(j + q, 0), N - 1) * N + (size_t)i];
                    path[(size_t)j * N + i] = s;
                }
            });
        }
        // The plaza is a circle and can be exactly one.
        if (m_hasPlaza) {
            const float R = settings.plazaRadius;
            const int r = (int)((R + 3.0f) / cell);
            const int ci = (int)((m_plaza.x + H) / cell), cj = (int)((m_plaza.z + H) / cell);
            for (int j = std::max(0, cj - r); j <= std::min(N - 1, cj + r); ++j)
                for (int i = std::max(0, ci - r); i <= std::min(N - 1, ci + r); ++i) {
                    const float dx = ((float)i + 0.5f) * cell - H - m_plaza.x, dz = ((float)j + 0.5f) * cell - H - m_plaza.z;
                    float& o = path[(size_t)j * N + i];
                    o = std::min(o, clampf(std::sqrt(dx * dx + dz * dz) - R, -kPathRange, kPathRange));
                }
        }
        if (const RoadNet* net = m_ground->roads()) {
            const float w = settings.pavementWidth;
            for (int l = 0; l < net->linkCount(); ++l) {
                const RoadLink& L = net->link(l);
                const Vec3 a = net->node(L.a).pos, b = net->node(L.b).pos, c = (a + b) * 0.5f;
                raster(hard, c.x, c.z, L.halfWidth(), lengthXZ(b - a) * 0.5f, std::atan2(b.x - a.x, b.z - a.z), kHardRange, w);
            }
            for (int n = 0; n < net->nodeCount(); ++n) {
                const RoadNode& Q = net->node(n);
                float half = Q.radius * 0.5f;
                for (int i = 0; i < Q.legs; ++i) half = std::max(half, net->link(Q.leg[i]).halfWidth());
                raster(hard, Q.pos.x, Q.pos.z, half, half, 0.0f, kHardRange, w);
            }
        }
    }

    // ---- things that stand on it
    for (const Solid& s : m_solids) {
        const bool building = std::min(s.h.x, s.h.z) > 1.6f && s.h.y > 1.4f;
        if (building) {
            raster(hard, s.c.x, s.c.z, s.h.x, s.h.z, s.yaw, kHardRange, 0.02f);
            raster(bulk, s.c.x, s.c.z, s.h.x, s.h.z, s.yaw, kHardRange, 0.0f);
        } else {
            raster(prop, s.c.x, s.c.z, s.h.x, s.h.z, s.yaw, kPropRange, 0.015f);
            // Where people sit and stand, the grass does not. A rail or a post
            // is only strimmed round.
            if (std::min(s.h.x, s.h.z) > 0.2f && s.h.y > 0.18f && s.h.y < 2.5f) {
                const float grow = 1.15f;
                const float ca = std::cos(s.yaw), sa = std::sin(s.yaw);
                const float e = std::max(s.h.x, s.h.z) * 1.5f + grow;
                const int i0 = std::max(0, (int)((s.c.x - e + H) / cell)), i1 = std::min(N - 1, (int)((s.c.x + e + H) / cell));
                const int j0 = std::max(0, (int)((s.c.z - e + H) / cell)), j1 = std::min(N - 1, (int)((s.c.z + e + H) / cell));
                for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) {
                    const float dx = ((float)i + 0.5f) * cell - H - s.c.x, dz = ((float)j + 0.5f) * cell - H - s.c.z;
                    const float d = boxSdf(dx * ca - dz * sa, dx * sa + dz * ca, s.h.x, s.h.z);
                    float& o = wear[(size_t)j * N + i];
                    o = std::max(o, 0.85f * smooth(grow, 0.15f, d));
                }
            }
        }
    }
    for (const Tree& t : m_trees) {
        raster(prop, t.p.x, t.p.z, t.trunk * 0.7f, t.trunk * 0.7f, 0.0f, kPropRange, t.trunk * 0.3f);
        const float reach = std::max(t.crown * 2.3f, 1.6f);
        const int r = (int)(reach / cell) + 1;
        const int ci = (int)((t.p.x + H) / cell), cj = (int)((t.p.z + H) / cell);
        for (int j = std::max(0, cj - r); j <= std::min(N - 1, cj + r); ++j)
            for (int i = std::max(0, ci - r); i <= std::min(N - 1, ci + r); ++i) {
                const float dx = ((float)i + 0.5f) * cell - H - t.p.x, dz = ((float)j + 0.5f) * cell - H - t.p.z;
                float& o = shade[(size_t)j * N + i];
                const float k = smooth(reach, t.trunk, std::sqrt(dx * dx + dz * dz));
                o = 1.0f - (1.0f - o) * (1.0f - k);
            }
    }

    makeTrails(path, wear, N, cell);

    // ---- and the cover that grows out of all that
    m_c0.assign(T * 4, 0);
    m_c1.assign(T * 4, 0);
    const bool haveLawns = m_ground && !m_ground->lawns().empty();
    parallel(N, [&](int j) {
        const float z = ((float)j + 0.5f) * cell - H;
        for (int i = 0; i < N; ++i) {
            const float x = ((float)i + 0.5f) * cell - H;
            const size_t o = (size_t)j * N + (size_t)i;
            const float dp = path[o], dh = hard[o], ds = prop[o], db = bulk[o];

            float lawn = 0.0f;                          // 1 inside a lawn, soft over half a metre
            if (haveLawns)
                for (const Ground::Area& L : m_ground->lawns()) {
                    const float d = boxSdf(x - (L.x0 + L.x1) * 0.5f, z - (L.z0 + L.z1) * 0.5f, (L.x1 - L.x0) * 0.5f, (L.z1 - L.z0) * 0.5f);
                    lawn = std::max(lawn, smooth(0.5f, -0.1f, d));
                }

            const float n1 = fbm(x * 0.075f, z * 0.075f, 3, 11);       // fields
            const float n2 = fbm(x * 0.31f, z * 0.31f, 3, 23);         // patches
            const float n3 = fbm(x * 1.15f, z * 1.15f, 3, 37);         // tufts
            const float sh = shade[o];

            // --- inside a park
            float edge = std::exp(-sq(std::max(dp, 0.0f) / 0.40f)) * saturate(-0.05f + 1.7f * n2 + 0.6f * n3);
            float w = std::max(wear[o] * saturate(0.98f + 0.55f * n3 + 0.25f * n2), edge * 0.85f);
            const float strim = std::exp(-sq(std::max(ds, 0.0f) / 0.22f));
            float turfL = 1.0f - 0.80f * smooth(0.34f, 0.66f, n2 + 0.35f * n3);
            turfL -= sh * (0.18f + 0.55f * smooth(0.0f, 0.45f, n2 + 0.4f * n3)) * smooth(0.2f, 1.0f, sh);
            turfL -= smooth(0.30f, 0.62f, sh * sh + 0.42f * n2 + 0.22f * n3) * smooth(0.10f, 0.35f, sh) * 0.85f;   // roots take the ground by the trunk
            turfL = saturate(turfL) * saturate(1.0f - 1.15f * w);
            float wildL = saturate(strim * 0.85f + 0.75f * smooth(0.08f, 0.42f, n1 + 0.45f * n2) * (1.0f - w) + 0.35f * sh * smooth(0.0f, 0.5f, n3));
            wildL *= 1.0f - 0.8f * smooth(0.25f, 0.05f, std::max(dp, 0.0f)) * 0.5f;
            float litL = saturate(sh * 1.15f * saturate(0.42f + 0.9f * n2 + 0.5f * n3));
            litL = std::max(litL, 0.55f * std::exp(-sq(std::max(dp, 0.0f) / 0.22f)) * saturate(0.15f + 1.2f * n2 + 0.6f * n3) * smooth(0.02f, 0.5f, sh + 0.25f * n1));

            // --- lots and yards: whatever came up by itself
            float turfY = smooth(-0.20f, 0.34f, n1 * 0.9f + n2 * 0.7f + 0.18f) * 0.88f + 0.30f * smooth(0.0f, 0.5f, n3 + n2);
            turfY -= 0.45f * smooth(1.5f, 0.1f, std::max(dh, 0.0f)) * saturate(0.6f + n2);
            float weeds = smooth(0.75f, 0.05f, std::max(db, 0.0f)) * smooth(-0.15f, 0.35f, n2 + 0.5f * n3);
            turfY = saturate(std::max(turfY, weeds * 0.9f));
            float wY = saturate(0.62f + 0.9f * n2 - 0.5f * n1);
            turfY *= saturate(1.0f - 0.85f * wY * smooth(0.0f, 0.4f, n2));
            float wildY = saturate(0.25f + 0.9f * n1 + 0.4f * n3 + weeds * 0.7f + 0.4f * strim);
            float litY = saturate(sh * 0.9f + 0.75f * smooth(0.8f, 0.0f, std::max(db, 0.0f)) * saturate(0.1f + 1.1f * n2 + 0.5f * n3));
            float gravelY = saturate(smooth(0.9f, 0.15f, std::max(db, 0.0f)) * saturate(0.3f + 0.9f * n2 - weeds) + 0.8f * smooth(0.18f, 0.5f, -n1 + 0.35f * n2));

            float turf = lerpf(turfY, turfL, lawn), wr = lerpf(wY, w, lawn), wild = lerpf(wildY, wildL, lawn);
            float lit = lerpf(litY, litL, lawn), gravel = gravelY * (1.0f - lawn);

            // --- the coast: grass gives out, then the soil does
            const float shore = shoreDistance(x, z) + 1.6f * n2 + 0.7f * n3;
            const float sand = smooth(settings.sandFrom, settings.sandFull, shore);
            turf *= 1.0f - smooth(settings.sandFrom - 5.0f, settings.sandFull + 1.0f, shore);
            turf = std::max(turf, 0.34f * smooth(0.22f, 0.5f, n3 + 0.5f * n2) * smooth(settings.sandFrom - 6.0f, settings.sandFrom, shore) * smooth(settings.sandFull + 2.0f, settings.sandFull - 1.0f, shore));
            wild = std::max(wild, smooth(settings.sandFrom - 6.0f, settings.sandFrom + 1.0f, shore));
            wr = std::max(wr, 0.95f * smooth(settings.sandFrom - 12.0f, settings.sandFrom - 2.0f, shore + 2.0f * n3));
            gravel *= 1.0f - smooth(settings.sandFrom - 10.0f, settings.sandFrom, shore);
            lit *= 1.0f - sand;

            // Never on something hard, whatever the noise would like.
            const float clear = smooth(0.0f, 0.10f, dh) * smooth(-0.16f, -0.02f, dp) * smooth(0.0f, 0.05f, ds);
            turf *= clear;

            int16_t* a = &m_c0[o * 4];
            a[0] = s16(dp / kPathRange); a[1] = s16(dh / kHardRange); a[2] = s16(ds / kPropRange); a[3] = s16(gravel);
            uint8_t* c = &m_c1[o * 4];
            c[0] = u8(turf); c[1] = u8(wr); c[2] = u8(lit); c[3] = u8(wild);
        }
    });
    m_bakeSec = (float)(nowSec() - t0);
}

TerrainSample CityTerrain::sample(float x, float z) const {
    TerrainSample s;
    s.shore = shoreDistance(x, z);
    if (m_c1.empty()) return s;
    const int N = settings.maskSize;
    const float H = settings.halfSize, cell = 2.0f * H / (float)N;
    const float fx = clampf((x + H) / cell - 0.5f, 0.0f, (float)N - 1.001f), fz = clampf((z + H) / cell - 0.5f, 0.0f, (float)N - 1.001f);
    const int i = (int)fx, j = (int)fz;
    const float u = fx - (float)i, v = fz - (float)j;
    const size_t o[4] = { (size_t)j * N + i, (size_t)j * N + i + 1, (size_t)(j + 1) * N + i, (size_t)(j + 1) * N + i + 1 };
    const float w[4] = { (1 - u) * (1 - v), u * (1 - v), (1 - u) * v, u * v };
    float a[4] = {}, c[4] = {};
    for (int k = 0; k < 4; ++k)
        for (int q = 0; q < 4; ++q) {
            a[q] += w[k] * (float)m_c0[o[k] * 4 + (size_t)q] / 32767.0f;
            c[q] += w[k] * (float)m_c1[o[k] * 4 + (size_t)q] / 255.0f;
        }
    s.path = a[0] * kPathRange; s.hard = a[1] * kHardRange; s.prop = a[2] * kPropRange; s.gravel = a[3];
    s.turf = c[0]; s.wear = c[1]; s.litter = c[2]; s.wild = c[3];
    return s;
}

// =================================== GPU =====================================
namespace {

bool makeMesh(Renderer& r, float H, const Water* water, GpuMesh& out) {
    // Dry land is a plane at zero, so it costs a handful of quads; the beach and
    // the bed keep the metre grid they always had, so the water meets the sand
    // where it used to.
    const int nx = 360;
    const float cell = 2.0f * H / (float)nx;
    auto at = [&](float x, float z) { return water ? water->bedHeight(x, z) : 0.0f; };
    std::vector<float> zs;
    float flatTo = H;
    if (water) {
        for (float z = -H; z < H; z += cell) {
            bool wet = false;
            for (int i = 0; i <= nx && !wet; i += 3) wet = water->shoreDistance(-H + (float)i * cell, z) > -2.0f;
            if (wet) { flatTo = z; break; }
        }
    }
    for (float z = -H; z < flatTo - 0.01f; z += 8.0f) zs.push_back(z);
    const int jf = (int)std::floor((flatTo + H) / cell);
    for (int j = jf; j <= nx; ++j) {
        const float z = -H + (float)j * cell;
        if (zs.empty() || z > zs.back() + 0.02f) zs.push_back(z);
    }
    if (zs.back() < H - 0.01f) zs.push_back(H);

    std::vector<SimpleVertex> v;
    std::vector<uint32_t> idx;
    v.reserve(zs.size() * (size_t)(nx + 1));
    for (float z : zs)
        for (int i = 0; i <= nx; ++i) {
            const float x = -H + (float)i * cell;
            SimpleVertex q;
            q.pos = Vec3(x, at(x, z), z);
            const float dx = at(x + cell, z) - at(x - cell, z), dz = at(x, z + cell) - at(x, z - cell);
            q.nrm = normalize(Vec3(-dx, 2.0f * cell, -dz));
            q.col = Vec3(1, 1, 1);
            q.uv[0] = x; q.uv[1] = z;
            v.push_back(q);
        }
    const uint32_t w = (uint32_t)nx + 1;
    for (uint32_t j = 0; j + 1 < (uint32_t)zs.size(); ++j)
        for (uint32_t i = 0; i < (uint32_t)nx; ++i) {
            const uint32_t a = j * w + i, b = a + 1, c = a + w, d = c + 1;
            idx.push_back(a); idx.push_back(c); idx.push_back(b);
            idx.push_back(b); idx.push_back(c); idx.push_back(d);
        }
    out = r.createSimpleMesh(v, idx);
    return out.indexCount > 0;
}

bool makeArray(Renderer& r, int size, int slices, DXGI_FORMAT fmt, const std::vector<std::vector<uint8_t>>& px,
               ID3D11Texture2D** tex, ID3D11ShaderResourceView** srv) {
    D3D11_TEXTURE2D_DESC td = {};
    td.Width = td.Height = (UINT)size;
    td.MipLevels = 0;
    td.ArraySize = (UINT)slices;
    td.Format = fmt;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
    td.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;
    if (FAILED(r.device()->CreateTexture2D(&td, nullptr, tex))) return false;
    if (FAILED(r.device()->CreateShaderResourceView(*tex, nullptr, srv))) return false;
    D3D11_TEXTURE2D_DESC got;
    (*tex)->GetDesc(&got);
    for (int s = 0; s < slices; ++s)
        r.context()->UpdateSubresource(*tex, D3D11CalcSubresource(0, (UINT)s, got.MipLevels), nullptr, px[(size_t)s].data(), (UINT)size * 4, 0);
    r.context()->GenerateMips(*srv);
    return true;
}

bool makeMap(Renderer& r, int size, DXGI_FORMAT fmt, const void* px, UINT pitch, bool mips,
             ID3D11Texture2D** tex, ID3D11ShaderResourceView** srv) {
    D3D11_TEXTURE2D_DESC td = {};
    td.Width = td.Height = (UINT)size;
    td.MipLevels = mips ? 0u : 1u;
    td.ArraySize = 1;
    td.Format = fmt;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE | (mips ? D3D11_BIND_RENDER_TARGET : 0);
    td.MiscFlags = mips ? D3D11_RESOURCE_MISC_GENERATE_MIPS : 0;
    if (FAILED(r.device()->CreateTexture2D(&td, nullptr, tex))) return false;
    if (FAILED(r.device()->CreateShaderResourceView(*tex, nullptr, srv))) return false;
    r.context()->UpdateSubresource(*tex, 0, nullptr, px, pitch, 0);
    if (mips) r.context()->GenerateMips(*srv);
    return true;
}

} // namespace

bool CityTerrain::reloadShaders(Renderer& r, std::string& error) {
    if (!m_gpu) return false;
    static const D3D11_INPUT_ELEMENT_DESC layout[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0,  0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "NORMAL",   0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    };
    GpuProgram scene, pre;
    const std::wstring file = r.shaderDir() + L"terrain.hlsl";
    std::string e0, e1;
    bool ok0 = false, ok1 = false;
    std::thread side([&] { ok1 = compileGpuProgram(r.device(), file, "VSMain", "PSPrepass", layout, 2, pre, e1); });
    ok0 = compileGpuProgram(r.device(), file, "VSMain", "PSMain", layout, 2, scene, e0);
    side.join();
    if (!ok0 || !ok1) { error = ok0 ? e1 : e0; scene.release(); pre.release(); return false; }
    m_gpu->scene.release();   m_gpu->scene = scene;
    m_gpu->prepass.release(); m_gpu->prepass = pre;
    return true;
}

bool CityTerrain::createGpu(Renderer& r, const std::string& dir, std::string& error) {
    releaseGpu();
    error.clear();
    const double t0 = nowSec();
    if (m_c1.empty()) bake();
    m_gpu = new Gpu();
    auto fail = [&](const std::string& e) { error = e; releaseGpu(); return false; };

    // ---- the painted sets, decoded on every core there is
    static const char* const kMaps[5] = { "Color", "NormalDX", "Roughness", "AmbientOcclusion", "Height" };
    std::vector<PngImage> img((size_t)kLayerCount * 5);
    std::vector<std::string> err(img.size());
    parallel((int)img.size(), [&](int k) {
        const std::string n = kLayers[k / 5].name;
        loadPng(dir + "\\" + n + "\\" + n + "_" + kMaps[k % 5] + ".png", img[(size_t)k], err[(size_t)k]);
    });
    for (const std::string& e : err) if (!e.empty()) return fail("terrain: " + e);
    const int size = img[0].width;
    for (const PngImage& p : img)
        if (p.width != size || p.height != size) return fail("terrain: the sets are different sizes");

    std::vector<std::vector<uint8_t>> alb((size_t)kLayerCount), srf((size_t)kLayerCount);
    float mean[kLayerCount][3] = {};
    parallel(kLayerCount, [&](int s) {
        const PngImage* m = &img[(size_t)s * 5];
        const size_t px = (size_t)size * (size_t)size;
        alb[(size_t)s].resize(px * 4); srf[(size_t)s].resize(px * 4);
        float lut[256];
        for (int i = 0; i < 256; ++i) { const float v = (float)i / 255.0f; lut[i] = v <= 0.04045f ? v / 12.92f : std::pow((v + 0.055f) / 1.055f, 2.4f); }
        double sum[3] = {};
        for (size_t i = 0; i < px; ++i) {
            for (int c = 0; c < 3; ++c) { alb[(size_t)s][i * 4 + (size_t)c] = m[0].rgba[i * 4 + (size_t)c]; sum[c] += lut[m[0].rgba[i * 4 + (size_t)c]]; }
            alb[(size_t)s][i * 4 + 3] = m[4].rgba[i * 4];
            srf[(size_t)s][i * 4 + 0] = m[1].rgba[i * 4 + 0];
            srf[(size_t)s][i * 4 + 1] = m[1].rgba[i * 4 + 1];
            srf[(size_t)s][i * 4 + 2] = m[2].rgba[i * 4];
            srf[(size_t)s][i * 4 + 3] = m[3].rgba[i * 4];
        }
        for (int c = 0; c < 3; ++c) mean[s][c] = (float)(sum[c] / (double)px);
    });
    if (!makeArray(r, size, kLayerCount, DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, alb, &m_gpu->albedoTex, &m_gpu->albedo) ||
        !makeArray(r, size, kLayerCount, DXGI_FORMAT_R8G8B8A8_UNORM, srf, &m_gpu->surfTex, &m_gpu->surf))
        return fail("terrain: texture array creation failed");

    // ---- the masks
    const int N = settings.maskSize;
    if (!makeMap(r, N, DXGI_FORMAT_R16G16B16A16_SNORM, m_c0.data(), (UINT)N * 8, true, &m_gpu->c0Tex, &m_gpu->c0) ||
        !makeMap(r, N, DXGI_FORMAT_R8G8B8A8_UNORM, m_c1.data(), (UINT)N * 4, true, &m_gpu->c1Tex, &m_gpu->c1))
        return fail("terrain: mask upload failed");

    // ---- a tiling noise, so that no pixel has to compute one
    {
        const int Q = 512;
        std::vector<uint8_t> px((size_t)Q * Q * 4);
        parallel(Q, [&](int j) {
            for (int i = 0; i < Q; ++i) {
                const float u = ((float)i + 0.5f) / Q, v = ((float)j + 0.5f) / Q;
                uint8_t* o = &px[((size_t)j * Q + i) * 4];
                o[0] = u8(0.5f + 0.62f * fbm(u * 4, v * 4, 5, 301, 4));
                o[1] = u8(0.5f + 0.62f * fbm(u * 8, v * 8, 5, 331, 8));
                o[2] = u8(0.5f + 0.62f * fbm(u * 5, v * 5, 4, 361, 5));
                o[3] = u8(hashf(i, j, 391));
            }
        });
        if (!makeMap(r, Q, DXGI_FORMAT_R8G8B8A8_UNORM, px.data(), Q * 4, true, &m_gpu->noiseTex, &m_gpu->noise))
            return fail("terrain: noise upload failed");
    }

    if (!makeMesh(r, settings.halfSize, m_water, m_gpu->mesh)) return fail("terrain: mesh creation failed");

    D3D11_SAMPLER_DESC sd = {};
    sd.Filter = D3D11_FILTER_ANISOTROPIC;
    sd.MaxAnisotropy = 8;
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
    sd.MaxLOD = D3D11_FLOAT32_MAX;
    r.device()->CreateSamplerState(&sd, &m_gpu->wrap);
    sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    r.device()->CreateSamplerState(&sd, &m_gpu->clamp);

    CBTerrain c = {};
    c.map[0] = 0.5f / settings.halfSize; c.map[1] = 0.0f; c.map[2] = m_plaza.x; c.map[3] = m_plaza.z;
    c.plaza[0] = settings.plazaRadius; c.plaza[1] = m_hasPlaza ? 1.0f : 0.0f; c.plaza[2] = settings.sandFrom; c.plaza[3] = settings.sandFull;
    c.range[0] = kPathRange; c.range[1] = kHardRange; c.range[2] = kPropRange; c.range[3] = 1.0f / std::max(settings.grassDistance, 1.0f);
    for (int i = 0; i < kLayerCount; ++i) {
        c.layer[i][0] = 1.0f / kLayers[i].tileX; c.layer[i][1] = 1.0f / kLayers[i].tileY; c.layer[i][2] = kLayers[i].relief;
        for (int k = 0; k < 3; ++k) c.mean[i][k] = std::max(mean[i][k], 0.004f);
    }
    D3D11_BUFFER_DESC bd = {};
    bd.ByteWidth = sizeof(c);
    bd.Usage = D3D11_USAGE_IMMUTABLE;
    bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    D3D11_SUBRESOURCE_DATA init = {};
    init.pSysMem = &c;
    if (FAILED(r.device()->CreateBuffer(&bd, &init, &m_gpu->cb))) return fail("terrain: constant buffer creation failed");

    std::string serr;
    const double t1 = nowSec();
    if (!reloadShaders(r, serr)) return fail(serr);
    m_loadSec = (float)(nowSec() - t0);
    m_shaderSec = (float)(nowSec() - t1);
    return true;
}

void CityTerrain::releaseGpu() {
    if (!m_gpu) return;
    m_gpu->release();
    delete m_gpu;
    m_gpu = nullptr;
}

void CityTerrain::draw(Renderer& r, bool depthOnly) const {
    if (!m_gpu || !m_gpu->mesh.vb) return;
    ID3D11DeviceContext* c = r.context();
    const GpuProgram& p = depthOnly ? m_gpu->prepass : m_gpu->scene;
    UINT stride = m_gpu->mesh.stride, offset = 0;
    c->IASetInputLayout(p.il);
    c->IASetVertexBuffers(0, 1, &m_gpu->mesh.vb, &stride, &offset);
    c->IASetIndexBuffer(m_gpu->mesh.ib, DXGI_FORMAT_R32_UINT, 0);
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    c->VSSetShader(p.vs, nullptr, 0);
    c->PSSetShader(p.ps, nullptr, 0);
    ID3D11ShaderResourceView* srv[5] = { m_gpu->albedo, m_gpu->surf, m_gpu->c0, m_gpu->c1, m_gpu->noise };
    c->PSSetShaderResources(20, 5, srv);
    ID3D11SamplerState* ss[2] = { m_gpu->wrap, m_gpu->clamp };
    c->PSSetSamplers(5, 2, ss);
    c->PSSetConstantBuffers(11, 1, &m_gpu->cb);
    // The occlusion pass leaves its own constants in the pixel stage's b6, which
    // is the sea's. The vertex stage still has the right ones.
    ID3D11Buffer* sea = nullptr;
    c->VSGetConstantBuffers(6, 1, &sea);
    if (sea) { c->PSSetConstantBuffers(6, 1, &sea); sea->Release(); }
    c->DrawIndexed(m_gpu->mesh.indexCount, 0, 0);
}

void CityTerrain::bindForVertex(Renderer& r) const {
    if (!m_gpu) return;
    ID3D11DeviceContext* c = r.context();
    ID3D11ShaderResourceView* srv[5] = { m_gpu->albedo, m_gpu->surf, m_gpu->c0, m_gpu->c1, m_gpu->noise };
    ID3D11SamplerState* ss[2] = { m_gpu->wrap, m_gpu->clamp };
    c->VSSetShaderResources(20, 5, srv);
    c->VSSetSamplers(5, 2, ss);
    c->VSSetConstantBuffers(11, 1, &m_gpu->cb);
    c->PSSetShaderResources(20, 5, srv);
    c->PSSetSamplers(5, 2, ss);
    c->PSSetConstantBuffers(11, 1, &m_gpu->cb);
}

void CityTerrain::unbindVertex(Renderer& r) const {
    ID3D11ShaderResourceView* none[5] = {};
    r.context()->VSSetShaderResources(20, 5, none);
}

} // namespace pm
