// Flocks: feeding, up as one, round the square and down again. The ducks on the pond and
// the hawk over the towers fly with the same wings.
#include "CityAnimals.h"
#include "FolkBody.h"
#include "../world/NyHarbourKit.h"
#include <algorithm>
#include <cmath>

namespace pm {
using nykit::heading;
using nykit::kUp;

// Steer towards `want` with what the wings can give. `haven`: where there is room for certain.
void CityAnimals::fly(Animal& a, const Vec3& want, float dt, bool avoid, const Vec3& haven) {
    const AnimalShape& s = animalShape(a.kind, a.look);
    ++a.tick;
    if (avoid && (a.tick + a.slot) % 5 == 0) {
        // Half a second ahead: something there? Then up, and back towards the open.
        const Vec3 c = a.now.pos + kUp * .1f;
        const bool soon = solid(c + a.vel * .16f), later = solid(c + a.vel * .32f) || solid(c + a.vel * .48f);
        a.dodge = soon || later ? normalizeSafe(haven - a.now.pos, kUp) * (s.fly * (soon ? 1.6f : .9f)) + kUp * (s.climb * .6f) : Vec3();
    }
    const Vec3 dv = clampLength(want + a.dodge - a.vel, s.accel * dt);
    a.vel = clampLength(a.vel + dv, s.fly * 1.9f);
    Vec3 p = a.now.pos + a.vel * dt;
    auto inside = [&](const Vec3& q) { for (float u : { .04f, .07f, s.stand, s.stand * 1.4f }) if (solid(q + kUp * u)) return true; return false; };
    if (inside(p)) {
        a.vel = Vec3(-.35f * a.vel.x, s.climb, -.35f * a.vel.z);
        p = a.now.pos + kUp * (s.climb * dt);
        if (inside(p)) {
            // A roof over it: out from under, the way that is open.
            const Vec3 out = normalizeSafe(Vec3(haven.x - a.now.pos.x, 0, haven.z - a.now.pos.z), a.now.ahead);
            a.vel = out * 3.0f - kUp * .6f;
            a.dodge = out * s.fly - kUp * (s.climb * .8f);
            p = a.now.pos + a.vel * dt;
            if (inside(p)) p = a.now.pos - kUp * dt;
            if (inside(p) || p.y < .05f) p = a.now.pos;
        }
    }
    a.now.pos = p;
    const float flat = lengthXZ(a.vel);
    if (flat > .35f) {
        const float yaw = std::atan2(a.now.ahead.x, a.now.ahead.z), to_ = std::atan2(a.vel.x, a.vel.z);
        a.now.ahead = heading(yaw + clampf(wrapPi(to_ - yaw), -9 * dt, 9 * dt));
    }
    a.now.up = kUp;
    const Vec3 r = cross(kUp, a.now.ahead);
    a.now.roll = damp(a.now.roll, clampf(dot(dv, r) / dt * .075f, -.95f, .95f), 6, dt);
    a.now.pitch = damp(a.now.pitch, clampf(std::atan2(a.vel.y, flat + 2.0f), -.7f, .8f), 7, dt);
    // Beat when there is height or speed to win, lie on the air when there is some to spend.
    const bool soarer = a.kind == AnimalKind::Gull || a.kind == AnimalKind::Hawk;
    const float need = clampf((soarer ? .05f : .55f) + .30f * a.vel.y + .10f * dot(dv, a.now.ahead) / dt, soarer ? 0.0f : .12f, 1.15f);
    a.drive = damp(a.drive, need, a.drive < need ? 9.0f : 2.5f, dt);
    a.beat = wrap01(a.beat + s.flap * (.70f + .35f * a.drive) * dt);
    const float w = TWO_PI * a.beat, amp = .95f * std::min(a.drive, 1.0f);
    a.now.wing = .14f + amp * std::sin(w);
    a.now.tip = (a.kind == AnimalKind::Gull ? -.24f : a.kind == AnimalKind::Hawk ? .10f : -.04f) + .75f * amp * std::sin(w - 1.1f);
    a.now.sweep = .10f + .30f * saturate(-a.vel.y / s.climb) + .20f * amp * std::max(0.0f, std::cos(w));
    a.now.spread = std::min(1.0f, a.now.spread + dt * 7);
    a.now.legs = false;
    a.now.headYaw = damp(a.now.headYaw, 0, 6, dt); a.now.headPitch = damp(a.now.headPitch, 0, 6, dt); a.now.headOut = 0;
    a.now.tailPitch = damp(a.now.tailPitch, .05f, 5, dt);
    a.now.fore = a.now.hind = 1;
}

void CityAnimals::takeOff(AnimalGroup& g, const Vec3& from) {
    g.mood = AnimalMood::Wheel; g.t = 0; g.scare = from; g.calm = 0; g.food = std::min(g.food, 4.0f);
    g.until = 8.0f + 6.0f * nykitRnd(g.all[0].rng);
    for (Animal& a : g.all) {
        if (a.mood == AnimalMood::Wheel || a.mood == AnimalMood::Up) continue;
        const bool flying = a.mood == AnimalMood::Down;
        // The nearest goes first and the rest with it, a wave over the flock.
        a.delay = flying ? 0.0f : std::min(.45f, .028f * lengthXZ(a.now.pos - from)) + .10f * rnd(a);
        to(a, AnimalMood::Up, .75f + .3f * rnd(a));
    }
    const AnimalSite& s = m_sites[(size_t)g.site];
    sound(s.kind == AnimalKind::Gull ? CityVoiceKind::Gulls : CityVoiceKind::Pigeons, 1, s.at + kUp * 1.5f, s.kind == AnimalKind::Sparrow ? .35f : 1.0f, 2.2f);
}

// On the ground or on the water: a few steps, a look round, a few pecks.
void CityAnimals::peck(AnimalGroup& g, const AnimalSite& s, Animal& a, float dt) {
    const AnimalShape& h = animalShape(a.kind, a.look);
    float away, speed;
    const Near* n = worry(a.now.pos, a.kind == AnimalKind::Gull ? 2.6f : g.food > 0 ? .8f : 1.5f, away, speed);
    const bool sparrow = a.kind == AnimalKind::Sparrow;
    float pitch = h.pitch, headPitch = 0, low = 1;
    if (n && !s.wet && a.mood != AnimalMood::Flee) {
        // Out of the way of a shoe, no further than it must.
        const Vec3 off = normalizeSafe(Vec3(a.now.pos.x - n->pos.x, 0, a.now.pos.z - n->pos.z), a.now.ahead);
        a.goal = a.now.pos + off * (1.1f + .8f * rnd(a)) + cross(kUp, off) * (1.0f * (rnd(a) - .5f));
        to(a, AnimalMood::Flee, 1.6f);
    }
    bool arrived = false;
    float go = 0;
    switch (a.mood) {
    case AnimalMood::Go: go = (g.food > 0 ? h.run * .85f : h.walk); break;
    case AnimalMood::Flee: go = h.run; break;
    default: break;
    }
    if (sparrow && go > 0) {
        // Both feet at once: a hop and a stop.
        a.beat = wrap01(a.beat + dt / .20f);
        arrived = walk(a, a.goal, a.beat < .55f ? std::max(.9f, go) : 0.0f, dt) && lengthXZ(a.goal - a.now.pos) < .06f;
        const float arc = a.beat < .55f ? std::sin(PI * a.beat / .55f) : 0.0f;
        a.now.fore = a.now.hind = 1 + .75f * arc;
        for (int i = 0; i < 2; ++i) { if (arc > 0) { a.now.foot[i] = sole(a, i, a.now.pos) + kUp * (arc * .018f); a.step[i] = .5f; a.lift[i] = a.now.foot[i]; a.took[i] = .1f; } }
        if (arc <= 0) feet(a, dt);
    } else if (s.wet) {
        arrived = walk(a, a.goal, go > 0 ? go * (a.mood == AnimalMood::Flee ? 1.0f : 1.2f) : 0, dt, true);
    } else {
        arrived = walk(a, a.goal, go, dt);
        feet(a, dt);
        if (a.speed > .04f) { a.beat = wrap01(a.beat + a.speed / (.45f * h.length) * dt); a.now.headOut = .05f * h.length * std::sin(TWO_PI * a.beat); }
        else a.now.headOut = damp(a.now.headOut, 0, 8, dt);
    }
    if (a.mood == AnimalMood::Feed) {
        // Down, a dab or two, up for a look.
        const float w = wrap01(a.t / .52f);
        if (s.wet) { pitch = -1.15f * smoothstep01(a.t * 2) * smoothstep01((a.until - a.t) * 2); headPitch = pitch * 1.1f; }
        else { const float d = smoothstep01(w * 4) * smoothstep01((1 - w) * 5); pitch = lerpf(h.pitch, -.62f, d); headPitch = -1.25f * d; low = 1 - .16f * d; }
    } else if (a.mood == AnimalMood::Rest) { low = .42f; headPitch = -.10f; }
    a.now.pitch = damp(a.now.pitch, pitch, a.mood == AnimalMood::Feed ? 22.0f : 9.0f, dt);
    a.now.roll = damp(a.now.roll, 0, 10, dt);
    if (s.wet) { const float f = h.high * .20f / h.stand; a.now.fore = a.now.hind = f + .02f * std::sin(a.t * 2.3f + (float)a.slot); a.now.legs = false; }
    else if (!sparrow || go <= 0) hold(a, low, low, dt, 14);
    const bool looks = a.mood == AnimalMood::Still;
    head(a, nullptr, headPitch, dt, 20);
    if (looks) a.now.headYaw = damp(a.now.headYaw, .9f * std::sin(std::floor(a.t * 1.9f + (float)a.slot) * 2.4f), 18, dt);       // in jerks
    a.now.spread = std::max(0.0f, a.now.spread - dt * 4);
    a.now.wing = damp(a.now.wing, .5f, 8, dt); a.now.tip = damp(a.now.tip, -.3f, 8, dt);
    a.now.tailPitch = damp(a.now.tailPitch, sparrow ? .35f + .25f * std::sin(a.t * 9) * (looks ? 1.0f : 0.0f) : 0, 10, dt);
    a.t += dt;
    if (a.stuck) { a.goal = lerp(a.now.pos, s.at, .3f); if (a.mood == AnimalMood::Flee) to(a, AnimalMood::Still, .3f); }
    if (a.t < a.until && !(arrived && (a.mood == AnimalMood::Go || a.mood == AnimalMood::Flee))) return;
    const float r = rnd(a);
    if (m_hour < 5.5f || m_hour > 20.8f || m_rain > .6f) { to(a, AnimalMood::Rest, 5 + 9 * r); return; }
    if (a.mood == AnimalMood::Go) { to(a, AnimalMood::Feed, .52f * (float)(1 + (int)(4 * r)) + (s.wet ? 1.6f : 0.0f)); return; }
    if (r < .22f && g.food <= 0) { to(a, AnimalMood::Still, .5f + 2.4f * rnd(a)); return; }
    if (g.food > 0 && !s.wet) a.goal = g.crumbs + heading(TWO_PI * rnd(a)) * (.62f * std::sqrt(rnd(a)));
    else if (g.food > 0) a.goal = lerp(a.now.pos, s.spots[(size_t)(rnd(a) * (float)s.spots.size()) % s.spots.size()], .5f);
    else { a.goal = s.spots[(size_t)(rnd(a) * (float)s.spots.size()) % s.spots.size()]; if (rnd(a) < .75f) a.goal = lerp(a.now.pos, a.goal, .25f); }
    to(a, AnimalMood::Go, g.food > 0 ? 9.0f : 4.0f);
}

void CityAnimals::flock(AnimalGroup& g, const AnimalSite& s, const AnimalFeed& f, float dt) {
    g.t += dt; g.calm += dt;
    g.food = std::max(0.0f, g.food - dt);
    // Whoever comes too quick or too close. A town bird lets a walker by and a car keep its lane.
    const bool grounded = g.mood == AnimalMood::Feed || g.mood == AnimalMood::Roost;
    const float wary = s.kind == AnimalKind::Gull ? 1.6f : s.wet ? .7f : 1.0f;
    for (const Near& n : m_near) {
        const float v = lengthXZ(n.vel);
        if (v < (n.car ? 1.5f : 2.4f) || lengthSq(n.pos - (grounded ? s.at : s.air)) > sq(s.radius + 24)) continue;
        for (const Animal& a : g.all) {
            const Vec3 d = a.now.pos - n.pos;
            if (std::fabs(d.y) > 2.2f) continue;
            const float reach_ = n.car ? 1.7f + n.radius : (1.6f + .55f * v) * wary;
            const float l = lengthXZ(d);
            // Coming, or already among them.
            if (l < reach_ && (dot(d, n.vel) > 0 || l < 1.0f)) { g.calm = 0; g.scare = n.pos; break; }
        }
        if (g.calm == 0) break;
    }
    for (const Alarm& x : m_alarms) if (lengthSq(x.pos - s.at) < sq(x.radius)) { g.calm = 0; g.scare = x.pos; }
    if (grounded && g.calm == 0) takeOff(g, g.scare);
    const bool sleepy = m_hour < 5.5f || m_hour > 20.8f || f.rain > .6f;
    if (g.mood == AnimalMood::Wheel && g.t > g.until) {
        const bool safe = g.calm > 3.5f;
        const bool perch = !s.wet && s.roosts.size() >= g.all.size() && (sleepy || !safe);
        if (safe || perch) {
            g.mood = AnimalMood::Down; g.t = 0; g.until = perch ? 1.0f : 0.0f;          // 1: to the ledges
            for (Animal& a : g.all) { a.goal = perch ? s.roosts[(size_t)a.slot % s.roosts.size()] : s.spots[(size_t)a.slot % s.spots.size()]; a.delay = 1.6f * rnd(a); to(a, AnimalMood::Down, 25); }
        } else g.until = g.t + 2.5f;
    }
    if (g.mood == AnimalMood::Down) {
        bool all = true;
        for (const Animal& a : g.all) all = all && a.mood != AnimalMood::Down;
        if (all) { g.mood = g.until > .5f ? AnimalMood::Roost : AnimalMood::Feed; g.t = 0; g.until = 14.0f + 16.0f * nykitRnd(g.all[0].rng); }
    }
    if (g.mood == AnimalMood::Roost && !sleepy && g.t > g.until && g.calm > 6) {
        g.mood = AnimalMood::Down; g.t = 0; g.until = 0;
        for (Animal& a : g.all) { a.goal = s.spots[(size_t)a.slot % s.spots.size()]; a.delay = 0; a.vel = Vec3(); to(a, AnimalMood::Down, 25); }
    }
    for (Animal& a : g.all) {
        const AnimalShape& h = animalShape(a.kind, a.look);
        switch (a.mood) {
        case AnimalMood::Up: {
            if (a.delay > 0) { a.delay -= dt; if (a.now.legs) hold(a, .6f, .6f, dt, 25); break; }
            a.t += dt;
            if (a.t <= dt * 1.5f) { a.drive = 1.1f; a.vel = kUp * (h.climb * .55f); }
            const Vec3 off = normalizeSafe(Vec3(a.now.pos.x - g.scare.x, 0, a.now.pos.z - g.scare.z), a.now.ahead), in = normalizeSafe(Vec3(s.air.x - a.now.pos.x, 0, s.air.z - a.now.pos.z), off);
            fly(a, (off + in * (.5f + 1.2f * a.t)) * (h.fly * .38f) + kUp * h.climb, dt, true, s.air);
            if (a.t > a.until) to(a, AnimalMood::Wheel, 60);
            break;
        }
        case AnimalMood::Wheel: {
            a.t += dt;
            const Vec3 d = a.now.pos - s.air;
            const float r = std::max(lengthXZ(d), .3f), ring = (s.turn - .6f) * (.62f + .38f * wrap01((float)a.slot * .381f)), v = std::min(h.fly, std::sqrt(.55f * h.accel * ring));
            const Vec3 out(d.x / r, 0, d.z / r), round = cross(kUp, out) * g.turn;
            const float level = .9f * std::sin((float)(g.t * .8f) + (float)a.slot * .55f);
            Vec3 want = round * v + out * clampf((ring - r) * 1.7f, -.8f * v, .6f * v) + kUp * clampf((level - d.y) * 1.3f, -h.climb * .6f, h.climb);
            // Nobody flies into his neighbour.
            for (const Animal& o : g.all) {
                if (&o == &a) continue;
                const Vec3 e = a.now.pos - o.now.pos;
                const float l2 = lengthSq(e), room = h.wingIn + h.wingOut + .25f;
                if (l2 < sq(room * 1.5f) && l2 > 1e-6f) want = want + e * (3.2f * (1 / std::sqrt(l2) - 1 / (room * 1.5f)));
            }
            // One who missed the landing tries again by himself.
            if ((g.mood == AnimalMood::Feed || g.mood == AnimalMood::Roost) && a.t > a.until) { a.goal = s.spots[(size_t)(rnd(a) * (float)s.spots.size()) % s.spots.size()]; a.delay = 0; to(a, AnimalMood::Down, 25); }
            fly(a, want, dt, true, s.air);
            break;
        }
        case AnimalMood::Down: {
            a.t += dt;
            if (a.delay > 0 && !a.now.legs) {
                // Once more round while the first are landing.
                a.delay -= dt;
                const Vec3 d = a.now.pos - s.air;
                const float r = std::max(lengthXZ(d), .3f);
                const Vec3 out(d.x / r, 0, d.z / r);
                fly(a, cross(kUp, out) * (g.turn * h.fly * .7f) + out * clampf((s.turn * .7f - r) * 1.5f, -4, 4) - kUp * clampf(d.y, -1.5f, 1.5f), dt, true, s.air);
                break;
            }
            const Vec3 d = a.goal - a.now.pos;
            const float l = length(d);
            if (a.t > a.until) { to(a, AnimalMood::Wheel, 6); break; }          // could not find the way in: round once more
            if (l < std::max(.06f, 1.0f * dt)) {
                const float yaw = std::atan2(a.now.ahead.x, a.now.ahead.z);
                const Vec3 p = a.goal;
                a.now.legs = !s.wet; place(a, p, yaw);
                to(a, g.until > .5f ? AnimalMood::Roost : AnimalMood::Still, .4f + rnd(a));
                break;
            }
            if (l < .7f) {
                // The last of it by hand: wings high and back, feet out, on to the very spot.
                a.vel = d * (std::max(.8f, 2.2f * l) / l);
                if (d.y > .02f) a.vel = Vec3(a.vel.x * .1f, 1.2f, a.vel.z * .1f);          // over the edge first
                for (float up_ : { .04f, .07f, h.stand }) if (solid(a.now.pos + a.vel * dt + kUp * up_)) a.vel = kUp * 1.2f;
                a.now.pos = a.now.pos + a.vel * dt;
                a.beat = wrap01(a.beat + h.flap * 1.2f * dt);
                a.now.wing = .55f + .5f * std::sin(TWO_PI * a.beat); a.now.tip = .1f + .4f * std::sin(TWO_PI * a.beat - 1.1f); a.now.sweep = .1f;
                a.now.pitch = damp(a.now.pitch, h.pitch + .45f, 9, dt); a.now.roll = damp(a.now.roll, 0, 9, dt);
                if (!s.wet && l < .35f) { a.now.legs = true; for (int i = 0; i < 2; ++i) { a.now.foot[i] = a.now.pos + sole(a, i, a.goal) - a.goal; a.step[i] = 1; } }
                break;
            }
            // Down the line that was found clear, from the middle of their air to the spot.
            const Vec3 top = s.air - kUp * (g.until > .5f ? 0.0f : 1.5f), line = a.goal - top;
            const float whole = std::max(length(line), .5f), u = clampf(dot(a.now.pos - top, line) / sq(whole), 0, 1), off = length(a.now.pos - top - line * u);
            const Vec3 aim = top + line * std::min(1.0f, u + clampf(2.8f - off, .15f, 2.6f) / whole);
            const float v = clampf(1.1f + 1.9f * l, 1.2f, off > 1.5f ? .6f * h.fly : .45f * h.fly);
            fly(a, normalizeSafe(aim - a.now.pos, -kUp) * v, dt, l > 2.0f, s.air);
            if (l < 2.6f) a.now.pitch = damp(a.now.pitch, .45f, 8, dt);
            break;
        }
        case AnimalMood::Roost: {
            a.t += dt;
            a.now.legs = true;
            a.now.spread = std::max(0.0f, a.now.spread - dt * 4);
            // Facing out over the edge, down on the feet, the head turning now and then.
            const float yaw = std::atan2(a.now.ahead.x, a.now.ahead.z), out = std::atan2(s.air.x - a.now.pos.x, s.air.z - a.now.pos.z);
            a.now.ahead = heading(yaw + clampf(wrapPi(out - yaw), -2 * dt, 2 * dt));
            feet(a, dt);
            hold(a, sleepy ? .45f : .7f, sleepy ? .45f : .7f, dt, 4);
            a.now.pitch = damp(a.now.pitch, h.pitch * .8f, 6, dt); a.now.roll = damp(a.now.roll, 0, 8, dt);
            a.now.headYaw = damp(a.now.headYaw, sleepy ? 1.2f : .8f * std::sin(std::floor(a.t * .9f + (float)a.slot) * 2.1f), 7, dt);
            a.now.headPitch = damp(a.now.headPitch, sleepy ? -.35f : 0, 5, dt);
            break;
        }
        default: peck(g, s, a, dt); break;
        }
    }
    if (g.mood == AnimalMood::Feed && !sleepy && nykitRnd(g.all[0].rng) < dt * .16f) sound(s.kind == AnimalKind::Gull ? CityVoiceKind::Gulls : CityVoiceKind::Pigeons, 0, s.at + kUp * .3f, s.kind == AnimalKind::Sparrow ? .22f : .4f, 3.0f);
}

void CityAnimals::hawk(AnimalGroup& g, const AnimalSite& s, float dt) {
    Animal& a = g.all[0];
    const AnimalShape& h = animalShape(a.kind, 0);
    g.t += dt; a.t += dt;
    if (a.tick % 5 == 0) {
        // Never lower than the roofs it is coming to.
        a.high = 0;
        for (float k : { 0.0f, .7f, 1.4f, 2.2f, 3.0f }) { const Vec3 p = a.now.pos + Vec3(a.vel.x, 0, a.vel.z) * k; float y; if (m_ground.tops().below(p.x, p.z, 4000, y)) a.high = std::max(a.high, y); }
    }
    Vec3 want;
    if (a.mood == AnimalMood::Down) {
        const Vec3 d = a.goal - a.now.pos;
        want = normalizeSafe(Vec3(d.x, 0, d.z), a.now.ahead) * (h.fly * 1.7f) + kUp * clampf(a.goal.y - a.now.pos.y, -9.0f, 3.0f);
        if (lengthXZ(d) < 9 || a.t > a.until) {
            // It pulls out over their heads. They are gone, every one of them.
            m_alarms.push_back({ Vec3(a.goal.x, 0, a.goal.z), 26 });
            to(a, AnimalMood::Wheel, 34 + 30 * rnd(a));
        }
    } else {
        const Vec3 d = a.now.pos - s.air;
        const float r = std::max(lengthXZ(d), 1.0f), ring = s.turn + 9 * std::sin(g.t * .07f);
        const Vec3 out(d.x / r, 0, d.z / r);
        want = cross(kUp, out) * h.fly + out * clampf((ring - r) * .35f, -8, 5) + kUp * clampf((4 * std::sin(g.t * .11f) - d.y) * .4f, -2, h.climb);
        if (a.t > a.until) {
            to(a, AnimalMood::Wheel, 25);
            for (const auto& o : m_awake) {
                const AnimalSite& q = m_sites[(size_t)o->site];
                if (q.place != AnimalPlace::Flock || o->mood != AnimalMood::Feed || lengthXZ(q.at - s.at) > 330) continue;
                a.goal = q.air + kUp * 4.0f; to(a, AnimalMood::Down, 26);
                break;
            }
        }
    }
    const float floor_ = a.high + 9.0f;
    if (a.now.pos.y < floor_ + 3) want.y = std::max(want.y, (floor_ - a.now.pos.y) * 2.5f);
    if (a.now.pos.y < floor_ - 2) { want.x *= .25f; want.z *= .25f; want.y = 9; }
    fly(a, want, dt, false, s.air);
}

} // namespace pm
