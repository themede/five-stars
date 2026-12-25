// Bodies for the seasons: a skater leaning into a bend, a shovelful of snow over the
// shoulder, both fists on a dragon's pole. Legs that stand or walk are the folk's and the
// events' own; what is held is laid over them.
#include "CityEventsStage.h"
#include "NySeasonsLife.h"
#include <algorithm>
#include <cmath>

namespace pm {
using folk::Body;
namespace {
using P = SeasonPose;
using T = SeasonThing;

struct Doing {
    Body& b;
    const SeasonPerson& p;
    std::vector<EventPiece>& events;
    std::vector<SeasonPieceAt>& held;
    float s;                                                 // a reference length in metres

    void put(T w, const Vec3& at, const Quat& q) const { if (w != T::Count) held.push_back({ w, matFromQuatPos(q, at * s) }); }
    void ball(const Vec3& at, EventThing w, float size) const {
        Mat4 m = matFromQuatPos(Quat::identity(), at * s);
        for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) m.m[i][j] *= size;
        events.push_back({ w, m });
    }
    // In the fist of a side: y of the model along `up`, z towards `way`.
    void fist(T w, int side, const Vec3& way, const Vec3& up) const {
        const Vec3 y = normalizeSafe(up, Vec3(0, 1, 0)), x = normalizeSafe(cross(y, way), Vec3(1, 0, 0));
        put(w, b.palm(side), quatFromBasis(x, y, cross(x, y)));
    }
    // A long tool: both hands on its shaft, `top` where its end is and `foot` where it meets the ground.
    void tool(T w, const Vec3& top, const Vec3& foot, float lower, const Vec3& face) const {
        const Vec3 axis = normalize(top - foot);
        b.grip(1, top - axis * .03f, axis, b.easy(1) + Vec3(.3f, .5f, 0));
        b.grip(0, top - axis * lower, axis, b.easy(0));
        const Vec3 x = normalizeSafe(cross(axis, face), Vec3(1, 0, 0));
        put(w, top, quatFromBasis(x, axis, cross(x, axis)));
    }
    float swing(float hz, uint32_t salt) const { return std::sin(TWO_PI * (b.t * hz + folk::unit(b.seed, salt))); }
};

void feet(Body& b, float wide, float stagger, float weight, float drop, float tilt, float turn = 0.0f) {
    Body::Stance s;
    s.wide = wide; s.stagger = stagger; s.weight = weight; s.drop = drop; s.tilt = tilt; s.turn = turn;
    b.stand(s);
}

// ---- arms over any legs ---------------------------------------------------------------------------------
void rightHand(const Doing& d, const Vec3& at, const Vec3& way, const Vec3& up) {
    d.b.reach(1, d.b.within(1, at), way, Vec3(-1, 0, 0), d.b.easy(1));
    d.fist(d.p.hand, 1, way, up);
}
void leftHand(const Doing& d, const Vec3& at, const Vec3& way, const Vec3& up) {
    d.b.reach(0, d.b.within(0, at), way, Vec3(1, 0, 0), d.b.easy(0));
    d.fist(d.p.other, 0, way, up);
}
void arms(const Doing& d) {
    Body&      b = d.b;
    const Vec3 c = b.at(b.r.chest), sh = b.at(b.r.upperarm[1]), sl = b.at(b.r.upperarm[0]), fwd(0, 0, 1), up(0, 1, 0);
    switch (d.p.pose) {
    case P::Hold: {
        // A cup, a leaflet, an ice: to the mouth now and then if it is one of those.
        const bool sips = d.p.hand == T::Mug || d.p.hand == T::Cup || d.p.hand == T::Lemonade || d.p.hand == T::IceCream || d.p.hand == T::Corn;
        const float k = sips ? folk::spell(b.t, b.seed + 21, 8.0f, .22f, .6f) : 0.0f;
        const Vec3 rest = c + Vec3(.15f, -.12f, .30f), at = lerp(rest, b.mouth() + Vec3(.03f, -.05f, .05f), k);
        rightHand(d, at, Vec3(-.25f, .1f, 1), up + fwd * (k * (d.p.hand == T::IceCream ? -.2f : -.5f)));
        if (d.p.other != T::Count) leftHand(d, sl + Vec3(-.10f, -.50f, .04f), Vec3(0, -.2f, 1), up);
        break;
    }
    case P::HoldBoth: {                                      // in both arms before the chest
        const Vec3 at = c + Vec3(0, -.16f, .20f);
        for (int i = 0; i < 2; ++i) {
            const float e = Body::sign(i);
            b.reach(i, at + Vec3(e * .17f, -.06f, .10f), Vec3(-e * .4f, .1f, 1), Vec3(-e, .4f, 0), b.easy(i));
        }
        d.put(d.p.hand, at, Quat::identity());
        break;
    }
    case P::HoldLow:                                         // hanging from the hand
        rightHand(d, sh + Vec3(.12f, -.54f, .05f), Vec3(0, -1, .15f), up);
        if (d.p.other != T::Count) leftHand(d, sl + Vec3(-.12f, -.54f, .05f), Vec3(0, -1, .15f), up);
        break;
    case P::HoldUp: {
        const Vec3 at = sh + Vec3(.06f + .02f * d.swing(.4f, 3), .16f, .34f);
        rightHand(d, at, Vec3(0, .5f, 1), up + fwd * .15f);
        break;
    }
    case P::WaveUp: {                                        // a flag, a sparkler, a foam hand: over the head, from side to side
        const float a = d.swing(.9f, 4), j = std::max(0.0f, d.swing(1.6f, 5));
        rightHand(d, sh + Vec3(.10f + .13f * a, .40f + .03f * j, .16f), Vec3(.2f * a, 1, .2f), up + Vec3(.45f * a, 0, .1f));
        if (d.p.other != T::Count) leftHand(d, c + Vec3(-.16f, -.10f, .28f), Vec3(.2f, .2f, 1), up);
        b.head(.25f * a, -.10f);
        break;
    }
    case P::Shoulder: {                                      // a fir or a coil on the right shoulder
        if (d.p.hand == T::LightCoil) {
            d.put(d.p.hand, sh + Vec3(.03f, .06f, 0), Quat::rotY(HALF_PI));
            b.reach(1, sh + Vec3(.10f, -.20f, .24f), Vec3(-.2f, .6f, .5f), Vec3(-1, 0, 0), b.easy(1));
            break;
        }
        const Vec3 at = sh + Vec3(-.01f, .16f, .10f);
        b.reach(1, at + Vec3(.05f, -.08f, .26f), Vec3(-.4f, .8f, .2f), Vec3(-.2f, .6f, -.5f), Vec3(1, -.6f, .2f));
        d.put(d.p.hand, at, Quat::rotX(-.10f));
        break;
    }
    case P::Sing: {
        const float open = .5f + .5f * d.swing(.45f, 6);
        for (int i = 0; i < 2; ++i) {
            const float e = Body::sign(i);
            b.reach(i, c + Vec3(e * .15f, -.10f, .30f), Vec3(-e * .3f, .35f, 1), Vec3(-e * .6f, .7f, 0), b.easy(i));
        }
        d.put(d.p.hand, c + Vec3(0, -.06f, .33f), Quat::rotX(-.25f));
        b.head(.10f * d.swing(.12f, 7), -.04f - .10f * open, .05f * d.swing(.3f, 8));
        break;
    }
    case P::Conduct: {
        const float a = TWO_PI * b.t * .72f;
        for (int i = 0; i < 2; ++i) {
            const float e = Body::sign(i);
            b.reach(i, c + Vec3(e * (.24f + .10f * std::sin(a)), .04f + .13f * std::cos(2 * a), .38f), Vec3(-e * .2f, .3f, 1), Vec3(-e * .3f, -1, 0),
                    b.easy(i));
        }
        b.head(.3f * folk::drift(b.t, b.seed + 9, 2.4f, .6f), -.08f);
        break;
    }
    case P::Blow: {
        const float on = folk::spell(b.t, b.seed + 31, 4.6f, .45f, .25f);
        const Vec3  at = lerp(c + Vec3(.16f, -.06f, .28f), b.mouth() + Vec3(.0f, -.02f, .06f), on);
        b.reach(1, at + Vec3(0, -.02f, .02f), Vec3(-.5f, .4f, .6f), Vec3(-1, 0, 0), Vec3(1, -.4f, .2f));
        d.put(d.p.hand, lerp(at, b.mouth() + Vec3(0, 0, .01f), on), Quat::rotX(-.25f * on));
        b.head(0, -.12f * on);
        break;
    }
    case P::Drum: {                                          // on a great drum before the knees
        for (int i = 0; i < 2; ++i) {
            const float e = Body::sign(i), k = std::max(0.0f, std::sin(TWO_PI * (b.t * 2.4f + .5f * (float)i))), big = .5f + .5f * d.swing(.6f, 11);
            const Vec3 hand = b.at(b.r.pelvis) + Vec3(e * .16f, .28f + (.20f + .20f * big) * k, .30f),
                       tip = b.at(b.r.pelvis) + Vec3(e * .05f, .30f + .34f * k, .62f);
            b.reach(i, hand, normalize(tip - hand), Vec3(-e * .3f, -1, 0), b.easy(i));
            b.item(FolkProp::Stick, hand, folk::upAlong(normalize(tip - hand)), 0);
        }
        b.head(.1f * d.swing(.3f, 12), .14f);
        break;
    }
    case P::Cymbals: {
        const float k = std::pow(std::max(0.0f, d.swing(1.2f, 0) * .5f + .5f), 3.0f);
        for (int i = 0; i < 2; ++i) {
            const float e = Body::sign(i);
            const Vec3  at = c + Vec3(e * (.045f + .20f * (1 - k)), .02f + .06f * (1 - k), .34f);
            b.reach(i, at + Vec3(e * .03f, 0, 0), Vec3(0, .4f, 1), Vec3(-e, 0, 0), b.easy(i) + Vec3(e * .5f, .4f, 0));
            d.put(T::Cymbal, at, Quat::rotY(-e * HALF_PI));
        }
        break;
    }
    case P::Pole: {                                          // aim: where the pole's upper end is
        const Vec3 tip = b.m(d.p.aim), base(tip.x * .25f, 1.02f, .26f + tip.z * .2f), axis = normalizeSafe(tip - base, up),
                   hold = tip - axis * b.m(.98f);
        b.grip(1, b.within(1, hold), axis, b.easy(1) + Vec3(.4f, .3f, 0));
        b.grip(0, b.within(0, hold - axis * .38f), axis, b.easy(0));
        d.put(d.p.hand, tip - axis * b.m(.98f), folk::upAlong(axis));
        b.lookAt(tip, .4f);
        break;
    }
    case P::LionHead: {
        const float shake = .10f * d.swing(1.1f, 13), nod = .10f * d.swing(.8f, 14);
        const Vec3  at = b.at(b.r.head) + Vec3(shake, .10f + nod, .12f);
        for (int i = 0; i < 2; ++i) {
            const float e = Body::sign(i);
            b.reach(i, at + Vec3(e * .27f, -.05f, .16f), Vec3(-e * .2f, .8f, .4f), Vec3(-e, 0, 0), Vec3(e, -.4f, 0));
        }
        d.put(T::LionHead, at - Vec3(0, .04f, 0), Quat::rotY(.35f * d.swing(.5f, 15)) * Quat::rotX(-.2f + 1.2f * nod));
        d.put(T::LionCloth, c + Vec3(0, .10f, -.02f), Quat::rotX(.06f));
        break;
    }
    case P::Point: {
        const float on = folk::spell(b.t, b.seed + 41, 6.0f, .5f, .5f);
        const Vec3  dir = normalizeSafe(b.m(d.p.aim) - sh, Vec3(0, .1f, 1));
        b.reach(1, lerp(sh + Vec3(.08f, -.54f, .06f), sh + dir * .56f, on), lerp(Vec3(0, -1, .2f), dir, on), Vec3(-.3f, -1, 0), b.easy(1));
        b.lookAt(b.m(d.p.aim), .8f);
        break;
    }
    case P::Toast: {
        const float on = folk::spell(b.t, b.seed + 42, 7.0f, .35f, .4f);
        rightHand(d, lerp(c + Vec3(.16f, -.10f, .30f), sh + Vec3(-.02f, .22f, .40f), on), Vec3(-.1f, .3f, 1), up);
        break;
    }
    case P::Ring: {
        const float a = d.swing(2.2f, 16);
        rightHand(d, c + Vec3(.24f + .04f * a, .02f, .34f), Vec3(0, .2f, 1), up + Vec3(.5f * a, 0, .1f));
        break;
    }
    case P::KiteString: {                                    // aim: the kite
        const Vec3 dir = normalizeSafe(b.m(d.p.aim) - c, up), at = c + dir * .30f + Vec3(0, -.05f + .04f * d.swing(.5f, 17), .10f);
        for (int i = 0; i < 2; ++i) b.reach(i, at + Vec3(Body::sign(i) * .09f, -.02f, -.02f), dir, Vec3(0, -1, 0), b.easy(i));
        d.put(T::KiteReel, at - Vec3(0, 0, .03f), Quat::identity());
        b.lookAt(b.at(b.r.head) + dir * 3.0f, .9f);
        break;
    }
    case P::Umbrella: {
        const Vec3 at = c + Vec3(.17f, -.06f, .24f);
        b.reach(1, at, Vec3(-.2f, .5f, 1), Vec3(-1, 0, 0), b.easy(1));
        b.inHand(FolkProp::Umbrella, 1);
        break;
    }
    case P::PushCart:
        for (int i = 0; i < 2; ++i) {
            const float e = Body::sign(i);
            b.reach(i, Vec3(e * .19f, .99f, .40f), Vec3(-e * .1f, 0, 1), Vec3(0, -1, .1f), b.easy(i));
        }
        break;
    case P::Knock: {
        const float k = folk::spell(b.t, b.seed + 43, 5.0f, .3f, .2f), a = std::max(0.0f, std::sin(b.t * 14.0f)) * k;
        b.reach(1, sh + Vec3(-.04f, .02f, .34f + .08f * a), Vec3(-.1f, .8f, .5f), Vec3(0, 0, 1), b.easy(1));
        leftHand(d, sl + Vec3(-.12f, -.52f, .10f), Vec3(0, -1, .2f), up);
        break;
    }
    case P::Squirt: {
        const Vec3 dir = normalizeSafe(b.m(d.p.aim) - c, fwd), at = c + Vec3(.05f, .06f, .05f) + dir * .38f;
        b.reach(1, at, dir, Vec3(-1, 0, 0), b.easy(1));
        b.reach(0, at + dir * .14f + Vec3(-.05f, -.02f, 0), dir + Vec3(.6f, 0, 0), Vec3(0, 1, 0), b.easy(0));
        d.fist(T::WaterGun, 1, dir, up);
        break;
    }
    case P::Paint: {                                         // a board ahead at breast height
        const Vec3 at = c + Vec3(.10f + .10f * d.swing(.31f, 18), .02f + .09f * d.swing(.23f, 19), .50f);
        rightHand(d, at, Vec3(-.2f, .3f, 1), up * .6f + fwd);
        b.reach(0, c + Vec3(-.20f, -.18f, .28f), Vec3(.3f, .1f, 1), Vec3(0, 1, 0), b.easy(0));
        b.lookAt(at, .8f);
        break;
    }
    default: break;
    }
}

// ---- on the ice --------------------------------------------------------------------------------------------
void skating(const Doing& d) {
    Body&       b = d.b;
    const bool  back = d.p.pose == P::SkateBack, learn = d.p.pose == P::Learn, spin = d.p.pose == P::Spin;
    const float speed = d.p.body.speed, go = saturate(speed / 3.0f), stride = learn ? 1.2f : 3.6f + .5f * speed;
    const float ph = wrap01(d.p.body.travel / stride + folk::unit(b.seed, 1));
    const Quat  q = Quat::rotZ(-d.p.lean * .55f) * Quat::rotX(spin ? 0.0f : learn ? .32f : back ? .05f : .10f + .26f * go);
    // One leg glides while the other pushes out and behind, and comes back under.
    const int   push = ph < .5f ? 0 : 1;
    const float v = wrap01(ph * 2.0f), out_ = std::sin(PI * std::min(v * 1.25f, 1.0f)) * go * (learn ? .35f : 1.0f),
                lift = v > .55f ? .10f * std::sin(PI * std::min((v - .55f) / .45f, 1.0f)) * go : 0.0f;
    Vec3  a[2];
    float pitch[2] = { 0, 0 }, yaw[2] = { 0, 0 };
    for (int i = 0; i < 2; ++i) {
        const float e = Body::sign(i);
        a[i] = Vec3(e * .07f, b.r.ankleHeight, .04f);
        if (i == push && !spin) {
            a[i] += Vec3(e * .36f * out_, lift, (back ? .25f : -.34f) * out_);
            yaw[i] = e * .75f * out_;
            pitch[i] = .35f * out_ * (lift > 0 ? 1.0f : .3f);
        }
    }
    if (spin) { a[1] = Vec3(.03f, b.r.ankleHeight + .20f, .10f); pitch[1] = .9f; }
    const float over = (push ? -1.0f : 1.0f) * .075f * go * (spin ? 0.0f : 1.0f);
    Vec3        h(over + d.p.lean * .10f, 0, spin ? 0.0f : -.03f - .07f * go);
    const int   stands = push ? 0 : 1;
    h.y = std::min(b.r.hipHeight - (spin ? .01f : learn ? .10f : .05f + .07f * go), b.hipsOver(h, q, a[stands], a[stands], .985f));
    b.pelvis(h, q);
    for (int i = 0; i < 2; ++i) b.leg(i, a[i], pitch[i], yaw[i], Vec3(Body::sign(i) * (i == push ? .25f : .05f), .2f, 1));
    b.spine(spin ? 0.0f : learn ? .22f : .10f + .14f * go, back ? .35f : .06f * std::sin(TWO_PI * ph), -d.p.lean * .2f);
    b.head(back ? .8f : .15f * folk::drift(b.t, b.seed + 5, 3.5f, .8f) + d.p.lean * .4f, learn ? .25f : -.05f);
    const Vec3 c = b.at(b.r.chest);
    if (d.p.hand != T::Count || d.p.other != T::Count) {     // a lantern, a flag, somebody's hand
        rightHand(d, c + Vec3(.26f, -.10f, .28f), Vec3(0, .2f, 1), Vec3(0, 1, 0));
        b.hang(0, .02f, .22f, .4f);
        return;
    }
    const int habit = learn ? 3 : spin ? 4 : (int)(folk::mix(b.seed, 6) % 3u);
    for (int i = 0; i < 2; ++i) {
        const float e = Body::sign(i), sw = std::sin(TWO_PI * ph) * e;
        const Vec3  s_ = b.at(b.r.upperarm[i]);
        switch (habit) {
        case 0:
            b.reach(i, b.at(b.r.pelvis) + Vec3(e * .05f, .12f + .02f * e, -.17f), Vec3(-e, -.3f, 0), Vec3(0, 0, -1), Vec3(e * .8f, -.2f, -1));
            break; // both behind the back
        case 1:
            b.reach(i, s_ + Vec3(e * (.20f + .08f * go), -.38f + .06f * go, .10f + .26f * sw * go), Vec3(e * .3f, -.5f, 1), Vec3(-e, 0, 0),
                    b.easy(i));
            break; // swinging
        case 3: b.reach(i, c + Vec3(e * .16f, -.34f, .34f), Vec3(-e * .1f, 0, 1), Vec3(0, -1, 0), b.easy(i)); break; // on a bar before them
        case 4: b.reach(i, c + Vec3(e * .10f, -.02f, .20f), Vec3(-e, .3f, .2f), Vec3(0, 0, -1), Vec3(e, -.3f, .4f)); break; // drawn in
        default:
            b.reach(i, s_ + Vec3(e * .44f, -.20f + .05f * d.swing(.5f, 20 + (uint32_t)i), .10f), Vec3(e, -.1f, .3f), Vec3(0, -1, 0),
                    Vec3(e * .3f, -1, -.3f));
            break; // held wide
        }
    }
}
void onTheIce(const Doing& d) {                              // sat down hard; k: getting up again
    Body& b = d.b;
    const float up = smoothstep01((d.p.k - .7f) / .3f);
    b.pelvis(Vec3(0, lerpf(.13f, .52f, up), lerpf(0, -.06f, up)), Quat::rotX(lerpf(-.35f, .5f, up)));
    b.leg(0, Vec3(-.16f, .10f + .02f, lerpf(.72f, .22f, up)), -.5f * (1 - up), -.3f, Vec3(-.3f, 1, .3f));
    b.leg(1, Vec3(.18f, .10f + .02f, lerpf(.60f, -.18f, up)), -.4f * (1 - up), .4f, Vec3(.4f, 1, .3f));
    b.spine(lerpf(.30f, .45f, up), .1f * d.swing(.8f, 21));
    b.head(.4f * folk::drift(b.t, b.seed + 22, 1.6f, .3f), .05f);
    for (int i = 0; i < 2; ++i) {
        const float e = Body::sign(i);
        b.reach(i, Vec3(e * .32f, .05f + .30f * up, lerpf(-.24f, .28f, up)), Vec3(e * .5f, 0, -.6f), Vec3(0, -1, 0), Vec3(e, .3f, -.6f));
    }
}

// ---- work ------------------------------------------------------------------------------------------------------
void working(const Doing& d) {
    Body&       b = d.b;
    const float t = b.t;
    switch (d.p.pose) {
    case P::Shovel: {                                        // in, up, over the left shoulder: 3 s a stroke
        const float a = wrap01(t / 3.0f + folk::unit(b.seed, 5)), in = std::exp(-sq((a - .22f) / .11f)), up_ = std::exp(-sq((a - .55f) / .13f));
        feet(b, .15f, .34f, -.4f * in, .05f + .14f * in, .30f * in, -.30f * up_);
        b.spine(.12f + .42f * in, -.55f * up_);
        const Vec3 foot(-.55f * up_, .10f + .75f * up_ - .06f * in, 1.18f + .10f * in - .25f * up_),
            top(.12f + .10f * up_, 1.00f + .12f * up_ - .16f * in, .14f);
        d.tool(T::SnowShovel, foot + normalize(top - foot) * b.m(1.36f), foot, .52f, Vec3(0, 1, .4f));
        if (up_ > .3f || (a > .30f && a < .62f)) d.ball(foot + Vec3(0, .10f, -.06f), EventThing::Snowball, 2.4f);
        b.lookAt(foot, .7f);
        break;
    }
    case P::Rake: {
        const float a = d.swing(.55f, 5) * .5f + .5f;
        feet(b, .13f, .30f, .3f - .6f * a, .04f, .10f + .10f * a);
        b.spine(.18f + .14f * a, .2f);
        const Vec3 foot(-.10f, .03f, .85f + .55f * a), top(.20f, 1.24f - .08f * a, .22f);
        d.tool(T::Rake, foot + normalize(top - foot) * b.m(1.66f), foot, .50f, Vec3(0, .2f, 1));
        b.lookAt(foot, .8f);
        break;
    }
    case P::Sweep: {
        const float a = d.swing(.75f, 5);
        feet(b, .12f, .20f, .4f * a, .02f, .10f, .20f * a);
        b.spine(.18f, .25f * a);
        const Vec3 foot(.38f * a, .03f, .72f), top(.16f - .10f * a, 1.22f, .22f);
        d.tool(T::Broom, foot + normalize(top - foot) * b.m(1.22f), foot, .42f, Vec3(0, 0, 1));
        b.lookAt(foot, .7f);
        break;
    }
    case P::BrushCar: {                                      // snow off a roof, reaching over
        const float a = d.swing(.65f, 5);
        feet(b, .13f, .18f, .4f * a, .02f, .16f, .15f * a);
        b.spine(.20f, .25f * a);
        const Vec3 at = b.within(1, b.at(b.r.upperarm[1]) + Vec3(.22f * a - .05f, .06f, .48f));
        b.reach(1, at, Vec3(.2f * a, .1f, 1), Vec3(0, -1, 0), b.easy(1));
        d.fist(T::CarBrush, 1, Vec3(0, -1, 0), Vec3(.35f * a, .02f, 1));
        b.reach(0, b.at(b.r.upperarm[0]) + Vec3(-.05f, -.32f, .34f), Vec3(0, -.2f, 1), Vec3(0, -1, 0), b.easy(0));
        b.lookAt(at + Vec3(0, 0, .4f), .8f);
        break;
    }
    case P::Roll: {                                          // bent over a ball that grows, k its size
        const float r = .16f + .26f * d.p.k, a = d.p.body.travel * 1.0f;
        const Quat  q = Quat::rotX(.85f - .25f * d.p.k);
        Vec3        foot[2];
        const float st = std::sin(a * 3.4f) * (d.p.body.speed > .05f ? 1.0f : 0.0f);
        for (int i = 0; i < 2; ++i)
            foot[i] = Vec3(Body::sign(i) * .10f,
                           b.r.ankleHeight + .05f * std::max(0.0f, (i ? 1.0f : -1.0f) * std::cos(a * 3.4f)) * (d.p.body.speed > .05f ? 1.0f : 0.0f),
                           -.18f + (i ? .17f : -.17f) * st);
        Vec3 h(0, 0, -.22f);
        h.y = std::min(.74f, b.hipsOver(h, q, foot[0], foot[1], .97f));
        b.pelvis(h, q);
        for (int i = 0; i < 2; ++i) b.leg(i, foot[i], .15f, 0, Vec3(Body::sign(i) * .2f, .2f, 1));
        b.spine(.35f);
        const Vec3 at(0, r / d.s, .26f + r / d.s);
        for (int i = 0; i < 2; ++i) {
            const float e = Body::sign(i);
            b.reach(i, b.within(i, at + Vec3(e * r * .55f, r * .75f + .03f * std::sin(a * 6.8f + e), -r * .45f)), Vec3(-e * .2f, -.1f, 1),
                    Vec3(-e * .4f, -1, .3f), b.easy(i));
        }
        d.ball(at - Vec3(0, r / d.s, 0), EventThing::SnowBig, r / .42f);
        b.lookAt(at, .6f);
        break;
    }
    case P::Pat: {                                           // on both knees almost, smoothing what is there; aim: how high
        feet(b, .15f, .26f, 0, clampf(.42f - .30f * d.p.aim.y, 0, .30f), .35f);
        b.spine(.25f + .05f * d.swing(.4f, 5));
        const Vec3 at(0, std::max(.35f, d.p.aim.y / d.s), std::max(.42f, d.p.aim.z / d.s));
        for (int i = 0; i < 2; ++i) {
            const float e = Body::sign(i), w = d.swing(1.1f, 6 + (uint32_t)i);
            b.reach(i, b.within(i, at + Vec3(e * (.18f + .02f * w), .08f * w, 0)), Vec3(-e * .4f, .3f, .8f), Vec3(-e, -.2f, .3f), b.easy(i));
        }
        b.lookAt(at, .8f);
        break;
    }
    case P::Scoop: {                                         // down for a handful, pressed into a ball
        const float k = std::exp(-sq((d.p.k - .35f) / .20f));
        feet(b, .14f, .24f, .3f, .05f + .26f * k, .55f * k);
        b.spine(.15f + .45f * k);
        const Vec3 at = lerp(b.at(b.r.chest) + Vec3(0, -.10f, .28f), Vec3(.05f, .14f, .52f), k);
        for (int i = 0; i < 2; ++i) {
            const float e = Body::sign(i);
            b.reach(i, b.within(i, at + Vec3(e * .05f, 0, 0)), Vec3(-e * .3f, -.6f * k, 1), Vec3(-e, 0, 0), b.easy(i));
        }
        if (d.p.k > .4f) d.ball(at, EventThing::Snowball, 1);
        b.lookAt(at, .8f);
        break;
    }
    case P::Throw: {
        const float k = d.p.k, back = smoothstep01(k / .5f) * (1.0f - smoothstep01((k - .55f) / .2f)),
                    go = smoothstep01((k - .55f) / .2f) * (1.0f - .6f * smoothstep01((k - .85f) / .15f));
        feet(b, .10f, .34f, lerpf(.5f, -.7f, go), .06f, .15f * go, .5f * back - .25f * go);
        b.spine(-.08f * back + .30f * go, .55f * back - .55f * go);
        b.head(-.1f, .02f);
        const Vec3 rest(.16f, 1.10f, .28f), wound = b.at(b.r.upperarm[1]) + Vec3(.26f, .22f, -.30f),
                                            out_ = b.at(b.r.upperarm[1]) + Vec3(-.10f, .05f, .52f);
        b.reach(1, lerp(lerp(rest, wound, back), out_, go), lerp(Vec3(-.2f, .6f, .6f), Vec3(-.1f, back - go, .3f + go), std::max(back, go)),
                Vec3(0, -.4f, 1), Vec3(1, .1f, -.4f));
        b.reach(0, lerp(Vec3(-.12f, 1.10f, .28f), b.at(b.r.upperarm[0]) + Vec3(-.05f, .05f - .4f * go, .46f - .3f * go), back + go),
                Vec3(.1f, .2f, 1), Vec3(1, -.2f, 0), b.easy(0));
        if (k < .74f) d.ball(b.palm(1), EventThing::Snowball, 1);
        break;
    }
    case P::Climb: {                                         // on a ladder's steps, both hands at something over the head
        const float a = d.swing(.35f, 5), w = d.swing(1.0f, 6);
        const Quat  q = Quat::rotX(.05f);
        const Vec3  foot[2] = { Vec3(-.09f, b.r.ankleHeight, .02f), Vec3(.09f, b.r.ankleHeight + .28f, .12f) };
        Vec3        h(.02f * a, 0, -.02f);
        h.y = b.hipsOver(h, q, foot[0], foot[0], .985f);
        b.pelvis(h, q);
        b.leg(0, foot[0], 0, -.1f, Vec3(-.1f, 0, 1)); b.leg(1, foot[1], 0, .1f, Vec3(.2f, .2f, 1));
        b.spine(-.04f, .12f * a);
        for (int i = 0; i < 2; ++i) {
            const float e = Body::sign(i);
            b.reach(i, b.at(b.r.head) + Vec3(e * (.10f + .02f * w) + .06f * a, .20f + .03f * w * e, .32f), Vec3(-e * .2f, 1, .3f), Vec3(-e, 0, .3f),
                    Vec3(e, -.3f, 0));
        }
        b.head(.15f * a, -.45f);
        break;
    }
    case P::Steady:                                          // both hands on the ladder, looking up
        feet(b, .14f, .30f, -.2f, .03f, .08f);
        b.spine(.05f);
        for (int i = 0; i < 2; ++i) b.grip(i, Vec3(Body::sign(i) * .24f, 1.18f + .10f * Body::sign(i), .40f), Vec3(0, 1, 0), b.easy(i));
        b.head(0, -.42f);
        break;
    case P::Lever: {                                         // k: 0 up .. 1 thrown
        const float k = smoothstep01(d.p.k);
        feet(b, .13f, .24f, .3f - .5f * k, .02f + .10f * k, .10f * k);
        b.spine(.10f + .25f * k, -.15f);
        b.grip(1, Vec3(.10f, lerpf(1.46f, .96f, k), lerpf(.36f, .44f, k)), Vec3(-1, 0, 0), Vec3(1, -.2f, 0));
        b.hang(0);
        b.head(0, k > .9f ? -.45f : 0.0f);
        break;
    }
    case P::LionBack: {                                      // bent double, both hands on the waist ahead
        const float step = d.swing(1.4f, 7);
        feet(b, .13f, .20f * step, .3f * step, .20f, .55f);
        b.spine(.80f);
        for (int i = 0; i < 2; ++i)
            b.reach(i, b.at(b.r.upperarm[i]) + Vec3(Body::sign(i) * -.04f, -.08f, .46f), Vec3(0, 0, 1), Vec3(-Body::sign(i), 0, 0), b.easy(i));
        b.head(0, .5f);
        break;
    }
    default: break;
    }
}

// ---- play, and sitting about ---------------------------------------------------------------------------------------
void playing(const Doing& d) {
    Body& b = d.b;
    switch (d.p.pose) {
    case P::Splash: case P::Leap: {                          // both arms up, off the ground again and again
        const float j = std::max(0.0f, d.swing(d.p.pose == P::Leap ? 1.0f : 1.6f, 2)), y = .20f * j;
        const Vec3  foot[2] = { Vec3(-.11f, b.r.ankleHeight + y * .9f, -.02f - .16f * j), Vec3(.11f, b.r.ankleHeight + y * .8f, .05f - .10f * j) };
        Vec3        h(0, 0, 0);
        h.y = b.hipsOver(h, Quat::identity(), foot[0], foot[1], .99f) - .05f * (1 - j);
        b.pelvis(h, Quat::rotX(.05f));
        for (int i = 0; i < 2; ++i) b.leg(i, foot[i], .7f * j, Body::sign(i) * .15f, Vec3(Body::sign(i) * .3f, .2f, 1));
        b.spine(-.04f, .2f * d.swing(.6f, 3));
        b.head(.3f * d.swing(.4f, 4), -.18f);
        for (int i = 0; i < 2; ++i) {
            const float e = Body::sign(i);
            b.reach(i, b.at(b.r.upperarm[i]) + Vec3(e * (.18f + .10f * j), .34f + .10f * j, .16f), Vec3(e * .3f, 1, .1f), Vec3(0, 0, 1),
                    Vec3(e, -.2f, 0));
        }
        if (d.p.hand == T::LeafArmful && j > .25f) d.put(d.p.hand, b.at(b.r.head) + Vec3(0, .35f + .5f * j, .05f), Quat::rotX(-.8f * j));
        break;
    }
    case P::Sled: {                                          // on a sledge, knees up, holding the rope: the seat is .25 high
        b.pelvis(Vec3(0, .25f / d.s + .09f, -.14f), Quat::rotX(-.18f));
        for (int i = 0; i < 2; ++i) b.leg(i, Vec3(Body::sign(i) * .13f, .31f / d.s, .47f), -.25f, 0, Vec3(Body::sign(i) * .15f, 1, .2f));
        b.spine(.22f, 0, .10f * d.p.lean);
        for (int i = 0; i < 2; ++i) b.reach(i, b.at(b.r.pelvis) + Vec3(Body::sign(i) * .10f, .20f, .36f), Vec3(0, .1f, 1), Vec3(0, -1, 0), b.easy(i));
        b.head(0, -.05f);
        break;
    }
    case P::Tow: {                                           // the rope over the shoulder, leaning into it; the legs have walked already
        break;
    }
    case P::SitGround: {
        const float a = folk::drift(b.t, b.seed + 5, 4.0f, 1.0f);
        b.pelvis(Vec3(0, .115f, 0), Quat::rotX(-.12f));
        b.leg(0, Vec3(-.10f, .10f, .52f), 0, -.2f, Vec3(-.3f, 1, .1f)); b.leg(1, Vec3(.16f, .10f, .44f), 0, .3f, Vec3(.4f, 1, .1f));
        b.spine(.28f, .1f * a);
        b.head(.35f * a, .06f);
        if (d.p.hand != T::Count) { rightHand(d, b.at(b.r.chest) + Vec3(.12f, -.10f, .30f), Vec3(-.2f, .1f, 1), Vec3(0, 1, 0)); b.lap(0); }
        else for (int i = 0; i < 2; ++i) b.lap(i, .8f, .03f);
        break;
    }
    case P::Lace: {                                          // on a bench, bent to a boot
        Body::Seat s; s.back = -.10f; s.slump = .55f; s.legs = true;
        b.sit(s);
        for (int i = 0; i < 2; ++i) {
            const float e = Body::sign(i), w = .03f * d.swing(1.3f, 8 + (uint32_t)i);
            b.reach(i, b.within(i, Vec3(.10f + e * .05f + w, .26f, .46f)), Vec3(-e * .4f, -.7f, .5f), Vec3(-e, 0, 0), b.easy(i));
        }
        b.lookAt(Vec3(.10f, .15f, .5f), .9f);
        break;
    }
    case P::Piano: {
        Body::Seat s; s.back = .02f; s.slump = .12f;
        b.sit(s);
        for (int i = 0; i < 2; ++i) {
            const float e = Body::sign(i);
            b.reach(i,
                    Vec3(e * .20f + .10f * d.swing(.37f + .1f * (float)i, 9), .80f + .022f * std::max(0.0f, d.swing(2.9f, 10 + (uint32_t)i)), .52f),
                    Vec3(-e * .1f, -.25f, 1), Vec3(0, -1, 0), b.easy(i));
        }
        b.head(.18f * d.swing(.2f, 12), .12f);
        break;
    }
    case P::DriveIce: {
        Body::Seat s; s.back = .10f; s.slump = .08f;
        b.sit(s);
        for (int i = 0; i < 2; ++i) b.grip(i, b.at(b.r.chest) + Vec3(Body::sign(i) * .15f, -.16f, .40f), Vec3(Body::sign(i) * .4f, 1, 0), b.easy(i));
        b.head(.3f * folk::drift(b.t, b.seed + 6, 5.0f, 1.2f), 0);
        break;
    }
    default: break;
    }
}

// ---- what they wear ----------------------------------------------------------------------------------------------------
bool onHead(T t) { return t >= T::RedCap && t <= T::PaperCrown; }
void dress(const Doing& d) {
    Body& b = d.b;
    // A child's head is not as much smaller as the child: neither is the hat.
    const float big = d.s < .88f ? lerpf(1.24f, 1.04f, saturate((d.s - .6f) / .28f)) : 1.0f;
    auto worn = [&](T w, int bone) {
        const Quat q = b.rot(bone);
        Mat4       m = matFromQuatPos(q, b.at(bone) * d.s);
        const float k = d.s * (onHead(w) ? big : 1.0f);
        for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) m.m[i][j] *= k;
        d.held.push_back({ w, m });
    };
    if (onHead(d.p.hat)) worn(d.p.hat, b.r.head);
    if (d.p.cloak != T::Count) worn(d.p.cloak, b.r.chest);
    if (d.p.skates) for (int i = 0; i < 2; ++i) worn(T::Skate, b.r.foot[i]);
}
}

