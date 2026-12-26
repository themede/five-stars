#include "DevUI.h"
#include "../core/Lang.h"
#include "../core/Math.h"
#include "Png.h"
#include "UiMarks.h"
#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cmath>
#include <cstring>
#include <cwchar>

// The widgets are HANDED their format string - "%.1f m/s" belongs to the row,
// not to this file - so the checker that wants a literal at the call site has
// nothing to look at. The strings are all compiled in, none come from data.
#pragma warning(disable : 4774)

namespace pm {

// ---------------------------------------------------------------- glyphs ----
// The atlas holds exactly the code points the overlay can print. One outside
// this set draws as a question mark, which is visible rather than silent.
struct GlyphRange { wchar_t first, last; };
static const GlyphRange kTextRanges[] = {
    { 0x0020, 0x007E }, { 0x00AB, 0x00AB }, { 0x00B0, 0x00B3 }, { 0x00B7, 0x00B7 },
    { 0x00BB, 0x00BB }, { 0x00D7, 0x00D7 }, { 0x0401, 0x0401 }, { 0x0410, 0x0451 },
    { 0x2013, 0x2014 }, { 0x2022, 0x2022 }, { 0x2026, 0x2026 }, { 0x2116, 0x2116 },
    { 0x2190, 0x2193 },
};
static bool isMark(UiFont f) { return f == UiFont::Mark || f == UiFont::MarkLarge; }
static bool hasEdge(UiFont f) { return f >= UiFont::Text; }
static const wchar_t kIcons[] = {
    uiicon::Weather, uiicon::Clock, uiicon::Globe, uiicon::Palette, uiicon::Pulse,
    uiicon::Car, uiicon::Camera, uiicon::Refresh, uiicon::Repair, uiicon::Bolt,
    uiicon::People, uiicon::Sun, uiicon::Moon, uiicon::Drop, uiicon::Close,
    uiicon::Left, uiicon::Right, uiicon::Down, uiicon::Undo, uiicon::Link,
    uiicon::Eye, uiicon::Sliders, uiicon::Speed, uiicon::Play, uiicon::Keyboard, uiicon::Volume,
};

static std::vector<wchar_t> faceChars(UiFont f) {
    std::vector<wchar_t> out;
    if (f == UiFont::Icon) { out.assign(std::begin(kIcons), std::end(kIcons)); return out; }
    if (isMark(f)) { for (int i = 0; i < uimark::kCount; ++i) out.push_back((wchar_t)(uimark::kFirst + i)); return out; }
    if (f == UiFont::Figure) { for (wchar_t c = 0x20; c <= 0x5A; ++c) out.push_back(c); return out; }      // digits, signs, capitals
    for (const GlyphRange& r : kTextRanges)
        for (int c = r.first; c <= r.last; ++c) out.push_back((wchar_t)c);
    return out;
}

static int glyphIndex(UiFont f, wchar_t c) {
    if (f == UiFont::Icon) {
        for (int i = 0; i < (int)(sizeof(kIcons) / sizeof(kIcons[0])); ++i)
            if (kIcons[i] == c) return i;
        return -1;
    }
    if (isMark(f)) return c >= uimark::kFirst && c < uimark::End ? (int)c - (int)uimark::kFirst : -1;
    if (f == UiFont::Figure) return c >= 0x20 && c <= 0x5A ? (int)c - 0x20 : -1;
    if (c >= 0x20 && c <= 0x7E) return (int)c - 0x20;         // the first range, and most of what is printed
    int base = 0;
    for (const GlyphRange& r : kTextRanges) {
        if (c >= r.first && c <= r.last) return base + (int)(c - r.first);
        base += r.last - r.first + 1;
    }
    return -1;
}

// ------------------------------------------------------------------ init ----
// The overlay is the one part of the frame measured in pixels rather than in
// metres, so it is the one part that has to care about DPI.
static float displayScale() {
    HDC screen = GetDC(nullptr);
    int dpi = screen ? GetDeviceCaps(screen, LOGPIXELSY) : 96;
    if (screen) ReleaseDC(nullptr, screen);
    return clampf((float)dpi / 96.0f, 1.0f, 3.0f);
}

void DevUI::initHeadless(float cellW, float cellH) {
    m_cellH = cellH; m_advance = cellW;
    for (int f = 0; f < (int)UiFont::Count; ++f) {
        Glyph g;
        g.w = g.advance = cellW;
        m_face[f].height = cellH;
        m_face[f].glyphs.assign(faceChars((UiFont)f).size(), g);
    }
}

bool DevUI::initMeasured(float scale) {
    scaleTo(scale);
    return rasterFonts(scale);
}

void DevUI::scaleTo(float scale) {
    m_scale = scale;
    m_style.pad        *= scale;
    m_style.gap        *= scale;
    m_style.rowPadY    *= scale;
    m_style.radius     *= scale;
    m_style.cardRadius *= scale;
}

// A letter's coverage grown and blurred: what a soft dark edge is drawn from. Two
// passes of a running mean, which is close enough to a gaussian at this size.
static void softEdge(const uint8_t* src, int sw, int sh, int stride, int reach, std::vector<uint8_t>& out) {
    const int w = sw + 2 * reach, h = sh + 2 * reach, r = std::max(1, reach / 2);
    std::vector<float> a((size_t)(w * h), 0.0f), b(a.size());
    for (int y = 0; y < sh; ++y)
        for (int x = 0; x < sw; ++x) a[(size_t)((y + reach) * w + x + reach)] = (float)src[y * stride + x];
    auto mean = [&](std::vector<float>& from, std::vector<float>& to, int n, int m, int step, int line) {
        for (int j = 0; j < m; ++j) {
            float sum = 0.0f;
            const size_t at = (size_t)(j * line);
            for (int i = -r; i < n; ++i) {
                if (i + r < n) sum += from[at + (size_t)((i + r) * step)];
                if (i - r - 1 >= 0) sum -= from[at + (size_t)((i - r - 1) * step)];
                if (i >= 0) to[at + (size_t)(i * step)] = sum / (float)(2 * r + 1);
            }
        }
    };
    for (int pass = 0; pass < 2; ++pass) { mean(a, b, w, h, 1, w); mean(b, a, h, w, w, 1); }
    out.resize(a.size());
    for (size_t i = 0; i < a.size(); ++i) out[i] = (uint8_t)std::min(a[i] * 2.1f + 0.5f, 255.0f);
}

// The atlas is rasterised by GDI, once. A hand rolled bitmap font would be a
// table of magic numbers that only ever covers ASCII; these are real hinted
// typefaces at the display's own DPI, and they bring Cyrillic with them.
//
// The faces are proportional, so every glyph gets its own cell and its own
// advance, and the cells are packed in shelves. A glyph's ink may start left
// of its pen position or end right of its advance; two pixels each side hold
// that overhang and keep a neighbour out of the sample.
bool DevUI::rasterFonts(float scale) {
    struct Want { float px; int weight; const wchar_t* name; const wchar_t* fallback; };
    static const Want kWant[(int)UiFont::Count] = {
        { 14.0f, FW_NORMAL,   L"Segoe UI",           nullptr },
        { 14.0f, FW_SEMIBOLD, L"Segoe UI Semibold",  L"Segoe UI" },
        { 20.0f, FW_SEMIBOLD, L"Segoe UI Semibold",  L"Segoe UI" },
        { 12.0f, FW_NORMAL,   L"Segoe UI",           nullptr },
        { 17.0f, FW_NORMAL,   L"Segoe Fluent Icons", L"Segoe MDL2 Assets" },
        // The game's: the lettering of road signs. It comes with Windows, so it is
        // asked for by name and not shipped.
        { 16.0f, FW_NORMAL,   L"Bahnschrift",                    L"Segoe UI" },
        { 16.0f, FW_NORMAL,   L"Bahnschrift SemiBold",           L"Segoe UI Semibold" },
        { 13.5f, FW_NORMAL,   L"Bahnschrift",                    L"Segoe UI" },
        { 21.0f, FW_NORMAL,   L"Bahnschrift SemiBold",           L"Segoe UI Semibold" },
        { 34.0f, FW_NORMAL,   L"Bahnschrift SemiBold SemiConden", L"Segoe UI Semibold" },
        { 46.0f, FW_NORMAL,   L"Bahnschrift SemiBold SemiConden", L"Segoe UI Semibold" },
        { 18.0f, 0, nullptr, nullptr },
        { 30.0f, 0, nullptr, nullptr },
    };
    const int kPad = 2, aw = 2048;
    const int reach = std::max(2, (int)(3.0f * scale + 0.5f));
    m_edge = (float)reach;
    for (Face& face : m_face) face.glyphs.clear();

    HDC dc = CreateCompatibleDC(nullptr);
    if (!dc) { m_err = "dev ui dc failed"; return false; }

    // Measure and pack first: the atlas is as tall as the shelves turn out.
    struct Cell { int x, y, w, h, pen; int sx, sy; };
    HFONT fonts[(int)UiFont::Count] = {};
    std::vector<Cell> cells[(int)UiFont::Count];
    HGDIOBJ oldFont = nullptr;
    int penX = 0, penY = 0, shelf = 0;
    bool ok = true;
    auto place = [&](int w, int h, int& x, int& y) {
        if (penX + w > aw) { penX = 0; penY += shelf + 1; shelf = 0; }
        x = penX; y = penY;
        penX += w + 1;
        shelf = std::max(shelf, h);
    };
    for (int f = 0; f < (int)UiFont::Count && ok; ++f) {
        const Want& w = kWant[f];
        if (isMark((UiFont)f)) {
            const int px = (int)(w.px * scale + 0.5f);
            m_face[f].height = (float)px;
            for (int i = 0; i < uimark::kCount; ++i) {
                Cell cell = {};
                cell.w = cell.h = px;
                place(px, px, cell.x, cell.y);
                place(px + 2 * reach, px + 2 * reach, cell.sx, cell.sy);
                cells[f].push_back(cell);
                Glyph g;
                g.w = g.advance = (float)px;
                m_face[f].glyphs.push_back(g);
            }
            continue;
        }
        const wchar_t* names[2] = { w.name, w.fallback };
        for (const wchar_t* name : names) {
            if (!name) break;
            if (fonts[f]) { SelectObject(dc, oldFont); DeleteObject(fonts[f]); }
            fonts[f] = CreateFontW(-(int)(w.px * scale + 0.5f), 0, 0, 0, w.weight, FALSE, FALSE, FALSE,
                                   DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                                   ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, name);
            if (!fonts[f]) break;
            HGDIOBJ was = SelectObject(dc, fonts[f]);
            if (!oldFont) oldFont = was;
            // GDI hands out a substitute for a face it does not have, without
            // a word. The name it settled on is the only way to tell.
            wchar_t got[LF_FACESIZE] = {};
            GetTextFaceW(dc, LF_FACESIZE, got);
            if (_wcsnicmp(got, name, std::wcslen(name)) == 0) break;      // a long name is asked for by its first 31 letters
        }
        if (!fonts[f]) { ok = false; break; }

        TEXTMETRICW tm = {};
        GetTextMetricsW(dc, &tm);
        m_face[f].height = (float)tm.tmHeight;
        for (wchar_t c : faceChars((UiFont)f)) {
            ABC abc = {};
            if (!GetCharABCWidthsW(dc, c, c, &abc)) {
                int adv = tm.tmAveCharWidth;
                GetCharWidth32W(dc, c, c, &adv);
                abc.abcB = (UINT)adv;
            }
            Cell cell = {};
            cell.w = (int)abc.abcB + kPad * 2;
            cell.h = tm.tmHeight;
            place(cell.w, cell.h, cell.x, cell.y);
            cell.pen = kPad - abc.abcA;       // where the pen sits in the cell
            if (hasEdge((UiFont)f)) place(cell.w + 2 * reach, cell.h + 2 * reach, cell.sx, cell.sy);
            cells[f].push_back(cell);

            Glyph g;
            g.w = (float)cell.w;
            g.off = -(float)cell.pen;
            g.advance = (float)(abc.abcA + (int)abc.abcB + abc.abcC);
            m_face[f].glyphs.push_back(g);
        }
    }
    const int ah = penY + shelf + 1;

    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = aw;
    bi.bmiHeader.biHeight = -ah;              // top down
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HBITMAP bmp = ok ? CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0) : nullptr;
    std::vector<uint8_t>& cov = m_cover;
    cov.clear();
    if (bmp && bits) {
        HGDIOBJ oldBmp = SelectObject(dc, bmp);
        PatBlt(dc, 0, 0, aw, ah, BLACKNESS);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255, 255, 255));
        SetTextAlign(dc, TA_LEFT | TA_TOP);
        for (int f = 0; f < (int)UiFont::Count; ++f) {
            if (isMark((UiFont)f)) continue;
            SelectObject(dc, fonts[f]);
            const std::vector<wchar_t> chars = faceChars((UiFont)f);
            for (size_t i = 0; i < chars.size(); ++i) {
                const Cell& c = cells[f][i];
                TextOutW(dc, c.x + c.pen, c.y, &chars[i], 1);
            }
        }
        GdiFlush();
        // White on black, so any channel is the coverage.
        cov.resize((size_t)aw * (size_t)ah);
        const uint8_t* src = (const uint8_t*)bits;
        for (size_t i = 0; i < cov.size(); ++i) cov[i] = src[i * 4];
        SelectObject(dc, oldBmp);

        // The marks, the soft edges, and where in the atlas everything is.
        std::vector<uint8_t> piece;
        auto paste = [&](int x, int y, int w, int h) {
            for (int r = 0; r < h; ++r) std::memcpy(&cov[(size_t)(y + r) * (size_t)aw + (size_t)x], &piece[(size_t)(r * w)], (size_t)w);
        };
        for (int f = 0; f < (int)UiFont::Count; ++f)
            for (size_t i = 0; i < cells[f].size(); ++i) {
                const Cell& c = cells[f][i];
                if (isMark((UiFont)f)) { rasterMark((wchar_t)(uimark::kFirst + (int)i), c.w, piece); paste(c.x, c.y, c.w, c.h); }
                Glyph& g = m_face[f].glyphs[i];
                g.u0 = (float)c.x / (float)aw;         g.v0 = (float)c.y / (float)ah;
                g.u1 = (float)(c.x + c.w) / (float)aw; g.v1 = (float)(c.y + c.h) / (float)ah;
                if (!hasEdge((UiFont)f)) continue;
                const int sw = c.w + 2 * reach, sh = c.h + 2 * reach;
                softEdge(&cov[(size_t)c.y * (size_t)aw + (size_t)c.x], c.w, c.h, aw, reach, piece);
                paste(c.sx, c.sy, sw, sh);
                g.su0 = (float)c.sx / (float)aw;        g.sv0 = (float)c.sy / (float)ah;
                g.su1 = (float)(c.sx + sw) / (float)aw; g.sv1 = (float)(c.sy + sh) / (float)ah;
            }
    }
    if (oldFont) SelectObject(dc, oldFont);
    if (bmp) DeleteObject(bmp);
    for (HFONT f : fonts) if (f) DeleteObject(f);
    DeleteDC(dc);
    if (cov.empty()) { m_err = "dev ui font atlas failed"; return false; }
    m_coverW = aw; m_coverH = ah;

    m_cellH = m_face[(int)UiFont::Body].height;
    const int zero = glyphIndex(UiFont::Body, L'0');
    m_advance = m_face[(int)UiFont::Body].glyphs[(size_t)zero].advance;
    return true;
}

