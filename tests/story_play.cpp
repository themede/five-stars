// =============================================================================
//  story_play.cpp - can the story of the city be lived through, every way it goes?
//
//  First the text by itself: every place, clue, paper and flag it names is there.
//  Then the places: each on its own floor, off the road, with room for two, and
//  walked to from the street through doors, stairs and lifts. Then somebody plays:
//  every mission, along every branch and with every answer, on the real pavements,
//  in the real trains, behind people who look round. On the way every step is
//  failed in every way it can be, tried again, saved, thrown away and read back.
//  At last the saves are torn, cut and scribbled on.
//
//  Build (build_ny\t.bat, all on one line):
//    t.bat story_play.cpp and the files of jobs_play.cpp, src\world\Kings*.cpp and
//      src\game\Story.cpp src\game\StoryBook.cpp src\game\StoryCast.cpp src\game\StoryChapter*.cpp
//      src\game\StoryErrands.cpp src\game\StoryShadow.cpp src\game\StoryStreet*.cpp src\game\StoryWorld.cpp
// =============================================================================
#include "../src/game/CityFleet.h"
#include "../src/game/CityMap.h"
#include "../src/game/LaneRider.h"
#include "../src/game/Shops.h"
#include "../src/game/Story.h"
#include "../src/game/TrainRide.h"
#include "../src/world/NyParts.h"
#include "../src/world/Roads.h"
#include "../src/world/Sidewalks.h"
#include "ny_walk.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <sstream>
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

// ===================================== the text ====================================
struct Texts { std::set<const char*> all, scene; };
static Texts g_text;
static void script() {
    std::printf("[the script]\n");
    const StoryScript& s = StoryScript::get();
    StoryWorld w;
    w.build(g_world, g_walk, g_city, g_parts);
    int chapters[5] = {}, lines = 0, letters = 0, noPlace = 0, noKey = 0, odd = 0, longest = 0, names = 0, empty = 0, same = 0, orderly = 0, words = 0;
    std::set<std::string> set, read, clues, papers, keys, places, people;
    std::map<std::string, int> at;
    auto text = [&](const char* t, bool scene) {
        g_text.all.insert(t);
        if (scene) g_text.scene.insert(t);
        const int n = (int)std::strlen(t);
        letters += n; ++lines; longest = std::max(longest, n);
        words += (int)std::count(t, t + n, ' ') + 1;
        for (const char* c = t; *c; ++c) if (*c < 32 || *c > 126) ++odd;
        if (!n || std::strstr(t, "  ") || t[0] == ' ' || t[n - 1] == ' ') { ++odd; std::printf("      odd: '%s'\n", t); }
    };
    auto need = [&](const char* n) {
        std::istringstream in(n ? n : "");
        std::string word;
        while (in >> word) { std::istringstream any(word); while (std::getline(any, word, '|')) read.insert(word[0] == '!' ? word.substr(1) : word); }
    };
    auto where = [&](const char* p) { places.insert(p); if (w.place(p).key != p) { ++noPlace; std::printf("      no place '%s'\n", p); } };
    for (const StoryMission& m : s.missions) {
        ++chapters[m.chapter];
        same += !keys.insert(m.key).second;
        at[m.key] = (int)at.size();
        need(m.need);
        where(m.place);
        for (const StoryLine& l : m.known) { need(l.need); text(l.text, false); }
        if (m.chapter) text(m.brief, false);
        else empty += m.known.empty();
        empty += m.steps.empty() || m.known.empty() || m.reward <= 0;
        auto who = [&](StoryWho p) {
            names += p == StoryWho::Guest && !*m.guest;
            names += p == StoryWho::Guest2 && !*m.guest2;
            people.insert(p == StoryWho::Guest ? m.guest : p == StoryWho::Guest2 ? m.guest2 : storyPerson(p).name);
        };
        who(m.giver);
        for (const StoryStep& t : m.steps) {
            where(t.place);
            if (t.from) where(t.from);
            need(t.need);
            who(t.who);
            for (const StoryLine& l : t.lines) { need(l.need); text(l.text, true); who(l.who); }
            for (const StoryLine& l : t.onWay) { need(l.need); text(l.text, false); who(l.who); }
            int right = 0;
            for (const StoryOption& o : t.options) {
                text(o.label, false);
                right += o.flag != nullptr;
                if (o.flag) set.insert(o.flag);
                for (const StoryLine& l : o.reply) { need(l.need); text(l.text, true); who(l.who); }
            }
            empty += !t.options.empty() && (!right || t.options.size() > 3);
            empty += t.goal.empty() || (t.act == StoryAct::Listen && t.onWay.empty()) || (t.act == StoryAct::Choose && t.options.empty());
            if (t.clue) { clues.insert(t.clue); noKey += !StoryScript::clue(t.clue); }
            if (t.paper) { papers.insert(t.paper); noKey += !StoryScript::paper(t.paper); }
        }
    }
    for (int i = 0; i < kStoryCast; ++i) if (const char* a = storyPerson((StoryWho)i).after) read.insert(a);
    for (const std::string& r : read) if (!set.count(r) && !keys.count(r)) { ++noKey; std::printf("      nothing ever sets '%s'\n", r.c_str()); }
    int unread = 0;
    for (const std::string& f : set) if (!read.count(f)) { ++unread; std::printf("      nobody minds '%s'\n", f.c_str()); }
    for (const StoryClue& c : StoryScript::clues()) { if (!clues.count(c.key)) { ++unread; std::printf("      clue never given: %s\n", c.key); } text(c.text, false); }
    for (const StoryPaper& c : StoryScript::papers()) if (!papers.count(c.key)) { ++unread; std::printf("      paper never shown: %s\n", c.key); }
    // Two people never wait on the same spot at the same time.
    int crowded = 0;
    for (const StoryMission& a : s.missions) for (const StoryMission& b : s.missions)
        if (&a < &b && !a.chapter != !b.chapter && !std::strcmp(a.place, b.place) && !(b.need && std::strstr(b.need, a.key))) { ++crowded; std::printf("      %s and %s both at %s\n", a.key, b.key, a.place); }
    (void)orderly;
    std::printf("      %d + %d + %d + %d missions and %d in the street, %d people, %d places, %d lines, %d words\n", chapters[1], chapters[2], chapters[3], chapters[4], chapters[0],
                (int)people.size(), (int)places.size(), lines, words);
    check(chapters[1] + chapters[2] + chapters[3] + chapters[4] >= 24 && chapters[0] == 15, "missions of the story", (double)s.missions.size() - chapters[0]);
    check(noPlace == 0, "places nobody knows", noPlace);
    check(noKey == 0, "clues, papers and conditions that lead nowhere", noKey);
    check(unread == 0, "answers, clues and papers that change nothing", unread);
    check(same == 0 && empty == 0, "missions without a step, an end or a name of their own", same + empty);
    check(names == 0, "speakers without a name", names);
    check(crowded == 0, "two people waiting on one spot", crowded);
    check(odd == 0, "letters the font does not have, stray spaces", odd);
    check(longest <= 260, "longest line, letters", longest);
}

