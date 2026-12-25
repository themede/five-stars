// What people dress up or wrap up for: fireworks, a ball game, a wedding, the first snow.
#include "CityEventsStage.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace cityevent {
namespace {
bool evening(const EventStage& st) { return st.feed.hour > 18.2f || st.feed.hour < 6.8f; }
}

// ================================================================ fireworks
bool prepareFireworks(EventSite& s, const EventGround& g, int which) {
    static const struct { Vec3 at; Vec3 barge; const char* name; } at[2] = {
        { { 746, 0, -190 }, { 905, 0, -190 }, "The Riverfront walk, off 20th Street" }, { { 746, 0, 60 }, { 905, 0, 60 }, "The Riverfront walk, off 23rd Street" } };
    if (which >= 2) return false;
    Vec3 p = at[which].at;
    for (float d = 0; d < 80; d = d > 0 ? -d : 4 - d)
        for (float e : { 0.0f, 4.0f, -4.0f, 7.0f, -7.0f }) if (clearing(s, g, p + Vec3(e, 0, d), HALF_PI, 13.6f, 5.6f)) {
            nameSite(s, at[which].name);
            s.marks = { at[which].barge };
            // Everybody faces the water, in three loose rows.
            uint32_t rng = 1200u + (uint32_t)which;
            for (int i = 0; i < 54; ++i) {
                EventStander w;
                w.at = s.p(-13.0f + 26.0f * ((float)(i % 18) + nykit::rnd(rng) * .5f) / 18.0f, 0, 4.6f - 2.1f * (float)(i / 18) - .6f * nykit::rnd(rng));
                w.from = w.at - s.fwd() * (3.0f + w.at.z - std::floor(w.at.z)) - s.right() * .01f;
                w.yaw = s.yaw + nykit::pick(rng, -.15f, .15f); w.seed = mix(rng, 3);
                w.walks = g.line(w.from, w.at, .26f);
                if (std::fabs(dot(w.at - s.at, s.right()) - 9.5f) < 1.4f) continue;
                if (lengthXZ(w.at - s.p(9.5f, 0, -3.5f)) > 3.0f && g.free(w.at, .3f)) s.crowd.push_back(w);
            }
            return s.crowd.size() > 30;
        }
    return false;
}
void stageFireworks(EventStage& st) {
    const Vec3 barge = st.site.marks[0] + Vec3(0, -.35f + .06f * st.wave(.11f), 0);
    const float show = st.phase == EventPhase::Closing ? smoothstep01(st.u) : st.phase == EventPhase::Clearing ? 1.0f - smoothstep01((st.u - .6f) / .4f) : 1.0f;
    // Towed in from upriver.
    const Vec3 hull = barge + Vec3(0, 0, 160.0f * (1.0f - show));
    st.thing(EventThing::Barge, nykit::pose(hull, HALF_PI + .02f * st.wave(.05f), .008f * st.wave(.13f)));
    for (int i = 0; i < 6; ++i) st.thing(EventThing::MortarRack, nykit::pose(hull + Vec3(-2.0f + 2.0f * (float)(i % 3), .92f, -5.0f + 4.0f * (float)(i / 3)), 0));
    const Vec3 desk(9.5f, 0, -3.5f);
    st.thing(EventThing::RelayBox, desk, PI, st.up());
    if (st.up() > .9f) st.solid(desk + Vec3(0, .8f, 0), .45f, .8f, .27f);
    st.who(100, desk + Vec3(1.3f, 0, -.2f), .1f, FolkAct::OnHips);
    st.crowd(1.0f, 60.0f);
    for (float x : { -8.0f, 0.0f, 8.0f }) st.noise(CityVoiceKind::Murmur, Vec3(x, 1.6f, 2), .8f);
    if (st.run < 0) return;

    // Every shell is a line in a table that nobody wrote: its number says when, where and what.
    const float stop = st.secs(st.plan.clear - st.plan.run), every = .95f, climb = 1.7f, life = 3.1f;
    auto shell = [&](uint32_t h, float s, bool big) {
        if (s < 0 || s > climb + life) return;
        const float high = big ? 125.0f + 40.0f * unit(h, 1) : 80.0f + 60.0f * unit(h, 1);
        const Vec3 from = hull + Vec3(2.0f * both(h, 2), 1.8f, 5.0f * both(h, 3)), top = barge + Vec3(24.0f * both(h, 4), high, 75.0f * both(h, 5) * (big ? 1.2f : 1.0f));
        if (s < climb) {
            const float a = s / climb, b = std::max(a - .10f, 0.0f);
            auto way = [&](float f) { return lerp(from, top, 1.0f - sq(1.0f - f)); };
            st.thing(EventThing::ShellTrail, eventSpan(way(b), way(a) + Vec3(0, .01f, 0), .9f));
            return;
        }
        const float a = (s - climb) / life;
        st.out.bangs.push_back({ top, big ? 1.5f : 1.0f, s - climb, h });
        const int sort = (int)(mix(h, 6) % 5u);
        const float size = (big ? 46.0f : 30.0f) * (1.0f - std::exp(-5.5f * a)) * (.85f + .3f * unit(h, 7));
        const bool late = a > .34f;
        const EventThing w = big || sort == 4 ? (late ? EventThing::WillowLate : EventThing::WillowEarly) : (EventThing)((int)EventThing::BurstRed + 2 * sort + (late ? 1 : 0));
        // It thins and drops, and is gone from the outside in.
        const float fade = a > .82f ? (1.0f - a) / .18f : 1.0f;
        st.thing(w, nykit::pose(top + st.feed.wind * (1.6f * a) - Vec3(0, 12.0f * a * a, 0), 6.0f * unit(h, 8), 0, 0, std::max(size * (.55f + .45f * fade), .5f)));
        static const Vec3 glow[5] = { { 1, .3f, .2f }, { 1, .7f, .3f }, { .4f, 1, .45f }, { .4f, .6f, 1 }, { 1, .7f, .3f } };
        const float bright = std::exp(-4.0f * a);
        if (bright > .08f && st.out.lights.size() < 8) { EventLight l; l.pos = top; l.color = glow[big ? 1 : sort]; l.power = (big ? 60000.0f : 26000.0f) * bright; l.range = 260.0f; st.out.lights.push_back(l); }
    };
    const float lull = 12.0f;
    for (int i = std::max(0, (int)((st.run - climb - life) / every)); (float)i * every <= st.run; ++i) {
        const float at = (float)i * every;
        // Every twelve seconds a pause to breathe, or for the last one.
        if (at > stop - climb - life || std::fmod(at, lull) > 8.6f) continue;
        const uint32_t h = mix(st.plan.seed, (uint32_t)i);
        shell(h, st.run - at, false);
        if (unit(h, 11) < .45f) shell(mix(h, 5), st.run - at - .35f, false);
    }
    if (st.play.done) for (int i = 0; i < 16; ++i) shell(mix(st.plan.seed, 5000u + (uint32_t)i), st.play.since - .22f * (float)i, true);
    if (st.running()) {
        st.beat = std::fmod(st.run, lull) > 8.6f && !st.play.done ? 1.0f : .2f;
        st.spots.push_back({ st.site.p(desk.x, 0, desk.z - 1.0f), 1.6f, !st.play.done });
    }
}

