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
#include "../gpu/Gfx.h"
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>
#include "ShaderUtil.h"

namespace pm {

struct UiColor {
    float r = 1, g = 1, b = 1, a = 1;
    UiColor() = default;
    UiColor(float rr, float gg, float bb, float aa = 1.0f) : r(rr), g(gg), b(bb), a(aa) {}
};

// The faces in the atlas. The first five are the studio panel's; its icons are a
// font too, the Windows symbol set. The rest belong to the game's own screens and
// are used through game/Look.h: they can be drawn with a soft dark edge, which is
// what lets a word stand on a bright street with no plate under it. Mark and
// MarkLarge are the game's own icons (UiMarks.h).
enum class UiFont : int { Body = 0, Strong, Title, Small, Icon,
                          Text, TextStrong, Caption, Head, Display, Figure, Mark, MarkLarge, Count };

namespace uiicon {
constexpr wchar_t None = 0,          Weather = 0xE753, Clock = 0xE823,  Globe = 0xE774,
                  Palette = 0xE790,  Pulse = 0xE9D9,   Car = 0xE804,    Camera = 0xE722,
                  Refresh = 0xE72C,  Repair = 0xE90F,  Bolt = 0xE945,   People = 0xE716,
                  Sun = 0xE706,      Moon = 0xE708,    Drop = 0xEB42,   Close = 0xE711,
                  Left = 0xE76B,     Right = 0xE76C,   Down = 0xE70D,   Undo = 0xE7A7,
                  Link = 0xE71B,     Eye = 0xE7B3,     Sliders = 0xE9E9, Speed = 0xEC4A,
                  Play = 0xE768,     Keyboard = 0xE765, Volume = 0xE767;
}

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

    // Seconds since the last frame, for the switches and the hover to glide.
    // Zero means "no clock": everything is where it is going at once, which is
    // what a test and a single photograph want.
    float dt = 0.0f;
};

// Sizes and colours. Scaled once at init by the display's DPI.
struct DevUIStyle {
    float pad        = 12.0f;   // panel border to content
    float gap        = 2.0f;    // between rows
    float rowPadY    = 5.0f;    // text to row edge
    float radius     = 7.0f;    // buttons, rows
    float cardRadius = 10.0f;   // cards and the panel itself
    float valueSplit = 0.52f;   // fraction of the row the label gets

    UiColor panelBg   { 0.055f, 0.058f, 0.066f, 0.95f };
    UiColor panelEdge { 1.00f,  1.00f,  1.00f,  0.09f };
    UiColor titleBg   { 0.075f, 0.079f, 0.090f, 0.98f };
    UiColor titleText { 0.96f,  0.96f,  0.97f,  1.00f };
    UiColor railBg    { 0.038f, 0.040f, 0.047f, 0.97f };
    UiColor card      { 1.00f,  1.00f,  1.00f,  0.040f };
    UiColor sectionBg { 1.00f,  1.00f,  1.00f,  0.05f };
    UiColor text      { 0.88f,  0.89f,  0.91f,  1.00f };
    UiColor textDim   { 0.60f,  0.62f,  0.66f,  1.00f };
    UiColor value     { 0.96f,  0.96f,  0.97f,  1.00f };
    UiColor rowHover  { 1.00f,  1.00f,  1.00f,  0.06f };
    UiColor rowFocus  { 1.00f,  1.00f,  1.00f,  0.09f };
    UiColor slot      { 1.00f,  1.00f,  1.00f,  0.10f };
    UiColor fill      { 1.00f,  0.76f,  0.28f,  1.00f };
    UiColor accent    { 1.00f,  0.76f,  0.28f,  1.00f };
    UiColor onAccent  { 0.11f,  0.08f,  0.02f,  1.00f };
    UiColor warn      { 0.98f,  0.42f,  0.32f,  1.00f };
};

class DevUI {
public:
    // `scale` 0 means "ask the display" - the panel then comes out the same
    // physical size on a 4K laptop as on a 1080p monitor.
    // `ctx` is the same device, kept so the call reads as it did under D3D.
    bool init(gpu::Device* dev, gpu::Device* ctx,
              const std::wstring& shaderDir, float scale = 0.0f);
    // No device, no GPU resources: metrics only, for tests that drive the
    // widgets and inspect what they wrote.
    void initHeadless(float cellW = 9.0f, float cellH = 18.0f);
    // No device either, but the real letters at the real sizes, with the atlas kept
    // for whoever wants to look at the picture (tests/ui_picture.h).
    bool initMeasured(float scale);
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
    // A slider is being held.
    bool dragging() const { return m_active >= 0; }

