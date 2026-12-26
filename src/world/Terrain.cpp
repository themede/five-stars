#include "Terrain.h"
#include "Ground.h"
#include "Roads.h"
#include "Water.h"
#include "../render/BlockCompress.h"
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
constexpr int   kLeafN = 512;
constexpr float kLandRange = 0.25f;          // an overlay's height, in the fourth of them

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
constexpr int kLawnLayers = 5;               // an overlay has no paving and no beach of its own

struct CBTerrain {
    float map[4];                    // x 1/(2 half), y turf LOD, zw plaza centre
    float plaza[4];                  // x radius, y has a plaza, z sand from, w sand full
    float range[4];                  // path, hard, prop, 1 / grass draw distance
    float layer[16][4];              // xy tiles per metre, z relief, w unused
    float mean[16][4];
    float area[4];                   // xy the middle of the square, z laid over somebody's paving, w lawn height
    float season[4];                 // x leaf litter, y straw, z kLandRange, w leaves down
};

} // namespace

template <class T> static void safeRelease(T*& p) { if (p) { p->release(); p = nullptr; } }

struct CityTerrain::Gpu {
    GpuMesh mesh;
    gpu::Texture *albedo = nullptr, *surf = nullptr, *c0 = nullptr, *c1 = nullptr, *noise = nullptr, *leaf = nullptr;
    gpu::Sampler *wrap = nullptr, *clamp = nullptr;      // the device's
    gpu::ConstantBuffer* cb = nullptr;
    CBTerrain data = {};
    float mapScale = 0.0f;               // map uv per metre
    void release() {
        mesh.release();
        safeRelease(albedo); safeRelease(surf); safeRelease(c0); safeRelease(c1); safeRelease(noise); safeRelease(leaf);
        safeRelease(cb);
    }
};

CityTerrain::~CityTerrain() { releaseGpu(); }

void CityTerrain::clear() {
    m_solids.clear(); m_trees.clear(); m_trails.clear();
    m_lawns.clear(); m_beds.clear(); m_paved.clear();
    m_c0.clear(); m_c1.clear(); m_leaf.clear();
}

void CityTerrain::addSolid(const Vec3& center, const Vec3& half, float yaw) {
    if (center.y - half.y > 0.6f) return;            // a cornice shades the ground, it does not stand on it
    m_solids.push_back(Solid{ center, half, yaw });
}
void CityTerrain::addTree(const Vec3& base, float crownRadius, float trunkRadius) {
    m_trees.push_back(Tree{ base, crownRadius, trunkRadius, Vec3(0, 0, 0) });
}
void CityTerrain::addTree(const Vec3& base, float crownRadius, float trunkRadius, const Vec3& leaf) {
    m_trees.push_back(Tree{ base, crownRadius, trunkRadius, leaf });
}
float CityTerrain::leavesAt(float x, float z) const {
    if (m_leaf.empty()) return 0.0f;
    const float k = (float)kLeafN / (2.0f * settings.halfSize);
    const int i = (int)((x - settings.originX + settings.halfSize) * k), j = (int)((z - settings.originZ + settings.halfSize) * k);
    if (i < 0 || j < 0 || i >= kLeafN || j >= kLeafN) return 0.0f;
    return (float)m_leaf[((size_t)j * kLeafN + (size_t)i) * 4 + 3] / 255.0f;
}
void CityTerrain::addTrail(const Vec3& a, const Vec3& b, float width, float strength) {
    m_trails.push_back(Trail{ a, b, width, strength });
}

float CityTerrain::shoreDistance(float x, float z) const {
    return m_water ? m_water->shoreDistance(x, z) : -100.0f;
}

float CityTerrain::heightAt(float x, float z) const {
    if (settings.overlay) return m_c0.empty() ? settings.base : sample(x, z).gravel;
    return m_water ? m_water->bedHeight(x, z) : 0.0f;
}