// ================================================================ the ball game
bool prepareBallGame(EventSite& s, const EventGround& g, int which) {
    if (which >= 2) return false;
    int found = 0;
    for (float z = ny::kParkZ0 + 24; z < ny::kParkZ1 - 20; z += 4.0f)
        for (float x = ny::kParkX0 + 18; x < ny::kParkX1 - 14; x += 4.0f)
            for (float yaw : { 0.0f, HALF_PI }) {
                if (which && x < -200) continue;                      // the second pitch is on the other side
                if (!g.free(Vec3(x, 0, z), .4f) || !clearing(s, g, Vec3(x, 0, z), yaw, 11.0f, 15.5f)) continue;
                if (found++ < which) continue;
                nameSite(s, which ? "Hamilton Green, the east lawn" : "Hamilton Green, the west lawn");
                return true;
            }
    return false;
}
void stageBallGame(EventStage& st) {
    // Home at the near end, the bases ten metres on: a park pitch, played with a soft ball.
    const Vec3 home(0, 0, -9.5f), mound(0, 0, -.8f);
    const float d = 7.4f;
    const Vec3 first = home + Vec3(d, 0, d), second = home + Vec3(0, 0, 2 * d), third = home + Vec3(-d, 0, d);
    const float up = st.up();
    st.thing(EventThing::HomePlate, home, 0, up);
    for (const Vec3& b : { first, second, third }) st.thing(EventThing::Base, b, HALF_PI * .5f, up);
    st.thing(EventThing::Backstop, home + Vec3(0, 0, -4.4f), 0, up);
    if (up > .9f) st.solid(home + Vec3(0, 1.8f, -4.4f), 2.3f, 1.8f, .08f);
    st.thing(EventThing::ScoreBoard, Vec3(-8.6f, 0, 14.6f), PI - .3f, up);
    for (int e = 0; e < 2; ++e) {
        const float x = e ? 10.0f : -10.0f;
        const Vec3 l(x, 0, -8.6f);
        st.thing(EventThing::Bleacher, l, e ? -HALF_PI : HALF_PI, up);
        if (up > .9f) st.solid(l + Vec3(e ? .6f : -.6f, .55f, 0), .9f, .55f, 3.0f);
        for (int i = 0; i < 9; ++i) {
            const int row = i % 3;
            const uint32_t id = 200u + 20u * (uint32_t)e + (uint32_t)i;
            if (unit(st.plan.seed, id) > .8f) continue;
            // The feet of a row are on the boards of the one before it.
            const float seat = .425f + .42f * (float)row, floor_ = row ? .42f * (float)row : 0.0f;
            if (EventPerson* p = st.who(id, l + Vec3((e ? 1.0f : -1.0f) * .7f * (float)row, floor_, -2.3f + 1.6f * (float)(i / 3) + .35f * (float)row), e ? -HALF_PI : HALF_PI, i % 4 == 0 ? FolkAct::SitDrink : i % 4 == 1 ? FolkAct::SitTalk : FolkAct::Sit)) { p->raised = (uint8_t)(row ? 1 : 0); p->fit.seat = seat - floor_; if (p->act == FolkAct::SitDrink) p->act = FolkAct::SitCrossed; }
        }
    }
    // One pitch every nine seconds. The ball leaves the hand at .75 of the throw.
    const float period = 9.0f, c = st.running() ? std::fmod(st.run, period) : 0.0f, let = 3.6f, fly = .62f;
    const int no = (int)(std::max(st.run, 0.0f) / period);
    const uint32_t h = mix(st.plan.seed, (uint32_t)no);
    const Vec3 hand = mound + Vec3(.18f, 1.62f, .5f - 1.0f), plate = home + Vec3(0, .95f, .25f);
    const Vec3 spot = home + Vec3(-.95f, 0, 0);
    const bool mine = st.running() && !st.play.done && lengthXZ(st.feed.player - st.site.p(spot.x, 0, spot.z)) < 2.4f;
    const bool hit = !mine && unit(h, 1) < .6f, over = st.play.done && st.play.since < 4.0f;
    const float s = c - let, in = s / fly;
    if (EventPerson* p = st.who(100, mound, PI, FolkAct::Stand, st.running() ? EventPose::Pitch : EventPose::Folk)) p->level = saturate((c - 2.4f) / 1.6f);
    st.who(101, home + Vec3(0, 0, -1.5f), 0, FolkAct::Stand, st.running() ? EventPose::Catcher : EventPose::Folk);
    if (!mine) if (EventPerson* p = st.who(102, home + Vec3(-.80f, 0, .05f), 0, FolkAct::Stand, st.running() ? EventPose::Bat : EventPose::Folk)) { p->level = saturate((s - fly + .24f) / .42f) * (1.0f - smoothstep01((c - 5.6f) / .8f)); p->yaw += .55f; }
    st.who(103, home + Vec3(1.3f, 0, -2.6f), -.3f, FolkAct::OnHips);
    // Where a hit comes down: in the hands of one of these.
    const Vec3 field[5] = { first + Vec3(-.9f, 0, 1.2f), second + Vec3(1.6f, 0, .4f), third + Vec3(1.0f, 0, 1.0f), Vec3(4.6f, 0, 12.4f), Vec3(-4.4f, 0, 12.8f) };
    const int whose = (int)(mix(h, 2) % 5u);
    for (int i = 0; i < 5; ++i) {
        const Vec3 to = home - field[i];
        const bool back = hit && i == whose && s > fly + 1.35f;
        if (EventPerson* p = st.who(110u + (uint32_t)i, field[i], std::atan2(to.x, to.z), FolkAct::Stand, st.running() ? (back ? EventPose::Throw : EventPose::Ready) : EventPose::Folk)) p->level = back ? saturate((s - fly - 1.35f) / 1.4f) : 0.0f;
    }
    if (st.running() && s >= 0) {
        Vec3 ball;
        bool seen = true;
        auto lob = [](const Vec3& a, const Vec3& b, float f, float rise) { return lerp(a, b, f) + Vec3(0, 4.0f * rise * f * (1 - f), 0); };
        const Vec3 glove = field[whose] + normalizeSafe(home - field[whose], Vec3(0, 0, -1)) * .45f + Vec3(0, 1.25f, 0);
        const float back = 1.35f + .75f * 1.4f;                                     // caught, turned, thrown at .75
        if (over) { const float f = st.play.since / 4.0f; ball = plate + Vec3(6.0f * f, 34.0f * f - 26.0f * f * f, 85.0f * f); }
        else if (in < 1) ball = lob(hand, plate, in, .12f);
        else if (!hit) { ball = home + Vec3(-.02f, .85f, -.95f); seen = s < fly + 1.8f; }
        else if (s < fly + 1.3f) ball = lob(plate, glove, saturate((s - fly) / 1.3f), 3.0f);
        else if (s < fly + back) { ball = glove; seen = s < fly + 1.5f; }                              // in his hand by then
        else { const float f = (s - fly - back) / .8f; ball = lob(field[whose] + Vec3(0, 1.6f, 0), mound + Vec3(0, 1.3f, .4f), std::min(f, 1.0f), 1.0f); seen = f < 1; }
        if (seen) st.thing(EventThing::Ball, st.pose(ball, 5 * s));
        const float off = std::fabs(s - fly);
        st.beat = saturate(1.6f - off / .28f) * (s < fly + .25f ? 1.0f : 0.0f);
    }
    if (mine) {                                                                       // the bat in the player's hands
        const Vec3 a = normalizeSafe(Vec3(st.feed.aim.x, 0, st.feed.aim.z), Vec3(0, 0, 1)), r(a.z, 0, -a.x);
        st.thing(EventThing::Bat, eventSpan(st.feed.player + a * .25f + r * .25f + Vec3(0, 1.25f, 0), st.feed.player + r * .55f - a * .1f + Vec3(0, 2.2f, 0), 1.0f));
        Mat4& m = st.out.things.back().at;
        std::swap(m.m[1][0], m.m[2][0]); std::swap(m.m[1][1], m.m[2][1]); std::swap(m.m[1][2], m.m[2][2]);
    }
    if (st.running()) { st.spots.push_back({ st.site.p(spot.x, 0, spot.z), 1.5f, !st.play.done }); st.noise(CityVoiceKind::Murmur, home + Vec3(8, 1.4f, 0), hit && s > fly ? 1.4f : .7f); }
}

