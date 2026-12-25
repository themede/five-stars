// The people of the seasons in the real district: where they stand, that none comes or goes
// before the player's eyes, everything the player can do, what a frame costs.
//   ny_seasons_stage.exe [pictures [name]] : build_ny/seasons/stage_<name>.bmp
#include "city_events_town.h"
#include "../src/world/CityRender.h"
#include "../src/world/NySeasons.h"
#include "../src/game/NySeasonsLife.h"
#include "../src/game/NySeasonsLifeStage.h"
#include <algorithm>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <thread>
using namespace pm;
#include "ny_seasons_cars.h"

static int g_bad = 0;
static void check(bool ok, const char* what) { printf("  %s  %s\n", ok ? "ok " : "BAD", what); if (!ok) ++g_bad; }
static Town      t;
static NySeasons s;
static KerbCars kerb;

struct Player {
    NySeasonsLife& life;
    SeasonLifeFeed f;
    int money = 1000;
    std::vector<std::string> said;
    explicit Player(NySeasonsLife& l) : life(l) {}
    void at(int day, float hour, const Vec3& p, const Vec3& look) {
        f.day = day; f.hour = hour; f.player = p; f.yaw = std::atan2(look.x - p.x, look.z - p.z);
        f.aim = normalizeSafe(look - p, Vec3(0, 0, 1)); f.fwd = f.aim; f.eye = p + Vec3(0, 1.7f, 0) - f.aim * 2.5f;
        SeasonFeed g; g.day = day; g.hour = hour; g.eye = f.eye; g.fwd = f.fwd; g.snow = snow; g.warm = snow > 0 ? -5.0f : 10.0f;
        s.settle(g);
        kerb.at(g.eye, g.fwd, g.day, g.hour, s.cap());
    }
    void step(float dt = 1 / 30.0f) {
        f.seconds += dt; f.cash = money;
        life.update(s, f, dt);
        money += life.takeMoney();
        char b[200];
        while (life.notice(b, sizeof b)) said.push_back(b);
        if (life.ride().on && !life.ride().holds) f.player = life.ride().pos;
        f.press = false;
    }
    void run(float seconds, float dt = 1 / 30.0f) { for (float a = 0; a < seconds; a += dt) step(dt); }
    void press() { f.press = f.held = true; step(); }
    bool heard(const char* w) const { for (const std::string& x : said) if (x.find(w) != std::string::npos) return true; return false; }
    float snow = 0;
};
static int upItem(SeasonItem w, const Vec3& from, int skip = 0) {
    int best = -1; float d = 1e9f;
    for (size_t i = 0; i < s.places().size(); ++i)
        if (s.places()[i].item == w) {
            const float a = lengthXZ(s.places()[i].pos - from);
            if (a < d && a >= (float)skip) {
                d = a;
                best = (int)i;
            }
        }
    return best;
}

