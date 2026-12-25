// =============================================================================
//  CityScreensPaint.h - a small picture painted by the processor, many times a second.
//
//  Everything is an outline filled with a colour: a disc, a letter, a bottle. The
//  filler knows how much of each pixel is covered, so edges are smooth at 256 by
//  144 already. Colours are as they look on a monitor (sRGB, 0..1), not as light.
//
//  Measures: the shorter side of the picture is 1, x to the right, y DOWN.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "CityScreensType.h"

namespace pm {
namespace cityscreen {
using signtype::Pt;
using signtype::Look;

inline Vec3 hex(uint32_t rgb) { return Vec3((float)((rgb >> 16) & 255), (float)((rgb >> 8) & 255), (float)(rgb & 255)) * (1.0f / 255.0f); }
inline float ease(float t) { t = saturate(t); return t * t * (3 - 2 * t); }
inline float swing(float t) { t = saturate(t); return 1 - (1 - t) * (1 - t) * (1 - t); }       // fast, then settles
inline float bounce(float t) { t = saturate(t); return 1 + 2.7f * std::pow(t - 1, 3.0f) + 1.7f * (t - 1) * (t - 1); }
inline float spread(int i) { uint32_t s = (uint32_t)i * 2654435761u + 0x9E3779B9u; s ^= s >> 15; s *= 0x2C1B3C6Du; s ^= s >> 12;
    return (float)(s & 0xFFFFFF) / 16777216.0f; }

struct Paint {
    Vec3  a, b;
    float ta = 1, tb = 1;                      // how solid
    Pt    p, q;                                // from here to there; when `round`, q.x is the radius
    enum Kind : uint8_t { Flat, Slope, Round } kind = Flat;
    bool  light = false;                       // added to what is there instead of covering it
    Paint(const Vec3& c, float solid = 1.0f) : a(c), b(c), ta(solid), tb(solid) {}
    static Paint slope(const Vec3& a, const Vec3& b, Pt p, Pt q, float ta = 1, float tb = 1) { Paint k(a, ta); k.b = b; k.tb = tb; k.p = p; k.q = q;
        k.kind = Slope; return k; }
    static Paint round(const Vec3& a, const Vec3& b, Pt c, float r, float ta = 1, float tb = 1) { Paint k(a, ta); k.b = b; k.tb = tb; k.p = c;
        k.q = { r, 0 }; k.kind = Round; return k; }
    static Paint glow(const Vec3& c, Pt at, float r, float strong = 1) { Paint k = round(c, c, at, r, strong, 0); k.light = true; return k; }
    Paint lit() const { Paint k = *this; k.light = true; return k; }
};

enum class At : int { Left, Middle, Right };

class Canvas {
public:
    Canvas(int w, int h);
    int   wide() const { return m_w; }
    int   high() const { return m_h; }
    float W() const { return (float)m_w / m_unit; }
    float H() const { return (float)m_h / m_unit; }
    bool  tall() const { return m_h > m_w; }
    const std::vector<uint8_t>& pixels() const { return m_px; }     // RGBA, top row first
    uint8_t* row(int y) { return &m_px[(size_t)y * (size_t)m_w * 4]; }

    // A frame to draw in: moved, turned (radians, clockwise) and scaled, inside the one before.
    struct Hold { Canvas& c; float m[6]; void back() { for (int i = 0; i < 6; ++i) c.m_m[i] = m[i]; } ~Hold() { back(); } };
    Hold  turned(float x, float y, float angle = 0, float sx = 1, float sy = 0);
    // Nothing outside is touched until the holder goes.
    struct Window { Canvas& c; int r[4]; void back() { for (int i = 0; i < 4; ++i) c.m_clip[i] = r[i]; } ~Window() { back(); } };
    Window window(float x, float y, float w, float h);

    void fill(const Paint& p);                                      // all of it
    void rect(float x, float y, float w, float h, const Paint& p);
    void pill(float x, float y, float w, float h, float r, const Paint& p);
    void disc(float x, float y, float r, const Paint& p) { oval(x, y, r, r, p); }
    void oval(float x, float y, float rx, float ry, const Paint& p, float angle = 0);
    void ring(float x, float y, float r, float thick, const Paint& p, float from = 0, float to = TWO_PI);
    void poly(const std::vector<Pt>& p, const Paint& k);
    void line(const std::vector<Pt>& p, float thick, const Paint& k, bool closed = false);
    // A smooth closed shape through the points.
    void blob(const std::vector<Pt>& p, const Paint& k);
    static std::vector<Pt> smooth(const std::vector<Pt>& p, bool closed, int each = 6);
    void star(float x, float y, float r, float inner, int points, const Paint& k, float angle = 0);

    // Lettering, `y` is the baseline. Returns its width.
    float text(const char* s, float x, float y, float high, Look l, const Paint& k, At at = At::Middle);
    float text(const std::string& s, float x, float y, float high, Look l, const Paint& k, At at = At::Middle) {
        return text(s.c_str(), x, y, high, l, k, at); }
    // As large as fits into `width`, up to `most`; returns the height it took.
    float fitted(const char* s, float x, float y, float width, float most, Look l, const Paint& k, At at = At::Middle);
    // Several lines from `y` down; returns the baseline of the last.
    float story(const char* s, float x, float y, float width, float high, Look l, const Paint& k, At at = At::Left, float lead = 1.5f);

    // The whole picture: darker corners, film grain, the lines of an old set, a cut to white.
    void vignette(float strong);
    void grain(float strong, uint32_t seed);
    void scan(float strong, float phase);
    void veil(const Vec3& c, float solid) { if (solid > .004f) fill(Paint(c, solid)); }
    // Slides or fades another picture of the same size over this one.
    void over(const Canvas& other, float how, int way);
    Vec3 mean() const;                                              // as light, linear
    double painted = 0;                                             // pixels touched, to know what it cost

private:
    friend struct Hold; friend struct Window;
    Pt   to(const Pt& p) const { return { (m_m[0] * p.x + m_m[1] * p.y + m_m[2]) * m_unit, (m_m[3] * p.x + m_m[4] * p.y + m_m[5]) * m_unit }; }
    void add(const Pt* p, size_t n);                                // an outline, in canvas measures
    void done(const Paint& p);                                      // fills what was added; overlaps count once
    struct Edge { float x0, y0, x1, y1; int way; };
    int m_w, m_h;
    float m_unit;
    float m_m[6] = { 1, 0, 0, 0, 1, 0 };
    int m_clip[4];
    std::vector<uint8_t> m_px;
    std::vector<Edge> m_edges;
    std::vector<float> m_cover;
};

} // namespace cityscreen
} // namespace pm
