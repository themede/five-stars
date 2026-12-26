// How an animal goes and stands: steering round what is in the way, feet that stay where
// they were put, the head, and what is shown between two thoughts.
#include "CityAnimals.h"
#include "CityEventsStage.h"
#include "../world/NyHarbourKit.h"
#include <algorithm>
#include <cmath>

namespace pm {
using nykit::heading;
using nykit::kUp;

namespace {
float leg(const AnimalShape& s, float scale) { return (s.thigh[0] + s.shank[0]) * scale; }
}

// The trunk of a tree as Vegetation draws it: a line that leans a little, thinner upwards.
Vec3 CityAnimals::trunkAt(int tree, float y, float& radius) const {
    static const float k[5][4] = { { 0, 0, 0, .060f }, { .05f, .004f, 0, .053f }, { .20f, -.010f, -.009f, .047f }, { .36f, -.018f, .011f, .041f }, { .56f, .032f, .012f, .026f } };
    const NyTree& t = m_trees[(size_t)tree];
    const float h = clampf((y - t.pos.y) / t.height, 0, .56f), w = 2.0f * t.radius, yaw = (float)t.seed * .7f;
    int i = 0;
    while (i < 3 && h > k[i + 1][0]) ++i;
    const float f = (h - k[i][0]) / (k[i + 1][0] - k[i][0]);
    const Vec3 o(lerpf(k[i][1], k[i + 1][1], f) * w, 0, lerpf(k[i][2], k[i + 1][2], f) * w);
    radius = lerpf(k[i][3], k[i + 1][3], f) * w;
    return Vec3(t.pos.x + o.x * std::cos(yaw) + o.z * std::sin(yaw), y, t.pos.z - o.x * std::sin(yaw) + o.z * std::cos(yaw));
}

// Where a foot belongs when the body is at `pos`.
Vec3 CityAnimals::sole(const Animal& a, int i, const Vec3& pos) const {
    const AnimalShape& s = animalShape(a.kind, a.look);
    const Vec3& o = s.foot[i >> 1];
    const Vec3 r = cross(a.now.up, a.now.ahead);
    Vec3 q = pos + r * (o.x * (i & 1 ? -a.scale : a.scale)) + a.now.ahead * (o.z * a.scale);
    if (a.tree >= 0 && (a.mood == AnimalMood::Climb || a.mood == AnimalMood::Cling || a.mood == AnimalMood::Descend)) {
        float rad;
        const Vec3 c = trunkAt(a.tree, q.y, rad);
        return c + normalizeSafe(Vec3(q.x - c.x, 0, q.z - c.z), a.now.up) * rad;
    }
    // Over an edge there is nothing to stand on: the paw comes in under the body.
    for (float in : { 1.0f, .55f, .2f, 0.0f }) {
        const Vec3 p(lerpf(a.now.pos.x, q.x, in), pos.y, lerpf(a.now.pos.z, q.z, in));
        const float y = m_ground.floor(p.x, p.z, pos.y - .2f);
        if (std::fabs(y - pos.y) < .25f) return Vec3(p.x, y, p.z);
    }
    return a.now.pos;
}

void CityAnimals::place(Animal& a, const Vec3& p, float yaw) const {
    a.now.pos = p; a.now.ahead = heading(yaw); a.now.up = kUp;
    a.vel = Vec3(); a.speed = 0;
    for (int i = 0; i < 4; ++i) { a.now.foot[i] = sole(a, i, p); a.step[i] = 1; }
}

bool CityAnimals::walk(Animal& a, const Vec3& goal, float speed, float dt, bool wet) {
    const AnimalShape& s = animalShape(a.kind, a.look);
    Vec3 d = goal - a.now.pos;
    d.y = 0;
    const float dist = length(d), size = s.length * a.scale, close = std::max(.025f, size * .10f);
    float yaw = std::atan2(a.now.ahead.x, a.now.ahead.z);
    a.stuck = false;
    if (speed <= 0 || dist < close) {
        a.speed = std::max(0.0f, a.speed - (2.0f + 4 * s.run) * dt);
        a.vel = a.now.ahead * a.speed;
        if (a.speed < .02f) { a.speed = 0; a.vel = Vec3(); return true; }
    } else {
        float want = std::atan2(d.x, d.z);
        if (((++a.tick) & 1) == 0 || a.round != 0) {
            // Feel ahead, then to either side, further and further round.
            const float reach_ = std::min(dist, size * .55f + a.speed * .22f);
            auto open = [&](float w) {
                for (float k : { .5f, 1.0f }) {
                    const Vec3 p = a.now.pos + heading(w) * (reach_ * k);
                    if (solid(p + kUp * std::min(.3f, s.stand * a.scale)) || solid(p + kUp * .06f)) return false;
                    if (!wet && std::fabs(m_ground.floor(p.x, p.z, a.now.pos.y - .2f) - a.now.pos.y) > .2f) return false;
                }
                return wet || m_ground.noPost(a.now.pos + heading(w) * reach_, s.wide * .5f - .12f);
            };
            if (open(want)) a.round = 0;
            else {
                bool found = false;
                const float first = a.round < 0 ? -1.0f : 1.0f;
                for (float o : { .5f, 1.0f, 1.55f, 2.2f }) {
                    for (float e : { first, -first }) if (!found && open(want + e * o)) { a.round = e * o; found = true; }
                    if (found) break;
                }
                if (!found) { a.round = 0; a.stuck = true; }
            }
        }
        want += a.round;
        const float turn = wrapPi(want - yaw), rate = isBird(a.kind) ? 7.0f : a.kind == AnimalKind::Dog ? 4.5f + a.speed * .5f : 8.0f;
        yaw += clampf(turn, -rate * dt, rate * dt);
        a.now.ahead = heading(yaw);
        const float aim = a.stuck ? 0.0f : std::min(speed, .06f + dist * 3.2f) * saturate(1.25f * std::cos(turn) + .05f);
        const float gain = 1.5f + 3.2f * s.run;
        a.speed += clampf(aim - a.speed, -2 * gain * dt, gain * dt);
        a.speed = std::max(a.speed, 0.0f);
        a.vel = a.now.ahead * a.speed;
    }
    const Vec3 p = a.now.pos + a.vel * dt;
    const float y = wet ? a.now.pos.y : m_ground.floor(p.x, p.z, a.now.pos.y - .2f);
    const Vec3 nose = p + a.now.ahead * (size * .42f) + kUp * std::min(.3f, s.stand * a.scale);
    if (solid(p + kUp * .06f) || solid(p + kUp * (s.stand * a.scale)) || solid(nose) || std::fabs(y - a.now.pos.y) > .26f) { a.speed = 0; a.vel = Vec3(); a.stuck = true; return false; }
    a.now.pos = Vec3(p.x, a.now.pos.y + clampf(y - a.now.pos.y, -3 * dt, 3 * dt), p.z);
    return false;
}

void CityAnimals::feet(Animal& a, float dt) const {
    if (!a.now.legs) return;
    const AnimalShape& s = animalShape(a.kind, a.look);
    const int legs = isBird(a.kind) ? 2 : 4;
    const float L = leg(s, a.scale), v = length(a.vel);
    const Vec3 go = v > .02f ? a.vel * (1 / v) : a.now.ahead;
    if (v > 7.0f * L / .075f * .1f && v * dt > .55f * L) {
        // Too quick for the eye and for thirty thoughts a second: a blur of steps under the body.
        a.beat = wrap01(a.beat + dt * 11.0f);
        for (int i = 0; i < legs; ++i) {
            const float w = TWO_PI * (a.beat + (i < 2 ? 0.0f : .45f) + (i & 1 ? .08f : 0.0f));
            a.now.foot[i] = sole(a, i, a.now.pos + go * (L * .42f * std::sin(w))) + a.now.up * (L * .20f * std::max(0.0f, std::cos(w)));
            a.lift[i] = a.now.foot[i]; a.step[i] = .5f; a.took[i] = .08f;
        }
        return;
    }
    const float stride = clampf(v * .24f, .30f * L, .92f * L), swing = clampf(.42f * stride / std::max(v, .05f), .075f, .20f);
    const bool bound = legs == 4 && (a.kind == AnimalKind::Squirrel || v > 3.0f);
    auto group = [&](int i) { return legs == 2 ? i : bound ? i >> 1 : (i == 0 || i == 3) ? 0 : 1; };
    for (int i = 0; i < legs; ++i) {
        if (a.step[i] >= 1) continue;
        a.step[i] += dt / a.took[i];
        const float left = std::max(0.0f, 1 - a.step[i]) * a.took[i];
        const Vec3 land = sole(a, i, a.now.pos + a.vel * left + go * (v > .05f ? stride * .5f : 0.0f));
        if (a.step[i] >= 1) { a.step[i] = 1; a.now.foot[i] = land; continue; }
        const float h = std::min(.30f * L, .10f * L + .20f * stride);
        a.now.foot[i] = lerp(a.lift[i], land, smoothstep01(a.step[i])) + a.now.up * (h * std::sin(PI * a.step[i]));
    }
    for (int i = 0; i < legs; ++i) {
        if (a.step[i] < 1) continue;
        const Vec3 home = sole(a, i, a.now.pos), d = home - a.now.foot[i];
        const float off = length(d), behind = dot(d, go);
        const bool due = v > .05f ? behind > stride * .42f || off > .85f * stride : off > .16f * L;
        if (!due) continue;
        bool wait = false;
        for (int k = 0; k < legs; ++k) if (group(k) != group(i) && a.step[k] < (v > 1.2f ? .5f : 1.0f)) wait = true;
        if (wait && off < .62f * L) continue;
        a.lift[i] = a.now.foot[i]; a.step[i] = 0; a.took[i] = swing;
    }
}

void CityAnimals::hold(Animal& a, float fore, float hind, float dt, float rate) const {
    a.now.fore = damp(a.now.fore, fore, rate, dt);
    a.now.hind = damp(a.now.hind, hind, rate, dt);
}

void CityAnimals::head(Animal& a, const Vec3* at, float pitch, float dt, float rate) const {
    float yaw = 0;
    if (at) {
        const AnimalShape& s = animalShape(a.kind, a.look);
        const Vec3 d = *at - (a.now.pos + a.now.up * (s.high * a.scale)), r = cross(a.now.up, a.now.ahead);
        const float f = dot(d, a.now.ahead), x = dot(d, r);
        yaw = clampf(std::atan2(x, f), -1.25f, 1.25f);
        pitch += clampf(std::atan2(dot(d, a.now.up), std::sqrt(f * f + x * x) + .05f), -.8f, .9f);
    }
    a.now.headYaw = damp(a.now.headYaw, yaw, rate, dt);
    a.now.headPitch = damp(a.now.headPitch, pitch, rate, dt);
}

CityAnimalLook CityAnimals::shown(const Animal& a) const {
    const float k = m_blend;
    const CityAnimalLook &p = a.was, &q = a.now;
    CityAnimalLook o = q;
    auto mixed = [&](float CityAnimalLook::* m) { o.*m = lerpf(p.*m, q.*m, k); };
    o.pos = lerp(p.pos, q.pos, k);
    o.up = normalizeSafe(lerp(p.up, q.up, k), q.up);
    const Vec3 f = lerp(p.ahead, q.ahead, k);
    o.ahead = normalizeSafe(f - o.up * dot(f, o.up), q.ahead);
    for (int i = 0; i < 4; ++i) o.foot[i] = lerp(p.foot[i], q.foot[i], k);
    for (float CityAnimalLook::* m : { &CityAnimalLook::fore, &CityAnimalLook::hind, &CityAnimalLook::pitch, &CityAnimalLook::roll, &CityAnimalLook::headYaw, &CityAnimalLook::headPitch, &CityAnimalLook::headOut,
                                   &CityAnimalLook::tailYaw, &CityAnimalLook::tailPitch, &CityAnimalLook::spread, &CityAnimalLook::wing, &CityAnimalLook::tip, &CityAnimalLook::sweep }) mixed(m);
    if (Land::street) {
        const float land = lerpf(a.landWas, a.land, k);
        const float gx = a.slope ? Land::gradeAt(o.pos.x, o.pos.z, Vec3(1, 0, 0)) : 0.0f, gz = a.slope ? Land::gradeAt(o.pos.x, o.pos.z, Vec3(0, 0, 1)) : 0.0f;
        for (Vec3& q_ : o.foot) q_.y += land + gx * (q_.x - o.pos.x) + gz * (q_.z - o.pos.z);
        o.pos.y += land;
        if (!isBird(a.kind)) o.pitch += std::atan(gx * o.ahead.x + gz * o.ahead.z);        // the back goes with the ground, two legs stand upright
    }
    return o;
}

void CityAnimals::show(NyAnimals& out, const Vec3& eye) const {
    out.clear();
    for (const auto& g : m_awake) {
        const AnimalSite& s = m_sites[(size_t)g->site];
        auto on = [&](Mat4 m) { if (s.at.y >= -1.0f) eventland::lift(m); return m; };
        if (g->food > 0) out.add(AnimalThing::Crumbs, on(nykit::pose(g->crumbs + kUp * .004f, 0, 0, 0, .35f + .65f * saturate(g->food / 8))));
        if (s.place == AnimalPlace::Rats) for (size_t i = 0; i < s.spots.size(); ++i) out.add(AnimalThing::Hole, on(nykit::pose(s.spots[i], std::atan2(s.dirs[i].x, s.dirs[i].z))));
        for (const Animal& a : g->all) {
            const AnimalShape& h = animalShape(a.kind, a.look);
            if (!a.shown) continue;
            const CityAnimalLook l = shown(a);
            if (lengthSq(l.pos - eye) > sq(h.sight)) continue;
            AnimalPose p;
            p.kind = a.kind; p.look = a.look; p.scale = a.scale; p.up = l.up;
            // Shoulders and hips at their heights make the slope of the back.
            const float slope = isBird(a.kind) ? 0.0f : std::asin(clampf(h.stand * (l.fore - l.hind) / (h.hip[0].z - h.hip[1].z), -.95f, .95f));
            const float pitch = slope + l.pitch, mid = h.stand * .5f * (l.fore + l.hind) * a.scale;
            const Vec3 r0 = cross(l.up, l.ahead), f = l.ahead * std::cos(pitch) + l.up * std::sin(pitch), u0 = cross(f, r0);
            const Vec3 r = r0 * std::cos(l.roll) - u0 * std::sin(l.roll), u = cross(f, r);
            const Vec3 row[4] = { r * a.scale, u * a.scale, f * a.scale, l.pos + l.up * mid };
            for (int i = 0; i < 4; ++i) { p.body.m[i][0] = row[i].x; p.body.m[i][1] = row[i].y; p.body.m[i][2] = row[i].z; }
            p.headYaw = l.headYaw; p.headPitch = l.headPitch - pitch; p.headOut = l.headOut;
            p.tailYaw = l.tailYaw; p.tailPitch = l.tailPitch;
            p.spread = l.spread; p.wing = l.wing; p.tip = l.tip; p.sweep = l.sweep; p.legs = l.legs;
            for (int i = 0; i < 4; ++i) p.foot[i] = l.foot[i];
            out.add(p);
        }
        // From the hand to the collar, slack or taut.
        if (s.place != AnimalPlace::Walk || g->all.empty()) continue;
        const Animal& a = g->all[0];
        const EventPerson* who = nullptr;
        for (const EventPerson& p : m_people) if (p.seed == s.seed) who = &p;
        if (!who || lengthXZ(who->pos - eye) > 45) continue;
        const CityAnimalLook l = shown(a);
        const AnimalShape& h = animalShape(a.kind, a.look);
        eventPose(*who, m_seconds, m_hand, m_held);
        const Vec3 hand = transformPoint(matFromQuatPos(Quat::rotY(who->yaw), who->pos), folkPalm(m_hand, 1));
        const Vec3 neck = l.pos + kUp * ((h.stand * .5f * (l.fore + l.hind) + h.neck.y * .72f) * a.scale) + l.ahead * (h.neck.z * .88f * a.scale);
        const float reach_ = length(neck - hand), sag = .5f * std::sqrt(std::max(sq(2.1f) - sq(std::min(reach_, 2.1f)), 0.0f)) * .8f;
        Vec3 was = hand;
        for (int i = 1; i <= 6; ++i) {
            const float t = (float)i / 6;
            Vec3 q = lerp(hand, neck, t);
            q.y = std::max(q.y - sag * 4 * t * (1 - t), l.pos.y + .02f);
            out.add(AnimalThing::Lead, eventSpan(was, q, .012f));
            was = q;
        }
    }
}

} // namespace pm
