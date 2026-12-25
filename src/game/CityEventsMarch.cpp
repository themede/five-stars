// Whoever comes down the middle of the road: the parade, the marathon, and those who go
// round in a circle with boards.
#include "CityEventsStage.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace cityevent {
namespace {
// From crossing to crossing of an avenue, with the side streets they come and go by.
bool procession(EventSite& s, const EventGround& g, const Vec3& from, const Vec3& to, float line) {
    const Vec3 d = normalize(to - from);
    if (!useRoad(s, g, from - d * 14.0f, to + d * 14.0f, line)) return false;
    Vec3 way(0, .5f * lengthXZ(to - from), 0);
    for (int e = 0; e < 2; ++e) {
        const Vec3 n = e ? to : from;
        float side = 0;
        for (float q : { 1.0f, -1.0f }) {
            // A street to come out of: shut, and going that way for a good stretch.
            const Vec3 p = n + s.right() * (q * 35.0f);
            const int l = g.net().nearestLink(p, 0.0f);
            if (l >= 0 && std::find(s.links.begin(), s.links.end(), l) != s.links.end() && lengthXZ(g.net().node(g.net().link(l).a).pos - g.net().node(g.net().link(l).b).pos) > 75.0f) { side = q; break; }
        }
        if (side == 0) return false;
        (e ? way.z : way.x) = side;
    }
    s.marks.push_back(way);
    return true;
}
Route routeOf(const EventSite& s) {
    Route r;
    r.in = s.marks[0].x; r.half = s.marks[0].y; r.out = s.marks[0].z;
    return r;
}

// Somebody of a unit whose middle is `s` metres down the route.
EventPerson* marcher(EventStage& st, const Route& r, uint32_t id, float s, float ahead, float side, EventPose pose, float speed) {
    Vec3 p;
    float yaw;
    if (s + ahead < 0 || s + ahead > r.length()) return nullptr;
    r.at(s + ahead, side, p, yaw);
    EventPerson* e = st.who(id, p, yaw, FolkAct::Stand, pose);
    if (!e) return nullptr;
    e->travel = s + ahead; e->speed = speed;
    return e;
}

void band(EventStage& st, const Route& r, uint32_t id, float s, float speed) {
    marcher(st, r, id, s, 6.5f, 0, EventPose::Baton, speed);
    static const EventPose rows[4] = { EventPose::Trombone, EventPose::Trumpet, EventPose::Trumpet, EventPose::Drum };
    for (int row = 0; row < 4; ++row) for (int k = 0; k < 4; ++k)
        marcher(st, r, id + 1 + (uint32_t)(row * 4 + k), s, 4.0f - 1.9f * (float)row, -2.7f + 1.8f * (float)k, rows[row], speed);
    for (float x : { -1.2f, 1.2f }) marcher(st, r, id + 20 + (x > 0), s, -4.0f, x, EventPose::BassDrum, speed);
}

void balloon(EventStage& st, const Route& r, uint32_t id, EventThing w, float s, float speed, float up, bool spare) {
    static const Vec3 rings[4][6] = {
        { { 1.5f, .42f, 4.5f }, { -1.5f, .42f, 4.5f }, { 1.5f, .42f, 0 }, { -1.5f, .42f, 0 }, { .6f, 2.0f, -4 }, { -.6f, 2.0f, -4 } },
        { { 1.4f, .95f, 3 }, { -1.4f, .95f, 3 }, { 1.4f, .95f, -.5f }, { -1.4f, .95f, -.5f }, { .8f, 2.55f, -4.5f }, { -.8f, 2.55f, -4.5f } },
        { { 0, .30f, 3.0f }, { 0, .30f, -3.0f }, { 0, .7f, 4.0f }, { 0, .7f, -4.0f }, { 0, 1.8f, 5.0f }, { 0, 1.8f, -5.0f } },
        { { .9f, 1.5f, 4.4f }, { -.9f, 1.5f, 4.4f }, { .9f, .98f, .5f }, { -.9f, .98f, .5f }, { .9f, 1.5f, -3.5f }, { -.9f, 1.5f, -3.5f } } };
    Vec3 p;
    float yaw;
    r.at(clampf(s, 0, r.length()), 0, p, yaw);
    // It breathes on its ropes: up and down, a lean to where the wind pushes, and a slow shake of the head.
    const float ph = .17f * (float)id, wind = lengthXZ(st.feed.wind);
    const Vec3 push = Vec3(dot(st.feed.wind, st.site.right()), 0, dot(st.feed.wind, st.site.fwd())) * .10f;
    const Vec3 at = p + Vec3(clampf(push.x, -1, 1) + .25f * st.wave(.11f, ph), lerpf(.3f, 7.2f, up) + .35f * st.wave(.17f, ph), clampf(push.z, -1, 1));
    const Mat4 m = st.pose(at, yaw + (.05f + .01f * wind) * st.wave(.08f, ph + .3f), .035f * st.wave(.13f, ph), .05f * st.wave(.10f, ph + .5f), lerpf(.35f, 1.0f, up));
    if (up < .02f || !st.sees(st.site.p(p.x, 0, p.z), 650.0f)) return;
    st.thing(w, m);
    const Vec3* ring = rings[(int)w - (int)EventThing::WhaleBalloon];
    for (int i = 0; i < 6; ++i) {
        // Handlers walk out to the sides, so that the ropes spread.
        const bool pretz = w == EventThing::PretzelBalloon;
        const float side = (pretz ? (i & 1 ? -1.0f : 1.0f) : ring[i].x > 0 ? 1.0f : -1.0f) * 3.3f, ahead = pretz ? 4.5f * (1.0f - (float)(i / 2)) : ring[i].z;
        EventPerson* e = marcher(st, r, id + (uint32_t)i, s, ahead, side, EventPose::Rope, speed);
        if (!e) continue;
        const Vec3 hook = transformPoint(m, ring[i]), rel = hook - e->pos;
        const Vec3 f(std::sin(e->yaw), 0, std::cos(e->yaw)), rr(f.z, 0, -f.x);
        e->hold = Vec3(dot(rel, rr), rel.y, dot(rel, f));
        const Vec3 line = normalize(rel - Vec3(0, 1.3f, 0));
        st.out.things.push_back({ EventThing::Rope, eventSpan(e->pos + Vec3(0, 1.33f * e->scale, 0) + f * .21f + Vec3(line.x, 0, line.z) * .10f, hook, .022f) });
    }
    if (!spare) return;
    // One rope trails, for whoever will have it.
    const Vec3 hook = transformPoint(m, ring[2]);
    Vec3 low = Vec3(hook.x, 1.0f, hook.z) + st.site.right() * (.25f * st.wave(.3f));
    EventSpot spot;
    spot.pos = Vec3(low.x, 0, low.z); spot.radius = 2.3f;
    if (st.feed.held && lengthXZ(st.feed.player - spot.pos) < spot.radius) low = st.feed.player + Vec3(0, 1.25f, 0);
    st.out.things.push_back({ EventThing::Rope, eventSpan(low, hook, .022f) });
    st.spots.push_back(spot);
}

void rideFloat(EventStage& st, const Route& r, uint32_t id, EventThing w, float s, float speed, float up) {
    Vec3 p;
    float yaw;
    r.at(clampf(s, 0, r.length()), 0, p, yaw);
    if (!st.sees(st.site.p(p.x, 0, p.z), 330.0f)) return;
    st.thing(w, p, yaw, up);
    if (up < .95f) return;
    if (std::fabs(std::sin(yaw)) < .2f) st.solid(p + Vec3(0, .55f, 0), 1.35f, .55f, 4.0f);
    // On the deck, at the edges, where every float has a clear board.
    for (float x : { -1.05f, 1.05f }) {
        const Vec3 q = p + Vec3(std::cos(yaw), 0, -std::sin(yaw)) * x + Vec3(std::sin(yaw), 0, std::cos(yaw)) * 3.55f;
        if (EventPerson* e = st.who(id + (x > 0), q + Vec3(0, 1.05f, 0), yaw + (x > 0 ? .8f : -.8f), FolkAct::Stand, EventPose::Wave)) e->raised = 1;
    }
    (void)speed;
}
}

