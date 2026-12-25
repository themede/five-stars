// ny_queens_plan - the third borough before anything stands in it: its streets join up
// and join the rest, the bridge can be driven, the houses keep to their lots, the
// first two boroughs are as they were.
//
//   bash build_ny/queens/q.sh ny_queens_plan [-- pictures]
#include "ny_queens_common.cpp"
#include <deque>
using namespace qt;

struct Hash {
    uint64_t h = 1469598103934665603ull;
    void f(float v) { uint32_t u; std::memcpy(&u, &v, 4); h = (h ^ u) * 1099511628211ull; }
};

static void roads(const Bench& b) {
    std::printf("== roads\n");
    const RoadNet& net = b.net;
    // By lanes: from a street of the first borough to every road of this one, and back.
    auto reach = [&](bool forward) {
        std::vector<char> seen((size_t)net.linkCount() * 2);
        std::deque<std::pair<int, int>> open;
        for (int i = 0; i < net.linkCount() && open.empty(); ++i)
            if (!std::strcmp(net.streetName(i), "20th Street")) { open.push_back({ i, 0 }); seen[(size_t)i * 2] = 1; }
        while (!open.empty()) {
            const auto [li, d] = open.front();
            open.pop_front();
            const RoadLink& L = net.link(li);
            const int n = (d == 0) == forward ? L.b : L.a;
            const RoadNode& N = net.node(n);
            for (int k = 0; k < N.legs; ++k) {
                const int o = N.leg[k];
                if (o == li) continue;
                const int e = (net.link(o).a == n) == forward ? 0 : 1;
                if (net.link(o).lanes[e] < 1 || seen[(size_t)o * 2 + (size_t)e]) continue;
                seen[(size_t)o * 2 + (size_t)e] = 1;
                open.push_back({ o, e });
            }
        }
        int missing = 0;
        for (int i = 0; i < net.linkCount(); ++i) {
            const Vec3 p = (net.node(net.link(i).a).pos + net.node(net.link(i).b).pos) * .5f;
            if (covers(p.x, p.z) && !seen[(size_t)i * 2] && !seen[(size_t)i * 2 + 1]) ++missing;
        }
        return missing;
    };
    int k = reach(true);
    check(k == 0, "roads that cannot be driven to", k);
    k = reach(false);
    check(k == 0, "roads that cannot be driven from", k);
    int dead = 0, lights = 0, unnamed = 0, mine = 0;
    float shortest = 1e9f;
    for (int i = 0; i < net.nodeCount(); ++i) {
        const RoadNode& N = net.node(i);
        if (!covers(N.pos.x, N.pos.z)) continue;
        if (N.legs < 2) { ++dead; std::printf("        dead end at %.0f %.0f\n", N.pos.x, N.pos.z); }
        lights += N.signalled;
    }
    for (int i = 0; i < net.linkCount(); ++i) {
        const RoadLink& L = net.link(i);
        if (!covers(net.node(L.a).pos.x, net.node(L.a).pos.z)) continue;
        ++mine;
        unnamed += !*net.streetName(i);
        for (int d = 0; d < 2; ++d) if (L.lanes[d]) shortest = std::min(shortest, net.laneLength({ i, d, 0 }));
    }
    check(mine > 100, "roads in the borough", mine);
    check(dead == 0, "dead ends", dead);
    check(lights > 25, "junctions with signals", lights);
    check(unnamed == 0, "roads without a name", unnamed);
    check(shortest > 20, "shortest lane, m", shortest);
    // The bridge: no steeper than a car takes, high enough over the streets it crosses.
    float steep = 0, kink = 0, top = 0;
    for (int i = 0; i < net.linkCount(); ++i) {
        if (std::strcmp(net.streetName(i), "Meridian Bridge")) continue;
        const LaneRef r{ i, 0, 0 };
        float last = net.laneGrade(r, 0);
        for (float s = 2; s < net.laneLength(r) - 2; s += 5) {
            const float g = net.laneGrade(r, s);
            steep = std::max(steep, std::fabs(g)); kink = std::max(kink, std::fabs(g - last)); top = std::max(top, net.lanePoint(r, s).y);
            last = g;
        }
    }
    check(steep < .072f, "steepest on the bridge", steep);
    check(kink < .012f, "sharpest change of grade in 5 m", kink);
    check(top > 17, "its highest point", top);
    for (int i : { 0, 1 }) {
        float low = 1e9f;
        for (float x = kX[i] - lineX(i); x <= kX[i] + lineX(i); x += 1) for (float z = 1229; z < 1251; z += 1) low = std::min(low,
            b.city.decks().ceiling(x, z, 0));
        check(low > 5.5f, "headroom where a street goes under", low);
    }
    int blocked = 0;                                      // columns of the bridge on a road
    for (const Decks::Solid& s : b.city.decks().solids()) if (s.kind == Decks::Kind::Pier && s.center.z > 900 && s.center.x > 1890) blocked += b.overLane(s.center, 1.9f);
    check(blocked == 0, "columns of the bridge in a lane", blocked);
}

