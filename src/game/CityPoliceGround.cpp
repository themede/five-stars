// Where a body fits, what an eye sees, which doors a house has. See CityPoliceGround.h.
#include "CityPoliceGround.h"
#include "../world/NyRelief.h"
#include "../world/Roads.h"
#include "../world/Sidewalks.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace pm {
namespace {
constexpr float kPatch = 32.0f;
constexpr float kKnee = 0.46f, kCrown = 1.82f;             // what a wall has to reach into to be one
int patch(float v) { return (int)std::floor(v / kPatch); }
}

// ---- every box of the town ------------------------------------------------------------------
// relief: a house at the level of its lot, what stands in the open at its street's; a long wall in pieces.
void PoliceGround::addOnHill(const Vec3& c, const Vec3& h, bool stand) {
    auto put = [&](const Vec3& o, const Vec3& k, float up) { m_box.push_back({ o.x - k.x, o.y - k.y, o.z - k.z, o.x + k.x, o.y + k.y, o.z + k.z, stand, up }); };
    if (const NyRelief::Lot* l = NyRelief::holds(Vec3(c.x, c.y - h.y, c.z))) { put(c, h, l->y); return; }
    const bool alongX = h.x > h.z;
    const float half = std::max(h.x, h.z);
    int n = std::max(1, (int)std::ceil(half / 1.5f));
    auto mid = [&](int i) { const float s = half * ((2.0f * (float)i + 1.0f) / (float)n - 1.0f); return c + (alongX ? Vec3(s, 0, 0) : Vec3(0, 0, s)); };
    float lo = 1e9f, hi = -1e9f;
    for (int i = 0; i < n; ++i) { const Vec3 p = mid(i); const float y = NyRelief::street(p.x, p.z); lo = std::min(lo, y); hi = std::max(hi, y); }
    if (hi - lo < .10f) n = 1;
    Vec3 k = h;
    (alongX ? k.x : k.z) /= (float)n;
    for (int i = 0; i < n; ++i) { const Vec3 p = mid(i); put(p, k, NyRelief::street(p.x, p.z)); }
}
void PoliceGround::add(const Vec3& c, const Vec3& h, bool stand) {
    if (!(h.x > 0.0f) || !(h.z > 0.0f)) return;
    if (NyRelief::on() && c.y + h.y > -0.6f && c.x + h.x > Land::x0 && c.x - h.x < Land::x1 && c.z + h.z > Land::z0 && c.z - h.z < Land::z1) { addOnHill(c, h, stand); return; }
    m_box.push_back({ c.x - h.x, c.y - h.y, c.z - h.z, c.x + h.x, c.y + h.y, c.z + h.z, stand });
}
void PoliceGround::sortIn() {
    int x1 = -100000, z1 = -100000;
    m_x0 = m_z0 = 100000;
    // A deck a kilometre long would lie in a thousand squares; it does, there are few of them.
    for (const Box& b : m_box) { m_x0 = std::min(m_x0, cell(b.x0)); m_z0 = std::min(m_z0, cell(b.z0)); x1 = std::max(x1, cell(b.x1)); z1 = std::max(z1, cell(b.z1)); }
    m_nx = std::max(0, x1 - m_x0 + 1); m_nz = std::max(0, z1 - m_z0 + 1);
    m_grid.assign((size_t)m_nx * (size_t)m_nz, { 0, 0 });
    auto each = [&](const Box& b, auto f) {
        for (int z = cell(b.z0); z <= cell(b.z1); ++z) for (int x = cell(b.x0); x <= cell(b.x1); ++x) f(m_grid[(size_t)(z - m_z0) * (size_t)m_nx + (size_t)(x - m_x0)]);
    };
    for (const Box& b : m_box) each(b, [](Span& s) { ++s.count; });
    uint32_t from = 0;
    for (Span& s : m_grid) { s.from = from; from += s.count; s.count = 0; }
    m_list.resize(from);
    for (uint32_t i = 0; i < m_box.size(); ++i) each(m_box[i], [&](Span& s) { m_list[s.from + s.count++] = i; });
}
void PoliceGround::init(const NewYork& city, const RoadNet& roads, const WalkNet& walk, const NyDetail* detail) {
    m_city = &city; m_roads = &roads; m_walk = &walk;
    m_box.clear(); m_rooms.clear(); m_roomsAt.clear();
    std::vector<NewYork::Solid> all;
    city.solidsNear(Vec3(), 1e6f, all);
    m_box.reserve(all.size() + 4096);
    for (const NewYork::Solid& s : all) add(s.center, s.half, !s.rail && !s.deck);
    // Posts too thin for a solid of their own still are no place for a shoulder.
    m_blocks = city.allBlocks();
    for (const NyBlock* b : m_blocks)
        for (const CityFixture& f : b->fixtures) if (f.kind == FixtureKind::Signpost || f.kind == FixtureKind::Bollard) add(f.base + Vec3(0, 1.0f, 0), Vec3(.08f, 1.0f, .08f), false);
    m_cuts = city.cuts(); m_vaults = city.vaults(); m_land = NewYork::land();
    if (detail) {
        for (const NyTree& t : detail->trees) if (std::fabs(t.pos.y) < 1.5f) add(t.pos + Vec3(0, 1.4f, 0), Vec3(.17f, 1.4f, .17f), false);
        m_rooms = detail->rooms;
    }
    sortIn();
    for (size_t i = 0; i < m_rooms.size(); ++i)
        for (int x = patch(m_rooms[i].lo.x); x <= patch(m_rooms[i].hi.x); ++x) for (int z = patch(m_rooms[i].lo.z); z <= patch(m_rooms[i].hi.z); ++z) m_roomsAt[key(x, z)].push_back((int)i);
    findDoors();
    findStations();
}

