// flow_measure.cpp - the numbers of stream `flow`: the whole street over dozens of seeds. Rates are
// for an hour of one car's driving.   flow_measure [seeds] [seconds] [fps] [threads] [place]
#include "flow_city.h"
using namespace pm;

int main(int argc, char** argv) {
    const int seeds = argc > 1 ? std::atoi(argv[1]) : 2, threads = argc > 4 ? std::atoi(argv[4]) : 3, only = argc > 5 ? std::atoi(argv[5]) : -1;
    const float secs = argc > 2 ? (float)std::atof(argv[2]) : 180.0f, fps = argc > 3 ? (float)std::atof(argv[3]) : 30.0f;
    DriversRun::roads();
    const auto& P = flowPlaces();
    std::vector<FlowTally> sum(P.size());
    std::vector<double> speeds;
#ifndef FLOW_OFF
    FlowPilot::Counts pc; FlowKerb::Counts kc; FlowNarrow::Counts nc; FlowJam::Counts jc; FlowCrash::Counts cc; FlowBus::Counts bc; FlowBike::Counts kb; FlowFare::Counts fc;
#endif
    std::map<std::string, double> things;
    double reasons[13][4] = {}; long long stands[10] = {};
    std::mutex lock; std::atomic<int> next{ 0 };
    auto work = [&] {
        for (;;) {
            const int k = next++;
            if (k >= seeds * (int)P.size()) return;
            const size_t p = (size_t)k % P.size();
            if (only >= 0 && (int)p != only) continue;
            auto c = std::make_unique<FlowCity>();
#ifndef FLOW_OFF
            c->thinks = std::getenv("FLOW_ASLEEP") == nullptr;
#endif
            const bool tell = std::getenv("TELL") != nullptr;
            const int seed = (std::getenv("FLOW_FROM") ? std::atoi(std::getenv("FLOW_FROM")) : 1) + k / (int)P.size();
            if (tell) c->tell = [&, p, seed](FlowCity& w, const TrafficCar& t, const char* what) {
                const std::lock_guard<std::mutex> g(lock);
                const Driver* d = w.drivers.driver(t.id);
                std::printf("  %zu/%d %6.1f %-7s car %u at %.1f %.1f yaw %.2f v %.1f lane %d.%d.%d s %.1f/%.1f inJ %d node %d light %d turn %d halt %d gap %.1f wall %.1f id %d state %d peopleWait %.0f act %s with %s\n", p, seed, w.seconds, what, t.id, t.pos.x, t.pos.z, t.yaw, t.speed,
                    t.lane.link, t.lane.dir, t.lane.index, t.s, t.inJunction ? t.conn.length : w.net.laneLength(t.lane), t.inJunction, w.net.nodeAhead(t.lane), (int)w.net.light(w.net.nodeAhead(t.lane), t.lane.link), t.intentTurn, t.sees.halt, t.sees.gap, t.sees.wall, t.sees.wallId, (int)t.state, t.peopleWait, d ? driverActName(d->act) : "-", w.with.c_str());
            };
#ifndef FLOW_OFF
            double why[13][4] = {};
            const bool ask = std::getenv("WHY") != nullptr;
            if (ask) c->why = why;
#endif
            c->start(P[p].at, (uint32_t)seed, P[p].hour, P[p].rain);
            c->go(secs, 1.0f / fps);
            const std::lock_guard<std::mutex> g(lock);
#ifndef FLOW_OFF
            for (int a = 0; a < 13 && ask; ++a) for (int b = 0; b < 4; ++b) reasons[a][b] += why[a][b];
#endif
#ifndef FLOW_OFF
            { const auto& q = c->flow.pilot.counts; pc.trips += q.trips; pc.arrived += q.arrived; pc.detours += q.detours; pc.misses += q.misses; pc.failed += q.failed; const auto& k = c->flow.kerb.counts; kc.looked += k.looked; kc.invited += k.invited; kc.parked += k.parked; kc.round += k.round; kc.second += k.second; kc.gaveUp += k.gaveUp; kc.left += k.left; kc.seconds += k.seconds;
              const auto& n = c->flow.narrow.counts; nc.places += n.places; nc.round += n.round; nc.turns += n.turns; const auto& j = c->flow.jam.counts; jc.jams += j.jams; jc.dissolved += j.dissolved; jc.locks += j.locks; jc.officers += j.officers; const auto& a = c->flow.crash.counts; cc.sites += a.sites; cc.police += a.police; cc.towed += a.towed; cc.drove += a.drove; cc.cleared += a.cleared; const auto& b = c->flow.bus.counts; bc.calls += b.calls; bc.boarded += b.boarded; bc.left += b.left; bc.held += b.held; bc.skipped += b.skipped; bc.gap += b.gap; bc.gapSq += b.gapSq; bc.gaps += b.gaps; const auto& y = c->flow.bike.counts; kb.came += y.came; kb.reds += y.reds; kb.waited += y.waited; kb.round += y.round; kb.metres += y.metres; const auto& f = c->flow.fare.counts; fc.came += f.came; fc.picked += f.picked; fc.dropped += f.dropped; fc.gaveUp += f.gaveUp; fc.waited += f.waited; }
#endif
            for (int a = 0; a < 10 && ask; ++a) stands[a] += c->lineAt[a];
            for (const auto& t : c->things) things[t.first] += t.second;
            sum[p].add(c->got); speeds.push_back(c->got.speed / std::max(c->got.carSeconds, 1.0));
        }
    };
    std::vector<std::thread> T;
    for (int i = 0; i < threads; ++i) T.emplace_back(work);
    for (std::thread& t : T) t.join();
    flowHead();
    FlowTally all;
    for (size_t p = 0; p < P.size(); ++p) { if (only >= 0 && (int)p != only) continue; flowLine(P[p].name, sum[p]); all.add(sum[p]); }
    flowLine("all", all);
    double m = 0, v = 0; for (double s : speeds) m += s; m /= (double)speeds.size(); for (double s : speeds) v += (s - m) * (s - m);
    std::printf("%d runs of %.0f s, %.1f car hours; mean speed %.2f +- %.2f; longest wait %.0f s; not numbers %d; slowest frame of flow %.2f ms\n", (int)speeds.size(), secs, all.hours(), m, std::sqrt(v / (double)speeds.size() / std::max(1.0, (double)speeds.size() - 1)), all.longest, all.bad, 1000 * all.flowWorst);
    if (std::getenv("WHY")) { std::printf("  short of the line by -1..8 m:"); for (long long n : stands) std::printf(" %lld", n); std::printf("\n"); }
    // WHY=1: what the first car of every queue waited for, in shares of all the standing.
    static const char* const names[13] = { "a wreck or one who stopped", "poised for a gap", "in the junction, behind", "in the junction, other", "a queue without a head", "red", "people on the near crossing", "junction not clear", "no room beyond", "people on the far crossing", "nothing, on green", "something in the road", "under way again" };
    double whole = 0; for (auto& r : reasons) for (double x : r) whole += x;
    if (whole > 0) for (int a = 0; a < 13; ++a) std::printf("  %-28s %5.1f%%   left %4.1f  on %4.1f  right %4.1f  undecided %4.1f\n", names[a], 100 * (reasons[a][0] + reasons[a][1] + reasons[a][2] + reasons[a][3]) / whole, 100 * reasons[a][1] / whole, 100 * reasons[a][2] / whole, 100 * reasons[a][3] / whole, 100 * reasons[a][0] / whole);
#ifndef FLOW_OFF
    std::printf("  errands %lld, arrived %lld, detours %lld, missed turns %lld, failed %lld; kerb: asked over %lld, looked %lld, parked %lld (%.0f s each), round %lld, second row %lld, gave up %lld, pulled out %lld\n", pc.trips, pc.arrived, pc.detours, pc.misses, pc.failed, kc.invited, kc.looked, kc.parked, kc.seconds / std::max(1.0, (double)kc.parked), kc.round, kc.second, kc.gaveUp, kc.left);
    std::printf("  narrow places %lld, past them %lld in %lld turns; jams %lld, dissolved %lld, locks %lld, officers %lld; accidents %lld: police %lld, towed %lld, drove off %lld, cleared %lld\n", nc.places, nc.round, nc.turns, jc.jams, jc.dissolved, jc.locks, jc.officers, cc.sites, cc.police, cc.towed, cc.drove, cc.cleared);
    std::printf("  buses: stops %lld, left %lld, held %lld, passed %lld; cyclists %lld, %.0f m, reds %lld, waited %lld, went round %lld; fares: hailed %lld, taken %lld after %.0f s, set down %lld, gave up %lld\n", bc.calls, bc.left, bc.held, bc.skipped, kb.came, kb.metres, kb.reds, kb.waited, kb.round, fc.came, fc.picked, fc.waited / std::max(fc.picked, 1LL), fc.dropped, fc.gaveUp);
#endif
    // THINGS=1 with WHY=1: what stood before the first of a queue, in seconds.
    std::vector<std::pair<double, std::string>> most;
    for (const auto& t : things) most.push_back({ t.second, t.first });
    std::sort(most.rbegin(), most.rend());
    for (size_t i = 0; i < most.size() && i < 30; ++i) std::printf("  %7.0f s  %s\n", most[i].first, most[i].second.c_str());
    return all.bad != 0;
}
