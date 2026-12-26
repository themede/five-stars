// JobsWorld.cpp - where in the city work can take you, and how long the way is. See Jobs.h.
#include "Jobs.h"
#include "CityFleet.h"
#include "CityMap.h"
#include "../world/LandHeight.h"
#include "../world/NewYork.h"
#include "../world/NyDetail.h"
#include "../world/Roads.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm {
using namespace jobtune;
namespace {
constexpr float kCell = 16.0f;
constexpr float kWalkX = 752.0f;             // the middle of the river walk
constexpr float kPavement = 1.9f;            // kerb to where a person waits
constexpr int   kToRiver[] = { 0, 3, 10, 18, 24 };       // the streets that reach the river

bool onQuay(const Vec3& p) { return p.x > 735.0f && p.x < ny::kShoreX; }

uint32_t mix(uint32_t n) { n = (n ^ (n >> 13)) * 0x5bd1e995u; return n ^ (n >> 15); }

const char* siteFallback(NySite s) {
    static const char* const n[] = { "the spire", "the railway terminal", "the library", "the crowned tower", "the glass plaza",
                                     "the cathedral", "the wedge", "the museum", "the court house", "the market hall" };
    static_assert(sizeof n / sizeof n[0] == (size_t)NySite::Count, "a name for each site");
    return n[(int)s];
}
int nearestStreet(float z) {
    int best = 0;
    for (int k = 1; k < ny::kStreets; ++k)
        if (k != ny::kCross && std::fabs(z - ny::streetZ(k)) < std::fabs(z - ny::streetZ(best))) best = k;
    return best;
}
// House numbers as the real grid has them: on a street a hundred to a block,
// counted away from Fifth Avenue; on an avenue from the south end. Odd on one side.
std::string address(const RoadNet& net, int link, const Vec3& p, float side) {
    const RoadLink& L = net.link(link);
    char out[80];
    if (std::fabs(L.dir.x) > 0.7f) {
        const float from5th = p.x - ny::kAvenueX[2];
        const int n = 2 * (int)(std::fabs(from5th) / 270.0f * 50.0f) + (side * L.right.z > 0.0f ? 1 : 2);
        std::snprintf(out, sizeof out, "%d %s %s", n, from5th < 0.0f ? "West" : "East", net.streetName(link));
    } else {
        const int n = 2 * (int)((p.z + 970.0f) * 0.4f) + (side * L.right.x > 0.0f ? 1 : 2);
        std::snprintf(out, sizeof out, "%d %s", n, net.streetName(link));
    }
    return out;
}
}

bool jobHourIn(float hour, float from, float to) {
    if (to - from >= 24.0f) return true;
    from = std::fmod(from + 24.0f, 24.0f);
    to = std::fmod(to + 24.0f, 24.0f);
    return from <= to ? hour >= from && hour < to : hour >= from || hour < to;
}

// ================================ what stands ================================
void JobWorld::gridSolids(const NewYork& city) {
    std::vector<NewYork::Solid> all;
    city.solidsNear(Vec3(100, 0, 0), 1.0e5f, all);
    m_boxes.clear();
    m_gx = -760.0f; m_gz = -1120.0f;
    m_gw = (int)(1840.0f / kCell); m_gh = (int)(2240.0f / kCell);
    m_grid.assign((size_t)m_gw * (size_t)m_gh, {});
    for (const NewYork::Solid& s : all) {
        if (s.center.y + s.half.y < 0.25f) continue;             // paving, not an obstacle
        const int x0 = std::max((int)((s.center.x - s.half.x - m_gx) / kCell), 0), x1 = std::min((int)((s.center.x + s.half.x - m_gx) / kCell), m_gw - 1);
        const int z0 = std::max((int)((s.center.z - s.half.z - m_gz) / kCell), 0), z1 = std::min((int)((s.center.z + s.half.z - m_gz) / kCell), m_gh - 1);
        if (x1 < x0 || z1 < z0) continue;
        const uint32_t id = (uint32_t)m_boxes.size();
        m_boxes.push_back({ s.center, s.half });
        for (int z = z0; z <= z1; ++z)
            for (int x = x0; x <= x1; ++x) m_grid[(size_t)z * (size_t)m_gw + (size_t)x].push_back(id);
    }
}