// ---- a body -----------------------------------------------------------------------------------
bool PoliceGround::cutAway(float x, float z, float y) const {
    for (const NyRect& r : m_cuts) if (r.has(x, z)) return true;
    if (y > -0.6f) return false;
    for (const NyRect& r : m_vaults) if (r.has(x, z)) return true;
    return false;
}
float PoliceGround::floor(float x, float z, float y) const {
    float top = -1e9f;
    if (const Span* s = at(cell(x), cell(z)))
        for (uint32_t i = s->from; i < s->from + s->count; ++i) {
            const Box& b = m_box[m_list[i]];
            if (b.stand && x >= b.x0 && x <= b.x1 && z >= b.z0 && z <= b.z1 && b.y1 <= y + kStep && b.y1 > top) top = b.y1;
        }
    if (top >= 0.0f || y < -kStep) return cutAway(x, z, y) ? top : std::max(top, y < -kStep ? -1e9f : 0.0f);
    if (cutAway(x, z, y)) return top;
    for (const NyRect& r : m_land) if (r.has(x, z)) return 0.0f;
    return top;
}
bool PoliceGround::fits(const Vec3& p, float r) const {
    ++asked;
    const float y = floor(p.x, p.z, p.y);
    if (std::fabs(y - p.y) > .30f) return false;
    // A heel over an edge is all right, half a body over a stair well is not.
    if (floor(p.x + r * .8f, p.z, y) < y - .65f || floor(p.x - r * .8f, p.z, y) < y - .65f || floor(p.x, p.z + r * .8f, y) < y - .65f || floor(p.x, p.z - r * .8f, y) < y - .65f) return false;
    const float lo = y + kKnee, hi = y + kCrown;
    for (int z = cell(p.z - r); z <= cell(p.z + r); ++z) for (int x = cell(p.x - r); x <= cell(p.x + r); ++x) {
        const Span* s = at(x, z);
        if (!s) continue;
        for (uint32_t i = s->from; i < s->from + s->count; ++i) {
            const Box& b = m_box[m_list[i]];
            if (b.x0 < p.x + r && b.x1 > p.x - r && b.z0 < p.z + r && b.z1 > p.z - r && b.y0 < hi && b.y1 > lo) return false;
        }
    }
    return true;
}
bool PoliceGround::line(const Vec3& a, const Vec3& b, float r, float* end) const {
    const float d = lengthXZ(b - a);
    const int n = std::max(1, (int)std::ceil(d / .28f));
    float y = a.y, high = landAt(a);
    for (int i = 0; i <= n; ++i) {
        const float t = (float)i / (float)n, x = a.x + (b.x - a.x) * t, z = a.z + (b.z - a.z) * t, f = floor(x, z, y);
        if (f < y - .60f || !fits(Vec3(x, f, z), r)) return false;
        if (Land::floor) { if (!level(high, x, z, f)) return false; high = landAt(Vec3(x, f, z)); }
        y = f;
    }
    if (end) *end = y;
    return std::fabs(y - b.y) < 1.0f;
}
bool PoliceGround::settle(Vec3& p, float r, float within) const {
    for (float d = 0.0f; d <= within; d += .3f) {
        const int n = d > 0.0f ? 6 + (int)(d * 3.0f) : 1;
        for (int i = 0; i < n; ++i) {
            const float a = TWO_PI * (float)i / (float)n;
            Vec3 q = p + Vec3(d * std::sin(a), 0, d * std::cos(a));
            q.y = floor(q.x, q.z, p.y);
            if (std::fabs(q.y - p.y) < 1.0f && fits(q, r)) { p = q; return true; }
        }
    }
    return false;
}
bool PoliceGround::onRoad(const Vec3& p) const { return std::fabs(p.y) < 0.5f && m_walk->onRoadway(p); }

