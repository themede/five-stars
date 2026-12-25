// FleetContact.cpp - the player's car against a bus. Apart from CityFleet.cpp, so
// that a test of the fleet need not link the car.
#include "CityFleet.h"
#include "../vehicle/Chassis.h"
#include <algorithm>
#include <cmath>

namespace pm {

bool holdOffFleet(Vehicle& v, const FleetPose& p) {
    const Vec3 c = v.position();
    const float feet = c.y - v.spec.cgHeight;
    if (feet > p.pos.y + p.height || feet + 1.4f < p.pos.y) return false;
    const Vec3 f = rotate(v.rotation(), Vec3(0, 0, 1)), flat = normalizeSafe(Vec3(f.x, 0, f.z), Vec3(0, 0, 1));
    BoxTouch t;
    if (!boxesTouch(c, flat, 0.5f * v.spec.bodyLength, 0.5f * v.spec.bodyWidth, p.pos, p.forward(), p.halfLength, p.halfWidth, t)) return false;
    v.nudge(t.normal * std::min(t.depth, 0.4f));
    const Vec3 rel = v.velocity() - p.forward() * p.speed;
    const float into = -dot(rel, t.normal);
    if (into <= 0.0f) return true;
    const Vec3 slide = Vec3(rel.x, 0, rel.z) + t.normal * into;
    const Vec3 at(t.point.x, c.y, t.point.z);
    // Bodywork crumples: a hard blow gives little back, a touch none.
    v.addImpulse((t.normal * (into * 1.08f) - normalizeSafe(slide, Vec3()) * std::min(0.2f * into, length(slide))) * v.spec.mass,
                 lerp(c, at, into > 2.0f ? 0.35f : 0.1f));
    if (into > 0.8f) v.noteContact(at, t.normal, rel, 0.5f * v.spec.mass * into * into, into, 0.6f);
    return true;
}

} // namespace pm