const std::vector<uint32_t>* JobWorld::cell(float x, float z) const {
    const int i = (int)std::floor((x - m_gx) / kCell), k = (int)std::floor((z - m_gz) / kCell);
    return i < 0 || k < 0 || i >= m_gw || k >= m_gh ? nullptr : &m_grid[(size_t)k * (size_t)m_gw + (size_t)i];
}

// relief: the boxes are those of the plan, whoever asks stands on the ground of the game.
static Vec3 planned(const Vec3& p) { return Vec3(p.x, p.y - Land::floorAt(p.x, p.z), p.z); }

bool JobWorld::clear(const Vec3& where, float r) const {
    const Vec3 p = planned(where);
    for (const NyRect& c : m_city->cuts())
        if (p.x > c.x0 - r && p.x < c.x1 + r && p.z > c.z0 - r && p.z < c.z1 + r) return false;
    for (float dx : { -r, r }) for (float dz : { -r, r }) {
        const std::vector<uint32_t>* in = cell(p.x + dx, p.z + dz);
        if (!in) return false;
        for (uint32_t id : *in) {
            const Box& b = m_boxes[id];
            if (b.c.y - b.h.y > p.y + 1.85f || b.c.y + b.h.y < p.y + 0.25f) continue;
            if (std::fabs(b.c.x - p.x) < b.h.x + r && std::fabs(b.c.z - p.z) < b.h.z + r) return false;
        }
    }
    return true;
}

bool JobWorld::sees(const Vec3& eye, const Vec3& goal, float spare) const {
    const Vec3 from = planned(eye), at = planned(goal);
    const Vec3 d = at - from;
    const float len = length(d);
    if (len < 1.0f) return true;
    const float end = std::max(1.0f - spare / len, 0.0f);
    const float inv[3] = { 1.0f / (std::fabs(d.x) > 1e-5f ? d.x : 1e-5f), 1.0f / (std::fabs(d.y) > 1e-5f ? d.y : 1e-5f),
                           1.0f / (std::fabs(d.z) > 1e-5f ? d.z : 1e-5f) };
    const std::vector<uint32_t>* last = nullptr;
    for (float s = 0.0f; s < len * end; s += 0.4f * kCell) {
        const Vec3 q = from + d * (s / len);
        const std::vector<uint32_t>* in = cell(q.x, q.z);
        if (!in || in == last) continue;
        last = in;
        for (uint32_t id : *in) {
            const Box& b = m_boxes[id];
            if (b.h.x < 0.6f && b.h.z < 0.6f) continue;           // a post or a trunk hides nothing
            float t0 = 0.0f, t1 = end;
            const float c[3] = { b.c.x - from.x, b.c.y - from.y, b.c.z - from.z }, h[3] = { b.h.x, b.h.y, b.h.z };
            for (int k = 0; k < 3; ++k) {
                float a = (c[k] - h[k]) * inv[k], e = (c[k] + h[k]) * inv[k];
                if (a > e) std::swap(a, e);
                t0 = std::max(t0, a); t1 = std::min(t1, e);
            }
            if (t0 < t1) return false;
        }
    }
    return true;
}

