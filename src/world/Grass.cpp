#include "Grass.h"
#include "Terrain.h"
#include "Wind.h"
#include "../render/Renderer.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <thread>

namespace pm {
namespace {

template <class T> void safeRelease(T*& p) { if (p) { p->Release(); p = nullptr; } }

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

struct Rand {
    uint32_t s;
    explicit Rand(uint32_t seed) : s(seed * 2654435761u + 0x9E3779B9u) { if (!s) s = 1u; }
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s * 2685821657u; }
    float f() { return (float)(next() >> 8) / 16777216.0f; }
    float r(float a, float b) { return a + (b - a) * f(); }
};

uint32_t hash2(int x, int y, int s) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)s * 2147483647u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    h *= 2246822519u;
    return h ^ (h >> 13);
}
float hashf(int x, int y, int s) { return (float)(hash2(x, y, s) & 0xffffff) / (float)0xffffff; }
float valueNoise(float x, float y, int seed) {
    const int xi = (int)std::floor(x), yi = (int)std::floor(y);
    const float u = smoothstep01(x - (float)xi), v = smoothstep01(y - (float)yi);
    return lerpf(lerpf(hashf(xi, yi, seed), hashf(xi + 1, yi, seed), u),
                 lerpf(hashf(xi, yi + 1, seed), hashf(xi + 1, yi + 1, seed), u), v);
}
float smooth(float a, float b, float x) { return smoothstep01((x - a) / (b - a)); }

// ============================ the scatter meshes =============================
struct SVert {
    Vec3 pos, nrm;
    uint8_t col[4];
    uint8_t misc[4];
};
static_assert(sizeof(SVert) == 32, "scatter vertex layout");

uint8_t b8(float v) { return (uint8_t)(saturate(v) * 255.0f + 0.5f); }

struct Mesh {
    std::vector<SVert> v;
    std::vector<uint32_t> i;
    uint32_t add(const Vec3& p, const Vec3& n, const Vec3& col, float flex, float u, float w, float rough, float ao) {
        SVert s;
        s.pos = p; s.nrm = normalizeSafe(n, Vec3(0, 1, 0));
        s.col[0] = b8(col.x); s.col[1] = b8(col.y); s.col[2] = b8(col.z); s.col[3] = b8(flex);
        s.misc[0] = b8(u); s.misc[1] = b8(w); s.misc[2] = b8(rough); s.misc[3] = b8(ao);
        v.push_back(s);
        return (uint32_t)v.size() - 1;
    }
    void tri(uint32_t a, uint32_t b, uint32_t c) { i.push_back(a); i.push_back(b); i.push_back(c); }
    void quad(uint32_t a, uint32_t b, uint32_t c, uint32_t d) { tri(a, b, c); tri(a, c, d); }
    // For shapes whose triangles know better than a formula which way they face.
    void facet() {
        std::vector<SVert> o;
        std::vector<uint32_t> oi;
        for (size_t t = 0; t + 2 < i.size(); t += 3) {
            SVert a = v[i[t]], b = v[i[t + 1]], c = v[i[t + 2]];
            Vec3 n = cross(b.pos - a.pos, c.pos - a.pos);
            if (dot(n, a.nrm + b.nrm + c.nrm) < 0.0f) n = n * -1.0f;
            n = normalizeSafe(n, Vec3(0, 1, 0));
            a.nrm = normalize(lerp(a.nrm, n, 0.75f)); b.nrm = normalize(lerp(b.nrm, n, 0.75f)); c.nrm = normalize(lerp(c.nrm, n, 0.75f));
            const uint32_t q = (uint32_t)o.size();
            o.push_back(a); o.push_back(b); o.push_back(c);
            oi.push_back(q); oi.push_back(q + 1); oi.push_back(q + 2);
        }
        v.swap(o); i.swap(oi);
    }
};

// A bent strip: grass blade, stalk, leaf of a rosette.
void strip(Mesh& m, const Vec3& root, float yaw, float len, float width, float lean, float droop, int segs,
           const Vec3& c0, const Vec3& c1, float tipW, float flexPow, float toothed = 0.0f) {
    const Vec3 dir(std::cos(yaw), 0, std::sin(yaw)), side(-dir.z, 0, dir.x);
    uint32_t prevL = 0, prevR = 0;
    Vec3 p = root;
    float a = lean;
    for (int s = 0; s <= segs; ++s) {
        const float t = (float)s / (float)segs;
        const Vec3 tan = dir * std::sin(a) + Vec3(0, 1, 0) * std::cos(a);
        const Vec3 n = normalizeSafe(cross(side, tan), Vec3(0, 1, 0));
        float w = width * (t < 0.45f ? lerpf(0.45f, 1.0f, t / 0.45f) : lerpf(1.0f, tipW, (t - 0.45f) / 0.55f));
        if (toothed > 0.0f) w *= 1.0f - toothed * ((s & 1) ? 0.0f : 1.0f);
        const Vec3 col = lerp(c0, c1, t);
        const float fl = std::pow(t, flexPow), ao = lerpf(0.42f, 1.0f, std::pow(t, 0.6f));
        const Vec3 up = n.y < 0 ? n * -1.0f : n;
        const uint32_t L = m.add(p - side * w, up - side * 0.35f, col, fl, t, 0.0f, 0.6f, ao);
        const uint32_t R = m.add(p + side * w, up + side * 0.35f, col * 0.94f, fl, t, 1.0f, 0.6f, ao);
        if (s) m.quad(prevL, prevR, R, L);
        prevL = L; prevR = R;
        p = p + tan * (len / (float)segs);
        a += droop / (float)segs;
    }
}

// A dead leaf: a grid bent along and across its midrib, outline by kind.
void leafMesh(Mesh& m, int kind, float len, const Vec3& col, float curlAlong, float curlAcross, float twist) {
    const int nx = kind == 3 ? 12 : 9, ny = 4;
    auto half = [&](float x) {
        switch (kind) {
        case 0:  return 0.30f * std::pow(std::sin(PI * std::pow(clampf(x, 0.001f, 0.999f), 0.82f)), 0.85f);
        case 1: {
            const float env = 0.40f * std::pow(std::sin(PI * std::pow(clampf(x, 0.001f, 0.999f), 0.9f)), 0.6f);
            return std::max(0.025f, env * lerpf(0.22f, 1.0f, std::pow(std::fabs(std::sin(x * PI * 3.5f + 0.35f)), 0.6f)));
        }
        case 2:  return x < 0.30f ? 0.012f : 0.64f * std::pow((x - 0.30f) / 0.70f, 0.75f);
        default: {
            const float q = std::fabs(x - 0.55f);
            return (x < 0.12f ? 0.012f : 0.50f * std::pow(saturate(1.0f - q * 1.9f), 0.5f) * (0.62f + 0.38f * std::fabs(std::cos(x * 11.0f))));
        }
        }
    };
    auto put = [&](float x, float q) {
        const float h = half(x);
        float ox = x;
        if (kind == 2) ox = x - 0.16f * q * q * saturate((x - 0.3f) * 2.0f);      // the fan's rim is an arc
        const float y = q * h;
        float z = curlAlong * sq(ox - 0.5f) * 1.6f + curlAcross * y * y * 2.4f + twist * (ox - 0.5f) * y * 2.0f - 0.05f * std::exp(-sq(q * 5.0f));
        z += 0.018f * std::sin(ox * 9.0f + y * 7.0f + (float)kind);
        return Vec3((ox - 0.5f) * len, (z + 0.06f) * len, y * len);
    };
    std::vector<uint32_t> id((size_t)(nx + 1) * (size_t)(ny + 1));
    for (int i = 0; i <= nx; ++i)
        for (int j = 0; j <= ny; ++j) {
            const float x = (float)i / (float)nx, q = (float)j / (float)ny * 2.0f - 1.0f, e = 0.02f;
            const Vec3 p = put(x, q);
            const Vec3 du = put(std::min(x + e, 1.0f), q) - put(std::max(x - e, 0.0f), q), dv = put(x, std::min(q + e, 1.0f)) - put(x, std::max(q - e, -1.0f));
            Vec3 n = cross(dv, du);
            if (n.y < 0) n = n * -1.0f;
            id[(size_t)i * (ny + 1) + j] = m.add(p, normalizeSafe(n, Vec3(0, 1, 0)), col * (1.0f - 0.12f * std::fabs(q)), 0.0f, x, q * 0.5f + 0.5f, 0.72f, 0.92f);
        }
    for (int i = 0; i < nx; ++i)
        for (int j = 0; j < ny; ++j) {
            const uint32_t a = id[(size_t)i * (ny + 1) + j], b = id[(size_t)(i + 1) * (ny + 1) + j];
            m.quad(a, b, b + 1, a + 1);
        }
    // the stalk
    const Vec3 s0 = put(0.0f, 0.0f), s1 = s0 + Vec3(-0.30f * len, 0.02f * len, 0.05f * len);
    const Vec3 w(0, 0, 0.012f * len);
    const uint32_t a = m.add(s0 - w, Vec3(0, 1, 0), col * 0.8f, 0, 0, 0.5f, 0.7f, 0.9f), b = m.add(s0 + w, Vec3(0, 1, 0), col * 0.8f, 0, 0, 0.5f, 0.7f, 0.9f);
    const uint32_t c = m.add(s1 + w * 0.6f, Vec3(0, 1, 0), col * 0.7f, 0, 0, 0.5f, 0.7f, 0.9f), d = m.add(s1 - w * 0.6f, Vec3(0, 1, 0), col * 0.7f, 0, 0, 0.5f, 0.7f, 0.9f);
    m.quad(a, b, c, d);
}

