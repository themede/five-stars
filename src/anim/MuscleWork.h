// =============================================================================
//  MuscleWork.h - which muscles pull now, read off the way the bones move.
//
//  Nobody animates this. The weight on each foot, the lever of the knee, the
//  weight and the acceleration of the hands say what a joint has to hold; a
//  bent elbow and a raised heel say how short the muscle is. Out come
//    * twenty bellies that thicken: the vertex shader lifts the skin and the
//      sleeve over them (living.hlsli, muscleBulge), a byte each
//    * how tense every zone of SoftFlesh is: flesh on a working thigh swings less
//
//      MuscleLoad load;                                  // optional: what the bones cannot tell
//      work.update(shape, bones, count, dt, load);
//      flesh.update(fleshBody(shape, sex, hold, work.zones()), bones, count, dt);
//      gfx.setBones(..., &work.pose());
//
//  An estimate, not inverse dynamics: good for what is seen, not for forces.
//  Sources and tuning: docs/anatomy/living.md.
// =============================================================================
#pragma once
#include <cstdint>
#include "../core/Math.h"
#include "BodyShape.h"
#include "SoftFlesh.h"

namespace pm {

// Side 0 is the left one, at -x.
enum MuscleBelly : uint8_t { kBicepsL, kBicepsR, kTricepsL, kTricepsR, kForearmL, kForearmR, kDeltoidL, kDeltoidR,
                             kPecL, kPecR, kQuadL, kQuadR, kGluteL, kGluteR, kCalfL, kCalfR, kHamL, kHamR, kLatL, kLatR, kBellies };

// Where a belly is in the bind pose. living.hlsli has the same table; tests/muscle_work.cpp compares them.
struct BellyPlace { int bone; Vec3 at, radius; MuscleGroup group; float thick; };   // thick: metres it rises on an ordinary body
const BellyPlace& bellyPlace(int belly);

constexpr float kBulgeRange = 0.014f;                    // metres, what a full byte says

struct MusclePose { uint8_t belly[32] = {}; };                // all zero: nothing rises
static_assert(sizeof(MusclePose) == 32 && kBellies <= 32, "the shader reads eight uints");

// What the bones do not show.
struct MuscleLoad {
    float mass = 75.0f;                                  // of the body, kg
    float held[2] = { 0, 0 };                            // kg in each hand
    float grip[2] = { 0, 0 };                            // 0 open .. 1 clenched
    Vec3  push[2];                                       // newtons the world presses on each hand: half his weight up when he hangs
    float carried = 0;                                   // share of the weight that is not on the feet: a seat 1
    float water = 0;                                     // 1: he swims, every hand pushes water
};

class MuscleWork {
public:
    // `bones`: the skinning palette, bind to world.
    // `female` 0 .. 1: the same FigureShape is less muscle and more fat on her, most of all on the arms.
    void update(const FigureShape& shape, const Mat4* bones, int count, float dt, const MuscleLoad& load = MuscleLoad(), float female = 0);
    void reset() { *this = MuscleWork{}; }
    const MusclePose& pose() const { return m_pose; }
    float pull(int belly) const { return m_pull[belly]; }        // 0 slack .. 1 all it has
    float rise(int belly) const { return m_rise[belly]; }        // metres
    const float* zones() const { return m_zone; }                // [kFleshZones], for fleshBody()

private:
    struct Point { Vec3 at, speed, slow; };                      // slow: the speed, smoothed; what is between them is the acceleration
    Vec3 follow(Point& p, const Vec3& now, float dt);
    Point m_hand[2], m_hip, m_foot[2];
    float m_bend[2] = {}, m_open[2] = {};                        // the elbows: angle, and how fast it opens, rad/s
    float m_pull[kBellies] = {}, m_short[kBellies] = {}, m_rise[kBellies] = {}, m_zone[kFleshZones] = {}, m_core = 0;
    MusclePose m_pose;
    int m_seen = 0;
};

} // namespace pm
