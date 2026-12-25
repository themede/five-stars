#include "NyLandmarksBKit.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace pm {
namespace nyb {
using namespace nymesh;

namespace {
const Vec3 kUp(0, 1, 0);

Vec3 rightOf(const Vec3& a, const Vec3& b) {
    const Vec3 t = normalizeSafe(Vec3(b.x - a.x, 0, b.z - a.z), Vec3(1, 0, 0));
    return Vec3(t.z, 0, -t.x);
}

// How far each corner of a path moves for one metre outwards.
std::vector<Vec3> mitres(const std::vector<Vec3>& p, bool closed) {
    const size_t n = p.size();
    std::vector<Vec3> out(n);
    for (size_t i = 0; i < n; ++i) {
        const bool first = !closed && i == 0, last = !closed && i + 1 == n;
        const Vec3 a = first ? rightOf(p[0], p[1]) : rightOf(p[(i + n - 1) % n], p[i]);
        const Vec3 b = last ? a : rightOf(p[i], p[(i + 1) % n]);
        const Vec3 mid = normalizeSafe(a + b, a);
        out[i] = mid * (1.0f / std::max(dot(mid, a), 0.35f));
    }
    return out;
}

// Capitals as strokes on a grid 4 wide and 6 high: pairs of x and y, a space
// lifts the pen.
const char* strokes(char c) {
    static const char* const letters[26] = {
        "002640 1333", "00063645433303 3342413000", "4536160501103041", "00062644422000", "46060040 0333",
        "460600 0333", "45361605011030414323", "0006 4046 0343", "2026", "4641301001", "0006 460340", "060040",
        "0006234640", "00064046", "010516364541301001", "00063645433303", "010516364541301001 2240",
        "00063645433303 2340", "453616050413334241301001", "0646 2026", "060110304146", "062046", "0610243046",
        "0046 0640", "062346 2320", "06460040" };
    static const char* const digits[10] = {
        "010516364541301001", "152620", "05163645440040", "064623334241301001", "30360242", "460603334241301001",
        "4536160501103041423303", "064610", "010516364541301001 0343", "0110304145361605041343" };
    if (c >= 'A' && c <= 'Z') return letters[c - 'A'];
    if (c >= '0' && c <= '9') return digits[c - '0'];
    if (c == '.') return "2021";
    if (c == '\'') return "2526";
    if (c == '-') return "1333";
    return "";
}
float advance(char c) { return c == ' ' ? 3.2f : c == 'I' || c == '.' || c == '\'' || c == '1' ? 3.0f : 5.7f; }
} // namespace

// ================================= walls =====================================
Face Face::between(const Vec3& a, const Vec3& b) { return Face(Vec3(a.x, a.y, a.z), rightOf(a, b)); }

float Open::rise(float e) const {
    if (point < 0.0f) return e;
    const float c = w * point, r = w + c + e;
    return std::sqrt(std::max(r * r - c * c, 0.0f));
}

std::vector<P2> outline(const Open& o, float e, int perHalf) {
    std::vector<P2> p{ { o.u - o.w - e, o.y0 } };
    if (o.point < 0.0f) {
        p.push_back({ o.u - o.w - e, o.spring + e });
        p.push_back({ o.u + o.w + e, o.spring + e });
    } else {
        const float c = o.w * o.point, r = o.w + c + e, top = std::acos(clampf(c / r, 0.0f, 1.0f));
        for (int i = 0; i <= perHalf; ++i) {
            const float a = top * (float)i / (float)perHalf;
            p.push_back({ o.u + c - r * std::cos(a), o.spring + r * std::sin(a) });
        }
        for (int i = perHalf - 1; i >= 0; --i) {
            const float a = top * (float)i / (float)perHalf;
            p.push_back({ o.u - c + r * std::cos(a), o.spring + r * std::sin(a) });
        }
    }
    p.push_back({ o.u + o.w + e, o.y0 });
    return p;
}

void panel(Mesh& m, const Face& f, float u0, float u1, float y0, float y1, float d, const Vec3& col) {
    if (u1 - u0 < 1e-3f || y1 - y0 < 1e-3f) return;
    facing(m, f.n, f.at(u0, y0, d), f.at(u1, y0, d), f.at(u1, y1, d), f.at(u0, y1, d), col);
}

void slab(Mesh& m, const Face& f, float u0, float u1, float y0, float y1, float d0, float d1, const Vec3& col) {
    if (u1 - u0 < 1e-3f || y1 - y0 < 1e-3f) return;
    panel(m, f, u0, u1, y0, y1, d1, col);
    if (d1 - d0 < 1e-3f) return;
    facing(m, -f.u, f.at(u0, y0, d0), f.at(u0, y0, d1), f.at(u0, y1, d1), f.at(u0, y1, d0), col);
    facing(m, f.u, f.at(u1, y0, d0), f.at(u1, y0, d1), f.at(u1, y1, d1), f.at(u1, y1, d0), col);
    facing(m, kUp, f.at(u0, y1, d0), f.at(u1, y1, d0), f.at(u1, y1, d1), f.at(u0, y1, d1), col);
    if (f.o.y + y0 > 0.05f) facing(m, -kUp, f.at(u0, y0, d0), f.at(u1, y0, d0), f.at(u1, y0, d1), f.at(u0, y0, d1), col);
}

void pierced(Mesh& m, const Face& f, float u0, float u1, float y0, float y1, const Open& o, float reveal, const Vec3& col, int perHalf) {
    panel(m, f, u0, o.u - o.w, y0, y1, 0, col);
    panel(m, f, o.u + o.w, u1, y0, y1, 0, col);
    panel(m, f, o.u - o.w, o.u + o.w, y0, o.y0, 0, col);
    const std::vector<P2> p = outline(o, 0, perHalf);
    for (size_t i = 1; i + 2 < p.size(); ++i)
        facing(m, f.n, f.at(p[i].x, p[i].y), f.at(p[i + 1].x, p[i + 1].y), f.at(p[i + 1].x, y1), f.at(p[i].x, y1), col);
    if (reveal <= 0.0f) return;
    const Vec3 mid = f.at(o.u, 0.5f * (o.y0 + o.spring));
    for (size_t i = 0; i + 1 < p.size(); ++i) {
        const Vec3 a = f.at(p[i].x, p[i].y), b = f.at(p[i + 1].x, p[i + 1].y), in = f.n * -reveal;
        facing(m, mid - (a + b) * 0.5f, a, b, b + in, a + in, col);
    }
    if (f.o.y + o.y0 > 0.05f)
        facing(m, kUp, f.at(o.u - o.w, o.y0), f.at(o.u + o.w, o.y0), f.at(o.u + o.w, o.y0, -reveal), f.at(o.u - o.w, o.y0, -reveal), col);
}

void infill(Mesh& m, const Face& f, const Open& o, float d, const Vec3& col, int perHalf) {
    panel(m, f, o.u - o.w, o.u + o.w, o.y0, o.spring, d, col);
    if (o.point < 0.0f) return;
    const std::vector<P2> p = outline(o, 0, perHalf);
    for (size_t i = 1; i + 2 < p.size(); ++i)
        tri(m, f.n, f.at(o.u, o.spring, d), f.at(p[i].x, p[i].y, d), f.at(p[i + 1].x, p[i + 1].y, d), col);
}

void surround(Mesh& m, const Face& f, const Open& o, float e0, float e1, float d0, float d1, const Vec3& col, int perHalf, bool jambs) {
    const std::vector<P2> in = outline(o, e0, perHalf), ex = outline(o, e1, perHalf);
    const Vec3 mid = f.at(o.u, 0.5f * (o.y0 + o.spring));
    const size_t skip = jambs || o.point < 0.0f ? 0 : 1;
    for (size_t i = skip; i + 1 + skip < in.size(); ++i) {
        const P2 a = in[i], b = in[i + 1], c = ex[i + 1], d = ex[i];
        facing(m, f.n, f.at(a.x, a.y, d1), f.at(b.x, b.y, d1), f.at(c.x, c.y, d1), f.at(d.x, d.y, d1), col);
        const Vec3 A = f.at(a.x, a.y, d0), B = f.at(b.x, b.y, d0), C = f.at(c.x, c.y, d0), D = f.at(d.x, d.y, d0);
        const Vec3 up = f.n * (d1 - d0), toMid = mid - (A + B) * 0.5f;
        facing(m, toMid, A, B, B + up, A + up, col);
        if (e1 > 0.001f) facing(m, -toMid, D, C, C + up, D + up, col);      // else it lies against the reveal
    }
}

void ring(Mesh& m, const Face& f, float u, float y, float r0, float r1, float d0, float d1, const Vec3& col, int sides, bool rim) {
    for (int i = 0; i < sides; ++i) {
        const float s = TWO_PI * (float)i / (float)sides, e = TWO_PI * (float)(i + 1) / (float)sides;
        auto at = [&](float a, float r, float d) { return f.at(u + std::sin(a) * r, y + std::cos(a) * r, d); };
        facing(m, f.n, at(s, r0, d1), at(e, r0, d1), at(e, r1, d1), at(s, r1, d1), col);
        const Vec3 away = f.u * std::sin(0.5f * (s + e)) + kUp * std::cos(0.5f * (s + e));
        facing(m, -away, at(s, r0, d0), at(e, r0, d0), at(e, r0, d1), at(s, r0, d1), col);
        if (rim) facing(m, away, at(s, r1, d0), at(e, r1, d0), at(e, r1, d1), at(s, r1, d1), col);
    }
}

void disc(Mesh& m, const Face& f, float u, float y, float r, float d, const Vec3& col, int sides) {
    for (int i = 0; i < sides; ++i) {
        const float s = TWO_PI * (float)i / (float)sides, e = TWO_PI * (float)(i + 1) / (float)sides;
        tri(m, f.n, f.at(u, y, d), f.at(u + std::sin(s) * r, y + std::cos(s) * r, d), f.at(u + std::sin(e) * r, y + std::cos(e) * r, d), col);
    }
}

void bar(Mesh& m, const Face& f, float u0, float y0, float u1, float y1, float half, float d0, float d1, const Vec3& col) {
    const float dx = u1 - u0, dy = y1 - y0, len = std::sqrt(dx * dx + dy * dy);
    if (len < 1e-4f) return;
    const float sx = -dy / len * half, sy = dx / len * half;
    const Vec3 a = f.at(u0 - sx, y0 - sy, d1), b = f.at(u1 - sx, y1 - sy, d1), c = f.at(u1 + sx, y1 + sy, d1), e = f.at(u0 + sx, y0 + sy, d1);
    const Vec3 in = f.n * (d0 - d1), side = f.u * sx + kUp * sy;
    facing(m, f.n, a, b, c, e, col);
    facing(m, -side, a, b, b + in, a + in, col);
    facing(m, side, e, c, c + in, e + in, col);
}

void tracery(Mesh& m, const Face& f, const Open& o, int lights, float d0, float d1, const Vec3& col) {
    const float t = std::max(0.06f, 0.055f * o.w), each = 2.0f * o.w / (float)lights;
    surround(m, f, o, -1.6f * t, 0.0f, d0, d1, col, 5);
    // The lights end lower than the big arch springs, which leaves room for the wheels.
    const float spring = o.spring - 0.12f * o.w;
    for (int i = 0; i < lights; ++i) {
        const float u = o.u - o.w + each * ((float)i + 0.5f);
        surround(m, f, Open{ u, o.y0, spring - 0.5f * each, 0.5f * each - t, 1.0f }, 0.0f, 1.5f * t, d0, d1 - 0.02f, col, 3, false);
        if (i) bar(m, f, u - 0.5f * each, o.y0, u - 0.5f * each, spring + 0.1f * o.w, t, d0, d1, col);
    }
    if (o.point < 0.0f) return;
    auto wheel = [&](float u, float y, float r) {
        ring(m, f, u, y, r - 1.4f * t, r, d0, d1, col, r > 0.6f ? 14 : 8, false);
        for (int k = 0; k < 4 && r > 0.6f; ++k) {
            const float a = PI * (0.25f + 0.5f * (float)k);
            ring(m, f, u + std::sin(a) * r * 0.42f, y + std::cos(a) * r * 0.42f, r * 0.27f, r * 0.27f + t, d0, d1 - 0.02f, col, 6, false);
        }
    };
    const float r = o.w * (lights > 3 ? 0.44f : 0.40f);
    wheel(o.u, o.spring + o.rise() * (o.point > 0.5f ? 0.50f : 0.46f), r);
    if (lights > 3)
        for (float s : { -1.0f, 1.0f }) wheel(o.u + s * 0.55f * o.w, spring + 0.27f * o.w, 0.24f * o.w);
}

void blocks(Mesh& m, const Face& f, float u0, float u1, float y0, float y1, float d0, float d1, float wide, float pitch, const Vec3& col) {
    const int n = std::max(1, (int)std::lround((u1 - u0) / pitch));
    const float step = (u1 - u0) / (float)n;
    for (int i = 0; i < n; ++i) {
        const float u = u0 + step * ((float)i + 0.5f);
        slab(m, f, u - 0.5f * wide, u + 0.5f * wide, y0, y1, d0, d1, col);
    }
}

void gable(Mesh& m, const Face& f, float u0, float u1, float y, float peak, float d, const Vec3& col) {
    tri(m, f.n, f.at(u0, y, d), f.at(u1, y, d), f.at(0.5f * (u0 + u1), peak, d), col);
}

void raking(Mesh& m, const Face& f, float u0, float u1, float y, float peak, float thick, float d0, float d1, const Vec3& col) {
    const float mid = 0.5f * (u0 + u1);
    for (float e : { u0, u1 }) {
        const Vec3 a = f.at(e, y, d1), b = f.at(mid, peak, d1), lift(0, thick, 0), in = f.n * (d0 - d1);
        facing(m, f.n, a, b, b + lift, a + lift, col);
        facing(m, kUp, a + lift, b + lift, b + lift + in, a + lift + in, col);
        facing(m, -kUp, a, b, b + in, a + in, col);
        facing(m, f.u * (e - mid), a, a + lift, a + lift + in, a + in, col);
    }
}

float textWidth(const char* s, float h) {
    float w = 0;
    for (; *s; ++s) w += advance(*s);
    return std::max(0.0f, w - 1.7f) * h / 6.0f;
}

void text(Mesh& m, const Face& f, float u, float y, float h, const char* s, const Vec3& col, float d0, float d1) {
    const float k = h / 6.0f, half = 0.42f * k;
    float x = u - 0.5f * textWidth(s, h);
    for (; *s; ++s) {
        // Thin letters sit on the middle of the grid; their cell is narrower.
        const float shift = advance(*s) < 3.1f ? -1.35f : 0.0f;
        const char* p = strokes(*s);
        while (*p) {
            if (*p == ' ') { ++p; continue; }
            const float a = x + ((float)(p[0] - '0') + shift) * k, b = y + (float)(p[1] - '0') * k;
            if (p[2] && p[2] != ' ') {
                const float c = x + ((float)(p[2] - '0') + shift) * k, e = y + (float)(p[3] - '0') * k;
                const float len = std::max(std::sqrt((c - a) * (c - a) + (e - b) * (e - b)), 1e-4f);
                const float ex = (c - a) / len * half * 0.9f, ey = (e - b) / len * half * 0.9f;    // closes the corners
                bar(m, f, a - ex, b - ey, c + ex, e + ey, half, d0, d1, col);
            }
            p += 2;
        }
        x += advance(*s) * k;
    }
}

void clockFace(Mesh& stone, Mesh& dark, Mesh& glow, const Face& f, float u, float y, float r, float d, float hour) {
    disc(glow, f, u, y, r, d, Vec3(.52f, .49f, .40f), 24);
    ring(stone, f, u, y, r, r * 1.18f, d - 0.1f, d + 0.10f * r + 0.03f, Vec3(.45f, .34f, .14f), 24);
    for (int i = 0; i < 12; ++i) {
        const float a = TWO_PI * (float)i / 12.0f, s = std::sin(a), c = std::cos(a);
        bar(dark, f, u + s * r * (i % 3 ? 0.80f : 0.70f), y + c * r * (i % 3 ? 0.80f : 0.70f), u + s * r * 0.93f, y + c * r * 0.93f, r * 0.035f, d, d + 0.02f, kIron);
    }
    auto hand = [&](float turn, float len, float thick) {
        const float a = TWO_PI * turn;
        bar(dark, f, u - std::sin(a) * r * 0.12f, y - std::cos(a) * r * 0.12f, u + std::sin(a) * len, y + std::cos(a) * len, thick, d, d + 0.03f + thick * 0.2f, kIron);
    };
    hand(hour / 12.0f, r * 0.55f, r * 0.05f);
    hand(hour - std::floor(hour), r * 0.82f, r * 0.03f);
}

// ================================ along a wall ================================
std::vector<Vec3> offset(const std::vector<Vec3>& path, bool closed, float d) {
    const std::vector<Vec3> k = mitres(path, closed);
    std::vector<Vec3> out = path;
    for (size_t i = 0; i < path.size(); ++i) out[i] += k[i] * d;
    return out;
}

void sweep(Mesh& m, const std::vector<Vec3>& path, bool closed, float y, const std::vector<P2>& profile, const Vec3& col) {
    const std::vector<Vec3> k = mitres(path, closed);
    const size_t n = path.size(), edges = closed ? n : n - 1;
    for (size_t i = 0; i < edges; ++i) {
        const size_t j = (i + 1) % n;
        const Vec3 out = rightOf(path[i], path[j]);
        for (size_t q = 0; q + 1 < profile.size(); ++q) {
            const P2 a = profile[q], b = profile[q + 1];
            const Vec3 up0(0, y + a.y, 0), up1(0, y + b.y, 0);
            facing(m, out * (b.y - a.y) - kUp * (b.x - a.x), path[i] + k[i] * a.x + up0, path[j] + k[j] * a.x + up0,
                   path[j] + k[j] * b.x + up1, path[i] + k[i] * b.x + up1, col);
        }
    }
}

std::vector<P2> corniceProfile(float h, float o) {
    return { { 0, 0 }, { .18f * o, .10f * h }, { .22f * o, .34f * h }, { .72f * o, .46f * h }, { .74f * o, .66f * h },
             { .84f * o, .72f * h }, { o, .92f * h }, { o, h }, { 0, h * 1.04f } };
}

void lid(Mesh& m, const std::vector<Vec3>& o, float y, const Vec3& col) {
    if (o.size() == 4) {
        const Vec3 up(0, y, 0), flat(1, 0, 1);
        facing(m, kUp, o[0] * flat + up, o[1] * flat + up, o[2] * flat + up, o[3] * flat + up, col);
        return;
    }
    Vec3 mid;
    for (const Vec3& p : o) mid += p;
    mid = mid * (1.0f / (float)o.size());
    mid.y = y;
    for (size_t i = 0; i < o.size(); ++i) {
        const Vec3& a = o[i]; const Vec3& b = o[(i + 1) % o.size()];
        tri(m, kUp, mid, Vec3(a.x, y, a.z), Vec3(b.x, y, b.z), col);
    }
}

std::vector<Vec3> rect(const Vec3& lo, const Vec3& hi) {
    return { Vec3(lo.x, 0, lo.z), Vec3(hi.x, 0, lo.z), Vec3(hi.x, 0, hi.z), Vec3(lo.x, 0, hi.z) };
}

// ============================== things of stone ===============================
void column(Mesh& m, const Vec3& base, float r, float h, Order order, const Vec3& col, int flutes) {
    const bool leafy = order == Order::Corinthian;
    const float foot = order == Order::Plain ? 0.35f * r : 0.95f * r, cap = leafy ? 2.3f * r : 1.0f * r;
    // Base: a square plinth, then two rolls with a hollow between them.
    box(m, base + Vec3(0, 0.18f * foot, 0), Vec3(1.38f * r, 0.18f * foot, 1.38f * r), col);
    lathe(m, base, { { 1.34f * r, .36f * foot }, { 1.38f * r, .48f * foot }, { 1.30f * r, .60f * foot }, { 1.12f * r, .68f * foot },
                     { 1.18f * r, .84f * foot }, { 1.02f * r, foot } }, col, 16);
    // Shaft: straight for a third, then drawn in by a sixth.
    const float y0 = foot, y1 = h - cap;
    const int sides = flutes > 0 ? 2 * flutes : 16;
    auto rim = [&](int i, float t) {
        const float a = TWO_PI * (float)i / (float)sides, taper = 1.0f - 0.16f * std::pow(saturate((t - 0.3f) / 0.7f), 1.5f);
        const float q = r * taper * (flutes > 0 && (i & 1) ? 0.92f : 1.0f);
        return base + Vec3(std::sin(a) * q, lerpf(y0, y1, t), std::cos(a) * q);
    };
    const float levels[4] = { 0.0f, 0.35f, 0.7f, 1.0f };
    for (int k = 0; k < 3; ++k)
        for (int i = 0; i < sides; ++i) {
            const Vec3 a = rim(i, levels[k]), b = rim(i + 1, levels[k]);
            const float mid = TWO_PI * ((float)i + 0.5f) / (float)sides;
            facing(m, Vec3(std::sin(mid), 0, std::cos(mid)), a, b, rim(i + 1, levels[k + 1]), rim(i, levels[k + 1]), col);
        }
    const Vec3 top = base + Vec3(0, y1, 0);
    if (!leafy) {
        lathe(m, top, { { .84f * r, 0 }, { .92f * r, .1f * cap }, { .84f * r, .2f * cap }, { .86f * r, .4f * cap }, { 1.15f * r, .66f * cap } }, col, 16);
        box(m, top + Vec3(0, .83f * cap, 0), Vec3(1.24f * r, .17f * cap, 1.24f * r), col);
        return;
    }
    lathe(m, top, { { .84f * r, 0 }, { .93f * r, .05f * cap }, { .82f * r, .1f * cap }, { .84f * r, .6f * cap }, { 1.12f * r, .86f * cap } }, col, 12);
    // Two rows of leaves that lean out and curl over, then a scroll at each corner.
    for (int k = 0; k < 16; ++k) {
        const bool upper = k >= 8;
        const float a = TWO_PI * ((float)k + (upper ? 0.5f : 0.0f)) / 8.0f, lo = upper ? .34f : .1f, hi = upper ? .72f : .42f;
        const Vec3 d(std::sin(a), 0, std::cos(a)), s(d.z, 0, -d.x);
        const Vec3 p0 = top + d * (.86f * r) + kUp * (lo * cap), p1 = top + d * (.98f * r) + kUp * (hi * cap), p2 = top + d * (1.22f * r) + kUp * ((hi - .07f) * cap);
        const Vec3 s0 = s * (.30f * r), s1 = s * (.24f * r), s2 = s * (.09f * r);
        facing(m, d, p0 - s0, p0 + s0, p1 + s1, p1 - s1, col);
        facing(m, kUp, p1 - s1, p1 + s1, p2 + s2, p2 - s2, col);
        facing(m, -kUp - d * 0.2f, p1 - s1, p1 + s1, p2 + s2, p2 - s2, col * 0.8f);
    }
    for (int k = 0; k < 4; ++k) {
        const float a = TWO_PI * ((float)k + 0.5f) / 4.0f;
        const Vec3 d(std::sin(a), 0, std::cos(a)), s(d.z, 0, -d.x), c = top + d * (1.36f * r) + kUp * (.76f * cap);
        rod(m, c - s * (.13f * r), c + s * (.13f * r), .2f * r, .2f * r, col, 6);
        beam(m, top + d * (.84f * r) + kUp * (.5f * cap), c + kUp * (.07f * cap), .09f * r, col);
    }
    box(m, top + Vec3(0, .93f * cap, 0), Vec3(1.16f * r, .07f * cap, 1.16f * r), col);
}

void pilaster(Mesh& m, const Face& f, float u, float y0, float y1, float half, float d, const Vec3& col, bool leafy) {
    const float cap = leafy ? 2.2f * half : 0.9f * half, foot = 0.8f * half;
    slab(m, f, u - 1.25f * half, u + 1.25f * half, y0, y0 + 0.5f * foot, 0, d + 0.25f * half, col);
    slab(m, f, u - 1.12f * half, u + 1.12f * half, y0 + 0.5f * foot, y0 + foot, 0, d + 0.12f * half, col);
    slab(m, f, u - half, u + half, y0 + foot, y1 - cap, 0, d, col);
    if (leafy) {
        slab(m, f, u - 0.92f * half, u + 0.92f * half, y1 - cap, y1 - 0.14f * cap, 0, d, col);
        for (int row = 0; row < 2; ++row)
            for (int k = 0; k < 3 - row; ++k) {
                const float x = u + ((float)k - 0.5f * (float)(2 - row)) * 0.66f * half, lo = y1 - cap * (0.95f - 0.36f * (float)row), hi = lo + 0.36f * cap;
                facing(m, f.n - kUp * 0.3f, f.at(x - .27f * half, lo, d + .02f), f.at(x + .27f * half, lo, d + .02f), f.at(x + .22f * half, hi, d + .3f * half), f.at(x - .22f * half, hi, d + .3f * half), col);
                facing(m, kUp, f.at(x - .22f * half, hi, d), f.at(x + .22f * half, hi, d), f.at(x + .22f * half, hi, d + .3f * half), f.at(x - .22f * half, hi, d + .3f * half), col);
            }
        for (float s : { -1.0f, 1.0f }) ring(m, f, u + s * 0.95f * half, y1 - 0.3f * cap, .06f * half, .3f * half, 0, d + .3f * half, col, 8);
    }
    slab(m, f, u - 1.25f * half, u + 1.25f * half, y1 - 0.14f * cap, y1, 0, d + 0.3f * half, col);
}

void balustrade(Mesh& m, const Face& f, float u0, float u1, float y, float d, const Vec3& col, float h) {
    const float t = 0.17f;
    slab(m, f, u0, u1, y, y + 0.2f * h, d - t, d + t, col);
    slab(m, f, u0, u1, y + 0.84f * h, y + h, d - t, d + t, col);
    // The back of it too: people walk behind these.
    const Face back(f.at(0, 0, d), -f.n);
    panel(m, back, -u1, -u0, y, y + 0.2f * h, t, col);
    panel(m, back, -u1, -u0, y + 0.84f * h, y + h, t, col);
    const int piers = std::max(1, (int)std::lround((u1 - u0) / 3.6f));
    const float bay = (u1 - u0) / (float)piers;
    for (int k = 0; k <= piers; ++k)
        box(m, f.at(u0 + bay * (float)k, y + 0.54f * h, d), Vec3(0.24f, 0.54f * h, 0.24f), col);
    for (int k = 0; k < piers; ++k) {
        const int n = std::max(1, (int)((bay - 0.6f) / 0.34f));
        for (int i = 0; i < n; ++i) {
            const Vec3 p = f.at(u0 + bay * (float)k + 0.3f + (bay - 0.6f) * ((float)i + 0.5f) / (float)n, y, d);
            lathe(m, p, { { .06f, .2f * h }, { .105f, .4f * h }, { .045f, .72f * h }, { .08f, .84f * h } }, col, 5);
        }
    }
}

void spire(Mesh& m, const Vec3& base, float r, float h, int sides, const Vec3& col, int crockets) {
    const float turn = PI / (float)sides;
    auto rim = [&](int i, float t) {
        const float a = TWO_PI * (float)i / (float)sides + turn;
        return base + Vec3(std::sin(a) * r * (1 - t), h * t, std::cos(a) * r * (1 - t));
    };
    for (int i = 0; i < sides; ++i) {
        const Vec3 a = rim(i, 0), b = rim(i + 1, 0);
        tri(m, (a + b) * 0.5f - base + kUp * (0.2f * r), a, b, base + kUp * h, col);
        // Buds up every arris: they are what makes the edge of a gothic spire ragged.
        for (int k = 0; k < crockets; ++k) {
            const float t = ((float)k + 0.6f) / ((float)crockets + 0.6f), s = r * 0.16f * (1.15f - 0.55f * t) * std::pow(8.0f / (float)std::max(crockets, 8), 0.7f);
            const Vec3 p = rim(i, t), d = normalizeSafe(Vec3(p.x - base.x, 0, p.z - base.z), Vec3(1, 0, 0));
            ball(m, p + d * (0.6f * s), Vec3(s, s, s), col, 2, 4);
        }
    }
}

void pinnacle(Mesh& m, const Vec3& base, float half, float shaft, float high, const Vec3& col) {
    box(m, base + Vec3(0, 0.5f * shaft, 0), Vec3(half, 0.5f * shaft, half), col);
    const Vec3 top = base + Vec3(0, shaft, 0);
    for (const Vec3& n : { kWest, kEast, kNorth, kSouth }) {
        const Face f(top + n * half, n);
        gable(m, f, -1.15f * half, 1.15f * half, -0.2f * half, 1.7f * half, 0.12f * half, col);
        raking(m, f, -1.25f * half, 1.25f * half, -0.2f * half, 1.7f * half, 0.25f * half, -0.4f * half, 0.25f * half, col);
        panel(m, f, -0.45f * half, 0.45f * half, -0.75f * shaft, -0.6f * half, 0.02f, col * 0.62f);
    }
    spire(m, top, 1.25f * half, high, 4, col, 2);
    ball(m, top + Vec3(0, high, 0), Vec3(.34f, .30f, .34f) * half, col, 2, 4);
}

void stoneCross(Mesh& m, const Vec3& base, const Vec3& across, float h, const Vec3& col) {
    const float t = 0.055f * h;
    const Vec3 deep = cross(kUp, across);
    block(m, base + Vec3(0, 0.5f * h, 0), across * t, kUp * (0.5f * h), deep * t, col);
    block(m, base + Vec3(0, 0.64f * h, 0), across * (0.30f * h), kUp * t, deep * (t * 0.9f), col);
}

void urn(Mesh& m, const Vec3& base, float h, const Vec3& col) {
    lathe(m, base, { { .26f * h, 0 }, { .26f * h, .08f * h }, { .09f * h, .16f * h }, { .11f * h, .26f * h }, { .32f * h, .52f * h },
                     { .33f * h, .64f * h }, { .22f * h, .72f * h }, { .27f * h, .78f * h }, { .08f * h, .9f * h }, { 0, h } }, col, 12);
}

void figure(Mesh& m, const Vec3& base, const Vec3& dir, float h, const Vec3& col, Pose pose, int fineness) {
    const Vec3 f = normalizeSafe(Vec3(dir.x, 0, dir.z), kSouth), r = cross(kUp, f);
    const int sides = fineness ? 12 : 7;
    auto at = [&](float x, float y, float z) { return base + r * (x * h) + kUp * (y * h) + f * (z * h); };
    // Drapery hangs in folds: every other side of the robe is drawn in.
    const float hem[6] = { .175f, .150f, .125f, .118f, .135f, .06f }, lift[6] = { 0, .18f, .42f, .58f, .74f, .84f };
    auto fold = [&](int i, int k) {
        const float a = TWO_PI * (float)i / (float)sides, q = hem[k] * ((i & 1) && k < 4 ? 0.84f : 1.0f);
        return at(std::sin(a) * q * (k > 3 ? 1.12f : 1.0f), lift[k], std::cos(a) * q * 0.78f);
    };
    for (int k = 0; k < 5; ++k)
        for (int i = 0; i < sides; ++i) {
            const Vec3 a = fold(i, k), b = fold(i + 1, k), c = fold(i + 1, k + 1), d = fold(i, k + 1);
            const float mid = TWO_PI * ((float)i + 0.5f) / (float)sides;
            facing(m, r * std::sin(mid) + f * std::cos(mid) + kUp * 0.15f, a, b, c, d, col);
        }
    ball(m, at(0, .925f, .01f), Vec3(.056f, .075f, .056f) * h, col, fineness ? 6 : 4, fineness ? 8 : 6);
    rod(m, at(0, .82f, 0), at(0, .88f, .005f), .035f * h, .03f * h, col, 6);
    auto limb = [&](float s, const Vec3& elbow, const Vec3& hand) {
        const Vec3 shoulder = at(s * .13f, .785f, 0);
        rod(m, shoulder, elbow, .044f * h, .036f * h, col, 6);
        rod(m, elbow, hand, .036f * h, .024f * h, col, 6);
        ball(m, hand, Vec3(.026f, .026f, .026f) * h, col, 3, 5);
    };
    const Vec3 restL = at(-.17f, .60f, .02f), handL = at(-.10f, .52f, .13f), restR = at(.17f, .60f, .02f), handR = at(.10f, .52f, .13f);
    switch (pose) {
    case Pose::Still: limb(-1, restL, handL); limb(1, restR, handR); break;
    case Pose::Blessing: limb(-1, restL, handL); limb(1, at(.20f, .66f, .08f), at(.19f, .86f, .14f)); break;
    case Pose::Reaching: limb(-1, restL, handL); limb(1, at(.24f, .84f, .06f), at(.32f, 1.02f, .12f)); break;
    case Pose::Reading:
        limb(-1, restL, at(-.05f, .60f, .19f)); limb(1, restR, at(.05f, .60f, .19f));
        for (float s : { -1.0f, 1.0f }) block(m, at(s * .055f, .635f, .21f), r * (.055f * h), kUp * (.02f * h) + f * (.05f * h * 0.4f), cross(r, normalize(kUp * .02f + f * .02f)) * (.007f * h), col);
        break;
    case Pose::Scales: {
        const Vec3 up = at(-.30f, 1.00f, .08f), hand = at(.21f, .50f, .10f);
        limb(-1, at(-.23f, .84f, .04f), up);
        limb(1, restR, hand);
        block(m, up + kUp * (.03f * h), r * (.17f * h), kUp * (.008f * h), f * (.008f * h), col);
        for (float s : { -1.0f, 1.0f }) {
            const Vec3 tip = up + r * (s * .16f * h) + kUp * (.03f * h), pan = tip - kUp * (.21f * h);
            for (float q : { -1.0f, 0.0f, 1.0f }) beam(m, tip, pan + r * (q * .05f * h) + f * ((q == 0.0f ? .06f : -.03f) * h), .003f * h, col);
            lathe(m, pan - kUp * (.025f * h), { { 0, 0 }, { .05f * h, .008f * h }, { .068f * h, .028f * h }, { 0, .022f * h } }, col, 10);
        }
        block(m, hand - kUp * (.21f * h), r * (.013f * h), kUp * (.25f * h), f * (.005f * h), col);
        block(m, hand + kUp * (.03f * h), r * (.055f * h), kUp * (.009f * h), f * (.012f * h), col);
        break; }
    }
}

void lion(Mesh& m, const Vec3& base, const Vec3& dir, float h, const Vec3& col) {
    const Vec3 f = normalizeSafe(dir, kSouth), r = cross(kUp, f);
    auto at = [&](float x, float y, float z) { return base + r * (x * h) + kUp * (y * h) + f * (z * h); };
    // Lying down with its head up. Limbs are bars; ball() is square to the axes, so
    // the round parts are kept as thick as they are wide.
    rod(m, at(0, .33f, -.95f), at(0, .42f, .25f), .27f * h, .31f * h, col, 10);
    ball(m, at(0, .30f, -.92f), Vec3(.32f, .30f, .32f) * h, col, 6, 10);
    ball(m, at(0, .62f, .38f), Vec3(.34f, .36f, .34f) * h, col, 6, 10);        // mane
    ball(m, at(0, .76f, .60f), Vec3(.20f, .20f, .20f) * h, col, 6, 8);
    rod(m, at(0, .71f, .66f), at(0, .69f, .86f), .13f * h, .10f * h, col, 8);
    for (float s : { -1.0f, 1.0f }) {
        rod(m, at(s * .22f, .11f, .15f), at(s * .20f, .09f, 1.0f), .12f * h, .09f * h, col, 7);
        rod(m, at(s * .30f, .12f, -.95f), at(s * .34f, .09f, -.35f), .14f * h, .09f * h, col, 7);
        ball(m, at(s * .15f, .95f, .50f), Vec3(.06f, .07f, .06f) * h, col, 3, 6);
    }
    rod(m, at(.1f, .10f, -1.15f), at(.45f, .07f, -.7f), .05f * h, .04f * h, col, 6);
}

} // namespace nyb
} // namespace pm