// ================================ the places =================================
void JobWorld::findSpots() {
    m_spots.clear();
    const RoadNet& net = *m_net;
    for (int li = 0; li < net.linkCount(); ++li) {
        const RoadLink& L = net.link(li);
        if (L.fast() || L.shape >= 0 || L.length < 60.0f) continue;
        if (std::max(net.node(L.a).pos.x, net.node(L.b).pos.x) > ny::kAvenueX[5] + 1.0f) continue;     // no pavements by the river
        for (int d = 0; d < 2; ++d) {
            if (L.lanes[d] <= 0) continue;
            const LaneRef lane{ li, d, L.lanes[d] - 1 };
            const float len = net.laneLength(lane);
            const int n = std::max(1, (int)((len - 24.0f) / 44.0f));
            for (int i = 0; i < n; ++i) {
                const float mid = 12.0f + (len - 24.0f) * ((float)i + 0.5f) / (float)n;
                for (float shift : { 0.0f, 2.0f, -2.0f, 4.0f, -4.0f, 6.5f, -6.5f, 9.0f, -9.0f }) {
                    const float s = clampf(mid + shift, 12.0f, len - 12.0f);
                    const Vec3 at = net.lanePoint(lane, s), right = net.laneRight(lane);
                    const float kerb = 0.5f * (L.laneWidth + L.parking);       // from the middle of the lane
                    const Vec3 walk = at + right * (kerb + kPavement);
                    bool open = clear(walk, 0.45f) && clear(at, 0.9f);
                    for (float o = kerb - 0.6f; open && o < kerb + kPavement; o += 0.4f) open = clear(at + right * o, 0.32f);
                    if (!open) continue;
                    JobSpot spot;
                    spot.at = at;
                    spot.walk = walk;
                    const Vec3 f = net.laneDir(lane);
                    spot.yaw = std::atan2(f.x, f.z);
                    spot.look = walk + right * 4.0f + Vec3(0, 1.4f, 0);
                    spot.name = address(net, li, walk, d ? -1.0f : 1.0f);
                    m_spots.push_back(spot);
                    break;
                }
            }
        }
    }
}

const JobSpot& JobWorld::nearest(const Vec3& p) const {
    size_t best = 0;
    float bestD = 1e18f;
    for (size_t i = 0; i < m_spots.size(); ++i) {
        const Vec3& w = m_spots[i].walk;
        const float d = lengthSq(Vec3(w.x, w.y - Land::floorAt(w.x, w.z), w.z) - p);
        if (d < bestD) { bestD = d; best = i; }
    }
    return m_spots[best];
}

void JobWorld::findNamed(const NewYork& city) {
    m_named.clear();
    for (const NyLabel& l : city.labels()) {
        if (l.rank != 1) continue;
        JobSpot s = nearest(l.pos);
        if (lengthXZ(s.walk - l.pos) > 140.0f) continue;
        bool twice = false;
        for (const JobSpot& o : m_named) twice = twice || lengthXZ(o.at - s.at) < 1.0f;
        if (twice) continue;
        s.name = l.text;
        m_named.push_back(s);
    }
}

// Front doors on the quiet streets, for whoever brings the paper.
void JobWorld::findHomes(const NewYork& city) {
    m_homes.clear();
    m_rows = 0;
    const RoadNet& net = *m_net;
    for (const NyBlock& b : city.blocks()) {
        if (b.zone != NyZone::Brownstone) continue;
        for (float side : { -1.0f, 1.0f }) {
            std::vector<Home> row;
            for (const CityFacade& f : b.facades) {
                if (f.upper || f.out.z * side < 0.5f) continue;
                Home h;
                h.door = Vec3(f.center.x, 1.3f, f.center.z) + f.out * f.half.z;
                const int li = net.nearestLink(Vec3(h.door.x, 0, h.door.z) + f.out * 5.0f, 12.0f);
                if (li < 0 || net.link(li).fast()) continue;
                const RoadLink& L = net.link(li);
                float s, off;
                net.project(li, h.door, s, off);
                const float way = off < 0.0f ? -1.0f : 1.0f;
                for (float shift : { 0.0f, 1.2f, -1.2f, 2.2f, -2.2f }) {
                    Vec3 w = net.node(L.a).pos + L.dir * clampf(s + shift, 8.0f, L.length - 8.0f) + L.right * (way * (L.halfWidth() + 1.8f));
                    w.y += Land::floorAt(w.x, w.z);
                    if (!clear(w, 0.4f)) continue;
                    h.walk = w;
                    h.door.y = 1.3f + Land::floorAt(f.center.x, f.center.z);
                    h.name = address(net, li, w, way);
                    row.push_back(h);
                    break;
                }
            }
            if (row.size() < 10) continue;
            std::sort(row.begin(), row.end(), [](const Home& a, const Home& c) { return a.walk.x < c.walk.x; });
            for (Home& h : row) { h.row = m_rows; m_homes.push_back(h); }
            ++m_rows;
        }
    }
}

