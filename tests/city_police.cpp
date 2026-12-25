// city_police.cpp - a bot that stands, runs, hides, talks, drives; and whether it is fair.
//
//   city_police.exe chase|walls|talk|call|cell|frame|scenes|hurt|save|cost
#include "city_police_town.h"
#include "../src/game/CityPolice.h"
#include "../src/game/CityPoliceStage.h"
#include "../src/game/CurbCars.h"
#include <cstring>
#include <map>

using namespace pm;
namespace {
PoliceTown g_town;
uint32_t g_r = 1;
bool g_tell = false;
float rnd() { g_r ^= g_r << 13; g_r ^= g_r >> 17; g_r ^= g_r << 5; return (float)(g_r >> 8) / 16777216.0f; }

// Somebody with legs, who goes where a body goes.
struct Bot {
    Vec3 pos, vel;
    float yaw = 0.0f, pace = 0.0f;
    std::vector<Vec3> way;
    size_t leg = 0;
    bool held = false, down = false;
    float downFor = 0.0f;
    bool to(const PoliceGround& g, const Vec3& p) {
        way.clear(); leg = 0;
        if (lengthXZ(p - pos) > 40.0f) { if (!g.road(pos, p, way)) return false; g.pull(pos, way, .3f, 60); if (g.line(way.back(), p)) way.push_back(p); return true; }
        PoliceWay w;
        w.begin(pos, p, .3f, .5f, 12000);
        while (w.step(g, 4000) == PoliceWay::Busy) {}
        if (w.state() != PoliceWay::Found) return false;
        way = w.way();
        return true;
    }
    bool there() const { return leg >= way.size(); }
    void step(const PoliceGround& g, float dt) {
        if (downFor > 0.0f) { downFor -= dt; down = downFor > 0.0f; }
        Vec3 was = pos;
        if (!held && !down && pace > 0.0f) {
            float left = pace * dt;
            while (left > 1e-4f && leg < way.size()) {
                const Vec3 d = way[leg] - pos;
                const float a = lengthXZ(d);
                if (a < .05f) { ++leg; continue; }
                const float s = std::min(a, left);
                Vec3 p = pos + Vec3(d.x, 0, d.z) * (s / a);
                p.y = g.floor(p.x, p.z, pos.y);
                if (p.y < -50.0f) { ++leg; break; }
                pos = p; left -= s; yaw = std::atan2(d.x, d.z);
            }
        }
        vel = dt > 0 ? (pos - was) * (1.0f / dt) : Vec3();
        vel.y = 0;
    }
};
struct Sim {
    CityPolice police;
    PoliceFeed f;
    Bot bot;
    std::vector<PolicePasser> crowd;
    std::vector<PoliceSpeech> heard;
    int paid = 0, stuns = 0, rides = 0;
    float hours = 0.0f, time = 0.0f;
    double worst = 0.0, sum = 0.0;
    long frames = 0;
    std::vector<float> all;
    Vec3 crowdAt = Vec3(1e6f, 0, 0);
    int people = 26;
    void begin(uint32_t seed, float hour, const Vec3& at, bool town) {
        g_r = seed * 7919u + 13u;
        police.init(g_town.city, g_town.net, g_town.tops, &g_town.d, g_town.walk, seed * 31u + 5u);
        police.tuning.town = town;
        static CurbCars curb;
        static const bool stand = [] { curb.survey(g_town.city, g_town.net); return true; }();
        (void)stand;
        CurbFeed cf; cf.hour = hour; cf.eye = cf.player = at;
        curb.update(cf, 0.1f);
        police.kerbs(curb, at, 0.1f);
        f = PoliceFeed(); f.hour = hour; f.cash = 1000; f.coat = 1;
        bot = Bot(); bot.pos = at;
    }
    void refill() {
        if (lengthXZ(crowdAt - bot.pos) < 25.0f) return;
        crowdAt = bot.pos;
        crowd.clear();
        for (int i = 0; i < people * 3 && (int)crowd.size() < people; ++i) { Vec3 p; if (g_town.walk.randomSpot(bot.pos, 3.0f, 60.0f, g_r, p) && g_town.ground.settle(p, .3f, 1.0f)) crowd.push_back({ p + Vec3(rnd() - .5f, 0, rnd() - .5f), false }); }
    }
    void frame(float dt) {
        bot.step(g_town.ground, dt);
        refill();
        g_town.net.updateSignals(dt); g_town.walk.decay(dt);
        f.seconds += dt; time += dt;
        f.player = bot.pos; f.playerVel = bot.vel; f.yaw = bot.yaw; f.down = bot.down;
        f.look = Vec3(std::sin(bot.yaw), -.1f, std::cos(bot.yaw)); f.eye = bot.pos - f.look * 3.5f + Vec3(0, 1.9f, 0);
        f.people = crowd.data(); f.peopleCount = (int)crowd.size();
        const double t0 = nowMs();
        police.update(f, dt);
        const double t1 = nowMs() - t0;
        sum += t1; worst = std::max(worst, t1); ++frames; all.push_back((float)t1);
        f.press = false; f.choice = -1;
        PoliceOrder o;
        while (police.take(o)) {
            if (o.kind == PoliceOrder::Pay) { paid += (int)o.amount; f.cash -= (int)o.amount; }
            if (o.kind == PoliceOrder::Stun) { bot.downFor = 4.0f; bot.down = true; ++stuns; }
            if (o.kind == PoliceOrder::Hold) bot.held = true;
            if (o.kind == PoliceOrder::Free) bot.held = false;
            if (o.kind == PoliceOrder::Move) { bot.pos = o.pos; bot.yaw = o.yaw; bot.way.clear(); bot.leg = 0; bot.vel = Vec3(); }
            if (o.kind == PoliceOrder::Hours) { hours += o.amount; f.hour = std::fmod(f.hour + o.amount, 24.0f); }
        }
        PoliceRide r;
        while (police.takeRide(r)) ++rides;
    }
};
Vec3 somewhere(uint32_t seed) {
    // On the rock, in the streets between the park and the south end.
    uint32_t r = seed * 2654435761u | 1u;
    for (;;) { Vec3 p; if (g_town.walk.randomSpot(Vec3(-60.0f + 260.0f * ((float)(seed % 5) - 2.0f) * .5f, 0, -300.0f + 90.0f * (float)(seed % 7)), 5.0f, 90.0f, r, p) && g_town.ground.settle(p, .34f, 1.0f)) return p; }
}

// ---- how fair is a chase? ------------------------------------------------------------------------------
enum Way { Stands, Runs, Hides, Shops, Mixes };
struct End { bool caught = false, escaped = false; float at = 0.0f, seen = 0.0f; int stuns = 0, level = 0, men = 0; };
End chase(uint32_t seed, Way way, PoliceAct crime, float dt, float hour, float limit) {
    Sim s;
    const Vec3 at = somewhere(seed);
    s.begin(seed, hour, at, false);
    s.people = way == Mixes ? 60 : 26;
    s.frame(dt);
    // Two on their beat, 28 m off, and they see it.
    PoliceWorks& w = s.police.works();
    Vec3 p;
    for (int k = 0; k < 200; ++k) if (g_town.walk.randomSpot(at, 20.0f, 34.0f, g_r, p) && g_town.ground.settle(p, .34f, 1.0f) && g_town.ground.shown(p + Vec3(0, 1.6f, 0), at) > 0.0f) break;
    w.enlist(PoliceRole::Beat, p, policeYaw(p, at)); if (Vec3 q = p + Vec3(1, 0, 0); g_town.ground.settle(q, .34f, 1.0f)) w.enlist(PoliceRole::Beat, q, policeYaw(p, at));
    s.police.act(crime, at);
    End e;
    int corners = 0;
    bool inside = false;
    float still = 0.0f, unseen = 0.0f;
    for (float t = 0; t < limit; t += dt) {
        const PoliceStance st = s.police.stance();
        if (st == PoliceStance::Cuffs) { e.caught = true; e.at = t; e.stuns = s.stuns; e.level = w.file.grade(); for (const PoliceMan& m : w.men) e.men += m.here; return e; }
        if (t > 3.0f && st == PoliceStance::Calm) { e.escaped = true; e.at = t; return e; }
        if (s.police.seen()) e.seen += dt;
        if (way != Stands && t > .8f) {
            // Whoever has any sense runs on for a while after the last shout.
            unseen = s.police.seen() ? 0.0f : unseen + dt;
            const bool chased = unseen < (way == Mixes ? 7.0f : 3.0f);
            s.bot.pace = 6.2f;
            if (way == Mixes && !chased) s.bot.pace = 1.5f;
            if (inside && s.bot.there()) { still += dt; if (chased && still > 2.0f) { inside = false; corners = 1; still = 0.0f; } }
            if (s.bot.there() && !inside) {
                // Away from the nearest of them; whoever hides looks for a door once nobody is behind him.
                Vec3 from = at;
                float least = 1e9f;
                for (const PoliceMan& m : w.men) if (m.here) if (const float d = lengthXZ(m.pos - s.bot.pos); d < least) { least = d; from = m.pos; }
                bool ok = false;
                if ((way == Shops || way == Hides) && corners >= (way == Hides ? 3 : 1) && (way == Hides ? !chased : true)) {
                    const PoliceDoor* best = nullptr;
                    float b = 90.0f;
                    for (const PoliceDoor& d : g_town.ground.doors()) if (const float x = lengthXZ(d.in - s.bot.pos); x < b && x > 6.0f) { b = x; best = &d; }
                    if (best && s.bot.to(g_town.ground, best->out)) {
                        Bot k = s.bot;
                        k.pos = best->out;
                        if (k.to(g_town.ground, best->in)) { s.bot.way.insert(s.bot.way.end(), k.way.begin(), k.way.end()); ok = inside = true; }
                    }
                }
                Vec3 bestTo;
                float score = -1e9f;
                for (int k = 0; k < 10 && !ok; ++k) {
                    Vec3 q;
                    if (!g_town.walk.randomSpot(s.bot.pos, way == Runs ? 60.0f : 30.0f, way == Runs ? 150.0f : 80.0f, g_r, q) || !g_town.ground.settle(q, .34f, 1.0f)) continue;
                    // A straight runner stays on his street; the other one turns out of it.
                    const Vec3 d = q - s.bot.pos, a = s.bot.pos - from;
                    const float c = dot(d, a) / std::max(lengthXZ(d) * lengthXZ(a), .1f), v = c + (way == Runs ? .0f : g_town.ground.sees(s.bot.pos + Vec3(0, 1.6f, 0), q + Vec3(0, 1.6f, 0)) ? 0.0f : .8f);
                    if (v > score) { score = v; bestTo = q; }
                }
                if (!ok && score > -1e8f) s.bot.to(g_town.ground, bestTo);
                ++corners;
            }
        }
        s.frame(dt);
    }
    e.at = limit;
    return e;
}
void chases(int n) {
    const char* name[] = { "stands", "runs and runs", "turns corners, then a doorway", "straight into a shop", "walks among others when unseen" };
    const float lo[] = { 1.0f, .15f, .45f, .15f, .35f }, hi[] = { 1.0f, .90f, .95f, .85f, .95f };
    for (int way = 0; way < 5; ++way) {
        int caught = 0, out = 0, open = 0;
        float at = 0.0f, long_ = 0.0f, away = 0.0f;
        for (int k = 0; k < n; ++k) {
            const End e = chase((uint32_t)(k + 1 + 100 * way), (Way)way, PoliceAct::Assault, 1.0f / 30.0f, 13.0f, way == Stands ? 60.0f : 240.0f);
            if (g_tell) std::printf("    %s %5.1f s, seen %5.1f, stunned %d, grade %d, men %d\n", e.caught ? "caught" : "away  ", e.at, e.seen, e.stuns, e.level, e.men);
            if (e.caught) { ++caught; at += e.at; long_ = std::max(long_, e.at); } else if (e.escaped) { ++out; away += e.at; } else ++open;
        }
        std::printf("  %-32s caught %2d (after %5.1f s, at most %5.1f), away %2d (after %5.1f s), still at it %d\n", name[way], caught, at / (float)std::max(caught, 1), long_, out, away / (float)std::max(out, 1), open);
        const float share = way == Stands ? (float)caught / (float)n : (float)(out + open) / (float)n;
        check(share >= lo[way] && share <= hi[way], way == Stands ? "whoever stands is caught" : "a fair share gets away", share);
    }
}
// ---- more stars, less chance ------------------------------------------------------------------------------
void grades(int n) {
    int away[3] = {};
    const PoliceAct crime[3] = { PoliceAct::Assault, PoliceAct::Robbery, PoliceAct::Murder };
    float at[3] = {};
    for (int g = 0; g < 3; ++g) for (int k = 0; k < n; ++k) { const End e = chase((uint32_t)k + 101u, Hides, crime[g], 1.0f / 30.0f, 13.0f, 240.0f); away[g] += !e.caught; if (e.caught) at[g] += e.at; }
    std::printf("  caught after %.0f, %.0f, %.0f s\n", at[0] / (float)std::max(1, n - away[0]), at[1] / (float)std::max(1, n - away[1]), at[2] / (float)std::max(1, n - away[2]));
    std::printf("  away at two stars %d of %d, at three %d, at four %d\n", away[0], n, away[1], away[2]);
    check(away[0] >= away[1] && away[1] >= away[2] - 1 && away[2] > 0, "every star makes it harder, and none makes it hopeless", away[2]);
}
// ---- at the wheel ----------------------------------------------------------------------------------------
void wheels() {
    // Up and down Second Avenue, sixty kilometres an hour, after something loud.
    int blocks = 0, seenBlock = 0, copter = 0, copterSaw = 0, near_ = 0;
    float least = 1e9f;
    for (int k = 0; k < 6; ++k) {
        Sim s;
        const float x = k & 1 ? 200.0f : -330.0f;
        s.begin((uint32_t)k + 5u, k < 3 ? 13.0f : 23.0f, Vec3(x + 3.0f, 0, -850.0f), false);
        s.f.driving = true; s.f.carSpeed = 16.0f; s.f.carPaint = 3; s.f.carPlate = 77;
        s.bot.held = false;
        std::vector<int> was;
        float dir = 1.0f;
        bool up = false, saw = false, one = false;
        for (int i = 0; i < 30 * 95; ++i) {
            s.bot.way.clear();
            s.bot.pos.z += dir * 16.0f / 30.0f;
            if (s.bot.pos.z > 380.0f) dir = -1.0f;
            if (s.bot.pos.z < -900.0f) dir = 1.0f;
            s.bot.yaw = dir > 0 ? 0.0f : PI;
            const Vec3 at = s.bot.pos;
            if (i == 30 || i % 240 == 239) s.police.works().known({ PoliceAct::Blast, 1.0f, at, Vec3(0, 0, dir * 16.0f), PoliceLook(), i == 30, 0.0f, 1 });
            // The bot is moved by hand: its speed has to be told too.
            s.frame(0.0f);
            s.f.player = at; s.f.playerVel = Vec3(0, 0, dir * 16.0f); s.f.yaw = s.bot.yaw; s.f.look = Vec3(0, -.1f, dir); s.f.eye = at - Vec3(0, -2.2f, dir * 6.0f); s.f.seconds += 1.0 / 30.0;
            s.police.update(s.f, 1.0f / 30.0f);
            PoliceOrder o; while (s.police.take(o)) {}
            for (int l : s.police.blocked()) if (std::find(was.begin(), was.end(), l) == was.end()) {
                const Vec3 mid = (g_town.net.node(g_town.net.link(l).a).pos + g_town.net.node(g_town.net.link(l).b).pos) * .5f;
                ++blocks; one = true; least = std::min(least, lengthXZ(mid - at));
                if (s.police.works().looked(mid)) ++seenBlock;
            }
            was = s.police.blocked();
            if (const PoliceCopter* c = s.police.copter()) { up = true; if (g_town.ground.highest(c->pos, 6.0f) > c->pos.y - 4.0f) ++near_; if (s.police.works().copterSees) saw = true; }
        }
        copter += up; copterSaw += saw; (void)one;
    }
    std::printf("  %d road blocks, the nearest begun %.0f m off, %d of them in sight; the helicopter up %d of 6 times, saw him %d\n", blocks, least, seenBlock, copter, copterSaw);
    check(blocks >= 6 && seenBlock == 0 && least > 60.0f, "roads are shut ahead of him, out of his sight", blocks);
    check(copter >= 5 && copterSaw >= 4, "a helicopter comes and finds him", copterSaw);
    check(near_ == 0, "and flies over the houses, not through them", near_);
    // Red lights, before an officer and before nobody.
    int told = 0, alone = 0;
    for (int k = 0; k < 12; ++k) {
        Sim s;
        s.begin((uint32_t)k + 5u, 13.0f, Vec3(203.0f, 0, -500.0f), false);
        s.f.driving = true; s.f.carSpeed = 11.0f;
        s.people = 0;
        for (int i = 0; i < 30 * 26; ++i) {
            s.bot.pos.z += 11.0f / 30.0f;
            if (k < 6 && i % 60 == 0) for (PoliceMan& m : s.police.works().men) if (m.here && lengthXZ(m.pos - s.bot.pos) > 45.0f) s.police.works().dismiss(m.id);
            if (k < 6 && i % 60 == 0) { Vec3 p = s.bot.pos + Vec3(10.0f, 0, 34.0f); if (g_town.ground.settle(p, .34f, 4.0f)) s.police.works().enlist(PoliceRole::Beat, p, policeYaw(p, s.bot.pos)); }
            g_town.net.updateSignals(1.0f / 30.0f);
            s.f.player = s.bot.pos; s.f.playerVel = Vec3(0, 0, 11.0f); s.f.yaw = 0; s.f.look = Vec3(0, 0, 1); s.f.eye = s.bot.pos + Vec3(0, 2, -6);
            s.police.update(s.f, 1.0f / 30.0f);
            if (s.police.stars() > 0) { k < 6 ? ++told : ++alone; break; }
        }
    }
    check(told >= 4 && alone == 0, "a red light is an offence when an officer looks, and only then", told);
}
// ---- nobody inside anything ---------------------------------------------------------------------------------
void walls(int n) {
    long looked = 0, in = 0, under = 0, jumps = 0;
    double sum = 0.0;
    for (int k = 0; k < n; ++k) {
        Sim s;
        s.begin((uint32_t)k + 40u, k % 2 ? 23.0f : 14.0f, somewhere((uint32_t)k + 40u), true);
        std::map<uint32_t, Vec3> was;
        for (int i = 0; i < 30 * 70; ++i) {
            if (s.bot.there()) { Vec3 p; if (g_town.walk.randomSpot(s.bot.pos, 30, 90, g_r, p)) s.bot.to(g_town.ground, p); }
            s.bot.pace = i > 900 ? 5.5f : 1.4f;
            if (i == 900) s.police.act(PoliceAct::Shot, s.bot.pos);
            if (i == 960) { s.police.works().known({ PoliceAct::Shot, 1.0f, s.bot.pos, s.bot.vel, PoliceLook(), false, 0.0f, 1 }); }
            s.frame(1.0f / 30.0f);
            for (const PoliceMan& m : s.police.works().men) {
                if (!m.here || m.aboard || m.does == PoliceDo::Lie || m.does == PoliceDo::LieSide) continue;
                ++looked;
                if (!g_town.ground.fits(m.pos, .20f)) { if (++in < 6) std::printf("    in something: %s role %d at %.2f %.2f %.2f scene %d %s\n", m.name.c_str(), (int)m.role, m.pos.x, m.pos.y, m.pos.z, m.scene, m.scene >= 0 && s.police.works().scene(m.scene) ? s.police.sceneName(s.police.works().scene(m.scene)->kind) : ""); }
                if (m.pos.y < -30.0f) ++under;
                auto it = was.find(m.serial);
                if (it != was.end()) { const float d = lengthXZ(m.pos - it->second); if (d > .32f) ++jumps; }
                was[m.serial] = m.pos;
            }
        }
        sum += s.sum / (double)s.frames;
    }
    std::printf("  %ld bodies looked at, %.3f ms a frame\n", looked, sum / n);
    check(looked > 20000, "there was somebody to look at", (double)looked);
    check(in == 0, "nobody stands in anything", (double)in);
    check(under == 0, "nobody falls out of the world", (double)under);
    check(jumps == 0, "nobody jumps", (double)jumps);
}
// ---- a word --------------------------------------------------------------------------------------------------
void talk() {
    int warned = 0, fined = 0, bribed = 0, ran = 0;
    for (int k = 0; k < 48; ++k) {
        Sim s;
        const Vec3 at = somewhere((uint32_t)k + 7u);
        s.begin((uint32_t)k + 7u, 12.0f, at, false);
        s.frame(1.0f / 30.0f);
        Vec3 p;
        for (int j = 0; j < 200; ++j) if (g_town.walk.randomSpot(at, 5.0f, 12.0f, g_r, p) && g_town.ground.settle(p, .34f, 1.0f) && g_town.ground.shown(p + Vec3(0, 1.6f, 0), at) > 0.0f) break;
        s.police.works().enlist(PoliceRole::Beat, p, policeYaw(p, at));
        s.police.act(PoliceAct::Litter, at);
        bool asked = false;
        const int pick = k % 4;
        const int cash = s.f.cash;
        for (int i = 0; i < 30 * 45; ++i) {
            if (!s.police.choices().empty() && !asked) { asked = true; if (pick < 3) s.f.choice = pick; else { s.bot.pace = 6.0f; Vec3 q; if (g_town.walk.randomSpot(s.bot.pos, 40, 80, g_r, q)) s.bot.to(g_town.ground, q); } }
            s.frame(1.0f / 30.0f);
            if (s.police.stance() == PoliceStance::Hunt && pick == 3) { ++ran; break; }
            if (s.police.stance() == PoliceStance::Cuffs && pick == 2) { ++bribed; break; }
        }
        if (pick < 2) { if (s.f.cash < cash) ++fined; else if (s.police.works().file.warnings) ++warned; }
        if (!asked) std::printf("    nobody asked him, seed %d\n", k);
    }
    std::printf("  a warning %d, a fine %d; of 12 bribes %d end in cuffs; of 12 who run %d are run after\n", warned, fined, bribed, ran);
    check(warned >= 4 && fined >= 4 && warned + fined >= 22, "sorry is worth something, and not always", warned / 24.0);
    check(bribed >= 11, "nobody is for sale", bribed); check(ran >= 11, "who walks away from a word is wanted", ran);
}
// ---- the telephone -----------------------------------------------------------------------------------------------
void call() {
    int known = 0, quiet = 0, lookOk = 0;
    float at = 0.0f, first = 1e9f;
    for (int k = 0; k < 40; ++k) {
        Sim s;
        s.begin((uint32_t)k + 300u, 12.0f, somewhere((uint32_t)k + 300u), false);
        s.frame(1.0f / 30.0f);
        if (k >= 20) { s.people = 0; s.crowd.clear(); s.f.coat = 4; s.frame(1.0f / 30.0f); }
        s.police.act(PoliceAct::Assault, s.bot.pos);
        for (float t = 0; t < 40.0f; t += 1.0f / 30.0f) {
            s.frame(1.0f / 30.0f);
            if (s.police.stars() > 0) { ++known; at += t; first = std::min(first, t); lookOk += s.police.works().look.coat == 1; if (k >= 20) ++quiet; break; }
        }
    }
    std::printf("  of 20 before a crowd %d are known, after %.1f s, the soonest %.1f; before nobody %d; the coat is told in %d\n", known - quiet, at / (float)std::max(known, 1), first, quiet, lookOk);
    check(known - quiet >= 13, "somebody rings up", known - quiet);
    check(first > 9.0f, "and it takes its time", first);
    check(quiet == 0, "what nobody saw nobody knows", quiet);
}
// ---- the desk and the cell -------------------------------------------------------------------------------------------
void cell() {
    for (int way = 0; way < 3; ++way) {
        Sim s;
        const Vec3 at = somewhere(12u + (uint32_t)way);
        s.begin(12u + (uint32_t)way, 15.0f, at, false);
        s.f.cash = way == 0 ? 3000 : 40;
        s.frame(1.0f / 30.0f);
        s.police.works().file.add(PoliceAct::Assault, 1.0f);
        s.police.works().arrest(-1);
        const char* name[] = { "pays", "offers money, then sits", "calls a friend, then sits" };
        bool desk = false, inCell = false, tried = false;
        float t = 0.0f, dark = 0.0f;
        for (; t < 120.0f; t += 1.0f / 30.0f) {
            const auto& c = s.police.choices();
            if (!c.empty()) {
                desk = true;
                int pick = -1;
                for (size_t i = 0; i < c.size(); ++i) {
                    if (way == 0 && c[i][0] == 'P') pick = (int)i;
                    if (way == 1 && c[i][0] == (tried ? 'S' : 'L')) pick = (int)i;
                    if (way == 2 && c[i][0] == (tried ? 'S' : 'T')) pick = (int)i;
                }
                tried = true;
                s.f.choice = pick;
            }
            s.frame(1.0f / 30.0f);
            inCell |= s.police.stance() == PoliceStance::Cell;
            dark = std::max(dark, s.police.fade());
            if (t > 5.0f && !s.police.holding() && s.police.fade() <= 0.0f) break;
        }
        std::printf("  %-28s out after %.0f s, paid %d, %.1f hours\n", name[way], t, s.paid, s.hours);
        check(t < 100.0f && desk && dark >= 1.0f && !s.bot.held && lengthXZ(s.bot.pos - s.police.works().street) < 1.0f, "he is on the street again, his own man");
        check(way == 0 ? s.paid > 0 && !inCell : inCell && s.hours > 4.0f && s.paid == 0, "and it went as he chose");
        check(s.police.charges().empty(), "with nothing left against him");
    }
}
// ---- fast and slow machines ----------------------------------------------------------------------------------------------
void frames() {
    const float step[] = { 1.0f / 144.0f, 1.0f / 60.0f, 1.0f / 30.0f, 1.0f / 17.0f };
    float lo = 1e9f, hi = 0.0f;
    for (float dt : step) {
        int caught = 0;
        float at = 0.0f;
        for (int k = 0; k < 14; ++k) { const End e = chase((uint32_t)k + 1u, k % 2 ? Stands : Hides, PoliceAct::Assault, dt, 13.0f, 90.0f); if (e.caught) { ++caught; at += e.at; } }
        std::printf("  %3.0f frames a second: %d of 14 caught, after %.1f s\n", 1.0f / dt, caught, at / (float)std::max(caught, 1));
        lo = std::min(lo, (float)caught); hi = std::max(hi, (float)caught);
    }
    check(hi - lo <= 4.0f && lo >= 7.0f, "as many are caught on a slow machine as on a quick one", hi - lo);
}
// ---- every small thing comes to its end --------------------------------------------------------------------------------------
void scenes(const char* only) {
    CityPolice names;
    for (int kind = 0; kind < names.sceneKinds(); ++kind) {
        const std::string key = names.sceneName(kind);
        if (key == "called" || (only && key != only)) continue;
        int began = 0, ended = 0;
        size_t said = 0;
        float longest = 0.0f;
        for (int k = 0; k < 5; ++k) {
            Sim s;
            const bool night = key == "doors" || key == "drunk" || key == "sleeper" || key == "paint" || key == "brawl";
            Vec3 at = somewhere((uint32_t)k * 3u + 60u);
            if (key == "riders") { at = Vec3(-280.0f + 40.0f * (float)k, 0, 402.0f); g_town.ground.settle(at, .34f, 6.0f); }
            s.begin((uint32_t)k + 60u, night ? 23.5f : 12.0f, at, false);
            s.frame(1.0f / 30.0f);
            if (!s.police.begin(kind, at)) continue;
            if (key == "riders") s.bot.pos = Vec3(-195.0f, 0, 560.0f);
            ++began;
            size_t was = 0;
            for (float t = 0; t < 420.0f; t += 1.0f / 20.0f) {
                s.frame(1.0f / 20.0f);
                const size_t now = s.police.lines().size();
                if (now > was) said += now - was;
                was = now;
                if (s.police.finished(kind)) { ++ended; longest = std::max(longest, t); break; }
                if (!s.police.running()) { bool any = false; for (const auto& c : s.police.works().scenes) any |= c->finished; if (!any && s.police.works().scenes.empty()) break; }
            }
        }
        std::printf("  %-10s began %d, ended %d, at most %3.0f s, %3d lines\n", key.c_str(), began, ended, longest, (int)said);
        check(began >= 3 && ended >= began - 1, key.c_str(), ended);
    }
}
void hurts() {
    Sim s;
    const Vec3 at = somewhere(5);
    s.begin(5, 12.0f, at, false);
    s.people = 8;
    s.frame(1.0f / 30.0f);
    s.crowd[0].pos = at + Vec3(6, 0, 0); g_town.ground.settle(s.crowd[0].pos, .3f, 2.0f); s.crowd[0].hurt = true;
    Vec3 got;
    bool helped = false;
    float t = 0.0f;
    for (; t < 120.0f && !helped; t += 1.0f / 30.0f) { s.frame(1.0f / 30.0f); if (s.police.takeHelped(got)) helped = lengthXZ(got - s.crowd[0].pos) < 2.0f; }
    std::printf("  medics are done after %.0f s\n", t);
    check(helped, "somebody of the crowd who is hurt is seen to");
    // A shot at an officer.
    Vec3 p = at + Vec3(0, 0, 5);
    g_town.ground.settle(p, .34f, 3.0f);
    const int id = s.police.works().enlist(PoliceRole::Beat, p, 0);
    float d = 0.0f;
    const Vec3 eye = at + Vec3(0, 1.5f, 0);
    check(s.police.ray(eye, normalize(p + Vec3(0, 1.1f, 0) - eye), 60.0f, d) == id, "a ray finds him", d);
    s.police.hurt(id, 40.0f, Vec3(0, 0, 60), true);
    for (int i = 0; i < 60; ++i) s.frame(1.0f / 30.0f);
    check(s.police.stars() >= 3, "and they mind", s.police.stars());
}
void saves() {
    Sim s;
    s.begin(9, 12.0f, somewhere(9), false);
    s.frame(.03f);
    PoliceWorks& w = s.police.works();
    w.file.add(PoliceAct::Robbery, 1.0f); w.file.add(PoliceAct::Shot, .7f); w.file.add(PoliceAct::Shot, .7f); w.file.arrests = 2; w.file.owed = 145; w.look.coat = 5; w.look.sure = .5f;
    const std::string a = s.police.save();
    CityPolice other;
    check(other.load(a) && other.save() == a, "what is saved comes back the same");
    int bad = 0;
    for (size_t i = 0; i < a.size(); ++i) { std::string b = a.substr(0, i); if (other.load(b) && i < a.size() - 2) ++bad; b = a; b[i] = '~'; const std::string was = other.save(); if (!other.load(b) && other.save() != was) ++bad; }
    check(bad == 0 && !other.load("") && !other.load("something else"), "nonsense changes nothing", bad);
}
void cost() {
    // A full evening: the town at work, and then five stars.
    for (int part = 0; part < 2; ++part) {
        Sim s;
        s.begin(77, 19.5f, somewhere(3), true);
        s.people = 90;
        for (int i = 0; i < 60 * (part ? 60 : 90); ++i) {
            if (s.bot.there()) { Vec3 p; if (g_town.walk.randomSpot(s.bot.pos, 30, 90, g_r, p)) s.bot.to(g_town.ground, p); }
            s.bot.pace = part ? 6.2f : 1.4f;
            if (part && i % 1200 == 60) { s.police.works().known({ PoliceAct::Blast, 1.0f, s.bot.pos, s.bot.vel, PoliceLook(), true, 0.0f, 1 }); s.police.works().known({ PoliceAct::KillOfficer, 1.0f, s.bot.pos, s.bot.vel, PoliceLook(), true, 0.0f, 1 }); }
            if (part && s.bot.held) { s.police.forget(); s.bot.held = false; }
            s.frame(1.0f / 60.0f);
        }
        std::sort(s.all.begin(), s.all.end());
        int here = 0;
        for (const PoliceMan& m : s.police.works().men) here += m.here;
        std::printf("  %s: %.3f ms a frame, 99 of 100 under %.3f, worst %.2f; %d people at the end\n", part ? "five stars" : "an evening", s.sum / (double)s.frames, s.all[(size_t)((double)s.all.size() * .99)], s.worst, here);
        check(s.sum / (double)s.frames < .3, "under 0.3 ms a frame", s.sum / (double)s.frames);
    }
}
}

