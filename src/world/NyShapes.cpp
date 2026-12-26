// NyShapes.cpp - see NyShapes.h.
#include "NyShapes.h"
#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace pm {
namespace nymesh {
namespace {

float chance(uint32_t& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s >> 8) * (1.0f / 16777216.0f); }

// Turns the light of the last sheet: a corner gets the normal of the face it borders.
void light(SimpleMeshData& m, size_t first, const Vec3& c, const Vec3& n0, const Vec3& n1, const Vec3& across) {
    for (size_t v = first; v < m.verts.size(); ++v) {
        const float t = dot(m.verts[v].pos - c, across);
        m.verts[v].nrm = t > 0.0f ? n1 : n0;
    }
}

// A sheet of (n + 1) x (rows) points, already in place: normals from the neighbours, corners shared.
// Rows run upwards, points to the right; the first and the last column are the same place.
void cloth(SimpleMeshData& m, const std::vector<Vec3>& p, int n, int rows, float girth, const Vec3& col, bool closedTop) {
    const uint32_t first = (uint32_t)m.verts.size(), row = (uint32_t)n + 1;
    auto at = [&](int i, int j) { return p[(size_t)j * row + (size_t)((i + n) % n)]; };
    float up = 0.0f;
    for (int j = 0; j < rows; ++j) {
        if (j) up += length(at(0, j) - at(0, j - 1));
        for (int i = 0; i <= n; ++i) {
            const Vec3 u = at(i + 1, j) - at(i - 1, j), v = at(i, std::min(rows - 1, j + 1)) - at(i, std::max(0, j - 1));
            SimpleVertex s;
            s.pos = at(i, j);
            s.nrm = normalizeSafe(cross(u, v), Vec3(0, 1, 0));
            s.col = col;
            const Vec3 t = normalizeSafe(u, Vec3(1, 0, 0));
            s.tan[0] = (int8_t)std::lround(t.x * 127); s.tan[1] = (int8_t)std::lround(t.y * 127); s.tan[2] = (int8_t)std::lround(t.z * 127); s.tan[3] = 127;
            s.uv[0] = girth * (float)i / (float)n; s.uv[1] = up;
            m.verts.push_back(s);
        }
    }
    for (int j = 0; j + 1 < rows; ++j)
        for (int i = 0; i < n; ++i) {
            const uint32_t a = first + (uint32_t)j * row + (uint32_t)i, b = a + 1, d = a + row, e = d + 1;
            if (closedTop && j + 2 == rows) m.idx.insert(m.idx.end(), { a, b, d });
            else m.idx.insert(m.idx.end(), { a, b, e, a, e, d });
        }
}

} // namespace

void sack(SimpleMeshData& m, const Vec3& c, float r, float h, const Vec3& col) {
    uint32_t s = (uint32_t)(int32_t)std::lround(c.x * 97.0f) * 73856093u ^ (uint32_t)(int32_t)std::lround(c.z * 89.0f) * 19349663u ^ (uint32_t)(int32_t)std::lround(c.y * 71.0f + r * 900.0f) * 83492791u;
    s = s * 2654435761u + 0x9e3779b9u;
    if (!s) s = 1;
    const int n = 10, rows = 7;
    const float a = TWO_PI * chance(s), b = TWO_PI * chance(s), e = TWO_PI * chance(s), way = TWO_PI * chance(s), lean = r * (.12f + .22f * chance(s));
    const float full = .9f + .2f * chance(s), oval = .10f + .08f * chance(s);
    //                    how wide, how high, how deep the folds
    struct Row { float r, y, fold; };
    const Row line[rows] = { { .76f, 0, .02f }, { 1.02f, .22f, .03f }, { 1.0f, .48f, .05f }, { .72f, .74f, .11f }, { .34f, .91f, .20f }, { .13f, 1.0f, .10f }, { .27f, 1.14f, .30f } };
    std::vector<Vec3> p;
    p.reserve(rows * (n + 1));
    for (int j = 0; j < rows; ++j) {
        const Row& w = line[j];
        const float belly = w.r > .6f ? 1.0f : 0.0f;
        for (int i = 0; i <= n; ++i) {
            const float t = TWO_PI * (float)i / (float)n;
            // What is inside pushes out here and there; the folds run up to the knot.
            const float push = belly * (oval * std::sin(2 * t + a) + .07f * std::sin(3 * t + b + 4.0f * w.y) + .05f * std::sin(5 * t + e - 7.0f * w.y));
            const float k = r * w.r * (w.y > .1f && w.y < .6f ? full : 1.0f) * (1.0f + push + w.fold * ((i & 1) ? 1.0f : -1.0f));
            const float off = lean * w.y * w.y;
            p.push_back(c + Vec3(k * std::sin(t) + off * std::sin(way), h * w.y * (1.0f + belly * .05f * std::sin(t + b)), k * std::cos(t) + off * std::cos(way)));
        }
    }
    cloth(m, p, n, rows, TWO_PI * r, col, false);
}