bool DevUI::createFont(float scale) {
    if (!rasterFonts(scale)) return false;
    const bool ok = createFontTexture(m_cover.data(), m_coverW, m_coverH);
    std::vector<uint8_t>().swap(m_cover);
    return ok;
}

// ------------------------------------------------------------------- GPU ----
// Everything above is the CPU; these are the only functions that talk to the
// device.

bool DevUI::init(gpu::Device* dev, gpu::Device* /*ctx*/,
                 const std::wstring& shaderDir, float scale) {
    m_dev = dev; m_shaderDir = shaderDir;

    if (scale <= 0.0f) scale = displayScale();
    scaleTo(scale);

    if (!createFont(scale)) return false;
    if (!createStates()) return false;
    if (!reloadShaders()) return false;

    m_cb = m_dev->createConstantBuffer(16);
    if (!m_cb) { m_err = "dev ui constant buffer failed"; return false; }
    for (gpu::ConstantBuffer*& b : m_blurCb)
        if (!(b = m_dev->createConstantBuffer(16))) { m_err = "dev ui constant buffer failed"; return false; }
    for (gpu::ConstantBuffer*& b : m_pictureCb)
        if (!(b = m_dev->createConstantBuffer(16))) { m_err = "dev ui constant buffer failed"; return false; }
    return true;
}

bool DevUI::reloadShaders() {
    if (!m_dev) return true;
    const gpu::VertexElement layout[] = {
        { "POSITION", 0, VK_FORMAT_R32G32_SFLOAT,        0 },
        { "TEXCOORD", 0, VK_FORMAT_R32G32_SFLOAT,        8 },
        { "COLOR",    0, VK_FORMAT_R32G32B32A32_SFLOAT, 16 },
        { "TEXCOORD", 1, VK_FORMAT_R32G32B32A32_SFLOAT, 32 },
        { "TEXCOORD", 2, VK_FORMAT_R32G32B32A32_SFLOAT, 48 },
    };
    static_assert(sizeof(UIVertex) == 64, "the layout above spells out UIVertex");
    GpuProgram p;
    if (!compileGpuProgram(m_dev, m_shaderDir + L"devui.hlsl", "VSMain", "PSMain",
                           layout, 5, p, m_err))
        return false;
    GpuProgram b;
    if (!compileGpuProgram(m_dev, m_shaderDir + L"devui.hlsl", "VSBlur", "PSBlur", nullptr, 0, b, m_err)) {
        p.release();
        return false;
    }
    GpuProgram c;
    if (!compileGpuProgram(m_dev, m_shaderDir + L"devui.hlsl", "VSBlur", "PSPicture", nullptr, 0, c, m_err)) {
        p.release();
        b.release();
        return false;
    }
    m_prog.release();
    m_blurProg.release();
    m_pictureProg.release();
    m_prog = p;
    m_blurProg = b;
    m_pictureProg = c;
    return true;
}

bool DevUI::createFontTexture(const uint8_t* coverage, int width, int height) {
    // One mip: the glyphs are only ever drawn at the size they were made.
    gpu::TextureDesc td;
    td.width = (uint32_t)width; td.height = (uint32_t)height;
    td.format = VK_FORMAT_R8_UNORM;
    const void* data[1] = { coverage };
    m_fontTex = m_dev->createTexture(td, data);
    if (!m_fontTex) { m_err = "dev ui font texture failed"; return false; }
    return true;
}

bool DevUI::createStates() {
    // Blend, depth and rasterizer state are plain values handed to the device
    // at the draw (see render()), so the sampler is the only object to make.
    // Point, because the glyphs are drawn at exactly the size they were
    // rasterised: a filter here would only smear GDI's own antialiasing. The smooth
    // one is for a frame with a page of smaller letters in it, see shrink().
    gpu::SamplerDesc sd;
    sd.filter = VK_FILTER_NEAREST;
    sd.mip = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    sd.address = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    m_samp = m_dev->sampler(sd);
    sd.filter = VK_FILTER_LINEAR;
    m_smooth = m_dev->sampler(sd);
    if (!m_samp || !m_smooth) { m_err = "dev ui sampler"; return false; }
    return true;
}

void DevUI::shutdown() {
    m_prog.release();
    m_blurProg.release();
    m_pictureProg.release();
    dropPictures();
    for (gpu::ConstantBuffer*& b : m_pictureCb) if (b) { b->release(); b = nullptr; }
    if (m_cb)      { m_cb->release();      m_cb = nullptr; }
    if (m_fontTex) { m_fontTex->release(); m_fontTex = nullptr; }
    for (gpu::ConstantBuffer*& b : m_blurCb) if (b) { b->release(); b = nullptr; }
    for (gpu::Texture*& t : m_blur) if (t) { t->release(); t = nullptr; }
    m_samp = m_smooth = nullptr;         // the device's: it frees its own samplers
    m_dev = nullptr;
}