// =================================== masks ===================================
// People do not walk round a lawn. The trails are chords between two points on
// the walks, taken when most of the chord is on grass - which is exactly the set
// of short cuts a park has - bent a little and trodden unevenly.
void CityTerrain::makeTrails(const std::vector<float>& path, std::vector<float>& wear, int N, float cell) const {
    const float H = settings.halfSize, OX = settings.originX, OZ = settings.originZ;
    auto at = [&](float x, float z) {
        const int i = (int)((x - OX + H) / cell), j = (int)((z - OZ + H) / cell);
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
            const int ci = (int)((p.x - OX + H) / cell), cj = (int)((p.z - OZ + H) / cell);
            for (int j = cj - r; j <= cj + r; ++j) for (int i = ci - r; i <= ci + r; ++i) {
                if (i < 0 || j < 0 || i >= N || j >= N) continue;
                const float dx = ((float)i + 0.5f) * cell - H - (p.x - OX), dz = ((float)j + 0.5f) * cell - H - (p.z - OZ);
                const float q = std::sqrt(dx * dx + dz * dz) / w;
                float& o = wear[(size_t)j * N + i];
                o = std::max(o, k * smooth(1.9f, 0.25f, q));
            }
        }
    };
    for (size_t i = 0; i < m_trails.size(); ++i)
        stroke(m_trails[i].a, m_trails[i].b, m_trails[i].w, m_trails[i].s, 500u + (uint32_t)i);

    if ((!m_ground && m_lawns.empty()) || settings.trails <= 0) return;
    // A great park is cut across further than a city square, and has room for it.
    const float longest = settings.overlay ? 34.0f : 17.0f, apart = settings.overlay ? 7.0f : 4.2f;
    const int   rimWant = settings.overlay ? 900 : 260;
    std::vector<Rect> lawns = m_lawns;
    if (m_ground) for (const Ground::Area& L : m_ground->lawns()) lawns.push_back(Rect{ L.x0, L.z0, L.x1, L.z1 });
    Rand g(0x7A11u);
    for (const Rect& L : lawns) {
        std::vector<Vec3> rim;
        for (int tries = 0; tries < rimWant * 23 + 20 && (int)rim.size() < rimWant; ++tries) {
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
            if (len < 5.0f || len > longest) continue;
            int off = 0;
            for (int k = 1; k < 16; ++k) {
                const Vec3 p = lerp(a, b, (float)k / 16.0f);
                if (at(p.x, p.z) > 0.6f) ++off;
            }
            if (off < 11) continue;
            const Vec3 m = (a + b) * 0.5f;
            bool crowded = false;
            for (const Vec3& o : mids) if (lengthXZ(o - m) < apart) crowded = true;
            if (crowded) continue;
            stroke(a, b, g.r(0.22f, 0.42f), g.r(0.55f, 0.95f), 40u + (uint32_t)mids.size());
            mids.push_back(m);
        }
    }
}

// The signed distance to the nearest edge of what is paved, and how high that is.
void CityTerrain::layPaved(std::vector<float>& path, std::vector<float>& high, int N, float cell) const {
    const float H = settings.halfSize, OX = settings.originX, OZ = settings.originZ;
    auto over = [&](float x0, float z0, float x1, float z1, float y, auto dist) {
        const int i0 = std::max(0, (int)((x0 - OX - kPathRange + H) / cell)), i1 = std::min(N - 1, (int)((x1 - OX + kPathRange + H) / cell));
        const int j0 = std::max(0, (int)((z0 - OZ - kPathRange + H) / cell)), j1 = std::min(N - 1, (int)((z1 - OZ + kPathRange + H) / cell));
        for (int j = j0; j <= j1; ++j)
            for (int i = i0; i <= i1; ++i) {
                const float d = dist(((float)i + 0.5f) * cell - H + OX, ((float)j + 0.5f) * cell - H + OZ);
                float& o = path[(size_t)j * N + i];
                if (d < o) { o = std::max(d, -kPathRange); high[(size_t)j * N + i] = y; }
            }
    };
    auto toLine = [](float x, float z, const Vec3& a, const Vec3& b) {
        const float ux = b.x - a.x, uz = b.z - a.z, px = x - a.x, pz = z - a.z;
        const float t = clampf((px * ux + pz * uz) / std::max(ux * ux + uz * uz, 1e-6f), 0.0f, 1.0f);
        return std::sqrt(sq(px - ux * t) + sq(pz - uz * t));
    };
    for (const Paved& q : m_paved) {
        const std::vector<Vec3>& p = q.p;
        switch (q.kind) {
        case PavedRect:
            over(p[0].x, p[0].z, p[1].x, p[1].z, q.y, [&](float x, float z) {
                return boxSdf(x - (p[0].x + p[1].x) * 0.5f, z - (p[0].z + p[1].z) * 0.5f, (p[1].x - p[0].x) * 0.5f, (p[1].z - p[0].z) * 0.5f);
            });
            break;
        case PavedDisc:
            over(p[0].x - q.r, p[0].z - q.r, p[0].x + q.r, p[0].z + q.r, q.y, [&](float x, float z) { return std::sqrt(sq(x - p[0].x) + sq(z - p[0].z)) - q.r; });
            break;
        case PavedWalk:
            for (size_t i = 0; i + 1 < p.size(); ++i)
                over(std::min(p[i].x, p[i + 1].x) - q.r, std::min(p[i].z, p[i + 1].z) - q.r, std::max(p[i].x, p[i + 1].x) + q.r, std::max(p[i].z, p[i + 1].z) + q.r, q.y,
                     [&](float x, float z) { return toLine(x, z, p[i], p[i + 1]) - q.r; });
            break;
        case PavedShape: {
            float x0 = 1e9f, z0 = 1e9f, x1 = -1e9f, z1 = -1e9f;
            for (const Vec3& v : p) { x0 = std::min(x0, v.x); z0 = std::min(z0, v.z); x1 = std::max(x1, v.x); z1 = std::max(z1, v.z); }
            over(x0, z0, x1, z1, q.y, [&](float x, float z) {
                float best = 1e9f;
                bool in = false;
                for (size_t i = 0, k = p.size() - 1; i < p.size(); k = i++) {
                    best = std::min(best, toLine(x, z, p[k], p[i]));
                    if ((p[i].z > z) != (p[k].z > z) && x < (p[k].x - p[i].x) * (z - p[i].z) / (p[k].z - p[i].z) + p[i].x) in = !in;
                }
                return in ? -best : best;
            });
            break;
        }
        }
    }
}