// Ten evenings and noons at the places where most is going on: who stands where.
static void standing(NySeasonsLife& life) {
    printf("who is out\n");
    const SeasonSquares& q = s.squares();
    struct Spot { const char* name; int day; float hour, snow; Vec3 at; };
    auto by = [&](SeasonItem w, float x) { const int i = upItem(w, Vec3(x, 0, 0)); return i < 0 ? Vec3() : s.places()[(size_t)i].p(0, 0, 5); };
    const Spot spots[] = { { "rink, December", 345, 19, 0, q.rink[0].p(-15, 0, -12) },
                           { "Kings rink", 350, 15, 0, q.rink[1].p(-15, 0, -12) },
                           { "singers", 350, 19, 0, by(SeasonItem::SingersSteps, 0) },
                           { "firs", 345, 14, 0, q.firs.at },
                           { "snow in the park", 12, 11, 1, by(SeasonItem::SnowFort, 0) },
                           { "snow, street", 12, 9, 1, Vec3(330, 0, -716) },
                           { "last night", 364, 23.8f, 0, q.mast.at },
                           { "first minutes", 365, .1f, 0, q.mast.at },
                           { "dragon", 34, 15, 0, q.lunar.p(0, 0, -q.lunar.hz - 5) },
                           { "blossom", 108, 13, 0, by(SeasonItem::CrownBlossom, 0) },
                           { "colours", 170, 15, 0, q.rink[0].p(-14, 0, -11) },
                           { "Founding Day", 183, 15, 0, by(SeasonItem::LongTable, 0) },
                           { "hydrant", 210, 15, 0, by(SeasonItem::HydrantOpen_, 0) },
                           { "roofs", 210, 18, 0, by(SeasonItem::RoofLounge, 0) },
                           { "leaves", 300, 13, 0, by(SeasonItem::LeafHeap, 0) },
                           { "pumpkins", 303, 18.5f, 0, by(SeasonItem::StoopPumpkins, 0) },
                           { "turkey", 325, 13, 0, by(SeasonItem::PieTable, 0) },
                           { "votes", 308, 12, 0, by(SeasonItem::VoteSign, 0) },
                           { "pennant", 304, 15, 0, by(SeasonItem::GiantCap, 0) } };
    int buried = 0, onRoad = 0, crowded = 0, empty = 0, high = 0;
    double worst = 0;
    for (const Spot& a : spots) {
        Player p(life);
        p.snow = a.snow;
        p.at(a.day, a.hour, a.at, a.at + Vec3(1, 0, 1));
        // Pennants only hang in a year that has won one.
        if (!strcmp(a.name, "pennant"))
            for (int y = 0; y < 12; ++y)
                if (seasonTitleYear(y)) {
                    p.at(a.day + 365 * y, a.hour, a.at, a.at + Vec3(1, 0, 1));
                    break;
                }
        p.run(1.0f);
        double ms = 0;
        for (int i = 0; i < 60; ++i) { const double c = nowMs(); p.step(); ms += nowMs() - c; }
        worst = std::max(worst, ms / 60);
        const SeasonScene& e = life.scene();
        LifeStage st(life, s, p.f);
        int b0 = buried, r0 = onRoad, c0 = crowded;
        for (size_t i = 0; i < e.people.size(); ++i) {
            const EventPerson& m = e.people[i].body;
            const bool whole = seasonPoseWhole(e.people[i].pose) || folkSits(m.act);
            if (life.ground().blocked(m.pos + Vec3(0, .9f, 0))) {
                ++buried;
                if (buried < 12)
                    printf("     in a wall: %s, pose %d act %d at %.1f %.1f %.1f\n", a.name, (int)e.people[i].pose, (int)m.act, m.pos.x, m.pos.y,
                           m.pos.z);
            }
            const int van = upItem(SeasonItem::IceVan, m.pos);
            const bool sells = van >= 0 && lengthXZ(s.places()[(size_t)van].pos - m.pos) < 1.2f;                 // stands in it, at the kerb
            if (m.pos.y < 1.0f && !sells && !st.paved(m.pos, -.1f)) {
                ++onRoad;
                if (onRoad < 12) printf("     on the roadway: %s, pose %d at %.1f %.1f\n", a.name, (int)e.people[i].pose, m.pos.x, m.pos.z);
            }
            if (m.pos.y > 40) ++high;
            for (size_t j = i + 1; j < e.people.size(); ++j)
                if (length(m.pos - e.people[j].body.pos) < .30f && !whole) {
                    ++crowded;
                    if (crowded < 12)
                        printf("     two in one: %s, poses %d and %d at %.1f %.1f\n", a.name, (int)e.people[i].pose, (int)e.people[j].pose, m.pos.x,
                               m.pos.z);
                }
        }
        empty += e.people.empty();
        printf("  %-18s %3d people %4d things %3d puffs %2d lamps %3d solids  %.3f ms%s\n", a.name, (int)e.people.size(),
               (int)(e.things.size() + e.pieces.size()), (int)e.puffs.size(), (int)e.lights.size(), (int)e.solids.size(), ms / 60,
               buried > b0 || onRoad > r0 || crowded > c0 ? "   <--" : "");
    }
    check(empty == 0, "there are people everywhere they should be");
    check(buried == 0, "nobody stands in a wall");
    check(onRoad == 0, "nobody stands on a roadway");
    check(crowded == 0, "no two in one place");
    printf("  worst place %.3f ms a frame\n", worst);
    check(worst < .30, "a frame costs less than 0.3 ms");
}

