// ny_view.h - looks at a part of New York without a graphics card.
//
//   NyDetail d; buildMyPart(city, net, d);
//   nyCheck(d);                                       // geometry faults, printed
//   nyPicture(d, eye, target, 60.0f, "part.bmp");     // a shaded picture, 1280 x 720
//
// The picture is drawn the way the game culls: a face seen from behind is not
// there. So a hole in a wall here is a hole in the game.
#pragma once
#include "../src/world/NyDetail.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

namespace pm {

struct NyFaults { int nan = 0, tint = 0, sliver = 0, twisted = 0, wide = 0; size_t tris = 0; int all() const { return nan + tint + twisted + wide; } };

inline NyFaults nyCheck(const std::vector<NyPart>& parts, bool print = true) {
    NyFaults f;
    for (const NyPart& p : parts) {
        auto one = [&](const SimpleMeshData& m, bool painted, bool pane) {
            for (const SimpleVertex& v : m.verts) {
                const float all = v.pos.x + v.pos.y + v.pos.z + v.nrm.x + v.nrm.y + v.nrm.z + v.uv[0] + v.uv[1];
                if (!std::isfinite(all) || std::fabs(length(v.nrm) - 1.0f) > 0.02f) ++f.nan;
                const float top = std::max(v.col.x, std::max(v.col.y, v.col.z)) - (painted ? 200.0f : 0.0f);
                if (!pane && (top < 0.004f || top > 1.01f)) ++f.tint;
            }
            for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
                const SimpleVertex &a = m.verts[m.idx[i]], &b = m.verts[m.idx[i + 1]], &c = m.verts[m.idx[i + 2]];
                const Vec3 n = cross(b.pos - a.pos, c.pos - a.pos);
                if (length(n) < 1e-7f) { ++f.sliver; continue; }
                if (dot(n, a.nrm) < 0.0f) ++f.twisted;          // seen from the wrong side
            }
            f.tris += m.idx.size() / 3;
        };
        for (const SimpleMeshData& m : p.skin) one(m, false, false);
        one(p.glass, false, true); one(p.paint, true, false); one(p.glow, false, false);
        Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
        p.bounds(lo, hi);
        if (p.range > 0.0f && !p.empty() && std::max(hi.x - lo.x, hi.z - lo.z) > 140.0f) ++f.wide;
    }
    if (print)
        std::printf("%zu parts, %zu triangles; bad normals %d, bad tints %d, inside out %d, slivers %d, patches too wide %d\n",
                    parts.size(), f.tris, f.nan, f.tint, f.twisted, f.sliver, f.wide);
    return f;
}