void tube(Mesh& m, const Vec3& a, const Vec3& b, float ra, float rb, int n, const Vec3& col, float rough, bool caps, const Vec3& capCol) {
    const Vec3 d = normalizeSafe(b - a, Vec3(1, 0, 0));
    const Vec3 u = normalizeSafe(cross(d, std::fabs(d.y) > 0.9f ? Vec3(1, 0, 0) : Vec3(0, 1, 0)), Vec3(1, 0, 0)), w = cross(d, u);
    std::vector<uint32_t> A, B;
    for (int i = 0; i <= n; ++i) {
        const float t = TWO_PI * (float)i / (float)n;
        const Vec3 o = u * std::cos(t) + w * std::sin(t);
        const float ao = 0.70f + 0.30f * saturate(o.y * 0.8f + 0.5f);
        A.push_back(m.add(a + o * ra, o, col, 0, 0, 0.5f, rough, ao));
        B.push_back(m.add(b + o * rb, o, col, 0, 1, 0.5f, rough, ao));
    }
    for (int i = 0; i < n; ++i) m.quad(A[(size_t)i], B[(size_t)i], B[(size_t)i + 1], A[(size_t)i + 1]);
    if (!caps) return;
    for (int e = 0; e < 2; ++e) {
        const Vec3 c = e ? b : a, nn = e ? d : d * -1.0f;
        const float r = e ? rb : ra;
        const uint32_t o = m.add(c, nn, capCol, 0, 0, 0.5f, rough, 0.9f);
        uint32_t prev = 0;
        for (int i = 0; i <= n; ++i) {
            const float t = TWO_PI * (float)i / (float)n;
            const uint32_t k = m.add(c + (u * std::cos(t) + w * std::sin(t)) * r, nn, capCol, 0, 0, 0.5f, rough, 0.9f);
            if (i) m.tri(o, prev, k);
            prev = k;
        }
    }
}

void pebble(Mesh& m, uint32_t seed, float flat) {
    Rand g(seed);
    const int nu = 8, nv = 5;
    float amp[6], ph[6], fx[6];
    for (int k = 0; k < 6; ++k) { amp[k] = g.r(0.05f, 0.16f); ph[k] = g.r(0, TWO_PI); fx[k] = (float)(1 + (int)(g.f() * 3)); }
    std::vector<uint32_t> id;
    for (int j = 0; j <= nv; ++j)
        for (int i = 0; i <= nu; ++i) {
            const float a = TWO_PI * (float)(i % nu) / (float)nu, b = PI * 0.5f * (1.0f - 1.45f * (float)j / (float)nv);
            float r = 1.0f;
            for (int k = 0; k < 6; ++k) r += amp[k] * std::sin(a * fx[k] + ph[k] + b * (float)(k - 2));
            const Vec3 d(std::cos(a) * std::cos(b), std::sin(b), std::sin(a) * std::cos(b));
            const Vec3 p(d.x * r, (d.y * flat) * lerpf(1.0f, r, 0.5f) + flat * 0.22f, d.z * r * 0.82f);
            id.push_back(m.add(p, Vec3(d.x, d.y / std::max(flat, 0.3f), d.z), Vec3(1, 1, 1), 0, 0.5f, 0.5f, 0.82f, saturate(0.55f + 0.6f * p.y)));
        }
    for (int j = 0; j < nv; ++j)
        for (int i = 0; i < nu; ++i) {
            const uint32_t a = id[(size_t)j * (nu + 1) + i], c = id[(size_t)(j + 1) * (nu + 1) + i];
            m.quad(a, a + 1, c + 1, c);
        }
    m.facet();
}

// What a species is, beyond its mesh.
struct SpeciesDef { float range; float kind; bool shadow; };
enum {
    SpClover = 0, SpDandelion, SpPuff, SpPlantain, SpTuft, SpStalk, SpTuftLow, SpDaisy,
    SpLeaf0, SpLeaf1, SpLeaf2, SpLeaf3, SpPebble0, SpPebble1, SpTwig0, SpTwig1, SpButt, SpScrap
};
const SpeciesDef kSpec[GrassField::kSpecies] = {
    { 20.0f, 0, false }, { 30.0f, 0, false }, { 24.0f, 0, false }, { 20.0f, 0, false },
    { 48.0f, 0, true  }, { 48.0f, 0, true  }, { 30.0f, 0, false }, { 22.0f, 0, false },
    { 26.0f, 1, false }, { 26.0f, 1, false }, { 26.0f, 1, false }, { 26.0f, 1, false },
    { 16.0f, 2, false }, { 16.0f, 2, false }, { 24.0f, 3, false }, { 24.0f, 3, false },
    { 12.0f, 4, false }, { 16.0f, 4, false },
};

void trefoil(Mesh& m, Rand& g, const Vec3& at, float size, float yaw, const Vec3& col, float flex) {
    for (int k = 0; k < 3; ++k) {
        const float a = yaw + (float)k * 2.094f + g.r(-0.12f, 0.12f);
        const Vec3 d(std::cos(a), 0, std::sin(a)), s(-d.z, 0, d.x);
        const float up = g.r(0.10f, 0.34f);
        auto P = [&](float x, float y) { return at + d * (x * size) + s * (y * size) + Vec3(0, (x * up + 0.30f * std::fabs(y) - 0.12f * x * x) * size, 0); };
        const Vec3 nrm(-d.x * up, 1.0f, -d.z * up);
        const float ox[7] = { 0.04f, 0.42f, 0.82f, 0.98f, 0.82f, 0.42f, 0.04f }, oy[7] = { -0.05f, -0.40f, -0.40f, 0.0f, 0.40f, 0.40f, 0.05f };
        const uint32_t mid = m.add(P(0.55f, 0), nrm, lerp(col, Vec3(0.62f, 0.70f, 0.42f), 0.42f), flex, 0.5f, 0.5f, 0.55f, 0.95f);
        uint32_t prev = 0;
        for (int i = 0; i < 7; ++i) {
            const uint32_t v = m.add(P(ox[i], oy[i]), nrm + s * (oy[i] * 0.7f), col * (i == 0 || i == 6 ? 0.7f : 1.0f), flex, 0.5f, 0.5f, 0.55f, i == 0 || i == 6 ? 0.6f : 1.0f);
            if (i) m.tri(mid, prev, v);
            prev = v;
        }
    }
}

