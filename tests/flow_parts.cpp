// The parts of the traffic that thinks, one by one, and what must never happen to each.
//
//   flow_parts [seconds]
//
#include "flow_city.h"
#include <cstdio>
#include <set>
using namespace pm;

static int g_bad = 0, g_done = 0;
static void check(bool ok, const char* what, double got = 0.0) { ++g_done; if (!ok) { ++g_bad; std::printf("  WRONG: %s (%.3f)\n", what, got); } }

struct Fixture {
    FlowCity city;
    Fixture() { const auto& P = flowPlaces(); city.start(P[0].at, 3, P[0].hour, 0.0f); }
};

// Never two roads at once, every road in its turn, and `left` tells the truth.
static void lights(RoadNet& net, WalkNet& walk) {
    (void)walk;
    for (int plan = 0; plan < 3; ++plan) {
        FlowLights l;
        l.init(net);
        l.setHour(plan == 0 ? 2.0f : plan == 1 ? 8.5f : 17.5f);
        const int N = net.nodeCount();
        std::vector<float> dry((size_t)net.linkCount() * 2, 0.0f), told((size_t)net.linkCount() * 2, -1.0f);
        std::vector<Light> was((size_t)net.linkCount() * 2, Light::Red);
        float worst = 0.0f, lie = 0.0f; int both = 0, skipped = 0; uint32_t dice = 77;
        const auto rnd = [&]() { dice = dice * 1664525u + 1013904223u; return (float)(dice >> 8) / 16777216.0f; };
        const float dt = 0.05f;
        for (int f = 0; f < 20 * 420; ++f) {
            if (f % 10 == 0) for (int k = 0; k < 40; ++k) l.sense((int)(rnd() * N) % N, (int)(rnd() * 2) & 1, 14.0f * rnd(), 3.0f * rnd(), rnd() < 0.5f);
            // An officer comes and goes.
            if (f % 1500 == 700) for (int n = 0; n < N; n += 5) l.setPattern(n, FlowPattern::Hand);
            if (f % 1500 == 1300) for (int n = 0; n < N; n += 5) l.setPattern(n, FlowPattern::Wave);
            l.step(dt);
            for (int n = 0; n < N; ++n) {
                const RoadNode& R = net.node(n);
                if (!R.signalled) continue;
                bool up[2] = { false, false };
                for (int k = 0; k < R.legs; ++k) {
                    const int li = R.leg[k], ax = net.axisOf(li);
                    const size_t id = (size_t)li * 2 + (net.link(li).a == n ? 0 : 1);
                    const Light g = l.light(n, li, 0), a = l.light(n, li, -1);
                    if (g != Light::Red || a != Light::Red) up[ax] = true;
                    dry[id] = g == Light::Red ? dry[id] + dt : 0.0f;
                    worst = std::max(worst, dry[id]);
                    if (was[id] == Light::Green && g == Light::Red) ++skipped;             // no yellow between
                    // What it promised when it turned is what it gave.
                    if (g != was[id]) { if (told[id] >= 0.0f) lie = std::max(lie, std::fabs(told[id])); told[id] = l.left(n, li, 0); }
                    else if (told[id] >= 0.0f) told[id] -= dt;
                    was[id] = g;
                }
                if (up[0] && up[1]) ++both;
            }
        }
        check(both == 0, "two roads had a light at once", both);
        check(skipped == 0, "from green to red without yellow", skipped);
        check(worst < 95.0f, "a road waited too long for its green", worst);
        check(lie < 0.8f, "the time left was not true", lie);
        std::printf("  lights, plan %d: longest red %.0f s, promise off by %.2f s at most\n", plan, worst, lie);
    }
}

static void routes(RoadNet& net) {
    FlowRoads roads; roads.init(net);
    FlowRoute route; route.init(net, roads);
    FlowTaste t;
    uint32_t dice = 5; int found = 0, broken = 0, banned = 0, tried = 0; double lefts = 0, turns = 0;
    std::vector<int> way;
    for (int k = 0; k < 1500; ++k) {
        LaneRef a, b; float s;
        if (!net.spotNear(Vec3(0, 0, 0), 0.0f, 1500.0f, dice, a, s) || !net.spotNear(Vec3(0, 0, 0), 0.0f, 1500.0f, dice, b, s)) continue;
        ++tried;
        const int from = FlowRoads::way(a), to = FlowRoads::way(b);
        if (!route.find(from, to, t, way)) continue;
        ++found;
        if (way.empty() || way.front() != from || way.back() != to) { ++broken; continue; }
        std::set<int> once(way.begin(), way.end());
        if (once.size() != way.size()) ++broken;
        for (size_t i = 0; i + 1 < way.size(); ++i) {
            const FlowTurn* q = roads.find(way[i], way[i + 1]);
            if (!q) { ++broken; break; }
            banned += q->banned; lefts += q->turn < 0; turns += q->turn != 0;
        }
    }
    check(tried > 500, "no streets to try", tried);
    check(found > tried * 97 / 100, "no way between two streets", (double)found / std::max(tried, 1));
    check(broken == 0, "a way with a hole or a circle in it", broken);
    check(banned == 0, "a forbidden left turn on the way", banned);
    // Round a jam: the same trip costs another way when the first one stands.
    LaneRef a, b; float s; int round = 0, asked = 0;
    for (int k = 0; k < 300 && asked < 60; ++k) {
        if (!net.spotNear(Vec3(0, 0, 0), 0.0f, 900.0f, dice, a, s) || !net.spotNear(Vec3(0, 0, 0), 0.0f, 900.0f, dice, b, s)) continue;
        std::vector<int> first, second; FlowTaste sure; sure.knows = 1.0f;
        if (!route.find(FlowRoads::way(a), FlowRoads::way(b), sure, first) || first.size() < 6) continue;
        ++asked;
        for (int n = 0; n < 6; ++n) route.stands(first[first.size() / 2], 600.0f);
        if (route.find(FlowRoads::way(a), FlowRoads::way(b), sure, second)) round += std::find(second.begin(), second.end(), first[first.size() / 2]) == second.end();
        for (int n = 0; n < 200; ++n) route.took(first[first.size() / 2], route.usual(first[first.size() / 2]));
    }
    check(asked > 20 && round > asked * 8 / 10, "drives into the jam it knows of", asked ? (double)round / asked : 0);
    std::printf("  routes: %d of %d found, a left in %.0f%% of the turns, round the jam %d of %d\n", found, tried, 100.0 * lefts / std::max(turns, 1.0), round, asked);
}

