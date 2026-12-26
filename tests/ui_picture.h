// =============================================================================
//  ui_picture.h - the overlay drawn by the processor, exactly as the card would.
//
//  DevUI hands over a list of triangles; devui.hlsl says what each of them looks
//  like. Both are followed here to the letter: the real atlas, rounded boxes, soft
//  edges, and glass over a blurred picture. So a screen can be looked at, over a
//  street that was photographed once, without starting the game or using the card.
//
//      uipic::Picture back = uipic::load("street.png");
//      DevUI ui; ui.initMeasured(scale);
//      ui.begin(w, h, {}); ...draw...; ui.end();
//      uipic::save(uipic::draw(ui, uipic::fitted(back, w, h)), "out.png");
//
//  Include it before anything else that includes DevUI.h: it opens the class.
// =============================================================================
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <string>
#include <thread>
#include <vector>
#include "../src/gpu/Gfx.h"
#include "../src/render/ShaderUtil.h"
#define private public
#include "../src/render/DevUI.h"
#undef private
#include <objidl.h>
#ifndef min
#define UIPIC_MINMAX
#define min(a, b) (((a) < (b)) ? (a) : (b))
#define max(a, b) (((a) > (b)) ? (a) : (b))
#endif
#include <gdiplus.h>
#ifdef UIPIC_MINMAX
#undef min
#undef max
#undef UIPIC_MINMAX
#endif
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "ole32.lib")

namespace uipic {

struct Picture {
    int w = 0, h = 0;
    std::vector<float> px;                   // three a pixel, 0..1 as shown
    Picture() = default;
    Picture(int ww, int hh) : w(ww), h(hh), px((size_t)(ww * hh * 3)) {}
    float*       at(int x, int y)       { return &px[(size_t)(y * w + x) * 3]; }
    const float* at(int x, int y) const { return &px[(size_t)(y * w + x) * 3]; }
};

inline void gdiplus() {
    static ULONG_PTR token = 0;
    if (!token) { Gdiplus::GdiplusStartupInput in; Gdiplus::GdiplusStartup(&token, &in, nullptr); }
}
inline std::wstring wideOf(const std::string& s) { return std::wstring(s.begin(), s.end()); }

inline Picture load(const std::string& path) {
    gdiplus();
    Gdiplus::Bitmap b(wideOf(path).c_str());
    if (b.GetLastStatus() != Gdiplus::Ok) return Picture();
    Picture p((int)b.GetWidth(), (int)b.GetHeight());
    Gdiplus::BitmapData d;
    Gdiplus::Rect all(0, 0, p.w, p.h);
    b.LockBits(&all, Gdiplus::ImageLockModeRead, PixelFormat32bppRGB, &d);
    for (int y = 0; y < p.h; ++y) {
        const uint8_t* s = (const uint8_t*)d.Scan0 + (ptrdiff_t)y * d.Stride;
        for (int x = 0; x < p.w; ++x) for (int k = 0; k < 3; ++k) p.at(x, y)[k] = s[x * 4 + 2 - k] / 255.0f;
    }
    b.UnlockBits(&d);
    return p;
}

inline bool save(const Picture& p, const std::string& path) {
    gdiplus();
    Gdiplus::Bitmap b(p.w, p.h, PixelFormat32bppRGB);
    Gdiplus::BitmapData d;
    Gdiplus::Rect all(0, 0, p.w, p.h);
    b.LockBits(&all, Gdiplus::ImageLockModeWrite, PixelFormat32bppRGB, &d);
    for (int y = 0; y < p.h; ++y) {
        uint8_t* s = (uint8_t*)d.Scan0 + (ptrdiff_t)y * d.Stride;
        for (int x = 0; x < p.w; ++x) {
            for (int k = 0; k < 3; ++k) s[x * 4 + 2 - k] = (uint8_t)(std::min(std::max(p.at(x, y)[k], 0.0f), 1.0f) * 255.0f + 0.5f);
            s[x * 4 + 3] = 255;
        }
    }
    b.UnlockBits(&d);
    CLSID png;
    CLSIDFromString(L"{557CF406-1A04-11D3-9A73-0000F81EF32E}", &png);
    return b.Save(wideOf(path).c_str(), &png, nullptr) == Gdiplus::Ok;
}

inline void sample(const Picture& p, float u, float v, float* out) {
    const float x = std::min(std::max(u * p.w - 0.5f, 0.0f), p.w - 1.0f), y = std::min(std::max(v * p.h - 0.5f, 0.0f), p.h - 1.0f);
    const int x0 = (int)x, y0 = (int)y, x1 = std::min(x0 + 1, p.w - 1), y1 = std::min(y0 + 1, p.h - 1);
    const float fx = x - x0, fy = y - y0;
    for (int k = 0; k < 3; ++k)
        out[k] = (p.at(x0, y0)[k] * (1 - fx) + p.at(x1, y0)[k] * fx) * (1 - fy) + (p.at(x0, y1)[k] * (1 - fx) + p.at(x1, y1)[k] * fx) * fy;
}

// The street, cut to the shape of the window.
inline Picture fitted(const Picture& p, int w, int h) {
    Picture o(w, h);
    if (!p.w) { for (float& f : o.px) f = 0.35f; return o; }
    const float k = std::min((float)p.w / w, (float)p.h / h), ox = (p.w - w * k) * 0.5f, oy = (p.h - h * k) * 0.5f;
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) sample(p, (ox + (x + 0.5f) * k) / p.w, (oy + (y + 0.5f) * k) / p.h, o.at(x, y));
    return o;
}

