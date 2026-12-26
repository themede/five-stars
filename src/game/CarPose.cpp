// CarPose.cpp - CarFolk's poses, apart from everything that draws: see CarFolk.h.
#include "CarFolk.h"
#include "FolkBody.h"
#include "Traffic.h"
#include "../anim/Seated.h"
#include <algorithm>
#include <cmath>

namespace pm {
using folk::Body;

namespace {
constexpr float kCrown = .198f;                          // from the joint of the skull to the top of it, on the reference body

// An arm that is on the wheel, or somewhere else, or on its way between the two.
void arm(Body& b, int i, const Vec3& bar, const Vec3& along, const Vec3& to, const Vec3& toF, const Vec3& toN, float off, const Vec3& elbow) {
    const HumanRig& r = b.r;
    const float far_ = .985f * (r.upperArmLen + r.forearmLen) + .065f;
    b.grip(i, b.within(i, bar, far_), along, elbow);
    if (off <= .001f) return;
    const Quat h = b.handRot(i);                          // from just how it held the wheel
    const Vec3 f = rotate(h, Vec3(0, -1, 0)), n = rotate(h, Vec3(-Body::sign(i), 0, 0));
    b.reach(i, b.within(i, lerp(bar, to, off), far_ - .02f), normalizeSafe(lerp(f, toF, off), toF), normalizeSafe(lerp(n, toN, off), toN), elbow);
}
} // namespace

float CarFolk::pose(const CarSitter& s, float scale, double seconds, FolkPose& out) {
    FolkWho who;
    who.seed = s.seed; who.scale = scale;
    FolkFit fit;
    Body b(out, (float)std::fmod(seconds, 7200.0) + 10.0f * folk::unit(s.seed, 77), who, fit);
    const HumanRig& r = b.r;
    const float over = r.skel.bindWorldPos[(size_t)r.pelvis].y - r.hipHeight, reach = .985f * (r.upperArmLen + r.forearmLen) + .055f;
    // The rim: which way is up on it, and where the hands are. They go round with the wheels as far as arms go.
    const Vec3 axis = normalize(s.axis), up = normalize(Vec3(0, -axis.z, axis.y)), hub = b.m(s.rim);
    const float flat = std::fabs(axis.y) > .8f ? .35f : 1.0f;                                       // the far side of a bus's wheel is out of reach
    const float turn = flat * clampf(1.6f * s.steer, -.75f, .75f);
    const uint32_t way = folk::mix(s.seed, 0x4A2Du) >> 6;
    const float high = flat * (way % 3 == 0 ? .10f : way % 3 == 1 ? .42f : .75f);                            // a quarter to three, ten to two, higher still
    Vec3 bar[2], tangent[2], ahead[2];
    for (int i = 0; i < 2; ++i) {
        const float straight = i ? high : PI - high, a = straight - turn;
        ahead[i] = hub + b.m((Vec3(std::cos(straight), 0, 0) + up * std::sin(straight)) * s.rimR);
        bar[i] = hub + b.m((Vec3(std::cos(a), 0, 0) + up * std::sin(a)) * s.rimR);
        tangent[i] = (Vec3(-std::sin(a), 0, 0) + up * std::cos(a)) * (i ? 1.0f : -1.0f);
    }
    // Leaning back until the head is under the roof, up again and the seat pushed on as far as the wheel asks for:
    // for a wheel held straight, so that nobody rocks while steering.
    float back = s.lean, slump = .10f + .06f * folk::unit(s.seed, 5), sink = 0.0f, slide = 0.0f, through = 0.0f;
    const float deep = b.m(s.roof - s.hip.y < .64f ? .10f : .035f);                                 // cushions give a little; a bucket has one down between its sides
    const Vec3 hip = b.m(s.hip);
    for (int k = 0; k < 16; ++k) {
        const float was = back + slump + sink + slide;
        const Quat q = Quat::rotX(-back);
        b.pelvis(hip + Vec3(0, -sink, slide) + rotate(q, Vec3(0, over, 0)), q);
        b.spine(slump + .95f * s.duck, .10f * turn, .012f * folk::wander(b.t, b.seed + 3, .21f));
        through = (b.at(r.head).y + kCrown) * scale + s.hat - s.roof;
        if (s.duck > .02f) through = std::min(through, 0.0f);
        // Not only under the roof: low enough to look out of the window, as long as that takes no lying down.
        const float spare = back < .42f || sink < deep ? .055f : .004f;
        if (through > -spare) {
            const float give = b.m(through + spare + .002f);
            if (sink < deep) sink = std::min(sink + give, deep);
            else if (back < .80f) back = std::min(back + 1.3f * give, .80f);
            else slump = std::min(slump + 1.1f * give, .42f);
        }
        // Nobody leans into the backrest: whoever lies lower than it does has the hips further forward.
        for (const int j : { r.chest, r.upperarm[0], r.upperarm[1] }) {
            const Vec3 p = b.at(j);
            slide += std::max(b.m(s.rest) - s.restLean * (p.y - hip.y) - (p.z - b.m(j == r.chest ? .105f : .075f)), 0.0f);
        }
        if (s.drives) {
            float lack = 0.0f;
            for (int i = 0; i < 2; ++i) lack = std::max(lack, length(ahead[i] - b.at(r.upperarm[i])) - reach + .06f);
            if (lack > .002f && slide < b.m(.30f)) slide = std::min(slide + 1.1f * lack, b.m(.30f));
            else if (lack > .002f && through < -.03f) back = std::max(back - 1.2f * lack, .02f);
            else if (lack > .002f && k < 12) slump = std::min(slump + 1.2f * lack, .42f);
        }
        if (std::fabs(back + slump + sink + slide - was) < 1e-5f) break;
    }
    const float glance = s.drives ? .20f * folk::drift(b.t, b.seed + 41, 4.0f, .7f) + .55f * s.glance + .5f * s.steer : .62f * folk::drift(b.t, b.seed + 41, 6.5f, .8f);
    const bool reads = !s.drives && folk::unit(s.seed, 9) < .35f;
    b.head(reads ? .25f * glance : glance, lerpf((reads ? .42f : .05f) + .05f * folk::wander(b.t, b.seed + 7, .10f), .8f, s.duck));

    for (int i = 0; i < 2; ++i) {
        const float e = Body::sign(i), stagger = s.drives ? (i ? 0.0f : -.10f) : .05f * folk::both(s.seed, 31u + (uint32_t)i);
        const float z = std::max(s.ahead + stagger, s.hip.z + slide * scale + .34f);
        const Vec3 ankle = Vec3(b.m(s.hip.x) + e * b.m(s.drives ? .105f : .085f), b.m(s.floor) + r.ankleHeight, b.m(z));
        const Vec3 to = ankle - b.at(r.thigh[i]);
        const float l = length(to), most = .985f * r.legReach;
        b.leg(i, l > most ? b.at(r.thigh[i]) + to * (most / l) : ankle, s.drives ? -.30f : 0.0f, e * .10f, Vec3(e * .22f, 1.0f, .35f));
    }
    for (int i = 0; i < 2; ++i) {
        const float e = Body::sign(i);
        if (!s.drives) { b.lap(i, (reads ? .72f : .52f) + .12f * folk::unit(b.seed, 61u + (uint32_t)i), reads ? .05f : .02f); continue; }
        const Vec3 elbow(e * .60f, -1.0f, -.30f), shoulder = b.at(r.upperarm[i]);
        const float off = i ? std::max(s.wave, s.shake) : 0.0f;
        // Up beside the mirror, the palm to whoever it is for; or shaken at him.
        const float beat = std::sin(b.t * (s.shake > s.wave ? 11.0f : 6.0f));
        const Vec3 to = shoulder + Vec3(-.08f + .02f * beat, .06f + (s.shake > s.wave ? .045f * beat : 0.0f), .36f);
        arm(b, i, bar[i], tangent[i], to, normalize(Vec3(.05f * beat, 1, .25f)), Vec3(-.1f, 0, 1), off, elbow);
    }
    return through;
}

CarRoom CarFolk::cabRoom() {
    const ChassisSpec sp = carChassis(CarKind::Hatchback);
    const Cockpit pit = cockpitFor(sp.cgHeight, sp.groundClearance, sp.bodyWidth);
    CarRoom r;
    CarSeat s;
    s.hip = pit.hip; s.roof = sp.bodyHeight - sp.cgHeight - .06f;
    s.floor = pit.pedal[1].y - .02f; s.ahead = pit.pedal[1].z + .10f;
    r.seats.push_back(s);
    r.rim = pit.wheelHub; r.axis = rotate(pit.wheelRot, Vec3(0, 0, 1)); r.rimR = pit.wheelRadius;
    return r;
}

float CarFolk::crush(float hour) {
    auto rush = [&](float at, float wide) { const float d = std::min(std::fabs(hour - at), 24.0f - std::fabs(hour - at)); return std::exp(-d * d / (wide * wide)); };
    return clampf(.13f + .62f * rush(8.4f, 1.6f) + .62f * rush(17.8f, 2.0f) + .32f * rush(13.0f, 4.5f), 0.0f, .92f);
}

} // namespace pm
