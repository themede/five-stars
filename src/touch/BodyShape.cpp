// See BodyShape.h.
#include "BodyShape.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {

// Measured, not chosen: tests/touch_shape_fit.cpp looks for the capsules whose
// union is nearest to the skin of the four people the game draws, standing and
// with the limbs bent. Metres on the reference rig, in the frame of the part's
// bone, for the middle and the left side: `a` from the part's own joint, `b`
// from the joint it reaches to. The trunk is wider than it is deep, so its
// three lie ACROSS the body, both ends measured from the part's own joint.
struct Fit { Vec3 a, b; float r; BodyZone zone; };
const Fit kFit[10] = {
    { Vec3(-0.054f,  0.050f, -0.006f), Vec3(0.054f,  0.050f, -0.006f), 0.118f, BodyZone::Pelvis },
    { Vec3(-0.041f,  0.118f,  0.007f), Vec3(0.041f,  0.118f,  0.007f), 0.128f, BodyZone::Belly },
    { Vec3(-0.034f, -0.003f,  0.007f), Vec3(0.034f, -0.003f,  0.007f), 0.147f, BodyZone::Chest },
    { Vec3( 0.000f,  0.000f, -0.002f), Vec3(0.000f, -0.056f, -0.010f), 0.082f, BodyZone::Head },
    { Vec3(-0.002f, -0.040f, -0.003f), Vec3(0.001f,  0.001f, -0.001f), 0.057f, BodyZone::UpperArm },
    { Vec3(-0.004f, -0.004f, -0.002f), Vec3(0.004f,  0.040f,  0.003f), 0.053f, BodyZone::Forearm },
    { Vec3(-0.006f, -0.045f,  0.006f), Vec3(0.031f,  0.056f,  0.006f), 0.038f, BodyZone::Hand },
    { Vec3( 0.005f,  0.019f, -0.015f), Vec3(-0.002f, 0.040f,  0.013f), 0.096f, BodyZone::Thigh },
    { Vec3( 0.001f, -0.031f, -0.008f), Vec3(-0.003f, -0.021f, -0.013f), 0.065f, BodyZone::Shin },
    { Vec3( 0.001f, -0.024f, -0.004f), Vec3(-0.001f, 0.012f,  0.010f), 0.049f, BodyZone::Foot } };

// The same capsule on somebody else's flesh (BodyPlan::flesh).
void capOf(const HumanRig& rig, const Pose& pose, int i, TouchCap& c) {
    const Part p = (Part)i;
    const Fit& f = kFit[i < 4 ? i : 4 + (i - 4) / 2];
    Vec3 k = rig.plan.at(f.zone);
    if (f.zone == BodyZone::Belly) k = (k + rig.plan.at(BodyZone::Waist)) * 0.5f;
    const size_t from = (size_t)partBone(rig, p);
    const Quat& q = pose.worldRot[from];
    Vec3 a = f.a * k, b = f.b * k;
    if (i < 3) {
        c.r = f.r * k.z;                                        // as deep as they are
        b.x = std::max((f.b.x + f.r) * k.x - c.r, 0.0f);        // and as wide
        a.x = -b.x;
        c.a = pose.worldPos[from] + rotate(q, a);
        c.b = pose.worldPos[from] + rotate(q, b);
        return;
    }
    c.r = f.r * 0.5f * (k.x + (p >= Part::FootL ? k.y : k.z));
    if (i >= 4 && (i & 1)) { a.x = -a.x; b.x = -b.x; }
    c.a = pose.worldPos[from] + rotate(q, a);
    c.b = pose.worldPos[(size_t)partEndBone(rig, p)] + rotate(q, b);
    if (p == Part::HandL || p == Part::HandR) {
        // Melee brings the last bone of a closed hand in to the knuckles (cfg.clench).
        // An open hand is a flat thing with its ball in the palm; a fist is a ball
        // right behind the knuckles, on the line of the forearm.
        const size_t end = (size_t)partEndBone(rig, p);
        const float full = std::max(rig.skel.boneLength((int)end), 1e-4f);
        const float shut = saturate((1.0f - length(pose.localPos[end]) / full) * 4.0f);
        if (shut > 0.0f) c.b = lerp(c.b, pose.worldPos[end] + rotate(q, Vec3(0.0f, c.r, 0.0f)), shut);
    }
}

