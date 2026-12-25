// NySignsKit.cpp - shapes, letters and light for the signs.
#include "NySignsKit.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nysign {
using nymesh::facing;

const Vec3& tube::of(int i) {
    static const Vec3 all[9] = { red, pink, orange, yellow, green, teal, blue, violet, white };
    return all[(size_t)((i % 9 + 9) % 9)];
}

void box(SimpleMeshData& m, const Wall& w, float x, float y, float z, float hx, float hy, float hz, const Vec3& col, unsigned faces) {
    auto p = [&](int i, int j, int k) { return w.at(x + hx * (float)i, y + hy * (float)j, z + hz * (float)k); };
    if (faces & FaceFront)  facing(m, w.n, p(-1, -1, 1), p(1, -1, 1), p(1, 1, 1), p(-1, 1, 1), col);
    if (faces & FaceBack)   facing(m, -w.n, p(-1, -1, -1), p(1, -1, -1), p(1, 1, -1), p(-1, 1, -1), col * .8f);
    if (faces & FaceRight)  facing(m, w.u, p(1, -1, -1), p(1, -1, 1), p(1, 1, 1), p(1, 1, -1), col * .9f);
    if (faces & FaceLeft)   facing(m, -w.u, p(-1, -1, -1), p(-1, -1, 1), p(-1, 1, 1), p(-1, 1, -1), col * .9f);
    if (faces & FaceTop)    facing(m, kUpward, p(-1, 1, -1), p(1, 1, -1), p(1, 1, 1), p(-1, 1, 1), col);
    if (faces & FaceBottom) facing(m, -kUpward, p(-1, -1, -1), p(1, -1, -1), p(1, -1, 1), p(-1, -1, 1), col * .7f);
}

void sheet(SimpleMeshData& m, const Wall& w, float x, float y, float z, float hx, float hy, const Vec3& col) {
    facing(m, w.n, w.at(x - hx, y - hy, z), w.at(x + hx, y - hy, z), w.at(x + hx, y + hy, z), w.at(x - hx, y + hy, z), col);
}

void bar(SimpleMeshData& m, const Wall& w, Pt a, float za, Pt b, float zb, float half, const Vec3& col) {
    nymesh::beam(m, w.at(a.x, a.y, za), w.at(b.x, b.y, zb), half, col);
}

void round(SimpleMeshData& m, const Wall& w, float x, float y, float z, float rx, float ry, const Vec3& col, int sides) {
    const Vec3 c = w.at(x, y, z);
    for (int i = 0; i < sides; ++i) {
        const float a = TWO_PI * (float)i / (float)sides, b = TWO_PI * (float)(i + 1) / (float)sides;
        nymesh::tri(m, w.n, c, w.at(x + rx * std::cos(a), y + ry * std::sin(a), z), w.at(x + rx * std::cos(b), y + ry * std::sin(b), z), col);
    }
}