void buildSpecies(int s, Mesh& m) {
    Rand g(900u + (uint32_t)s * 37u);
    switch (s) {
    case SpClover:
        for (int k = 0; k < 13; ++k) {
            const float a = g.r(0, TWO_PI), r = 0.115f * std::sqrt(g.f()), h = g.r(0.022f, 0.052f);
            const Vec3 at(std::cos(a) * r, h, std::sin(a) * r);
            const Vec3 col = lerp(Vec3(0.21f, 0.37f, 0.13f), Vec3(0.33f, 0.47f, 0.18f), g.f());
            strip(m, Vec3(at.x * 0.8f, 0, at.z * 0.8f), a, h, 0.0009f, 0.12f, 0.1f, 2, col * 0.6f, col * 0.8f, 0.9f, 1.0f);
            trefoil(m, g, at, g.r(0.011f, 0.017f), g.r(0, TWO_PI), col, 0.55f);
        }
        for (int k = 0; k < 2; ++k) {                       // a white head or two
            const float a = g.r(0, TWO_PI), r = 0.09f * g.f();
            const Vec3 at(std::cos(a) * r, 0.062f, std::sin(a) * r);
            strip(m, Vec3(at.x, 0, at.z), a, 0.060f, 0.0010f, 0.0f, 0.05f, 2, Vec3(0.28f, 0.38f, 0.16f), Vec3(0.40f, 0.48f, 0.24f), 0.9f, 1.0f);
            for (int p = 0; p < 22; ++p) {
                const float b = g.r(0, TWO_PI), el = g.r(-0.4f, 1.4f);
                const Vec3 d(std::cos(b) * std::cos(el), std::sin(el), std::sin(b) * std::cos(el));
                const Vec3 q = at + d * 0.008f, w = normalizeSafe(cross(d, Vec3(0.3f, 1, 0.2f)), Vec3(1, 0, 0)) * 0.0022f;
                const Vec3 c = lerp(Vec3(0.88f, 0.86f, 0.80f), Vec3(0.80f, 0.66f, 0.64f), saturate(0.5f - el * 0.6f));
                m.tri(m.add(at + w, d, c * 0.8f, 0.8f, 0.5f, 0.5f, 0.7f, 0.8f), m.add(at - w, d, c * 0.8f, 0.8f, 0.5f, 0.5f, 0.7f, 0.8f), m.add(q, d, c, 0.8f, 0.5f, 0.5f, 0.7f, 1.0f));
            }
        }
        break;
    case SpDandelion:
    case SpPuff:
        for (int k = 0; k < 9; ++k) {
            const Vec3 c = lerp(Vec3(0.24f, 0.36f, 0.13f), Vec3(0.36f, 0.46f, 0.18f), g.f());
            strip(m, Vec3(0, 0.004f, 0), (float)k * 0.698f + g.r(-0.2f, 0.2f), g.r(0.060f, 0.105f), g.r(0.008f, 0.012f), g.r(0.95f, 1.25f), 0.35f, 8, c * 0.75f, c, 0.25f, 1.4f, 0.42f);
        }
        for (int k = 0; k < (s == SpDandelion ? 2 : 1); ++k) {
            const float a = g.r(0, TWO_PI), h = s == SpPuff ? 0.135f : g.r(0.055f, 0.095f);
            const Vec3 top(std::cos(a) * 0.022f, h, std::sin(a) * 0.022f);
            strip(m, Vec3(0, 0, 0), a, h * 1.03f, 0.0016f, 0.12f, 0.12f, 4, Vec3(0.40f, 0.42f, 0.24f), Vec3(0.52f, 0.46f, 0.34f), 1.0f, 1.2f);
            if (s == SpDandelion) {
                for (int ring = 0; ring < 3; ++ring)
                    for (int p = 0; p < 15 - ring * 3; ++p) {
                        const float b = TWO_PI * ((float)p + 0.5f * (float)ring) / (float)(15 - ring * 3), el = 0.18f + 0.36f * (float)ring;
                        const Vec3 d(std::cos(b) * std::cos(el), std::sin(el), std::sin(b) * std::cos(el)), w(-std::sin(b) * 0.0021f, 0, std::cos(b) * 0.0021f);
                        const Vec3 c = lerp(Vec3(0.92f, 0.74f, 0.10f), Vec3(0.96f, 0.82f, 0.22f), g.f()) * (1.0f - 0.08f * (float)ring);
                        const Vec3 o = top + Vec3(0, 0.0015f * (float)ring, 0);
                        const uint32_t A = m.add(o + w * 0.5f, Vec3(0, 1, 0), c * 0.8f, 0.9f, 0.5f, 0.5f, 0.7f, 0.8f), B = m.add(o - w * 0.5f, Vec3(0, 1, 0), c * 0.8f, 0.9f, 0.5f, 0.5f, 0.7f, 0.8f);
                        const float L = 0.0165f - 0.0032f * (float)ring;
                        m.quad(A, B, m.add(o + d * L - w, d + Vec3(0, 1, 0), c, 0.9f, 0.5f, 0.5f, 0.7f, 1.0f), m.add(o + d * L + w, d + Vec3(0, 1, 0), c, 0.9f, 0.5f, 0.5f, 0.7f, 1.0f));
                    }
            } else {
                for (int p = 0; p < 110; ++p) {
                    const float z = 1.0f - 2.0f * ((float)p + 0.5f) / 110.0f, b = (float)p * 2.39996f, r = std::sqrt(std::max(0.0f, 1 - z * z));
                    const Vec3 d(std::cos(b) * r, z, std::sin(b) * r), u = normalizeSafe(cross(d, Vec3(0.21f, 1, 0.4f)), Vec3(1, 0, 0)), w = cross(d, u);
                    const Vec3 q = top + d * 0.0185f;
                    const Vec3 c(0.66f, 0.65f, 0.62f);
                    m.tri(m.add(q + u * 0.0046f, d, c, 0.9f, 0.5f, 0.5f, 0.9f, 1.0f), m.add(q + (u * -0.5f + w * 0.87f) * 0.0046f, d, c, 0.9f, 0.5f, 0.5f, 0.9f, 1.0f), m.add(q + (u * -0.5f - w * 0.87f) * 0.0046f, d, c, 0.9f, 0.5f, 0.5f, 0.9f, 1.0f));
                    m.tri(m.add(top, d, Vec3(0.45f, 0.40f, 0.32f), 0.9f, 0.5f, 0.5f, 0.9f, 0.6f), m.add(q + u * 0.0005f, d, c * 0.8f, 0.9f, 0.5f, 0.5f, 0.9f, 1.0f), m.add(q - u * 0.0005f, d, c * 0.8f, 0.9f, 0.5f, 0.5f, 0.9f, 1.0f));
                }
            }
        }
        break;
    case SpPlantain:
        for (int k = 0; k < 8; ++k) {
            const Vec3 c = lerp(Vec3(0.22f, 0.34f, 0.12f), Vec3(0.34f, 0.43f, 0.18f), g.f());
            strip(m, Vec3(0, 0.003f, 0), (float)k * 0.785f + g.r(-0.25f, 0.25f), g.r(0.050f, 0.085f), g.r(0.013f, 0.020f), g.r(0.90f, 1.20f), 0.45f, 5, c * 0.7f, c, 0.30f, 1.4f);
        }
        for (int k = 0; k < 2; ++k) strip(m, Vec3(0, 0, 0), g.r(0, TWO_PI), g.r(0.09f, 0.14f), 0.0022f, 0.1f, 0.2f, 4, Vec3(0.30f, 0.36f, 0.16f), Vec3(0.42f, 0.36f, 0.22f), 0.9f, 1.2f);
        break;
    case SpTuft:
    case SpTuftLow: {
        const bool low = s == SpTuftLow;
        for (int k = 0; k < (low ? 22 : 34); ++k) {
            const float a = g.r(0, TWO_PI), r = (low ? 0.050f : 0.060f) * std::sqrt(g.f());
            const float len = low ? g.r(0.06f, 0.15f) : g.r(0.14f, 0.34f);
            Vec3 c = lerp(Vec3(0.28f, 0.40f, 0.13f), Vec3(0.44f, 0.50f, 0.20f), g.f());
            if (g.f() < 0.16f) c = lerp(Vec3(0.58f, 0.50f, 0.28f), Vec3(0.66f, 0.58f, 0.36f), g.f());
            strip(m, Vec3(std::cos(a) * r, 0, std::sin(a) * r), a + g.r(-0.6f, 0.6f), len, g.r(0.0018f, 0.0034f), g.r(0.05f, 0.45f), g.r(0.35f, 1.35f), 5, c * Vec3(0.62f, 0.62f, 0.62f), c, 0.05f, 1.3f);
        }
        break;
    }
    case SpStalk:
        for (int k = 0; k < 9; ++k) {
            const float a = g.r(0, TWO_PI), r = 0.07f * std::sqrt(g.f()), len = g.r(0.24f, 0.52f), lean = g.r(0.02f, 0.22f), droop = g.r(0.10f, 0.40f);
            const Vec3 c0 = lerp(Vec3(0.42f, 0.38f, 0.20f), Vec3(0.56f, 0.48f, 0.28f), g.f()), c1 = lerp(Vec3(0.66f, 0.57f, 0.36f), Vec3(0.74f, 0.65f, 0.44f), g.f());
            const Vec3 root(std::cos(a) * r, 0, std::sin(a) * r);
            strip(m, root, a, len, 0.0013f, lean, droop, 6, c0, c1, 0.7f, 1.4f);
            // the ear: spikelets up the last fifth
            const Vec3 dir(std::cos(a), 0, std::sin(a));
            Vec3 p = root; float an = lean;
            for (int q = 0; q < 24; ++q) {
                const Vec3 tn = dir * std::sin(an) + Vec3(0, 1, 0) * std::cos(an);
                p = p + tn * (len / 24.0f); an += droop / 24.0f;
                if (q < 17) continue;
                for (int e = 0; e < 3; ++e) {
                    const float b = g.r(0, TWO_PI);
                    const Vec3 o = normalizeSafe(Vec3(std::cos(b), 0.9f, std::sin(b)) + tn, Vec3(0, 1, 0)), w = normalizeSafe(cross(o, Vec3(0.3f, 0.4f, 1)), Vec3(1, 0, 0)) * 0.0019f;
                    const float fl = std::pow((float)q / 24.0f, 1.4f);
                    const Vec3 cc = c1 * g.r(0.8f, 1.05f);
                    m.quad(m.add(p, o, cc * 0.8f, fl, 0.5f, 0.5f, 0.8f, 0.9f), m.add(p + o * 0.008f + w, o, cc, fl, 0.5f, 0.5f, 0.8f, 1.0f), m.add(p + o * 0.018f, o, cc * 1.05f, fl, 0.5f, 0.5f, 0.8f, 1.0f), m.add(p + o * 0.008f - w, o, cc, fl, 0.5f, 0.5f, 0.8f, 1.0f));
                }
            }
        }
        break;
    case SpDaisy:
        for (int k = 0; k < 7; ++k) { const Vec3 c = lerp(Vec3(0.26f, 0.38f, 0.14f), Vec3(0.36f, 0.45f, 0.18f), g.f()); strip(m, Vec3(0, 0.003f, 0), (float)k * 0.9f, g.r(0.022f, 0.034f), 0.0065f, 1.0f, 0.3f, 4, c * 0.7f, c, 0.6f, 1.4f); }
        for (int k = 0; k < 3; ++k) {
            const float a = g.r(0, TWO_PI), h = g.r(0.045f, 0.075f), r = g.r(0.01f, 0.05f);
            const Vec3 top(std::cos(a) * r, h, std::sin(a) * r);
            strip(m, Vec3(top.x * 0.4f, 0, top.z * 0.4f), a, h, 0.0011f, std::atan2(r * 0.6f, h), 0.0f, 3, Vec3(0.34f, 0.40f, 0.18f), Vec3(0.42f, 0.46f, 0.22f), 1.0f, 1.2f);
            const uint32_t c0 = m.add(top + Vec3(0, 0.0022f, 0), Vec3(0, 1, 0), Vec3(0.88f, 0.68f, 0.12f), 0.9f, 0.5f, 0.5f, 0.8f, 1.0f);
            uint32_t pv = 0;
            for (int q = 0; q <= 8; ++q) { const float b = TWO_PI * (float)q / 8.0f; const uint32_t v = m.add(top + Vec3(std::cos(b) * 0.0042f, 0.0006f, std::sin(b) * 0.0042f), Vec3(std::cos(b), 1, std::sin(b)), Vec3(0.80f, 0.56f, 0.10f), 0.9f, 0.5f, 0.5f, 0.8f, 0.9f); if (q) m.tri(c0, pv, v); pv = v; }
            for (int q = 0; q < 18; ++q) {
                const float b = TWO_PI * (float)q / 18.0f; const Vec3 d(std::cos(b), 0.10f, std::sin(b)), w(-d.z * 0.0016f, 0, d.x * 0.0016f);
                const Vec3 c(0.88f, 0.87f, 0.86f);
                m.quad(m.add(top + d * 0.0036f - w * 0.6f, Vec3(0, 1, 0), c * 0.9f, 0.9f, 0.5f, 0.5f, 0.7f, 0.9f), m.add(top + d * 0.0036f + w * 0.6f, Vec3(0, 1, 0), c * 0.9f, 0.9f, 0.5f, 0.5f, 0.7f, 0.9f), m.add(top + d * 0.0120f + w, d + Vec3(0, 1, 0), c, 0.9f, 0.5f, 0.5f, 0.7f, 1.0f), m.add(top + d * 0.0120f - w, d + Vec3(0, 1, 0), c, 0.9f, 0.5f, 0.5f, 0.7f, 1.0f));
            }
        }
        break;
    case SpLeaf0: leafMesh(m, 0, 0.075f, Vec3(1, 1, 1),  0.55f, 0.9f, 0.3f); break;
    case SpLeaf1: leafMesh(m, 1, 0.095f, Vec3(1, 1, 1),  0.40f, 0.6f, -0.4f); break;
    case SpLeaf2: leafMesh(m, 2, 0.065f, Vec3(1, 1, 1),  0.25f, 0.35f, 0.2f); break;
    case SpLeaf3: leafMesh(m, 3, 0.115f, Vec3(1, 1, 1),  0.35f, 0.45f, -0.2f); break;
    case SpPebble0: pebble(m, 11u, 0.62f); break;
    case SpPebble1: pebble(m, 29u, 0.45f); break;
    case SpTwig0:
    case SpTwig1: {
        Vec3 p(-0.09f, 0.006f, 0); float a = g.r(-0.3f, 0.3f), r = 0.0042f;
        for (int k = 0; k < 6; ++k) {
            const Vec3 q = p + Vec3(std::cos(a) * 0.034f, g.r(-0.003f, 0.005f), std::sin(a) * 0.034f);
            const Vec3 q2(q.x, std::max(q.y, 0.004f), q.z);
            tube(m, p, q2, r, r * 0.86f, 5, Vec3(0.34f, 0.27f, 0.20f) * g.r(0.85f, 1.15f), 0.88f, false, Vec3());
            if (k == 2 || (s == SpTwig1 && k == 4)) { const float b = a + (g.f() < 0.5f ? 0.8f : -0.8f); tube(m, q2, q2 + Vec3(std::cos(b) * 0.045f, 0.008f, std::sin(b) * 0.045f), r * 0.6f, r * 0.25f, 4, Vec3(0.36f, 0.29f, 0.22f), 0.88f, false, Vec3()); }
            p = q2; a += g.r(-0.35f, 0.35f); r *= 0.86f;
        }
        break;
    }
    case SpButt:
        tube(m, Vec3(-0.012f, 0.004f, 0), Vec3(0.004f, 0.0038f, 0.0008f), 0.0039f, 0.0039f, 8, Vec3(0.66f, 0.47f, 0.28f), 0.8f, true, Vec3(0.60f, 0.52f, 0.40f));
        tube(m, Vec3(0.004f, 0.0038f, 0.0008f), Vec3(0.011f, 0.0034f, 0.0020f), 0.0038f, 0.0032f, 8, Vec3(0.82f, 0.80f, 0.76f), 0.85f, true, Vec3(0.09f, 0.085f, 0.08f));
        break;
    case SpScrap: {                                          // a crumpled receipt
        const int n = 6;
        std::vector<uint32_t> id;
        for (int j = 0; j <= n; ++j) for (int i = 0; i <= n; ++i) {
            const float x = ((float)i / n - 0.5f) * 0.055f, z = ((float)j / n - 0.5f) * 0.085f;
            const float y = 0.004f + 0.011f * std::fabs(std::sin(x * 95.0f + z * 40.0f)) + 0.009f * std::fabs(std::cos(z * 78.0f - x * 30.0f)) * saturate((float)i / n + 0.2f);
            id.push_back(m.add(Vec3(x, y, z), Vec3(0, 1, 0), Vec3(0.80f, 0.79f, 0.75f) * (0.86f + 0.14f * hashf(i, j, 5)), 0, 0.5f, 0.5f, 0.85f, 0.9f));
        }
        for (int j = 0; j < n; ++j) for (int i = 0; i < n; ++i) { const uint32_t a = id[(size_t)j * (n + 1) + i]; m.quad(a, a + 1, a + n + 2, a + n + 1); }
        m.facet();
        break;
    }
    default: break;
    }
}

