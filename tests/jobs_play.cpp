// =============================================================================
//  jobs_play.cpp - can the work in the city be done, and is it worth doing?
//
//  Every kind is taken from start to finish by a player who does what the screen
//  says: drives a cab's pace down the lanes and stops at the lights, walks the
//  pavements and waits at the kerb. Over many seeds and all ten levels: nothing
//  that cannot be finished in time, nothing that is finished by standing about, a
//  dollar a minute much the same whatever one does. Then every way of failing, the
//  odds at the table, the career and its text, whole and torn.
//
//  Build (build_ny\t.bat, all on one line):
//    t.bat jobs_play.cpp src\game\Jobs*.cpp src\game\CityMap.cpp src\game\CityFleet.cpp src\game\LaneRider.cpp
//      src\world\NyParts.cpp and every src\world\Ny*.cpp without "Render" in its name
//      src\world\NewYork.cpp src\world\StandTops.cpp src\world\Highway.cpp src\world\Roads.cpp
//      src\world\Ground.cpp src\world\Water.cpp src\world\Sidewalks.cpp
// =============================================================================
#include "../src/game/CityFleet.h"
#include "../src/game/CityMap.h"
#include "../src/game/Jobs.h"
#include "../src/world/NyParts.h"
#include "../src/world/Roads.h"
#include "../src/world/Sidewalks.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <deque>
#include <functional>
using namespace pm;

static int g_failed = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-66s %.3f\n", ok ? "ok  " : "FAIL", what, got);
    g_failed += !ok;
}

static RoadNet g_net;
static NewYork g_city;
static NyDetail g_parts;
static CityMap g_map;
static CityFleet g_fleet;
static WalkNet g_walk;
static JobWorld g_world;
static unsigned g_seen = 0;                       // every JobFail met

// ============================== the scripted player ==============================
// Knows what the state says and, where a person would use their eyes, the offer.
struct Player {
    Job* job = nullptr;
    JobCenter* center = nullptr;                  // instead of a job by itself
    std::function<void(Player&)> twist;           // what goes wrong, just before the frame is told
    JobFeed f;
    float pace = 3.0f;                            // on foot
    float hurry = 0.95f;
    LaneRider car;
    bool  driving = false, racing = false;
    Vec3  goal = Vec3(1e9f, 0, 0);
    std::vector<WalkStep> legs;
    size_t leg = 0;
    float kerb = 0.0f;
    JobRand rng{ 5 };
    float throwWait = 0.0f, think = 0.0f;
    int   rounds = 0;
    // a racer's own idea of the road
    std::vector<RoutePoint> line;
    size_t at = 0;
    float v = 0.0f;

    void sit(const Vec3& p) {
        car.cfg.hurry = hurry;
        car.place(g_net, p);
        driving = true;
        f.vehicle = JobVehicle::Car;
        f.pos = car.pos(); f.yaw = car.yaw();
    }
    void stand(const Vec3& p) { driving = false; f.vehicle = JobVehicle::Foot; f.pos = p; }

    void walkTo(const Vec3& to, float speed) {
        const float dt = f.dt;
        if (lengthXZ(to - goal) > 0.5f) {
            goal = to;
            legs.clear();
            leg = 0;
            if (to.x > 735.0f || lengthXZ(to - f.pos) < 14.0f) legs.push_back({ to, -1 });
            else if (g_walk.route(f.pos, to, legs)) legs.push_back({ to, -1 });
            else legs.push_back({ to, -1 });
        }
        f.speed = 0.0f;
        if (leg >= legs.size()) return;
        const WalkStep& s = legs[leg];
        // Wait for the traffic to be held before stepping off the kerb.
        if (s.crossing >= 0 && kerb < 25.0f && lengthXZ(f.pos - g_walk.crossing(s.crossing).mid) > g_walk.crossing(s.crossing).halfRoad) {
            const Crossing& c = g_walk.crossing(s.crossing);
            if (c.signalled && g_net.light(c.node, c.link) == Light::Green && lengthXZ(f.pos - c.mid) < 0.5f * c.length + 1.5f) { kerb += dt; return; }
        }
        const Vec3 d(s.pos.x - f.pos.x, 0, s.pos.z - f.pos.z);
        const float len = lengthXZ(d), step = speed * dt;
        if (len <= step) { f.pos = Vec3(s.pos.x, 0, s.pos.z); ++leg; kerb = 0.0f; }
        else { f.pos = f.pos + d * (step / len); f.yaw = std::atan2(d.x, d.z); f.speed = speed; }
    }
    void driveTo(const Vec3& to) {
        if (lengthXZ(to - f.pos) < 2.5f && f.speed < 0.2f) { f.speed = 0.0f; return; }      // there already
        if (lengthXZ(to - goal) > 0.5f) { goal = to; car.go(g_map, to); }
        car.update(f.dt);
        f.pos = car.pos(); f.yaw = car.yaw(); f.speed = car.speed();
    }
    // Nobody waits at a light in a race: down the line, braking for the bends.
    void race() {
        if (line.empty()) {
            JobSpot from = offer().stops[0];
            for (size_t i = 1; i < offer().stops.size(); ++i) {
                const JobWorld::Trip t = g_world.drive(from, offer().stops[i]);
                for (const RoutePoint& p : g_map.driveLine(t.ways, t.s0, t.s1)) if (line.empty() || length(p.p - line.back().p) > 0.5f) line.push_back(p);
                from = offer().stops[i];
            }
        }
        if (at + 1 >= line.size()) { f.speed = 0.0f; return; }
        float want = line[at].speed * hurry * 1.15f, run = 0.0f;
        for (size_t i = at + 1; i + 1 < line.size() && run < 60.0f; ++i) {
            const Vec3 a = line[i].p - line[i - 1].p, b = line[i + 1].p - line[i].p;
            run += lengthXZ(a);
            const float bend = std::fabs(std::atan2(a.x * b.z - a.z * b.x, a.x * b.x + a.z * b.z));
            if (bend > 0.15f) want = std::min(want, std::sqrt(sq(bend > 0.5f ? 6.5f : 9.0f) + 2.0f * 4.0f * std::max(run - 3.0f, 0.0f)));
        }
        v += clampf(want - v, -7.0f * f.dt, 3.0f * f.dt);
        float step = v * f.dt;
        while (step > 0.0f && at + 1 < line.size()) {
            const Vec3 d = line[at + 1].p - f.pos;
            const float len = length(d);
            if (len <= step) { f.pos = line[++at].p; step -= len; }
            else { f.pos = f.pos + d * (step / len); f.yaw = std::atan2(d.x, d.z); step = 0.0f; }
        }
        f.speed = v;
    }