bool seasonPoseWhole(SeasonPose p) { return p >= P::Skate && p != P::Tow; }

void seasonPose(const SeasonPerson& p, double seconds, FolkPose& out, std::vector<EventPiece>& events, std::vector<SeasonPieceAt>& held) {
    held.clear();
    const bool whole = seasonPoseWhole(p.pose);
    if (!whole) eventPose(p.body, seconds, out, events);
    else { events.clear(); out.items = 0; out.scale = p.body.scale; }
    FolkWho who;
    who.seed = p.body.seed; who.scale = p.body.scale;
    const float t = (float)std::fmod(seconds, 7200.0) + 10.0f * folk::unit(p.body.seed, 77);
    Body        b(out, t, who, p.body.fit);                  // over the joints that are placed already
    const Doing d{ b, p, events, held, p.body.scale };
    switch (p.pose) {
    case P::None: break;
    case P::Skate: case P::SkateBack: case P::Spin: case P::Learn: skating(d); break;
    case P::Fallen: onTheIce(d); break;
    case P::Shovel:
    case P::Rake:
    case P::Sweep:
    case P::BrushCar:
    case P::Roll:
    case P::Pat:
    case P::Scoop:
    case P::Throw:
    case P::Climb:
    case P::Steady:
    case P::Lever:
    case P::LionBack: working(d); break;
    case P::Splash: case P::Leap: case P::Sled: case P::SitGround: case P::Lace: case P::Piano: case P::DriveIce: playing(d); break;
    case P::Tow: b.reach(1, b.at(b.r.chest) + Vec3(.12f, -.02f, .14f), Vec3(-.5f, .5f, .3f), Vec3(0, 0, -1), b.easy(1)); break;
    default: out.items = 0; arms(d); break;
    }
    // Something in the hand of whoever is only standing there.
    if (p.pose == P::None && p.hand != T::Count) {
        out.items = 0;
        rightHand(d, b.at(b.r.chest) + Vec3(.15f, -.12f, .30f), Vec3(-.25f, .1f, 1), Vec3(0, 1, 0));
    }
    dress(d);
}

} // namespace pm