static void cabby() {
    int silent = 0, twice = 0, cut = 0; size_t most = 0;
    for (uint32_t cab = 1; cab < 60; ++cab) {
        FlowCabby c; c.init(cab);
        CabRideView v; v.cab = cab; v.where = "Lantern Square"; v.hour = 8.5f; v.pos = Vec3(5, 0, 5);
        c.update(v, 0.1f);
        v.aboard = v.hired = true;
        std::multiset<std::string> all; uint32_t last = 0; std::string now;
        for (int f = 0; f < 3000; ++f) {
            const float t = 0.1f * (float)f;
            v.speed = std::fmod(t, 70.0f) < 40.0f ? 7.0f : 0.0f; v.red = v.speed == 0.0f && std::fmod(t, 140.0f) < 70.0f;
            v.progress = t / 300.0f; v.rain = t > 100.0f ? 0.6f : 0.0f; v.arrived = t > 290.0f; v.busAhead = t > 150.0f && t < 180.0f;
            c.update(v, 0.1f);
            const CabWords& w = c.words();
            if (!w.text.empty() && w.id != last) { if (!now.empty()) ++cut; all.insert(w.text); last = w.id; }
            now = w.text;
        }
        for (const std::string& s : all) twice += all.count(s) > 1;
        silent += all.size() < 3; most = std::max(most, all.size());
        EventPerson p;
        check(c.person(p, 0.55f) && p.member, "nobody at the wheel");
    }
    check(silent == 0, "a driver who does not even say hello and goodbye", silent);
    check(twice == 0, "the same remark twice in one ride", twice);
    check(cut == 0, "cut himself short", cut);
    check(most < 34, "never stops talking", (double)most);
    std::printf("  the driver: %zu remarks at most in five minutes\n", most);
}

// Everything together, watched closely.
static void street(float seconds) {
    const auto& P = flowPlaces();
    for (int place : { 0, 3 }) {
        auto city = std::make_unique<FlowCity>();
        FlowCity& c = *city;
        c.start(P[(size_t)place].at, 11u + (uint32_t)place, 8.4f, 0.0f);
        int nan = 0, jump = 0, through = 0, bikes = 0, road = 0, over = 0; float overBy = 0;
        std::unordered_map<uint32_t, Vec3> was; std::vector<Vec3> people;
        const float dt = 1.0f / 30.0f;
        for (int f = 0; f < (int)(seconds / dt); ++f) {
            c.frame(dt);
            for (const FlowCyclist& b : c.flow.bike.all()) {
                ++bikes;
                if (!std::isfinite(b.pos.x + b.pos.z + b.v + b.yaw + b.lean)) { ++nan; continue; }
                const auto i = was.find(b.id);
                if (i != was.end() && lengthXZ(b.pos - i->second) > b.v * dt + 0.12f) ++jump;
                was[b.id] = b.pos;
                for (int j = 0; j < c.traffic->count(); ++j) {
                    const TrafficCar& o = c.traffic->car(j);
                    const Vec3 e = b.pos - o.pos, fw = o.forward();
                    if (std::fabs(dot(e, fw)) < o.halfLength && std::fabs(e.x * fw.z - e.z * fw.x) < o.halfWidth) ++through;
                }
            }
            EventScene s; c.flow.scene(s, 0.0f);
            for (const EventPerson& p : s.people) if (!std::isfinite(p.pos.x + p.pos.y + p.pos.z + p.yaw)) ++nan;
            for (int j = 0; j < c.traffic->count(); ++j) {
                const TrafficCar& o = c.traffic->car(j);
                if (o.order.around == 0.0f || o.inJunction) continue;
                ++road;
                const float wide = o.lateral + (float)0; if (-wide > 4.4f) { ++over; overBy = std::max(overBy, -wide); }
            }
        }
        check(nan == 0, "not a number", nan);
        check(jump == 0, "a cyclist who jumps", jump);
        check(bikes > 100 || place != 0, "no cyclists at half past eight", bikes);
        check(through <= bikes / 200, "cyclists ride through cars", bikes ? (double)through / bikes : 0);
        check(over == 0, "round the lorry by way of the pavement", overBy);
        std::printf("  the street %d: cyclists in cars %.3f%%, frames spent going round something %d\n", place, 100.0 * through / std::max(bikes, 1), road);
    }
}

int main(int argc, char** argv) {
    const float seconds = argc > 1 ? (float)std::atof(argv[1]) : 100.0f;
    {
        auto f = std::make_unique<Fixture>();
        lights(f->city.net, f->city.walk);
        routes(f->city.net);
    }
    cabby();
    street(seconds);
    std::printf("%d checks, %d WRONG\n", g_done, g_bad);
    return g_bad ? 1 : 0;
}