    const JobState& state() const { return center ? center->state() : job->state(); }
    const JobOffer& offer() const { return center ? *center->offer() : job->offer(); }
    // One frame of doing as one is told.
    void frame() {
        const JobState& s = state();
        const JobOffer& o = offer();
        f.use = f.next = false;
        f.choice = -1;
        f.crashes = 0; f.crashHard = 0.0f;
        const bool foot = !driving;
        const bool run = s.objective.rfind("Wait for the timetable", 0) != 0 && s.objective.rfind("Doors open", 0) != 0;
        switch (o.kind) {
        case JobKind::Race: case JobKind::TimeTrial:
            if (s.objective.rfind("Get to", 0) == 0 || s.step == 0 && s.timeLeft < 0.0f) { f.speed = 0.0f; break; }
            if (o.kind == JobKind::Race) race(); else driveTo(s.target);
            break;
        case JobKind::Cab: case JobKind::Tow: case JobKind::Bus:
            if (s.hasTarget && run && s.objective != "Let the passenger out") driveTo(s.target); else f.speed = 0.0f;
            break;
        case JobKind::Parcels: case JobKind::Photo: {
            if (o.kind == JobKind::Photo && o.variant == 1) { walkTo(s.target, pace); break; }
            if (!foot) {
                const bool near_ = lengthXZ(f.pos - s.target) < 12.0f;
                if (s.targetDriving && !(o.kind == JobKind::Photo && near_ && f.speed < 0.2f && s.step >= 0 && s.timeLeft > 0.0f)) driveTo(s.target);
                else if (f.speed > 0.3f) driveTo(goal);
                else { driving = false; f.vehicle = JobVehicle::Foot; think = 1.5f; }
            } else if (think > 0.0f) { think -= f.dt; f.speed = 0.0f; }
            else if (o.kind == JobKind::Parcels ? s.targetDriving || s.objective == "Back to the van" : lengthXZ(s.target - f.pos) > 40.0f) {
                walkTo(car.pos(), 1.6f);
                if (lengthXZ(f.pos - car.pos()) < 1.5f) { driving = true; f.vehicle = JobVehicle::Car; f.pos = car.pos(); goal = Vec3(1e9f, 0, 0); }
            } else walkTo(s.target, 1.6f);
            break;
        }
        case JobKind::Guide: if (s.objective.rfind("Lead", 0) == 0 || s.objective.rfind("Meet", 0) == 0) walkTo(s.target, 1.45f); else f.speed = 0.0f; break;
        case JobKind::Finds: walkTo(o.stops[0].walk, pace); break;
        default: if (s.hasTarget) walkTo(s.target, o.kind == JobKind::Papers ? 2.2f : pace);
        }
        // Eyes and hands.
        f.look = f.yaw;
        if (o.kind == JobKind::Papers) {
            throwWait -= f.dt;
            for (const JobSpot& h : o.stops)
                if (s.timeLeft >= 0.0f && throwWait <= 0.0f && lengthXZ(s.target - h.walk) < 0.1f && lengthXZ(f.pos - h.walk) < 3.0f) {
                    f.look = std::atan2(h.look.x - f.pos.x, h.look.z - f.pos.z) + rng.in(-0.45f, 0.45f);
                    f.use = true;
                    throwWait = 0.7f;
                }
        }
        if (o.kind == JobKind::Photo || o.kind == JobKind::Guide)
            for (const JobSpot& h : o.stops)
                if (!driving && lengthXZ(f.pos - h.walk) < (o.kind == JobKind::Guide ? 7.5f : 1.0f)) {
                    const Vec3 d = h.look - (f.pos + Vec3(0, 1.65f, 0));
                    f.look = std::atan2(d.x, d.z) + rng.in(-0.08f, 0.08f);
                    f.pitch = std::atan2(d.y, lengthXZ(d));
                    throwWait -= f.dt;
                    if (o.kind == JobKind::Photo && s.objective.rfind("Take the", 0) == 0 && throwWait < -2.0f) { f.use = true; throwWait = 0.0f; }
                }
        if (!s.question.empty()) { think += f.dt; if (think > 3.0f) { f.choice = rng.dice(3); think = 0.0f; } }
        if (s.table.live) {
            think += f.dt;
            if (think > 2.0f) {
                think = 0.0f;
                if (++rounds > 3 && s.table.mayStop) f.next = true;
                else { f.choice = rng.dice(s.table.dice ? 3 : 2); if (s.table.chance[f.choice] <= 0.0f) f.choice = 1 - f.choice % 2; }
            }
        }
        g_net.updateSignals(f.dt);
        if (twist) twist(*this);
        if (center) center->update(f); else job->update(f);
    }
};

