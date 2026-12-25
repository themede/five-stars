// Bodies for the events: a band on the march, a runner, a hand on a balloon's rope, a
// fireman at a hose. What folkPose and folkWalk know already is taken from them.
//
// The feet of whoever moves are a function of the metres they have covered, so a foot on
// the ground stays where it came down however the frames fall.
#include "CityEventsStage.h"
#include <algorithm>
#include <cmath>

namespace pm {
using folk::Body;
namespace {

// ---- feet out of a distance ---------------------------------------------------------
constexpr float kBall = 0.135f, kHeel = 0.055f, kAnkle = 0.09f;      // the reference foot
struct Gait { float stride, duty, ahead, lift, strike, push; };
Gait gaitFor(float speed, float scale, bool run) {
    if (run) return { scale * clampf(1.02f + .47f * speed, 1.5f, 3.4f), .36f, .16f, .26f, -.10f, .95f };
    return { scale * clampf(1.17f * std::sqrt(std::max(speed, .05f) / 1.15f), .50f, 1.45f), .61f, .235f, .055f, -.26f, .80f };
}
Vec3 ankleOver(const Vec3& at, float pitch, float scale) {
    const float pivot = pitch > 0 ? kBall : -kHeel;
    return at + Vec3(0, (kAnkle * std::cos(pitch) + pivot * std::sin(pitch)) * scale, (pivot + kAnkle * std::sin(pitch) - pivot * std::cos(pitch)) * scale);
}
// The flat place of a foot ahead of the body, how it is pitched; false in the air.
bool footAt(const Gait& g, float travel, int side, float scale, Vec3& flat, float& pitch) {
    const float p = wrap01(travel / g.stride + (side ? .5f : 0.0f)), x = Body::sign(side) * .075f * scale;
    if (p < g.duty) {
        const float v = p / g.duty;
        flat = Vec3(x, 0, (g.ahead + 0.0f) * g.stride - p * g.stride);
        pitch = v < .16f ? g.strike * (1.0f - smoothstep01(v / .16f)) : g.push * sq(saturate((v - .52f) / .48f));
        return true;
    }
    const float v = (p - g.duty) / (1.0f - g.duty), from = (g.ahead - g.duty) * g.stride, to = g.ahead * g.stride;
    // The foot leaves with the ground's speed and comes back to it.
    flat = Vec3(x, g.lift * scale * std::sin(PI * v) * (g.lift > .1f ? 1.0f : 1.0f), lerpf(from, to, smoothstep01(v)));
    pitch = lerpf(g.push, g.strike, smoothstep01(v / .75f));
    return false;
}
bool runs(const EventPerson& p) { return p.pose == EventPose::Run; }

FolkStride strideOf(const EventPerson& p) {
    const Gait g = gaitFor(p.speed, p.scale, false);
    FolkStride s;
    for (int i = 0; i < 2; ++i) {
        Vec3 flat;
        footAt(g, p.travel, i, p.scale, flat, s.pitch[i]);
        s.ankle[i] = ankleOver(flat, s.pitch[i], p.scale);
        s.yaw[i] = Body::sign(i) * .07f;
    }
    s.phase = wrap01(p.travel / g.stride);
    s.going = saturate(p.speed / 1.15f);
    return s;
}

// ---- arms over whatever the legs do ---------------------------------------------------
struct Hands {
    Body& b;
    std::vector<EventPiece>& held;
    void put(EventThing w, const Vec3& at, const Quat& q) const { held.push_back({ w, matFromQuatPos(q, at * b.out.scale) }); }
    void grip(int side, const Vec3& bar, const Vec3& axis) const { b.grip(side, bar, axis, b.easy(side)); }
};

void legsRun(Body& b, const EventPerson& p) {
    const Gait g = gaitFor(p.speed, p.scale, true);
    Vec3 a[2];
    float pitch[2];
    for (int i = 0; i < 2; ++i) { Vec3 flat; footAt(g, p.travel, i, p.scale, flat, pitch[i]); a[i] = b.m(ankleOver(flat, pitch[i], p.scale)); a[i].x *= .6f; }
    const float w = TWO_PI * p.travel / g.stride, c = std::cos(w - .5f);
    const Quat q = Quat::rotY(-.12f * c) * Quat::rotX(.10f);
    Vec3 h(0, 0, .02f);
    h.y = b.r.hipHeight - .045f - .035f * std::cos(2.0f * w - 1.3f);
    h.y = std::min(h.y, b.hipsOver(h, q, a[0].y < .4f && pitch[0] <= g.push ? a[0] : a[1], a[1].y < .4f ? a[1] : a[0], .992f) + .015f);
    b.pelvis(h, q);
    for (int i = 0; i < 2; ++i) b.leg(i, a[i], pitch[i], Body::sign(i) * .03f, Vec3(0, .25f, 1));
    b.spine(.10f, .22f * c, 0);
    b.head(.10f * folk::drift(b.t, b.seed + 3, 4.0f, 1.0f), .02f);
    for (int i = 0; i < 2; ++i) {
        // Elbows bent square, fists going from the hip to the chest.
        const float s = Body::sign(i), f = i ? c : -c;
        b.reach(i, b.at(b.r.upperarm[i]) + Vec3(-s * (.03f + .05f * std::max(f, 0.0f)) + s * .06f, -.27f + .10f * f, .17f + .17f * f), Vec3(-s * .25f, .25f + .3f * f, 1.0f), Vec3(-s, 0, 0), Vec3(s * .35f, -.3f, -1.0f));
    }
}

// Standing legs for what is done on the spot.
void plant(Body& b, float wide, float stagger, float weight, float drop, float tilt, float turn = 0.0f) {
    Body::Stance s;
    s.wide = wide; s.stagger = stagger; s.weight = weight; s.drop = drop; s.tilt = tilt; s.turn = turn;
    b.stand(s);
}

void musician(const Hands& h, const EventPerson& p) {
    Body& b = h.b;
    const Vec3 mouth = b.mouth();
    switch (p.pose) {
    case EventPose::Drum: {
        // Slung from the neck; the sticks fall turn and turn about, twice a step.
        const Vec3 d = b.at(b.r.pelvis) + Vec3(0, .10f, .30f);
        h.put(EventThing::Drum, d, Quat::rotX(.22f));
        for (int i = 0; i < 2; ++i) {
            const float s = Body::sign(i), k = std::max(0.0f, std::sin(TWO_PI * (4.0f * b.t * .95f + .5f * (float)i)));
            const Vec3 hand = d + Vec3(s * .17f, .20f + .05f * k, -.10f);
            const Vec3 tip = d + Vec3(s * .05f, .135f + .16f * k, .03f);
            b.reach(i, hand, normalize(tip - hand), Vec3(-s * .4f, -1, 0), b.easy(i));
            b.item(FolkProp::Stick, hand + Vec3(0, -.02f, 0), folk::upAlong(normalize(tip - hand)), 0);
        }
        b.head(0, .12f);
        break;
    }
    case EventPose::BassDrum: {
        const Vec3 d = b.at(b.r.chest) + Vec3(0, -.12f, .42f);
        h.put(EventThing::BassDrum, d, Quat::identity());
        for (int i = 0; i < 2; ++i) {
            const float s = Body::sign(i), k = std::max(0.0f, std::sin(TWO_PI * (1.0f * b.t * .95f + .5f * (float)i)));
            const Vec3 hand = d + Vec3(s * (.30f + .22f * k), .02f, -.12f);
            b.reach(i, hand, normalize(Vec3(-s * (1.0f - .5f * k), .1f, .9f)), Vec3(-s * .3f, -1, 0), Vec3(s, -.6f, -.4f));
            b.item(FolkProp::Stick, hand, folk::upAlong(normalize(Vec3(-s * (1.0f - .5f * k), .1f, .9f))), 0);
        }
        b.head(.25f, 0);
        break;
    }
    case EventPose::Trumpet: case EventPose::Trombone: {
        const bool bone = p.pose == EventPose::Trombone;
        const float play = folk::spell(b.t, (b.seed & 3u) + 90, 14.0f, .8f, .5f), slide = bone ? .5f + .5f * folk::drift(b.t, b.seed + 8, .55f, .2f) : 0.0f;
        const Vec3 dir = normalize(Vec3(0, lerpf(-.75f, bone ? -.12f : .02f, play), 1));
        const Quat q = quatFromBasis(Vec3(1, 0, 0), cross(dir, Vec3(1, 0, 0)), dir);
        const Vec3 at = lerp(b.at(b.r.chest) + Vec3(0, -.02f, .26f), mouth + Vec3(0, 0, .012f), play);
        h.put(bone ? EventThing::Trombone : EventThing::Trumpet, at, q);
        if (bone) {
            b.reach(0, b.on(at, q, Vec3(-.03f, -.05f, .16f)), Vec3(.6f, .5f, .5f), Vec3(1, 0, 0), b.easy(0));
            b.reach(1, b.within(1, b.on(at, q, Vec3(.02f, -.05f, .30f + .16f * slide)), .55f), Vec3(-.4f, .4f, .9f), Vec3(-1, 0, 0), b.easy(1) + Vec3(.4f, 0, 0));
        } else {
            b.reach(0, b.on(at, q, Vec3(-.02f, -.04f, .20f)), Vec3(.55f, .55f, .5f), Vec3(1, 0, 0), b.easy(0) + Vec3(-.3f, 0, .4f));
            b.reach(1, b.on(at, q, Vec3(.02f, .02f, .21f)), Vec3(-.45f, .3f, .85f), Vec3(-.9f, -.2f, 0), b.easy(1) + Vec3(.3f, 0, .4f));
        }
        break;
    }
    default: {                                                              // the drum major's staff
        const float up = .5f + .5f * std::sin(TWO_PI * b.t * .95f);
        const Vec3 hand(.27f, 1.22f + .28f * up, .34f), axis = normalize(Vec3(-.10f, 1, .20f - .3f * up));
        h.grip(1, hand, axis);
        h.put(EventThing::Baton, b.palm(1), folk::upAlong(axis));
        b.hip(0);
        break;
    }
    }
}

// What the arms do over legs that walk or stand. False: nothing here for this pose.
bool upper(const Hands& h, const EventPerson& p) {
    Body& b = h.b;
    switch (p.pose) {
    case EventPose::Drum: case EventPose::BassDrum: case EventPose::Trumpet: case EventPose::Trombone: case EventPose::Baton:
        musician(h, p);
        return true;
    case EventPose::Rope: {
        // Both fists on the line, one over the other, along the way it pulls.
        const Vec3 line = normalizeSafe(b.m(p.hold) - b.at(b.r.chest), Vec3(0, 1, .2f));
        const Vec3 base = b.at(b.r.chest) + Vec3(0, .02f, .20f) + Vec3(line.x, 0, line.z) * .10f;
        for (int i = 0; i < 2; ++i) h.grip(i, base + line * (i ? .22f : .02f), line);
        b.lookAt(b.at(b.r.head) + line * 3.0f, .55f, 0, 0);
        return true;
    }
    case EventPose::Sign: {
        const float bob = .035f * std::sin(TWO_PI * (b.t * .8f + folk::unit(b.seed, 4)));
        const Vec3 axis = normalize(Vec3(.04f * std::sin(b.t * 1.1f), 1, .06f)), hand(.13f, 1.12f + bob, .27f);
        h.grip(1, hand, axis);
        h.grip(0, hand - axis * .20f, axis);
        h.put(p.prop, b.palm(1), folk::upAlong(axis));
        return true;
    }
    case EventPose::Banner:                                                  // the top hem at the breast bone; two carry one cloth
        for (int i = 0; i < 2; ++i) b.reach(i, Vec3(Body::sign(i) * .20f, 1.21f, .27f), Vec3(-Body::sign(i) * .3f, .2f, 1), Vec3(0, -1, .15f), b.easy(i));
        return true;
    case EventPose::Wave: {
        const float on = folk::spell(b.t, b.seed + 7, 6.0f, .7f, .5f), a = std::sin(b.t * 7.5f);
        const Vec3 up = b.at(b.r.upperarm[1]) + Vec3(.18f + .09f * a, .38f, .12f), rest = b.at(b.r.upperarm[1]) + Vec3(.11f, -.54f, .08f);
        b.reach(1, lerp(rest, up, on), lerp(Vec3(0, -1, .1f), Vec3(.35f * a, 1, .05f), on), lerp(Vec3(-1, 0, 0), Vec3(0, .1f, 1), on), Vec3(.9f, -.7f, -.2f));
        b.head(.55f * folk::drift(b.t, b.seed + 9, 3.0f, .8f), -.03f);
        return true;
    }
    default: return false;
    }
}

void onTheSpot(const Hands& h, const EventPerson& p) {
    Body& b = h.b;
    const float k = p.level;
    switch (p.pose) {
    case EventPose::Cheer: {
        const float j = std::max(0.0f, std::sin(TWO_PI * (1.7f * b.t + folk::unit(b.seed, 2)))), on = folk::spell(b.t, b.seed + 1, 7.0f, .6f, .4f);
        plant(b, .11f, .03f, .3f * std::sin(b.t * 3.0f), .05f * on * (1.0f - j), 0);
        b.spine(-.05f * on, 0);
        b.head(.3f * folk::drift(b.t, b.seed + 3, 4.0f, 1.0f), -.12f * on);
        for (int i = 0; i < 2; ++i) {
            const float s = Body::sign(i);
            b.reach(i, lerp(Vec3(s * .10f, 1.12f, .27f), b.at(b.r.upperarm[i]) + Vec3(s * .14f, .44f + .05f * j, .08f), on), lerp(Vec3(-s * .4f, .5f, .6f), Vec3(-s * .1f, 1, .1f), on), Vec3(-s * .5f, 0, .6f), Vec3(s, -.5f, -.2f));
        }
        break;
    }
    case EventPose::Throw: case EventPose::Pitch: {
        // level: 0 at rest, 0.55 drawn back, 0.75 let go, 1 through.
        const float back = smoothstep01(k / .5f) * (1.0f - smoothstep01((k - .55f) / .2f)), go = smoothstep01((k - .55f) / .2f) * (1.0f - .6f * smoothstep01((k - .85f) / .15f));
        plant(b, .10f, .34f, lerpf(.5f, -.7f, go), .06f + .05f * go, .15f * go, .5f * back - .25f * go);
        b.spine(-.08f * back + .34f * go, .55f * back - .55f * go, 0);
        b.head(-.1f, .02f);
        const Vec3 rest(.16f, 1.10f, .28f), wound = b.at(b.r.upperarm[1]) + Vec3(.26f, .22f, -.30f), out_ = b.at(b.r.upperarm[1]) + Vec3(-.10f, .05f, .52f);
        b.reach(1, lerp(lerp(rest, wound, back), out_, go), lerp(Vec3(-.2f, .6f, .6f), Vec3(-.1f, back - go, .3f + go), std::max(back, go)), Vec3(0, -.4f, 1), Vec3(1, .1f, -.4f));
        b.reach(0, lerp(Vec3(-.12f, 1.10f, .28f), b.at(b.r.upperarm[0]) + Vec3(-.05f, .05f - .4f * go, .46f - .3f * go), back + go), Vec3(.1f, .2f, 1), Vec3(1, -.2f, 0), b.easy(0));
        break;
    }
    case EventPose::Hose: {
        // Leaning into it; the nozzle at the hip, the hose under the arm.
        const float shake = .006f * std::sin(b.t * 31.0f);
        const Vec3 dir = normalizeSafe(b.m(p.hold) - Vec3(0, 1.1f, .3f), Vec3(0, .4f, 1));
        const float yaw = std::atan2(dir.x, dir.z);
        plant(b, .13f, .42f, -.4f, .10f, .16f, .3f * yaw);
        b.spine(.14f, .6f * yaw);
        const Vec3 base = b.at(b.r.pelvis) + Vec3(.17f, .16f + shake, .16f);
        h.grip(1, base, dir);
        h.grip(0, base + dir * .36f + Vec3(-.03f, 0, 0), dir);
        b.lookAt(base + dir * 6.0f, 1.0f);
        const float l = p.level;                                            // the second on a hose holds it further back
        const Mat4 pipe = eventSpan((base - dir * (.55f + .3f * l)) * b.out.scale, (base + dir * .62f) * b.out.scale, .075f);
        h.held.push_back({ EventThing::Hose, pipe });
        break;
    }
    case EventPose::Signal: {
        const float a = b.t * 5.0f;
        plant(b, .13f, .05f, .2f, .01f, 0);
        b.spine(-.06f, 0);
        b.lookAt(b.m(p.hold), 1.0f);
        const Vec3 up = b.at(b.r.upperarm[1]) + Vec3(.10f + .05f * std::cos(a), .52f, .06f + .05f * std::sin(a));
        b.reach(1, up, Vec3(.1f, 1, 0), Vec3(-1, 0, .2f), Vec3(1, -.3f, 0));
        b.reach(0, b.at(b.r.upperarm[0]) + Vec3(-.16f, -.48f, .10f), Vec3(-.2f, -1, .1f), Vec3(.2f, 0, -1), b.easy(0));
        break;
    }
    case EventPose::Film: {
        plant(b, .13f, .18f, -.2f, .13f, .12f);
        b.spine(.20f, .0f);
        const Vec3 c(0.0f, 1.40f, .36f);
        b.lookAt(c, .9f);
        b.reach(1, c + Vec3(.13f, -.02f, .02f), Vec3(-.4f, .3f, .9f), Vec3(-1, 0, 0), b.easy(1));
        b.reach(0, c + Vec3(-.13f, .02f, .16f), Vec3(.4f, .3f, .9f), Vec3(1, 0, 0), b.easy(0));
        break;
    }
    case EventPose::Boom: {
        plant(b, .15f, .10f, .25f * folk::wander(b.t, b.seed, .1f), .02f, -.03f);
        b.spine(-.05f, 0);
        const Vec3 dir = normalizeSafe(b.m(p.hold) - Vec3(0, 1.85f, .1f), Vec3(0, .1f, 1));
        const Vec3 mid(0.0f, 1.86f, .10f);
        b.head(std::atan2(dir.x, dir.z) * .7f, -.10f);
        for (int i = 0; i < 2; ++i) b.grip(i, mid + dir * (i ? .26f : -.16f) + Vec3(0, 0, 0), dir, Vec3(Body::sign(i) * 1.0f, -.35f, .1f));
        h.put(EventThing::BoomPole, mid, quatFromBasis(normalizeSafe(cross(Vec3(0, 1, 0), dir), Vec3(1, 0, 0)), normalizeSafe(cross(dir, cross(Vec3(0, 1, 0), dir)), Vec3(0, 1, 0)), dir));
        break;
    }
    case EventPose::Dig: {
        // Down into the heap, up over the shoulder: one stroke in 2.6 s.
        const float a = wrap01(b.t / 2.6f + folk::unit(b.seed, 5)), low = smoothstep01(1.0f - std::fabs(a - .25f) / .25f), high = smoothstep01(1.0f - std::fabs(a - .62f) / .22f);
        plant(b, .16f, .30f, -.5f * low, .04f + .16f * low, .45f * low, .45f * high);
        b.spine(.55f * low + .05f, .5f * high);
        const Vec3 tip = Vec3(.55f * high, .06f + .62f * high + .10f * (1 - low), .92f - .28f * high), back = Vec3(.10f - .2f * high, .85f + .28f * high + .06f * (1 - low), .16f);
        const Vec3 axis = normalize(back - tip);
        h.grip(0, back - axis * .04f, axis);
        h.grip(1, back - axis * .46f, axis);
        b.lookAt(tip, .7f);
        h.put(EventThing::Baton, back - axis * .95f, folk::upAlong(-axis));      // a shaft is a shaft
        break;
    }
    case EventPose::Direct: {
        const float on = folk::spell(b.t, b.seed + 2, 5.0f, .5f, .5f);
        b.stand(b.idle(.11f));
        b.spine(.02f, .1f * on);
        b.lookAt(b.m(p.hold), .8f, 0, 0);
        const Vec3 d = normalizeSafe(b.m(p.hold) - b.at(b.r.upperarm[1]), Vec3(0, 0, 1));
        b.reach(1, lerp(b.at(b.r.upperarm[1]) + Vec3(.10f, -.54f, .08f), b.at(b.r.upperarm[1]) + d * .55f, on), lerp(Vec3(0, -1, .1f), d, on), lerp(Vec3(-1, 0, 0), Vec3(-.6f, -.8f, 0), on), b.easy(1));
        b.hip(0);
        break;
    }
    case EventPose::Bat: {
        // level 0 waits with the bat over the shoulder, 0.6 is over the plate, 1 is round.
        const float sw = smoothstep01(k), turn = lerpf(.95f, -.75f, sw), wag = (1.0f - saturate(k * 6.0f)) * .06f * std::sin(b.t * 5.0f);
        plant(b, .24f, .06f, lerpf(.4f, -.6f, sw), .10f, .10f, .5f * turn);
        b.spine(.16f, turn * .8f);
        b.head(-.75f, .04f);
        const Vec3 c = b.at(b.r.chest) + Vec3(.20f * std::cos(1.5f - 2.4f * sw), -.02f - .10f * std::sin(PI * sw), .32f * std::sin(.55f + 1.4f * sw));
        const Vec3 axis = normalize(lerp(Vec3(.45f, 1, -.45f + wag), Vec3(lerpf(1.0f, -1.0f, saturate(sw * 1.4f - .2f)), .12f, std::sin(PI * sw)), smoothstep01(sw * 3.0f)));
        h.grip(0, c, axis);
        h.grip(1, c + axis * .10f, axis);
        h.put(EventThing::Bat, c - axis * .02f, folk::upAlong(axis));
        break;
    }
    case EventPose::Catcher: {
        plant(b, .20f, .05f, 0, .42f, .40f);
        b.spine(.25f, 0);
        b.head(0, -.12f);
        b.reach(0, b.at(b.r.chest) + Vec3(-.05f, .0f, .46f), Vec3(0, 1, .2f), Vec3(.1f, 0, 1), b.easy(0));
        b.reach(1, b.at(b.r.chest) + Vec3(.20f, -.22f, .22f), Vec3(-.4f, 0, 1), Vec3(-1, 0, .3f), b.easy(1));
        break;
    }
    case EventPose::Ready: {
        const float sway = .3f * folk::wander(b.t, b.seed, .4f);
        plant(b, .20f, .06f, sway, .16f, .30f);
        b.spine(.22f, 0);
        b.head(.1f * sway, -.18f);
        for (int i = 0; i < 2; ++i) b.reach(i, Vec3(Body::sign(i) * .20f, .80f, .38f), Vec3(-Body::sign(i) * .2f, -.4f, 1), Vec3(-Body::sign(i) * .5f, .2f, 0), b.easy(i));
        break;
    }
    case EventPose::Mallet: {
        // level 0 stands ready, 0.5 over the head, 1 on the pad.
        const float up = smoothstep01(k / .5f) * (1.0f - smoothstep01((k - .6f) / .3f)), down = smoothstep01((k - .6f) / .3f);
        plant(b, .17f, .12f, 0, .03f + .12f * down, .30f * down);
        b.spine(-.10f * up + .45f * down, 0);
        const Vec3 rest(.05f, .95f, .30f), top(.04f, 1.75f, .05f), hit(.02f, .78f, .52f);
        const Vec3 c = lerp(lerp(rest, top, up), hit, down), axis = normalize(lerp(lerp(Vec3(.3f, .9f, .4f), Vec3(0, .3f, -1), up), Vec3(0, -.32f, 1), down));
        h.grip(0, c, axis);
        h.grip(1, c + axis * .28f, axis);
        b.lookAt(Vec3(0, .3f, 1.0f), .8f);
        h.put(EventThing::Mallet, c, folk::upAlong(axis));
        break;
    }
    case EventPose::Offer: {
        // Something held out in the right hand: a cup, a paper, a handful of rice.
        const float on = .5f + .5f * folk::drift(b.t, b.seed + 5, 2.4f, .5f);
        b.stand(b.idle(.10f));
        b.spine(.08f, -.15f * on);
        b.head(.35f * folk::drift(b.t, b.seed + 6, 3.0f, .7f), .05f);
        const Vec3 at = b.at(b.r.upperarm[1]) + Vec3(.05f, -.20f + .06f * on, .34f + .14f * on);
        b.reach(1, at, Vec3(-.2f, .15f, 1), Vec3(-1, .1f, 0), b.easy(1));
        if (p.prop != EventThing::Count) h.put(p.prop, b.palm(1) - Vec3(0, .045f, 0), Quat::identity());
        b.reach(0, Vec3(-.14f, 1.08f, .22f), Vec3(.6f, .2f, .6f), Vec3(.2f, .9f, 0), b.easy(0));
        break;
    }
    case EventPose::Shout: {
        const float say = folk::spell(b.t, b.seed + 1, 5.0f, .75f, .3f);
        plant(b, .13f, .10f, .3f * std::sin(b.t * .9f), .01f, 0);
        b.spine(-.03f, .15f * std::sin(b.t * .8f));
        b.head(.4f * folk::drift(b.t, b.seed + 2, 3.0f, .8f), -.05f - .06f * say * std::fabs(std::sin(b.t * 6)));
        for (int i = 0; i < 2; ++i) {                                       // hands round the mouth, then an open arm
            const float s = Body::sign(i);
            const Vec3 cup = b.mouth() + rotate(b.rot(b.r.head), Vec3(s * .085f, -.03f, .035f)), wide = b.at(b.r.upperarm[i]) + Vec3(s * .30f, -.05f, .36f);
            const float w = i == (int)(b.seed & 1u) ? 1.0f - say : 0.0f;
            b.reach(i, lerp(cup, wide, w), lerp(Vec3(-s * .1f, 1, .2f), Vec3(s * .3f, .3f, 1), w), lerp(Vec3(-s, 0, -.2f), Vec3(0, 1, 0), w), Vec3(s, -.8f, .1f));
        }
        break;
    }
    default: {
        b.stand(b.idle(.10f));
        b.spine(.02f, 0);
        b.head(0, 0);
        for (int i = 0; i < 2; ++i) b.hang(i);
        upper(h, p);
        break;
    }
    }
}

// Between two poses of the same person: joint by joint, near enough for a third of a second.
void blend(const FolkPose& a, FolkPose& b, float w) {
    for (size_t i = 0; i < b.pose.worldPos.size(); ++i) {
        b.pose.worldPos[i] = lerp(a.pose.worldPos[i], b.pose.worldPos[i], w);
        b.pose.worldRot[i] = nlerp(a.pose.worldRot[i], b.pose.worldRot[i], w);
    }
}
}

bool eventFoot(const EventPerson& p, int side, Vec3& at) {
    if (p.speed < .05f) return false;
    Vec3 flat;
    float pitch;
    if (!footAt(gaitFor(p.speed, p.scale, runs(p)), p.travel, side, p.scale, flat, pitch)) return false;
    const Vec3 f(std::sin(p.yaw), 0, std::cos(p.yaw)), r(f.z, 0, -f.x);
    at = p.pos + r * flat.x + f * (flat.z + (pitch > 0 ? kBall : -kHeel) * p.scale);
    return true;
}

void eventPose(const EventPerson& p, double seconds, FolkPose& out, std::vector<EventPiece>& held) {
    FolkWho who;
    who.seed = p.seed; who.scale = p.scale; who.pair = p.seed & ~1u; who.role = p.act == FolkAct::Talk || p.act == FolkAct::SitTalk ? (int)(p.seed & 1u) : 0;      // of a musician it would mean a stool
    // Hours of seconds have no room left for a millisecond in a float; every habit is over in minutes.
    const float t = (float)std::fmod(seconds, 7200.0) + 10.0f * folk::unit(p.seed, 77);
    held.clear();
    const bool moves = p.speed > .05f && p.settle < .999f;
    if (runs(p)) { Body b(out, t, who, p.fit); legsRun(b, p); return; }
    if (moves || (p.speed > .05f && p.pose != EventPose::Folk)) {
        folkWalk(strideOf(p), p.pose == EventPose::Walk ? p.carry : FolkCarry::Free, t, who, out);
        Body b(out, t, who, p.fit);                                         // the arms once more, over the same trunk
        const Hands h{ b, held };
        if (p.pose == EventPose::Walk) { out.items = 0; folkWalk(strideOf(p), p.carry, t, who, out); }
        else if (p.settle >= .999f) upper(h, p);
        if (p.settle <= .001f || p.settle >= .999f) return;
    }
    if (p.pose == EventPose::Folk || p.pose == EventPose::Walk) {
        FolkPose still;
        FolkPose& to = moves ? still : out;
        folkPose(p.pose == EventPose::Walk ? FolkAct::Stand : p.act, t, who, p.fit, to);
        if (moves) { const FolkPose from = out; out = still; blend(from, out, smoothstep01(p.settle)); }
        return;
    }
    const bool from = moves;
    FolkPose was;
    if (from) was = out;
    Body b(out, t, who, p.fit);
    onTheSpot(Hands{ b, held }, p);
    if (from) blend(was, out, smoothstep01(p.settle));
}

} // namespace pm
