// =============================================================================
//  DevUI.h - the on screen overlay the dev panel is built out of.
//
//  An immediate mode widget layer: there is no retained tree, no "create a
//  checkbox" call. Every frame the caller walks its own state and says what it
//  wants to see, the widget reads the mouse and the keyboard, writes straight
//  into the variable it was handed, and emits its vertices. One frame, one
//  vertex buffer, one draw call.
//
//  Why an engine grows its own instead of taking one off the shelf: the whole
//  thing is a vertex buffer, a glyph atlas and a rectangle test, and it has to
//  sit at the one point in the frame where nothing else can reach it - after
//  tone mapping, on the back buffer. See devui.hlsl for that seam.
//
//  Text is wide, not narrow, everywhere in this header. A narrow literal in a
//  UTF-8 source is converted to the compiler's execution charset, which on this
//  toolchain is the system code page - so Cyrillic in a `const char*` is at the
//  mercy of a build setting. UTF-16 is not: it comes out of the compiler the
//  same on every machine, and the atlas is indexed by code point.
//
//  Coordinates are pixels with the origin at the top left, like the window.
// =============================================================================
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#if PM_VULKAN
#include "../gpu/Gfx.h"
#else
#include <d3d11.h>
#endif
#include <cstdint>
#include <string>
#include <vector>
#include "ShaderUtil.h"

namespace pm {

struct UiColor {
    float r = 1, g = 1, b = 1, a = 1;
    UiColor() = default;
    UiColor(float rr, float gg, float bb, float aa = 1.0f) : r(rr), g(gg), b(bb), a(aa) {}
};

// Everything the widgets need to know about the pointer and the keyboard this
// frame. The app fills it: the overlay never reads the input devices itself,
// which is what lets a test drive it with no window at all.
struct DevUIInput {
    float mouseX = -1.0f, mouseY = -1.0f;   // client pixels
    bool  mouseDown = false;                // left button held
    bool  mouseClicked = false;             // left button went down this frame
    float wheel = 0.0f;                     // notches, + is away from the user

    // Keyboard navigation, so the panel is usable without letting go of the
    // camera: up/down move the focus, left/right change the focused value.
    bool navUp = false, navDown = false, navLeft = false, navRight = false;
    bool navActivate = false;               // enter / space
    bool navFast = false;                   // shift: coarse steps
};

// Sizes and colours. Scaled once at init by the display's DPI.
struct DevUIStyle {
    float pad        = 8.0f;    // panel border to content
    float gap        = 3.0f;    // between rows
    float rowPadY    = 4.0f;    // text to row edge
    float valueSplit = 0.52f;   // fraction of the row the label gets

    UiColor panelBg   { 0.055f, 0.062f, 0.075f, 0.92f };
    UiColor panelEdge { 0.34f,  0.40f,  0.50f,  0.85f };
    UiColor titleBg   { 0.13f,  0.17f,  0.24f,  0.95f };
    UiColor titleText { 0.92f,  0.95f,  1.00f,  1.00f };
    UiColor sectionBg { 0.10f,  0.13f,  0.18f,  0.95f };
    UiColor text      { 0.80f,  0.84f,  0.90f,  1.00f };
    UiColor textDim   { 0.52f,  0.57f,  0.64f,  1.00f };
    UiColor value     { 1.00f,  0.86f,  0.52f,  1.00f };
    UiColor rowHover  { 0.20f,  0.26f,  0.36f,  0.90f };
    UiColor rowFocus  { 0.16f,  0.30f,  0.46f,  0.90f };
    UiColor slot      { 0.16f,  0.18f,  0.22f,  1.00f };
    UiColor fill      { 0.30f,  0.56f,  0.82f,  1.00f };
    UiColor accent    { 0.42f,  0.74f,  0.98f,  1.00f };
    UiColor warn      { 0.95f,  0.55f,  0.30f,  1.00f };
};

class DevUI {
public:
    // `scale` 0 means "ask the display" - the panel then comes out the same
    // physical size on a 4K laptop as on a 1080p monitor.
#if PM_VULKAN
    // `ctx` is the same device, kept so the call reads as it did under D3D.
    bool init(gpu::Device* dev, gpu::Device* ctx,
              const std::wstring& shaderDir, float scale = 0.0f);
#else
    bool init(ID3D11Device* dev, ID3D11DeviceContext* ctx,
              const std::wstring& shaderDir, float scale = 0.0f);
#endif
    // No device, no GPU resources: metrics only, for tests that drive the
    // widgets and inspect what they wrote.
    void initHeadless(float cellW = 9.0f, float cellH = 18.0f);
    void shutdown();
    bool reloadShaders();               // F5, alongside the rest of the shaders

