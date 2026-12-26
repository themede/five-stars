// When something goes wrong, and when something heavy goes up: water, steam, fire, the
// lamps out, a tank on a hook. Nobody is hurt in any of it; everybody is on the pavement.
#include "CityEventsStage.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace cityevent {
namespace {
const Vec3 kWork(1.0f, .94f, .82f);

// Tape between cones round a hole.
void ring(EventStage& st, const Vec3& l, float rx, float rz, int n, float up) {
    if (up < .3f) return;
    for (int i = 0; i < n; ++i) {
        const float a = TWO_PI * ((float)i + .5f) / (float)n;
        st.thing(EventThing::Cone, l + Vec3(rx * std::sin(a), 0, rz * std::cos(a)), a, up);
    }
}
// Water thrown along an arc: what a nozzle sends to a window, piece by piece.
void arc(EventStage& st, const Vec3& from, const Vec3& to, float thick, float power) {
    const Vec3 d = to - from;
    const float far_ = lengthXZ(d), time = std::max(far_ / 17.0f, .35f), g = 9.8f;
    const Vec3 v(d.x / time, d.y / time + .5f * g * time, d.z / time);
    Vec3 last = from;
    const int n = 7;
    for (int i = 1; i <= n; ++i) {
        const float s = time * power * (float)i / n;
        const Vec3 p = from + v * s - Vec3(0, .5f * g * s * s, 0);
        st.thing(EventThing::Jet, eventSpan(last, p, thick * (1.0f + 1.1f * (float)i / n)));
        last = p;
    }
    for (int i = 0; i < 5; ++i) {
        const float a = (float)st.turns(2.6, .2 * i);
        st.puff(last + Vec3(both((uint32_t)i, 1), .5f - a, both((uint32_t)i, 2)) * (.6f + a), Vec3(0, -1.5f * a, 0), .5f + a, .35f * (1 - a), true, (float)i / 5);
    }
}
void van(EventStage& st, WagonKind k, const Vec3& l, float yaw, bool flash, float work_ = 0.0f, int look = 0) {
    const WagonSize& z = wagonSize(k);
    st.wagon(k, l, yaw, work_, flash, look);
    const bool side = std::fabs(std::sin(yaw)) > .7f;
    st.solid(l + Vec3(0, .5f * z.high, 0), side ? z.half : z.wide, .5f * z.high, side ? z.wide : z.half);
}
Vec3 carried(const EventStage& st, float ahead, float high) {
    const Vec3 a = normalizeSafe(Vec3(st.feed.aim.x, 0, st.feed.aim.z), Vec3(0, 0, 1));
    return st.feed.player + a * ahead + Vec3(0, high, 0);
}
}

