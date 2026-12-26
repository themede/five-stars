#include "NyGreenery.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <thread>

namespace pm {
namespace {

constexpr float kSame = 1.0f / 400.0f;       // corners nearer than this are one
constexpr float kFlat = 2.0f * 0.958f;       // a hill one walks up is a lawn too: a rise of three in ten

// One thing: triangles that hang together by their corners.
struct Thing { uint32_t first, count; };

struct Welded {
    std::vector<uint32_t> tri;               // triangles, thing after thing
    std::vector<Thing>    things;

    explicit Welded(const SimpleMeshData& m) {
        const uint32_t n = (uint32_t)(m.idx.size() / 3);
        // A table of corners, open addressed: a park has a hundred thousand of them.
        size_t cap = 64;
        while (cap < m.verts.size() * 2) cap *= 2;
        std::vector<uint32_t> slot(cap, ~0u), one(m.verts.size());
        auto cell = [](float v) { return (int64_t)std::llround(v / kSame); };
        for (uint32_t v = 0; v < (uint32_t)m.verts.size(); ++v) {
            const Vec3& p = m.verts[v].pos;
            const int64_t x = cell(p.x), y = cell(p.y), z = cell(p.z);
            uint64_t h = (uint64_t)x * 0x9E3779B97F4A7C15ull ^ (uint64_t)y * 0xC2B2AE3D27D4EB4Full ^ (uint64_t)z * 0x165667B19E3779F9ull;
            h ^= h >> 29;
            for (size_t i = (size_t)h & (cap - 1);; i = (i + 1) & (cap - 1)) {
                if (slot[i] == ~0u) { slot[i] = v; one[v] = v; break; }
                const Vec3& q = m.verts[slot[i]].pos;
                if (cell(q.x) == x && cell(q.y) == y && cell(q.z) == z) { one[v] = slot[i]; break; }
            }
        }
        std::vector<uint32_t> up(m.verts.size());
        for (uint32_t v = 0; v < (uint32_t)up.size(); ++v) up[v] = v;
        auto root = [&](uint32_t a) { while (up[a] != a) a = up[a] = up[up[a]]; return a; };
        for (uint32_t t = 0; t < n; ++t) {
            const uint32_t a = root(one[m.idx[t * 3]]);
            for (int k = 1; k < 3; ++k) { const uint32_t b = root(one[m.idx[t * 3 + k]]); if (a != b) up[b] = a; }
        }
        std::vector<uint32_t> of(up.size(), ~0u), own(n);
        for (uint32_t t = 0; t < n; ++t) {
            const uint32_t r = root(one[m.idx[t * 3]]);
            if (of[r] == ~0u) { of[r] = (uint32_t)things.size(); things.push_back({ 0, 0 }); }
            own[t] = of[r];
            ++things[own[t]].count;
        }
        uint32_t at = 0;
        for (Thing& g : things) { g.first = at; at += g.count; g.count = 0; }
        tri.resize(n);
        for (uint32_t t = 0; t < n; ++t) { Thing& g = things[own[t]]; tri[g.first + g.count++] = t; }
    }
};

bool leafy(const Vec3& c) { return c.y > c.x * 0.85f && c.y > c.z * 0.98f; }
bool lawny(const Vec3& c) { return c.y > c.x * 0.90f && c.y > c.z * 0.85f; }        // bare white is the tile itself

struct Found { NyGreenery got; std::vector<char> gone; };

// An egg: every corner lies on the ellipsoid its poles and its girth say.
bool asEgg(const std::vector<Vec3>& p, size_t tris, Vec3& c, Vec3& h) {
    if (tris < 24 || p.size() < 10) return false;
    const Vec3 *lo = &p[0], *hi = &p[0];
    for (const Vec3& q : p) { if (q.y < lo->y) lo = &q; if (q.y > hi->y) hi = &q; }
    if (lengthXZ(*hi - *lo) > 0.01f) return false;
    c = (*lo + *hi) * 0.5f;
    h.y = 0.5f * (hi->y - lo->y);
    if (h.y < 0.05f) return false;
    double xx = 0, xz = 0, zz = 0, xr = 0, zr = 0;              // least squares for 1 / hx^2 and 1 / hz^2
    for (const Vec3& q : p) {
        const double X = sq(q.x - c.x), Z = sq(q.z - c.z), r = 1.0 - sq((q.y - c.y) / h.y);
        xx += X * X; xz += X * Z; zz += Z * Z; xr += X * r; zr += Z * r;
    }
    const double det = xx * zz - xz * xz;
    if (det < 1e-14) return false;
    const double a = (xr * zz - zr * xz) / det, b = (zr * xx - xr * xz) / det;
    if (a <= 0 || b <= 0) return false;
    h.x = (float)(1.0 / std::sqrt(a)); h.z = (float)(1.0 / std::sqrt(b));
    for (const Vec3& q : p)
        if (std::fabs(sq((q.x - c.x) / h.x) + sq((q.y - c.y) / h.y) + sq((q.z - c.z) / h.z) - 1.0f) > 0.05f) return false;
    return true;
}

// A box standing upright, turned any way: its middle, the two half extents and the way of the first.
bool asBox(const std::vector<Vec3>& p, size_t tris, Vec3& c, Vec3& h, Vec3& way) {
    if (p.size() != 8 || tris < 10 || tris > 12) return false;
    float lo = p[0].y, hi = p[0].y;
    for (const Vec3& q : p) { lo = std::min(lo, q.y); hi = std::max(hi, q.y); }
    std::vector<Vec3> top;
    for (const Vec3& q : p) {
        if (q.y > hi - 0.004f) top.push_back(q);
        else if (q.y > lo + 0.004f) return false;
    }
    if (top.size() != 4) return false;
    c = (top[0] + top[1] + top[2] + top[3]) * 0.25f;
    std::sort(top.begin() + 1, top.end(), [&](const Vec3& a, const Vec3& b) { return lengthSq(a - top[0]) < lengthSq(b - top[0]); });
    const Vec3 u = top[1] - top[0], v = top[2] - top[0];
    const float lu = lengthXZ(u), lv = lengthXZ(v);
    if (lu < 0.02f || std::fabs(dot(u, v)) > 0.03f * lu * lv || lengthSq(top[0] + u + v - top[3]) > 1e-4f) return false;
    c.y = 0.5f * (lo + hi);
    h = Vec3(0.5f * lv, 0.5f * (hi - lo), 0.5f * lu);           // the longer one first
    way = v * (1.0f / lv);
    return true;
}

// Turned on a lathe, in however few facets: a dome, two pyramids foot to foot, a flame, a cone. Rings
// about one upright axis, drawing in to the top.
bool asTurned(std::vector<Vec3> p, NyShrub& s) {
    auto before = [](const Vec3& a, const Vec3& b) { return a.y != b.y ? a.y < b.y : a.x != b.x ? a.x < b.x : a.z < b.z; };
    for (Vec3& q : p) q = Vec3(std::round(q.x / kSame) * kSame, std::round(q.y / kSame) * kSame, std::round(q.z / kSame) * kSame);
    std::sort(p.begin(), p.end(), before);
    p.erase(std::unique(p.begin(), p.end(), [](const Vec3& a, const Vec3& b) { return a.x == b.x && a.y == b.y && a.z == b.z; }), p.end());
    struct Ring { float y, hx, hz; };
    std::vector<Ring> ring;
    Vec3 axis;
    size_t most = 0;
    for (int pass = 0; pass < 2; ++pass)                     // first where the axis is: the middle of the fullest ring
        for (size_t i = 0, e; i < p.size(); i = e) {
            for (e = i + 1; e < p.size() && p[e].y - p[e - 1].y < 1.5f * kSame; ++e) {}
            const float n = (float)(e - i);
            Vec3 mid(0, 0, 0);
            for (size_t k = i; k < e; ++k) mid = mid + p[k] * (1.0f / n);
            if (!pass) { if (e - i > most) { most = e - i; axis = mid; } continue; }
            if (e - i == 2) return false;
            float xx = 0, zz = 0;
            for (size_t k = i; k < e; ++k) { xx += sq(p[k].x - axis.x); zz += sq(p[k].z - axis.z); }
            const Ring r{ mid.y, std::sqrt(2.0f * xx / n), std::sqrt(2.0f * zz / n) };
            if (lengthXZ(mid - axis) > 0.012f + 0.03f * std::max(r.hx, r.hz)) return false;
            if (e - i > 1) for (size_t k = i; k < e; ++k)
                if (std::fabs(sq((p[k].x - axis.x) / std::max(r.hx, 1e-4f)) + sq((p[k].z - axis.z) / std::max(r.hz, 1e-4f)) - 1.0f) > 0.15f) return false;
            ring.push_back(r);
        }
    if (most < 4 || ring.size() < 2 || ring.size() > 16) return false;
    const Ring* wide = &ring[0];
    for (const Ring& r : ring) if (r.hx > wide->hx) wide = &r;
    if (ring.back().hx > 0.55f * wide->hx) return false;                         // a drum, a pot
    float y = 0, n = 0;
    for (const Ring& r : ring) if (r.hx > 0.96f * wide->hx) { y += r.y; ++n; }
    const float lo = ring.front().y, high = ring.back().y - lo;
    y = clampf(y / n, lo + 0.36f * high, lo + 0.62f * high);
    if (high < 0.13f || high > 6.0f || std::min(wide->hx, wide->hz) < 0.07f || std::max(wide->hx, wide->hz) > 3.2f) return false;
    s.c = Vec3(axis.x, y, axis.z); s.half = Vec3(wide->hx, lo + high - y, wide->hz); s.foot = lo;
    return true;
}

void look(const NyPart& part, const std::vector<NyRoom>& rooms, Found& out) {
    const SimpleMeshData& m = part.skin[(int)NySkin::Grass];
    if (m.idx.empty()) return;
    const Welded w(m);
    out.gone.assign(m.idx.size() / 3, 0);
    std::vector<Vec3> p;
    for (const Thing& g : w.things) {
        Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f), col(0, 0, 0);
        float level = 0.0f, sloped = 0.0f;                       // square metres that lie flat, facing up; and of those what one walks up
        for (uint32_t k = 0; k < g.count; ++k) {
            const uint32_t t = w.tri[g.first + k];
            const SimpleVertex &a = m.verts[m.idx[t * 3]], &b = m.verts[m.idx[t * 3 + 1]], &c = m.verts[m.idx[t * 3 + 2]];
            for (const SimpleVertex* v : { &a, &b, &c }) {
                lo = Vec3(std::min(lo.x, v->pos.x), std::min(lo.y, v->pos.y), std::min(lo.z, v->pos.z));
                hi = Vec3(std::max(hi.x, v->pos.x), std::max(hi.y, v->pos.y), std::max(hi.z, v->pos.z));
            }
            const Vec3 n = cross(b.pos - a.pos, c.pos - a.pos);
            const float area = 0.5f * length(n);
            if (area > 1e-6f && std::fabs(n.y) > kFlat * area && a.nrm.y > 0.9f) {
                level += area;
                if (lengthXZ(n) > 0.03f * std::fabs(n.y)) sloped += area;
            }
            col = col + a.col;
        }
        col = col * (1.0f / (float)g.count);
        const Vec3 mid = (lo + hi) * 0.5f;
        const bool in = part.clean || nyIndoors(rooms, mid);
        if (in) continue;

        if (leafy(col) && g.count >= 8 && g.count <= 600 && hi.y - lo.y > 0.12f && hi.y - lo.y < 6.0f) {
            p.clear();
            for (uint32_t k = 0; k < g.count; ++k)
                for (int c = 0; c < 3; ++c) {
                    const Vec3& q = m.verts[m.idx[w.tri[g.first + k] * 3 + c]].pos;
                    bool known = false;
                    if (g.count <= 12) for (const Vec3& o : p) known = known || lengthSq(o - q) < sq(2.0f * kSame);
                    if (!known) p.push_back(q);
                }
            Vec3 c, h, way(1, 0, 0);
            bool took = false;
            if (asEgg(p, g.count, c, h)) {
                const float big = std::max({ h.x, h.y, h.z }), small = std::min({ h.x, h.y, h.z });
                if (big > 0.09f && big < 3.2f && small > 0.05f) {
                    // They are set a fifth of their height into the ground, or stand on it.
                    NyShrub s;
                    s.c = c; s.half = h; s.foot = c.y - h.y < 0.0f && c.y > 0.0f ? 0.0f : c.y - h.y;
                    s.tint = NyGreenery::leafTint(col);
                    out.got.shrubs.push_back(s);
                    took = true;
                }
            } else if (asBox(p, g.count, c, h, way) && h.y > 0.09f) {
                if (h.x < 0.34f && h.y < 0.34f && h.z > 0.05f) {                    // a pot plant drawn as a cube
                    NyShrub s;
                    s.c = c; s.half = Vec3(h.x * 1.12f, h.y * 1.12f, h.z * 1.12f); s.foot = c.y - h.y; s.turn = std::atan2(way.z, way.x);
                    s.tint = NyGreenery::leafTint(col); s.loose = 1.0f;
                    out.got.shrubs.push_back(s);
                    took = true;
                } else if (h.y > 0.15f && h.y < 1.6f && h.z > 0.09f && h.z < 1.3f) {
                    const Vec3 foot(c.x, c.y - h.y, c.z);
                    out.got.rows.push_back({ foot - way * h.x, foot + way * h.x, h.z, 2.0f * h.y, NyGreenery::leafTint(col) });
                    took = true;
                }
            } else {
                NyShrub s;
                if (asTurned(p, s)) {
                    s.tint = NyGreenery::leafTint(col);
                    out.got.shrubs.push_back(s);
                    took = true;
                }
            }
            if (took) {
                for (uint32_t k = 0; k < g.count; ++k) out.gone[w.tri[g.first + k]] = 1;
                continue;
            }
        }
        const bool hill = sloped > 0.25f * level && hi.y - lo.y > 0.25f;
        if (level > 0.8f && lawny(col) && hi.y > -0.4f && hi.y < 14.0f)
            for (uint32_t k = 0; k < g.count; ++k) {
                const uint32_t t = w.tri[g.first + k];
                const Vec3 &a = m.verts[m.idx[t * 3]].pos, &b = m.verts[m.idx[t * 3 + 1]].pos, &c = m.verts[m.idx[t * 3 + 2]].pos;
                const Vec3 n = cross(b - a, c - a);
                const float area = 0.5f * length(n);
                if (area > 1e-5f && std::fabs(n.y) > kFlat * area && m.verts[m.idx[t * 3]].nrm.y > 0.9f) out.got.sheets.push_back({ { a, b, c }, hill });
            }
    }
}

void without(SimpleMeshData& m, const std::vector<char>& gone) {
    std::vector<uint32_t> to(m.verts.size(), ~0u), idx;
    std::vector<SimpleVertex> v;
    idx.reserve(m.idx.size());
    for (size_t t = 0; t < gone.size(); ++t) {
        if (gone[t]) continue;
        for (int k = 0; k < 3; ++k) {
            uint32_t& o = to[m.idx[t * 3 + k]];
            if (o == ~0u) { o = (uint32_t)v.size(); v.push_back(m.verts[m.idx[t * 3 + k]]); }
            idx.push_back(o);
        }
    }
    m.verts.swap(v);
    m.idx.swap(idx);
}

} // namespace