static void walking(const Bench& b) {
    std::printf("== pavements\n");
    WalkNet walk;
    walk.build(b.net);
    std::vector<char> seen((size_t)walk.nodeCount());
    std::vector<std::vector<int>> next((size_t)walk.nodeCount());
    for (int i = 0; i < walk.edgeCount(); ++i) { next[(size_t)walk.edge(i).a].push_back(walk.edge(i).b);
        next[(size_t)walk.edge(i).b].push_back(walk.edge(i).a); }
    std::deque<int> open;
    for (int i = 0; i < walk.nodeCount() && open.empty(); ++i) { const Vec3 p = walk.node(i).pos;
        if (std::fabs(p.x - 2400) < 90 && std::fabs(p.z + 80) < 30) { open.push_back(i); seen[(size_t)i] = 1; } }
    while (!open.empty()) { const int i = open.front(); open.pop_front(); for (int j : next[(size_t)i]) if (!seen[(size_t)j]) { seen[(size_t)j] = 1;
        open.push_back(j); } }
    int mine = 0, lost = 0;
    for (int i = 0; i < walk.nodeCount(); ++i) { const Vec3 p = walk.node(i).pos; if (!covers(p.x, p.z)) continue;
        if (next[(size_t)i].empty()) continue; ++mine; if (!seen[(size_t)i]) { ++lost; std::printf("        cut off: %.1f %.1f, leads to %zu\n", p.x,
        p.z, next[(size_t)i].size()); } }
    check(mine > 300, "corners to walk to", mine);
    check(lost == 0, "corners that cannot be walked to from Kings", lost);
}