// ================================================================ the water main
bool prepareWaterMain(EventSite& s, const EventGround& g, int which) {
    static const struct { Vec3 a, b; const char* name; } at[5] = {
        { { -60, 0, 800 }, { 200, 0, 800 }, "32nd Street" }, { { -330, 0, -800 }, { -60, 0, -800 }, "12th Street" }, { { -600, 0, 0 }, { -330, 0, 0 }, "22nd Street" },
        { { 2160, 0, 560 }, { 2372, 0, 560 }, "Kings, up the hill" }, { { 430, 0, -400 }, { 630, 0, -400 }, "17th Street" } };
    if (which >= 5 || !street(s, g, at[which].a, at[which].b, 8.5f, at[which].name, 36)) return false;
    lineUp(s, g, 6.3f, 1.8f, 12, 27, 9001u + (uint32_t)which);
    return true;
}
void stageWaterMain(EventStage& st) {
    // Two holes, two valves. The crew finds the second one itself in the end.
    const int shut = st.phase == EventPhase::Clearing ? 2 : st.running() && st.u > .80f ? 2 : (st.play.mask & 1u ? 1 : 0) + (st.play.mask & 2u ? 1 : 0);
    const float since = std::min(st.play.since, 100.0f);
    static const Vec3 hole[2] = { { -.8f, 0, 2.0f }, { 1.1f, 0, -6.5f } };
    const float full[2] = { 13.0f, 6.5f };
    for (int i = 0; i < 2; ++i) {
        const bool off = shut == 2 || (st.play.mask & (1u << i));
        const float flow = off ? 1.0f - smoothstep01(since / 3.0f) : std::min(1.0f, st.tau / 3.0f);
        st.thing(EventThing::Pit, hole[i], 1.3f * (float)i, 1, i ? .8f : 1.0f);
        if (flow < .03f) continue;
        // A column that leans and shudders, and comes down again as rain.
        const float h = full[i] * flow * (1.0f + .05f * st.wave(1.7f, .3f * (float)i) + .04f * st.wave(3.1f));
        const Vec3 lean(.05f * h * st.wave(.21f, .4f * (float)i), 0, .05f * h * st.wave(.17f, .1f));
        // Spray, not a body: every lump is thrown up, slows, opens and falls outward on its own arc.
        const float v0 = std::sqrt(19.6f * h), fly = 2.0f * v0 / 9.8f;
        const int lumps = i ? 70 : 110;
        for (int k = 0; k < lumps; ++k) {
            const float t = (float)st.turns(1.0 / fly, (double)k / lumps) * fly, a = 2.39996f * (float)k;
            const float out = .10f + 1.5f * sq(unit((uint32_t)k, 21)), y = v0 * t - 4.9f * t * t, old = t / fly;
            const Vec3 d(std::sin(a), 0, std::cos(a));
            st.puff(hole[i] + d * (.18f + out * t * (.4f + .6f * old)) + Vec3(0, .1f + std::max(y, 0.0f), 0) + lean * sq(old),
                    d * out + Vec3(0, v0 - 9.8f * t, 0), .28f + .95f * old, (.62f - .42f * old) * flow, true, unit((uint32_t)k, 22));
        }
        for (int k = 0; k < 6; ++k) {
            const float a = 2.4f * (float)k, f = (float)st.turns(1.5, .37 * k);
            st.thing(EventThing::SplashRing, hole[i] + Vec3(std::sin(a), 0, std::cos(a)) * (.5f + .14f * h * unit((uint32_t)k, 8)), a, std::max(1.4f * (1 - f), .02f), .35f + 1.0f * f);
        }
        st.plume(hole[i] + Vec3(0, h * .8f, 0) + lean, Vec3(0, 2.2f, 0), .7f, 1.6f, .30f * flow, 16, 1.5f, true);
        st.noise(CityVoiceKind::Steam, hole[i] + Vec3(0, 2, 0), 1.2f * flow);
        st.noise(CityVoiceKind::Lapping, hole[i] + Vec3(0, .3f, 0), 1.4f * flow);
    }
    const float up = st.up(0, 2), later = st.up(1, 2);
    ring(st, Vec3(0, 0, -2.0f), 3.5f, 9.0f, 10, up);
    st.thing(EventThing::SpoilHeap, Vec3(2.6f, 0, 6.3f), .4f, up);
    for (int i = 0; i < 3; ++i) st.thing(EventThing::PipeLength, Vec3(-3.2f + .56f * (float)i, 0, 9.0f), 0, later);
    st.thing(EventThing::Pump, Vec3(-2.4f, 0, -11.5f), .2f, up);
    st.thing(EventThing::ToolChest, Vec3(3.4f, 0, 9.0f), -.9f, up);
    if (up > .9f) { st.solid(Vec3(-2.4f, .7f, -11.5f), .8f, .7f, 1.1f); st.solid(Vec3(2.6f, .4f, 6.3f), 1.1f, .4f, .8f); st.solid(Vec3(-2.6f, .3f, 9.0f), .9f, .3f, 2.0f); }
    if (st.phase != EventPhase::Closing) van(st, WagonKind::Flatbed, Vec3(1.8f, 0, -22.0f), 0, true);
    st.thing(EventThing::LightMast, Vec3(-3.0f, 0, 15.0f), PI, later);
    if (later > .9f) { st.solid(Vec3(-3.0f, .7f, 15.0f), .8f, .7f, 1.1f); if (st.feed.hour > 17 || st.feed.hour < 7) st.light(Vec3(-3, 5, 14), kWork, 380, 22); st.noise(CityVoiceKind::Compressor, Vec3(-3, 1, 15), .7f); }
    if (st.running()) st.span(EventThing::Hose, Vec3(-2.7f, .06f, -10.2f), Vec3(-.4f, .10f, -7.4f), .16f);
    // The crew: two at the heap, one who points, one who has seen it all before.
    st.who(100, Vec3(3.6f, 0, 4.4f), -.5f, FolkAct::Stand, EventPose::Dig);
    st.who(101, Vec3(1.2f, 0, 8.2f), 1.9f, FolkAct::Stand, EventPose::Dig);
    if (EventPerson* e = st.who(102, Vec3(-3.4f, 0, -4.0f), .9f, FolkAct::Stand, EventPose::Direct)) e->hold = Vec3(.3f, 1.4f, 4.0f);
    st.who(103, Vec3(3.5f, 0, -13.0f), -.6f, FolkAct::Cup);
    st.talkers(104, Vec3(-3.0f, 0, 18.5f), .3f);
    for (int i = 0; i < 2; ++i) {
        const Vec3 l(i ? -3.7f : 3.7f, 0, i ? -15.5f : 12.5f);
        const bool turned = st.play.mask & (1u << i) || shut == 2;
        const float spin = turned ? 9.0f : st.play.held > 0 && lengthXZ(st.site.p(l.x, 0, l.z) - st.feed.player) < 2.2f ? 9.0f * st.play.held / st.info.hold : 0.0f;
        st.thing(EventThing::Valve, l, spin, std::max(up, .02f));
        if (up > .9f) st.solid(l + Vec3(0, .45f, 0), .2f, .45f, .2f);
        if (st.running()) st.spots.push_back({ st.site.p(l.x, 0, l.z), 1.6f, !turned });
    }
    st.crowd(.6f, 5.0f, &st.site.at);
}