// Ears are cut off one after another. Shapes here have tens of corners, not hundreds.
// Four corners on a wall. Where a stroke turns back on itself they cross: then only
// the larger half is laid, or the other would face the bricks.
static void lay(SimpleMeshData& m, const Vec3& out, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col) {
    const float one = dot(cross(b - a, c - a), out), two = dot(cross(c - a, d - a), out);
    if (one * two >= 0) { if (std::fabs(one) + std::fabs(two) > 2e-7f) facing(m, out, a, b, c, d, col); }
    else if (std::fabs(one) > std::fabs(two)) nymesh::tri(m, out, a, b, c, col);
    else nymesh::tri(m, out, a, c, d, col);
}
void cut(SimpleMeshData& m, const Wall& w, const std::vector<Pt>& in, float x, float y, float z, float size, const Vec3& col) {
    std::vector<Pt> p;
    for (const Pt& q : in) if (p.empty() || std::fabs(q.x - p.back().x) + std::fabs(q.y - p.back().y) > 1e-4f) p.push_back(q);
    if (p.size() > 2 && std::fabs(p[0].x - p.back().x) + std::fabs(p[0].y - p.back().y) < 1e-4f) p.pop_back();
    auto turn = [](const Pt& a, const Pt& b, const Pt& c) { return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x); };
    float area = 0;
    for (size_t i = 0; i < p.size(); ++i) { const Pt &a = p[i], &b = p[(i + 1) % p.size()]; area += a.x * b.y - b.x * a.y; }
    if (area < 0) std::reverse(p.begin(), p.end());
    auto on = [&](const Pt& q) { return w.at(x + q.x * size, y + q.y * size, z); };
    while (p.size() > 2) {
        size_t ear = p.size();
        float best = -1;
        for (size_t i = 0; i < p.size(); ++i) {
            const Pt &a = p[(i + p.size() - 1) % p.size()], &b = p[i], &c = p[(i + 1) % p.size()];
            const float t = turn(a, b, c);
            if (t <= 1e-7f) continue;
            bool free = true;
            for (const Pt& q : p) if (&q != &a && &q != &b && &q != &c && turn(a, b, q) >= 0 && turn(b, c, q) >= 0 && turn(c, a, q) >= 0) {
                free = false; break; }
            if (!free) continue;
            // The fattest ear first: needles shimmer.
            const float long_ = std::max({ sq(a.x - b.x) + sq(a.y - b.y), sq(b.x - c.x) + sq(b.y - c.y), sq(a.x - c.x) + sq(a.y - c.y) }),
                fat = t / std::max(long_, 1e-9f);
            if (fat > best) { best = fat; ear = i; }
        }
        if (ear == p.size()) break;                                 // only straight bits are left
        const size_t n = p.size();
        nymesh::tri(m, w.n, on(p[(ear + n - 1) % n]), on(p[ear]), on(p[(ear + 1) % n]), col);
        p.erase(p.begin() + (ptrdiff_t)ear);
    }
}

std::vector<Pt> smooth(const std::vector<Pt>& p, bool closed, int each) {
    if (p.size() < 3) return p;
    std::vector<Pt> out;
    const int n = (int)p.size(), last = closed ? n : n - 1;
    auto at = [&](int i) { return closed ? p[(size_t)((i % n + n) % n)] : p[(size_t)std::max(0, std::min(n - 1, i))]; };
    for (int i = 0; i < last; ++i) {
        const Pt a = at(i - 1), b = at(i), c = at(i + 1), d = at(i + 2);
        for (int k = 0; k < each; ++k) {
            const float t = (float)k / (float)each, u = t * t, v = u * t;
            auto mix = [&](float q0, float q1, float q2, float q3) {
                return .5f * (2 * q1 + (q2 - q0) * t + (2 * q0 - 5 * q1 + 4 * q2 - q3) * u + (3 * q1 - q0 - 3 * q2 + q3) * v); };
            out.push_back({ mix(a.x, b.x, c.x, d.x), mix(a.y, b.y, c.y, d.y) });
        }
    }
    if (!closed) out.push_back(p.back());
    return out;
}

std::vector<Pt> arc(float x, float y, float rx, float ry, float from, float to, int n) {
    std::vector<Pt> p;
    for (int i = 0; i <= n; ++i) { const float a = from + (to - from) * (float)i / (float)n;
        p.push_back({ x + rx * std::cos(a), y + ry * std::sin(a) }); }
    return p;
}

namespace {
// The two edges of a line of even thickness, mitred, long corners cut short.
void edges(const std::vector<Pt>& p, float half, bool closed, std::vector<Pt>& L, std::vector<Pt>& R) {
    const int n = (int)p.size();
    L.clear(); R.clear();
    auto dir = [&](int i) { const Pt &a = p[(size_t)((i + n) % n)], &b = p[(size_t)((i + 1) % n)];
        const float l = std::max(std::hypot(b.x - a.x, b.y - a.y), 1e-6f); return Pt{ (b.x - a.x) / l, (b.y - a.y) / l }; };
    for (int i = 0; i < n; ++i) {
        const Pt b = i + 1 < n || closed ? dir(i) : dir(i - 1), a = i > 0 || closed ? dir(i - 1) : b;
        const float k = half / std::max(.5f, 1 + a.x * b.x + a.y * b.y);
        const Pt o{ -(a.y + b.y) * k, (a.x + b.x) * k };
        L.push_back({ p[(size_t)i].x + o.x, p[(size_t)i].y + o.y }); R.push_back({ p[(size_t)i].x - o.x, p[(size_t)i].y - o.y });
    }
}
std::vector<Pt> tidy(const std::vector<Pt>& p, bool& closed) {
    std::vector<Pt> q;
    for (const Pt& a : p) if (q.empty() || std::hypot(a.x - q.back().x, a.y - q.back().y) > 1e-3f) q.push_back(a);
    if (q.size() > 2 && std::hypot(q[0].x - q.back().x, q[0].y - q.back().y) < 1e-3f) { q.pop_back(); closed = true; }
    return q;
}
}

