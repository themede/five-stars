#include "DevUI.h"
#include "../core/Math.h"
#include <cstdarg>
#include <cstdio>
#include <cmath>
#include <cstring>

// The widgets are HANDED their format string - "%.1f m/s" belongs to the row,
// not to this file - so the checker that wants a literal at the call site has
// nothing to look at. The strings are all compiled in, none come from data.
#pragma warning(disable : 4774)

namespace pm {

// ---------------------------------------------------------------- glyphs ----
// The atlas holds exactly the code points the panel can print: ASCII, the two
// signs the readouts use, and the whole Cyrillic block. A code point outside
// this set draws as a box, which is visible rather than silent.
struct GlyphRange { wchar_t first, last; int base; };
static const GlyphRange kRanges[] = {
    { 0x0020, 0x007E,  0 },     // space .. ~            95
    { 0x00B0, 0x00B0, 95 },     // degree
    { 0x2022, 0x2022, 96 },     // bullet
    { 0x0401, 0x0401, 97 },     // YO
    { 0x0410, 0x0451, 98 },     // A .. yo               66
};
static const int kGlyphCount = 164;
static const int kAtlasCols  = 16;
static const int kAtlasRows  = (kGlyphCount + kAtlasCols - 1) / kAtlasCols;

static int glyphIndex(wchar_t c) {
    for (const GlyphRange& r : kRanges)
        if (c >= r.first && c <= r.last) return r.base + (int)(c - r.first);
    return -1;
}
static wchar_t glyphChar(int index) {
    for (const GlyphRange& r : kRanges)
        if (index >= r.base && index <= r.base + (int)(r.last - r.first))
            return (wchar_t)(r.first + (index - r.base));
    return L' ';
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
    m_cellW = cellW; m_cellH = cellH; m_advance = cellW;
    m_atlasW = cellW * kAtlasCols;
    m_atlasH = cellH * kAtlasRows + 4.0f;
}

// The atlas is rasterised by GDI, once. A hand rolled bitmap font would be a
// table of magic numbers that only ever covers ASCII; this is a real hinted
// typeface at the display's own DPI, in about thirty lines, and it brings
// Cyrillic with it.
bool DevUI::createFont(float scale) {
    const int px = (int)(14.0f * scale + 0.5f);
    HFONT font = CreateFontW(-px, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                             ANTIALIASED_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");
    if (!font) { m_err = "dev ui font creation failed"; return false; }

    HDC dc = CreateCompatibleDC(nullptr);
    if (!dc) { DeleteObject(font); m_err = "dev ui dc failed"; return false; }
    HGDIOBJ oldFont = SelectObject(dc, font);

    TEXTMETRICW tm = {};
    GetTextMetricsW(dc, &tm);
    const int cw = (int)tm.tmMaxCharWidth;
    const int chh = (int)tm.tmHeight;
    m_cellW   = (float)cw;
    m_cellH   = (float)chh;
    m_advance = (float)(tm.tmAveCharWidth > 0 ? tm.tmAveCharWidth : cw);

    // Four spare rows at the bottom hold the solid block every rectangle
    // samples, which is what keeps the overlay to a single draw call.
    const int aw = cw * kAtlasCols;
    const int ah = chh * kAtlasRows + 4;

    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = aw;
    bi.bmiHeader.biHeight = -ah;              // top down
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HBITMAP bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!bmp || !bits) {
        SelectObject(dc, oldFont); DeleteDC(dc); DeleteObject(font);
        m_err = "dev ui font bitmap failed"; return false;
    }
    HGDIOBJ oldBmp = SelectObject(dc, bmp);

    PatBlt(dc, 0, 0, aw, ah, BLACKNESS);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(255, 255, 255));
    SetTextAlign(dc, TA_LEFT | TA_TOP);
    for (int i = 0; i < kGlyphCount; ++i) {
        wchar_t c = glyphChar(i);
        TextOutW(dc, (i % kAtlasCols) * cw, (i / kAtlasCols) * chh, &c, 1);
    }
    GdiFlush();

    // White on black, so any channel is the coverage. The solid block is
    // written straight into the spare rows.
    std::vector<uint8_t> cov((size_t)aw * (size_t)ah, 0);
    const uint8_t* src = (const uint8_t*)bits;
    for (int y = 0; y < ah; ++y) {
        const uint8_t* row = src + (size_t)y * (size_t)aw * 4;
        uint8_t* dst = cov.data() + (size_t)y * (size_t)aw;
        if (y >= chh * kAtlasRows) { std::memset(dst, 0xFF, (size_t)aw); continue; }
        for (int x = 0; x < aw; ++x) dst[x] = row[x * 4];   // B == G == R here
    }