// ================================================================ the steam pipe
bool prepareSteamPipe(EventSite& s, const EventGround& g, int which) {
    static const struct { Vec3 a, b; const char* name; } at[4] = {
        { { -60, 0, -800 }, { 200, 0, -800 }, "12th Street" }, { { -330, 0, 0 }, { -60, 0, 0 }, "22nd Street" },
        { { 200, 0, 400 }, { 430, 0, 400 }, "27th Street" }, { { 200, 0, 800 }, { 430, 0, 800 }, "32nd Street" } };
    if (which >= 4 || !street(s, g, at[which].a, at[which].b, 8.5f, at[which].name, 30)) return false;
    lineUp(s, g, 6.4f, 2.0f, 13, 26, 9201u + (uint32_t)which);
    return true;
}
void stageSteamPipe(EventStage& st) {
    // Wild until there is a stack over it, and that waits for the cones.
    const bool ringed = st.play.got >= 4;
    const float stack = st.phase == EventPhase::Clearing ? 1.0f - smoothstep01(st.u / .4f) : ringed ? smoothstep01((st.play.since - 2.0f) / 3.0f) : st.running() ? smoothstep01((st.u - .72f) / .05f) : 0.0f;
    const float force = st.phase == EventPhase::Clearing ? 1.0f - smoothstep01((st.u - .1f) / .4f) : std::min(1.0f, st.tau / 2.0f);
    st.thing(EventThing::Blowhole, Vec3());
    if (stack > .02f) { st.thing(EventThing::SteamStack, Vec3(), 0, stack); if (stack > .9f) st.solid(Vec3(0, 1.5f, 0), .5f, 1.5f, .5f); }
    if (force > .03f) {
        const float wild = 1.0f - .75f * stack;
        st.plume(Vec3(0, .15f + 2.9f * stack, 0), Vec3(0, lerpf(4.0f, 15.0f, wild), 0), .7f, 6.5f * wild + 1.5f, .34f * force, 46, 4.2f, false);
        if (wild > .5f) st.plume(Vec3(0, .3f, 0), Vec3(0, 24.0f, 0), .35f, 1.2f, .5f * force, 14, .6f, false);
        st.noise(CityVoiceKind::Steam, Vec3(0, 1, 0), 1.6f * force * wild + .3f);
        st.noise(CityVoiceKind::Vent, Vec3(0, 3, 0), force);
    }
    const float up = st.up(0, 2);
    if (st.phase != EventPhase::Closing) van(st, WagonKind::BoxLorry, Vec3(-2.0f, 0, -17.5f), 0, false, 1, 3);
    if (st.phase != EventPhase::Closing) van(st, WagonKind::PoliceCar, Vec3(1.6f, 0, 21.0f), PI, true);
    // A stack of cones by the lorry, and four places for them.
    static const Vec3 to[4] = { { 2.9f, 0, 3.0f }, { -2.9f, 0, 3.0f }, { 2.9f, 0, -3.0f }, { -2.9f, 0, -3.0f } };
    const Vec3 pile(1.2f, 0, -12.5f);
    const int left = 6 - st.play.got - (st.play.carrying ? 1 : 0);
    for (int i = 0; i < left; ++i) st.thing(EventThing::Cone, st.pose(pile + Vec3(0, .10f * (float)i, 0), .2f * (float)i, 0, 0, std::max(up, .05f)));
    if (st.running()) st.spots.push_back({ st.site.p(pile.x, 0, pile.z), 1.7f, true });
    for (int k = 0; k < 4; ++k) {
        const bool got = st.play.mask & (2u << k) || stack > .02f;
        if (got) st.thing(EventThing::Cone, to[k], (float)k);
        else if (st.running()) st.thing(EventThing::LandingMark, to[k], 0, 1, .22f);
        if (st.running()) st.spots.push_back({ st.site.p(to[k].x, 0, to[k].z), 1.5f, !got });
    }
    if (st.play.carrying && st.running()) st.thing(EventThing::Cone, nykit::pose(carried(st, .45f, .75f), 0));
    if (EventPerson* e = st.who(100, Vec3(3.3f, 0, -9.0f), -.5f, FolkAct::Stand, EventPose::Direct)) e->hold = Vec3(-.6f, 1.3f, 4);
    st.who(101, Vec3(-3.4f, 0, 14.5f), 0, FolkAct::Stand, EventPose::Signal);
    st.who(102, Vec3(-3.4f, 0, -11.0f), .4f, FolkAct::OnHips);
    st.crowd(.6f, 4.0f, &st.site.at);
}

