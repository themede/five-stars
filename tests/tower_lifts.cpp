// tower_lifts.cpp - the lifts take everybody where they asked to go, the store makes and
// forgets storeys, and there is a way from the lifts to every place somebody is sent to.
#include "../src/game/TowerLifts.h"
#include "../src/game/TowerStore.h"
#include "../src/world/City.h"
#include "../src/world/Roads.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
using namespace pm;
static int bad = 0;
#define FAIL(...) do { std::printf("FAIL " __VA_ARGS__); std::printf("\n"); ++bad; } while (0)

static void lifts(int tower) {
    TowerLifts l;
    l.reset(tower, 7);
    const auto yes = [](int) { return true; };
    const auto no = [](int) { return false; };
    const int n = l.storeys();
    uint32_t rng = 91;
    auto dice = [&](int m) { rng = rng * 1664525u + 1013904223u; return (int)((rng >> 11) % (uint32_t)m); };
    float longest = 0, sum = 0;
    int trips = 0;
    // One after another: called from somewhere, told to go somewhere. No step may be a jump, no
    // door may be open between two floors.
    for (int k = 0; k < 60; ++k) {
        const int from = dice(n), to = dice(n);
        if (from == to) continue;
        const int car = l.call(from, to > from ? 1 : -1);
        if (car < 0) { FAIL("tower %d: nobody answers on %d", tower, from); return; }
        float t = 0;
        bool in = false, out = false;
        for (; t < 240 && !out; t += 1 / 30.0f) {
            float was[towercore::kCars];
            for (int i = 0; i < towercore::kCars; ++i) was[i] = l.car(i).y;
            l.update(1 / 30.0f, yes, no);
            for (int i = 0; i < towercore::kCars; ++i) {
                const LiftCar& c = l.car(i);
                if (std::fabs(c.y - was[i]) > 7.2f / 30 + .01f) FAIL("tower %d car %d jumps %.2f m", tower, i, c.y - was[i]);
                if (c.door > .02f && std::fabs(c.y - l.landing(c.at)) > .01f) FAIL("tower %d car %d open between floors", tower, i);
                if (!std::isfinite(c.y) || c.y < l.landing(0) - .01f || c.y > l.landing(n - 1) + .01f) FAIL("tower %d car %d at %.2f", tower, i, c.y);
            }
            const LiftCar& c = l.car(car);
            if (!in && c.at == from && c.door > .95f) { in = true; l.go(car, to); }
            else if (in && c.at == to && c.door > .95f) out = true;
        }
        if (!out) FAIL("tower %d: from %d to %d not there after four minutes (in %d, car at %d state %d)", tower, from, to, in, l.car(car).at, (int)l.car(car).state);
        longest = std::max(longest, t); sum += t; ++trips;
    }
    // Stuck: it stays, the engineer frees it; the current goes and comes back.
    l.go(2, n - 1);
    for (int i = 0; i < 90; ++i) l.update(1 / 30.0f, yes, no);
    const bool moving = l.car(2).state == LiftState::Moving;
    l.stick(2);
    const float y = l.car(2).y;
    for (int i = 0; i < 300; ++i) l.update(1 / 30.0f, yes, no);
    if (moving && l.car(2).y != y) FAIL("tower %d: a stuck lift moves", tower);
    l.release(2);
    for (int i = 0; i < 900; ++i) l.update(1 / 30.0f, yes, no);
    if (l.car(2).state == LiftState::Stuck || std::fabs(l.car(2).y - l.landing(l.car(2).at)) > .01f) FAIL("tower %d: not freed", tower);
    for (int i = 0; i < 6; ++i) l.go(i, dice(n));
    for (int i = 0; i < 60; ++i) l.update(1 / 30.0f, yes, no);
    l.power(false);
    for (int i = 0; i < 60; ++i) l.update(1 / 30.0f, yes, no);
    for (int i = 0; i < 6; ++i) if (l.car(i).state != LiftState::Dead) FAIL("tower %d: runs without current", tower);
    if (l.call(3, 1) >= 0) FAIL("tower %d: answers without current", tower);
    l.power(true);
    for (int i = 0; i < 1200; ++i) l.update(1 / 30.0f, yes, no);
    for (int i = 0; i < 6; ++i) if (std::fabs(l.car(i).y - l.landing(l.car(i).at)) > .01f) FAIL("tower %d: left hanging after a power cut", tower);
    l.recall();
    for (int i = 0; i < 1800; ++i) l.update(1 / 30.0f, yes, no);
    for (int i = 0; i < 6; ++i) if (l.car(i).at != 0 || l.car(i).door < .9f) FAIL("tower %d: car %d not down for the firemen", tower, i);
    // A lift that nobody lets close its doors, and one whose storey is not there yet.
    TowerLifts m;
    m.reset(tower, 3);
    const int c = m.call(5, 1);
    for (int i = 0; i < 3000; ++i) m.update(1 / 30.0f, no, no);
    if (m.car(c).door > 0) FAIL("tower %d: opens onto nothing", tower);
    for (int i = 0; i < 600; ++i) m.update(1 / 30.0f, yes, yes);
    if (m.car(c).at != 5 || m.car(c).door < .9f) FAIL("tower %d: closes on somebody", tower);
    // Whoever stands in a car is found in that car.
    for (int i = 0; i < 6; ++i) { const Vec3 p = m.middle(i); int of = m.carOf(p + Vec3(.4f, .02f, -.4f)); if (of != i && std::fabs(m.car(i).y - m.car(std::max(0, of)).y) > .01f) FAIL("tower %d: car %d taken for %d", tower, i, of); }
    std::printf("tower %d: %d trips, mean %.0f s, longest %.0f s\n", tower, trips, sum / (float)std::max(1, trips), longest);
}

