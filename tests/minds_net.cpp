// minds_net.cpp - the ground people walk on: is it all of one piece on each bank, is
// every metre of it free, are the ways short, what does a way cost?
//   node build_ny/... see b.sh in build_ny/minds: this file, src/game/Minds*.cpp, and the sources folk_list.sh prints
//   build_ny/minds/minds_net.exe [map]
#include "folk_city.h"
#include "minds_paint.h"
#include "../src/game/CityFleet.h"
#include "../src/game/CityMap.h"
#include "../src/game/MindsPlaces.h"
#include "../src/world/Sidewalks.h"
#include <cstring>
#include <map>
#include <string>
using namespace pm;

static int g_failed = 0, g_checks = 0;
static void check(bool ok, const char* what, const std::string& got) {
    ++g_checks;
    if (!ok) ++g_failed;
    std::printf("  %s  %-58s %s\n", ok ? "ok  " : "FAIL", what, got.c_str());
}
static std::string fmt(const char* f, double a, double b = 0, double c = 0) { char t[160]; std::snprintf(t, sizeof(t), f, a, b, c); return t; }
static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    RoadNet roads; NewYork city; NyDetail detail; StandTops tops; WalkNet walk;
    NewYork::layRoads(roads);
    city.build(roads);
    buildNyParts(city, roads, detail);
    city.addSolids(detail.solids);
    city.addUnder(detail.cuts, detail.vaults);
    city.standTops(tops);
    walk.build(roads);
    MindsNet net;
    const double t0 = now();
    net.build(city, tops, walk, roads);
    const double took = now() - t0;
    int kinds[4] = {};
    double metres = 0;
    for (const MindStrip& s : net.strips()) { ++kinds[(int)s.kind]; metres += s.long_; }
    std::printf("%d stretches (%d pavement, %d crossings, %d paths, %d joints), %.0f km, %d corners, built in %.2f s\n",
                (int)net.strips().size(), kinds[0], kinds[1], kinds[2], kinds[3], metres / 1000, (int)net.corners().size(), took);
    check(took < 3.0, "the ground is learnt quickly", fmt("%.2f s", took));
    // Of one piece.
    std::vector<int> part(net.corners().size(), -1);
    std::map<int, double> len;
    int parts = 0;
    for (size_t i = 0; i < part.size(); ++i) {
        if (part[i] >= 0 || net.corners()[i].strips.empty()) continue;
        std::vector<int> open{ (int)i };
        part[i] = parts;
        while (!open.empty()) {
            const int c = open.back(); open.pop_back();
            for (int s : net.corners()[(size_t)c].strips) {
                const MindStrip& w = net.strip(s);
                if (w.a == c) len[parts] += w.long_;
                const int o = w.a == c ? w.b : w.a;
                if (part[(size_t)o] < 0) { part[(size_t)o] = parts; open.push_back(o); }
            }
        }
        ++parts;
    }
    std::vector<std::pair<double, int>> big;
    for (auto& l : len) big.push_back({ l.second, l.first });
    std::sort(big.rbegin(), big.rend());
    std::printf("  %d pieces:", parts);
    for (size_t i = 0; i < big.size() && i < 8; ++i) std::printf(" %.1f km", big[i].first / 1000);
    std::printf("\n");
    const double three = big.size() > 2 ? big[0].first + big[1].first + big[2].first : 0;
    check(three > 0.88 * metres, "three boroughs, each of one piece", fmt("%.0f %% of it", 100.0 * three / metres));
    // Free, and on the pavement.
    int seen = 0, stuck = 0, off = 0;
    for (const MindStrip& s : net.strips()) {
        if (s.kind == MindGround::Joint) continue;
        for (float d = 0; d <= s.long_; d += 1.7f) {
            const MindRoom r = s.roomAt(d);
            for (float u : { 0.02f, 0.5f, 0.98f }) {
                const Vec3 p = s.at(d, lerpf(-r.left, r.right, u));
                ++seen;
                stuck += !net.free(p, 0.20f);
                if (s.kind == MindGround::Pavement) off += !net.paved(p, 0.1f);
            }
        }
    }
    check(stuck * 400 < seen, "every metre of it is free", fmt("%.0f of %.0f", stuck, seen));
    check(off * 1000 < seen, "none of it is road", fmt("%.0f of %.0f", off, seen));
    // Ways.
    uint32_t rng = 77;
    auto roll = [&] { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (float)(rng >> 8) / 16777216.0f; };
    std::vector<int> from[2];
    for (size_t i = 0; i < net.strips().size(); ++i)
        for (int k = 0; k < 2; ++k) if (part[(size_t)net.strips()[i].a] == big[(size_t)k].second && net.strips()[i].kind == MindGround::Pavement) from[k].push_back((int)i);
    int asked = 0, found = 0, broken = 0; double longer = 0, cost = 0, worst = 0;
    std::vector<MindLeg> way;
    for (int k = 0; k < 6000; ++k) {
        const std::vector<int>& f = from[k & 1];
        MindSpotOn a, b;
        a.strip = f[(size_t)(roll() * (float)f.size())]; b.strip = f[(size_t)(roll() * (float)f.size()) % (k % 3 ? 40u : (unsigned)f.size())];
        a.s = roll() * net.strip(a.strip).long_; b.s = roll() * net.strip(b.strip).long_;
        const double t = now();
        const bool ok = net.route(a, b, (uint32_t)k, way);
        const double d = now() - t;
        cost += d; worst = std::max(worst, d);
        ++asked; found += ok;
        if (!ok) continue;
        const Vec3 p = net.strip(a.strip).at(a.s), q = net.strip(b.strip).at(b.s);
        const float grid = std::fabs(p.x - q.x) + std::fabs(p.z - q.z);
        if (grid > 200) longer += MindsNet::longOf(way) / grid; else longer += 1;
        // One leg begins where the last one ended.
        for (size_t i = 1; i < way.size(); ++i) broken += lengthXZ(net.strip(way[i].strip).at(way[i].s0) - net.strip(way[i - 1].strip).at(way[i - 1].s1)) > (net.strip(way[i].strip).kind == MindGround::Crossing || net.strip(way[i - 1].strip).kind == MindGround::Crossing ? 5.4f : 1.9f);
        broken += lengthXZ(net.strip(way.back().strip).at(way.back().s1) - q) > 0.1f;
    }
    check(found == asked, "there is a way from anywhere to anywhere", fmt("%.0f of %.0f", found, asked));
    check(broken == 0, "its pieces fit together", fmt("%.0f do not", broken));
    check(longer / found < 1.25, "and it is no detour", fmt("%.2f of the blocks between", longer / found));
    check(cost / asked < 0.0002, "it is cheap", fmt("%.0f us a way, the worst %.0f us, %.0f fields made", 1e6 * cost / asked, 1e6 * worst, net.stats.fields));
    int back = 0, tried = 0; double loops = 0;
    for (int k = 0; k < 200; ++k) {
        MindSpotOn a; a.strip = from[k & 1][(size_t)(roll() * (float)from[k & 1].size())]; a.s = 0.4f * net.strip(a.strip).long_;
        ++tried;
        if (net.loop(a, 700.0f, (uint32_t)k + 5, way)) { ++back; loops += MindsNet::longOf(way); }
    }
    check(back > 190, "a round comes home", fmt("%.0f of %.0f, %.0f m", back, tried, loops / std::max(back, 1)));
    CityMap map; map.setRoads(&roads);
    CityFleet fleet; fleet.build(roads, map);
    MindsPlaces places;
    const double t1 = now();
    places.build(city, detail, net, &fleet, 7);
    const double t2 = now() - t1;
    std::printf("  %d places in %.2f s:", (int)places.all().size(), t2);
    for (int k = 0; k < kMindPlaces; ++k) std::printf(" %s %d", mindPlaceName((MindPlace)k), places.count((MindPlace)k));
    std::printf("\n");
    int rooms = 0, bad = 0, badLine = 0;
    for (const MindSpot& s : places.all()) { rooms += s.room; bad += !net.free(s.at, 0.2f) || !net.paved(s.at, -0.1f); for (const Vec3& p : s.line) badLine += !net.free(p, 0.2f); if (s.room && argc > 2) std::printf("    %s %s %.1f %.1f in %.1f %.2f %.1f\n", mindPlaceName(s.kind), s.name.c_str(), s.at.x, s.at.z, s.in.x, s.in.y, s.in.z); }
    check(t2 < 3.0, "the places are found quickly", fmt("%.2f s", t2));
    check(rooms > 70, "rooms have doors one can walk in at", fmt("%.0f", rooms));
    check(bad == 0 && badLine == 0, "one can stand before each of them", fmt("%.0f not, %.0f in queues", bad, badLine));
    {   // Steps are where the feet think they are: down to the trains and up a stoop.
        int n = 0, amiss = 0, spots = 0, wrongs = 0;
        float widest = 0;
        std::string where;
        for (const MindSpot& s : places.all()) {
            if (std::fabs(s.high) < 0.3f) continue;
            ++spots;
            const float deep = dot(s.in - s.at, s.face) - 0.15f;
            int here = 0;
            float was = 0.0f;
            for (float a = 0.0f; a < deep; a += 0.15f) {
                const Vec3 p = s.at + s.face * a;
                const float y = s.climb(a);
                float t = -9.0f;
                if (!tops.below(p.x, p.z, y + 0.5f, t)) t = -9.0f;
                if (!tops.noGround(p.x, p.z, y)) t = std::max(t, 0.0f);
                if (std::fabs(t - was) > 0.45f) break;                       // the block of a stoop, or the room behind
                was = t;
                ++n;
                const float d = std::fabs(t - y);
                if (d > 0.24f) { ++amiss; ++here; if (d > widest) { widest = d; where = std::string(mindPlaceName(s.kind)) + fmt(" %.0f %.0f at %.1f m", s.at.x, s.at.z, a); } }
            }
            wrongs += here > 2;
        }
        std::printf("  steps: %d places, %d of %d looks are off, %d places by much; the worst %.2f m, %s\n", spots, amiss, n, wrongs, widest, where.c_str());
        check(amiss * 100 < n, "steps are where the feet think they are", fmt("%.1f of a hundred looks", 100.0 * amiss / n));
    }
    check(places.count(MindPlace::House) > 600 && places.count(MindPlace::Office) > 80 && places.count(MindPlace::Stop) > 20 && places.count(MindPlace::Stairs) >= 15 && places.count(MindPlace::Bench) > 100, "homes, work, stops, stairs, benches", "");
    if (argc > 1 && !std::strcmp(argv[1], "map")) {
        struct View { const char* file; Vec3 mid; float wide; } views[] = { { "west", Vec3(70, 0, 0), 2650 }, { "kings", Vec3(2330, 0, 30), 2450 }, { "park", Vec3(-195, 0, 560), 380 }, { "corner", Vec3(-60, 0, -160), 130 }, { "larkin", Vec3(2540, 0, -20), 240 }, { "shore", Vec3(700, 0, 0), 420 } };
        for (const View& v : views) {
            MindsMap m(v.mid, v.wide);
            m.ground(net);
            for (const MindStrip& s : net.strips()) {
                const uint32_t col = part[(size_t)s.a] != big[0].second && part[(size_t)s.a] != big[1].second ? 0xff40ff : s.kind == MindGround::Crossing ? 0xffd040 : s.kind == MindGround::Path ? 0x60e0a0 : s.kind == MindGround::Joint ? 0xff6050 : 0x50b0ff;
                if (v.wide < 500) for (float d = 0; d < s.long_; d += 0.5f) { const MindRoom r = s.roomAt(d); m.line(s.at(d, -r.left), s.at(d, r.right), col, 0.35f); }
                m.line(s.from, s.at(s.long_), col);
            }
            if (v.wide < 500) for (const MindSpot& s : places.all()) { static const uint32_t kCol[kMindPlaces] = { 0xc08040, 0x40a0ff, 0x909050, 0xff50ff, 0xff9040, 0xff3030, 0xffff40, 0xffffff, 0xffffff, 0x40ffff, 0x00ff00, 0x80ff80, 0xffff00, 0xa060ff, 0x303030, 0xff80c0 }; m.disc(s.at, 3.0f, kCol[(int)s.kind]); m.line(s.at, mindDoor(s.kind) || s.kind == MindPlace::Stairs ? s.in : s.at + s.face * 0.6f, kCol[(int)s.kind]); for (const Vec3& p : s.line) m.disc(p, 1.5f, kCol[(int)s.kind]); }
            for (const MindCorner& c : net.corners()) if (!c.strips.empty()) m.disc(c.at, 1.5f, 0xffffff);
            m.save((std::string("build_ny/minds/net_") + v.file + ".bmp").c_str());
        }
    }
    std::printf("minds_net: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