// ================================================================ the wedding
namespace {
// Down the steps to the kerb: the height under the couple, eased over the treads.
float stairs(const EventStage& st, float z) {
    float sum = 0;
    for (int i = -2; i <= 2; ++i) { const Vec3 p = st.site.p(0, 0, z + .12f * (float)i); const float y = st.ground.floor(p.x, p.z, 1.2f); sum += y > -10 ? y : 0.0f; }
    return sum / 5;
}
}
bool prepareWedding(EventSite& s, const EventGround& g, int which) {
    if (which >= 2) return false;
    if (which == 0) {
        // The cathedral's own front: fwd is west, from the doors to the avenue.
        const NyBlock& b = g.city().site(NySite::Cathedral);
        const float z = b.centre().z;
        s.at = Vec3(-46.0f, 0, z); s.yaw = -HALF_PI; s.wide = 14; s.length = 14;
        // One stretch of the avenue, for the carriage.
        s.area = { -72.0f, std::max(z - 24.0f, -470.0f), -36.0f, std::min(z + 24.0f, -410.0f) };
        closeRoads(s, g);
        nameSite(s, "St Aldric's Cathedral");
        s.high = 1;                                                      // there are steps
    } else {
        if (!clearing(s, g, Vec3(2249, 0, 226), HALF_PI, 9.0f, 11.5f)) return false;
        nameSite(s, "Kings Plaza");
    }
    // Guests on both sides of the way, turned to it.
    uint32_t rng = 1500u + (uint32_t)which;
    for (int i = 0; i < 30; ++i) {
        const float e = i & 1 ? 1.0f : -1.0f, z = -3.0f + .92f * (float)(i / 2);
        Vec3 p = s.p(e * (1.9f + .8f * (float)((i / 2) % 2) + nykit::pick(rng, -.1f, .1f)), 0, z);
        if (z > 5.6f) continue;
        p.y = g.floor(p.x, p.z, 1.1f);
        if (p.y < -1 || !g.free(p, .16f)) continue;
        EventStander w;
        w.at = w.from = p; w.yaw = s.yaw - e * HALF_PI; w.seed = mix(rng, 7u + (uint32_t)i);
        s.crowd.push_back(w);
    }
    return s.crowd.size() > 12;
}
void stageWedding(EventStage& st) {
    const float top = st.site.high > 0 ? -4.6f : -8.0f, foot = 5.4f, v = .75f, way = foot - top;
    const float up = st.up();
    // Down the steps, up again, because the photographer was changing the film.
    const float rest = 5.0f, period = 2.0f * way / v + 2.0f * rest, c = st.running() ? std::fmod(st.run, period) : 0.0f;
    const float go = way / v;
    const bool down = c >= rest && c < rest + go, back = c >= 2 * rest + go;
    const float z = c < rest ? top : down ? top + v * (c - rest) : back ? foot - v * (c - 2 * rest - go) : foot;
    const auto y = [&](float at) { return st.site.high > 0 ? stairs(st, at) : 0.0f; };
    if (st.site.high <= 0) st.thing(EventThing::FlowerArch, Vec3(0, 0, top - .9f), 0, up);
    for (int i = 0; i < 6; ++i) {
        const float x = i & 1 ? 1.25f : -1.25f, q = -2.6f + 2.6f * (float)(i / 2);
        st.thing(EventThing::FlowerPost, Vec3(x, y(q), q), 0, up);
        if (i > 1 && up > .8f && st.site.high <= 0) st.span(EventThing::Rope, Vec3(x, .93f, q - 2.6f), Vec3(x, .93f, q), .035f);
    }
    for (int i = 0; i < 2; ++i) {
        EventPerson* e = st.who(100u + (uint32_t)i, Vec3(i ? .36f : -.36f, y(z), z), back ? PI : 0, i ? FolkAct::Stand : FolkAct::Clap, EventPose::Wave);
        if (!e) continue;
        if (st.site.high > 0) e->raised = 3;                             // on stairs: the ground under them is a stair
        if (down || back) { e->travel = down ? v * (c - rest) : v * (c - 2 * rest - go); e->speed = v; }
        else if (i) { e->pose = EventPose::Folk; e->act = FolkAct::Talk; }
    }
    st.crowd(1.0f, 1.5f);
    if (EventPerson* e = st.who(104, Vec3(-1.5f, 0, foot + 1.6f), 2.7f, FolkAct::Photo)) (void)e;
    // The carriage waits along the kerb, the horse half asleep.
    if (st.phase != EventPhase::Closing) {
        const Vec3 l(0, 0, st.site.high > 0 ? 8.7f : 9.2f);
        const WagonSize& size = wagonSize(WagonKind::Carriage);
        st.wagon(WagonKind::Carriage, l, HALF_PI);
        st.solid(l + Vec3(0, .8f, 0), size.half, .8f, size.wide);
    }
    const float by = std::fabs(z - 1.2f);
    if (st.running() && (down || back)) {
        st.beat = saturate(1.5f - by / 2.4f);
        // Rice and petals over them as they pass.
        for (int i = 0; i < 6; ++i) {
            const float f = (float)st.turns(.75, .167 * i), e = i & 1 ? 1.0f : -1.0f;
            const Vec3 p(e * (1.7f * (1 - f)), y(z) + 1.4f + 3.2f * f * (1 - f) + .5f * f - .9f * f * f, z + .5f * (float)(i % 3) - .4f);
            st.thing(EventThing::Rice, st.pose(p, 2 * f, f, 0, .35f + .9f * f));
        }
        st.flutter(EventThing::ConfettiA, EventThing::ConfettiB, Vec3(0, y(z), z), .7f, 2.4f, 4, .9f);
    }
    if (st.play.done && st.play.since < 2.5f) st.thing(EventThing::Rice, nykit::pose(st.feed.player + Vec3(0, 1.6f + 1.2f * st.play.since - st.play.since * st.play.since, 0), st.play.since, 0, 0, 1.0f + st.play.since));
    if (st.running()) st.spots.push_back({ st.site.p(3.0f, 0, 1.2f), 2.0f, !st.play.done });
    if (st.running()) st.noise(c < rest + 3 ? CityVoiceKind::Organ : CityVoiceKind::Violin, Vec3(0, 2, -8), .9f);
    st.noise(CityVoiceKind::Murmur, Vec3(0, 1.5f, 1), .7f);
}