// ---- an eye -----------------------------------------------------------------------------------
// Does the ground itself stand between two real places? Asked every four metres, and only
// where the line is over the hills and lower than their top.
bool PoliceGround::hillBetween(const Vec3& a, const Vec3& b) {
    if (!Land::street) return false;
    const Vec3 d = b - a;
    float t0 = 0.0f, t1 = 1.0f;
    auto clip = [&](float from, float way, float lo, float hi) {
        if (std::fabs(way) < 1e-5f) return from >= lo && from <= hi;
        const float u = (lo - from) / way, v = (hi - from) / way;
        t0 = std::max(t0, std::min(u, v)); t1 = std::min(t1, std::max(u, v));
        return t0 < t1;
    };
    if (!clip(a.x, d.x, Land::x0, Land::x1) || !clip(a.z, d.z, Land::z0, Land::z1) || !clip(a.y, d.y, 0.0f, Land::top)) return false;
    const int n = 1 + (int)((t1 - t0) * lengthXZ(d) * .25f);
    for (int i = 0; i < n; ++i) {
        const float t = t0 + (t1 - t0) * ((float)i + .5f) / (float)n, x = a.x + d.x * t, y = a.y + d.y * t, z = a.z + d.z * t;
        // In a house that stands lower than the street behind it, its floor is what counts.
        if (y < Land::streetAt(x, z) && y < Land::floorAt(x, z)) return true;
    }
    return false;
}
bool PoliceGround::sees(const Vec3& from, const Vec3& what) const {
    ++looks;
    const Vec3 a = landUp(from), b = landUp(what), d = b - a;
    const float ix = std::fabs(d.x) > 1e-5f ? 1.0f / d.x : 1e9f, iy = std::fabs(d.y) > 1e-5f ? 1.0f / d.y : 1e9f, iz = std::fabs(d.z) > 1e-5f ? 1.0f / d.z : 1e9f;
    auto through = [&](const Box& q) {
        float t0 = 0.0f, t1 = 1.0f;
        const float lo[3] = { (q.x0 - a.x) * ix, (q.y0 + q.up - a.y) * iy, (q.z0 - a.z) * iz }, hi[3] = { (q.x1 - a.x) * ix, (q.y1 + q.up - a.y) * iy, (q.z1 - a.z) * iz };
        for (int k = 0; k < 3; ++k) { t0 = std::max(t0, std::min(lo[k], hi[k])); t1 = std::min(t1, std::max(lo[k], hi[k])); }
        return t0 < t1;
    };
    // The pavement itself hides what is under it, but for the wells of the stairs.
    if ((from.y > 0.0f) != (what.y > 0.0f)) {
        const float t = a.y / (a.y - b.y), x = a.x + d.x * t, z = a.z + d.z * t;
        bool well = false;
        for (const NyRect& r : m_cuts) well = well || r.has(x, z);
        if (!well) return false;
    }
    if (hillBetween(a, b)) return false;
    // From square to square along the line.
    int x = cell(a.x), z = cell(a.z);
    const int ex = cell(b.x), ez = cell(b.z), sx = d.x > 0 ? 1 : -1, sz = d.z > 0 ? 1 : -1;
    float tx = std::fabs(d.x) > 1e-5f ? ((float)(x + (sx > 0)) * kCell - a.x) * ix : 1e9f, tz = std::fabs(d.z) > 1e-5f ? ((float)(z + (sz > 0)) * kCell - a.z) * iz : 1e9f;
    const float dx = kCell * std::fabs(ix), dz = kCell * std::fabs(iz);
    for (int n = 0; n < 400; ++n) {
        if (const Span* s = at(x, z)) for (uint32_t i = s->from; i < s->from + s->count; ++i) if (through(m_box[m_list[i]])) return false;
        if (x == ex && z == ez) return true;
        if (tx < tz) { x += sx; tx += dx; } else { z += sz; tz += dz; }
    }
    return true;
}
float PoliceGround::shown(const Vec3& eye, const Vec3& feet) const {
    if (sees(eye, feet + Vec3(0, 1.15f, 0))) return 1.0f;
    return sees(eye, feet + Vec3(0, 1.68f, 0)) ? 0.5f : 0.0f;
}
float PoliceGround::highest(const Vec3& p, float reach) const {
    float top = 0.0f;
    for (const NyBlock* b : m_blocks) if (b->away(p) < reach) top = std::max(top, b->top);
    return top + Land::streetAt(p.x, p.z);
}