static bool wheels(const JobOffer& o) {
    return o.kind == JobKind::Cab || o.kind == JobKind::Parcels || o.kind == JobKind::Bus || o.kind == JobKind::Tow || o.kind == JobKind::Race ||
           o.kind == JobKind::TimeTrial || (o.kind == JobKind::Photo && o.variant == 0);
}
// Where the player is when the job is taken: at its first address, which is where
// its clock starts, so that a walk across the whole city beforehand is not counted.
static std::unique_ptr<Job> begin(const JobOffer& o, Player& p) {
    std::unique_ptr<Job> job = Job::make(o.kind);
    p.job = job.get();
    p.f.dt = 1.0f / 15.0f;
    p.f.money = 500;
    p.f.hour = o.anyHour() ? 13.0f : std::fmod(o.hour0 + 1.0f, 24.0f);
    p.rng = JobRand(o.seed);
    if (wheels(o)) p.sit(o.stops[0].at); else p.stand(o.kind == JobKind::Finds ? o.stops[0].look : o.stops[0].walk);
    job->start(g_world, o, p.f);
    return job;
}
static void play(Player& p, float most = 4000.0f) {
    for (float t = 0.0f; t < most && p.state().running(); t += p.f.dt) p.frame();
}
static void saw(const Job& j) { g_seen |= 1u << (int)j.state().why; }

// ================================== the places ===================================
// The whole district as squares half a metre wide, those a body cannot stand in
// marked, and a flood from one point of one street over all the rest.
static std::vector<uint8_t> g_open;
static constexpr float kX0 = -640.0f, kZ0 = -1010.0f, kSq = 0.5f;
static constexpr int   kW = 2812, kH = 4040;
static int square(const Vec3& p) {
    const int x = (int)((p.x - kX0) / kSq), z = (int)((p.z - kZ0) / kSq);
    return x < 0 || z < 0 || x >= kW || z >= kH ? -1 : z * kW + x;
}
static void flood() {
    g_open.assign((size_t)kW * kH, 1);
    auto shut = [&](float x0, float z0, float x1, float z1) {
        const int a = std::max((int)std::ceil((x0 - kX0) / kSq - 0.5f), 0), b = std::min((int)std::floor((x1 - kX0) / kSq - 0.5f), kW - 1);
        const int c = std::max((int)std::ceil((z0 - kZ0) / kSq - 0.5f), 0), d = std::min((int)std::floor((z1 - kZ0) / kSq - 0.5f), kH - 1);
        for (int z = c; z <= d; ++z) for (int x = a; x <= b; ++x) g_open[(size_t)z * kW + (size_t)x] = 0;
    };
    std::vector<NewYork::Solid> all;
    g_city.solidsNear(Vec3(0, 0, 0), 1e5f, all);
    const float r = 0.27f;
    for (const NewYork::Solid& s : all)
        if (s.center.y - s.half.y < 1.8f && s.center.y + s.half.y > 0.46f)
            shut(s.center.x - s.half.x - r, s.center.z - s.half.z - r, s.center.x + s.half.x + r, s.center.z + s.half.z + r);
    for (const NyRect& c : g_city.cuts()) shut(c.x0 - r, c.z0 - r, c.x1 + r, c.z1 + r);
    std::vector<int> todo{ square(Vec3(-60, 0, -100)) };
    g_open[(size_t)todo[0]] = 2;
    while (!todo.empty()) {
        const int i = todo.back();
        todo.pop_back();
        const int x = i % kW, z = i / kW;
        const int n[4] = { x > 0 ? i - 1 : -1, x + 1 < kW ? i + 1 : -1, z > 0 ? i - kW : -1, z + 1 < kH ? i + kW : -1 };
        for (int k : n) if (k >= 0 && g_open[(size_t)k] == 1) { g_open[(size_t)k] = 2; todo.push_back(k); }
    }
}
static bool reached(const Vec3& p) {
    const int i = square(p);
    if (i < 0) return false;
    for (int d : { 0, 1, -1, kW, -kW }) if (i + d >= 0 && i + d < kW * kH && g_open[(size_t)(i + d)] == 2) return true;
    return false;
}
static bool indoors(const Vec3& p) {
    for (const NyBlock& b : g_city.blocks()) {
        if (b.away(p) > 1.0f) continue;
        for (const CityFacade& f : b.facades)
            if (!f.upper && std::fabs(p.x - f.center.x) < f.half.x && std::fabs(p.z - f.center.z) < f.half.z) return true;
    }
    for (const NyRoom& r : g_parts.rooms)
        if (p.x > r.lo.x && p.x < r.hi.x && p.z > r.lo.z && p.z < r.hi.z && r.lo.y < 1.5f && r.hi.y > 0.5f) return true;
    return false;
}
static void places() {
    std::printf("[places]\n");
    flood();
    int bad = 0, in = 0, road = 0, lane = 0;
    auto look = [&](const std::vector<JobSpot>& all, bool kerb) {
        for (const JobSpot& s : all) {
            bad += !reached(s.walk);
            in += indoors(s.walk);
            Vec3 out;
            road += g_walk.roadwayDepth(s.walk, out) > 0.0f;
            if (!kerb) continue;
            const int li = g_net.nearestLink(s.at, 0.1f);
            lane += li < 0 || g_net.link(li).fast() || lengthXZ(s.at - s.walk) > 7.0f;
        }
    };
    look(g_world.spots(), true);
    look(g_world.named(), true);
    look(g_world.quays(), false);
    look(g_world.finds(), false);
    check(g_world.spots().size() > 800, "addresses on the streets", (double)g_world.spots().size());
    for (const JobWorld::Home& h : g_world.homes()) { bad += !reached(h.walk); in += indoors(h.walk); }
    int views = 0, hidden = 0;
    for (const JobWorld::Sight& s : g_world.sights())
        for (const JobSpot& v : s.views) { ++views; bad += !reached(v.walk); hidden += lengthXZ(v.walk - s.at) > 950.0f; }
    check(bad == 0, "everywhere can be walked to from one street, places not", bad);
    check(in == 0, "none inside a building", in);
    check(road == 0, "none in the roadway", road);
    check(lane == 0, "every kerb is a street lane beside its pavement", lane);
    check(views > 60 && hidden == 0, "viewpoints", views);
    check((int)g_world.finds().size() >= 30, "hidden things", (double)g_world.finds().size());
    float close = 1e9f;
    int quarter[4] = {};
    for (size_t i = 0; i < g_world.finds().size(); ++i) {
        const Vec3 a = g_world.finds()[i].walk;
        ++quarter[(a.x > 60.0f) + 2 * (a.z > 0.0f)];
        for (size_t k = 0; k < i; ++k) close = std::min(close, lengthXZ(a - g_world.finds()[k].walk));
    }
    check(close > 90.0f, "no two hidden things closer than, m", close);
    check(*std::min_element(quarter, quarter + 4) >= 5, "in each quarter of the district at least", *std::min_element(quarter, quarter + 4));
    check(g_world.lines().size() == 3, "bus lines", (double)g_world.lines().size());
}

