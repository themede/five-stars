#include "NyShopsKit.h"
#include <algorithm>
#include <cstdio>
#include <cstring>

namespace pm {
namespace nyshop {

// ================================= the pen ===================================
Pen Pen::in(float x, float y, float z, int quarters) const {
    // By whole quarters, without a sine: a solid's box must come out exactly square.
    static const float c4[4] = { 1, 0, -1, 0 }, s4[4] = { 0, 1, 0, -1 };
    const float c = c4[quarters & 3], s = s4[quarters & 3];
    Pen p = *this;
    p.f.o = f.at(x, y, z);
    p.f.z = f.x * s + f.z * c;
    p.f.x = f.x * c - f.z * s;
    return p;
}
Pen Pen::turned(float x, float y, float z, float yaw) const {
    Pen p = *this;
    p.f.o = f.at(x, y, z);
    p.f.z = f.x * std::sin(yaw) + f.z * std::cos(yaw);
    p.f.x = f.x * std::cos(yaw) - f.z * std::sin(yaw);
    return p;
}

void Pen::slab(SimpleMeshData& m, float x0, float x1, float y0, float y1, float z0, float z1, const Vec3& col, int faces) {
    const float hx = .5f * (x1 - x0), hy = .5f * (y1 - y0), hz = .5f * (z1 - z0);
    if (hx < 1e-4f || hy < 1e-4f || hz < 1e-4f) return;
    const Vec3 c = f.at(x0 + hx, y0 + hy, z0 + hz), X = f.x * hx, Y(0, hy, 0), Z = f.z * hz;
    auto side = [&](int bit, const Vec3& o, const Vec3& u, const Vec3& v) {
        if (faces & bit) nymesh::facing(m, o, c + o - u - v, c + o + u - v, c + o + u + v, c + o - u + v, col);
    };
    side(Right, X, Z, Y); side(Left, -X, Z, Y);
    side(Front, Z, X, Y); side(Back, -Z, X, Y);
    side(Top, Y, X, Z);   side(Under, -Y, X, Z);
}
void Pen::sheet(SimpleMeshData& m, const Vec3& out, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col, bool both) {
    const Vec3 n = f.dir(out.x, out.y, out.z), A = at(a), B = at(b), C = at(c), D = at(d);
    nymesh::facing(m, n, A, B, C, D, col);
    if (both) nymesh::facing(m, -n, A, B, C, D, col * .8f);
}
void Pen::floor(NySkin s, float x0, float x1, float z0, float z1, float y, const Vec3& col, bool down) {
    if (x1 - x0 < 1e-3f || z1 - z0 < 1e-3f) return;
    sheet(of(s), Vec3(0, down ? -1.0f : 1.0f, 0), Vec3(x0, y, z0), Vec3(x1, y, z0), Vec3(x1, y, z1), Vec3(x0, y, z1), col);
}
void Pen::face(SimpleMeshData& m, float x0, float x1, float y0, float y1, float z, const Vec3& col, float side) {
    sheet(m, Vec3(0, 0, side), Vec3(x0, y0, z), Vec3(x1, y0, z), Vec3(x1, y1, z), Vec3(x0, y1, z), col);
}

namespace {
// Two directions square to d; the first lies level when it can.
void across(const Vec3& d, const Vec3& level, Vec3& u, Vec3& v) {
    u = normalizeSafe(cross(std::fabs(d.y) > .9f ? level : Vec3(0, 1, 0), d), Vec3(1, 0, 0));
    v = cross(d, u);
}
Vec3 rim(const Vec3& u, const Vec3& v, float r, int i, int sides) {
    const float t = TWO_PI * ((float)(i % sides) + .5f) / (float)sides;
    return u * (std::cos(t) * r) + v * (std::sin(t) * r);
}
}

void Pen::pipe(SimpleMeshData& m, const Vec3& a, const Vec3& b, float ra, float rb, const Vec3& col, int sides) {
    const Vec3 A = at(a), B = at(b), d = normalizeSafe(B - A, Vec3(0, 1, 0));
    Vec3 u, v;
    across(d, f.x, u, v);
    for (int i = 0; i < sides; ++i) {
        const Vec3 p = rim(u, v, 1, i, sides), q = rim(u, v, 1, i + 1, sides);
        nymesh::facing(m, p + q, A + p * ra, A + q * ra, B + q * rb, B + p * rb, col);
    }
}
void Pen::disc(SimpleMeshData& m, const Vec3& c, const Vec3& axis, float r, const Vec3& col, int sides) {
    const Vec3 C = at(c), n = normalizeSafe(f.dir(axis.x, axis.y, axis.z), Vec3(0, 1, 0));
    Vec3 u, v;
    across(n, f.x, u, v);
    // From one corner of the rim: two triangles fewer than a fan about the middle.
    for (int i = 1; i + 1 < sides; ++i) nymesh::tri(m, n, C + rim(u, v, r, 0, sides), C + rim(u, v, r, i, sides), C + rim(u, v, r, i + 1, sides), col);
}
void Pen::turnedOn(NySkin s, float x, float y, float z, const std::vector<nymesh::Ring>& r, const Vec3& col, int sides) {
    nymesh::lathe(of(s), f.at(x, y, z), r, col, sides);
}
void Pen::ball(NySkin s, float x, float y, float z, float hx, float hy, float hz, const Vec3& col, int rings, int sides) {
    const bool aside = std::fabs(f.x.z) > .7f;                 // looking east or west, x and z change places
    nymesh::ball(of(s), f.at(x, y, z), Vec3(aside ? hz : hx, hy, aside ? hx : hz), col, rings, sides);
}

void Pen::solid(float x0, float x1, float y0, float y1, float z0, float z1, Surface s) {
    const float hx = .5f * (x1 - x0), hz = .5f * (z1 - z0);
    m_out->solid(f.at(.5f * (x0 + x1), .5f * (y0 + y1), .5f * (z0 + z1)),
                 Vec3(std::fabs(f.x.x) * hx + std::fabs(f.z.x) * hz, .5f * (y1 - y0), std::fabs(f.x.z) * hx + std::fabs(f.z.z) * hz), s);
}
void Pen::lamp(float x, float y, float z, const Vec3& col, float power, float range) {
    m_out->lamps.push_back({ f.at(x, y, z), col, power, range, 80, 22 });
}
void Pen::seat(float x, float z, float faceX, float faceZ, const char* name) {
    NyPlace p;
    p.use = NyUse::Seat;
    p.pos = f.at(x, 0, z);
    p.pos.y = 0;
    p.radius = .9f;
    const Vec3 d = f.dir(faceX, 0, faceZ);
    p.yaw = std::atan2(d.x, d.z);
    std::snprintf(p.name, sizeof p.name, "%s", name);
    m_out->places.push_back(p);
}

// ================================ lettering ==================================
namespace {
// Lines through the points of a grid four wide and six high, a new line after a
// space: "0626 1610" is a T with its foot. Cut corners, as a sign painter cuts them.
const char* glyph(char c) {
    static const char* const letters[26] = {
        "0004264440 0242", "00063645443303 3342413000", "4536160501103041", "00063645413000", "46060040 0333", "460600 0333",
        "45361605011030414323", "0006 4640 0343", "2026", "4641301001", "0006 4602 1340", "060040", "0006234640", "00064046",
        "103041453616050110", "00063645443303", "103041453616050110 2240", "00063645443303 2340", "453616050413334241301001",
        "0646 2620", "060110304146", "062046", "0610243046", "0640 4600", "0623 4623 2320", "06460040" };
    static const char* const figures[10] = {
        "103041453616050110", "152620", "05163645440040", "0516364544334241301001 1333", "30360242", "460604344341301001",
        "4536160501103041423303", "064610", "13040516364544331302011030414233", "0110304145361605041343" };
    if (c >= 'a' && c <= 'z') c = (char)(c - 32);
    if (c >= 'A' && c <= 'Z') return letters[c - 'A'];
    if (c >= '0' && c <= '9') return figures[c - '0'];
    switch (c) {
    case '&':  return "400415263502011020 2042";
    case '\'': return "2624";
    case '.':  return "2021";
    case ',':  return "2110";
    case '-':  return "1333";
    case '!':  return "2622 2120";
    case '$':  return "453616050413334241301001 2620";
    case '/':  return "0046";
    case '+':  return "1333 2422";
    case ':':  return "2221 2524";
    default:   return "";
    }
}
bool slim(char c) { return c == 'I' || c == 'i' || c == '\'' || c == '.' || c == '!' || c == ',' || c == ':'; }
}

float textWidth(const char* s, float high, const Type& t) {
    const float w = .62f * high * t.wide, gap = t.gap * high;
    float total = -gap;
    for (; *s; ++s) total += (*s == ' ' ? .55f * w : slim(*s) ? .30f * w : w) + gap;
    return std::max(total, 0.0f);
}

void Pen::textOn(SimpleMeshData& m, const char* s, const Vec3& c, const Vec3& right, const Vec3& up, float high, const Vec3& col, const Type& t) {
    const float w = .62f * high * t.wide, gap = t.gap * high, half = .5f * t.weight * high;
    const Vec3 R = f.dir(right.x, right.y, right.z), U = f.dir(up.x, up.y, up.z), n = normalizeSafe(cross(U, R), Vec3(0, 1, 0));
    Vec3 pen = at(c) - R * (.5f * textWidth(s, high, t)) - U * (.5f * high);
    for (; *s; ++s) {
        const bool thin = slim(*s);
        const char* g = glyph(*s);
        auto point = [&](const char* q) {
            const float y = (float)(q[1] - '0') / 6.0f * high;
            const float x = .25f * w * (float)(q[0] - '0') - (thin ? .35f * w : 0.0f) + t.slant * y;
            return pen + R * x + U * y;
        };
        while (*g) {
            Vec3 a = point(g);
            g += 2;
            while (*g && *g != ' ') {
                const Vec3 b = point(g), d = normalizeSafe(b - a, U), e = cross(n, d) * half;
                // A little longer at each end, so corners close.
                nymesh::facing(m, n, a - d * (.7f * half) - e, a - d * (.7f * half) + e, b + d * (.7f * half) + e, b + d * (.7f * half) - e, col);
                a = b;
                g += 2;
            }
            while (*g == ' ') ++g;
        }
        pen += R * ((*s == ' ' ? .55f * w : thin ? .30f * w : w) + gap);
    }
}
void Pen::text(SimpleMeshData& m, const char* s, float x, float y, float z, float high, const Vec3& col, const Type& t, float side) {
    // Who looks along -z has -x on his right.
    textOn(m, s, Vec3(x, y, z), Vec3(-side, 0, 0), Vec3(0, 1, 0), high, col, t);
}

// ================================ the shop ===================================
Pen Shop::wall(float side, float za, float zb, float off) {
    const float s = side * a;
    return pen().in(s * (half - off), 0, .5f * (za + zb), s > 0 ? 3 : 1);
}
Pen Shop::back(float xa, float xb, float off) { return pen().in(.5f * (xa + xb), 0, z1 - off, 2); }
Pen Shop::street(float xa, float xb, float z) { return pen().in(.5f * (xa + xb), 0, z, 0); }

void Shop::counterAt(float x, float z, float fx, float fz) {
    NyPlace p;
    p.use = NyUse::Shop;
    p.id = (int)kind;
    p.pos = f.at(x, 0, z);
    p.radius = 1.3f;
    const Vec3 d = f.dir(fx, 0, fz);
    p.yaw = std::atan2(d.x, d.z);
    std::snprintf(p.name, sizeof p.name, "%s", name);
    out->places.push_back(p);
}

} // namespace nyshop
} // namespace pm