void JobWorld::findQuays(const NewYork& city) {
    m_quays.clear();
    for (float z = -930.0f; z <= 930.0f; z += 30.0f)
        for (float x : { kWalkX, 754.5f, 756.5f, 749.5f }) {
            const Vec3 p(x, 0, z);
            if (!clear(p, 0.5f)) continue;
            JobSpot s;
            s.at = s.walk = p;
            s.look = Vec3(ny::kShoreX + 12.0f, 1.0f, z);
            s.yaw = HALF_PI;
            char st[32];
            ny::streetName(nearestStreet(z), st, 32);
            s.name = std::string("the river walk at ") + st;
            m_quays.push_back(s);
            break;
        }
    // The one nearest a pier takes the pier's name.
    for (const NyLabel& l : city.labels()) {
        if (l.pos.x < ny::kShoreX || l.pos.x > 960.0f || std::fabs(l.pos.z) > 940.0f || l.rank == 0 || m_quays.empty()) continue;
        if (std::string(l.text) == "East River") continue;
        size_t best = 0;
        for (size_t i = 1; i < m_quays.size(); ++i)
            if (std::fabs(m_quays[i].walk.z - l.pos.z) < std::fabs(m_quays[best].walk.z - l.pos.z)) best = i;
        if (m_quays[best].name.rfind("the river walk", 0) == 0) m_quays[best].name = l.text;
    }
}

void JobWorld::findSights(const NewYork& city) {
    m_sights.clear();
    // How much of the way from `eye` to the middle of a building is inside it.
    auto inside = [](const Vec3& eye, const Vec3& at, const NyRect& r) {
        const Vec3 d = at - eye;
        float t0 = 0.0f;
        for (int k = 0; k < 2; ++k) {
            const float o = k ? eye.z : eye.x, v = k ? d.z : d.x, a = k ? r.z0 : r.x0, b = k ? r.z1 : r.x1;
            if (std::fabs(v) < 1e-4f) continue;
            t0 = std::max(t0, std::min((a - o) / v, (b - o) / v));
        }
        return length(d) * (1.0f - clampf(t0, 0.0f, 1.0f));
    };
    auto look = [&](const std::string& name, const Vec3& at, const NyRect& r, float nearest_, float farthest) {
        Sight s;
        s.name = name;
        s.at = at;
        auto from = [&](const std::vector<JobSpot>& all) {
            for (const JobSpot& v : all) {
                const float dx = std::max(std::max(r.x0 - v.walk.x, v.walk.x - r.x1), 0.0f), dz = std::max(std::max(r.z0 - v.walk.z, v.walk.z - r.z1), 0.0f);
                const float d = std::sqrt(dx * dx + dz * dz);
                if (d < nearest_ || d > farthest || s.views.size() >= 14) continue;
                bool crowded = false;
                for (const JobSpot& o : s.views) crowded = crowded || lengthXZ(o.walk - v.walk) < 28.0f;
                const Vec3 eye = v.walk + Vec3(0, 1.65f, 0);
                if (crowded || !sees(eye, at, inside(eye, at, r) + 3.0f)) continue;
                JobSpot view = v;
                view.look = at;
                s.views.push_back(view);
            }
        };
        from(m_spots);
        from(m_quays);
        if (!s.views.empty()) m_sights.push_back(std::move(s));
    };
    for (int i = 0; i < (int)NySite::Count; ++i) {
        const NyBlock& b = city.site((NySite)i);
        std::string name = siteFallback((NySite)i);
        for (const NyLabel& l : city.labels())
            if (l.rank == 1 && l.pos.x > b.px0 && l.pos.x < b.px1 && l.pos.z > b.pz0 && l.pos.z < b.pz1) { name = l.text; break; }
        look(name, b.centre() + Vec3(0, 20.0f, 0), { b.x0, b.z0, b.x1, b.z1 }, 12.0f, 150.0f);
    }
    auto post = [&](const char* name, const Vec3& at, float r, float farthest) { look(name, at, { at.x - r, at.z - r, at.x + r, at.z + r }, 25.0f, farthest); };
    post("the west tower of the Kings Bridge", Vec3(ny::kTowerX0, 46.0f, ny::kCrossZ), 14.0f, 420.0f);
    post("the light on Rock Island", Vec3(ny::kIslandX + 10.0f, ny::kIslandY + 20.0f, ny::kCrossZ - 6.0f), 8.0f, 900.0f);
    post("the ferry terminal", Vec3(796.0f, 9.0f, 0.0f), 24.0f, 200.0f);
}