// ---- pictures under everything ----
bool DevUI::picture(const std::string& path, float show, float zoom, float shift) {
    size_t i = 0;
    while (i < m_pictures.size() && m_pictures[i].path != path) ++i;
    if (i == m_pictures.size()) {
        Backdrop b;
        b.path = path;                      // kept without a texture as well: a missing file is looked for once
        FILE* f = nullptr;
        if (fopen_s(&f, path.c_str(), "rb") == 0 && f && !m_dev) { std::fclose(f); b.there = true; }       // a test: whoever looks brings the picture
        else if (f) {
            std::vector<uint8_t> bytes;
            std::fseek(f, 0, SEEK_END);
            bytes.resize((size_t)std::max(std::ftell(f), 0L));
            std::fseek(f, 0, SEEK_SET);
            const bool whole = std::fread(bytes.data(), 1, bytes.size(), f) == bytes.size();
            std::fclose(f);
            PngImage image;
            std::string error;
            if (whole && decodeImage(bytes.data(), bytes.size(), image, error) && !image.empty()) {
                gpu::TextureDesc td;
                td.width = (uint32_t)image.width; td.height = (uint32_t)image.height;
                td.format = VK_FORMAT_R8G8B8A8_UNORM;        // as shown: the back buffer takes it unchanged
                const void* data[1] = { image.rgba.data() };
                b.tex = m_dev->createTexture(td, data);
                b.there = b.tex != nullptr;
            }
        }
        m_pictures.push_back(b);
    }
    if (!m_pictures[i].there) return false;
    if (m_dev && show > 0.0f && m_shown.size() < kShownMost) m_shown.push_back({ i, show, zoom, shift });
    return true;
}
void DevUI::dropPictures() {
    for (Backdrop& b : m_pictures) if (b.tex) b.tex->release();
    m_pictures.clear();
    m_shown.clear();
}
void DevUI::drawPictures(int width, int height) {
    if (m_shown.empty() || !m_pictureProg.prog) return;
    gpu::DepthState depth;
    depth.test = depth.write = false;
    gpu::RasterState raster;
    raster.cull = VK_CULL_MODE_NONE;
    m_dev->setViewport(0.0f, 0.0f, (float)width, (float)height);
    m_dev->setProgram(m_pictureProg.prog);
    m_dev->setBlend(gpu::Blend::AlphaUI);
    m_dev->setDepth(depth);
    m_dev->setRaster(raster);
    m_dev->setTopology(gpu::Topology::Triangles);
    m_dev->setSampler(0, m_smooth);
    m_dev->setTexture(1, nullptr);
    for (size_t k = 0; k < m_shown.size(); ++k) {
        const Shown& s = m_shown[k];
        gpu::Texture* t = m_pictures[s.which].tex;
        // Cut at the sides or above and below, never stretched.
        const float screen = (float)width / (float)std::max(height, 1), own = (float)t->desc().width / (float)t->desc().height;
        const float near01 = 1.0f / std::max(s.zoom, 1.0f);
        const float cb[4] = { near01 * std::min(screen / own, 1.0f), near01 * std::min(own / screen, 1.0f), std::min(s.show, 1.0f), s.shift };
        m_pictureCb[k]->update(cb, sizeof(cb));
        m_dev->setCB(0, m_pictureCb[k]);
        m_dev->setTexture(0, t->srv());
        m_dev->draw(3);
    }
    m_dev->setTexture(0, nullptr);
}

// The finished picture, a quarter of the size each way and blurred: what is seen
// through a plate of glass. Three small passes, and only when there is such a plate.
void DevUI::blurScene(int width, int height) {
    const uint32_t w = (uint32_t)std::max(width / 4, 1), h = (uint32_t)std::max(height / 4, 1);
    for (gpu::Texture*& t : m_blur) {
        if (t && t->desc().width == w && t->desc().height == h) continue;
        if (t) t->release();
        gpu::TextureDesc td;
        td.width = w; td.height = h;
        td.usage = gpu::UsageSampled | gpu::UsageColor;
        t = m_dev->createTexture(td);
        if (!t) { m_glass = false; return; }
    }
    gpu::DepthState depth;
    depth.test = depth.write = false;
    gpu::RasterState raster;
    raster.cull = VK_CULL_MODE_NONE;
    m_dev->setProgram(m_blurProg.prog);
    m_dev->setBlend(gpu::Blend::Opaque);
    m_dev->setDepth(depth);
    m_dev->setRaster(raster);
    m_dev->setTopology(gpu::Topology::Triangles);
    m_dev->setSampler(0, m_smooth);
    m_dev->setTexture(1, nullptr);
    gpu::Texture* const from[3] = { m_dev->backbuffer(), m_blur[0], m_blur[1] };
    gpu::Texture* const to[3] = { m_blur[0], m_blur[1], m_blur[0] };
    // Down with a wide tap, then across, then along.
    const float step[3][2] = { { 1.0f / (float)width, 1.0f / (float)height }, { 1.6f / (float)w, 0.0f }, { 0.0f, 1.6f / (float)h } };
    for (int i = 0; i < 3; ++i) {
        const float cb[4] = { step[i][0], step[i][1], i == 0 ? 0.0f : 1.0f, 0.0f };
        m_blurCb[i]->update(cb, sizeof(cb));
        m_dev->setTexture(0, nullptr);
        gpu::View* rt = to[i]->target();
        m_dev->setRenderTargets(&rt, 1, nullptr);
        m_dev->setViewport(0.0f, 0.0f, (float)w, (float)h);
        m_dev->setCB(0, m_blurCb[i]);
        m_dev->setTexture(0, from[i]->srv());
        m_dev->draw(3);
    }
    m_dev->setTexture(0, nullptr);
    gpu::View* back = m_dev->backbuffer()->target();
    m_dev->setRenderTargets(&back, 1, nullptr);
}

void DevUI::render(int width, int height) {
    if (!m_dev || m_verts.empty() || !m_prog.prog || !m_fontTex || !m_cb) return;
    drawPictures(width, height);
    if (m_glass) blurScene(width, height);

    const float cbData[4] = { (float)width, (float)height, 0.0f, 0.0f };
    m_cb->update(cbData, sizeof(cbData));

    // The target is the back buffer the renderer already bound; this pass
    // leaves it alone and sets only what it draws with. The vertex and pixel
    // stages share one table of slots with every other pass, so every slot
    // the shader reads - b0, t0, s0 - is set here, right before the draw.
    m_dev->setViewport(0.0f, 0.0f, (float)width, (float)height);
    m_dev->setProgram(m_prog.prog);
    // Straight alpha over the colour; the destination alpha accumulates
    // coverage (one, one minus source alpha).
    m_dev->setBlend(gpu::Blend::AlphaUI);
    gpu::DepthState depth;
    depth.test = false;
    depth.write = false;
    m_dev->setDepth(depth);
    gpu::RasterState raster;
    raster.fill = VK_POLYGON_MODE_FILL;  // survives F2 wireframe
    raster.cull = VK_CULL_MODE_NONE;
    m_dev->setRaster(raster);
    m_dev->setTopology(gpu::Topology::Triangles);

    // One frame, one batch of vertices, straight into the device's ring: there
    // is no buffer to grow or map.
    m_dev->setVertexData(m_verts.data(), m_verts.size() * sizeof(UIVertex), (uint32_t)sizeof(UIVertex));
    m_dev->setCB(0, m_cb);
    m_dev->setTexture(0, m_fontTex->srv());
    m_dev->setTexture(1, m_glass ? m_blur[0]->srv() : nullptr);
    m_dev->setSampler(0, m_fine ? m_smooth : m_samp);       // letters made smaller fall between the texels
    m_dev->setSampler(1, m_smooth);
    m_dev->draw((uint32_t)m_verts.size());

    m_dev->setTexture(0, nullptr);
    m_dev->setTexture(1, nullptr);
}

// ----------------------------------------------------------------- frame ----
void DevUI::begin(int screenW, int screenH, const DevUIInput& in) {
    m_screenW = screenW; m_screenH = screenH;
    m_in = in;
    m_verts.clear();
    m_shown.clear();
    m_glass = m_fine = false; m_shrink = 1.0f;
    for (float& d : m_dock) d = 0.0f;
    m_widgetId = 0;
    m_overPanel = false;
    m_inPanel = m_inWindow = m_inCard = false;
    m_inset = 0.0f;
    m_statCol = 0;
    m_reveal = false;
    m_scroll = nullptr;
    m_clip = Rect{ 0.0f, 0.0f, (float)screenW, (float)screenH };
    if (!in.mouseDown) { m_active = -1; m_scrollDrag = false; m_dragging = false; }

    m_navMoved = in.navDown || in.navUp;
    // The focus ring follows whoever used the panel last. With the mouse it
    // would only be a second highlight that nobody is steering.
    if (m_navMoved || in.navLeft || in.navRight || in.navActivate) m_keyboard = true;
    if (in.mouseClicked) m_keyboard = false;

    if (m_widgetCount > 0) {
        if (in.navDown) m_focus = (m_focus + 1) % m_widgetCount;
        if (in.navUp)   m_focus = (m_focus + m_widgetCount - 1) % m_widgetCount;
        if (m_focus >= m_widgetCount) m_focus = m_widgetCount - 1;
    }
    if (m_focus < 0) m_focus = 0;
}

void DevUI::end() {
    m_widgetCount = m_widgetId;
}

// ----------------------------------------------------------- primitives -----
size_t DevUI::reserveShape() {
    const size_t at = m_verts.size();
    m_verts.resize(at + 6);                 // zeroes: nothing on screen
    return at;
}