// VSBlur and PSBlur: a quarter of the size, then along and across.
inline Picture blurred(const Picture& p) {
    Picture a(std::max(p.w / 4, 1), std::max(p.h / 4, 1)), b(a.w, a.h);
    for (int y = 0; y < a.h; ++y) for (int x = 0; x < a.w; ++x) {
        float* o = a.at(x, y);
        for (int j = 0; j < 4; ++j) {
            float s[3];
            sample(p, (x + 0.5f) / a.w + ((j & 1) * 2 - 1) / (float)p.w, (y + 0.5f) / a.h + ((j >> 1) * 2 - 1) / (float)p.h, s);
            for (int k = 0; k < 3; ++k) o[k] += 0.25f * s[k];
        }
    }
    for (int pass = 0; pass < 2; ++pass) {
        const Picture& s = pass ? b : a; Picture& d = pass ? a : b;
        for (int y = 0; y < a.h; ++y) for (int x = 0; x < a.w; ++x) {
            float sum[3] = {}, all = 0.0f;
            for (int i = -6; i <= 6; ++i) {
                const float w = std::exp(-0.5f * i * i / 9.0f);
                const float* q = s.at(std::min(std::max(x + (pass ? 0 : i), 0), a.w - 1), std::min(std::max(y + (pass ? i : 0), 0), a.h - 1));
                for (int k = 0; k < 3; ++k) sum[k] += q[k] * w;
                all += w;
            }
            for (int k = 0; k < 3; ++k) d.at(x, y)[k] = sum[k] / all;
        }
    }
    return a;
}

