// NySubwayKit.cpp - walls with doorways, floors with stairwells, steps, and
// lettering: the parts every station of the subway is put together from.
#include "NySubwayKit.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace pm { namespace nysub {
using namespace nymesh;

// =============================== solid shapes ================================
void Kit::box(Layer l, S s, const Way& w, float a0, float y0, float s0, float a1, float y1, float s1, const Vec3& col, int faces) {
    if (a0 > a1) { std::swap(a0, a1); faces = (faces & ~3) | ((faces & 1) << 1) | ((faces & 2) >> 1); }
    if (s0 > s1) { std::swap(s0, s1); faces = (faces & ~12) | ((faces & 4) << 1) | ((faces & 8) >> 1); }
    if (y0 > y1) std::swap(y0, y1);
    SimpleMeshData& m = mesh(l, s, w.p(0.5f * (a0 + a1), y0, 0.5f * (s0 + s1)));
    const Vec3 A = w.across(), L = w.along(), Y(0, 1, 0);
    if (faces & A0) facing(m, -A, w.p(a0, y0, s0), w.p(a0, y0, s1), w.p(a0, y1, s1), w.p(a0, y1, s0), col);
    if (faces & A1) facing(m, A, w.p(a1, y0, s0), w.p(a1, y0, s1), w.p(a1, y1, s1), w.p(a1, y1, s0), col);
    if (faces & S0) facing(m, -L, w.p(a0, y0, s0), w.p(a1, y0, s0), w.p(a1, y1, s0), w.p(a0, y1, s0), col);
    if (faces & S1) facing(m, L, w.p(a0, y0, s1), w.p(a1, y0, s1), w.p(a1, y1, s1), w.p(a0, y1, s1), col);
    if (faces & Top) facing(m, Y, w.p(a0, y1, s0), w.p(a1, y1, s0), w.p(a1, y1, s1), w.p(a0, y1, s1), col);
    if (faces & Low) facing(m, -Y, w.p(a0, y0, s0), w.p(a1, y0, s0), w.p(a1, y0, s1), w.p(a0, y0, s1), col);
}

void Kit::solid(const Way& w, float a0, float y0, float s0, float a1, float y1, float s1, Surface k) {
    const Vec3 a = w.p(a0, y0, s0), b = w.p(a1, y1, s1), lo = minV(a, b), hi = maxV(a, b);
    out.solid((lo + hi) * 0.5f, (hi - lo) * 0.5f, k);
}

void Kit::wall(const Way& w, const Wall& q) {
    std::vector<float> cut{ q.u0, q.u1 };
    for (const Gap& g : q.gaps) for (float u : { g.u0, g.u1 }) if (u > q.u0 && u < q.u1) cut.push_back(u);
    std::sort(cut.begin(), cut.end());
    const int lowFace = q.along ? A0 : S0, highFace = q.along ? A1 : S1;
    auto piece = [&](float u0, float u1, float y0, float y1, int extra) {
        if (u1 - u0 < 1e-3f || y1 - y0 < 1e-3f) return;
        if (q.solid && u1 - u0 > 0.06f) {
            if (q.along) solid(w, q.at, y0, u0, q.at + q.thick, y1, u1);
            else solid(w, u0, y0, q.at, u1, y1, q.at + q.thick);
        }
        const int n = std::max(1, (int)std::ceil((u1 - u0) / 16.0f));       // so that no patch grows long
        for (int i = 0; i < n; ++i) {
            const float a = lerpf(u0, u1, (float)i / (float)n), b = lerpf(u0, u1, (float)(i + 1) / (float)n);
            auto put = [&](int f, const Vec3& c) {
                if (q.along) box(q.layer(), q.skin, w, q.at, y0, a, q.at + q.thick, y1, b, c, f);
                else box(q.layer(), q.skin, w, a, y0, q.at, b, y1, q.at + q.thick, c, f);
            };
            if (q.faces & 1) put(lowFace, q.low);
            if (q.faces & 2) put(highFace, q.high);
            if (extra) put(extra, q.low * 0.8f);
        }
    };
    for (size_t i = 0; i + 1 < cut.size(); ++i) {
        const float u0 = cut[i], u1 = cut[i + 1], mid = 0.5f * (u0 + u1);
        const Gap* g = nullptr;
        for (const Gap& x : q.gaps) if (mid > x.u0 && mid < x.u1) g = &x;
        if (!g) { piece(u0, u1, q.y0, q.y1, 0); continue; }
        piece(u0, u1, q.y0, g->y0, Top);
        piece(u0, u1, g->y1, q.y1, Low);
    }
    // The jambs of the openings.
    for (const Gap& g : q.gaps)
        for (int e = 0; e < 2; ++e) {
            const float u = e ? g.u1 : g.u0;
            if (u <= q.u0 || u >= q.u1) continue;
            const Vec3 o = (q.along ? w.along() : w.across()) * (e ? -1.0f : 1.0f);
            const float y0 = std::max(g.y0, q.y0), y1 = std::min(g.y1, q.y1);
            auto c = [&](float t, float y) { return q.along ? w.p(q.at + t, y, u) : w.p(u, y, q.at + t); };
            facing(mesh(q.layer(), q.skin, c(0, y0)), o, c(0, y0), c(q.thick, y0), c(q.thick, y1), c(0, y1), q.low * 0.8f);
        }
}