uint32_t packTint(const Vec3& c, float seed) {
    return (uint32_t)b8(c.x) | ((uint32_t)b8(c.y) << 8) | ((uint32_t)b8(c.z) << 16) | ((uint32_t)b8(seed) << 24);
}

struct CBGrass {
    float a[4], b[4], c[4], d[4];
    float push[GrassField::kMaxPushers][4];
};

const int kBladesPerTile = 16000;            // at density 1: 4000 to the square metre
const int kMaxSegs = 4;

} // namespace

// ---------------------------------------------------------------------------
struct GrassField::Gpu {
    GpuProgram blade, bladePre, scatter, scatterPre, scatterShadow;
    ID3D11Buffer* ib[kMaxSegs + 1] = {};
    ID3D11Buffer *tileVB = nullptr, *instVB = nullptr, *cb = nullptr;
    uint32_t tileCap = 0, instCap = 0;
    ID3D11Buffer *meshVB = nullptr, *meshIB = nullptr;
    struct Part { uint32_t firstIndex, count; int baseVertex; } part[kSpecies] = {};
    ID3D11Texture2D *windTex = nullptr, *trampleTex = nullptr;
    ID3D11ShaderResourceView *wind = nullptr, *trample = nullptr;
    ID3D11RasterizerState *noCull = nullptr, *noCullShadow = nullptr;
    CBGrass data = {};
    void release() {
        blade.release(); bladePre.release(); scatter.release(); scatterPre.release(); scatterShadow.release();
        for (ID3D11Buffer*& b : ib) safeRelease(b);
        safeRelease(tileVB); safeRelease(instVB); safeRelease(cb); safeRelease(meshVB); safeRelease(meshIB);
        safeRelease(wind); safeRelease(trample); safeRelease(windTex); safeRelease(trampleTex);
        safeRelease(noCull); safeRelease(noCullShadow);
    }
};

GrassField::~GrassField() { release(); }

void GrassField::release() {
    if (!m_gpu) return;
    m_gpu->release();
    delete m_gpu;
    m_gpu = nullptr;
}

// ================================== growing ==================================
void GrassField::buildTiles() {
    const float H = m_terrain->cfg().halfSize;
    m_tileN = (int)std::ceil(2.0f * H / m_tileSize);
    m_tileAt.assign((size_t)m_tileN * (size_t)m_tileN, -1);
    std::vector<float> cover(m_tileAt.size(), 0.0f);
    parallel(m_tileN, [&](int j) {
        for (int i = 0; i < m_tileN; ++i) {
            const float x0 = -H + (float)i * m_tileSize, z0 = -H + (float)j * m_tileSize;
            float mx = 0.0f;
            for (int b = 0; b < 7; ++b) for (int a = 0; a < 7; ++a)
                mx = std::max(mx, m_terrain->sample(x0 + ((float)a + 0.5f) * m_tileSize / 7.0f, z0 + ((float)b + 0.5f) * m_tileSize / 7.0f).turf);
            cover[(size_t)j * m_tileN + i] = mx;
        }
    });
    m_tiles.clear();
    for (int j = 0; j < m_tileN; ++j)
        for (int i = 0; i < m_tileN; ++i) {
            const float c = cover[(size_t)j * m_tileN + i];
            if (c < 0.02f) continue;
            m_tileAt[(size_t)j * m_tileN + i] = (int)m_tiles.size();
            m_tiles.push_back(Tile{ -H + (float)i * m_tileSize, -H + (float)j * m_tileSize, c });
        }
}

