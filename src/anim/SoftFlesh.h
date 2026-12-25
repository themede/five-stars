// =============================================================================
//  SoftFlesh.h - belly, breast, buttocks, thighs, upper arms and cheeks lag
//  behind the bones they hang on.
//
//  Eleven zones. Each is one mass on a damped spring, hung at a point of the
//  bind pose on one bone, and driven by nothing but the way that point moves in
//  the world: a step, a landing, a fall and a blow need no code of their own.
//  The vertex shaders read the result out of the bone palette and move every
//  vertex near a zone (living.hlsli, softFlesh), the skin and the cloth alike.
//
//    FleshBody body = fleshBody(shape, female);      // when the body changes
//    flesh.update(body, bones, count, dt);           // once a frame, near people only
//    gfx.setBones(bones, n, hair, hands, face, &flesh.pose());
//
//  The step is the exact solution of the spring over dt with the bone moving
//  evenly inside it, so no frame rate can make it run away.
//  How it was tuned: docs/anatomy/living.md.
// =============================================================================
#pragma once
#include <cstdint>
#include "../core/Math.h"
#include "BodyShape.h"

namespace pm {

// Side 0 is the left one, at -x, as in HumanRig.
enum FleshZone : uint8_t { kBelly, kBreastL, kBreastR, kButtockL, kButtockR, kThighL, kThighR, kArmL, kArmR, kCheekL, kCheekR, kFleshZones };

// Where a zone is in the bind pose. living.hlsli has the same table; tests/soft_flesh.cpp compares them.
struct FleshPlace { int bone; Vec3 at, radius; };
const FleshPlace& fleshPlace(int zone);
// From the middle of a zone, 1 is its edge. What lies further out than the middle, belly, breast and buttock of a stout
// body above all, belongs to it however far it stands out: there the reach along z does not count.
Vec3 fromZone(const Vec3& at, const Vec3& radius, const Vec3& p);
// d/dp of half the square of fromZone(): none where the distance has stopped counting.
Vec3 zoneSlope(const Vec3& at, const Vec3& radius, const Vec3& p);

constexpr float kFleshRange = 0.048f;            // metres, the most a packed offset can say

// What the shaders read: eleven offsets of ten bits an axis, in the bind frame. All zero: no flesh moves.
struct FleshPose {
    uint32_t zone[kFleshZones] = {};
    uint32_t on = 0;                             // 0 off, else 1 + a thousandth for every .001 the belly is wider
    static uint32_t pack(const Vec3& metres);
    static Vec3 unpack(uint32_t bits);
};

// How the flesh of one person hangs.
struct FleshBody {
    struct Zone { float hertz = 8, damping = .5f, gain = 0, limit = 0; } zone[kFleshZones];
    float wide = 1;                              // of the belly: the trunk of a stout body is wider than the zone was drawn
};
// `hold` 0 .. 1: how firmly the clothes keep it (a T-shirt .2, a buttoned coat .7).
// `tense` per zone [kFleshZones], 0 .. 1, or null: what hangs on a tense muscle does not swing (MuscleWork::zones).
// `age` in years: from fifty on the skin holds less and everything hangs a little looser.
FleshBody fleshBody(const FigureShape& shape, float female, float hold = .25f, const float* tense = nullptr, float age = 30);

class SoftFlesh {
public:
    // `bones`: the skinning palette, bind to world. Does nothing at dt <= 0.
    // `water` 1: he floats, and so does his fat.
    void update(const FleshBody& body, const Mat4* bones, int count, float dt, float water = 0);
    void reset() { *this = SoftFlesh{}; }
    const FleshPose& pose() const { return m_pose; }
    Vec3 offset(int zone) const { return m_out[zone]; }      // metres of the bind frame

private:
    struct Mass { Vec3 lag, speed, at, move; };              // lag behind the bone and its rate, world; where the bone was, how fast it went
    Mass m_mass[kFleshZones];
    Vec3 m_out[kFleshZones];
    FleshPose m_pose;
    int m_seen = 0;                                          // frames since the last jump of the picture: 0 no place yet, 1 no speed yet
};

} // namespace pm
