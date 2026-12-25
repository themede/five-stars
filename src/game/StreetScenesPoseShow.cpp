// Poses for each other and for a crowd: quarrels, embraces, tricks, dancing on cardboard,
// a rope to jump, chess; and what a shot does to somebody.
#include "StreetScenesStage.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace streetscene {
using folk::Body;
using folk::spell;
using folk::drift;
using folk::wander;
namespace {
void plant(Body& b, float wide, float stagger, float weight, float drop = .0f, float tilt = .0f, float turn = .0f) {
    Body::Stance s;
    s.wide = wide; s.stagger = stagger; s.weight = weight; s.drop = drop; s.tilt = tilt; s.turn = turn;
    b.stand(s);
}
// The body, and not what only marks a place at the feet.
void lift(Body& b, float y) {
    for (size_t i = 0; i < b.out.pose.worldPos.size(); ++i) {
        int k = (int)i;
        if (b.r.skel.bones[i].socket || b.r.skel.bones[i].locator) continue;
        while (k >= 0 && k != b.r.pelvis) k = b.r.skel.bones[(size_t)k].parent;
        if (k >= 0) b.out.pose.worldPos[i].y += y;
    }
}
// On the right knee, the left foot in front.
void kneel(Body& b, float lean) {
    const Quat q = Quat::rotX(lean);
    b.pelvis(Vec3(0, .545f, -.02f), q);
    b.leg(0, Vec3(-.11f, b.r.ankleHeight, .36f), 0, -.05f, Vec3(-.1f, 1, 1));
    b.leg(1, Vec3(.11f, .085f, -.43f), 1.25f, .05f, Vec3(.1f, -.9f, 1));
}
// Down on both heels, the knees up.
void squat(Body& b, float lean, float deep = 1.0f) { plant(b, .15f, .10f, 0, .44f * deep, .30f * deep + lean); }

void quarrel(const SceneHands& h) {
    Body& b = h.b;
    // Own turn, half of the time: the two have their turns against each other.
    const float mine = saturate(.5f + 1.6f * std::sin(b.t * .9f + (b.who.role ? PI : 0.0f))), beat = std::sin(b.t * 6.2f);
    plant(b, .13f, .16f, .3f * std::sin(b.t * 1.4f), .01f, .05f * mine);
    b.spine(.04f + .12f * mine, .18f * std::sin(b.t * 2.1f) * mine);
    b.lookAt(h.aim, .8f, .5f * (1 - mine));
    for (int i = 0; i < 2; ++i) {
        const float s = Body::sign(i), up = i == 0 ? std::max(0.0f, beat) : std::max(0.0f, std::sin(b.t * 6.2f + 1.1f));
        const Vec3 wide = b.at(b.r.upperarm[i]) + Vec3(s * (.20f + .08f * up), -.16f + .20f * up, .34f), rest = b.at(b.r.pelvis) + Vec3(s * .17f, .06f, .05f);
        b.reach(i, lerp(rest, wide, mine), lerp(Vec3(-s * .7f, -.5f, .4f), Vec3(s * .3f, .5f * up, 1), mine), lerp(Vec3(-s, 0, -.5f), Vec3(-s * .2f, 1, 0), mine), Vec3(s, -.6f, -.5f));
    }
}
void sulk(const SceneHands& h) {
    Body& b = h.b;
    plant(b, .11f, .04f, .8f, 0, -.02f);
    b.spine(-.02f, 0, -.05f, .05f);
    b.head(.55f + .08f * std::sin(b.t * .7f), -.06f);
    b.reach(0, b.at(b.r.chest) + Vec3(.13f, -.13f, .17f), Vec3(1, .05f, 0), Vec3(0, 0, -1), Vec3(-.8f, -1, .1f));
    b.reach(1, b.at(b.r.chest) + Vec3(-.13f, -.09f, .20f), Vec3(-1, .1f, 0), Vec3(0, 0, -1), Vec3(.8f, -1, .1f));
    (void)h;
}

void hug(const SceneHands& h) {
    Body& b = h.b;
    const float rock = .5f * std::sin(b.t * 1.5f + (b.who.role ? PI : 0.0f));
    plant(b, .12f, .10f, rock, .01f, .06f);
    b.spine(.12f, 0, -.04f * rock);
    b.head(b.who.role ? -.35f : .35f, .10f, b.who.role ? .2f : -.2f);
    const float pat = .03f * std::max(0.0f, std::sin(b.t * 7.0f));
    for (int i = 0; i < 2; ++i) {
        const float s = Body::sign(i), high = (i == 1) == (b.who.role == 0) ? .08f : -.10f;
        b.reach(i, b.at(b.r.chest) + Vec3(s * .05f, high, .47f + (i ? pat : 0)), Vec3(-s, .1f, .15f), Vec3(0, 0, -1), Vec3(s, -.35f, .2f));
    }
}
void shake(const SceneHands& h) {
    Body& b = h.b;
    const float a = std::sin(b.t * 9.0f) * .035f;
    plant(b, .11f, .14f, .1f, 0, .03f);
    b.spine(.08f, -.12f);
    b.lookAt(h.aim + Vec3(0, .55f, .4f), .8f);
    b.reach(1, Vec3(.01f, 1.04f + a, .45f), Vec3(-.12f, .05f, 1), Vec3(-1, .05f, 0), b.easy(1));
    if (b.who.role) b.reach(0, b.within(0, Vec3(.08f, 1.24f, .52f), .56f), Vec3(.4f, .1f, 1), Vec3(.5f, -.7f, .2f), b.easy(0)); else b.hang(0);
}
// Side by side: `aim` is the other one's shoulder.
void armRound(const SceneHands& h) {
    Body& b = h.b;
    const int side = h.aim.x > 0 ? 1 : 0;
    const float s = Body::sign(side);
    plant(b, .10f, .03f, .45f * s, 0, 0, -.12f * s);
    b.spine(0, 0, -.05f * s);
    b.head(.10f * s + .12f * drift(b.t, b.seed + 2, 4.0f, .8f), -.02f, -.12f * s);
    b.reach(side, b.within(side, h.aim, .56f), Vec3(s, -.2f, .35f), Vec3(-s * .2f, -.8f, .3f), Vec3(s * .6f, -.4f, -1));
    if (h.prop != SceneThing::Count) { h.grip(1 - side, b.at(b.r.chest) + Vec3(-s * .06f, -.20f, .27f), Vec3(0, 1, .15f)); h.inHand(h.prop, 1 - side); }
    else if (b.seed & 8u) b.pocket(1 - side); else b.hang(1 - side);
}
void bride(const SceneHands& h) {
    Body& b = h.b;
    const float turn = .22f * drift(b.t, b.seed + 5, 4.2f, .9f);
    plant(b, .06f, .10f, .7f, 0, 0, turn);
    b.spine(-.03f, turn, -.05f);
    b.lookAt(h.aim, .8f);
    const Vec3 c = b.at(b.r.chest) + Vec3(0, -.24f, .24f);
    for (int i = 0; i < 2; ++i) h.grip(i, c - Vec3(0, .06f * (float)i, 0), Vec3(0, 1, .25f));
    h.put(h.prop == SceneThing::Count ? SceneThing::Bouquet : h.prop, c, Quat::rotX(.25f));
}

void preach(const SceneHands& h) {
    Body& b = h.b;
    const float cry = spell(b.t, b.seed + 1, 5.5f, .55f, .5f), a = std::sin(b.t * 4.4f);
    plant(b, .12f, .06f, .5f * std::sin(b.t * .8f), 0, 0);
    b.spine(-.04f * cry + .05f, .25f * std::sin(b.t * .8f));
    b.head(.6f * drift(b.t, b.seed + 2, 3.2f, .8f), -.10f * cry - .04f * std::fabs(a));
    b.reach(1, b.at(b.r.upperarm[1]) + lerp(Vec3(.10f, -.20f, .36f), Vec3(.20f, .42f + .06f * a, .16f), cry), Vec3(.1f, .5f + .5f * cry, 1 - cry), Vec3(-.5f, .2f, .6f), Vec3(1, -.6f, -.1f));
    b.reach(0, b.at(b.r.chest) + Vec3(-.13f, -.06f, .28f), Vec3(.4f, .4f, .8f), Vec3(.2f, 1, 0), b.easy(0));
    b.item(FolkProp::Book, b.palm(0) + Vec3(.03f, .03f, .02f), Quat::rotY(.3f) * Quat::rotX(-.8f), 1);
    (void)h;
}

void film(const SceneHands& h) {
    Body& b = h.b;
    plant(b, .15f, .16f, .15f * wander(b.t, b.seed, .1f), .05f, .03f);
    b.spine(.05f, 0, .05f);
    b.head(0, .04f, -.10f);
    // On the shoulder, the eye behind it.
    const Vec3 c = b.at(b.r.upperarm[1]) + Vec3(-.02f, .085f, .10f);
    h.put(SceneThing::TvCamera, c, Quat::rotX(.02f * wander(b.t, b.seed + 1, .2f)));
    b.reach(1, c + Vec3(-.02f, .05f, .27f), Vec3(-.4f, .7f, .4f), Vec3(-1, 0, 0), Vec3(.5f, -1, 0));
    b.reach(0, c + Vec3(-.09f, .04f, .22f), Vec3(.5f, .6f, .5f), Vec3(1, 0, 0), Vec3(-.7f, -1, .1f));
}
void boom(const SceneHands& h) {
    Body& b = h.b;
    plant(b, .15f, .10f, .25f * wander(b.t, b.seed, .1f), .02f, -.03f);
    b.spine(-.05f);
    const Vec3 mid(0, 1.88f, .10f), d = normalizeSafe(h.aim - mid, Vec3(0, .1f, 1)), x = normalizeSafe(cross(Vec3(0, 1, 0), d), Vec3(1, 0, 0));
    b.head(std::atan2(d.x, d.z) * .7f, -.10f);
    for (int i = 0; i < 2; ++i) b.grip(i, mid + d * (i ? .26f : -.16f), d, Vec3(Body::sign(i), -.35f, .1f));
    h.put(SceneThing::BoomPole, mid, quatFromBasis(x, cross(d, x), d));
}
void holdLight(const SceneHands& h) {
    Body& b = h.b;
    plant(b, .13f, .08f, .3f * wander(b.t, b.seed, .1f), 0, 0);
    b.spine(0, .1f * std::sin(b.t * .4f));
    b.lookAt(h.aim, .8f);
    const Vec3 c(0, 1.18f + .02f * std::sin(b.t * .9f), .36f);
    for (int i = 0; i < 2; ++i) b.reach(i, c + Vec3(Body::sign(i) * .44f, 0, -.02f), Vec3(-Body::sign(i) * .5f, .1f, .8f), Vec3(-Body::sign(i), 0, .2f), b.easy(i));
    h.put(SceneThing::Reflector, c, Quat::rotX(-.25f));
}

// A cascade of `level` balls: every ball is caught by one hand, carried inwards and thrown to
// the other. One throw lasts so long that the count comes out.
void juggle(const SceneHands& h) {
    Body& b = h.b;
    const int n = std::max(3, (int)(h.level + .5f));
    plant(b, .13f, .03f, .2f * std::sin(b.t * 1.7f), .02f, 0);
    b.spine(-.03f);
    const float beat = .26f, hold = .62f * 2 * beat, fly = (float)n * beat - hold, high = 9.81f * fly * fly / 8 / b.out.scale;
    const float y = 1.12f;
    // Where a hand is `u` of its own cycle after a catch: in and down with the ball, out and up without.
    auto hand = [&](int side, float s) {
        const float cyc = 2 * beat, u = wrap01(s / cyc) * cyc, e = Body::sign(side);
        const bool full = u < hold;
        const float v = full ? u / hold : (u - hold) / (cyc - hold);
        return Vec3(e * (full ? lerpf(.27f, .13f, smoothstep01(v)) : lerpf(.13f, .27f, smoothstep01(v))), y + (full ? -.09f : .02f) * std::sin(PI * v), .36f);
    };
    for (int i = 0; i < 2; ++i) b.reach(i, hand(i, b.t + (i ? beat : 0)), Vec3(-Body::sign(i) * .15f, .15f, 1), Vec3(0, 1, 0), b.easy(i));
    for (int k = 0; k < n; ++k) {
        const float s = b.t / beat - (float)k, turn = std::floor(s / (float)n), in = (s - turn * (float)n) * beat;        // since this ball was caught
        const int thrown = (((int)turn * n + k) % 2 + 2) % 2;                                              // which hand has it
        const Vec3 up(0, .045f, 0);
        Vec3 at;
        if (in < hold) { const float v = in / hold; at = Vec3(Body::sign(thrown) * lerpf(.27f, .13f, smoothstep01(v)), y - .09f * std::sin(PI * v), .36f) + up; }
        else {
            const float v = (in - hold) / fly;
            const int to = n % 2 ? 1 - thrown : thrown;
            at = lerp(Vec3(Body::sign(thrown) * .13f, y, .36f), Vec3(Body::sign(to) * .27f, y, .36f), v) + up + Vec3(0, high * 4 * v * (1 - v), 0);
        }
        h.put(SceneThing::JuggleBall, at, Quat::identity());
    }
    b.head(0, -.14f - .05f * (float)(n - 3));
}

// As if poured: he moves only while `level` is up, and then like clockwork.
void statue(const SceneHands& h) {
    Body& b = h.b;
    const float k = h.level, tick = std::floor(k * 8) / 8 + .125f * smoothstep01((k * 8 - std::floor(k * 8)) * 3), bow = std::sin(PI * tick);
    const float keep = b.t;
    b.t = 0;                                                    // nothing of him breathes
    plant(b, .08f, .20f, .5f, 0, .05f + .25f * bow);
    b.spine(.45f * bow - .02f, .15f);
    b.head(.25f * (1 - bow), .30f * bow - .05f);
    b.reach(1, b.at(b.r.upperarm[1]) + lerp(Vec3(.08f, .10f, .42f), Vec3(-.10f, -.30f, .32f), bow), lerp(Vec3(.2f, .5f, 1), Vec3(-1, 0, .2f), bow), Vec3(-.6f, -.6f, 0), b.easy(1));
    b.hip(0);
    b.t = keep;
}

void bubble(const SceneHands& h) {
    Body& b = h.b;
    // Down into the bucket, up, and a long sweep with the back to the wind: `level` 0..1.
    const float k = h.level, dip = smoothstep01(1 - std::fabs(k - .1f) / .1f), sweep = smoothstep01((k - .3f) / .5f);
    plant(b, .15f, .20f, lerpf(-.4f, .5f, sweep), .04f + .16f * dip, .35f * dip, lerpf(-.3f, .4f, sweep));
    b.spine(.45f * dip - .04f * sweep, lerpf(-.35f, .45f, sweep) * (1 - dip));
    const Vec3 c = lerp(b.at(b.r.chest) + rotate(b.rot(b.r.chest), Vec3(0, lerpf(-.12f, .12f, sweep), .34f)), Vec3(0, .72f, .48f), dip);
    const Quat q = Quat::rotY(lerpf(-.5f, .6f, sweep)) * Quat::rotX(lerpf(.6f, 1.9f, dip));
    for (int i = 0; i < 2; ++i) h.grip(i, c + rotate(q, Vec3(Body::sign(i) * .085f, 0, 0)), rotate(q, normalize(Vec3(Body::sign(i) * .3f, .95f, .3f))));
    b.lookAt(c + rotate(q, Vec3(0, .8f, .2f)), .8f);
    h.put(SceneThing::BubbleWand, c, q);
}

// A coin that was never there: `level` 0 shows empty hands, 0.5 behind an ear at `aim`, 1 holds it up.
void trick(const SceneHands& h) {
    Body& b = h.b;
    const float k = h.level, out = smoothstep01(k / .35f) * smoothstep01((.75f - k) / .2f), show = smoothstep01((k - .7f) / .15f);
    plant(b, .12f, .16f, .3f * std::sin(b.t * .9f), 0, .02f + .06f * out);
    b.spine(.04f + .10f * out, -.2f * out);
    b.lookAt(lerp(h.aim, b.at(b.r.head) + Vec3(.2f, .1f, 1), show), .8f);
    const Vec3 flat = b.at(b.r.upperarm[1]) + Vec3(.03f + .04f * std::sin(b.t * 3.0f), -.18f, .36f), high = b.at(b.r.upperarm[1]) + Vec3(.05f, .28f, .28f);
    b.reach(1, lerp(lerp(flat, b.within(1, h.aim + Vec3(.10f, 0, 0), .57f), out), high, show), lerp(Vec3(0, .2f, 1), Vec3(-.2f, .8f, .4f), std::max(out, show)), lerp(Vec3(0, 1, 0), Vec3(-1, 0, 0), std::max(out, show)), b.easy(1));
    if (show > .3f) h.put(SceneThing::Orange, b.palm(1) + Vec3(0, .06f, .02f), Quat::identity());
    b.reach(0, b.at(b.r.upperarm[0]) + Vec3(-.12f, -.20f, .30f), Vec3(-.3f, .2f, 1), Vec3(0, 1, 0), b.easy(0));
}

void turnRope(const SceneHands& h) {
    Body& b = h.b;
    plant(b, .14f, .12f, .15f * std::sin(TWO_PI * h.level), .02f, .02f);
    b.spine(.03f);
    b.lookAt(Vec3(0, 1.2f, 2.0f), .7f);
    // Inwards, half a turn apart: `level` is the turn of the right one.
    for (int i = 0; i < 2; ++i) { const float a = TWO_PI * (h.level + (i ? 0.0f : .5f)) * (i ? 1.0f : -1.0f); h.grip(i, Vec3(Body::sign(i) * .22f + .13f * std::sin(a), 1.04f + .13f * std::cos(a), .40f), Vec3(-Body::sign(i) * .3f, .5f, .9f)); }
}

// Both feet, or one: `level` metres off the ground.
void hopOver(const SceneHands& h, bool one) {
    Body& b = h.b;
    const float up = b.m(h.level), low = 1 - saturate(h.level / .06f);
    plant(b, one ? .02f : .07f, one ? 0 : .02f, one ? -.6f : 0, .05f * low, .06f);
    if (one) b.leg(1, Vec3(.10f, .42f, -.24f), .7f, .05f, Vec3(.1f, -.2f, 1));
    b.spine(.03f, .06f * std::sin(b.t * 3.0f));
    b.head(0, one ? .28f : .04f);
    for (int i = 0; i < 2; ++i) { const float s = Body::sign(i), w = .5f + .5f * std::sin(b.t * 9.0f + (float)i); b.reach(i, b.at(b.r.upperarm[i]) + Vec3(s * (one ? .36f : .14f), one ? -.12f + .06f * w : -.26f + .05f * w, one ? .10f : .24f), Vec3(s * (one ? 1.0f : -.2f), .2f, one ? .2f : 1.0f), Vec3(-s * .3f, -1, 0), b.easy(i)); }
    lift(b, up);
}

void topRock(const SceneHands& h) {
    Body& b = h.b;
    // Cross in front, back, the other one: two steps a second.
    const float u = b.t * 1.05f + folk::unit(b.seed, 1), a = std::sin(TWO_PI * u), c = std::cos(TWO_PI * u), hop = std::fabs(a);
    const Quat q = Quat::rotY(.35f * a) * Quat::rotX(.08f);
    Vec3 f[2] = { Vec3(-.10f + .22f * std::max(a, 0.0f), b.r.ankleHeight + .10f * std::max(c * a, 0.0f), .20f * std::max(a, 0.0f)), Vec3(.10f - .22f * std::max(-a, 0.0f), b.r.ankleHeight + .10f * std::max(-c * -a, 0.0f), .20f * std::max(-a, 0.0f)) };
    Vec3 p(0, 0, -.04f);
    p.y = b.hipsOver(p, q, f[0], f[1]) - .05f - .03f * hop;
    b.pelvis(p, q);
    for (int i = 0; i < 2; ++i) b.leg(i, f[i], .1f, Body::sign(i) * .2f, Vec3(Body::sign(i) * .2f, 0, 1));
    b.spine(.12f, -.5f * a, .10f * c);
    b.head(.25f * a, 0);
    for (int i = 0; i < 2; ++i) { const float s = Body::sign(i); b.reach(i, b.at(b.r.chest) + lerp(Vec3(s * .42f, .02f, .16f), Vec3(-s * .10f, -.08f, .26f), .5f + .5f * c), lerp(Vec3(s, .2f, .4f), Vec3(-s, .1f, .3f), .5f + .5f * c), Vec3(0, -.3f, -1), Vec3(s, -.6f, 0)); }
    (void)h;
}

void throwing(const SceneHands& h) {
    Body& b = h.b;
    const float k = h.level, back = smoothstep01(k / .5f) * (1 - smoothstep01((k - .55f) / .2f)), go = smoothstep01((k - .55f) / .2f) * (1 - .6f * smoothstep01((k - .85f) / .15f));
    plant(b, .10f, .30f, lerpf(.5f, -.6f, go), .05f + .04f * go, .10f * go, .45f * back - .2f * go);
    b.spine(-.06f * back + .28f * go, .5f * back - .5f * go);
    b.lookAt(h.aim, .7f);
    const Vec3 rest(.16f, 1.10f, .28f), wound = b.at(b.r.upperarm[1]) + Vec3(.26f, .16f, -.28f), out = b.at(b.r.upperarm[1]) + Vec3(-.06f, .05f, .52f);
    b.reach(1, lerp(lerp(rest, wound, back), out, go), lerp(Vec3(-.2f, .6f, .6f), Vec3(-.1f, back - go, .3f + go), std::max(back, go)), Vec3(0, -.4f, 1), Vec3(1, .1f, -.4f));
    b.reach(0, b.at(b.r.upperarm[0]) + Vec3(-.04f, -.12f - .2f * go, .40f - .2f * go), Vec3(.1f, .2f, 1), Vec3(1, -.2f, 0), b.easy(0));
    if (k < .72f) h.put(h.prop, b.palm(1) + Vec3(0, .03f, .03f), Quat::identity());
}
void hatOn(const SceneHands& h) {
    Body& b = h.b;
    b.stand(b.idle());
    b.spine(.03f); b.head(0, .05f);
    const Vec3 brim = b.at(b.r.head) + Vec3(.10f, .16f, .06f);
    b.reach(1, brim, Vec3(-.4f, .5f, .6f), Vec3(-.6f, -.7f, 0), Vec3(1, -.4f, 0));
    b.hang(0);
    h.put(SceneThing::Hat, b.at(b.r.head) + Vec3(0, .13f, .0f), b.rot(b.r.head));
}

void startle(const SceneHands& h) {
    Body& b = h.b;
    plant(b, .13f, -.18f, .3f, .06f, -.10f);
    b.spine(-.10f, .10f, 0, .20f);
    b.lookAt(h.aim, 1.0f);
    for (int i = 0; i < 2; ++i) b.reach(i, b.at(b.r.chest) + Vec3(Body::sign(i) * .17f, .02f, .30f), Vec3(-Body::sign(i) * .1f, 1, .1f), Vec3(0, .1f, 1), Vec3(Body::sign(i), -.8f, 0));
}
void laugh(const SceneHands& h) {
    Body& b = h.b;
    const float on = spell(b.t, b.seed + 6, 5.0f, .6f, .4f), a = std::sin(b.t * 13.0f) * on;
    plant(b, .12f, .05f, .3f, .02f * on, .10f * on);
    b.spine(.18f * on + .03f * a, .1f, 0, .06f + .02f * a);
    b.lookAt(h.aim, .6f, 0, -.15f * on);
    b.reach(0, b.at(b.r.chest) + Vec3(.05f, -.24f, .17f), Vec3(1, .1f, .1f), Vec3(0, 0, -1), Vec3(-.8f, -1, .1f));
    b.reach(1, lerp(b.at(b.r.upperarm[1]) + Vec3(.1f, -.53f, .08f), b.at(b.r.thigh[1]) + Vec3(.03f, -.14f, .12f), on), Vec3(0, -.8f, .5f), Vec3(-.4f, -.3f, -.9f), b.easy(1));
}
void cheer(const SceneHands& h) {
    Body& b = h.b;
    const float j = std::max(0.0f, std::sin(TWO_PI * (1.7f * b.t + folk::unit(b.seed, 2)))), on = spell(b.t, b.seed + 1, 7.0f, .6f, .4f);
    plant(b, .11f, .03f, .3f * std::sin(b.t * 3.0f), .05f * on * (1 - j));
    b.spine(-.05f * on);
    b.lookAt(h.aim, .6f, 0, -.12f * on);
    for (int i = 0; i < 2; ++i) { const float s = Body::sign(i); b.reach(i, lerp(Vec3(s * .10f, 1.12f, .27f), b.at(b.r.upperarm[i]) + Vec3(s * .14f, .42f + .06f * j, .08f), on), lerp(Vec3(-s * .4f, .5f, .6f), Vec3(-s * .1f, 1, .1f), on), Vec3(-s * .5f, 0, .6f), Vec3(s, -.5f, -.2f)); }
}

// ---- low ---------------------------------------------------------------------------------
void pickUp(const SceneHands& h) {
    Body& b = h.b;
    squat(b, .12f, .9f);
    b.spine(.40f, 0);
    b.lookAt(h.aim, .9f);
    const Vec3 at = b.within(1, h.aim + Vec3(0, .04f, 0), .58f);
    b.reach(1, at, Vec3(0, -.7f, .7f), Vec3(-.4f, -.8f, 0), b.easy(1));
    b.reach(0, b.at(b.r.calf[0]) + Vec3(0, .06f, .03f), Vec3(.2f, -.2f, 1), Vec3(0, -1, 0), Vec3(-1, 0, -.3f));
    if (h.prop != SceneThing::Count) h.put(h.prop, b.palm(1) + Vec3(0, -.05f, .02f), Quat::identity());
}
void mend(const SceneHands& h) {
    Body& b = h.b;
    kneel(b, .12f);
    b.spine(.34f, .06f * std::sin(b.t * .8f));
    b.lookAt(h.aim, .9f);
    for (int i = 0; i < 2; ++i) {
        const float a = b.t * 3.4f + 2.0f * (float)i;
        b.reach(i, b.within(i, h.aim + Vec3(Body::sign(i) * (.10f + .03f * std::sin(a)), .03f * std::cos(a), -.03f), .56f), Vec3(-Body::sign(i) * .3f, -.4f, 1), Vec3(-Body::sign(i) * .8f, -.4f, 0), b.easy(i));
    }
}
void fish(const SceneHands& h) {
    Body& b = h.b;
    squat(b, .10f);
    b.spine(.46f);
    b.lookAt(h.aim, 1.0f);
    const Vec3 at = b.within(1, Vec3(h.aim.x, .46f + .05f * std::sin(b.t * 1.4f), h.aim.z), .57f);
    b.reach(1, at, Vec3(0, -.8f, .6f), Vec3(-.6f, -.4f, 0), b.easy(1));
    h.held.push_back({ SceneThing::KeyLine, sceneSpan(b.palm(1) * b.out.scale, Vec3(b.palm(1).x, -.05f, b.palm(1).z) * b.out.scale, .02f) });
    b.reach(0, Vec3(-.20f, .34f, .34f), Vec3(.3f, -.6f, .7f), Vec3(.3f, -.8f, 0), Vec3(-1, .2f, -.3f));
}
void kneelRing(const SceneHands& h) {
    Body& b = h.b;
    kneel(b, 0);
    b.spine(.02f);
    b.lookAt(h.aim, 1.0f);
    const Vec3 c = b.at(b.r.chest) + Vec3(0, .06f, .42f);
    b.reach(0, c + Vec3(-.02f, -.05f, 0), Vec3(.25f, .15f, 1), Vec3(0, 1, 0), b.easy(0));
    b.reach(1, c + Vec3(.055f, .0f, -.01f), Vec3(-.4f, .3f, .8f), Vec3(-1, 0, 0), b.easy(1));
    h.put(SceneThing::RingBox, c, Quat::rotY(PI));
}
void photoLow(const SceneHands& h) {
    Body& b = h.b;
    squat(b, 0, .55f + .35f * h.level);
    b.spine(.14f);
    b.lookAt(h.aim, .7f);
    const Vec3 c = b.at(b.r.head) + rotate(b.rot(b.r.head), Vec3(0, .06f, .17f));
    b.item(FolkProp::Camera, c, b.rot(b.r.head), 3);
    for (int i = 0; i < 2; ++i) b.reach(i, c + rotate(b.rot(b.r.head), Vec3(Body::sign(i) * .075f, -.01f, .02f)), Vec3(-Body::sign(i) * .5f, .6f, .5f), Vec3(-Body::sign(i), 0, 0), Vec3(Body::sign(i), -.8f, 0));
}

// ---- on the cardboard --------------------------------------------------------------------
// The hips somewhere, turned any way; the legs are placed in the hips' own axes.
void spin(const SceneHands& h, ScenePose p) {
    Body& b = h.b;
    const float a = b.t * (p == ScenePose::HeadSpin ? 7.5f : 5.4f) + 6.0f * folk::unit(b.seed, 3);
    if (p == ScenePose::Windmill) {
        // Round on the shoulders, the legs in a wide V that never comes down.
        const float roll = .55f * std::sin(a * .5f), lean = -1.05f + .20f * std::cos(a);
        const Quat q = Quat::rotY(a) * Quat::rotX(lean) * Quat::rotZ(roll);
        const Vec3 at(0, .40f + .05f * std::sin(a), 0);
        b.pelvis(at, q);
        for (int i = 0; i < 2; ++i) b.legFree(i, at + rotate(q, Vec3(Body::sign(i) * .52f, -.60f, .22f)), rotate(q, Vec3(Body::sign(i) * .3f, 0, 1)), .7f);
        b.spine(.30f);
        b.head(a, lean + .75f);
        for (int i = 0; i < 2; ++i) b.reach(i, b.chest(Vec3(Body::sign(i) * .10f, -.10f, .22f)), rotate(q, Vec3(-Body::sign(i), .2f, .2f)), rotate(q, Vec3(0, 0, -1)), rotate(q, Vec3(Body::sign(i), -.4f, .2f)));
        return;
    }
    const bool still = p == ScenePose::Freeze;
    const float yaw = still ? .4f : a;
    const Quat q = Quat::rotY(yaw) * Quat::rotX(still ? 2.55f : PI) * Quat::rotZ(still ? .30f : .05f * std::sin(a * 2));
    const Vec3 at(0, still ? .80f : .90f, still ? .10f : 0);
    b.pelvis(at, q);
    const float w = still ? .35f : .48f;
    b.legFree(0, at + rotate(q, Vec3(-w, still ? -.45f : -.62f, still ? .30f : .08f)), rotate(q, Vec3(-.3f, 0, 1)), .7f);
    b.legFree(1, at + rotate(q, Vec3(w + (still ? .10f : 0), still ? -.62f : -.60f, still ? -.25f : -.08f)), rotate(q, Vec3(.3f, 0, 1)), .7f);
    b.spine(still ? -.15f : 0);
    b.head(yaw, still ? 2.75f : PI);
    const Vec3 crown = b.at(b.r.head);
    for (int i = 0; i < 2; ++i) {
        const Vec3 out = rotate(Quat::rotY(yaw), Vec3(Body::sign(i) * .27f, 0, .20f));
        b.reach(i, Vec3(crown.x + out.x, .035f, crown.z + out.z), normalize(Vec3(out.x, .02f, out.z)), Vec3(0, -1, 0), Vec3(out.x, .6f, out.z));
    }
}

void duck(const SceneHands& h, bool stays) {
    Body& b = h.b;
    squat(b, stays ? .20f : .05f, stays ? 1.0f : .65f);
    b.spine(stays ? .60f : .45f, 0, 0, .15f);
    b.head(.3f * drift(b.t, b.seed + 3, 1.2f, .3f), stays ? .75f : .35f);
    const float shiver = stays ? .006f * std::sin(b.t * 24.0f) : 0;
    for (int i = 0; i < 2; ++i) { const float s = Body::sign(i); b.reach(i, b.at(b.r.head) + rotate(b.rot(b.r.head), Vec3(s * (.09f + shiver), .15f, -.03f)), rotate(b.rot(b.r.head), Vec3(-s * .8f, .1f, -.6f)), rotate(b.rot(b.r.head), Vec3(-s * .4f, -1, .2f)), Vec3(s, -.2f, .6f)); }
    (void)h;
}

// ---- sitting -------------------------------------------------------------------------------
void seated(Body& b, float lean, float apart = .16f) {
    Body::Seat s;
    s.back = .02f; s.slump = lean; s.apart = apart; s.ahead = -.02f;
    b.sit(s);
}
void shine(const SceneHands& h) {
    Body& b = h.b;
    seated(b, .52f, .30f);
    const float a = std::sin(b.t * 8.5f), cloth = spell(b.t, 5u, 9.0f, .5f, .4f);
    b.lookAt(h.aim, .9f);
    for (int i = 0; i < 2; ++i) {
        // The brush in one hand, or the cloth between both, to and fro over the toe.
        const float s = Body::sign(i), go = i ? a : lerpf(0, -a, cloth);
        b.reach(i, b.within(i, h.aim + Vec3(s * .10f, .05f - .04f * cloth + .02f * go * s, (i ? .08f : .02f) * go), .56f), Vec3(-s * .4f, -.2f, 1), Vec3(-s * .6f, -.8f, 0), b.easy(i));
    }
}
void drawIt(const SceneHands& h) {
    Body& b = h.b;
    // Half of the time the eyes are on whoever is being drawn, off to the side.
    const float up = spell(b.t, b.seed + 4, 3.8f, .42f, .3f);
    seated(b, .10f, .2f);
    b.head(lerpf(0, h.level, up), lerpf(.05f, -.02f, up));
    const Vec3 board = h.aim + Vec3(.10f * std::sin(b.t * 2.3f), .09f * std::sin(b.t * 3.1f + 1), -.05f);
    b.reach(1, b.within(1, lerp(board, board + Vec3(.05f, -.05f, -.08f), up), .57f), Vec3(-.25f, .35f, 1), Vec3(-.7f, -.6f, 0), Vec3(.9f, -.7f, -.1f));
    b.lap(0, .5f, .04f);
}
void chess(const SceneHands& h, bool moves) {
    Body& b = h.b;
    const float k = moves ? h.level : 0, out = std::sin(PI * saturate(k));
    seated(b, .30f + .10f * out, .18f);
    b.head(.10f * std::sin(b.t * .5f), .40f - .05f * out);
    const float top = b.m(std::max(b.fit.table, .5f)) + .03f;
    b.reach(0, Vec3(-.18f, top + .02f, .36f), Vec3(.9f, 0, .3f), Vec3(0, -1, 0), Vec3(-1, -.2f, 0));
    const Vec3 chin = b.at(b.r.head) + rotate(b.rot(b.r.head), Vec3(.045f, -.11f, .12f)), pressed = b.within(1, h.aim + Vec3(0, .05f, 0), .58f);
    b.reach(1, lerp(chin, pressed, out), lerp(Vec3(-.3f, .9f, -.1f), Vec3(-.1f, -.4f, 1), out), lerp(Vec3(-.3f, 0, -1), Vec3(-.2f, -.9f, .2f), out), Vec3(.9f, -1, .2f));
}
void slam(const SceneHands& h) {
    Body& b = h.b;
    // Drawn up over the shoulder, and down on the table so that everything jumps.
    const float k = h.level, up = smoothstep01(k / .45f) * (1 - smoothstep01((k - .5f) / .1f)), down = smoothstep01((k - .5f) / .1f) * (1 - smoothstep01((k - .75f) / .25f));
    seated(b, .16f - .10f * up + .12f * down, .22f);
    b.lookAt(h.aim, .6f, .4f * drift(b.t, b.seed + 7, 4.0f, .8f), .1f);
    const float top = b.m(std::max(b.fit.table, .5f));
    const Vec3 hold(.16f, top + .10f, .34f), high = b.at(b.r.upperarm[1]) + Vec3(.14f, .30f, .10f), hit = b.within(1, Vec3(h.aim.x, top + .05f, h.aim.z), .60f);
    b.reach(1, lerp(lerp(hold, high, up), hit, down), lerp(Vec3(-.3f, .2f, 1), lerp(Vec3(-.1f, 1, -.2f), Vec3(0, -.05f, 1), down), std::max(up, down)), lerp(Vec3(-.8f, .1f, -.3f), Vec3(0, -1, .2f), std::max(up * .5f, down)), Vec3(1, -.6f, -.2f));
    b.reach(0, Vec3(-.14f, top + .06f, .33f), Vec3(.4f, .3f, .8f), Vec3(.3f, .3f, -.9f), b.easy(0));
    for (int i = 0; i < 4; ++i) h.put(SceneThing::Domino, b.palm(0) + Vec3(-.05f + .036f * (float)i, .055f, .03f), Quat::rotX(-1.25f));
}
void palmRead(const SceneHands& h) {
    Body& b = h.b;
    seated(b, .26f, .16f);
    b.head(.05f * std::sin(b.t), .34f);
    const Vec3 c = b.within(1, h.aim, .55f);
    // role 0 holds the hand and follows a line of it; role 1 has given hers.
    if (b.who.role == 0) {
        b.reach(0, c + Vec3(0, -.045f, 0), Vec3(.2f, .05f, 1), Vec3(0, 1, 0), b.easy(0));
        b.reach(1, c + Vec3(.03f * std::sin(b.t * 1.1f), .035f, .03f * std::cos(b.t * .8f) - .05f), Vec3(-.3f, -.5f, .8f), Vec3(-.2f, -.9f, 0), Vec3(.9f, -.5f, 0));
    } else { b.reach(1, c, Vec3(-.1f, 0, 1), Vec3(0, 1, 0), b.easy(1)); b.lap(0); }
}

void skate(const SceneHands& h) {
    Body& b = h.b;
    // Sideways on a board that goes along +z; `level` metres up, or 0 and a foot pushing now and then.
    const float up = b.m(h.level), air = saturate(h.level / .15f), push = air > 0 ? 0 : spell(b.t, b.seed + 2, 4.0f, .3f, .35f), a = b.t * 5.2f;
    const float deck = b.m(.105f) + b.r.ankleHeight;
    const Quat q = Quat::rotY(1.05f - .75f * push) * Quat::rotX(.18f + .12f * air);
    Vec3 f[2] = { Vec3(-.01f, deck, .24f), Vec3(.02f, deck, -.24f) };
    if (push > .01f) f[1] = lerp(f[1], Vec3(.22f, b.r.ankleHeight + .10f * std::max(0.0f, std::sin(a)), .24f * std::cos(a)), push);
    Vec3 p(-.10f - .03f * air, 0, 0);
    p.y = std::min(b.hipsOver(p, q, f[0], f[0] + Vec3(0, 0, -.2f)), b.r.hipHeight + .05f) - .13f + .04f * push - .18f * air;
    b.pelvis(p, q);
    b.leg(0, f[0], 0, 1.0f - .6f * push, normalize(Vec3(.8f, 0, .5f)));
    b.leg(1, f[1], .2f * push, 1.2f - 1.1f * push, normalize(Vec3(.8f, 0, .2f)));
    b.spine(.26f, -.35f);
    b.head(.10f, .02f);
    for (int i = 0; i < 2; ++i) b.reach(i, b.at(b.r.chest) + rotate(q, Vec3(Body::sign(i) * (.42f + .05f * air), -.10f + .20f * air + .04f * std::sin(b.t * 3 + (float)i), .16f)), rotate(q, Vec3(Body::sign(i), .1f, .3f)), Vec3(0, -1, 0), rotate(q, Vec3(Body::sign(i) * .4f, -1, -.4f)));
    lift(b, up);
    h.put(SceneThing::Skateboard, Vec3(0, up, 0), Quat::rotX(-.35f * air * (1 - air)));
}
}