// Forty small things, as far from each other as the district allows. The rule:
// from the pavements, the river walk and the park, take the place farthest from
// all taken so far, with a little chance in it. Never a roof, never behind a door.
void JobWorld::hideFinds() {
    m_finds.clear();
    std::vector<JobSpot> all;
    for (const JobSpot& s : m_spots) {
        // Against the wall rather than by the kerb, where there is room.
        JobSpot q = s;
        const Vec3 out = normalizeSafe(Vec3(s.walk.x - s.at.x, 0, s.walk.z - s.at.z), Vec3(1, 0, 0));
        for (float o : { 1.5f, 0.9f }) if (clear(s.walk + out * o, 0.45f)) { q.walk = s.walk + out * o; break; }
        char text[120];
        const JobSpot* close = nullptr;
        for (const JobSpot& n : m_named)
            if (!close || lengthXZ(n.walk - q.walk) < lengthXZ(close->walk - q.walk)) close = &n;
        if (close && lengthXZ(close->walk - q.walk) < 130.0f)
            std::snprintf(text, sizeof text, "%d steps from %s", (int)(lengthXZ(close->walk - q.walk) / 0.7f / 10.0f) * 10 + 10, close->name.c_str());
        else std::snprintf(text, sizeof text, "Near %s", s.name.c_str());
        q.name = text;
        all.push_back(q);
    }
    for (const JobSpot& s : m_quays) { JobSpot q = s; q.name = s.name.rfind("the ", 0) == 0 ? "On " + s.name : "By the gate of " + s.name; all.push_back(q); }
    for (int i = 0; i < 24; ++i) {             // along the paths of the park
        const float a = TWO_PI * (float)i / 24.0f, hx = 0.5f * (ny::kParkX1 - ny::kParkX0) - 18.0f, hz = 0.5f * (ny::kParkZ1 - ny::kParkZ0) - 18.0f;
        const float c = std::cos(a), n = std::sin(a), k = 1.0f / std::max(std::fabs(c), std::fabs(n));
        const Vec3 p(0.5f * (ny::kParkX0 + ny::kParkX1) + c * k * hx, 0, 0.5f * (ny::kParkZ0 + ny::kParkZ1) + n * k * hz);
        if (!clear(p, 0.6f)) continue;
        JobSpot q = nearest(p);
        q.walk = p;
        q.name = std::string("On the ") + (std::fabs(c) > std::fabs(n) ? c > 0 ? "east" : "west" : n > 0 ? "north" : "south") + " path of Hamilton Green";
        all.push_back(q);
    }
    std::vector<float> away(all.size(), 1e9f);
    size_t pick = 0;
    while ((int)m_finds.size() < kFindCount && !all.empty()) {
        m_finds.push_back(all[pick]);
        float best = -1.0f;
        const Vec3 last = all[pick].walk;
        for (size_t i = 0; i < all.size(); ++i) {
            away[i] = std::min(away[i], lengthXZ(all[i].walk - last));
            const float w = away[i] * (0.80f + 0.20f * (float)(mix((uint32_t)i * 7919u + 31u) & 1023u) / 1023.0f);
            if (w > best) { best = w; pick = i; }
        }
        if (best < 20.0f) break;
    }
}

void JobWorld::readLines(const CityFleet& fleet) {
    m_lines.clear();
    for (const BusLine& l : fleet.lines()) {
        Line line;
        line.name = l.name;
        for (const BusStop& b : l.stops) {
            JobSpot s;
            s.at = b.at;
            s.yaw = b.yaw;
            const int li = m_net->nearestLink(b.at, 6.0f);
            const float kerb = li >= 0 ? 0.5f * (m_net->link(li).laneWidth + m_net->link(li).parking) : 1.8f;
            s.walk = b.at + Vec3(std::cos(b.yaw), 0, -std::sin(b.yaw)) * (kerb + kPavement);
            s.look = s.walk;
            s.name = b.name;
            line.stops.push_back(s);
        }
        for (size_t i = 0; i < line.stops.size(); ++i) {
            const Trip t = drive(line.stops[i], line.stops[(i + 1) % line.stops.size()]);
            line.run.push_back(t.ok ? t.seconds * kBusPace : 0.0f);
        }
        if (line.stops.size() > 3) m_lines.push_back(std::move(line));
    }
}

