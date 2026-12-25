// Poses of those who eat, sell, repair and clean. `aim` is where the hand goes, on the
// reference body; `level` how far a stroke has got, where a stroke has to fit something else.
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
void easyBody(Body& b, float lean = .03f) {
    const Body::Stance s = b.idle(.10f);
    b.stand(s);
    b.spine(lean, .05f * drift(b.t, b.seed + 2, 6.0f, 1.2f), -.07f * s.weight);
}
Vec3 toWall(const Vec3& aim) { return Vec3(clampf(aim.x, -.5f, .6f), aim.y, std::max(aim.z, .25f)); }

void eat(const SceneHands& h, bool box) {
    Body& b = h.b;
    easyBody(b, .06f);
    const float bite = spell(b.t, b.seed + 41, 4.4f, .36f, .5f);
    b.head(.45f * drift(b.t, b.seed + 42, 5.0f, .9f) * (1 - bite), lerpf(.06f, .24f, bite) + .03f * std::sin(b.t * 8.0f) * (1 - bite));
    if (!box) {
        // Both hands for a bite, one for the time between.
        const Vec3 low = b.at(b.r.chest) + Vec3(.07f, -.10f, .30f), high = b.mouth() + Vec3(.04f, -.05f, .07f), at = lerp(low, high, bite);
        h.grip(1, at, normalize(Vec3(-.8f, .5f, .15f)));
        h.inHand(h.prop, 1, .15f);
        if (b.seed & 4u) b.reach(0, at + Vec3(-.10f, -.03f, .01f), Vec3(.5f, .5f, .5f), Vec3(.8f, .3f, 0), b.easy(0)); else b.hang(0);
        return;
    }
    const Vec3 c = b.at(b.r.chest) + Vec3(-.05f, -.07f, .29f);
    b.reach(0, c + Vec3(-.02f, -.03f, 0), Vec3(.6f, .1f, .7f), Vec3(0, 1, 0), b.easy(0));
    h.put(SceneThing::FoamBox, c, Quat::rotY(.3f));
    const Vec3 dip = c + Vec3(.09f, .09f, .03f), up = b.mouth() + Vec3(.05f, -.02f, .10f), at = lerp(dip, up, bite);
    b.reach(1, at, normalize(Vec3(-.6f, lerpf(-.5f, .2f, bite), .3f)), Vec3(-.5f, -.5f, -.4f), Vec3(.8f, -.6f, -.1f));
    b.inHand(FolkProp::Fork, 1, .9f);
}

// Behind something at the height of a counter; what is sold goes over it.
void serve(const SceneHands& h) {
    Body& b = h.b;
    plant(b, .13f, .08f, .4f * wander(b.t, b.seed, .12f), .0f, .04f);
    b.spine(.12f + .10f * h.level, .12f * drift(b.t, b.seed + 5, 2.6f, .6f));
    const Vec3 to = toWall(h.aim);
    b.lookAt(lerp(Vec3(.1f, .95f, .6f), Vec3(to.x, 1.6f, 1.2f), h.level), .8f);
    for (int i = 0; i < 2; ++i) {
        const float a = b.t * 2.6f + 2.4f * (float)i;
        const Vec3 busy(Body::sign(i) * (.15f + .05f * std::sin(a)), 1.10f + .03f * std::sin(a * 1.7f), .40f + .05f * std::cos(a));
        const Vec3 over = b.within(1, Vec3(to.x, 1.24f, to.z), .56f);
        b.reach(i, i ? lerp(busy, over, h.level) : busy, Vec3(-Body::sign(i) * .4f, -.2f + .3f * h.level * (float)i, 1), i ? lerp(Vec3(-.3f, -1, 0), Vec3(-1, .2f, 0), h.level) : Vec3(.3f, -1, 0), b.easy(i));
    }
    if (h.level > .15f) h.inHand(h.prop, 1);
}

void grill(const SceneHands& h) {
    Body& b = h.b;
    plant(b, .13f, .06f, .5f * wander(b.t, b.seed, .1f), 0, .04f);
    b.spine(.16f, .10f * std::sin(b.t * .9f));
    const float a = b.t * 3.1f;
    const Vec3 hob = b.within(1, h.aim + Vec3(.10f * std::sin(a), .16f + .04f * std::max(0.0f, std::sin(a * 2)), .06f * std::cos(a * .7f)), .55f);
    b.lookAt(h.aim, .85f);
    b.reach(1, hob, Vec3(-.1f, -.5f, .8f), Vec3(-.8f, -.5f, 0), b.easy(1));
    b.inHand(FolkProp::Spatula, 1, 1.2f);
    b.reach(0, Vec3(-.20f, 1.06f, .34f), Vec3(.3f, -.1f, 1), Vec3(.2f, -1, 0), b.easy(0));
}