    // ---- frame ----
    void begin(int screenW, int screenH, const DevUIInput& in);
    void end();
    // Draws what the frame built. Called from the renderer's overlay hook, so
    // the back buffer is already tone mapped, bound, and about to be presented.
    // It draws into whatever target is bound and never changes the targets.
    void render(int width, int height);

    // True when the cursor is over a panel: the app should leave that click
    // alone, and must not take the mouse back for the camera.
    bool wantsMouse() const { return m_overPanel; }

    // ---- panels ----
    // The position is passed by pointer because the title bar is a drag
    // handle: the panel is moved by writing back into the caller's own x and
    // y, so wherever it was dragged to is where it comes back next frame.
    void beginPanel(const wchar_t* title, float* x, float* y, float width);
    void endPanel();
    // A foldable group. Returns false when it is closed - the caller skips the
    // rows inside it, which is also what keeps them out of the focus order.
    bool section(const wchar_t* title, bool* open);
    // One row of exclusive tabs. The one chosen is the only page laid out, so
    // a panel with five pages is as tall as its tallest page, not their sum.
    bool tabs(const wchar_t* const* labels, int count, int* current);
    void separator();
    void label(const wchar_t* text, bool dim = false);
    // A read only row: name on the left, value on the right.
    void value(const wchar_t* name, const wchar_t* text);
    void valuef(const wchar_t* name, const wchar_t* fmt, ...);
    // The same, with a 0..1 bar behind the value.
    void meter(const wchar_t* name, float t, const wchar_t* fmt, ...);
    // A rolling graph of `count` samples in a ring buffer, `head` being where
    // the next one goes. `reference`, when above `mn`, draws a line across it:
    // a frame time graph says nothing without the frame budget drawn on it.
    void plot(const wchar_t* name, const wchar_t* valueText,
              const float* values, int count, int head,
              float mn, float mx, float reference = 0.0f, float rows = 2.2f);
    // Annotates the row that was just laid out with the key that does the same
    // thing. A panel that hides the hotkeys teaches people to stop using them.
    void keyHint(const wchar_t* key);

    // ---- widgets. Each returns true on the frame it changed something. ----
    bool checkbox(const wchar_t* label, bool* v);
    // `valueText`, when given, is printed instead of `fmt` - for a value whose
    // reading is not its number, like a clock showing 15:30 for 15.5.
    bool slider(const wchar_t* label, float* v, float mn, float mx,
                const wchar_t* fmt = L"%.2f", float step = 0.0f,
                const wchar_t* valueText = nullptr);
    bool sliderInt(const wchar_t* label, int* v, int mn, int mx);
    // < name >  - clicking either arrow steps, clicking the middle steps on.
    bool option(const wchar_t* label, int* v, const wchar_t* const* names, int count);
    bool button(const wchar_t* label);
    // A row of small buttons. Returns the index pressed, or -1.
    int  buttons(const wchar_t* const* labels, int count);

    // Free drawing, outside a panel. The HUD, the minimap and anything else
    // that is a picture rather than a row of widgets land here so they share
    // the overlay pass and do not grow a second vertex buffer.
    void fillRect(float x, float y, float w, float h, const UiColor& c);
    void strokeRect(float x, float y, float w, float h, const UiColor& c, float t = 1.0f);
    void line2(float x0, float y0, float x1, float y1, const UiColor& c, float t = 1.5f);
    void textAt(float x, float y, const wchar_t* s, const UiColor& c);
    void textRight(float right, float y, const wchar_t* s, const UiColor& c);
    float measureText(const wchar_t* s) const;

    struct Rect { float x = 0, y = 0, w = 0, h = 0; };