void DevUI::writeShape(size_t first, const Rect& r, float radius, float stroke, float soft,
                       const UiColor& c, const Rect& clip) {
    if (first + 6 > m_verts.size()) return;
    // The edge is blurred by a pixel, or by more, half of it past the box.
    const float grow = std::max(soft, 1.0f) * 0.5f;
    const float x0 = std::max(r.x - grow, clip.x), x1 = std::min(r.x + r.w + grow, clip.x + clip.w);
    const float y0 = std::max(r.y - grow, clip.y), y1 = std::min(r.y + r.h + grow, clip.y + clip.h);
    if (r.w <= 0.0f || r.h <= 0.0f || c.a <= 0.0f || x1 <= x0 || y1 <= y0) {
        std::fill(m_verts.begin() + (std::ptrdiff_t)first, m_verts.begin() + (std::ptrdiff_t)first + 6, UIVertex());
        return;
    }
    // Cutting moves the corners, not the shape: the offsets are measured from
    // the centre of the whole box, so what is left of it looks the same.
    const float cx = r.x + r.w * 0.5f, cy = r.y + r.h * 0.5f;
    const float xs[6] = { x0, x1, x0, x1, x1, x0 };
    const float ys[6] = { y0, y0, y1, y0, y1, y1 };
    for (int i = 0; i < 6; ++i)
        m_verts[first + (size_t)i] = UIVertex{ xs[i], ys[i], 0.0f, 0.0f, c.r, c.g, c.b, c.a,
                                               xs[i] - cx, ys[i] - cy, r.w * 0.5f, r.h * 0.5f,
                                               std::max(radius, 0.0f), stroke, soft, 0.0f };
}

void DevUI::shape(const Rect& r, float radius, const UiColor& c, float stroke, float soft) {
    if (r.w <= 0.0f || r.h <= 0.0f || c.a <= 0.0f) return;
    writeShape(reserveShape(), r, radius, stroke, soft, c, m_clip);
}

void DevUI::glyphQuad(const Rect& r, const Glyph& g, const UiColor& c) {
    float x0 = r.x, y0 = r.y, x1 = r.x + r.w, y1 = r.y + r.h;
    float u0 = g.u0, v0 = g.v0, u1 = g.u1, v1 = g.v1;
    if (c.a <= 0.0f || r.w <= 0.0f || r.h <= 0.0f) return;
    const float cx1 = m_clip.x + m_clip.w, cy1 = m_clip.y + m_clip.h;
    if (x1 <= m_clip.x || y1 <= m_clip.y || x0 >= cx1 || y0 >= cy1) return;
    const float du = (u1 - u0) / r.w, dv = (v1 - v0) / r.h;
    if (x0 < m_clip.x) { u0 += (m_clip.x - x0) * du; x0 = m_clip.x; }
    if (y0 < m_clip.y) { v0 += (m_clip.y - y0) * dv; y0 = m_clip.y; }
    if (x1 > cx1)      { u1 -= (x1 - cx1) * du;      x1 = cx1; }
    if (y1 > cy1)      { v1 -= (y1 - cy1) * dv;      y1 = cy1; }
    const float xs[6] = { x0, x1, x0, x1, x1, x0 }, ys[6] = { y0, y0, y1, y0, y1, y1 };
    const float us[6] = { u0, u1, u0, u1, u1, u0 }, vs[6] = { v0, v0, v1, v0, v1, v1 };
    for (int i = 0; i < 6; ++i)
        m_verts.push_back(UIVertex{ xs[i], ys[i], us[i], vs[i], c.r, c.g, c.b, c.a,
                                    0.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f });
}

float DevUI::textWidth(UiFont f, const wchar_t* s) const {
    if (!s) return 0.0f;
    std::wstring room;
    s = tr(s, room);
    const Face& face = m_face[(int)f];
    float w = 0.0f;
    for (const wchar_t* p = s; *p; ++p) {
        int gi = glyphIndex(f, *p);
        if (gi < 0) gi = glyphIndex(f, L'?');
        if (gi >= 0 && gi < (int)face.glyphs.size()) w += face.glyphs[(size_t)gi].advance;
    }
    return w;
}

void DevUI::drawText(UiFont f, float x, float y, const wchar_t* s, const UiColor& c) {
    if (!s) return;
    std::wstring room;
    s = tr(s, room);
    const Face& face = m_face[(int)f];
    // Whole pixels: the glyphs are drawn at the size they were rasterised.
    x = std::floor(x + 0.5f); y = std::floor(y + 0.5f);
    for (const wchar_t* p = s; *p; ++p) {
        int gi = glyphIndex(f, *p);
        if (gi < 0) gi = glyphIndex(f, L'?');
        if (gi < 0 || gi >= (int)face.glyphs.size()) continue;
        const Glyph& g = face.glyphs[(size_t)gi];
        if (*p != L' ') glyphQuad(Rect{ x + g.off, y, g.w, face.height }, g, c);
        x += g.advance;
    }
}

void DevUI::drawTextRight(float right, float y, const wchar_t* s, const UiColor& c) {
    drawText(right - textWidth(s), y, s, c);
}

void DevUI::drawIcon(const Rect& r, wchar_t icon, const UiColor& c) {
    if (!icon) return;
    const wchar_t s[2] = { icon, 0 };
    drawText(UiFont::Icon, r.x + (r.w - textWidth(UiFont::Icon, s)) * 0.5f,
             r.y + (r.h - m_face[(int)UiFont::Icon].height) * 0.5f, s, c);
}

// Every row's left hand caption goes through here, and it remembers where the
// caption ended. That is the only thing standing between a key hint and the
// word it would otherwise be printed on top of.
void DevUI::drawLabel(const Rect& r, const wchar_t* s, const UiColor& c) {
    drawText(r.x, r.y + (r.h - m_cellH) * 0.5f, s, c);
    m_labelRight = r.x + textWidth(s);
}

// ------------------------------------------------------------- layout -------
DevUI::Rect DevUI::nextRowPx(float h) {
    m_statCol = 0;
    const float side = m_style.pad + m_inset;
    Rect r{ m_x + side, m_cursorY, m_w - side * 2.0f, h };
    m_cursorY += h + m_style.gap;
    m_lastRow = r;
    // Full, until a caption is drawn and says otherwise. A row with no left
    // hand caption - a row of buttons, a graph - has no free space in it, and
    // a key hint asked for after one is simply dropped.
    m_labelRight = r.x + r.w;
    m_hintRight = r.x + r.w * m_style.valueSplit;
    return r;
}

bool DevUI::inside(const Rect& r) const {
    return m_in.mouseX >= r.x && m_in.mouseX < r.x + r.w &&
           m_in.mouseY >= r.y && m_in.mouseY < r.y + r.h;
}
bool DevUI::hit(const Rect& r) const { return inside(r) && inside(m_clip); }

DevUI::Interaction DevUI::beginWidget(const Rect& r, bool background) {
    Interaction it{ m_widgetId++, false, false, false };
    // While something is being dragged the pointer belongs to it: rows it
    // passes over on the way must not light up.
    const bool busy = m_active >= 0 || m_dragging || m_scrollDrag;
    it.hovered = hit(r) && !busy;
    it.focused = (m_focus == it.id);
    if (it.hovered && m_in.mouseClicked) { m_focus = it.id; it.focused = true; it.clicked = true; }
    // Only rows of the scrolling body are ever out of sight.
    if (it.focused && m_navMoved && m_scroll) { m_reveal = true; m_revealTop = r.y; m_revealBottom = r.y + r.h; }
    if (background) {
        const float out = m_style.pad * 0.5f;
        const Rect plate{ r.x - out, r.y, r.w + out * 2.0f, r.h };
        if (it.hovered) shape(plate, m_style.radius, m_style.rowHover);
        if (it.focused && m_keyboard) {
            shape(plate, m_style.radius, m_style.rowFocus);
            shape(plate, m_style.radius, m_style.accent, std::max(1.0f, m_scale));
        }
    }
    return it;
}

bool DevUI::focusStep(const Interaction& it, float* v, float mn, float mx, float step) {
    if (!it.focused) return false;
    float d = 0.0f;
    if (m_in.navLeft)  d -= 1.0f;
    if (m_in.navRight) d += 1.0f;
    if (d == 0.0f) return false;
    if (step <= 0.0f) step = (mx - mn) / 40.0f;
    if (m_in.navFast) step *= 5.0f;
    *v = clampf(*v + d * step, mn, mx);
    return true;
}

float DevUI::wheelFor(const Interaction& it) const {
    return it.hovered && (!m_scrolls || m_in.navFast) ? m_in.wheel : 0.0f;
}

float DevUI::glide(const wchar_t* key, int salt, float target, float rate) {
    uint64_t h = 1469598103934665603ull;
    auto mix = [&h](const wchar_t* s) {
        for (; s && *s; ++s) { h ^= (uint64_t)*s; h *= 1099511628211ull; }
        h ^= 0xFFFFu; h *= 1099511628211ull;
    };
    mix(m_panelKey); mix(key);
    h ^= (uint64_t)(uint32_t)salt; h *= 1099511628211ull;
    // First seen already where it belongs: a page that opens must not play
    // every switch on it from off.
    float& v = m_glide.emplace(h, target).first->second;
    if (m_in.dt <= 0.0f) v = target;
    else {
        v += (target - v) * (1.0f - std::exp(-rate * m_in.dt));
        if (std::fabs(target - v) < 0.004f) v = target;
    }
    return v;
}

static UiColor blend(const UiColor& a, const UiColor& b, float t) {
    return UiColor(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t,
                   a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t);
}
static UiColor fade(UiColor c, float a) { c.a *= a; return c; }

// The handle is deliberately NOT a widget: it must not take a place in the
// focus order, because nobody tabs to a window's edge, and the row count is
// what the keyboard walks.
bool DevUI::dragHandle(const Rect& handle, float* px, float* py, float width) {
    if (hit(handle) && m_in.mouseClicked) {
        m_dragging = true;
        m_dragKey = m_panelKey;
        m_dragDX = m_in.mouseX - handle.x;
        m_dragDY = m_in.mouseY - handle.y;
    }
    // Two panels can be up at once, and only the one that was grabbed moves.
    if (!m_dragging || !px || !py || std::wcscmp(m_dragKey, m_panelKey) != 0) return false;
    // Always leave a grabbable strip on screen: a panel dragged off the edge
    // would be gone for good, since the handle went with it.
    const float keep = m_advance * 6.0f;
    *px = clampf(m_in.mouseX - m_dragDX, keep - width, (float)m_screenW - keep);
    *py = clampf(m_in.mouseY - m_dragDY, 0.0f, std::max(0.0f, (float)m_screenH - handle.h));
    return true;
}