void hung(SimpleMeshData& m, Vec3 a, Vec3 b, Vec3 c, Vec3 d, const Vec3& out, float slack, const Vec3& col) {
    if (dot(cross(b - a, d - a), out) < 0) { std::swap(a, b); std::swap(c, d); }
    uint32_t s = (uint32_t)(int32_t)std::lround(a.x * 31.0f) * 73856093u ^ (uint32_t)(int32_t)std::lround(a.z * 37.0f) * 19349663u ^ (uint32_t)(int32_t)std::lround(a.y * 41.0f) * 83492791u;
    s = s * 2654435761u + 0x9e3779b9u;
    if (!s) s = 1;
    const float wide = length(b - a), high = length(d - a), wind = .45f + .75f * chance(s), p0 = TWO_PI * chance(s), p1 = TWO_PI * chance(s), bow = .4f * slack * (.5f + chance(s));
    const int nx = std::max(2, std::min(5, (int)std::lround(wide / .75f))), ny = std::max(2, std::min(4, (int)std::lround(high / 1.1f)));
    const Vec3 n = normalizeSafe(out, Vec3(0, 0, 1));
    auto at = [&](float u, float v) {
        const float e = std::sin(PI * clampf(u, 0, 1)), h = std::sin(PI * (.06f + .88f * clampf(v, 0, 1)));   // fast along the poles, looser at head and foot
        const float fold = .22f * std::sin(u * 9.0f + v * 2.6f + p0) + .14f * std::sin(u * 4.0f - v * 7.0f + p1);
        return lerp(lerp(a, b, u), lerp(d, c, u), v) + n * (slack * wind * std::sqrt(std::max(0.0f, e)) * (h + fold * e)) + Vec3(0, bow * e * (1.0f - v) * (1.0f - v), 0);
    };
    for (int side = 0; side < 2; ++side) {
        const uint32_t first = (uint32_t)m.verts.size(), row = (uint32_t)nx + 1;
        for (int j = 0; j <= ny; ++j)
            for (int i = 0; i <= nx; ++i) {
                const float u = (float)i / (float)nx, v = (float)j / (float)ny, step = .04f;
                const Vec3 along = at(std::min(1.0f, u + step), v) - at(std::max(0.0f, u - step), v), up = at(u, std::min(1.0f, v + step)) - at(u, std::max(0.0f, v - step));
                SimpleVertex q;
                q.pos = at(u, v);
                q.nrm = normalizeSafe(cross(along, up), n) * (side ? -1.0f : 1.0f);
                q.col = col * (side ? .82f : 1.0f);
                const Vec3 t = normalizeSafe(along, Vec3(1, 0, 0));
                q.tan[0] = (int8_t)std::lround(t.x * 127); q.tan[1] = (int8_t)std::lround(t.y * 127); q.tan[2] = (int8_t)std::lround(t.z * 127); q.tan[3] = side ? -127 : 127;
                q.uv[0] = wide * u; q.uv[1] = high * v;
                m.verts.push_back(q);
            }
        for (uint32_t j = 0; j < (uint32_t)ny; ++j)
            for (uint32_t i = 0; i < (uint32_t)nx; ++i) {
                const uint32_t p = first + j * row + i, q = p + 1, x = p + row, y = x + 1;
                if (side) m.idx.insert(m.idx.end(), { p, y, q, p, x, y });
                else m.idx.insert(m.idx.end(), { p, q, y, p, y, x });
            }
    }
}