// Over a stall: a hand goes down, one comes up, it is turned over before the eyes and put back.
void pick(const SceneHands& h) {
    Body& b = h.b;
    const float u = wrap01(b.t / 5.2f + folk::unit(b.seed, 6)), up = smoothstep01((u - .25f) / .15f) * smoothstep01((.85f - u) / .15f);
    const uint32_t n = (uint32_t)(b.t / 5.2f + folk::unit(b.seed, 6));
    const Vec3 to = toWall(h.aim) + Vec3(.22f * folk::both(b.seed, n), .03f, .06f * folk::both(b.seed, n + 50));
    const float low = saturate((1.05f - to.y) / .6f);
    plant(b, .12f, .16f, .3f, .05f * low * (1 - up), .10f + .22f * low * (1 - up));
    b.spine(.12f + .34f * low * (1 - up), 0);
    const Vec3 eye = b.at(b.r.head) + Vec3(.08f, -.16f, .32f);
    const Vec3 at = lerp(b.within(1, to, .57f), eye, up);
    b.lookAt(lerp(to, at, up), .9f);
    b.reach(1, at, lerp(Vec3(0, -.7f, .8f), Vec3(-.4f, .6f, .4f), up), lerp(Vec3(-.3f, -.8f, 0), Vec3(-.5f, .2f, -.8f), up), b.easy(1));
    if (h.prop != SceneThing::Count && u > .22f && u < .88f) h.put(h.prop, b.palm(1) + Vec3(-.03f, .0f, .02f), Quat::rotY(b.t));
    b.reach(0, Vec3(-.16f, 1.02f, .24f), Vec3(.5f, .1f, .8f), Vec3(.6f, .5f, 0), b.easy(0));
}

void ladle(const SceneHands& h) {
    Body& b = h.b;
    const float u = wrap01(b.t / 3.6f + folk::unit(b.seed, 3)), pour = smoothstep01((u - .35f) / .2f) * smoothstep01((.85f - u) / .15f);
    plant(b, .13f, .05f, .2f * wander(b.t, b.seed, .1f), 0, .03f);
    b.spine(.14f, .20f * pour);
    const Vec3 bowl(-.16f, 1.07f, .40f), pot = b.within(1, h.aim + Vec3(0, .30f, 0), .54f);
    const Vec3 at = lerp(pot, bowl + Vec3(.17f, .24f, .02f), pour);
    b.lookAt(lerp(h.aim, bowl, pour), .85f);
    b.reach(0, bowl + Vec3(0, -.02f, 0), Vec3(.3f, .1f, 1), Vec3(0, 1, 0), b.easy(0));
    h.put(SceneThing::Bowl, bowl, Quat::identity());
    h.grip(1, at, normalize(Vec3(.15f + .4f * pour, 1, -.1f)));
    h.inHand(SceneThing::Ladle, 1);
}

void drill(const SceneHands& h) {
    Body& b = h.b;
    const float on = h.level, jar = .007f * on * std::sin(b.t * 71.0f);
    plant(b, .19f, .14f, .1f * std::sin(b.t * .6f), .07f, .16f);
    b.spine(.30f + jar, 0, jar);
    const Vec3 c(0, b.m(1.0f) + jar, .36f);
    b.lookAt(Vec3(0, 0, .45f), .85f);
    for (int i = 0; i < 2; ++i) b.grip(i, c + Vec3(Body::sign(i) * .20f, 0, 0), Vec3(-Body::sign(i), 0, 0), Vec3(Body::sign(i), -.5f, -.3f));
    h.put(SceneThing::Hammer, c, Quat::rotX(.04f));
}

