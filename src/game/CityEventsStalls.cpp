// Where things are sold, played and pretended: a street fair, a market, lantern night by
// the sea, and a film being made of a street that looks just like this one.
#include "CityEventsStage.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace cityevent {
namespace {
const Vec3 kWarm(1.0f, .72f, .40f);

// A stall with its keeper behind and somebody choosing in front. `face`: the way the counter looks.
void stall(EventStage& st, uint32_t id, EventThing w, const Vec3& l, float face, float up, bool dark) {
    st.thing(w, l, face, up);
    if (up < .9f) return;
    const float s = std::sin(face), c = std::cos(face);
    auto in = [&](float x, float z) { return l + Vec3(c * x + s * z, 0, -s * x + c * z); };
    const bool side = std::fabs(s) > .7f;
    const Vec3 mid = in(0, .35f) + Vec3(0, .44f, 0);
    st.solid(mid, side ? .36f : 1.45f, .44f, side ? 1.45f : .36f);
    static const FolkAct keep[3] = { FolkAct::Counter, FolkAct::Till, FolkAct::Wipe };
    if (EventPerson* e = st.who(id, in(.35f * both(id, 1), -.42f), face, keep[id % 3])) { e->fit.table = .885f; e->fit.tableAt = .40f; }
    // Two at most in front, and not at every stall.
    for (int k = 0; k < 2; ++k) {
        const uint32_t who = id + 1 + (uint32_t)k;
        if (unit(st.plan.seed ^ who, 5) > .62f) continue;
        static const FolkAct look[4] = { FolkAct::Bags, FolkAct::Wait, FolkAct::OnHips, FolkAct::Gaze };
        st.who(who, in(k ? .75f : -.65f, 1.22f), face + PI + .3f * both(who, 2), look[mix(who) % 4]);
    }
    if (dark && (id / 10) % 2 == 0) st.light(in(0, .4f) + Vec3(0, 2.2f, 0), kWarm, 55.0f, 8.0f);
}

// People going up one side of a place and down the other.
void strollers(EventStage& st, uint32_t id, const Lap& lap, const Vec3& mid, int n, float v) {
    const float L = lap.length();
    for (int i = 0; i < n; ++i) {
        const float s = L * ((float)i + .5f * unit(st.plan.seed, id + (uint32_t)i)) / (float)n + v * std::max(0.0f, st.tau);
        Vec3 p;
        float yaw;
        lap.at(s, p, yaw);
        static const FolkCarry carry[5] = { FolkCarry::Free, FolkCarry::Bag, FolkCarry::Cup, FolkCarry::Free, FolkCarry::Phone };
        EventPerson* e = st.who(id + (uint32_t)i, p + mid, yaw, FolkAct::Stand, EventPose::Walk);
        if (e) { e->travel = s; e->speed = v; e->settle = 0; e->carry = carry[mix(id, (uint32_t)i) % 5]; }
    }
}

void flags(EventStage& st, const Vec3& l, float high, float half, float up) {
    if (up < .3f) return;
    for (float x : { -half, half }) st.span(EventThing::Rope, l + Vec3(x, 0, 0), l + Vec3(x, high * up, 0), .07f);
    Mat4 m = st.pose(l + Vec3(0, high * up, 0), 0, .10f * st.wave(.4f, l.z * .1f));
    for (int k = 0; k < 3; ++k) m.m[0][k] *= half / 7.0f;
    st.thing(EventThing::Bunting, m);
}

void stageBand(EventStage& st, uint32_t id, const Vec3& l, float face, float up, bool play) {
    st.thing(EventThing::Stage, l, face, up);
    if (up < .95f) return;
    const float s = std::sin(face), c = std::cos(face);
    auto in = [&](float x, float z) { return l + Vec3(c * x + s * z, .60f, -s * x + c * z); };
    st.solid(l + Vec3(0, .30f, 0), std::fabs(s) > .7f ? 2.2f : 3.6f, .30f, std::fabs(s) > .7f ? 3.6f : 2.2f);
    static const FolkAct acts[4] = { FolkAct::Guitar, FolkAct::Violin, FolkAct::Sax, FolkAct::Buckets };
    static const CityVoiceKind sounds[3] = { CityVoiceKind::Violin, CityVoiceKind::Sax, CityVoiceKind::Buckets };
    for (int i = 0; i < 4; ++i) {
        const Vec3 p = in(-2.2f + 1.5f * (float)i, i == 3 ? -.6f : .4f);
        EventPerson* e = st.who(id + (uint32_t)i, p, face, play ? acts[i] : FolkAct::Stand);
        if (e) { e->raised = 1; if (acts[i] == FolkAct::Buckets && play) { e->fit.seat = .235f; st.thing(EventThing::Crate, p, face); } }
        if (play && i) st.noise(sounds[i - 1], p + Vec3(0, 1.2f, 0), .9f);
    }
}

// The tower with a bell. Returns how near the puck is to the bell: strike then.
void strongMan(EventStage& st, uint32_t id, const Vec3& l, float face, float up) {
    st.thing(EventThing::Striker, l, face, up);
    if (up < .95f) return;
    const float s = std::sin(face), c = std::cos(face);
    auto in = [&](float x, float z) { return l + Vec3(c * x + s * z, 0, -s * x + c * z); };
    st.solid(l + Vec3(0, 2.4f, 0), .3f, 2.4f, .3f);
    // The puck goes up and down by itself like a pendulum; it is a game of when, not of how hard.
    const float a = .5f - .5f * st.wave(.42f), y = st.done >= 1 ? 4.45f : .35f + 4.0f * a;
    st.thing(EventThing::StrikerPuck, st.pose(in(0, .12f) + Vec3(0, y, 0), face));
    if (st.running()) {
        st.beat = saturate((a - .5f) / .42f);
        st.spots.push_back({ st.site.p(in(0, 1.75f).x, 0, in(0, 1.75f).z), 1.5f, true });
    }
    if (EventPerson* e = st.who(id, in(1.6f, .8f), face + .5f, FolkAct::Stand, st.running() ? EventPose::Shout : EventPose::Folk)) (void)e;
    if (st.done >= 1 && st.running()) st.flutter(EventThing::ConfettiA, EventThing::ConfettiB, in(0, 1.5f), 1.5f, 4.5f, 6, 1.4f);
}
bool evening(const EventStage& st) { return st.feed.hour > 18.2f || st.feed.hour < 6.8f; }

}