// ================================== all the work ==================================
static void work() {
    std::printf("[every kind, by an ordinary hand]\n");
    std::printf("      %-16s %5s %7s %7s %13s %8s %8s %6s\n", "", "jobs", "min", "km", "of the time", "$/min", "quality", "$");
    float low = 1e9f, high = 0.0f, tight = 0.0f, loose = 1e9f;
    int offers = 0, undone = 0, lost = 0, broke = 0, same = 0;
    for (int k = 0; k < kJobKinds; ++k) {
        const JobKind kind = (JobKind)k;
        const int n = kind == JobKind::Cards ? 60 : 40;
        double seconds = 0, dollars = 0, km = 0, quality = 0;
        float most = 0.0f, least = 1e9f;
        int done = 0;
        for (int i = 0; i < n; ++i) {
            JobOffer o, again;
            const uint32_t seed = 1000u + (uint32_t)i * 37u;
            if (!makeJobOffer(g_world, kind, 1 + i % jobtune::kLevels, seed, 0, o)) { ++undone; std::printf("      no offer: %s seed %u\n", jobName(kind), seed); continue; }
            ++offers;
            makeJobOffer(g_world, kind, 1 + i % jobtune::kLevels, seed, 0, again);
            same += again.title == o.title && again.pay == o.pay && again.stops.size() == o.stops.size() && lengthXZ(again.stops.back().at - o.stops.back().at) < 0.01f;
            Player p;
            const std::unique_ptr<Job> job = begin(o, p);
            float left = 1.0f;
            for (float t = 0.0f; t < 4000.0f && job->state().running(); t += p.f.dt) {
                const JobState& s = job->state();
                if (s.timeLeft >= 0.0f && s.timeFull > 0.0f && o.limit > 0.0f) left = s.timeLeft / s.timeFull;
                p.frame();
            }
            const JobState& s = job->state();
            if (kind == JobKind::Cards) { done += s.over(); dollars += s.money; seconds += s.seconds; saw(*job); continue; }
            if (s.phase != JobPhase::Done) {
                ++lost;
                std::printf("      %s level %d seed %u: %s - %s (%s) after %.0f s, step %d of %d\n", jobName(kind), o.level, seed, o.title.c_str(),
                            jobFailText(s.why), s.objective.c_str(), s.seconds, s.step, s.steps);
                continue;
            }
            ++done;
            seconds += s.seconds; dollars += s.money; km += s.metres * 0.001; quality += s.quality;
            broke += s.money <= 0 && kind != JobKind::Race;
            if (o.limit > 0.0f) { most = std::max(most, 1.0f - left); least = std::min(least, 1.0f - left); }
        }
        const float rate = seconds > 0 ? (float)(dollars / seconds * 60.0) : 0.0f;
        std::printf("      %-16s %5d %7.1f %7.2f    %3.0f..%3.0f %% %8.1f %8.2f %6.0f\n", jobName(kind), done, seconds / 60.0 / std::max(done, 1), km / std::max(done, 1),
                    least > 1e8f ? 0.0 : 100.0 * least, 100.0 * most, rate, quality / std::max(done, 1), dollars / std::max(done, 1));
        if (kind == JobKind::Cards || kind == JobKind::Finds) continue;
        low = std::min(low, rate); high = std::max(high, rate);
        if (most > 0.0f) { tight = std::max(tight, most); loose = std::min(loose, least); }
    }
    check(undone == 0, "a seed that gives no offer", undone);
    check(same == offers, "the same seed writes the same offer, share", (double)same / std::max(offers, 1));
    check(lost == 0, "jobs an ordinary hand could not finish", lost);
    check(tight < 0.97f, "the hardest took this share of its time", tight);
    check(loose > 0.35f, "the easiest took this share of its time", loose);
    check(broke == 0, "finished work that paid nothing", broke);
    check(low >= jobtune::kBandLow, "the worst paid kind, dollars a minute", low);
    check(high <= jobtune::kBandHigh, "the best paid kind, dollars a minute", high);
}