// ================================================================ the parade
bool prepareParade(EventSite& s, const EventGround& g, int which) {
    static const struct { Vec3 a, b; const char* name; } at[3] = {
        { { -60, 0, -240 }, { -60, 0, -560 }, "Fifth Avenue, from the terminal to the cathedral" },
        { { 2540, 0, -80 }, { 2540, 0, -410 }, "Larkin Avenue, Kings" },
        { { -60, 0, 880 }, { -60, 0, 560 }, "Fifth Avenue, along the park" } };
    if (which >= 3 || !procession(s, g, at[which].a, at[which].b, 12.0f)) return false;
    nameSite(s, at[which].name);
    lineUp(s, g, 8.4f, 1.9f, -s.length + 22, s.length - 22, 311u + (uint32_t)which);
    return s.crowd.size() > 60;
}
void stageParade(EventStage& st) {
    const Route r = routeOf(st.site);
    const float speed = st.running() ? 1.2f : 0.0f, L = r.length();
    const float gone = 1.2f * clampf(st.run, 0, st.secs(st.plan.clear - st.plan.run));
    st.crowd(1.0f, 1.6f);
    const int n = 12;
    int bands = 0;
    Vec3 sound[2];
    for (int i = 0; i < n; ++i) {
        // Drawn up along the whole way before it starts; what has gone out comes round again.
        const float s = L - 14.0f - (L / n) * (float)i + gone, at = s - L * std::floor(s / L), up = st.up(n - 1 - i, n) * smoothstep01(std::min(at, L - at) / 9.0f);
        const uint32_t id = 1000u + 40u * (uint32_t)i;
        Vec3 p;
        float yaw;
        r.at(at, 0, p, yaw);
        switch (i) {
        case 0:
            for (float x : { -1.85f, 1.85f }) marcher(st, r, id + (x > 0), at, 0, x, EventPose::Banner, speed);
            if (up > .5f) st.thing(EventThing::HeldBanner, st.pose(p + Vec3(0, 1.25f, 0) + Vec3(std::sin(yaw), 0, std::cos(yaw)) * .33f, yaw));
            for (int k = 0; k < 4; ++k) if (EventPerson* e = marcher(st, r, id + 4 + (uint32_t)k, at, -3.0f, -2.7f + 1.8f * (float)k, EventPose::Sign, speed)) e->prop = (EventThing)((int)EventThing::SignBench + k);
            break;
        case 1: case 6: band(st, r, id, at, speed); sound[bands++] = p; break;
        case 2: rideFloat(st, r, id, EventThing::FloatLight, at, speed, up); break;
        case 8: balloon(st, r, id, EventThing::WhaleBalloon, at, speed, up, st.running() && at > r.mainFrom() - 5 && at < L - r.mainFrom()); break;
        case 4:
            for (int k = 0; k < 9; ++k) marcher(st, r, id + (uint32_t)k, at, 3.0f - 3.0f * (float)(k / 3), -2.4f + 2.4f * (float)(k % 3), EventPose::Wave, speed);
            break;
        case 5: rideFloat(st, r, id, EventThing::FloatGarden, at, speed, up); break;
        case 7: balloon(st, r, id, EventThing::PigeonBalloon, at, speed, up, false); break;
        case 3: rideFloat(st, r, id, EventThing::FloatClock, at, speed, up); break;
        case 9: balloon(st, r, id, EventThing::PretzelBalloon, at, speed, up, false); break;
        case 10: rideFloat(st, r, id, EventThing::FloatKettle, at, speed, up); break;
        default: balloon(st, r, id, EventThing::RocketBalloon, at, speed, up, false); break;
        }
    }
    if (!st.running()) return;
    for (const Vec3& p : sound) { st.noise(CityVoiceKind::Buckets, p + Vec3(0, 1.2f, 0), 1.0f); st.noise(CityVoiceKind::Sax, p + Vec3(0, 1.5f, 2), .8f); }
    // Paper out of the windows, where the eye is.
    const Vec3 eye = st.feed.eye - st.site.at;
    const float z = clampf(dot(eye, st.site.fwd()), -r.half + 10, r.half - 10);
    for (int k = -2; k <= 2; ++k) st.flutter(EventThing::ConfettiA, EventThing::ConfettiB, Vec3(0, 0, z + 11.0f * (float)k), 7.0f, 13.0f, 9, 1.1f);
    st.noise(CityVoiceKind::Murmur, Vec3(9, 1.5f, z), 1.2f);
    st.noise(CityVoiceKind::Murmur, Vec3(-9, 1.5f, z + 12), 1.2f);
}