    SelectObject(dc, oldBmp);
    SelectObject(dc, oldFont);
    DeleteObject(bmp);
    DeleteDC(dc);
    DeleteObject(font);

    m_atlasW = (float)aw; m_atlasH = (float)ah;
    m_whiteU = 2.0f / m_atlasW;
    m_whiteV = ((float)(chh * kAtlasRows) + 2.0f) / m_atlasH;

    return createFontTexture(cov.data(), aw, ah);
}

// ------------------------------------------------------------------- GPU ----
// Everything above is the CPU; these are the only functions that talk to the
// device.
#if PM_VULKAN

bool DevUI::init(gpu::Device* dev, gpu::Device* /*ctx*/,
                 const std::wstring& shaderDir, float scale) {
    m_dev = dev; m_shaderDir = shaderDir;

    if (scale <= 0.0f) scale = displayScale();
    m_scale = scale;
    m_style.pad     *= scale;
    m_style.gap     *= scale;
    m_style.rowPadY *= scale;

    if (!createFont(scale)) return false;
    if (!createStates()) return false;
    if (!reloadShaders()) return false;

    m_cb = m_dev->createConstantBuffer(16);
    if (!m_cb) { m_err = "dev ui constant buffer failed"; return false; }
    return true;
}

bool DevUI::reloadShaders() {
    if (!m_dev) return true;
    const gpu::VertexElement layout[] = {
        { "POSITION", 0, VK_FORMAT_R32G32_SFLOAT,        0 },
        { "TEXCOORD", 0, VK_FORMAT_R32G32_SFLOAT,        8 },
        { "COLOR",    0, VK_FORMAT_R32G32B32A32_SFLOAT, 16 },
    };
    GpuProgram p;
    if (!compileGpuProgram(m_dev, m_shaderDir + L"devui.hlsl", "VSMain", "PSMain",
                           layout, 3, p, m_err))
        return false;
    m_prog.release();
    m_prog = p;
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
    // rasterised: a filter here would only smear GDI's own antialiasing.
    gpu::SamplerDesc sd;
    sd.filter = VK_FILTER_NEAREST;
    sd.mip = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    sd.address = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    m_samp = m_dev->sampler(sd);
    if (!m_samp) { m_err = "dev ui sampler"; return false; }
    return true;
}

void DevUI::shutdown() {
    m_prog.release();
    if (m_cb)      { m_cb->release();      m_cb = nullptr; }
    if (m_fontTex) { m_fontTex->release(); m_fontTex = nullptr; }
    m_samp = nullptr;                    // the device's: it frees its own samplers
    m_dev = nullptr;
}

void DevUI::render(int width, int height) {
    if (!m_dev || m_verts.empty() || !m_prog.prog || !m_fontTex || !m_cb) return;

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
    m_dev->setSampler(0, m_samp);
    m_dev->draw((uint32_t)m_verts.size());

    m_dev->setTexture(0, nullptr);
}

#else

template <class T> static void safeRelease(T*& p) { if (p) { p->Release(); p = nullptr; } }

bool DevUI::init(ID3D11Device* dev, ID3D11DeviceContext* ctx,
                 const std::wstring& shaderDir, float scale) {
    m_dev = dev; m_ctx = ctx; m_shaderDir = shaderDir;

    if (scale <= 0.0f) scale = displayScale();
    m_scale = scale;
    m_style.pad     *= scale;
    m_style.gap     *= scale;
    m_style.rowPadY *= scale;

    if (!createFont(scale)) return false;
    if (!createStates()) return false;
    if (!reloadShaders()) return false;

    D3D11_BUFFER_DESC bd = {};
    bd.ByteWidth = 16;
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    if (FAILED(m_dev->CreateBuffer(&bd, nullptr, &m_cb))) {
        m_err = "dev ui constant buffer failed"; return false;
    }
    return true;
}