void closest(const TouchCap& x, const TouchCap& y, Vec3& px, Vec3& py) {
    const Vec3 d1 = x.b - x.a, d2 = y.b - y.a, r = x.a - y.a;
    const float a = std::max(dot(d1, d1), 1e-9f), e = std::max(dot(d2, d2), 1e-9f);
    const float f = dot(d2, r), c = dot(d1, r), b = dot(d1, d2);
    const float den = a * e - b * b;
    float s = den > 1e-9f ? clampf((b * f - c * e) / den, 0.0f, 1.0f) : 0.0f;
    float t = (b * s + f) / e;
    if (t < 0.0f)      { t = 0.0f; s = clampf(-c / a, 0.0f, 1.0f); }
    else if (t > 1.0f) { t = 1.0f; s = clampf((b - c) / a, 0.0f, 1.0f); }
    px = x.a + d1 * s;
    py = y.a + d2 * t;
}

TouchContact meet(const TouchCap& x, const TouchCap& y, Part a, Part b) {
    Vec3 p, q;
    closest(x, y, p, q);
    TouchContact c;
    c.a = a; c.b = b;
    const Vec3 d = p - q;
    const float len = length(d);
    c.normal = len > 1e-5f ? d * (1.0f / len) : Vec3(0, 0, 1);
    c.depth = x.r + y.r - len;
    c.point = q + c.normal * (y.r - 0.5f * c.depth);
    return c;
}

} // namespace

void shapeFromPose(const HumanRig& rig, const Pose& pose, BodyShape& out) {
    out.lo = Vec3(1e9f, 1e9f, 1e9f);
    out.hi = Vec3(-1e9f, -1e9f, -1e9f);
    for (int i = 0; i < kPartCount; ++i) {
        TouchCap& c = out.cap[i];
        capOf(rig, pose, i, c);
        out.lo = Vec3(std::min(out.lo.x, std::min(c.a.x, c.b.x) - c.r),
                      std::min(out.lo.y, std::min(c.a.y, c.b.y) - c.r),
                      std::min(out.lo.z, std::min(c.a.z, c.b.z) - c.r));
        out.hi = Vec3(std::max(out.hi.x, std::max(c.a.x, c.b.x) + c.r),
                      std::max(out.hi.y, std::max(c.a.y, c.b.y) + c.r),
                      std::max(out.hi.z, std::max(c.a.z, c.b.z) + c.r));
    }
}

TouchContact touchCaps(const TouchCap& a, const TouchCap& b) { return meet(a, b, Part::Chest, Part::Chest); }

int touchBodies(const BodyShape& a, const BodyShape& b, float margin,
                TouchContact* out, int max) {
    if (max <= 0 ||
        a.lo.x > b.hi.x + margin || b.lo.x > a.hi.x + margin ||
        a.lo.y > b.hi.y + margin || b.lo.y > a.hi.y + margin ||
        a.lo.z > b.hi.z + margin || b.lo.z > a.hi.z + margin) return 0;
    int n = 0;
    for (int i = 0; i < kPartCount; ++i)
        for (int j = 0; j < kPartCount; ++j) {
            const TouchContact c = meet(a.cap[i], b.cap[j], (Part)i, (Part)j);
            if (c.depth <= -margin) continue;
            if (n == max && c.depth <= out[n - 1].depth) continue;
            int k = n < max ? n++ : n - 1;
            for (; k > 0 && out[k - 1].depth < c.depth; --k) out[k] = out[k - 1];
            out[k] = c;
        }
    return n;
}

TouchContact nearestTouch(const BodyShape& a, const BodyShape& b) {
    TouchContact best;
    best.depth = -1e9f;
    for (int i = 0; i < kPartCount; ++i)
        for (int j = 0; j < kPartCount; ++j) {
            const TouchContact c = meet(a.cap[i], b.cap[j], (Part)i, (Part)j);
            if (c.depth > best.depth) best = c;
        }
    return best;
}

TouchContact touchBall(const BodyShape& b, const Vec3& centre, float radius) {
    const TouchCap ball = { centre, centre, radius };
    TouchContact best;
    best.depth = -1e9f;
    for (int j = 0; j < kPartCount; ++j) {
        const TouchContact c = meet(ball, b.cap[j], Part::HandR, (Part)j);
        if (c.depth > best.depth) best = c;
    }
    return best;
}

bool sweepBall(const BodyShape& b, const Vec3& from, const Vec3& to, float radius,
               float& t, TouchContact& at) {
    // Conservative advancement: the gap to the body is never more than the
    // ball can cross, so stepping by the gap cannot jump over anything.
    const float len = length(to - from);
    if (!std::isfinite(len)) return false;      // a fist that is not a number hits nobody
    float s = 0.0f;
    for (int i = 0; i < 64; ++i) {
        at = touchBall(b, len > 0.0f ? from + (to - from) * (s / len) : from, radius);
        if (!std::isfinite(at.depth)) return false; // nor is anybody without a body hit
        if (at.depth >= -0.0005f) { t = len > 0.0f ? s / len : 0.0f; return true; }
        s += -at.depth;
        if (s > len) return false;
    }
    t = s / std::max(len, 1e-6f);
    return true;
}

} // namespace pm