// ---- the long way ------------------------------------------------------------------------------
bool PoliceGround::road(const Vec3& from, const Vec3& to, std::vector<Vec3>& out) const {
    out.clear();
    std::vector<WalkStep> steps;
    if (!m_walk->route(Vec3(from.x, 0, from.z), Vec3(to.x, 0, to.z), steps) || steps.empty()) return false;
    for (const WalkStep& s : steps) {
        Vec3 p = s.pos;
        // WalkNet's line runs through lamp posts and stairs; a corner may stand in one.
        if (!settle(p, kBody, 2.4f)) p = s.pos;
        out.push_back(p);
    }
    return true;
}
void PoliceGround::pull(const Vec3& from, std::vector<Vec3>& way, float r, int most) const {
    Vec3 at = from;
    for (size_t i = 0; i < way.size() && most > 0; ++i) {
        size_t far_ = i;
        for (size_t k = std::min(way.size() - 1, i + 6); k > i && most > 0; --k, --most) {
            if (lengthXZ(way[k] - at) > 34.0f || std::fabs(way[k].y - at.y) > 1.5f) continue;
            if (line(at, way[k], r)) { far_ = k; break; }
        }
        if (far_ > i) way.erase(way.begin() + (ptrdiff_t)i, way.begin() + (ptrdiff_t)far_);
        at = way[i];
    }
}

