// The rink from morning to night, the evening the great tree is lit, and the singers.
#include "NySeasonsLifeStage.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace seasonlife {
namespace {
// Lanes inside the boards, against the clock as on every rink. In a lane all go at one
// pace, so nobody ever runs into anybody.
const Lane kLane[kLanes] = { { 1.15f, 3.3f, 9 }, { 2.05f, 2.7f, 7 }, { 2.95f, 2.1f, 5 }, { 3.75f, 1.2f, 4 } };
const SeasonThing kWarmHats[4] = { SeasonThing::BobbleHat, SeasonThing::Earmuffs, SeasonThing::RedCap, SeasonThing::BobbleHat };
float busy(float hour) { return hour < 12 ? .45f : hour < 16 ? .75f : hour < 21.5f ? 1.0f : .5f; }
}
const Lane& lane(int i) { return kLane[(size_t)i]; }

void ice(LifeStage& st, const SeasonSquare& q, int which, bool closed) {
    const uint32_t base = 0x1CE00u + 4096u * (uint32_t)which;
    const bool     shut = closed;
    const Vec3     up(0, kIce, 0);
    // Before anybody is let on: the machine, lane after lane. Nobody comes while it is out.
    const uint32_t mach = base + 950u;
    Vec3  mp;
    float my;
    const Rounded round{ q.hx - 1.9f, q.hz - 1.9f, std::min(2.6f, q.hz - 2.0f) };
    round.at((float)std::fmod(st.t * 1.7, (double)round.length()), mp, my);
    const Vec3 machine = q.p(mp.x, 0, mp.z) + Vec3(0, .075f, 0);
    const bool out_ = st.here(mach, machine, shut && st.between(7.0f, 9.7f), 2.0f);
    closed = closed || out_;
    for (int l = 0; l < kLanes; ++l) {
        const Lane& a = kLane[(size_t)l];
        const float hx = q.hx - a.in, hz = q.hz - a.in;
        if (hz < 1.2f) continue;
        const Rounded way{ hx, hz, std::max(.9f, std::min(2.9f, .45f * std::min(q.hx, q.hz) + 1.0f) - a.in * .30f) };
        const float   len = way.length();
        // No closer than 4.2 m behind the next one.
        const int n = std::min(a.n, (int)(len / 4.2f));
        const double gone = st.t * a.speed;
        for (int i = 0; i < n; ++i) {
            const uint32_t id = mix(base + (uint32_t)l * 32u, 1u + (uint32_t)i);
            const float    s = (float)std::fmod(gone + (double)(len * ((float)i + .22f * both(id, 1)) / (float)n), (double)len);
            Vec3  p;
            float yaw;
            way.at(s, p, yaw);
            const Vec3 at = q.p(p.x, 0, p.z) + up;
            if (!st.here(id, at, !closed && unit(id, 2) < busy(st.hour))) continue;
            Vec3  p2;
            float yaw2;
            way.at(s + .25f, p2, yaw2);
            const float bend = clampf(std::remainder(yaw2 - yaw, TWO_PI) / .25f, -1, 1);
            const bool  learner = l == kLanes - 1, kid = learner ? unit(id, 3) < .7f : unit(id, 3) < .25f;
            const bool  back = !learner && unit(id, 4) < .10f;
            SeasonPerson& m = kid ? st.child(id, at, yaw + q.yaw + (back ? PI : 0.0f),
                                             learner ? SeasonPose::Learn
                                             : back  ? SeasonPose::SkateBack
                                                     : SeasonPose::Skate)
                                  : st.person(id, at, yaw + q.yaw + (back ? PI : 0.0f),
                                              learner ? SeasonPose::Learn
                                              : back  ? SeasonPose::SkateBack
                                                      : SeasonPose::Skate);
            m.body.travel = (float)std::fmod(gone, 3600.0) + 3.0f * unit(id, 5);
            m.body.speed = a.speed;
            m.lean = bend * a.speed * a.speed * .055f;
            m.skates = true;
            m.dress = SeasonDress::Thick;
            m.talk = (uint8_t)SeasonSet::Holiday;
            if (unit(id, 6) < .55f) m.hat = kWarmHats[mix(id, 7) & 3u];
            if (!learner && !back && st.hour > 17 && unit(id, 8) < .12f) {
                m.hand = SeasonThing::HandLantern;
                st.light(at + Vec3(0, 1.3f, 0), Vec3(1, .45f, .2f), 1.2f, 5);
            }
            if (learner && kid)
                st.thing(SeasonThing::SkateSeal,
                         at - up + Vec3(0, .075f, 0) + Vec3(std::sin(yaw + q.yaw), 0, std::cos(yaw + q.yaw)) * (.62f * m.body.scale), yaw + q.yaw);
            // Blades write: a little spray at the edge of a hard bend.
            if (std::fabs(bend) > .3f && a.speed > 2.5f) st.puff(at - up + Vec3(0, .10f, 0), Vec3(0, .3f, 0), .16f, .10f, false, unit(id, 9));
        }
    }
    // In the middle somebody turns on the spot, and somebody has just sat down.
    const float mx = std::max(0.0f, q.hx - 5.4f), mz = std::max(0.0f, q.hz - 5.2f);
    {
        const uint32_t id = base + 900u;
        const Vec3     at = q.p(mx * .5f, 0, 0) + up;
        if (st.here(id, at, !closed)) {
            const float c = st.clock(16.0), spin = smoothstep01((c - .1f) / .12f) * (1 - smoothstep01((c - .62f) / .12f));
            // The turn gathers and dies away; the angle is the sum of it, so it never jumps.
            const float turn = 22.0f * (c < .1f ? 0.0f : c < .74f ? (c - .1f) * 1.0f : .64f) * TWO_PI;
            SeasonPerson& m = st.person(id, at, q.yaw + turn, spin > .5f ? SeasonPose::Spin : SeasonPose::Skate);
            m.body.speed = .3f; m.skates = true; m.talk = (uint8_t)SeasonSet::Holiday; m.dress = SeasonDress::Thick;
        }
        const uint32_t two = base + 901u;
        const Vec3     sat = q.p(-mx * .6f - .3f, 0, mz * .5f) + up;
        if (st.here(two, sat, !closed && st.hour > 11)) {
            const float c = st.clock(21.0, .4);
            SeasonPerson& m = st.person(two, sat, q.yaw + 1.0f, c < .5f ? SeasonPose::Fallen : SeasonPose::Learn);
            m.k = c * 2.0f; m.body.speed = .2f; m.skates = true; m.hat = SeasonThing::BobbleHat; m.talk = (uint8_t)SeasonSet::Holiday;
        }
        const uint32_t three = base + 902u;
        const Vec3     helps = q.p(-mx * .6f - 1.15f, 0, mz * .5f + .15f) + up;
        if (st.here(three, helps, !closed && st.hour > 11)) {
            SeasonPerson& m = st.person(three, helps, q.yaw + HALF_PI, SeasonPose::Learn);
            m.body.speed = .1f; m.skates = true; m.hat = SeasonThing::Earmuffs; m.talk = (uint8_t)SeasonSet::Holiday;
        }
    }
    // They lean on the boards and watch.
    const int along = std::max(3, (int)(q.hx * .8f));
    for (int side = 0; side < 2; ++side) for (int i = 0; i < along; ++i) {
        const uint32_t id = mix(base + 1000u + (uint32_t)side, (uint32_t)i);
        if (unit(id, 1) > .62f) continue;
        Vec3 at = q.p((q.hx - 2.2f) * (2.0f * ((float)i + .3f + .4f * unit(id, 2)) / (float)along - 1.0f), 0, side ? q.hz + .62f : -q.hz - .62f);
        if (!st.here(id, at, !closed && st.hour > 10.5f && unit(id, 3) < busy(st.hour)) || !st.fits(id, at)) continue;
        const bool kid = unit(id, 4) < .3f;
        const float yaw = q.yaw + (side ? PI : 0.0f) + .3f * both(id, 5);
        SeasonPerson& m =
            kid ? st.child(id, at, yaw, SeasonPose::Point)
                : st.person(id, at, yaw, unit(id, 6) < .4f ? SeasonPose::Hold : SeasonPose::None, unit(id, 7) < .5f ? FolkAct::Gaze : FolkAct::Photo);
        if (m.pose == SeasonPose::Hold) m.hand = SeasonThing::Mug;
        m.aim = Vec3(.2f, .9f, 3.0f);
        if (unit(id, 8) < .5f) m.hat = kWarmHats[mix(id, 9) & 3u];
        m.talk = (uint8_t)SeasonSet::Holiday;
        m.dress = SeasonDress::Thick;
    }
    if (out_) {
        const uint32_t m = mach;
        const Vec3     at = machine;
        const float    yaw = my;
        const float y = yaw + q.yaw;
        const Vec3  f(std::sin(y), 0, std::cos(y));
        st.thing(SeasonThing::IceMachine, at, y);
        SeasonPerson& d = st.person(m + 1u, at + Vec3(0, .52f, 0) - f * .62f, y, SeasonPose::DriveIce, FolkAct::Sit);
        d.hat = SeasonThing::BobbleHat;
        d.talk = (uint8_t)SeasonSet::Holiday;
        st.solid(at + Vec3(0, .8f, 0), Vec3(1.0f, .8f, 1.0f));
        st.puff(at + Vec3(0, .3f, 0) - f * 1.5f, Vec3(0, .4f, 0), .5f, .12f, false, st.clock(1.0));
        st.noise(CityVoiceKind::Compressor, at, .35f, m);
    }
    if (!closed) {
        st.noise(CityVoiceKind::Playground, q.at, .55f * busy(st.hour), base + 960u);
        st.noise(CityVoiceKind::Organ, q.p(-q.hx, 2.5f, -q.hz - 2), st.hour > 15 ? .35f : .2f, base + 961u);
    }
}