bool DevUI::reloadShaders() {
    if (!m_dev) return true;
    const D3D11_INPUT_ELEMENT_DESC layout[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT,       0,  0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,       0,  8, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR",    0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 16, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    };
    GpuProgram p;
    if (!compileGpuProgram(m_dev, m_shaderDir + L"devui.hlsl", "VSMain", "PSMain",
                           layout, 3, p, m_err))
        return false;
    m_prog.release();
    m_prog = p;
    return true;
}

bool DevUI::createFontTexture(const uint8_t* coverage, int width, int height) {
    D3D11_TEXTURE2D_DESC td = {};
    td.Width = (UINT)width; td.Height = (UINT)height;
    td.MipLevels = 1; td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_IMMUTABLE;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA sd = {};
    sd.pSysMem = coverage;
    sd.SysMemPitch = (UINT)width;
    if (FAILED(m_dev->CreateTexture2D(&td, &sd, &m_fontTex))) {
        m_err = "dev ui font texture failed"; return false;
    }
    if (FAILED(m_dev->CreateShaderResourceView(m_fontTex, nullptr, &m_fontSRV))) {
        m_err = "dev ui font srv failed"; return false;
    }
    return true;
}

bool DevUI::createStates() {
    D3D11_BLEND_DESC bd = {};
    bd.RenderTarget[0].BlendEnable = TRUE;
    bd.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    bd.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    bd.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    bd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    bd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
    bd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    if (FAILED(m_dev->CreateBlendState(&bd, &m_blend))) { m_err = "dev ui blend"; return false; }

    D3D11_DEPTH_STENCIL_DESC dsd = {};
    dsd.DepthEnable = FALSE;
    dsd.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    dsd.DepthFunc = D3D11_COMPARISON_ALWAYS;
    if (FAILED(m_dev->CreateDepthStencilState(&dsd, &m_noDepth))) { m_err = "dev ui ds"; return false; }

    D3D11_RASTERIZER_DESC rd = {};
    rd.FillMode = D3D11_FILL_SOLID;      // survives F2 wireframe
    rd.CullMode = D3D11_CULL_NONE;
    rd.DepthClipEnable = TRUE;
    if (FAILED(m_dev->CreateRasterizerState(&rd, &m_rs))) { m_err = "dev ui rs"; return false; }

    D3D11_SAMPLER_DESC sd = {};
    // Point, because the glyphs are drawn at exactly the size they were
    // rasterised: a filter here would only smear GDI's own antialiasing.
    sd.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    if (FAILED(m_dev->CreateSamplerState(&sd, &m_samp))) { m_err = "dev ui sampler"; return false; }
    return true;
}

void DevUI::shutdown() {
    m_prog.release();
    safeRelease(m_vb); safeRelease(m_cb);
    safeRelease(m_fontSRV); safeRelease(m_fontTex);
    safeRelease(m_blend); safeRelease(m_noDepth); safeRelease(m_rs); safeRelease(m_samp);
    m_dev = nullptr; m_ctx = nullptr;
}

void DevUI::render(int width, int height) {
    if (!m_dev || !m_ctx || m_verts.empty() || !m_prog.vs) return;

    const uint32_t need = (uint32_t)m_verts.size();
    if (need > m_vbCapacity) {
        safeRelease(m_vb);
        m_vbCapacity = ((need * 3 / 2) + 1023u) & ~1023u;
        D3D11_BUFFER_DESC bd = {};
        bd.ByteWidth = m_vbCapacity * (UINT)sizeof(UIVertex);
        bd.Usage = D3D11_USAGE_DYNAMIC;
        bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(m_dev->CreateBuffer(&bd, nullptr, &m_vb))) { m_vbCapacity = 0; return; }
    }
    D3D11_MAPPED_SUBRESOURCE ms;
    if (FAILED(m_ctx->Map(m_vb, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms))) return;
    std::memcpy(ms.pData, m_verts.data(), need * sizeof(UIVertex));
    m_ctx->Unmap(m_vb, 0);

    float cbData[4] = { (float)width, (float)height, 0.0f, 0.0f };
    if (SUCCEEDED(m_ctx->Map(m_cb, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms))) {
        std::memcpy(ms.pData, cbData, sizeof(cbData));
        m_ctx->Unmap(m_cb, 0);
    }

    D3D11_VIEWPORT vp = {};
    vp.Width = (float)width; vp.Height = (float)height; vp.MaxDepth = 1.0f;
    m_ctx->RSSetViewports(1, &vp);
    m_ctx->OMSetBlendState(m_blend, nullptr, 0xFFFFFFFF);
    m_ctx->OMSetDepthStencilState(m_noDepth, 0);
    m_ctx->RSSetState(m_rs);

    UINT stride = sizeof(UIVertex), offset = 0;
    m_ctx->IASetInputLayout(m_prog.il);
    m_ctx->IASetVertexBuffers(0, 1, &m_vb, &stride, &offset);
    m_ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    m_ctx->VSSetShader(m_prog.vs, nullptr, 0);
    m_ctx->PSSetShader(m_prog.ps, nullptr, 0);
    m_ctx->VSSetConstantBuffers(0, 1, &m_cb);
    m_ctx->PSSetShaderResources(0, 1, &m_fontSRV);
    m_ctx->PSSetSamplers(0, 1, &m_samp);
    m_ctx->Draw(need, 0);

    ID3D11ShaderResourceView* none = nullptr;
    m_ctx->PSSetShaderResources(0, 1, &none);
}

