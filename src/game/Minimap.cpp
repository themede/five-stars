#include "Minimap.h"
#include "../world/Roads.h"
#include "Traffic.h"
#include <cmath>
#include <algorithm>

namespace pm {
namespace {

// Segment vs disc. Both ends inside: keep. Otherwise keep the chord of the
// intersection. A long avenue that only clips the rim still draws the piece
// that is actually on the map, and nothing past it.
bool clipSegDisc(Vec3 a, Vec3 b, const Vec3& c, float r, Vec3& oa, Vec3& ob) {
    a.y = 0.0f; b.y = 0.0f;
    const Vec3 ac(a.x - c.x, 0.0f, a.z - c.z);
    const Vec3 bc(b.x - c.x, 0.0f, b.z - c.z);
    const float r2 = r * r;
    const bool ain = lengthSq(ac) <= r2;
    const bool bin = lengthSq(bc) <= r2;
    if (ain && bin) { oa = a; ob = b; return true; }

    const Vec3 d = b - a;
    const float A = dot(d, d);
    if (A < 1.0e-8f) return false;
    const Vec3 f = a - c;
    const float B = 2.0f * dot(f, d);
    const float C = dot(f, f) - r2;
    const float disc = B * B - 4.0f * A * C;
    if (disc < 0.0f) return false;
    const float s = std::sqrt(disc);
    float t0 = (-B - s) / (2.0f * A);
    float t1 = (-B + s) / (2.0f * A);
    if (t0 > t1) { const float tmp = t0; t0 = t1; t1 = tmp; }
    const float u0 = clampf(t0, 0.0f, 1.0f);
    const float u1 = clampf(t1, 0.0f, 1.0f);
    if (u1 - u0 < 1.0e-4f) return false;
    oa = a + d * u0;
    ob = a + d * u1;
    return true;
}

} // namespace

void Minimap::setView(const Vec3& origin, float yaw) {
    const Vec3 o(origin.x, 0.0f, origin.z);
    const float y = wrapPi(yaw);
    if (lengthXZ(o - m_origin) > 0.05f || std::fabs(wrapPi(y - m_yaw)) > 0.02f)
        m_cacheKey = 0;
    m_origin = o;
    m_yaw = y;
}

bool Minimap::worldToDisc(const Vec3& world, float& dx, float& dy) const {
    const float range = std::max(settings.range, 1.0f);
    Vec3 d(world.x - m_origin.x, 0.0f, world.z - m_origin.z);
    if (settings.rotate)
        d = rotate(Quat::rotY(-m_yaw), d);
    dx = d.x / range;
    dy = d.z / range;
    // The map with road classes fills its square; the old one is a disc.
    if (settings.classes) return std::fabs(dx) <= 1.0f && std::fabs(dy) <= 1.0f;
    return (dx * dx + dy * dy) <= 1.02f;
}

bool Minimap::worldToMap(const Vec3& world, float sx, float sy, float size,
                         float& mx, float& my) const {
    float dx, dy;
    if (!worldToDisc(world, dx, dy)) return false;
    const float r = size * 0.5f;
    mx = sx + r + dx * r;
    my = sy + r - dy * r;          // screen Y grows down; disc +Y is up
    return true;
}

void Minimap::clearMarks() { m_marks.clear(); }

void Minimap::addMark(const MapMark& m) { m_marks.push_back(m); }

void Minimap::addMark(MapMarkKind kind, const Vec3& pos, float yaw) {
    MapMark m;
    m.pos = pos;
    m.yaw = yaw;
    m.kind = kind;
    m_marks.push_back(m);
}

int Minimap::marksInRange(MapMarkKind kind) const {
    int n = 0;
    float dx, dy;
    for (size_t i = 0; i < m_marks.size(); ++i) {
        if (m_marks[i].kind != kind) continue;
        if (worldToDisc(m_marks[i].pos, dx, dy)) ++n;
    }
    return n;
}

int Minimap::cellIndex(float x, float z) const {
    const float cell = std::max(settings.cell, 1.0f);
    const int ix = (int)std::floor(x / cell) + kFogN / 2;
    const int iz = (int)std::floor(z / cell) + kFogN / 2;
    if (ix < 0 || iz < 0 || ix >= kFogN || iz >= kFogN) return -1;
    return iz * kFogN + ix;
}

void Minimap::reveal(const Vec3& pos, float radius) {
    const float cell = std::max(settings.cell, 1.0f);
    const float r = std::max(radius, cell * 0.5f);
    const int steps = (int)std::ceil(r / cell) + 1;
    const int cx = (int)std::floor(pos.x / cell);
    const int cz = (int)std::floor(pos.z / cell);
    const float r2 = r * r;
    for (int dz = -steps; dz <= steps; ++dz) {
        for (int dx = -steps; dx <= steps; ++dx) {
            const float wx = ((float)(cx + dx) + 0.5f) * cell;
            const float wz = ((float)(cz + dz) + 0.5f) * cell;
            if (sq(wx - pos.x) + sq(wz - pos.z) > r2) continue;
            const int i = cellIndex(wx, wz);
            if (i >= 0) m_fog[i] = 1;
        }
    }
}

bool Minimap::revealed(const Vec3& pos) const {
    const int i = cellIndex(pos.x, pos.z);
    return i >= 0 && m_fog[i] != 0;
}

int Minimap::revealedCells() const {
    int n = 0;
    for (int i = 0; i < kFogN * kFogN; ++i) n += (m_fog[i] != 0);
    return n;
}

bool Minimap::clipToDisc(Vec3 a, Vec3 b, Vec3& oa, Vec3& ob) const {
    if (!clipSegDisc(a, b, m_origin, settings.range * (settings.classes ? 1.42f : 1.0f), oa, ob)) return false;
    if (!settings.classes) return true;
    // The rest of the way to the square: cut against each side of it, in its frame.
    struct { float x, y; } p, q;
    worldToDisc(oa, p.x, p.y);
    worldToDisc(ob, q.x, q.y);
    float t0 = 0.0f, t1 = 1.0f;
    const float d[2] = { q.x - p.x, q.y - p.y }, o[2] = { p.x, p.y };
    for (int k = 0; k < 2; ++k)
        for (float side : { -0.995f, 0.995f }) {
            const float s = side > 0 ? 1.0f : -1.0f, num = s * (side - o[k]), den = s * d[k];
            if (std::fabs(den) < 1e-7f) { if (num < 0) return false; continue; }
            if (den > 0) t1 = std::min(t1, num / den); else t0 = std::max(t0, num / den);
        }
    if (t1 - t0 < 1e-4f) return false;
    const Vec3 a0 = oa, b0 = ob;
    oa = lerp(a0, b0, t0);
    ob = lerp(a0, b0, t1);
    return true;
}

void Minimap::rebuildCache() const {
    const uint32_t key =
        (uint32_t)(m_origin.x * 4.0f) ^ ((uint32_t)(m_origin.z * 4.0f) << 10) ^
        ((uint32_t)((m_yaw + 4.0f) * 64.0f) << 20) ^
        (m_roads ? (uint32_t)m_roads->linkCount() : 0u);
    if (key == m_cacheKey && !m_cachedRoads.empty()) return;
    m_cacheKey = key;
    gatherRoads(m_cachedRoads);
}

int Minimap::gatherRoads(std::vector<RoadSeg>& out) const {
    out.clear();
    if (!m_roads) return 0;
    const int n = m_roads->linkCount();
    out.reserve((size_t)n);
    for (int i = 0; i < n; ++i) {
        const RoadLink& L = m_roads->link(i);
        if (L.a < 0 || L.b < 0) continue;
        if (L.shape >= 0) {
            // A bent road is its own cross sections, not the chord between its ends.
            const RoadShape& S = m_roads->shape(L.shape);
            for (size_t k = 0; k + 1 < S.p.size(); k += 2) {
                RoadSeg s;
                s.cls = (int)L.cls; s.half = L.halfWidth();
                if (clipToDisc(S.p[k], S.p[std::min(k + 2, S.p.size() - 1)], s.a, s.b)) out.push_back(s);
            }
            continue;
        }
        const Vec3 a = m_roads->node(L.a).pos;
        const Vec3 b = m_roads->node(L.b).pos;
        Vec3 ca, cb;
        if (!clipToDisc(a, b, ca, cb)) continue;
        RoadSeg s;
        s.a = ca; s.b = cb;
        s.cls = (int)L.cls; s.half = L.halfWidth();
        out.push_back(s);
    }
    return (int)out.size();
}

void Minimap::addTraffic(const Traffic& traffic) {
    for (int i = 0; i < traffic.count(); ++i) {
        const TrafficCar& c = traffic.car(i);
        if (c.stray) continue;                               // a parked car, a little further on
        addMark(c.wrecked() ? MapMarkKind::Wreck : MapMarkKind::Traffic,
                c.pos, c.yaw);
    }
}

} // namespace pm