void shovel(const SceneHands& h) {
    Body& b = h.b;
    const float a = wrap01(b.t / 2.7f + folk::unit(b.seed, 5)), low = smoothstep01(1 - std::fabs(a - .25f) / .25f), high = smoothstep01(1 - std::fabs(a - .62f) / .22f);
    plant(b, .16f, .30f, -.5f * low, .04f + .15f * low, .42f * low, .4f * high);
    b.spine(.52f * low + .05f, .5f * high);
    const Vec3 tip(.5f * high, .05f + .55f * high + .10f * (1 - low), .92f - .25f * high), back(.10f - .2f * high, .85f + .26f * high + .06f * (1 - low), .16f);
    const Vec3 axis = normalize(back - tip);
    h.grip(0, back - axis * .04f, axis);
    h.grip(1, back - axis * .46f, axis);
    b.lookAt(tip, .7f);
    h.put(SceneThing::Shovel, back - axis * .52f, folk::upAlong(axis));
}

void squeegee(const SceneHands& h) {
    Body& b = h.b;
    const float up = saturate((h.aim.y - 1.1f) / .9f);
    plant(b, .13f, .12f, .5f * signf(h.aim.x) * saturate(std::fabs(h.aim.x) * 3), .10f * (1 - up), .10f * (1 - up));
    b.spine(.16f * (1 - up), .15f * h.aim.x);
    const Vec3 at = b.within(1, h.aim - Vec3(0, .13f, .06f), .58f);
    b.lookAt(h.aim, .8f);
    b.reach(1, at, Vec3(-.05f, .75f, .65f), Vec3(-.1f, -.6f, .8f), Vec3(.8f, -.6f, -.3f));
    h.put(h.prop == SceneThing::Count ? SceneThing::Squeegee : h.prop, b.palm(1), Quat::rotZ(.25f * std::sin(b.t * 2.0f)));
    if (h.level > .5f) { b.reach(0, b.at(b.r.upperarm[0]) + Vec3(-.05f, -.18f, .42f), Vec3(.2f, .3f, 1), Vec3(0, -.4f, 1), b.easy(0)); }
    else b.hang(0);
}
void longPole(const SceneHands& h, SceneThing what, float below) {
    Body& b = h.b;
    plant(b, .14f, .24f, .2f * std::sin(b.t * .7f), .02f, -.02f);
    b.spine(-.04f, .1f * h.aim.x);
    // From the hands to where it has to be; held where the arms are easy.
    const Vec3 base(.10f, clampf(h.aim.y * .34f + .62f, .95f, 1.45f), .30f), axis = normalizeSafe(h.aim - base, Vec3(0, 1, .2f));
    h.grip(1, base, axis);
    h.grip(0, base + axis * .30f, axis);
    b.lookAt(h.aim, .8f);
    h.put(what, base + axis * b.m(below), folk::upAlong(axis));
}

void onLadder(const SceneHands& h) {
    Body& b = h.b;
    // The feet on two rungs, the shins against the next one.
    const Vec3 l(-.10f, b.r.ankleHeight, .03f), r(.10f, b.r.ankleHeight + .28f, .05f);
    const Quat q = Quat::rotX(.05f);
    Vec3 hip(-.03f, 0, -.10f);
    hip.y = b.hipsOver(hip, q, l, l + Vec3(.2f, 0, 0));
    b.pelvis(hip, q);
    b.leg(0, l, 0, -.1f, Vec3(0, .1f, 1)); b.leg(1, r, 0, .1f, Vec3(.2f, .1f, 1));
    b.spine(.04f, .1f * h.aim.x);
    const float turn = .03f * std::sin(b.t * 4.0f);
    b.lookAt(h.aim, .85f);
    b.reach(1, b.within(1, h.aim + Vec3(turn, 0, -.04f), .57f), Vec3(-.1f, .9f, .4f), Vec3(-.7f, 0, .6f), Vec3(.9f, -.5f, 0));
    b.reach(0, Vec3(-.20f, 1.12f, .28f), Vec3(.2f, .4f, .9f), Vec3(.5f, -.5f, .5f), b.easy(0));
}

void paste(const SceneHands& h) {
    Body& b = h.b;
    const float u = b.t * 2.7f, up = .5f + .5f * std::sin(u);
    plant(b, .15f, .18f, .4f * std::sin(b.t * .6f), .02f, .02f);
    b.spine(.06f, .16f * std::sin(b.t * .9f));
    const Vec3 to = h.aim + Vec3(.20f * std::sin(b.t * .9f), lerpf(-.38f, .38f, up), -.02f), base(.12f, 1.02f + .16f * up, .24f);
    const Vec3 axis = normalizeSafe(to - base, Vec3(0, 1, .4f));
    h.grip(1, base, axis);
    h.grip(0, base + axis * .28f, axis);
    b.lookAt(to, .7f);
    h.put(SceneThing::PasteBrush, to - axis * b.m(.56f), folk::upAlong(axis));
}

