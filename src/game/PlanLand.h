// =============================================================================
//  PlanLand.h - for the services, the incidents and the trade, who think on the flat plan.
//
//  Inside them the ground is y = 0 and a height is one over the ground underfoot. What
//  comes in is put down on the plan once (landDown), what goes out is put back on the hill
//  where it stands (landUp). Nothing is touched with the relief off, or under the ground.
// =============================================================================
#pragma once
#include <cmath>
#include "CityEvents.h"
#include "../world/LandHeight.h"

namespace pm {

inline float landAt(const Vec3& p) { return Land::floor && p.y > -0.6f ? Land::floorAt(p.x, p.z) : 0.0f; }
inline Vec3 landUp(Vec3 p) { if (Land::floor) p.y += landAt(p); return p; }
inline Vec3 landDown(Vec3 p) { if (Land::floor) p.y -= landAt(p); return p; }
// How somebody goes, over the plan: a climb is the street's, not his own.
inline Vec3 landWay(const Vec3& plan, Vec3 v) { if (Land::street && std::fabs(plan.y) < .5f && Land::streetAt(plan.x, plan.z) > 0.0f) v.y = 0.0f; return v; }

// `lies`: a car, a rope, a jet, which follows the slope. All else stays upright.
inline void landUp(Mat4& m, bool lies = false) {
    if (!Land::floor || m.m[3][1] <= -0.6f) return;
    const float x = m.m[3][0], z = m.m[3][2];
    m.m[3][1] += Land::floorAt(x, z);
    if (lies) for (int i = 0; i < 3; ++i) m.m[i][1] += Land::gradeAt(x, z, Vec3(m.m[i][0], 0, m.m[i][2]));
}
inline void landUp(WagonState& k) {
    if (landAt(k.pos) == 0.0f) return;
    k.pitch += std::atan(Land::gradeAt(k.pos.x, k.pos.z, Vec3(std::sin(k.yaw), 0, std::cos(k.yaw))));
    k.lean -= std::atan(Land::gradeAt(k.pos.x, k.pos.z, Vec3(std::cos(k.yaw), 0, -std::sin(k.yaw))));
    k.pos = landUp(k.pos); k.tpos = landUp(k.tpos);
}
inline void landUp(EventScene& s) {
    if (!Land::floor) return;
    for (EventPerson& p : s.people) p.pos = landUp(p.pos);
    for (EventPiece& p : s.things) landUp(p.at, p.what == EventThing::Rope || p.what == EventThing::Jet || p.what == EventThing::Hose);
    for (EventWagon& w : s.wagons) landUp(w.state);
    for (EventPuff& p : s.puffs) p.pos = landUp(p.pos);
    for (EventLight& l : s.lights) l.pos = landUp(l.pos);
    for (EventNoise& n : s.noise) n.pos = landUp(n.pos);
    for (EventBang& b : s.bangs) b.pos = landUp(b.pos);
    for (EventSolid& b : s.solids) b.centre = landUp(b.centre);
}

} // namespace pm
