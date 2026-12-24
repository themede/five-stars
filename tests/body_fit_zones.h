// =============================================================================
//  body_fit_zones.h - which of the 14 zones a vertex belongs to, and the checker
//  that is painted on the unwrap to see it: a square of every zone's own colour
//  with the number of the zone on it. Header only.
// =============================================================================
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include "../src/anim/BodyFit.h"
#include "../src/render/Renderer.h"

namespace pm {

// The number on the checker is the index here plus one.
inline const char* fitZoneName(int z) {
    static const char* n[kBodyZoneCount] = {
        "pelvis", "belly", "waist", "chest", "neck", "head", "shoulder", "upper arm",
        "forearm", "hand", "thigh", "shin", "foot", "toe" };
    return n[z];
}

inline BodyZone fitZoneOf(const SkinVertex& v) {
    int w[kBodyZoneCount] = {};
    for (int k = 0; k < 4; ++k) if (v.weight[k]) w[(int)zoneOfBone(v.bone[k])] += v.weight[k];
    return (BodyZone)(std::max_element(w, w + kBodyZoneCount) - w);
}

// Paints RGBA8, w x h. `cell` = side of a square in texels.
inline void paintZones(const std::vector<SkinVertex>& verts, const std::vector<uint32_t>& idx,
                       int w, int h, int cell, std::vector<uint8_t>& rgba) {
    static const uint8_t col[kBodyZoneCount][3] = {
        { 214, 96, 77 }, { 244, 165, 82 }, { 246, 214, 96 }, { 166, 200, 90 }, { 80, 180, 120 }, { 230, 190, 170 }, { 60, 170, 180 },
        { 90, 150, 220 }, { 120, 120, 220 }, { 180, 110, 210 }, { 220, 110, 170 }, { 150, 110, 80 }, { 120, 140, 150 }, { 90, 100, 110 } };
    static const uint16_t digit[10] = {     // 3 x 5, top row first, left pixel high
        0x7B6F, 0x2C97, 0x73E7, 0x73CF, 0x5BC9, 0x79CF, 0x79EF, 0x7249, 0x7BEF, 0x7BCF };
    rgba.assign((size_t)w * (size_t)h * 4, 255);
    for (size_t i = 0; i < rgba.size(); i += 4) rgba[i] = rgba[i + 1] = rgba[i + 2] = 30;
    const int dot_ = std::max(1, cell / 10);
    for (size_t t = 0; t + 2 < idx.size(); t += 3) {
        const SkinVertex* v[3] = { &verts[idx[t]], &verts[idx[t + 1]], &verts[idx[t + 2]] };
        const int z = (int)fitZoneOf(*v[0]);
        float x[3], y[3];
        for (int k = 0; k < 3; ++k) { x[k] = v[k]->uv[0] * (float)w - 0.5f; y[k] = v[k]->uv[1] * (float)h - 0.5f; }
        const float area = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0]);
        if (std::fabs(area) < 1.0e-6f) continue;
        const int x0 = (int)std::floor(std::min({ x[0], x[1], x[2] })) - 2, x1 = (int)std::ceil(std::max({ x[0], x[1], x[2] })) + 2;
        const int y0 = (int)std::floor(std::min({ y[0], y[1], y[2] })) - 2, y1 = (int)std::ceil(std::max({ y[0], y[1], y[2] })) + 2;
        if (x1 - x0 > w || y1 - y0 > h) continue;
        float slack[3];                                          // two texels past every edge
        for (int k = 0; k < 3; ++k) {
            const int a = (k + 1) % 3, b = (k + 2) % 3;
            slack[k] = -2.0f * std::hypot(x[b] - x[a], y[b] - y[a]) / std::fabs(area);
        }
        for (int py = y0; py <= y1; ++py) for (int px = x0; px <= x1; ++px) {
            const float fx = (float)px, fy = (float)py;
            const float b0 = ((x[1] - fx) * (y[2] - fy) - (x[2] - fx) * (y[1] - fy)) / area;
            const float b1 = ((x[2] - fx) * (y[0] - fy) - (x[0] - fx) * (y[2] - fy)) / area;
            const float b2 = 1.0f - b0 - b1;
            if (b0 < slack[0] || b1 < slack[1] || b2 < slack[2]) continue;
            const int ux = ((px % w) + w) % w, uy = ((py % h) + h) % h;
            const int cx = ux / cell, cy = uy / cell, ix = ux % cell, iy = uy % cell;
            float k = ((cx + cy) & 1) ? 1.0f : 0.72f;
            const int label = z + 1, wide = label > 9 ? 7 : 3;
            const int gx = (ix - (cell - wide * dot_) / 2) / dot_, gy = (iy - (cell - 5 * dot_) / 2) / dot_;
            if (ix >= (cell - wide * dot_) / 2 && iy >= (cell - 5 * dot_) / 2 && gx < wide && gy < 5 && gx != (wide == 7 ? 3 : 9)) {
                const int d = wide == 7 && gx < 4 ? label / 10 : label % 10, c = gx % 4;
                if ((digit[d] >> (14 - (gy * 3 + c))) & 1) k *= 0.25f;
            }
            uint8_t* o = &rgba[((size_t)uy * (size_t)w + (size_t)ux) * 4];
            for (int c = 0; c < 3; ++c) o[c] = (uint8_t)std::lround((float)col[z][c] * k);
        }
    }
}

} // namespace pm