// ---- doors --------------------------------------------------------------------------------------
int PoliceGround::roomAt(const Vec3& p) const {
    const auto it = m_roomsAt.find(key(patch(p.x), patch(p.z)));
    if (it == m_roomsAt.end()) return -1;
    for (int i : it->second) {
        const NyRoom& r = m_rooms[(size_t)i];
        if (p.x > r.lo.x && p.x < r.hi.x && p.z > r.lo.z && p.z < r.hi.z && p.y > r.lo.y - .5f && p.y < r.hi.y) return i;
    }
    return -1;
}
// Along each wall of each room at the level of the street: where one can walk from inside to the open.
void PoliceGround::findDoors() {
    m_doors.clear();
    for (size_t i = 0; i < m_rooms.size(); ++i) {
        const NyRoom& r = m_rooms[i];
        if (r.lo.y < -.5f || r.lo.y > 1.4f || r.hi.x - r.lo.x < 1.5f || r.hi.z - r.lo.z < 1.5f) continue;
        for (int side = 0; side < 4; ++side) {
            const bool alongX = side < 2;
            const float from = alongX ? r.lo.x : r.lo.z, to = alongX ? r.hi.x : r.hi.z;
            float open = -1e9f, last = -1e9f;
            Vec3 in, out;
            auto close = [&] {
                if (open < -1e8f) return;
                PoliceDoor d{ in, out, (int)i };
                bool known = false;
                for (const PoliceDoor& o : m_doors) known = known || length(o.out - d.out) < 1.6f;
                if (!known) m_doors.push_back(d);
                open = -1e9f;
            };
            for (float s = from + .5f; s <= to - .5f; s += .3f) {
                Vec3 a, b;
                if (side == 0) { a = Vec3(s, 0, r.lo.z + .6f); b = Vec3(s, 0, r.lo.z - 1.9f); }
                else if (side == 1) { a = Vec3(s, 0, r.hi.z - .6f); b = Vec3(s, 0, r.hi.z + 1.9f); }
                else if (side == 2) { a = Vec3(r.lo.x + .6f, 0, s); b = Vec3(r.lo.x - 1.9f, 0, s); }
                else { a = Vec3(r.hi.x - .6f, 0, s); b = Vec3(r.hi.x + 1.9f, 0, s); }
                a.y = floor(a.x, a.z, r.lo.y + .1f);
                bool ok = a.y > r.lo.y - .5f && a.y < r.lo.y + .8f && fits(a);
                if (ok) { b.y = floor(b.x, b.z, a.y); ok = b.y > -.3f && b.y < 1.0f && std::fabs(b.y - a.y) < .9f && line(a, b) && roomAt(b) < 0; }
                if (ok) {
                    if (open < -1e8f) open = s;
                    last = s;
                    const float mid = .5f * (open + last);
                    in = alongX ? Vec3(mid, a.y, a.z) : Vec3(a.x, a.y, mid);
                    out = alongX ? Vec3(mid, b.y, b.z) : Vec3(b.x, b.y, mid);
                    if (last - open > 4.0f) close();                     // an open side: a door every four metres of it
                } else close();
            }
            close();
        }
    }
}
// The stairs of one station lie within a train's length of each other.
void PoliceGround::findStations() {
    m_stations.clear();
    for (const NyRect& r : m_cuts) {
        const Vec3 c(.5f * (r.x0 + r.x1), 0, .5f * (r.z0 + r.z1));
        const bool alongX = r.x1 - r.x0 > r.z1 - r.z0;
        // The head of the stair is the end from which a body can walk into the well.
        Vec3 head = c;
        bool found = false;
        for (float e : { -1.0f, 1.0f }) {
            const Vec3 o = alongX ? Vec3(e > 0 ? r.x1 + .5f : r.x0 - .5f, 0, c.z) : Vec3(c.x, 0, e > 0 ? r.z1 + .5f : r.z0 - .5f);
            const Vec3 i = alongX ? Vec3(o.x - e * 1.6f, 0, o.z) : Vec3(o.x, 0, o.z - e * 1.6f);
            const float y = floor(i.x, i.z, 0.0f);
            if (fits(o, .25f) && y < -.15f && y > -1.6f) { head = o; found = true; }
        }
        if (!found) continue;
        PoliceStation* best = nullptr;
        for (PoliceStation& s : m_stations) for (const Vec3& q : s.stairs) if (lengthXZ(q - head) < 75.0f) best = &s;
        if (!best) { m_stations.push_back({}); best = &m_stations.back(); }
        best->stairs.push_back(head);
    }
    for (PoliceStation& s : m_stations) {
        for (const Vec3& q : s.stairs) s.at += q;
        s.at = s.at * (1.0f / (float)s.stairs.size());
    }
}
int PoliceGround::stationAt(const Vec3& p) const {
    int best = -1;
    float least = 220.0f;
    for (size_t i = 0; i < m_stations.size(); ++i) for (const Vec3& q : m_stations[i].stairs) if (const float d = lengthXZ(q - p); d < least) { least = d; best = (int)i; }
    return best;
}
void PoliceGround::exits(const Vec3& p, std::vector<Vec3>& out) const {
    out.clear();
    if (under(p)) {
        if (const int s = stationAt(p); s >= 0) out = m_stations[(size_t)s].stairs;
    } else if (const int r = roomAt(p); r >= 0) {
        // Rooms that touch are one house: the back door of the kitchen counts for the bar.
        const NyRoom& a = m_rooms[(size_t)r];
        for (const PoliceDoor& d : m_doors) {
            const NyRoom& b = m_rooms[(size_t)d.room];
            const float gx = std::max(std::max(b.lo.x - a.hi.x, a.lo.x - b.hi.x), 0.0f), gz = std::max(std::max(b.lo.z - a.hi.z, a.lo.z - b.hi.z), 0.0f);
            if (d.room == r || (gx < 1.2f && gz < 1.2f && lengthXZ(d.out - p) < 60.0f)) out.push_back(d.out);
        }
    }
    std::sort(out.begin(), out.end(), [&](const Vec3& a, const Vec3& b) { return lengthSq(a - p) < lengthSq(b - p); });
}