// ==================================== the places ====================================
// The streets as jobs_play.cpp floods them, and rooms by a stride at a time.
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
        if (s.center.y - s.half.y < 1.8f && s.center.y + s.half.y > 0.46f) shut(s.center.x - s.half.x - r, s.center.z - s.half.z - r, s.center.x + s.half.x + r, s.center.z + s.half.z + r);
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
static bool outside(const Vec3& p) {
    const int i = square(p);
    if (i < 0) return false;
    for (int d : { 0, 1, -1, kW, -kW }) if (i + d >= 0 && i + d < kW * kH && g_open[(size_t)(i + d)] == 2) return true;
    return false;
}
static void places() {
    std::printf("[places]\n");
    static StoryWorld w;
    const auto t0 = std::chrono::steady_clock::now();
    w.build(g_world, g_walk, g_city, g_parts);
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    flood();
    int second = 0, bad = 0, road = 0, far_ = 0, blind = 0, outdoors = 0, indoors = 0;
    std::map<std::pair<int, int>, std::vector<const StoryPlace*>> rooms;
    for (const StoryPlace& p : w.places()) {
        second += p.second;
        if (!p.ok) { ++bad; std::printf("      no room at %s\n", p.key.c_str()); }
        if (p.road) continue;
        float y;
        bad += !w.stands(p.stand, 0.25f, y) || !w.stands(p.person, 0.25f, y);
        const float d = lengthXZ(p.person - p.stand);
        far_ += d < 0.9f || d > 2.0f || std::fabs(p.person.y - p.stand.y) > 0.3f;
        road += p.street && (g_walk.onRoadway(p.stand) || g_walk.onRoadway(p.person));
        blind += p.key.rfind("sight.", 0) == 0 && !g_world.sees(p.stand + Vec3(0, 1.65f, 0), p.look, p.spare);
        if (p.street && !p.indoors && outside(p.stand) && outside(p.person)) { ++outdoors; continue; }
        rooms[{ (int)std::floor(p.stand.x / 80.0f), (int)std::floor(p.stand.z / 80.0f) }].push_back(&p);
    }
    // From the street in, floor by floor: a lift that has been reached opens another.
    int shut = 0;
    for (auto& [cell, list] : rooms) {
        const Vec3 mid(((float)cell.first + 0.5f) * 80.0f, 0, ((float)cell.second + 0.5f) * 80.0f);
        // The pavement as a lid with the stairs cut out of it, so that one can get under it.
        const float R = 130.0f;
        NyDetail lid;
        for (const NyRect& q : nyWithout({ mid.x - R, mid.z - R, mid.x + R, mid.z + R }, g_parts.cuts))
            lid.solid(Vec3(0.5f * (q.x0 + q.x1), -0.25f, 0.5f * (q.z0 + q.z1)), Vec3(0.5f * (q.x1 - q.x0), 0.25f, 0.5f * (q.z1 - q.z0)));
        NyWalker walk(g_city, lid, mid - Vec3(R, 20, R), mid + Vec3(R, 300, R));
        walk.landX = -1e9f;
        std::vector<Vec3> from;
        for (const JobSpot& s : g_world.spots()) if (std::fabs(s.walk.x - mid.x) < 90.0f && std::fabs(s.walk.z - mid.z) < 90.0f) { from.push_back(s.walk); break; }
        std::set<const StoryPlace*> left(list.begin(), list.end());
        std::set<const NyPlace*> used;
        for (size_t i = 0; i < from.size() && !left.empty(); ++i) {
            walk.flood(from[i]);
            for (auto it = left.begin(); it != left.end();) it = walk.reached((*it)->stand, 0.6f) && walk.reached((*it)->person, 0.6f) ? left.erase(it) : std::next(it);
            for (const NyPlace& l : g_parts.places)
                if (l.use == NyUse::Lift && !used.count(&l) && std::fabs(l.pos.x - mid.x) < R - 2.0f && std::fabs(l.pos.z - mid.z) < R - 2.0f && walk.reached(l.pos, 0.6f)) { used.insert(&l); from.push_back(l.to); }
        }
        indoors += (int)(list.size() - left.size());
        for (const StoryPlace* p : left) { ++shut; std::printf("      cannot be walked to: %s %.1f %.1f %.1f\n", p->key.c_str(), p->stand.x, p->stand.y, p->stand.z); }
    }
    check(ms < 200, "worked out in, ms", ms);
    check(second == 0, "names that are no longer in the district", second);
    check(bad == 0, "without room for the player or for whoever waits", bad);
    check(far_ == 0, "where the two could not talk", far_);
    check(road == 0, "in the roadway", road);
    check(blind == 0, "viewpoints that see nothing", blind);
    check(shut == 0, "that cannot be walked to from the street", shut);
    check(outdoors > 25 && indoors > 45, "in rooms, up stairs or by lift", indoors);
}

