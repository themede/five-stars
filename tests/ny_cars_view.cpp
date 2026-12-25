// ny_cars_view.cpp - included by ny_cars.cpp and curb_cars.cpp: photographs cars without a
// graphics card. Smooth normals per pixel, paint and chrome that mirror a simple sky and
// street, glass one sees through. Faces seen from behind are left out, as in the game.
#pragma once
#include "../src/world/NyCars.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

namespace carview {
using namespace pm;

enum Kind { Paint, Trim, Gloss, Glass, Lit, Street };
struct Item { const SimpleMeshData* mesh; Mat4 at; Vec3 tint; Kind kind; };
struct Shade { Vec3 pos; float half, wide; Vec3 fwd; };         // what darkens the road under it

struct Canvas {
    int W, H;
    std::vector<float> depth;
    std::vector<Vec3> px;
    Canvas(int w, int h) : W(w * 2), H(h * 2), depth((size_t)(W * H), 1e9f), px((size_t)(W * H)) {}
    bool save(const char* file) const {
        FILE* o = nullptr;
        if (fopen_s(&o, file, "wb") || !o) return false;
        const int w = W / 2, h = H / 2, row = (w * 3 + 3) & ~3;
        uint8_t head[54] = { 'B', 'M' };
        const uint32_t bytes = (uint32_t)(row * h), size = 54 + bytes, off = 54, info = 40;
        const int32_t w32 = w, h32 = h;
        const uint16_t one = 1, bits = 24;
        memcpy(head + 2, &size, 4); memcpy(head + 10, &off, 4); memcpy(head + 14, &info, 4); memcpy(head + 18, &w32, 4); memcpy(head + 22, &h32, 4);
        memcpy(head + 26, &one, 2); memcpy(head + 28, &bits, 2); memcpy(head + 34, &bytes, 4);
        std::fwrite(head, 1, 54, o);
        std::vector<uint8_t> line((size_t)row, 0);
        auto to8 = [](float v) { v = std::max(v, 0.0f); v = v / (1 + .35f * v) * 1.25f; return (uint8_t)(255 * std::pow(clampf(v, 0, 1), 1 / 2.2f)); };
        for (int y = h - 1; y >= 0; --y) {
            for (int x = 0; x < w; ++x) {
                const size_t a = (size_t)(2 * y * W + 2 * x);
                const Vec3 c = (px[a] + px[a + 1] + px[a + (size_t)W] + px[a + (size_t)W + 1]) * .25f;
                line[(size_t)x * 3] = to8(c.z); line[(size_t)x * 3 + 1] = to8(c.y); line[(size_t)x * 3 + 2] = to8(c.x);
            }
            std::fwrite(line.data(), 1, (size_t)row, o);
        }
        std::fclose(o);
        return true;
    }
};

inline Vec3 sky(const Vec3& d) {
    // A street: pale sky overhead, dark house fronts to twenty degrees, a road below.
    if (d.y < 0) return lerp(Vec3(.16f, .16f, .16f), Vec3(.07f, .07f, .075f), std::min(-d.y * 3, 1.0f));
    const float roof = .30f + .09f * std::sin(std::atan2(d.x, d.z) * 9) + .05f * std::sin(std::atan2(d.x, d.z) * 23);
    const float t = smoothstep01((d.y - roof) / .06f);
    return lerp(Vec3(.20f, .175f, .15f), lerp(Vec3(.95f, 1.0f, 1.08f), Vec3(.32f, .50f, .85f), saturate((d.y - .3f) * 1.3f)), t);
}

// Into the rectangle x0..x1, y0..y1 of the canvas (in its own pixels, 0..W/2).
inline void shoot(Canvas& c, int x0, int y0, int x1, int y1, const std::vector<Item>& items, const std::vector<Shade>& shades, const Vec3& eye, const Vec3& target, float fovDeg, bool floor = true) {
    x0 *= 2; y0 *= 2; x1 *= 2; y1 *= 2;
    const Vec3 f = normalize(target - eye), r = normalize(cross(Vec3(0, 1, 0), f)), u = cross(f, r), sun = normalize(Vec3(.45f, .72f, .52f));
    const float k = .5f * (float)(y1 - y0) / std::tan(.5f * fovDeg * PI / 180), cx = .5f * (float)(x0 + x1), cy = .5f * (float)(y0 + y1);
    for (int y = y0; y < y1; ++y) for (int x = x0; x < x1; ++x) {
        const Vec3 d = normalize(f * k + r * ((float)x + .5f - cx) - u * ((float)y + .5f - cy));
        Vec3 col = lerp(Vec3(.42f, .46f, .50f), Vec3(.62f, .68f, .74f), saturate(d.y * 3));
        const size_t at = (size_t)(y * c.W + x);
        c.depth[at] = 1e9f;
        if (floor && d.y < -1e-3f) {
            const float t = -eye.y / d.y;
            const Vec3 p = eye + d * t;
            float light = 1;
            for (const Shade& s : shades) {
                const Vec3 q = p - s.pos, side(s.fwd.z, 0, -s.fwd.x);
                const float a = std::max(std::fabs(dot(q, s.fwd)) - s.half + .25f, 0.0f), b = std::max(std::fabs(dot(q, side)) - s.wide + .22f, 0.0f);
                light *= 1 - .86f * std::exp(-6 * (a * a + b * b));
            }
            col = lerp(Vec3(.20f, .20f, .205f) * light, Vec3(.42f, .46f, .50f), saturate((t - 40) / 200));
            c.depth[at] = t * dot(d, f);
        }
        c.px[at] = col;
    }
    auto draw = [&](const Item& it) {
        const Vec3 o = transformPoint(it.at, Vec3());
        for (size_t i = 0; i + 2 < it.mesh->idx.size(); i += 3) {
            Vec3 p[3], n[3], col[3], e[3];
            bool behind = false;
            for (int j = 0; j < 3; ++j) {
                const SimpleVertex& v = it.mesh->verts[it.mesh->idx[i + (size_t)j]];
                p[j] = transformPoint(it.at, v.pos); n[j] = transformPoint(it.at, v.nrm) - o; col[j] = v.col * it.tint;
                const Vec3 d = p[j] - eye;
                e[j] = Vec3(dot(d, r), dot(d, u), dot(d, f));
                behind = behind || e[j].z < .08f;
            }
            const Vec3 face = cross(p[1] - p[0], p[2] - p[0]);
            if (behind || (it.kind != Glass && dot(face, p[0] - eye) >= 0)) continue;
            float sx[3], sy[3];
            for (int j = 0; j < 3; ++j) { sx[j] = cx + e[j].x * k / e[j].z; sy[j] = cy - e[j].y * k / e[j].z; }
            const float area = (sx[1] - sx[0]) * (sy[2] - sy[0]) - (sx[2] - sx[0]) * (sy[1] - sy[0]);
            if (std::fabs(area) < 1e-6f) continue;
            const int ax = std::max(x0, (int)std::floor(std::min({ sx[0], sx[1], sx[2] }))), bx = std::min(x1 - 1, (int)std::ceil(std::max({ sx[0], sx[1], sx[2] })));
            const int ay = std::max(y0, (int)std::floor(std::min({ sy[0], sy[1], sy[2] }))), by = std::min(y1 - 1, (int)std::ceil(std::max({ sy[0], sy[1], sy[2] })));
            for (int y = ay; y <= by; ++y) for (int x = ax; x <= bx; ++x) {
                const float X = (float)x + .5f, Y = (float)y + .5f;
                float a = ((sx[1] - X) * (sy[2] - Y) - (sx[2] - X) * (sy[1] - Y)) / area, b = ((sx[2] - X) * (sy[0] - Y) - (sx[0] - X) * (sy[2] - Y)) / area, g = 1 - a - b;
                if (a < 0 || b < 0 || g < 0) continue;
                a /= e[0].z; b /= e[1].z; g /= e[2].z;
                const float z = 1 / (a + b + g);
                const size_t at = (size_t)(y * c.W + x);
                if (z >= c.depth[at]) continue;
                a *= z; b *= z; g *= z;
                Vec3 N = normalizeSafe(n[0] * a + n[1] * b + n[2] * g, Vec3(0, 1, 0));
                const Vec3 P = p[0] * a + p[1] * b + p[2] * g, V = normalize(eye - P), C = col[0] * a + col[1] * b + col[2] * g;
                if (it.kind == Glass && dot(N, V) < 0) N = -N;
                const float nv = saturate(dot(N, V)), F5 = std::pow(1 - nv, 5.0f), nl = std::max(dot(N, sun), 0.0f);
                const Vec3 R = N * (2 * dot(N, V)) - V, H = normalize(sun + V);
                const Vec3 diffuse = C * (.62f * (.5f + .5f * N.y) + .28f + 1.25f * nl);
                const float spec = std::pow(saturate(dot(N, H)), 400.0f) * 9;
                Vec3 out;
                switch (it.kind) {
                case Paint: out = diffuse + sky(R) * (.05f + .75f * F5) + Vec3(1, 1, 1) * spec; break;
                case Gloss: out = sky(R) * lerp(C, Vec3(1, 1, 1), F5) * 1.1f + diffuse * .22f + Vec3(1, 1, 1) * (spec * .5f); break;
                case Glass: {
                    const float F = .08f + .92f * F5, al = 1 - (1 - F) * .66f;
                    c.px[at] = lerp(c.px[at], (sky(R) * F + Vec3(.01f, .014f, .013f)) * (1 / al), al) + Vec3(1, 1, 1) * spec;
                    continue;
                }
                case Lit: out = C * 3.5f; break;
                default: out = diffuse + sky(N) * .02f; break;
                }
                c.depth[at] = z;
                c.px[at] = out;
            }
        }
    };
    for (const Item& it : items) if (it.kind != Glass) draw(it);
    std::vector<const Item*> panes;
    for (const Item& it : items) if (it.kind == Glass) panes.push_back(&it);
    std::stable_sort(panes.begin(), panes.end(), [&](const Item* a, const Item* b) { return lengthSq(transformPoint(a->at, Vec3()) - eye) > lengthSq(transformPoint(b->at, Vec3()) - eye); });
    for (const Item* it : panes) draw(*it);
}

inline void addCar(std::vector<Item>& items, std::vector<Shade>& shades, const NyCarModel& m, const Mat4& at, const Vec3& paint, int broken = 0) {
    const Vec3 one(1, 1, 1);
    items.push_back({ &m.paint, at, paint, Paint });
    items.push_back({ &m.trim, at, one, Trim });
    items.push_back({ &m.gloss, at, one, Gloss });
    items.push_back({ &m.wheels, at, one, Trim });
    for (int i = 0; i < kNyCarPanes; ++i) items.push_back({ broken >> i & 1 ? &m.shard[i] : &m.pane[i], at, one, Glass });
    const NyCarInfo& f = nyCarInfo(m.id);
    const Vec3 o = transformPoint(at, Vec3());
    shades.push_back({ o, .5f * f.len, .5f * f.wide, normalize(transformPoint(at, Vec3(0, 0, 1)) - o) });
}
} // namespace carview