// ============================== every way of failing ==============================
static bool offerLike(JobKind k, int level, const std::function<bool(const JobOffer&)>& like, JobOffer& o) {
    for (uint32_t seed = 1; seed < 400; ++seed) if (makeJobOffer(g_world, k, level, seed * 131u, 0, o) && like(o)) return true;
    return false;
}
static void fails(JobKind k, int variant, JobFail want, const char* how, const std::function<void(Player&)>& twist, float hurry = 0.95f) {
    JobOffer o;
    const bool have = offerLike(k, 3, [&](const JobOffer& c) { return variant < 0 || c.variant == variant; }, o);
    if (!have) { check(false, how, -1.0); return; }
    Player p;
    p.hurry = hurry;
    const std::unique_ptr<Job> job = begin(o, p);
    p.twist = twist;
    play(p);
    const JobState& s = job->state();
    saw(*job);
    const bool ok = s.phase == JobPhase::Failed && s.why == want && s.money <= (want == JobFail::WalkedOut ? 200 : 0) && s.reputation <= 0 && !s.hasTarget && s.props.empty();
    if (!ok) std::printf("      got: %s, step %d, %s, $%d\n", jobFailText(s.why), s.step, s.objective.c_str(), s.money);
    check(ok, (std::string(jobName(k)) + ": " + how).c_str(), s.seconds);
}
static void hit(Player& p, float every, float hard) {
    const int now = (int)(p.state().seconds / every), then = (int)((p.state().seconds + p.f.dt) / every);
    if (now != then) { p.f.crashes = 1; p.f.crashHard = hard; }
}
static void failures() {
    std::printf("[every way of failing, after s]\n");
    auto idle = [](Player& p) { if (p.state().timeLeft >= 0.0f) { p.f.pos = p.state().target + Vec3(60, 0, 60); p.f.speed = 0.0f; p.f.use = false; } };
    fails(JobKind::Courier, 0, JobFail::TimeUp, "stood about with the letter", idle);
    fails(JobKind::Harbour, 2, JobFail::TimeUp, "missed the ferry", idle);
    fails(JobKind::Papers, -1, JobFail::TimeUp, "went for a walk with the papers", idle);
    fails(JobKind::Tow, 0, JobFail::TimeUp, "never hooked it up", [](Player& p) { if (p.state().timeLeft >= 0.0f) p.f.pos.x += 90.0f; });
    fails(JobKind::Bus, -1, JobFail::TimeUp, "far behind the timetable", [](Player& p) { if (p.state().step > 0) { p.f.pos.x += 60.0f; } });
    fails(JobKind::TimeTrial, -1, JobFail::TimeUp, "parked on the line", [n = 0](Player& p) mutable { if (p.state().timeLeft >= 0.0f) { p.f.speed = 0.0f; p.f.pos = p.offer().stops[0].at; } (void)n; });
    fails(JobKind::Cab, -1, JobFail::WalkedOut, "hit something every other second", [](Player& p) { hit(p, 2.0f, 8.0f); });
    fails(JobKind::Bus, -1, JobFail::WalkedOut, "a bus that hits everything", [](Player& p) { hit(p, 3.0f, 7.0f); });
    fails(JobKind::Parcels, -1, JobFail::Damaged, "everything broken in the back", [](Player& p) { hit(p, 4.0f, 9.0f); });
    fails(JobKind::Tow, 2, JobFail::Damaged, "towed through every wall", [](Player& p) { hit(p, 3.0f, 9.0f); });
    fails(JobKind::Courier, 3, JobFail::Damaged, "fell with the fragile thing", [](Player& p) { hit(p, 5.0f, 4.0f); });
    fails(JobKind::Courier, 0, JobFail::WrongVehicle, "took the letter by car", [](Player& p) { if (p.state().timeLeft >= 0.0f) { p.f.vehicle = JobVehicle::Car; p.f.speed = 12.0f; } });
    fails(JobKind::Harbour, 0, JobFail::WrongVehicle, "took the messages by car", [](Player& p) { if (p.state().timeLeft >= 0.0f) { p.f.vehicle = JobVehicle::Van; p.f.speed = 9.0f; } });
    fails(JobKind::TimeTrial, -1, JobFail::LeftRoute, "turned off into the town", [](Player& p) { if (p.state().timeLeft >= 0.0f) p.f.pos = p.offer().stops[0].at + Vec3(150, 0, 0); });
    fails(JobKind::Bus, -1, JobFail::MissedStops, "drove past the stops", [](Player& p) { p.f.next = p.state().step > 0; });
    fails(JobKind::Race, -1, JobFail::Beaten, "stood at the start", [](Player& p) { if (p.state().timeLeft >= 0.0f) { p.f.pos = p.offer().stops[0].at; p.f.speed = 0.0f; } });
    fails(JobKind::Harbour, 1, JobFail::Dropped, "ran with the crate", [](Player& p) { if (p.state().aboard) p.f.speed = 6.2f; });
    fails(JobKind::Tow, 1, JobFail::Dropped, "swung it round the corners", [](Player& p) { if (p.state().step == 1 && p.f.speed > 4.0f) p.f.speed = 34.0f; });
    fails(JobKind::Photo, 0, JobFail::NoFilm, "photographed the pavement", [](Player& p) { p.f.look += 2.5f; });
    fails(JobKind::Papers, -1, JobFail::NoPapers, "threw them all into the road", [](Player& p) { p.f.look += PI; });
    fails(JobKind::Guide, -1, JobFail::LostGroup, "ran ahead of the group", [](Player& p) { if (p.state().aboard) { p.f.pos.x += 90.0f; } });
    fails(JobKind::Cards, 0, JobFail::LostStake, "never left the table", [](Player& p) {
        p.f.next = false;
        const float* q = p.state().table.chance;             // the unlikelier answer, as long as there is one
        if (p.state().table.live) p.f.choice = q[1] <= 0.0f || (q[0] > 0.0f && q[0] < q[1]) ? 0 : 1; });
    {
        // The light goes while one is on the way.
        JobOffer o;
        const bool have = offerLike(JobKind::Photo, 2, [](const JobOffer& c) { return !c.anyHour(); }, o);
        Player p;
        const std::unique_ptr<Job> job = begin(o, p);
        p.twist = [](Player& q) { q.f.hour = std::fmod(q.f.hour + q.f.dt * 0.05f, 24.0f); q.f.use = false; };
        play(p);
        saw(*job);
        check(have && job->state().why == JobFail::LightGone, "Photographer: the light went", job->state().seconds);
    }
}