// ------------------------------------------------------------- windows ------
// A panel's own background cannot be sized until its last row has been laid
// out, so its plates are reserved first and written at the end. Cheaper than
// laying the panel out twice, and it keeps the background underneath
// everything without a second draw call.
void DevUI::beginPanel(const wchar_t* title, float* px, float* py, float width) {
    m_panelKey = title ? title : L"";
    m_scrolls = false;
    const float titleH = rowHeight() * 1.2f;
    float x = px ? *px : 0.0f, y = py ? *py : 0.0f;
    if (dragHandle(Rect{ x, y, width, titleH }, px, py, width)) { x = *px; y = *py; }

    m_x = x; m_y = y; m_w = width;
    m_inPanel = true;
    m_panelBgVert = reserveShape();          // shadow
    reserveShape();                          // background
    reserveShape();                          // title bar
    reserveShape();                          // edge

    drawText(UiFont::Strong, x + m_style.pad, y + (titleH - m_cellH) * 0.5f, title, m_style.titleText);
    m_headH = titleH;
    m_cursorY = y + titleH + m_style.pad * 0.5f;
    if (inside(Rect{ x, y, width, (float)m_screenH })) m_overPanel = true;
}

void DevUI::endPanel() {
    const float h = m_cursorY - m_y - m_style.gap + m_style.pad;
    const Rect r{ m_x, m_y, m_w, h };
    const float s = m_scale, rad = m_style.cardRadius;
    writeShape(m_panelBgVert,      Rect{ r.x, r.y + 6.0f * s, r.w, r.h }, rad, 0.0f, 28.0f * s,
               UiColor(0, 0, 0, 0.42f), m_clip);
    writeShape(m_panelBgVert + 6,  r, rad, 0.0f, 0.0f, m_style.panelBg, m_clip);
    writeShape(m_panelBgVert + 12, r, rad, 0.0f, 0.0f, m_style.sectionBg, Rect{ m_x, m_y, m_w, m_headH });
    writeShape(m_panelBgVert + 18, r, rad, std::max(1.0f, s), 0.0f, m_style.panelEdge, m_clip);
    // The cursor only counted as "over the panel" from the title down; now the
    // bottom is known, a click below the last row is not the panel's business.
    if (m_overPanel && m_in.mouseY >= m_y + h) m_overPanel = false;
    m_inPanel = false;
    m_cursorY = m_y + h;
}

bool DevUI::beginWindow(const wchar_t* title, const wchar_t* status,
                        const NavItem* items, int count, int* page,
                        float* px, float* py, float width, float* scroll) {
    m_panelKey = L"studio";
    const float s = m_scale, pad = m_style.pad;
    m_headH = 58.0f * s;
    m_railW = count > 0 ? 76.0f * s : 0.0f;
    const float cell = 58.0f * s;
    float x = px ? *px : 0.0f, y = py ? *py : 0.0f;

    const float close = 32.0f * s;
    const Rect head{ x, y, width - close - pad * 1.5f, m_headH };
    if (dragHandle(head, px, py, width)) { x = *px; y = *py; }

    m_x = x; m_y = y; m_w = width;
    m_inPanel = m_inWindow = true;
    m_panelBgVert = reserveShape();          // shadow
    for (int i = 0; i < 4; ++i) reserveShape();   // background, rail, edge, header line

    // ---- rail ----
    m_railBottom = y + pad * 0.5f + cell * (float)count + pad * 0.5f;
    for (int i = 0; i < count; ++i) {
        const Rect r{ x + 6.0f * s, y + pad * 0.5f + cell * (float)i, m_railW - 12.0f * s, cell - 4.0f * s };
        const Interaction it = beginWidget(r, false);
        if (page && (it.clicked || (it.focused && m_in.navActivate))) *page = i;
        const bool on = page && *page == i;
        const float t = glide(items[i].label, 1, on ? 1.0f : 0.0f);
        shape(r, m_style.radius, fade(m_style.slot, t));
        if (it.hovered && !on) shape(r, m_style.radius, m_style.rowHover);
        if (it.focused && m_keyboard) shape(r, m_style.radius, m_style.accent, std::max(1.0f, s));
        const UiColor ink = blend(m_style.textDim, m_style.accent, t);
        drawIcon(Rect{ r.x, r.y + 7.0f * s, r.w, 24.0f * s }, items[i].icon, ink);
        const float tw = textWidth(UiFont::Small, items[i].label);
        drawText(UiFont::Small, r.x + (r.w - tw) * 0.5f, r.y + 33.0f * s, items[i].label,
                 blend(m_style.textDim, m_style.titleText, t));
    }

    // ---- header ----
    const float hx = x + m_railW + pad;
    if (page && *page >= 0 && *page < count) title = items[*page].label;
    const float th = m_face[(int)UiFont::Title].height, sh = m_face[(int)UiFont::Small].height;
    const bool two = status && *status;
    const float ty = y + (m_headH - th - (two ? sh : 0.0f)) * 0.5f;
    drawText(UiFont::Title, hx, ty, title, m_style.titleText);
    if (two) drawText(UiFont::Small, hx, ty + th, status, m_style.textDim);
    const Rect cr{ x + width - close - pad, y + (m_headH - close) * 0.5f, close, close };
    const bool overClose = hit(cr) && !m_dragging && m_active < 0;
    if (overClose) shape(cr, m_style.radius, m_style.slot);
    drawIcon(cr, uiicon::Close, overClose ? m_style.titleText : m_style.textDim);

    // ---- body ----
    // It may take all the height the screen has left under the header; how
    // much of that it uses is known only at the end.
    const float room = (float)m_screenH - 12.0f * s - (y + m_headH);
    m_view = Rect{ x + m_railW, y + m_headH, width - m_railW, std::max(room, rowHeight() * 3.0f) };
    m_scroll = scroll;
    m_clip = m_view;
    m_x = m_view.x; m_w = m_view.w;
    m_cursorY = m_view.y + pad * 0.5f - (scroll ? std::floor(*scroll) : 0.0f);
    if (inside(Rect{ x, y, width, (float)m_screenH })) m_overPanel = true;
    return !(overClose && m_in.mouseClicked);
}

void DevUI::endWindow() {
    const float s = m_scale, pad = m_style.pad;
    const float x = m_view.x - m_railW, y = m_view.y - m_headH, w = m_view.w + m_railW;
    const float at = m_scroll ? std::floor(*m_scroll) : 0.0f;
    const float content = m_cursorY + at - m_view.y - m_style.gap + pad;
    const float viewH = std::min(std::max(content, m_railBottom - m_view.y), m_view.h);
    m_scrollRange = std::max(0.0f, content - m_view.h);
    m_scrolls = m_scrollRange > 0.5f;

    if (m_scroll) {
        float v = *m_scroll;
        if (m_reveal && m_revealBottom > m_view.y + m_view.h) v += m_revealBottom - (m_view.y + m_view.h) + pad;
        if (m_reveal && m_revealTop < m_view.y)               v -= m_view.y - m_revealTop + pad;
        if (m_scrolls && inside(m_view) && m_in.wheel != 0.0f && !m_in.navFast)
            v -= m_in.wheel * rowHeight() * 3.0f;
        if (m_scrolls) {
            const float trackH = m_view.h - pad;
            const float thumbH = std::max(trackH * m_view.h / content, 28.0f * s);
            const float ty = m_view.y + pad * 0.5f + (trackH - thumbH) * saturate(at / m_scrollRange);
            const float tw = 4.0f * s;
            const Rect thumb{ m_view.x + m_view.w - tw - 3.0f * s, ty, tw, thumbH };
            const Rect grab{ thumb.x - 4.0f * s, ty, tw + 7.0f * s, thumbH };
            const bool over = hit(grab) && m_active < 0;
            if (over && m_in.mouseClicked) { m_scrollDrag = true; m_scrollGrab = m_in.mouseY - ty; }
            if (m_scrollDrag && trackH > thumbH)
                v = (m_in.mouseY - m_scrollGrab - m_view.y - pad * 0.5f) / (trackH - thumbH) * m_scrollRange;
            shape(thumb, tw * 0.5f, fade(m_style.titleText, over || m_scrollDrag ? 0.55f : 0.22f));
        }
        *m_scroll = clampf(v, 0.0f, m_scrollRange);
    }

    m_clip = Rect{ 0.0f, 0.0f, (float)m_screenW, (float)m_screenH };
    const Rect r{ x, y, w, m_headH + viewH };
    const float rad = m_style.cardRadius * 1.3f, hair = std::max(1.0f, std::floor(s));
    writeShape(m_panelBgVert, Rect{ r.x, r.y + 8.0f * s, r.w, r.h }, rad, 0.0f, 36.0f * s,
               UiColor(0, 0, 0, 0.45f), m_clip);
    writeShape(m_panelBgVert + 6, r, rad, 0.0f, 0.0f, m_style.panelBg, m_clip);
    writeShape(m_panelBgVert + 12, r, rad, 0.0f, 0.0f, m_style.railBg, Rect{ r.x, r.y, m_railW, r.h });
    writeShape(m_panelBgVert + 18, r, rad, hair, 0.0f, m_style.panelEdge, m_clip);
    writeShape(m_panelBgVert + 24, Rect{ m_view.x, m_view.y - hair, m_view.w, hair }, 0.0f, 0.0f, 0.0f,
               m_style.panelEdge, m_clip);
    if (m_overPanel && m_in.mouseY >= r.y + r.h) m_overPanel = false;
    m_view.h = viewH;
    m_inPanel = m_inWindow = false;
    m_scroll = nullptr;
    m_cursorY = r.y + r.h;
}

