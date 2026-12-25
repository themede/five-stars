#include "Melee.h"
#include "TrunkClear.h"
#include <cmath>

namespace pm {

static inline Vec3 yawFwd(float yaw)   { return Vec3(std::sin(yaw), 0.0f, std::cos(yaw)); }
static inline Vec3 rightOf(const Vec3& fwd) { return Vec3(fwd.z, 0.0f, -fwd.x); }

// How much of the fist's travel is spent going out at full tilt. A punch is
// not a constant speed: it accelerates out of the guard, peaks just short of
// full extension and is already slowing when the elbow locks.
static inline float strikeEase(float u) { return smootherstep01(saturate(u)); }

// Aimed at somebody, the fist gets up to speed and keeps it until the arm runs
// out: it is meant to go through them, and what stops it is them. So the blow
// is as hard on a near chest as on a far one. Top speed is kSpotTop times the
// average.
static const float kSpotTop = 1.0f / 0.60f;
static inline float spotEase(float u) {
    u = saturate(u);
    const float ta = 0.70f, td = 0.10f;
    if (u < ta) return kSpotTop * u * u * 0.5f / ta;
    if (u < 1.0f - td) return kSpotTop * (u - ta * 0.5f);
    const float r = 1.0f - u;
    return 1.0f - kSpotTop * r * r * 0.5f / td;
}

// The spring in Math.h takes one explicit step, and past omega * dt = 0.83 that
// step throws it further than it was: at 30 frames a second these three were
// shaking the trunk of everybody with their fists up. This is the exact answer
// over the frame, the one Locomotion uses.
static void follow(Spring1& s, float target, float hz, float dt) {
    const float w = TWO_PI * hz;
    const float x = s.value - target;
    const float c = (s.vel + w * x) * dt;
    const float decay = std::exp(-w * dt);
    s.value = target + (x + c) * decay;
    s.vel = (s.vel - w * c) * decay;
}

void Melee::init(HumanRig* rig, uint32_t seed) {
    m_rig = rig;
    m_rng = seed ? seed : 1u;
    if (rig && rig->height > 0.5f) m_phys = makePhysique(rig->height, 0.0f);
    reset();
}

void Melee::setBody(const Physique& p) { m_phys = p; }

void Melee::reset() {
    for (int i = 0; i < 2; ++i) m_arm[i] = Arm();
    m_strike = Strike();
    m_cool = 0.0f;
    m_recoil = 0.0f;
    m_strain = 0.0f;
    m_chain = 0.0f;
    m_guardW = m_guardT = 0.0f;
    m_wantGuard = false;
    m_hasSpot = false;
    m_open = 0.0f;
    m_ready = m_readyT = 0.0f;
    for (int i = 0; i < 2; ++i) { m_clench[i] = 0.0f; m_blockOn[i] = false; m_blockW[i] = 0.0f; m_blockOff[i] = Vec3(); }
    m_hipTwist.reset(0.0f);
    m_chestTwist.reset(0.0f);
    m_leanIn.reset(0.0f);
}

float Melee::rnd01() {
    m_rng = m_rng * 1664525u + 1013904223u;
    return (float)((m_rng >> 8) & 0xFFFFFF) / 16777216.0f;
}

float Melee::armMass(PunchKind k) const {
    const float share = (k == PunchKind::Jab)   ? cfg.massJab
                      : (k == PunchKind::Cross) ? cfg.massCross
                                                : cfg.massHook;
    return m_phys.mass * share;
}

bool Melee::striking() const {
    return m_arm[0].phase == ArmPhase::Strike || m_arm[1].phase == ArmPhase::Strike;
}

float Melee::windScale() const {
    // A body that has been hit, or has nothing left, is late leaving the
    // guard. A body that just landed one is already on the way.
    return (1.0f + 0.55f * m_strain + 0.40f * m_recoil) *
           (1.0f - cfg.chainWind * m_chain);
}

float Melee::speedScale() const {
    return 1.0f - 0.38f * m_strain - 0.22f * m_recoil;
}

bool Melee::punch(int hand, PunchKind kind) {
    hand = (hand != 0) ? 1 : 0;
    if (m_cool > 0.0f) return false;
    if (m_arm[hand].phase != ArmPhase::Idle) return false;
    if (striking()) return false;            // one fist out at a time
    if (m_recoil > 0.55f) return false;      // still wearing the last one

    Arm& a = m_arm[hand];
    a.kind = kind;
    a.phase = ArmPhase::Wind;
    a.t = 0.0f;
    a.spent = false;
    a.met = false;
    a.spotted = false;
    a.dur = (kind == PunchKind::Jab)   ? cfg.windJab
          : (kind == PunchKind::Cross) ? cfg.windCross
                                       : cfg.windHook;
    // Nobody throws the same punch twice. A tenth either way is the difference
    // between a fighter and a metronome.
    a.dur *= (0.85f + 0.30f * rnd01()) * windScale();
    // Hands that hang are not at the chin the moment the button goes down: they
    // come up through the load and the first part of the way out.
    a.w0 = a.w;
    a.up = 0.0f;
    a.rise = a.dur + 0.038f;
    a.from = a.ext;
    m_lastHand = hand;
    m_cool = cfg.cooldown * (1.0f - 0.45f * m_chain);
    return true;
}

void Melee::consumeStrike() {
    if (m_strike.hand >= 0 && m_strike.hand < 2)
        m_arm[m_strike.hand].spent = true;
    m_strike.live = false;
    m_chain = saturate(m_chain + cfg.chainGain);
}

bool Melee::throwPunch(bool heavy) {
    const int hand = 1 - m_lastHand;
    // The power hand throws a straight one, the lead hand comes round the side:
    // a right cross and a left hook, which is what the stance makes easy.
    // Aimed at somebody, src/touch/Fist has already looked how far they are and
    // calls punch() itself.
    const PunchKind kind = !heavy ? PunchKind::Jab
                         : (hand == 1 ? PunchKind::Cross : PunchKind::Hook);
    return punch(hand, kind);
}

void Melee::reportContact() {
    for (int i = 0; i < 2; ++i) {
        Arm& a = m_arm[i];
        if (a.phase != ArmPhase::Strike) continue;
        // It stopped on something. No follow through into empty air.
        next(a, ArmPhase::Recover, recoverOf(a.kind));
        a.t = 0.0f;
    }
    m_strike.live = false;
}

float Melee::recoverOf(PunchKind k) const {
    return (k == PunchKind::Jab) ? cfg.recoverJab : (k == PunchKind::Cross) ? cfg.recoverCross : cfg.recoverHook;
}

// The time a phase ran over by belongs to the next one: at thirty frames a
// second three phases used to lose a whole frame between them.
void Melee::next(Arm& a, ArmPhase to, float dur) const {
    a.t = clampf(a.t - a.dur, 0.0f, 0.040f);
    if (to == ArmPhase::Recover) {      // home from where it is, broken off or not
        a.load = loadOf(a, a.ext);
        a.ext = outOf(a, a.ext);
    }
    a.phase = to;
    a.dur = dur;
    a.from = a.ext;
    if (to == ArmPhase::Recover) a.w0 = a.w;
}

void Melee::drop() {
    m_wantGuard = false;
    m_hasSpot = false;
    for (int i = 0; i < 2; ++i) {
        Arm& a = m_arm[i];
        a.spent = true;
        if (a.phase == ArmPhase::Idle || a.phase == ArmPhase::Recover) continue;
        next(a, ArmPhase::Recover, 0.16f);
        a.t = 0.0f;
    }
    m_strike.live = false;
}

// The hands go up before the chest and the blow leaves from there, whatever the
// eyes are on: turned to something behind him, a man brings the body round and
// not his arms through it.
Vec3 Melee::inFront(const Vec3& aim, const Pose& pose, float most) const {
    const Vec3 f = rotate(pose.worldRot[m_rig->chest], Vec3(0, 0, 1));
    const float has = std::atan2(f.x, f.z), wants = std::atan2(aim.x, aim.z);
    const float off = wrapPi(wants - has);
    if (std::fabs(off) <= most) return aim;
    // Straight behind is neither left nor right: from there on it comes back to the middle.
    const float back = saturate((PI - std::fabs(off)) / 0.9f);
    const float yaw = has + (off < 0.0f ? -most : most) * smoothstep01(back);
    const float flat = std::sqrt(aim.x * aim.x + aim.z * aim.z);
    return Vec3(std::sin(yaw) * flat, aim.y, std::cos(yaw) * flat);
}

// Loading: back a little and out to the side the elbow is on. Straight back is
// where the chest is. Going out, the fist swings from there into the blow; it does
// not come back to the chin first.
float Melee::loadOf(const Arm& a, float ext) const {
    if (a.phase == ArmPhase::Recover) return a.load * a.pull;
    if (a.phase != ArmPhase::Strike) return std::max(-ext, 0.0f);
    return -std::min(a.from, 0.0f) * smoothstep01((0.45f - ext) / (0.45f - a.from));
}

Vec3 Melee::loadBack(const Arm& a, int hand, const Vec3& flat, float ext) const {
    const float load = loadOf(a, ext);
    const Vec3 side = rightOf(flat) * ((hand == 0) ? -1.0f : 1.0f);
    const Vec3 back = (a.kind == PunchKind::Hook) ? flat * -0.25f + side * 0.60f
                                                : flat * -0.35f + side * 0.60f - Vec3(0, 0.35f, 0);
    return back * (load * m_phys.armLength());
}

// How far along its way out a fist is, 0 = guard. A strike sets off from the load
// and not from the guard: measured from the guard, the fist stood still through the
// load and was at full speed in the frame it passed zero, and the elbow went 13 cm.
float Melee::outOf(const Arm& a, float ext) const {
    if (a.phase != ArmPhase::Strike || a.from >= 0.0f) return std::max(ext, 0.0f);
    const float r = fullExt(a.kind);
    return std::max(0.0f, r * (ext - a.from) / (r - a.from));
}

float Melee::fullExt(PunchKind k) const {
    return (k == PunchKind::Jab) ? cfg.reachJab : (k == PunchKind::Cross) ? cfg.reachCross : cfg.reachHook;
}

// ---------------------------------------------------------------------------
//  Where the knuckles are for a given extension. Everything is measured from
//  the shoulder the gait actually produced, so a punch thrown mid-stride comes
//  out of the body that is taking that stride.
// ---------------------------------------------------------------------------
Vec3 Melee::fistTarget(const Arm& a, int hand, const CharacterState& cs,
                       const Pose& pose, float ext) const {
    const HumanRig& rig = *m_rig;
    const float k = m_phys.scale();
    const float side = (hand == 0) ? -1.0f : 1.0f;

    const Vec3 shoulder = pose.worldPos[rig.upperarm[hand]];
    const Vec3 fwd = yawFwd(cs.yaw);
    Vec3 aim = fwd;
    if (m_hasTarget)
        aim = normalizeSafe(m_target, fwd);
    aim = inFront(aim, pose);
    // The hook still travels across the body in the horizontal plane: an
    // elevated hook that also climbs is a haymaker, not a hook.
    const Vec3 flat = normalizeSafe(Vec3(aim.x, 0.0f, aim.z), fwd);
    const Vec3 right = rightOf(flat);
    const Vec3 up(0.0f, 1.0f, 0.0f);

    const float L = m_phys.armLength();

    // From the very place the guard keeps it, or it jumps there when it is home.
    const Vec3 guard = guardPoint(hand, flat, pose);
    const Vec3 load = loadBack(a, hand, flat, ext);
    ext = outOf(a, ext);
    if (ext <= 0.0f) return guard + load;

    Vec3 end;
    float bulge = 0.0f;
    if (a.kind == PunchKind::Hook) {
        // Round the side, elbow bent, and it arrives across the target rather
        // than into it - so it is shorter than a straight punch by the amount
        // the elbow never opens.
        const float elev = clampf(aim.y, -0.65f, 0.65f);
        end = shoulder + aim * (L * cfg.reachHook * 0.82f)
                       - right * (side * L * cfg.reachHook * 0.46f)
                       + up * (0.04f * k + elev * L * 0.28f);
        bulge = L * 0.30f;
    } else {
        const float r = (a.kind == PunchKind::Jab) ? cfg.reachJab : cfg.reachCross;
        // Elevation lives in `aim`. Camera pitch is often modest, so a little
        // extra lift/drop on top of the direction makes a look-up actually
        // land on the head and a look-down on the body instead of both
        // stopping at the same chest height the IK finds easiest.
        const float elev = clampf(aim.y, -0.65f, 0.65f);
        end = shoulder + aim * (L * r) + up * (0.02f * k + elev * L * 0.35f);
    }

    Vec3 p = lerp(guard, end, ext) + load;
    if (bulge > 0.0f)
        p = p + right * (side * bulge * std::sin(PI * saturate(ext)));
    return p;
}

// ---------------------------------------------------------------------------
//  Aimed at a place on a body
// ---------------------------------------------------------------------------
static const float kFold = 0.75f;       // length left of the hand's bone in a fist

static float rigArm(const HumanRig& r, bool clench) {
    return r.skel.boneLength(r.lowerarm[0]) + r.skel.boneLength(r.hand[0]) +
           r.skel.boneLength(r.handEnd[0]) * (clench ? kFold : 1.0f);
}

float Melee::handLen(int hand) const {
    return m_rig->skel.boneLength(m_rig->handEnd[0]) * lerpf(1.0f, kFold, m_clench[hand & 1]);
}

float Melee::reachOf(PunchKind kind) const {
    const float L = m_rig ? rigArm(*m_rig, cfg.clench) : m_phys.armLength();
    const float r = (kind == PunchKind::Jab) ? cfg.reachJab * 0.97f
                  : (kind == PunchKind::Cross) ? cfg.reachCross * 0.955f : 0.86f;
    const float gain = (kind == PunchKind::Jab) ? 0.7f : 1.0f;
    return L * r + cfg.twistGain * gain * m_phys.scale();
}

bool Melee::canReach(int hand, PunchKind kind, const Pose& pose, const Vec3& place) const {
    if (!m_rig) return false;
    return length(place - pose.worldPos[m_rig->upperarm[hand & 1]]) < reachOf(kind);
}

int Melee::swingHand() const {
    for (int i = 0; i < 2; ++i)
        if (m_arm[i].phase == ArmPhase::Wind || m_arm[i].phase == ArmPhase::Strike) return i;
    return -1;
}

void Melee::land(int hand, const Vec3& knuckles, const Vec3& dir) {
    Arm& a = m_arm[hand & 1];
    a.phase = ArmPhase::Land;
    a.t = 0.0f;
    a.dur = (a.kind == PunchKind::Jab)   ? cfg.landJab
          : (a.kind == PunchKind::Cross) ? cfg.landCross : cfg.landHook;
    a.spent = true;
    a.met = true;
    a.pull = 1.0f;
    a.rel = false;
    a.held = knuckles;           // world while it is held, see update()
    a.heldDir = dir;
    m_strike.live = false;
    m_chain = saturate(m_chain + cfg.chainGain);
}

// Cheekbone height, the fists nearly together, the elbows on the ribs: what is
// behind it is the jaw and the breastbone.
Vec3 Melee::guardPoint(int hand, const Vec3& flat, const Pose& pose) const {
    const float k = m_phys.scale();
    const float side = (hand == 0) ? -1.0f : 1.0f;
    const Vec3 right = rightOf(flat);
    const Vec3 shoulder = pose.worldPos[m_rig->upperarm[hand]];
    const Vec3 mid = (pose.worldPos[m_rig->upperarm[0]] + pose.worldPos[m_rig->upperarm[1]]) * 0.5f;
    const Vec3 fromMid = mid + right * (side * 0.085f * k);
    const Vec3 p = lerp(shoulder, fromMid, 0.85f);
    return Vec3(p.x, shoulder.y, p.z) + flat * (0.20f * k) + Vec3(0, 0.17f * k, 0);
}

Vec3 Melee::spotPath(const Arm& a, int hand, const Vec3& flat, const Pose& pose, float ext) const {
    const float side = (hand == 0) ? -1.0f : 1.0f;
    const Vec3 right = rightOf(flat);
    const Vec3 S = pose.worldPos[m_rig->upperarm[hand]];
    const float L = rigArm(*m_rig, cfg.clench) * 0.985f;
    const Vec3 G = guardPoint(hand, flat, pose);
    // Out of the chest's reach to a side it waits for the body to come round.
    const Vec3 P = S + inFront(m_spot - S, pose, 1.10f);
    const Vec3 load = loadBack(a, hand, flat, ext);

    ext = outOf(a, ext);
    if (ext <= 0.0f) return G + load;
    if (a.kind == PunchKind::Hook) {
        // Round the side, across the target and out past it.
        const float u = saturate(ext / cfg.reachHook);
        const Vec3 across = normalizeSafe(right * -side * 0.85f + flat * 0.50f, flat);
        const Vec3 E = P + across * (0.20f * L / 0.67f);
        const Vec3 C = P * 1.125f - G * 0.125f - across * (0.40f * L / 0.67f);
        const float v = 1.0f - u;
        Vec3 p = G * (v * v) + C * (2.0f * u * v) + E * (u * u) + load;
        const Vec3 d = p - S;
        const float len = length(d);
        return len > L ? S + d * (L / len) : p;
    }
    // From the guard through the place to where the arm ends.
    const float r = (a.kind == PunchKind::Jab) ? cfg.reachJab : cfg.reachCross;
    const float R = L * r;
    const Vec3 dir = normalizeSafe(P - G, flat);
    const Vec3 g = G - S;
    const float b = dot(g, dir), c = dot(g, g) - R * R;
    const float disc = b * b - c;
    Vec3 E = disc > 0.0f && c < 0.0f ? G + dir * (-b + std::sqrt(disc))
                                     : S + normalizeSafe(P - S, flat) * R;
    if (length(P - S) > R) E = S + normalizeSafe(P - S, flat) * R;
    return lerp(G, E, saturate(ext / r)) + load;
}

void Melee::writeArm(Pose& pose, int i, const Vec3& knuckles, const Vec3& fistAxis,
                     const Vec3& pole, const Vec3& aim, float w) const {
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    Vec3 wrist = knuckles - fistAxis * handLen(i), bend = pole;
    float ik = w;
    if (w < 0.999f) {
        // On its way up or down. Turning the joints straight from hanging to
        // the guard is the shortest way and it goes through the ribs, 13 cm
        // deep: so it is the wrist that travels, round the front of the body.
        const Vec3 S = pose.worldPos[rig.upperarm[i]], W = pose.worldPos[rig.hand[i]];
        const Vec3 E = pose.worldPos[rig.lowerarm[i]];
        const Vec3 flat = normalizeSafe(Vec3(aim.x, 0.0f, aim.z), Vec3(0, 0, 1));
        const float side = (i == 0) ? -1.0f : 1.0f;
        const float round = 4.0f * w * (1.0f - w) * rig.scale;
        const Vec3 goal = wrist;
        wrist = lerp(W, goal, w);
        wrist.y = lerpf(W.y, goal.y, w * (2.0f - w));       // up first, then out: not from under a guard
        wrist = wrist + (flat * 0.12f + rightOf(flat) * (side * 0.05f)) * round;
        bend = lerp(normalizeSafe(E - (S + W) * 0.5f, pole), normalizeSafe(pole, pole), w) +
               rightOf(flat) * (side * 0.35f * round);
        ik = smoothstep01(w / 0.06f);
    }
    const float L1 = sk.boneLength(rig.lowerarm[0]), L2 = sk.boneLength(rig.hand[0]);
    {
        // Neither the wrist nor the elbow behind it goes through the ribs.
        const TrunkClear trunk(rig, pose);
        const Vec3 sh = pose.worldPos[rig.upperarm[i]];
        const float cuff = 0.045f * rig.plan.at(BodyZone::Forearm).x;
        for (int it = 0; it < 3; ++it) {
            Vec3 out;
            const float in = trunk.inside(wrist, cuff, &out);
            if (in <= 0.001f) break;
            wrist = wrist + out * (in * ik);
        }
        const Vec3 u = normalizeSafe(wrist - sh, Vec3(0, -1, 0));
        const Vec3 v = normalizeSafe(bend - u * dot(bend, u), Vec3(0, -1, 0));
        bend = clearElbow(trunk, rig, rotate(pose.worldRot[rig.chest], Vec3(1, 0, 0)), i, sh, wrist, L1, L2, v, ik);
    }
    solveArmIK(pose, sk, rig.upperarm[i], rig.lowerarm[i], wrist, bend, L1, L2, ik);
    // The hand carries on along the punch rather than dangling.
    const Quat handWorld = boneLook(fistAxis, aim);
    const Quat handLocal = conjugate(pose.worldRot[rig.lowerarm[i]]) * handWorld;
    pose.localRot[rig.hand[i]] = slerp(pose.localRot[rig.hand[i]], handLocal, w);
}

void Melee::placeFist(Pose& pose, int hand, const Vec3& knuckles) const {
    if (!m_rig) return;
    const HumanRig& rig = *m_rig;
    const int i = hand & 1;
    const Vec3 S = pose.worldPos[rig.upperarm[i]], E = pose.worldPos[rig.lowerarm[i]];
    const Vec3 W = pose.worldPos[rig.hand[i]], F = pose.worldPos[rig.handEnd[i]];
    const Vec3 axis = normalizeSafe(F - W, Vec3(0, 1, 0));
    // Keep the bend of the wrist as it is; only the arm folds.
    Vec3 pole = E - (S + W) * 0.5f;
    if (lengthSq(pole) < 1.0e-6f) pole = Vec3(0, -1, 0);
    const Quat keep = pose.worldRot[rig.hand[i]];
    solveArmIK(pose, rig.skel, rig.upperarm[i], rig.lowerarm[i],
                   knuckles - axis * handLen(i), pole,
                   rig.skel.boneLength(rig.lowerarm[0]), rig.skel.boneLength(rig.hand[0]), 1.0f);
    pose.localRot[rig.hand[i]] = conjugate(pose.worldRot[rig.lowerarm[i]]) * keep;
    pose.computeWorld(rig.skel);
}

// ---------------------------------------------------------------------------
void Melee::update(float dt, const CharacterState& cs, Pose& pose) {
    if (!m_rig) return;
    dt = clampf(dt, 1.0f / 480.0f, 1.0f / 15.0f);

    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;

    m_cool = std::max(0.0f, m_cool - dt);
    m_recoil = damp(m_recoil, 0.0f, 6.0f, dt);
    const auto ramp = [dt](float& t, bool on, float up, float down) {
        t = on ? std::min(1.0f, t + dt / up) : std::max(0.0f, t - dt / down);
        return smoothstep01(t);
    };
    m_guardW = ramp(m_guardT, m_wantGuard, 0.17f, 0.24f);
    m_chain = damp(m_chain, 0.0f, cfg.chainDecay, dt);

    // Fist speed out of the same strength scaling everything else uses: the
    // work a shoulder can put into the arm goes with strength times the length
    // it acts over, and the arm it has to accelerate goes with body mass.
    const float vScale = std::sqrt(std::max(m_phys.strengthPerKg() * m_phys.scale(), 0.05f));
    const float travel = std::max(m_phys.armLength() * 0.70f, 0.20f);

    m_strike.live = false;
    m_open = std::max(0.0f, m_open - dt * 2.6f);

    float drive = 0.0f;       // -1..1, which way the torso is turning
    // A fighter with one arm out keeps the other by the chin.
    m_ready = ramp(m_readyT, m_hasSpot && busy(), 0.16f, 0.45f);
    const float upW = std::max(m_guardW, m_ready * 0.92f);
    float armW[2] = { upW, upW };

    for (int i = 0; i < 2; ++i) {
        Arm& a = m_arm[i];
        a.swing = a.phase == ArmPhase::Strike;
        if (a.phase != ArmPhase::Idle) armW[i] = a.w;

        const float kindSpeed = (a.kind == PunchKind::Jab)   ? 1.00f
                              : (a.kind == PunchKind::Cross) ? 0.86f
                                                             : 0.78f;
        const float peak = cfg.fistSpeed * vScale * kindSpeed * speedScale();
        const float strikeDur = clampf(travel / std::max(peak * 0.62f, 1.0f), 0.05f, 0.40f);

        switch (a.phase) {
        case ArmPhase::Wind:
            a.t += dt;
            // Chambering: the fist comes back off the guard to load the punch,
            // and a hook loads further than a jab because it has further to go.
            a.ext = -0.22f * ((a.kind == PunchKind::Jab) ? 0.5f : 1.0f) *
                    smoothstep01(saturate(a.t / std::max(a.dur, 0.01f)));
            if (a.t >= a.dur) {
                next(a, ArmPhase::Strike, strikeDur);
                a.spotted = m_hasSpot;
                if (a.spotted) {
                    // As long as this very way takes at this arm's speed.
                    const Vec3 f = normalizeSafe(Vec3(m_spot.x - cs.pos.x, 0.0f, m_spot.z - cs.pos.z),
                                                 yawFwd(cs.yaw));
                    const float r = (a.kind == PunchKind::Jab)   ? cfg.reachJab
                                  : (a.kind == PunchKind::Cross) ? cfg.reachCross
                                                                 : cfg.reachHook;
                    Vec3 was = spotPath(a, i, f, pose, a.ext);
                    float way = 0.0f;
                    for (int s = 1; s <= 8; ++s) {
                        const Vec3 p = spotPath(a, i, f, pose, lerpf(a.ext, r, (float)s / 8.0f));
                        way += length(p - was);
                        was = p;
                    }
                    const float top = peak * ((a.kind == PunchKind::Hook) ? cfg.spotHook
                                               : (a.kind == PunchKind::Cross) ? cfg.spotCross : cfg.spotStraight);
                    a.dur = clampf(kSpotTop * way / std::max(top, 1.0f), 0.05f, 0.40f);
                }
            }
            break;
        case ArmPhase::Strike: {
            a.t += dt;
            const float u = saturate(a.t / std::max(a.dur, 0.01f));
            const float r = (a.kind == PunchKind::Jab)   ? cfg.reachJab
                          : (a.kind == PunchKind::Cross) ? cfg.reachCross
                                                         : cfg.reachHook;
            a.ext = lerpf(a.from, r, a.spotted ? spotEase(u) : strikeEase(u));
            if (a.t >= a.dur) {
                a.w = armW[i] = 1.0f;
                next(a, ArmPhase::Recover, recoverOf(a.kind));
                // A miss spends the pocket. A landed punch already called
                // consumeStrike and the chain is still warm.
                if (!a.spent) {
                    m_chain = 0.0f;
                    // Nothing stopped it, so nothing brings it back but the arm.
                    if (a.spotted) { a.dur *= cfg.missOpen; m_open = 1.0f; }
                }
            }
            break;
        }
        case ArmPhase::Land:
            a.t += dt;
            // What is left of the speed goes into the other person.
            a.held = a.held + a.heldDir * (0.9f * std::exp(-a.t * 30.0f) * dt);
            if (a.t >= a.dur) next(a, ArmPhase::Recover, recoverOf(a.kind));
            break;
        case ArmPhase::Recover: {
            a.t += dt;
            const float u = saturate(a.t / std::max(a.dur, 0.01f));
            // Home by the end of it, whatever the frame rate: what was left of the
            // way used to be jumped over in the last frame.
            // It has to turn round first: at full speed from the first frame the arm
            // was 11 cm back in one.
            const auto eased = [](float t) { return t * t / (t + 0.030f); };
            const auto home = [&](float rate) { return std::max(0.0f, std::exp(-rate * eased(a.t)) - std::exp(-rate * eased(a.dur)) * u); };
            a.ext = a.from * home(9.0f);
            a.pull = home(11.0f);
            armW[i] = lerpf(a.w0, upW, smoothstep01(u));
            if (a.t >= a.dur) {
                a.phase = ArmPhase::Idle;
                a.ext = 0.0f;
                a.hadFist = false;
                armW[i] = upW;
                a.spent = false;
                a.met = false;
            }
            break;
        }
        default:
            a.ext = 0.0f;
            break;
        }

        if (a.phase == ArmPhase::Wind || a.phase == ArmPhase::Strike || a.phase == ArmPhase::Land) {
            a.up += dt;
            armW[i] = lerpf(a.w0, 1.0f, smoothstep01(a.up / a.rise));
        }
        a.w = armW[i];

        const float side = (i == 0) ? -1.0f : 1.0f;
        if (a.phase != ArmPhase::Idle) drive += side * saturate(a.ext + 0.22f);
    }

    // The torso turns into the punch and arrives a beat behind the fist: the
    // hips first, the chest after them. That lag is the kinetic chain, and it
    // is also why a punch thrown off balance has nothing behind it.
    follow(m_hipTwist, -drive * 0.20f, 5.0f, dt);
    follow(m_chestTwist, -drive * 0.34f, 3.6f, dt);
    follow(m_leanIn, std::fabs(drive) * 0.10f - m_recoil * 0.22f + 0.16f * m_open, 4.0f, dt);

    for (int i = 0; i < 2; ++i) {
        m_clench[i] = damp(m_clench[i], cfg.clench && armW[i] > 0.15f ? 1.0f : 0.0f, 16.0f, dt);
        if (m_clench[i] > 0.001f)
            pose.localPos[rig.handEnd[i]] = sk.bones[rig.handEnd[i]].bindLocalPos * lerpf(1.0f, kFold, m_clench[i]);
    }

    const float torsoW = saturate(std::max(std::max(armW[0], armW[1]), std::fabs(drive)));
    if (torsoW > 0.002f) {
        // Above the pelvis only. The legs were already solved onto the ground
        // and the pelvis is what they hang from, so turning it here would drag
        // planted feet sideways.
        pose.localRot[rig.spine1] = pose.localRot[rig.spine1] *
            Quat::rotY(m_hipTwist.value * torsoW) * Quat::rotX(m_leanIn.value * 0.4f * torsoW);
        pose.localRot[rig.spine2] = pose.localRot[rig.spine2] *
            Quat::rotY(m_chestTwist.value * 0.45f * torsoW) * Quat::rotX(m_leanIn.value * 0.35f * torsoW);
        pose.localRot[rig.chest] = pose.localRot[rig.chest] *
            Quat::rotY(m_chestTwist.value * 0.55f * torsoW) * Quat::rotX(m_leanIn.value * 0.25f * torsoW);
        pose.computeWorld(sk);
    }

    const Vec3 fwd = yawFwd(cs.yaw);
    Vec3 aim = fwd;
    if (m_hasTarget) aim = normalizeSafe(m_target, fwd);
    aim = inFront(aim, pose);
    const Vec3 flat = normalizeSafe(Vec3(aim.x, 0.0f, aim.z), fwd);
    const Vec3 right = rightOf(flat);
    const Vec3 up(0.0f, 1.0f, 0.0f);

    for (int i = 0; i < 2; ++i) {
        Arm& a = m_arm[i];
        const float w = saturate(armW[i]);
        if (w < 0.004f) { a.hadFist = false; continue; }

        const float side = (i == 0) ? -1.0f : 1.0f;
        const float shove = saturate(a.ext) * (a.phase == ArmPhase::Idle ? 0.0f : 1.0f);
        const Quat clav = Quat::rotY(-side * (0.10f + 0.22f * shove)) *
                          Quat::rotX(-0.06f * shove);
        // The shoulder has to be where it will be BEFORE the arm is solved, or the
        // fist arrives next to the place and not at it.
        pose.localRot[rig.clav[i]] = slerp(pose.localRot[rig.clav[i]], clav, w);
        pose.computeWorld(sk);

        if (a.met && a.phase == ArmPhase::Recover && !a.rel) {
            a.held = a.held - pose.worldPos[rig.upperarm[i]];
            a.rel = true;
        }
        Vec3 knuckles;
        const bool spotted = m_hasSpot && a.phase != ArmPhase::Idle;
        if (a.phase == ArmPhase::Land)      knuckles = a.held;
        else if (a.met)                     knuckles = lerp(guardPoint(i, flat, pose),
                                                pose.worldPos[rig.upperarm[i]] + a.held, a.pull);
        else if (spotted)                   knuckles = spotPath(a, i, flat, pose, a.ext);
        else if (a.phase == ArmPhase::Idle) knuckles = guardPoint(i, flat, pose);
        else                                knuckles = fistTarget(a, i, cs, pose, a.ext);

        // The guard goes to meet what is coming.
        const bool block = m_blockOn[i] && a.phase == ArmPhase::Idle;
        const Vec3 sh = pose.worldPos[rig.upperarm[i]];
        if (block) {
            const Vec3 off = m_blockAt[i] - sh;
            m_blockOff[i] = m_blockW[i] < 0.05f ? off : lerp(m_blockOff[i], off, 1.0f - std::exp(-30.0f * dt));
        }
        m_blockW[i] = damp(m_blockW[i], block ? 1.0f : 0.0f, block ? 20.0f : 8.0f, dt);
        m_blockOn[i] = false;
        if (a.phase == ArmPhase::Idle && m_blockW[i] > 0.002f)
            knuckles = lerp(knuckles, sh + m_blockOff[i], m_blockW[i]);

        // The IK chain ends at the wrist; the fist is a hand's length beyond it.
        // Which way it lies changes over the punch: at the guard the forearm is
        // vertical and the fist sits above the wrist, and by full extension the
        // whole arm is one line from the shoulder to the knuckles.
        const Vec3 outward = normalizeSafe(knuckles - pose.worldPos[rig.upperarm[i]], aim);
        const float out = a.met ? saturate(std::max(a.pull, a.ext) * 1.7f) : saturate(outOf(a, a.ext) * 1.7f);
        const Vec3 fistAxis = normalizeSafe(lerp(up, outward, out), outward);

        // Elbows tucked in under the hands at the guard, down and out through a
        // straight punch, and out to the side through a hook - which is what
        // makes a hook read as a hook at all.
        const Vec3 poleGuard = up * (-1.0f) + right * (side * 0.10f) - aim * 0.15f;
        const Vec3 poleOut = (a.kind == PunchKind::Hook && a.phase != ArmPhase::Idle)
                           ? (right * (side * 0.80f) + up * 0.10f - aim * 0.45f)
                           : (right * (side * 0.45f) - up * 0.80f - aim * 0.20f);
        Vec3 pole = lerp(poleGuard, poleOut, out);

        writeArm(pose, i, knuckles, fistAxis, pole, aim, w);
    }

    pose.computeWorld(sk);

    // ---- what the fists are doing, in world -------------------------------
    for (int i = 0; i < 2; ++i) {
        Arm& a = m_arm[i];
        const Vec3 fist = pose.worldPos[rig.handEnd[i]];
        Vec3 vel;
        const Vec3 was = a.hadFist ? a.fist : fist;
        vel = (fist - was) * (1.0f / dt);
        a.fist = fist;
        a.hadFist = true;

        const bool aimedSwing = a.spotted && a.swing;
        if ((a.phase != ArmPhase::Strike && !aimedSwing) || a.spent) continue;

        const float speed = length(vel);
        // Only a fist that is out and moving is a hit. Close to the chest it is
        // a shove at best, and on the way back it is nothing at all.
        // Asked this way round so that a fist which is not a number is no hit
        // either: every comparison with a NaN is false.
        if (!((a.ext >= 0.45f || aimedSwing) && speed >= 1.8f && speed < 1.0e3f)) continue;
        if (m_strike.live && speed <= m_strike.speed) continue;

        m_strike.live = true;
        m_strike.hand = i;
        m_strike.kind = a.kind;
        m_strike.pos = fist;
        m_strike.from = was;
        m_strike.dir = normalizeSafe(vel, yawFwd(cs.yaw));
        m_strike.speed = speed;
        m_strike.height = fist.y;
        // Momentum the knuckles carry into whatever stops them. A body is not
        // a wall, so some of it bounces: that is the restitution.
        m_strike.impulse = armMass(a.kind) * speed * (1.0f + cfg.restitution);
    }
}

} // namespace pm