// ==================================== the player =====================================
// Does what the panel says at an ordinary pace, knows the streets, rides what runs.
// `spoil` is a way of failing the step in hand; it is then done wrong until it fails.
struct Player {
    Story& s;
    StoryFeed f;
    double t = 1000.0;                            // of the timetables
    bool   clockRuns = true, quick = false;
    int    variant = 0;
    bool   wrongFirst = false;
    LaneRider car;
    Vec3   goal = Vec3(1e9f, 0, 0);
    std::vector<WalkStep> legs;
    size_t leg = 0;
    float  lift = 0.0f, asked = 0.0f, pause = 0.0f;
    TrainRide ride;
    std::vector<Vec3> trail;                      // where the other one has been
    size_t behind = 0;
    std::vector<Vec3> bus;                        // the stops ahead
    StoryFail spoil = StoryFail::None;
    bool   answeredWrong = false;
    const StoryStep* on = nullptr;
    float  inStep = 0.0f;
    int    money = 0;

    explicit Player(Story& s_) : s(s_) { f.dt = 0.05f; f.hour = 12.0f; f.pos = g_world.nearest(NewYork::spawn()).walk; }

    void straight(const Vec3& to, float speed) {
        const Vec3 d(to.x - f.pos.x, 0, to.z - f.pos.z);
        const float len = lengthXZ(d), step = speed * f.dt;
        if (len < 1e-3f) { f.speed = 0.0f; return; }
        f.look = std::atan2(d.x, d.z);
        f.pos = len <= step ? Vec3(to.x, f.pos.y, to.z) : f.pos + d * (step / len);
        f.speed = std::min(speed, len / f.dt);
    }
    void walkTo(const Vec3& to, float speed) {
        f.speed = 0.0f;
        const float off = lengthXZ(to - f.pos);
        if (std::fabs(to.y - f.pos.y) > 0.7f) {
            const bool down = std::fabs(f.pos.y) > 0.7f && off > 0.5f;
            if (down || off < 0.5f) {             // a lift or a stair: it takes its time
                lift += f.dt;
                if (lift > 12.0f) { f.pos.y = down ? 0.0f : to.y; lift = 0.0f; }
                return;
            }
        } else if (off < 14.0f || std::fabs(f.pos.y) > 0.7f) { f.pos.y = to.y; straight(to, speed); return; }
        if (lengthXZ(to - goal) > 0.5f) {
            goal = to;
            legs.clear();
            leg = 0;
            if (to.x < 735.0f && f.pos.x < 735.0f && std::fabs(f.pos.y) < 0.7f) g_walk.route(Vec3(f.pos.x, 0, f.pos.z), Vec3(to.x, 0, to.z), legs);
            legs.push_back({ to, -1 });
        }
        if (leg >= legs.size()) { goal.x = 1e9f; return; }
        const Vec3 p = legs[leg].pos;
        if (lengthXZ(p - f.pos) < 0.3f) ++leg; else straight(p, speed);
    }
    void sit() { if (f.travel == Travel::Car) return; car.cfg.hurry = 0.95f; car.place(g_net, g_world.nearest(f.pos).at); f.travel = Travel::Car; f.pos = car.pos(); goal.x = 1e9f; }
    void out() { if (f.travel != Travel::Car) return; f.travel = Travel::Foot; f.pos = g_world.nearest(f.pos).walk; f.speed = 0.0f; goal.x = 1e9f; }
    void driveTo(const Vec3& to, float hurry = 0.95f) {
        sit();
        if (lengthXZ(to - f.pos) < 2.5f && f.speed < 0.2f) { f.speed = 0.0f; return; }
        car.cfg.hurry = hurry;
        if (lengthXZ(to - goal) > 0.5f) { goal = to; car.go(g_map, to); }
        car.update(f.dt);
        f.pos = car.pos(); f.look = car.yaw(); f.speed = car.speed();
    }
    // Near or by a car and then on foot, like anybody in a hurry.
    void reach(const StoryPlace& p, float speed = 3.0f) {
        if (f.travel == Travel::Car && lengthXZ(p.at - f.pos) > 9.0f) { driveTo(p.at); return; }
        out();
        if (lengthXZ(p.stand - f.pos) > 450.0f && std::fabs(f.pos.y) < 0.7f) { driveTo(p.at); return; }
        walkTo(p.stand, speed);
    }
    void follow(const Vec3& him, float keep, float speed) {
        if (trail.empty() || lengthXZ(trail.back() - him) > 0.6f) trail.push_back(him);
        f.speed = 0.0f;
        if (lengthXZ(him - f.pos) < keep) { behind = trail.size() - 1; return; }
        float left = speed * f.dt;
        while (left > 0.0f && behind < trail.size()) {
            const float d = length(trail[behind] - f.pos);
            if (d <= left) { f.pos = trail[behind++]; left -= d; }
            else { f.pos = f.pos + (trail[behind] - f.pos) * (left / d); left = 0.0f; }
        }
        f.speed = speed;
    }
    void face(const Vec3& at) {
        const Vec3 v = at - (f.pos + Vec3(0, 1.65f, 0));
        f.look = std::atan2(v.x, v.z);
        f.pitch = std::atan2(v.y, lengthXZ(v));
    }
    void byRail(const StoryStep& st, const StoryPlace& to) {
        if (ride.aboard()) {
            f.pos = ride.where(t);
            f.speed = 12.0f;
            Vec3 p = f.pos;
            if (std::fabs(f.pos.z - to.stand.z) < 100.0f && std::fabs(s.world.place(st.from).stand.z - f.pos.z) > 160.0f && ride.leave(t, p)) { f.travel = Travel::Foot; f.pos = p; }
            return;
        }
        const StoryPlace& from = s.world.place(st.from);
        if (lengthXZ(f.pos - to.stand) < 110.0f && s.state().target.z == to.stand.z) { walkTo(to.stand, 3.0f); return; }
        if (lengthXZ(f.pos - from.stand) > 1.0f || std::fabs(f.pos.y - from.stand.y) > 0.5f) { reach(from); return; }
        f.speed = 0.0f;
        // Along the platform, and over to the other side of it, for an open door the right way.
        const float mid = from.stand.y < -1.0f ? nysub::kX : nyel::kX;
        for (float off = -8.0f; off <= 8.0f; off += 0.8f)
            for (float z = -20.0f; z <= 20.0f; z += 4.0f) {
                TrainRide r;
                if (!TrainRide::find(t, Vec3(mid + off, from.stand.y, from.stand.z + z), r)) continue;
                const Vec3 dir = r.under ? nysub::car(t, r.train, r.index).dir : nyel::car(t, r.train, r.index).dir;
                if (dir.z * (to.stand.z - from.stand.z) <= 0.0f) continue;
                ride = r;
                f.travel = Travel::Train;
                f.pos = ride.where(t);
                return;
            }
    }
    void byBus(const StoryStep& st, const StoryPlace& to) {
        if (f.travel == Travel::Bus) {
            if (bus.empty()) { f.travel = Travel::Foot; f.pos = g_world.nearest(f.pos).walk; return; }
            straight(bus.front(), 9.0f);
            if (lengthXZ(f.pos - bus.front()) < 0.5f) bus.erase(bus.begin());
            return;
        }
        const StoryPlace& from = s.world.place(st.from);
        if (lengthXZ(f.pos - to.stand) < 60.0f && s.state().target.z == to.stand.z) { walkTo(to.stand, 3.0f); return; }
        if (lengthXZ(f.pos - from.stand) > 1.0f) { reach(from); return; }
        for (const JobWorld::Line& l : g_world.lines()) {
            const int n = (int)l.stops.size();
            for (int i = 0; i < n; ++i) {
                if (lengthXZ(l.stops[(size_t)i].walk - from.stand) > 6.0f) continue;
                std::vector<Vec3> way;
                for (int k = 1; k < n; ++k) {
                    way.push_back(l.stops[(size_t)((i + k) % n)].at);
                    if (lengthXZ(l.stops[(size_t)((i + k) % n)].walk - to.stand) < 6.0f) { bus = way; f.travel = Travel::Bus; f.pos = l.stops[(size_t)i].at; return; }
                }
            }
        }
    }