int PoliceGround::linkAt(const Vec3& p, float reach) const { return m_roads->nearestLink(landUp(p), reach); }

// ---- words ---------------------------------------------------------------------------------------
std::string PoliceGround::street(const Vec3& p) const {
    if (p.x > ny::kParkX0 && p.x < ny::kParkX1 && p.z > ny::kParkZ0 && p.z < ny::kParkZ1) return "Hamilton Green";
    const int l = linkAt(Vec3(p.x, 0, p.z), 60.0f);
    const char* n = l >= 0 ? m_roads->streetName(l) : "";
    if (*n) return n;
    // What has no name of its own is called after the nearest thing on the map.
    float least = 1e18f;
    const char* best = "the river";
    for (const NyLabel& q : m_city->labels()) if (q.rank > 0 && lengthSq(q.pos - p) < least) { least = lengthSq(q.pos - p); best = q.text; }
    return best;
}
std::string PoliceGround::corner(const Vec3& p) const {
    const std::string a = street(p);
    const int own = linkAt(Vec3(p.x, 0, p.z), 60.0f);
    std::vector<int> near_;
    m_roads->linksNear(Vec3(p.x, 0, p.z), 48.0f, near_);
    float least = 1e18f;
    std::string b;
    for (int l : near_) {
        const char* n = m_roads->streetName(l);
        const RoadLink& L = m_roads->link(l);
        if (!*n || a == n || (own >= 0 && std::fabs(dot(L.dir, m_roads->link(own).dir)) > .6f)) continue;
        float s, side;
        m_roads->project(l, p, s, side);
        const Vec3 q = m_roads->node(L.a).pos + L.dir * clampf(s, 0, L.length);
        if (const float d = lengthSq(Vec3(q.x - p.x, 0, q.z - p.z)); d < least) { least = d; b = n; }
    }
    return b.empty() ? a : a + " and " + b;
}
const char* PoliceGround::heading(const Vec3& v) const {
    static const char* const name[8] = { "north", "north-east", "east", "south-east", "south", "south-west", "west", "north-west" };
    return name[(int)std::floor(wrap01(std::atan2(v.x, v.z) / TWO_PI + 1.0f / 16.0f) * 8.0f) & 7];
}