void Kit::deck(const Way& w, const Rect2& r, float y0, float y1, const std::vector<Rect2>& holes, const Vec3& top, const Vec3& low, int faces, S skin, bool isSolid) {
    std::vector<NyRect> cut;
    for (const Rect2& h : holes) cut.push_back({ h.a0, h.s0, h.a1, h.s1 });
    for (const NyRect& q : nyWithout({ r.a0, r.s0, r.a1, r.s1 }, cut)) {
        if (isSolid) solid(w, q.x0, y0, q.z0, q.x1, y1, q.z1);
        const int n = std::max(1, (int)std::ceil((q.z1 - q.z0) / 16.0f));
        for (int i = 0; i < n; ++i) {
            const float a = lerpf(q.z0, q.z1, (float)i / (float)n), b = lerpf(q.z0, q.z1, (float)(i + 1) / (float)n);
            if (faces & Top) box(Shell, skin, w, q.x0, y0, a, q.x1, y1, b, top, Top);
            if (faces & Low) box(Shell, S::Plaster, w, q.x0, y0, a, q.x1, y1, b, low, Low);
        }
    }
    for (const Rect2& h : holes) {                       // the thickness of the floor, seen in the hole
        SimpleMeshData& m = mesh(Base, S::Stone, w.p(h.a0, y0, h.s0));
        const Vec3 A = w.across(), L = w.along(), c = low * 0.8f;
        facing(m, A, w.p(h.a0, y0, h.s0), w.p(h.a0, y0, h.s1), w.p(h.a0, y1, h.s1), w.p(h.a0, y1, h.s0), c);
        facing(m, -A, w.p(h.a1, y0, h.s0), w.p(h.a1, y0, h.s1), w.p(h.a1, y1, h.s1), w.p(h.a1, y1, h.s0), c);
        facing(m, L, w.p(h.a0, y0, h.s0), w.p(h.a1, y0, h.s0), w.p(h.a1, y1, h.s0), w.p(h.a0, y1, h.s0), c);
        facing(m, -L, w.p(h.a0, y0, h.s1), w.p(h.a1, y0, h.s1), w.p(h.a1, y1, h.s1), w.p(h.a0, y1, h.s1), c);
    }
}

void Kit::room(const Way& w, const Rect2& r, float y0, float y1, float ambient, float muffle, const char* name) {
    NyRoom q;
    const Vec3 a = w.p(r.a0, y0, r.s0), b = w.p(r.a1, y1, r.s1);
    q.lo = minV(a, b); q.hi = maxV(a, b);
    q.ambient = ambient; q.muffle = muffle;
    std::snprintf(q.name, sizeof q.name, "%s", name);
    out.rooms.push_back(q);
}

void Kit::place(NyUse use, const Vec3& p, float yaw, const char* name, float radius, int id) {
    NyPlace q;
    q.use = use; q.pos = p; q.yaw = yaw; q.radius = radius; q.id = id;
    std::snprintf(q.name, sizeof q.name, "%s", name);
    out.places.push_back(q);
}