// Abandoned, killed and arrested in the middle of every kind; then a clean start.
static void everyKind() {
    std::printf("[given up, killed, arrested]\n");
    int wrong = 0, dirty = 0, jumps = 0;
    for (int k = 0; k < kJobKinds; ++k)
        for (int how = 0; how < 3; ++how)
            for (float when : { 0.5f, 25.0f }) {
                JobOffer o;
                if (!makeJobOffer(g_world, (JobKind)k, 2, 77u + (uint32_t)how, 0, o)) { ++wrong; continue; }
                Player p;
                const std::unique_ptr<Job> job = begin(o, p);
                for (float t = 0.0f; t < when && job->state().running(); t += p.f.dt) p.frame();
                if (!job->state().running()) continue;                 // a find or a card game is soon over
                if (how == 0) job->abandon();
                else { if (how == 1) p.f.health = 0.0f; else p.f.arrested = true; job->update(p.f); }
                saw(*job);
                const JobState& s = job->state();
                const JobFail want = how == 0 ? JobFail::Abandoned : how == 1 ? JobFail::Died : JobFail::Arrested;
                wrong += s.why != want || s.phase != JobPhase::Failed;
                dirty += s.hasTarget || !s.props.empty() || s.timeLeft >= 0.0f || s.table.live || !s.question.empty();
                const float then = s.seconds;
                p.f.health = 100.0f; p.f.arrested = false;
                job->update(p.f);
                dirty += s.seconds != then;
            }
    // Nothing a broken frame says may upset a job: a stopped clock, a jump across the city.
    for (int k = 0; k < kJobKinds; ++k) {
        JobOffer o;
        if (!makeJobOffer(g_world, (JobKind)k, 4, 5u, 0, o)) continue;
        Player p;
        const std::unique_ptr<Job> job = begin(o, p);
        JobRand r(9u + (uint32_t)k);
        for (int i = 0; i < 4000 && job->state().running(); ++i) {
            JobFeed f = p.f;
            f.dt = i % 7 ? r.in(0.0f, 0.2f) : 0.0f;
            f.pos = r.dice(3) ? g_world.spots()[(size_t)r.dice((int)g_world.spots().size())].at : o.stops[(size_t)r.dice((int)o.stops.size())].walk;
            f.speed = r.in(-5.0f, 60.0f); f.yaw = r.in(-20.0f, 20.0f); f.look = r.in(-9.0f, 9.0f); f.pitch = r.in(-1.5f, 1.5f);
            f.vehicle = (JobVehicle)r.dice(6); f.crashes = r.dice(9) == 0; f.crashHard = r.in(0.0f, 30.0f);
            f.hour = r.in(0.0f, 24.0f); f.rain = r.unit(); f.use = r.dice(2) == 0; f.next = r.dice(6) == 0; f.choice = r.dice(5) - 1;
            job->update(f);
            const JobState& s = job->state();
            jumps += !std::isfinite(s.progress) || s.progress < -0.001f || s.progress > 1.001f || !std::isfinite(s.hold) || !std::isfinite(s.target.x + s.target.z) || s.earned > 100000 || s.earned < -1000;
        }
    }
    check(wrong == 0, "ended as they should, others", wrong);
    check(dirty == 0, "left something behind", dirty);
    check(jumps == 0, "nonsense in, nonsense out", jumps);
    unsigned missing = 0;
    for (int i = 1; i < (int)JobFail::Count; ++i) if (!(g_seen >> i & 1u)) { ++missing; std::printf("      never seen: %s\n", jobFailText((JobFail)i)); }
    check(missing == 0, "ways of failing never met", missing);
}

// ================================== the table =====================================
static void odds() {
    std::printf("[the odds]\n");
    JobRand r(4711);
    // Whatever one plays, a dollar put down brings a dollar back.
    for (int way = 0; way < 3; ++way) {
        double back = 0.0, told = 0.0, won = 0.0;
        const int n = 600000;
        for (int i = 0; i < n; ++i) {
            jobcards::Deck d;
            d.shuffle(r);
            const int skip = r.dice(40);
            for (int k = 0; k < skip; ++k) d.draw();
            const int shown = d.draw();
            float hi, lo, same;
            jobcards::highLowChances(d, shown, hi, lo, same);
            bool up = way == 0 ? hi >= lo : way == 1 ? hi < lo : r.dice(2) == 0;
            if ((up ? hi : lo) <= 0.0f) up = !up;
            const int a = jobcards::rank(shown), b = jobcards::rank(d.draw());
            const bool win = up ? b > a : b < a;
            told += up ? hi : lo;
            won += win;
            back += a == b ? 1.0 : win ? jobcards::highLowPays(up ? hi : lo, same) : 0.0;
        }
        static const char* const kWay[3] = { "cards, the likelier answer: back for each dollar", "cards, the unlikelier answer", "cards, any answer" };
        check(std::fabs(back / n - 1.0) < (way == 1 ? 0.03 : 0.012), kWay[way], back / n);
        if (way == 0) check(std::fabs(told - won) / n < 0.004, "the chance shown is the chance there is, off by", std::fabs(told - won) / n);
    }
    for (int a = 0; a < 3; ++a) {
        int ways = 0;
        for (int x = 1; x <= 6; ++x) for (int y = 1; y <= 6; ++y) ways += a == 0 ? x + y < 7 : a == 1 ? x + y == 7 : x + y > 7;
        const float chance = jobcards::diceChance(a);
        check(std::fabs(chance - (float)ways / 36.0f) < 1e-5f && std::fabs(chance * jobcards::dicePays(a) - 1.0f) < 1e-4f, "dice: counted chance, fair pay", chance);
    }
    {
        // Getting up from the table in the middle of a game does not bring the stake back.
        JobOffer o;
        offerLike(JobKind::Cards, 2, [](const JobOffer&) { return true; }, o);
        Player p;
        const std::unique_ptr<Job> job = begin(o, p);
        for (int i = 0; i < 100 && !job->state().table.live; ++i) p.frame();
        job->abandon();
        check(job->state().money == -o.stake, "given up at the table: the stake stays there, $", job->state().money);
    }
    // The same at the table itself: one answer, then leave.
    for (int variant = 0; variant < 2; ++variant) {
        JobOffer o;
        offerLike(JobKind::Cards, 1, [&](const JobOffer& c) { return c.variant == variant; }, o);
        double sum = 0.0;
        const int n = 60000;
        int stuck = 0;
        for (int i = 0; i < n; ++i) {
            o.seed = r.next();
            const std::unique_ptr<Job> job = Job::make(JobKind::Cards);
            JobFeed f;
            f.dt = 0.6f;
            f.pos = o.stops[0].walk;
            f.money = 1000;
            job->start(g_world, o, f);
            for (int k = 0; k < 40 && job->state().running(); ++k) {
                const JobTable& t = job->state().table;
                f.next = t.mayStop;
                f.choice = t.live && !t.mayStop ? r.dice(variant ? 3 : 2) : -1;
                if (f.choice >= 0 && t.chance[f.choice] <= 0.0f) f.choice = 1 - f.choice;
                job->update(f);
            }
            stuck += job->state().running();
            sum += job->state().money;
        }
        // Whole dollars are paid out, so a little stays on the table.
        const double share = sum / n / o.stake;
        check(std::fabs(share) < 0.06 && stuck == 0, variant ? "dice game: kept by the house, of a stake" : "card game: kept by the house, of a stake", -share);
    }
}

