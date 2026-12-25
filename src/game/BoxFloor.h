// =============================================================================
//  BoxFloor.h - the top of a box that never moves is a floor too.
//
//  The player's ground was the terrain, and the lid of a crate that can be
//  pushed (LooseWorld). A wall, a container or a planter was only something to
//  walk into: whoever got on top of one dropped straight through it. Here the
//  same boxes answer for the height under a pair of feet.
//
//  Only for somebody who is already up there. From the ground a box is still a
//  wall: `heel` is how far under its top the feet may be and still be on it, the
//  same 12 cm Crowd::pushOutOfWorld and WallMeet let go of a body at.
// =============================================================================
#pragma once
#include <cmath>
#include <vector>
#include "Crowd.h"

namespace pm {

// The highest top at (x, z) that is no higher than `feetY + heel`, or -1e9.
inline float boxFloorAt(const std::vector<Obstacle>& boxes, float x, float z, float feetY, float heel = 0.12f) {
    float best = -1.0e9f;
    for (const Obstacle& o : boxes) {
        if (o.half.x <= 0.05f || o.half.z <= 0.05f) continue;
        if (o.center.y + o.half.y <= 0.35f) continue;         // the gait takes that, as in Obstacle::blocksBody
        if (std::fabs(x - o.center.x) > o.half.x || std::fabs(z - o.center.z) > o.half.z) continue;
        const float top = o.center.y + o.half.y;
        if (top <= feetY + heel && top > best) best = top;
    }
    return best;
}

// The same, for whoever asks through a function pointer (Knockdown::setLidQuery).
struct BoxFloor {
    const std::vector<Obstacle>* boxes = nullptr;
    float feetY = 0.0f;              // of the body that asks, kept up to date by the caller
    float at(float x, float z, float heel = 0.12f) const {
        return boxes ? boxFloorAt(*boxes, x, z, feetY, heel) : -1.0e9f;
    }
};

} // namespace pm