    // ---- the step in hand ----
    void doing(const StoryStep& st) {
        const StoryWorld& w = s.world;
        const StoryPlace& p = w.place(st.place);
        const StoryState& m = s.state();
        const bool bad = spoil != StoryFail::None;
        const Vec3 him = m.props.empty() ? p.person : m.props[0].pos;
        if (bad && spoil == StoryFail::Died) { f.health = 0.0f; return; }
        if (bad && spoil == StoryFail::Arrested) { f.arrested = true; return; }
        if (bad && spoil == StoryFail::TimeUp) { f.speed = 0.0f; return; }
        switch (st.act) {
        case StoryAct::Go: case StoryAct::Reach:
            if (st.ride == Travel::Train) byRail(st, p);
            else if (st.ride == Travel::Bus) byBus(st, p);
            else if (st.wheels || p.road || st.ride == Travel::Car) driveTo(p.at);
            else reach(p);
            break;
        case StoryAct::Talk:
            reach(p);
            f.use = !m.prompt.empty();
            break;
        case StoryAct::Choose: break;
        case StoryAct::Carry:
            if (st.wheels) { driveTo(p.at, 0.9f); if (bad) { f.crashes = 1; f.crashHard = 7.0f; } }
            else if (bad) { out(); f.speed = 6.0f; }
            else reach(p);
            break;
        case StoryAct::Find:
            if (m.props.empty() || lengthXZ(f.pos - m.props[0].pos) > 25.0f || std::fabs(f.pos.y - m.props[0].pos.y) > 1.0f) reach(p);
            else { out(); walkTo(m.props[0].pos, 1.5f); f.use = !m.prompt.empty(); }
            break;
        case StoryAct::Photo:
            if (lengthXZ(f.pos - p.stand) > 0.5f || std::fabs(f.pos.y - p.stand.y) > 0.5f) { reach(p); break; }
            f.speed = 0.0f;
            face(p.look);
            if (bad) f.look += 1.5f;
            if (!jobHourIn(f.hour, st.hour0, st.hour1)) f.hour = st.hour0;
            pause += f.dt;
            f.use = pause > 1.0f;
            if (f.use) pause = 0.0f;
            break;
        case StoryAct::Wait:
            if (lengthXZ(f.pos - p.stand) > 0.5f || std::fabs(f.pos.y - p.stand.y) > 0.5f) { reach(p); break; }
            f.speed = 0.0f;
            f.use = clockRuns && inStep > 5.0f;
            break;
        case StoryAct::Buy:
            if (!m.hasTarget) break;
            if (lengthXZ(f.pos - m.target) > 0.5f) {
                StoryPlace shop = p;
                shop.stand = m.target;
                shop.at = g_world.nearest(m.target).at;
                reach(shop);
                break;
            }
            f.speed = 0.0f;
            pause += f.dt;
            if (pause > 2.0f) f.bought = st.item < 0 ? st.shop * 100 : st.item;
            else if (pause > 1.0f && pause < 1.06f) f.bought = (st.shop + 1) % 20 * 100;      // something else first
            break;
        case StoryAct::Follow: {
            const StoryPlace& from = w.place(st.from);
            const float start = st.wheels ? 45.0f : 22.0f;
            const bool away = !m.props.empty() && m.detail.rfind("Come", 0) != 0 && m.detail.rfind("You need", 0) != 0;
            if (trail.empty() && !away && lengthXZ(f.pos - from.stand) > start) { if (st.wheels) driveTo(from.at); else reach(from); break; }
            if (st.wheels) sit(); else out();
            if (m.props.empty()) break;
            if (bad && spoil == StoryFail::LostSight && !trail.empty() && lengthXZ(him - trail[0]) > 1.0f) { f.speed = 0.0f; break; }
            const bool looking = m.detail.find("looking") != std::string::npos || m.detail.find("slowing") != std::string::npos;
            if (looking && !bad) { if (trail.empty() || lengthXZ(trail.back() - him) > 0.6f) trail.push_back(him); f.speed = 0.0f; break; }
            follow(him, bad && spoil == StoryFail::Seen ? 3.0f : st.wheels ? 28.0f : 14.0f, st.wheels ? 24.0f : 3.0f);
            break;
        }
        case StoryAct::Chase: {
            const StoryPlace& from = w.place(st.from);
            if (trail.empty() && lengthXZ(f.pos - from.person) > (st.wheels ? 40.0f : 18.0f)) { if (st.wheels) driveTo(from.at); else reach(from); break; }
            if (st.wheels) sit(); else out();
            if (m.props.empty()) break;
            if (trail.empty()) trail.push_back(him);
            if (bad && lengthXZ(him - trail[0]) > 1.0f) { f.speed = 0.0f; break; }
            follow(him, st.wheels ? 9.0f : 0.5f, st.wheels ? 24.0f : 5.8f);
            break;
        }
        case StoryAct::Escape: {
            if (st.wheels) sit(); else if (f.travel == Travel::Car) out();
            if (bad) { f.speed = 0.0f; break; }
            if (m.props.empty()) { fled = false; flight = JobPace(); f.speed = 0.0f; break; }
            if (!fled) {                          // which way is away
                fled = true;
                float best = -1e9f;
                for (const JobSpot& q : g_world.spots()) {
                    const float d = lengthXZ(q.walk - f.pos), want = st.wheels ? 900.0f : 260.0f;
                    const float score = lengthXZ(q.walk - him) - 2.0f * std::fabs(d - want);
                    if (score > best) { best = score; flee = q; }
                }
            }
            if (!st.wheels) { walkTo(flee.walk, 5.0f); break; }
            // Not somebody who waits at the lights with that behind him.
            if (flight.p.empty()) { JobSpot a; a.at = f.pos; a.yaw = car.yaw(); flight = jobRoute(g_world, { a, flee }, 1.0f); fled0 = inStep; }
            f.speed = inStep - fled0 < flight.time() ? 14.0f : 0.0f;
            f.pos = flight.atTime(inStep - fled0, &f.look);
            break;
        }
        case StoryAct::Protect: {
            out();
            if (inStep < 90.0f && !began && (lengthXZ(f.pos - p.stand) > 0.5f || std::fabs(f.pos.y - p.stand.y) > 0.5f)) { reach(p); break; }
            began = true;
            if (bad) {
                f.speed = 0.0f;
                const float off = spoil == StoryFail::LeftAlone ? 45.0f : 20.0f;
                if (lengthXZ(f.pos - p.person) < off) straight(p.person + Vec3(0, 0, 60), 5.0f);
                break;
            }
            const StoryProp* pest = nullptr;
            for (size_t i = 1; i < m.props.size(); ++i) {
                const StoryProp& q = m.props[i];
                const Vec3 to = him - q.pos;
                if (dot(Vec3(std::sin(q.yaw), 0, std::cos(q.yaw)), to) > 0.0f && (!pest || lengthXZ(to) < lengthXZ(him - pest->pos))) pest = &q;
            }
            const Vec3 to = pest ? pest->pos : p.stand;
            f.speed = 0.0f;
            if (lengthXZ(to - f.pos) > (pest ? 1.6f : 0.4f)) straight(to, 3.5f);
            break;
        }
        case StoryAct::Listen:
            if (bad && !m.props.empty() && lengthXZ(f.pos - him) < 16.0f) { straight(him, 1.5f); break; }
            reach(p);
            break;
        default: break;
        }
    }
    JobSpot flee;
    bool began = false, fled = false;
    JobPace flight;
    float fled0 = 0.0f;