// ================================== the career ====================================
static bool sane(const JobCareer& c) {
    bool ok = c.day >= 1 && c.reputation >= 0 && c.foundCount() <= jobtune::kFindCount && c.routes.size() <= 200;
    for (const JobRecord& r : c.record)
        ok = ok && r.level() >= 1 && r.level() <= jobtune::kLevels && r.toNext() >= 0.0f && r.toNext() <= 1.0f && r.done >= 0 && r.failed >= 0 && r.bestQuality >= 0.0f &&
             r.bestQuality <= 1.0f && std::isfinite(r.seconds) && std::isfinite(r.metres);
    return ok;
}
static void career() {
    std::printf("[the career and its text]\n");
    JobCareer c;
    JobRand r(3);
    int ups = 0;
    for (int i = 0; i < 700; ++i) {
        JobOffer o;
        o.kind = (JobKind)r.dice(kJobKinds);
        o.slot = r.dice(3);
        o.variant = o.kind == JobKind::Finds ? r.dice(jobtune::kFindCount) : 0;
        o.route = o.kind == JobKind::Race ? r.dice(8) : o.kind == JobKind::TimeTrial ? 100 + r.dice(4) : -1;
        JobState s;
        s.phase = r.dice(5) ? JobPhase::Done : JobPhase::Failed;
        s.why = s.phase == JobPhase::Done ? JobFail::None : r.dice(2) ? JobFail::Abandoned : JobFail::TimeUp;
        s.quality = s.phase == JobPhase::Done ? r.unit() : 0.0f;
        s.money = r.dice(200) - 10;
        s.reputation = s.phase == JobPhase::Done ? 4 : -4;
        s.seconds = r.in(20.0f, 900.0f); s.metres = r.in(0.0f, 5000.0f); s.record = r.in(60.0f, 400.0f);
        ups += c.book(o, s);
        if (i % 60 == 59) c.newDay(c.day + 1);
    }
    c.hands = 41;
    const std::string text = c.save();
    std::string error;
    JobCareer b;
    const bool ok = b.load(text, error) && b.save() == text;
    check(ok, "saved, loaded and saved again: the same, bytes", (double)text.size());
    check(ups > 8 && sane(c), "levels gained", ups);
    bool same = b.reputation == c.reputation && b.found == c.found && b.day == c.day && b.routes.size() == c.routes.size();
    for (int k = 0; k < kJobKinds; ++k) same = same && b.record[k].xp == c.record[k].xp && b.record[k].earned == c.record[k].earned && b.used[k][1] == c.used[k][1];
    check(same, "nothing lost on the way, reputation", b.reputation);

    int bad = 0, taken = 0, touched = 0;
    for (size_t n = 0; n <= text.size(); ++n) {
        JobCareer d;
        const std::string before = d.save();
        const bool in = d.load(text.substr(0, n), error);
        bad += !sane(d);
        touched += !in && d.save() != before;
        taken += in;
    }
    check(bad == 0 && touched == 0, "cut short anywhere, still a career; loaded", taken);
    bad = touched = 0;
    for (int i = 0; i < 20000; ++i) {
        std::string t = text;
        const int cuts = 1 + r.dice(12);
        for (int k = 0; k < cuts; ++k) {
            const size_t at = (size_t)r.dice((int)t.size());
            switch (r.dice(4)) {
            case 0: t[at] = (char)r.dice(256); break;
            case 1: t.erase(at, (size_t)r.dice(40)); break;
            case 2: t.insert(at, t.substr((size_t)r.dice((int)t.size()), 30)); break;
            default: t.insert(at, r.dice(2) ? "99999999999999999999" : r.dice(2) ? "nan -inf 1e999" : "-5"); break;
            }
            if (t.empty()) t = "x";
        }
        JobCareer d;
        d.reputation = 7;
        const std::string before = d.save();
        const bool in = d.load(t, error);
        bad += !sane(d);
        touched += !in && (d.save() != before || error.empty());
    }
    check(bad == 0 && touched == 0, "torn 20000 ways: insane careers", bad);
    JobCareer d;
    d.reputation = 12;
    const bool newer = d.load("person-jobs 2\nreputation 99\n", error), junk = d.load(std::string("\0\xff\xfe junk", 8), error), none = d.load("", error);
    check(!newer && !junk && !none && d.reputation == 12, "a newer game, junk and nothing are refused", d.reputation);
    const bool odd = d.load("person-jobs 1\nzebra 4\nkind unicorn 1 2 3\nreputation 31\nend\n", error);
    check(odd && d.reputation == 31, "words it does not know are passed over", d.reputation);
}

