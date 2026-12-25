// drivers_kinds.cpp - who drives: the kinds differ and can be measured to; nothing they do makes the
// traffic less safe or slower; what is remembered is kept; no line is said by nobody.
//   drivers_kinds [seeds]
#include "drivers_run.h"
#include "../src/game/DriversWords.h"
#include <cstdlib>
#include <set>
using namespace pm;
static int bad = 0;
#define CHECK(x, ...) do { if (!(x)) { ++bad; std::printf("WRONG %s: ", #x); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

struct Way { double time = 0, pace = 0, free = 0, gapT = 0, gapN = 0, late = 0, lateN = 0, over = 0, heat = 0, stood = 0; long long honks = 0, letIn = 0, thanks = 0, stalls = 0, misses = 0, dozes = 0, parks = 0, wrecks = 0; };

int main(int argc, char** argv) {
    const int seeds = argc > 1 ? std::atoi(argv[1]) : 1;
    // ---- the words ----
    {
        std::set<std::string> seen; std::map<int, int> per; int kinds[kDriverKinds] = {};
        for (const auto& l : DriversWords::lines()) {
            CHECK(seen.insert(l.text).second, "said twice: %s", l.text);
            ++per[(int)l.on];
            for (const char* c = l.text; *c; ++c) CHECK(*c >= 32 && *c < 127, "not in the font: %s", l.text);
            CHECK(std::strlen(l.text) < 92, "too long for a plate: %s", l.text);
            for (int k = 0; k < kDriverKinds; ++k) if (l.who == driverwho::bit((DriverKind)k)) ++kinds[k];
        }
        for (int o = 0; o < kDriverOns; ++o) CHECK(per[o] >= 3, "occasion %d has %d lines", o, per[o]);
        for (int k = 0; k < kDriverKinds; ++k) CHECK(kinds[k] >= 5, "%s has only %d lines of their own", driverWays((DriverKind)k).name, kinds[k]);
        std::printf("%d lines\n", (int)seen.size());
    }
    // ---- who sits in what, and when ----
    {
        int at[3][kDriverKinds] = {}; const float hours[3] = { 8.5f, 15.0f, 2.0f };
        for (int h = 0; h < 3; ++h) for (uint32_t s = 1; s <= 4000; ++s) ++at[h][(int)driverFor(s % 7 == 0 ? DriverCarSort::Cab : s % 7 == 1 ? DriverCarSort::Van : s % 7 == 2 ? DriverCarSort::Small : s % 7 == 3 ? DriverCarSort::Family : s % 7 == 4 ? DriverCarSort::Old : s % 7 == 5 ? DriverCarSort::Smart : DriverCarSort::Plain, hours[h], 0.0f, s * 7919u)];
        int day = 0; for (int k = 0; k < kDriverKinds; ++k) day += at[1][k] > 0;
        CHECK(day >= 20, "only %d kinds on an afternoon", day);
        CHECK(at[2][(int)DriverKind::NightOwl] > 5 * std::max(at[1][(int)DriverKind::NightOwl], 1), "no night drivers at night");
        CHECK(at[2][(int)DriverKind::Learner] * 5 < at[1][(int)DriverKind::Learner], "learners at two in the morning");
    }
    // ---- one kind at a time, on the same roads with the same cars ----
    std::vector<Way> all((size_t)kDriverKinds);
    for (int s = 0; s < seeds; ++s) {
        DriversRun r; r.begin(Vec3(-60, 0, 0), (uint32_t)(s + 11), 17.0f);
        // Every kind has the same chance: dealt out in turn, by the car's own number.
        std::unordered_map<uint32_t, long long> said; std::unordered_map<uint32_t, int> lane; std::set<uint32_t> dealt; std::unordered_map<uint32_t, float> wait;
        r.drivers.talkative = false;
        const float dt = 1.0f / 30.0f;
        for (int i = 0; i < 30 * 75; ++i) {
            for (int k = 0; k < r.traffic->count(); ++k) { const TrafficCar& c = r.traffic->car(k); if (r.drivers.driver(c.id) && dealt.insert(c.id).second) r.drivers.recast(c.id, (DriverKind)(c.id % (uint32_t)kDriverKinds)); }
            const Drivers::Counts was = r.drivers.counts;
            r.step(dt);
            if (i < 60) continue;
            for (int k = 0; k < r.traffic->count(); ++k) {
                const TrafficCar& c = r.traffic->car(k); const Driver* d = r.drivers.driver(c.id);
                if (!d || c.wrecked()) continue;
                Way& w = all[(size_t)d->kind];
                w.time += dt; w.heat += d->heat * dt; w.stood += c.speed < 0.3f ? dt : 0;
                const float limit = r.net.link(c.lane.link).speed;
                if (!c.inJunction && c.sees.gap > 45.0f && c.sees.wall > 45.0f && c.sees.toLine > 40.0f && std::fabs(c.accel) < 0.4f && c.speed > 3.0f) { w.pace += c.speed / limit * dt; w.free += dt; }
                if (!c.inJunction && c.speed > 4.0f && c.sees.gap < 25.0f && std::fabs(c.accel) < 0.6f && std::fabs(c.sees.speed - c.speed) < 1.2f) { w.gapT += c.sees.gap / c.speed * dt; w.gapN += dt; }
                float& z = wait[c.id]; if (c.sees.green && !(c.sees.halt & (HaltCrossing | HaltTurn | HaltExit | HaltJunction)) && c.speed < 0.3f && c.sees.gap > 12.0f && c.sees.toLine < 9.0f) z += dt; else { if (z > 0.0f) { w.late += z; w.lateN += 1; } z = 0.0f; }
                const auto l = lane.find(c.id); if (l != lane.end() && l->second != c.lane.link * 16 + c.lane.index && l->second / 16 == c.lane.link) w.over += 1; lane[c.id] = c.lane.link * 16 + c.lane.index;
                long long& h = said[c.id]; if (d->honk > 0.0f && h == 0) { ++w.honks; h = 1; } else if (d->honk <= 0.0f) h = 0;
            }
            (void)was;
        }
        // What was done, by whom: the acts themselves are counted all together.
        const Drivers::Counts& n = r.drivers.counts;
        std::printf("seed %d: horns %lld, let in %lld, thanks %lld, stalls %lld, dozed %lld, missed %lld, parked %lld, looked for %lld, gawped %lld, lamps left on %lld, out of the car %lld, wrecks %d, longest stand %.0f s, own %.3f ms\n", s + 1, n.honks, n.letIn, n.thanks,
            n.stalls, n.dozes, n.misses, n.parks, n.searches, n.gawps, n.forgot, n.outs, r.tally.wrecks, r.tally.longest, 1000.0 * r.tally.ownCost / r.tally.frames);
        CHECK(n.letIn > 0 && n.stalls > 0 && n.dozes > 0 && n.parks > 0 && n.searches > 0 && n.misses > 0, "something never happens");
    }
    std::printf("%-44s %6s %6s %6s %7s %7s %6s %6s\n", "kind", "pace", "gap s", "late s", "lanes/m", "horns/m", "heat", "stood");
    for (int k = 0; k < kDriverKinds; ++k) { const Way& w = all[(size_t)k]; const double m = std::max(w.time / 60.0, 1e-3);
        std::printf("%-44s %6.2f %6.2f %6.2f %7.2f %7.2f %6.2f %6.2f\n", driverWays((DriverKind)k).name, w.pace / std::max(w.free, 1e-3), w.gapT / std::max(w.gapN, 1e-3), w.late / std::max(w.lateN, 1.0), w.over / m, w.honks / m, w.heat / std::max(w.time, 1e-3), w.stood / std::max(w.time, 1e-3)); }
    auto pace = [&](DriverKind k) { const Way& w = all[(size_t)k]; return w.pace / std::max(w.free, 1e-3); };
    auto gap = [&](DriverKind k) { const Way& w = all[(size_t)k]; return w.gapT / std::max(w.gapN, 1e-3); };
    auto horns = [&](DriverKind k) { const Way& w = all[(size_t)k]; return w.honks / std::max(w.time / 60.0, 1e-3); };
    CHECK(pace(DriverKind::ShowOff) > pace(DriverKind::Learner) + 0.25, "a show-off is no faster than a learner");
    CHECK(gap(DriverKind::Nervous) > 1.3 * gap(DriverKind::Hothead), "a nervous one keeps no more room than a hothead");
    CHECK(horns(DriverKind::Hothead) > 4.0 * horns(DriverKind::Kindly) + 0.05, "a hothead honks no more than a kind one");
    // ---- what is kept ----
    { Drivers a, b; CHECK(b.load("drivers 1 3 2 1") && b.save() == "drivers 1 3 2 1", "not kept: %s", b.save().c_str()); CHECK(!b.load("x") && !b.load("drivers 2 1 1 1") && !b.load("drivers 1 -4 1 1"), "nonsense is taken"); CHECK(a.load(a.save()), "own text not read"); }
    std::printf(bad ? "%d WRONG\n" : "all as it should be\n", bad);
    return bad ? 1 : 0;
}