void JobWorld::build(const RoadNet& net, const CityMap& map, const NewYork& city, const CityFleet* fleet) {
    m_net = &net;
    m_map = &map;
    m_city = &city;
    gridSolids(city);
    findSpots();
    if (m_spots.empty()) return;
    findNamed(city);
    findHomes(city);
    findQuays(city);
    findSights(city);
    hideFinds();
    m_lines.clear();
    if (fleet) readLines(*fleet);
    setOffices({});
}

void JobWorld::setOffices(const std::vector<NyPlace>& places) {
    // Without a counter to go to, work is given out where it would be.
    static const Vec3 kAt[kJobKinds] = {
        { -330, 0, -330 }, { 200, 0, -200 }, { -600, 0, -500 }, { -600, 0, 100 }, { -330, 0, -700 }, { 430, 0, -720 }, { -60, 0, -120 },
        { 200, 0, 520 }, { 430, 0, 620 }, { -600, 0, 330 }, { 752, 0, 0 }, { -60, 0, 560 }, { 430, 0, -520 } };
    for (int k = 0; k < kJobKinds; ++k) {
        m_office[k] = k == (int)JobKind::Harbour && !m_quays.empty() ? m_quays[m_quays.size() / 2] : nearest(kAt[k]);
        for (const NyPlace& p : places)
            if (p.use == NyUse::Work && p.id == k) {
                JobSpot s = nearest(p.pos);
                s.walk = p.pos + Vec3(0, Land::floorAt(p.pos.x, p.pos.z), 0);
                if (p.name[0]) s.name = p.name;
                m_office[k] = s;
                break;
            }
    }
}

std::string JobWorld::whereabouts(const Vec3& p) const {
    if (onQuay(p)) return "Riverfront Walk";
    char st[32];
    ny::streetName(nearestStreet(p.z), st, 32);
    int a = 0;
    for (int i = 1; i < ny::kAvenues; ++i) if (std::fabs(p.x - ny::kAvenueX[i]) < std::fabs(p.x - ny::kAvenueX[a])) a = i;
    return std::string(ny::avenueName(a)) + " and " + st;
}

// ================================= the way ====================================
JobWorld::Trip JobWorld::drive(const JobSpot& from, const JobSpot& to) const {
    Trip t;
    const RoadNet& net = *m_net;
    int endDir = -1;
    const int li = net.nearestLink(to.at, 12.0f);
    if (li >= 0) {
        float s, side;
        net.project(li, to.at, s, side);
        if (std::fabs(side) > 0.5f && net.link(li).lanes[side > 0 ? 0 : 1] > 0) endDir = side > 0 ? 0 : 1;
    }
    if (!m_map->findPath(from.at, from.yaw, true, to.at, t.ways, t.s0, t.s1, 300.0f, endDir) || t.ways.empty()) return t;
    t.ok = true;
    t.seconds = kPullAway;
    for (size_t i = 0; i < t.ways.size(); ++i) {
        const int w = t.ways[i];
        const RoadLink& L = net.link(w / 2);
        const float a = i == 0 ? t.s0 : 0.0f, b = i + 1 == t.ways.size() ? t.s1 : L.length;
        const float len = std::max(b - a, 0.0f);
        t.metres += len;
        t.seconds += len / (L.speed * kOfLimit);
        if (i + 1 == t.ways.size()) break;
        const RoadNode& n = net.node((w & 1) ? L.a : L.b);
        if (n.freeFlow) continue;
        const RoadLink& O = net.link(t.ways[i + 1] / 2);
        const Vec3 in = (w & 1) ? -L.dir : L.dir, out = (t.ways[i + 1] & 1) ? -O.dir : O.dir;
        if (n.signalled) t.seconds += kLightWait;
        if (dot(in, out) < 0.7f) t.seconds += kTurnCost;
    }
    return t;
}