// ================================= panels ====================================
Panel panelOn(const Way& w, bool along, float at, int side, float u, float y) {
    const Vec3 n = (along ? w.across() : w.along()) * (float)side;
    return Panel::facing(along ? w.p(at, y, u) : w.p(u, y, at), n);
}
void plate(SimpleMeshData& m, const Panel& p, float x0, float y0, float x1, float y1, float z, const Vec3& col) {
    facing(m, p.n, p.at(x0, y0, z), p.at(x1, y0, z), p.at(x1, y1, z), p.at(x0, y1, z), col);
}
void board(SimpleMeshData& m, const Panel& p, float x0, float y0, float x1, float y1, float z0, float z1, const Vec3& col) {
    const Vec3 up(0, 1, 0), edge = col * 0.7f;
    plate(m, p, x0, y0, x1, y1, z1, col);
    facing(m, up, p.at(x0, y1, z0), p.at(x1, y1, z0), p.at(x1, y1, z1), p.at(x0, y1, z1), edge);
    facing(m, -up, p.at(x0, y0, z0), p.at(x1, y0, z0), p.at(x1, y0, z1), p.at(x0, y0, z1), edge);
    facing(m, p.r, p.at(x1, y0, z0), p.at(x1, y1, z0), p.at(x1, y1, z1), p.at(x1, y0, z1), edge);
    facing(m, -p.r, p.at(x0, y0, z0), p.at(x0, y1, z0), p.at(x0, y1, z1), p.at(x0, y0, z1), edge);
}
void frame(SimpleMeshData& m, const Panel& p, float x0, float y0, float x1, float y1, float w, float z, const Vec3& col) {
    plate(m, p, x0, y0, x1, y0 + w, z, col); plate(m, p, x0, y1 - w, x1, y1, z, col);
    plate(m, p, x0, y0 + w, x0 + w, y1 - w, z, col); plate(m, p, x1 - w, y0 + w, x1, y1 - w, z, col);
}
void disc(SimpleMeshData& m, const Panel& p, float x, float y, float r, float z, const Vec3& col, int sides) {
    for (int i = 0; i < sides; ++i) {
        const float a = TWO_PI * (float)i / (float)sides, b = TWO_PI * (float)(i + 1) / (float)sides;
        tri(m, p.n, p.at(x, y, z), p.at(x + r * std::cos(a), y + r * std::sin(a), z), p.at(x + r * std::cos(b), y + r * std::sin(b), z), col);
    }
}
void line(SimpleMeshData& m, const Panel& p, float x0, float y0, float x1, float y1, float half, float z, const Vec3& col) {
    const float len = std::sqrt(sq(x1 - x0) + sq(y1 - y0)), dx = (x1 - x0) / len * half, dy = (y1 - y0) / len * half;
    facing(m, p.n, p.at(x0 + dy, y0 - dx, z), p.at(x1 + dy, y1 - dx, z), p.at(x1 - dy, y1 + dx, z), p.at(x0 - dy, y0 + dx, z), col);
}