void CityTerrain::bake() {
    const double t0 = nowSec();
    const int N = settings.maskSize;
    const float H = settings.halfSize, cell = 2.0f * H / (float)N;
    const float OX = settings.originX, OZ = settings.originZ;
    const bool  laid = settings.overlay;
    const size_t T = (size_t)N * (size_t)N;

    std::vector<float> path(T, kPathRange), hard(T, kHardRange), prop(T, kPropRange), bulk(T, kHardRange);
    std::vector<float> shade(T, 0.0f), wear(T, 0.0f);

    auto raster = [&](std::vector<float>& dst, float cx, float cz, float hx, float hz, float yaw, float range, float grow) {
        cx -= OX; cz -= OZ;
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
    std::vector<float> high, creep;
    if (laid) {
        // Told exactly, so nothing is rounded off. What moves is the lawn: it creeps
        // over the edge in tongues in one place and is trodden back from it in the
        // next. path becomes the distance to where its soil gives out, which is
        // always at least a finger over the paving, so no gap can open between.
        high.assign(T, settings.base);
        creep.assign(T, 0.0f);
        layPaved(path, high, N, cell);
        parallel(N, [&](int j) {
            const float z = ((float)j + 0.5f) * cell - H;
            for (int i = 0; i < N; ++i) {
                const size_t o = (size_t)j * N + (size_t)i;
                if (path[o] >= kPathRange) { high[o] = settings.base; continue; }
                const float x = ((float)i + 0.5f) * cell - H;
                const float slow = fbm(x * 0.55f, z * 0.55f, 2, 61), quick = fbm(x * 1.9f, z * 1.9f, 2, 67);
                creep[o] = 0.01f - 0.46f * slow - 0.17f * quick;                  // where the grass stops: below 0 is on the paving
                const float grown = clampf(0.075f + std::max(0.0f, -creep[o]) + 0.10f * std::max(0.0f, quick + 0.25f), 0.075f, 0.36f);
                high[o] = settings.base + (high[o] + 0.006f - settings.base) * smooth(0.60f, 0.12f, path[o]);
                path[o] = clampf(path[o] + grown, -kPathRange, kPathRange);
                creep[o] = std::max(creep[o] + grown, 0.02f);                     // in the terms of path as it now is; and nothing roots in a slab
            }
        });
        for (const Rect& L : m_lawns) {                                           // the outside of a lawn is somebody else's
            const float cx = (L.x0 + L.x1) * 0.5f - OX, cz = (L.z0 + L.z1) * 0.5f - OZ, hx = (L.x1 - L.x0) * 0.5f, hz = (L.z1 - L.z0) * 0.5f;
            parallel(N, [&](int j) {
                for (int i = 0; i < N; ++i) {
                    float& o = hard[(size_t)j * N + (size_t)i];
                    const float in = -boxSdf(((float)i + 0.5f) * cell - H - cx, ((float)j + 0.5f) * cell - H - cz, hx, hz);
                    o = &L == &m_lawns[0] ? in : std::max(o, in);
                }
            });
        }
        for (float& v : hard) v = clampf(v, -kHardRange, kHardRange);
    } else if (m_ground) {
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
                const float sx = s.c.x - OX, sz = s.c.z - OZ;
                const int i0 = std::max(0, (int)((sx - e + H) / cell)), i1 = std::min(N - 1, (int)((sx + e + H) / cell));
                const int j0 = std::max(0, (int)((sz - e + H) / cell)), j1 = std::min(N - 1, (int)((sz + e + H) / cell));
                for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) {
                    const float dx = ((float)i + 0.5f) * cell - H - sx, dz = ((float)j + 0.5f) * cell - H - sz;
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
        const float tx = t.p.x - OX, tz = t.p.z - OZ;
        const int ci = (int)((tx + H) / cell), cj = (int)((tz + H) / cell);
        for (int j = std::max(0, cj - r); j <= std::min(N - 1, cj + r); ++j)
            for (int i = std::max(0, ci - r); i <= std::min(N - 1, ci + r); ++i) {
                const float dx = ((float)i + 0.5f) * cell - H - tx, dz = ((float)j + 0.5f) * cell - H - tz;
                float& o = shade[(size_t)j * N + i];
                const float k = smooth(reach, t.trunk, std::sqrt(dx * dx + dz * dz));
                o = 1.0f - (1.0f - o) * (1.0f - k);
            }
    }

    makeTrails(path, wear, N, cell);

    // ---- and the cover that grows out of all that
    m_c0.assign(T * 4, 0);
    m_c1.assign(T * 4, 0);
    std::vector<Rect> lawns;
    if (laid) for (const Rect& L : m_lawns) lawns.push_back(Rect{ L.x0 - OX, L.z0 - OZ, L.x1 - OX, L.z1 - OZ });
    else if (m_ground) for (const Ground::Area& L : m_ground->lawns()) lawns.push_back(Rect{ L.x0, L.z0, L.x1, L.z1 });
    std::vector<float> bed;                                 // metres to the nearest bed
    if (!m_beds.empty()) {
        bed.assign(T, kPropRange);
        for (const Rect& B : m_beds) raster(bed, (B.x0 + B.x1) * 0.5f, (B.z0 + B.z1) * 0.5f, (B.x1 - B.x0) * 0.5f, (B.z1 - B.z0) * 0.5f, 0.0f, kPropRange, 0.0f);
    }
    parallel(N, [&](int j) {
        const float z = ((float)j + 0.5f) * cell - H;
        for (int i = 0; i < N; ++i) {
            const float x = ((float)i + 0.5f) * cell - H;
            const size_t o = (size_t)j * N + (size_t)i;
            const float dp = path[o], dh = hard[o], ds = prop[o], db = bulk[o];

            float lawn = 0.0f;                          // 1 inside a lawn, soft over half a metre
            for (const Rect& L : lawns) {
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
            turfL -= smooth(0.30f, 0.62f, sh * sh + (laid ? 0.85f * n2 + 0.45f * n3 - 0.04f : 0.42f * n2 + 0.22f * n3)) * smooth(0.10f, 0.35f, sh) * 0.85f;   // roots take the ground by the trunk
            turfL = saturate(turfL) * saturate(1.0f - 1.15f * w);
            if (laid) turfL = lerpf(turfL, saturate(1.0f - 1.15f * w), 0.45f * smooth(0.95f, 0.55f, sh + 0.3f * n3));      // park grass stands more shade than a yard's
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
            const float shore = (laid ? -100.0f : shoreDistance(x, z)) + 1.6f * n2 + 0.7f * n3;
            const float sand = smooth(settings.sandFrom, settings.sandFull, shore);
            turf *= 1.0f - smooth(settings.sandFrom - 5.0f, settings.sandFull + 1.0f, shore);
            turf = std::max(turf, 0.34f * smooth(0.22f, 0.5f, n3 + 0.5f * n2) * smooth(settings.sandFrom - 6.0f, settings.sandFrom, shore) * smooth(settings.sandFull + 2.0f, settings.sandFull - 1.0f, shore));
            wild = std::max(wild, smooth(settings.sandFrom - 6.0f, settings.sandFrom + 1.0f, shore));
            wr = std::max(wr, 0.95f * smooth(settings.sandFrom - 12.0f, settings.sandFrom - 2.0f, shore + 2.0f * n3));
            gravel *= 1.0f - smooth(settings.sandFrom - 10.0f, settings.sandFrom, shore);
            lit *= 1.0f - sand;

            // Never on something hard, whatever the noise would like.
            const float clear = smooth(0.0f, 0.10f, dh) * (laid ? smooth(creep[o] - 0.05f, creep[o] + 0.08f, dp) : smooth(-0.16f, -0.02f, dp)) * smooth(0.0f, 0.05f, ds);
            turf *= clear;
            if (!bed.empty()) {                             // dug over, and full of last year's leaves
                turf *= smooth(-0.02f, 0.20f, bed[o] + 0.16f * n3);
                lit = std::max(lit, smooth(0.35f, 0.0f, bed[o]) * saturate(0.38f + 0.9f * n2 + 0.6f * n3));
            }

            int16_t* a = &m_c0[o * 4];
            a[0] = s16(dp / kPathRange); a[1] = s16(dh / kHardRange); a[2] = s16(ds / kPropRange); a[3] = s16(laid ? high[o] / kLandRange : gravel);
            uint8_t* c = &m_c1[o * 4];
            c[0] = u8(turf); c[1] = u8(wr); c[2] = u8(lit); c[3] = u8(wild);
        }
    });
    // ---- leaves on the ground: under each crown and down the wind from it
    m_leaf.clear();
    if (laid) {
        m_leaf.assign((size_t)kLeafN * kLeafN * 4, 0);
        const float c = 2.0f * H / (float)kLeafN;
        parallel(kLeafN, [&](int j) {
            const float z = ((float)j + 0.5f) * c - H;
            for (int i = 0; i < kLeafN; ++i) {
                const float x = ((float)i + 0.5f) * c - H;
                Vec3 col(0, 0, 0);
                float sum = 0.0f, bare = 1.0f;
                for (const Tree& t : m_trees) {
                    const float dx = x - (t.p.x - OX) - 0.45f * t.crown, dz = z - (t.p.z - OZ) + 0.30f * t.crown, reach = t.crown * 3.1f;
                    if (std::fabs(dx) > reach || std::fabs(dz) > reach) continue;
                    const float k = smooth(reach, 0.35f * t.crown, std::sqrt(dx * dx + dz * dz));
                    col = col + t.leaf * k; sum += k; bare *= 1.0f - 0.9f * k * k;
                }
                if (sum < 0.004f) continue;
                col = col * (1.0f / sum);
                const float drift = 0.55f + 0.95f * fbm(x * 0.23f, z * 0.23f, 3, 71);
                uint8_t* o = &m_leaf[((size_t)j * kLeafN + (size_t)i) * 4];
                o[0] = u8(std::sqrt(col.x)); o[1] = u8(std::sqrt(col.y)); o[2] = u8(std::sqrt(col.z)); o[3] = u8((1.0f - bare) * saturate(drift));
            }
        });
    }
    m_bakeSec = (float)(nowSec() - t0);
}

TerrainSample CityTerrain::sample(float x, float z) const {
    TerrainSample s;
    s.shore = shoreDistance(x, z);
    if (m_c1.empty()) return s;
    const int N = settings.maskSize;
    const float H = settings.halfSize, cell = 2.0f * H / (float)N;
    x -= settings.originX; z -= settings.originZ;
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
    s.path = a[0] * kPathRange; s.hard = a[1] * kHardRange; s.prop = a[2] * kPropRange; s.gravel = settings.overlay ? a[3] * kLandRange : a[3];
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

gpu::Texture* makeArray(Renderer& r, int size, VkFormat fmt, const std::vector<std::vector<uint8_t>>& px) {
    gpu::TextureDesc td;
    td.width = td.height = (uint32_t)size;
    td.layers = (uint32_t)px.size();
    td.mips = 0;
    td.format = fmt;
    std::vector<const void*> data;
    for (const std::vector<uint8_t>& p : px) data.push_back(p.data());
    return r.device()->createTexture(td, data.data(), true);
}

gpu::Texture* makeMap(Renderer& r, int size, VkFormat fmt, const void* px, bool mips) {
    gpu::TextureDesc td;
    td.width = td.height = (uint32_t)size;
    td.mips = mips ? 0u : 1u;
    td.format = fmt;
    return r.device()->createTexture(td, &px, mips);
}

} // namespace

// Two metre squares, dropped where the paving has them to itself and cut finer
// where the ground rises to lie over its edge.
bool CityTerrain::overlayMesh(Renderer& r) const {
    const float H = settings.halfSize, OX = settings.originX, OZ = settings.originZ, S = 2.0f;
    const int   n = (int)std::ceil(2.0f * H / S), Q = 8;
    const float step = S / (float)Q;
    std::vector<std::vector<SimpleVertex>> rowV((size_t)n);
    std::vector<std::vector<uint32_t>>     rowI((size_t)n);
    parallel(n, [&](int j) {
        std::vector<SimpleVertex>& v = rowV[(size_t)j];
        std::vector<uint32_t>& idx = rowI[(size_t)j];
        auto vert = [&](float x, float z, float y, const Vec3& nrm) {
            SimpleVertex q;
            q.pos = Vec3(x, y, z); q.nrm = nrm; q.col = Vec3(1, 1, 1); q.uv[0] = x; q.uv[1] = z;
            v.push_back(q);
        };
        for (int i = 0; i < n; ++i) {
            float x0 = OX - H + (float)i * S, z0 = OZ - H + (float)j * S, x1 = x0 + S, z1 = z0 + S;
            // clipped to the lawn it falls in
            bool in = false;
            for (const Rect& L : m_lawns)
                if (x1 > L.x0 && x0 < L.x1 && z1 > L.z0 && z0 < L.z1) { x0 = std::max(x0, L.x0); x1 = std::min(x1, L.x1); z0 = std::max(z0, L.z0); z1 = std::min(z1, L.z1); in = true; break; }
            if (!in || x1 - x0 < 0.01f || z1 - z0 < 0.01f) continue;
            float hs[Q + 1][Q + 1], most = -9.0f, lo = 9.0f, hi = -9.0f;
            for (int b = 0; b <= Q; ++b) for (int a = 0; a <= Q; ++a) {
                const TerrainSample s = sample(lerpf(x0, x1, (float)a / Q), lerpf(z0, z1, (float)b / Q));
                hs[b][a] = s.gravel; most = std::max(most, s.path); lo = std::min(lo, s.gravel); hi = std::max(hi, s.gravel);
            }
            if (most < -0.30f) continue;
            const uint32_t at = (uint32_t)v.size();
            const int q = hi - lo > 0.0004f ? Q : 1;
            for (int b = 0; b <= q; ++b) for (int a = 0; a <= q; ++a) {
                const float x = lerpf(x0, x1, (float)a / (float)q), z = lerpf(z0, z1, (float)b / (float)q);
                Vec3 nrm(0, 1, 0);
                if (q > 1) nrm = normalize(Vec3(heightAt(x - step, z) - heightAt(x + step, z), 2.0f * step, heightAt(x, z - step) - heightAt(x, z + step)));
                vert(x, z, q > 1 ? hs[b][a] : settings.base, nrm);
            }
            const uint32_t w = (uint32_t)q + 1;
            for (uint32_t b = 0; b < (uint32_t)q; ++b) for (uint32_t a = 0; a < (uint32_t)q; ++a) {
                const uint32_t o = at + b * w + a;
                const uint32_t t[6] = { o, o + w, o + 1, o + 1, o + w, o + w + 1 };
                idx.insert(idx.end(), t, t + 6);
            }
        }
    });
    std::vector<SimpleVertex> v;
    std::vector<uint32_t> idx;
    for (int j = 0; j < n; ++j) {
        const uint32_t o = (uint32_t)v.size();
        v.insert(v.end(), rowV[(size_t)j].begin(), rowV[(size_t)j].end());
        for (uint32_t k : rowI[(size_t)j]) idx.push_back(o + k);
    }
    if (idx.empty()) return false;
    m_gpu->mesh = r.createSimpleMesh(v, idx);
    return m_gpu->mesh.indexCount > 0;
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
    const int layers = settings.overlay ? kLawnLayers : kLayerCount;
    std::vector<PngImage> img((size_t)layers * 5);
    std::vector<std::string> err(img.size());
    parallel((int)img.size(), [&](int k) {
        const std::string n = kLayers[k / 5].name;
        loadPng(dir + "\\" + n + "\\" + n + "_" + kMaps[k % 5] + ".png", img[(size_t)k], err[(size_t)k]);
    });
    for (const std::string& e : err) if (!e.empty()) return fail("terrain: " + e);
    const int size = img[0].width;
    for (const PngImage& p : img)
        if (p.width != size || p.height != size) return fail("terrain: the sets are different sizes");

    std::vector<std::vector<uint8_t>> alb((size_t)layers), srf((size_t)layers);
    float mean[kLayerCount][3] = {};
    parallel(layers, [&](int s) {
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
    const size_t raw = (size_t)size * (size_t)size * (size_t)layers * 4 * 4 / 3;
    size_t sets = raw;
    if (settings.overlay) {
        // Colour with the height in alpha goes to a quarter. The other set stays as it
        // is: a normal and a roughness in one block would share one line and swim.
        std::vector<bc::Mips> packed((size_t)layers);
        for (int s = 0; s < layers; ++s) packed[(size_t)s] = bc::compress(bc::Level{ size, size, std::move(alb[(size_t)s]) }, bc::MapKind::Colour, 4);
        m_gpu->albedo = bc::upload(r.device(), size, size, VK_FORMAT_BC7_SRGB_BLOCK, packed, sets);
    } else {
        m_gpu->albedo = makeArray(r, size, VK_FORMAT_R8G8B8A8_SRGB, alb);
        sets += raw;
    }
    m_gpu->surf = makeArray(r, size, VK_FORMAT_R8G8B8A8_UNORM, srf);
    if (!m_gpu->albedo || !m_gpu->surf)
        return fail("terrain: texture array creation failed");

    // ---- the masks
    const int N = settings.maskSize;
    m_gpu->c0 = makeMap(r, N, VK_FORMAT_R16G16B16A16_SNORM, m_c0.data(), false);    // only ever read at mip 0
    m_gpu->c1 = makeMap(r, N, VK_FORMAT_R8G8B8A8_UNORM, m_c1.data(), true);
    static const uint8_t kNone[4] = { 0, 0, 0, 0 };
    m_gpu->leaf = makeMap(r, m_leaf.empty() ? 1 : kLeafN, VK_FORMAT_R8G8B8A8_UNORM, m_leaf.empty() ? kNone : m_leaf.data(), false);
    if (!m_gpu->c0 || !m_gpu->c1 || !m_gpu->leaf)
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
        m_gpu->noise = makeMap(r, Q, VK_FORMAT_R8G8B8A8_UNORM, px.data(), true);
        if (!m_gpu->noise)
            return fail("terrain: noise upload failed");
    }

    if (settings.overlay ? !overlayMesh(r) : !makeMesh(r, settings.halfSize, m_water, m_gpu->mesh)) return fail("terrain: mesh creation failed");
    const size_t masks = (size_t)N * (size_t)N;
    m_gpuBytes = sets + masks * 8 + masks * 4 * 4 / 3 + m_leaf.size() + 512 * 512 * 4 * 4 / 3 + (size_t)m_gpu->mesh.indexCount * 4 + (m_gpu->mesh.vb ? m_gpu->mesh.vb->size() : 0);

    gpu::SamplerDesc sd;
    sd.anisotropy = 8.0f;
    sd.address = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    m_gpu->wrap = r.device()->sampler(sd);
    sd.anisotropy = 0.0f;
    sd.address = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    m_gpu->clamp = r.device()->sampler(sd);

    CBTerrain& c = m_gpu->data;
    m_gpu->mapScale = 0.5f / settings.halfSize;
    c.map[0] = 0.5f / settings.halfSize; c.map[1] = 0.0f; c.map[2] = m_plaza.x; c.map[3] = m_plaza.z;
    c.plaza[0] = settings.plazaRadius; c.plaza[1] = m_hasPlaza ? 1.0f : 0.0f; c.plaza[2] = settings.sandFrom; c.plaza[3] = settings.sandFull;
    c.range[0] = kPathRange; c.range[1] = kHardRange; c.range[2] = kPropRange; c.range[3] = 1.0f / std::max(settings.grassDistance, 1.0f);
    for (int i = 0; i < kLayerCount; ++i) {
        c.layer[i][0] = 1.0f / kLayers[i].tileX; c.layer[i][1] = 1.0f / kLayers[i].tileY; c.layer[i][2] = kLayers[i].relief;
        for (int k = 0; k < 3; ++k) c.mean[i][k] = std::max(mean[i][k], 0.004f);
    }
    c.area[0] = settings.originX; c.area[1] = settings.originZ; c.area[2] = settings.overlay ? 1.0f : 0.0f; c.area[3] = settings.base;
    c.season[0] = m_litter; c.season[1] = m_straw; c.season[2] = kLandRange; c.season[3] = m_leaves;
    m_gpu->cb = r.device()->createConstantBuffer(sizeof(c));
    m_gpu->cb->update(&c, sizeof(c));

    if (m_prog < 0) {
        static const gpu::VertexElement layout[] = {
            { "POSITION", 0, VK_FORMAT_R32G32B32_SFLOAT,  0 },
            { "NORMAL",   0, VK_FORMAT_A2B10G10R10_SNORM_PACK32, 12 },      // PackedVertex
        };
        ShaderProgramDesc d;
        d.file = L"terrain.hlsl";
        d.vsPrepass = "VSMain";
        d.vsShadow = nullptr;
        d.layout = layout; d.layoutCount = 2;
        m_prog = r.registerProgram(d);
        if (m_prog < 0) return fail(r.lastError());
    }
    m_loadSec = (float)(nowSec() - t0);
    return true;
}

void CityTerrain::releaseGpu() {
    if (!m_gpu) return;
    m_gpu->release();
    delete m_gpu;
    m_gpu = nullptr;
}

void CityTerrain::bind(Renderer& r) const {
    if (!m_gpu) return;
    gpu::Device* dev = r.device();
    float (&s)[4] = m_gpu->data.season;
    if (s[0] != m_litter || s[1] != m_straw || s[3] != m_leaves) {
        s[0] = m_litter; s[1] = m_straw; s[3] = m_leaves;
        m_gpu->cb->update(&m_gpu->data, sizeof(CBTerrain));
    }
    dev->setTexture(10, m_gpu->albedo->srv());
    dev->setTexture(11, m_gpu->surf->srv());
    dev->setTexture(12, m_gpu->c0->srv());
    dev->setTexture(13, m_gpu->c1->srv());
    dev->setTexture(14, m_gpu->noise->srv());
    dev->setTexture(17, m_gpu->leaf->srv());
    dev->setSampler(4, m_gpu->wrap);
    dev->setSampler(5, m_gpu->clamp);
    dev->setCB(11, m_gpu->cb);
}

gpu::ConstantBuffer* CityTerrain::windowConstants(Renderer& r, const Window& w) const {
    if (!m_gpu) return nullptr;
    gpu::ConstantBuffer* cb = r.device()->createConstantBuffer(sizeof(CBTerrain));
    refresh(cb, w);
    return cb;
}

void CityTerrain::refresh(gpu::ConstantBuffer* cb, const Window& w) const {
    if (!m_gpu || !cb) return;
    CBTerrain c = m_gpu->data;
    c.map[0] = 1.0f / w.span;
    c.plaza[1] = 0.0f;
    c.area[0] = c.area[1] = 0.0f; c.area[2] = 1.0f;
    c.season[0] = m_litter; c.season[1] = m_straw; c.season[2] = w.height; c.season[3] = m_leaves;
    cb->update(&c, sizeof(c));
}

void CityTerrain::bindOther(Renderer& r, gpu::Texture* c0, gpu::Texture* c1, gpu::Texture* leaf, gpu::Sampler* repeat, gpu::ConstantBuffer* cb) const {
    if (!m_gpu) return;
    gpu::Device* dev = r.device();
    dev->setTexture(10, m_gpu->albedo->srv());
    dev->setTexture(11, m_gpu->surf->srv());
    dev->setTexture(12, c0->srv());
    dev->setTexture(13, c1->srv());
    dev->setTexture(14, m_gpu->noise->srv());
    dev->setTexture(17, leaf->srv());
    dev->setSampler(4, m_gpu->wrap);
    dev->setSampler(5, repeat);
    dev->setCB(11, cb);
}

void CityTerrain::draw(Renderer& r) const {
    if (!m_gpu || !m_gpu->mesh.vb) return;
    if (r.pass() == RenderPass::Rays) {
        gpu::RayDraw d;
        d.vb = m_gpu->mesh.vb; d.ib = m_gpu->mesh.ib; d.stride = m_gpu->mesh.stride; d.count = m_gpu->mesh.indexCount;
        d.cullBack = true;                       // nobody looks at the land from below
        d.rec.format = (uint32_t)gpu::RayFormat::Terrain; d.rec.flags = gpu::RayTerrain;
        d.rec.tint[0] = 0.060f; d.rec.tint[1] = 0.105f; d.rec.tint[2] = 0.020f;       // turf
        d.rec.extra[0] = 0.21f; d.rec.extra[1] = 0.19f; d.rec.extra[2] = 0.16f;       // paving and grit
        d.rec.tex[1] = r.rayTexture(m_gpu->c1->srv());
        d.rec.uv[0] = m_gpu->mapScale; d.rec.uv[1] = settings.originX; d.rec.uv[2] = settings.originZ;
        r.addRay(d);
        return;
    }
    if (!r.bindProgram(m_prog)) return;
    gpu::Device* dev = r.device();
    bind(r);
    dev->setVertexBuffer(m_gpu->mesh.vb, m_gpu->mesh.stride);
    dev->setIndexBuffer(m_gpu->mesh.ib);
    dev->drawIndexed(m_gpu->mesh.indexCount);
    r.endProgram();
}

} // namespace pm