JobWorld::Trip JobWorld::walk(const Vec3& from, const Vec3& to, float pace) const {
    Trip t;
    const bool qa = onQuay(from), qb = onQuay(to);
    float kerbs = 0.0f;
    if (qa && qb) {
        t.metres = std::fabs(from.x - to.x) + std::fabs(from.z - to.z);
        t.ok = true;
    } else if (qa || qb) {
        // Through one of the streets that go down to the water.
        t.metres = 1e9f;
        for (int k : kToRiver)
            t.metres = std::min(t.metres, std::fabs(from.z - ny::streetZ(k)) + std::fabs(to.z - ny::streetZ(k)) + std::fabs(from.x - to.x));
        kerbs = t.metres / 110.0f;
        t.ok = true;
    } else {
        if (!m_map->findPath(from, 0.0f, false, to, t.ways, t.s0, t.s1)) return t;
        t.ok = true;
        t.metres = 6.0f;
        for (size_t i = 0; i < t.ways.size(); ++i) {
            const float len = m_net->link(t.ways[i] / 2).length;
            t.metres += std::max((i + 1 == t.ways.size() ? t.s1 : len) - (i == 0 ? t.s0 : 0.0f), 0.0f);
        }
        kerbs = (float)(t.ways.size() - 1);
    }
    t.seconds = t.metres / pace + kerbs * kKerbWait;
    return t;
}

std::vector<int> JobWorld::bestOrder(const std::vector<JobSpot>& stops, float& seconds, float& metres) const {
    const int n = (int)stops.size();
    seconds = metres = 0.0f;
    std::vector<int> order;
    if (n < 2 || n > 11) return order;
    std::vector<float> cost((size_t)(n * n), 1e6f), dist((size_t)(n * n), 0.0f);
    for (int a = 0; a < n; ++a)
        for (int b = 1; b < n; ++b)
            if (a != b) {
                const Trip t = drive(stops[(size_t)a], stops[(size_t)b]);
                if (t.ok) { cost[(size_t)(a * n + b)] = t.seconds; dist[(size_t)(a * n + b)] = t.metres; }
            }
    // Every set of drops and the last of them: small enough to try them all.
    const int m = n - 1, sets = 1 << m;
    std::vector<float> best((size_t)(sets * m), 1e9f);
    std::vector<int8_t> back((size_t)(sets * m), (int8_t)-1);
    for (int i = 0; i < m; ++i) best[(size_t)((1 << i) * m + i)] = cost[(size_t)(i + 1)];
    for (int s = 1; s < sets; ++s)
        for (int l = 0; l < m; ++l) {
            const float c = best[(size_t)(s * m + l)];
            if (c > 1e8f || !(s >> l & 1)) continue;
            for (int k = 0; k < m; ++k) {
                if (s >> k & 1) continue;
                const int to = s | 1 << k;
                const float v = c + cost[(size_t)((l + 1) * n + k + 1)];
                if (v < best[(size_t)(to * m + k)]) { best[(size_t)(to * m + k)] = v; back[(size_t)(to * m + k)] = (int8_t)l; }
            }
        }
    int last = 0;
    for (int l = 1; l < m; ++l)
        if (best[(size_t)((sets - 1) * m + l)] < best[(size_t)((sets - 1) * m + last)]) last = l;
    seconds = best[(size_t)((sets - 1) * m + last)];
    for (int s = sets - 1, l = last; l >= 0;) {
        order.push_back(l + 1);
        const int p = back[(size_t)(s * m + l)];
        s &= ~(1 << l);
        l = p;
    }
    order.push_back(0);
    std::reverse(order.begin(), order.end());
    for (size_t i = 0; i + 1 < order.size(); ++i) metres += dist[(size_t)(order[i] * n + order[i + 1])];
    if (seconds > 9e5f) order.clear();
    return order;
}