void DevUI::beginCard(const wchar_t* title, wchar_t icon) {
    m_statCol = 0;
    m_cardTop = m_cursorY;
    m_cardVert = reserveShape();
    m_inCard = true;
    m_inset = 12.0f * m_scale;
    m_cursorY += 8.0f * m_scale;
    if (!title) return;
    const Rect r = nextRow();
    float x = r.x;
    if (icon) {
        const float iw = 18.0f * m_scale;
        drawIcon(Rect{ x, r.y, iw, r.h }, icon, m_style.textDim);
        x += iw + 8.0f * m_scale;
    }
    drawText(UiFont::Strong, x, r.y + (r.h - m_cellH) * 0.5f, title, m_style.titleText);
    m_labelRight = x + textWidth(UiFont::Strong, title);
    m_hintRight = r.x + r.w;
}

void DevUI::endCard() {
    if (!m_inCard) return;
    m_cursorY += 8.0f * m_scale - m_style.gap;
    writeShape(m_cardVert, Rect{ m_x + m_style.pad, m_cardTop, m_w - m_style.pad * 2.0f, m_cursorY - m_cardTop },
               m_style.cardRadius, 0.0f, 0.0f, m_style.card, m_clip);
    m_cursorY += 8.0f * m_scale;
    m_inCard = false;
    m_inset = 0.0f;
    m_statCol = 0;
}

bool DevUI::section(const wchar_t* title, bool* open) {
    Rect r = nextRow();
    Interaction it = beginWidget(r);
    if (it.focused && (m_in.navActivate || m_in.navLeft || m_in.navRight)) it.clicked = true;
    if (it.clicked && open) *open = !*open;

    const bool on = open ? *open : true;
    const float iw = 18.0f * m_scale;
    drawIcon(Rect{ r.x, r.y, iw, r.h }, on ? uiicon::Down : uiicon::Right, m_style.textDim);
    drawText(UiFont::Strong, r.x + iw + 6.0f * m_scale, r.y + (r.h - m_cellH) * 0.5f, title, m_style.titleText);
    return on;
}

bool DevUI::tabs(const wchar_t* const* labels, int count, int* current) {
    if (count <= 0 || !current) return false;
    const Rect row = nextRow();
    bool changed = false;
    shape(row, m_style.radius, m_style.slot);
    const float w = row.w / (float)count, in = 2.0f * m_scale;
    for (int i = 0; i < count; ++i) {
        const Rect r{ row.x + w * (float)i, row.y, w, row.h };
        const Interaction it = beginWidget(r, false);
        if ((it.clicked || (it.focused && m_in.navActivate)) && *current != i) { *current = i; changed = true; }
        const bool on = (*current == i);
        const Rect plate{ r.x + in, r.y + in, r.w - in * 2.0f, r.h - in * 2.0f };
        const float t = glide(labels[i], 2 + i, on ? 1.0f : 0.0f);
        shape(plate, m_style.radius - in, fade(UiColor(1, 1, 1, 0.16f), t));
        if (it.hovered && !on) shape(plate, m_style.radius - in, m_style.rowHover);
        if (it.focused && m_keyboard) shape(plate, m_style.radius - in, m_style.accent, std::max(1.0f, m_scale));
        drawText(r.x + (r.w - textWidth(labels[i])) * 0.5f, r.y + (r.h - m_cellH) * 0.5f, labels[i],
                 blend(m_style.textDim, m_style.titleText, t));
    }
    m_cursorY += m_style.pad * 0.3f;
    return changed;
}

void DevUI::plot(const wchar_t* name, const wchar_t* valueText,
                 const float* values, int count, int head,
                 float mn, float mx, float reference, float rows) {
    const Rect top = nextRow();
    drawLabel(top, name, m_style.textDim);
    if (valueText)
        drawText(UiFont::Strong, top.x + top.w - textWidth(UiFont::Strong, valueText),
                 top.y + (top.h - m_cellH) * 0.5f, valueText, m_style.titleText);

    const Rect r = nextRow(rows);
    shape(r, m_style.radius, UiColor(0, 0, 0, 0.28f));
    if (values && count > 0 && mx > mn) {
        const float in = 6.0f * m_scale;
        const Rect g{ r.x + in, r.y + in, r.w - in * 2.0f, r.h - in * 2.0f };
        const float colW = g.w / (float)count;
        for (int i = 0; i < count; ++i) {
            // Oldest on the left: the ring is unrolled from just past the head.
            const float v = values[(head + i) % count];
            const float h = std::max(g.h * saturate((v - mn) / (mx - mn)), v > mn ? 1.0f : 0.0f);
            // Three answers, not one: inside the budget, over it, and off the
            // scale - the frame that spiked is the one worth finding.
            const UiColor c = v > mx ? m_style.warn
                            : (reference > mn && v > reference * 1.05f) ? m_style.accent
                            : fade(m_style.text, 0.45f);
            shape(Rect{ g.x + colW * (float)i, g.y + g.h - h, std::max(1.0f, colW - 1.0f), h }, m_scale, c);
        }
        if (reference > mn && reference < mx) {
            const float y = g.y + g.h * (1.0f - (reference - mn) / (mx - mn));
            quad(Rect{ g.x, std::floor(y), g.w, 1.0f }, fade(m_style.titleText, 0.45f));
        }
    }
}

void DevUI::keyHint(const wchar_t* key) {
    if (!key || !*key) return;
    const Rect& r = m_lastRow;
    const float s = m_scale;
    const float w = textWidth(UiFont::Small, key) + 10.0f * s;
    const float sh = m_face[(int)UiFont::Small].height, h = sh + 2.0f * s;
    const float x = m_labelRight + 8.0f * s;
    // A hint is an affordance, not data: with no room between the caption and
    // the control it is dropped rather than printed across either.
    if (x + w > m_hintRight) return;
    const Rect chip{ std::floor(x), std::floor(r.y + (r.h - h) * 0.5f), w, h };
    shape(chip, 4.0f * s, m_style.sectionBg);
    drawText(UiFont::Small, chip.x + 5.0f * s, chip.y + s, key, m_style.textDim);
}

void DevUI::separator() {
    const Rect r = nextRow(0.35f);
    quad(Rect{ r.x, std::floor(r.y + r.h * 0.5f), r.w, 1.0f }, m_style.panelEdge);
}

void DevUI::label(const wchar_t* text, bool dim) {
    const Rect r = nextRow();
    drawLabel(r, text, dim ? m_style.textDim : m_style.text);
}

void DevUI::value(const wchar_t* name, const wchar_t* text) {
    const Rect r = nextRow();
    drawLabel(r, name, m_style.textDim);
    drawTextRight(r.x + r.w, r.y + (r.h - m_cellH) * 0.5f, text, m_style.value);
}

void DevUI::valuef(const wchar_t* name, const wchar_t* fmt, ...) {
    wchar_t buf[256];
    va_list ap; va_start(ap, fmt);
    _vsnwprintf_s(buf, _TRUNCATE, fmt, ap);
    va_end(ap);
    value(name, buf);
}

void DevUI::stat(const wchar_t* name, const wchar_t* fmt, ...) {
    wchar_t buf[256];
    va_list ap; va_start(ap, fmt);
    _vsnwprintf_s(buf, _TRUNCATE, fmt, ap);
    va_end(ap);

    const float sh = m_face[(int)UiFont::Small].height;
    if (m_statCol == 0) { m_statRow = nextRowPx(sh + m_cellH + 8.0f * m_scale); m_statCol = 1; }
    else                m_statCol = 0;
    Rect r = m_statRow;
    r.w = (r.w - m_style.pad) * 0.5f;
    if (m_statCol == 0) r.x += r.w + m_style.pad;
    m_lastRow = r;
    drawText(UiFont::Small, r.x, r.y + 3.0f * m_scale, name, m_style.textDim);
    drawText(UiFont::Strong, r.x, r.y + 3.0f * m_scale + sh, buf, m_style.titleText);
}

void DevUI::meter(const wchar_t* name, float t, const wchar_t* fmt, ...) {
    wchar_t buf[256];
    va_list ap; va_start(ap, fmt);
    _vsnwprintf_s(buf, _TRUNCATE, fmt, ap);
    va_end(ap);

    const float bar = 3.0f * m_scale;
    const Rect r = nextRowPx(rowHeight() + bar);
    const Rect line{ r.x, r.y, r.w, rowHeight() };
    drawLabel(line, name, m_style.textDim);
    drawTextRight(r.x + r.w, line.y + (line.h - m_cellH) * 0.5f, buf, m_style.value);
    const Rect slot{ r.x, r.y + r.h - bar - 2.0f * m_scale, r.w, bar };
    shape(slot, bar * 0.5f, m_style.slot);
    if (t > 0.002f) shape(Rect{ slot.x, slot.y, std::max(slot.w * saturate(t), bar), bar }, bar * 0.5f, m_style.fill);
}

// ------------------------------------------------------------- widgets ------
bool DevUI::checkbox(const wchar_t* text, bool* v) {
    const Rect r = nextRow();
    const Interaction it = beginWidget(r);
    bool changed = false;
    if (it.clicked || (it.focused && (m_in.navActivate || m_in.navLeft || m_in.navRight))) {
        *v = !*v;
        changed = true;
    }
    const float h = std::floor(18.0f * m_scale), w = std::floor(32.0f * m_scale), in = 3.0f * m_scale;
    const Rect b{ r.x + r.w - w, std::floor(r.y + (r.h - h) * 0.5f), w, h };
    const float t = glide(text, 0, *v ? 1.0f : 0.0f, 18.0f);
    shape(b, h * 0.5f, blend(m_style.slot, m_style.accent, t));
    const float d = h - in * 2.0f;
    shape(Rect{ b.x + in + (w - in * 2.0f - d) * t, b.y + in, d, d }, d * 0.5f,
          blend(m_style.textDim, m_style.onAccent, t));
    drawLabel(r, text, m_style.text);
    m_hintRight = b.x - 6.0f * m_scale;
    return changed;
}