void GrassField::buildScatter() {
    const float H = m_terrain->cfg().halfSize;
    m_chunkN = (int)std::ceil(2.0f * H / m_chunkSize);
    const size_t C = (size_t)m_chunkN * (size_t)m_chunkN;
    std::vector<std::vector<Instance>> bins(C * kSpecies);

    const Vec3 leafPal[6] = { Vec3(0.45f, 0.33f, 0.21f), Vec3(0.53f, 0.41f, 0.25f), Vec3(0.39f, 0.28f, 0.19f),
                              Vec3(0.60f, 0.49f, 0.25f), Vec3(0.47f, 0.29f, 0.19f), Vec3(0.50f, 0.44f, 0.35f) };
    parallel(m_chunkN, [&](int cj) {
        for (int ci = 0; ci < m_chunkN; ++ci) {
            const float x0 = -H + (float)ci * m_chunkSize, z0 = -H + (float)cj * m_chunkSize;
            std::vector<Instance>* out = &bins[((size_t)cj * m_chunkN + ci) * kSpecies];
            Rand g(hash2(ci, cj, 77));
            auto put = [&](int sp, float x, float z, float scale, const Vec3& tint, float tilt) {
                Instance q;
                q.pos = Vec3(x, m_terrain->heightAt(x, z), z);
                q.yaw = g.r(0, TWO_PI); q.scale = scale; q.tint = packTint(tint, g.f());
                q.tiltX = g.r(-tilt, tilt); q.tiltZ = g.r(-tilt, tilt);
                out[sp].push_back(q);
            };
            // one jittered grid per family
            auto grid = [&](float step, auto fn) {
                const int n = (int)(m_chunkSize / step);
                for (int b = 0; b < n; ++b) for (int a = 0; a < n; ++a) {
                    const float x = x0 + ((float)a + g.f()) * m_chunkSize / (float)n, z = z0 + ((float)b + g.f()) * m_chunkSize / (float)n;
                    const float roll = g.f();
                    if (std::fabs(x) > H - 1.0f || std::fabs(z) > H - 1.0f) continue;
                    const TerrainSample s = m_terrain->sample(x, z);
                    if (s.hard < 0.03f || s.prop < 0.015f || s.shore > 4.0f) continue;
                    fn(x, z, roll, s);
                }
            };
            // ---- growing things
            grid(0.42f, [&](float x, float z, float roll, const TerrainSample& s) {
                if (s.path < 0.05f || s.turf < 0.3f) return;
                const float patch = valueNoise(x * 0.16f, z * 0.16f, 5) * 0.65f + valueNoise(x * 0.55f, z * 0.55f, 6) * 0.35f;
                const float p = smooth(0.58f, 0.74f, patch) * (1.0f - s.wild * 0.6f) * 0.85f;
                if (roll < p) put(SpClover, x, z, g.r(0.75f, 1.25f), Vec3(1, 1, 1) * g.r(0.82f, 1.05f), 0.05f);
            });
            grid(0.95f, [&](float x, float z, float roll, const TerrainSample& s) {
                if (s.path < 0.04f || s.turf < 0.15f) return;
                const float n = valueNoise(x * 0.11f, z * 0.11f, 9);
                const float p = 0.05f + 0.30f * smooth(0.5f, 0.8f, n);
                const Vec3 t = Vec3(1, 1, 1) * g.r(0.85f, 1.05f);
                if (roll < p * 0.62f) put(SpDandelion, x, z, g.r(0.8f, 1.25f), t, 0.05f);
                else if (roll < p * 0.80f) put(SpPuff, x, z, g.r(0.85f, 1.2f), t, 0.05f);
                else if (roll < p * 1.5f) put(SpPlantain, x, z, g.r(0.75f, 1.2f), t, 0.05f);
                else if (roll > 0.955f && n < 0.42f && s.turf > 0.6f) for (int k = 0; k < 4; ++k) put(SpDaisy, x + g.r(-0.35f, 0.35f), z + g.r(-0.35f, 0.35f), g.r(0.85f, 1.25f), t, 0.05f);
            });
            grid(0.40f, [&](float x, float z, float roll, const TerrainSample& s) {
                if (s.path < 0.08f || s.turf < 0.12f) return;
                const bool dune = s.shore > -18.0f;
                const float p = dune ? 0.35f * s.turf : saturate(s.wild * 1.2f - 0.28f) * 0.65f * saturate(s.turf * 1.5f);
                const Vec3 t = dune ? Vec3(1.12f, 1.04f, 0.95f) * g.r(0.8f, 0.95f) : Vec3(1, 1, 1) * g.r(0.78f, 1.02f);
                if (roll < p) {
                    if (g.f() < (s.wild > 0.62f || dune ? 0.60f : 0.18f)) put(SpTuft, x, z, g.r(0.65f, 1.20f), t, 0.10f);
                    else put(SpTuftLow, x, z, g.r(0.8f, 1.35f), t, 0.10f);
                } else if (s.wild > 0.55f && roll > 1.0f - 0.10f * s.wild * s.turf) {
                    put(SpStalk, x, z, g.r(0.7f, 1.2f), t, 0.10f);
                }
            });
            // ---- fallen leaves, one by one
            grid(0.23f, [&](float x, float z, float roll, const TerrainSample& s) {
                if (s.shore > -9.0f) return;
                const float drift = valueNoise(x * 0.7f, z * 0.7f, 21);
                float p = s.litter * (s.path < 0.0f ? 0.16f : 0.60f) * smooth(0.22f, 0.65f, drift);
                p += 0.10f * smooth(0.20f, 0.02f, std::fabs(s.path)) * smooth(0.45f, 0.7f, drift) * smooth(0.0f, 0.25f, s.litter + 0.06f);
                p += 0.22f * smooth(0.35f, 0.05f, s.hard) * smooth(0.5f, 0.75f, drift);
                p += 0.006f * saturate(s.turf + (s.path < 0.0f ? 0.6f : 0.0f));
                if (roll >= p) return;
                const int kind = (int)(valueNoise(x * 0.045f, z * 0.045f, 33) * 3.2f + g.r(0.0f, 0.9f)) & 3;
                const Vec3 c = leafPal[(int)(g.f() * g.f() * 5.99f)] * g.r(0.78f, 1.12f);
                put(SpLeaf0 + kind, x, z, g.r(0.65f, 1.15f), c, s.turf > 0.4f ? 0.45f : 0.16f);
                if (s.turf > 0.4f) out[SpLeaf0 + kind].back().pos.y += g.r(0.008f, 0.030f);
            });
            // ---- stones, twigs and what people drop
            grid(0.26f, [&](float x, float z, float roll, const TerrainSample& s) {
                float p = 0.16f * smooth(0.30f, 0.02f, std::fabs(s.path + 0.04f)) + 0.13f * s.wear * (1.0f - s.turf) + 0.22f * saturate(s.gravel) + 0.14f * smooth(0.30f, 0.03f, s.hard);
                p += 0.012f * smooth(-9.0f, -3.0f, s.shore);
                if (s.path < -0.35f) p *= 0.10f;
                if (roll >= p * valueNoise(x * 1.3f, z * 1.3f, 41) * 1.6f) return;
                const Vec3 c = lerp(Vec3(0.44f, 0.42f, 0.39f), Vec3(0.66f, 0.60f, 0.52f), g.f()) * g.r(0.75f, 1.1f);
                put(g.f() < 0.5f ? SpPebble0 : SpPebble1, x, z, lerpf(0.004f, 0.016f, g.f() * g.f() * g.f()) + 0.002f, c, 0.2f);
            });
            grid(0.62f, [&](float x, float z, float roll, const TerrainSample& s) {
                const float p = s.litter * (s.path < 0.0f ? 0.06f : 0.30f);
                if (roll < p) put(g.f() < 0.5f ? SpTwig0 : SpTwig1, x, z, g.r(0.45f, 1.25f), Vec3(1, 1, 1) * g.r(0.7f, 1.1f), s.turf > 0.4f ? 0.2f : 0.03f);
                const float kerb = std::max(smooth(0.45f, 0.05f, s.hard), smooth(0.35f, 0.05f, std::fabs(s.path)) * 0.6f);
                if (roll > 1.0f - 0.055f * kerb) put(SpButt, x, z, g.r(0.9f, 1.1f), Vec3(1, 1, 1) * g.r(0.8f, 1.05f), 0.02f);
                else if (roll > 1.0f - 0.068f * kerb) put(SpScrap, x, z, g.r(0.6f, 1.1f), lerp(Vec3(1, 1, 1), Vec3(0.75f, 0.72f, 0.62f), g.f()), 0.05f);
            });
        }
    });
    m_inst.clear();
    m_ranges.assign(C * kSpecies, Range{ 0, 0 });
    for (size_t k = 0; k < bins.size(); ++k) {
        m_ranges[k].first = (uint32_t)m_inst.size();
        m_ranges[k].count = (uint32_t)bins[k].size();
        m_inst.insert(m_inst.end(), bins[k].begin(), bins[k].end());
    }
}

