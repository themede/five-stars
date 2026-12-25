// person.h - all regions put together in the one right order. Owner: the lead session.
#pragma once
#include "anatomy.h"
#include "skull.h"
#include "trunk.h"
#include "arm.h"
#include "leg.h"
#include "face.h"
#include "skin.h"
namespace anat {
enum Region { kAll = 0, kSkull, kTrunk, kArm, kLeg, kFace };
// A person by number: the same seed is the same person on every computer. Seed 0
// is the typical one. What goes together in real people goes together here: a big
// head is big all round, a heavy skeleton shows in brow, jaw and hands. The shares
// are guesses from general knowledge, to be checked in the review (PLAN.md, section 8).
inline Who personWho(uint32_t seed, bool female) {
    Who w; w.female = female; if (!seed) return w;
    uint64_t s = seed*0x9E3779B97F4A7C15ull;
    auto uni = [&] { uint64_t z = (s += 0x9E3779B97F4A7C15ull); z = (z ^ (z >> 30))*0xBF58476D1CE4E5B9ull; z = (z ^ (z >> 27))*0x94D049BB133111EBull; return (float)(((z ^ (z >> 31)) >> 40) + .5)/16777216.f; };
    auto nrm = [&] { const float a = uni(), b = uni(); return clampf(std::sqrt(-2*std::log(a))*std::cos(2*kPi*b), -2.5f, 2.5f); };
    const float size = nrm(), heavy = nrm(); auto mix = [&](float common, float share) { return clampf(common*share + nrm()*std::sqrt(1 - share*share), -2.5f, 2.5f); };
    Variation& v = w.v;
    for (float* f : { &v.headLength, &v.headWidth, &v.headHeight, &v.faceLength, &v.cheekWidth }) *f = mix(size, .4f);
    for (float* f : { &v.brow, &v.jawWidth, &v.jawAngle, &v.boneThick, &v.hands, &v.feet }) *f = mix(heavy, .5f);
    for (float* f : { &v.forehead, &v.chin, &v.eyeSpacing, &v.socketHeight, &v.bite, &v.noseLength, &v.noseWidth, &v.noseBridge, &v.noseTip, &v.eyeSize, &v.eyeTilt, &v.lidFold,
                      &v.lips, &v.mouthWidth, &v.earSize, &v.ribDepth, &v.ribWidth, &v.waist, &v.pelvis, &v.calf, &v.buttocks, &v.breast, &v.belly, &v.noseBend, &v.jawShift, &v.eyeLevel, &v.cheekUneven }) *f = nrm();
    const float fit = .42f + .17f*mix(heavy, .4f); for (float& m : w.shape.muscle) m = clampf(fit + .06f*nrm(), 0, kMaxMuscle);   // ordinary people; figures come from figureShape()
    w.shape.fat = clampf(.36f + .22f*nrm(), .02f, kMaxFat); w.shape.fatPlace = clampf((female ? .4f : -.4f) + .35f*nrm(), -1, 1);
    w.age = 18 + 57*uni();
    return w;
}
// region: kAll, or one alone while it is being worked on (a face brings its skull).
inline Body person(const Who& w, int region = kAll) {
    Body b; b.who = w; b.rig.build(); landmarks(b);
    auto on = [&](int r) { return region == kAll || region == r || (region == kFace && r == kSkull); };
    if (on(kSkull)) skull::bones(b);
    if (on(kTrunk)) trunk::bones(b);
    if (on(kArm)) arm::bones(b);
    if (on(kLeg)) leg::bones(b);
    if (on(kSkull)) skull::muscles(b);
    if (on(kTrunk)) trunk::muscles(b);
    if (on(kArm)) arm::muscles(b);
    if (on(kLeg)) leg::muscles(b);
    if (on(kFace)) face::soft(b);
    return b;
}
// The two halves of a head are never the same. Regions build an even person and
// mirror it; this moves the finished vertices (bones, eyes, teeth and skin alike)
// by a millimetre or two, so nothing comes apart. Spreads are guesses from
// general knowledge. The seed 0 person stays even.
inline Vec3 uneven(const Body& b, const Vec3& p) {
    const Variation& v = b.who.v; const Vec3 eye = b.at("eye"), chin = b.at("chin");
    auto bump = [](float d, float r) { const float t = saturate(1 - std::fabs(d)/r); return t*t*(3 - 2*t); };
    const float front = saturate((p.z - .01f)/.05f), side = clampf(p.x/.05f, -1, 1); Vec3 q = p;
    const float noseY = lerpf(chin.y, eye.y, .55f);
    q.x += .0009f*v.noseBend*bump(p.y - noseY, .035f)*bump(p.x, .03f)*front;
    q.x += .0010f*v.jawShift*bump(p.y - chin.y, .055f)*saturate((p.z + .02f)/.06f);
    q.y += .0006f*v.eyeLevel*side*bump(p.y - eye.y, .035f)*front;
    q.x += .0008f*v.cheekUneven*std::fabs(side)*bump(p.y - noseY, .045f)*front;
    return q;
}
} // namespace anat
