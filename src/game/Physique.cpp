#include "Physique.h"

namespace pm {

// BMI at an average build, and how far a build moves it. 23 is the middle of
// the healthy band; +-1 build lands on 18 and 28, which is the range you
// actually see walking down a street.
static const float kBmiMid    = 23.0f;
static const float kBmiSpread = 5.0f;

Physique makePhysique(float height, float build) {
    Physique p;
    p.height = clampf(height, 1.35f, 2.10f);
    p.build  = clampf(build, -1.4f, 1.6f);
    p.mass   = (kBmiMid + kBmiSpread * p.build) * sq(p.height);
    return p;
}

Physique randomPhysique(uint32_t& rng) {
    auto next = [&rng]() {
        rng = rng * 1664525u + 1013904223u;
        return (float)((rng >> 8) & 0xFFFFFF) / 16777216.0f;
    };
    // Two rolls averaged is close enough to a bell curve, and it cannot throw
    // a 2.4 m outlier the way a real normal can.
    auto bell = [&next]() { return (next() + next() - 1.0f); };   // -1..1, peaked at 0

    const float height = 1.740f + bell() * 0.135f;    // ~1.60 .. 1.88, a few outside
    const float build  = bell() * 1.1f;
    return makePhysique(height, build);
}

} // namespace pm