// =================================== GPU =====================================
bool GrassField::reloadShaders(Renderer& r, std::string& error) {
    if (!m_gpu) return false;
    static const D3D11_INPUT_ELEMENT_DESC bladeLayout[] = {
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 0, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
    };
    static const D3D11_INPUT_ELEMENT_DESC scatLayout[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,    0,  0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "NORMAL",   0, DXGI_FORMAT_R32G32B32_FLOAT,    0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR",    0, DXGI_FORMAT_R8G8B8A8_UNORM,     0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R8G8B8A8_UNORM,     0, 28, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1,  0, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TEXCOORD", 2, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 16, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TEXCOORD", 3, DXGI_FORMAT_R8G8B8A8_UNORM,     1, 20, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
    };
    const std::wstring f = r.shaderDir() + L"grass.hlsl";
    GpuProgram p[5];
    static const struct { const char *vs, *ps; bool blade; } kProg[5] = {
        { "VSBlade", "PSBlade", true }, { "VSBladePre", "PSBladePre", true }, { "VSScatter", "PSScatter", false },
        { "VSScatterPre", "PSScatterPre", false }, { "VSScatterShadow", "PSScatterShadow", false },
    };
    std::string errs[5];
    bool good[5] = {};
    parallel(5, [&](int k) {
        good[k] = compileGpuProgram(r.device(), f, kProg[k].vs, kProg[k].ps, kProg[k].blade ? bladeLayout : scatLayout, kProg[k].blade ? 1u : 7u, p[k], errs[k]);
    });
    for (int k = 0; k < 5; ++k)
        if (!good[k]) { error = errs[k]; for (GpuProgram& q : p) q.release(); return false; }
    m_gpu->blade.release();         m_gpu->blade = p[0];
    m_gpu->bladePre.release();      m_gpu->bladePre = p[1];
    m_gpu->scatter.release();       m_gpu->scatter = p[2];
    m_gpu->scatterPre.release();    m_gpu->scatterPre = p[3];
    m_gpu->scatterShadow.release(); m_gpu->scatterShadow = p[4];
    return true;
}

bool GrassField::create(Renderer& r, const CityTerrain& terrain, std::string& error) {
    release();
    error.clear();
    if (!terrain.ready()) { error = "grass: the terrain has no GPU side yet"; return false; }
    const double t0 = nowSec();
    m_terrain = &terrain;
    buildTiles();
    buildScatter();
    m_gpu = new Gpu();
    auto fail = [&](const std::string& e) { error = e; release(); return false; };

    ID3D11Device* dev = r.device();
    auto buffer = [&](const void* data, size_t bytes, UINT bind) {
        D3D11_BUFFER_DESC bd = {};
        bd.ByteWidth = (UINT)bytes; bd.Usage = D3D11_USAGE_IMMUTABLE; bd.BindFlags = bind;
        D3D11_SUBRESOURCE_DATA sr = {};
        sr.pSysMem = data;
        ID3D11Buffer* b = nullptr;
        dev->CreateBuffer(&bd, &sr, &b);
        return b;
    };
    for (int s = 1; s <= kMaxSegs; ++s) {
        std::vector<uint32_t> idx;
        idx.reserve((size_t)kBladesPerTile * (size_t)s * 6);
        const uint32_t vpb = 2u * ((uint32_t)s + 1u);
        for (uint32_t b = 0; b < (uint32_t)kBladesPerTile; ++b)
            for (uint32_t k = 0; k < (uint32_t)s; ++k) {
                const uint32_t o = b * vpb + k * 2;
                const uint32_t q[6] = { o, o + 2, o + 1, o + 1, o + 2, o + 3 };
                idx.insert(idx.end(), q, q + 6);
            }
        m_gpu->ib[s] = buffer(idx.data(), idx.size() * 4, D3D11_BIND_INDEX_BUFFER);
        if (!m_gpu->ib[s]) return fail("grass: index buffer creation failed");
    }
    {
        Mesh all;
        for (int s = 0; s < kSpecies; ++s) {
            Mesh m;
            buildSpecies(s, m);
            m_gpu->part[s].baseVertex = (int)all.v.size();
            m_gpu->part[s].firstIndex = (uint32_t)all.i.size();
            m_gpu->part[s].count = (uint32_t)m.i.size();
            all.v.insert(all.v.end(), m.v.begin(), m.v.end());
            all.i.insert(all.i.end(), m.i.begin(), m.i.end());
        }
        m_gpu->meshVB = buffer(all.v.data(), all.v.size() * sizeof(SVert), D3D11_BIND_VERTEX_BUFFER);
        m_gpu->meshIB = buffer(all.i.data(), all.i.size() * 4, D3D11_BIND_INDEX_BUFFER);
        if (!m_gpu->meshVB || !m_gpu->meshIB) return fail("grass: scatter mesh creation failed");
    }
    {
        D3D11_BUFFER_DESC bd = {};
        bd.ByteWidth = sizeof(CBGrass); bd.Usage = D3D11_USAGE_DYNAMIC;
        bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER; bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(dev->CreateBuffer(&bd, nullptr, &m_gpu->cb))) return fail("grass: constant buffer creation failed");
    }
    {
        D3D11_TEXTURE2D_DESC td = {};
        td.Width = td.Height = kWindN; td.MipLevels = 1; td.ArraySize = 1; td.Format = DXGI_FORMAT_R32G32_FLOAT;
        td.SampleDesc.Count = 1; td.Usage = D3D11_USAGE_DEFAULT; td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        dev->CreateTexture2D(&td, nullptr, &m_gpu->windTex);
        td.Width = td.Height = kTrampleN; td.Format = DXGI_FORMAT_R8_UNORM;
        dev->CreateTexture2D(&td, nullptr, &m_gpu->trampleTex);
        if (!m_gpu->windTex || !m_gpu->trampleTex) return fail("grass: field texture creation failed");
        dev->CreateShaderResourceView(m_gpu->windTex, nullptr, &m_gpu->wind);
        dev->CreateShaderResourceView(m_gpu->trampleTex, nullptr, &m_gpu->trample);
    }
    {
        D3D11_RASTERIZER_DESC rd = {};
        rd.FillMode = D3D11_FILL_SOLID; rd.CullMode = D3D11_CULL_NONE;
        rd.DepthClipEnable = TRUE; rd.MultisampleEnable = TRUE; rd.AntialiasedLineEnable = TRUE;
        dev->CreateRasterizerState(&rd, &m_gpu->noCull);
        rd.DepthBias = 250; rd.SlopeScaledDepthBias = 1.6f; rd.DepthBiasClamp = 0.01f; rd.MultisampleEnable = FALSE; rd.AntialiasedLineEnable = FALSE;
        dev->CreateRasterizerState(&rd, &m_gpu->noCullShadow);
    }
    std::string serr;
    if (!reloadShaders(r, serr)) return fail(serr);

    m_wind.assign((size_t)kWindN * kWindN * 2, 0.0f);
    m_windPrimed = false;
    m_trample.assign((size_t)kTrampleN * kTrampleN, 0.0f);
    m_trampleOwner.assign(m_trample.size(), 0x7fffffff);
    m_trampleBytes.assign(m_trample.size(), 0);
    m_buildSec = (float)(nowSec() - t0);
    return true;
}

// ================================= every frame ===============================
namespace {
constexpr float kWindCell = 4.0f;
constexpr float kTrampleCell = 0.20f;
int wrapi(int a, int n) { a %= n; return a < 0 ? a + n : a; }
}

void GrassField::setPushers(const GrassPusher* p, int count) {
    m_pushCount = std::min(std::max(count, 0), kMaxPushers);
    for (int i = 0; i < m_pushCount; ++i) m_push[i] = p[i];
}

// A cell of the torus stands for whichever piece of the world, 128 m apart, is
// nearest the camera. A few rows a frame: the gusts are tens of metres across.
void GrassField::updateWind(const Wind& wind, const Vec3& cam) {
    const int rows = m_windPrimed ? 4 : kWindN;
    const float blend = m_windPrimed ? 0.55f : 1.0f;
    const int ci = (int)std::floor(cam.x / kWindCell), cj = (int)std::floor(cam.z / kWindCell);
    for (int q = 0; q < rows; ++q) {
        const int j = m_windRow;
        m_windRow = (m_windRow + 1) % kWindN;
        const int wj = cj - kWindN / 2 + wrapi(j - (cj - kWindN / 2), kWindN);
        for (int i = 0; i < kWindN; ++i) {
            const int wi = ci - kWindN / 2 + wrapi(i - (ci - kWindN / 2), kWindN);
            const Vec3 v = wind.velocityFast(Vec3(((float)wi + 0.5f) * kWindCell, 0.9f, ((float)wj + 0.5f) * kWindCell));
            float* o = &m_wind[((size_t)j * kWindN + i) * 2];
            o[0] = lerpf(o[0], v.x, blend);
            o[1] = lerpf(o[1], v.z, blend);
        }
    }
    m_windPrimed = true;
}