// ================================================================ the street fair
bool prepareStreetFair(EventSite& s, const EventGround& g, int which) {
    static const struct { Vec3 a, b; const char* name; } at[4] = {
        { { 200, 0, -720 }, { 430, 0, -720 }, "13th Street" }, { { -330, 0, -400 }, { -60, 0, -400 }, "17th Street" },
        { { -60, 0, 160 }, { 200, 0, 160 }, "24th Street" }, { { 2160, 0, -190 }, { 2372, 0, -190 }, "Kings, behind the docks" } };
    if (which >= 4 || !street(s, g, at[which].a, at[which].b, 11.0f, at[which].name)) return false;
    lineUp(s, g, 8.4f, 5.0f, -40, 40, 5501u + (uint32_t)which);
    return true;
}
void stageStreetFair(EventStage& st) {
    const bool dark = evening(st);
    static const EventThing kinds[4] = { EventThing::StallFruit, EventThing::StallGames, EventThing::StallCloth, EventThing::StallBread };
    const int n = 18;
    for (int i = 0; i < n; ++i) {
        const float x = i & 1 ? 5.2f : -5.2f, z = -26.0f + 6.2f * (float)(i / 2) + (i & 1 ? 1.4f : 0.0f);
        stall(st, 100u + 10u * (uint32_t)i, kinds[(i * 3 + i / 4) % 4], Vec3(x, 0, z), x > 0 ? -HALF_PI : HALF_PI, st.up(i, n), dark);
    }
    for (int i = 0; i < 5; ++i) flags(st, Vec3(0, 0, -28.6f + 12.4f * (float)i), 5.2f, 6.9f, st.up(i, 5));
    stageBand(st, 400, Vec3(0, 0, -38.5f), 0, st.up(0, 3), st.running());
    strongMan(st, 420, Vec3(0, 0, 38.5f), PI, st.up(2, 3));
    // A knot of listeners, and those who came to stroll.
    for (int i = 0; i < 9; ++i) st.who(430u + (uint32_t)i, Vec3(-3.2f + .8f * (float)i + .2f * both((uint32_t)i, 4), 0, -33.6f + .9f * (float)(i % 2) + .25f * both((uint32_t)i, 5)), PI + .1f * both((uint32_t)i, 6), i % 3 == 0 ? FolkAct::Clap : i % 3 == 1 ? FolkAct::ArmsFolded : FolkAct::Stand);
    strollers(st, 450, Lap{ 26.0f, 1.9f }, Vec3(0, 0, 1.5f), 15, .85f);
    st.talkers(480, Vec3(0, 0, 9.0f), .6f); st.talkers(482, Vec3(-.2f, 0, -14.0f), -.4f);
    st.crowd(.5f, 1.6f);
    if (!st.running()) return;
    st.noise(CityVoiceKind::MarketCall, Vec3(4, 1.6f, -12), .8f, 0);
    st.noise(CityVoiceKind::MarketCall, Vec3(-4, 1.6f, 16), .7f, 1);
    for (float z : { -20.0f, 4.0f, 26.0f }) st.noise(CityVoiceKind::Murmur, Vec3(0, 1.6f, z), 1.0f);
}