    void frame() {
        f.use = f.next = f.skip = f.giveUp = false;
        f.choice = f.bought = -1;
        f.crashes = 0;
        f.health = 100.0f;
        f.arrested = false;
        f.clockRate = clockRuns ? 1.0f / 40.0f : 0.0f;
        const StoryState& m = s.state();
        const StoryMission* mission = s.mission();
        const StoryStep* st = mission ? &mission->steps[(size_t)s.book().step] : nullptr;
        const StoryStep* now = m.phase == StoryPhase::Doing ? st : nullptr;
        if (now != on) { on = now; inStep = 0.0f; trail.clear(); behind = 0; pause = 0.0f; began = false; goal.x = 1e9f; }
        inStep += f.dt;
        switch (m.phase) {
        case StoryPhase::Doing: doing(*st); break;
        case StoryPhase::Saying: f.speed = 0.0f; f.next = quick; break;
        case StoryPhase::Asking: {
            f.speed = 0.0f;
            asked += f.dt;
            if (asked < 0.3f) break;
            asked = 0.0f;
            std::vector<int> right, wrong;
            for (int i = 0; i < (int)st->options.size(); ++i) (st->options[(size_t)i].flag ? right : wrong).push_back(i);
            if (wrongFirst && wrongs < (int)wrong.size()) f.choice = wrong[(size_t)wrongs++];
            else { f.choice = right[(size_t)pick(*st, (int)right.size())]; wrongs = 0; }
            break;
        }
        default: f.speed = 0.0f;
        }
        if (f.travel == Travel::Foot && ride.aboard()) ride.train = -1;
    }
    int wrongs = 0;
    int pick(const StoryStep& st, int n) const {
        const std::string a = st.options[0].flag ? st.options[0].flag : "";
        const int bit = a == "print" ? 0 : a == "court" ? 1 : 2;
        return n < 2 ? 0 : (variant >> bit & 1) ^ (a.rfind("card", 0) == 0 ? variant & 1 : 0);
    }
    void tick() {
        s.update(f);
        t += f.dt;
        g_net.updateSignals(f.dt);
        if (clockRuns) f.hour = std::fmod(f.hour + f.dt / 40.0f, 24.0f);
        const float ask = s.takeHour();
        if (ask >= 0.0f) f.hour = ask;
        money += s.takeMoney();
    }
};

// ===================================== playing =====================================
struct Tally {
    std::set<const char*> heard;                  // lines that were on the screen
    std::set<const char*> known;
    std::set<std::string> flags, done, cards;
    std::set<std::pair<int, int>> fails;          // act, StoryFail
    std::set<std::string> spoiled;                // mission:step:how, done once in all the runs
    int saves = 0, differ = 0, unwanted = 0, stuck = 0, notFailed = 0, wrongFail = 0, badRetry = 0, aside = 0, badAside = 0, money = 0, missions = 0, ends = 0;
    float longest = 0.0f;
    std::string slow;
    std::map<std::string, float> time;            // of each, at the longest
};
static Tally g;