// A day in a minute of frames, looking one way: who comes or goes in the picture?
static void unseen(NySeasonsLife& life) {
    printf("changes\n");
    const SeasonSquares& q = s.squares();
    struct Spot { int day; Vec3 at, look;
    } spots[] = { { 345, q.rink[0].p(-16, 0, -12), q.rink[0].at },    { 183, Vec3(-150, 0, 794), Vec3(-190, 0, 796) },
                  { 303, Vec3(-150, 0, 794), Vec3(-190, 0, 796) },    { 210, Vec3(330, 0, -716.5f), Vec3(290, 0, -719) },
                  { 364, q.mast.p(0, 0, -q.mast.hz - 3), q.mast.at }, { 34, q.lunar.p(0, 0, -q.lunar.hz - 6), q.lunar.at } };
    int popped = 0, jumped = 0, met = 0, changed = 0;
    for (const Spot& a : spots) {
        Player p(life);
        p.at(a.day, 7.0f, a.at, a.look);
        p.step();
        std::map<uint32_t, Vec3> was;
        for (const SeasonPerson& m : life.scene().people) was[m.id] = m.body.pos;
        for (int i = 0; i < 5000; ++i) {
            p.f.hour += 17.0f / 5000.0f;
            if (p.f.hour >= 24) { p.f.hour -= 24; ++p.f.day; }
            // He looks away now and then, and that is when they change.
            const float turn = i % 700 > 620 ? PI : 0.0f;
            const Vec3 d = normalize(a.look - a.at);
            p.f.fwd = p.f.aim = Vec3(d.x * std::cos(turn) + d.z * std::sin(turn), 0, d.z * std::cos(turn) - d.x * std::sin(turn));
            p.step(1 / 20.0f);
            LifeStage st(life, s, p.f);
            std::map<uint32_t, Vec3> now;
            for (const SeasonPerson& m : life.scene().people) now[m.id] = m.body.pos;
            auto inPicture = [&](const Vec3& w) {
                const Vec3 to = w + Vec3(0, .9f, 0) - p.f.eye;
                return length(to) < 60 && dot(to, p.f.fwd) > length(to) * p.f.cosView;
            };
            for (const auto& n : now) {
                const auto o = was.find(n.first);
                if (o == was.end()) {
                    ++changed;
                    if (inPicture(n.second)) {
                        ++popped;
                        if (popped < 10)
                            printf("     came in sight: day %d hour %.2f id %u at %.1f %.1f\n", a.day, p.f.hour, n.first, n.second.x, n.second.z);
                    }
                } else if (length(o->second - n.second) > .75f) {
                    ++jumped;
                    if (jumped < 10) printf("     jumped %.1f m: day %d hour %.2f id %x\n", length(o->second - n.second), a.day, p.f.hour, n.first);
                }
                ++met;
            }
            for (const auto& o : was)
                if (!now.count(o.first)) {
                    ++changed;
                    if (inPicture(o.second)) {
                        ++popped;
                        if (popped < 10)
                            printf("     went in sight: day %d hour %.2f id %u at %.1f %.1f\n", a.day, p.f.hour, o.first, o.second.x, o.second.z);
                    }
                }
            was.swap(now);
        }
    }
    printf("  %d comings and goings, %d of them in the picture, %d jumps\n", changed, popped, jumped);
    check(changed > 100, "people do come and go with the hours");
    check(popped == 0, "none of them where the player could see it");
    check(jumped == 0, "nobody jumps");
}

static void rink(NySeasonsLife& life) {
    printf("on the ice\n");
    for (int w = 0; w < 2; ++w) {
        const SeasonSquare& q = s.squares().rink[w];
        Player p(life);
        p.at(350, 18, q.p(-q.hx - 4, 0, 0), q.at);
        float apart = 1e9f, edge = 1e9f;
        int most = 0;
        for (int i = 0; i < 1500; ++i) {
            p.step(1 / 15.0f);
            std::vector<Vec3> on;
            for (const SeasonPerson& m : life.scene().people) if (m.skates) on.push_back(m.body.pos);
            most = std::max(most, (int)on.size());
            const float cut = std::min(3.0f, .38f * std::min(q.hx, q.hz));
            for (size_t a = 0; a < on.size(); ++a) {
                const Vec3 d = on[a] - q.at;
                const float x = std::fabs(d.x * std::cos(q.yaw) - d.z * std::sin(q.yaw)),
                            z = std::fabs(d.x * std::sin(q.yaw) + d.z * std::cos(q.yaw));
                const float e = x > q.hx - cut && z > q.hz - cut ? cut - std::hypot(x - q.hx + cut, z - q.hz + cut) : std::min(q.hx - x, q.hz - z);
                edge = std::min(edge, e);
                for (size_t b = a + 1; b < on.size(); ++b) apart = std::min(apart, length(on[a] - on[b]));
            }
        }
        printf("  rink %d: up to %d on the ice, never nearer than %.2f m to each other, %.2f m to the boards\n", w, most, apart, edge);
        check(most >= 10 && apart > .55f && edge > .5f, "a full rink where nobody touches");
    }
    float high = -2; bool down = true;
    for (float h = 18; h < 24; h += .05f) { const float b = life.ballHeight(364, h); if (h > 18.1f) down = down && b <= high + 1e-3f; high = b; }
    check(life.ballHeight(364, 23.0f) > 14 && life.ballHeight(364, 23.99f) < 3 && down, "the ball is up at eleven and down at midnight");
    check(life.ballHeight(200, 23.0f) < 0, "no ball in July");
}

