#include "NyStreetKit.h"
#include "NyShapes.h"
#include "LandHeight.h"
#include "NySubway.h"
#include <algorithm>
#include <cstring>

namespace pm {
namespace nystreet {

// =============================== the kit =====================================
Kit Kit::in(float x, float y, float z, float yaw) const {
    Kit k = *this;
    const float s = std::sin(yaw), c = std::cos(yaw);
    k.f.o = f.at(x, y, z);
    k.f.z = f.x * s + f.z * c;
    k.f.x = f.x * c - f.z * s;
    return k;
}

void Kit::box(SimpleMeshData& m, float x, float y, float z, float hx, float hy, float hz, const Vec3& col, int faces) {
    const Vec3 c = f.at(x, y, z), X = f.x * hx, Y(0, hy, 0), Z = f.z * hz;
    auto side = [&](int bit, const Vec3& o, const Vec3& u, const Vec3& v) {
        if (faces & bit) nymesh::facing(m, o, c + o - u - v, c + o + u - v, c + o + u + v, c + o - u + v, col);
    };
    side(Right, X, Z, Y); side(Left, -X, Z, Y);
    side(Front, Z, X, Y); side(Back, -Z, X, Y);
    side(Top, Y, X, Z);   side(Under, -Y, X, Z);
}

void Kit::sheet(SimpleMeshData& m, const Vec3& out, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col, bool both) {
    const Vec3 n = f.dir(out.x, out.y, out.z), A = at(a), B = at(b), C = at(c), D = at(d);
    nymesh::facing(m, n, A, B, C, D, col);
    if (both) nymesh::facing(m, -n, A, B, C, D, col * 0.82f);
}
void Kit::tri(SimpleMeshData& m, const Vec3& out, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& col) {
    nymesh::tri(m, f.dir(out.x, out.y, out.z), at(a), at(b), at(c), col);
}
void Kit::flat(SimpleMeshData& m, float x0, float z0, float x1, float z1, float y, const Vec3& col) {
    sheet(m, Vec3(0, 1, 0), Vec3(x0, y, z0), Vec3(x1, y, z0), Vec3(x1, y, z1), Vec3(x0, y, z1), col);
}

void Kit::pipe(SimpleMeshData& m, const Vec3& a, const Vec3& b, float r, const Vec3& col, int sides) {
    const Vec3 A = at(a), B = at(b), d = normalizeSafe(B - A, Vec3(0, 1, 0));
    const Vec3 u = normalizeSafe(cross(std::fabs(d.y) > 0.9f ? f.x : Vec3(0, 1, 0), d), Vec3(1, 0, 0)), v = cross(d, u);
    // Turned half a side, so a square one stands square to its frame.
    auto rim = [&](int i) { const float t = TWO_PI * ((float)i + 0.5f) / (float)sides; return u * (std::cos(t) * r) + v * (std::sin(t) * r); };
    for (int i = 0; i < sides; ++i) {
        const Vec3 p = rim(i), q = rim(i + 1);
        const size_t first = m.verts.size();
        nymesh::facing(m, p + q, A + p, A + q, B + q, B + p, col);
        // A tube is round to the light however few sides it has; a square post is not a tube.
        if (sides == 4 && r > 0.03f) continue;
        for (size_t v2 = first; v2 < m.verts.size(); ++v2) {
            const Vec3 o = m.verts[v2].pos - A;
            m.verts[v2].nrm = normalizeSafe(o - d * dot(o, d), m.verts[v2].nrm);
        }
    }
}

void Kit::disc(SimpleMeshData& m, const Vec3& c, const Vec3& axis, float r, const Vec3& col, int sides) {
    const Vec3 C = at(c), n = normalizeSafe(f.dir(axis.x, axis.y, axis.z), Vec3(0, 1, 0));
    const Vec3 u = normalizeSafe(cross(std::fabs(n.y) > 0.9f ? f.x : Vec3(0, 1, 0), n), Vec3(1, 0, 0)), v = cross(n, u);
    auto rim = [&](int i) { const float t = TWO_PI * (float)(i % sides) / (float)sides; return C + u * (std::cos(t) * r) + v * (std::sin(t) * r); };
    // Quads from one corner: half the triangles of a fan about the middle.
    for (int i = 1; i + 1 < sides; ++i) nymesh::tri(m, n, rim(0), rim(i), rim(i + 1), col);
}

void Kit::dressed(SimpleMeshData& m, float x, float y, float z, float hx, float hy, float hz, float cut, const Vec3& col, bool under) {
    nymesh::dressed(m, f.at(x, y, z), f.dir(hx, 0, 0), Vec3(0, hy, 0), f.dir(0, 0, hz), cut, col, under);
}

void Kit::tyre(SimpleMeshData& m, const Vec3& c, const Vec3& axis, float r0, float r1, float thick, const Vec3& col, int sides) {
    nymesh::tyre(m, at(c), f.dir(axis.x, axis.y, axis.z), r0, r1, thick, col, sides);
}

void Kit::hung(SimpleMeshData& m, const Vec3& out, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, float slack, const Vec3& col) { nymesh::hung(m, at(a), at(b), at(c), at(d), f.dir(out.x, out.y, out.z), slack, col); }
void Kit::sack(SimpleMeshData& m, float x, float y, float z, float r, float h, const Vec3& col) { nymesh::sack(m, f.at(x, y, z), r, h, col); }

void Kit::hoop(SimpleMeshData& m, const Vec3& c, const Vec3& axis, float r0, float r1, const Vec3& col, int sides) {
    const Vec3 C = at(c), n = normalizeSafe(f.dir(axis.x, axis.y, axis.z), Vec3(0, 1, 0));
    const Vec3 u = normalizeSafe(cross(std::fabs(n.y) > 0.9f ? f.x : Vec3(0, 1, 0), n), Vec3(1, 0, 0)), v = cross(n, u);
    auto rim = [&](int i, float r) { const float t = TWO_PI * (float)i / (float)sides; return C + u * (std::cos(t) * r) + v * (std::sin(t) * r); };
    for (int i = 0; i < sides; ++i)
        for (float s : { 1.0f, -1.0f }) nymesh::facing(m, n * s, rim(i, r0), rim(i + 1, r0), rim(i + 1, r1), rim(i, r1), col);
}

void Kit::lathe(SimpleMeshData& m, float x, float y, float z, const std::vector<nymesh::Ring>& r, const Vec3& col, int sides) {
    nymesh::lathe(m, f.at(x, y, z), r, col, sides);
}

void Kit::ball(SimpleMeshData& m, float x, float y, float z, float hx, float hy, float hz, const Vec3& col, int rings, int sides) {
    // Along the frame's axes: x and z change places when it looks east or west.
    const bool side = std::fabs(f.x.z) > 0.7f;
    nymesh::ball(m, f.at(x, y, z), Vec3(side ? hz : hx, hy, side ? hx : hz), col, rings, sides);
}

void Kit::solid(float x, float y, float z, float hx, float hy, float hz, Surface s) {
    // Boxes are square to the world: a turned item gets the box round it.
    m_out->solid(f.at(x, y, z), Vec3(std::fabs(f.x.x) * hx + std::fabs(f.z.x) * hz, hy, std::fabs(f.x.z) * hx + std::fabs(f.z.z) * hz), s);
}
void Kit::lamp(float x, float y, float z, const Vec3& col, float power, float range) {
    m_out->lamps.push_back({ f.at(x, y, z), col, power, range, 66, 22 });
}

// ============================== lettering ====================================
namespace {
// Each stroke is two points of a grid three wide and five high: "0420" runs from the
// top left corner to the bottom right one.
const char* glyph(char c) {
    static const char* const letters[26] = {
        "0004 0424 2420 0222", "0004 0423 2302 0221 2100", "2404 0400 0020", "0004 0423 2321 2100", "2404 0400 0020 0212",
        "2404 0400 0212", "2404 0400 0020 2022 2212", "0004 2024 0222", "1014", "2420 2000 0001", "0004 0224 0220", "0400 0020",
        "0004 0412 1224 2420", "0004 0420 2024", "0004 0424 2420 2000", "0004 0424 2422 2202", "0004 0424 2420 2000 1120",
        "0004 0424 2422 2202 1220", "2404 0402 0222 2220 2000", "0424 1410", "0400 0020 2024", "0410 1024", "0400 0012 1220 2024",
        "0024 0420", "0412 2412 1210", "0424 2400 0020" };
    static const char* const figures[10] = {
        "0004 0424 2420 2000", "1014 1403", "0424 2422 2202 0200 0020", "0424 2420 2000 0222", "0402 0222 2420",
        "2404 0402 0222 2220 2000", "2404 0400 0020 2022 2202", "0424 2410", "0004 0424 2420 2000 0222", "2202 0204 0424 2420 2000" };
    if (c >= 'A' && c <= 'Z') return letters[c - 'A'];
    if (c >= 'a' && c <= 'z') return letters[c - 'a'];
    if (c >= '0' && c <= '9') return figures[c - '0'];
    return c == '-' ? "0222" : c == '\'' ? "1413" : c == '.' ? "1011" : c == '/' ? "0024" : "";
}
}

float Kit::text(SimpleMeshData& m, const char* s, const Vec3& c, const Vec3& right, const Vec3& up, float high, const Vec3& col, float weight, bool measure) {
    const float w = 0.56f * high, gap = 0.26f * high, half = 0.5f * weight * high;
    float total = 0.0f;
    for (const char* p = s; *p; ++p) total += (*p == ' ' ? 0.6f * w : *p == 'I' || *p == '1' ? 0.4f * w : w) + gap;
    total -= gap;
    if (measure) return total;
    const Vec3 R = f.dir(right.x, right.y, right.z), U = f.dir(up.x, up.y, up.z), n = normalizeSafe(cross(U, R), Vec3(0, 1, 0));
    Vec3 pen = at(c) - R * (0.5f * total) - U * (0.5f * high);
    for (const char* p = s; *p; ++p) {
        const bool thin = *p == 'I' || *p == '1';
        const float wide = *p == ' ' ? 0.6f * w : thin ? 0.4f * w : w;
        for (const char* g = glyph(*p); *g; g += g[4] ? 5 : 4) {
            auto point = [&](int k) {
                const float x = 0.5f * w * (float)(g[k] - '0') - (thin ? 0.3f * w : 0.0f), y = 0.25f * high * (float)(g[k + 1] - '0');
                return pen + R * x + U * y;
            };
            const Vec3 a = point(0), b = point(2), d = normalizeSafe(b - a, U), e = cross(n, d) * half;
            // Half a stroke longer at each end, so corners close.
            const Vec3 a2 = a - d * half, b2 = b + d * half;
            nymesh::facing(m, n, a2 - e, a2 + e, b2 + e, b2 - e, col);
        }
        pen += R * (wide + gap);
    }
    return total;
}

float Kit::sign(const char* s, float x, float y, float z, float high, const Vec3& col, bool back) {
    // Facing +z, the reader looks along -z, and in a left handed world -x is on his right.
    return text((*this)[S::Plaster], s, Vec3(x, y, z), Vec3(back ? 1.0f : -1.0f, 0, 0), Vec3(0, 1, 0), high, col);
}

// =============================== the plan ====================================
namespace {
constexpr float kCell = 12.0f;
int cellOf(float v) { return (int)std::floor(v / kCell) + 400; }
}

template <class F> void Plan::near_(const Rect& r, F&& fn) const {
    for (int x = cellOf(r.x0); x <= cellOf(r.x1); ++x)
        for (int z = cellOf(r.z0); z <= cellOf(r.z1); ++z) {
            const auto it = m_cells.find(x * 1000 + z);
            if (it == m_cells.end()) continue;
            for (int i : it->second) if (m_things[(size_t)i].kind && m_things[(size_t)i].r.meets(r)) fn(m_things[(size_t)i]);
        }
}

void Plan::add(const Rect& r, float y0, float y1, Kind k) {
    const int id = (int)m_things.size();
    m_things.push_back({ r, y0, y1, k });
    for (int x = cellOf(r.x0); x <= cellOf(r.x1); ++x)
        for (int z = cellOf(r.z0); z <= cellOf(r.z1); ++z) m_cells[x * 1000 + z].push_back(id);
}

bool Plan::clear(const Rect& r, float y0, float y1, int kinds, float gap) const {
    bool free = true;
    near_(r.grown(gap), [&](const Thing& t) { if ((t.kind & kinds) && t.y0 < y1 && y0 < t.y1) free = false; });
    return free;
}

float Plan::ceiling(const Rect& r) const {
    float low = 1e9f;
    const int nx = 1 + (int)((r.x1 - r.x0) / 2.5f), nz = 1 + (int)((r.z1 - r.z0) / 2.5f);
    for (int i = 0; i <= nx; ++i)
        for (int k = 0; k <= nz; ++k)
            low = std::min(low, m_city->decks().ceiling(lerpf(r.x0, r.x1, (float)i / (float)nx), lerpf(r.z0, r.z1, (float)k / (float)nz), -5.0f));
    return low;
}

bool Plan::passable(const Side& s, float d0, float d1) const {
    struct Gap { float a, b; };
    std::vector<Gap> open, next, taken;
    bool first = true;
    d0 = std::max(d0 - 8.0f, 0.0f);
    d1 = std::min(d1 + 8.0f, s.len);
    for (float d = d0; d <= d1; d += 0.5f) {
        const Rect r = s.rect(d - 0.56f, d + 0.56f, 0.0f, s.wide);
        taken.clear();
        near_(r, [&](const Thing& t) {
            if (!(t.kind & (Old | Own)) || t.y0 > 2.0f || t.y1 < 0.2f) return;
            const Vec3 a = Vec3(t.r.x0, 0, t.r.z0) - s.from, b = Vec3(t.r.x1, 0, t.r.z1) - s.from;
            const float i0 = dot(a, s.in), i1 = dot(b, s.in);
            taken.push_back({ std::min(i0, i1), std::max(i0, i1) });
        });
        std::sort(taken.begin(), taken.end(), [](const Gap& a, const Gap& b) { return a.a < b.a; });
        next.clear();
        float from = 0.0f;
        auto offer = [&](float a, float b) {
            if (b - a < 2.0f) return;
            bool joined = first;
            for (const Gap& g : open) joined = joined || std::min(g.b, b) - std::max(g.a, a) >= 2.0f;
            if (joined) next.push_back({ a, b });
        };
        for (const Gap& t : taken) { offer(from, t.a); from = std::max(from, t.b); }
        offer(from, s.wide);
        if (next.empty()) return false;
        open.swap(next);
        first = false;
    }
    return true;
}

void Plan::build(const NewYork& city, const RoadNet& net) {
    m_city = &city;
    m_things.clear();
    m_cells.clear();
    auto about = [&](const Vec3& c, float hx, float hz, float y0, float y1, Kind k) {
        add({ c.x - hx, c.z - hz, c.x + hx, c.z + hz }, y0, y1, k);
    };
    for (const NyBlock& b : city.blocks()) {
        for (const NyBox& x : b.boxes) {
            const float y0 = x.center.y - x.half.y, y1 = x.center.y + x.half.y;
            if (y1 < 0.1f || y0 > 12.0f) continue;                  // paving, roofs
            about(x.center, x.half.x, x.half.z, y0, y1, Old);
        }
        for (const NyTree& t : b.trees) {
            about(t.pos, 0.2f, 0.2f, 0, 3, Old);
            about(t.pos, 0.8f * t.radius, 0.8f * t.radius, 2.3f, t.height, Old);
        }
        for (const CityLamp& l : b.lamps) about(l.pos, 0.2f, 0.2f, 0, l.pos.y + 0.6f, Old);
        for (const CityFixture& x : b.fixtures) {
            float hx = 0.33f, hz = 0.33f, y = 1.2f;
            switch (x.kind) {
            case FixtureKind::Bench:     hx = 1.3f; hz = 0.4f; break;
            case FixtureKind::Newsstand: hx = 1.68f; hz = 1.05f; y = 2.8f; break;
            case FixtureKind::Cart:      hx = 1.68f; hz = 1.68f; y = 2.9f; break;     // its umbrella
            case FixtureKind::Mailbox:   hx = 0.36f; break;
            case FixtureKind::Grate:     hx = 0.5f; hz = 0.3f; y = 0.03f; break;
            default: break;
            }
            if (x.out.x != 0.0f) std::swap(hx, hz);
            if (x.kind == FixtureKind::Cart) {                      // only its body is in the way of feet
                const bool turn = x.out.x != 0.0f;
                about(x.base, turn ? 0.62f : 1.2f, turn ? 1.2f : 0.62f, 0, 1.6f, Old);
                about(x.base, hx, hz, 2.05f, y, Old);
            } else about(x.base, hx, hz, 0, y, x.kind == FixtureKind::Grate ? Flat : Old);
        }
    }
    // The stairs of the subway, their railings, and two metres before the first step.
    for (const nysub::Stair& q : nysub::allStairs()) {
        const Vec3 m = q.mouth - q.down;
        add({ std::min(q.hole.x0, m.x) - 0.15f, std::min(q.hole.z0, m.z) - 0.15f, std::max(q.hole.x1, m.x) + 0.15f, std::max(q.hole.z1, m.z) + 0.15f }, 0, 3.2f, Old);
    }
    for (const Decks::Solid& d : city.decks().solids())
        if (d.center.y - d.half.y < 6.0f) about(d.center, d.half.x, d.half.z, d.center.y - d.half.y, d.center.y + d.half.y, Old);

    for (int n = 0; n < net.nodeCount(); ++n) {
        const RoadNode& N = net.node(n);
        for (int i = 0; i < N.legs; ++i) {
            const int li = N.leg[i];
            const RoadLink& L = net.link(li);
            if (L.fast()) continue;
            const int end = L.a == n ? 0 : 1;
            const Vec3 away = end == 0 ? L.dir : L.dir * -1.0f, at = N.pos + away * L.trim[end];
            // Where a crossing lands: people step off here.
            if (N.legs >= 3) {
                const Vec3 u = away * 1.6f, v = L.right * (L.halfWidth() + 2.6f);
                add(Rect::of(at - u - v, at + u + v), 0.0f, 5.0f, Keep);
            }
            // The light RoadNet stands at the stop line of every approach.
            const int inDir = L.b == n ? 0 : 1;
            if (!N.signalled || L.lanes[inDir] <= 0) continue;
            const LaneRef kerb{ li, inDir, L.lanes[inDir] - 1 };
            const float s = net.laneLength(kerb);
            about(Land::plan(net.lanePoint(kerb, s)) + net.laneRightAt(kerb, s) * (L.laneWidth * 0.85f + 0.5f * L.parking), 0.25f, 0.25f, 0, 4.3f, Old);
        }
    }
}

} // namespace nystreet
} // namespace pm
