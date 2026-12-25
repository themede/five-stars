// NySignsSpace.cpp - a grid of everything that already stands near a wall.
#include "NySignsSpace.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nysign {

void Space::add(const Box& b) {
    const int x0 = std::max(0, (int)((b.lo[0] - kX0) / kCell)), x1 = std::min(kW - 1, (int)((b.hi[0] - kX0) / kCell)),
        z0 = std::max(0, (int)((b.lo[2] - kZ0) / kCell)), z1 = std::min(kD - 1, (int)((b.hi[2] - kZ0) / kCell));
    if (x0 > x1 || z0 > z1) return;
    const uint32_t id = (uint32_t)m_boxes.size();
    m_boxes.push_back(b);
    for (int z = z0; z <= z1; ++z) for (int x = x0; x <= x1; ++x) m_cells[(size_t)(z * kW + x)].push_back(id);
}

void Space::take(const Vec3& lo, const Vec3& hi) { add({ { lo.x, lo.y, lo.z }, { hi.x, hi.y, hi.z }, Vec3(), 0 }); }

void Space::take(const Wall& w, float x0, float x1, float y0, float y1, float z0, float z1) {
    const Vec3 a = w.at(x0, y0, z0), b = w.at(x1, y1, z1);
    take(Vec3(std::min(a.x, b.x), a.y, std::min(a.z, b.z)), Vec3(std::max(a.x, b.x), b.y, std::max(a.z, b.z)));
}

void Space::read(const NewYork& city, const NyDetail& out) {
    m_cells.assign((size_t)kW * kD, {});
    size_t many = 0;
    for (const NyPart& p : out.parts) many += p.tris();
    m_boxes.reserve(many / 2);
    auto mesh = [&](const SimpleMeshData& m) {
        for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
            const Vec3 &a = m.verts[m.idx[i]].pos, &b = m.verts[m.idx[i + 1]].pos, &c = m.verts[m.idx[i + 2]].pos;
            Box t{ { std::min({ a.x, b.x, c.x }), std::min({ a.y, b.y, c.y }), std::min({ a.z, b.z, c.z }) },
                { std::max({ a.x, b.x, c.x }), std::max({ a.y, b.y, c.y }), std::max({ a.z, b.z, c.z }) }, cross(b - a, c - a), 0 };
            if (t.hi[1] < .06f && t.lo[1] > -.3f) continue;          // the pavement itself and what is painted on it
            const float l = length(t.n);
            if (l < 1e-9f) continue;
            t.n = t.n * (1 / l); t.d = dot(t.n, a);
            add(t);
        }
    };
    for (const NyPart& p : out.parts) {
        for (const SimpleMeshData& m : p.skin) mesh(m);
        mesh(p.glow); mesh(p.glass);
    }
    auto tree = [&](const NyTree& t) { take(t.pos - Vec3(.35f, 0, .35f), t.pos + Vec3(.35f, 2.6f, .35f)); const float r = .72f * t.radius;
        take(t.pos + Vec3(-r, 2.6f, -r), t.pos + Vec3(r, t.height, r)); };
    for (const NyTree& t : out.trees) tree(t);
    for (const NyBlock& b : city.blocks()) {
        for (const NyTree& t : b.trees) tree(t);
        // not the houses: a sign hangs on them
        for (const NyBox& x : b.boxes) if (x.half.y > .1f && !(x.half.x > 2.5f && x.half.z > 2.5f)) take(x.center - x.half, x.center + x.half);
        for (const CityLamp& l : b.lamps) take(Vec3(l.pos.x - .17f, 0, l.pos.z - .17f), Vec3(l.pos.x + .17f, l.pos.y + .5f, l.pos.z + .17f));
        for (const CityFixture& f : b.fixtures) {                   // by the footprint of the largest of its kind
            if (f.kind == FixtureKind::Grate || f.kind == FixtureKind::Manhole || f.kind == FixtureKind::TreeBed) continue;
            const float r = f.kind == FixtureKind::Newsstand || f.kind == FixtureKind::Subway || f.kind == FixtureKind::Cart
                || f.kind == FixtureKind::Cafe ? 1.9f : f.kind == FixtureKind::Bench || f.kind == FixtureKind::BikeRack ? 1.1f : .4f;
            take(f.base - Vec3(r, 0, r), f.base + Vec3(r, f.kind == FixtureKind::Signpost ? 3.4f : 2.4f, r));
        }
    }
}

bool Space::free(const Vec3& lo, const Vec3& hi) const {
    const int x0 = std::max(0, (int)((lo.x - kX0) / kCell)), x1 = std::min(kW - 1, (int)((hi.x - kX0) / kCell)),
        z0 = std::max(0, (int)((lo.z - kZ0) / kCell)), z1 = std::min(kD - 1, (int)((hi.z - kZ0) / kCell));
    const Vec3 c = (lo + hi) * .5f, h = (hi - lo) * .5f;
    for (int z = z0; z <= z1; ++z) for (int x = x0; x <= x1; ++x)
        for (uint32_t i : m_cells[(size_t)(z * kW + x)]) {
            const Box& b = m_boxes[i];
            if (b.lo[0] >= hi.x || b.hi[0] <= lo.x || b.lo[1] >= hi.y || b.hi[1] <= lo.y || b.lo[2] >= hi.z || b.hi[2] <= lo.z) continue;
            // a whole box has no plane: 0 <= 0
            if (std::fabs(dot(b.n, c) - b.d) <= std::fabs(b.n.x) * h.x + std::fabs(b.n.y) * h.y + std::fabs(b.n.z) * h.z) return false;
        }
    return true;
}

bool Space::free(const Wall& w, float x0, float x1, float y0, float y1, float z0, float z1) const {
    const Vec3 a = w.at(x0, y0, z0), b = w.at(x1, y1, z1);
    return free(Vec3(std::min(a.x, b.x), a.y, std::min(a.z, b.z)), Vec3(std::max(a.x, b.x), b.y, std::max(a.z, b.z)));
}

float squareness(const Vec3& p) { return saturate((260 - std::hypot((p.x - kSquareX) * 1.5f, p.z - kSquareZ)) / 180); }

Quarter quarterOf(const nyhouse::House& h, const Vec3& p) {
    if (squareness(p) > .35f) return Theatre;
    switch (h.zone) {
    case NyZone::Tower: return Fine;
    case NyZone::Midrise: return ((int)std::floor(p.z / 240) + (int)std::floor(p.x / 300)) & 1 ? Fine : Plain;
    case NyZone::Warehouse: return Works;
    case NyZone::Strip: return Works;
    case NyZone::Brownstone: return Plain;
    default: return ((int)std::floor(p.z / 160) + (int)std::floor(p.x / 280)) & 1 ? Poor : Plain;
    }
}

} // namespace nysign
} // namespace pm