static void houses(const Bench& b) {
    std::printf("== blocks and houses\n");
    int kinds[5] = {}, wide = 0, clash = 0, onRoad = 0, low = 0;
    for (const House& h : b.town.houses) {
        ++kinds[(int)h.kind];
        const float w = h.out.x != 0 ? h.at.z1 - h.at.z0 : h.at.x1 - h.at.x0;
        if (w < 4.5f || w > 48) { ++wide; std::printf("        kind %d, %.1f wide at %.0f %.0f\n", (int)h.kind, w, h.at.x0, h.at.z0); }
        for (float x : { h.at.x0, h.at.x1 }) for (float z : { h.at.z0, h.at.z1 }) onRoad += b.overLane(Vec3(x, 0, z), 3.0f);
        for (int i = 0; i < (int)Site::Count; ++i) clash += overlaps(h.at, site((Site)i).at, -.01f);
        for (const NyRect& r : { kYard, kGantry, kMarket, kGreen, kRepairA, kRepairB, kGraves, kFair, kStudios, kAirfield, kTanks })
            if (overlaps(h.at, r, -.01f) && clash++ < 5) std::printf("        a house at %.0f %.0f on somebody else's ground\n", h.at.x0, h.at.z0);
        clash += b.city.decks().ceiling(.5f * (h.at.x0 + h.at.x1), .5f * (h.at.z0 + h.at.z1), 0) < 100;
        low += h.high < 3;
    }
    for (size_t i = 0; i < b.town.houses.size(); ++i)
        for (size_t j = i + 1; j < b.town.houses.size(); ++j)
            if (overlaps(b.town.houses[i].at, b.town.houses[j].at, -.05f) && clash++ < 5) std::printf("        two houses at %.0f %.0f\n",
                b.town.houses[i].at.x0, b.town.houses[i].at.z0);
    std::printf("        %zu blocks; terraces %d, detached %d, flats %d, shops %d, stores %d\n", b.town.blocks.size(), kinds[0], kinds[1], kinds[2],
        kinds[3], kinds[4]);
    check(b.town.houses.size() > 900, "houses", (double)b.town.houses.size());
    check(wide == 0, "houses of an odd width", wide);
    check(clash == 0, "houses in each other's way or on a named place", clash);
    check(onRoad == 0, "house corners on a road", onRoad);
    check(low == 0, "houses too low to live in", low);
    size_t boxes = 0, planted = 0, lamps = 0;
    for (const NyBlock& q : b.town.blocks) { boxes += q.boxes.size(); planted += q.trees.size(); lamps += q.lamps.size(); }
    std::printf("        %zu boxes, %zu trees, %zu lamps\n", boxes, planted, lamps);
    int most = 0, none = 0;
    std::vector<NewYork::Solid> near_;
    for (float x = 1900; x < 3600; x += 40) for (float z = 930; z < 1990; z += 40) { b.city.solidsNear(Vec3(x, 0, z), b.city.cfg.solidLoad, near_);
        most = std::max(most, (int)near_.size()); }
    check(most < 420, "most solids round one place before anything is built", most);
    for (float x = 1905; x < 3590; x += 31) for (float z = 930; z < 1990; z += 31) none += !*placeName(Vec3(x, 0, z));
    check(none == 0, "places without a name", none);
}

static void others(const Bench& b) {
    std::printf("== the first two boroughs\n");
    RoadNet old;
    NewYork::layRoads(old);
    Hash p, q;
    int lights = 0;
    for (int i = 0; i < old.linkCount(); ++i) {
        const RoadLink& L = old.link(i);
        for (int d = 0; d < 2; ++d) for (int j = 0; j < L.lanes[d]; ++j) {
            const LaneRef r{ i, d, j };
            for (float s : { 0.0f, old.laneLength(r) }) { const Vec3 a = old.lanePoint(r, s); p.f(a.x); p.f(a.y); p.f(a.z); }
            for (float s : { 0.0f, b.net.laneLength(r) }) { const Vec3 a = b.net.lanePoint(r, s); q.f(a.x); q.f(a.y); q.f(a.z); }
        }
    }
    check(p.h == q.h, "every lane is where it was", old.linkCount());
    bool phase = true;
    for (int i = 0; i < old.nodeCount(); ++i) { phase = phase && old.node(i).phase == b.net.node(i).phase;
        lights += old.node(i).signalled != b.net.node(i).signalled; }
    check(phase, "every signal keeps its time", old.nodeCount());
    check(lights <= 2, "junctions that got lights because a road was joined to them", lights);
}

int main(int argc, char** argv) {
    Bench b;
    roads(b);
    walking(b);
    houses(b);
    others(b);
    if (wants(argc, argv, "pictures")) {
        const NyDetail none;
        picture(b, none, "plan_over", Vec3(1650, 520, 700), Vec3(2700, 0, 1500), 60);
        picture(b, none, "plan_east", Vec3(3700, 420, 800), Vec3(2700, 0, 1550), 60);
        picture(b, none, "plan_meridian", Vec3(2420, 1.7f, 1331.5f), Vec3(2700, 6, 1330), 75);
        picture(b, none, "plan_homes", Vec3(3100, 1.7f, 1655), Vec3(3160, 4, 1675), 75);
        picture(b, none, "plan_bridge", Vec3(900, 60, 900), Vec3(1500, 15, 1240), 60);
    }
    return done();
}