void tyre(SimpleMeshData& m, const Vec3& c, const Vec3& axis, float r0, float r1, float thick, const Vec3& col, int sides) {
    const Vec3 d = normalizeSafe(axis, Vec3(0, 1, 0)), x = normalizeSafe(cross(std::fabs(d.y) > .9f ? Vec3(1, 0, 0) : Vec3(0, 1, 0), d), Vec3(1, 0, 0)), y = cross(d, x);
    const float mid = .5f * (r0 + r1), deep = .5f * (r1 - r0), wide = .5f * thick;
    const uint32_t first = (uint32_t)m.verts.size(), row = (uint32_t)sides + 1;
    const int round = deep < .03f ? 3 : 4;                                  // a bicycle's is a wedge, nobody sees more of it
    for (int j = 0; j <= round; ++j) {
        const float e = TWO_PI * (float)j / (float)round;                              // tread, one side, the rim, the other side
        const float out = std::cos(e), off = std::sin(e);
        for (int i = 0; i <= sides; ++i) {
            const float t = TWO_PI * (float)i / (float)sides;
            const Vec3 o = x * std::cos(t) + y * std::sin(t), along = y * std::cos(t) - x * std::sin(t);
            SimpleVertex s;
            s.pos = c + o * (mid + deep * out) + d * (wide * off);
            s.nrm = o * out + d * off;
            s.col = col;
            s.tan[0] = (int8_t)std::lround(along.x * 127); s.tan[1] = (int8_t)std::lround(along.y * 127); s.tan[2] = (int8_t)std::lround(along.z * 127); s.tan[3] = 127;
            s.uv[0] = TWO_PI * mid * (float)i / (float)sides; s.uv[1] = 1.5f * deep * (float)j;
            m.verts.push_back(s);
        }
    }
    for (uint32_t j = 0; j < (uint32_t)round; ++j)
        for (uint32_t i = 0; i < (uint32_t)sides; ++i) {
            const uint32_t a = first + j * row + i, b = a + 1, u = a + row, v = u + 1;
            m.idx.insert(m.idx.end(), { a, b, v, a, v, u });
        }
}

void dressed(SimpleMeshData& m, const Vec3& c, const Vec3& x, const Vec3& y, const Vec3& z, float cut, const Vec3& col, bool under) {
    const float lx = length(x), ly = length(y), lz = length(z);
    cut = std::min(cut, .45f * std::min(lx, std::min(ly, lz)));
    if (cut < .002f) { block(m, c, x, y, z, col); return; }
    const Vec3 ux = x * (1.0f / lx), uy = y * (1.0f / ly), uz = z * (1.0f / lz);
    const float hx = lx - cut, hz = lz - cut, top = ly - cut, low = under ? -(ly - cut) : -ly;
    auto at = [&](float a, float b, float d) { return c + ux * a + uy * b + uz * d; };
    // Four sides, and the cut corner after each.
    const Vec3 n[4] = { uz, ux, -uz, -ux }, r[4] = { ux, -uz, -ux, uz };
    const float out[4] = { lz, lx, lz, lx }, half[4] = { hx, hz, hx, hz };
    auto on = [&](int i, float along, float up, float off) { return c + n[i] * (out[i] + off) + r[i] * along + uy * up; };
    for (int i = 0; i < 4; ++i) {
        const int k = (i + 1) & 3;
        facing(m, n[i], on(i, -half[i], low, 0), on(i, half[i], low, 0), on(i, half[i], top, 0), on(i, -half[i], top, 0), col);
        // The corner between this side and the next: seen at 45 degrees, lit from one to the other.
        size_t first = m.verts.size();
        const Vec3 a0 = on(i, half[i], low, 0), a1 = on(i, half[i], top, 0), b0 = on(k, -half[k], low, 0), b1 = on(k, -half[k], top, 0);
        facing(m, n[i] + n[k], a0, b0, b1, a1, col);
        light(m, first, (a0 + b0) * .5f, n[i], n[k], n[k] - n[i]);
        for (int e = under ? 0 : 1; e < 2; ++e) {
            const Vec3 v = e ? uy : -uy;
            const float edge = e ? top : low, end = e ? ly : -ly;
            first = m.verts.size();
            const Vec3 p0 = on(i, -half[i], edge, 0), p1 = on(i, half[i], edge, 0), q1 = on(i, half[i], end, -cut), q0 = on(i, -half[i], end, -cut);
            facing(m, n[i] + v, p0, p1, q1, q0, col);
            light(m, first, (p0 + q0) * .5f, n[i], v, v - n[i]);
            // The little triangle where three cuts meet.
            first = m.verts.size();
            const Vec3 t0 = on(i, half[i], edge, 0), t1 = on(k, -half[k], edge, 0), t2 = on(i, half[i], end, -cut);
            tri(m, n[i] + n[k] + v, t0, t1, t2, col);
            for (size_t w = first; w < m.verts.size(); ++w) {
                const Vec3& p = m.verts[w].pos;
                m.verts[w].nrm = lengthSq(p - t0) < 1e-8f ? n[i] : lengthSq(p - t1) < 1e-8f ? n[k] : v;
            }
        }
    }
    facing(m, uy, at(-hx, ly, hz), at(hx, ly, hz), at(hx, ly, -hz), at(-hx, ly, -hz), col);
    if (under) facing(m, -uy, at(-hx, -ly, hz), at(hx, -ly, hz), at(hx, -ly, -hz), at(-hx, -ly, -hz), col);
}

