#include "Hearing.h"
#include <cmath>

namespace pm {
namespace {

bool pointInAabb(const Vec3& p, const Vec3& mn, const Vec3& mx) {
    return p.x >= mn.x && p.x <= mx.x &&
           p.y >= mn.y && p.y <= mx.y &&
           p.z >= mn.z && p.z <= mx.z;
}

// Segment a->b against an AABB. Endpoints sit at t = 0 and t = 1.
bool segmentHitsAabb(const Vec3& a, const Vec3& b, const Vec3& mn, const Vec3& mx) {
    const Vec3 d = b - a;
    float tmin = 0.0f, tmax = 1.0f;
    const float ao[3] = { a.x, a.y, a.z };
    const float dd[3] = { d.x, d.y, d.z };
    const float lo[3] = { mn.x, mn.y, mn.z };
    const float hi[3] = { mx.x, mx.y, mx.z };
    for (int i = 0; i < 3; ++i) {
        if (std::fabs(dd[i]) < 1e-8f) {
            if (ao[i] < lo[i] || ao[i] > hi[i]) return false;
            continue;
        }
        const float inv = 1.0f / dd[i];
        float t1 = (lo[i] - ao[i]) * inv;
        float t2 = (hi[i] - ao[i]) * inv;
        if (t1 > t2) { const float tmp = t1; t1 = t2; t2 = tmp; }
        if (t1 > tmin) tmin = t1;
        if (t2 < tmax) tmax = t2;
        if (tmin > tmax) return false;
    }
    return true;
}

} // namespace

float hearOcclusion(const Vec3& source, const Vec3& ear,
                    const HearWall* walls, int count) {
    if (!walls || count <= 0) return 1.0f;
    // A zero-length query is "I am the bang": nothing to occlude.
    if (lengthSq(ear - source) < 1.0e-6f) return 1.0f;

    float open = 1.0f;
    for (int i = 0; i < count && open > 1.0e-4f; ++i) {
        const HearWall& w = walls[i];
        // Kerbs and low crates do not stop a sound.
        if (w.half.y < 0.45f) continue;
        const Vec3 mn = w.center - w.half;
        const Vec3 mx = w.center + w.half;
        const bool srcIn = pointInAabb(source, mn, mx);
        const bool earIn = pointInAabb(ear, mn, mx);
        if (srcIn && earIn) continue;                 // same room
        if (!segmentHitsAabb(source, ear, mn, mx)) continue;
        open *= saturate(1.0f - w.absorb);
    }
    return open;
}

} // namespace pm