// ================================================================ the farmers' market
bool prepareFarmersMarket(EventSite& s, const EventGround& g, int which) {
    static const struct { Vec3 a, b; const char* name; } at[4] = {
        { { 200, 0, -800 }, { 430, 0, -800 }, "12th Street" }, { { -330, 0, 800 }, { -60, 0, 800 }, "32nd Street" },
        { { 200, 0, 0 }, { 430, 0, 0 }, "22nd Street" }, { { 2160, 0, -300 }, { 2372, 0, -300 }, "Kings, by the docks" } };
    if (which >= 4 || !street(s, g, at[which].a, at[which].b, 8.5f, at[which].name)) return false;
    for (float z = -34; z <= 34; z += 2) for (float x : { -4.2f, 4.2f }) if (!g.free(s.p(x, 0, z), .35f)) return false;
    lineUp(s, g, 6.2f, 5.0f, -30, 30, 6601u + (uint32_t)which);
    return true;
}
void stageFarmersMarket(EventStage& st) {
    static const EventThing kinds[3] = { EventThing::StallFruit, EventThing::StallBread, EventThing::StallFruit };
    const int n = 12;
    for (int i = 0; i < n; ++i) {
        const float x = i & 1 ? 3.15f : -3.15f, z = -14.0f + 6.0f * (float)(i / 2) + (i & 1 ? 2.2f : 0.0f);
        stall(st, 100u + 10u * (uint32_t)i, kinds[(i / 2 + i) % 3], Vec3(x, 0, z), x > 0 ? -HALF_PI : HALF_PI, st.up(i, n), false);
        if (i % 4 == 1) st.thing(EventThing::Pumpkins, Vec3(x + .1f, 0, z + 2.6f), -HALF_PI, st.up(i, n));
    }
    // The lorry came in by the open end and stands with its tail to the stalls.
    const float in = st.phase == EventPhase::Closing ? 0.0f : 1.0f;
    if (in > 0) {
        st.wagon(WagonKind::BoxLorry, Vec3(0, 0, -29.5f), PI, 1.0f, false, 2);
        st.solid(Vec3(0, 1.5f, -29.5f), 1.2f, 1.5f, 3.9f);
    }
    for (int i = 0; i < 7 - st.play.got - (st.play.carrying ? 1 : 0); ++i) st.thing(EventThing::Crate, Vec3(-1.0f + .72f * (float)(i % 4), i > 3 ? .26f : 0.0f, -23.9f), .06f * both((uint32_t)i), st.up(0, 2));
    st.who(300, Vec3(1.9f, 0, -24.4f), .5f, FolkAct::OnHips);
    st.who(301, Vec3(-2.1f, 0, -25.0f), 1.2f, FolkAct::Paper);
    st.spots.push_back({ st.site.p(-.3f, 0, -22.7f), 1.7f, st.running() });
    static const float to[3][2] = { { -1.6f, -8.0f }, { 1.6f, .2f }, { -1.6f, 10.0f } };
    for (int k = 0; k < 3; ++k) {
        const bool got = st.play.mask & (2u << k);
        st.spots.push_back({ st.site.p(to[k][0], 0, to[k][1]), 1.6f, st.running() && !got });
        const Vec3 l(to[k][0] * 1.32f, 0, to[k][1] + 1.75f * (k == 1 ? -1.0f : 1.0f));
        if (got) st.thing(EventThing::Crate, l, HALF_PI);
        else if (st.running()) st.thing(EventThing::LandingMark, l, 0, 1, .22f);
    }
    if (st.play.carrying && st.running()) {
        const Vec3 a = normalizeSafe(Vec3(st.feed.aim.x, 0, st.feed.aim.z), Vec3(0, 0, 1));
        st.thing(EventThing::Crate, nykit::pose(st.feed.player + a * .42f + Vec3(0, .92f, 0), std::atan2(a.x, a.z)));
    }
    strollers(st, 450, Lap{ 15.0f, .75f }, Vec3(0, 0, 3.0f), 9, .75f);
    st.crowd(.35f, 1.6f);
    if (!st.running()) return;
    st.noise(CityVoiceKind::MarketCall, Vec3(2.5f, 1.6f, -6), .8f, 0);
    st.noise(CityVoiceKind::MarketCall, Vec3(-2.5f, 1.6f, 12), .7f, 1);
    st.noise(CityVoiceKind::Murmur, Vec3(0, 1.6f, 4), 1.1f);
}