// The evening of the year's 340th day - and any evening the player throws the switch before it.
void lighting(LifeStage& st, const SeasonSquare& q, int which, float count, float since, const Vec3& box) {
    const uint32_t base = 0x7AEE0000u + 512u * (uint32_t)which;
    const bool     eve = st.yday == 339 && st.between(16.5f, 20.5f), dark = st.yday >= 326 && st.yday < 340;
    if (dark || since < 60.0f) st.thing(SeasonThing::SwitchBox, box, q.yaw + PI);
    if (dark) st.solid(box + Vec3(0, .65f, 0), Vec3(.24f, .65f, .16f));
    const bool party = eve || count >= 0 || since < 25.0f;
    static const SeasonThing hats[5] = { SeasonThing::BobbleHat, SeasonThing::RedCap, SeasonThing::Antlers, SeasonThing::Earmuffs,
                                         SeasonThing::BobbleHat };
    // They stand along the foot of the tree and on the paths round the ice, looking up.
    const Vec3 tree = q.p(0, 0, q.hz + 1.0f + 6.0f);
    for (int i = 0; i < 54; ++i) {
        const uint32_t id = mix(base, 10u + (uint32_t)i);
        const float a = lerpf(-2.3f, 2.3f, ((float)(i % 18) + .5f + .5f * both(id, 1)) / 18.0f),
                    r = 7.6f + 1.15f * (float)(i / 18) + .3f * both(id, 2);
        Vec3 at = q.p(r * std::sin(a), 0, q.hz + 7.0f - r * std::cos(a) * .95f);
        // Not on the ice, whatever the circle says.
        const Vec3 d = at - q.at;
        const float lx = d.x * std::cos(q.yaw) - d.z * std::sin(q.yaw), lz = d.x * std::sin(q.yaw) + d.z * std::cos(q.yaw);
        if (std::fabs(lx) < q.hx + .5f && std::fabs(lz) < q.hz + .5f) continue;
        if (!st.here(id, at, party && (eve || i < 30)) || !st.fits(id, at)) continue;
        const Vec3 to = tree - at;
        const bool kid = unit(id, 3) < .25f, glad = since < 14.0f;
        SeasonPerson& m =
            kid ? st.child(id, at, std::atan2(to.x, to.z) + .2f * both(id, 4)) : st.person(id, at, std::atan2(to.x, to.z) + .2f * both(id, 4));
        m.aim = Vec3(0, 9.0f, 9.0f);
        m.body.act = glad ? FolkAct::Clap : unit(id, 5) < .3f ? FolkAct::Photo : FolkAct::Gaze;
        if (glad && unit(id, 6) < .4f) m.pose = SeasonPose::Splash;
        else if (kid) m.pose = SeasonPose::Point;
        else if (unit(id, 7) < .25f) { m.pose = SeasonPose::Hold; m.hand = SeasonThing::Mug; }
        if (unit(id, 8) < .6f) m.hat = hats[mix(id, 9) % 5u];
        m.talk = (uint8_t)SeasonSet::Holiday;
        m.dress = SeasonDress::Thick;
    }
    if (party) st.noise(CityVoiceKind::Murmur, tree, since < 14.0f ? 1.0f : .7f, base + 1u);
    if (since < 20.0f) {
        st.drift(SeasonThing::Snowflake, tree, 9.0f, 11.0f, 40, 1.3f, base + 3u);
        for (int k = 0; k < 3; ++k) {
            const float a = since - .9f * (float)k;
            if (a < 0 || a > 2.0f) continue;
            const Vec3 at = tree + Vec3(7.0f * (float)(k - 1), 30.0f + 3.0f * (float)(k & 1), 0);
            const EventThing w =
                a < .8f ? (k & 1 ? EventThing::BurstGold : EventThing::BurstGreen) : (k & 1 ? EventThing::BurstGoldLate : EventThing::BurstGreenLate);
            st.piece(w, at - Vec3(0, .6f * a * a, 0), (float)k, 9.0f * (1.0f - std::exp(-3.2f * a)) + .3f);
            st.out.bangs.push_back({ at, .5f, a, base + 40u + (uint32_t)k + 8u * (uint32_t)(st.f.day & 1023) });
        }
    }
}