void paint(const SceneHands& h) {
    Body& b = h.b;
    const float a = b.t * 3.0f, low = saturate((1.0f - h.aim.y) / .7f);
    plant(b, .15f, .16f, .2f, .12f * low, .16f + .25f * low);
    b.spine(.14f + .25f * low, 0);
    const Vec3 to = h.aim + Vec3(0, .11f * std::sin(a), 0), at = b.within(1, to - Vec3(-.02f, .02f, .12f), .57f);
    b.lookAt(to, .85f);
    b.reach(1, at, Vec3(-.15f, .15f * std::cos(a), 1), Vec3(-.8f, -.3f, 0), b.easy(1));
    h.put(SceneThing::PaintBrush, b.palm(1), folk::upAlong(normalize(Vec3(-.1f, .35f * std::cos(a), 1))));
    b.reach(0, Vec3(-.22f, .88f, .24f), Vec3(.3f, -.5f, .7f), Vec3(.8f, 0, 0), b.easy(0));
    h.put(SceneThing::PaintPot, b.palm(0) - Vec3(0, .24f, 0), Quat::identity());
}

void hosing(const SceneHands& h) {
    Body& b = h.b;
    const Vec3 at(.16f, 1.02f, .34f), d = normalizeSafe(h.aim - at, Vec3(0, -.3f, 1));
    plant(b, .13f, .20f, .3f * wander(b.t, b.seed, .15f), .01f, .02f, .3f * d.x);
    b.spine(.05f, .3f * d.x);
    h.grip(1, at, d);
    b.lookAt(h.aim, .8f);
    if (b.seed & 1u) b.hip(0); else b.grip(0, at - d * .20f + Vec3(-.04f, -.04f, 0), d, b.easy(0));
}

void ticket(const SceneHands& h) {
    Body& b = h.b;
    easyBody(b, .06f);
    const float look = spell(b.t, b.seed + 31, 6.5f, .3f, .5f), w = std::sin(b.t * 13.0f);
    const Vec3 c = b.at(b.r.chest) + Vec3(-.03f, -.09f, .30f);
    b.head(.25f * look, lerpf(.42f, .12f, look));
    const Quat q = Quat::rotX(-.9f);
    b.reach(0, c + Vec3(-.03f, -.04f, 0), Vec3(.5f, .3f, .7f), Vec3(.3f, 1, 0), b.easy(0));
    h.put(SceneThing::TicketPad, c, q);
    b.reach(1, c + Vec3(.05f + .010f * w * (1 - look), .05f, -.03f + .02f * std::sin(b.t * .8f)), Vec3(-.7f, -.4f, .5f), Vec3(-.3f, -1, 0), b.easy(1));
}

void browse(const SceneHands& h) {
    Body& b = h.b;
    easyBody(b, .05f);
    const Vec3 c = b.at(b.r.chest) + Vec3(0, -.12f, .31f);
    const Quat q = Quat::rotX(-.85f);
    const float page = spell(b.t, b.seed + 51, 7.0f, .13f, .3f);
    b.head(.10f * std::sin(b.t * .9f), .42f);
    b.reach(0, c + Vec3(-.10f, -.03f, -.01f), Vec3(.5f, .3f, .8f), Vec3(.2f, 1, 0), b.easy(0));
    b.reach(1, c + lerp(Vec3(.10f, -.03f, -.01f), Vec3(-.04f, .07f, -.02f), page), Vec3(-.5f, .3f, .8f), lerp(Vec3(-.2f, 1, 0), Vec3(-.4f, -.8f, 0), page), b.easy(1));
    b.item(FolkProp::Book, c, q, 0);
}