// ================================================================ lantern night
bool prepareFairNight(EventSite& s, const EventGround& g, int which) {
    static const Vec3 at[3] = { { 2052, 0, -757 }, { 2116, 0, -757 }, { 2300, 0, -777 } };
    if (which >= 3) return false;
    Vec3 p = at[which];
    for (float d : { 0.0f, 1.5f, -1.5f }) if (clearing(s, g, p + Vec3(0, 0, d), PI, 11.8f, 12.6f)) { nameSite(s, which == 2 ? "Kings fair, the east end" : "Kings fair, by the boardwalk"); return true; }
    return false;
}
void stageFairNight(EventStage& st) {
    const bool near_ = st.sees(st.site.at, 330.0f);
    if (near_) {
        stageBand(st, 100, Vec3(0, 0, -9.6f), 0, st.up(0, 4), st.running());
        for (int i = 0; i < 4; ++i) {
            const float x = i & 1 ? 9.8f : -9.8f, z = i & 2 ? 4.4f : -1.6f;
            stall(st, 120u + 20u * (uint32_t)i, i == 1 ? EventThing::StallBread : EventThing::StallGames, Vec3(x, 0, z), x > 0 ? -HALF_PI : HALF_PI, st.up(1, 4), true);
        }
        for (int i = 0; i < 3; ++i) flags(st, Vec3(0, 0, -5.0f + 7.5f * (float)i), 5.0f, 7.0f, st.up(2, 4));
        for (int i = 0; i < 8; ++i) {
            const Vec3 l(-2.4f + 1.6f * (float)(i % 4), 0, -4.4f + 1.9f * (float)(i / 4));
            st.who(210u + (uint32_t)i, l, st.wave(.03f, .13f * (float)i) * 2.0f, st.running() ? FolkAct::Dance : FolkAct::Stand);
        }
        st.talkers(230, Vec3(-6.6f, 0, -5.6f), .5f); st.talkers(232, Vec3(6.4f, 0, 10.6f), 1.2f);
        for (int i = 0; i < 4; ++i) st.light(Vec3(i & 1 ? 6.0f : -6.0f, 4.4f, i & 2 ? 5.0f : -4.0f), i % 3 ? kWarm : Vec3(1, .45f, .35f), 130.0f, 13.0f);
        if (st.running()) { st.noise(CityVoiceKind::Murmur, Vec3(0, 1.6f, 0), 1.2f); st.noise(CityVoiceKind::Playground, Vec3(0, 1.6f, 8), .5f); }
    }
    // Three tables; whoever lights a lantern lets it go.
    int lit = 0;
    for (int k = 0; k < 3; ++k) {
        const Vec3 l(-5.0f + 5.0f * (float)k, 0, 9.0f);
        const bool got = st.play.mask & (1u << k);
        lit += got;
        if (!near_) continue;
        st.thing(EventThing::LanternTable, l, 0, st.up(3, 4));
        if (st.up(3, 4) > .9f) st.solid(l + Vec3(0, .36f, 0), .9f, .36f, .38f);
        st.who(240u + (uint32_t)k, l + Vec3(.2f, 0, -.72f), 0, FolkAct::Wipe);
        if (st.running()) { st.spots.push_back({ st.site.p(l.x, 0, l.z + 1.05f), 1.5f, !got }); st.light(l + Vec3(0, 1.3f, 0), Vec3(1, .6f, .25f), 40.0f, 6.0f); }
        if (st.running() && !got) st.thing(EventThing::PaperLantern, l + Vec3(0, .86f, 0), 0, 1, .8f);
    }
    if (st.run < 0) return;
    // They go up one after another and out over the water, small lights for a kilometre.
    const int n = 14 + 14 * lit;
    const float life = 46.0f, stop = st.secs(st.plan.clear - st.plan.run);
    for (int i = 0; i < n; ++i) {
        const double c = st.t / life + (double)i / n;
        const uint32_t h = (uint32_t)(int64_t)std::floor(c) * 211u + (uint32_t)i;
        const float s = (float)(c - std::floor(c)) * life;
        if (s > st.run || st.run - s > stop) continue;
        const Vec3 from = st.site.p(-5.0f + 5.0f * (float)(h % 3) + .5f * both(h, 1), 1.9f, 9.0f + 1.0f);
        Vec3 p = from + Vec3(0, 1.25f * s, 0) + (Vec3(0, 0, -.55f) + st.feed.wind * .30f) * (s * smoothstep01(s / 12.0f));
        p = p + Vec3(std::sin(s * .5f + (float)i), 0, std::cos(s * .4f + (float)i)) * (.35f * saturate(s / 4));
        if (st.feed.rain > .5f) continue;                            // paper: not in a downpour
        const float size = s > life - 4 ? std::max((life - s) / 4.0f, .02f) : 1.0f;
        st.thing(EventThing::PaperLantern, nykit::pose(p, .3f * s, .06f * std::sin(s), 0, 1.35f * size));
    }
}

