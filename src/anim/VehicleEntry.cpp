// =============================================================================
//  VehicleEntry.cpp - see VehicleEntry.h.
//
//  Places are kept in the doorway's own frame: `a` metres out from the door's
//  skin (negative is inside the car), `h` above the ground, `f` ahead of the
//  hips of whoever sits in the seat. A turn is measured from the way the car
//  points, positive towards the car. Both doors are the same numbers then, and a
//  car that is pushed carries the whole move with it.
// =============================================================================
#include "VehicleEntry.h"
#include "../vehicle/Locators.h"
#include <algorithm>
#include <cmath>

namespace pm {

namespace {

constexpr float kLimbPace = 6.9f;     // m/s, the most a hand, a knee or a foot goes at
constexpr float kLimbPush = 250.0f;   // m/s2, and the most it is set going with
constexpr float kHipPace = 3.9f;      // m/s, the most hips are thrown at
constexpr float kPalm = 0.080f;       // wrist to the middle of the grip, reference body
const Vec3 kUp(0.0f, 1.0f, 0.0f);

float ramp(float t, float a, float b) { return smoothstep01((t - a) / std::max(b - a, 1.0e-3f)); }
float ramp5(float t, float a, float b) { return smootherstep01((t - a) / std::max(b - a, 1.0e-3f)); }

// A curve through its keys that never overshoots one: a hip that swings past
// the seat and comes back is a hip that went through it.
struct Key { float t; float v[5]; };          // a, h, f, turn, bend
constexpr int kKeyParts = 5;

void curve(const Key* k, int n, float t, const float* v0, float* out) {
    if (t <= k[0].t || n < 2) { for (int c = 0; c < kKeyParts; ++c) out[c] = k[0].v[c]; return; }
    if (t >= k[n - 1].t) { for (int c = 0; c < kKeyParts; ++c) out[c] = k[n - 1].v[c]; return; }
    int i = 0;
    while (i + 2 < n && t >= k[i + 1].t) ++i;
    const float h = std::max(k[i + 1].t - k[i].t, 1.0e-4f), u = (t - k[i].t) / h;
    for (int c = 0; c < kKeyParts; ++c) {
        auto slope = [&](int j) { return (k[j + 1].v[c] - k[j].v[c]) / std::max(k[j + 1].t - k[j].t, 1.0e-4f); };
        auto tangent = [&](int j) {
            if (j == 0) return v0 ? v0[c] : 0.0f;
            if (j == n - 1) return 0.0f;
            const float p = slope(j - 1), q = slope(j);
            if (p * q <= 0.0f) return 0.0f;
            return 2.0f * p * q / (p + q);
        };
        const float u2 = u * u, u3 = u2 * u;
        out[c] = (2 * u3 - 3 * u2 + 1) * k[i].v[c] + (u3 - 2 * u2 + u) * h * tangent(i)
               + (3 * u2 - 2 * u3) * k[i + 1].v[c] + (u3 - u2) * h * tangent(i + 1);
    }
}

// One step of one foot.
struct Step {
    int   foot;
    float t0, t1;
    Vec3  to;                 // the ankle
    float yaw;
    float lift;
    bool  over = false;       // over the sill, through `via`
    Vec3  via;
};

// `load`: how much the body has to stay in reach of it. A foot takes and gives
// up its share over a moment, or the hips would jump on every step.
struct FootNow { Vec3 at; float yaw = 0.0f, pitch = 0.0f, load = 1.0f, heel = 1.0f, push = 0.0f; bool down = true; };

FootNow footAt(const Step* s, int n, int foot, float t, float t0, const Vec3& from, float fromYaw) {
    FootNow r;
    r.at = from;
    r.yaw = fromYaw;
    for (int i = 0; i < n; ++i) {
        const Step& st = s[i];
        if (st.foot != foot || st.t0 < t0 - 1.0e-4f) continue;
        // Already there: no step for its own sake.
        if (!st.over && lengthXZ(st.to - r.at) < 0.05f && std::fabs(wrapPi(st.yaw - r.yaw)) < 0.25f) continue;
        if (t >= st.t1) { r.at = st.to; r.yaw = st.yaw; continue; }
        if (t <= st.t0) {
            // Up on the ball of it before a long step.
            if (st.over) r.push = ramp(t, st.t0 - 0.20f, st.t0);
            break;
        }
        const float u = (t - st.t0) / (st.t1 - st.t0), e = st.over ? smoothstep01(u) : smootherstep01(u);
        if (st.over) {
            const Vec3 c = st.via * 2.0f - (r.at + st.to) * 0.5f;
            r.at = r.at * ((1 - e) * (1 - e)) + c * (2 * e * (1 - e)) + st.to * (e * e);
        } else {
            r.at = lerp(r.at, st.to, e);
        }
        r.at.y += st.lift * std::sin(PI * saturate(u));
        r.yaw += wrapPi(st.yaw - r.yaw) * e;
        r.pitch = 0.55f * std::sin(PI * std::min(u * 1.6f, 1.0f)) - 0.16f * std::sin(PI * saturate((u - 0.55f) / 0.45f));
        r.down = false;
        if (st.over) r.push = 1.0f - ramp(u, 0.0f, 0.70f);
        r.heel = std::max(1.0f - ramp(u, 0.10f, 0.80f), ramp(u, 0.60f, 1.0f));
        r.load = std::max(1.0f - ramp(u, 0.0f, 0.45f), ramp(u, 0.60f, 1.0f));
        break;
    }
    return r;
}

// Elbows the way elbows go: the inside of the arm looks away from the pole, and
// the forearm shares the turn of the wrist.
void armTo(Pose& p, const HumanRig& rig, int i, const Vec3& wrist, const Vec3& pole, const Quat& hand, float w) {
    if (w < 1.0e-3f) return;
    const Skeleton& sk = rig.skel;
    const float L1 = rig.upperArmLen, L2 = rig.forearmLen;
    const Vec3 sh = p.worldPos[rig.upperarm[i]], to = wrist - sh;
    const float d = clampf(length(to), ikMinReach(L1, L2), (L1 + L2) * 0.995f);
    const Vec3 u = normalizeSafe(to, kUp * -1.0f);
    const Vec3 v = normalizeSafe(pole - u * dot(pole, u), kUp * -1.0f);
    const float ca = clampf((L1 * L1 + d * d - L2 * L2) / (2.0f * L1 * d), -1.0f, 1.0f);
    const Vec3 mid = sh + u * (L1 * ca) + v * (L1 * std::sqrt(std::max(0.0f, 1.0f - ca * ca)));
    const Vec3 end = sh + u * d, fore = normalizeSafe(end - mid, u);
    const Quat wa = boneLook(normalizeSafe(mid - sh, u), v * -1.0f);
    const Vec3 a = rotate(boneLook(fore, v * -1.0f), Vec3(0, 0, 1));
    Vec3 b = rotate(hand, Vec3(0, 0, 1));
    b = normalizeSafe(b - fore * dot(b, fore), a);
    const Quat wb = boneLook(fore, normalizeSafe(a * 0.55f + b * 0.45f, a));
    const int up = rig.upperarm[i], lo = rig.lowerarm[i], ha = rig.hand[i], pa = sk.bones[up].parent;
    p.localRot[up] = slerp(p.localRot[up], conjugate(p.worldRot[pa]) * wa, w);
    p.worldRot[up] = p.worldRot[pa] * p.localRot[up];
    p.localRot[lo] = slerp(p.localRot[lo], conjugate(p.worldRot[up]) * wb, w);
    p.worldRot[lo] = p.worldRot[up] * p.localRot[lo];
    p.localRot[ha] = slerp(p.localRot[ha], conjugate(p.worldRot[lo]) * hand, w);
    p.computeWorld(sk);
}

// The back leans over: shared along the spine, the head keeps some of its level.
void bendBy(Pose& p, const HumanRig& rig, const Quat& q, float headBack) {
    const int  bone[3] = { rig.spine1, rig.spine2, rig.chest };
    const float part[3] = { 0.45f, 0.33f, 0.22f };
    for (int i = 0; i < 3; ++i) {
        p.setWorldRot(rig.skel, bone[i], slerp(Quat::identity(), q, part[i]) * p.worldRot[bone[i]]);
        p.computeWorld(rig.skel);
    }
    if (headBack > 0.0f) {
        p.setWorldRot(rig.skel, rig.neck, slerp(Quat::identity(), conjugate(q), headBack) * p.worldRot[rig.neck]);
        p.computeWorld(rig.skel);
    }
}

void copyPose(const Pose& src, Pose& dst) {
    dst.localPos = src.localPos;
    dst.localRot = src.localRot;
    dst.worldPos = src.worldPos;
    dst.worldRot = src.worldRot;
}

// When a ramp5 from t0 to t1 has come this far.
float whenRamp5(float part, float t0, float t1) {
    float lo = t0, hi = t1;
    for (int i = 0; i < 12; ++i) {
        const float mid = 0.5f * (lo + hi);
        if (ramp5(mid, t0, t1) < part) lo = mid; else hi = mid;
    }
    return hi;
}

Vec3 crownOf(const HumanRig& rig, const Pose& p) {
    return p.worldPos[rig.head] + rotate(p.worldRot[rig.head], Vec3(0, kSkullTop * rig.headScale, 0));
}

float doorLength(const Doorway& d) {
    return d.doorLen > 0.05f ? d.doorLen : lengthXZ(d.handleOuter - d.hinge) + 0.22f;
}

} // namespace

// Out of the door, up, and along the car.
struct VehicleEntry::Frame {
    Vec3 o, out, fwd;
    explicit Frame(const Doorway& d, const Vec3& hip) {
        const Vec3 f = rotate(d.bodyRot, Vec3(0, 0, 1)), s = rotate(d.bodyRot, Vec3(d.leftSide ? -1.0f : 1.0f, 0, 0));
        fwd = normalizeSafe(Vec3(f.x, 0, f.z), Vec3(0, 0, 1));
        out = normalizeSafe(Vec3(s.x, 0, s.z), Vec3(-1, 0, 0));
        out = normalizeSafe(out - fwd * dot(out, fwd), out);
        o = Vec3(hip.x, d.groundY, hip.z) + out * dot(d.handleOuter - hip, out);
    }
    Vec3 at(float a, float h, float f) const { return o + out * a + kUp * h + fwd * f; }
    Vec3 in(const Vec3& w) const { const Vec3 r = w - o; return Vec3(dot(r, out), r.y, dot(r, fwd)); }
    float yaw(float turn) const {
        const Vec3 d = fwd * std::cos(turn) - out * std::sin(turn);
        return std::atan2(d.x, d.z);
    }
    float turn(float yaw) const {
        const Vec3 d(std::sin(yaw), 0, std::cos(yaw));
        return std::atan2(-dot(d, out), dot(d, fwd));
    }
};

// What the body does at one moment, before any joint is solved.
struct VehicleEntry::Body {
    Vec3  pelvis;
    float yaw = 0.0f, bend = 0.0f, look = 0.0f;   // look: the head's turn on the body
    FootNow foot[2];
    float footSeat[2] = { 0, 0 };                 // how far the seat has this foot
    float seatW = 0.0f, armW = 0.0f, rimW = 0.0f;
    Vec3  hand;                                   // the palm that works the door
};

void blendBodies(const HumanRig& rig, const Pose& a, const Pose& b, float w, Pose& out) {
    const Vec3 at = lerp(a.worldPos[rig.pelvis], b.worldPos[rig.pelvis], w);
    const Quat rot = slerp(a.worldRot[rig.pelvis], b.worldRot[rig.pelvis], w);
    if ((int)out.localRot.size() < rig.skel.count()) out.init(rig.skel);
    for (int i = 0; i < rig.skel.count(); ++i) {
        out.localPos[i] = lerp(a.localPos[i], b.localPos[i], w);
        out.localRot[i] = slerp(a.localRot[i], b.localRot[i], w);
    }
    out.localPos[rig.root] = at;
    out.localRot[rig.root] = rot;
    out.localPos[rig.pelvis] = Vec3();
    out.localRot[rig.pelvis] = Quat::identity();
    out.computeWorld(rig.skel);
}

Doorway doorwayFor(const Vec3& origin, const Quat& bodyRot,
                   float cgHeight, float groundClearance, float bodyWidth,
                   float bodyLength, bool leftSide) {
    Doorway d;
    d.bodyRot = bodyRot;
    d.leftSide = leftSide;
    d.groundY = origin.y - cgHeight;

    auto toWorld = [&](const Vec3& local) { return origin + rotate(bodyRot, local); };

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
    d.openAngle = std::min(1.05f, reachableOpening(d));
    return d;
}

// Where a door is held from the seat. The pull of a lorry's door is lower and
// further off than an arm goes: the rail of it is taken higher up and nearer.
static Vec3 doorHold(const Doorway& d, const Vec3& hip, const HumanRig& rig) {
    const Vec3 sh = hip + rotate(d.bodyRot, Vec3(d.leftSide ? -0.17f : 0.17f, 0.43f, -0.02f) * rig.trunkScale);
    const float reach = rig.upperArmLen + rig.forearmLen + 0.04f;
    const Vec3 slide = kUp * std::max(0.0f, std::min(sh.y - 0.12f - d.handleInner.y, 0.32f)) + rotate(d.bodyRot, Vec3(0, 0, -0.20f));
    float s = 0.0f;
    while (s < 1.0f && length(d.handleInner + slide * s - sh) > reach) s += 0.05f;
    return d.handleInner + slide * std::min(s, 1.0f);
}

float reachableOpening(const Doorway& d, const Vec3* hip, const HumanRig* rig) {
    const Vec3 hold = hip && rig ? doorHold(d, *hip, *rig) : d.handleInner;
    const float r = std::max(lengthXZ(hold - d.hinge), 0.10f);
    float a = clampf(std::asin(std::min(0.56f / r, 1.0f)), 0.70f, 1.10f);
    if (!hip || !rig) return a;
    // A shoulder over the seat, an arm, and as far as one leans out for a door.
    const Vec3 sh = *hip + rotate(d.bodyRot, Vec3(d.leftSide ? -0.17f : 0.17f, 0.43f, -0.02f) * rig->trunkScale);
    const float reach = rig->upperArmLen + rig->forearmLen + 0.21f * rig->trunkScale;
    const Vec3 axis = normalizeSafe(d.hingeAxis, kUp);
    while (a > 0.26f && length(d.hinge + rotate(Quat::axisAngle(axis, a), hold - d.hinge) - sh) > reach) a -= 0.02f;
    return a;
}

// ---------------------------------------------------------------- the move --
void VehicleEntry::init(HumanRig* rig) {
    m_rig = rig;
    if (rig) {
        m_own.init(rig->skel);
        m_from.init(rig->skel);
    }
    reset();
}

void VehicleEntry::reset() {
    m_stage = EntryStage::None;
    m_entering = true;
    m_inSeat = m_finished = m_slide = m_turnBack = m_holdDoor = false;
    m_t = m_t0 = m_slideT = 0.0f;
    m_door = m_seatW = m_armW = m_fade = 0.0f;
    m_startDoor = m_startArm = 0.0f;
    m_planted[0] = m_planted[1] = true;
    m_yaw = 0.0f;
    m_feet = m_handTarget = Vec3();
}

float VehicleEntry::standY() const { return m_rig->plan.pelvisY - 0.018f * m_rig->legScale; }

Vec3 VehicleEntry::palm(const HumanRig& rig, const Pose& p, int side) {
    return p.worldPos[rig.hand[side]] + rotate(p.worldRot[rig.hand[side]], Vec3(0, -kPalm * rig.handScale, 0));
}

Vec3 VehicleEntry::doorPointAt(const Doorway& d, const Vec3& shutPos, float angle) const {
    const Vec3 axis = normalizeSafe(d.hingeAxis, kUp);
    return d.hinge + rotate(Quat::axisAngle(axis, angle), shutPos - d.hinge);
}

void VehicleEntry::start(const Doorway& d, const Pose* from) {
    if (d.leftSide != m_left) m_door = 0.0f;
    m_left = d.leftSide;
    m_startDoor = m_door;
    m_startArm = m_armW;
    m_startVel = Vec3();
    m_finished = m_turnBack = m_holdDoor = false;
    m_fade = 0.0f;
    m_duck = m_lean = 0.0f;
    m_hipKnown = false;
    m_paced = 0;
    if (!from || (int)from->worldPos.size() < m_rig->skel.count()) return;
    copyPose(*from, m_from);
    m_fade = 0.24f;
    for (int i = 0; i < 2; ++i) {
        m_startFoot[i] = from->worldPos[m_rig->foot[i]];
        m_startFootYaw[i] = quatYawOf(from->worldRot[m_rig->foot[i]]);
    }
    m_startPelvis = from->worldPos[m_rig->pelvis];
    m_startYaw = quatYawOf(from->worldRot[m_rig->pelvis]);
}

void VehicleEntry::beginEnter(const Doorway& d, const Vec3& feet, float yaw,
                              const Pose* from, const Vec3& vel, bool slide) {
    if (!m_rig) return;
    const Vec3 right(std::cos(yaw), 0, -std::sin(yaw));
    const Vec3 ground(feet.x, d.groundAt(feet), feet.z);
    for (int i = 0; i < 2; ++i) {
        m_startFoot[i] = ground + right * ((i ? 1.0f : -1.0f) * (m_rig->hipHalfWidth + 0.018f)) + kUp * m_rig->ankleHeight;
        m_startFootYaw[i] = yaw;
    }
    m_startPelvis = ground + kUp * standY();
    m_startYaw = yaw;
    m_armW = 0.0f;
    start(d, from);
    // A foot caught in the air comes down first: the first step is its landing.
    m_startVel = Vec3(vel.x, 0, vel.z);
    m_entering = true;
    m_inSeat = false;
    m_slide = slide;
    m_slideT = 0.0f;
    m_seatW = 0.0f;
    m_feet = ground;
    m_yaw = yaw;
    m_handTarget = d.handleOuter;
    m_t = m_t0 = d.openAngle < 0.05f ? 0.98f : 0.0f;
    m_stage = EntryStage::OpenDoor;
}

void VehicleEntry::beginExit(const Doorway& d, const Pose* from, bool slide) {
    if (!m_rig) return;
    m_startYaw = quatYawOf(d.bodyRot);
    start(d, from);
    m_entering = false;
    m_inSeat = false;
    m_slide = slide;
    m_slideT = 0.0f;
    m_seatW = 1.0f;
    m_handTarget = d.handleInner;
    // Already open (or there is no door): skip the shove and climb out.
    const bool open = d.openAngle < 0.05f || m_door > d.openAngle * 0.82f;
    m_t = m_t0 = open ? 0.06f : 0.0f;
    m_stage = slide ? EntryStage::SlideOut : EntryStage::PushDoor;
}

bool VehicleEntry::canWalkOff() const {
    if (!active()) return false;
    if (m_entering) return m_t < cfg.inside;
    return m_stage == EntryStage::ShutDoor;
}

bool VehicleEntry::cancel() {
    if (!active()) return true;
    if (!canWalkOff()) {
        if (m_entering && !m_turnBack) {
            m_turnBack = true;
            m_holdDoor = m_t < cfg.seat;    // no use shutting it now
        }
        return false;
    }
    m_stage = EntryStage::None;
    m_inSeat = false;
    m_armW = 0.0f;
    m_finished = true;
    return true;
}

// ----------------------------------------------------------------- the way in
void VehicleEntry::evaluateIn(const Doorway& d, const Frame& f, const SeatRig& s, const Pose& seated, Body& b) {
    (void)s;
    const HumanRig& rig = *m_rig;
    const int I = d.leftSide ? 1 : 0, O = 1 - I;
    const float t = m_t, k = rig.legScale;
    const bool noDoor = d.openAngle < 0.05f;

    const Vec3 hip = f.in(seated.worldPos[rig.pelvis]);
    const Vec3 hinge = f.in(d.hinge), grip = f.in(d.handleOuter), sill = f.in(d.sill);
    const float len = doorLength(d), rear = hinge.z - len;
    const float floor = (d.floorY != 0.0f ? d.floorY : d.sill.y - 0.035f) - d.groundY;
    const float H = standY();

    // Where the body stands: at the handle, clear of the door, beside the seat.
    const float clear = len + 0.27f, off = 24.0f * DEG2RAD;
    const Vec3 atGrip(0.42f, 0, grip.z - 0.30f);
    const Vec3 atBack(std::max(hinge.x + clear * std::sin(off), 0.40f), 0, hinge.z - clear * std::cos(off));
    const float beside = std::max(0.05f, rear + 0.24f);

    auto stance = [&](const Vec3& c, float turn, int foot) {
        const float yaw = f.yaw(turn);
        Vec3 p = f.at(c.x, 0, c.z) + Vec3(std::cos(yaw), 0, -std::sin(yaw)) * ((foot ? 1.0f : -1.0f) * (rig.hipHalfWidth + 0.022f));
        p.y = d.groundAt(p) + rig.ankleHeight;
        return p;
    };
    // A high cab is climbed: the outer foot goes on the step.
    const float tr = std::max(0.0f, d.treadY - d.groundY), Hs = H + tr;
    Vec3 besideFoot = f.at(tr > 0.0f ? 0.10f : 0.25f, 0, beside);
    besideFoot.y = (tr > 0.0f ? d.treadY : d.groundAt(besideFoot)) + rig.ankleHeight;
    // From a high seat the ground is out of reach: that foot comes along sooner.
    const float hang = 0.36f * saturate((length(besideFoot - seated.worldPos[rig.thigh[O]]) - 0.93f * rig.legReach) / 0.16f);
    const Vec3 inFoot = f.at(std::min(hip.x + 0.13f, -0.20f), floor + rig.ankleHeight, 0.40f * k);
    const float over = std::max(sill.y, floor) + rig.ankleHeight + 0.09f;
    const float gripTurn = 62 * DEG2RAD, backTurn = 50 * DEG2RAD;
    const EntryTimes& c = cfg;

    const Step steps[] = {
        { I, 0.02f, 0.22f, stance(atGrip, gripTurn, I), f.yaw(gripTurn), 0.06f },
        { O, 0.24f, 0.44f, stance(atGrip, gripTurn, O), f.yaw(gripTurn), 0.06f },
        { I, c.pull - 0.01f, c.pull + 0.17f, stance(atBack, backTurn, I), f.yaw(backTurn), 0.06f },
        { O, c.pull + 0.18f, c.pull + 0.37f, stance(atBack, backTurn, O), f.yaw(backTurn), 0.06f },
        { O, 0.98f, c.inside - 0.03f, besideFoot, f.yaw(12 * DEG2RAD), 0.09f + 0.2f * tr },
        { I, c.inside - 0.03f, 1.80f, inFoot, f.yaw(4 * DEG2RAD), 0.02f, true, f.at(0.03f, over, 0.34f * k) },
        { O, std::max(c.seat - 0.18f - hang, 1.80f), c.seat + 0.22f - 0.5f * hang, seated.worldPos[rig.foot[O]], f.yaw(0), 0.03f, true, f.at(0.02f, over, 0.40f * k) },
        { I, c.seat + 0.24f, c.seat + 0.44f, seated.worldPos[rig.foot[I]], f.yaw(0), 0.03f },
    };
    const int nSteps = (int)(sizeof(steps) / sizeof(steps[0]));
    for (int i = 0; i < 2; ++i) b.foot[i] = footAt(steps, nSteps, i, t, m_t0, m_startFoot[i], m_startFootYaw[i]);
    b.footSeat[O] = ramp(t, c.seat + 0.04f, c.seat + 0.26f);
    b.footSeat[I] = ramp(t, c.seat + 0.28f, c.seat + 0.48f);

    const Vec3 from = f.in(m_startPelvis);
    Key key[12];
    int n = 0;
    key[n++] = { m_t0, { from.x, from.y, from.z, f.turn(m_startYaw), 0.05f } };
    auto add = [&](float at, float a, float h, float z, float turnDeg, float bend) {
        if (at > m_t0 + 0.12f) key[n++] = { at, { a, h, z, turnDeg * DEG2RAD, bend } };
    };
    // Down to a low handle with the hips and the knees, not the back alone.
    const float low = clampf((H + 0.03f * rig.trunkScale - grip.y) * 1.5f, 0.0f, 0.80f);
    add(0.40f, atGrip.x + 0.22f * low, H - 0.012f - 0.13f * low, atGrip.z, 62, 0.07f + low);
    add(c.pull + 0.28f, lerpf(atGrip.x, atBack.x, 0.55f) + 0.03f, H - 0.02f - 0.02f * low, lerpf(atGrip.z, atBack.z, 0.55f), 56, 0.01f + 0.25f * low);
    add(0.98f, atBack.x, H - 0.012f, atBack.z, 44, 0.05f);
    add(1.28f, lerpf(atBack.x, 0.25f, 0.60f), H - 0.04f + 0.25f * tr, lerpf(atBack.z, beside, 0.60f), 20, 0.12f);
    add(1.58f, 0.15f, lerpf(Hs, hip.y, 0.26f), beside - 0.03f, 4, 0.40f);
    add(1.88f, lerpf(0.15f, hip.x, 0.55f), lerpf(Hs, hip.y, 0.76f), lerpf(beside, hip.z, 0.55f) + 0.02f, -14, 0.52f);
    add(2.16f, hip.x + 0.03f, hip.y + 0.012f, hip.z + 0.01f, -20, 0.26f);
    add(c.seat + 0.30f, hip.x, hip.y, hip.z, 0, 0.0f);
    float v0[kKeyParts] = { dot(m_startVel, f.out), 0, dot(m_startVel, f.fwd), 0, 0 }, v[kKeyParts];
    curve(key, n, t, v0, v);
    b.pelvis = f.at(v[0], v[1], v[2]);
    b.yaw = f.yaw(v[3]);
    b.bend = v[4];
    b.look = (0.35f - 0.10f * v[3]) * ramp(t, 0.05f, 0.4f) * (1.0f - ramp(t, 1.7f, 2.2f));
    b.seatW = ramp(t, c.seat - 0.22f, c.seat + 0.30f);

    // The door comes with the hand as long as the hand can follow it, then goes
    // the rest of the way by itself.
    if (noDoor) m_door = 0.0f;
    else if (t < 1.62f) m_door = lerpf(m_startDoor, d.openAngle, ramp5(t, c.pull + 0.09f, c.open));
    else {
        // It comes along with whoever is sitting down, to where an arm still
        // reaches it from the seat, and is pulled to from there.
        const float open = std::max(m_startDoor, d.openAngle);
        const Vec3 sat = seated.worldPos[rig.pelvis];
        const float near_ = std::min(open, reachableOpening(d, &sat, &rig));
        // ... and not on the foot that is still out: it follows that foot in.
        const float toes = std::max(rig.footScale * 0.16f + f.in(b.foot[O].at).x - 0.01f, 0.0f);
        const float past = std::atan2(toes, std::max(hinge.z - beside - 0.20f, 0.05f));
        const float along = lerpf(open, std::min(open, std::max(near_, past)), ramp(t, 1.62f, 2.14f));
        m_door = m_holdDoor ? along : along * (1.0f - ramp5(t, c.seat + 0.02f, c.in - 0.04f));
    }
    if (noDoor) b.armW = 0.0f;
    else if (t < 1.38f) {
        b.armW = ramp(t, 0.08f, 0.40f) * (1.0f - ramp(m_door / d.openAngle, 0.36f, 0.86f));
        b.hand = doorPointAt(d, d.handleOuter, m_door);
    } else {
        b.armW = ramp(t, 1.40f, 1.74f) * (1.0f - ramp(t, c.in - 0.10f, c.in + 0.10f));
        b.hand = doorPointAt(d, doorHold(d, seated.worldPos[rig.pelvis], rig), m_door);
    }
    b.rimW = s.wheel ? ramp(t, 1.44f, 1.86f) : 0.0f;
}

// ---------------------------------------------------------------- the way out
void VehicleEntry::evaluateOut(const Doorway& d, const Frame& f, const SeatRig& s, const Pose& seated, Body& b) {
    (void)s;
    const HumanRig& rig = *m_rig;
    const int I = d.leftSide ? 1 : 0, O = 1 - I;
    const float t = m_t, k = rig.legScale;
    const bool noDoor = d.openAngle < 0.05f;

    const Vec3 hip = f.in(seated.worldPos[rig.pelvis]);
    const Vec3 hinge = f.in(d.hinge), sill = f.in(d.sill), grip = f.in(d.handleOuter);
    const float len = doorLength(d), rear = hinge.z - len;
    const float floor = (d.floorY != 0.0f ? d.floorY : d.sill.y - 0.035f) - d.groundY;
    const float H = standY();
    const float beside = std::max(0.05f, rear + 0.24f);
    const float clear = len + 0.27f, off = clampf(d.openAngle - 0.34f, 0.30f, 0.72f);
    const Vec3 behind = noDoor ? Vec3(0.46f, 0, beside - 0.16f)
                               : Vec3(std::max(hinge.x + clear * std::sin(off), 0.44f), 0, hinge.z - clear * std::cos(off));

    auto stance = [&](const Vec3& c, float turn, int foot) {
        const float yaw = f.yaw(turn);
        Vec3 p = f.at(c.x, 0, c.z) + Vec3(std::cos(yaw), 0, -std::sin(yaw)) * ((foot ? 1.0f : -1.0f) * (rig.hipHalfWidth + 0.022f));
        p.y = d.groundAt(p) + rig.ankleHeight;
        return p;
    };
    Vec3 outFoot = f.at(0.27f, 0, beside + 0.02f), nextFoot = f.at(0.30f, 0, beside - 0.24f);
    const float tr = std::max(0.0f, d.treadY - d.groundY), Hs = H + tr;
    outFoot.y = d.groundAt(outFoot) + rig.ankleHeight;
    if (tr > 0.0f) { outFoot = f.at(0.10f, tr + rig.ankleHeight, beside); nextFoot += f.out * 0.10f; }
    nextFoot.y = d.groundAt(nextFoot) + rig.ankleHeight;
    const float over = std::max(sill.y, floor) + rig.ankleHeight + 0.09f;
    const float endTurn = 34 * DEG2RAD;
    const float hang = 0.20f * saturate((length(outFoot - seated.worldPos[rig.thigh[O]]) - 0.93f * rig.legReach) / 0.16f);
    const EntryTimes& c = cfg;

    const Step steps[] = {
        { O, 0.36f + 0.5f * hang + (tr > 0.0f ? 0.12f : 0.0f), 0.82f + hang, outFoot, f.yaw(-24 * DEG2RAD), 0.03f, true, f.at(0.02f, over, 0.40f * k) },
        { I, 1.04f, 1.56f, nextFoot, f.yaw(0), 0.03f, true, f.at(0.03f, over, 0.30f * k) },
        { O, 1.57f, 1.84f, stance(behind, endTurn, O), f.yaw(endTurn), 0.06f },
        { I, 1.85f, 2.07f, stance(behind, endTurn, I), f.yaw(endTurn), 0.06f },
    };
    const Vec3 seatFoot[2] = { seated.worldPos[rig.foot[0]], seated.worldPos[rig.foot[1]] };
    for (int i = 0; i < 2; ++i) {
        b.foot[i] = footAt(steps, 4, i, t, 0.0f, seatFoot[i], f.yaw(0));
        b.footSeat[i] = 1.0f - ramp(t, 0.06f, 0.34f);    // on the floor by itself before the seat goes
    }

    const Key key[] = {
        { 0.00f, { hip.x, hip.y, hip.z, 0, 0.0f } },
        { 0.34f, { hip.x, hip.y, hip.z, -5 * DEG2RAD, 0.04f } },
        { 0.70f, { hip.x + 0.05f, hip.y + 0.015f, hip.z + 0.02f, -30 * DEG2RAD, 0.36f } },
        { 0.96f, { lerpf(hip.x, 0.15f, 0.48f), lerpf(hip.y, Hs, 0.22f), lerpf(hip.z, beside, 0.5f) + 0.04f, -26 * DEG2RAD, 0.66f } },
        { 1.26f, { 0.14f, lerpf(hip.y, Hs, 0.76f), beside, -16 * DEG2RAD, 0.44f } },
        { 1.56f, { 0.27f, H - 0.03f, beside - 0.07f, 4 * DEG2RAD, 0.10f } },
        { 1.80f, { lerpf(0.29f, behind.x, 0.55f), H - 0.02f, lerpf(beside - 0.1f, behind.z, 0.55f), 20 * DEG2RAD, 0.05f } },
        { 2.06f, { behind.x, H - 0.012f, behind.z, endTurn, 0.05f } },
        { 2.60f, { behind.x, H, behind.z, endTurn, 0.04f } },
    };
    float v[kKeyParts];
    curve(key, 9, t, nullptr, v);
    b.pelvis = f.at(v[0], v[1], v[2]);
    b.yaw = f.yaw(v[3]);
    b.bend = v[4];
    b.look = -0.55f * ramp(t, 0.05f, 0.35f) * (1.0f - ramp(t, 0.9f, 1.4f)) + 0.25f * ramp(t, 1.7f, 2.0f) * (1.0f - ramp(t, 2.3f, 2.55f));
    b.seatW = 1.0f - ramp(t, 0.34f, 0.76f);

    if (noDoor) { m_door = 0.0f; b.armW = 0.0f; }
    else {
        const float t0 = std::max(m_t0, c.push);
        const float opened = lerpf(m_startDoor, d.openAngle, ramp5(t, t0, std::max(c.pushed, t0 + 0.3f)));
        m_door = opened * (1.0f - ramp5(t, c.swing, c.off - 0.04f));
        // Let go of on the moment it goes out of reach, at a hand's own pace.

        const Vec3 sat = seated.worldPos[rig.pelvis];
        const float held = std::min(d.openAngle, reachableOpening(d, &sat, &rig));
        if (t < 1.4f) {
            b.armW = ramp(t, 0.0f, 0.22f);
            if (d.openAngle - m_startDoor > 0.01f) {
                const float gone = whenRamp5(saturate((0.75f * held - m_startDoor) / (d.openAngle - m_startDoor)), t0, c.pushed);
                b.armW *= 1.0f - ramp(t, gone - 0.03f, gone + 0.24f);
            } else b.armW = 0.0f;
            b.armW = lerpf(m_startArm, b.armW, ramp(t, m_t0, m_t0 + 0.2f));
            b.hand = doorPointAt(d, doorHold(d, sat, rig), m_door);
        } else {
            // Thrown shut by its edge, and let go of before it lands.
            const Vec3 edge = f.at(grip.x - 0.05f, grip.y + 0.06f, rear + 0.03f);
            b.armW = ramp(t, 1.70f, c.swing);
            const float gone = whenRamp5(saturate(1.0f - (off + 0.10f) / d.openAngle), c.swing, c.off - 0.04f);
            b.armW *= 1.0f - ramp(t, gone - 0.05f, gone + 0.20f);
            b.hand = doorPointAt(d, edge, m_door);
        }
    }
    b.rimW = s.wheel ? 1.0f - ramp(t, 0.72f, 1.02f) : 0.0f;
}

// -------------------------------------------------------------- the skeleton --
void VehicleEntry::solve(const Doorway& d, const Frame& f, const Body& b, const Pose& seated, Pose& out) {
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    const int doorHand = d.leftSide ? 0 : 1, offHand = 1 - doorHand;
    const float fade = m_fade > 0.0f ? smoothstep01(m_fade / 0.24f) : 0.0f;

    // ---- feet, and the hips they can reach ----------------------------------
    FootNow foot[2] = { b.foot[0], b.foot[1] };
    const Quat hipRot = Quat::rotY(b.yaw) * Quat::rotX(0.38f * b.bend - 0.02f);
    const float R = 0.988f * rig.legReach;
    Vec3 pelvis = b.pelvis;
    if (fade > 0.0f) pelvis = lerp(pelvis, m_from.worldPos[rig.pelvis], fade);
    // How far beyond its reach a leg may be for now.
    auto slack = [&](int i) { return 0.45f * std::max(1.0f - foot[i].load, saturate(2.0f * b.footSeat[i])); };
    auto hipJoint = [&](int i) {
        return pelvis + rotate(hipRot, Vec3((i ? 1.0f : -1.0f) * rig.hipHalfWidth, rig.plan.hipY - rig.plan.pelvisY, 0));
    };
    for (int i = 0; i < 2; ++i) {
        if (b.footSeat[i] > 0.5f) continue;
        // Out of reach behind the body: up on the ball of it first.
        const float gap = length(foot[i].at - hipJoint(i)) - R;
        const float roll = std::max(std::min(std::max(gap, 0.0f) * 9.0f, 0.75f) * foot[i].heel, 0.60f * foot[i].push);
        if (roll <= 0.0f) continue;
        const Vec3 ball = sk.bones[(size_t)rig.toe[i]].bindLocalPos;
        const Quat turn = Quat::rotY(foot[i].yaw);
        foot[i].at += rotate(turn, ball - rotate(Quat::rotX(roll), ball));
        foot[i].pitch += roll;
    }
    for (int pass = 0; pass < 6; ++pass)
        for (int i = 0; i < 2; ++i) {
            const Vec3 to = foot[i].at - hipJoint(i);
            const float gap = length(to) - R - slack(i);
            if (b.footSeat[i] > 0.5f) continue;
            if (gap > 0.0f) pelvis += normalizeSafe(to, kUp * -1.0f) * gap;
        }

    // The foot still in the car held the hips back, and lets go of them in a frame:
    // they come after it at the pace of hips.
    if (m_hipKnown) pelvis = m_hipWas + clampLength(pelvis - m_hipWas, kHipPace * m_dt);
    m_hipWas = pelvis;
    m_hipKnown = true;

    // ---- trunk ---------------------------------------------------------------
    m_own.resetToBind(sk);
    m_own.localPos[rig.root] = pelvis;
    m_own.localRot[rig.root] = hipRot;
    m_own.localPos[rig.pelvis] = Vec3();
    m_own.localRot[rig.spine1] = Quat::rotX(0.02f + 0.30f * b.bend);
    m_own.localRot[rig.spine2] = Quat::rotX(0.02f + 0.22f * b.bend);
    m_own.localRot[rig.chest]  = Quat::rotX(0.10f * b.bend);
    m_own.localRot[rig.neck]   = Quat::rotY(b.look * 0.45f * (doorHand == 0 ? 1.0f : -1.0f)) * Quat::rotX(-0.10f * b.bend);
    m_own.localRot[rig.head]   = Quat::rotY(b.look * 0.55f * (doorHand == 0 ? 1.0f : -1.0f)) * Quat::rotX(0.05f - 0.14f * b.bend);
    m_own.computeWorld(sk);
    for (int i = 0; i < 2; ++i) {
        // Arms hang from the shoulders, whatever the back does.
        const float side = i ? 1.0f : -1.0f;
        const Quat hang = Quat::rotY(b.yaw) * Quat::rotX(-0.06f - 0.25f * b.bend) * Quat::rotZ(side * 0.11f);
        m_own.setWorldRot(sk, rig.upperarm[i], hang);
        m_own.computeWorld(sk);
        m_own.localRot[rig.lowerarm[i]] = Quat::rotX(-0.24f - 0.35f * b.bend);
    }
    m_own.computeWorld(sk);

    if (b.seatW > 0.0f) blendBodies(rig, m_own, seated, b.seatW, m_own);
    if (fade > 0.0f) blendBodies(rig, m_own, m_from, fade, m_own);
    copyPose(m_own, out);

    // ---- under the roof -------------------------------------------------------
    // As much more of a bow as it takes, no more: found, not guessed.
    // It is come to at the pace of a neck, not all at once as the hair meets the
    // edge of the roof.
    auto duck = [&]() {
        if (d.roofY > 1.0e5f) return;
        const float edge = -d.roofIn;
        const Vec3 axis = rotate(Quat::rotY(b.yaw), Vec3(1, 0, 0));
        auto room = [&](const Pose& p) {
            const Vec3 c = f.in(crownOf(rig, p));
            const float roof = d.roofY - d.groundY - 0.06f + std::max(0.0f, c.x - edge) * 2.5f;
            return roof - c.y;
        };
        // A body too tall for the car sits with its hair in the lining, and
        // no bow is asked of it that sitting there does not have.
        const float need = std::min(room(seated), 0.0f) * b.seatW;
        float want = 0.0f;
        copyPose(out, m_own);
        if (room(out) < need) {
            // The first angle that does, not any: more bow is not always lower.
            // From a reclined seat a bow lifts the head first: if none will do,
            // the one that hurts least.
            float lo = 0.0f, hi = 0.0f, least = 0.0f, best = room(out);
            while (hi < 1.05f && room(out) < need) {
                lo = hi;
                hi += 0.12f;
                copyPose(m_own, out);
                bendBy(out, rig, Quat::axisAngle(axis, hi), 0.35f);
                if (room(out) > best) { best = room(out); least = hi; }
            }
            const bool found = room(out) >= need;
            for (int i = 0; i < 6; ++i) {
                const float mid = 0.5f * (lo + hi);
                copyPose(m_own, out);
                bendBy(out, rig, Quat::axisAngle(axis, mid), 0.35f);
                if (room(out) < need) lo = mid; else hi = mid;
            }
            want = found ? hi : least;
        }
        const float pace = 8.0f * m_dt;
        m_duck += clampf(want - m_duck, -pace, pace);
        copyPose(m_own, out);
        if (m_duck > 0.0f) bendBy(out, rig, Quat::axisAngle(axis, m_duck), 0.35f);
    };

    // ---- legs -----------------------------------------------------------------
    const Vec3 ahead(std::sin(b.yaw), 0, std::cos(b.yaw)), right(ahead.z, 0, -ahead.x);
    for (int i = 0; i < 2; ++i) {
        const float w = 1.0f - b.footSeat[i];
        if (w < 1.0e-3f) continue;
        const float down = saturate((standY() - (pelvis.y - foot[i].at.y + rig.ankleHeight)) / 0.45f);
        const Vec3 pole = ahead + kUp * (0.9f * down) + right * ((i ? 0.16f : -0.16f) * (1.0f + down));
        // A leg in the air comes to its full length softly: the last centimetre
        // of it is ten of the knee's.
        const Vec3 joint = out.worldPos[rig.thigh[i]], to = foot[i].at - joint;
        const float L = rig.legReach, far = length(to), knee = 0.89f * L, rest = 0.088f * L;
        const float soft = far <= knee ? far : knee + rest * (1.0f - std::exp(-(far - knee) / rest));
        const Vec3 at = joint + to * (lerpf(soft, std::min(far, 0.99f * L), foot[i].load) / std::max(far, 1.0e-3f));
        solveTwoBoneIK(out, sk, rig.thigh[i], rig.calf[i], at, pole, rig.thighLen, rig.calfLen, w);
        Quat flat = Quat::rotY(foot[i].yaw) * Quat::rotX(foot[i].pitch);
        if (fade > 0.0f) flat = slerp(flat, m_from.worldRot[rig.foot[i]], fade);
        out.localRot[rig.foot[i]] = slerp(out.localRot[rig.foot[i]], conjugate(out.worldRot[rig.calf[i]]) * flat, w);
    }
    out.computeWorld(sk);

    // ---- the hand on the door, and the back that lets it reach -----------------
    float leaned = 0.0f;
    if (b.armW > 0.0f) {
        // The whole of it is worked out first and the share of it the arm has
        // is taken after.
        const float reach = 0.965f * (rig.upperArmLen + rig.forearmLen);
        // A back bends at a back's pace too.
        const float most = std::min(m_entering || m_t > 1.4f ? 1.20f : 0.60f, m_lean + 5.0f * m_dt);
        copyPose(out, m_own);
        for (int pass = 0; pass < 8; ++pass) {
            const Vec3 sh = m_own.worldPos[rig.upperarm[doorHand]], to = b.hand - sh;
            const float gap = length(to) - kPalm * rig.handScale - reach;
            if (gap < 0.002f || leaned > most - 0.01f) break;
            const Vec3 arm = sh - m_own.worldPos[rig.spine1];
            const Vec3 axis = cross(arm, to);
            if (lengthSq(axis) < 1.0e-8f) break;
            // The back only turns the shoulder by what is square to it.
            const float lever = std::max(length(axis) / std::max(length(to), 0.05f), 0.12f);
            // ... and by nothing when the arm already points there.
            const float use = saturate((length(axis) / std::max(length(to), 0.05f) - 0.06f) / 0.14f);
            const float a = std::min(gap / lever, most - leaned) * use;
            const Quat q = Quat::axisAngle(normalize(axis), a);
            bendBy(m_own, rig, q, 0.45f);
            bendBy(out, rig, slerp(Quat::identity(), q, b.armW), 0.45f);
            leaned += a;
        }
        m_lean = leaned;
        leaned *= b.armW;
    } else m_lean = 0.0f;
    duck();
    // The other hand has the wheel, or the frame of it.
    const float rim = b.rimW * (1.0f - b.seatW * (1.0f - smoothstep01(leaned / 0.35f)));
    if (rim > 0.0f) {
        const Vec3 pole = seated.worldPos[rig.lowerarm[offHand]]
                        - (seated.worldPos[rig.upperarm[offHand]] + seated.worldPos[rig.hand[offHand]]) * 0.5f;
        armTo(out, rig, offHand, seated.worldPos[rig.hand[offHand]], pole, seated.worldRot[rig.hand[offHand]], rim);
    }
    if (b.armW > 0.0f) {
        const Vec3 sh = out.worldPos[rig.upperarm[doorHand]];
        const Vec3 way = normalizeSafe(b.hand - sh, f.out * -1.0f);
        const Vec3 pole = kUp * -0.9f + right * (doorHand ? 0.55f : -0.55f) - ahead * 0.35f;
        const Quat hand = boneLook(way, kUp);
        armTo(out, rig, doorHand, b.hand - way * (kPalm * rig.handScale), pole, hand, b.armW);
    }

    m_armW = b.armW;
    m_handTarget = b.hand;
    m_seatW = b.seatW;
    for (int i = 0; i < 2; ++i) m_planted[i] = foot[i].down;
    const Vec3 at = out.worldPos[rig.pelvis];
    m_feet = Vec3(at.x, d.groundAt(at), at.z);
    m_yaw = b.yaw;
}

// ------------------------------------------------------ from seat to seat ------
void VehicleEntry::slide(const Doorway& d, const SeatRig& a, const Pose& pa, const SeatRig& b, const Pose& pb, Pose& out) {
    const HumanRig& rig = *m_rig;
    const float u = saturate(m_slideT / cfg.slide);
    const float w = ramp5(u, 0.14f, 0.86f), lift = std::sin(PI * w);
    const Vec3 up = rotate(b.bodyRot, kUp), across = b.hip - a.hip;
    const int lead = dot(across, rotate(b.bodyRot, Vec3(1, 0, 0))) < 0.0f ? 0 : 1;

    blendBodies(rig, pa, pb, w, m_own);
    m_own.localPos[rig.root] += up * (0.15f * lift);
    m_own.computeWorld(rig.skel);
    copyPose(m_own, out);
    // Bowed over the console, and more if the roof says so.
    const Vec3 axis = rotate(b.bodyRot, Vec3(1, 0, 0));
    float bow = 0.45f * lift;
    for (int i = 0; i < 10; ++i) {
        copyPose(m_own, out);
        bendBy(out, rig, Quat::axisAngle(axis, bow), 0.4f);
        if (crownOf(rig, out).y < d.roofY - 0.03f || lift < 0.05f) break;
        bow += 0.08f * lift;
    }
    for (int i = 0; i < 2; ++i) {
        const float t = i == lead ? ramp5(u, 0.10f, 0.55f) : ramp5(u, 0.42f, 0.88f);
        const Vec3 at = lerp(pa.worldPos[rig.foot[i]], pb.worldPos[rig.foot[i]], t) + up * (0.20f * std::sin(PI * t));
        const Vec3 pole = up + rotate(b.bodyRot, Vec3(i ? 0.2f : -0.2f, 0, 0.55f));
        const float ik = std::min(1.0f, std::min(u, 1.0f - u) * 10.0f);
        const Quat rot = out.worldRot[rig.foot[i]];
        solveTwoBoneIK(out, rig.skel, rig.thigh[i], rig.calf[i], at, pole, rig.thighLen, rig.calfLen, ik);
        out.localRot[rig.foot[i]] = conjugate(out.worldRot[rig.calf[i]]) * rot;
        m_planted[i] = t <= 0.0f || t >= 1.0f;
    }
    out.computeWorld(rig.skel);
    m_seatW = 1.0f;
    m_armW = 0.0f;
    const Vec3 at = out.worldPos[rig.pelvis];
    m_feet = Vec3(at.x, d.groundY, at.z);
    m_yaw = quatYawOf(b.bodyRot);
}

// How many times faster than a body can the joints went since the last frame,
// seen from the car.
float VehicleEntry::limbPace(const Doorway& d, const Pose& p, bool keep) {
    const HumanRig& r = *m_rig;
    const int joint[kPaced] = { r.pelvis, r.head, r.lowerarm[0], r.lowerarm[1], r.hand[0], r.hand[1], r.calf[0], r.calf[1], r.foot[0], r.foot[1] };
    const Quat in = conjugate(d.bodyRot);
    float most = 0.0f;
    for (int i = 0; i < kPaced; ++i) {
        const Vec3 at = rotate(in, p.worldPos[joint[i]] - d.hinge);
        const Vec3 vel = m_paced > 0 ? (at - m_pacedAt[i]) * (1.0f / m_dt) : Vec3();
        const float pace = length(vel);
        if (m_paced > 0) most = std::max(most, pace / kLimbPace);
        // Only what is set going: slower time does not stop anything sooner.
        if (m_paced > 1 && pace > length(m_pacedVel[i])) most = std::max(most, length(vel - m_pacedVel[i]) / (kLimbPush * m_dt));
        if (keep) { m_pacedAt[i] = at; m_pacedVel[i] = vel; }
    }
    if (keep) m_paced = std::min(m_paced + 1, 2);
    return most;
}

// ---------------------------------------------------------------------- a frame
void VehicleEntry::update(float dt, const Doorway& d, const SeatRig& s,
                          const Pose& seated, Pose& out, const EntryVia& via) {
    if (!m_rig) return;
    if ((int)out.localRot.size() < m_rig->skel.count()) out.init(m_rig->skel);
    dt = clampf(dt, 1.0f / 480.0f, 1.0f / 15.0f);
    if (active() && d.treadY > d.groundY) dt *= 0.74f;      // further to go, both ways

    m_dt = dt;
    if (m_stage == EntryStage::None) {
        // Left open by somebody who walked off: it falls shut by its own weight.
        if (m_door > 0.0f) m_door = std::max(0.0f, m_door - dt * lerpf(1.1f, 2.6f, saturate(1.0f - m_door)));
        if (m_inSeat) copyPose(seated, out);
        return;
    }

    const bool cross = m_slide && via.rig && via.seated;
    const SeatRig& seat = cross ? *via.rig : s;
    const Pose& sat = cross ? *via.seated : seated;
    m_fade = std::max(0.0f, m_fade - dt);

    if (m_stage == EntryStage::SlideOut) {
        m_slideT += dt;
        if (cross && m_slideT < cfg.slide) { slide(d, s, seated, seat, sat, out); return; }
        m_stage = EntryStage::PushDoor;
        m_fade = 0.0f;
        m_t = m_t0;
    } else if (m_stage == EntryStage::SlideIn) {
        m_slideT += dt;
        m_inSeat = m_slideT > 0.8f * cfg.slide;
        if (cross && m_slideT < cfg.slide) { slide(d, seat, sat, s, seated, out); return; }
        m_stage = EntryStage::None;
        m_slide = false;
        m_inSeat = m_finished = true;
        m_seatW = 1.0f;
        copyPose(seated, out);
        return;
    } else {
        m_t += dt;
    }

    const bool noDoor = d.openAngle < 0.05f;
    if (m_entering) {
        if (m_turnBack && m_t >= (m_holdDoor ? cfg.seat + 0.50f : cfg.in + 0.10f)) {
            const Pose last = out;
            beginExit(d, &last, false);
        } else if (m_t >= (noDoor ? cfg.seat + 0.5f : cfg.in + 0.10f)) {
            m_door = m_armW = 0.0f;
            m_seatW = 1.0f;
            if (cross) {
                m_stage = EntryStage::SlideIn;
                m_slideT = 0.0f;
                copyPose(sat, out);
            } else {
                m_stage = EntryStage::None;
                m_inSeat = m_finished = true;
                copyPose(seated, out);
            }
            return;
        } else {
            m_stage = m_t < cfg.inside ? EntryStage::OpenDoor : m_t < cfg.seat ? EntryStage::GetIn : EntryStage::PullDoor;
            m_inSeat = !cross && m_t >= cfg.seat;
        }
    }
    if (!m_entering && m_stage != EntryStage::SlideOut) {
        const float end = noDoor ? 2.10f : cfg.off;
        m_stage = m_t < cfg.pushed ? EntryStage::PushDoor : m_t < cfg.out ? EntryStage::GetOut : EntryStage::ShutDoor;
        if (m_t >= end) {
            m_t = end;
            m_finished = true;
        }
    }

    // The move is written for a middling body and a car of a usual height. Where a
    // leg has further to go or folds up tighter, it takes the time a leg needs:
    // the move waits for whatever would be thrown faster than a body throws it.
    const Frame f(d, sat.worldPos[m_rig->pelvis]);
    const float before = m_t - dt, duck = m_duck, lean = m_lean;
    const Vec3 hipWas = m_hipWas;
    const bool hipKnown = m_hipKnown;
    float step = dt;
    for (int pass = 0;; ++pass) {
        Body b;
        if (m_entering) evaluateIn(d, f, seat, sat, b);
        else            evaluateOut(d, f, seat, sat, b);
        solve(d, f, b, sat, out);
        const float over = limbPace(d, out, false);
        if (over <= 1.0f || pass == 3) break;
        step *= std::max(0.94f / over, 0.4f);
        m_t = before + step;
        m_duck = duck;
        m_lean = lean;
        m_hipWas = hipWas;
        m_hipKnown = hipKnown;
        m_finished = false;
    }
    limbPace(d, out, true);
    if (m_finished) {
        m_stage = EntryStage::None;
        m_armW = 0.0f;
    }
}

} // namespace pm
