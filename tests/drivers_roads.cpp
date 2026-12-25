// drivers_roads.cpp - two things that do not happen by themselves on a test road: an engine with
// its siren on, and a street that is closed for the day.
//   bash build_ny/psyche/rd.sh drivers_roads tests/drivers_roads.cpp -- [seeds, 4]
#include "drivers_run.h"
#include <cstdlib>
#include <set>
using namespace pm;

static int g_failed = 0;
static void check(bool ok, const char* what, const char* f, double a, double b = 0, double c = 0) { char t[160]; std::snprintf(t, sizeof t, f, a, b, c); g_failed += !ok; std::printf("  %s  %-62s %s\n", ok ? "ok  " : "FAIL", what, t); }

int main(int argc, char** argv) {
    const int seeds = argc > 1 ? std::atoi(argv[1]) : 4;
    const float dt = 1.0f / 30.0f;
    // ---- a siren up the avenue, 13 m/s, a street and a half behind the cars it meets ----
    int met = 0, slowed = 0, late = 0, quick = 0, followed = 0, words = 0, mixed = 0; float slowAt[2] = {}; int slowN[2] = {};
    for (int s = 1; s <= seeds; ++s) {
        DriversRun r; r.begin(Vec3(-60, 0, 0), (uint32_t)s, 15.0f); r.run(12.0f, dt);
        // Along a lane that has cars on it and nothing crossing over their heads.
        const TrafficCar* lead = nullptr;
        for (int t = 0; t < 900 && !lead; ++t) { r.step(dt); for (int i = 0; i < r.traffic->count() && !lead; ++i) { const TrafficCar& c = r.traffic->car(i); if (!c.wrecked() && !c.inJunction && c.speed > 4.0f && lengthXZ(c.pos - r.eye) < 150.0f && c.pos.y < 3.0f && r.net.link(c.lane.link).lanes[c.lane.dir] > 1) lead = &c; } }
        if (!lead) continue;
        const Vec3 f = lead->forward(); Vec3 at = lead->pos - f * 70.0f;
        std::unordered_map<uint32_t, float> since; std::set<uint32_t> did, fast;
        for (int i = 0; i < 30 * 26; ++i) {
            at = at + f * (13.0f * dt); r.feed.sirens = { { at, f * 13.0f } };
            r.step(dt); words += !r.drivers.speech().empty();
            for (int k = 0; k < r.traffic->count(); ++k) {
                const TrafficCar& c = r.traffic->car(k); const Vec3 e = c.pos - at; const float on = dot(e, f), off = std::fabs(e.x * f.z - e.z * f.x);
                if (c.wrecked() || dot(c.forward(), f) < 0.7f || off > 8.0f) continue;
                const Driver* d = r.drivers.driver(c.id); if (!d) continue;
                if (on > 4.0f && on < 60.0f) {
                    if (!since.count(c.id)) { since[c.id] = 0.0f; ++met; }
                    since[c.id] += dt;
                    if (c.speed < 4.2f && did.insert(c.id).second) { ++slowed; const bool dull = d->kind == DriverKind::OnPhone || d->kind == DriverKind::Music || d->kind == DriverKind::Sleepy; slowAt[dull] += on; ++slowN[dull]; }
                    mixed += c.inJunction && c.speed < 1.0f && c.sees.gap > 12.0f && c.sees.wall > 12.0f;
                }
                if (on < -4.0f && on > -26.0f && d->why.find("free road") != std::string::npos && fast.insert(c.id).second) ++followed;
            }
        }
        quick += (int)r.drivers.counts.yields; late += r.tally.overlaps;
    }
    std::printf("  a siren: %d cars met, %d slowed or stood, %d noticed it, %d went after it\n", met, slowed, quick, followed);
    check(met > 20 && slowed > 0.75f * met, "they slow for it", "%.0f of %.0f", slowed, met);
    if (slowN[0] && slowN[1]) std::printf("        most of them with %.0f m to go, those who hear nothing with %.0f\n", slowAt[0] / (float)slowN[0], slowAt[1] / (float)slowN[1]);
    check(mixed < 30 * seeds, "nobody stops for it in the middle of a crossing", "%.1f s in all", mixed * dt);
    check(late == 0, "no car in another", "%.0f", late);

    // ---- three streets closed, with people where the cars were ----
    int inside = 0, still = 0, turned = 0, wrecks = 0; float speed = 0.0f, open = 0.0f;
    for (int s = 1; s <= seeds; ++s) for (int closed = 0; closed < 2; ++closed) {
        DriversRun r; r.begin(Vec3(-60, 0, 0), (uint32_t)s, 15.0f);
        std::vector<int> all, shut; r.net.linksNear(r.eye, 170.0f, all);
        for (int l : all) if (!r.net.link(l).fast() && r.net.link(l).lanes[0] == 1 && shut.size() < 3 && l % 2 == s % 2) shut.push_back(l);
        std::sort(shut.begin(), shut.end());
        if (closed) { r.net.setShut(shut); r.traffic->clearShut(); }
        r.run(70.0f, dt);
        (closed ? speed : open) += (float)(r.tally.speed / std::max((double)r.tally.carSeconds, 1.0) / seeds);
        if (!closed) continue;
        turned += (int)r.tally.crossed; still += r.tally.stuck; wrecks += r.tally.wrecks;
        for (int k = 0; k < r.traffic->count(); ++k) { const TrafficCar& c = r.traffic->car(k); inside += !c.wrecked() && std::binary_search(shut.begin(), shut.end(), c.lane.link); }
        r.net.setShut({});
    }
    check(inside == 0 && turned > 100, "nobody in a closed street, they go round", "%.0f inside, %.0f crossings passed", inside, turned);
    check(still == 0 && speed > 0.75f * open, "and nobody is left standing before it", "%.0f stuck, %.2f m/s against %.2f open", still, speed, open);
    std::printf(g_failed ? "%d failed\n" : "all as it should be\n", g_failed);
    return g_failed != 0;
}