    // ---- the studio window ----
    // A rail of pages on the left, a header, and a body that scrolls when the
    // page is taller than the screen. `page` is written when the rail is used;
    // `scroll` belongs to the page on show, so each one keeps its own place.
    // Returns false when the close button was pressed.
    struct NavItem { const wchar_t* label; wchar_t icon; };
    bool beginWindow(const wchar_t* title, const wchar_t* status,
                     const NavItem* items, int count, int* page,
                     float* x, float* y, float width, float* scroll);
    void endWindow();
    // A titled group of rows on its own plate.
    void beginCard(const wchar_t* title = nullptr, wchar_t icon = 0);
    void endCard();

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
    // A reading with its caption over it. Tiles pair up two to a line, and any
    // other row starts a new line.
    void stat(const wchar_t* name, const wchar_t* fmt, ...);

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
    // A control and the key it is on. `waiting` lights the key up while the new
    // one is being asked for; `moved` marks one that is not on its usual key.
    bool keyRow(const wchar_t* label, const wchar_t* key, bool waiting, bool moved);
    // The same choice as option(), with every name in sight: a grid of cells,
    // the chosen one lit. `v` may hold -1 for "none of them".
    bool choice(int* v, const wchar_t* const* names, int count, int columns);

    // Free drawing, outside a panel. The HUD, the minimap and anything else
    // that is a picture rather than a row of widgets land here so they share
    // the overlay pass and do not grow a second vertex buffer.
    void fillRect(float x, float y, float w, float h, const UiColor& c);
    void fillRound(float x, float y, float w, float h, float radius, const UiColor& c);
    void strokeRound(float x, float y, float w, float h, float radius, const UiColor& c, float t = 1.0f);
    void strokeRect(float x, float y, float w, float h, const UiColor& c, float t = 1.0f);
    void line2(float x0, float y0, float x1, float y1, const UiColor& c, float t = 1.5f);
    void textAt(float x, float y, const wchar_t* s, const UiColor& c);
    void textRight(float right, float y, const wchar_t* s, const UiColor& c);
    float measureText(const wchar_t* s) const;
    void  textAt(UiFont f, float x, float y, const wchar_t* s, const UiColor& c);
    float measureText(UiFont f, const wchar_t* s) const;
    float lineHeight(UiFont f) const { return m_face[(int)f].height * m_shrink; }

    // ---- the parts the game's screens are made of ----
    // Letters as they are given, in the language they are given in: whoever breaks
    // a text into lines translates it first. `edge` 0..1: how dark a soft edge
    // lies around them; only the faces from Text on have one.
    void  put(UiFont f, float x, float y, const wchar_t* s, const UiColor& c, float edge = 0.0f);
    float wide(UiFont f, const wchar_t* s) const;
    // Letters and icons of put() this much smaller than they were made, for a page that would
    // not fit with the letters the player asked for. 1 again when the page is drawn.
    void  shrink(float by) { m_shrink = by; m_fine = m_fine || by != 1.0f; }
    float shrunk() const { return m_shrink; }
    // From one colour to another, across or down.
    void  fillFade(float x, float y, float w, float h, const UiColor& a, const UiColor& b, bool down = false, float radius = 0.0f);
    // An edge `soft` pixels wide: a shadow, a glow.
    void  fillSoft(float x, float y, float w, float h, float radius, float soft, const UiColor& c);
    // A plate one sees the blurred picture through, by `tint.a` less of it. `show`
    // fades the whole plate. The blur is made only in frames that have such a plate.
    void  glass(float x, float y, float w, float h, float radius, const UiColor& tint, float show = 1.0f);
    // A picture under everything else of this frame, filling the screen: `show` 0..1 fades
    // it in over the one asked for before it, `zoom` from 1 up comes nearer, `shift` is a share
    // of its width. It is read from its file once; false: there is no such file.
    bool  picture(const std::string& path, float show, float zoom = 1.0f, float shift = 0.0f);
    void  dropPictures();                   // the card has better uses for them once the game is on
    // What is drawn from here on is cut to this box; noClip() ends it.
    void  clipTo(float x, float y, float w, float h);
    void  noClip();
    // The same for line2() and tri(), and to a box with round corners: a map turns under
    // its frame. A line as thick as it is wide is a box at any angle, so the cut serves all.
    void  frameTo(float x, float y, float w, float h, float radius);
    void  noFrame() { m_framed = false; }
    void  tri(float x0, float y0, float x1, float y1, float x2, float y2, const UiColor& c);
    // How much of an edge of the screen is taken this frame, in pixels from that edge.
    // Whoever puts something there adds to it, and the next one goes beyond.
    enum class Dock : int { TopLeft = 0, Top, TopRight, Bottom, BottomRight, Count };
    float& dock(Dock d) { return m_dock[(int)d]; }
    float  frameTime() const { return m_in.dt; }
    float  viewW() const { return (float)m_screenW; }
    float  viewH() const { return (float)m_screenH; }

