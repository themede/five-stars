// under_riders.cpp - the people of the subway through a morning, an evening and a
// night: they come down, wait, get in, sit, get off and go up; nobody walks through a
// wall, two do not share a seat, and nobody is left behind in the air.
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <map>
#include <set>
#include <thread>
#include "../src/game/UnderRiders.h"
#include "../src/world/NySubway.h"
#include "../src/world/Roads.h"
using namespace pm;
using namespace pm::nysub;

static int checks = 0, failed = 0;
#define CHECK(ok, ...) do { ++checks; if (!(ok)) { if (++failed < 40) { std::printf("FAIL %d: ", __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } } while (0)

int main(int argc, char** argv) {
    static RoadNet net;
    static NewYork city;
    NewYork::layRoads(net);
    city.build(net);
    NyDetail d;
    buildNySubway(city, net, d);
    std::vector<NewYork::Solid> solids;
    for (const auto& s : d.solids) if (s.center.y - s.half.y < -0.5f) solids.push_back(s);

    struct Case { int station; float hour; bool weekend; bool ride; const char* what; };
    const Case all[] = {
        { 2, 8.5f, false, false, "the Terminal in the morning" }, { 1, 17.8f, false, false, "an island in the evening" }, { 4, 3.5f, false, false, "deep in the night" },
        { 11, 8.4f, false, false, "express and local" }, { 19, 13.0f, true, false, "a deep one on a Sunday" }, { 0, 9.0f, false, true, "a ride" }, { 26, 18.0f, false, true, "a ride to Queens" } };
    int n = 0;
    for (const Case& c : all) {
        if (argc > 1 && std::atoi(argv[1]) != n) { ++n; continue; }
        ++n;
        UnderRiders u;
        u.init(d, solids);
        UnderRidersFeed f;
        const Station& t = stationAt(c.station);
        const LineLook& l = lineOf(t.line);
        f.hour = c.hour; f.weekend = c.weekend; f.dt = 1.0f / 30.0f; f.day = n;
        f.seconds = 3000.0 + 517.0 * n;
        const float a = platformMiddles(c.station).first;
        f.player = l.ns ? Vec3(l.o.x + a, t.platformY(), t.mid + 4) : Vec3(t.mid + 4, t.platformY(), l.o.z + a);
        f.eye = f.player + Vec3(0, 1.7f, 0);
        int train = -1, carry = 0;
        if (c.ride) for (const Arrival& x : arrivals(f.seconds, c.station, 900)) { train = x.train; f.seconds = x.at; break; }
        std::map<uint32_t, std::pair<Vec3, bool>> was;
        std::set<uint32_t> badWall, badJump, badSeat;
        std::map<uint32_t, int> still;               // frames on one spot
        int most = 0, waited = 0, seated = 0, worked = 0;
        double spent = 0, worst = 0;
        long floats = 0;
        std::vector<double> took;
        for (int k = 0; k < 30 * 180; ++k) {
            f.seconds += f.dt;
            if (train >= 0) {
                f.train = train; f.car = 3; f.playerIn = Vec3(0.42f, 0, 1.0f); f.afoot = false;
                const Car q = car(f.seconds, train, 3);
                f.player = inside(q, 0.42f, 0, 1.0f); f.eye = f.player + Vec3(0, 1.7f, 0); f.fwd = q.dir;
            }
            const auto t0 = std::chrono::steady_clock::now();
            u.update(f);
            const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
            spent += ms; took.push_back(ms);
            if (ms > 4.0) std::printf("  frame %d took %.1f ms, %d people, station %d\n", k, ms, (int)u.people().size(), u.station());
            if (u.ready() && ms < 50.0) worst = std::max(worst, ms);
            if (!u.ready() && k < 40) { std::this_thread::sleep_for(std::chrono::milliseconds(20)); }
            std::set<int> seats;
            most = std::max(most, (int)u.people().size());
            for (const auto& q : u.people()) {
                const UnderPerson& p = *q;
                CHECK(std::isfinite(p.pos.x + p.pos.y + p.pos.z + p.yaw), "somebody is nowhere at all");
                waited += p.state == UnderPerson::Waiting; seated += p.state == UnderPerson::Seated; worked += p.state == UnderPerson::Working;
                if (p.aboard() && p.seat >= 0 && !seats.insert((p.train * 16 + p.car) * 64 + p.seat).second && badSeat.insert(p.id).second) CHECK(false, "two in seat %d of car %d of train %d", p.seat, p.car, p.train);
                const bool walks = !p.aboard() && p.link < 0 && p.pos.y < -2.0f;
                if (walks && k % 15 == 0) {
                    bool stands = false, in = false;
                    for (const auto& s : solids) {
                        if (std::fabs(p.pos.x - s.center.x) > s.half.x + 0.18f || std::fabs(p.pos.z - s.center.z) > s.half.z + 0.18f) continue;
                        const float top = s.center.y + s.half.y, low = s.center.y - s.half.y;
                        stands = stands || std::fabs(top - p.pos.y) < 0.12f;
                        in = in || (std::fabs(p.pos.x - s.center.x) < s.half.x && std::fabs(p.pos.z - s.center.z) < s.half.z && low < p.pos.y + 1.6f && top > p.pos.y + 0.35f);
                    }
                    if (!stands) ++floats;
                    if ((in || !stands) && badWall.insert(p.id).second) CHECK(false, "%s: a %s in state %d %s at %.1f %.1f %.1f", c.what, underRoleName(p.role), (int)p.state, in ? "is inside something" : "stands on nothing", p.pos.x, p.pos.y, p.pos.z);
                }
                // In a car nobody stands where the benches are: their edge is 0.66 from the middle, a foot takes 0.12.
                const bool sits = p.state == UnderPerson::Seated && UnderRiders::seats()[(size_t)p.seat].kind == 0 && (p.act == FolkAct::Sit || p.act == FolkAct::SitPhone || p.act == FolkAct::SitPaper || p.act == FolkAct::SitBook || p.act == FolkAct::SitDoze);
                bool door = false;
                for (float z : kDoorAt) door = door || std::fabs(p.in.z - z) < 0.75f;
                if (p.aboard() && p.train >= 0 && !sits && !door && std::fabs(p.in.x) > 0.54f ? ++still[p.id] == 45 : (still[p.id] = 0, false))
                    CHECK(false, "%s: a %s in state %d stands in a seat at %.2f %.2f, act %d, seat %d", c.what, underRoleName(p.role), (int)p.state, p.in.x, p.in.z, (int)p.act, p.seat);
                const auto o = was.find(p.id);
                if (o != was.end() && !p.aboard() && !o->second.second && length(p.pos - o->second.first) > 0.30f && badJump.insert(p.id).second)
                    CHECK(false, "%s: a %s in state %d jumped %.2f m, %.2f %.2f %.2f to %.2f %.2f %.2f, link %d", c.what, underRoleName(p.role), (int)p.state, length(p.pos - o->second.first), o->second.first.x, o->second.first.y, o->second.first.z, p.pos.x, p.pos.y, p.pos.z, p.link);
            }
            was.clear();
            for (const auto& q : u.people()) was[q->id] = { q->pos, q->aboard() };
        }
        (void)carry;
        std::sort(took.begin(), took.end());
        const UnderRiders::Counts& q = u.counts();
        std::printf("%-28s most %3d  down %3d paid %3d jumped %2d boarded %3d missed %2d left %3d changed %2d up %3d  waiting %.1f seated %.1f at work %.1f   %.3f ms, middle %.3f, 1 in 100 %.2f, worst %.2f\n", c.what, most, q.down, q.paid, q.jumped, q.boarded, q.missed, q.left, q.changed, q.up,
            waited / 5400.0, seated / 5400.0, worked / 5400.0, spent / 5400.0, took[took.size() / 2], took[took.size() * 99 / 100], worst);
        CHECK(u.ready(), "%s: no ways", c.what);
        CHECK(most <= u.cap + 12, "%s: %d people", c.what, most);
        if (c.hour > 7 && !c.ride) {
            CHECK(q.boarded > 3, "%s: nobody got in", c.what);
            CHECK(q.left > 3, "%s: nobody got off", c.what);
            CHECK(q.up > 0, "%s: nobody came up", c.what);
            CHECK(q.down > 0, "%s: nobody came down", c.what);
        }
        if (c.ride) CHECK(seated > 5400 * 4, "%s: an empty train", c.what);
        CHECK(took[took.size() / 2] < 0.25, "%s: %.3f ms a frame", c.what, took[took.size() / 2]);
    }
    // ---- in the street: over a platform but away from its stairs nobody lives below; beside a stair they do ----
    if (argc < 2) {
        UnderRiders u;
        u.init(d, solids);
        UnderRidersFeed f;
        f.hour = 8.5f; f.dt = 1.0f / 30.0f; f.seconds = 5000;
        Vec3 at(0, 0, 0);
        for (int i = 0; i < stationCount() && !at.x; ++i) for (float o = -55; o <= 55 && !at.x; o += 5) {
            const Station& t = stationAt(i);
            if (!t.stops()) continue;
            const LineLook& l = lineOf(t.line);
            const Vec3 p = l.ns ? Vec3(l.o.x, 0, t.mid + o) : Vec3(t.mid + o, 0, l.o.z);
            float d_ = 1e9f;
            for (const Stair& q : allStairs()) d_ = std::min(d_, lengthXZ(q.mouth - p));
            if (d_ > 34 && std::fabs(o) < t.half) at = p;
        }
        CHECK(at.x != 0, "no platform is away from every stair");
        for (int where = 0; where < 2; ++where) {
            f.player = where ? allStairs()[0].mouth + Vec3(4, 0, 0) : at;
            f.eye = f.player + Vec3(0, 1.7f, 0);
            for (int k = 0; k < 150; ++k) { f.seconds += f.dt; u.update(f); std::this_thread::sleep_for(std::chrono::milliseconds(10)); }
            std::printf("in the street %s a stair: %d people below\n", where ? "beside" : "away from", (int)u.people().size());
            CHECK((where != 0) == !u.people().empty(), "%d people, place %d", (int)u.people().size(), where);
        }
    }
    std::printf(failed ? "FAILED %d of %d\n" : "all %d*%d ok\n", failed ? failed : 1, checks);
    return failed != 0;
}