void GrassField::updateTrample(float dt, const Vec3& cam) {
    const int N = kTrampleN;
    const int ci = (int)std::floor(cam.x / kTrampleCell), cj = (int)std::floor(cam.z / kTrampleCell);
    const float decay = dt / std::max(settings.recover, 0.1f);
    for (int j = 0; j < N; ++j) {
        const int wj = cj - N / 2 + wrapi(j - (cj - N / 2), N);
        for (int i = 0; i < N; ++i) {
            const int wi = ci - N / 2 + wrapi(i - (ci - N / 2), N);
            const size_t o = (size_t)j * N + i;
            const int owner = (wi & 0xffff) | (wj << 16);
            if (m_trampleOwner[o] != owner) { m_trampleOwner[o] = owner; m_trample[o] = 0.0f; }
            else if (m_trample[o] > 0.0f) m_trample[o] = std::max(0.0f, m_trample[o] - decay);
        }
    }
    for (int k = 0; k < m_pushCount; ++k) {
        const GrassPusher& p = m_push[k];
        const float r = p.radius * 0.95f;
        const int i0 = (int)std::floor((p.pos.x - r) / kTrampleCell), i1 = (int)std::floor((p.pos.x + r) / kTrampleCell);
        const int j0 = (int)std::floor((p.pos.z - r) / kTrampleCell), j1 = (int)std::floor((p.pos.z + r) / kTrampleCell);
        for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) {
            if (std::abs(i - ci) >= N / 2 || std::abs(j - cj) >= N / 2) continue;
            const float dx = ((float)i + 0.5f) * kTrampleCell - p.pos.x, dz = ((float)j + 0.5f) * kTrampleCell - p.pos.z;
            float& o = m_trample[(size_t)wrapi(j, N) * N + wrapi(i, N)];
            o = std::max(o, saturate(1.35f - std::sqrt(dx * dx + dz * dz) / std::max(r, 0.05f)));
        }
    }
    for (size_t o = 0; o < m_trample.size(); ++o) m_trampleBytes[o] = (uint8_t)(saturate(m_trample[o]) * 255.0f);
}

void GrassField::cull(const Vec3& cam, const Vec3& fwd, float fovY, float aspect) {
    const Vec3 f = normalizeSafe(fwd, Vec3(0, 0, 1));
    const Vec3 rt = normalizeSafe(cross(Vec3(0, 1, 0), f), Vec3(1, 0, 0)), up = cross(f, rt);
    const float th = std::tan(fovY * 0.5f), tw = th * aspect;
    m_zoom = th / std::tan(30.0f * DEG2RAD);
    // Half spaces of the four side planes, normals inward.
    const Vec3 pl[5] = { normalize(rt + f * tw), normalize(f * tw - rt), normalize(up + f * th), normalize(f * th - up), f };
    auto sees = [&](const Vec3& c, float rad) {
        const Vec3 d = c - cam;
        for (const Vec3& n : pl) if (dot(d, n) < -rad) return false;
        return true;
    };
    const float H = m_terrain->cfg().halfSize;
    const float reach = settings.drawDistance / std::max(m_zoom, 0.05f);

    // ---- blades
    m_draws.clear();
    m_tileInst.clear();
    m_lastBlades = 0;
    if (settings.blades) {
        struct Vis { float x, z, d; int cls; };
        std::vector<Vis> vis;
        vis.reserve(1200);
        const float maxR = std::min(reach, 190.0f);
        const int i0 = std::max(0, (int)((cam.x - maxR + H) / m_tileSize)), i1 = std::min(m_tileN - 1, (int)((cam.x + maxR + H) / m_tileSize));
        const int j0 = std::max(0, (int)((cam.z - maxR + H) / m_tileSize)), j1 = std::min(m_tileN - 1, (int)((cam.z + maxR + H) / m_tileSize));
        const float half = m_tileSize * 0.5f, rad = half * 1.45f + 0.25f;
        for (int j = j0; j <= j1; ++j)
            for (int i = i0; i <= i1; ++i) {
                const int k = m_tileAt[(size_t)j * m_tileN + i];
                if (k < 0) continue;
                const Tile& t = m_tiles[(size_t)k];
                const Vec3 c(t.x + half, 0.12f, t.z + half);
                if (!sees(c, rad)) continue;
                const float d = std::max(0.0f, length(c - cam) - rad) * m_zoom;
                if (d > settings.drawDistance) continue;
                // which class: how far down the density has come at the NEAREST corner
                const float keep = d <= settings.fullDistance ? 1.0f : std::pow(settings.fullDistance / d, settings.falloff);
                const int cls = std::min(kClasses - 1, (int)std::floor(std::log(std::max(keep, 1e-4f)) / std::log(0.68f)));
                vis.push_back(Vis{ t.x, t.z, d, cls });
            }
        std::sort(vis.begin(), vis.end(), [](const Vis& a, const Vis& b) { return a.cls != b.cls ? a.cls < b.cls : a.d < b.d; });
        for (size_t k = 0; k < vis.size();) {
            const int cls = vis[k].cls;
            Draw dr;
            dr.segs = cls <= 2 ? 4 : cls <= 4 ? 3 : cls <= 7 ? 2 : 1;
            dr.blades = std::min(kBladesPerTile, (int)std::ceil((float)kBladesPerTile * saturate(settings.density) * std::pow(0.68f, (float)cls)));
            dr.first = (uint32_t)(m_tileInst.size() / 4);
            dr.count = 0;
            dr.nearby = false;
            for (; k < vis.size() && vis[k].cls == cls; ++k) {
                const float q[4] = { vis[k].x, vis[k].z, (float)dr.segs, vis[k].d };
                m_tileInst.insert(m_tileInst.end(), q, q + 4);
                ++dr.count;
                if (vis[k].d < settings.bladePrepass) dr.nearby = true;
            }
            m_lastBlades += (int)dr.count * dr.blades;
            m_draws.push_back(dr);
        }
    }

    // ---- scatter
    m_visible.clear();
    if (settings.scatter) {
        float reachMax = 0.0f;
        for (const SpeciesDef& s : kSpec) reachMax = std::max(reachMax, s.range * settings.scatterScale);
        const float maxR = std::min(reachMax / std::max(m_zoom, 0.05f), 150.0f);
        const int i0 = std::max(0, (int)((cam.x - maxR + H) / m_chunkSize)), i1 = std::min(m_chunkN - 1, (int)((cam.x + maxR + H) / m_chunkSize));
        const int j0 = std::max(0, (int)((cam.z - maxR + H) / m_chunkSize)), j1 = std::min(m_chunkN - 1, (int)((cam.z + maxR + H) / m_chunkSize));
        struct Ch { int idx; float d; };
        std::vector<Ch> ch;
        const float rad = m_chunkSize * 0.72f;
        for (int j = j0; j <= j1; ++j)
            for (int i = i0; i <= i1; ++i) {
                const Vec3 c(-H + ((float)i + 0.5f) * m_chunkSize, 0.2f, -H + ((float)j + 0.5f) * m_chunkSize);
                if (!sees(c, rad)) continue;
                ch.push_back(Ch{ j * m_chunkN + i, std::max(0.0f, length(c - cam) - rad) * m_zoom });
            }
        for (int s = 0; s < kSpecies; ++s) {
            m_species[s].first = (uint32_t)m_visible.size();
            const float range = kSpec[s].range * settings.scatterScale;
            for (const Ch& c : ch) {
                if (c.d > range) continue;
                const Range& r = m_ranges[(size_t)c.idx * kSpecies + (size_t)s];
                if (!r.count) continue;
                m_visible.insert(m_visible.end(), m_inst.begin() + r.first, m_inst.begin() + r.first + r.count);
            }
            m_species[s].count = (uint32_t)m_visible.size() - m_species[s].first;
        }
    }
    m_lastScatter = (int)m_visible.size();
}

void GrassField::update(float dt, const Wind& wind, const Vec3& camPos, const Vec3& camFwd, float fovY, float aspect) {
    if (!m_gpu) return;
    m_time = wind.time();
    m_cam = camPos;
    updateWind(wind, camPos);
    updateTrample(dt, camPos);
    cull(camPos, camFwd, fovY, aspect);
    m_pixel = 2.0f * std::tan(fovY * 0.5f) / 1440.0f;
    m_uploaded = false;
}