static void playing(NySeasonsLife& life) {
    printf("the player\n");
    char text[200];
    {   // ---- the ice ----
        const SeasonSquare& q = s.squares().rink[0];
        Player p(life);
        p.at(350, 15, q.p(-q.hx - 1.2f, 0, 0), q.at);
        p.step();
        check(life.offered() == SeasonPlay::Skate && life.offer(text, sizeof text), "skates for hire at the gate");
        p.press(); p.f.held = false;
        check(life.ride().on && p.money == 994, "on the ice for six dollars");
        // Round the middle with the stick held along the way, at 20 frames a second.
        float out_ = -1e9f, top = 0;
        for (int i = 0; i < 1600; ++i) {
            const Vec3 d = life.ride().pos - q.at;
            const Vec3 l(d.x * std::cos(q.yaw) - d.z * std::sin(q.yaw), 0, d.x * std::sin(q.yaw) + d.z * std::cos(q.yaw));
            const float a = std::atan2(l.x / 1.5f, l.z) - .55f;
            const Vec3 to(std::sin(a) * q.hx * .62f, 0, std::cos(a) * q.hz * .58f);
            p.f.move = normalizeSafe(q.p(to.x, 0, to.z) - Vec3(life.ride().pos.x, 0, life.ride().pos.z), Vec3(0, 0, 1)) * .8f;
            p.f.yaw = life.ride().yaw;
            p.step(1 / 20.0f);
            out_ = std::max(out_, std::max(std::fabs(l.x) - q.hx, std::fabs(l.z) - q.hz)); top = std::max(top, life.ride().speed);
        }
        printf("  %d rounds, top speed %.1f m/s, nearest to the boards %.2f m\n", life.laps(), top, -out_);
        check(life.laps() >= 2 && out_ < -.35f && top > 2.5f && top < 9, "he skates round and stays inside");
        // Full tilt into the boards, at 15 frames a second.
        for (int i = 0; i < 300 && !p.heard("boards"); ++i) { p.f.move = q.p(i % 100 < 50 ? 1.0f : -1.0f, 0, .2f) - q.at; p.step(1 / 15.0f); }
        check(p.heard("boards") || p.heard("Sorry"), "and falls when he does not look");
        p.f.move = Vec3(); p.run(4);
        for (int i = 0; i < 900 && life.offered() != SeasonPlay::LeaveIce; ++i) {
            p.f.move = normalizeSafe(q.p(-q.hx + .8f, 0, 0) - p.f.player, Vec3()) * .5f;
            p.f.move.y = 0;
            p.step(1 / 30.0f);
        }
        check(life.offered() == SeasonPlay::LeaveIce, "back at the gate he may go");
        p.f.move = Vec3(); p.press(); const Vec3 outAt = life.ride().pos; p.step();
        check(!life.ride().on && lengthXZ(outAt - q.p(-q.hx - 1.15f, 0, 0)) < .01f, "and stands before it in his shoes");
    }
    {   // ---- the great tree ----
        Player p(life);
        const SeasonSquare& q = s.squares().rink[0];
        const int fir = upItem(SeasonItem::GreatTree, q.at);
        int day = 325;
        do p.at(++day, 18, q.p(-q.hx * .62f, 0, q.hz + 2.1f), q.at); while (day < 340 && !s.isUp(fir));
        printf("  the tree stands from day %d\n", day);
        p.at(day, 18, q.p(-q.hx * .62f, 0, q.hz + 2.1f), q.at);
        p.step();
        Vec3 box; bool found = false;
        for (const SeasonPieceAt& a : life.scene().things) if (a.what == SeasonThing::SwitchBox) { box = transformPoint(a.at, Vec3()); found = true; }
        if (found) p.at(day, 18, box + Vec3(.8f, 0, .8f), box);
        p.step();
        const int l = upItem(SeasonItem::GreatLights, q.at);
        const bool dark = !s.isUp(l);
        check(found && dark && life.offered() == SeasonPlay::Switch, "a dark tree and a switch, days before it is due");
        p.press(); p.f.held = false; p.run(6.5f);
        { SeasonFeed g; g.day = day; g.hour = 18; g.eye = p.f.eye; g.fwd = p.f.fwd; for (int i = 0; i < 4; ++i) s.update(g, .1f); }
        check(s.isUp(l) && p.heard("Three") && p.heard("lit"), "five, four, three, two, one: lit");
        printf("  %d people round it a moment after\n", (int)life.scene().people.size());
        p.at(day, 18.2f, box + Vec3(.8f, 0, .8f), box); p.step();
        check(life.offered() != SeasonPlay::Switch, "once a year");
    }
    {   // ---- a fir ----
        const int lot = upItem(SeasonItem::FirLot, s.squares().firs.at);
        const SeasonPlace& w = s.places()[(size_t)lot];
        Player p(life);
        p.at(345, 14, w.p(.4f, 0, 1.6f), w.pos); p.run(.6f);
        check(life.offered() == SeasonPlay::BuyFir, "a seller of firs");
        const int before = p.money;
        p.press(); p.f.held = false; p.run(1);
        std::vector<SeasonMark> marks; life.marks(marks);
        const SeasonMark* to = nullptr; for (const SeasonMark& m : marks) if (!strcmp(m.name, "The fir goes here")) to = &m;
        check(life.carryingFir() && p.money == before - 45 && to, "bought, and on the shoulder");
        if (to) {
            printf("  to be carried %.0f m\n", lengthXZ(to->pos - w.pos));
            const Vec3 there = to->pos;
            p.at(345, 14.5f, there, there + Vec3(1, 0, 0)); p.step();
            check(life.offered() == SeasonPlay::SetFir, "the door it is for");
            p.press(); p.f.held = false; p.run(2);
            check(!life.carryingFir() && p.money == before + 25, "paid for the trouble");
        }
        p.at(345, 15, w.p(.4f, 0, 1.6f), w.pos); p.f.hasHome = true; p.f.home = w.pos + Vec3(60, 0, 0); p.run(.6f);
        p.press(); p.f.held = false; p.run(1);
        p.at(345, 15, p.f.home, w.pos); p.step(); p.press(); p.f.held = false; p.run(2);
        int fir = 0; for (const SeasonPieceAt& a : life.scene().things) fir += a.what == SeasonThing::HomeFir;
        check(fir == 1, "and one that stands before his own door");
    }
    {   // ---- snow ----
        const int fort = upItem(SeasonItem::SnowFort, s.squares().rink[0].at);
        Player p(life);
        p.snow = 1;
        // Somewhere open on the green.
        Vec3 at; bool found = false;
        const Vec3 c = s.places()[(size_t)fort].pos;
        for (float r = 6; r < 60 && !found; r += 2) for (float a = 0; a < 6.2f && !found; a += .4f) {
            at = c + Vec3(r * std::sin(a), 0, r * std::cos(a));
            p.at(12, 11, at, at + Vec3(0, 0, 5)); p.step();
            found = life.offered() == SeasonPlay::Snowman;
        }
        check(found, "snow enough for a man");
        p.press(); p.run(11.5f); p.f.held = false; p.step();
        check(life.snowmen() == 1 && !life.ride().on, "three balls, one on another");
        int heads = 0; for (const EventPiece& e : life.scene().pieces) heads += e.what == EventThing::SnowHead;
        check(heads >= 1, "with a head on");
        const SeasonPerson* foe = nullptr;
        p.at(12, 11, s.places()[(size_t)fort].p(0, 0, 1.4f), s.places()[(size_t)fort].p(0, 0, 9)); p.run(.6f);
        for (const SeasonPerson& m : life.scene().people)
            if (m.child && lengthXZ(m.body.pos - p.f.player) > 3 && lengthXZ(m.body.pos - p.f.player) < 9) foe = &m;
        check(life.offered() == SeasonPlay::Snowball, "and for a snowball");
        Vec3 aim = foe ? foe->body.pos : p.f.player + Vec3(0, 0, 5);
        p.press(); p.f.held = false; p.run(1.2f);
        for (int tries = 0; tries < 6 && !p.heard("mistake") && !p.heard("how it is"); ++tries) {
            for (const SeasonPerson& m : life.scene().people)
                if (m.child && lengthXZ(m.body.pos - p.f.player) > 3 && lengthXZ(m.body.pos - p.f.player) < 9) aim = m.body.pos; // they run about
            p.f.aim = normalize(aim + Vec3(0, .9f + .1f * (float)tries, 0) - (p.f.player + Vec3(0, 1.62f, 0)));
            p.f.aim.y -= .10f;
            p.f.yaw = std::atan2(p.f.aim.x, p.f.aim.z);
            if (life.offered() == SeasonPlay::Snowball) p.press();
            p.f.held = false; p.run(1.5f);
            if (life.offered() == SeasonPlay::Snowball) p.press();
            p.f.held = false; p.run(1.0f);
        }
        check((p.heard("mistake") || p.heard("how it is")), "a hit");
        p.run(4);
        // Two warm days: he goes, but not while he is looked at.
        const std::string kept = life.save();
        NySeasonsLife other; other.init(s, t.city, t.net, t.tops, &t.d);
        check(other.load(kept) && other.save() == kept && other.snowmen() == life.snowmen() && other.laps() == life.laps(),
              "the save says the same twice");
        check(!other.load("seasons 1 rubbish") && !other.load("") && other.snowmen() == life.snowmen(), "a broken one changes nothing");
        p.snow = 0; p.at(120, 11, Vec3(330, 0, -716), Vec3(300, 0, -716)); p.f.hourSeconds = 1; p.run(16);
        check(life.snowmen() == 0, "in April he has gone");
    }
    for (Player p(life); s.ridge() > 0 && p.f.seconds < 1;) { p.at(120, 12, Vec3(330, 0, -716), Vec3(300, 0, -716)); p.run(1.1f); }
    {   // ---- the dragon ----
        const SeasonSquare& q = s.squares().lunar;
        Player p(life);
        float yaw;
        p.at(34, 15, q.at, q.p(0, 0, 5));
        p.f.player = seasonlife::dragonBearer(q, p.f.seconds + .1, seasonlife::kBearers - 2, yaw) + Vec3(.6f, 0, 0);
        p.step();
        check(life.offered() == SeasonPlay::Pole, "a pole to take");
        p.press(); p.f.held = false; p.run(20);
        check(life.ride().on && lengthXZ(life.ride().pos - seasonlife::dragonBearer(q, p.f.seconds, seasonlife::kBearers - 2, yaw)) < .1f,
              "he runs in the dragon");
        p.press(); p.f.held = false; p.step();
        check(!life.ride().on, "and gives it back");
    }
    {   // ---- doors ----
        Player p(life);
        int rung = 0;
        for (size_t i = 0; i < s.places().size() && rung < 12; ++i) {
            const SeasonPlace& w = s.places()[i];
            if (w.item != SeasonItem::StoopPumpkins || w.pos.x > 1000) continue;
            p.f.player = w.p(0, 0, 3); p.f.eye = p.f.player + Vec3(0, 1.7f, 0); p.f.day = 303; p.f.hour = 19; p.step();
            if (life.offered() != SeasonPlay::Treat) continue;
            ++rung; p.press(); p.f.held = false; p.run(1.4f);
            check(rung > 1 || life.offered() != SeasonPlay::Treat, "a door is rung once");
        }
        printf("  %d doors, %d of them with sweets\n", rung, life.sweets());
        check(rung == 12 && life.sweets() >= 6, "trick or treat");
    }
}