// ---- a search over the squares ----------------------------------------------------------------------
void PoliceWay::begin(const Vec3& from, const Vec3& to, float r, float near_, int most) {
    m_state = Busy; m_from = from; m_to = to; m_r = r; m_near = near_; m_most = most; m_done = 0; m_best = -1; m_bestAway = 1e9f; m_avoid = Avoid();
    m_node.clear(); m_open.clear(); m_by.clear(); m_way.clear();
    const float q = PoliceGround::kSquare;
    m_node.push_back({ (int)std::lround(from.x / q), (int)std::lround(from.z / q), from.y, 0.0f, -1, false });
    m_by[key(m_node[0].x, m_node[0].z, from.y)] = 0;
    m_open.push_back({ ahead(from.x, from.y, from.z), 0 });
}
float PoliceWay::ahead(float x, float y, float z) const {
    // A little more than the truth: a way one per cent longer found in half the squares.
    const float dx = std::fabs(m_to.x - x), dz = std::fabs(m_to.z - z);
    return 1.08f * (std::max(dx, dz) + .4142f * std::min(dx, dz)) + 1.5f * std::fabs(m_to.y - y);
}
PoliceWay::State PoliceWay::step(const PoliceGround& g, int squares) {
    if (m_state != Busy) return m_state;
    const float q = PoliceGround::kSquare;
    static const int dx[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, dz[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
    for (; squares > 0; --squares) {
        if (m_open.empty() || m_done >= m_most) {
            // Not all the way, but nearer: somebody on a roof is waited for at its foot.
            if (m_best > 0 && m_bestAway < .6f * ahead(m_from.x, m_from.y, m_from.z)) { finish(g, m_best); m_state = Found; } else m_state = Failed;
            return m_state;
        }
        std::pop_heap(m_open.begin(), m_open.end());
        const int i = m_open.back().node;
        m_open.pop_back();
        if (m_node[(size_t)i].shut) continue;
        m_node[(size_t)i].shut = true;
        const Node n = m_node[(size_t)i];
        ++m_done;
        const float x = (float)n.x * q, z = (float)n.z * q, away = ahead(x, n.y, z), high = landAt(Vec3(x, n.y, z));
        if (away < m_bestAway) { m_bestAway = away; m_best = i; }
        if (std::fabs(n.y - m_to.y) < 1.0f && sq(x - m_to.x) + sq(z - m_to.z) < sq(std::max(m_near, q * .8f))) { finish(g, i); return m_state = Found; }
        bool side[4] = {};
        for (int k = 0; k < 8; ++k) {
            // A corner is not cut through a wall.
            if (k >= 4 && !(side[dx[k] > 0 ? 0 : 1] && side[dz[k] > 0 ? 2 : 3])) continue;
            const float nx = (float)(n.x + dx[k]) * q, nz = (float)(n.z + dz[k]) * q, y = g.floor(nx, nz, n.y);
            if (y < n.y - .62f || !g.fits(Vec3(nx, y, nz), m_r) || !PoliceGround::level(high, nx, nz, y)) continue;
            if (k < 4) side[k] = true;
            float step_ = (k < 4 ? q : q * 1.4142f) * (1.0f + (std::fabs(y - n.y) > .05f ? .5f : 0.0f));
            if (m_avoid.radius > 0.0f) if (const float d = std::sqrt(sq(nx - m_avoid.at.x) + sq(nz - m_avoid.at.z)); d < m_avoid.radius) step_ += m_avoid.cost * q * (1.0f - d / m_avoid.radius);
            const float cost = n.cost + step_;
            const uint64_t id = key(n.x + dx[k], n.z + dz[k], y);
            const auto it = m_by.find(id);
            int to;
            if (it == m_by.end()) { to = (int)m_node.size(); m_node.push_back({ n.x + dx[k], n.z + dz[k], y, cost, i, false }); m_by.emplace(id, to); }
            else { to = it->second; Node& o = m_node[(size_t)to]; if (o.shut || o.cost <= cost + 1e-4f) continue; o.cost = cost; o.from = i; o.y = y; }
            m_open.push_back({ cost + ahead(nx, y, nz), to });
            std::push_heap(m_open.begin(), m_open.end());
        }
    }
    return m_state;
}
void PoliceWay::finish(const PoliceGround& g, int node) {
    const float q = PoliceGround::kSquare;
    m_way.clear();
    for (int i = node; i > 0; i = m_node[(size_t)i].from) m_way.push_back(Vec3((float)m_node[(size_t)i].x * q, m_node[(size_t)i].y, (float)m_node[(size_t)i].z * q));
    std::reverse(m_way.begin(), m_way.end());
    // Only where it bends; and a bend whose ends see each other is none.
    std::vector<Vec3> kept;
    for (size_t i = 0; i < m_way.size(); ++i) {
        const bool last = i + 1 == m_way.size();
        if (!last && i > 0) {
            const Vec3 a = m_way[i] - m_way[i - 1], b = m_way[i + 1] - m_way[i];
            if (std::fabs(a.x * b.z - a.z * b.x) < 1e-3f && std::fabs(a.y - b.y) < .02f) continue;
        }
        kept.push_back(m_way[i]);
    }
    m_way.swap(kept);
    g.pull(m_from, m_way, m_r, 40);
}

} // namespace pm
