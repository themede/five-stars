// =============================================================================
//  WallDemo.h - for `-walldemo`: somewhere near the spawn with a real thing to
//  run into and nothing else on the way. Pictures only, nobody plays through it.
// =============================================================================
#pragma once
#include <vector>
#include "Crowd.h"

namespace pm {

// kind 0 a building, 1 a post or a bollard, 2 the end of a bench, 3 the broad side of
// something low (a bench, a planter, a table), 4 a planter. `degrees` off
// square. False: there is none about.
inline bool wallDemoSpot(const std::vector<Obstacle>& obs, const Vec3& from, int kind, float degrees,
                         float run, Vec3& start, Vec3& dir) {
    float best = 1.0e9f;
    for (const Obstacle& o : obs) {
        if (!o.blocksBody()) continue;
        const float lo = std::min(o.half.x, o.half.z), hi = std::max(o.half.x, o.half.z);
        const bool fits = kind == 0 ? (hi > 4.0f && o.half.y > 1.8f)
                        : kind == 1 ? (hi < 0.30f && o.half.y > 0.40f)
                        : kind == 2 ? (lo > 0.15f && lo < 0.50f && hi > 0.7f && hi < 1.8f && o.half.y < 0.60f)
                        : kind == 3 ? (lo > 0.15f && hi > 0.7f && hi < 1.8f && o.half.y > 0.35f && o.half.y < 0.50f)
                                    : (lo > 0.7f && hi < 1.8f && o.half.y < 0.35f);
        if (!fits) continue;
        for (int f = 0; f < 4; ++f) {
            const Vec3 n = f == 0 ? Vec3(1, 0, 0) : f == 1 ? Vec3(-1, 0, 0) : f == 2 ? Vec3(0, 0, 1) : Vec3(0, 0, -1);
            const float out = f < 2 ? o.half.x : o.half.z;
            if (kind == 2 && out < hi - 0.01f) continue;
            if (kind == 3 && out > lo + 0.01f) continue;
            const Vec3 at = Vec3(o.center.x, 0, o.center.z) + n * out;
            const Vec3 d = rotate(Quat::rotY(degrees * DEG2RAD), -n), s = at - d * run;
            if (lengthXZ(s - from) >= best) continue;
            bool clear = true;
            for (const Obstacle& p : obs) {
                if (&p == &o || !p.blocksBody()) continue;
                // The way in, and two metres on along the face.
                for (float t = 0.0f; t < run + 2.0f && clear; t += 0.25f) {
                    const Vec3 q = t < run - 0.3f ? s + d * t : at + n * 0.3f + projectOnPlane(d, n) * (t - run + 0.3f);
                    clear = std::fabs(q.x - p.center.x) > p.half.x + 0.45f || std::fabs(q.z - p.center.z) > p.half.z + 0.45f;
                }
                if (!clear) break;
            }
            if (!clear) continue;
            best = lengthXZ(s - from);
            start = s;
            dir = d;
        }
    }
    return best < 1.0e8f;
}

} // namespace pm