bool DevUI::slider(const wchar_t* text, float* v, float mn, float mx,
                   const wchar_t* fmt, float step, const wchar_t* valueText) {
    const Rect r = nextRow();
    const Interaction it = beginWidget(r);
    const float s = m_scale, knob = 7.0f * s;

    // The number has a column of its own, as wide as the widest it can be, so
    // the groove does not change length under the hand that is dragging it.
    wchar_t buf[64];
    float valueW = 44.0f * s;
    if (valueText) valueW = std::max(valueW, std::ceil(textWidth(valueText) / (24.0f * s)) * 24.0f * s);
    else {
        _snwprintf_s(buf, _TRUNCATE, fmt, mn); valueW = std::max(valueW, textWidth(buf));
        _snwprintf_s(buf, _TRUNCATE, fmt, mx); valueW = std::max(valueW, textWidth(buf));
    }
    const float split = r.x + r.w * m_style.valueSplit;
    const Rect track{ split + knob, r.y, std::max(r.x + r.w - valueW - 12.0f * s - knob - split - knob, 8.0f), r.h };
    m_lastTrack = track;

    bool changed = false;
    // Grabbing the groove anywhere jumps to that value and starts a drag; the
    // drag then keeps tracking even when the mouse wanders off the row.
    if (it.clicked && m_in.mouseX >= track.x - knob * 1.5f && m_in.mouseX <= track.x + track.w + knob * 1.5f)
        m_active = it.id;
    const bool held = m_active == it.id && m_in.mouseDown;
    if (held) {
        const float t = saturate((m_in.mouseX - track.x) / track.w);
        float nv = mn + t * (mx - mn);
        if (step > 0.0f) nv = mn + std::round((nv - mn) / step) * step;
        nv = clampf(nv, mn, mx);
        if (nv != *v) { *v = nv; changed = true; }
    }
    const float wheel = wheelFor(it);
    if (wheel != 0.0f) {
        const float d = step > 0.0f ? step : (mx - mn) / 40.0f;
        *v = clampf(*v + wheel * d, mn, mx);
        changed = true;
    }
    changed |= focusStep(it, v, mn, mx, step);

    const float t = saturate(invlerp(mn, mx, *v));
    const float cy = std::floor(r.y + r.h * 0.5f), th = 4.0f * s, kx = track.x + track.w * t;
    shape(Rect{ track.x, cy - th * 0.5f, track.w, th }, th * 0.5f, m_style.slot);
    // A range that crosses zero fills from zero: the bar then shows which way
    // and how far, and a neutral setting shows no bar at all.
    const float from = (mn < 0.0f && mx > 0.0f) ? track.x + track.w * (-mn / (mx - mn)) : track.x;
    shape(Rect{ std::min(from, kx), cy - th * 0.5f, std::fabs(kx - from), th }, th * 0.5f, m_style.fill);
    const float grow = glide(text, 3, (it.hovered || held) ? 1.0f : 0.0f);
    if (grow > 0.0f) {
        const float R = knob + 4.0f * s * grow;
        shape(Rect{ kx - R, cy - R, R * 2.0f, R * 2.0f }, R, fade(m_style.accent, 0.22f * grow));
    }
    shape(Rect{ kx - knob, cy - knob, knob * 2.0f, knob * 2.0f }, knob, m_style.titleText);

    if (!valueText) _snwprintf_s(buf, _TRUNCATE, fmt, *v);
    drawLabel(r, text, m_style.text);
    drawTextRight(r.x + r.w, r.y + (r.h - m_cellH) * 0.5f, valueText ? valueText : buf, m_style.value);
    return changed;
}

bool DevUI::sliderInt(const wchar_t* text, int* v, int mn, int mx) {
    float f = (float)*v;
    const bool changed = slider(text, &f, (float)mn, (float)mx, L"%.0f", 1.0f);
    if (changed) *v = (int)std::lround(f);
    return changed;
}

bool DevUI::option(const wchar_t* text, int* v, const wchar_t* const* names, int count) {
    const Rect r = nextRow();
    const Interaction it = beginWidget(r);
    if (count <= 0) return false;

    const float split = r.x + r.w * m_style.valueSplit, aw = std::max(m_advance * 2.0f, 24.0f * m_scale);
    const float in = 2.0f * m_scale;
    const Rect box  { split, r.y + in, r.x + r.w - split, r.h - in * 2.0f };
    const Rect left { split, r.y, aw, r.h };
    const Rect right{ r.x + r.w - aw, r.y, aw, r.h };

    int d = 0;
    if (it.clicked) d = hit(left) ? -1 : +1;      // the middle steps forward too
    if (it.focused) {
        if (m_in.navLeft)  d = -1;
        if (m_in.navRight || m_in.navActivate) d = +1;
    }
    const float wheel = wheelFor(it);
    if (wheel != 0.0f) d = wheel > 0.0f ? +1 : -1;

    bool changed = false;
    if (d != 0) { *v = ((*v + d) % count + count) % count; changed = true; }

    drawLabel(r, text, m_style.text);
    shape(box, m_style.radius - in, m_style.slot);
    drawIcon(left,  uiicon::Left,  it.hovered && hit(left)  ? m_style.titleText : m_style.textDim);
    drawIcon(right, uiicon::Right, it.hovered && !hit(left) ? m_style.titleText : m_style.textDim);
    const wchar_t* name = (*v >= 0 && *v < count && names) ? names[*v] : L"?";
    drawText(box.x + (box.w - textWidth(name)) * 0.5f, r.y + (r.h - m_cellH) * 0.5f, name, m_style.value);
    return changed;
}

void DevUI::plainButton(const Rect& r, const wchar_t* text, const Interaction& it, bool pressed) {
    shape(r, m_style.radius, pressed ? m_style.accent : m_style.slot);
    if (it.hovered && !pressed) shape(r, m_style.radius, m_style.rowHover);
    if (it.focused && m_keyboard) shape(r, m_style.radius, m_style.accent, std::max(1.0f, m_scale));
    drawText(r.x + (r.w - textWidth(text)) * 0.5f, r.y + (r.h - m_cellH) * 0.5f, text,
             pressed ? m_style.onAccent : m_style.text);
}

bool DevUI::button(const wchar_t* text) {
    return buttons(&text, 1) == 0;
}

int DevUI::buttons(const wchar_t* const* labels, int count) {
    if (count <= 0) return -1;
    const float in = 2.0f * m_scale;
    const Rect row = nextRowPx(rowHeight() + in * 2.0f);
    const float gap = 6.0f * m_scale, w = (row.w - gap * (float)(count - 1)) / (float)count;
    int hitIndex = -1;
    for (int i = 0; i < count; ++i) {
        const Rect r{ row.x + (w + gap) * (float)i, row.y + in, w, row.h - in * 2.0f };
        const Interaction it = beginWidget(r, false);
        const bool pressed = it.clicked || (it.focused && m_in.navActivate);
        plainButton(r, labels[i], it, pressed);
        if (pressed) hitIndex = i;
    }
    return hitIndex;
}

bool DevUI::keyRow(const wchar_t* text, const wchar_t* key, bool waiting, bool moved) {
    const float in = 2.0f * m_scale;
    const Rect row = nextRowPx(rowHeight() + in * 2.0f);
    const Interaction it = beginWidget(row);
    const bool pressed = it.clicked || (it.focused && m_in.navActivate);
    drawLabel(row, text, m_style.text);
    const float w = std::max(textWidth(key) + 20.0f * m_scale, 44.0f * m_scale);
    const Rect cap{ row.x + row.w - w, row.y + in, w, row.h - in * 2.0f };
    shape(cap, m_style.radius, waiting ? m_style.accent : m_style.slot);
    drawText(cap.x + (w - textWidth(key)) * 0.5f, cap.y + (cap.h - m_cellH) * 0.5f, key,
             waiting ? m_style.onAccent : moved ? m_style.accent : m_style.text);
    return pressed;
}

bool DevUI::choice(int* v, const wchar_t* const* names, int count, int columns) {
    if (!v || count <= 0 || columns <= 0) return false;
    const float gap = 6.0f * m_scale, in = 2.0f * m_scale;
    bool changed = false;
    const int rows = (count + columns - 1) / columns;
    for (int y = 0; y < rows; ++y) {
        const Rect row = nextRowPx(rowHeight() + in * 2.0f);
        const float w = (row.w - gap * (float)(columns - 1)) / (float)columns;
        for (int x = 0; x < columns; ++x) {
            const int i = y * columns + x;
            if (i >= count) break;
            const Rect r{ row.x + (w + gap) * (float)x, row.y + in, w, row.h - in * 2.0f };
            const Interaction it = beginWidget(r, false);
            // Picking the lit one again still counts: a preset that has been
            // tuned away from is put back by pressing it.
            if (it.clicked || (it.focused && m_in.navActivate)) { *v = i; changed = true; }
            plainButton(r, names[i], it, *v == i);
        }
    }
    return changed;
}

// -------------------------------------------------------- free drawing ------
void DevUI::fillRect(float x, float y, float w, float h, const UiColor& c) {
    quad(Rect{ x, y, w, h }, tint(c));
}
void DevUI::fillRound(float x, float y, float w, float h, float radius, const UiColor& c) {
    shape(Rect{ x, y, w, h }, radius, tint(c));
}
void DevUI::strokeRect(float x, float y, float w, float h, const UiColor& c, float t) {
    shape(Rect{ x, y, w, h }, 0.0f, tint(c), t);
}
void DevUI::strokeRound(float x, float y, float w, float h, float radius, const UiColor& c, float t) {
    shape(Rect{ x, y, w, h }, radius, tint(c), t);
}

