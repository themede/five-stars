#include "WagonRiders.h"
#include "FolkBody.h"
#include "FolkSpeech.h"
#include "../render/Renderer.h"
#include <algorithm>
#include <cmath>

namespace pm {
using folk::Body;

namespace {
// From the joint of the skull to its middle, on the reference body.
const Vec3 kSkull(0, .088f, .012f);

const char* castFor(const WagonSeat& s) {
    const bool other = (folk::mix(s.seed, 0x51DEu) >> 9) % 3 == 0;
    switch (s.kind) {
    case WagonKind::Motorcycle: return other ? "on her motorcycle" : "on a motorcycle";
    case WagonKind::Scooter:    return other ? "with dinner on her scooter" : "with dinner on a scooter";
    case WagonKind::Courier:    return other ? "in the saddle all day" : "a courier in the saddle";
    case WagonKind::Pedicab:    return s.who.part ? nullptr : "pulling a pedicab";
    case WagonKind::Carriage:   return s.who.part ? nullptr : "the coachman";
    case WagonKind::Refuse:     return s.who.part == 1 ? "a dustman" : "another dustman";
    case WagonKind::FoodTruck:  return "at the hatch";
    default:                    return nullptr;
    }
}
}

int WagonRiders::who(const WagonSeat& s) const {
    if (const char* name = castFor(s)) return town->named(name, folk::mix(s.seed, 5u));
    return town->grown(folk::mix(s.seed, 0x9A55u), moment, s.who.part & 1);
}

Mat4 WagonRiders::pose(const WagonSeat& s, float scale, double seconds, FolkPose& out) {
    const WagonSitter& w = s.who;
    FolkWho who;
    who.seed = s.seed; who.scale = scale;
    FolkFit fit;
    Body b(out, (float)std::fmod(seconds, 7200.0) + 10.0f * folk::unit(s.seed, 77), who, fit);
    const HumanRig& r = b.r;
    // The hands' places go round with the fork.
    Vec3 hand[2], foot[2];
    const Quat fork = Quat::rotY(w.steers ? s.state.steer : 0.0f);
    const Vec3 axis(0, 0, w.forkZ);
    for (int i = 0; i < 2; ++i) { hand[i] = b.m(w.steers ? axis + rotate(fork, w.hand[i] - axis) : w.hand[i]); foot[i] = b.m(w.foot[i]); }
    if (w.pedals) for (int i = 0; i < 2; ++i) {                     // as WagonMove::Lower goes round
        const float a = (i ? 0.0f : PI) - s.state.turn;
        foot[i] = b.m(Vec3(Body::sign(i) * w.apart, w.crank.y + w.rise * std::sin(a), w.crank.z + w.reach * std::cos(a)));
    }
    // The hips are on the saddle; the back leans until the shoulders are over where the figure has them.
    const Vec3 hip = b.m(w.hip), chest = b.m(w.chest);
    const float lean = std::atan2(chest.z - hip.z, std::max(chest.y - hip.y, .05f)), side = std::atan2(hip.x - chest.x, std::max(chest.y - hip.y, .05f));
    const float over = r.skel.bindWorldPos[(size_t)r.pelvis].y - r.hipHeight;
    float back = w.stands ? .25f * lean : .55f * lean, bend = lean - back;
    float more = 0.0f;                                              // as far over as the bars ask for
    for (int k = 0; k < 9; ++k) {
        const Quat q = Quat::rotX(back) * Quat::rotZ(side);
        b.pelvis(hip + rotate(q, Vec3(0, over, 0)), q);
        b.spine(bend, w.steers ? .6f * s.state.steer : 0.0f);          // the shoulders go round with the bars
        const Vec3 now = lerp(b.at(r.upperarm[0]), b.at(r.upperarm[1]), .5f) - hip;
        if (w.steers) more = clampf(more + .7f * (std::max(length(hand[0] - b.at(r.upperarm[0])), length(hand[1] - b.at(r.upperarm[1]))) - .985f * (r.upperArmLen + r.forearmLen) - .060f), 0.0f, .40f);
        bend = clampf(bend + lean + more - std::atan2(now.z, std::max(now.y, .05f)), -.3f, 1.2f);
    }
    // Where they are going, and now and then aside.
    const bool drives = w.part == 0;
    b.head((drives ? .22f : .55f) * folk::drift(b.t, b.seed + 41, drives ? 4.0f : 6.0f, .7f) + (drives ? .5f * s.state.steer : 0.0f), .04f + (w.stands && w.part && s.state.work > .02f ? .25f : 0.0f));
    for (int i = 0; i < 2; ++i) {
        const float e = Body::sign(i);
        if (w.stands) {
            const float gap = b.at(r.thigh[i]).y - foot[i].y;        // a counter's cook has no floor of his own: the legs go straight down
            if (gap < .7f) foot[i] = b.at(r.thigh[i]) - Vec3(-e * .02f, .985f * r.legReach, 0);
            b.leg(i, foot[i], 0.0f, e * .14f, Vec3(e * .15f, 0, 1));
        } else if (w.pedals) {
            // At the bottom of the stroke the heel comes up as far as the leg is short.
            const Vec3 up = b.at(r.thigh[i]) - foot[i];
            const float lack = clampf(length(up) - .985f * r.legReach, 0.0f, .10f);
            foot[i] = foot[i] + normalizeSafe(up, Vec3(0, 1, 0)) * lack;
            b.leg(i, foot[i], .12f + std::asin(lack / .15f) + .18f * std::sin((i ? 0.0f : PI) - s.state.turn), e * .04f, Vec3(e * .10f, .45f, 1));
        } else b.leg(i, foot[i], 0.0f, e * .12f, Vec3(e * .34f, .55f, 1));
    }
    for (int i = 0; i < 2; ++i) {
        const float e = Body::sign(i);
        const Vec3 at = b.within(i, hand[i], .985f * (r.upperArmLen + r.forearmLen) + (w.steers ? .065f : 0.0f));      // a fist on a bar reaches further than a wrist
        if (w.steers) b.grip(i, at, rotate(fork, Vec3(-e, .06f, .10f)), Vec3(e * .75f, -.55f, -.35f));
        else if (s.kind == WagonKind::Refuse) { if (s.state.work > .02f) b.reach(i, at, Vec3(-e * .25f, -.1f, 1), Vec3(-e, .1f, .2f), b.easy(i)); else b.grip(i, at, Vec3(0, 1, 0), b.easy(i)); }
        else if (s.kind == WagonKind::Carriage && drives) b.reach(i, at, Vec3(-e * .25f, 0, 1), Vec3(-e, -.3f, 0), Vec3(e * .6f, -.9f, -.4f));       // the reins
        else if (w.stands) b.reach(i, at, Vec3(-e * .3f, -.05f, 1), Vec3(0, -1, 0), b.easy(i));
        else b.lap(i, .55f + .12f * folk::unit(b.seed, 61u + (uint32_t)i), .03f);
    }
    const Quat h = b.rot(r.head);
    return matFromQuatPos(h, (b.at(r.head) + rotate(h, kSkull)) * scale);
}

bool WagonRiders::sit(const WagonSeat& s, Mat4& hat, bool& bare) {
    if (!folkReal(town) || s.away > reach) return false;
    const int look = who(s);
    const float scale = clampf(town->stature(look, s.seed), .92f, 1.03f);
    const Mat4 place = wagonAt(s.state), skull = pose(s, scale, m_seconds, m_pose);
    hat = matTranslate(-s.who.head) * skull * place;
    bare = town->memberOf(look).wear[town->models()[(size_t)town->modelOf(look)].dress].hat != tfolk::TfHat::None;
    if (m_count >= m_shown.size()) m_shown.resize(m_count + 1);
    Shown& b = m_shown[m_count++];
    const Vec3 d = transformPoint(place, s.who.chest) - m_view.eye;
    const float z = dot(d, m_view.fwd), rad = 1.3f;
    b.away = length(d); b.look = look;
    b.seen = z > -rad && std::fabs(dot(d, m_view.right)) < z * m_view.tanHalf * m_view.aspect + rad * std::sqrt(1.0f + sq(m_view.tanHalf * m_view.aspect))
                      && std::fabs(dot(d, m_view.up)) < z * m_view.tanHalf + rad * std::sqrt(1.0f + sq(m_view.tanHalf));
    if (!b.seen && b.away > 13.0f) { --m_count; return true; }        // nobody sees them, and nobody sees the sticks either
    b.bones.resize((size_t)m_mesh.skel.skinCount());
    folkBones(m_pose, m_mesh, place, b.bones.data());
    return true;
}

WagonSomeone WagonRiders::someone() {
    if (!folkReal(town)) return {};
    return [this](const WagonSeat& s, Mat4& hat, bool& bare) { return sit(s, hat, bare); };
}

void WagonRiders::draw(Renderer& gfx, bool shadowPass, bool shadowMap) const {
    for (size_t i = 0; i < m_count; ++i) {
        const Shown& b = m_shown[i];
        if (shadowMap ? b.away > 13.0f : !b.seen) continue;
        gfx.setBones(b.bones.data(), (int)b.bones.size());
        town->draw(gfx, b.look, b.away, shadowPass);
    }
}

} // namespace pm
