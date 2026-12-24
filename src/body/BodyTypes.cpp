// =============================================================================
//  BodyTypes.cpp - the tables of the sixteen parts, and a sense from a pose.
// =============================================================================
#include "BodyTypes.h"

namespace pm {

namespace {

struct PartRow { const char* name; Part parent; float share; };

// Shares of body mass: docs/physics/PLAN.md, 5.2 (phys_ragdoll).
const PartRow kParts[kPartCount] = {
    { "pelvis",     Part::Count,     0.142f  },
    { "belly",      Part::Pelvis,    0.139f  },
    { "chest",      Part::Belly,     0.216f  },
    { "head",       Part::Chest,     0.081f  },
    { "upperarm_l", Part::Chest,     0.028f  },
    { "upperarm_r", Part::Chest,     0.028f  },
    { "forearm_l",  Part::UpperArmL, 0.016f  },
    { "forearm_r",  Part::UpperArmR, 0.016f  },
    { "hand_l",     Part::ForearmL,  0.006f  },
    { "hand_r",     Part::ForearmR,  0.006f  },
    { "thigh_l",    Part::Pelvis,    0.100f  },
    { "thigh_r",    Part::Pelvis,    0.100f  },
    { "shin_l",     Part::ThighL,    0.0465f },
    { "shin_r",     Part::ThighR,    0.0465f },
    { "foot_l",     Part::ShinL,     0.0145f },
    { "foot_r",     Part::ShinR,     0.0145f },
};

// Half the thickness of a part where it would meet the ground, metres on the
// reference body.
float partHalfThickness(Part p) {
    switch (p) {
    case Part::Pelvis: case Part::Belly: case Part::Chest: return 0.11f;
    case Part::Head:   return 0.10f;
    case Part::ThighL: case Part::ThighR: return 0.075f;
    case Part::ShinL:  case Part::ShinR:  return 0.055f;
    case Part::UpperArmL: case Part::UpperArmR: return 0.05f;
    default: return 0.04f;
    }
}

constexpr float kG = 9.81f;

} // namespace

const char* partName(Part p) { return p < Part::Count ? kParts[(int)p].name : "none"; }
Part  partParent(Part p)     { return p < Part::Count ? kParts[(int)p].parent : Part::Count; }
float partMassShare(Part p)  { return p < Part::Count ? kParts[(int)p].share : 0.0f; }

int partBone(const HumanRig& r, Part p) {
    switch (p) {
    case Part::Pelvis:    return r.pelvis;
    case Part::Belly:     return r.spine1;
    case Part::Chest:     return r.chest;
    case Part::Head:      return r.head;
    case Part::UpperArmL: return r.upperarm[0];
    case Part::UpperArmR: return r.upperarm[1];
    case Part::ForearmL:  return r.lowerarm[0];
    case Part::ForearmR:  return r.lowerarm[1];
    case Part::HandL:     return r.hand[0];
    case Part::HandR:     return r.hand[1];
    case Part::ThighL:    return r.thigh[0];
    case Part::ThighR:    return r.thigh[1];
    case Part::ShinL:     return r.calf[0];
    case Part::ShinR:     return r.calf[1];
    case Part::FootL:     return r.foot[0];
    case Part::FootR:     return r.foot[1];
    default:              return -1;
    }
}

int partEndBone(const HumanRig& r, Part p) {
    switch (p) {
    case Part::Pelvis:    return r.spine1;
    case Part::Belly:     return r.spine2;
    case Part::Chest:     return r.neck;
    case Part::Head:      return r.headEnd;
    case Part::UpperArmL: return r.lowerarm[0];
    case Part::UpperArmR: return r.lowerarm[1];
    case Part::ForearmL:  return r.hand[0];
    case Part::ForearmR:  return r.hand[1];
    case Part::HandL:     return r.handEnd[0];
    case Part::HandR:     return r.handEnd[1];
    case Part::ThighL:    return r.calf[0];
    case Part::ThighR:    return r.calf[1];
    case Part::ShinL:     return r.foot[0];
    case Part::ShinR:     return r.foot[1];
    case Part::FootL:     return r.toe[0];
    case Part::FootR:     return r.toe[1];
    default:              return -1;
    }
}

Vec3 partCentre(const HumanRig& r, const Pose& pose, Part p) {
    const auto at = [&](int bone) { return pose.worldPos[(size_t)bone]; };
    switch (p) {
    case Part::Pelvis: return at(r.pelvis);
    case Part::Belly:  return (at(r.spine1) + at(r.spine2)) * 0.5f;
    case Part::Chest:  return (at(r.spine2) + at(r.neck)) * 0.5f;
    case Part::Head:   return (at(r.neck) + at(r.headEnd)) * 0.5f;   // the neck goes with it
    default:           return (at(partBone(r, p)) + at(partEndBone(r, p))) * 0.5f;
    }
}

const char* bodyModeName(BodyMode m) {
    switch (m) {
    case BodyMode::Animated: return "animated";
    case BodyMode::Flinch:   return "flinch";
    case BodyMode::Balance:  return "balance";
    case BodyMode::Fall:     return "fall";
    case BodyMode::Air:      return "air";
    case BodyMode::Acro:     return "acro";
    case BodyMode::Lie:      return "lie";
    case BodyMode::Rise:     return "rise";
    case BodyMode::Limp:     return "limp";
    case BodyMode::Car:      return "car";
    }
    return "?";
}

void BodyGoal::reset(const Skeleton& s) {
    if ((int)pose.localRot.size() != s.count()) pose.init(s);
    pose.resetToBind(s);
    setStrength(1.0f);
    stiffness = 1.0f;
    for (LimbReach& r : reach) r = LimbReach();
    aid = 0.0f;
    aidVel = Vec3(0, 0, 0);
    aidYaw = 0.0f;
    path = 0.0f;
}

void BodyGoal::setStrength(float all) {
    for (float& v : strength) v = all;
}

void finishSense(BodySense& s) {
    s.com = Vec3(0, 0, 0);
    s.comVel = Vec3(0, 0, 0);
    for (int i = 0; i < kPartCount; ++i) {
        s.com    = s.com    + s.part[i].pos * kParts[i].share;
        s.comVel = s.comVel + s.part[i].vel * kParts[i].share;
    }
    const PartSense& chest = s.at(Part::Chest);
    s.up  = normalizeSafe(chest.pos - s.at(Part::Pelvis).pos, Vec3(0, 1, 0));
    s.fwd = rotate(chest.rot, Vec3(0, 0, 1));
    // A body lying face down or on its back still has a facing: the way its
    // head points stands in for a chest that looks at the sky.
    Vec3 flat(s.fwd.x, 0.0f, s.fwd.z);
    if (lengthXZ(flat) < 0.25f) flat = Vec3(s.up.x, 0.0f, s.up.z) * (s.fwd.y > 0.0f ? -1.0f : 1.0f);
    if (lengthXZ(flat) > 1.0e-4f) s.yaw = std::atan2(flat.x, flat.z);

    const float scale = s.height / kRefHeight;
    s.comAbove = s.com.y - s.groundY;
    s.feetDown = (s.at(Part::FootL).touching ? 1 : 0) + (s.at(Part::FootR).touching ? 1 : 0);
    s.supported = false;
    for (const PartSense& p : s.part) s.supported = s.supported || p.touching;

    // The first of the parts worth protecting to arrive, each on its own
    // ballistic path (a toppling body's head comes round faster than it falls,
    // which its own velocity already says).
    s.timeToGround = 99.0f;
    s.landPoint = Vec3(s.com.x, s.groundY, s.com.z);
    const Part torso[4] = { Part::Pelvis, Part::Belly, Part::Chest, Part::Head };
    for (Part tp : torso) {
        const PartSense& p = s.at(tp);
        const float gap = std::max(p.pos.y - s.groundY - partHalfThickness(tp) * scale, 0.0f);
        // Standing still is not falling: with feet on the ground only the
        // speed the part already has counts.
        const float g = s.feetDown > 0 ? 0.0f : kG;
        const float down = -p.vel.y;
        float t = 99.0f;
        if (g > 0.0f)            t = (-down + std::sqrt(down * down + 2.0f * g * gap)) / g;
        else if (down > 1.0e-3f) t = gap / down;
        if (t < s.timeToGround) {
            s.timeToGround = t;
            s.landPoint = Vec3(p.pos.x + p.vel.x * t, s.groundY, p.pos.z + p.vel.z * t);
        }
    }
    s.timeToGround = std::min(s.timeToGround, 99.0f);

    const float l = std::max(s.comAbove, 0.05f);
    const float w = std::sqrt(kG / l);
    s.capture = Vec3(s.com.x + s.comVel.x / w, s.groundY, s.com.z + s.comVel.z / w);
}

BodySense senseFromPose(const HumanRig& rig, const Physique& phys, const Pose& now,
                        const Pose& before, float dt, float groundY) {
    BodySense s;
    s.mass = phys.mass;
    s.height = phys.height;
    s.groundY = groundY;
    const float inv = dt > 1.0e-6f ? 1.0f / dt : 0.0f;
    const float scale = phys.height / kRefHeight;
    for (int i = 0; i < kPartCount; ++i) {
        const size_t b = (size_t)partBone(rig, (Part)i);
        PartSense& p = s.part[i];
        p.pos = partCentre(rig, now, (Part)i);
        p.rot = now.worldRot[b];
        p.vel = (p.pos - partCentre(rig, before, (Part)i)) * inv;
        Quat d = now.worldRot[b] * conjugate(before.worldRot[b]);
        if (d.w < 0.0f) d = Quat(-d.x, -d.y, -d.z, -d.w);
        const Vec3 axis(d.x, d.y, d.z);
        const float sn = length(axis);
        p.spin = sn > 1.0e-6f ? axis * (2.0f * std::atan2(sn, d.w) / sn * inv) : Vec3(0, 0, 0);
    }
    for (int k = 0; k < 2; ++k) {
        const float ankle = now.worldPos[(size_t)rig.foot[k]].y - rig.ankleHeight;
        PartSense& f = s.part[(int)Part::FootL + k];
        f.touching = std::min(ankle, now.worldPos[(size_t)rig.toe[k]].y - 0.03f * scale) < groundY + 0.03f * scale;
        f.touchPoint = Vec3(f.pos.x, groundY, f.pos.z);
    }
    finishSense(s);
    return s;
}

} // namespace pm
