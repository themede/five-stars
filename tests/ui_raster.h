// =============================================================================
//  ui_raster.h - what DevUI would have put on the screen, looked at without one.
//
//  The overlay's whole output is a list of triangles. Here it is read back: which
//  letters lie where, whether any lies on another or hangs over the edge, and, for
//  a person to look at, the picture itself in a BMP, with the glyphs rasterised the
//  way DevUI rasterises them.
//
//  The list is private to DevUI, so this header opens the class for the test alone.
// =============================================================================
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <map>
#include <string>
#include <vector>
#include "../src/gpu/Gfx.h"
#include "../src/render/ShaderUtil.h"
#define private public
#include "../src/render/DevUI.h"
#undef private
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

namespace uitest {
using pm::DevUI;

// DevUI's own atlas, as an alphabet: see kTextRanges in DevUI.cpp.
inline wchar_t letterAt(int i) {
    static const int range[][2] = { { 0x0020, 0x007E }, { 0x00AB, 0x00AB }, { 0x00B0, 0x00B3 }, { 0x00B7, 0x00B7 }, { 0x00BB, 0x00BB }, 
                                    { 0x00D7, 0x00D7 }, { 0x0401, 0x0401 }, { 0x0410, 0x0451 }, { 0x2013, 0x2014 }, { 0x2022, 0x2022 }, 
                                    { 0x2026, 0x2026 }, { 0x2116, 0x2116 }, { 0x2190, 0x2193 } };
    for (const auto& r : range) {
        if (i <= r[1] - r[0]) return (wchar_t)(r[0] + i);
        i -= r[1] - r[0] + 1;
    }
    return L'?';
}
constexpr int kLetters = 179;

struct Font {
    int cw = 0, ch = 0, advance = 0;
    std::vector<uint8_t> cover;              // kLetters cells of cw * ch
};
inline const Font& font(float scale) {
    static std::map<int, Font> all;
    const int px = (int)(14.0f * scale + 0.5f);
    Font& f = all[px];
    if (f.cw) return f;
    HFONT h = CreateFontW(-px, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                          ANTIALIASED_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");
    HDC dc = CreateCompatibleDC(nullptr);
    SelectObject(dc, h);
    TEXTMETRICW tm = {};
    GetTextMetricsW(dc, &tm);
    f.cw = tm.tmMaxCharWidth; f.ch = tm.tmHeight; f.advance = tm.tmAveCharWidth > 0 ? tm.tmAveCharWidth : f.cw;
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = f.cw * kLetters; bi.bmiHeader.biHeight = -f.ch;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HBITMAP bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    SelectObject(dc, bmp);
    PatBlt(dc, 0, 0, f.cw * kLetters, f.ch, BLACKNESS);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(255, 255, 255));
    for (int i = 0; i < kLetters; ++i) { const wchar_t c = letterAt(i); TextOutW(dc, i * f.cw, 0, &c, 1); }
    GdiFlush();
    f.cover.resize((size_t)(f.cw * kLetters * f.ch));
    for (size_t i = 0; i < f.cover.size(); ++i) f.cover[i] = ((const uint8_t*)bits)[i * 4];
    DeleteDC(dc); DeleteObject(bmp); DeleteObject(h);
    return f;
}

// A DevUI with the measures init(scale) would give it, and no device.
inline void prepare(DevUI& ui, float scale) {
    const Font& f = font(scale);
    ui.initHeadless((float)f.cw, (float)f.ch);
    ui.m_advance = (float)f.advance;
    // No atlas without a device: the place of a glyph in it says which one it is.
    for (DevUI::Face& face : ui.m_face)
        for (size_t i = 0; i < face.glyphs.size(); ++i) { face.glyphs[i].u0 = (float)i + 1.0f; face.glyphs[i].u1 = (float)i + 1.5f; face.glyphs[i].advance = (float)f.advance; }
    ui.m_scale = scale;
}

struct Quad { float x0, y0, x1, y1; int letter; bool level; const DevUI::UIVertex* v; };      // letter -1: a plain one
inline std::vector<Quad> quads(const DevUI& ui) {
    std::vector<Quad> out;
    for (size_t i = 0; i + 6 <= ui.m_verts.size(); i += 6) {
        const DevUI::UIVertex* v = &ui.m_verts[i];
        Quad q{ 1e9f, 1e9f, -1e9f, -1e9f, -1, false, v };
        for (int k = 0; k < 6; ++k) {
            q.x0 = std::min(q.x0, v[k].x); q.x1 = std::max(q.x1, v[k].x);
            q.y0 = std::min(q.y0, v[k].y); q.y1 = std::max(q.y1, v[k].y);
        }
        q.level = v[0].y == v[1].y && v[0].x == v[2].x;
        if (v[0].radius < 0.0f) q.letter = (int)v[0].u - 1;
        else { q.x0 += 1.0f; q.y0 += 1.0f; q.x1 -= 1.0f; q.y1 -= 1.0f; }      // the pixel its smooth edge takes
        out.push_back(q);
    }
    return out;
}

struct Line { float x, y, right; std::wstring text; };
struct Look {
    int outside = 0;             // corners beyond the edge
    int overlaps = 0;            // letters on letters
    int cut = 0;                 // letters something was drawn half over
    std::wstring where;          // the first trouble, in words
    std::vector<Line> lines;     // every run of letters
    std::vector<Quad> plain;     // every level rectangle
    bool fine() const { return outside + overlaps + cut == 0; }
    bool says(const std::wstring& s) const { for (const Line& l : lines) if (l.text.find(s) != std::wstring::npos) return true; return false; }
};
inline Look look(const DevUI& ui, float w, float h) {
    Look L;
    const float adv = ui.m_advance, slack = 1.5f;
    std::vector<Quad> alive;
    std::vector<std::vector<int>> rows((size_t)(h / 32.0f) + 2);
    auto rowOf = [&](float y) { return (size_t)std::min(std::max(y / 32.0f, 0.0f), (float)rows.size() - 1.0f); };
    for (Quad q : quads(ui)) {
        if (q.letter >= 0) q.x1 = q.x0 + adv;
        // A shape is written a pixel larger each way, for its smooth edge, and a line along the edge half its width.
        const float room = q.letter < 0 ? 3.0f : 0.6f;
        if (q.x0 < -room || q.y0 < -room || q.x1 > w + room || q.y1 > h + room) {
            if (!L.outside++) L.where = L"outside at " + std::to_wstring((int)q.x0) + L"," + std::to_wstring((int)q.y0);
        }
        if (q.letter < 0) {
            if (q.level) L.plain.push_back(q);
            if (q.v[0].a < 0.3f) continue;
            for (size_t r = rowOf(q.y0); r <= rowOf(q.y1); ++r)
                for (size_t k = 0; k < rows[r].size();) {
                    const Quad& g = alive[(size_t)rows[r][k]];
                    const bool touch = q.x0 < g.x1 - slack && q.x1 > g.x0 + slack && q.y0 < g.y1 - slack && q.y1 > g.y0 + slack;
                    const bool all = q.x0 <= g.x0 + slack && q.x1 >= g.x1 - slack && q.y0 <= g.y0 + slack && q.y1 >= g.y1 - slack;
                    if (!touch) { ++k; continue; }
                    if (!all || q.v[0].a < 0.9f) { if (!L.cut++) L.where = std::wstring(L"drawn over '") + letterAt(g.letter) + L"' at " + std::to_wstring((int)g.x0) + L"," + std::to_wstring((int)g.y0) + L" by " + std::to_wstring((int)q.x0) + L"," + std::to_wstring((int)q.y0) + L".." + std::to_wstring((int)q.x1) + L"," + std::to_wstring((int)q.y1); }
                    rows[r].erase(rows[r].begin() + (std::ptrdiff_t)k);
                }
            continue;
        }
        const wchar_t c = letterAt(q.letter);
        Line* last = L.lines.empty() ? nullptr : &L.lines.back();
        // Spaces are not drawn: a gap of one or two letters in a run is that.
        const float gap = last && last->y == q.y0 ? q.x0 - last->right : -1.0f;
        if (gap > -0.5f && gap < 3.5f * adv) {
            last->text.append((size_t)(gap / adv + 0.5f), L' ');
            last->text += c;
            last->right = q.x1;
        } else L.lines.push_back({ q.x0, q.y0, q.x1, std::wstring(1, c) });
        bool bad = false;
        for (size_t r = rowOf(q.y0); r <= rowOf(q.y1); ++r)
            for (int k : rows[r]) {
                const Quad& g = alive[(size_t)k];
                bad = bad || (q.x0 < g.x1 - slack && q.x1 > g.x0 + slack && q.y0 < g.y1 - slack && q.y1 > g.y0 + slack);
            }
        if (bad && !L.overlaps++) L.where = L"letter on letter in '" + L.lines.back().text + L"' at " + std::to_wstring((int)q.x0) + L"," + std::to_wstring((int)q.y0);
        alive.push_back(q);
        for (size_t r = rowOf(q.y0); r <= rowOf(q.y1); ++r) rows[r].push_back((int)alive.size() - 1);
    }
    return L;
}

// The picture, over something like a street at dusk.
inline bool writeBmp(const DevUI& ui, int w, int h, const char* path) {
    std::vector<float> px((size_t)(w * h * 3));
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const float t = (float)y / (float)h, wall = ((x / 97) * 37 % 11) * 0.025f, lit = (x / 13 + y / 17 * 7) % 23 == 0 && t < 0.6f ? 0.35f : 0.0f;
            float* p = &px[(size_t)(y * w + x) * 3];
            p[0] = 0.32f - 0.10f * t + wall + lit; p[1] = 0.34f - 0.12f * t + wall + 0.8f * lit; p[2] = 0.42f - 0.18f * t + wall + 0.4f * lit;
        }
    const Font& f = font(ui.m_scale);
    for (const Quad& q : quads(ui)) {
        const DevUI::UIVertex* v = q.v;
        for (int y = std::max(0, (int)std::floor(q.y0)); y < std::min(h, (int)std::ceil(q.y1)); ++y)
            for (int x = std::max(0, (int)std::floor(q.x0)); x < std::min(w, (int)std::ceil(q.x1)); ++x) {
                const float cx = (float)x + 0.5f, cy = (float)y + 0.5f;
                float cover = 0.0f;
                if (q.letter >= 0) {
                    const int gx = x - (int)q.x0, gy = y - (int)q.y0;
                    if (gx >= 0 && gy >= 0 && gx < f.cw && gy < f.ch) cover = f.cover[(size_t)(gy * f.cw * kLetters + q.letter * f.cw + gx)] / 255.0f;
                } else if (q.level) cover = cx >= q.x0 && cx < q.x1 && cy >= q.y0 && cy < q.y1 ? 1.0f : 0.0f;
                else for (int tri = 0; tri < 2 && cover == 0.0f; ++tri) {
                    float side[3];
                    for (int k = 0; k < 3; ++k) {
                        const auto& a = v[tri * 3 + k]; const auto& b = v[tri * 3 + (k + 1) % 3];
                        side[k] = (b.x - a.x) * (cy - a.y) - (b.y - a.y) * (cx - a.x);
                    }
                    if ((side[0] >= 0 && side[1] >= 0 && side[2] >= 0) || (side[0] <= 0 && side[1] <= 0 && side[2] <= 0)) cover = 1.0f;
                }
                const float a = cover * std::min(v[0].a, 1.0f);
                float* p = &px[(size_t)(y * w + x) * 3];
                p[0] += (v[0].r - p[0]) * a; p[1] += (v[0].g - p[1]) * a; p[2] += (v[0].b - p[2]) * a;
            }
    }
    FILE* out = nullptr;
    if (fopen_s(&out, path, "wb") != 0 || !out) return false;
    const int stride = (w * 3 + 3) & ~3;
    BITMAPFILEHEADER fh = {};
    fh.bfType = 0x4D42; fh.bfOffBits = sizeof(fh) + sizeof(BITMAPINFOHEADER); fh.bfSize = fh.bfOffBits + (DWORD)(stride * h);
    BITMAPINFOHEADER ih = {};
    ih.biSize = sizeof(ih); ih.biWidth = w; ih.biHeight = h; ih.biPlanes = 1; ih.biBitCount = 24;
    std::fwrite(&fh, sizeof(fh), 1, out);
    std::fwrite(&ih, sizeof(ih), 1, out);
    std::vector<uint8_t> row((size_t)stride);
    for (int y = h - 1; y >= 0; --y) {
        for (int x = 0; x < w * 3; ++x) {
            const float c = px[(size_t)(y * w * 3 + x / 3 * 3 + 2 - x % 3)];
            row[(size_t)x] = (uint8_t)(std::min(std::max(c, 0.0f), 1.0f) * 255.0f + 0.5f);
        }
        std::fwrite(row.data(), 1, row.size(), out);
    }
    std::fclose(out);
    return true;
}

// Text that has been through a bad disk: bytes changed, dropped, doubled, cut.
inline std::string damage(const std::string& s, uint32_t& seed) {
    auto rnd = [&](size_t n) { seed = seed * 1664525u + 1013904223u; return (size_t)((seed >> 8) % (uint32_t)std::max<size_t>(n, 1)); };
    std::string t = s;
    for (size_t k = 1 + rnd(12); k > 0 && !t.empty(); --k) {
        const size_t at = rnd(t.size());
        switch (rnd(7)) {
        case 0: t[at] = (char)rnd(256); break;
        case 1: t.erase(at, 1 + rnd(20)); break;
        case 2: t.insert(at, t.substr(rnd(t.size()), rnd(60))); break;
        case 3: t.insert(at, std::string(rnd(400), (char)rnd(256))); break;
        case 4: t.resize(at); break;
        case 5: t.insert(at, "\n"); break;
        default: { const char* bad[] = { " nan ", " inf ", " -1e999 ", " 99999999999999999999 ", " 0x7f ", "|", "\n\n", " -" }; t.insert(at, bad[rnd(8)]); }
        }
    }
    return t;
}
} // namespace uitest