    struct Rect { float x = 0, y = 0, w = 0, h = 0; };

    // ---- metrics ----
    // Where the row that was just laid out ended up. The layout is the only
    // thing that knows it, and a test that wants to click a checkbox has to
    // aim somewhere.
    Rect  lastRow() const { return m_lastRow; }
    // The groove of the last slider: the part of its row that maps to a value.
    Rect  lastTrack() const { return m_lastTrack; }
    // The body of the studio window: rows outside it are scrolled out of reach.
    Rect  viewport() const { return m_view; }
    // How far the current page can scroll; zero when it fits.
    float scrollRange() const { return m_scrollRange; }
    float rowHeight()  const { return m_cellH + m_style.rowPadY * 2.0f; }
    float charWidth()  const { return m_advance; }
    float lineHeight() const { return m_cellH; }
    float scale()      const { return m_scale; }
    float panelBottom() const { return m_cursorY + m_style.pad; }
    int   widgetCount() const { return m_widgetCount; }
    int   focusIndex()  const { return m_focus; }
    void  setFocus(int i) { m_focus = i; }
    DevUIStyle& style() { return m_style; }
    // Every colour of the 2D calls below goes through this: palettes and contrast.
    using Recolor = UiColor (*)(const UiColor&, int palette, bool contrast);
    void setRecolor(Recolor f, int palette, bool contrast) { m_recolor = f; m_palette = palette; m_contrast = contrast; }
    const std::string& lastError() const { return m_err; }

private:
    Recolor m_recolor = nullptr;
    int     m_palette = 0;
    bool    m_contrast = false;
    UiColor tint(const UiColor& c) const { return m_recolor ? m_recolor(c, m_palette, m_contrast) : c; }

    // `box` and `shape` are what devui.hlsl reads a rounded box out of; a glyph
    // has a radius of -1 and uses the uv instead.
    struct UIVertex {
        float x, y, u, v, r, g, b, a;
        float lx, ly, hw, hh;
        float radius, stroke, soft, glass;   // glass above 0: how much of the colour covers the blurred picture
    };
    struct Glyph { float u0 = 0, v0 = 0, u1 = 0, v1 = 0, w = 0, off = 0, advance = 0;
                   float su0 = 0, sv0 = 0, su1 = 0, sv1 = 0; };     // its soft edge, m_edge pixels wider each way
    struct Face  { float height = 18.0f; std::vector<Glyph> glyphs; };

    bool rasterFonts(float scale);          // into m_cover
    void scaleTo(float scale);
    bool createFont(float scale);
    void blurScene(int width, int height);
    // The atlas createFont rasterised, onto the GPU: one byte of coverage per
    // texel, rows tightly packed.
    bool createFontTexture(const uint8_t* coverage, int width, int height);
    bool createStates();

    // Six vertices of a rounded box, cut to `clip`. Written in place, because
    // a plate is reserved before its rows and sized after them.
    void writeShape(size_t first, const Rect& r, float radius, float stroke, float soft,
                    const UiColor& c, const Rect& clip);
    size_t reserveShape();
    void shape(const Rect& r, float radius, const UiColor& c, float stroke = 0.0f, float soft = 0.0f);
    void quad(const Rect& r, const UiColor& c) { shape(r, 0.0f, c); }
    void glyphQuad(const Rect& r, const Glyph& g, const UiColor& c);
    void drawText(UiFont f, float x, float y, const wchar_t* s, const UiColor& c);
    void drawText(float x, float y, const wchar_t* s, const UiColor& c) { drawText(UiFont::Body, x, y, s, c); }
    void drawTextRight(float right, float y, const wchar_t* s, const UiColor& c);
    void drawLabel(const Rect& r, const wchar_t* s, const UiColor& c);
    void drawIcon(const Rect& r, wchar_t icon, const UiColor& c);
    float textWidth(UiFont f, const wchar_t* s) const;
    float textWidth(const wchar_t* s) const { return textWidth(UiFont::Body, s); }

    Rect  nextRow(float heightScale = 1.0f) { return nextRowPx(rowHeight() * heightScale); }
    Rect  nextRowPx(float h);
    bool  inside(const Rect& r) const;     // geometry alone
    bool  hit(const Rect& r) const;        // and not scrolled out of reach
    // Shared front half of every interactive widget: claims an id, draws the
    // hover / focus background, and reports what the input is doing to it.
    struct Interaction { int id; bool hovered; bool focused; bool clicked; };
    Interaction beginWidget(const Rect& r, bool background = true);
    void  plainButton(const Rect& r, const wchar_t* text, const Interaction& it, bool pressed);
    bool  focusStep(const Interaction& it, float* v, float mn, float mx, float step);
    // The wheel belongs to the page when the page scrolls; shift gives it to
    // the row under the cursor. Otherwise rolling down a long page would turn
    // every slider that passed under the pointer.
    float wheelFor(const Interaction& it) const;
    // Eases a 0..1 state towards its target. The key is the row's own caption.
    float glide(const wchar_t* key, int salt, float target, float rate = 14.0f);
    bool  dragHandle(const Rect& handle, float* x, float* y, float width);

