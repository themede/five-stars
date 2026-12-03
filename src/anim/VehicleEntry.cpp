// =============================================================================
//  VehicleEntry.cpp - the second and a half between standing and sitting.
//
//  A Doorway of world points and the SeatRig the seated solver already uses.
//  Four things travel (pelvis, two feet, the door hand); every joint under
//  them is the same two-bone IK as the rest of the animation. The door angle
//  and the hand target are the same hinge, so the palm is on the handle at
//  every angle rather than chasing it.
// =============================================================================
#include "VehicleEntry.h"
#include "../vehicle/Locators.h"
#include <cmath>
#include <algorithm>

namespace pm {

static Vec3 yawFwd(float yaw)   { return Vec3(std::sin(yaw), 0.0f, std::cos(yaw)); }
static Vec3 yawRight(float yaw) { return Vec3(std::cos(yaw), 0.0f, -std::sin(yaw)); }

static Vec3 inwardOf(const Doorway& d) {
    return normalizeSafe(rotate(d.bodyRot, Vec3(d.leftSide ? 1.0f : -1.0f, 0.0f, 0.0f)),
                         Vec3(1, 0, 0));
}

static Vec3 carFwdOf(const Doorway& d) {
    return normalizeSafe(rotate(d.bodyRot, Vec3(0, 0, 1)), Vec3(0, 0, 1));
}

static float yawOfDir(const Vec3& d) {
    return std::atan2(d.x, d.z);
}

static Vec3 swingArc(const Vec3& from, const Vec3& to, float u, float lift) {
    const float t = smootherstep01(u);
    Vec3 p = lerp(from, to, t);
    p.y += std::sin(PI * saturate(u)) * lift;
    return p;
}

static void copyPose(const Pose& src, Pose& dst) {
    dst.localPos = src.localPos;
    dst.localRot = src.localRot;
    dst.worldPos = src.worldPos;
    dst.worldRot = src.worldRot;
}

static void blendPose(const Pose& a, const Pose& b, float w, Pose& out) {
    const float t = saturate(w);
    const int n = (int)std::min(a.localRot.size(), b.localRot.size());
    if ((int)out.localRot.size() < n) return;
    for (int i = 0; i < n; ++i) {
        if (i < (int)a.localPos.size() && i < (int)b.localPos.size())
            out.localPos[i] = lerp(a.localPos[i], b.localPos[i], t);
        out.localRot[i] = slerp(a.localRot[i], b.localRot[i], t);
    }
}

Doorway doorwayFor(const Vec3& origin, const Quat& bodyRot,
                   float cgHeight, float groundClearance, float bodyWidth,
                   float bodyLength, bool leftSide) {
    Doorway d;
    d.bodyRot = bodyRot;
    d.leftSide = leftSide;
    d.groundY = origin.y - cgHeight;
    d.openAngle = 1.05f;

    auto toWorld = [&](const Vec3& local) {
        return origin + rotate(bodyRot, local);
    };

    // Same millimetres as VehicleLocators::door_l / hinge_l. One table.
    const VehicleDoorLocal loc = vehicleDoorLocal(cgHeight, groundClearance,
                                                  bodyWidth, bodyLength, leftSide);
    d.hinge       = toWorld(loc.hinge);
    d.hingeAxis   = rotate(bodyRot, loc.hingeAxis);
    d.handleOuter = toWorld(loc.handleOuter);
    d.handleInner = toWorld(loc.handleInner);
    d.sill        = toWorld(loc.sill);
    d.roofGrab    = toWorld(loc.roofGrab);
    d.standSpot   = toWorld(loc.stand);
    d.standSpot.y = d.groundY;
    return d;
}

// ---------------------------------------------------------------------------
void VehicleEntry::init(HumanRig* rig) {
    m_rig = rig;
    if (rig) {
        m_own.init(rig->skel);
        m_scratch.init(rig->skel);
    }
    reset();
}

void VehicleEntry::reset() {
    m_stage = EntryStage::None;
    m_entering = true;
    m_inSeat = false;
    m_finished = false;
    m_t = 0.0f;
    m_door = 0.0f;
    m_seatW = 0.0f;
    m_armW = 0.0f;
    m_lead = 0;
    m_yaw = 0.0f;
    m_feet = Vec3();
    m_handTarget = Vec3();
}

float VehicleEntry::stageTime() const {
    float t = 1.0f;
    switch (m_stage) {
    case EntryStage::OpenDoor: t = cfg.openTime;   break;
    case EntryStage::GetIn:    t = cfg.getInTime;  break;
    case EntryStage::PullDoor: t = cfg.pullTime;   break;
    case EntryStage::PushDoor: t = cfg.pushTime;   break;
    case EntryStage::GetOut:   t = cfg.getOutTime; break;
    case EntryStage::ShutDoor: t = cfg.shutTime;   break;
    default: return 1.0f;
    }
    return std::max(t, 0.05f);
}

float VehicleEntry::standPelvisY(float groundY) const {
    if (!m_rig) return groundY + 1.00f;
    return groundY + m_rig->hipHeight;
}

Vec3 VehicleEntry::stanceFoot(const Vec3& feet, float yaw, int side) const {
    const float sign = (side == 0) ? -1.0f : 1.0f;
    const float half = m_rig ? (m_rig->hipHalfWidth + 0.018f) : 0.12f;
    Vec3 p = feet + yawRight(yaw) * (sign * half) + yawFwd(yaw) * 0.015f;
    p.y = feet.y;
    return p;
}

Vec3 VehicleEntry::doorPointAt(const Doorway& d, const Vec3& shutPos, float angle) const {
    const Vec3 axis = normalizeSafe(d.hingeAxis, Vec3(0, 1, 0));
    return d.hinge + rotate(Quat::axisAngle(axis, angle), shutPos - d.hinge);
}

void VehicleEntry::beginEnter(const Doorway& d, const Vec3& feet, float yaw) {
    const Vec3 in = inwardOf(d);
    m_faceCar = yawOfDir(in);
    m_faceOut = yawOfDir(in * -1.0f);
    m_carYaw  = quatYawOf(d.bodyRot);

    m_startFeet = Vec3(feet.x, d.groundY, feet.z);
    m_startYaw  = yaw;
    m_startStance[0] = stanceFoot(m_startFeet, yaw, 0);
    m_startStance[1] = stanceFoot(m_startFeet, yaw, 1);
    // doorPoint is often a metre outboard. The work spot has to be inside
    // an arm's reach of the handle, or the palm never gets there.
    const Vec3 work = Vec3(d.handleOuter.x, d.groundY, d.handleOuter.z) - in * 0.40f;
    m_standSpot = Vec3(d.standSpot.x, d.groundY, d.standSpot.z);
    if (lengthXZ(m_standSpot - work) > 0.18f) m_standSpot = work;
    m_standStance[0] = stanceFoot(m_standSpot, m_faceCar, 0);
    m_standStance[1] = stanceFoot(m_standSpot, m_faceCar, 1);

    m_lead = d.leftSide ? 1 : 0;     // the far foot goes in first
    m_stage = (d.openAngle < 0.05f) ? EntryStage::GetIn : EntryStage::OpenDoor;
    m_entering = true;
    m_inSeat = false;
    m_finished = false;
    m_t = 0.0f;
    m_door = 0.0f;
    m_seatW = 0.0f;
    m_armW = 0.0f;
    m_feet = m_startFeet;
    m_yaw = yaw;
    m_handTarget = d.handleOuter;
}

void VehicleEntry::beginExit(const Doorway& d) {
    const Vec3 in = inwardOf(d);
    m_faceCar = yawOfDir(in);
    m_faceOut = yawOfDir(in * -1.0f);
    m_carYaw  = quatYawOf(d.bodyRot);

    m_standSpot = Vec3(d.standSpot.x, d.groundY, d.standSpot.z);
    m_standStance[0] = stanceFoot(m_standSpot, m_faceCar, 0);
    m_standStance[1] = stanceFoot(m_standSpot, m_faceCar, 1);
    m_startFeet = m_standSpot;
    m_startYaw = m_carYaw;
    m_startStance[0] = m_standStance[0];
    m_startStance[1] = m_standStance[1];

    m_lead = d.leftSide ? 1 : 0;
    m_entering = false;
    m_inSeat = false;
    m_finished = false;
    m_t = 0.0f;
    m_seatW = 1.0f;
    m_armW = 0.0f;
    m_yaw = m_carYaw;
    m_handTarget = d.handleInner;

    // Already open (or there is no door): skip the shove and climb out.
    if (d.openAngle < 0.05f || m_door > d.openAngle * 0.82f)
        m_stage = EntryStage::GetOut;
    else
        m_stage = EntryStage::PushDoor;
}

void VehicleEntry::advance(const Doorway& d, const SeatRig& s) {
    (void)s;
    const bool noDoor = d.openAngle < 0.05f;
    switch (m_stage) {
    case EntryStage::OpenDoor:
        m_stage = EntryStage::GetIn;
        break;
    case EntryStage::GetIn:
        m_inSeat = true;
        if (noDoor) {
            m_stage = EntryStage::None;
            m_door = 0.0f;
            m_armW = 0.0f;
            m_seatW = 1.0f;
            m_finished = true;
        } else {
            m_stage = EntryStage::PullDoor;
        }
        break;
    case EntryStage::PullDoor:
        m_stage = EntryStage::None;
        m_door = 0.0f;
        m_armW = 0.0f;
        m_seatW = 1.0f;
        m_inSeat = true;
        m_finished = true;
        break;
    case EntryStage::PushDoor:
        m_stage = EntryStage::GetOut;
        break;
    case EntryStage::GetOut:
        if (noDoor) {
            m_stage = EntryStage::None;
            m_door = 0.0f;
            m_armW = 0.0f;
            m_seatW = 0.0f;
            m_inSeat = false;
            m_finished = true;
        } else {
            m_stage = EntryStage::ShutDoor;
        }
        break;
    case EntryStage::ShutDoor:
        m_stage = EntryStage::None;
        m_door = 0.0f;
        m_armW = 0.0f;
        m_seatW = 0.0f;
        m_inSeat = false;
        m_finished = true;
        break;
    default:
        m_stage = EntryStage::None;
        break;
    }
    m_t = 0.0f;
}

void VehicleEntry::evaluate(const Doorway& d, const SeatRig& s, Targets& t) {
    const float u = saturate(m_t / stageTime());
    const Vec3 in = inwardOf(d);
    const Vec3 fwd = carFwdOf(d);
    const float open = std::max(d.openAngle, 0.0f);
    const float lift = cfg.stepHeight;
    const int lead = m_lead;
    const int trail = 1 - lead;
    const float floorY = d.sill.y - 0.035f;

    Vec3 inLead  = d.sill + in * 0.40f + fwd * (lead == 1 ? 0.07f : -0.03f);
    Vec3 inTrail = d.sill + in * 0.26f + fwd * (lead == 1 ? -0.12f : 0.08f);
    inLead.y = floorY;
    inTrail.y = floorY;

    t.crouch = 0.0f;
    t.lookIn = 0.0f;
    t.bodyRot = Quat::rotY(m_yaw);
    t.pelvis = Vec3(m_feet.x, standPelvisY(d.groundY), m_feet.z);
    t.foot[0] = m_startStance[0];
    t.foot[1] = m_startStance[1];

    auto setYaw = [&](float y) {
        m_yaw = y;
        t.bodyRot = Quat::rotY(y);
    };

    switch (m_stage) {
    case EntryStage::OpenDoor: {
        // Walk onto the stand, one foot then the other. Reach, then pull.
        // Linear at the start on purpose: smootherstep sits still for the
        // first tenth of the move, which is a teleport with a delay.
        const float walk = saturate(u / 0.62f);
        const float walkE = lerpf(walk, smoothstep01(walk), 0.40f);
        const Vec3 mid = lerp(m_startFeet, m_standSpot, walkE);
        setYaw(m_startYaw + wrapPi(m_faceCar - m_startYaw) * saturate(u * 1.6f));

        const float firstU = saturate(u / 0.50f);
        const float secondU = saturate((u - 0.50f) / 0.50f);
        t.foot[lead]  = swingArc(m_startStance[lead],  m_standStance[lead],  firstU, lift);
        t.foot[trail] = (u < 0.50f)
            ? m_startStance[trail]
            : swingArc(m_startStance[trail], m_standStance[trail], secondU, lift);

        // Lean away from the swinging panel, but step IN toward the handle
        // as the hand takes it - otherwise the arm is a palm short of the
        // grip and the door opens without anyone holding it.
        const float reach = smootherstep01(saturate(u / 0.28f));
        const float pull = smootherstep01(saturate((u - 0.22f) / 0.78f));
        const float lean = cfg.leanBack * 0.45f * pull;
        const Vec3 wantHand = doorPointAt(d, d.handleOuter, open * pull);
        const Vec3 toHandle = Vec3(wantHand.x - mid.x, 0.0f, wantHand.z - mid.z);
        const Vec3 toward = normalizeSafe(toHandle, in) * (0.16f * reach);
        // A sports-car handle sits around the thigh. Standing upright the arm
        // is a third of a metre short; the hips drop so the shoulder can reach.
        const float shoulderY = standPelvisY(d.groundY) + 0.52f * (m_rig ? m_rig->scale : 1.0f);
        const float drop = std::max(0.0f, shoulderY - wantHand.y - 0.48f) * reach;
        t.pelvis = mid + Vec3(0.0f, standPelvisY(d.groundY) - d.groundY - drop, 0.0f)
                 + toward - in * lean;
        t.crouch = saturate(drop * 1.6f);
        t.lookIn = saturate((u - 0.10f) / 0.35f);

        m_door = open * pull;
        m_armW = reach;
        m_seatW = 0.0f;
        if (u < 0.22f) {
            const Vec3 hip = t.pelvis + yawRight(m_yaw) * (d.leftSide ? -0.22f : 0.22f);
            m_handTarget = lerp(hip, d.handleOuter, smootherstep01(u / 0.22f));
        } else {
            m_handTarget = wantHand;
        }
        m_feet = mid;
        break;
    }
    case EntryStage::GetIn: {
        // Lead foot over the sill, then the trail. Never both in the air.
        const float leadU  = saturate(u / 0.48f);
        const float trailU = saturate((u - 0.48f) / 0.52f);
        t.foot[lead]  = swingArc(m_standStance[lead],  inLead,  leadU, lift + 0.04f);
        t.foot[trail] = (u < 0.48f)
            ? m_standStance[trail]
            : swingArc(m_standStance[trail], inTrail, trailU, lift + 0.03f);

        t.crouch = smootherstep01(u);
        t.lookIn = 1.0f;
        const Vec3 standP(m_standSpot.x, standPelvisY(d.groundY), m_standSpot.z);
        t.pelvis = lerp(standP, s.hip, t.crouch);
        t.pelvis -= Vec3(0.0f, cfg.duck * std::sin(PI * u), 0.0f);
        t.bodyRot = slerp(Quat::rotY(m_faceCar), s.bodyRot, t.crouch);
        m_yaw = quatYawOf(t.bodyRot);

        m_door = open;
        m_armW = lerpf(0.85f, 0.35f, t.crouch);
        m_seatW = smootherstep01(saturate((u - 0.42f) / 0.58f));
        m_handTarget = doorPointAt(d, (u < 0.55f) ? d.handleOuter : d.handleInner, m_door);
        m_feet = lerp(m_standSpot, Vec3(s.hip.x, d.groundY, s.hip.z), t.crouch);
        break;
    }
    case EntryStage::PullDoor: {
        t.crouch = 1.0f;
        t.lookIn = 0.35f;
        t.pelvis = s.hip;
        t.bodyRot = s.bodyRot;
        t.foot[0] = s.pedal[0];
        t.foot[1] = s.pedal[1];
        m_yaw = quatYawOf(s.bodyRot);
        m_door = open * (1.0f - smootherstep01(u));
        m_seatW = 1.0f;
        m_armW = 1.0f - smootherstep01(saturate((u - 0.72f) / 0.28f));
        m_handTarget = doorPointAt(d, d.handleInner, m_door);
        m_feet = Vec3(s.hip.x, d.groundY, s.hip.z);
        break;
    }
    case EntryStage::PushDoor: {
        t.crouch = 1.0f;
        t.lookIn = 0.55f;
        t.pelvis = s.hip;
        t.bodyRot = s.bodyRot;
        t.foot[0] = s.pedal[0];
        t.foot[1] = s.pedal[1];
        m_yaw = quatYawOf(s.bodyRot);
        m_door = open * smootherstep01(u);
        m_seatW = 1.0f;
        m_armW = smootherstep01(saturate(u / 0.20f));
        m_handTarget = doorPointAt(d, d.handleInner, m_door);
        m_feet = Vec3(s.hip.x, d.groundY, s.hip.z);
        break;
    }
    case EntryStage::GetOut: {
        const float leadU  = saturate(u / 0.48f);
        const float trailU = saturate((u - 0.48f) / 0.52f);
        t.foot[lead]  = swingArc(inLead,  m_standStance[lead],  leadU, lift + 0.04f);
        t.foot[trail] = (u < 0.48f)
            ? inTrail
            : swingArc(inTrail, m_standStance[trail], trailU, lift + 0.03f);

        t.crouch = 1.0f - smootherstep01(u);
        t.lookIn = t.crouch;
        const Vec3 standP(m_standSpot.x, standPelvisY(d.groundY), m_standSpot.z);
        t.pelvis = lerp(s.hip, standP, 1.0f - t.crouch);
        t.pelvis -= Vec3(0.0f, cfg.duck * std::sin(PI * u), 0.0f);
        t.bodyRot = slerp(s.bodyRot, Quat::rotY(m_faceCar), 1.0f - t.crouch);
        m_yaw = quatYawOf(t.bodyRot);

        m_door = open;
        m_armW = lerpf(0.35f, 0.80f, 1.0f - t.crouch);
        m_seatW = 1.0f - smootherstep01(saturate(u / 0.55f));
        m_handTarget = doorPointAt(d, (u < 0.45f) ? d.handleInner : d.handleOuter, m_door);
        m_feet = lerp(Vec3(s.hip.x, d.groundY, s.hip.z), m_standSpot, 1.0f - t.crouch);
        break;
    }
    case EntryStage::ShutDoor: {
        setYaw(m_faceCar);
        t.foot[0] = m_standStance[0];
        t.foot[1] = m_standStance[1];
        t.pelvis = Vec3(m_standSpot.x, standPelvisY(d.groundY), m_standSpot.z);
        t.lookIn = 1.0f - u;
        m_door = open * (1.0f - smootherstep01(u));
        m_seatW = 0.0f;
        m_armW = 1.0f - smootherstep01(saturate((u - 0.78f) / 0.22f));
        m_handTarget = doorPointAt(d, d.handleOuter, m_door);
        m_feet = m_standSpot;
        break;
    }
    default:
        break;
    }

    if (open < 0.05f) {
        m_door = 0.0f;
        m_armW = 0.0f;
    }
}

void VehicleEntry::buildPose(const Targets& t, Pose& pose) const {
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    pose.resetToBind(sk);

    pose.localPos[rig.root] = t.pelvis;
    pose.localRot[rig.root] = t.bodyRot;
    pose.localPos[rig.pelvis] = Vec3();
    pose.localRot[rig.pelvis] = Quat::rotX(-0.06f - t.crouch * 0.18f);

    const float duck = cfg.duck * 4.0f * t.crouch * (1.0f - t.crouch) + t.crouch * 0.04f;
    pose.localRot[rig.spine1] = Quat::rotX(0.06f + duck);
    pose.localRot[rig.spine2] = Quat::rotX(0.04f + duck * 0.6f);
    pose.localRot[rig.chest]  = Quat::rotX(0.03f) * Quat::rotY(t.lookIn * (m_lead == 1 ? 0.18f : -0.18f));
    pose.localRot[rig.neck]   = Quat::rotY(t.lookIn * (m_lead == 1 ? 0.22f : -0.22f));
    pose.localRot[rig.head]   = Quat::rotY(t.lookIn * (m_lead == 1 ? 0.16f : -0.16f)) *
                                Quat::rotX(-t.lookIn * 0.06f);

    pose.localRot[rig.clav[0]] = Quat::rotY(0.04f);
    pose.localRot[rig.clav[1]] = Quat::rotY(-0.04f);
    pose.computeWorld(sk);

    const Vec3 up = rotate(t.bodyRot, Vec3(0, 1, 0));
    const Vec3 fwd = rotate(t.bodyRot, Vec3(0, 0, 1));
    const Vec3 right = rotate(t.bodyRot, Vec3(1, 0, 0));

    for (int i = 0; i < 2; ++i) {
        const Vec3 pole = up * 0.85f + fwd * 0.40f + right * ((i == 0) ? -0.28f : 0.28f);
        solveTwoBoneIK(pose, sk, rig.thigh[i], rig.calf[i], t.foot[i], pole,
                       rig.thighLen, rig.calfLen, 1.0f);
        const Quat footWorld = Quat::rotY(m_yaw) * Quat::rotX(0.12f + t.crouch * 0.35f);
        pose.localRot[rig.foot[i]] = conjugate(pose.worldRot[rig.calf[i]]) * footWorld;
    }

    // Arms hang unless the door owns one of them.
    for (int i = 0; i < 2; ++i) {
        const float side = (i == 0) ? -1.0f : 1.0f;
        pose.localRot[rig.upperarm[i]] = Quat::rotX(-0.08f) * Quat::rotZ(side * 0.10f);
        pose.localRot[rig.lowerarm[i]] = Quat::rotX(-0.18f);
    }
    pose.computeWorld(sk);
}

void VehicleEntry::applyDoorArm(const Doorway& d, Pose& pose) const {
    if (!m_rig || m_armW < 0.01f) return;
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    const int side = d.leftSide ? 0 : 1;
    const Vec3 up = rotate(d.bodyRot, Vec3(0, 1, 0));
    const Vec3 fwd = rotate(d.bodyRot, Vec3(0, 0, 1));
    const Vec3 right = rotate(d.bodyRot, Vec3(1, 0, 0));
    const float s = (side == 0) ? -1.0f : 1.0f;

    const Vec3 pole = up * -0.85f + right * (s * 0.70f) - fwd * 0.20f;
    const float L1 = sk.boneLength(rig.lowerarm[side]);
    const float L2 = sk.boneLength(rig.hand[side]);
    solveTwoBoneIK(pose, sk, rig.upperarm[side], rig.lowerarm[side],
                   m_handTarget, pole, L1, L2, m_armW);

    const Vec3 radial = normalizeSafe(m_handTarget - d.hinge, up);
    const Vec3 tangent = normalizeSafe(cross(d.hingeAxis, radial), fwd);
    const Quat handWorld = boneLook(tangent * (side == 0 ? 1.0f : -1.0f), d.hingeAxis);
    const Quat handLocal = conjugate(pose.worldRot[rig.lowerarm[side]]) * handWorld;
    pose.localRot[rig.hand[side]] = slerp(pose.localRot[rig.hand[side]], handLocal, m_armW);

    // The off hand finds the roof on the way in, so the body is hanging on
    // something rather than floating through the aperture.
    if (m_stage == EntryStage::GetIn || m_stage == EntryStage::GetOut) {
        const int off = 1 - side;
        const float w = m_armW * 0.75f;
        const Vec3 opole = up * -0.40f + right * ((off == 0) ? -0.55f : 0.55f);
        const float oL1 = sk.boneLength(rig.lowerarm[off]);
        const float oL2 = sk.boneLength(rig.hand[off]);
        solveTwoBoneIK(pose, sk, rig.upperarm[off], rig.lowerarm[off],
                       d.roofGrab, opole, oL1, oL2, w);
    }
    pose.computeWorld(sk);
}

void VehicleEntry::update(float dt, const Doorway& d, const SeatRig& s,
                          const Pose& seated, Pose& out) {
    if (!m_rig) return;
    if ((int)out.localRot.size() < m_rig->skel.count()) out.init(m_rig->skel);
    dt = clampf(dt, 1.0f / 480.0f, 1.0f / 15.0f);

    if (m_stage == EntryStage::None) {
        if (m_inSeat) copyPose(seated, out);
        return;
    }

    m_t += dt;
    int guard = 0;
    while (m_t >= stageTime() && m_stage != EntryStage::None && guard++ < 8) {
        m_t -= stageTime();
        advance(d, s);
    }

    if (m_stage == EntryStage::None) {
        if (m_inSeat) {
            copyPose(seated, out);
            m_door = 0.0f;
            m_armW = 0.0f;
            m_seatW = 1.0f;
        } else {
            Targets t;
            t.pelvis = Vec3(m_standSpot.x, standPelvisY(d.groundY), m_standSpot.z);
            t.bodyRot = Quat::rotY(m_faceCar);
            t.foot[0] = m_standStance[0];
            t.foot[1] = m_standStance[1];
            m_feet = m_standSpot;
            m_yaw = m_faceCar;
            m_door = 0.0f;
            m_armW = 0.0f;
            m_seatW = 0.0f;
            buildPose(t, m_own);
            copyPose(m_own, out);
        }
        return;
    }

    Targets t;
    evaluate(d, s, t);
    buildPose(t, m_own);
    if (m_seatW > 0.001f) {
        copyPose(m_own, out);
        blendPose(m_own, seated, m_seatW, out);
        out.computeWorld(m_rig->skel);
    } else {
        copyPose(m_own, out);
    }
    applyDoorArm(d, out);
}

} // namespace pm