// ---- pictures: the people among the things ----------------------------------------------------------------------------
static NySeasonsThings gThings;
static NyEventThings   gEvents;
static FolkProps       gProps;
static FolkMesh        gMan, gWoman;
static void append(NyPart& to, const NyPart& from, const Mat4& at) {
    auto add = [&](SimpleMeshData& d, const SimpleMeshData& a) {
        const uint32_t b = (uint32_t)d.verts.size();
        for (SimpleVertex v : a.verts) {
            v.pos = transformPoint(at, v.pos);
            v.nrm = normalizeSafe(transformPoint(at, v.nrm) - transformPoint(at, Vec3()), Vec3(0, 1, 0));
            d.verts.push_back(v);
        }
        for (uint32_t i : a.idx) d.idx.push_back(b + i);
    };
    for (int k = 0; k < (int)NySkin::Count; ++k) add(to.skin[k], from.skin[k]);
    add(to.glow, from.glow);
}
static void pictures(NySeasonsLife& life, const char* only) {
    if (!gMan.load("assets/character/ped_man/resident.mesh") || !gWoman.load("assets/character/ped_woman/resident.mesh")) {
        printf("no body to draw\n");
        return;
    }
    const SeasonSquares& q = s.squares();
    auto of = [&](SeasonItem w, const Vec3& from) { return s.places()[(size_t)upItem(w, from)]; };
    struct Shot { const char* name; int day; float hour, snow; Vec3 eye, at; };
    std::vector<Shot> shots;
    auto by = [&](const char* n, int day, float hour, float snow, const SeasonPlace& p, float x, float y, float z) {
        shots.push_back({ n, day, hour, snow, p.p(x, y, z), p.p(0, 1.0f, .6f) });
    };
    shots.push_back({ "rink", 350, 18, 0, q.rink[0].p(-13, 3.6f, -11), q.rink[0].p(1, .8f, 1) });
    shots.push_back({ "ice_machine", 350, 8.5f, 0, q.rink[0].p(-9, 3.0f, -10), q.rink[0].p(0, .6f, 0) });
    shots.push_back({ "lighting", 339, 18, 0, q.rink[0].p(-9, 3.2f, 1), q.rink[0].p(1, 2.4f, q.rink[0].hz + 4) });
    by("singers", 350, 19, 0, of(SeasonItem::SingersSteps, q.rink[0].at), 3.6f, 2.2f, 5.0f);
    by("market", 350, 16, 0, of(SeasonItem::MarketHut, q.rink[0].at), 3.0f, 2.0f, 5.5f);
    by("firs", 345, 14, 0, of(SeasonItem::FirLot, q.firs.at), 3.0f, 2.0f, 6.0f);
    by("snowfort", 12, 11, 1, of(SeasonItem::SnowFort, q.rink[0].at), 5.0f, 2.6f, -3.5f);
    by("lastnight", 364, 23.6f, 0, SeasonPlace{ q.mast.at, q.mast.yaw, Vec3(), 1, SeasonItem::NightPens, SeasonSet::YearEnd }, -q.mast.hx - 1.0f,
       5.0f, -q.mast.hz - 2.0f);
    shots.push_back({ "dragon", 34, 15, 0, q.lunar.p(-7.5f, 3.4f, -7.0f), q.lunar.p(.5f, 1.2f, .5f) });
    by("table", 183, 15, 0, of(SeasonItem::LongTable, Vec3()), 4.2f, 2.3f, 4.6f);
    by("diners", 183, 15, 0, of(SeasonItem::LongTable, Vec3()), -4.6f, 1.0f, 1.3f);
    by("cafe", 210, 15, 0, of(SeasonItem::CafeParasol, Vec3()), .4f, 1.2f, 2.8f);
    by("hydrant", 210, 15, 0, of(SeasonItem::HydrantOpen_, Vec3()), 4.8f, 2.0f, 6.5f);
    by("icevan", 210, 15, 0, of(SeasonItem::IceVan, Vec3()), 3.4f, 2.0f, 6.5f);
    by("leaves", 305, 13, 0, of(SeasonItem::LeafHeap, q.rink[0].at), 3.6f, 2.0f, 4.6f);
    by("sweets", 303, 18.5f, 0, of(SeasonItem::StoopPumpkins, Vec3(-190, 0, 796)), 5.0f, 2.0f, 6.5f);
    by("turkey", 325, 13, 0, of(SeasonItem::PieTable, Vec3()), 4.6f, 2.2f, 4.8f);
    by("votes", 308, 12, 0, of(SeasonItem::VoteSign, Vec3()), -2.6f, 2.1f, 4.6f);
    shots.push_back({ "colours", 170, 15, 0, q.rink[0].p(-15, 3.2f, -11.5f), q.rink[0].p(-4, .8f, -3) });
    std::vector<std::thread> pens;
    for (const Shot& a : shots) {
        if (only && strcmp(only, a.name)) continue;
        Player p(life);
        p.snow = a.snow;
        p.at(a.day, a.hour, a.eye - Vec3(0, 1.7f, 0), a.at);
        p.f.eye = a.eye; p.f.fwd = normalize(a.at - a.eye); p.f.seconds = 731.4; p.f.player = Vec3(0, -90, 0);
        {
            SeasonFeed g;
            g.day = a.day;
            g.hour = a.hour;
            g.eye = a.eye;
            g.fwd = p.f.fwd;
            g.snow = a.snow;
            g.warm = -2;
            s.settle(g);
            kerb.at(g.eye, g.fwd, g.day, g.hour, s.cap(), 1 / 30.0f, 40);
        }
        p.run(1.0f);
        std::vector<NyPart> all;
        t.around(all, a.eye, 48);
        NyPart walls;
        CityBatches b; int id = 0;
        for (const NyBlock* k : t.city.allBlocks())
            if (k->away(a.eye) < 48)
                for (const CityFacade& f : k->facades) CityRender::bakeFacade(b, f, ++id, CityRender::Part::All);
        walls.of(NySkin::Stone) = std::move(b.masonry);
        walls.of(NySkin::Metal) = std::move(b.iron);
        walls.of(NySkin::Plaster) = std::move(b.fabric);
        walls.of(NySkin::Wood) = std::move(b.oak);
        walls.glass = std::move(b.glass);
        all.push_back(std::move(walls));
        s.each([&](const SeasonPatch& w) {
            NyPart c = w.part;
            if (w.drop != 0)
                for (SimpleMeshData& m : c.skin)
                    for (SimpleVertex& v : m.verts) v.pos.y -= w.drop;
            all.push_back(std::move(c));
        });
        NyPart us;
        const SeasonScene& e = life.scene();
        static const Vec3 coat[8] = { { .30f, .10f, .08f }, { .10f, .18f, .30f }, { .28f, .24f, .16f }, { .08f, .20f, .14f },
                                      { .36f, .28f, .10f }, { .20f, .10f, .24f }, { .16f, .16f, .18f }, { .34f, .32f, .28f } };
        for (const SeasonPerson& m : e.people) {
            if (length(m.body.pos - a.eye) > 40) continue;
            FolkPose pose; std::vector<EventPiece> ev; std::vector<SeasonPieceAt> held;
            seasonPose(m, p.f.seconds, pose, ev, held);
            const Mat4 place = matFromQuatPos(Quat::rotY(m.body.yaw), m.body.pos);
            (m.body.seed & 1 ? gMan : gWoman).draw(us, pose, place, coat[(m.body.seed >> 3) & 7]);
            for (const EventPiece& h : ev) append(us, gEvents.models[(size_t)h.what].part, h.at * place);
            for (const SeasonPieceAt& h : held) append(us, gThings.models[(size_t)h.what].part, h.at * place);
            for (int i = 0; i < pose.items; ++i)
                append(us, gProps.models[(size_t)pose.item[i].prop].part, matFromQuatPos(pose.item[i].rot, pose.item[i].pos) * place);
        }
        for (const SeasonPieceAt& h : e.things)
            if (length(transformPoint(h.at, Vec3()) - a.eye) < 45) append(us, gThings.models[(size_t)h.what].part, h.at);
        for (const EventPiece& h : e.pieces)
            if (length(transformPoint(h.at, Vec3()) - a.eye) < 45) append(us, gEvents.models[(size_t)h.what].part, h.at);
        for (const EventPuff& u : e.puffs)
            nymesh::box(us.of(NySkin::Plaster), u.pos, Vec3(.05f + .12f * u.size, .05f + .12f * u.size, .05f + .12f * u.size), Vec3(.6f, .65f, .7f));
        all.push_back(std::move(us));
        printf("%-12s eye %.1f %.1f %.1f  at %.1f %.1f %.1f  %d people\n", a.name, a.eye.x, a.eye.y, a.eye.z, a.at.x, a.at.y, a.at.z,
               (int)e.people.size());
        const std::string file = std::string("build_ny/seasons/stage_") + a.name + ".bmp";
        const Vec3 eye = a.eye, at = a.at;
        if (pens.size() >= 6) { for (std::thread& w : pens) w.join(); pens.clear(); }
        pens.emplace_back([file, eye, at, pic = std::move(all)] { nyPicture(pic, eye, at, 58.0f, file.c_str()); });
    }
    for (std::thread& w : pens) w.join();
}