inline bool nyPicture(const std::vector<NyPart>& parts, const Vec3& eye, const Vec3& target, float fovDeg, const char* file) {
    const int W = 1280, H = 720;
    std::vector<float> depth((size_t)(W * H), 1e9f);
    std::vector<uint8_t> px((size_t)(W * H * 3));
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            uint8_t* p = &px[(size_t)((y * W + x) * 3)];
            p[0] = (uint8_t)(225 - 50 * (H - y) / H); p[1] = 196; p[2] = (uint8_t)(150 + 50 * y / H);
        }
    const Vec3 f = normalize(target - eye), r = normalize(cross(Vec3(0, 1, 0), f)), u = cross(f, r);
    const float k = 0.5f * (float)H / std::tan(0.5f * fovDeg * PI / 180.0f);
    const Vec3 sun = normalize(Vec3(-0.5f, 0.75f, -0.42f));
    // What the materials look like under a tint, roughly, so skins can be told apart.
    static const Vec3 tone[(int)NySkin::Count + 3] = {
        { 1.15f, .85f, .78f }, { 1.05f, 1.02f, .95f }, { 1, 1, 1 }, { .85f, .92f, 1.0f }, { 1.1f, .85f, .6f },
        { 1, 1, .98f }, { .22f, .23f, .25f }, { .16f, .32f, .10f }, { 1, 1, 1 }, { 1, 1, 1 }, { 1, 1, 1 }, { 1, 1, 1 }, { 1, 1, 1 }, { 1, 1, 1 },
        { 1, 1, 1 }, { 1, 1, .98f }, { 1, 1, 1 }, { 1, 1, 1 }, { .25f, .33f, .42f }, { 1, 1, 1 }, { 1, 1, 1 } };
    auto draw = [&](const SimpleMeshData& m, int kind) {
        for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
            const SimpleVertex* v[3] = { &m.verts[m.idx[i]], &m.verts[m.idx[i + 1]], &m.verts[m.idx[i + 2]] };
            const Vec3 n = v[0]->nrm;
            if (dot(n, v[0]->pos - eye) >= 0.0f) continue;
            Vec3 c[4];
            int count = 0;
            Vec3 e[3];
            for (int j = 0; j < 3; ++j) { const Vec3 d = v[j]->pos - eye; e[j] = Vec3(dot(d, r), dot(d, u), dot(d, f)); }
            for (int j = 0; j < 3; ++j) {
                const Vec3 &a = e[j], &b = e[(j + 1) % 3];
                if (a.z > 0.1f) c[count++] = a;
                if ((a.z > 0.1f) != (b.z > 0.1f)) c[count++] = lerp(a, b, (0.1f - a.z) / (b.z - a.z));
            }
            Vec3 col = v[0]->col;
            if (kind == (int)NySkin::Count + 1) col = col - Vec3(200, 200, 200);
            if (kind == (int)NySkin::Count) col = Vec3(1, 1, 1);
            if (kind == (int)NySkin::Asphalt && col.z > 50.0f) col = Vec3(1, 1, 1);
            const float lit = kind == (int)NySkin::Count + 2 ? 1.6f : 0.42f + 0.95f * std::max(dot(n, sun), 0.0f) + 0.12f * n.y;
            const Vec3 t = tone[kind];
            auto to8 = [&](float q) { return (uint8_t)(255.0f * std::pow(clampf(q * lit, 0.0f, 1.0f), 1.0f / 2.2f)); };
            const uint8_t R = to8(col.x * t.x), G = to8(col.y * t.y), B = to8(col.z * t.z);
            for (int q = 1; q + 1 < count; ++q) {
                const Vec3 T[3] = { c[0], c[q], c[q + 1] };
                float sx[3], sy[3], iz[3];
                for (int j = 0; j < 3; ++j) { iz[j] = 1.0f / T[j].z; sx[j] = 0.5f * W + T[j].x * k * iz[j]; sy[j] = 0.5f * H - T[j].y * k * iz[j]; }
                const float area = (sx[1] - sx[0]) * (sy[2] - sy[0]) - (sx[2] - sx[0]) * (sy[1] - sy[0]);
                if (std::fabs(area) < 1e-6f) continue;
                const int x0 = std::max(0, (int)std::floor(std::min({ sx[0], sx[1], sx[2] }))), x1 = std::min(W - 1, (int)std::ceil(std::max({ sx[0], sx[1], sx[2] })));
                const int y0 = std::max(0, (int)std::floor(std::min({ sy[0], sy[1], sy[2] }))), y1 = std::min(H - 1, (int)std::ceil(std::max({ sy[0], sy[1], sy[2] })));
                for (int y = y0; y <= y1; ++y)
                    for (int x = x0; x <= x1; ++x) {
                        const float X = (float)x + 0.5f, Y = (float)y + 0.5f;
                        const float a = ((sx[1] - X) * (sy[2] - Y) - (sx[2] - X) * (sy[1] - Y)) / area;
                        const float b = ((sx[2] - X) * (sy[0] - Y) - (sx[0] - X) * (sy[2] - Y)) / area;
                        const float g = 1.0f - a - b;
                        if (a < 0 || b < 0 || g < 0) continue;
                        const float z = 1.0f / (a * iz[0] + b * iz[1] + g * iz[2]);
                        float& d = depth[(size_t)(y * W + x)];
                        if (z >= d) continue;
                        d = z;
                        uint8_t* p = &px[(size_t)((y * W + x) * 3)];
                        p[0] = B; p[1] = G; p[2] = R;
                    }
            }
        }
    };
    for (const NyPart& p : parts) {
        for (int s = 0; s < (int)NySkin::Count; ++s) draw(p.skin[s], s);
        draw(p.glass, (int)NySkin::Count);
        draw(p.paint, (int)NySkin::Count + 1);
        draw(p.glow, (int)NySkin::Count + 2);
    }
    FILE* o = nullptr;
    if (fopen_s(&o, file, "wb") || !o) return false;
    const uint32_t bytes = (uint32_t)(W * H * 3), size = 54 + bytes, off = 54, info = 40;
    uint8_t h[54] = { 'B', 'M' };
    const int32_t w32 = W, h32 = H;
    const uint16_t one = 1, bits = 24;
    memcpy(h + 2, &size, 4); memcpy(h + 10, &off, 4); memcpy(h + 14, &info, 4); memcpy(h + 18, &w32, 4); memcpy(h + 22, &h32, 4);
    memcpy(h + 26, &one, 2); memcpy(h + 28, &bits, 2); memcpy(h + 34, &bytes, 4);
    std::fwrite(h, 1, 54, o);
    for (int y = H - 1; y >= 0; --y) std::fwrite(&px[(size_t)(y * W * 3)], 1, (size_t)(W * 3), o);
    std::fclose(o);
    return true;
}

inline NyFaults nyCheck(const NyDetail& d, bool print = true) { return nyCheck(d.parts, print); }
inline bool nyPicture(const NyDetail& d, const Vec3& eye, const Vec3& target, float fovDeg, const char* file) { return nyPicture(d.parts, eye, target, fovDeg, file); }

} // namespace pm