// ================================================================ the marathon
bool prepareMarathon(EventSite& s, const EventGround& g, int which) {
    static const struct { Vec3 a, b; const char* name; } at[2] = {
        { { 200, 0, -640 }, { 200, 0, -320 }, "Madison Avenue, mile twenty" }, { { 2540, 0, -410 }, { 2540, 0, -80 }, "Larkin Avenue, Kings, mile twenty" } };
    if (which >= 2 || !procession(s, g, at[which].a, at[which].b, 12.0f)) return false;
    nameSite(s, at[which].name);
    lineUp(s, g, 8.4f, 2.4f, -s.length + 22, s.length - 22, 547u + (uint32_t)which);
    return s.crowd.size() > 40;
}
void stageMarathon(EventStage& st) {
    const Route r = routeOf(st.site);
    st.crowd(1.0f, 1.4f);
    // The field runs through once: the last one is by before the barriers go.
    const float length_ = r.length(), last = st.secs(st.plan.clear - st.plan.run) - length_ / 3.0f - 4.0f;
    const Vec3 table(5.6f, 0, 12.0f);
    float near_ = 1e9f;
    const int lanes = 8;
    for (int i = 0; i < 96; ++i) {
        const int lane = i % lanes;
        const float v = 3.05f + .10f * (float)((lane * 5) % lanes), start = -34.0f + (last + 34.0f) * ((float)i + .8f * unit((uint32_t)i, st.plan.seed)) / 96.0f;
        const float s = v * (st.run - start);
        if (s < 0 || s > length_) continue;
        Vec3 p;
        float yaw;
        const float side = -3.5f + .98f * (float)lane;
        r.at(s, side, p, yaw);
        if (std::fabs(yaw) < .01f && lane == lanes - 1) near_ = std::min(near_, std::fabs(p.z - (table.z + 2.8f)));
        EventPerson* e = st.walker(3000u + (uint32_t)i, p, yaw, s, v);
        if (e) { e->pose = EventPose::Run; e->settle = 1.0f; }
    }
    st.thing(EventThing::Arch, Vec3(0, 0, r.half - 24.0f), PI, st.up(0, 3));
    for (float x : { -4.6f, 4.6f }) if (st.up(0, 3) > .9f) st.solid(Vec3(x, 2.2f, r.half - 24.0f), .55f, 2.2f, .55f);
    st.thing(EventThing::MileSign, Vec3(-6.3f, 0, -30.0f), 0, st.up(1, 3));
    for (int k = 0; k < 3; ++k) {
        const Vec3 at(table.x, 0, table.z - 4.0f * (float)k);
        st.thing(EventThing::WaterTable, at, -HALF_PI, st.up(2, 3));
        if (st.up(2, 3) > .9f) st.solid(at + Vec3(0, .38f, 0), .38f, .38f, 1.2f);
        if (EventPerson* e = st.who(20u + (uint32_t)k, at + Vec3(-.75f, 0, .6f), -HALF_PI, FolkAct::Stand, EventPose::Offer)) e->prop = EventThing::Cup;
        st.who(30u + (uint32_t)k, at + Vec3(.85f, 0, -.3f), -HALF_PI, FolkAct::Wipe);
    }
    for (int k = 0; k < 14; ++k) {                                            // cups dropped behind the tables
        const uint32_t h = mix(st.plan.seed, 70u + (uint32_t)k);
        if (st.run > 4.0f * (float)k && st.phase != EventPhase::Building) st.thing(EventThing::Cup, st.pose(Vec3(3.6f + 1.6f * both(h, 1), .04f, 18.0f + 12.0f * unit(h, 2)), 6.0f * unit(h, 3), HALF_PI));
    }
    if (st.running() || st.phase == EventPhase::Building) st.spots.push_back({ st.site.p(table.x - 1.0f, 0, table.z + 2.8f), 1.8f, true });
    st.beat = saturate(1.35f - near_ / 6.0f);
    if (st.running()) for (float z : { -40.0f, 14.0f, 70.0f }) st.noise(CityVoiceKind::Murmur, Vec3(z > 0 ? 9.0f : -9.0f, 1.5f, z), 1.1f);
}