// Letters five tiles wide and seven high, a row to a byte, top row first. The
// mosaics lay them tile by tile; the painters join the dots.
static const uint8_t* glyph(char c) {
    static const uint8_t alpha[26][7] = {
        { 14, 17, 17, 31, 17, 17, 17 }, { 30, 17, 17, 30, 17, 17, 30 }, { 14, 17, 16, 16, 16, 17, 14 }, { 30, 17, 17, 17, 17, 17, 30 }, { 31, 16, 16, 30, 16, 16, 31 },
        { 31, 16, 16, 30, 16, 16, 16 }, { 14, 17, 16, 23, 17, 17, 14 }, { 17, 17, 17, 31, 17, 17, 17 }, { 14, 4, 4, 4, 4, 4, 14 },     { 1, 1, 1, 1, 1, 17, 14 },
        { 17, 18, 20, 24, 20, 18, 17 }, { 16, 16, 16, 16, 16, 16, 31 }, { 17, 27, 21, 21, 17, 17, 17 }, { 17, 17, 25, 21, 19, 17, 17 }, { 14, 17, 17, 17, 17, 17, 14 },
        { 30, 17, 17, 30, 16, 16, 16 }, { 14, 17, 17, 17, 21, 18, 13 }, { 30, 17, 17, 30, 20, 18, 17 }, { 14, 17, 16, 14, 1, 17, 14 },  { 31, 4, 4, 4, 4, 4, 4 },
        { 17, 17, 17, 17, 17, 17, 14 }, { 17, 17, 17, 17, 17, 10, 4 },  { 17, 17, 17, 21, 21, 27, 17 }, { 17, 17, 10, 4, 10, 17, 17 },  { 17, 17, 10, 4, 4, 4, 4 }, { 31, 1, 2, 4, 8, 16, 31 } };
    static const uint8_t digit[10][7] = {
        { 14, 17, 17, 17, 17, 17, 14 }, { 4, 12, 4, 4, 4, 4, 14 },    { 14, 17, 1, 2, 4, 8, 31 },   { 14, 17, 1, 6, 1, 17, 14 },  { 2, 6, 10, 18, 31, 2, 2 },
        { 31, 16, 30, 1, 1, 17, 14 },   { 14, 16, 16, 30, 17, 17, 14 }, { 31, 1, 2, 4, 8, 8, 8 },   { 14, 17, 17, 14, 17, 17, 14 }, { 14, 17, 17, 15, 1, 1, 14 } };
    static const uint8_t dash[7] = { 0, 0, 0, 31, 0, 0, 0 }, amp[7] = { 12, 18, 20, 8, 21, 18, 13 }, dot_[7] = { 0, 0, 0, 0, 0, 0, 8 }, tick[7] = { 8, 8, 0, 0, 0, 0, 0 };
    static const uint8_t bang[7] = { 8, 8, 8, 8, 8, 0, 8 }, ask[7] = { 14, 17, 1, 2, 4, 0, 4 };
    if (c >= 'A' && c <= 'Z') return alpha[c - 'A'];
    if (c >= '0' && c <= '9') return digit[c - '0'];
    return c == '-' ? dash : c == '&' ? amp : c == '.' ? dot_ : c == '\'' ? tick : c == '!' ? bang : c == '?' ? ask : nullptr;
}
static float advance(char c) { return (c == ' ' ? 3.0f : c == '.' || c == '\'' || c == '!' ? 3.0f : c == 'I' ? 5.0f : 6.0f) / 7.0f; }
float wordWide(const char* t, float high) {
    float w = 0;
    for (; *t; ++t) w += advance(*t) * high;
    return w - high / 7.0f;
}
template <class F> static void eachLetter(const char* t, float x, float y, float high, F&& f) {
    const float cell = high / 7.0f;
    float at = x - 0.5f * wordWide(t, high);
    for (; *t; ++t) {
        if (const uint8_t* g = glyph(*t)) f(g, at - (*t == 'I' || *t == '.' || *t == '\'' || *t == '!' ? cell * (*t == 'I' ? 0.5f : 1.0f) : 0.0f), y + 0.5f * high, cell);
        at += advance(*t) * high;
    }
}
void paintWord(SimpleMeshData& m, const Panel& p, const char* text, float x, float y, float high, float z, const Vec3& col, float weight) {
    eachLetter(text, x, y, high, [&](const uint8_t* g, float gx, float gy, float cell) {
        auto lit = [&](int c, int r) { return c >= 0 && c < 5 && r >= 0 && r < 7 && (g[r] & (16 >> c)) != 0; };
        const float half = 0.5f * weight * cell, over = half * 0.9f;
        auto stroke = [&](int c0, int r0, int c1, int r1) {
            const float x0 = gx + ((float)c0 + 0.5f) * cell, y0 = gy - ((float)r0 + 0.5f) * cell, x1 = gx + ((float)c1 + 0.5f) * cell, y1 = gy - ((float)r1 + 0.5f) * cell;
            const float len = std::max(std::sqrt(sq(x1 - x0) + sq(y1 - y0)), 1e-6f), ux = c0 == c1 && r0 == r1 ? 1.0f : (x1 - x0) / len, uy = (y1 - y0) / len;
            line(m, p, x0 - ux * over, y0 - uy * over, x1 + ux * over, y1 + uy * over, half, z, col);
        };
        for (int r = 0; r < 7; ++r) for (int c = 0; c < 5; ++c) {
            if (!lit(c, r)) continue;
            if (!lit(c - 1, r) && lit(c + 1, r)) { int e = c; while (lit(e + 1, r)) ++e; stroke(c, r, e, r); }
            if (!lit(c, r - 1) && lit(c, r + 1)) { int e = r; while (lit(c, e + 1)) ++e; stroke(c, r, c, e); }
            for (int d : { -1, 1 }) {                    // a slope, where there is no way round the corner
                auto slopes = [&](int a, int b) { return lit(a, b) && lit(a + d, b + 1) && !lit(a + d, b) && !lit(a, b + 1); };
                if (!slopes(c, r) || slopes(c - d, r - 1)) continue;
                int n = 1; while (slopes(c + d * n, r + n)) ++n;
                stroke(c, r, c + d * n, r + n);
            }
            if (!lit(c - 1, r) && !lit(c + 1, r) && !lit(c, r - 1) && !lit(c, r + 1) && !lit(c - 1, r - 1) && !lit(c + 1, r - 1) && !lit(c - 1, r + 1) && !lit(c + 1, r + 1)) stroke(c, r, c, r);
        }
    });
}
void tileWord(SimpleMeshData& m, const Panel& p, const char* text, float x, float y, float high, float z, const Vec3& col) {
    eachLetter(text, x, y, high, [&](const uint8_t* g, float gx, float gy, float cell) {
        // A tile is most of its cell; the joint between two is the ground showing.
        for (int r = 0; r < 7; ++r) for (int c = 0; c < 5; ++c)
            if (g[r] & (16 >> c)) plate(m, p, gx + ((float)c + 0.06f) * cell, gy - ((float)r + 0.94f) * cell, gx + ((float)c + 0.94f) * cell, gy - ((float)r + 0.06f) * cell, z, col * (0.86f + 0.14f * hash01((uint32_t)(r * 5 + c) * 977u + g[r])));
    });
}
void bullet(SimpleMeshData& m, const Panel& p, int service, float x, float y, float r, float z) {
    const Service& q = services()[(size_t)service];
    disc(m, p, x, y, r, z, lineOf(q.line).col, 16);
    if (q.inner) for (int i = 0; i < 4; ++i) {           // an express has its letter in a diamond
        const float a = HALF_PI * (float)i, b = a + HALF_PI;
        tri(m, p.n, p.at(x, y, z + 0.003f), p.at(x + 1.28f * r * std::cos(a), y + 1.28f * r * std::sin(a), z + 0.003f), p.at(x + 1.28f * r * std::cos(b), y + 1.28f * r * std::sin(b), z + 0.003f), lineOf(q.line).col);
    }
    paintWord(m, p, q.letter, x, y, 1.15f * r, z + 0.006f, ink::white, 0.8f);
}
void arrow(SimpleMeshData& m, const Panel& p, float x, float y, float size, int dir, float z, const Vec3& col) {
    const float c = dir == 0 ? 1.0f : dir == 2 ? -1.0f : 0.0f, s = dir == 1 ? 1.0f : dir == 3 ? -1.0f : 0.0f, h = 0.5f * size;
    line(m, p, x - c * h, y - s * h, x + c * h * 0.8f, y + s * h * 0.8f, 0.09f * size, z, col);
    for (float e : { -1.0f, 1.0f }) line(m, p, x + c * h, y + s * h, x + (-s * e) * h * 0.75f, y + (c * e) * h * 0.75f, 0.09f * size, z, col);
}