Vec3 NyGreenery::leafTint(const Vec3& col) {
    // Against a middling green: a yellowish shrub stays so, a dark one stays dark, neither all the way.
    const float light = 0.3f * col.x + 0.6f * col.y + 0.1f * col.z, k = std::pow(clampf(light / 0.52f, 0.35f, 1.6f), 0.55f) / std::max(light, 0.02f);
    const Vec3 usual(0.79f, 1.18f, 0.60f);
    const Vec3 t(col.x * k / usual.x, col.y * k / usual.y, col.z * k / usual.z);
    return Vec3(clampf(t.x, 0.5f, 1.7f), clampf(t.y, 0.5f, 1.4f), clampf(t.z, 0.4f, 1.8f));
}

void NyGreenery::take(NyDetail& d) {
    std::vector<Found> found(d.parts.size());
    std::atomic<size_t> next(0);
    auto work = [&] { for (size_t i; (i = next.fetch_add(1)) < d.parts.size();) look(d.parts[i], d.rooms, found[i]); };
    std::vector<std::thread> pool;
    for (int i = 1; i < std::max(2, std::min((int)std::thread::hardware_concurrency(), 8)); ++i) pool.emplace_back(work);
    work();
    for (std::thread& t : pool) t.join();
    for (size_t i = 0; i < found.size(); ++i) {              // in the order of the parts, whoever was first
        NyGreenery& g = found[i].got;
        shrubs.insert(shrubs.end(), g.shrubs.begin(), g.shrubs.end());
        rows.insert(rows.end(), g.rows.begin(), g.rows.end());
        sheets.insert(sheets.end(), g.sheets.begin(), g.sheets.end());
        if (!g.shrubs.empty() || !g.rows.empty()) without(d.parts[i].skin[(int)NySkin::Grass], found[i].gone);
    }
}

} // namespace pm
