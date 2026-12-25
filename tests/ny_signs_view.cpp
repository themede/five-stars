// ny_signs_view.cpp - a picture of parts by day or by night, without a graphics card.
// Included by the two tests of the signs. At night the painted things keep a little
// light from the street, the glow burns and spills, and screens show their channel.
#include "../src/render/CityScreensAir.h"
#include "../src/world/NyDetail.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>

namespace {
using namespace pm;
struct Shot {
    static constexpr int W = 1280, H = 720;
    std::vector<float> depth = std::vector<float>((size_t)W * H, 1e9f);
    std::vector<Vec3>  px = std::vector<Vec3>((size_t)W * H), light = std::vector<Vec3>((size_t)W * H);
    Vec3 eye, f, r, u; float k; bool night;
    Shot(const Vec3& e, const Vec3& target, float fov, bool dark) : eye(e), night(dark) {
        f = normalize(target - eye); r = normalize(cross(Vec3(0, 1, 0), f)); u = cross(f, r); k = .5f * (float)H / std::tan(.5f * fov * PI / 180);
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) px[(size_t)(y * W + x)] = dark ? Vec3(.020f, .022f, .040f)
            : lerp(Vec3(.62f, .72f, .85f), Vec3(.34f, .50f, .78f), (float)(H - y) / H);
    }
    // One triangle; `shade(b1, b2)` gives the colour inside it.
    template <class F> void tri(const Vec3* p, bool lit, F&& shade) {
        struct V { Vec3 e; float b1, b2; } in[3], c[4]; int n = 0;
        for (int j = 0; j < 3; ++j) { const Vec3 d = p[j] - eye;
            in[j] = { Vec3(dot(d, r), dot(d, u), dot(d, f)), j == 1 ? 1.0f : 0.0f, j == 2 ? 1.0f : 0.0f }; }
        for (int j = 0; j < 3; ++j) { const V &a = in[j], &b = in[(j + 1) % 3]; if (a.e.z > .1f) c[n++] = a;
            if ((a.e.z > .1f) != (b.e.z > .1f)) { const float t = (.1f - a.e.z) / (b.e.z - a.e.z);
            c[n++] = { lerp(a.e, b.e, t), lerpf(a.b1, b.b1, t), lerpf(a.b2, b.b2, t) }; } }
        for (int j = 2; j < n; ++j) {
            const V* v[3] = { &c[0], &c[j - 1], &c[j] }; float x[3], y[3], z[3];
            for (int i = 0; i < 3; ++i) { z[i] = 1 / v[i]->e.z; x[i] = .5f * W + k * v[i]->e.x * z[i]; y[i] = .5f * H - k * v[i]->e.y * z[i]; }
            const float area = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0]); if (std::fabs(area) < 1e-9f) continue;
            const int x0 = std::max(0, (int)std::floor(std::min({ x[0], x[1], x[2] }))),
                x1 = std::min(W - 1, (int)std::ceil(std::max({ x[0], x[1], x[2] }))),
                y0 = std::max(0, (int)std::floor(std::min({ y[0], y[1], y[2] }))),
                y1 = std::min(H - 1, (int)std::ceil(std::max({ y[0], y[1], y[2] })));
            for (int yy = y0; yy <= y1; ++yy) for (int xx = x0; xx <= x1; ++xx) {
                const float qx = (float)xx + .5f, qy = (float)yy + .5f, w1 = ((qx - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (qy - y[0])) / area,
                    w2 = ((x[1] - x[0]) * (qy - y[0]) - (qx - x[0]) * (y[1] - y[0])) / area, w0 = 1 - w1 - w2;
                if (w0 < 0 || w1 < 0 || w2 < 0) continue;
                const float zi = w0 * z[0] + w1 * z[1] + w2 * z[2], d = 1 / zi; size_t at = (size_t)(yy * W + xx); if (d >= depth[at]) continue;
                depth[at] = d;
                const Vec3 col = shade((w0 * v[0]->b1 * z[0] + w1 * v[1]->b1 * z[1] + w2 * v[2]->b1 * z[2]) * d,
                    (w0 * v[0]->b2 * z[0] + w1 * v[1]->b2 * z[1] + w2 * v[2]->b2 * z[2]) * d, d);
                px[at] = col; light[at] = lit ? col : Vec3();
            }
        }
    }
    void mesh(const SimpleMeshData& m, int kind) {                  // 0..7 skins, 8 glass, 9 paint, 10 glow
        const Vec3 sun = normalize(Vec3(-.5f, .75f, -.42f)), fog = night ? Vec3(.03f, .032f, .05f) : Vec3(.62f, .70f, .80f);
        static const Vec3 tone[8] = { { 1.15f, .85f, .78f }, { 1.05f, 1.02f, .95f }, { 1, 1, 1 }, { .85f, .92f, 1 }, { 1.1f, .85f, .6f },
            { 1, 1, .98f }, { .22f, .23f, .25f }, { .16f, .32f, .1f } };
        for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
            const SimpleVertex* v[3] = { &m.verts[m.idx[i]], &m.verts[m.idx[i + 1]], &m.verts[m.idx[i + 2]] };
            if (dot(v[0]->nrm, v[0]->pos - eye) >= 0) continue;
            const Vec3 p[3] = { v[0]->pos, v[1]->pos, v[2]->pos };
            Vec3 c = v[0]->col; if (kind == 9) c = c - Vec3(200, 200, 200);
            if (kind < 8) c = Vec3(c.x * tone[kind].x, c.y * tone[kind].y, c.z * tone[kind].z);
                if (kind == 8) c = night ? Vec3(.30f, .24f, .15f) : Vec3(.16f, .20f, .24f);
            const bool lit = kind == 10 && night; const Vec3& n = v[0]->nrm;
            if (lit) c = Vec3(1 - std::exp(-4 * c.x), 1 - std::exp(-4 * c.y), 1 - std::exp(-4 * c.z));
            const float s = lit ? 1.0f : night ? .16f + .10f * std::max(0.0f, n.y) + .06f * std::fabs(n.x) : .42f
                + .62f * std::max(0.0f, dot(n, sun)) + .1f * n.y;
            tri(p, lit, [&](float, float, float d) { return lerp(c * s, fog, saturate((d - 40) / 500)); });
        }
    }
    void part(const NyPart& p) { if (p.range > 0) { Vec3 lo, hi; p.bounds(lo, hi);
        const Vec3 d(std::max({ lo.x - eye.x, 0.0f, eye.x - hi.x }), 0, std::max({ lo.z - eye.z, 0.0f, eye.z - hi.z }));
        if (length(d) > p.range) return; }
        for (int i = 0; i < 8; ++i) mesh(p.skin[i], i); mesh(p.glass, 8); mesh(p.paint, 9); mesh(p.glow, 10); }
    void screen(const CityScreenPanel& s, const cityscreen::Canvas& c) {
        if (dot(eye - s.mid, s.out()) <= 0) return;
        const Vec3 a = s.mid - s.right * s.half + s.up * s.high, b = s.mid + s.right * s.half + s.up * s.high, d = b - s.up * (2 * s.high),
            e = a - s.up * (2 * s.high);
        const Vec3 one[3] = { a, b, d }, two[3] = { a, d, e };
        auto read = [&](float x, float y) {
            const uint8_t* p = const_cast<cityscreen::Canvas&>(c).row(std::max(0, std::min(c.high() - 1, (int)(y * (float)c.high()))))
            + 4 * std::max(0, std::min(c.wide() - 1, (int)(x * (float)c.wide())));
            return Vec3(std::pow(p[0] / 255.0f, 2.2f), std::pow(p[1] / 255.0f, 2.2f), std::pow(p[2] / 255.0f, 2.2f)); };
        tri(one, night, [&](float b1, float b2, float) { return read(b1 + b2, b2); });
        tri(two, night, [&](float b1, float b2, float) { return read(b1, b1 + b2); });
    }
    void ground(float y = 0) {                                      // where nothing else was drawn
        for (int yy = 0; yy < H; ++yy) for (int xx = 0; xx < W; ++xx) {
            const Vec3 d = f + r * (((float)xx + .5f - .5f * W) / k) + u * ((.5f * H - (float)yy - .5f) / k); if (d.y > -1e-4f) continue;
            const float t = (y - eye.y) / d.y; size_t at = (size_t)(yy * W + xx); if (t >= depth[at]) continue; depth[at] = t;
            px[at] = lerp(night ? Vec3(.035f, .035f, .04f) : Vec3(.33f, .32f, .30f), night ? Vec3(.03f, .032f, .05f) : Vec3(.62f, .70f, .80f),
            saturate((t - 40) / 500)); light[at] = Vec3(); }
    }
    void save(const char* file) {
        std::vector<Vec3> glow = light, t(glow.size());
        for (int pass = 0; pass < 3 && night; ++pass) {             // three soft boxes make a halo
            const int q = 5 + 5 * pass;
            for (int y = 0; y < H; ++y) { Vec3 s;
                for (int x = -q; x < W; ++x) { if (x + q < W) s = s + glow[(size_t)(y * W + x + q)];
                if (x - q - 1 >= 0) s = s - glow[(size_t)(y * W + x - q - 1)]; if (x >= 0) t[(size_t)(y * W + x)] = s * (1.0f / (float)(2 * q + 1));
                } }
            for (int x = 0; x < W; ++x) { Vec3 s;
                for (int y = -q; y < H; ++y) { if (y + q < H) s = s + t[(size_t)((y + q) * W + x)];
                if (y - q - 1 >= 0) s = s - t[(size_t)((y - q - 1) * W + x)];
                if (y >= 0) glow[(size_t)(y * W + x)] = s * (1.0f / (float)(2 * q + 1)); } }
        }
        FILE* o = nullptr; if (fopen_s(&o, file, "wb") || !o) return;
        uint8_t head[54] = { 'B', 'M' }; const uint32_t n[] = { (uint32_t)(54 + W * H * 3), 0, 54, 40, (uint32_t)W, (uint32_t)H, 1 | 24 << 16 };
        std::memcpy(head + 2, n, sizeof n); std::fwrite(head, 1, 54, o);
        std::vector<uint8_t> line((size_t)W * 3);
        for (int y = H - 1; y >= 0; --y) {
            for (int x = 0; x < W; ++x) { const Vec3 c = px[(size_t)(y * W + x)] + glow[(size_t)(y * W + x)] * (night ? .55f : 0.0f);
            const float v[3] = { c.z, c.y, c.x };
            for (int i = 0; i < 3; ++i) line[(size_t)(x * 3 + i)] = (uint8_t)(255 * std::pow(saturate(v[i]), 1 / 2.2f)); }
            std::fwrite(line.data(), 1, line.size(), o); }
        std::fclose(o);
    }
};
}