// ================================================================ the fire
bool prepareHouseFire(EventSite& s, const EventGround& g, int which) {
    static const struct { Vec3 a, b; const char* name; } at[6] = {
        { { 430, 0, -800 }, { 630, 0, -800 }, "12th Street" }, { { 430, 0, 0 }, { 630, 0, 0 }, "22nd Street" }, { { -600, 0, -400 }, { -330, 0, -400 }, "17th Street" },
        { { -600, 0, 800 }, { -330, 0, 800 }, "32nd Street" }, { { 2160, 0, 560 }, { 2372, 0, 560 }, "Kings, up the hill" }, { { -60, 0, 400 }, { 200, 0, 400 }, "27th Street" } };
    if (which >= 6) return false;
    // A wall in the building line, high enough, seven metres of it without a jog: on either side.
    for (int flip = 0; flip < 2; ++flip) {
        s = EventSite();
        s.kind = CityEventKind::HouseFire;
        const Vec3 a = flip ? at[which].b : at[which].a, b = flip ? at[which].a : at[which].b;
        if (!street(s, g, a, b, 8.5f, at[which].name, 30)) return false;
        auto wall = [&](float z, float y) {
            for (float x = 7.0f; x < 14.0f; x += .1f) { const Vec3 p = s.p(x, y, z); if (g.tops().wallBetween(p.x, p.z, p.x, p.z, p.y)) return x; }
            return 99.0f;
        };
        for (float z = -.3f * s.length; z < .3f * s.length; z += 1.5f) {
            const float x = wall(z, 5.5f);
            if (x > 13.0f) continue;
            bool flat = true;
            for (float dz : { -4.0f, -2.0f, 0.0f, 2.0f, 4.0f }) for (float y : { 5.5f, 8.8f }) flat = flat && std::fabs(wall(z + dz, y) - x) < .15f;
            float top = 0;
            const Vec3 in = s.p(x + 2.5f, 0, z);
            if (!flat || !g.tops().below(in.x, in.z, 60.0f, top) || top < 11.0f || top > 30.0f) continue;
            // The middle of the event is the house.
            s.at = s.p(0, 0, z);
            s.length -= std::fabs(z);
            s.marks = { Vec3(x, 5.6f, -2.0f), Vec3(x, 5.6f, 2.0f), Vec3(x, 8.9f, -1.6f) };
            s.high = top;
            lineUp(s, g, 6.4f, 1.5f, -14, 14, 9401u + (uint32_t)which, 1);                // over the way only
            lineUp(s, g, 6.4f, 1.7f, 15, 26, 9451u + (uint32_t)which);
            return s.length > 20 && s.crowd.size() > 6;
        }
    }
    return false;
}
void stageHouseFire(EventStage& st) {
    // Three windows. The brigade is winning slowly; with one more hose it goes fast.
    const float crew = st.running() ? st.u * 1.12f : st.phase == EventPhase::Clearing ? 1.0f : 0.0f, out_ = std::min(1.0f, std::max(crew, st.play.done ? 1.0f : crew + .8f * st.done));
    const float grow = std::min(1.0f, .25f + st.tau / 12.0f);
    const std::vector<Vec3>& win = st.site.marks;
    const float x = win[0].x;
    for (int i = 0; i < 3; ++i) {
        const float fire = grow * saturate((1.0f - out_) * 3.0f - .55f * (float)i);
        const Vec3 w = win[(size_t)i];
        // Tongues out of the window, licking up the wall; each beats at its own rate.
        for (int k = 0; k < 4 && fire > .03f; ++k) {
            const float beat = .8f + .2f * st.wave(2.1f + .5f * (float)k, .23f * (float)(i * 4 + k)), size = fire * (.75f + .4f * (float)(k % 2)) * beat;
            const Vec3 at = w + Vec3(-.30f - .10f * (float)(k % 2), -.3f, -.55f + .37f * (float)k);
            Mat4 m = st.pose(at, .8f * st.wave(.6f, .2f * (float)k) + (float)k, 0, 0, std::max(size, .05f));
            for (int c = 0; c < 3; ++c) m.m[1][c] *= 1.35f;
            st.thing(k % 2 ? EventThing::FlameB : EventThing::FlameA, m);
        }
        if (fire > .1f) st.light(w + Vec3(-1.2f, .6f, 0), Vec3(1.0f, .48f, .14f), 300.0f * fire * (.8f + .2f * st.wave(3.3f, .3f * (float)i)), 15.0f);
        // Smoke while it burns, steam once it is wet.
        const float smoke = std::max(fire, st.phase == EventPhase::Clearing ? .25f * (1 - st.u) : .3f);
        const int n = st.sees(st.site.at, 160.0f) ? 9 : 5;
        for (int k = 0; k < n; ++k) {
            const double c = st.t / 9.0 + (double)k / n + .11 * i;
            const float f = (float)(c - std::floor(c)), s = 9.0f * f;
            Vec3 p = st.site.p(w.x - .5f - 1.2f * std::min(f * 5.0f, 1.0f), w.y + 1.0f + 2.4f * s, w.z + .5f * std::sin((float)k * 2.0f + s * .4f)) + st.feed.wind * (.5f * s * f);
            // It hugs the wall until it is over the roof; the wind may not blow it into the house.
            const float side = dot(p - st.site.at, st.site.right());
            if (p.y < st.site.high + 1.5f && side > w.x - .6f - 1.0f * f) p = p - st.site.right() * (side - (w.x - .6f - 1.0f * f));
            const float size = (.5f + 2.6f * f) * smoke * (f > .85f ? (1 - f) / .15f : 1.0f);
            if (size > .06f) st.thing(k % 2 ? EventThing::SmokeA : EventThing::SmokeB, nykit::pose(p, .4f * s + (float)k, .3f * s, 0, size));
        }
    }
    if (out_ < .9f) st.noise(CityVoiceKind::Clatter, win[0], .7f);
    const bool here = st.phase != EventPhase::Closing || st.u > .5f;
    const float ladder = st.running() ? saturate(st.run / 7.0f) : st.phase == EventPhase::Clearing ? 1.0f - saturate(st.u / .4f) : 0.0f;
    if (here) {
        van(st, WagonKind::FireEngine, Vec3(-1.3f, 0, -9.5f), 0, true, ladder);
        van(st, WagonKind::FireEngine, Vec3(-1.6f, 0, 16.5f), PI, true, 0, 1);
        st.noise(CityVoiceKind::Vehicle, Vec3(-1.3f, 1, -9.5f), .8f, (int)CityEngine::Lorry);
    }
    // Two hoses with two men each, and a third that lies ready.
    const bool wet = st.running() && out_ < 1.0f;
    for (int i = 0; i < 2; ++i) {
        const Vec3 man(1.6f - 1.4f * (float)i, 0, i ? 6.6f : -1.0f), aim = win[i ? 1 : 2];
        const float yaw = std::atan2(aim.x - man.x, aim.z - man.z);
        const Vec3 f(std::sin(yaw), 0, std::cos(yaw));
        bool there = false;
        for (int k = 0; k < 2; ++k) {
            if (EventPerson* e = st.who(100u + (uint32_t)(i * 2 + k), man - f * (1.35f * (float)k), yaw, FolkAct::Stand, st.running() ? EventPose::Hose : EventPose::Folk)) {
                e->hold = Vec3(0, aim.y + .8f, lengthXZ(aim - man)); e->level = (float)k;
                if (!k) there = true;
            }
        }
        const Vec3 truck = i ? Vec3(-1.6f, 0, 13.0f) : Vec3(-1.0f, 0, -5.2f), tail = man - f * 2.6f;
        if (st.running()) {
            st.span(EventThing::Hose, man - f * 1.9f + Vec3(0, .95f, 0), tail + Vec3(0, .05f, 0), .10f);
            st.span(EventThing::Hose, tail + Vec3(0, .05f, 0), lerp(tail, truck, .5f) + Vec3(i ? -.9f : .8f, .05f, 0), .10f);
            st.span(EventThing::Hose, lerp(tail, truck, .5f) + Vec3(i ? -.9f : .8f, .05f, 0), truck + Vec3(0, .05f, 0), .10f);
        }
        if (there && wet) {
            const Vec3 a = st.site.p(man.x + f.x * .75f, 1.32f, man.z + f.z * .75f), b = st.site.p(aim.x - .1f, aim.y + .2f, aim.z);
            arc(st, a, b, .11f, 1.0f);
        }
    }
    const Vec3 mine(-.2f, 0, 2.6f);
    st.thing(EventThing::HoseCoil, mine + Vec3(-.9f, 0, .5f), 0, st.up());
    st.span(EventThing::Hose, mine + Vec3(-.9f, .05f, .9f), Vec3(-1.6f, .05f, 13.0f), .10f);
    st.aim = st.site.p(win[1].x, win[1].y + .3f, win[1].z);
    if (st.running()) {
        st.spots.push_back({ st.site.p(mine.x, 0, mine.z), 1.7f, true });
        if (st.feed.held && !st.play.done && lengthXZ(st.feed.player - st.spots[0].pos) < 1.7f) {
            const Vec3 a = normalizeSafe(st.feed.aim, Vec3(0, .4f, 1)), nozzle = carried(st, .45f, 1.15f);
            st.thing(EventThing::Hose, eventSpan(nozzle - a * .5f, nozzle + a * .35f, .075f));
            // Where the eye looks there the water goes: to the wall, no further.
            const float to = dot(a, st.site.right());
            const float reach_ = to > .05f ? std::min((x - dot(nozzle - st.site.at, st.site.right())) / to, 17.0f) : 12.0f;
            arc(st, nozzle + a * .35f, nozzle + a * std::max(reach_, 2.0f), .10f, 1.0f);
        }
    }
    if (EventPerson* e = st.who(110, Vec3(-3.6f, 0, 2.6f), 1.4f, FolkAct::Stand, EventPose::Direct)) e->hold = Vec3(.2f, 3.0f, 6.0f);
    st.talkers(112, Vec3(-3.2f, 0, 9.2f), 1.2f);
    st.noise(CityVoiceKind::Murmur, Vec3(-6.5f, 1.6f, 0), .8f);
    const Vec3 house = st.site.p(x, 0, 0);
    st.crowd(1.0f, 6.0f, &house);
}