void dressed(SimpleMeshData& m, const Vec3& c, const Vec3& h, float cut, const Vec3& col, bool under) {
    dressed(m, c, Vec3(h.x, 0, 0), Vec3(0, h.y, 0), Vec3(0, 0, h.z), cut, col, under);
}

void capping(SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& right, float half, float over, float thick, const Vec3& col) {
    // Seen from the end: a drip edge, a short upright face, a slope, a flat ridge.
    const Vec3 up(0, 1, 0);
    const float w = half + over, face = thick * .55f, ridge = w * .30f;
    struct P { float r, y; };
    const P line[8] = { { half - .01f, 0 }, { w, 0 }, { w, face }, { ridge, thick }, { -ridge, thick }, { -w, face }, { -w, 0 }, { -half + .01f, 0 } };
    for (int i = 0; i < 7; ++i) {
        const P p = line[i], q = line[i + 1];
        const Vec3 out = right * (q.y - p.y) + up * (p.r - q.r);
        facing(m, out, a + right * p.r + up * p.y, b + right * p.r + up * p.y, b + right * q.r + up * q.y, a + right * q.r + up * q.y, i == 0 || i == 6 ? col * .6f : col);
    }
    for (const Vec3* e : { &a, &b }) {
        const Vec3 out = e == &a ? a - b : b - a;
        facing(m, out, *e - right * w, *e + right * w, *e + right * w + up * face, *e - right * w + up * face, col);
        facing(m, out, *e - right * w + up * face, *e + right * w + up * face, *e + right * ridge + up * thick, *e - right * ridge + up * thick, col);
    }
}

// Stone out of a quarry is flat faces with worn edges, and each face is where it came away along a
// crack. So it is made as it was: a lump cut by planes, then every edge and corner taken off.
namespace {
struct Cut { Vec3 n; float d; };
struct Facet { std::vector<Vec3> p; std::vector<int> by; };           // by[k]: the plane behind the edge from p[k] to p[k + 1]

bool cutOut(const std::vector<Cut>& cut, std::vector<Facet>& face) {
    face.assign(cut.size(), Facet());
    for (size_t i = 0; i < cut.size(); ++i) {
        const Vec3 n = cut[i].n, u = normalizeSafe(cross(std::fabs(n.y) > .9f ? Vec3(1, 0, 0) : Vec3(0, 1, 0), n), Vec3(1, 0, 0)), v = cross(n, u), o = n * cut[i].d;
        Facet a{ { o - u * 4.0f - v * 4.0f, o + u * 4.0f - v * 4.0f, o + u * 4.0f + v * 4.0f, o - u * 4.0f + v * 4.0f }, { -1, -1, -1, -1 } };
        for (size_t j = 0; j < cut.size() && a.p.size() > 2; ++j) {
            if (j == i) continue;
            Facet b;
            const size_t c = a.p.size();
            for (size_t k = 0; k < c; ++k) {
                const Vec3 &p = a.p[k], &q = a.p[(k + 1) % c];
                const float dp = dot(cut[j].n, p) - cut[j].d, dq = dot(cut[j].n, q) - cut[j].d;
                if (dp <= 0) {
                    b.p.push_back(p); b.by.push_back(a.by[k]);
                    if (dq > 0) { b.p.push_back(lerp(p, q, dp / (dp - dq))); b.by.push_back((int)j); }
                } else if (dq <= 0) { b.p.push_back(lerp(p, q, dp / (dp - dq))); b.by.push_back(a.by[k]); }
            }
            a = std::move(b);
        }
        if (a.p.size() > 2) face[i] = std::move(a);
        for (int by : face[i].by) if (by < 0) return false;             // open to infinity
    }
    return true;
}
} // namespace