    // ---- GPU ----
    // No vertex buffer of its own: the frame's vertices go into the device's
    // per-frame ring at the draw. No state objects either - blend, depth and
    // rasterizer state are set by value right before the draw.
    gpu::Device*         m_dev = nullptr;
    GpuProgram m_prog;
    std::wstring m_shaderDir;
    gpu::ConstantBuffer* m_cb = nullptr;
    gpu::Texture*        m_fontTex = nullptr;   // R8 coverage
    gpu::Sampler*        m_samp = nullptr;      // cached and owned by the device
    gpu::Sampler*        m_smooth = nullptr;
    GpuProgram           m_blurProg;
    gpu::ConstantBuffer* m_blurCb[3] = {};
    gpu::Texture*        m_blur[2] = {};        // a quarter of the screen each way
    bool                 m_glass = false;       // a plate of glass is in this frame
    // The pictures read so far, and those of this frame, the lowest first.
    struct Backdrop { std::string path; gpu::Texture* tex = nullptr; bool there = false; };
    struct Shown { size_t which; float show, zoom, shift; };
    static constexpr size_t kShownMost = 2;
    std::vector<Backdrop> m_pictures;
    std::vector<Shown>    m_shown;
    GpuProgram            m_pictureProg;
    gpu::ConstantBuffer*  m_pictureCb[kShownMost] = {};
    void drawPictures(int width, int height);

    // ---- font atlas ----
    Face  m_face[(int)UiFont::Count];
    float m_cellH = 18.0f;                   // the body face's line
    float m_advance = 9.0f;                  // a typical body character
    float m_scale = 1.0f;
    float m_shrink = 1.0f;
    bool  m_fine = false;                    // some letters of this frame are not at their own size
    float m_edge = 0.0f;                     // how far a soft edge reaches past the letter
    std::vector<uint8_t> m_cover;            // the atlas itself, until the device has it
    int   m_coverW = 0, m_coverH = 0;

    // ---- frame state ----
    float m_dock[(int)Dock::Count] = {};
    DevUIStyle  m_style;
    DevUIInput  m_in;
    int   m_screenW = 0, m_screenH = 0;
    float m_x = 0, m_y = 0, m_w = 0;         // current panel
    float m_cursorY = 0;
    Rect  m_lastRow;
    Rect  m_lastTrack;
    float m_labelRight = 0;                  // where the last caption ended
    float m_hintRight = 0;                   // where the row's control begins
    size_t m_panelBgVert = 0;
    Rect  m_clip;                            // what may be drawn and hit
    const wchar_t* m_panelKey = L"";

    float m_inset = 0;                       // the card's own padding
    bool  m_inCard = false;
    size_t m_cardVert = 0;
    float m_cardTop = 0;
    int   m_statCol = 0;
    Rect  m_statRow;

    bool  m_inWindow = false;
    bool  m_scrolls = false;                 // last frame's answer
    bool  m_scrollDrag = false;
    float m_scrollGrab = 0;
    float m_scrollRange = 0;
    float* m_scroll = nullptr;
    Rect  m_view;
    float m_headH = 0, m_railW = 0, m_railBottom = 0;
    float m_revealTop = 0, m_revealBottom = 0;   // the row the keyboard moved to
    bool  m_reveal = false;
    bool  m_navMoved = false;
    bool  m_keyboard = false;                // the arrows were used last, not the mouse
    std::unordered_map<uint64_t, float> m_glide;
    bool  m_inPanel = false;
    bool  m_overPanel = false;
    int   m_widgetId = 0;
    int   m_widgetCount = 0;                 // interactive widgets last frame
    int   m_focus = 0;
    int   m_active = -1;                     // widget dragging the mouse
    const wchar_t* m_dragKey = L"";         // which panel was grabbed
    bool  m_dragging = false;                // the whole panel, by its title bar
    float m_dragDX = 0, m_dragDY = 0;

    std::vector<UIVertex> m_verts;
    void framed(UIVertex* v, int n);         // a convex piece, cut to the frame and put down
    bool  m_framed = false;
    Rect  m_frame;
    float m_frameR = 0.0f;
    std::string m_err;
};

} // namespace pm