void GrassField::uploadConstants(Renderer& r) {
    if (m_uploaded) return;
    m_uploaded = true;
    ID3D11DeviceContext* c = r.context();
    auto fill = [&](ID3D11Buffer*& b, uint32_t& cap, const void* data, size_t bytes) {
        if (!bytes) return;
        if (bytes > cap) {
            safeRelease(b);
            D3D11_BUFFER_DESC bd = {};
            bd.ByteWidth = (UINT)(bytes + bytes / 2 + 4096); bd.Usage = D3D11_USAGE_DYNAMIC;
            bd.BindFlags = D3D11_BIND_VERTEX_BUFFER; bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
            if (FAILED(r.device()->CreateBuffer(&bd, nullptr, &b))) { cap = 0; return; }
            cap = bd.ByteWidth;
        }
        D3D11_MAPPED_SUBRESOURCE ms;
        if (SUCCEEDED(c->Map(b, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms))) { std::memcpy(ms.pData, data, bytes); c->Unmap(b, 0); }
    };
    fill(m_gpu->tileVB, m_gpu->tileCap, m_tileInst.data(), m_tileInst.size() * 4);
    fill(m_gpu->instVB, m_gpu->instCap, m_visible.data(), m_visible.size() * sizeof(Instance));
    c->UpdateSubresource(m_gpu->windTex, 0, nullptr, m_wind.data(), kWindN * 8, 0);
    c->UpdateSubresource(m_gpu->trampleTex, 0, nullptr, m_trampleBytes.data(), kTrampleN, 0);

    CBGrass& g = m_gpu->data;
    g.a[0] = m_time; g.a[1] = (float)kBladesPerTile * std::max(settings.density, 0.01f); g.a[2] = settings.drawDistance; g.a[3] = m_pixel;
    g.b[0] = settings.fullDistance; g.b[1] = settings.falloff; g.b[2] = m_tileSize; g.b[3] = m_zoom;
    g.c[0] = 1.0f / (kWindCell * (float)kWindN); g.c[1] = 1.0f / (kTrampleCell * (float)kTrampleN); g.c[2] = m_cam.x; g.c[3] = m_cam.z;
    g.d[0] = (float)m_pushCount; g.d[1] = kTrampleCell * (float)(kTrampleN / 2) - 0.5f;
    for (int i = 0; i < m_pushCount; ++i) {
        g.push[i][0] = m_push[i].pos.x; g.push[i][1] = m_push[i].pos.y; g.push[i][2] = m_push[i].pos.z; g.push[i][3] = m_push[i].radius;
    }
}

namespace {
// What the pixel stage was given for the scene, handed to the vertex stage: the sun
// cascades, the lamps and their shadows are read per blade.
struct VertexLights {
    ID3D11DeviceContext* c;
    explicit VertexLights(ID3D11DeviceContext* ctx) : c(ctx) {
        ID3D11ShaderResourceView* t[8] = {};
        c->PSGetShaderResources(0, 8, t);
        c->VSSetShaderResources(0, 1, &t[0]);
        c->VSSetShaderResources(7, 1, &t[7]);
        for (ID3D11ShaderResourceView* s : t) if (s) s->Release();
        ID3D11SamplerState* s[1] = {};
        c->PSGetSamplers(0, 1, s);
        c->VSSetSamplers(0, 1, s);
        if (s[0]) s[0]->Release();
        ID3D11Buffer* b = nullptr;
        c->PSGetConstantBuffers(8, 1, &b);
        c->VSSetConstantBuffers(8, 1, &b);
        if (b) b->Release();
    }
    ~VertexLights() {
        ID3D11ShaderResourceView* none = nullptr;
        c->VSSetShaderResources(0, 1, &none);
        c->VSSetShaderResources(7, 1, &none);
    }
};
}

void GrassField::draw(Renderer& r, bool depthOnly) {
    if (!m_gpu) return;
    uploadConstants(r);
    ID3D11DeviceContext* c = r.context();
    ID3D11RasterizerState* keep = nullptr;
    c->RSGetState(&keep);
    c->RSSetState(m_gpu->noCull);
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    m_terrain->bindForVertex(r);
    ID3D11ShaderResourceView* field[2] = { m_gpu->wind, m_gpu->trample };
    c->VSSetShaderResources(25, 2, field);
    c->VSSetConstantBuffers(12, 1, &m_gpu->cb);
    c->PSSetConstantBuffers(12, 1, &m_gpu->cb);

    auto constants = [&](float range, float kind) {
        m_gpu->data.d[2] = range;
        m_gpu->data.d[3] = kind;
        D3D11_MAPPED_SUBRESOURCE ms;
        if (SUCCEEDED(c->Map(m_gpu->cb, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms))) { std::memcpy(ms.pData, &m_gpu->data, sizeof(CBGrass)); c->Unmap(m_gpu->cb, 0); }
    };
    {
        VertexLights lights(c);
        constants(0.0f, 0.0f);
        // ---- blades
        if (!m_draws.empty() && m_gpu->tileVB) {
            const GpuProgram& p = depthOnly ? m_gpu->bladePre : m_gpu->blade;
            c->IASetInputLayout(p.il);
            c->VSSetShader(p.vs, nullptr, 0);
            c->PSSetShader(p.ps, nullptr, 0);
            UINT stride = 16, offset = 0;
            c->IASetVertexBuffers(0, 1, &m_gpu->tileVB, &stride, &offset);
            for (const Draw& d : m_draws) {
                uint32_t count = d.count;
                if (depthOnly) {
                    // Sorted by distance inside a class, so the near ones are a prefix.
                    if (!d.nearby) continue;
                    count = 0;
                    while (count < d.count && m_tileInst[(size_t)(d.first + count) * 4 + 3] < settings.bladePrepass) ++count;
                    if (!count) continue;
                }
                c->IASetIndexBuffer(m_gpu->ib[d.segs], DXGI_FORMAT_R32_UINT, 0);
                c->DrawIndexedInstanced((UINT)(d.blades * d.segs * 6), count, 0, 0, d.first);
            }
        }
        // ---- scatter
        if (!m_visible.empty() && m_gpu->instVB) {
            const GpuProgram& p = depthOnly ? m_gpu->scatterPre : m_gpu->scatter;
            c->IASetInputLayout(p.il);
            c->VSSetShader(p.vs, nullptr, 0);
            c->PSSetShader(p.ps, nullptr, 0);
            ID3D11Buffer* vb[2] = { m_gpu->meshVB, m_gpu->instVB };
            const UINT stride[2] = { sizeof(SVert), sizeof(Instance) }, offset[2] = { 0, 0 };
            c->IASetVertexBuffers(0, 2, vb, stride, offset);
            c->IASetIndexBuffer(m_gpu->meshIB, DXGI_FORMAT_R32_UINT, 0);
            for (int s = 0; s < kSpecies; ++s) {
                if (!m_species[s].count) continue;
                constants(kSpec[s].range * settings.scatterScale, kSpec[s].kind);
                c->DrawIndexedInstanced(m_gpu->part[s].count, m_species[s].count, m_gpu->part[s].firstIndex, m_gpu->part[s].baseVertex, m_species[s].first);
            }
        }
    }
    ID3D11ShaderResourceView* none[2] = {};
    c->VSSetShaderResources(25, 2, none);
    m_terrain->unbindVertex(r);
    ID3D11Buffer* noVB = nullptr;
    const UINT zero = 0;
    c->IASetVertexBuffers(1, 1, &noVB, &zero, &zero);
    c->RSSetState(keep);
    if (keep) keep->Release();
}

void GrassField::drawShadow(Renderer& r, int cascade) {
    if (!m_gpu || cascade > 1 || m_visible.empty()) return;
    uploadConstants(r);
    if (!m_gpu->instVB) return;
    ID3D11DeviceContext* c = r.context();
    ID3D11RasterizerState* keep = nullptr;
    c->RSGetState(&keep);
    c->RSSetState(m_gpu->noCullShadow);
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    m_terrain->bindForVertex(r);
    ID3D11ShaderResourceView* field[2] = { m_gpu->wind, m_gpu->trample };
    c->VSSetShaderResources(25, 2, field);
    c->VSSetConstantBuffers(12, 1, &m_gpu->cb);
    const GpuProgram& p = m_gpu->scatterShadow;
    c->IASetInputLayout(p.il);
    c->VSSetShader(p.vs, nullptr, 0);
    c->PSSetShader(p.ps, nullptr, 0);
    ID3D11Buffer* vb[2] = { m_gpu->meshVB, m_gpu->instVB };
    const UINT stride[2] = { sizeof(SVert), sizeof(Instance) }, offset[2] = { 0, 0 };
    c->IASetVertexBuffers(0, 2, vb, stride, offset);
    c->IASetIndexBuffer(m_gpu->meshIB, DXGI_FORMAT_R32_UINT, 0);
    for (int s = 0; s < kSpecies; ++s) {
        if (!m_species[s].count || !kSpec[s].shadow) continue;
        m_gpu->data.d[2] = kSpec[s].range * settings.scatterScale;
        m_gpu->data.d[3] = kSpec[s].kind;
        D3D11_MAPPED_SUBRESOURCE ms;
        if (SUCCEEDED(c->Map(m_gpu->cb, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms))) { std::memcpy(ms.pData, &m_gpu->data, sizeof(CBGrass)); c->Unmap(m_gpu->cb, 0); }
        c->DrawIndexedInstanced(m_gpu->part[s].count, m_species[s].count, m_gpu->part[s].firstIndex, m_gpu->part[s].baseVertex, m_species[s].first);
    }
    ID3D11ShaderResourceView* none[2] = {};
    c->VSSetShaderResources(25, 2, none);
    m_terrain->unbindVertex(r);
    ID3D11Buffer* noVB = nullptr;
    const UINT zero = 0;
    c->IASetVertexBuffers(1, 1, &noVB, &zero, &zero);
    c->RSSetState(keep);
    if (keep) keep->Release();
}

} // namespace pm