// ================================================================ the first snow
bool prepareFirstSnow(EventSite& s, const EventGround& g, int which) {
    static const struct { Vec3 at; const char* name; } at[4] = {
        { { 28, 0, 523 }, "Before the museum" }, { { -291, 0, 685 }, "Hamilton Green, the corner lawn" }, { { -127, 0, 424 }, "Hamilton Green, by the gate" }, { { 2249, 0, 214 }, "Kings Plaza" } };
    if (which >= 4) return false;
    for (float d : { 0.0f, 3.0f, -3.0f, 6.0f, -6.0f }) for (float yaw : { 0.0f, HALF_PI })
        if (clearing(s, g, at[which].at + Vec3(d, 0, 0), yaw, 11.0f, 11.0f)) { nameSite(s, at[which].name); return true; }
    return false;
}
void stageFirstSnow(EventStage& st) {
    const float lay = st.phase == EventPhase::Closing ? smoothstep01(st.u) : st.phase == EventPhase::Clearing ? 1.0f - smoothstep01(st.u) : 1.0f;
    // It lies in low drifts; the ground's own white comes from scene().snow.
    for (int i = 0; i < 26; ++i) {
        const uint32_t h = mix(st.plan.seed, 40u + (uint32_t)i);
        const float r = 1.5f + 2.6f * unit(h, 3);
        Mat4 m = st.pose(Vec3(10.0f * both(h, 1), .004f, 10.0f * both(h, 2)), 6 * unit(h, 4), 0, 0, r);
        for (int k = 0; k < 3; ++k) { m.m[1][k] *= lay / r + .001f; m.m[2][k] *= .6f + .5f * unit(h, 5); }
        if (lay > .02f) st.thing(EventThing::Drift, m);
    }
    // One is finished already, a second in hand, the third is the player's.
    auto man = [&](const Vec3& l, float yaw, int parts, float grow, float size) {
        static const EventThing part[3] = { EventThing::SnowBig, EventThing::SnowMid, EventThing::SnowHead };
        static const float high[3] = { 0, .80f, 1.36f };
        for (int k = 0; k < std::min(parts, 3); ++k) st.thing(part[k], l + Vec3(0, high[k] * size, 0), yaw, 1, size);
        if (parts < 3 && grow > .02f) st.thing(part[parts], l + Vec3(0, parts ? high[parts] * size : 0, 0), yaw + 5 * grow, 1, size * std::max(grow, .15f));
        if (parts > 0) st.solid(l + Vec3(0, .7f, 0), .45f * size, .7f, .45f * size);
    };
    const float up = st.up();
    if (up > .3f) man(Vec3(6.4f, 0, 5.2f), -2.3f, 3, 0, 1.0f);
    if (up > .6f) man(Vec3(-6.2f, 0, 6.0f), 2.2f, st.running() ? 1 + (int)(2.2f * st.u) : 1, 0, .85f);
    st.who(100, Vec3(-6.1f, 0, 4.7f), 0, FolkAct::Kneel);
    st.who(101, Vec3(-5.0f, 0, 6.6f), -2.0f, FolkAct::OnHips);
    st.who(102, Vec3(5.1f, 0, 3.7f), .75f, FolkAct::Photo);
    const Vec3 mine(0, 0, 3.6f);
    const float grow = st.play.held > 0 ? st.play.held / st.info.hold : 0.0f;
    if (st.running() || st.play.got) man(mine, PI, st.play.got, grow, 1.0f);
    if (st.running()) for (int k = 0; k < 3; ++k) st.spots.push_back({ st.site.p(mine.x, 0, mine.z - 1.1f), 1.7f, st.play.got == k });
    // Two pairs at it with snowballs. A throw takes 1.3 s and the ball goes at .75 of it.
    for (int pair = 0; pair < 2; ++pair) {
        const Vec3 a(pair ? -8.6f : 1.2f, 0, pair ? -7.4f : -6.2f), b = a + Vec3(7.0f, 0, pair ? 1.2f : -1.6f);
        for (int e = 0; e < 2; ++e) {
            const float period = 4.2f, c = (float)(st.turns(1.0 / period, .5 * e + .23 * pair) * period), level = saturate(c / 1.3f);
            const Vec3 me = e ? b : a, you = e ? a : b, d = you - me;
            const float yaw = std::atan2(d.x, d.z);
            EventPerson* p = st.who(110u + (uint32_t)(pair * 2 + e), me, yaw, FolkAct::Stand, st.running() ? EventPose::Throw : EventPose::Folk);
            if (!p) continue;
            p->level = c < 1.3f ? level : 0.0f;
            const float f = (c - .98f) / .75f;
            if (st.running() && f > 0 && f < 1) {
                const Vec3 from = me + Vec3(0, 1.62f, 0) + normalize(d) * .45f, to = you + Vec3(.9f * (e ? 1.0f : -1.0f), .1f, 0);
                st.thing(EventThing::Snowball, st.pose(lerp(from, to, f) + Vec3(0, 4.0f * .7f * f * (1 - f), 0)));
            }
        }
    }
    // A sled goes round behind somebody patient.
    const float s = 1.0f * std::max(0.0f, st.run);
    if (st.running()) {
        // The middle of it is kept clear for the others: round the outside.
        const Lap wide{ 1.2f, 9.6f };
        Vec3 p, q;
        float yaw, turned;
        wide.at(s, p, yaw);
        wide.at(s - 1.75f, q, turned);
        if (EventPerson* e = st.who(120, p, yaw, FolkAct::Stand, EventPose::Walk)) {
            e->travel = s; e->speed = 1.0f; e->settle = 0;
            st.thing(EventThing::Sled, q, turned);
            const Vec3 f(std::sin(yaw), 0, std::cos(yaw)), r(f.z, 0, -f.x);
            st.span(EventThing::Rope, p + r * .24f - f * .10f + Vec3(0, .78f, 0), q + Vec3(std::sin(turned), 0, std::cos(turned)) * .62f + Vec3(0, .22f, 0), .018f);
        }
    }
    st.talkers(130, Vec3(8.2f, 0, -1.8f), 1.0f);
    if (st.running()) st.noise(CityVoiceKind::Playground, Vec3(0, 1.3f, -5), .8f);
    if (evening(st)) st.light(Vec3(0, 5, 0), Vec3(.7f, .8f, 1), 120, 16);
}
}
} // namespace pm