// ================================================================ the film
bool prepareFilmShoot(EventSite& s, const EventGround& g, int which) {
    static const struct { Vec3 a, b; const char* name; } at[4] = {
        { { -60, 0, -400 }, { 200, 0, -400 }, "17th Street" }, { { 430, 0, 800 }, { 630, 0, 800 }, "32nd Street" },
        { { -600, 0, 400 }, { -330, 0, 400 }, "27th Street" }, { { 2160, 0, 30 }, { 2372, 0, 30 }, "Kings, among the brownstones" } };
    if (which >= 4 || !street(s, g, at[which].a, at[which].b, 8.5f, at[which].name)) return false;
    lineUp(s, g, 6.3f, 1.5f, -30, -19, 7701u + (uint32_t)which);
    lineUp(s, g, 6.3f, 1.5f, 19, 30, 7751u + (uint32_t)which);
    return true;
}
void stageFilmShoot(EventStage& st) {
    // One take: everybody back to their marks, quiet, action, cut.
    const float period = 30.0f, c = st.running() ? std::fmod(st.run, period) : 0.0f, act = 8.0f, cut = 25.0f;
    const bool take = st.running() && c > act && c < cut;
    const float along = take ? (c - act) / (cut - act) : 0.0f, dolly = -5.0f + 9.0f * smoothstep01(take ? along : c >= cut ? 1.0f - (c - cut) / (period - cut) : 0.0f);
    st.beat = take ? 1.0f : 0.0f;
    const bool set = st.up() > .9f;
    for (int i = 0; i < 2; ++i) st.thing(EventThing::Track, Vec3(1.35f, 0, -3.2f + 6.0f * (float)i), 0, st.up(0, 4));
    st.thing(EventThing::FilmCamera, st.pose(Vec3(1.35f, .075f, dolly), -HALF_PI, 0, 0, std::max(st.up(1, 4), .03f)));
    if (st.up(1, 4) > .9f) {
        st.solid(Vec3(1.35f, .7f, dolly), .75f, .7f, .45f);
        if (EventPerson* e = st.who(100, Vec3(1.35f + 1.05f, 0, dolly), -HALF_PI, FolkAct::Stand, EventPose::Film)) { e->travel = 0; }
    }
    // Lamps along the far side, looking over the rails at the walkers.
    for (int i = 0; i < 3; ++i) {
        const Vec3 l(3.4f, 0, -7.5f + 7.5f * (float)i);
        const bool on = st.running() && c > 3.0f;
        st.thing(on ? EventThing::FilmLampLit : EventThing::FilmLamp, l, -HALF_PI - .25f + .25f * (float)i, st.up(1 + i, 5));
        if (st.up(1 + i, 5) > .9f) st.solid(l + Vec3(0, .7f, 0), .35f, .7f, .35f);
        if (on) { EventLight e; e.pos = st.site.p(l.x - .3f, 2.9f, l.z); e.color = Vec3(1, .95f, .85f); e.power = 520; e.range = 16; e.dir = normalize(st.site.right() * -1.0f + Vec3(0, -.38f, 0)); e.outerDeg = 38; st.out.lights.push_back(e); }
    }
    st.thing(EventThing::Reflector, Vec3(-.4f, 0, 10.6f), PI - .4f, st.up(3, 5));
    // The crane swings slowly over all of it.
    const Vec3 base(1.6f, 0, -14.0f);
    st.thing(EventThing::CraneBase, base, 0, st.up(2, 4));
    if (st.up(2, 4) > .95f) {
        st.thing(EventThing::CraneArm, st.pose(base + Vec3(0, 1.98f, 0), -.18f + .16f * st.wave(.03f), .24f + .10f * st.wave(.045f, .2f)));
        st.solid(base + Vec3(0, .9f, 0), .75f, .9f, .85f);
        st.who(101, base + Vec3(-.9f, 0, -2.6f), .1f, FolkAct::Stand, EventPose::Signal);
    }
    // Whoever says it, on a chair, and those who write it down.
    for (int i = 0; i < 3; ++i) st.thing(EventThing::FoldChair, Vec3(3.6f, 0, 2.6f + 1.1f * (float)i), -HALF_PI, st.up(3, 4));
    if (set) for (int i = 0; i < 2; ++i) if (EventPerson* e = st.who(102u + (uint32_t)i, Vec3(3.6f, 0, 2.6f + 2.2f * (float)i), -HALF_PI, i ? FolkAct::SitPaper : FolkAct::Sit)) { e->fit.seat = .47f; e->raised = 0; }
    if (EventPerson* e = st.who(104, Vec3(2.5f, 0, 8.6f), -2.0f, FolkAct::Stand, EventPose::Direct)) e->hold = Vec3(.4f, 1.3f, 4.0f);
    if (EventPerson* e = st.who(105, Vec3(-.1f, 0, .4f), -HALF_PI, FolkAct::Stand, EventPose::Boom)) e->hold = Vec3(0, 2.35f, 3.0f);
    // The walkers: up the pavement's edge on the word, back again after it.
    for (int i = 0; i < 4; ++i) {
        const float v = 1.05f, from = -8.6f - 1.25f * (float)i, way = v * (cut - act), x = -3.9f - .35f * (float)(i % 2);
        const float back = clampf((c - cut) * 2.6f + 0.0f, 0, way);
        const uint32_t id = 110u + (uint32_t)i;
        EventPerson* e = st.who(id, Vec3(x, 0, take ? from + v * (c - act) : c >= cut ? from + way - back : from), c >= cut ? PI : 0, i & 1 ? FolkAct::Phone : FolkAct::Wait);
        if (e && (take || (c >= cut && back < way))) { e->pose = EventPose::Walk; e->travel = take ? v * (c - act) : back; e->speed = take ? v : 2.6f; e->settle = 0; e->carry = i == 1 ? FolkCarry::Case : i == 2 ? FolkCarry::Umbrella : FolkCarry::Free; }
    }
    const Vec3 a(-2.55f, 0, -7.0f), b(-2.55f, 0, 7.0f);
    st.thing(EventThing::LandingMark, a, 0, st.up(3, 4), .28f);
    st.thing(EventThing::LandingMark, b, 0, st.up(3, 4), .28f);
    st.spots.push_back({ st.site.p(a.x, 0, a.z), 1.3f, st.running() });
    st.spots.push_back({ st.site.p(b.x, 0, b.z), 1.6f, st.running() });
    if (st.phase != EventPhase::Closing) for (float z : { -32.0f, 31.0f }) {
        st.wagon(z < 0 ? WagonKind::BoxLorry : WagonKind::FoodTruck, Vec3(2.2f, 0, z), z < 0 ? 0 : PI, 0, false, 1);
        st.solid(Vec3(2.2f, 1.5f, z), 1.2f, 1.5f, 3.9f);
    }
    st.crowd(.7f, 1.6f);
    if (!take) st.noise(CityVoiceKind::Murmur, Vec3(2.5f, 1.6f, 3), .7f);
    if (evening(st)) st.light(Vec3(0, 5, -20), Vec3(.8f, .9f, 1), 160, 16);
}
}
} // namespace pm