// ================================ stairs =====================================
void bar(SimpleMeshData& m, const Vec3& a, const Vec3& b, float half, const Vec3& col) {
    const Vec3 d = normalizeSafe(b - a, Vec3(0, 1, 0)), x = normalizeSafe(cross(std::fabs(d.y) > 0.9f ? Vec3(0, 0, 1) : Vec3(0, 1, 0), d), Vec3(1, 0, 0)) * half, y = cross(d, x);
    if (half < 0.0135f) {                                // nobody counts the sides of a wire
        for (int i = 0; i < 3; ++i) {
            auto at = [&](int j) { const float t = TWO_PI * (float)j / 3.0f; return x * std::cos(t) + y * std::sin(t); };
            const Vec3 u = at(i), v = at(i + 1);
            facing(m, u + v, a + u, b + u, b + v, a + v, col);
        }
        return;
    }
    facing(m, x, a + x - y, b + x - y, b + x + y, a + x + y, col); facing(m, -x, a - x - y, b - x - y, b - x + y, a - x + y, col);
    facing(m, y, a + y - x, b + y - x, b + y + x, a + y + x, col); facing(m, -y, a - y - x, b - y - x, b - y + x, a - y + x, col);
}

void stepsDown(Kit& k, const Way& w, const Flight& f, const Steps& l, float solidLow, float bridge) {
    const float rise = (f.yTop - f.yBot) / (float)f.rises, d = (float)f.dir;
    for (int i = 1; i <= f.rises; ++i) {
        const float s = f.top + d * f.run * (float)(i - 1), e = s + d * f.run, y = f.yTop - rise * (float)i;
        SimpleMeshData& m = k.mesh(Base, l.skin, w.p(f.a0, y, s));
        facing(m, w.along() * d, w.p(f.a0, y, s), w.p(f.a1, y, s), w.p(f.a1, y + rise, s), w.p(f.a0, y + rise, s), l.riser);
        if (i == f.rises) break;                         // the last step down is onto the floor
        facing(m, Vec3(0, 1, 0), w.p(f.a0, y, s), w.p(f.a1, y, s), w.p(f.a1, y, e), w.p(f.a0, y, e), l.tread * (0.93f + 0.07f * hash01((uint32_t)i * 7919u)));
        k.box(Close, l.moving ? S::Metal : S::Plaster, w, f.a0, y, e - d * 0.045f, f.a1, y + 0.004f, e, l.nose, Top);
        if (l.moving) for (float a = f.a0 + 0.08f; a < f.a1; a += 0.16f) k.box(Close, S::Metal, w, a, y, s, a + 0.05f, y + 0.006f, e - d * 0.06f, l.riser * 0.6f, Top);
        if (y > bridge) {
            const float a = std::max(std::fabs(f.a0), std::fabs(f.a1));
            if (f.a0 > 0.0f) k.solid(w, -a, y - 0.3f, s - d * 0.01f, a, y, e, Surface::Concrete);
            continue;
        }
        k.solid(w, f.a0, std::min(solidLow, y - 0.3f), s - d * 0.01f, f.a1, y, e, Surface::Concrete);     // tucked under the one above
    }
}