bool poseShow(const SceneHands& h, ScenePose p) {
    switch (p) {
    case ScenePose::Quarrel:    quarrel(h); return true;
    case ScenePose::Sulk:       sulk(h); return true;
    case ScenePose::Hug:        hug(h); return true;
    case ScenePose::Handshake:  shake(h); return true;
    case ScenePose::ArmRound:   armRound(h); return true;
    case ScenePose::Bride:      bride(h); return true;
    case ScenePose::Preach:     preach(h); return true;
    case ScenePose::FilmCamera: film(h); return true;
    case ScenePose::BoomPole:   boom(h); return true;
    case ScenePose::HoldLight:  holdLight(h); return true;
    case ScenePose::Juggle:     juggle(h); return true;
    case ScenePose::Statue:     statue(h); return true;
    case ScenePose::Bubble:     bubble(h); return true;
    case ScenePose::Trick:      trick(h); return true;
    case ScenePose::TurnRope:   turnRope(h); return true;
    case ScenePose::Skip:       hopOver(h, false); return true;
    case ScenePose::Hop:        hopOver(h, true); return true;
    case ScenePose::TopRock:    topRock(h); return true;
    case ScenePose::Cheer:      cheer(h); return true;
    case ScenePose::Throw:      throwing(h); return true;
    case ScenePose::HatOn:      hatOn(h); return true;
    case ScenePose::Startle:    startle(h); return true;
    case ScenePose::Laugh:      laugh(h); return true;
    case ScenePose::Reach:      pickUp(h); return true;
    case ScenePose::Mend:       mend(h); return true;
    case ScenePose::Fish:       fish(h); return true;
    case ScenePose::KneelRing:  kneelRing(h); return true;
    case ScenePose::PhotoLow:   photoLow(h); return true;
    case ScenePose::Windmill: case ScenePose::Freeze: case ScenePose::HeadSpin: spin(h, p); return true;
    case ScenePose::Duck:       duck(h, false); return true;
    case ScenePose::Cower:      duck(h, true); return true;
    case ScenePose::ShineShoes: shine(h); return true;
    case ScenePose::Draw:       drawIt(h); return true;
    case ScenePose::ChessThink: chess(h, false); return true;
    case ScenePose::ChessMove:  chess(h, true); return true;
    case ScenePose::Slam:       slam(h); return true;
    case ScenePose::PalmRead:   palmRead(h); return true;
    case ScenePose::Skate:      skate(h); return true;
    default: return false;
    }
}
}
} // namespace pm