void tryGlasses(const SceneHands& h) {
    Body& b = h.b;
    easyBody(b, .05f);
    // Left cheek, right cheek, chin up: the mirror is the size of a hand.
    b.head(.40f * std::sin(b.t * 1.1f), .02f - .10f * std::sin(b.t * .7f));
    const Quat hq = b.rot(b.r.head);
    h.put(SceneThing::Glasses, b.at(b.r.head) + rotate(hq, Vec3(0, .075f, .112f)), hq);
    const float touch = spell(b.t, b.seed + 61, 5.0f, .55f, .4f);
    b.reach(1, lerp(b.at(b.r.upperarm[1]) + Vec3(.10f, -.52f, .1f), b.at(b.r.head) + rotate(hq, Vec3(.10f, .05f, .10f)), touch), lerp(Vec3(0, -1, .1f), Vec3(-.4f, 1, 0), touch), lerp(Vec3(-1, 0, 0), Vec3(-.8f, 0, -.4f), touch), Vec3(.9f, -.8f, .1f));
    b.hip(0);
}

// One eye at a glass at `aim`, a hand on the tube.
void lookUp(const SceneHands& h) {
    Body& b = h.b;
    const float low = clampf(1.72f - h.aim.y, 0, .8f);
    plant(b, .13f, .26f, 0, .12f * low, .30f * low);
    b.spine(.62f * low, 0);
    b.head(.02f * std::sin(b.t * .8f), -.15f);
    b.reach(1, h.aim + Vec3(.10f, .08f, .10f), Vec3(-.4f, .5f, .8f), Vec3(-.8f, 0, .2f), b.easy(1));
    b.reach(0, b.at(b.r.thigh[0]) + Vec3(-.03f, -.16f, .10f), Vec3(.2f, -.5f, .8f), Vec3(.1f, -1, -.4f), Vec3(-1, 0, -.5f));
}

void warmHands(const SceneHands& h) {
    Body& b = h.b;
    easyBody(b, .10f);
    b.head(.3f * drift(b.t, b.seed + 11, 4.0f, .8f), .12f);
    const float rub = spell(b.t, b.seed + 12, 6.0f, .4f, .4f), a = std::sin(b.t * 10.0f) * .025f;
    for (int i = 0; i < 2; ++i) {
        const float s = Body::sign(i);
        const Vec3 out = b.within(i, h.aim + Vec3(s * .12f, .17f, -.08f), .50f), in = b.at(b.r.chest) + Vec3(s * .022f, -.05f + s * a, .26f);
        b.reach(i, lerp(out, in, rub), lerp(Vec3(-s * .2f, .2f, 1), Vec3(-s * .1f, .9f, .4f), rub), lerp(Vec3(0, -1, .2f), Vec3(-s, 0, 0), rub), b.easy(i));
    }
}
void stamp(const SceneHands& h) {
    Body& b = h.b;
    // From foot to foot, faster than anybody who is warm.
    const float a = b.t * 4.6f + 5.0f * folk::unit(b.seed, 1), w = std::sin(a);
    plant(b, .09f, .02f, .8f * w, .015f, .02f);
    b.spine(.08f, .05f * w, 0, .10f);
    b.head(.35f * drift(b.t, b.seed + 21, 4.0f, .8f), .08f);
    const float rub = std::sin(b.t * 11.0f) * .025f;
    for (int i = 0; i < 2; ++i) { const float s = Body::sign(i); b.reach(i, b.mouth() + Vec3(s * .022f, -.14f + s * rub, .10f), Vec3(-s * .1f, 1, .3f), Vec3(-s, 0, 0), Vec3(s * .8f, -1, 0)); }
    (void)h;
}

void smoke(const SceneHands& h) {
    Body& b = h.b;
    const float draw = spell(b.t, b.seed + 71, 7.5f, .22f, .55f);
    easyBody(b, -.01f);
    b.head(.4f * drift(b.t, b.seed + 72, 4.5f, .8f) * (1 - draw), .02f - .10f * spell(b.t - 1.9f, b.seed + 71, 7.5f, .16f, .4f));
    const Vec3 lip = b.mouth() + rotate(b.rot(b.r.head), Vec3(.025f, -.03f, .055f)), rest = b.at(b.r.chest) + Vec3(.22f, -.16f, .24f);
    b.reach(1, lerp(rest, lip, draw), lerp(Vec3(-.2f, .8f, .5f), Vec3(-.45f, .85f, .1f), draw), lerp(Vec3(-.9f, 0, -.3f), Vec3(-.3f, .1f, -1), draw), Vec3(.8f, -1, -.1f));
    h.inHand(SceneThing::Cigarette, 1, 1.2f, Vec3(0, 0, -.01f));
    if (b.seed & 2u) b.pocket(0); else b.reach(0, b.at(b.r.chest) + Vec3(.10f, -.20f, .20f), Vec3(1, .1f, .2f), Vec3(0, -.2f, -1), Vec3(-.7f, -1, 0));
}