// ================================================================ the crane
namespace { constexpr float kBoom = 26.4f, kPinY = 2.52f, kTruckZ = 6.0f, kPinZ = kTruckZ - 1.6f, kHang = 5.2f; }
bool prepareCraneLift(EventSite& s, const EventGround& g, int which) {
    static const struct { Vec3 a, b; const char* name; } at[6] = {
        { { 200, 0, -400 }, { 430, 0, -400 }, "17th Street" }, { { -600, 0, -800 }, { -330, 0, -800 }, "12th Street" }, { { 430, 0, 400 }, { 630, 0, 400 }, "27th Street" },
        { { 2372, 0, 560 }, { 2540, 0, 560 }, "Kings, by the lofts" }, { { -60, 0, 0 }, { 200, 0, 0 }, "22nd Street" }, { { -330, 0, 400 }, { -60, 0, 400 }, "27th Street" } };
    if (which >= 6) return false;
    for (int flip = 0; flip < 2; ++flip) {
        s = EventSite();
        s.kind = CityEventKind::CraneLift;
        if (!street(s, g, flip ? at[which].b : at[which].a, flip ? at[which].a : at[which].b, 8.5f, at[which].name, 30)) return false;
        const Vec3 mid = s.at;
        const float len = s.length;
        for (float z = -.4f * len; z < .4f * len; z += 2.0f) {
            s.at = mid + s.fwd() * z;
            // A flat piece of roof four metres each way that the hook can reach.
            auto top = [&](float x, float dz) { float y = 0; const Vec3 p = s.p(x, 0, kPinZ + dz); return g.tops().below(p.x, p.z, 90.0f, y) ? y : 0.0f; };
            for (float x : { 12.0f, 13.5f, 15.0f }) {
                const float roof = top(x, 0);
                bool ok = roof > 8.0f && roof < 15.0f;
                for (float dx : { -1.8f, 0.0f, 1.8f }) for (float dz : { -1.8f, 0.0f, 1.8f, 2.6f, 3.0f }) ok = ok && std::fabs(top(x + dx, dz) - roof) < .1f;
                // Nothing on the way round may be higher than what hangs from the hook.
                for (float a = HALF_PI; a <= PI && ok; a += .12f) for (float r = 8.0f; r <= x; r += 2.0f) ok = ok && top(r * std::sin(a), r * std::cos(a)) < roof + 1.6f;
                if (!ok) continue;
                s.length = len - std::fabs(z);
                s.high = roof;
                s.marks = { Vec3(x, roof, kPinZ) };
                lineUp(s, g, 6.4f, 2.2f, -24, -14, 9601u + (uint32_t)which);
                lineUp(s, g, 6.4f, 2.2f, 16, 24, 9651u + (uint32_t)which);
                return s.length > 24;
            }
        }
    }
    return false;
}
void stageCraneLift(EventStage& st) {
    // Three words: up, round, down. By itself the crane would take the whole afternoon.
    const float mine = st.play.got ? (float)(st.play.got - 1) + smoothstep01(st.play.since / 7.0f) : 0.0f;
    const float slow = st.running() ? 3.0f * saturate((st.u - .55f) / .40f) : st.phase == EventPhase::Clearing ? 3.0f : 0.0f;
    const float g = std::max(mine, slow), x = st.site.marks[0].x;
    // relief: the crane, its hook and the tank are lifted by the ground under the pin. Seen from there the
    // roof and the place in the street where the tank waits are a little higher or lower than on the plan.
    auto under = [&](float lx, float y, float lz) { return eventland::under(st.site.p(lx, y, lz)); };
    const float land = under(0, 0, kPinZ), over = under(x, st.site.high, kPinZ) - land, waits = under(0, 0, kPinZ - 9.0f) - land;
    const float roof = st.site.high + over;
    const float rise = smoothstep01(g), round = smoothstep01(g - 1.0f), down = smoothstep01(g - 2.0f), up = st.up();
    // The street is where it came from: nine metres behind the pin.
    const float angle = lerpf(PI, HALF_PI, round), radius = lerpf(9.0f, x, round);
    const float carry = roof + 2.0f, base = lerpf(lerpf(.02f + waits, carry, rise), roof + .02f, down);
    const float swing = st.running() && g < 3.0f ? 1.0f : 0.0f;
    const Vec3 sway = Vec3(st.wave(.19f), 0, st.wave(.19f, .25f)) * (.40f * swing * saturate(rise * 4.0f) * (1.0f - .95f * down));
    const Vec3 load = Vec3(radius * std::sin(angle), base, kPinZ + radius * std::cos(angle)) + sway;
    st.beat = g < 2.99f && std::fabs(g - std::round(g)) < .02f ? saturate(1.25f - 1.6f * std::fabs(st.wave(.19f))) : 0.0f;

    if (up > .05f) {
        van(st, WagonKind::Flatbed, Vec3(-1.6f, 0, -17.5f), 0, false, 0, 1);
        const float fold = 1.0f - up;
        const Vec3 pin(0, kPinY, kPinZ);
        const float reach_ = std::max(radius * up, 6.0f), pitch = std::acos(clampf(reach_ / kBoom, 0, 1)) * (1.0f - .9f * fold) + .02f, yaw = lerpf(0.0f, angle, up);
        st.thing(EventThing::CraneTruck, Vec3(0, 0, kTruckZ), 0, 1);
        st.solid(Vec3(0, 1.2f, kTruckZ), 1.3f, 1.2f, 5.2f);
        st.part(EventThing::CraneTurret, st.pose(Vec3(0, 1.52f, kPinZ), yaw), land);
        st.part(EventThing::CraneBoom, st.pose(pin, yaw, pitch), land);
        const Vec3 tip = pin + Vec3(std::sin(yaw) * std::cos(pitch), std::sin(pitch), std::cos(yaw) * std::cos(pitch)) * kBoom;
        const bool gone = st.phase == EventPhase::Clearing;                             // the tank stays up there
        const Vec3 hook = gone || up < .98f ? tip - Vec3(0, 2.2f, 0) : load + Vec3(0, kHang + .95f, 0);
        st.part(EventThing::Rope, eventSpan(st.site.p(tip.x, tip.y, tip.z), st.site.p(hook.x, hook.y, hook.z), .04f), land);
        st.part(EventThing::CraneHook, st.pose(hook, yaw), land);
        st.noise(CityVoiceKind::Vehicle, Vec3(0, 1.2f, kTruckZ), .9f, (int)CityEngine::Lorry);
    }
    const Vec3 rest(0, .02f, kPinZ - 9.0f);
    const float shown = st.phase == EventPhase::Clearing ? 1.0f - smoothstep01((st.u - .9f) / .1f) : st.phase == EventPhase::Closing ? 0.0f : 1.0f;
    if (shown > .02f) st.part(EventThing::WaterTank, st.pose((up > .98f ? load : st.phase == EventPhase::Clearing ? Vec3(x, roof + .02f, kPinZ) : rest + Vec3(0, waits, 0)) + Vec3(0, kHang, 0), 0, 0, 0, shown), land);
    if (up > .9f && g < .05f) st.solid(rest + Vec3(0, 1.45f, 0), 1.5f, 1.45f, 1.5f);
    ring(st, rest, 2.8f, 2.8f, 7, up);
    if (up > .98f && g < 3) for (int i = 0; i < 2; ++i) {                                // tag lines, so that it does not turn
        const Vec3 man(i ? 3.6f : -3.6f, 0, -8.5f + 1.5f * (float)i);
        EventPerson* e = st.who(100u + (uint32_t)i, man, std::atan2(load.x - man.x, load.z - man.z), FolkAct::Stand, rise < .02f ? EventPose::Folk : EventPose::Rope);
        if (!e) continue;
        Vec3 hook = st.site.p(load.x, load.y + .3f, load.z);
        hook.y += land - eventland::under(hook);              // back on the plan, like the man
        const Vec3 rel = hook - e->pos, f(std::sin(e->yaw), 0, std::cos(e->yaw)), r(f.z, 0, -f.x);
        e->hold = Vec3(dot(rel, r), rel.y, dot(rel, f));
        if (rise < .02f) { e->act = FolkAct::OnHips; continue; }
        if (round > .3f) { e->pose = EventPose::Folk; e->act = FolkAct::Gaze; continue; }          // let go: it is out of their reach
        const Vec3 line = normalize(rel - Vec3(0, 1.3f, 0));
        st.out.things.push_back({ EventThing::Rope, eventSpan(e->pos + Vec3(0, 1.33f * e->scale, 0) + f * .21f + Vec3(line.x, 0, line.z) * .10f, hook, .03f) });
    }
    if (st.phase != EventPhase::Closing) st.thing(EventThing::LandingMark, Vec3(x, st.site.high + .03f, kPinZ), 0, 1, .9f);
    // The signaller on the ground; the player stands beside.
    const Vec3 flag(-3.4f, 0, -.4f);
    if (EventPerson* e = st.who(102, flag, PI - .4f, FolkAct::Stand, st.running() ? EventPose::Signal : EventPose::Folk)) e->hold = Vec3(0, 6, 5);
    if (st.running()) st.spots.push_back({ st.site.p(flag.x + 1.4f, 0, flag.z - .4f), 1.5f, g < 2.9f });
    for (int i = 0; i < 2; ++i)                                                          // and two on the roof
        if (EventPerson* e = st.who(103u + (uint32_t)i, Vec3(x + (i ? 1.2f : -.6f), st.site.high, kPinZ + 2.6f), PI, FolkAct::Stand, down > .5f || !st.running() ? EventPose::Folk : EventPose::Signal)) { e->raised = 2; e->act = FolkAct::OnHips; e->hold = Vec3(0, 5, 4); }
    st.crowd(.6f, 9.0f, &st.site.at);
}