#endif

// ----------------------------------------------------------------- frame ----
void DevUI::begin(int screenW, int screenH, const DevUIInput& in) {
    m_screenW = screenW; m_screenH = screenH;
    m_in = in;
    m_verts.clear();
    m_widgetId = 0;
    m_overPanel = false;
    m_inPanel = false;
    if (!in.mouseDown) m_active = -1;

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
void DevUI::quadUV(const Rect& r, float u0, float v0, float u1, float v1, const UiColor& c) {
    if (r.w <= 0.0f || r.h <= 0.0f || c.a <= 0.0f) return;
    const float x0 = r.x, y0 = r.y, x1 = r.x + r.w, y1 = r.y + r.h;
    const UIVertex a{ x0, y0, u0, v0, c.r, c.g, c.b, c.a };
    const UIVertex b{ x1, y0, u1, v0, c.r, c.g, c.b, c.a };
    const UIVertex d{ x0, y1, u0, v1, c.r, c.g, c.b, c.a };
    const UIVertex e{ x1, y1, u1, v1, c.r, c.g, c.b, c.a };
    m_verts.push_back(a); m_verts.push_back(b); m_verts.push_back(d);
    m_verts.push_back(b); m_verts.push_back(e); m_verts.push_back(d);
}

void DevUI::quad(const Rect& r, const UiColor& c) {
    quadUV(r, m_whiteU, m_whiteV, m_whiteU, m_whiteV, c);
}

// A panel's own background cannot be sized until its last row has been laid
// out, so it is emitted first as a placeholder and its corners are written
// back here. Cheaper than laying the panel out twice, and it keeps the
// background underneath everything without a second draw call.
void DevUI::patchQuad(size_t first, const Rect& r) {
    if (first + 6 > m_verts.size()) return;
    const float x0 = r.x, y0 = r.y, x1 = r.x + r.w, y1 = r.y + r.h;
    const float xs[6] = { x0, x1, x0, x1, x1, x0 };
    const float ys[6] = { y0, y0, y1, y0, y1, y1 };
    for (int i = 0; i < 6; ++i) { m_verts[first + i].x = xs[i]; m_verts[first + i].y = ys[i]; }
}

void DevUI::frame(const Rect& r, const UiColor& c, float t) {
    quad(Rect{ r.x, r.y, r.w, t }, c);
    quad(Rect{ r.x, r.y + r.h - t, r.w, t }, c);
    quad(Rect{ r.x, r.y, t, r.h }, c);
    quad(Rect{ r.x + r.w - t, r.y, t, r.h }, c);
}

float DevUI::textWidth(const wchar_t* s) const {
    if (!s) return 0.0f;
    float n = 0.0f;
    for (const wchar_t* p = s; *p; ++p) n += 1.0f;
    return n * m_advance;
}

void DevUI::drawText(float x, float y, const wchar_t* s, const UiColor& c) {
    if (!s) return;
    x = std::floor(x); y = std::floor(y);
    for (const wchar_t* p = s; *p; ++p, x += m_advance) {
        if (*p == L' ') continue;
        int gi = glyphIndex(*p);
        if (gi < 0) gi = glyphIndex(L'?');
        const float u0 = (float)(gi % kAtlasCols) * m_cellW / m_atlasW;
        const float v0 = (float)(gi / kAtlasCols) * m_cellH / m_atlasH;
        quadUV(Rect{ x, y, m_cellW, m_cellH },
               u0, v0, u0 + m_cellW / m_atlasW, v0 + m_cellH / m_atlasH, c);
    }
}

void DevUI::drawTextRight(float right, float y, const wchar_t* s, const UiColor& c) {
    drawText(right - textWidth(s), y, s, c);
}

// Every row's left hand caption goes through here, and it remembers where the
// caption ended. That is the only thing standing between a key hint and the
// word it would otherwise be printed on top of.
void DevUI::drawLabel(const Rect& r, const wchar_t* s, const UiColor& c) {
    drawText(r.x, r.y + m_style.rowPadY, s, c);
    m_labelRight = r.x + textWidth(s);
}

// ------------------------------------------------------------- layout -------
DevUI::Rect DevUI::nextRow(float heightScale) {
    const float h = rowHeight() * heightScale;
    Rect r{ m_x + m_style.pad, m_cursorY, m_w - m_style.pad * 2.0f, h };
    m_cursorY += h + m_style.gap;
    m_lastRow = r;
    // Full, until a caption is drawn and says otherwise. A row with no left
    // hand caption - a row of buttons, a graph - has no free space in it, and
    // a key hint asked for after one is simply dropped.
    m_labelRight = r.x + r.w;
    return r;
}

bool DevUI::hit(const Rect& r) const {
    return m_in.mouseX >= r.x && m_in.mouseX < r.x + r.w &&
           m_in.mouseY >= r.y && m_in.mouseY < r.y + r.h;
}

DevUI::Interaction DevUI::beginWidget(const Rect& r) {
    Interaction it{ m_widgetId++, false, false, false };
    it.hovered = hit(r);
    it.focused = (m_focus == it.id);
    if (it.hovered && m_in.mouseClicked) { m_focus = it.id; it.focused = true; it.clicked = true; }
    if (it.focused)      quad(r, m_style.rowFocus);
    else if (it.hovered) quad(r, m_style.rowHover);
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

void DevUI::beginPanel(const wchar_t* title, float* px, float* py, float width) {
    const float titleH = rowHeight();
    float x = px ? *px : 0.0f, y = py ? *py : 0.0f;

    // The title bar is the drag handle. It is deliberately NOT a widget: it
    // must not take a place in the focus order, because nobody tabs to a
    // window's edge, and the row count is what the keyboard walks.
    const Rect titleRect{ x, y, width, titleH };
    if (!m_in.mouseDown) m_dragging = false;
    if (hit(titleRect) && m_in.mouseClicked) {
        m_dragging = true;
        m_dragDX = m_in.mouseX - x;
        m_dragDY = m_in.mouseY - y;
    }
    if (m_dragging && px && py) {
        // Always leave a grabbable strip on screen: a panel dragged off the
        // edge would be gone for good, since the handle went with it.
        const float keep = m_advance * 6.0f;
        x = clampf(m_in.mouseX - m_dragDX, keep - width, (float)m_screenW - keep);
        y = clampf(m_in.mouseY - m_dragDY, 0.0f, (float)m_screenH - titleH);
        *px = x; *py = y;
    }

    m_x = x; m_y = y; m_w = width;
    m_inPanel = true;

    // Background and the three edges that depend on the final height go in as
    // placeholders; endPanel() writes their corners.
    m_panelBgVert = m_verts.size();
    quad(Rect{ x, y, width, 1.0f }, m_style.panelBg);        // background
    quad(Rect{ x, y, 1.0f, 1.0f }, m_style.panelEdge);       // left edge
    quad(Rect{ x, y, 1.0f, 1.0f }, m_style.panelEdge);       // right edge
    quad(Rect{ x, y, 1.0f, 1.0f }, m_style.panelEdge);       // bottom edge

    // Drawn from x and y, which the drag above may have just moved; the hit
    // test used where the bar WAS, which is where the click landed.
    quad(Rect{ x, y, width, titleH }, m_dragging ? m_style.rowFocus : m_style.titleBg);
    quad(Rect{ x, y, width, 1.0f }, m_style.panelEdge);
    drawText(x + m_style.pad, y + m_style.rowPadY, title, m_style.titleText);

    m_cursorY = y + titleH + m_style.gap;
    if (m_in.mouseX >= x && m_in.mouseX < x + width && m_in.mouseY >= y) m_overPanel = true;
}

void DevUI::endPanel() {
    const float h = m_cursorY - m_y - m_style.gap + m_style.pad;
    patchQuad(m_panelBgVert + 0,  Rect{ m_x, m_y, m_w, h });
    patchQuad(m_panelBgVert + 6,  Rect{ m_x, m_y, 1.0f, h });
    patchQuad(m_panelBgVert + 12, Rect{ m_x + m_w - 1.0f, m_y, 1.0f, h });
    patchQuad(m_panelBgVert + 18, Rect{ m_x, m_y + h - 1.0f, m_w, 1.0f });
    // The cursor only counted as "over the panel" from the title down; now the
    // bottom is known, a click below the last row is not the panel's business.
    if (m_overPanel && m_in.mouseY >= m_y + h) m_overPanel = false;
    m_inPanel = false;
    m_cursorY = m_y + h;
}

bool DevUI::section(const wchar_t* title, bool* open) {
    Rect r = nextRow();
    Interaction it{ 0, false, false, false };
    it.id = m_widgetId++;
    it.hovered = hit(r);
    it.focused = (m_focus == it.id);
    if (it.hovered && m_in.mouseClicked) { m_focus = it.id; it.focused = true; it.clicked = true; }
    if (it.focused && (m_in.navActivate || m_in.navLeft || m_in.navRight)) it.clicked = true;
    if (it.clicked && open) *open = !*open;

    quad(r, it.focused ? m_style.rowFocus : (it.hovered ? m_style.rowHover : m_style.sectionBg));
    const bool on = open ? *open : true;
    drawText(r.x + m_style.pad * 0.5f, r.y + m_style.rowPadY, on ? L"-" : L"+", m_style.accent);
    drawText(r.x + m_style.pad * 0.5f + m_advance * 2.0f, r.y + m_style.rowPadY, title,
             m_style.titleText);
    return on;
}

bool DevUI::tabs(const wchar_t* const* labels, int count, int* current) {
    if (count <= 0 || !current) return false;
    Rect row = nextRow();
    bool changed = false;
    const float w = row.w / (float)count;
    for (int i = 0; i < count; ++i) {
        // The last one takes the rounding, so the strip ends exactly on the
        // panel edge instead of a pixel short of it.
        Rect r{ row.x + w * i, row.y, (i == count - 1) ? row.x + row.w - (row.x + w * i) : w,
                row.h };
        Interaction it = beginWidget(r);
        const bool on = (*current == i);
        if (it.clicked || (it.focused && m_in.navActivate)) {
            if (!on) { *current = i; changed = true; }
        }
        // The chosen tab is lit and has no bottom edge: it reads as the front
        // of the stack rather than as one more button that happens to be on.
        if (on) {
            quad(r, m_style.titleBg);
            quad(Rect{ r.x, r.y, r.w, 2.0f }, m_style.accent);
        } else if (!it.hovered && !it.focused) {
            quad(r, m_style.sectionBg);
        }
        const float tw = textWidth(labels[i]);
        drawText(r.x + (r.w - tw) * 0.5f, r.y + m_style.rowPadY, labels[i],
                 on ? m_style.titleText : m_style.textDim);
    }
    return changed;
}

void DevUI::plot(const wchar_t* name, const wchar_t* valueText,
                 const float* values, int count, int head,
                 float mn, float mx, float reference, float rows) {
    Rect r = nextRow(rows);
    quad(r, m_style.slot);
    if (values && count > 0 && mx > mn) {
        const float colW = std::max(1.0f, r.w / (float)count);
        for (int i = 0; i < count; ++i) {
            // Oldest on the left: the ring is unrolled from just past the head.
            const float v = values[(head + i) % count];
            const float t = saturate((v - mn) / (mx - mn));
            const float h = r.h * t;
            const float x = r.x + r.w * ((float)i / (float)count);
            // Anything over the top of the scale is worth seeing as over, not
            // as full: the bar that matters is the one that spiked.
            const UiColor c = (v > mx) ? m_style.warn : m_style.fill;
            quad(Rect{ x, r.y + r.h - h, colW, h }, c);
        }
    }
    if (reference > mn && reference < mx) {
        const float y = r.y + r.h * (1.0f - (reference - mn) / (mx - mn));
        quad(Rect{ r.x, y, r.w, 1.0f }, m_style.accent);
    }
    frame(r, m_style.panelEdge);
    drawText(r.x + m_style.pad * 0.5f, r.y + m_style.rowPadY * 0.5f, name, m_style.textDim);
    if (valueText)
        drawTextRight(r.x + r.w - m_style.pad * 0.5f, r.y + m_style.rowPadY * 0.5f,
                      valueText, m_style.titleText);
}

void DevUI::keyHint(const wchar_t* key) {
    if (!key || !*key) return;
    const Rect& r = m_lastRow;
    // At the right edge of the label column, where no widget draws: the value
    // side belongs to the value, and the label side is usually half empty.
    const float x = r.x + r.w * m_style.valueSplit - m_advance - textWidth(key);
    // Unless it is not, in which case the hint is dropped. It is an
    // affordance, not data: a caption with a key printed across it is worse
    // than no key at all, and the row it would land on is a row of buttons.
    if (x < m_labelRight + m_advance) return;
    drawText(x, r.y + m_style.rowPadY, key, m_style.textDim);
}

void DevUI::separator() {
    Rect r = nextRow(0.35f);
    quad(Rect{ r.x, r.y + r.h * 0.5f, r.w, 1.0f }, m_style.panelEdge);
}

void DevUI::label(const wchar_t* text, bool dim) {
    Rect r = nextRow();
    drawLabel(r, text, dim ? m_style.textDim : m_style.text);
}

void DevUI::value(const wchar_t* name, const wchar_t* text) {
    Rect r = nextRow();
    drawLabel(r, name, m_style.textDim);
    drawTextRight(r.x + r.w, r.y + m_style.rowPadY, text, m_style.value);
}

void DevUI::valuef(const wchar_t* name, const wchar_t* fmt, ...) {
    wchar_t buf[256];
    va_list ap; va_start(ap, fmt);
    _vsnwprintf_s(buf, _TRUNCATE, fmt, ap);
    va_end(ap);
    value(name, buf);
}

void DevUI::meter(const wchar_t* name, float t, const wchar_t* fmt, ...) {
    wchar_t buf[256];
    va_list ap; va_start(ap, fmt);
    _vsnwprintf_s(buf, _TRUNCATE, fmt, ap);
    va_end(ap);

    Rect r = nextRow();
    const float split = r.x + r.w * m_style.valueSplit;
    Rect slot{ split, r.y + r.h * 0.18f, r.x + r.w - split, r.h * 0.64f };
    quad(slot, m_style.slot);
    Rect fillR = slot;
    fillR.w = slot.w * saturate(t);
    quad(fillR, m_style.fill);
    drawLabel(r, name, m_style.textDim);
    drawTextRight(r.x + r.w - m_style.pad * 0.5f, r.y + m_style.rowPadY, buf, m_style.titleText);
}

// ------------------------------------------------------------- widgets ------
bool DevUI::checkbox(const wchar_t* text, bool* v) {
    Rect r = nextRow();
    Interaction it = beginWidget(r);
    bool changed = false;
    if (it.clicked || (it.focused && (m_in.navActivate || m_in.navLeft || m_in.navRight))) {
        *v = !*v;
        changed = true;
    }
    const float box = m_cellH * 0.8f;
    Rect b{ r.x + r.w - box, r.y + (r.h - box) * 0.5f, box, box };
    quad(b, m_style.slot);
    frame(b, *v ? m_style.accent : m_style.panelEdge);
    if (*v) {
        const float in = box * 0.26f;
        quad(Rect{ b.x + in, b.y + in, box - in * 2.0f, box - in * 2.0f }, m_style.accent);
    }
    drawLabel(r, text, *v ? m_style.text : m_style.textDim);
    return changed;
}

bool DevUI::slider(const wchar_t* text, float* v, float mn, float mx,
                   const wchar_t* fmt, float step, const wchar_t* valueText) {
    Rect r = nextRow();
    Interaction it = beginWidget(r);

    const float split = r.x + r.w * m_style.valueSplit;
    Rect slot{ split, r.y + r.h * 0.18f, r.x + r.w - split, r.h * 0.64f };

    bool changed = false;
    // Grabbing the slot anywhere jumps to that value and starts a drag; the
    // drag then keeps tracking even when the mouse wanders off the row.
    if (it.clicked && m_in.mouseX >= slot.x - m_advance) m_active = it.id;
    if (m_active == it.id && m_in.mouseDown && slot.w > 0.0f) {
        float t = saturate((m_in.mouseX - slot.x) / slot.w);
        float nv = mn + t * (mx - mn);
        if (step > 0.0f) nv = mn + std::round((nv - mn) / step) * step;
        nv = clampf(nv, mn, mx);
        if (nv != *v) { *v = nv; changed = true; }
    }
    if (it.hovered && m_in.wheel != 0.0f) {
        float s = step > 0.0f ? step : (mx - mn) / 40.0f;
        *v = clampf(*v + m_in.wheel * s, mn, mx);
        changed = true;
    }
    changed |= focusStep(it, v, mn, mx, step);

    quad(slot, m_style.slot);
    Rect fillR = slot;
    fillR.w = slot.w * saturate(invlerp(mn, mx, *v));
    quad(fillR, m_style.fill);
    if (it.focused || it.hovered) frame(slot, m_style.accent);

    wchar_t buf[64];
    if (!valueText) _snwprintf_s(buf, _TRUNCATE, fmt, *v);
    drawLabel(r, text, m_style.textDim);
    drawTextRight(r.x + r.w - m_style.pad * 0.5f, r.y + m_style.rowPadY,
                  valueText ? valueText : buf, m_style.titleText);
    return changed;
}

bool DevUI::sliderInt(const wchar_t* text, int* v, int mn, int mx) {
    float f = (float)*v;
    const bool changed = slider(text, &f, (float)mn, (float)mx, L"%.0f", 1.0f);
    if (changed) *v = (int)std::lround(f);
    return changed;
}

bool DevUI::option(const wchar_t* text, int* v, const wchar_t* const* names, int count) {
    Rect r = nextRow();
    Interaction it = beginWidget(r);
    if (count <= 0) return false;

    const float split = r.x + r.w * m_style.valueSplit;
    Rect left { split, r.y, m_advance * 2.0f, r.h };
    Rect right{ r.x + r.w - m_advance * 2.0f, r.y, m_advance * 2.0f, r.h };

    int d = 0;
    if (it.clicked) {
        if (hit(left))       d = -1;
        else if (hit(right)) d = +1;
        else                 d = +1;          // the middle steps forward too
    }
    if (it.focused) {
        if (m_in.navLeft)  d = -1;
        if (m_in.navRight || m_in.navActivate) d = +1;
    }
    if (it.hovered && m_in.wheel != 0.0f) d = m_in.wheel > 0.0f ? +1 : -1;

    bool changed = false;
    if (d != 0) { *v = ((*v + d) % count + count) % count; changed = true; }

    drawLabel(r, text, m_style.textDim);
    const UiColor arrow = (it.hovered || it.focused) ? m_style.accent : m_style.textDim;
    drawText(left.x, r.y + m_style.rowPadY, L"<", arrow);
    drawText(right.x + m_advance, r.y + m_style.rowPadY, L">", arrow);
    const wchar_t* name = (*v >= 0 && *v < count && names) ? names[*v] : L"?";
    const float mid = (left.x + m_advance * 2.0f + right.x) * 0.5f;
    drawText(mid - textWidth(name) * 0.5f, r.y + m_style.rowPadY, name, m_style.value);
    return changed;
}

bool DevUI::button(const wchar_t* text) {
    Rect r = nextRow();
    Interaction it = beginWidget(r);
    const bool pressed = it.clicked || (it.focused && m_in.navActivate);
    quad(r, pressed ? m_style.accent : m_style.slot);
    frame(r, (it.hovered || it.focused) ? m_style.accent : m_style.panelEdge);
    drawText(r.x + (r.w - textWidth(text)) * 0.5f, r.y + m_style.rowPadY, text,
             pressed ? m_style.panelBg : m_style.text);
    return pressed;
}

int DevUI::buttons(const wchar_t* const* labels, int count) {
    if (count <= 0) return -1;
    Rect row = nextRow();
    const float gap = m_style.gap;
    const float w = (row.w - gap * (count - 1)) / (float)count;
    int hitIndex = -1;
    for (int i = 0; i < count; ++i) {
        Rect r{ row.x + (w + gap) * i, row.y, w, row.h };
        Interaction it = beginWidget(r);
        const bool pressed = it.clicked || (it.focused && m_in.navActivate);
        quad(r, pressed ? m_style.accent : m_style.slot);
        frame(r, (it.hovered || it.focused) ? m_style.accent : m_style.panelEdge);
        drawText(r.x + (r.w - textWidth(labels[i])) * 0.5f, r.y + m_style.rowPadY, labels[i],
                 pressed ? m_style.panelBg : m_style.text);
        if (pressed) hitIndex = i;
    }
    return hitIndex;
}

void DevUI::fillRect(float x, float y, float w, float h, const UiColor& c) {
    quad(Rect{ x, y, w, h }, c);
}

void DevUI::strokeRect(float x, float y, float w, float h, const UiColor& c, float t) {
    frame(Rect{ x, y, w, h }, c, t);
}

void DevUI::line2(float x0, float y0, float x1, float y1, const UiColor& c, float t) {
    const float dx = x1 - x0, dy = y1 - y0;
    const float len = std::sqrt(dx * dx + dy * dy);
    if (len < 0.25f || t <= 0.0f || c.a <= 0.0f) return;
    const float nx = -dy / len, ny = dx / len;
    const float h = t * 0.5f;
    const float ax = x0 + nx * h, ay = y0 + ny * h;
    const float bx = x1 + nx * h, by = y1 + ny * h;
    const float dx0 = x0 - nx * h, dy0 = y0 - ny * h;
    const float dx1 = x1 - nx * h, dy1 = y1 - ny * h;
    const UIVertex a{ ax, ay, m_whiteU, m_whiteV, c.r, c.g, c.b, c.a };
    const UIVertex b{ bx, by, m_whiteU, m_whiteV, c.r, c.g, c.b, c.a };
    const UIVertex d{ dx0, dy0, m_whiteU, m_whiteV, c.r, c.g, c.b, c.a };
    const UIVertex e{ dx1, dy1, m_whiteU, m_whiteV, c.r, c.g, c.b, c.a };
    m_verts.push_back(a); m_verts.push_back(b); m_verts.push_back(d);
    m_verts.push_back(b); m_verts.push_back(e); m_verts.push_back(d);
}

void DevUI::textAt(float x, float y, const wchar_t* s, const UiColor& c) {
    drawText(x, y, s, c);
}
void DevUI::textRight(float right, float y, const wchar_t* s, const UiColor& c) {
    drawTextRight(right, y, s, c);
}
float DevUI::measureText(const wchar_t* s) const {
    return textWidth(s);
}

} // namespace pm
