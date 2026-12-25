// minds_paint.h - maps from above for the tests of the minds: blocks, solids, lines and dots.
#pragma once
#include "../src/game/MindsNet.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>

namespace pm {
struct MindsMap {
    int w = 1200, h = 900;
    Vec3 mid;
    float scale = 2.0f;                                       // pixels to a metre
    std::vector<uint8_t> px;
    MindsMap(const Vec3& m, float wide, int W = 1200, int H = 900) : w(W), h(H), mid(m), scale((float)W / wide), px((size_t)(W * H * 3), 58) {}
    void dot(float x, float y, uint32_t rgb, float a = 1.0f) {
        const int i = (int)x, k = (int)y;
        if (i < 0 || k < 0 || i >= w || k >= h) return;
        uint8_t* p = &px[(size_t)((k * w + i) * 3)];
        for (int c = 0; c < 3; ++c) p[c] = (uint8_t)((float)p[c] + ((float)(rgb >> (8 * c) & 255) - (float)p[c]) * a);
    }
    float X(const Vec3& p) const { return 0.5f * (float)w + (p.x - mid.x) * scale; }
    float Y(const Vec3& p) const { return 0.5f * (float)h - (p.z - mid.z) * scale; }
    void rect(float x0, float z0, float x1, float z1, uint32_t rgb) {
        const int a = std::max(0, (int)X(Vec3(x0, 0, 0))), b = std::min(w - 1, (int)X(Vec3(x1, 0, 0))), c = std::max(0, (int)Y(Vec3(0, 0, z1))), d = std::min(h - 1, (int)Y(Vec3(0, 0, z0)));
        for (int y = c; y <= d; ++y) for (int x = a; x <= b; ++x) dot((float)x, (float)y, rgb);
    }
    void line(const Vec3& a, const Vec3& b, uint32_t rgb, float alpha = 1.0f) {
        const float x0 = X(a), y0 = Y(a), x1 = X(b), y1 = Y(b);
        const int n = std::max(1, (int)std::max(std::fabs(x1 - x0), std::fabs(y1 - y0)));
        if (n > 8000) return;
        for (int i = 0; i <= n; ++i) dot(lerpf(x0, x1, (float)i / (float)n), lerpf(y0, y1, (float)i / (float)n), rgb, alpha);
    }
    void disc(const Vec3& p, float r, uint32_t rgb) {
        const float cx = X(p), cy = Y(p);
        for (float y = -r; y <= r; y += 1.0f) for (float x = -r; x <= r; x += 1.0f) if (x * x + y * y <= r * r) dot(cx + x, cy + y, rgb);
    }
    void ground(const MindsNet& net) {
        for (const MindsNet::Paved& b : net.blocks()) { rect(b.x0, b.z0, b.x1, b.z1, 0x9a9a96); rect(b.hx0, b.hz0, b.hx1, b.hz1, b.zone == 5 ? 0x5a8058 : 0x747470); }
        const float hw = 0.5f * (float)w / scale, hh = 0.5f * (float)h / scale;
        if (hw > 260.0f) return;
        for (float z = mid.z - hh; z < mid.z + hh; z += 4.0f) for (float x = mid.x - hw; x < mid.x + hw; x += 4.0f)
            net.boxesAt(Vec3(x, 0, z), [&](const MindsNet::Box& b) { rect(b.x0, b.z0, b.x1, b.z1, 0x404448); return true; });
    }
    bool save(const char* file) const {
        FILE* o = nullptr;
        if (fopen_s(&o, file, "wb") || !o) return false;
        const uint32_t size = 54u + (uint32_t)(((w * 3 + 3) & ~3) * h);
        uint8_t hd[54] = { 'B', 'M' };
        auto put = [&](int at, uint32_t v) { for (int i = 0; i < 4; ++i) hd[at + i] = (uint8_t)(v >> (8 * i)); };
        put(2, size); put(10, 54); put(14, 40); put(18, (uint32_t)w); put(22, (uint32_t)h); hd[26] = 1; hd[28] = 24;
        fwrite(hd, 1, 54, o);
        std::vector<uint8_t> row((size_t)((w * 3 + 3) & ~3));
        for (int y = h - 1; y >= 0; --y) { std::copy(px.begin() + (long long)y * w * 3, px.begin() + (long long)(y + 1) * w * 3, row.begin()); fwrite(row.data(), 1, row.size(), o); }
        fclose(o);
        return true;
    }
};
}