// CityRender is linked for the shape of its facades; nothing here draws with it.
namespace pm {
bool Renderer::addLight(const PunctualLight&) { return false; }
GpuMesh Renderer::createSimpleMesh(const std::vector<SimpleVertex>&, const std::vector<uint32_t>&) { return {}; }
void GpuMesh::release() {}
void Renderer::drawStatic(const GpuMesh&, const Mat4&, const Vec3&, bool, float) {}
}

int main(int argc, char** argv) {
    t.build();
    s.threaded = false;
    kerb.survey(t, s);
    s.init(t.city, t.net, t.d, t.tops);
    static NySeasonsLife life; life.cars = &kerb.snow;
    const double a = nowMs();
    life.init(s, t.city, t.net, t.tops, &t.d);
    printf("init %.0f ms\n", nowMs() - a);
    if (argc > 1 && !strcmp(argv[1], "pictures")) { pictures(life, argc > 2 ? argv[2] : nullptr); return 0; }
    // Four parts that need nothing of each other: ny_seasons_stage.exe <part>, or all.
    auto wanted = [&](const char* w) { return argc < 2 || !strcmp(argv[1], w); };
    if (wanted("standing")) standing(life);
    if (wanted("unseen")) unseen(life);
    if (wanted("rink")) rink(life);
    if (wanted("playing")) playing(life);
    printf("%s, %d bad\n", g_bad ? "FAILED" : "all passed", g_bad);
    return g_bad != 0;
}