static std::vector<StoryFail> spoils(const StoryStep& s) {
    using F = StoryFail;
    std::vector<F> v;
    switch (s.act) {
    case StoryAct::Reach: v = { F::TimeUp, F::Died }; break;
    case StoryAct::Carry: v = { F::Broken }; if (s.slack > 0.0f) v.push_back(F::TimeUp); break;
    case StoryAct::Follow: v = { F::Seen, F::LostSight }; break;
    case StoryAct::Escape: v = { F::Caught, F::Arrested }; break;
    case StoryAct::Chase: v = { F::GotAway }; break;
    case StoryAct::Protect: v = { F::LostHeart, F::LeftAlone }; break;
    case StoryAct::Listen: v = { F::Noticed }; break;
    case StoryAct::Photo: v = { F::NoFilm }; break;
    default: break;
    }
    return v;
}
static Story g_other;
// The text of a save read by a game that knows nothing yet: is it the same story?
static void saved(Story& s, const StoryFeed& f) {
    ++g.saves;
    const std::string text = s.save();
    std::string error;
    bool ok = g_other.load(text, error) && g_other.save() == text;
    // What stands on the screen a moment later is the same too.
    StoryFeed still = f;
    still.dt = 0.0f;
    still.use = still.next = still.skip = false;
    still.choice = -1;
    g_other.update(still);
    s.update(still);
    const StoryBook &a = s.book(), &b = g_other.book();
    ok = ok && a.mission == b.mission && a.done == b.done && a.flags == b.flags && a.step == b.step && a.clues == b.clues && a.papers == b.papers && std::equal(a.met, a.met + kStoryCast, b.met);
    ok = ok && g_other.state().title == s.state().title && g_other.state().objective == s.state().objective && g_other.state().step == s.state().step;

    if (!ok && g.differ++ < 5) std::printf("      not the same again: %s step %d / %s step %d\n", a.mission.c_str(), a.step, b.mission.c_str(), b.step);
}

static bool playOne(Player& p, int index, bool spoil) {
    Story& s = p.s;
    const StoryMission& m = StoryScript::get().missions[(size_t)index];
    const std::string before = s.save();
    s.track(index);
    p.f.hour = std::fmod(m.hour0 + 0.1f, 24.0f);
    const int moneyBefore = p.money;
    int purses = 0;
    float time = 0.0f, since = 0.0f;
    int kept = -1, lastStep = -1;
    std::string keptText;
    bool begun = false, aside = !spoil;
    std::set<int> pursed;
    for (; time < 4200.0f; time += p.f.dt) {
        p.frame();
        if (!s.mission()) {
            if (begun) break;
            p.reach(s.world.place(m.place));
            p.f.use = !s.state().prompt.empty() && lengthXZ(p.f.pos - s.world.place(m.place).stand) < 1.0f;
        } else {
            const int at = s.book().step;
            const StoryStep& st = m.steps[(size_t)at];
            const StoryPhase phase = s.state().phase;
            if (phase == StoryPhase::Doing && p.spoil == StoryFail::None && spoil && p.inStep < 0.1f)
                for (StoryFail why : spoils(st))
                    if (g.spoiled.insert(std::string(m.key) + ":" + std::to_string(at) + ":" + std::to_string((int)why)).second) { p.spoil = why; since = 0.0f; break; }
            if (p.spoil != StoryFail::None && phase == StoryPhase::Doing && (since += p.f.dt) > 1500.0f) {
                if (g.notFailed++ < 8) std::printf("      %s step %d does not fail by %d\n", m.key, at, (int)p.spoil);
                p.spoil = StoryFail::None;
            }
            if (phase == StoryPhase::Failed) {
                p.f.health = 100.0f;
                if (p.spoil == StoryFail::None) {
                    if (g.unwanted++ < 12) std::printf("      %s step %d: '%s' though played well\n", m.key, at, storyFailText(s.state().why));
                    if (g.unwanted > 60) return false;
                } else if (s.state().why != p.spoil) {
                    if (g.wrongFail++ < 8) std::printf("      %s step %d: '%s' instead of '%s'\n", m.key, at, storyFailText(s.state().why), storyFailText(p.spoil));
                } else g.fails.insert({ (int)st.act, (int)p.spoil });
                p.spoil = StoryFail::None;
                p.ride.train = -1;
                if (p.f.travel == Travel::Train || p.f.travel == Travel::Bus) { p.f.travel = Travel::Foot; p.f.pos = s.world.place(st.from).stand; }
                if (!aside) {                     // once: put it aside and take it up again
                    aside = true;
                    ++g.aside;
                    p.f.giveUp = true;
                    p.tick();
                    p.f.giveUp = false;
                    // Money that has been handed over is not handed over again.
                    StoryBook was, is;
                    std::string e;
                    was.load(before, e); is.load(s.save(), e);
                    if (s.mission() || was.done != is.done || was.flags != is.flags || !is.mission.empty()) ++g.badAside;
                    begun = false;
                    lastStep = kept = -1;
                    continue;
                }
                p.f.use = true;
                p.tick();
                p.f.use = false;
                if (s.state().phase == StoryPhase::Failed || s.save() != keptText || s.book().step != kept) ++g.badRetry;
                continue;
            }
        }
        p.tick();
        if (s.mission()) {
            if (!begun) time = 0.0f;
            begun = true;
            const StoryState& n = s.state();
            const int at = s.book().step;
            if (at != lastStep) {
                lastStep = at;
                if (m.steps[(size_t)at].purse && pursed.insert(at).second) purses += m.steps[(size_t)at].purse;
                if (s.save() != keptText) {       // a checkpoint
                    keptText = s.save();
                    kept = at;
                    saved(s, p.f);
                    // And every other time the game is really left and come back to.
                    std::string e;
                    if (g.saves % 2 && n.phase == StoryPhase::Doing) { s.load(keptText, e); p.on = nullptr; }
                }
            }
            if (!n.line.empty()) {
                const StoryStep& st = m.steps[(size_t)at];
                auto note = [&](const StoryLine& l) {
                    const char* cut = std::strstr(l.text, "{now}");
                    if (cut ? n.line.compare(0, (size_t)(cut - l.text), l.text, (size_t)(cut - l.text)) == 0 && n.speaker.size() && l.who == n.who : n.line == l.text) g.heard.insert(l.text);
                };
                for (const StoryLine& l : st.lines) note(l);
                for (const StoryLine& l : st.onWay) note(l);
                for (const StoryOption& o : st.options) for (const StoryLine& l : o.reply) note(l);
            }
        }
        const int card = s.takeCard();
        if (card) g.cards.insert(std::to_string(card));
        s.takePaper();
    }
    p.out();
    p.spoil = StoryFail::None;
    if (!s.book().finished(m.key)) {
        if (g.stuck++ < 8) std::printf("      %s does not end: step %d, %s, at %.0f %.0f %.0f, '%s' '%s'\n", m.key, s.book().step, s.state().objective.c_str(), p.f.pos.x, p.f.pos.y, p.f.pos.z,
                                       s.state().detail.c_str(), storyFailText(s.state().why));
        s.putAside();
        return false;
    }
    ++g.missions;
    if (time > g.longest && !spoil) { g.longest = time; g.slow = m.key; }
    if (!spoil) { float& t = g.time[m.key]; t = std::max(t, time); }
    if (p.money - moneyBefore != m.reward + purses && !spoil) { ++g.money; std::printf("      %s paid %d, not %d and %d\n", m.key, p.money - moneyBefore, m.reward, purses); }
    g.done.insert(m.key);
    for (const std::string& f : s.book().flags) g.flags.insert(f);
    for (const StoryLine& l : m.known) if (s.book().holds(l.need)) g.known.insert(l.text);
    return true;
}