static void ways(TowerStore& st, int tower) {
    const int all = towers()[(size_t)tower].storeys();
    int asked = 0, none = 0, longWay = 0;
    double ms = 0, worst = 0;
    for (int n = 0; n < all; n += 3) {
        st.want(tower, n);
        st.collect(.1f, true);
        TowerFloor* f = st.get(tower, n);
        if (!f) { FAIL("tower %d storey %d is not made", tower, n); continue; }
        size_t left = 0;
        for (const NyPart& p : f->s->rooms.parts) left += p.tris();
        if (left || f->chunks.empty()) FAIL("tower %d storey %d: %zu triangles left behind", tower, n, left);
        const Vec3 c = towerCore(towers()[(size_t)tower]);
        const Vec3 from = towers()[(size_t)tower].plan.at(c.x + .5f * (towercore::kLobby0 + towercore::kLobby1), f->s->y, c.z);
        std::vector<Vec3> way;
        for (const TowerSpot& s : f->s->spots) {
            const auto t0 = std::chrono::steady_clock::now();
            const bool ok = f->nav.path(from, s.pos, way);
            const double t = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
            ms += t; worst = std::max(worst, t);
            ++asked;
            if (!ok) { ++none; if (none < 6) FAIL("tower %d storey %d: no way to a %s at %.1f %.1f", tower, n, s.what, s.pos.x, s.pos.z); continue; }
            float len = 0;
            for (size_t i = 0; i + 1 < way.size(); ++i) {
                len += length(way[i + 1] - way[i]);
                if (i > 0 && i + 2 < way.size() && !f->nav.sees(way[i], way[i + 1])) FAIL("tower %d storey %d: a way through a wall", tower, n);
            }
            if (len > 160) ++longWay;
        }
    }
    if (longWay) FAIL("tower %d: %d ways longer than 160 m", tower, longWay);
    for (int i = 0; i < 80; ++i) st.collect(.1f, false);
    if (!st.all().empty()) FAIL("tower %d: %zu storeys kept that nobody wants", tower, st.all().size());
    std::printf("tower %d: %d ways, %.3f ms each, worst %.2f\n", tower, asked, ms / std::max(1, asked), worst);
}

int main(int argc, char** argv) {
    RoadNet net;
    NewYork::layRoads(net);
    static NewYork city;
    city.build(net);
    TowerStore st;
    for (int i = 0; i < kTowers; ++i) if (argc < 2 || std::atoi(argv[1]) == i) { lifts(i); ways(st, i); }
    std::printf(bad ? "FAILED %d\n" : "ok\n", bad);
    return bad != 0;
}