inline Picture draw(const pm::DevUI& ui, Picture out) {
    using V = pm::DevUI::UIVertex;
    const Picture soft = ui.m_glass ? blurred(out) : Picture();
    const int cw = ui.m_coverW, ch = ui.m_coverH;
    auto cover = [&](float u, float v) {
        const float x = u * cw - 0.5f, y = v * ch - 0.5f;
        const int x0 = (int)std::floor(x), y0 = (int)std::floor(y);
        const float fx = x - x0, fy = y - y0;
        auto t = [&](int i, int j) { return ui.m_cover[(size_t)(std::min(std::max(j, 0), ch - 1) * cw + std::min(std::max(i, 0), cw - 1))] / 255.0f; };
        return (t(x0, y0) * (1 - fx) + t(x0 + 1, y0) * fx) * (1 - fy) + (t(x0, y0 + 1) * (1 - fx) + t(x0 + 1, y0 + 1) * fx) * fy;
    };
    // Bands of the picture, each by a thread of its own: all quads in their order.
    auto band = [&](int from, int to) {
        for (size_t i = 0; i + 6 <= ui.m_verts.size(); i += 6) {
            const V* v = &ui.m_verts[i];
            float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
            for (int k = 0; k < 6; ++k) { x0 = std::min(x0, v[k].x); x1 = std::max(x1, v[k].x); y0 = std::min(y0, v[k].y); y1 = std::max(y1, v[k].y); }
            const int ax = std::max((int)std::ceil(x0 - 0.5f), 0), bx = std::min((int)std::ceil(x1 - 0.5f), out.w);
            const int ay = std::max((int)std::ceil(y0 - 0.5f), from), by = std::min((int)std::ceil(y1 - 0.5f), to);
            for (int y = ay; y < by; ++y) for (int x = ax; x < bx; ++x) {
                const float px = x + 0.5f, py = y + 0.5f;
                float w[3]; int tri = 0;
                for (; tri < 2; ++tri) {
                    const V& a = v[tri * 3]; const V& b = v[tri * 3 + 1]; const V& c = v[tri * 3 + 2];
                    const float area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
                    if (std::fabs(area) < 1e-6f) continue;
                    w[1] = ((px - a.x) * (c.y - a.y) - (py - a.y) * (c.x - a.x)) / area;
                    w[2] = ((b.x - a.x) * (py - a.y) - (b.y - a.y) * (px - a.x)) / area;
                    w[0] = 1.0f - w[1] - w[2];
                    if (w[0] >= -1e-5f && w[1] >= -1e-5f && w[2] >= -1e-5f) break;
                }
                if (tri == 2) continue;
                const V* t = v + tri * 3;
                auto at = [&](float V::*m) { return t[0].*m * w[0] + t[1].*m * w[1] + t[2].*m * w[2]; };
                float a, rgb[3] = { at(&V::r), at(&V::g), at(&V::b) };
                if (t[0].glass > 0.0f) {
                    float s[3]; sample(soft, px / out.w, py / out.h, s);
                    for (int k = 0; k < 3; ++k) rgb[k] = s[k] + (rgb[k] - s[k]) * t[0].glass;
                }
                if (t[0].radius < 0.0f) a = cover(at(&V::u), at(&V::v));
                else {
                    const float hw = t[0].hw, hh = t[0].hh, r = std::min(t[0].radius, std::min(hw, hh));
                    const float qx = std::fabs(at(&V::lx)) - hw + r, qy = std::fabs(at(&V::ly)) - hh + r;
                    const float mx = std::max(qx, 0.0f), my = std::max(qy, 0.0f);
                    float d = std::sqrt(mx * mx + my * my) + std::min(std::max(qx, qy), 0.0f) - r;
                    if (t[0].stroke > 0.0f) d = std::fabs(d + t[0].stroke * 0.5f) - t[0].stroke * 0.5f;
                    const float e = std::max(t[0].soft, 1.0f);
                    a = std::min(std::max(0.5f - d / e, 0.0f), 1.0f);
                    if (e > 1.0f) a = a * a * (3.0f - 2.0f * a);
                }
                a = std::min(std::max(a * at(&V::a), 0.0f), 1.0f);
                float* o = out.at(x, y);
                for (int k = 0; k < 3; ++k) o[k] += (rgb[k] - o[k]) * a;
            }
        }
    };
    const int n = 4;
    std::vector<std::thread> all;
    for (int i = 0; i < n; ++i) all.emplace_back(band, out.h * i / n, out.h * (i + 1) / n);
    for (std::thread& t : all) t.join();
    return out;
}

} // namespace uipic