// Nine on the steps and one before them, from six to nine; whoever passes stops.
void carols(LifeStage& st) {
    if (seasonShare(SeasonSet::Holiday, st.f.day) < .97f) return;
    const std::vector<SeasonPlace>& all = st.seasons.places();
    static thread_local std::vector<int> steps;
    static thread_local const void* of = nullptr;
    if (of != (const void*)all.data()) {
        steps.clear();
        of = all.data();
        for (size_t i = 0; i < all.size(); ++i)
            if (all[i].item == SeasonItem::SingersSteps) steps.push_back((int)i);
    }
    for (int i : steps) {
        const SeasonPlace& p = all[(size_t)i];
        if (!st.close(p.pos, 90.0f)) continue;
        const uint32_t base = 0xCA201000u + 64u * (uint32_t)(i & 0xffff);
        const bool     on = st.between(17.8f, 21.0f) && st.f.rain < .4f;
        for (int k = 0; k < 9; ++k) {
            const uint32_t id = base + (uint32_t)k;
            const int      row = k / 3;
            const Vec3     at = p.p((p.size.x - .42f) * (float)(k % 3 - 1), .28f + .28f * (float)row, -.30f - .55f * (float)row);
            if (!st.here(id, at, on)) continue;
            SeasonPerson& m = row == 0 && k != 1 ? st.child(id, at, p.yaw, SeasonPose::Sing) : st.person(id, at, p.yaw, SeasonPose::Sing);
            m.hand = SeasonThing::Songbook;
            m.hat = row == 0 ? SeasonThing::RedCap : k & 1 ? SeasonThing::BobbleHat : SeasonThing::RedCap;
            m.cloak = SeasonThing::ScarfWorn;
            m.talk = (uint8_t)SeasonSet::Holiday;
        }
        const Vec3 lead = p.p(0, 0, 1.25f);
        if (st.here(base + 20u, lead, on)) {
            SeasonPerson& m = st.person(base + 20u, lead, p.yaw + PI, SeasonPose::Conduct);
            m.cloak = SeasonThing::ScarfWorn;
        }
        for (int k = 0; k < 9; ++k) {
            const uint32_t id = base + 30u + (uint32_t)k;
            Vec3 at = p.p(-2.6f + .65f * (float)k + .2f * both(id, 1), 0, 3.0f + .9f * unit(id, 2));
            if (!st.here(id, at, on && unit(id, 3) < .8f) || !st.fits(id, at)) continue;
            SeasonPerson& m = unit(id, 4) < .25f ? st.child(id, at, p.yaw + PI) : st.person(id, at, p.yaw + PI);
            m.body.act = unit(id, 5) < .5f ? FolkAct::Gaze : FolkAct::Clap;
            if (unit(id, 6) < .35f) { m.pose = SeasonPose::Hold; m.hand = SeasonThing::Mug; }
            m.talk = (uint8_t)SeasonSet::Holiday;
        }
        if (on) st.noise(CityVoiceKind::Organ, p.p(0, 1.6f, 0), .6f, base + 50u, 1);
    }
}

} // namespace seasonlife
} // namespace pm