// A box turned to lie along the line. The quad is a pixel wider than the box,
// which is the room its smooth edge needs.
void DevUI::line2(float x0, float y0, float x1, float y1, const UiColor& colour, float t) {
    const UiColor c = tint(colour);
    const float dx = x1 - x0, dy = y1 - y0;
    const float len = std::sqrt(dx * dx + dy * dy);
    if (len < 0.25f || t <= 0.0f || c.a <= 0.0f) return;
    const float ux = dx / len, uy = dy / len;
    const float cx = (x0 + x1) * 0.5f, cy = (y0 + y1) * 0.5f;
    // Half a pixel past each end, so two segments that meet have no notch.
    const float hw = len * 0.5f + 0.5f, hh = t * 0.5f, gw = hw + 1.0f, gh = hh + 1.0f;
    if (m_framed) {
        const float qx[4] = { -gw, gw, gw, -gw }, qy[4] = { -gh, -gh, gh, gh };
        UIVertex v[4];
        for (int i = 0; i < 4; ++i)
            v[i] = UIVertex{ cx + ux * qx[i] - uy * qy[i], cy + uy * qx[i] + ux * qy[i], 0.0f, 0.0f,
                             c.r, c.g, c.b, c.a, qx[i], qy[i], hw, hh, 0.0f, 0.0f, 0.0f, 0.0f };
        framed(v, 4);
        return;
    }
    const float sx[6] = { -gw, gw, -gw, gw, gw, -gw }, sy[6] = { -gh, -gh, gh, -gh, gh, gh };
    for (int i = 0; i < 6; ++i)
        m_verts.push_back(UIVertex{ cx + ux * sx[i] - uy * sy[i], cy + uy * sx[i] + ux * sy[i], 0.0f, 0.0f,
                                    c.r, c.g, c.b, c.a, sx[i], sy[i], hw, hh, 0.0f, 0.0f, 0.0f, 0.0f });
}

void DevUI::textAt(float x, float y, const wchar_t* s, const UiColor& c) { drawText(x, y, s, tint(c)); }
void DevUI::textAt(UiFont f, float x, float y, const wchar_t* s, const UiColor& c) { drawText(f, x, y, s, tint(c)); }
void DevUI::textRight(float right, float y, const wchar_t* s, const UiColor& c) { drawTextRight(right, y, s, tint(c)); }
float DevUI::measureText(const wchar_t* s) const { return textWidth(s); }
float DevUI::measureText(UiFont f, const wchar_t* s) const { return textWidth(f, s); }

// ------------------------------------------ the parts of the game's screens ----
float DevUI::wide(UiFont f, const wchar_t* s) const {
    if (!s) return 0.0f;
    const Face& face = m_face[(int)f];
    float w = 0.0f;
    for (const wchar_t* p = s; *p; ++p) {
        int gi = glyphIndex(f, *p);
        if (gi < 0) gi = glyphIndex(f, L'?');
        if (gi >= 0 && gi < (int)face.glyphs.size()) w += face.glyphs[(size_t)gi].advance;
    }
    return w * m_shrink;
}

void DevUI::put(UiFont f, float x, float y, const wchar_t* s, const UiColor& colour, float edge) {
    if (!s || colour.a <= 0.0f) return;
    const UiColor c = tint(colour);
    const Face& face = m_face[(int)f];
    const float k = m_shrink, rim = m_edge * k;
    x = std::floor(x + 0.5f); y = std::floor(y + 0.5f);
    // The edges first, all of them: one letter's must not lie on the letter before it.
    for (int pass = edge > 0.0f && m_edge > 0.0f && hasEdge(f) ? 0 : 1; pass < 2; ++pass) {
        float at = x;
        for (const wchar_t* p = s; *p; ++p) {
            int gi = glyphIndex(f, *p);
            if (gi < 0) gi = glyphIndex(f, L'?');
            if (gi < 0 || gi >= (int)face.glyphs.size()) continue;
            const Glyph& g = face.glyphs[(size_t)gi];
            if (*p != L' ') {
                if (pass == 1) glyphQuad(Rect{ at + g.off * k, y, g.w * k, face.height * k }, g, c);
                else {
                    Glyph e = g;
                    e.u0 = g.su0; e.v0 = g.sv0; e.u1 = g.su1; e.v1 = g.sv1;
                    glyphQuad(Rect{ at + g.off * k - rim, y - rim, g.w * k + 2.0f * rim, face.height * k + 2.0f * rim }, e,
                              UiColor(0.0f, 0.0f, 0.0f, edge * c.a));
                }
            }
            at += g.advance * k;
        }
    }
}

void DevUI::fillFade(float x, float y, float w, float h, const UiColor& a, const UiColor& b, bool down, float radius) {
    if (w <= 0.0f || h <= 0.0f || (a.a <= 0.0f && b.a <= 0.0f)) return;
    const size_t first = reserveShape();
    const UiColor from = tint(a), to = tint(b);
    writeShape(first, Rect{ x, y, w, h }, radius, 0.0f, 0.0f, UiColor(1, 1, 1, 1), m_clip);
    for (size_t i = first; i < first + 6; ++i) {
        UIVertex& v = m_verts[i];
        if (v.a <= 0.0f) return;             // cut away
        const float t = saturate(down ? (v.y - y) / h : (v.x - x) / w);
        const UiColor c = blend(from, to, t);
        v.r = c.r; v.g = c.g; v.b = c.b; v.a = c.a;
    }
}

void DevUI::fillSoft(float x, float y, float w, float h, float radius, float soft, const UiColor& c) {
    shape(Rect{ x, y, w, h }, radius, tint(c), 0.0f, soft);
}

void DevUI::glass(float x, float y, float w, float h, float radius, const UiColor& colour, float show) {
    if (w <= 0.0f || h <= 0.0f || show <= 0.0f) return;
    UiColor c = tint(colour);
    const float cover = m_contrast ? std::max(c.a, 0.94f) : clampf(c.a, 0.01f, 1.0f);
    c.a = saturate(show);
    const size_t first = reserveShape();
    writeShape(first, Rect{ x, y, w, h }, radius, 0.0f, 0.0f, c, m_clip);
    for (size_t i = first; i < first + 6; ++i) m_verts[i].glass = cover;
    m_glass = true;
}

void DevUI::clipTo(float x, float y, float w, float h) {
    const float x1 = std::min(x + w, (float)m_screenW), y1 = std::min(y + h, (float)m_screenH);
    x = std::max(x, 0.0f); y = std::max(y, 0.0f);
    m_clip = Rect{ x, y, std::max(x1 - x, 0.0f), std::max(y1 - y, 0.0f) };
}
void DevUI::frameTo(float x, float y, float w, float h, float radius) {
    m_framed = true;
    m_frame = Rect{ x, y, w, h };
    m_frameR = std::min(radius, 0.5f * std::min(w, h));
}

void DevUI::tri(float x0, float y0, float x1, float y1, float x2, float y2, const UiColor& colour) {
    const UiColor c = tint(colour);
    const float xs[3] = { x0, x1, x2 }, ys[3] = { y0, y1, y2 };
    UIVertex v[3];
    // Far inside a box: covered everywhere. Its smooth edge is a line2 along each side.
    for (int i = 0; i < 3; ++i) v[i] = UIVertex{ xs[i], ys[i], 0.0f, 0.0f, c.r, c.g, c.b, c.a, 0.0f, 0.0f, 64.0f, 64.0f, 0.0f, 0.0f, 0.0f, 0.0f };
    if (m_framed) { framed(v, 3); return; }
    m_verts.insert(m_verts.end(), v, v + 3);
    m_verts.insert(m_verts.end(), 3, v[0]);
}

void DevUI::framed(UIVertex* v, int n) {
    const float x0 = m_frame.x, y0 = m_frame.y, x1 = x0 + m_frame.w, y1 = y0 + m_frame.h, r = m_frameR;
    float lx = v[0].x, hx = lx, ly = v[0].y, hy = ly;
    for (int i = 1; i < n; ++i) { lx = std::min(lx, v[i].x); hx = std::max(hx, v[i].x); ly = std::min(ly, v[i].y); hy = std::max(hy, v[i].y); }
    if (hx <= x0 || lx >= x1 || hy <= y0 || ly >= y1) return;
    UIVertex a[40], b[40];
    std::copy(v, v + n, a);
    // Keeps what is on the near side of nx*x + ny*y = d; everything a vertex carries goes along.
    auto cut = [&](float nx, float ny, float d) {
        int m = 0;
        for (int i = 0; i < n; ++i) {
            const UIVertex &p = a[i], &q = a[(i + 1) % n];
            const float dp = nx * p.x + ny * p.y - d, dq = nx * q.x + ny * q.y - d;
            if (dp <= 0.0f) b[m++] = p;
            if ((dp < 0.0f && dq > 0.0f) || (dp > 0.0f && dq < 0.0f)) {
                const float t = dp / (dp - dq);
                UIVertex o = p;
                o.x += (q.x - p.x) * t; o.y += (q.y - p.y) * t; o.lx += (q.lx - p.lx) * t; o.ly += (q.ly - p.ly) * t;
                b[m++] = o;
            }
        }
        n = m;
        std::copy(b, b + n, a);
    };
    if (lx < x0) cut(-1.0f, 0.0f, -x0);
    if (hx > x1) cut(1.0f, 0.0f, x1);
    if (ly < y0) cut(0.0f, -1.0f, -y0);
    if (hy > y1) cut(0.0f, 1.0f, y1);
    // The corners: five straight cuts each, half a pixel off the circle at most.
    for (int k = 0; k < 4 && r > 0.5f; ++k) {
        const float sx = k & 1 ? 1.0f : -1.0f, sy = k & 2 ? 1.0f : -1.0f;
        if ((sx > 0 ? hx < x1 - r : lx > x0 + r) || (sy > 0 ? hy < y1 - r : ly > y0 + r)) continue;
        const float ox = sx > 0 ? x1 - r : x0 + r, oy = sy > 0 ? y1 - r : y0 + r;
        for (int i = 0; i < 5; ++i) {
            const float t = (0.1f + 0.2f * (float)i) * 1.5707963f, nx = sx * std::cos(t), ny = sy * std::sin(t);
            cut(nx, ny, nx * ox + ny * oy + r);
        }
    }
    for (int i = 1; i + 1 < n; ++i) { m_verts.push_back(a[0]); m_verts.push_back(a[i]); m_verts.push_back(a[i + 1]); }
    // Everything here is written in sixes, and read that way: an odd triangle gets an empty one.
    if (n > 2 && (n & 1)) m_verts.insert(m_verts.end(), 3, a[0]);
}

void DevUI::noClip() { m_clip = Rect{ 0.0f, 0.0f, (float)m_screenW, (float)m_screenH }; }

} // namespace pm
