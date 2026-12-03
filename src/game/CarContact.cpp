#include "CarContact.h"

namespace pm {
namespace {

// The car's own frame in the ground plane. Right is the same handedness the
// traffic and the characters use: forward (sin y, 0, cos y), right (cos y, 0, -sin y).
struct Frame {
    Vec3 f, r;
};

Frame frameOf(const VehicleSense& c) {
    Frame fr;
    fr.f = normalizeSafe(Vec3(c.fwd.x, 0.0f, c.fwd.z), Vec3(0, 0, 1));
    fr.r = Vec3(fr.f.z, 0.0f, -fr.f.x);
    return fr;
}

} // namespace

Vec3 carPointVel(const VehicleSense& c, const Vec3& at) {
    // Spin about +Y by yawRate: d(point)/dt = w x r, which in the ground plane
    // is (w r.z, 0, -w r.x) for the yaw convention everybody here shares.
    const float rx = at.x - c.pos.x, rz = at.z - c.pos.z;
    return Vec3(c.bodyVel.x + c.yawRate * rz, 0.0f, c.bodyVel.z - c.yawRate * rx);
}

bool carTouch(const VehicleSense& c, const Vec3& feet, const Vec3& bodyVel,
              float radius, float skin, float dt, CarTouch& out) {
    const Frame fr = frameOf(c);
    const Vec3  rel(feet.x - c.pos.x, 0.0f, feet.z - c.pos.z);
    const float want = radius + skin;
    const float hw = c.halfWidth, hl = c.halfLength;

    // Cheap reject: further than the corner plus the body.
    if (lengthXZ(rel) > std::sqrt(hw * hw + hl * hl) + want) return false;

    const float x = dot(rel, fr.r), z = dot(rel, fr.f);
    const float cx = clampf(x, -hw, hw), cz = clampf(z, -hl, hl);
    const float dx = x - cx, dz = z - cz;
    const float d = std::sqrt(dx * dx + dz * dz);

    float nx = 0.0f, nz = 0.0f, px = cx, pz = cz, push = 0.0f;
    if (d > 1.0e-4f) {
        // Outside the box: the nearest point of it is the contact, and the
        // body only has to be put back on the far side of the skin.
        if (d >= want) return false;
        nx = dx / d;
        nz = dz / d;
        push = want - d;
    } else {
        // The centre is inside. Where was it a frame ago, relative to the car?
        // The car's skin went one way and the body the other; undoing that one
        // frame finds the face it crossed, which is the face it came in by.
        const Vec3 pv = carPointVel(c, c.pos + fr.r * x + fr.f * z);
        const Vec3 vr = bodyVel - pv;
        const float step = clampf(dt, 1.0f / 480.0f, 1.0f / 15.0f);
        const float ox = x - dot(vr, fr.r) * step;
        const float oz = z - dot(vr, fr.f) * step;
        const bool outX = std::fabs(ox) > hw, outZ = std::fabs(oz) > hl;

        bool viaSide;             // true: out through a flank (x), false: an end (z)
        float side;               // which one of the pair
        if (outX || outZ) {
            // Fraction of the frame at which each slab was entered; the later
            // entry is the face the body actually crossed.
            const float ex = outX ? (std::fabs(ox) - hw) / std::max(std::fabs(ox - x), 1.0e-5f)
                                  : -1.0f;
            const float ez = outZ ? (std::fabs(oz) - hl) / std::max(std::fabs(oz - z), 1.0e-5f)
                                  : -1.0f;
            viaSide = ex >= ez;
            side = viaSide ? signf(ox) : signf(oz);
        } else {
            // It was already inside a frame ago (spawned there, or the car was
            // placed on top of somebody). The nearest face is the only guess.
            viaSide = (hw - std::fabs(x)) < (hl - std::fabs(z));
            side = viaSide ? signf(x) : signf(z);
        }
        if (viaSide) {
            nx = side;
            px = side * hw;
            pz = z;
            push = side * (hw + want) - x;
        } else {
            nz = side;
            px = x;
            pz = side * hl;
            push = side * (hl + want) - z;
        }
        push = std::fabs(push);
    }

    out.normal = fr.r * nx + fr.f * nz;
    out.push = out.normal * push;
    out.point = Vec3(c.pos.x, feet.y, c.pos.z) + fr.r * px + fr.f * pz;
    out.skinVel = carPointVel(c, out.point);
    out.depth = push;
    out.arriving = dot(out.skinVel, out.normal);
    out.walkingIn = -dot(Vec3(bodyVel.x, 0.0f, bodyVel.z), out.normal);
    out.closing = std::max(0.0f, out.arriving + out.walkingIn);
    return true;
}

float carTimeToContact(const VehicleSense& c, const Vec3& feet, const Vec3& bodyVel,
                       float radius, float horizon) {
    const Frame fr = frameOf(c);
    const Vec3  rel(feet.x - c.pos.x, 0.0f, feet.z - c.pos.z);
    // The box grown by the body. Its corners are square rather than rounded,
    // which errs by a few centimetres on the side of stepping wide.
    const float hw = c.halfWidth + radius, hl = c.halfLength + radius;
    const float x = dot(rel, fr.r), z = dot(rel, fr.f);
    if (std::fabs(x) <= hw && std::fabs(z) <= hl) return 0.0f;

    const Vec3 w(bodyVel.x - c.bodyVel.x, 0.0f, bodyVel.z - c.bodyVel.z);
    const float wx = dot(w, fr.r), wz = dot(w, fr.f);

    // Slab test on the ray (x, z) + t (wx, wz).
    float t0 = 0.0f, t1 = horizon;
    auto slab = [&](float o, float v, float h) -> bool {
        if (std::fabs(v) < 1.0e-5f) return std::fabs(o) <= h;
        float a = (-h - o) / v, b = (h - o) / v;
        if (a > b) std::swap(a, b);
        t0 = std::max(t0, a);
        t1 = std::min(t1, b);
        return t0 <= t1;
    };
    if (!slab(x, wx, hw) || !slab(z, wz, hl)) return horizon + 1.0f;
    return t0;
}

} // namespace pm