static StoryWorld g_places;
static void play() {
    std::printf("[from the first page to the last]\n");
    const StoryScript& script = StoryScript::get();
    g_places.build(g_world, g_walk, g_city, g_parts);
    g_other.world = g_places;
    std::set<std::string> endings;
    int most = 0, least = 999, clash = 0, order = 0;
    for (int v = 0; v < 8; ++v) {
        Story s;
        s.world = g_places;
        Player p(s);
        p.variant = v;
        p.quick = v >= 4;
        p.wrongFirst = v % 2 == 0;
        p.clockRuns = v != 6;
        int count = 0;
        for (;;) {
            const std::vector<int> open = s.open();
            if (open.empty()) break;
            if (!playOne(p, open[(size_t)(v % 3) % open.size()], v == 0 || v == 3)) return check(false, "played to the end", v);
            ++count;
        }
        order += !s.over();
        g.ends += s.over();
        clash += s.book().has("print") == s.book().has("hold") || s.book().has("court") == s.book().has("open");
        endings.insert(std::string(s.book().has("print") ? "print" : "hold") + (s.book().has("court") ? " court" : " open"));
        most = std::max(most, count);
        least = std::min(least, count);
        for (int i = 0; i < (int)script.missions.size(); ++i)
            if (!script.missions[(size_t)i].chapter && v < 3 && s.book().holds(script.missions[(size_t)i].need)) { p.variant = v == 2 ? 4 : 0; playOne(p, i, v == 0); p.variant = v; }
        saved(s, p.f);
    }
    int silent = 0, over = 0, unknown = 0;
    for (const char* t : g_text.scene) if (!g.heard.count(t)) { if (silent++ < 8) std::printf("      never said: %s\n", t); }
    int way = 0, ways = 0;
    for (const StoryMission& m : script.missions) {
        for (const StoryStep& st : m.steps) for (const StoryLine& l : st.onWay) { ++ways; way += g.heard.count(l.text) != 0; if (!g.heard.count(l.text)) std::printf("      no time for (%s): %.60s\n", m.key, l.text); }
        for (const StoryLine& l : m.known) unknown += !g.known.count(l.text);
        over += !g.done.count(m.key);
    }
    int flags = 0;
    for (const StoryMission& m : script.missions) for (const StoryStep& st : m.steps) for (const StoryOption& o : st.options) flags += o.flag && !g.flags.count(o.flag);
    std::printf("      %d missions played, %d to %d in one story; the longest %.0f s (%s); %d saves, %d failures of %d kinds\n", g.missions, least, most, g.longest, g.slow.c_str(), g.saves, (int)g.spoiled.size(), (int)g.fails.size());
    std::printf("      minutes:");
    for (const StoryMission& m : script.missions) std::printf(" %s %.1f", m.key, g.time[m.key] / 60.0f);
    std::printf("\n");
    check(g.stuck == 0 && order == 0 && g.ends == 8, "stories played to the last page", g.ends);
    check(over == 0, "missions that nobody can come to", over);
    check(least >= 24, "missions in one story, at least", least);
    check(endings.size() == 4 && clash == 0, "endings", (double)endings.size());
    check(flags == 0, "answers never given", flags);
    check(silent == 0, "lines never said", silent);
    check(unknown == 0, "consequences never written down", unknown);
    check(ways - way <= ways / 20, "lines on the way that there was no time for", ways - way);
    check(g.unwanted == 0, "failures of somebody who does it well", g.unwanted);
    check(g.notFailed == 0 && g.wrongFail == 0, "ways of failing that do not fail, or fail otherwise", g.notFailed + g.wrongFail);
    std::set<int> kinds;
    for (const auto& f : g.fails) kinds.insert(f.second);
    check(kinds.size() == (size_t)StoryFail::Count - 1, "kinds of failure met", (double)kinds.size());
    check(g.badRetry == 0, "tries again that did not start from the checkpoint", g.badRetry);
    check(g.aside > 8 && g.badAside == 0, "missions put aside, and all as it was before", g.aside);
    check(g.differ == 0 && g.saves > 400, "saves that read back otherwise", g.differ);
    check(g.money == 0, "wages that were not as agreed", g.money);
    check(g.cards.size() == 5, "chapter cards shown", (double)g.cards.size());
}