// ============================ the object the game holds ============================
static void center() {
    std::printf("[days, offers, unlocking]\n");
    static JobCenter c;
    c.build(g_net, g_map, g_city, &g_fleet);
    JobFeed f;
    f.pos = Vec3(-60, 0, -100);
    f.hour = 12.0f;
    f.money = 300;
    c.update(f);
    int kinds[kJobKinds] = {}, open = 0;
    for (const JobOffer& o : c.offers()) ++kinds[(int)o.kind];
    int least = 9;
    for (int k = 0; k < kJobKinds; ++k) { least = std::min(least, kinds[k]); open += c.career.unlocked((JobKind)k); }
    check(least >= 1 && c.offers().size() >= 30, "offers on the first day", (double)c.offers().size());
    check(open >= 5 && open < kJobKinds, "kinds open to a newcomer", open);

    auto first = [&](JobKind k) { for (int i = 0; i < (int)c.offers().size(); ++i) if (c.offers()[(size_t)i].kind == k) return i; return -1; };
    check(c.canTake(c.offers()[(size_t)first(JobKind::Race)]) == JobRefusal::Locked, "a race is not for a newcomer", 1);
    int hours = 0;
    for (const JobOffer& o : c.offers()) if (o.kind == JobKind::Papers && c.canTake(o) == JobRefusal::WrongHour) ++hours;
    check(hours > 0, "no morning papers at noon", hours);
    f.money = 2;
    c.update(f);
    c.career.reputation = 100;
    check(c.canTake(c.offers()[(size_t)first(JobKind::Cards)]) == JobRefusal::NoMoney, "no stake, no table", 1);
    f.money = 300;
    c.update(f);

    // A day of honest work: one of each kind that is open at noon, through the center.
    int money = 0, done = 0, ended = 0, busy = 0;
    for (JobKind k : { JobKind::Cab, JobKind::Courier, JobKind::Harbour, JobKind::Tow }) {
        const int i = first(k);
        Player p;
        const JobOffer o = c.offers()[(size_t)i];
        p.center = &c;
        p.f = f;
        p.f.dt = 1.0f / 15.0f;
        if (wheels(o)) p.sit(o.stops[0].at); else p.stand(o.stops[0].walk);
        c.update(p.f);
        if (c.take(i) != JobRefusal::None) continue;
        busy += c.take(first(JobKind::Cab)) == JobRefusal::Busy;
        play(p);
        done += c.state().phase == JobPhase::Done;
        ended += c.takeEnded() && !c.takeEnded();
        money += c.takeMoney();
        for (int n = 0; n < 5; ++n) c.update(p.f);
        // The slot has something else in it now.
        done -= c.offers()[(size_t)first(k)].title == o.title && c.offers()[(size_t)first(k)].stops.back().name == o.stops.back().name;
    }
    check(done == 4 && ended == 4 && busy == 4, "worked through the center", done);
    check(money > 100 && money >= c.career.earned - 60, "and the wallet hears of it, $", money);

    // Midnight.
    const std::string was = c.offers()[(size_t)first(JobKind::Cab)].title + c.offers()[(size_t)first(JobKind::Cab)].stops[1].name;
    const int day = c.career.day;
    f.hour = 23.99f; c.update(f);
    f.hour = 0.01f;  c.update(f);
    for (int i = 0; i < 20; ++i) c.update(f);
    const std::string is = c.offers()[(size_t)first(JobKind::Cab)].title + c.offers()[(size_t)first(JobKind::Cab)].stops[1].name;
    check(c.career.day == day + 1 && was != is, "midnight brings other work, day", c.career.day);

    // Walking over all the hidden things.
    c.takeMoney();
    int notes = 0;
    const int already = c.career.foundCount();          // the courier may have walked over one
    for (const JobSpot& s : g_world.finds()) { f.pos = s.walk; f.vehicle = JobVehicle::Foot; for (int i = 0; i < 3; ++i) c.update(f); notes += !c.takeNote().empty(); }
    const int found = c.takeMoney();
    check(c.career.foundCount() == (int)g_world.finds().size() && notes == (int)g_world.finds().size() - already, "tiles found by walking over them", c.career.foundCount());
    check(found == (40 - already) * 25 + 4 * jobtune::kFindSetPay, "and what they and the four sets paid, $", found);
    f.pos = Vec3(-60, 0, -100);
    for (int i = 0; i < 20; ++i) c.update(f);
    check(first(JobKind::Finds) < 0, "with none left there is none to look for", 0);

    // The same text gives the same day.
    JobCenter d;
    d.build(g_net, g_map, g_city, &g_fleet);
    std::string error;
    const bool in = d.load(c.save(), error);
    f.dt = 0.1f;
    for (int i = 0; i < 20; ++i) { c.update(f); d.update(f); }
    bool same = in && c.offers().size() == d.offers().size();
    for (size_t i = 0; same && i < c.offers().size(); ++i) same = c.offers()[i].title == d.offers()[i].title && c.offers()[i].pay == d.offers()[i].pay;
    check(same, "a loaded game offers the same work", (double)d.offers().size());
    // A level is worth having, and costs something.
    bool more = true, less = true;
    for (int k = 0; k < kJobKinds; ++k) {
        const JobKind kind = (JobKind)k;
        if (kind == JobKind::Cards) continue;
        more = more && jobPay(kind, 10, 2000, 400) > jobPay(kind, 1, 2000, 400);
        less = less && jobLimit(kind, 10, 400) <= jobLimit(kind, 1, 400);
    }
    check(more && less, "a higher level pays more and waits less", 1);
}


int main() {
    NewYork::layRoads(g_net);
    g_city.build(g_net);
    buildNyParts(g_city, g_net, g_parts);
    g_city.addSolids(g_parts.solids);
    g_city.addLabels(g_parts.labels);
    g_city.addUnder(g_parts.cuts, g_parts.vaults);
    g_map.setRoads(&g_net);
    g_fleet.build(g_net, g_map, 1);
    g_walk.build(g_net);
    g_world.build(g_net, g_map, g_city, &g_fleet);
    places();
    work();
    failures();
    everyKind();
    odds();
    career();
    center();
    std::printf("%s (%d failed)\n", g_failed ? "FAILED" : "all good", g_failed);
    return g_failed != 0;
}