// ================================= the pace ===================================
JobPace JobPace::make(const std::vector<RoutePoint>& line, float hurry, float corner, float accel, float brake) {
    JobPace o;
    const size_t n = line.size();
    if (n < 2) return o;
    std::vector<float> v(n);
    o.p.resize(n); o.s.assign(n, 0.0f); o.t.assign(n, 0.0f);
    for (size_t i = 0; i < n; ++i) {
        o.p[i] = line[i].p;
        if (i) o.s[i] = o.s[i - 1] + pm::length(line[i].p - line[i - 1].p);
    }
    for (size_t i = 0; i < n; ++i) {
        size_t a = i, b = i;
        while (a > 0 && o.s[i] - o.s[a] < 8.0f) --a;
        while (b + 1 < n && o.s[b] - o.s[i] < 8.0f) ++b;
        v[i] = line[i].speed * hurry;
        const Vec3 u = line[i].p - line[a].p, w = line[b].p - line[i].p;
        const float lu = lengthXZ(u), lw = lengthXZ(w);
        if (lu > 0.5f && lw > 0.5f) {
            const float turn = std::fabs(std::atan2(u.x * w.z - u.z * w.x, u.x * w.x + u.z * w.z));
            const float bend = turn / (0.5f * (lu + lw));
            if (bend > 1e-4f) v[i] = std::min(v[i], std::sqrt(corner / bend));
        }
        v[i] = std::max(v[i], 2.5f);
    }
    v[0] = 0.5f;
    for (size_t i = 1; i < n; ++i) v[i] = std::min(v[i], std::sqrt(sq(v[i - 1]) + 2.0f * accel * (o.s[i] - o.s[i - 1])));
    for (size_t i = n; i-- > 1;) v[i - 1] = std::min(v[i - 1], std::sqrt(sq(v[i]) + 2.0f * brake * (o.s[i] - o.s[i - 1])));
    for (size_t i = 1; i < n; ++i) o.t[i] = o.t[i - 1] + 2.0f * (o.s[i] - o.s[i - 1]) / std::max(v[i] + v[i - 1], 0.5f);
    return o;
}

namespace {
size_t segment(const std::vector<float>& v, float x) {
    const size_t i = (size_t)(std::upper_bound(v.begin(), v.end(), x) - v.begin());
    return std::min(i ? i - 1 : 0, v.size() - 2);
}
}
Vec3 JobPace::atTime(float seconds, float* yaw) const {
    if (p.size() < 2) return Vec3();
    const size_t i = segment(t, seconds);
    const Vec3 d = p[i + 1] - p[i];
    if (yaw) *yaw = std::atan2(d.x, d.z);
    return p[i] + d * clampf((seconds - t[i]) / std::max(t[i + 1] - t[i], 1e-4f), 0.0f, 1.0f);
}
Vec3 JobPace::atDistance(float metres) const {
    if (p.size() < 2) return Vec3();
    const size_t i = segment(s, metres);
    return lerp(p[i], p[i + 1], clampf((metres - s[i]) / std::max(s[i + 1] - s[i], 1e-4f), 0.0f, 1.0f));
}
float JobPace::when(float metres) const {
    if (p.size() < 2) return 0.0f;
    const size_t i = segment(s, metres);
    return lerpf(t[i], t[i + 1], clampf((metres - s[i]) / std::max(s[i + 1] - s[i], 1e-4f), 0.0f, 1.0f));
}
float JobPace::along(const Vec3& q, float from, float& off) const {
    off = 1e9f;
    if (p.size() < 2) return 0.0f;
    float best = from;
    for (size_t i = segment(s, std::max(from - 60.0f, 0.0f)); i + 1 < p.size() && s[i] < from + 160.0f; ++i) {
        const Vec3 d = p[i + 1] - p[i];
        const float u = clampf(dot(q - p[i], d) / std::max(lengthSq(d), 1e-6f), 0.0f, 1.0f);
        const float o = pm::length(p[i] + d * u - q);
        if (o < off) { off = o; best = lerpf(s[i], s[i + 1], u); }
    }
    return best;
}

JobPace jobRoute(const JobWorld& w, const std::vector<JobSpot>& stops, float hurry, float corner) {
    std::vector<RoutePoint> line;
    JobSpot from = stops.empty() ? JobSpot() : stops[0];
    for (size_t i = 1; i < stops.size(); ++i) {
        const JobWorld::Trip t = w.drive(from, stops[i]);
        if (!t.ok) return JobPace();
        const std::vector<RoutePoint> leg = w.map().driveLine(t.ways, t.s0, t.s1);
        line.insert(line.end(), leg.begin() + (line.empty() || leg.empty() || length(leg[0].p - line.back().p) > 1.0f ? 0 : 1), leg.end());
        from = stops[i];
    }
    return JobPace::make(line, hurry, corner);
}

} // namespace pm