void handrail(Kit& k, const Way& w, const Flight& f, float a, const Vec3& col) {
    const float d = (float)f.dir, run = f.run * (float)(f.rises - 1);
    const Vec3 p = w.p(a, f.yTop + 0.88f, f.top), q = w.p(a, f.yBot + 0.95f, f.top + d * run);
    const int n = std::max(2, (int)(run / 1.6f));
    for (int i = 0; i < n; ++i) {
        const Vec3 u = lerp(p, q, (float)i / (float)n), v = lerp(p, q, (float)(i + 1) / (float)n);
        rod(k.mesh(Fine, S::Metal, u), u, v, 0.025f, 0.025f, col, 6);
        bar(k.mesh(Close, S::Metal, u), u - Vec3(0, 0.12f, 0) + w.across() * 0.0f, u, 0.012f, col * 0.7f);
    }
}

void railing(Kit& k, const Vec3& a, const Vec3& b, float high, float every, const Vec3& col, bool isSolid) {
    const Vec3 up(0, 1, 0);
    const float len = length(b - a);
    const int n = std::max(1, (int)std::lround(len / every));
    for (int i = 0; i <= n; ++i) {
        const Vec3 p = lerp(a, b, (float)i / (float)n);
        const bool post = i == 0 || i == n || i % 6 == 0;
        bar(k.mesh(post ? Fine : Close, S::Metal, p), p, p + up * (post ? high + 0.06f : high), post ? 0.028f : 0.010f, col);
    }
    for (float y : { high, high - 0.14f, 0.14f }) bar(k.mesh(Fine, S::Metal, a), a + up * y, b + up * y, y == high ? 0.026f : 0.014f, col);
    if (isSolid) {
        const Vec3 lo = minV(a, b), hi = maxV(a, b);
        k.out.solid((lo + hi) * 0.5f + up * (0.5f * high), Vec3(std::max(0.5f * (hi.x - lo.x), 0.04f), 0.5f * high, std::max(0.5f * (hi.z - lo.z), 0.04f)), Surface::Metal);
    }
}

}} // namespace pm::nysub

namespace pm { namespace nysub {
void chamber(Kit& k, const Way& w, const Chamber& c) {
    const Rect2& r = c.r;
    for (int i = 0; i < 4; ++i) {
        if (!(c.walls & (1 << i))) continue;
        const bool along = i < 2, high = (i & 1) != 0;
        Wall q{ along, along ? (high ? r.a1 : r.a0 - 0.3f) : (high ? r.s1 : r.s0 - 0.3f), 0.3f, along ? r.s0 : r.a0, along ? r.s1 : r.a1, c.y0, c.y1, c.wall, c.wall, high ? 1 : 2, c.skin, c.gaps[i] };
        q.solid = !(c.bare & (1 << i));
        k.wall(w, q);
    }
    if (c.base) k.deck(w, r, c.y0 - 0.3f, c.y0, {}, c.floor, c.floor, Top);
    if (c.lid) k.deck(w, r, c.y1, c.y1 + 0.3f, {}, c.ceiling, c.ceiling, Low);
}
}}