void stroke(SimpleMeshData& m, const Wall& w, const std::vector<Pt>& in, float x, float y, float z, float size, float thick, const Vec3& col,
    bool closed) {
    const std::vector<Pt> p = tidy(in, closed);
    if (p.size() < 2) return;
    std::vector<Pt> L, R;
    edges(p, .5f * thick / size, closed && p.size() > 2, L, R);
    auto on = [&](const Pt& q) { return w.at(x + q.x * size, y + q.y * size, z); };
    for (size_t i = 0; i + (closed && p.size() > 2 ? 0 : 1) < p.size(); ++i) { const size_t j = (i + 1) % p.size();
        lay(m, w.n, on(R[i]), on(R[j]), on(L[j]), on(L[i]), col); }
}

void frame(SimpleMeshData& m, const Wall& w, float x, float y, float z, float hx, float hy, float t, const Vec3& col) {
    sheet(m, w, x, y + hy - .5f * t, z, hx, .5f * t, col); sheet(m, w, x, y - hy + .5f * t, z, hx, .5f * t, col);
    for (float s : { -1.0f, 1.0f }) sheet(m, w, x + s * (hx - .5f * t), y, z, .5f * t, hy - t, col);
}

float widthOf(const std::string& s, Look look, float high) { return signtype::measure(s.c_str(), signtype::face(look), high); }

float text(SimpleMeshData& m, const Wall& w, const std::string& s, float x, float y, float z, const Letters& l, const Vec3& col) {
    const signtype::Face& f = signtype::face(l.look);
    float high = l.high;
    const float full = signtype::measure(s.c_str(), f, high);
    if (full > l.room) high *= l.room / full;
    if (high <= 0 || full <= 0) return 0;
    const signtype::Set set = signtype::compose(s.c_str(), f, high, l.fine);
    std::vector<signtype::Quad> q;
    signtype::outline(set, f, high, q);
    const float left = x - (l.lie == Lie::Middle ? .5f : l.lie == Lie::Right ? 1.0f : 0.0f) * set.width;
    auto on = [&](const Pt& p, float d) {
        float px = left + p.x, py = y + p.y;
        if (l.bend != 0) { const float a = (px - x) / l.bend, r = l.bend + p.y; px = x + r * std::sin(a); py = y + r * std::cos(a) - l.bend; }
        return w.at(px, py, z + d);
    };
    int layer = 0;
    for (const signtype::Quad& o : q) {
        // Strokes of a letter lie over one another; a hair of depth keeps that still.
        const float d = l.deep + std::min(.0025f, .01f * high) * (float)(layer++ % 3);
        const Vec3 p[4] = { on(o.p[0], d), on(o.p[1], d), on(o.p[2], d), on(o.p[3], d) };
        const Vec3 n = cross(p[2] - p[0], p[3] - p[1]);
        if (lengthSq(n) < 1e-12f) continue;
        lay(m, w.n, p[0], p[1], p[2], p[3], col);
        if (l.deep < .02f) continue;
        for (int i = 0; i < 4; i += 2) {                            // the long edges; short ones hide in the next stroke
            const Pt &a = o.p[i], &b = o.p[(i + 1) % 4];
            const Pt c{ .25f * (o.p[0].x + o.p[1].x + o.p[2].x + o.p[3].x), .25f * (o.p[0].y + o.p[1].y + o.p[2].y + o.p[3].y) };
            const Vec3 out = normalizeSafe(on({ .5f * (a.x + b.x), .5f * (a.y + b.y) }, 0) - on(c, 0), w.u), e0 = on(a, 0), e1 = on(b, 0);
            if (lengthSq(e1 - e0) < 1e-6f) continue;
            facing(m, normalizeSafe(out - normalizeSafe(e1 - e0, w.u) * dot(out, normalizeSafe(e1 - e0, w.u)), w.u), e0, e1, on(b, l.deep),
                on(a, l.deep), col * .55f);
        }
    }
    return set.width;
}

