// Those on four feet: cats on walls, dogs on leads and dogs on their own, rats that know
// every hole, squirrels that are always on the far side of the trunk.
#include "CityAnimals.h"
#include "CityEventsStage.h"
#include "../world/NyHarbourKit.h"
#include <algorithm>
#include <cmath>

namespace pm {
using nykit::heading;
using nykit::kUp;

const CityAnimals::Near* CityAnimals::worry(const Vec3& p, float reach_, float& away, float& speed) const {
    const Near* best = nullptr;
    away = reach_;
    speed = 0;
    for (const Near& n : m_near) {
        if (std::fabs(n.pos.y - p.y) > 2.4f) continue;
        const float d = lengthXZ(n.pos - p) - (n.car ? n.radius : 0.0f);
        if (d < away) { away = d; speed = lengthXZ(n.vel); best = &n; }
    }
    return best;
}

// ---------------------------------------------------------------- the cat
void CityAnimals::cat(AnimalGroup& g, const AnimalSite& s, Animal& a, float dt) {
    const AnimalShape& h = animalShape(a.kind, a.look);
    a.t += dt;
    a.trust = std::max(0.0f, a.trust - dt);
    a.now.tailYaw = damp(a.now.tailYaw, .35f * std::sin(a.t * 1.1f + (float)a.slot), 3, dt);
    if (a.mood == AnimalMood::Leap) {
        // Hindquarters down, then the arc that was tried when the place was found.
        const float wait = .22f, t = saturate((a.t - wait) / (a.until - wait));
        const Vec3 d = a.to - a.from;
        const float yaw = std::atan2(d.x, d.z);
        a.now.ahead = heading(yaw);
        if (a.t < wait) { feet(a, dt); hold(a, .75f, .42f, dt, 14); return; }
        const float high = std::max(0.0f, d.y) + .35f + .10f * length(d) - .5f * std::max(d.y, 0.0f);
        const Vec3 was = a.now.pos;
        a.now.pos = a.from + d * t + kUp * (4 * high * t * (1 - t));
        const Vec3 v = a.now.pos - was;
        a.now.pitch = damp(a.now.pitch, clampf(std::atan2(v.y, lengthXZ(v) + .01f), -.7f, .7f), 14, dt);
        hold(a, 1, 1, dt, 14);
        for (int i = 0; i < 4; ++i) {
            // Forepaws reach for the ledge, hind feet trail.
            const Vec3 o = a.now.pos + cross(kUp, a.now.ahead) * (h.foot[i >> 1].x * (i & 1 ? -a.scale : a.scale)) + a.now.ahead * ((h.foot[i >> 1].z + (i < 2 ? .08f : -.10f) * (1 - t)) * a.scale);
            a.now.foot[i] = lerp(a.now.foot[i], o + kUp * (.05f * std::sin(PI * t)), std::min(1.0f, dt * 25));
        }
        if (t >= 1) { a.now.pitch *= .3f; place(a, a.to, yaw); to(a, AnimalMood::Still, 1.5f + 3 * rnd(a)); }
        return;
    }
    a.now.pitch = damp(a.now.pitch, 0, 9, dt);
    float away, speed;
    const Near* n = worry(a.now.pos, 6.0f, away, speed);
    bool scared = a.trust <= 0 && n && ((speed > 2.4f && away < 4.2f) || (away < .8f && speed > .4f));
    for (const Alarm& x : m_alarms) scared = scared || lengthSq(x.pos - a.now.pos) < sq(x.radius * .7f);
    if (scared) a.wag = 1.0f;                                   // bristling, for a while
    a.wag = std::max(0.0f, a.wag - dt * .35f);
    if (scared && s.spots.size() > 1 && a.mood != AnimalMood::Flee) {
        // To the ledge farthest from the trouble; ledges are leapt between by way of the first.
        const int next = a.slot != 0 ? 0 : 1 + (int)(rnd(a) * (float)(s.spots.size() - 1)) % (int)(s.spots.size() - 1);
        a.slot = next; a.goal = s.spots[(size_t)(next ? 0 : 0)];
        to(a, AnimalMood::Flee, 3.0f);
    }
    const Vec3 mid = s.spots[(size_t)a.slot], along = s.dirs[(size_t)a.slot];
    const float puff = .22f * std::min(a.wag, 1.0f);
    if (a.mood == AnimalMood::Flee) {
        // The leaps were tried from the middle of the ledges.
        if (lengthXZ(a.now.pos - a.goal) > .25f && a.t < a.until && std::fabs(a.now.pos.y - a.goal.y) < .3f) { walk(a, a.goal, h.run * .5f, dt); feet(a, dt); hold(a, 1, 1, dt); return; }
        a.from = a.now.pos; a.to = mid; a.vel = Vec3(); a.speed = 0;
        to(a, AnimalMood::Leap, .22f + .34f + .15f * length(a.to - a.from));
        return;
    }
    Vec3 look_;
    const Vec3* at = nullptr;
    float down = 0;
    switch (a.mood) {
    case AnimalMood::Go: {
        const bool there = walk(a, a.goal, h.walk, dt);
        feet(a, dt); hold(a, .96f, .98f, dt);
        a.now.tailPitch = damp(a.now.tailPitch, .75f, 4, dt);
        if (there || a.stuck || a.t > a.until) to(a, AnimalMood::Still, 2 + 6 * rnd(a));
        break;
    }
    case AnimalMood::Rest:
        walk(a, a.now.pos, 0, dt); feet(a, dt);
        hold(a, .46f, .44f, dt, 3);
        a.now.tailPitch = damp(a.now.tailPitch, -.18f, 3, dt);
        down = -.15f;
        break;
    case AnimalMood::Feed:                                      // washing: a paw to the tongue, the head going up and down
        walk(a, a.now.pos, 0, dt); feet(a, dt);
        hold(a, 1.07f, .34f, dt, 4);
        a.now.tailPitch = damp(a.now.tailPitch, -.25f, 3, dt);
        a.now.foot[0] = lerp(a.now.foot[0], a.now.pos + a.now.ahead * (h.neck.z * .92f) + kUp * (h.stand * 1.12f + .012f * std::sin(a.t * 9)), std::min(1.0f, dt * 9)); a.step[0] = .5f; a.lift[0] = a.now.foot[0]; a.took[0] = .2f;
        down = -.55f + .18f * std::sin(a.t * 9);
        break;
    default:
        walk(a, a.now.pos, 0, dt); feet(a, dt);
        hold(a, 1.07f + puff, .34f + puff * 2, dt, 4);
        a.now.tailPitch = damp(a.now.tailPitch, a.wag > .1f ? 1.0f : -.22f, a.wag > .1f ? 9.0f : 3.0f, dt);
        // A bird, if there is one; else whoever comes by.
        for (const auto& o : m_awake) { if (o->all.empty() || !isBird(o->all[0].kind) || lengthSq(o->all[0].now.pos - a.now.pos) > sq(18.0f)) continue; look_ = o->all[0].now.pos; at = &look_; break; }
        if (!at && n) { look_ = n->pos + kUp * 1.5f; at = &look_; }
        break;
    }
    head(a, a.mood == AnimalMood::Go ? nullptr : at, down, dt, a.mood == AnimalMood::Feed ? 9.0f : 5.0f);
    if (a.t < a.until || a.mood == AnimalMood::Go) return;
    const float r = rnd(a);
    if (r < .30f && length(along) > .5f) { a.goal = mid + along * (2 * rnd(a) - 1); to(a, AnimalMood::Go, 9); }
    else if (r < .55f) to(a, AnimalMood::Rest, 8 + 20 * rnd(a));
    else if (r < .75f) to(a, AnimalMood::Feed, 3 + 5 * rnd(a));
    else if (r < .82f && s.spots.size() > 1) { a.goal = mid; const int next = a.slot != 0 ? 0 : 1 + (int)(rnd(a) * (float)(s.spots.size() - 1)) % (int)(s.spots.size() - 1); a.slot = next; to(a, AnimalMood::Flee, 6.0f); }
    else to(a, AnimalMood::Still, 4 + 9 * rnd(a));
    (void)g;
}

// ---------------------------------------------------------------- the one with the lead
void CityAnimals::owner(AnimalGroup& g, const AnimalSite& s, float dt) {
    const cityevent::Lap lap{ s.half, .70f };
    const Vec3 dogAt = g.all[0].now.pos;
    // Waits for the dog when the lead is out, and for whoever stands in the way.
    const float out = lengthXZ(dogAt - g.owner);
    g.waits = g.waits ? out > 1.45f : out > 1.85f;
    g.pause = std::max(0.0f, g.pause - dt);
    bool blocked = false;
    for (const Near& n : m_near) {
        const Vec3 d = n.pos - g.owner;
        if (!n.car && lengthSq(d) < sq(1.5f) && dot(d, heading(g.ownerYaw)) > .25f && std::fabs(dot(d, cross(kUp, heading(g.ownerYaw)))) < .55f) blocked = true;
    }
    const bool stand = g.waits || blocked || g.pause > 0;
    g.settle = clampf(g.settle + (stand ? dt : -dt) / .45f, 0, 1);
    if (g.settle < .5f) g.s += 1.05f * dt * (1 - .5f * g.settle);
    Vec3 l;
    float yaw;
    lap.at(g.s, l, yaw);
    const Vec3 fwd = heading(s.yaw), right = cross(kUp, fwd);
    g.owner = s.at + right * l.x + fwd * l.z;
    g.ownerYaw = s.yaw + yaw;
}

// ---------------------------------------------------------------- the dog
void CityAnimals::dog(AnimalGroup& g, const AnimalSite& s, Animal& a, float dt) {
    const AnimalShape& h = animalShape(a.kind, a.look);
    const bool led = s.place == AnimalPlace::Walk;
    a.t += dt;
    a.trust = std::max(0.0f, a.trust - dt);
    a.wag = std::max(0.0f, a.wag - dt * .12f);
    a.drive = damp(a.drive, a.wag > .05f ? 1.0f : .15f, 4, dt);
    a.now.tailYaw = .75f * std::min(1.0f, a.drive) * std::sin(a.t * 15.0f);
    a.now.tailPitch = damp(a.now.tailPitch, a.mood == AnimalMood::Flee ? -.7f : a.wag > .05f ? .65f : .25f, 5, dt);
    float away, speed;
    const Near* n = worry(a.now.pos, 7.0f, away, speed);
    if (n && n->car && speed > 2 && away < 1.6f && a.mood != AnimalMood::Flee) {
        const Vec3 off = normalizeSafe(Vec3(a.now.pos.x - n->pos.x, 0, a.now.pos.z - n->pos.z), a.now.ahead);
        a.goal = a.now.pos + off * 3.0f; to(a, AnimalMood::Flee, 1.4f);
    }
    for (const Alarm& x : m_alarms) if (lengthSq(x.pos - a.now.pos) < sq(x.radius * .6f) && a.mood != AnimalMood::Flee) {
        a.goal = led ? g.owner - heading(g.ownerYaw) * .6f : a.now.pos + normalizeSafe(Vec3(a.now.pos.x - x.pos.x, 0, a.now.pos.z - x.pos.z), a.now.ahead) * 7.0f;
        to(a, AnimalMood::Flee, 2.2f);
        sound(CityVoiceKind::Dog, 1, a.now.pos + kUp * h.stand, .8f, 1.2f);
    }
    Vec3 look_ = m_player + kUp * 1.5f;
    const Vec3* at = nullptr;
    float down = 0, go = 0;
    bool there = true;
    // Where the lead lets it be: a little ahead, on the house side or the kerb side as it likes.
    const Vec3 fwd = heading(g.ownerYaw), right = cross(kUp, fwd), heel = g.owner + fwd * (.75f + .35f * std::sin(g.t * .37f)) + right * (.52f + .14f * std::sin(g.t * .23f));
    switch (a.mood) {
    case AnimalMood::Flee:
        there = walk(a, a.goal, h.run * .7f, dt); feet(a, dt); hold(a, .85f, .85f, dt);
        if (there || a.stuck || a.t > a.until) to(a, AnimalMood::Still, 2);
        break;
    case AnimalMood::Beg:                                       // being petted
        walk(a, a.now.pos, 0, dt); feet(a, dt); hold(a, 1, .46f, dt, 5);
        at = &look_;
        if (a.t > a.until) to(a, AnimalMood::Still, .3f);
        break;
    case AnimalMood::Feed:                                      // a smell
        there = walk(a, a.goal, h.walk, dt); feet(a, dt);
        down = there ? -1.05f + .10f * std::sin(a.t * 11) : -.55f; hold(a, there ? .80f : .95f, 1, dt);
        if (a.stuck || (led && lengthXZ(a.now.pos - g.owner) > 2.1f) || a.t > a.until) to(a, AnimalMood::Go, 5 + 8 * rnd(a));
        break;
    case AnimalMood::Rest:
        walk(a, a.now.pos, 0, dt); feet(a, dt); hold(a, 1, .46f, dt, 4);
        if (n && !n->car) { look_ = n->pos + kUp * 1.4f; at = &look_; }
        if (led ? g.settle < .3f : a.t > a.until) to(a, AnimalMood::Go, 5 + 8 * rnd(a));
        break;
    default: {
        Vec3 goal = a.goal;
        if (led) {
            goal = heel;
            const float d = lengthXZ(goal - a.now.pos);
            go = g.settle > .5f && d < .5f ? 0.0f : clampf(1.05f + (d - .1f) * 1.8f, 0, h.run * .6f);
            if (go == 0 && a.t > 2.5f) { to(a, AnimalMood::Rest, 6); break; }
        } else if (a.trust > 0) {
            // Follows its new friend, a step behind, and sits when he stands.
            const Vec3 d = a.now.pos - m_player;
            const float l = lengthXZ(d);
            goal = m_player + d * (1.35f / std::max(l, .3f));
            goal.y = a.now.pos.y;
            go = l > 1.75f || a.speed > .2f && l > 1.5f ? clampf(.8f + (l - 1.4f) * 1.1f, .8f, h.run) : 0;
            at = &look_;
            a.wag = std::max(a.wag, .3f);
            if (l > 26 || std::fabs(m_player.y - a.now.pos.y) > 3) a.trust = 0;
        } else go = a.mood == AnimalMood::Go ? h.walk : 0;
        there = walk(a, goal, go, dt); feet(a, dt);
        hold(a, go == 0 && a.trust > 0 && a.t > 1 ? 1.0f : .97f + .02f * std::sin(a.t * 6), go == 0 && a.trust > 0 && a.speed < .05f ? .46f : 1.0f, dt, 5);
        if (go > 0 && a.trust > 0) a.t = 0;
        if (led) { if (a.t > a.until && g.settle < .5f) { a.goal = a.now.pos + a.now.ahead * .5f + right * ((rnd(a) - .3f) * .9f); g.pause = 1.2f + 1.8f * rnd(a); to(a, AnimalMood::Feed, g.pause + .6f); } }
        else if (a.trust <= 0 && (a.t > a.until || a.stuck || (a.mood == AnimalMood::Go && there))) {
            const float r = rnd(a);
            const Vec3 z = heading(s.yaw), x = cross(kUp, z);
            if (r < .55f) { a.goal = s.at + z * (s.half * (2 * rnd(a) - 1)) + x * (.6f * (2 * rnd(a) - 1)); to(a, AnimalMood::Go, 25); }
            else if (r < .80f) { a.goal = a.now.pos + a.now.ahead * .7f + cross(kUp, a.now.ahead) * (.8f * (rnd(a) - .5f)); to(a, AnimalMood::Feed, 2.5f + 2 * rnd(a)); }
            else if (r < .93f) to(a, AnimalMood::Rest, 5 + 9 * rnd(a));
            else { to(a, AnimalMood::Still, 2 + 2 * rnd(a)); sound(CityVoiceKind::Dog, a.look, a.now.pos + kUp * h.stand, .7f, 1.2f); }
        }
        break;
    }
    }
    // Four beats to a trot, and the back goes with them.
    const float trot = saturate(a.speed / 2.0f);
    a.now.pitch = damp(a.now.pitch, a.speed > 3 ? .10f * std::sin(a.t * 17) : .012f * trot * std::sin(a.t * 24), 20, dt);
    head(a, at, down, dt, 6);
}

// ---------------------------------------------------------------- the rat
void CityAnimals::rat(AnimalGroup& g, const AnimalSite& s, Animal& a, float dt) {
    const AnimalShape& h = animalShape(a.kind, 0);
    const bool night = m_hour > 21.5f || m_hour < 4.8f, about = s.at.y < -1.0f || night;
    a.t += dt;
    float away, speed;
    const Near* n = worry(a.now.pos, 9.0f, away, speed);
    bool scared = n && !n->car && (away < 3.2f || (speed > 2.4f && away < 8.0f));
    for (const Alarm& x : m_alarms) scared = scared || lengthSq(x.pos - a.now.pos) < sq(x.radius);
    const Vec3 hole = s.spots[(size_t)a.slot], out = s.dirs[(size_t)a.slot];
    a.now.tailYaw = damp(a.now.tailYaw, .35f * std::sin(a.t * 5), 5, dt);
    if (a.mood == AnimalMood::Hide) {
        a.shown = false;
        if (a.t < a.until || scared || !about) return;
        // Out, nose first.
        a.shown = true; a.goal = out;
        place(a, hole - out * .20f, std::atan2(out.x, out.z)); a.was = a.now;
        ground(s, a, 0); a.landWas = a.land;
        to(a, AnimalMood::Creep, .5f);
    }
    if (a.mood == AnimalMood::Creep) {
        // In the mouth of the hole the wall is no wall.
        a.now.pos = a.now.pos + a.goal * (.80f * dt);
        a.now.ahead = a.goal; a.vel = a.goal * .8f; a.speed = .8f;
        for (int i = 0; i < 4; ++i) { a.now.foot[i] = sole(a, i, a.now.pos + a.goal * (.012f * std::sin(a.t * 40 + (float)i * 2))); a.step[i] = .5f; a.lift[i] = a.now.foot[i]; a.took[i] = .06f; }
        hold(a, .8f, .8f, dt);
        head(a, nullptr, 0, dt);
        if (dot(a.now.pos - hole, out) > .17f && dot(a.goal, out) > 0) { a.goal = hole + out * .8f; to(a, AnimalMood::Go, 4); }
        else if (dot(a.goal, out) < 0 && dot(a.now.pos - hole, out) < -.20f) { a.shown = false; to(a, AnimalMood::Hide, 2.5f + 7 * rnd(a)); }
        return;
    }
    if ((scared || !about) && a.mood != AnimalMood::Flee) {
        // The nearest hole that is not behind whoever is coming.
        float best = 1e9f;
        for (size_t i = 0; i < s.spots.size(); ++i) {
            const float d = lengthXZ(s.spots[i] - a.now.pos) + (n ? std::max(0.0f, 6 - lengthXZ(s.spots[i] - n->pos)) * 1.5f : 0.0f);
            if (d < best) { best = d; a.slot = (int)i; }
        }
        to(a, AnimalMood::Flee, 9);
        if (rnd(a) < .4f) sound(CityVoiceKind::Pigeons, 2, a.now.pos, .12f, .4f);
    }
    if (a.mood == AnimalMood::Flee) {
        const Vec3 h1 = s.spots[(size_t)a.slot], o1 = s.dirs[(size_t)a.slot];
        const bool there = walk(a, h1 + o1 * .20f, h.run, dt) || lengthXZ(a.now.pos - h1 - o1 * .20f) < .05f;
        feet(a, dt); hold(a, .85f, .85f, dt); head(a, nullptr, 0, dt);
        if (a.stuck && a.t > .5f && rnd(a) < .2f) a.slot = (a.slot + 1) % (int)s.spots.size();
        if (there || (a.t > a.until && lengthXZ(a.now.pos - h1) < .5f)) {
            // Turn in, and gone.
            a.goal = o1 * -1.0f;
            const float yaw = std::atan2(a.now.ahead.x, a.now.ahead.z), w = std::atan2(a.goal.x, a.goal.z), d = wrapPi(w - yaw);
            a.now.ahead = heading(yaw + clampf(d, -14 * dt, 14 * dt));
            if (std::fabs(d) < .25f) to(a, AnimalMood::Creep, 1);
        } else if (a.t > a.until) a.t = 0;
        return;
    }
    if (a.mood == AnimalMood::Go) {
        // Along the wall in one rush, then stop dead.
        const bool there = walk(a, a.goal, h.run * .75f, dt);
        feet(a, dt); hold(a, .9f, .9f, dt); head(a, nullptr, 0, dt);
        if (there || a.stuck || a.t > a.until) to(a, AnimalMood::Feed, 1 + 3 * rnd(a));
        return;
    }
    walk(a, a.now.pos, 0, dt); feet(a, dt);
    hold(a, a.pecks > .5f ? 1.22f : .85f, .8f, dt, 8);
    head(a, nullptr, (a.pecks > .5f ? .35f : -.35f) + .12f * std::sin(a.t * 17), dt, 20);
    if (a.t < a.until) return;
    a.pecks = rnd(a);
    if (rnd(a) < .16f) { a.slot = (int)(rnd(a) * (float)s.spots.size()) % (int)s.spots.size(); to(a, AnimalMood::Flee, 9); return; }
    const int k = (int)(rnd(a) * (float)s.spots.size()) % (int)s.spots.size();
    a.goal = lerp(a.now.pos, s.spots[(size_t)k], .2f + .5f * rnd(a)) + s.dirs[(size_t)k] * (rnd(a) < .7f ? .16f : .9f * rnd(a));
    to(a, AnimalMood::Go, 4);
    (void)g;
}

// ---------------------------------------------------------------- the squirrel
void CityAnimals::squirrel(AnimalGroup& g, const AnimalSite& s, Animal& a, float dt) {
    const AnimalShape& h = animalShape(a.kind, a.look);
    a.t += dt;
    float away, speed;
    const bool treed = a.mood == AnimalMood::Climb || a.mood == AnimalMood::Cling || a.mood == AnimalMood::Descend;
    const Near* n = worry(a.now.pos, 11.0f, away, speed);
    bool scared = n && (away < (g.food > 0 ? 1.4f : 3.6f) || (speed > 2.4f && away < 9.0f));
    // A dog is a dog, on a lead or not.
    for (const auto& o : m_awake) {
        const AnimalSite& q = m_sites[(size_t)o->site];
        if ((q.place == AnimalPlace::Walk || q.place == AnimalPlace::Stray) && !o->all.empty() && lengthSq(o->all[0].now.pos - a.now.pos) < sq(6.0f)) scared = true;
    }
    for (const Alarm& x : m_alarms) scared = scared || lengthSq(x.pos - a.now.pos) < sq(x.radius);
    a.now.tailYaw = damp(a.now.tailYaw, .30f * std::sin(a.t * 6.0f) * (a.mood == AnimalMood::Cling ? 1.6f : .4f), 12, dt);
    a.now.tailPitch = damp(a.now.tailPitch, a.speed > .8f || treed ? -.95f : 0, 8, dt);
    auto trunk = [&](float y, float w, float& r) { const Vec3 c = trunkAt(a.tree, y, r); return c + heading(w) * r; };
    if (a.mood == AnimalMood::Leap) {
        // From the grass on to the bark, or back.
        const float t = saturate(a.t / a.until), k = smoothstep01(t);
        const bool on = a.to.y > a.from.y;
        const Vec3 radial = heading(a.round), was = a.now.ahead;
        a.now.pos = lerp(a.from, a.to, k) + (on ? Vec3() : radial * (.06f * std::sin(PI * t)));
        a.now.up = normalizeSafe(lerp(on ? kUp : radial, on ? radial : kUp, k), kUp);
        const Vec3 f = on ? lerp(radial * -1.0f, kUp, k) : lerp(-kUp, radial, k);
        a.now.ahead = normalizeSafe(f - a.now.up * dot(f, a.now.up), was);
        for (int i = 0; i < 4; ++i) {
            const Vec3 r = cross(a.now.up, a.now.ahead);
            a.now.foot[i] = a.now.pos + r * (h.foot[i >> 1].x * (i & 1 ? -a.scale : a.scale)) + a.now.ahead * (h.foot[i >> 1].z * a.scale);
            a.step[i] = 1;
        }
        if (t >= 1) {
            if (on) { a.now.up = radial; a.now.ahead = kUp; to(a, AnimalMood::Climb, 6); a.high = a.to.y; a.drive = m_trees[(size_t)a.tree].pos.y + m_trees[(size_t)a.tree].height * (.24f + .28f * rnd(a)); }
            else { a.tree = -1; a.high = a.round = 0; place(a, a.to, std::atan2(a.now.ahead.x, a.now.ahead.z)); to(a, AnimalMood::Still, .4f + rnd(a)); }
        }
        return;
    }
    if (treed) {
        float r;
        const float was = a.high, wasRound = a.round;
        if (a.mood == AnimalMood::Cling) {
            if (scared) a.t = std::min(a.t, 2.0f);
            // Keeps the trunk between itself and whoever is looking.
            if (n) {
                const Vec3 c = trunkAt(a.tree, a.high, r);
                const float hide = std::atan2(c.x - n->pos.x, c.z - n->pos.z), d = wrapPi(hide - a.round);
                if (std::fabs(d) > .5f && away < 9) a.round += clampf(d, -1.6f * dt, 1.6f * dt);
            }
            if (a.t > a.until) to(a, AnimalMood::Descend, 9);
        } else {
            const float dir = a.mood == AnimalMood::Climb ? 1.0f : -1.0f;
            // In rushes, winding a little.
            const float rush = std::sin(a.t * 5 + (float)a.slot) > -.55f ? 1.0f : .05f;
            a.high += dir * h.climb * rush * (scared ? 1.0f : .7f) * dt;
            a.round += .5f * std::sin(a.t * 1.7f + (float)a.slot) * rush * dt;
            const float base = m_trees[(size_t)a.tree].pos.y + .32f;
            if (dir > 0 && a.high >= a.drive) to(a, AnimalMood::Cling, 5 + 10 * rnd(a));
            else if (dir < 0 && scared) { a.drive = m_trees[(size_t)a.tree].pos.y + m_trees[(size_t)a.tree].height * .45f; to(a, AnimalMood::Climb, 6); }
            else if (dir < 0 && a.high <= base) {
                a.high = base;
                a.from = trunk(a.high, a.round, r);
                const Vec3 c = trunkAt(a.tree, m_trees[(size_t)a.tree].pos.y, r);
                a.to = c + heading(a.round) * (std::max(r, .30f) + .30f); a.to.y = m_trees[(size_t)a.tree].pos.y;
                a.now.pos = a.from; a.vel = Vec3(); a.speed = 0;
                to(a, AnimalMood::Leap, .26f);
                return;
            }
        }
        const Vec3 p = trunk(a.high, a.round, r);
        a.now.pos = p; a.now.up = heading(a.round);
        const Vec3 side = cross(kUp, a.now.up);
        const float climb = (a.high - was) / dt, turn = wrapPi(a.round - wasRound) * r / dt;
        const Vec3 way = a.mood == AnimalMood::Descend ? -kUp : a.mood == AnimalMood::Cling && a.pecks > .5f ? -kUp : kUp;
        const Vec3 f = normalizeSafe(lerp(a.now.ahead, way + side * clampf(turn * .4f, -.5f, .5f), std::min(1.0f, dt * 12)), way);
        a.now.ahead = normalizeSafe(f - a.now.up * dot(f, a.now.up), way);
        if (std::fabs(dot(a.now.ahead, way) + 1) < .05f) a.now.ahead = side;                    // about to turn right round: over the shoulder
        a.vel = kUp * climb + side * turn; a.speed = length(a.vel);
        feet(a, dt);
        hold(a, .72f, .72f, dt); a.now.pitch = damp(a.now.pitch, 0, 9, dt);
        head(a, nullptr, a.mood == AnimalMood::Cling ? .45f + .1f * std::sin(a.t * 3) : .1f, dt);
        return;
    }
    if (scared && a.mood != AnimalMood::Flee) {
        float best = 1e9f;
        for (int k : s.trees) {
            const Vec3 d = m_trees[(size_t)k].pos - a.now.pos;
            const float l = lengthXZ(d) + (n ? 4.0f * std::max(0.0f, dot(normalizeSafe(Vec3(d.x, 0, d.z), kUp), normalizeSafe(Vec3(n->pos.x - a.now.pos.x, 0, n->pos.z - a.now.pos.z), kUp))) : 0.0f);
            if (l < best) { best = l; a.tree = k; }
        }
        to(a, AnimalMood::Flee, 7);
    }
    if (a.mood == AnimalMood::Flee) {
        const NyTree& t = m_trees[(size_t)a.tree];
        float r;
        const Vec3 c = trunkAt(a.tree, t.pos.y, r), d = a.now.pos - c;
        const float l = lengthXZ(d), foot = std::max(r, .30f) + .22f, w = std::atan2(d.x, d.z);
        a.round = 0;
        walk(a, c + heading(w) * foot, h.run, dt); feet(a, dt); hold(a, 1 + .3f * std::sin(a.t * 21), 1 + .3f * std::sin(a.t * 21 + 2), dt, 20); head(a, nullptr, 0, dt);
        if (l < foot + .16f) {
            a.round = w; a.from = a.now.pos;
            float q;
            a.to = trunkAt(a.tree, t.pos.y + .34f, q) + heading(w) * q;
            a.vel = Vec3(); a.speed = 0;
            to(a, AnimalMood::Leap, .20f);
        } else if (a.t > a.until) { a.tree = -1; to(a, AnimalMood::Still, .5f); }
        return;
    }
    const bool sits = a.mood == AnimalMood::Feed;
    const bool there = walk(a, a.goal, a.mood == AnimalMood::Go ? h.walk * 1.7f : 0, dt);
    feet(a, dt);
    const float hop = a.speed > .3f ? .28f * std::sin(a.t * 14) : 0.0f;
    hold(a, sits ? 1.75f : 1 + hop, sits ? .62f : 1 - hop, dt, 14);
    if (sits)
        for (int i = 0; i < 2; ++i) {
            // Something in both hands, turned round and round.
            const Vec3 to_ = a.now.pos + a.now.ahead * (h.neck.z * .95f) + kUp * (h.stand * 1.95f + .004f * std::sin(a.t * 14 + (float)i)) + cross(kUp, a.now.ahead) * (i ? -.011f : .011f);
            a.now.foot[i] = lerp(a.now.foot[i], to_, std::min(1.0f, dt * 14)); a.step[i] = .5f; a.lift[i] = a.now.foot[i]; a.took[i] = .12f;
        }
    head(a, nullptr, sits ? -.15f + .10f * std::sin(a.t * 14) : a.mood == AnimalMood::Still ? .2f : -.2f, dt, 14);
    if (a.t < a.until && !(a.mood == AnimalMood::Go && (there || a.stuck))) return;
    const float r = rnd(a);
    a.pecks = rnd(a);
    if (a.mood == AnimalMood::Go) { to(a, r < .7f ? AnimalMood::Feed : AnimalMood::Still, 1.5f + 4 * rnd(a)); return; }
    if (m_rain > .5f || m_hour < 6 || m_hour > 20 || r < .12f) { a.tree = s.trees[(size_t)(rnd(a) * (float)s.trees.size()) % s.trees.size()]; to(a, AnimalMood::Flee, 9); return; }
    const Vec3 q = g.food > 0 ? g.crumbs : s.spots[(size_t)(rnd(a) * (float)s.spots.size()) % s.spots.size()];
    a.goal = lerp(a.now.pos, q, g.food > 0 ? 1.0f : .3f + .5f * rnd(a));
    a.goal.y = a.now.pos.y;
    to(a, AnimalMood::Go, 6);
}

} // namespace pm