void rock(SimpleMeshData& m, const Vec3& c, const Vec3& half, uint32_t seed, const Vec3& col, int sides) {
    const int round = sides >= 10 ? 5 : 4, shoulders = sides >= 10 ? 4 : 3, extra = sides >= 10 ? 3 : 1;
    seed = seed * 2654435761u + 0x9e3779b9u;
    std::vector<Cut> cut;
    std::vector<Facet> face;
    for (int go = 0; go < 6; ++go) {                                    // now and then two cuts meet on a hair: take the next stone
        if (!seed) seed = 1;
        cut.clear();
        auto add = [&](float a, float y, float d) { cut.push_back({ normalizeSafe(Vec3(std::sin(a), y, std::cos(a)), Vec3(0, 1, 0)), d }); };
        const float turn = TWO_PI * chance(seed);
        cut.push_back({ Vec3(0, -1, 0), .30f });                        // what it lies on, never seen
        for (int i = 0; i < round; ++i) { const float a = chance(seed), y = chance(seed), d = chance(seed); add(turn + TWO_PI * ((float)i + .55f * (a - .5f)) / (float)round, -.12f + .42f * y, .80f + .20f * d); }
        for (int i = 0; i < shoulders; ++i) { const float a = chance(seed), y = chance(seed), d = chance(seed); add(turn + TWO_PI * ((float)i + .5f + .8f * (a - .5f)) / (float)shoulders, .45f + .70f * y, .84f + .18f * d); }
        { const float a = chance(seed), y = chance(seed); add(TWO_PI * a, 2.6f + 3.0f * y, .82f); }
        for (int i = 0; i < extra; ++i) { const float a = chance(seed), y = chance(seed), d = chance(seed); add(TWO_PI * a, .1f + 1.3f * y, .88f + .12f * d); }
        for (int i = 0; i < 4; ++i) add(turn + .4f + HALF_PI * (float)i, .02f, 1.16f);
        if (!cutOut(cut, face)) continue;
        bool whole = true;                                              // every edge known from both sides
        for (size_t i = 0; i < face.size() && whole; ++i)
            for (int by : face[i].by) { int back = 0; for (int q : face[(size_t)by].by) back += q == (int)i; whole = whole && back == 1; }
        if (whole) break;
    }
    float top = .1f;
    for (const Facet& a : face) for (const Vec3& p : a.p) top = std::max(top, p.y);
    const Vec3 scale(half.x, half.y / top, half.z);                     // people sit on some of them: the top stays where it was asked for
    const float wear = .07f * std::min(half.x, std::min(half.y, half.z)) + .012f;

    struct Look { Vec3 n, u, v, col; std::vector<Vec3> p; };
    std::vector<Look> look(face.size());
    for (size_t i = 0; i < face.size(); ++i) {
        const Facet& a = face[i];
        if (a.p.empty()) continue;
        Look& l = look[i];
        l.n = normalizeSafe(Vec3(cut[i].n.x / scale.x, cut[i].n.y / scale.y, cut[i].n.z / scale.z), cut[i].n);
        l.u = normalizeSafe(cross(std::fabs(l.n.y) > .9f ? Vec3(0, 0, 1) : Vec3(0, 1, 0), l.n), Vec3(1, 0, 0));
        l.v = cross(l.n, l.u);
        l.col = col * (.90f + .20f * chance(seed));
        Vec3 mid;
        for (const Vec3& p : a.p) { l.p.push_back(Vec3(p.x * scale.x, p.y * scale.y, p.z * scale.z)); mid += l.p.back(); }
        mid = mid * (1.0f / (float)a.p.size());
        for (Vec3& p : l.p) p = p + (mid - p) * std::min(.42f, wear / std::max(1e-3f, length(mid - p)));
    }
    auto put = [&](const Vec3& p, const Look& frame, const Look& own) {
        SimpleVertex q;
        q.pos = c + p; q.nrm = own.n;
        q.col = own.col * (.80f + .24f * clampf(p.y / std::max(.1f, half.y), 0, 1));       // damp and dark at the foot, bleached on the shoulders
        q.tan[0] = (int8_t)std::lround(frame.u.x * 127); q.tan[1] = (int8_t)std::lround(frame.u.y * 127); q.tan[2] = (int8_t)std::lround(frame.u.z * 127); q.tan[3] = 127;
        q.uv[0] = dot(q.pos, frame.u); q.uv[1] = dot(q.pos, frame.v);
        m.verts.push_back(q);
        return (uint32_t)m.verts.size() - 1;
    };
    auto fan = [&](const std::vector<uint32_t>& v, const Vec3& out) {
        for (size_t k = 1; k + 1 < v.size(); ++k) {
            const Vec3 &a = m.verts[v[0]].pos, &b = m.verts[v[k]].pos, &d = m.verts[v[k + 1]].pos;
            const Vec3 n = cross(b - a, d - a);
            if (dot(n, n) < 1e-12f || dot(n, m.verts[v[0]].nrm) * dot(out, m.verts[v[0]].nrm) * dot(n, out) < 0) continue;      // a hair, folded over
            if (dot(n, out) >= 0) m.idx.insert(m.idx.end(), { v[0], v[k], v[k + 1] });
            else m.idx.insert(m.idx.end(), { v[0], v[k + 1], v[k] });
        }
    };
    std::vector<uint32_t> v;
    for (size_t i = 1; i < face.size(); ++i) {
        const Facet& a = face[i];
        const size_t n = a.p.size();
        if (!n) continue;
        v.clear();
        for (const Vec3& p : look[i].p) v.push_back(put(p, look[i], look[i]));
        const std::vector<uint32_t> own = v;
        fan(own, look[i].n);
        for (size_t k = 0; k < n; ++k) {
            const int by = a.by[k], before = a.by[(k + n - 1) % n];
            const Facet& b = face[(size_t)by];
            const size_t c2 = b.p.size();
            size_t e = 0;
            while (e < c2 && b.by[e] != (int)i) ++e;
            if (by > (int)i && e < c2) {                                // the worn edge between the two, in this face's tile
                v = { own[k], own[(k + 1) % n], put(look[(size_t)by].p[e], look[i], look[(size_t)by]), put(look[(size_t)by].p[(e + 1) % c2], look[i], look[(size_t)by]) };
                fan(v, look[i].n + look[(size_t)by].n);
            }
            if (by > (int)i && before > (int)i && e < c2) {             // and the corner where three meet
                const Facet& d = face[(size_t)before];
                size_t g = 0;
                while (g < d.p.size() && d.by[g] != (int)i) ++g;
                if (g == d.p.size()) continue;
                v = { own[k], put(look[(size_t)by].p[(e + 1) % c2], look[i], look[(size_t)by]), put(look[(size_t)before].p[g], look[i], look[(size_t)before]) };
                fan(v, look[i].n + look[(size_t)by].n + look[(size_t)before].n);
            }
        }
    }
}

