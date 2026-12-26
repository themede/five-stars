// under_trouble.cpp - trouble, the loudspeakers, the way by subway and the danger on the
// tracks: a delay moves every train of its service and nobody else's, no train jumps for
// it, a shut stair is never the only one, a route is no fairy tale, and a train hurts
// whoever stands before it and nobody on the platform.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <set>
#include "../src/game/UnderGame.h"
#include "../src/world/NySubwayKit.h"
#include "../src/world/NyUnder.h"
#include "../src/world/NyUnderWays.h"
#include "../src/world/Roads.h"
using namespace pm;
using namespace pm::nysub;

static int checks = 0, failed = 0;
#define CHECK(ok, ...) do { ++checks; if (!(ok)) { if (++failed < 40) { std::printf("FAIL %d: ", __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } } while (0)

int main() {
    static RoadNet net;
    static NewYork city;
    NewYork::layRoads(net);
    city.build(net);
    NyDetail d;
    buildNySubway(city, net, d);

    // ---- a stair that is shut ----
    int shut = 0;
    for (int day = 0; day < 400; ++day) for (int s = 0; s < stationCount(); ++s) {
        const int q = UnderTrouble::shutStair(day, s);
        if (q < 0) continue;
        ++shut;
        int own = 0;
        for (const Stair& a : allStairs()) own += a.station == s;
        CHECK(allStairs()[(size_t)q].station == s && own > 1, "day %d: the only stair of %s is shut", day, stationAt(s).name);
    }
    std::printf("stairs shut on a day: %.1f of %d\n", shut / 400.0, (int)allStairs().size());

    // ---- the ways ----
    int routes = 0, changes = 0;
    double saved = 0;
    for (int i = 0; i < (int)allStairs().size(); ++i) for (int j = 0; j < (int)allStairs().size(); ++j) {
        const Stair &a = allStairs()[(size_t)i], &b = allStairs()[(size_t)j];
        if (UnderWays::root(a.station) == UnderWays::root(b.station)) continue;
        const UnderRoute r = underRoute(a.mouth, b.mouth);
        CHECK(r.any, "no way from %s to %s", stationAt(a.station).name, stationAt(b.station).name);
        if (!r.any) continue;
        ++routes; changes += (int)r.legs.size() - 1; saved += r.onFoot - r.seconds;
        CHECK(!r.legs.empty() && r.legs.size() <= 4, "%d trains from %s to %s", (int)r.legs.size(), stationAt(a.station).name, stationAt(b.station).name);
        CHECK(r.in >= 0 && r.out >= 0, "a way without a stair");
        for (size_t k = 0; k < r.legs.size(); ++k) {
            const UnderLeg& l = r.legs[k];
            const std::vector<int>& v = services()[(size_t)l.service].stops;
            CHECK(std::find(v.begin(), v.end(), l.from) != v.end() && std::find(v.begin(), v.end(), l.to) != v.end() && l.from != l.to, "the %s does not go there", services()[(size_t)l.service].letter);
            CHECK(l.ride > 5 && l.ride < 1500, "%.0f s from %s to %s", l.ride, stationAt(l.from).name, stationAt(l.to).name);
            if (k) CHECK(UnderWays::root(r.legs[k - 1].to) == UnderWays::root(l.from), "a change between two places");
        }
        if (!r.legs.empty()) CHECK(UnderWays::root(r.legs.back().to) == UnderWays::root(allStairs()[(size_t)r.out].station), "up a stair of another station");
    }
    std::printf("%d ways, %.2f changes, %.0f s saved on the average\n", routes, (double)changes / routes, saved / routes);
    const UnderRoute far_ = underRoute(stationAt(0).mid < 0 ? Vec3(-60, 0, -880) : Vec3(), Vec3(-60, 0, 880));
    std::printf("  %s\n", underRouteLine(far_).c_str());
    CHECK(far_.any && far_.seconds < far_.onFoot, "a mile on foot is quicker than the subway");
    // A ride takes as long as the timetable says: against a real train.
    for (int k = 0; k < (int)services().size(); ++k) {
        const std::vector<int>& v = services()[(size_t)k].stops;
        const double told = rideSeconds(k, v[0], v[1]);
        double left = -1, real = -1;
        const int t = services()[(size_t)k].first;
        for (double s = 5000; s < 5000 + 2 * cycleOf(k); s += 0.25) {
            const Car c = car(s, t, 0);
            if (c.station == v[0]) left = s;
            else if (c.station == v[1] && left > 0) { real = s - left; break; }
        }
        CHECK(told > 0 && real > 0 && std::fabs(real - told) < 12.0, "the %s: told %.1f, took %.1f", services()[(size_t)k].letter, told, real);
    }

    // ---- the third rail, by the cars that run beside it ----
    int hot = 0, beside = 0;
    for (int t = 0; t < trainCount(); ++t) for (double s = 7000; s < 7000 + cycleOf(serviceOf(t)); s += 1.7) {
        const Car c = car(s, t, 1);
        const Vec3 r(std::cos(c.yaw), 0, -std::sin(c.yaw));
        CHECK(!live(c.pos), "the middle of the track is live, train %d", t);
        const bool a = live(c.pos + r * 1.42f + Vec3(0, 0.09f, 0)), b = live(c.pos - r * 1.42f + Vec3(0, 0.09f, 0));
        ++beside; hot += a || b;
        if (c.station >= 0) CHECK(!live(c.pos + c.out * 2.4f + Vec3(0, kFloorUp, 0)), "the platform of %s is live", stationAt(c.station).name);
    }
    std::printf("a third rail beside %d of %d places of a train\n", hot, beside);
    CHECK(hot > beside * 7 / 10, "where is the third rail?");

    // ---- the game: a train that comes ----
    {
        UnderGame g;
        g.init(city, d);
        TrainRide ride;
        UnderFeed f;
        f.dt = 1.0f / 30.0f; f.hour = 12; f.day = 1;
        for (int where = 0; where < 2; ++where) {        // on the track; on the edge of the platform
            int hits = 0, passed = 0, horns = 0;
            for (int s : { 1, 9, 19 }) {
                f.seconds = 9000;
                const std::vector<Arrival> v = arrivals(f.seconds + 20, s, 600);
                const Arrival* a = nullptr;
                for (const Arrival& x : v) if (x.at > f.seconds + 40) { a = &x; break; }
                if (!a) continue;
                const Station& t = stationAt(s);
                const Way w = wayOf(t.line);
                const float edge = a->a + (float)a->side * (kCarWide + 0.45f);
                f.player = where ? w.p(edge, t.platformY(), t.mid) : w.p(a->a, t.rail, t.mid);
                f.eye = f.player + Vec3(0, 1.7f, 0);
                f.seconds = a->at - 22.0;
                bool hit = false, horn = false;
                for (int k = 0; k < 30 * (where ? 24 : 160) && !hit; ++k) {
                    f.seconds += f.dt;
                    g.update(f, ride);
                    UnderBlow b;
                    if (g.struck(b)) { hit = true; CHECK(b.damage > 8 && std::isfinite(length(b.push)), "a blow of %.1f", b.damage); }
                    for (const auto& n : g.sounds()) horn = horn || n.kind == CityVoiceKind::Horn;
                }
                if (hit == (where != 0)) std::printf("  %s: %s\n", t.name, hit ? "hit" : "not hit");
                ++passed; hits += hit; horns += horn;
            }
            std::printf("%s: %d trains, %d hits, %d horns\n", where ? "on the platform" : "on the track", passed, hits, horns);
            CHECK(passed == 3 && hits == (where ? 0 : 3), "%d of %d hit", hits, passed);
            if (!where) CHECK(horns == 3, "only %d of them saw him", horns);
        }
        // Nothing of all this in the street.
        f.player = Vec3(-300, 0, -300); f.eye = f.player + Vec3(0, 1.7f, 0);
        UnderBlow b;
        for (int k = 0; k < 60; ++k) { f.seconds += f.dt; g.update(f, ride); CHECK(!g.struck(b), "hit in the street"); }
        CHECK(g.speech().empty() && g.sounds().empty(), "one hears the subway in the street");
    }

    // ---- trouble through a day ----
    for (int k = 0; k < (int)services().size(); ++k) setHolds(k, {});
    for (int wet = 0; wet < 2; ++wet) {
        UnderTrouble u;
        double s = 200000.0 + 40000.0 * wet;
        std::vector<Vec3> was((size_t)trainCount());
        std::vector<int> seen((size_t)services().size());
        double late = 0;
        for (int i = 0; i < 4 * 3600; ++i, s += 1.0) {
            u.update(s, 1.0f, 12.0f, 2, false, wet ? 1.0f : 0.0f);
            if (i % 4) continue;
            for (int t = 0; t < trainCount(); ++t) {
                const Vec3 p = car(s, t, 0).pos;
                if (i) CHECK(length(p - was[(size_t)t]) < 4 * 24.0f, "train %d jumped %.0f m", t, length(p - was[(size_t)t]));
                was[(size_t)t] = p;
            }
        }
        for (const auto& e : u.events()) {
            ++seen[(size_t)e.service]; late += e.stand;
            const double mid = e.at + 14.0 + 0.5 * e.stand;
            CHECK(held(mid, e.service), "a train goes on through a %.0f s hold", e.stand);
            CHECK(u.now(e.service, mid) != nullptr, "nobody knows why it stands");
            for (int q = 0; q < services()[(size_t)e.service].trains; ++q) CHECK(car(mid, services()[(size_t)e.service].first + q, 0).speed < 0.05f, "it does not stand");
            const std::string w = UnderWords::late(e, 7);
            CHECK(w.find(services()[(size_t)e.service].letter) != std::string::npos, "whose delay? %s", w.c_str());
        }
        std::printf("%s: %d delays in four hours, %.0f s each, water %.2f m at HAMILTON GREEN\n", wet ? "rain" : "dry", (int)u.events().size(), late / std::max<size_t>(u.events().size(), 1), u.water(4));
        for (int n : seen) CHECK(n >= 4 && n <= 60, "%d delays", n);
        CHECK(wet ? u.water(4) > 0.1f : u.water(4) < 0.001f, "water %.2f", u.water(4));
        for (int k = 0; k < (int)services().size(); ++k) setHolds(k, {});
    }
    // The express at the weekend: gone from the boards and from the ways.
    {
        UnderTrouble u;
        u.update(500000, 0.03f, 12, 5, true, 0);
        int w = -1;
        for (int k = 0; k < (int)services().size(); ++k) if (services()[(size_t)k].inner) w = k;
        CHECK(w >= 0 && !running(w), "the express runs on a Sunday");
        for (int s : services()[(size_t)w].stops) for (const Arrival& a : arrivals(500000, s, 900)) CHECK(serviceOf(a.train) != w, "a board tells of a train that does not come");
        for (const Stair& a : allStairs()) for (const UnderLeg& l : underRoute(a.mouth, Vec3(-60, 0, 880)).legs) CHECK(l.service != w, "sent to a train that does not come");
        u.update(500001, 0.03f, 12, 7, false, 0);
        CHECK(running(w), "the express does not run on a Monday");
    }
    // ---- what moves by itself, on a platform and in the street ----
    {
        std::vector<std::unique_ptr<NyMover>> all;
        all.push_back(makeNySubway()); all.push_back(makeNyUnderWorks()); all.push_back(makeNyUnderBoards()); all.push_back(makeNyUnderToday()); all.push_back(makeNyUnderBehind());
        const Vec3 eyes[] = { Vec3(-67, -6.2f, -160), Vec3(-335.3f, -6.2f, -160), Vec3(-300, 1.7f, -300) };
        for (const Vec3& e : eyes) {
            for (auto& m : all) {
                const auto t1 = std::chrono::steady_clock::now();
                for (int i = 0; i < 600; ++i) m->update(8000 + i / 60.0, 8.5f, e);
                std::printf("  %.4f", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t1).count() / 600.0);
            }
            const auto t0 = std::chrono::steady_clock::now();
            for (int i = 0; i < 600; ++i) for (auto& m : all) m->update(9000 + i / 60.0, 8.5f, e);
            double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / 600.0;
            for (int k = 0; k < 9; ++k) {                // the best of ten: the machine has other things to do
                const auto t2 = std::chrono::steady_clock::now();
                for (int i = 0; i < 600; ++i) for (auto& m : all) m->update(9100 + 10 * k + i / 60.0, 8.5f, e);
                ms = std::min(ms, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t2).count() / 600.0);
            }
            std::printf("what moves takes %.4f ms at %.0f %.0f %.0f\n", ms, e.x, e.y, e.z);
            CHECK(ms < (e.y > 0 ? 0.02 : 0.25), "%.3f ms", ms);
        }
    }
    // ---- the eye of a rider stays in his car ----
    {
        TrainRide ride;
        ride.under = true; ride.train = 0; ride.index = 2;
        const Car c = car(9000, 0, 2);
        const Vec3 o = inside(c, 1.04f, 1.2f, 2.0f);
        for (int i = 0; i < 400; ++i) {
            const float a = 0.37f * (float)i, h = -0.6f + 0.003f * (float)i;
            const Vec3 to = o + Vec3(std::sin(a), h, std::cos(a)) * 14.0f;
            float t = 100;
            CHECK(ride.walls(9000, o, to, 0.15f, t), "a way out of the car, %d", i);
            const Vec3 at = o + normalize(to - o) * t - inside(c, 0, 0, 0), r = inside(c, 1, 0, 0) - inside(c, 0, 0, 0);
            CHECK(std::fabs(dot(at, r)) < 1.20f && t >= 0.0f, "the eye is %.2f from the middle", dot(at, r));
        }
    }
    // ---- what the loudspeaker makes of it ----
    const std::string text = "Because of signal trouble at Hamilton Green the H is running late in both directions.";
    auto words = [&](float clear) { int same = 0; for (uint32_t s = 0; s < 200; ++s) { const std::string g = underGarble(text, clear, s); size_t i = 0; for (const char* w : { "signal", "trouble", "Hamilton", "Green", "late", "both" }) { i = g.find(w); same += i != std::string::npos; } } return same / 1200.0; };
    std::printf("understood: %.2f of a bad one, %.2f of a good one\n  \"%s\"\n", words(0.1f), words(0.95f), underGarble(text, 0.3f, 5).c_str());
    CHECK(words(0.1f) < 0.5 && words(0.95f) > 0.85, "loudspeakers");
    CHECK(underGarble(text, 0.3f, 5) == underGarble(text, 0.3f, 5), "it says two things at once");

    std::printf(failed ? "FAILED %d of %d\n" : "all %d*%d ok\n", failed ? failed : 1, checks);
    return failed != 0;
}