float column(SimpleMeshData& m, const Wall& w, const std::string& s, float x, float y, float z, const Letters& l, const Vec3& col, float lead) {
    float at = y;
    for (const std::string& c : signtype::split(s.c_str())) {
        if (c == " ") { at -= l.high * .7f; continue; }
        text(m, w, c, x, at - l.high, z, l, col);
        at -= l.high * lead;
    }
    return y - at - l.high * (lead - 1);
}

void neon(SimpleMeshData& glow, const Wall& w, const std::vector<Pt>& in, float x, float y, float z, float size, float r, const Vec3& col,
    bool closed) {
    const std::vector<Pt> p = tidy(in, closed);
    if (p.size() < 2) return;
    closed = closed && p.size() > 2;
    std::vector<Pt> L, R;
    edges(p, r / size, closed, L, R);
    auto on = [&](const Pt& q, float d) { return w.at(x + q.x * size, y + q.y * size, z + d); };
    const Vec3 dim = col * .55f;                                    // seen edge on, the glass is darker
    for (size_t i = 0; i + (closed ? 0 : 1) < p.size(); ++i) {
        const size_t j = (i + 1) % p.size();
        const Vec3 a = on(p[i], r), b = on(p[j], r), l0 = on(L[i], 0), l1 = on(L[j], 0), r0 = on(R[i], 0), r1 = on(R[j], 0);
        const Vec3 nl = normalizeSafe(cross(b - a, l0 - a), w.n), nr = normalizeSafe(cross(b - a, r0 - a), w.n);
        facing(glow, dot(nl, w.n) > 0 ? nl : -nl, a, b, l1, l0, col);
        facing(glow, dot(nr, w.n) > 0 ? nr : -nr, r0, r1, b, a, lerp(col, dim, .35f));
    }
}

float neonText(SimpleMeshData& glow, const Wall& w, const std::string& s, float x, float y, float z, const Letters& l, float r, const Vec3& col) {
    signtype::Face f = signtype::face(l.look);
    f.weight = .10f; f.serif = 0;                                   // tube is one line, whatever the face
    float high = l.high;
    const float full = signtype::measure(s.c_str(), f, high);
    if (full > l.room) high *= l.room / full;
    const signtype::Set set = signtype::compose(s.c_str(), f, high, l.fine);
    const float left = x - (l.lie == Lie::Middle ? .5f : l.lie == Lie::Right ? 1.0f : 0.0f) * set.width;
    for (const signtype::Line& one : set.lines) {
        if (one.size() == 1) { bulb(glow, w, left + one[0].x, y + one[0].y, z, r * 1.6f, col); continue; }
        neon(glow, w, one, left, y, z, 1, r, col);
    }
    return set.width;
}

void bulb(SimpleMeshData& glow, const Wall& w, float x, float y, float z, float r, const Vec3& col) {
    const Vec3 tip = w.at(x, y, z + r);
    const Vec3 c[4] = { w.at(x - r, y, z), w.at(x, y - r, z), w.at(x + r, y, z), w.at(x, y + r, z) };
    for (int i = 0; i < 4; ++i) nymesh::tri(glow, normalize(c[i] + c[(i + 1) % 4] - w.at(x, y, z) * 2 + w.n * r), tip, c[i], c[(i + 1) % 4], col);
}

void chain(SimpleMeshData& glow, const Wall& w, float x, float y, float z, float hx, float hy, float step, float r, const Vec3& col, int phase,
    int every) {
    const float all = 4 * (hx + hy);
    const int n = std::max(4, (int)std::lround(all / step / (float)every)) * every;       // whole rounds, so the chain closes
    for (int i = phase; i < n; i += every) {
        float s = all * (float)i / (float)n;
        Pt p;
        if (s < 2 * hx) p = { -hx + s, hy }; else if ((s -= 2 * hx) < 2 * hy) p = { hx, hy - s };
            else if ((s -= 2 * hy) < 2 * hx) p = { hx - s, -hy }; else p = { -hx, -hy + s - 2 * hx };
        bulb(glow, w, x + p.x, y + p.y, z, r, col);
    }
}

} // namespace nysign
} // namespace pm