int main(int argc, char** argv) {
    g_town.build();
    g_tell = argc > 3;
    auto on = [&](const char* n) { return argc < 2 || !std::strcmp(argv[1], n); };
    const int n = argc > 2 ? std::atoi(argv[2]) : 20;
    const double t0 = nowMs();
    if (on("save")) { std::printf("saved and loaded\n"); saves(); }
    if (on("talk")) { std::printf("a word\n"); talk(); }
    if (on("call")) { std::printf("the telephone\n"); call(); }
    if (on("cell")) { std::printf("the desk\n"); cell(); }
    if (on("hurt")) { std::printf("the hurt\n"); hurts(); }
    if (on("chase")) { std::printf("chases, %d of each\n", n); chases(n); }
    if (on("stars")) { std::printf("stars\n"); grades(argc > 2 ? n : 16); }
    if (on("wheels")) { std::printf("at the wheel\n"); wheels(); }
    if (on("walls")) { std::printf("walls\n"); walls(6); }
    if (on("frame")) { std::printf("frame rates\n"); frames(); }
    if (on("scenes")) { std::printf("small scenes\n"); scenes(argc > 2 && argv[2][0] > '9' ? argv[2] : nullptr); }
    if (on("cost")) { std::printf("cost\n"); cost(); }
    std::printf("%.1f s; ", (nowMs() - t0) * .001);
    return verdict();
}
