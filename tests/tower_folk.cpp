// tower_folk.cpp - a day in a tower, storey by storey: people come, work, meet, eat, go
// home; nobody walks through furniture, stands for ever, or sits on somebody's lap.
#include "../src/game/TowerFolk.h"
#include "../src/world/City.h"
#include "../src/world/Roads.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
using namespace pm;
static int bad = 0;
#define FAIL(...) do { if (++bad < 40) { std::printf("FAIL " __VA_ARGS__); std::printf("\n"); } } while (0)

static void day(int tower, int number, bool drill) {
    TowerStore st;
    TowerLifts lifts;
    TowerFolk folk;
    lifts.reset(tower, 11);
    st.want(tower, number);
    st.collect(0, true);
    if (!st.get(tower, number)) { FAIL("tower %d storey %d is not made", tower, number); return; }
    TowerFolkFeed in;
    in.dt = 1 / 20.0f; in.hour = drill ? 11.0f : 6.0f; in.tower = tower; in.storey = -5; in.player = Vec3(0, -50, 0);
    std::map<uint32_t, float> still;
    std::map<uint32_t, Vec3> was;
    int most = 0, atNoon = 0, atNight = 0, blocked = 0, walked = 0, steps = 0, rode = 0, met = 0;
    double ms = 0, worst = 0;
    const float secondsPerHour = 40;                            // as fast as the game's clock
    for (float t = 0; t < (drill ? 100.0f : 24 * secondsPerHour); t += in.dt) {
        if (!drill) in.hour = std::fmod(6.0f + t / secondsPerHour, 24.0f);
        in.alarm = drill && t > 15;
        in.shut = in.alarm;
        st.want(tower, number);
        st.collect(in.dt, false);
        lifts.update(in.dt, [](int) { return true; }, [](int) { return false; });
        const auto t0 = std::chrono::steady_clock::now();
        folk.update(in, st, lifts);
        const double took = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        ms += took; worst = std::max(worst, took); ++steps;
        const TowerFloor* f = st.get(tower, number);
        if (!f) { FAIL("the storey went away"); return; }
        std::map<int, uint32_t> seats;
        int here = 0;
        for (const TowerOne& o : folk.all()) {
            if (!std::isfinite(o.pos.x + o.pos.z + o.yaw)) FAIL("%s is nowhere", o.what);
            if (o.car >= 0) { ++rode; continue; }
            ++here;
            if (o.doing == TowerDoing::There && o.spot >= 0) {
                if (seats.count(o.spot)) FAIL("tower %d storey %d %.1f h: two on one place (%s)", tower, number, in.hour, f->s->spots[(size_t)o.spot].what);
                seats[o.spot] = o.id;
                met += f->s->spots[(size_t)o.spot].use == TowerUse::Meet;
            }
            if (o.doing == TowerDoing::Walking && o.leg > 1 && o.leg + 1 < o.way.size() && number > 0) { Vec3 free; ++walked; if (!f->nav.open(o.pos) && !f->nav.nearest(o.pos, .30f, free) && ++blocked % 200 == 1) std::printf("  through things: %s at %.1f %.1f, %.1f s\n", o.what, o.pos.x, o.pos.z, t); }
            auto w = was.find(o.id);
            if (w != was.end() && o.doing != TowerDoing::There && o.doing != TowerDoing::Calling) {
                const float d = lengthXZ(o.pos - w->second);
                if (d > .35f && lengthXZ(o.pos - o.goal) > 1.8f) FAIL("%s jumps %.2f m", o.what, d);
                still[o.id] = d < .002f ? still[o.id] + in.dt : 0;
                if (still[o.id] > 14) { FAIL("tower %d storey %d %.1f h: %s has stood %.0f s on the way (%d) at %.1f %.1f", tower, number, in.hour, o.what, still[o.id], (int)o.doing, o.pos.x, o.pos.z); still[o.id] = -1000; }
            } else still[o.id] = 0;
            was[o.id] = o.pos;
        }
        most = std::max(most, here);
        if (std::fabs(in.hour - 11) < .02f) atNoon = std::max(atNoon, here);
        if (std::fabs(in.hour - 3) < .02f) atNight = std::max(atNight, here);
    }
    int own = 0;
    for (const TowerSpot& s : st.get(tower, number)->s->spots) own += s.use == TowerUse::Work && s.from < 11 && s.to > 11.5f;
    if (blocked * 12 > walked + 500) FAIL("tower %d storey %d: %d steps of %d through things", tower, number, blocked, walked);
    if (drill) { int left = 0; for (const TowerOne& o : folk.all()) if (o.storey == number && ++left < 5) std::printf("  left behind: %s doing %d leaving %d at %.1f %.1f, to %.1f %.1f\n", o.what, (int)o.doing, o.leaving, o.pos.x, o.pos.z, o.goal.x, o.goal.z); if (left > 0) FAIL("tower %d storey %d: %d still there 85 s after the alarm", tower, number, left); }
    else if (own > 6 && atNoon < own / 2) FAIL("tower %d storey %d: %d at eleven for %d desks", tower, number, atNoon, own);
    std::printf("tower %d storey %2d%s: desks %d, most %d, at eleven %d, at three in the night %d, in lifts %d, met %d; %.3f ms, worst %.2f\n", tower, number, drill ? " drill" : "", own, most, atNoon, atNight, rode / 20, met / 20, ms / steps, worst);
}

int main(int argc, char** argv) {
    RoadNet net;
    NewYork::layRoads(net);
    static NewYork city;
    city.build(net);
    const int tower = argc > 1 ? std::atoi(argv[1]) : 0;
    const int all = towers()[(size_t)tower].storeys();
    const int some[] = { 0, 1, 2, 3, 6, 9, 12, 13, 16, all - 2, all - 1 };
    for (int n : some) if (n >= 0 && n < all) day(tower, n, false);
    for (int n : { 0, 3, 5 }) day(tower, n, true);
    std::printf(bad ? "FAILED %d\n" : "ok\n", bad);
    return bad != 0;
}