// ================================================================ the march for benches
bool prepareProtest(EventSite& s, const EventGround& g, int which) {
    static const struct { Vec3 at; float yaw; const char* name; } at[3] = {
        { { -288, 0, 684 }, 0, "Hamilton Green, the corner lawn" }, { { 2249, 0, 214 }, 0, "Kings Plaza" }, { { -127, 0, 426 }, HALF_PI, "Hamilton Green, by the gate" } };
    if (which >= 3) return false;
    bool room = false;
    for (float d = 0; d < 44 && !room; d = d > 0 ? -d : 4 - d) for (float e : { 0.0f, 3.0f, -3.0f, 6.0f, -6.0f }) {
        const Vec3 along(std::sin(at[which].yaw), 0, std::cos(at[which].yaw));
        if ((room = clearing(s, g, at[which].at + along * d + Vec3(along.z, 0, -along.x) * e, at[which].yaw, 10.4f, 11.5f))) break;
    }
    if (!room) return false;
    nameSite(s, at[which].name);
    lineUp(s, g, 9.3f, 1.6f, -11, 11, 881u + (uint32_t)which);
    return true;
}
void stageProtest(EventStage& st) {
    const Lap lap{ 6.5f, 3.6f };
    const float v = st.running() ? .85f : 0.0f, L = lap.length();
    const float gone = .85f * std::max(0.0f, std::min(st.run, st.secs(st.plan.clear - st.plan.run)));
    const int n = 17;
    for (int i = 0; i < n; ++i) {
        Vec3 p;
        float yaw;
        const float s = L * (float)i / n + gone;
        lap.at(s, p, yaw);
        EventPerson* e = st.who(100u + (uint32_t)i, p, yaw, FolkAct::Stand, i % 4 == 3 ? EventPose::Wave : EventPose::Sign);
        if (!e) continue;
        e->travel = s; e->speed = v;
        e->prop = (EventThing)((int)EventThing::SignBench + i % 4 % 4);
        if (i % 4 == 2) e->prop = (EventThing)((int)EventThing::SignBench + 2 + (i / 4) % 2);
    }
    // In the middle somebody on a crate, and a bench they brought themselves.
    st.thing(EventThing::Crate, Vec3(0, 0, 2.2f), 0, st.up());
    if (EventPerson* e = st.who(130, Vec3(0, .235f, 2.2f), 0, FolkAct::Stand, st.running() ? EventPose::Shout : EventPose::Folk)) e->raised = 1;
    for (float x : { -1.85f, 1.85f }) st.who(131u + (x > 0), Vec3(x, 0, -2.0f), 0, FolkAct::Stand, EventPose::Banner);
    if (st.up() > .9f) st.thing(EventThing::HeldBanner, st.pose(Vec3(0, 1.25f, -1.67f), 0));
    for (int i = 0; i < 4; ++i) {
        const float x = i & 1 ? 7.4f : -7.4f, z = i & 2 ? 7.5f : -7.5f;
        const Vec3 l(x, 0, z);
        st.who(140u + (uint32_t)i, l, x > 0 ? -HALF_PI : HALF_PI, st.play.mask & (1u << i) ? FolkAct::Clap : i & 1 ? FolkAct::Wait : FolkAct::Pockets);
        if (st.running()) st.spots.push_back({ st.site.p(l.x, 0, l.z), 1.7f, !(st.play.mask & (1u << i)) });
    }
    st.crowd(.55f, 1.6f);
    if (st.running()) { st.noise(CityVoiceKind::Murmur, Vec3(0, 1.6f, 0), 1.3f); st.noise(CityVoiceKind::Buckets, Vec3(3, 1, -4), .5f); }
}
}
} // namespace pm