    // ---- metrics ----
    // Where the row that was just laid out ended up. The layout is the only
    // thing that knows it, and a test that wants to click a checkbox has to
    // aim somewhere.
    Rect  lastRow() const { return m_lastRow; }
    float rowHeight()  const { return m_cellH + m_style.rowPadY * 2.0f; }
    float charWidth()  const { return m_advance; }
    float lineHeight() const { return m_cellH; }
    float scale()      const { return m_scale; }
    float panelBottom() const { return m_cursorY + m_style.pad; }
    int   widgetCount() const { return m_widgetCount; }
    int   focusIndex()  const { return m_focus; }
    void  setFocus(int i) { m_focus = i; }
    DevUIStyle& style() { return m_style; }
    const std::string& lastError() const { return m_err; }

private:
    struct UIVertex { float x, y, u, v, r, g, b, a; };

    bool createFont(float scale);
    // The atlas createFont rasterised, onto the GPU: one byte of coverage per
    // texel, rows tightly packed.
    bool createFontTexture(const uint8_t* coverage, int width, int height);
    bool createStates();
    void quad(const Rect& r, const UiColor& c);
    void quadUV(const Rect& r, float u0, float v0, float u1, float v1, const UiColor& c);
    void patchQuad(size_t first, const Rect& r);
    void frame(const Rect& r, const UiColor& c, float t = 1.0f);   // hollow rectangle
    void drawText(float x, float y, const wchar_t* s, const UiColor& c);
    void drawTextRight(float right, float y, const wchar_t* s, const UiColor& c);
    void drawLabel(const Rect& r, const wchar_t* s, const UiColor& c);
    float textWidth(const wchar_t* s) const;

    Rect  nextRow(float heightScale = 1.0f);
    bool  hit(const Rect& r) const;
    // Shared front half of every interactive widget: claims an id, draws the
    // hover / focus background, and reports what the input is doing to it.
    struct Interaction { int id; bool hovered; bool focused; bool clicked; };
    Interaction beginWidget(const Rect& r);
    bool  focusStep(const Interaction& it, float* v, float mn, float mx, float step);

    // ---- GPU ----
#if PM_VULKAN
    // No vertex buffer of its own: the frame's vertices go into the device's
    // per-frame ring at the draw. No state objects either - blend, depth and
    // rasterizer state are set by value right before the draw.
    gpu::Device*         m_dev = nullptr;
    GpuProgram m_prog;
    std::wstring m_shaderDir;
    gpu::ConstantBuffer* m_cb = nullptr;
    gpu::Texture*        m_fontTex = nullptr;   // R8 coverage
    gpu::Sampler*        m_samp = nullptr;      // cached and owned by the device
#else
    ID3D11Device*        m_dev = nullptr;
    ID3D11DeviceContext* m_ctx = nullptr;
    GpuProgram m_prog;
    std::wstring m_shaderDir;
    ID3D11Buffer*             m_vb = nullptr;
    uint32_t                  m_vbCapacity = 0;
    ID3D11Buffer*             m_cb = nullptr;
    ID3D11Texture2D*          m_fontTex = nullptr;
    ID3D11ShaderResourceView* m_fontSRV = nullptr;
    ID3D11BlendState*         m_blend = nullptr;
    ID3D11DepthStencilState*  m_noDepth = nullptr;
    ID3D11RasterizerState*    m_rs = nullptr;
    ID3D11SamplerState*       m_samp = nullptr;
#endif

    // ---- font atlas ----
    float m_cellW = 9.0f, m_cellH = 18.0f;   // one cell of the atlas grid
    float m_advance = 9.0f;                  // pen step between glyphs
    float m_atlasW = 1.0f, m_atlasH = 1.0f;
    float m_whiteU = 0.5f, m_whiteV = 0.5f;  // the solid block
    float m_scale = 1.0f;

    // ---- frame state ----
    DevUIStyle  m_style;
    DevUIInput  m_in;
    int   m_screenW = 0, m_screenH = 0;
    float m_x = 0, m_y = 0, m_w = 0;         // current panel
    float m_cursorY = 0;
    Rect  m_lastRow;
    float m_labelRight = 0;                  // where the last caption ended
    size_t m_panelBgVert = 0;
    bool  m_inPanel = false;
    bool  m_overPanel = false;
    int   m_widgetId = 0;
    int   m_widgetCount = 0;                 // interactive widgets last frame
    int   m_focus = 0;
    int   m_active = -1;                     // widget dragging the mouse
    bool  m_dragging = false;                // the whole panel, by its title bar
    float m_dragDX = 0, m_dragDY = 0;

    std::vector<UIVertex> m_verts;
    std::string m_err;
};

} // namespace pm