void heap(SimpleMeshData& m, const Vec3& c, const Vec3& half, uint32_t seed, const Vec3& col) {
    seed = seed * 2654435761u + 0x9e3779b9u;
    if (!seed) seed = 1;
    const int n = 18, rows = 7;
    static const float wide[rows] = { 1.05f, .97f, .80f, .58f, .36f, .15f, 0 }, high[rows] = { -.04f, .06f, .30f, .60f, .85f, .97f, 1.0f };
    const float a = TWO_PI * chance(seed), b = TWO_PI * chance(seed), d = TWO_PI * chance(seed), e = TWO_PI * chance(seed), ox = .16f * (chance(seed) - .5f), oz = .16f * (chance(seed) - .5f);
    std::vector<Vec3> p;
    for (int j = 0; j < rows; ++j)
        for (int i = 0; i <= n; ++i) {
            // It slid down here and there, and the foot ran out in tongues.
            const float t = TWO_PI * (float)i / (float)n, foot = 1.0f - high[j];
            const float r = wide[j] * (1.0f + (.05f + .05f * foot) * std::sin(2 * t + a) + (.03f + .06f * foot) * std::sin(3 * t + b + 2.0f * high[j]) + .035f * std::sin(7 * t + d + 5.0f * high[j]));
            const float y = high[j] + (j ? .035f * std::sin(5 * t + e + 9.0f * wide[j]) * wide[j] : 0.0f);
            p.push_back(c + Vec3((r * std::sin(t) + ox * high[j]) * half.x, y * half.y, (r * std::cos(t) + oz * high[j]) * half.z));
        }
    cloth(m, p, n, rows, PI * (half.x + half.z), col, true);
}