void knock(const SceneHands& h) {
    Body& b = h.b;
    easyBody(b, .02f);
    const float a = wrap01(b.t / 3.4f + folk::unit(b.seed, 9)), rap = a < .3f ? std::max(0.0f, std::sin(a / .3f * TWO_PI * 3)) : 0.0f, up = smoothstep01(a / .05f) * smoothstep01((.42f - a) / .1f);
    const Vec3 at = b.within(1, h.aim - Vec3(0, 0, .03f + .07f * rap), .55f);
    b.reach(1, lerp(b.at(b.r.upperarm[1]) + Vec3(.10f, -.52f, .10f), at, up), lerp(Vec3(0, -1, .1f), Vec3(-.2f, .8f, .5f), up), lerp(Vec3(-1, 0, 0), Vec3(-.9f, 0, .1f), up), Vec3(.8f, -.8f, -.1f));
    b.head(.35f * (1 - up) * drift(b.t, b.seed + 10, 3.0f, .7f), -.04f);
    if (h.prop != SceneThing::Count) { b.reach(0, b.at(b.r.chest) + Vec3(-.12f, -.24f, .26f), Vec3(.8f, .1f, .5f), Vec3(.2f, 1, 0), b.easy(0)); h.put(h.prop, b.palm(0) + Vec3(.10f, .17f, .06f), Quat::rotY(.2f)); }
    else b.hang(0);
}

// On a board somebody else holds.
void sign(const SceneHands& h) {
    Body& b = h.b;
    easyBody(b, .16f);
    b.lookAt(h.aim, .95f);
    b.reach(1, b.within(1, h.aim + Vec3(.012f * std::sin(b.t * 12.0f) + .03f * std::sin(b.t), .04f, -.02f), .55f), Vec3(-.4f, -.3f, 1), Vec3(-.4f, -1, 0), b.easy(1));
    b.reach(0, b.within(0, h.aim + Vec3(-.14f, -.03f, -.02f), .55f), Vec3(.3f, .1f, 1), Vec3(.2f, 1, 0), b.easy(0));
}
}

bool poseSpot(const SceneHands& h, ScenePose p) {
    switch (p) {
    case ScenePose::Eat:          eat(h, false); return true;
    case ScenePose::EatBox:       eat(h, true); return true;
    case ScenePose::Serve:        serve(h); return true;
    case ScenePose::Grill:        grill(h); return true;
    case ScenePose::Pick:         pick(h); return true;
    case ScenePose::Ladle:        ladle(h); return true;
    case ScenePose::Drill:        drill(h); return true;
    case ScenePose::Shovel:       shovel(h); return true;
    case ScenePose::Squeegee:     squeegee(h); return true;
    case ScenePose::PoleSqueegee: longPole(h, SceneThing::PoleSqueegee, .75f); return true;
    case ScenePose::HookShutter:  longPole(h, SceneThing::ShutterPole, .45f); return true;
    case ScenePose::OnLadder:     onLadder(h); return true;
    case ScenePose::HoldLadder:
        plant(h.b, .13f, .22f, 0, 0, .04f);
        h.b.spine(.05f);
        h.b.lookAt(h.aim, .9f);
        for (int i = 0; i < 2; ++i) h.grip(i, Vec3(Body::sign(i) * .25f, 1.22f + .1f * (float)i, .34f), Vec3(-.05f * Body::sign(i), 1, -.2f));
        return true;
    case ScenePose::Paste:        paste(h); return true;
    case ScenePose::Paint:        paint(h); return true;
    case ScenePose::Hosing:       hosing(h); return true;
    case ScenePose::Ticket:       ticket(h); return true;
    case ScenePose::Stamp:        stamp(h); return true;
    case ScenePose::Browse:       browse(h); return true;
    case ScenePose::TryGlasses:   tryGlasses(h); return true;
    case ScenePose::LookUp:       lookUp(h); return true;
    case ScenePose::WarmHands:    warmHands(h); return true;
    case ScenePose::Smoke:        smoke(h); return true;
    case ScenePose::Knock:        knock(h); return true;
    case ScenePose::Sign:         sign(h); return true;
    default: return false;
    }
}
}
} // namespace pm