// =================================== torn saves ====================================
static void torn() {
    std::printf("[torn saves]\n");
    const StoryScript& script = StoryScript::get();
    // Honest ones to begin with: every answer by turns, stopped at every step.
    std::vector<std::string> good;
    JobRand r(77);
    for (int n = 0; n < 60; ++n) {
        std::string t = "person-story 1\nearned 100\n";
        const int upTo = r.dice((int)script.missions.size());
        for (int i = 0; i < upTo; ++i) {
            t += std::string("done ") + script.missions[(size_t)i].key + "\n";
            for (const StoryStep& s : script.missions[(size_t)i].steps) if (!s.options.empty()) if (const char* f = s.options[(size_t)r.dice((int)s.options.size())].flag) t += std::string("flag ") + f + "\n";
        }
        t += std::string("now ") + script.missions[(size_t)upTo].key + " " + std::to_string(r.dice(9)) + "\nend\n";
        good.push_back(t);
    }
    int read = 0, refused = 0, changed = 0, dead = 0, unstable = 0, wrong = 0;
    Story s;
    s.world = g_places;
    std::string e;
    StoryFeed f;
    f.dt = 0.1f;
    for (int n = 0; n < 6000; ++n) {
        std::string t = good[(size_t)r.dice((int)good.size())];
        for (int k = r.dice(6); k > 0 && !t.empty(); --k) {
            const size_t at = (size_t)r.dice((int)t.size());
            switch (r.dice(6)) {
            case 0: t[at] = (char)r.dice(256); break;
            case 1: t.resize(at); break;
            case 2: t.erase(at, (size_t)r.dice(40)); break;
            case 3: t.insert(at, t.substr((size_t)r.dice((int)t.size()), (size_t)r.dice(60))); break;
            case 4: t.insert(at, "\nnow last.page -7\nearned 99999999999999999\nflag \ndone\n"); break;
            default: t.insert(at, std::string((size_t)r.dice(400), (char)('0' + r.dice(70))));
            }
        }
        const std::string was = s.save();
        if (!s.load(t, e)) {
            ++refused;
            changed += s.save() != was || e.empty();
            continue;
        }
        ++read;
        const StoryBook& b = s.book();
        // Whatever came of it is something the story could have come to...
        for (const std::string& d : b.done) { const int i = script.find(d); wrong += i < 0; }
        wrong += b.has("print") && b.has("hold");
        wrong += b.has("court") && b.has("open");
        wrong += b.earned < 0 || b.earned > 1000000;
        if (!b.mission.empty()) wrong += script.find(b.mission) < 0 || b.step < 0 || b.step >= (int)script.missions[(size_t)script.find(b.mission)].steps.size() || b.finished(b.mission);
        // ...it reads the same a second time...
        const std::string once = s.save();
        Story& o = g_other;
        unstable += !o.load(once, e) || o.save() != once;
        // ...there is a way on from it, and it runs.
        dead += !s.over() && !s.mission() && s.open().empty();
        for (int i = 0; i < 6; ++i) {
            f.pos = s.state().hasTarget ? s.state().target : Vec3(r.in(-600, 750), 0, r.in(-900, 900));
            f.use = r.dice(2) == 0; f.next = r.dice(2) == 0; f.skip = r.dice(6) == 0; f.choice = r.dice(5) - 1; f.giveUp = r.dice(8) == 0;
            f.travel = (Travel)r.dice(6); f.hour = r.in(0, 24); f.clockRate = r.dice(2) ? 0.025f : 0.0f; f.health = r.dice(20) ? 100.0f : 0.0f; f.bought = r.dice(2000) - 1;
            f.speed = r.in(0, 20); f.crashes = r.dice(9) == 0; f.crashHard = r.in(0, 9);
            s.update(f);
        }
    }
    check(read > 3000 && refused > 200, "torn saves read all the same", read);
    check(changed == 0, "refused ones that changed something, or did not say why", changed);
    check(wrong == 0, "stories that could not have happened", wrong);
    check(unstable == 0, "that read otherwise a second time", unstable);
    check(dead == 0, "with no way on", dead);
    const std::string was = s.save();
    check(!s.load("person-story 2\nend\n", e) && s.save() == was, "one from a newer game is left alone", 1);
    check(!s.load("", e) && !s.load("person-jobs 1\nend\n", e) && s.save() == was, "and what is not a story", 1);
    // Numbers no camera and no clock ever gave.
    f = StoryFeed();
    f.dt = NAN; f.speed = INFINITY; f.look = NAN;
    s.load("", e);
    for (int i = 0; i < 20; ++i) { f.pos = i % 2 ? Vec3(NAN, 0, 0) : Vec3(1e9f, -1e9f, 0); f.use = true; s.update(f); }
    check(std::isfinite(s.state().bar) && std::isfinite(s.state().timeLeft), "a frame of nonsense does no harm", 1);
    check(storyClock(8.0f) == "eight exactly" && storyClock(23.99f) == "one minute to midnight" && storyClock(12.0f) == "noon" && storyClock(20.67f) == "twenty to nine" && storyClock(9.25f) == "a quarter past nine",
          "the time, as Ambrose says it", 1);
}

int main(int argc, char** argv) {
    const auto t0 = std::chrono::steady_clock::now();
    NewYork::layRoads(g_net);
    g_city.build(g_net);
    buildNyParts(g_city, g_net, g_parts);
    g_city.addSolids(g_parts.solids);
    g_city.addLabels(g_parts.labels);
    g_city.addUnder(g_parts.cuts, g_parts.vaults);
    g_map.setRoads(&g_net);
    g_fleet.build(g_net, g_map, 1);
    g_world.build(g_net, g_map, g_city, &g_fleet);
    g_walk.build(g_net);
    script();
    if (argc < 2 || std::strcmp(argv[1], "-quick")) places();
    play();
    torn();
    const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("%s, %d failed, %.1f s\n", g_failed ? "FAILED" : "passed", g_failed, s);
    return g_failed != 0;
}
