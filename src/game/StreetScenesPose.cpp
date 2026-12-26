// The body of somebody in a scene: walking there with whatever they carry, running, and
// from the last step into what they came to do. The poses that are only arms are here too,
// since they go over any legs.
#include "StreetScenesStage.h"
#include <algorithm>
#include <cmath>

namespace pm {
using folk::Body;
namespace streetscene {
void SceneHands::inHand(SceneThing w, int side, float along, const Vec3& off) const {
    if (w == SceneThing::Count) return;
    const Quat h = b.handRot(side);
    const Vec3 thumb = rotate(h, Vec3(0, 0, 1)), f = rotate(h, Vec3(0, -1, 0)), n = rotate(h, Vec3(-Body::sign(side), 0, 0));
    const Vec3 y = normalize(thumb * std::cos(along) + f * std::sin(along));
    const Quat q = quatFromBasis(cross(y, n), y, n);
    held.push_back({ w, matFromQuatPos(q, b.palm(side) * b.out.scale + rotate(q, off)) });
}

namespace {
void arms(const SceneHands& h, ScenePose p) {
    Body& b = h.b;
    switch (p) {
    case ScenePose::CarryBox: {
        // Against the chest, leaning back a little from the weight.
        const Vec3 c = b.at(b.r.chest) + Vec3(0, -.22f, .33f);
        for (int i = 0; i < 2; ++i) b.reach(i, c + Vec3(Body::sign(i) * .215f, -.09f, .02f), Vec3(-Body::sign(i) * .15f, -.1f, 1), Vec3(-Body::sign(i), .25f, 0), b.easy(i));
        h.put(h.prop == SceneThing::Count ? SceneThing::Carton : h.prop, c, Quat::identity());
        break;
    }
    case ScenePose::CarryEnd: {
        const float y = h.level > 0 ? b.m(h.level) : .80f;
        for (int i = 0; i < 2; ++i) h.grip(i, Vec3(Body::sign(i) * .24f, y, .26f), Vec3(-Body::sign(i), .1f, 0));
        break;
    }
    case ScenePose::Push: {
        const float y = h.level > 0 ? b.m(h.level) : 1.02f;
        for (int i = 0; i < 2; ++i) h.grip(i, Vec3(Body::sign(i) * .19f, y, .40f), Vec3(-Body::sign(i), 0, 0));
        break;
    }
    case ScenePose::PullCase: {
        const Vec3 at(.23f, .84f, -.20f);
        h.grip(1, at, Vec3(-1, 0, 0));
        // It rolls on its two wheels behind, leaning on the arm.
        const Quat q = Quat::rotY(PI) * Quat::rotX(.55f);
        h.put(h.prop, b.palm(1) - rotate(q, b.m(Vec3(0, 1.0f, -.09f))), q);
        break;
    }
    case ScenePose::Shelter:                                    // a jacket, a paper, two hands against the rain
        for (int i = 0; i < 2; ++i) b.reach(i, b.at(b.r.head) + Vec3(Body::sign(i) * .15f, .19f, .08f), Vec3(-Body::sign(i) * .7f, .1f, .5f), Vec3(0, -1, 0), Vec3(Body::sign(i), .1f, .3f));
        b.head(0, .22f);
        if (h.prop != SceneThing::Count) h.put(h.prop, b.at(b.r.head) + Vec3(0, .24f, .02f), Quat::rotX(HALF_PI));
        break;
    case ScenePose::UmbrellaUp: {
        const Vec3 axis = normalize(Vec3(-.08f + .02f * std::sin(b.t * 1.3f), 1, .10f + .02f * std::sin(b.t * 1.7f)));
        h.grip(1, Vec3(.17f, 1.21f, .25f), axis);
        h.put(h.prop, b.palm(1), folk::upAlong(axis));
        break;
    }
    case ScenePose::HoldHands: {                                 // `aim`: where the two hands are
        const int side = h.aim.x > 0 ? 1 : 0;
        const Vec3 at = b.within(side, h.aim, .54f);
        b.reach(side, at, normalizeSafe(at - b.at(b.r.upperarm[side]) + Vec3(0, -.3f, 0), Vec3(0, -1, 0)), Vec3(0, 0, side == 0 ? 1.0f : -1.0f), Vec3(Body::sign(side) * .3f, -1, -.4f));
        break;
    }
    case ScenePose::Offering: {
        const float on = .5f + .5f * folk::drift(b.t, b.seed + 5, 2.6f, .6f);
        const Vec3 at = b.at(b.r.upperarm[1]) + Vec3(-.02f, -.24f + .05f * on, .32f + .12f * on);
        h.grip(1, at, Vec3(-.1f, 1, .1f));
        h.inHand(h.prop, 1);
        break;
    }
    case ScenePose::HugBag: {
        const Vec3 c = b.at(b.r.chest) + Vec3(-.06f, -.30f, .25f);
        b.reach(0, c + Vec3(.02f, .06f, .12f), Vec3(1, .1f, .2f), Vec3(0, .3f, -1), Vec3(-.6f, -1, .1f));
        h.put(h.prop == SceneThing::Count ? SceneThing::PaperBag : h.prop, c - Vec3(0, .12f, 0), Quat::rotY(.15f));
        break;
    }
    case ScenePose::Hail: {
        const float a = std::sin(b.t * 5.0f);
        b.reach(1, b.at(b.r.upperarm[1]) + Vec3(.10f + .05f * a, .52f, .10f), Vec3(.15f * a, 1, .1f), Vec3(-.3f, 0, 1), Vec3(1, -.3f, 0));
        b.head(.25f * folk::drift(b.t, b.seed + 4, 2.4f, .6f), -.08f);
        break;
    }
    case ScenePose::Board: {
        // On the left forearm; the right writes on it while `level` is up.
        const Quat q = Quat::rotY(-.15f) * Quat::rotX(-1.05f);
        const Vec3 c = b.at(b.r.chest) + Vec3(-.04f, -.19f, .30f);
        h.put(h.prop == SceneThing::Count ? SceneThing::Clipboard : h.prop, c, q);
        b.reach(0, c + rotate(q, Vec3(-.09f, -.04f, -.02f)), Vec3(.5f, .2f, .9f), Vec3(.3f, 1, 0), Vec3(-.6f, -1, -.2f));
        if (h.level > .01f) {
            const float w = std::sin(b.t * 11.0f) * .012f, line = .03f * std::sin(b.t * .7f);
            b.reach(1, lerp(b.at(b.r.upperarm[1]) + Vec3(.10f, -.50f, .12f), c + rotate(q, Vec3(.05f + w + line, .0f, .05f)), h.level), Vec3(-.7f, -.3f, .6f), Vec3(-.3f, -1, 0), b.easy(1));
            b.lookAt(c, .85f * h.level);
        }
        break;
    }
    case ScenePose::Point: {
        const Vec3 d = normalizeSafe(h.aim - b.at(b.r.upperarm[1]), Vec3(0, 0, 1));
        const Vec3 way = normalize(Vec3(d.x, clampf(d.y, -.6f, .5f), std::max(d.z, -.2f)));
        b.reach(1, b.at(b.r.upperarm[1]) + way * (.55f + .02f * std::sin(b.t * 3.0f)), way, Vec3(-.4f, -.9f, 0), Vec3(.7f, -.8f, -.2f));
        b.lookAt(b.at(b.r.head) + way * 4.0f, .8f);
        break;
    }
    case ScenePose::WaveHand: {
        const float a = std::sin(b.t * 7.5f);
        b.reach(1, b.at(b.r.upperarm[1]) + Vec3(.18f + .09f * a, .38f, .12f), Vec3(.35f * a, 1, .05f), Vec3(0, .1f, 1), Vec3(.9f, -.7f, -.2f));
        b.lookAt(h.aim, .6f);
        break;
    }
    case ScenePose::ArmInArm: {                                  // role 0 the left one of three, 2 the right one
        for (int i = 0; i < 2; ++i) {
            if ((b.who.role == 0 && i == 0) || (b.who.role == 2 && i == 1)) {
                b.reach(i, b.at(b.r.upperarm[i]) + Vec3(Body::sign(i) * .26f, .10f + .10f * std::sin(b.t * 2.6f + (float)i), .22f), Vec3(Body::sign(i) * .4f, .6f, .5f), Vec3(0, 1, .2f), Vec3(Body::sign(i), -.7f, 0));
                continue;
            }
            b.reach(i, b.at(b.r.upperarm[i]) + Vec3(Body::sign(i) * .45f, .04f, -.10f), Vec3(Body::sign(i), -.15f, .25f), Vec3(0, -1, .2f), Vec3(Body::sign(i) * .5f, -.2f, -1));
        }
        b.head(.25f * std::sin(b.t * .8f + b.seed % 7), -.18f, .14f * std::sin(b.t * 1.3f + b.seed % 5));
        break;
    }
    case ScenePose::HoldMic: {
        // To the own mouth, or held out to `aim` as far as an arm goes.
        const Vec3 own = b.mouth() + Vec3(.02f, -.16f, .10f), out = b.within(1, h.aim + Vec3(0, -.16f, 0), .52f), at = lerp(own, out, h.level);
        const Vec3 axis = normalize(Vec3(-.1f, 1, lerpf(-.35f, .5f, h.level)));
        h.grip(1, at, axis);
        h.inHand(h.prop == SceneThing::Count ? SceneThing::Mic : h.prop, 1);
        break;
    }
    case ScenePose::Flag: {
        const Vec3 at(.27f, 1.12f, .24f);
        h.grip(1, at, Vec3(0, 1, .02f));
        h.put(h.prop == SceneThing::Count ? SceneThing::StopSign : h.prop, Vec3(b.palm(1).x, b.m(1.12f), b.palm(1).z), Quat::rotY(PI * h.level));
        // SLOW: the left one waves them by.
        const float go = h.level, a = std::sin(b.t * 4.2f);
        b.reach(0, lerp(b.at(b.r.upperarm[0]) + Vec3(-.10f, -.53f, .08f), b.at(b.r.upperarm[0]) + Vec3(-.05f + .22f * a, -.12f, .40f), go), lerp(Vec3(0, -1, .1f), Vec3(.6f * a, .5f, .8f), go), lerp(Vec3(1, 0, 0), Vec3(.9f, .1f, 0), go), b.easy(0));
        break;
    }
    case ScenePose::Bell: {
        const float a = std::sin(b.t * 9.0f);
        h.grip(1, b.at(b.r.upperarm[1]) + Vec3(.10f, -.22f + .05f * a, .34f), normalize(Vec3(-.2f, 1, .55f * a)));
        h.inHand(SceneThing::HandBell, 1);
        break;
    }
    case ScenePose::Sing: {
        const Vec3 c = b.at(b.r.chest) + Vec3(0, -.10f, .32f);
        const Quat q = Quat::rotX(-.85f);
        for (int i = 0; i < 2; ++i) b.reach(i, c + Vec3(Body::sign(i) * .085f, -.035f, -.01f), Vec3(-Body::sign(i) * .4f, .4f, .8f), Vec3(-Body::sign(i) * .3f, 1, 0), b.easy(i));
        h.put(SceneThing::SongBook, c, q);
        const float up = folk::spell(b.t, b.seed + 8, 6.0f, .5f, .6f);
        b.head(.2f * folk::drift(b.t, b.seed + 9, 4.0f, .9f), lerpf(.30f, -.10f, up) - .04f * std::fabs(std::sin(b.t * 2.4f)));
        break;
    }
    case ScenePose::MapOpen: {                                   // `level`: turned upside down, in case it helps
        const Vec3 c = b.at(b.r.chest) + Vec3(0, -.06f, .36f);
        for (int i = 0; i < 2; ++i) b.reach(i, c + Vec3(Body::sign(i) * .29f, -.03f, -.01f), Vec3(-Body::sign(i) * .2f, .4f, .9f), Vec3(-Body::sign(i), .3f, 0), b.easy(i));
        h.put(SceneThing::TownMap, c, Quat::rotX(-.6f) * Quat::rotY(PI) * Quat::rotZ(PI * h.level));
        b.head(.35f * folk::drift(b.t, b.seed + 5, 4.0f, .8f), .32f);
        break;
    }
    case ScenePose::ShoulderPole: {                              // both hands on the front end of what two carry
        for (int i = 0; i < 2; ++i) h.grip(i, b.at(b.r.chest) + Vec3(.17f - .02f * (float)i, i ? .15f : .02f, i ? -.02f : .24f), normalize(Vec3(0, .15f, 1)));
        break;
    }
    default: break;
    }
}

// ---- running: the feet are a function of the metres run --------------------------------------
constexpr float kBall = .135f, kHeel = .055f, kAnkle = .09f, kDuty = .36f, kAhead = .16f;
float strideFor(float speed) { return clampf(1.02f + .47f * speed, 1.5f, 3.4f); }
void run(Body& b, const SceneActor& a) {
    const float stride = strideFor(a.speed / a.scale);
    Vec3 at[2];
    float pitch[2];
    for (int i = 0; i < 2; ++i) {
        const float p = wrap01(a.stride + (i ? .5f : 0.0f));
        Vec3 flat(Body::sign(i) * .045f, 0, 0);
        if (p < kDuty) { const float v = p / kDuty; flat.z = (kAhead - p) * stride; pitch[i] = v < .16f ? -.10f * (1 - smoothstep01(v / .16f)) : .95f * sq(saturate((v - .52f) / .48f)); }
        else { const float v = (p - kDuty) / (1 - kDuty); flat.y = .26f * std::sin(PI * v); flat.z = lerpf((kAhead - kDuty) * stride, kAhead * stride, smoothstep01(v)); pitch[i] = lerpf(.95f, -.10f, smoothstep01(v / .75f)); }
        const float pivot = pitch[i] > 0 ? kBall : -kHeel;
        at[i] = flat + Vec3(0, kAnkle * std::cos(pitch[i]) + pivot * std::sin(pitch[i]), pivot + kAnkle * std::sin(pitch[i]) - pivot * std::cos(pitch[i]));
    }
    const float w = TWO_PI * a.stride, c = std::cos(w - .5f), lean = .05f + .03f * a.speed;
    const Quat q = Quat::rotY(-.12f * c) * Quat::rotX(lean);
    Vec3 h(0, b.r.hipHeight - .045f - .035f * std::cos(2.0f * w - 1.3f), .02f);
    h.y = std::min(h.y, b.hipsOver(h, q, at[0].y < at[1].y ? at[0] : at[1], at[0].y < at[1].y ? at[0] : at[1]) + .015f);
    b.pelvis(h, q);
    for (int i = 0; i < 2; ++i) b.leg(i, at[i], pitch[i], Body::sign(i) * .03f, Vec3(0, .25f, 1));
    b.spine(lean, .22f * c, 0);
    b.head(.12f * folk::drift(b.t, b.seed + 3, 3.0f, .8f), .02f);
    for (int i = 0; i < 2; ++i) {
        const float s = Body::sign(i), f = i ? c : -c;
        b.reach(i, b.at(b.r.upperarm[i]) + Vec3(s * (.03f - .05f * std::max(f, 0.0f)), -.27f + .10f * f, .17f + .17f * f), Vec3(-s * .25f, .25f + .3f * f, 1), Vec3(-s, 0, 0), Vec3(s * .35f, -.3f, -1));
    }
}

void blend(const FolkPose& a, FolkPose& b, float w) {
    for (size_t i = 0; i < b.pose.worldPos.size(); ++i) {
        b.pose.worldPos[i] = lerp(a.pose.worldPos[i], b.pose.worldPos[i], w);
        b.pose.worldRot[i] = nlerp(a.pose.worldRot[i], b.pose.worldRot[i], w);
    }
}
}

bool poseArms(const SceneHands& h, ScenePose p) {
    if (!scenePoseMoves(p)) return false;
    arms(h, p);
    return true;
}
}

using namespace streetscene;
bool scenePoseMoves(ScenePose p) { return p >= ScenePose::CarryBox && p < ScenePose::Eat; }
bool scenePoseLow(ScenePose p) { return p >= ScenePose::Reach && p < ScenePose::Skate; }

// The stride gets longer with the speed, so what counts is how far through it one is.
void sceneRun(SceneActor& a, float metres) { a.stride = wrap01(a.stride + metres / (strideFor(a.speed / a.scale) * a.scale)); }

bool sceneFoot(const SceneActor& a, int side, Vec3& at) {
    if (a.runs <= 0.0f) return a.feet.contact(side, at);
    if (a.runs < 1.0f) return false;                              // changing over
    const float stride = strideFor(a.speed / a.scale), p = wrap01(a.stride + (side ? .5f : 0.0f));
    if (p >= kDuty || a.speed < 2.0f) return false;
    const float v = p / kDuty, z = ((kAhead - p) * stride + (v < .16f ? -kHeel : kBall)) * a.scale;
    at = a.pos + Vec3(std::sin(a.yaw), 0, std::cos(a.yaw)) * z;
    return true;
}

void scenePose(const SceneActor& a, const SceneSite& s, double seconds, FolkPose& out, std::vector<SceneHeld>& held) {
    FolkWho who;
    who.seed = a.seed; who.scale = a.scale; who.pair = a.pair; who.role = a.role;
    // The two who talk have to have one clock.
    const float t = (float)std::fmod(seconds, 7200.0) + 10.0f * folk::unit(a.pair ? a.pair : a.seed, 77);
    held.clear();
    const Vec3 d = s.p(a.aim.x, a.aim.y, a.aim.z) - a.pos;
    const Vec3 r(std::cos(a.yaw), 0, -std::sin(a.yaw)), f(std::sin(a.yaw), 0, std::cos(a.yaw));
    const Vec3 aim = Vec3(dot(d, r), d.y, dot(d, f)) * (1.0f / a.scale);
    const ScenePose p = a.posed;
    const float w = smoothstep01(a.settle);
    const bool over = scenePoseMoves(p);

    auto settled = [&](FolkPose& to) {
        if (p == ScenePose::Act) { folkPose(a.act, t, who, a.fit, to); if (a.prop != SceneThing::Count && !folkSits(a.act)) { Body b(to, t, who, a.fit); b.out.items = 0; const SceneHands h{ b, held, aim, a.level, a.prop }; arms(h, ScenePose::Offering); } return; }
        Body b(to, t, who, a.fit);
        const SceneHands h{ b, held, aim, a.level, a.prop };
        if (over) {
            const bool heavy = p == ScenePose::CarryEnd || p == ScenePose::CarryBox;
            Body::Stance st = b.idle(.12f);
            if (p == ScenePose::Push) st.stagger = .22f;
            b.stand(st);
            b.spine(p == ScenePose::Push ? .16f : heavy ? -.04f : .02f, 0, -.05f * st.weight);
            b.head(.3f * folk::drift(t, a.seed + 3, 5.0f, .9f), .03f);
            for (int i = 0; i < 2; ++i) b.hang(i);
            arms(h, p);
        } else if (!poseSpot(h, p) && !poseShow(h, p)) { b.stand(b.idle()); b.spine(0); b.head(0, 0); for (int i = 0; i < 2; ++i) b.hang(i); }
    };
    if (w >= .999f) { settled(out); return; }

    FolkPose way;
    FolkPose& go = w > .001f ? way : out;
    if (a.runs < 1.0f) {
        FolkStride st;
        a.feet.stride(st);
        if (s.hill) {                                             // relief: the feet's own height lags on a slope, and we are drawn at `pos`
            const float low = a.feet.at().y - a.pos.y;
            for (Vec3& k : st.ankle) k.y += low;
            st.hips += low;
        }
        folkWalk(st, a.carry, t, who, go);
        if (over || (a.prop != SceneThing::Count && p != ScenePose::Act && w <= .001f)) {
            // The arms once more, over the same trunk; whatever will be used on the spot is carried there.
            const int items = a.carry == FolkCarry::Free ? 0 : go.items;
            Body b(go, t, who, a.fit);
            b.out.items = items;
            if (over) arms(SceneHands{ b, held, aim, a.level, a.prop }, p);
        }
    }
    if (a.runs > 0.0f) {
        FolkPose fast;
        FolkPose& to = a.runs < 1.0f ? fast : go;
        held.clear();
        { Body b(to, t, who, a.fit); run(b, a); if (over) arms(SceneHands{ b, held, aim, a.level, a.prop }, p); }
        if (a.runs < 1.0f) blend(fast, go, 1.0f - smoothstep01(a.runs));
    }
    if (w <= .001f) return;
    // The hands are full once: with what the pose holds, from half way on.
    std::vector<SceneHeld> first;
    first.swap(held);
    settled(out);
    if (w < .5f) held.swap(first);
    blend(way, out, w);
}

} // namespace pm
