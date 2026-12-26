// The subway under Fifth Avenue and 20th Street: its holes in the pavement, the way
// down to every platform, its tunnels and its trains.
//   bash build_ny/part.sh ny_subway src/world/NySubway*.cpp
// With an argument it also draws: build_ny/ny_subway.exe look [part of a name]
#include "ny_walk.h"
#include "../src/world/NySubway.h"
#include "../src/world/Roads.h"
#include "../src/world/Sidewalks.h"
#include <cstring>
#include <string>
using namespace pm;
using namespace pm::nysub;

namespace {
int failed = 0;
void check(bool ok, const char* what) { std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what); failed += !ok; }

using Solid = NewYork::Solid;
float apart(const Solid& s, float x, float z) { return std::sqrt(sq(std::max(std::fabs(s.center.x - x) - s.half.x, 0.0f)) + sq(std::max(std::fabs(s.center.z - z) - s.half.z, 0.0f))); }
bool holds(const Solid& s, const Vec3& p, float r = 0.0f) { return std::fabs(p.x - s.center.x) < s.half.x + r && std::fabs(p.y - s.center.y) < s.half.y + r && std::fabs(p.z - s.center.z) < s.half.z + r; }

// The ground as boxes, with the holes in it: what the game stands people on.
void addGround(NyDetail& d) {
    for (const NyRect& r : nyWithout({ -140.0f, -960.0f, 440.0f, 960.0f }, d.cuts))
        d.solid(Vec3(0.5f * (r.x0 + r.x1), -0.15f, 0.5f * (r.z0 + r.z1)), Vec3(0.5f * (r.x1 - r.x0), 0.15f, 0.5f * (r.z1 - r.z0)));
}
struct Area { Vec3 lo, hi; };
Area around(const Station& t) {
    const float s0 = std::min(t.mid - t.half - 4.0f, crossing(t) - 21.0f), s1 = std::max(t.mid + t.half + 4.0f, crossing(t) + 21.0f);
    if (!t.shuttle) return { Vec3(kX - 13.0f, 0, s0), Vec3(kX + 13.0f, 0, s1) };
    return { Vec3(s0, 0, kShuttleZ - 13.0f), Vec3(s1, 0, kShuttleZ + 13.0f) };
}
Vec3 onPlatform(int i, int side) {
    const Station& t = kStation[i];
    const float y = t.platformY(), s = t.mid + 12.0f;
    if (t.shuttle) return Vec3(s, y, kShuttleZ - 0.9f);
    return Vec3(kX + (t.layout == Layout::Island ? 0.0f : (float)side * 5.4f), y, t.mid - (float)side * 14.0f);
}
}

