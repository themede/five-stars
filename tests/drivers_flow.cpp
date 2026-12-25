// drivers_flow.cpp - how the traffic of the whole district flows, by numbers: with drivers in the
// cars, or without them (compiled with /DDRIVERS_OFF against the plain Traffic) for comparison.
//   drivers_flow [seeds] [seconds] [fps]
#include "drivers_run.h"
#include <cstdlib>
using namespace pm;

int main(int argc, char** argv) {
    const int seeds = argc > 1 ? std::atoi(argv[1]) : 4;
    const bool feet = argc <= 4 || std::atoi(argv[4]) != 0;
    const float secs = argc > 2 ? (float)std::atof(argv[2]) : 120.0f, fps = argc > 3 ? (float)std::atof(argv[3]) : 60.0f;
    struct Place { const char* name; Vec3 at; float hour, rain; } places[] = {
        { "midtown, five o'clock", Vec3(-60, 0, 0), 17.0f, 0.0f }, { "the east side, morning", Vec3(430, 0, -400), 8.5f, 0.0f },
        { "the west side in the rain", Vec3(-330, 0, -240), 13.0f, 0.8f }, { "Kings, evening", Vec3(2200, 0, 0), 20.0f, 0.0f } };
    std::printf("%-28s %6s %6s %8s %7s %5s %8s %6s %7s %8s %8s\n", "", "m/s", "still", "junct/m", "wrecks", "reds", "persons", "stuck", "longest", "traffic", "own ms");
    RoadTally all; long long did[13] = {};
    for (const Place& p : places) {
        RoadTally here;
        for (int s = 1; s <= seeds; ++s) { DriversRun r; r.walkers = feet; r.begin(p.at, (uint32_t)s, p.hour, p.rain); r.run(secs, 1.0f / fps); here.add(r.tally);
#ifndef DRIVERS_OFF
            const Drivers::Counts& n = r.drivers.counts; long long* t = &did[0]; for (long long v : { n.honks, n.letIn, n.thanks, n.stalls, n.dozes, n.misses, n.parks, n.searches, n.gawps, n.yields, n.outs, n.papers, n.tails }) *t++ += v;
#endif
        }
        all.add(here);
        auto line = [&](const char* n, const RoadTally& t) {
            std::printf("%-28s %6.2f %6.3f %8.2f %7d %5d %8d %6d %7.0f %8.3f %8.3f\n", n, t.mean(), t.still(), t.through(), t.wrecks, t.reds, t.persons, t.stuck, t.longest,
                1000.0 * t.cost / t.frames, 1000.0 * t.ownCost / t.frames);
        };
        line(p.name, here);
        if (&p == &places[3]) line("all", all);
        std::fflush(stdout);
    }
    std::printf("overlaps %d, not numbers %d, cars seen %d\n", all.overlaps, all.bad, all.born);
    std::printf("did: horns %lld, let in %lld, thanks %lld, stalls %lld, dozed %lld, missed %lld, parked %lld, searched %lld, gawped %lld, sirens %lld, got out %lld, papers %lld, followed %lld\n", did[0], did[1], did[2], did[3], did[4], did[5], did[6], did[7], did[8], did[9], did[10], did[11], did[12]);
}