// ================================================================ the power cut
bool preparePowerCut(EventSite& s, const EventGround& g, int which) {
    static const struct { Vec3 at; const char* name; } at[4] = {
        { { 315, 0, -400 }, "Between Madison and Third, 15th to 19th" }, { { -195, 0, -800 }, "West of Fifth, 10th to 14th" }, { { 530, 0, 400 }, "Third to First, 25th to 29th" }, { { 2456, 0, 560 }, "Kings, by the lofts" } };
    if (which >= 4) return false;
    nameSite(s, at[which].name);
    s.at = at[which].at; s.yaw = HALF_PI; s.length = 52; s.wide = 8.5f;
    s.area = { s.at.x - 52, s.at.z - 9, s.at.x + 52, s.at.z + 9 };
    // Three cabinets on the pavement, forty metres apart, each with room before its door.
    for (int k = 0; k < 3; ++k) {
        bool put = false;
        for (float d = 0; d < 12 && !put; d += .8f) for (float x : { 6.2f, -6.2f, 6.9f, -6.9f }) {
            const Vec3 l(x, 0, -38.0f + 38.0f * (float)k + d), out_(x > 0 ? -1.15f : 1.15f, 0, 0);
            if (!g.free(s.p(l.x, 0, l.z), .55f) || !g.free(s.p(l.x + out_.x, 0, l.z), .4f)) continue;
            s.marks.push_back(l); put = true; break;
        }
        if (!put) return false;
    }
    lineUp(s, g, 7.2f, 3.4f, -45, 45, 9801u + (uint32_t)which);
    return s.crowd.size() > 8;
}
void stagePowerCut(EventStage& st) {
    // Each box wakes a third of it. What nobody has mended by the end is mended by the end.
    static const float strip[4] = { -135.0f, -45.0f, 45.0f, 135.0f };
    for (int k = 0; k < 3; ++k) {
        const bool lit = st.play.mask & (1u << k) || st.phase == EventPhase::Clearing || st.phase == EventPhase::Closing;
        if (!lit) {
            const Vec3 a = st.site.p(-110, 0, strip[k]), b = st.site.p(110, 0, strip[k + 1]);
            st.out.dark.push_back({ std::min(a.x, b.x), std::min(a.z, b.z), std::max(a.x, b.x), std::max(a.z, b.z) });
        }
        if (!st.sees(st.site.at, 260.0f)) continue;
        const Vec3 l = st.site.marks[(size_t)k];
        const float face = l.x > 0 ? -HALF_PI : HALF_PI, toward = l.x > 0 ? -1.0f : 1.0f;
        const bool mended = st.play.mask & (1u << k);
        // They stand here all year; the city only opens them today.
        const float up = st.phase == EventPhase::Closing ? smoothstep01(st.u) : st.phase == EventPhase::Clearing ? 1.0f - smoothstep01((st.u - .8f) / .2f) : 1.0f;
        st.thing(EventThing::RelayBox, l, face, up);
        const Vec3 hinge = l + Vec3(toward * .17f, 0, l.x > 0 ? -.40f : .40f);
        st.thing(EventThing::RelayDoor, hinge, face + (mended ? 0.0f : -1.9f), up);
        if (up > .9f) st.solid(l + Vec3(0, .8f, 0), .27f, .8f, .45f);
        if (st.running()) st.spots.push_back({ st.site.p(l.x + toward * .95f, 0, l.z), 1.5f, !mended });
        if (!mended && st.running()) st.light(l + Vec3(toward * .8f, 1.7f, 0), Vec3(1.0f, .45f, .2f), 26.0f, 5.0f);
    }
    if (!st.sees(st.site.at, 260.0f)) return;
    const bool dark = !st.out.dark.empty();
    van(st, WagonKind::BoxLorry, Vec3(-3.0f, 0, 9.0f), 0, true, 0, 3);
    st.thing(EventThing::ToolChest, Vec3(-3.0f, 0, 3.6f), .3f, st.up());
    st.who(100, Vec3(-3.0f, 0, 2.6f), .2f, FolkAct::Kneel);
    st.who(101, Vec3(-3.5f, 0, 1.0f), .3f, FolkAct::Stand, EventPose::Direct);
    // The neighbours have come down with candles. It is the best evening in weeks.
    int n = 0;
    for (const EventStander& w : st.site.crowd) {
        if (n > 9 || !dark) break;
        if (unit(w.seed, 12) > .5f) continue;
        const Vec3 rel = w.at - st.site.at, l(dot(rel, st.site.right()), 0, dot(rel, st.site.fwd()));
        const Vec3 c = l + Vec3(l.x > 0 ? -.55f : .55f, 0, .1f);
        if (!st.ground.free(st.site.p(c.x, 0, c.z), .32f)) continue;
        bool near_ = false;
        for (const Vec3& m : st.site.marks) near_ = near_ || lengthXZ(m - c) < 2.6f;
        if (near_) continue;
        st.thing(EventThing::Crate, c, .4f * (float)n, st.up());
        st.thing(EventThing::Candle, c + Vec3(0, .27f, 0), 0, st.up());
        if (n % 2 == 0) st.light(c + Vec3(0, .75f, 0), Vec3(1.0f, .6f, .24f), 16.0f, 4.5f);
        ++n;
    }
    st.crowd(.9f, 1.4f);
    st.noise(CityVoiceKind::Murmur, Vec3(6, 1.5f, 0), .8f);
}
}
} // namespace pm