int main(int argc, char** argv) {
    static RoadNet net;
    static NewYork city;
    NewYork::layRoads(net);
    city.build(net);
    NyDetail d, again;
    buildNySubway(city, net, d);
    buildNySubway(city, net, again);

    // ---- what it is made of ---------------------------------------------------------
    const NyFaults faults = nyCheck(d);
    check(faults.all() == 0 && faults.sliver == 0, "geometry is sound");
    bool same = d.parts.size() == again.parts.size() && d.solids.size() == again.solids.size() && d.lamps.size() == again.lamps.size();
    for (size_t i = 0; same && i < d.parts.size(); ++i)
        for (int s = 0; same && s < (int)NySkin::Count; ++s) {
            const auto &a = d.parts[i].skin[s].verts, &b = again.parts[i].skin[s].verts;
            same = a.size() == b.size();
            for (size_t v = 0; same && v < a.size(); ++v) same = std::memcmp(&a[v].pos, &b[v].pos, sizeof(Vec3)) == 0;
        }
    check(same, "the same twice running");

    struct Bounds { Vec3 lo{ 1e9f, 1e9f, 1e9f }, hi{ -1e9f, -1e9f, -1e9f }; };
    std::vector<Bounds> hull(d.parts.size());
    bool ranged = true;
    for (size_t i = 0; i < d.parts.size(); ++i) { d.parts[i].bounds(hull[i].lo, hull[i].hi); ranged = ranged && d.parts[i].range > 0; }
    auto away = [&](size_t i, const Vec3& p) { const Bounds& b = hull[i]; return length(Vec3(std::max({ b.lo.x - p.x, p.x - b.hi.x, 0.0f }), std::max({ b.lo.y - p.y, p.y - b.hi.y, 0.0f }), std::max({ b.lo.z - p.z, p.z - b.hi.z, 0.0f }))); };
    size_t most = 0; int crowd = 0, lampsNear = 0; Vec3 mostAt, crowdAt;
    auto measure = [&](const Vec3& p) {
        size_t n = 0; int c = 0, l = 0;
        for (size_t i = 0; i < d.parts.size(); ++i) if (away(i, p) < d.parts[i].range) n += d.parts[i].tris();
        for (const Solid& s : d.solids) c += apart(s, p.x, p.z) < 95.0f;
        for (const CityLamp& q : d.lamps) l += length(q.pos - p) < q.range;
        if (n > most) { most = n; mostAt = p; }
        if (c > crowd) { crowd = c; crowdAt = p; }
        lampsNear = std::max(lampsNear, l);
    };
    for (float z = -940; z <= 940; z += 10) for (float y : { -7.0f, 1.7f }) measure(Vec3(kX + 5, y, z));
    for (float x = -50; x <= 412; x += 10) for (float y : { -7.0f, 1.7f }) measure(Vec3(x, y, kShuttleZ));
    std::printf("  at most %zu triangles in range (%.0f %.0f %.0f), %d solids within 95 m (%.0f %.0f), %d lamps reaching one place; %zu solids, %zu lamps, %zu rooms, %zu places\n",
                most, mostAt.x, mostAt.y, mostAt.z, crowd, crowdAt.x, crowdAt.z, lampsNear, d.solids.size(), d.lamps.size(), d.rooms.size(), d.places.size());
    // Three stations lie one over the other under 20th Street since the deep lines came.
    check(most <= 100000 && ranged, "no more than 100,000 triangles in range of one place");
    check(crowd <= 600, "no more than 600 solids within 95 m of one place");
    int thin = 0;
    for (const Solid& s : d.solids) if (std::min({ s.half.x, s.half.y, s.half.z }) < 0.029f) { if (!thin++) std::printf("    thin: %.2f %.2f %.2f half %.3f %.3f %.3f\n", s.center.x, s.center.y, s.center.z, s.half.x, s.half.y, s.half.z); }
    check(thin == 0, "no solid too thin to stop anything");

    // ---- the holes -------------------------------------------------------------------
    const std::vector<Stair> all = allStairs();
    WalkNet walk;
    walk.build(net);
    int off = 0, onThing = 0, onPath = 0, narrow = 0, uncovered = 0;
    for (const Stair& q : all) {
        const NyRect r{ q.hole.x0 - 0.1f, q.hole.z0 - 0.1f, q.hole.x1 + 0.1f, q.hole.z1 + 0.1f };
        bool paved = false;
        for (const NyBlock* own : city.allBlocks()) { const NyBlock& b = *own;
            paved = paved || (r.x0 > b.px0 + 2.0f && r.x1 < b.px1 - 2.0f && r.z0 > b.pz0 && r.z1 < b.pz1) || (r.x0 > b.px0 && r.x1 < b.px1 && r.z0 > b.pz0 + 2.0f && r.z1 < b.pz1 - 2.0f);
            auto hit = [&](float x, float z, float hx, float hz, const char* what) { if (x + hx > r.x0 && x - hx < r.x1 && z + hz > r.z0 && z - hz < r.z1) { ++onThing; std::printf("    %s %d: %s at %.1f %.1f\n", stationAt(q.station).name, q.station, what, x, z); } };
            for (const NyTree& t : b.trees) hit(t.pos.x, t.pos.z, 0.2f, 0.2f, "tree");
            for (const CityLamp& l : b.lamps) hit(l.pos.x, l.pos.z, 0.12f, 0.12f, "lamp");
            for (const CityFixture& f : b.fixtures) { const bool big = f.kind == FixtureKind::Newsstand || f.kind == FixtureKind::Cart; hit(f.base.x, f.base.z, big ? 1.6f : 0.4f, big ? 1.6f : 0.4f, "fixture"); }
            for (const NyBox& x : b.boxes) if (x.center.y - x.half.y < 2.5f && x.center.y + x.half.y > 0.1f) hit(x.center.x, x.center.z, x.half.x - 0.02f, x.half.z - 0.02f, "wall");
        }
        for (const NyShopLot& s : city.shopLots()) if (s.at.x0 - 3 < r.x1 && s.at.x1 + 3 > r.x0 && s.at.z0 < r.z1 && s.at.z1 > r.z0) { ++onThing; std::printf("    %s: in front of the shop at %.1f %.1f\n", stationAt(q.station).name, s.at.x0, s.at.z0); }
        if (!paved || city.decks().ceiling(q.mouth.x, q.mouth.z, -5.0f) < 1e8f) std::printf("    not paved or under a deck: %s %.1f %.1f (%d)\n", stationAt(q.station).name, q.mouth.x, q.mouth.z, (int)paved);
        off += !paved || city.decks().ceiling(q.mouth.x, q.mouth.z, -5.0f) < 1e8f;
        for (int i = 0; i < walk.edgeCount(); ++i) {
            const Vec3 a = walk.node(walk.edge(i).a).pos, b = walk.node(walk.edge(i).b).pos;
            for (float u = 0; u <= 1.0f; u += 0.004f) { const Vec3 p = lerp(a, b, u); if (p.x > r.x0 - 0.3f && p.x < r.x1 + 0.3f && p.z > r.z0 - 0.3f && p.z < r.z1 + 0.3f) { if (!onPath++) std::printf("    a path through the hole at %.1f %.1f\n", p.x, p.z); break; } }
        }
        const Station& of = stationAt(q.station);
        const float kerb = q.shuttle ? 7.0f : 7.2f, line_ = q.shuttle ? kShuttleZ : of.kerb > 0 ? of.avenue : kX, lo = q.shuttle ? r.z0 : r.x0, hi = q.shuttle ? r.z1 : r.x1;
        if (of.kerb == 0) narrow += std::min(std::fabs(lo - line_), std::fabs(hi - line_)) - kerb < 2.0f || std::max(std::fabs(lo - line_), std::fabs(hi - line_)) > (q.shuttle ? 11.0f : 12.0f) + 0.01f;
        if (of.kerb == 0 && std::min(std::fabs(lo - line_), std::fabs(hi - line_)) - kerb < 2.0f) std::printf("    narrow: %s %.1f %.1f: %.2f %.2f\n", stationAt(q.station).name, q.mouth.x, q.mouth.z, std::min(std::fabs(lo - line_), std::fabs(hi - line_)) - kerb, std::max(std::fabs(lo - line_), std::fabs(hi - line_)));
        uncovered += !covers(q.mouth.x, q.mouth.z, 0) || !covers(0.5f * (r.x0 + r.x1), 0.5f * (r.z0 + r.z1), 0);
    }
    std::printf("  %zu holes, %zu stairs: %d off, %d on a path, %d narrow, %d uncovered\n", d.cuts.size(), all.size(), off, onPath, narrow, uncovered);
    check(all.size() >= 18 && d.cuts.size() == all.size() && off == 0, "every hole is in a pavement, under no deck");
    check(onThing == 0, "no hole at a tree, a lamp, a hydrant, a cart, a wall or a shop's door");
    check(onPath == 0 && narrow == 0 && uncovered == 0, "clear of the line people walk, two metres open beside it, covers() knows");
    int shallow = 0, high = 0, beyond = 0;
    auto nearHole = [&](float x, float z) { for (const Stair& q : all) if (x > q.hole.x0 - 0.45f && x < q.hole.x1 + 0.45f && z > q.hole.z0 - 0.45f && z < q.hole.z1 + 0.45f) return true; return false; };
    for (const NyPart& p : d.parts) {
        auto scan = [&](const SimpleMeshData& m) { for (const SimpleVertex& v : m.verts) {
            if (v.pos.y > -0.595f && !nearHole(v.pos.x, v.pos.z) && !(v.pos.y > -0.01f && covers(v.pos.x, v.pos.z, 0.3f))) { if (!shallow++) std::printf("    shallow: %.2f %.2f %.2f\n", v.pos.x, v.pos.y, v.pos.z); }
            const bool line_ = std::fabs(v.pos.x - kX) < 12.4f, street = std::fabs(v.pos.z - kShuttleZ) < 11.4f;
            const bool own = std::any_of(ground().begin(), ground().end(), [&](const NyRect& g) { return v.pos.x > g.x0 - 3.0f && v.pos.x < g.x1 + 3.0f && v.pos.z > g.z0 - 3.0f && v.pos.z < g.z1 + 3.0f; });
            if (!line_ && !street && !own && !nearHole(v.pos.x, v.pos.z) && !covers(v.pos.x, v.pos.z, 0.3f) && !beyond++) std::printf("    beyond: %.2f %.2f %.2f\n", v.pos.x, v.pos.y, v.pos.z);
        } };
        for (const SimpleMeshData& m : p.skin) scan(m);
        scan(p.glow);
    }
    for (const Solid& s : d.solids) if (s.center.y + s.half.y > 0.05f && s.center.y - s.half.y < 0.0f - 0.01f) ++high;
    check(shallow == 0 && high == 0, "everything else 0.6 m and more under the street");
    check(beyond == 0, "under the avenue, the street and their pavements only");

    // ---- can one get there, and back, and fall in? --------------------------------------
    NyDetail w = d;
    addGround(w);
    int down = 0, up = 0, ways = 0;
    for (int i = 0; i < kStations; ++i) {
        const Station& t = kStation[i];
        const Area a = around(t);
        for (const Stair& q : all) {
            if (q.station != i) continue;
            NyWalker feet(city, w, a.lo, a.hi);
            feet.landX = -1e9f;
            const int n = feet.flood(q.mouth);
            for (int side : { -1, 1 }) {
                if (side > 0 && (t.shuttle || t.layout == Layout::Island)) continue;
                ++ways;
                const bool ok = feet.reached(onPlatform(i, side));
                if (!ok) std::printf("    no way down at %s (%.1f %.1f) to side %d, %d places reached\n", t.name, q.mouth.x, q.mouth.z, side, n);
                down += ok;
            }
        }
        for (int side : { -1, 1 }) {
            if (side > 0 && (t.shuttle || t.layout == Layout::Island)) continue;
            NyWalker feet(city, w, a.lo, a.hi);
            feet.landX = -1e9f;
            feet.flood(onPlatform(i, side));
            for (const Stair& q : all) if (q.station == i) { const bool ok = feet.reached(q.mouth); up += ok; if (!ok) std::printf("    no way up at %s to %.1f %.1f\n", t.name, q.mouth.x, q.mouth.z); }
        }
    }
    std::printf("  %d ways from the street to a platform, %d walked down, %d up\n", ways, down, up);
    check(ways == down && ways == up && ways > 20, "every stair leads to every platform of its station, and back");
    auto leads = [&](const Vec3& from, const Vec3& to, const Vec3& lo, const Vec3& hi) { NyWalker f(city, w, lo, hi); f.landX = -1e9f; f.flood(from); return f.reached(to); };
    check(leads(Vec3(kX + 5.4f, kHallY, -160.0f), onPlatform(6, -1), Vec3(kX - 11, 0, -182), Vec3(26, 0, -138)), "from the hall under 20th Street to the shuttle");
    check(leads(onPlatform(3, 1), Vec3(kX + 6.5f, kStation[3].rail - 0.18f, 143.5f), Vec3(kX - 10, 0, 58), Vec3(kX + 12, 0, 152)), "off the end of the closed platform to the room nobody knows of");
    check(leads(onPlatform(4, -1), Vec3(kX - 6.0f, kStation[4].rail - 0.18f, 404.5f), Vec3(kX - 11, 0, 396), Vec3(kX + 10, 0, 546)), "down the steps and along the track to the pumps");
    check(leads(Vec3(kX, -9.18f, -400), Vec3(kX + 1.0f, -9.18f, -235), Vec3(kX - 10, 0, -420), Vec3(kX + 10, 0, -225)), "along a tunnel from station to station");
    int open = 0;
    for (const Stair& q : all) {                         // round the hole but for its mouth: something to lean on
        const NyRect& r = q.hole;
        for (float u = 0.02f; u < 1.0f; u += 0.02f)
            for (int e = 0; e < 4; ++e) {
                const Vec3 out[4] = { { 0, 0, -1 }, { 0, 0, 1 }, { -1, 0, 0 }, { 1, 0, 0 } };
                if (dot(out[e], q.down) < -0.5f) continue;
                const Vec3 p = e < 2 ? Vec3(lerpf(r.x0, r.x1, u), 0.7f, e ? r.z1 : r.z0) : Vec3(e == 2 ? r.x0 : r.x1, 0.7f, lerpf(r.z0, r.z1, u));
                bool held = false;
                for (const Solid& s : d.solids) held = held || holds(s, p, 0.12f);
                open += !held;
            }
    }
    check(open == 0, "a railing round every hole but at its first step");
    int drop = 0;                                        // the same in the halls: no edge without a rail
    for (int i = 0; i < kStations; ++i) {
        const Station& t = kStation[i];
        const float hh = hallHalf(t.shuttle);
        auto at = [&](float a, float s) { return t.shuttle ? Vec3(s, kHallY, kShuttleZ + a) : Vec3(kX + a, kHallY, s); };
        auto floorAt = [&](const Vec3& p) { float y = -1e9f; for (const Solid& s : d.solids) if (std::fabs(p.x - s.center.x) < s.half.x && std::fabs(p.z - s.center.z) < s.half.z && s.center.y + s.half.y < kHallY + 0.05f) y = std::max(y, s.center.y + s.half.y); return y; };
        if (i == 6) continue;
        for (float s = crossing(t) - 9.0f; s < crossing(t) + 9.0f; s += 0.1f) for (float a = -hh + 0.1f; a < hh - 0.1f; a += 0.1f) {
            if (t.shuttle && (s < 391.5f || s > 411.5f)) continue;
            if (std::fabs(floorAt(at(a, s)) - kHallY) > 0.02f) continue;
            for (int e = 0; e < 4; ++e) {
                const Vec3 n = at(a + (e == 0 ? 0.1f : e == 1 ? -0.1f : 0.0f), s + (e == 2 ? 0.1f : e == 3 ? -0.1f : 0.0f));
                if (floorAt(n) > kHallY - 0.3f) continue;
                bool held = false;
                for (const Solid& q : d.solids) held = held || holds(q, n + Vec3(0, 0.6f, 0), 0.13f);
                if (!held && !drop++) std::printf("    an open edge at %s %.1f %.1f\n", t.name, n.x, n.z);
            }
        }
    }
    check(drop == 0, "a railing round every stairwell in the halls");

    // ---- the trains ----------------------------------------------------------------------
    const double T = cycle(), dt = 1.0 / 60.0;
    int jumps = 0, moving = 0, stray = 0, close = 0, turned = 0;
    Vec3 nearAt; double nearWhen = 0; int nearA = 0, nearB = 0;
    double fastest = 0, hardest = 0, nearest = 1e9, stood[kTrains] = {}, shortest = 1e9;
    bool seen[kTrains][kStations][2] = {};
    static Car last[kTrains][kCars];
    // Where the middle of a car goes, by the metre: for the walls to keep away from.
    static std::vector<float> path[2][1900];
    const int steps = (int)(2.0 * T / dt);
    for (int n = 0; n <= steps; ++n) {
        static Car now[kTrains][kCars];
        for (int a = 0; a < kTrains; ++a) for (int i = 0; i < carsOf(a); ++i) {
            const Car c = now[a][i] = car(n * dt, a, i);
            fastest = std::max(fastest, (double)c.speed);
            if (n) {
                const Car& p = last[a][i];
                if (length(c.pos - p.pos - (p.dir * p.speed + c.dir * c.speed) * (float)(0.5 * dt)) > 0.006f) ++jumps;
                if (std::fabs(wrapPi(c.yaw - p.yaw)) > 0.01f || std::fabs(c.pitch - p.pitch) > 0.004f) ++turned;
                hardest = std::max(hardest, std::fabs((double)c.speed - p.speed) / dt);
            }
            if (n < steps / 2 && n % 3 == 0) {
                const bool sh = a == kShuttle;
                const int m = (int)std::floor((sh ? c.pos.x : c.pos.z) + 950.0f);
                const float off_ = sh ? c.pos.z - kShuttleZ : c.pos.x - kX;
                std::vector<float>& v = path[sh][std::clamp(m, 0, 1899)];
                bool known = false;
                for (float o : v) known = known || std::fabs(o - off_) < 0.05f;
                if (!known) v.push_back(off_);
            }
        }
        for (int a = 0; a < kTrains; ++a) {
            const Car& c = now[a][0];
            if (c.door > 0 && c.speed > 1e-4f) ++moving;
            if (c.station >= 0) { seen[a][c.station][c.dir.x + c.dir.z > 0] = true; stood[a] += dt; if (!kStation[c.station].stops() || c.speed > 1e-4f) ++stray; }
            else { if (stood[a] > 0 && n * dt > 100.0) shortest = std::min(shortest, stood[a]); stood[a] = 0; }
            for (int b = a + 1; b < kTrains; ++b) for (int i = 0; i < carsOf(a); ++i) for (int j = 0; j < carsOf(b); ++j) {
                const Vec3 q = now[a][i].pos - now[b][j].pos;
                if (std::fabs(q.y) > 4.0f || lengthXZ(q) > 90.0f) continue;
                const Vec3 f(std::sin(now[a][i].yaw), 0, std::cos(now[a][i].yaw));
                const float along = std::fabs(dot(q, f)), side = std::sqrt(std::max(lengthSq(q) - along * along, 0.0f));
                if (along < 15.4f && side < 2.0f * kCarWide + 0.7f && !close++) std::printf("    %d.%d and %d.%d side by side %.2f %.2f at %.1f %.1f, t %.1f\n", a, i, b, j, along, side, now[a][i].pos.x, now[a][i].pos.z, n * dt);       // beside each other with room to spare
                const bool sameTrack = std::fabs(now[a][i].pos.z) > 765.0f ? side < 2.0f * kCarWide + 0.7f : dot(now[a][i].dir, now[b][j].dir) > 0.0f;     // else a bend looks like a meeting
                if (sameTrack && along - 2.0 * kCarHalf < nearest) { nearest = along - 2.0 * kCarHalf; nearAt = now[a][i].pos; nearWhen = n * dt; nearA = a; nearB = b; }
            }
            for (int i = 0; i + 1 < carsOf(a); ++i) { const float gap = length(now[a][i + 1].pos - now[a][i].pos) - 2.0f * kCarHalf; if ((gap < 0.4f || gap > 0.75f) && !close++) std::printf("    gap %.2f in %d\n", gap, a); }
        }
        std::memcpy(last, now, sizeof now);
    }
    int missed = 0;
    for (int a = 0; a < kLineTrains; ++a) for (int i : { 1, 2, 4 }) missed += !seen[a][i][0] + !seen[a][i][1];
    for (int i : { 6, 7 }) missed += !seen[kShuttle][i][0] && !seen[kShuttle][i][1];
    std::printf("  a round takes %.1f s; fastest %.2f m/s, hardest %.2f m/s2, shortest stop %.1f s, nearest two trains on one track %.1f m (%d and %d at %.0f %.0f, t %.1f)\n", T, fastest, hardest, shortest, nearest, nearA, nearB, nearAt.x, nearAt.z, nearWhen);
    check(jumps == 0 && turned == 0, "no train jumps or jerks in two rounds of 1/60 s steps");
    check(close == 0 && nearest > 25.0, "no train meets another, no car leaves its train");
    check(moving == 0 && stray == 0 && missed == 0 && shortest > 15.0, "every train stops at every station, both ways, doors shut when moving");
    check(fastest < 14.0 && hardest < 1.4, "speed and pull are a real train's");
    check(length(car(1.0e5 * T + 77.0, 3, 5).pos - car(77.0, 3, 5).pos) < 0.02f, "any time will do");

    // Every door at a platform, level with it, room to step off; and back on.
    int doors = 0, bad = 0, lost = 0;
    for (int a = 0; a < kTrains; ++a) for (double t = 0; t < T; t += 2.0) {
        if (car(t, a, 0).door < 0.99f) continue;
        for (int i = 0; i < carsOf(a); ++i) for (float z : kDoorAt) {
            Vec3 p;
            if (!alight(t, a, i, z, p)) { ++bad; continue; }
            ++doors;
            bool stands = false, blocked = false;
            for (const Solid& s : d.solids) {
                if (std::fabs(p.x - s.center.x) < s.half.x && std::fabs(p.z - s.center.z) < s.half.z && std::fabs(s.center.y + s.half.y - p.y) < 0.02f) stands = true;
                if (holds(s, p + Vec3(0, 1.1f, 0), 0.0f)) blocked = true;
            }
            const Vec3 in = inside(car(t, a, i), 0, 0, z);
            if (!stands || std::fabs(in.y - p.y) > 0.02f) { if (!bad++) std::printf("    a bad door: train %d car %d at %.2f %.2f %.2f\n", a, i, p.x, p.y, p.z); }
            if (blocked && !lost++) std::printf("    train %d car %d opens on something at %.2f %.2f %.2f\n", a, i, p.x, p.y, p.z);
            int tr, ix; float al;
            if (t < 200 && !board(t, p, tr, ix, al)) ++bad;
        }
    }
    std::printf("  %d doors opened\n", doors);
    check(bad == 0 && lost == 0 && doors > 1000, "every door opens onto a platform at the height of the floor, with nothing before it");

    // Nothing stands where a car passes: every corner of everything, against the paths.
    float slack = 1e9f; Vec3 slackAt;
    for (const NyPart& p : d.parts) {
        auto scan = [&](const SimpleMeshData& m) { for (const SimpleVertex& v : m.verts) for (int sh = 0; sh < 2; ++sh) {
            const float s = sh ? v.pos.x : v.pos.z, a = sh ? v.pos.z - kShuttleZ : v.pos.x - kX;
            const int i = (int)std::floor(s + 950.0f);
            if (i < 0 || i >= 1900 || path[sh][i].empty() || (sh ? std::fabs(a) > 6 : std::fabs(a) > 11)) continue;
            // The height of the rails here, from whichever train knows it: the platforms' plan does.
            float rail = -9.0f;
            if (!sh) rail = -9.0f - 5.0f * (smoothstep01((s - 150.0f) / 240.0f) - smoothstep01((s - 562.0f) / 203.0f));
            if (v.pos.y < rail + 0.35f || v.pos.y > rail + 3.65f) continue;
            for (float o : path[sh][i]) if (std::fabs(a - o) - kCarWide < slack) { slack = std::fabs(a - o) - kCarWide; slackAt = v.pos; }
        } };
        for (const SimpleMeshData& m : p.skin) scan(m);
        scan(p.glow);
    }
    std::printf("  the least room beside a car is %.2f m, at %.1f %.1f %.1f\n", slack, slackAt.x, slackAt.y, slackAt.z);
    check(slack > 0.07f, "trains clear of platforms, columns, signals and walls");
    int struck = 0;
    for (int a : { 0, 1, kShuttle }) for (double t = 0; t < T; t += 0.5) for (int i = 0; i < carsOf(a); i += 3) {
        const Car c = car(t, a, i);
        for (float x : { -1.38f, 1.38f }) for (float z : { -7.5f, -3.7f, 0.0f, 3.7f, 7.5f }) {
            const Vec3 p = inside(c, x, 1.0f, z);
            for (const Solid& s : d.solids) if (holds(s, p)) { if (!struck++) std::printf("    a car strikes %.2f %.2f %.2f half %.2f %.2f %.2f\n", s.center.x, s.center.y, s.center.z, s.half.x, s.half.y, s.half.z); break; }
        }
    }
    check(struck == 0, "and of every solid, on the curves too");

    // ---- the cars ---------------------------------------------------------------------------
    std::unique_ptr<NyMover> trains = makeNySubway();
    std::vector<NyPart> carParts;
    for (const NyModel& m : trains->models) carParts.push_back(m.part);
    const NyFaults carFaults = nyCheck(carParts);
    check(carFaults.all() == 0 && carFaults.sliver == 0, "the cars' geometry is sound");
    size_t costly = 0, draws = 0;
    for (double t = 0; t < T; t += 2.3) for (int i = 0; i < kStations; ++i) {
        trains->update(t, 12.0f, onPlatform(i, 1) + Vec3(0, 1.7f, 0));
        size_t n = 0, c = 0;
        for (const NyModel& m : trains->models) { n += m.part.tris() * m.at.size(); c += m.at.size(); }
        costly = std::max(costly, n); draws = std::max(draws, c);
    }
    std::printf("  a near car %zu triangles and %zu more beside one, a far one %zu; trains at most %zu, %zu transforms\n", trains->models[0].part.tris(), trains->models[4].part.tris(), trains->models[2].part.tris(), costly, draws);
    check(costly < 80000, "trains within their budget");

    // ---- pictures ------------------------------------------------------------------------------
    if (argc > 1) {
        const std::vector<NyPart> town = nyStandIn(city);
        auto shot = [&](const char* name, double t, const Vec3& eye, const Vec3& to, float fov) {
            if (argc > 2 && !std::strstr(name, argv[2])) return;
            trains->update(t, 12.0f, eye);
            std::vector<NyPart> v;
            for (size_t i = 0; i < d.parts.size(); ++i) if (away(i, eye) < d.parts[i].range) v.push_back(d.parts[i]);
            nyAppendMover(v, *trains);
            if (eye.y > 0) {                             // the street, with the pavement cut open
                NyPart g;
                for (const NyRect& r : nyWithout({ eye.x - 90, eye.z - 90, eye.x + 90, eye.z + 90 }, d.cuts)) nymesh::facing(g.of(NySkin::Pavement), Vec3(0, 1, 0), Vec3(r.x0, 0, r.z0), Vec3(r.x1, 0, r.z0), Vec3(r.x1, 0, r.z1), Vec3(r.x0, 0, r.z1), Vec3(.42f, .42f, .40f));
                v.push_back(g);
                NyPart s = town[0];
                for (SimpleMeshData* m : { &s.of(NySkin::Pavement), &s.of(NySkin::Asphalt) }) { std::vector<uint32_t> keep; for (size_t i = 0; i + 2 < m->idx.size(); i += 3) if (m->verts[m->idx[i]].pos.y > 0.001f) keep.insert(keep.end(), { m->idx[i], m->idx[i + 1], m->idx[i + 2] }); m->idx = keep; }
                v.push_back(s);
            }
            nyPicture(v, eye, to, fov, (std::string("build_ny/subway_") + name + ".bmp").c_str());
            std::printf("%s eye %.1f,%.1f,%.1f at %.1f,%.1f,%.1f t %.1f\n", name, eye.x, eye.y, eye.z, to.x, to.y, to.z, t);
        };
        auto standing = [&](int station, bool forward) {
            for (double t = 0; t < T; t += 0.5) for (int a = 0; a < kTrains; ++a) { const Car c = car(t, a, 1); if (c.station == station && c.door > 0.99f && (c.dir.x + c.dir.z > 0) == forward) return t; }
            return 0.0;
        };
        for (int i = 0; i < kStations; ++i) {
            const Station& t = kStation[i];
            const std::string id = std::to_string(i);
            const float y = t.platformY() + 1.7f, C = crossing(t);
            auto P = [&](float a, float h, float s) { return t.shuttle ? Vec3(s, h, kShuttleZ + a) : Vec3(kX + a, h, s); };
            for (const Stair& q : all) if (q.station == i) {
                const Vec3 side = t.shuttle ? Vec3(0, 0, (float)-q.side) : Vec3((float)-q.side, 0, 0);
                shot((id + "_street").c_str(), 0, q.mouth - q.down * 3.4f + side * 2.6f + Vec3(0, 1.7f, 0), q.mouth + q.down * 2.4f + Vec3(0, 0.7f, 0), 65);
                shot((id + "_steps").c_str(), 0, q.mouth + Vec3(0, 1.7f, 0) + q.down * 0.7f, q.mouth + q.down * 7.0f - Vec3(0, 2.6f, 0), 75);
                break;
            }
            if (i != 6) {
                const float e = (t.corners & 3) && !t.shuttle ? -1.0f : 1.0f;
                shot((id + "_hall").c_str(), 0, P(-7.6f, kHallY + 1.7f, C + e * (t.shuttle ? -18.6f : 15.0f)), P(3.0f, kHallY + 1.0f, C + (t.shuttle ? -31.0f : 0.0f)), 80);
                shot((id + "_paid").c_str(), 0, P(3.0f, kHallY + 1.7f, C + (t.shuttle ? -28.4f : -e * 8.0f)), P(-4.0f, kHallY + 0.9f, C + (t.shuttle ? -18.0f : e * 3.0f)), 80);
            }
            const float pa = t.shuttle ? -3.6f : t.layout == Layout::Island ? -2.2f : 0.5f * (2.2f + t.wall) + 1.2f;
            const double with = standing(i, true);
            for (double at : { with, with + 75.0 }) shot((id + (at == with ? "_train" : "_empty")).c_str(), at, P(pa, y, t.mid - 0.62f * t.half), P(pa - 1.2f, y - 0.5f, t.mid + 6.0f), 75);
            shot((id + "_across").c_str(), with + 75.0, P(pa + (t.shuttle ? -0.8f : 1.0f), y, t.mid + 0.55f * t.half), P(t.shuttle ? 3.0f : -6.0f, y - 0.4f, t.mid + 0.3f * t.half), 80);
        }
        const double r = standing(2, true);
        auto riding = [&](const char* name, double t, int train, int index, float x, float z, float tx, float tz) { const Car c = car(t, train, index); shot(name, t, inside(c, x, 1.65f, z), inside(c, tx, 1.15f, tz), 80); };
        int here = 0;
        for (int a = 0; a < kLineTrains; ++a) if (car(r, a, 1).station == 2 && car(r, a, 1).dir.z > 0) here = a;
        riding("car_doors", r, here, 3, 0.2f, -6.6f, -0.1f, 3.0f);
        riding("car_moving", r + 32.0, here, 7, -0.3f, -2.0f, 0.3f, 7.5f);
        riding("car_shuttle", 14.0, kShuttle, 2, 0.2f, -6.5f, -0.1f, 3.0f);
        shot("tunnel_a", 3.0, Vec3(kX - 1.6f, -7.4f, 14.0f), Vec3(kX + 0.6f, -7.7f, 46.0f), 75);
        shot("signal", 60.0, Vec3(kX + 1.6f, -7.4f, -814.0f), Vec3(kX + 4.0f, -6.9f, -809.5f), 60);
        shot("refuge", 60.0, Vec3(kX - 1.0f, -7.4f, -718.0f), Vec3(kX + 1.0f, -7.7f, -700.0f), 70);
        shot("red_globes", 0.0, Vec3(-51.5f, 1.7f, -152.0f), Vec3(-48.8f, 1.1f, -145.0f), 70);
        for (double t = 0; t < T; t += 0.25) { const Car c = car(t, 0, 7); if (c.speed > 9 && c.dir.z > 0 && c.pos.z > -330 && c.pos.z < -300) { shot("front", t, c.pos + c.dir * 17.0f + Vec3(-2.2f, 1.7f, 0), c.pos + Vec3(0, 1.6f, 5.0f), 60); break; } }
        shot("tunnel_curve", 40.0, Vec3(kX - 3.0f, -7.4f, -410.0f), Vec3(kX - 1.0f, -7.6f, -380.0f), 75);
        shot("tunnel_grade", 0.0, Vec3(kX + 1.0f, -7.6f, 170.0f), Vec3(kX + 3.0f, -9.2f, 225.0f), 75);
        shot("tunnel_shuttle", 45.0, Vec3(62.0f, -7.4f, kShuttleZ + 1.0f), Vec3(110.0f, -7.8f, kShuttleZ + 0.8f), 75);
        shot("points", 0.0, Vec3(kX - 0.2f, -6.4f, -764.0f), Vec3(kX, -9.0f, -790.0f), 75);
        shot("pumps", 0.0, Vec3(kX - 4.9f, -12.5f, 404.6f), Vec3(kX - 8.8f, -13.2f, 401.6f), 85);
        shot("night_room", 0.0, Vec3(kX + 5.1f, -7.5f, 139.0f), Vec3(kX + 8.4f, -8.4f, 143.4f), 85);
        shot("passage", 0.0, Vec3(-53.0f, kHallY + 1.7f, -163.8f), Vec3(-44.0f, kHallY + 0.9f, -163.8f), 75);
        shot("ghost_end", 0.0, Vec3(kX - 6.8f, -6.2f, 96.0f), Vec3(kX - 6.0f, -7.2f, 112.0f), 80);
        shot("ghost_kiosk", 0.0, Vec3(kX + 5.2f, -6.2f, 103.0f), Vec3(kX + 7.6f, -6.9f, 113.0f), 80);
        shot("deep_stairs", 0.0, Vec3(kX + 6.0f, -11.2f, 540.0f), Vec3(kX + 7.2f, -8.6f, 552.0f), 75);
    }
    std::printf("%d failed\n", failed);
    return failed != 0;
}