void soften(SimpleMeshData& m, size_t first, float degrees) {
    const size_t n = m.verts.size();
    if (first >= n) return;
    const float least = std::cos(degrees * PI / 180.0f);
    // By half a millimetre: the makers write the same corner down once for each sheet.
    std::unordered_map<uint64_t, std::vector<uint32_t>> met;
    met.reserve((n - first) / 2);
    for (size_t i = first; i < n; ++i) {
        const Vec3& p = m.verts[i].pos;
        const uint64_t x = (uint64_t)(int64_t)std::lround(p.x * 2000.0f) & 0x1fffff, y = (uint64_t)(int64_t)std::lround(p.y * 2000.0f) & 0x1fffff, z = (uint64_t)(int64_t)std::lround(p.z * 2000.0f) & 0x1fffff;
        met[x | y << 21 | z << 42].push_back((uint32_t)i);
    }
    std::vector<Vec3> now(n - first);
    for (const auto& c : met)
        for (uint32_t i : c.second) {
            Vec3 sum;
            for (uint32_t k : c.second) if (dot(m.verts[i].nrm, m.verts[k].nrm) > least) sum += m.verts[k].nrm;
            now[i - first] = normalizeSafe(sum, m.verts[i].nrm);
        }
    for (size_t i = first; i < n; ++i) m.verts[i].nrm = now[i - first];
}

void glazed(SimpleMeshData& glass, SimpleMeshData& frame, const Vec3& c, const Vec3& right, const Vec3& out, float w, float h,
            int across, int up, float bar, const Vec3& pane, const Vec3& paint, float relief) {
    const Vec3 y(0, 1, 0);
    auto at = [&](float r, float u, float o) { return c + right * r + y * u + out * (o * relief); };
    facing(glass, out, at(-w, -h, .02f), at(w, -h, .02f), at(w, h, .02f), at(-w, h, .02f), pane);
    // A bar: its face, and the two edges that stand off the glass.
    auto strip = [&](float r0, float r1, float u0, float u1, float o) {
        facing(frame, out, at(r0, u0, o), at(r1, u0, o), at(r1, u1, o), at(r0, u1, o), paint);
        const bool level = r1 - r0 > u1 - u0;
        if (level) {
            facing(frame, y, at(r0, u1, 0), at(r1, u1, 0), at(r1, u1, o), at(r0, u1, o), paint);
            facing(frame, -y, at(r0, u0, 0), at(r1, u0, 0), at(r1, u0, o), at(r0, u0, o), paint * .7f);
        } else {
            facing(frame, right, at(r1, u0, 0), at(r1, u1, 0), at(r1, u1, o), at(r1, u0, o), paint);
            facing(frame, -right, at(r0, u0, 0), at(r0, u1, 0), at(r0, u1, o), at(r0, u0, o), paint);
        }
    };
    const float edge = bar * 1.7f;
    strip(-w, w, h - edge, h, .06f);
    strip(-w, w, -h, -h + edge * 1.25f, .07f);
    strip(-w, -w + edge, -h + edge * 1.25f, h - edge, .06f);
    strip(w - edge, w, -h + edge * 1.25f, h - edge, .06f);
    for (int i = 1; i < across; ++i) { const float r = -w + 2 * w * (float)i / (float)across; strip(r - .5f * bar, r + .5f * bar, -h + edge * 1.25f, h - edge, .04f); }
    for (int i = 1; i < up; ++i) { const float u = -h + 2 * h * (float)i / (float)up; strip(-w + edge, w - edge, u - .5f * bar, u + .5f * bar, .036f); }
}

} // namespace nymesh
} // namespace pm
