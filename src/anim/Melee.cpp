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

// ---------------------------------------------------------------------------
//  What a joint can do. The arm is one thing from the shoulder to the knuckles:
//  the wrist is straight, so the fist lies on the line of the forearm, and it is
//  the elbow that decides where that line comes from.
// ---------------------------------------------------------------------------
static const float kFlexMin = 14.0f * DEG2RAD;      // the elbow of a blow never locks
static const float kFlexMax = 143.0f * DEG2RAD;     // the forearm on the biceps
static const float kAcross  = 22.0f * DEG2RAD;      // upper arm in front of the chest, past straight ahead
static const float kBehind  = 40.0f * DEG2RAD;      // ... and behind the back
static const float kTurn    = 78.0f * DEG2RAD;      // ... and about its own length
static const float kSwing   = 18.0f;                // rad/s, the elbow about the line of the arm
static const float kForeShare = 0.55f;              // of the turn of the hand, taken along the forearm

static inline float twistY(const Quat& q) { return wrapPi(2.0f * std::atan2(q.y, q.w)); }

// End to end of two bones with the joint bent by `flex`.
static inline float spanAt(float L1, float L2, float flex) {
    return std::sqrt(L1 * L1 + L2 * L2 + 2.0f * L1 * L2 * std::cos(flex));
}
// Straight on up to 88 % of the arm, then softer and softer up to its end: an
// elbow that is stopped at full length flies off sideways when it bends again.
static float easeSpan(float d, float L1, float L2) {
    const float most = spanAt(L1, L2, kFlexMin), soft = 0.88f * most;
    if (d > soft) d = soft + (most - soft) * (1.0f - std::exp(-(d - soft) / (most - soft)));
    return std::max(d, spanAt(L1, L2, kFlexMax));
}
static Vec3 elbowAt(const Vec3& S, const Vec3& K, const Vec3& bend, float L1, float L2) {
    const float d = std::max(length(K - S), 1.0e-4f);
    const float ca = clampf((L1 * L1 + d * d - L2 * L2) / (2.0f * L1 * d), -1.0f, 1.0f);
    return S + (K - S) * (L1 * ca / d) + bend * (L1 * std::sqrt(std::max(0.0f, 1.0f - ca * ca)));
}

// Which side of the line from the shoulder to the knuckles the elbow is on, said
// as an angle: 0 is where it falls by itself (under a forward arm, behind a
// hanging one), + is outwards, a quarter turn is an elbow at the height of the
// line. A direction to point at would do until the arm points there itself; then
// the elbow flips over in one frame. `u`: the line, unit.
struct ElbowSide { Vec3 low, out; };
static ElbowSide elbowSide(const Quat& chest, int side, const Vec3& u) {
    const Vec3 a = rotate(conjugate(chest), u);
    // The shortest turn from hanging to `a`, taken by the back of a hanging arm.
    const float c = 1.0f / std::max(1.0f - a.y, 0.05f);
    const Vec3 low(a.x * a.z * c, a.z * -1.0f, a.z * a.z * c - 1.0f);
    ElbowSide e;
    const Vec3 l = rotate(chest, low);
    e.low = normalizeSafe(l - u * dot(l, u), Vec3(0, -1, 0));
    e.out = cross(u, e.low) * (side ? 1.0f : -1.0f);
    return e;
}
static Vec3 elbowTo(const ElbowSide& e, float swivel) { return e.low * std::cos(swivel) + e.out * std::sin(swivel); }

// Counted from straight inwards and round by the outside: between any two of these
// the elbow never takes the short way, which is through the chest.
static float swivelOf(const ElbowSide& e, const Vec3& v) {
    const float a = std::atan2(dot(v, e.out), dot(v, e.low));
    return a < -0.5f * PI ? a + TWO_PI : a;
}

// The elbow swings round that line until the shoulder can hold it there.
static float limitShoulder(const Quat& chest, int side, const ElbowSide& e, const Vec3& S, const Vec3& K, float L1, float L2, float at) {
    const float sd = side ? 1.0f : -1.0f;
    const Quat in = conjugate(chest);
    const Vec3 down = rotate(chest, Vec3(0, -1, 0)), ahead = rotate(chest, Vec3(0, 0, 1));
    for (int it = 0; it < 16; ++it) {
        const Vec3 bend = elbowTo(e, at), tan = e.out * std::cos(at) - e.low * std::sin(at);
        const Vec3 arm = normalizeSafe(elbowAt(S, K, bend, L1, L2) - S, Vec3(0, -1, 0));
        const Vec3 a = rotate(in, arm);
        const float flat = std::sqrt(a.x * a.x + a.z * a.z);
        const float turn = std::max(std::fabs(twistY(in * boneLook(arm, bend * -1.0f))) - kTurn, 0.0f);
        const float over = std::max((std::atan2(-a.x * sd, std::fabs(a.z)) - kAcross) * saturate(flat * 2.0f), 0.0f);
        const float back = std::max(std::asin(clampf(-a.z, 0.0f, 1.0f)) - kBehind, 0.0f);
        if (turn + over + back <= 0.002f) break;
        // Out of the chest there is one way, outwards. As vectors these pushes stood
        // still when the elbow was right opposite to where it had to go.
        at += std::min(0.8f * over, 0.3f) + std::min(0.8f * turn, 0.3f) * dot(down, tan) * (over > 0.0f ? 0.0f : 1.0f) +
              std::min(0.8f * back, 0.3f) * dot(ahead, tan);
    }
    return clampf(at, -0.5f * PI, 1.5f * PI);
}

// A limb as it was found, to be put somewhere else without turning its joints
// about their own length: a fist moved by a centimetre, a leg under hips that
// have turned. `front`: the side of the upper bone the joint points to.
struct Limb { Vec3 S, E, K, v; Quat up, lo; };
static Limb grabLimb(const Pose& p, int upper, int lower, int end, float front) {
    Limb l;
    l.S = p.worldPos[(size_t)upper]; l.E = p.worldPos[(size_t)lower]; l.K = p.worldPos[(size_t)end];
    l.up = p.worldRot[(size_t)upper]; l.lo = p.worldRot[(size_t)lower];
    const Vec3 u = normalizeSafe(l.K - l.S, Vec3(0, -1, 0));
    const Vec3 b = l.E - (l.S + l.K) * 0.5f + rotate(l.up, Vec3(0, 0, front * 0.02f));
    l.v = normalizeSafe(b - u * dot(b, u), rotate(l.up, Vec3(0, 0, front)));
    return l;
}
static void seatLimb(Pose& p, const Skeleton& sk, int upper, int lower, const Limb& was, const Vec3& K, float flexMin) {
    const Vec3 S = p.worldPos[(size_t)upper];
    const float L1 = length(was.E - was.S), L2 = length(was.K - was.E);
    const Vec3 u = normalizeSafe(K - S, Vec3(0, -1, 0));
    const float d = clampf(length(K - S), spanAt(L1, L2, kFlexMax), spanAt(L1, L2, flexMin));
    const Vec3 v = normalizeSafe(was.v - u * dot(was.v, u), was.v), at = S + u * d;
    const Vec3 E = elbowAt(S, at, v, L1, L2);
    const auto look = [](const Vec3& dir, const Vec3& side) { return boneLook(normalizeSafe(dir, Vec3(0, -1, 0)), side); };
    const Quat up = look(E - S, v) * conjugate(look(was.E - was.S, was.v)) * was.up;
    const Quat lo = look(at - E, v) * conjugate(look(was.K - was.E, was.v)) * was.lo;
    const int pa = sk.bones[(size_t)upper].parent;
    p.localRot[(size_t)upper] = conjugate(pa >= 0 ? p.worldRot[(size_t)pa] : Quat::identity()) * up;
    p.localRot[(size_t)lower] = conjugate(up) * lo;
    p.worldRot[(size_t)upper] = up;
    p.worldRot[(size_t)lower] = lo;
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
    m_sink.reset(0.0f);
    m_sit.reset(0.0f);
    m_turned = 0.0f;
    m_elbow[0].on = m_elbow[1].on = false;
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
    // A hand is lifted at eight or ten metres a second, not at twenty.
    a.w0 = a.w;
    a.up = 0.0f;
    a.dur += 0.036f * (1.0f - a.w0);
    a.rise = a.dur + 0.038f + 0.036f * (1.0f - a.w0);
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
    const float share = outShare(a);
    a.t = clampf(a.t - a.dur, 0.0f, 0.040f);
    if (to == ArmPhase::Recover) {      // home from where it is, broken off or not
        a.outHeld = share;
        a.pull = 1.0f;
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
    const float has = std::atan2(f.x, f.z) - m_turned, wants = std::atan2(aim.x, aim.z);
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
    const Vec3 back = (a.kind == PunchKind::Hook) ? flat * 0.12f + side * 0.80f - Vec3(0, 0.12f, 0)
                                                : flat * -0.06f + side * 0.25f - Vec3(0, 0.22f, 0);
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
                       + up * (0.12f * k + elev * L * 0.28f);
        bulge = L * 0.30f;
    } else {
        const float r = (a.kind == PunchKind::Jab) ? cfg.reachJab : cfg.reachCross;
        // Elevation lives in `aim`. Camera pitch is often modest, so a little
        // extra lift/drop on top of the direction makes a look-up actually
        // land on the head and a look-down on the body instead of both
        // stopping at the same chest height the IK finds easiest.
        const float elev = clampf(aim.y, -0.65f, 0.65f);
        // Down the middle, not down the line of its own shoulder.
        end = shoulder + aim * (L * r) - right * (side * 0.11f * k) + up * (0.07f * k + elev * L * 0.35f);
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
    a.outHeld = outShare(a);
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

// How much of the way from the guard to the shape of the blow the arm has gone.
// The fist has turned over before it is out as far as a near face.
float Melee::outShare(const Arm& a) const {
    if (a.phase == ArmPhase::Land) return a.outHeld;
    if (a.phase == ArmPhase::Recover) return a.outHeld * a.pull;
    const float far = smoothstep01(outOf(a, a.ext) / (0.62f * fullExt(a.kind)));
    if (a.kind != PunchKind::Hook) return far;
    // The elbow of a hook is up before the fist leaves, and stays up.
    const float up = a.phase == ArmPhase::Wind ? smoothstep01(a.t / std::max(a.dur, 0.01f)) : a.phase == ArmPhase::Strike ? 1.0f : 0.0f;
    return up * lerpf(0.65f, 1.0f, far);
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
    return Vec3(p.x, shoulder.y, p.z) + flat * (0.215f * k) + Vec3(0, 0.17f * k, 0);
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

void Melee::writeArm(Pose& pose, int i, const Vec3& knuckles, float swivel, float pron,
                     const Vec3& aim, float w, float dt) {
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    const float side = (i == 0) ? -1.0f : 1.0f;
    const float L1 = sk.boneLength(rig.lowerarm[0]), L2 = sk.boneLength(rig.hand[0]), L3 = L2 + handLen(i);
    const Quat chest = pose.worldRot[rig.chest];
    const Vec3 chestRight = rotate(chest, Vec3(1, 0, 0));
    const TrunkClear trunk(rig, pose);
    const Vec3 S = pose.worldPos[rig.upperarm[i]], W0 = pose.worldPos[rig.hand[i]], E0 = pose.worldPos[rig.lowerarm[i]];
    const Quat hand0 = pose.localRot[rig.hand[i]];
    // How the gait has the two bones rolled against the way they are laid here:
    // taken along and let go of on the way up, or they jump in the first frame.
    const Limb was = grabLimb(pose, rig.upperarm[i], rig.lowerarm[i], rig.hand[i], -1.0f);
    const float rollUp = twistY(conjugate(boneLook(normalizeSafe(E0 - S, Vec3(0, -1, 0)), was.v * -1.0f)) * was.up);
    const float rollLo = twistY(conjugate(boneLook(normalizeSafe(W0 - E0, Vec3(0, -1, 0)), was.v * -1.0f)) * was.lo);
    // What clears the ribs and what the shoulder allows can both change sides in
    // one frame. The elbow does not: it swings over there.
    // Kept as a direction and not as an angle: under a hand straight above the
    // shoulder the zero of the angle turns round by itself.
    const auto swing = [&](Vec3& kept, const ElbowSide& e, const Vec3& to) {
        float at = swivelOf(e, rotate(chest, kept));
        const float go = (swivelOf(e, to) - at) * (1.0f - std::exp(-112.0f * dt));
        at += clampf(go, -kSwing * dt, kSwing * dt);
        const Vec3 v = elbowTo(e, at);
        kept = rotate(conjugate(chest), v);
        return v;
    };
    // Off the ribs and into the shoulder's range.
    const auto fit = [&](const ElbowSide& e, const Vec3& to, float below, float angle) {
        angle = limitShoulder(chest, i, e, S, to, L1, below, angle);
        angle = swivelOf(e, clearElbow(trunk, rig, chestRight, i, S, to, L1, below, elbowTo(e, angle)));
        return limitShoulder(chest, i, e, S, to, L1, below, angle);
    };
    ElbowTrack& tr = m_elbow[i];
    const float cuff = 0.045f * rig.plan.at(BodyZone::Forearm).x;

    // The arm this layer wants: a straight line from the elbow to the knuckles.
    Vec3 K = knuckles, bend, E;
    for (int it = 0; it < 4; ++it) {
        const Vec3 d = K - S;
        const Vec3 u = normalizeSafe(d, aim);
        K = S + u * easeSpan(length(d), L1, L3);
        const ElbowSide es = elbowSide(chest, i, u);
        if (it == 0) {
            bend = elbowTo(es, fit(es, K, L3, swivel));
            if (!tr.on) {
                tr.want = rotate(conjugate(chest), bend);
                tr.is = rotate(conjugate(chest), was.v);
                tr.on = true;
            }
            bend = swing(tr.want, es, bend);
        } else {
            const Vec3 v = rotate(chest, tr.want);
            bend = normalizeSafe(v - u * dot(v, u), v);
        }
        E = elbowAt(S, K, bend, L1, L3);
        // Neither the wrist nor the elbow behind it goes through the ribs.
        Vec3 out;
        const float in = trunk.inside(lerp(E, K, L2 / L3), cuff, &out);
        if (in <= 0.001f) break;
        K = K + out * in;
    }
    Vec3 wrist = lerp(E, K, L2 / L3);
    if (w >= 0.999f) {
        // Always about the line to the wrist, on the way up and here: about the
        // line to the knuckles the same elbow has another angle.
        const Vec3 u = normalizeSafe(wrist - S, aim);
        bend = swing(tr.is, elbowSide(chest, i, u), normalizeSafe((E - S) - u * dot(E - S, u), bend));
    }
    if (w < 0.999f) {
        // On its way up or down. Turning the joints straight from hanging to
        // the guard is the shortest way and it goes through the ribs, 13 cm
        // deep: so it is the wrist that travels, round the front of the body.
        const Vec3 flat = normalizeSafe(Vec3(aim.x, 0.0f, aim.z), Vec3(0, 0, 1));
        const float round = 4.0f * w * (1.0f - w) * rig.scale;
        const Vec3 goal = wrist;
        wrist = lerp(W0, goal, w);
        wrist.y = lerpf(W0.y, goal.y, w * (2.0f - w));      // up first, then out: not from under a guard
        wrist = wrist + (flat * 0.12f + rightOf(flat) * (side * 0.05f)) * round;
        const float firm = smoothstep01(w / 0.35f);
        const ElbowSide hung = elbowSide(chest, i, normalizeSafe(W0 - S, Vec3(0, -1, 0)));
        const float from = swivelOf(hung, was.v);
        // The angle of the arm wanted, about its own line to its own wrist.
        const Vec3 gu = normalizeSafe(goal - S, aim);
        const float last = swivelOf(elbowSide(chest, i, gu), (E - S) - gu * dot(E - S, gu));
        const float half = from + (last - from) * w + 1.2f * w * (1.0f - w);
        for (int it = 0; it < 3; ++it) {
            Vec3 out;
            const float in = trunk.inside(wrist, cuff, &out);
            if (in <= 0.001f) break;
            wrist = wrist + out * (in * firm);
        }
        const Vec3 d = wrist - S;
        const Vec3 u = normalizeSafe(d, Vec3(0, -1, 0));
        wrist = S + u * std::max(length(d), spanAt(L1, L2, kFlexMax));
        // The nearer it is, the more it is the arm wanted: the two meet at w = 1.
        const ElbowSide es = elbowSide(chest, i, u);
        const float mid = lerpf(half, fit(es, wrist, L2, half), firm);
        const float close = smoothstep01((w - 0.45f) / 0.50f);
        bend = swing(tr.is, es, elbowTo(es, mid + (last - mid) * close));
    }
    solveArmIK(pose, sk, rig.upperarm[i], rig.lowerarm[i], wrist, bend, L1, L2);
    // The hand turns with the forearm: half of it is gone by the wrist.
    const float turn = -side * pron;
    // The roll of the upper arm goes as the elbow bends: a bent elbow is a hinge
    // and shows it.
    const auto flexOf = [](const Vec3& s, const Vec3& e, const Vec3& h) {
        return std::acos(clampf(dot(normalizeSafe(e - s, Vec3(0, -1, 0)), normalizeSafe(h - e, Vec3(0, -1, 0))), -1.0f, 1.0f));
    };
    const float more = flexOf(S, elbowAt(S, wrist, bend, L1, L2), wrist) - flexOf(S, E0, W0);
    const Quat ru = Quat::rotY(rollUp * (1.0f - w) * (1.0f - smoothstep01(more / (55.0f * DEG2RAD))));
    pose.localRot[rig.upperarm[i]] = pose.localRot[rig.upperarm[i]] * ru;
    pose.localRot[rig.lowerarm[i]] = conjugate(ru) * pose.localRot[rig.lowerarm[i]] *
        Quat::rotY(turn * kForeShare * w + rollLo * (1.0f - w));
    pose.localRot[rig.hand[i]] = slerp(hand0, Quat::rotY(turn * (1.0f - kForeShare)), w);
}

void Melee::placeFist(Pose& pose, int hand, const Vec3& knuckles) const {
    if (!m_rig) return;
    const HumanRig& rig = *m_rig;
    const int i = hand & 1;
    // Only the arm folds: the wrist, the roll and the side of the elbow stay.
    const Limb was = grabLimb(pose, rig.upperarm[i], rig.lowerarm[i], rig.handEnd[i], -1.0f);
    seatLimb(pose, rig.skel, rig.upperarm[i], rig.lowerarm[i], was, knuckles, kFlexMin * 0.5f);
    pose.computeWorld(rig.skel);
}

// ---------------------------------------------------------------------------
//  From the ground up. The hips turn over feet that stay where the gait put
//  them, the trunk turns further on top, the head keeps looking at the man.
// ---------------------------------------------------------------------------
void Melee::driveBody(Pose& pose, const CharacterState& cs, float stance) {
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    const float hips = m_hipTwist.value, chest = m_chestTwist.value, sink = m_sink.value;
    m_turned = 0.0f;
    if (std::fabs(hips) + std::fabs(chest) + std::fabs(sink) + std::fabs(m_leanIn.value) + stance < 1.0e-4f) return;

    // A walking body has its feet to think about: less of it from the hips.
    const float still = 1.0f - 0.65f * saturate(cs.speed / 1.2f);
    const float hipYaw = hips * still;
    Limb leg[2];
    Quat foot[2], toe[2];
    Vec3 ankle[2];
    for (int s = 0; s < 2; ++s) {
        leg[s] = grabLimb(pose, rig.thigh[s], rig.calf[s], rig.foot[s], 1.0f);
        foot[s] = pose.worldRot[rig.foot[s]];
        toe[s] = pose.worldRot[rig.toe[s]];
        ankle[s] = pose.worldPos[rig.foot[s]];
        // The heel behind the blow comes up and out, about the ball of the foot.
        const float push = still * still * saturate((s ? -hips : hips) / 0.38f);
        if (push > 0.001f) {
            const Vec3 ball = pose.worldPos[rig.toe[s]];
            const Vec3 ahead = rotate(foot[s], Vec3(0, 0, 1));
            const Vec3 axis = normalizeSafe(cross(Vec3(0, 1, 0), ahead), Vec3(1, 0, 0));
            const Quat q = Quat::rotY((s ? -0.34f : 0.34f) * push) * Quat::axisAngle(axis, 0.36f * push);
            const Vec3 up = ball + rotate(q, ankle[s] - ball);
            ankle[s] = up;
            foot[s] = q * foot[s];
            toe[s] = Quat::rotY((s ? -0.34f : 0.34f) * push) * toe[s];
            // The knee goes in with it.
            leg[s].v = rotate(Quat::rotY((s ? -0.30f : 0.30f) * push), leg[s].v);
        }
    }
    const float k = rig.scale;
    pose.localPos[rig.pelvis] = pose.localPos[rig.pelvis] + Vec3(0.0f, -sink * k, (std::fabs(hips) * 0.05f - m_sit.value) * still);
    pose.localRot[rig.pelvis] = Quat::rotY(hipYaw) * pose.localRot[rig.pelvis];

    const float lean = m_leanIn.value + 0.07f * stance;
    pose.localRot[rig.spine1] = pose.localRot[rig.spine1] * Quat::rotY((hips - hipYaw) + chest * 0.25f) * Quat::rotX(lean * 0.4f);
    pose.localRot[rig.spine2] = pose.localRot[rig.spine2] * Quat::rotY(chest * 0.40f) * Quat::rotX(lean * 0.35f);
    pose.localRot[rig.chest]  = pose.localRot[rig.chest]  * Quat::rotY(chest * 0.35f) * Quat::rotX(lean * 0.25f);
    m_turned = hips + chest;
    // The chin goes down behind the shoulder, the eyes stay on the target.
    pose.localRot[rig.neck] = pose.localRot[rig.neck] * Quat::rotY(-m_turned * 0.50f) * Quat::rotX(-lean * 0.35f + 0.05f * stance);
    pose.localRot[rig.head] = pose.localRot[rig.head] * Quat::rotY(-m_turned * 0.45f) * Quat::rotX(-lean * 0.45f + 0.06f * stance);
    pose.computeWorld(sk);
    for (int s = 0; s < 2; ++s) {
        seatLimb(pose, sk, rig.thigh[s], rig.calf[s], leg[s], ankle[s], 2.0f * DEG2RAD);
        pose.localRot[rig.foot[s]] = conjugate(pose.worldRot[rig.calf[s]]) * foot[s];
        pose.localRot[rig.toe[s]] = conjugate(foot[s]) * toe[s];
    }
    pose.computeWorld(sk);
}

// ---------------------------------------------------------------------------
void Melee::update(float dt, const CharacterState& cs, Pose& pose) {
    if (!m_rig) return;
    dt = clampf(dt, 1.0f / 480.0f, 1.0f / 15.0f);

    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;

    m_turned = 0.0f;                    // the gait's pose, not turned yet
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

    float hips = 0.0f, turn = 0.0f, dip = 0.0f, press = 0.0f, sit = 0.0f;   // where the body wants to be
    bool  going = false;
    // A fighter with one arm out keeps the other by the chin.
    m_ready = ramp(m_readyT, busy(), 0.16f, 0.45f);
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

        if (a.phase == ArmPhase::Idle) continue;
        // The hips leave before the fist does, in the last part of the load.
        const float side = (i == 0) ? -1.0f : 1.0f;
        const int k = (int)a.kind;
        const float hipLoad[3] = { 0.08f, 0.20f, 0.24f }, hipFull[3] = { 0.12f, 0.28f, 0.30f };
        const float trunkLoad[3] = { 0.10f, 0.20f, 0.24f }, trunkFull[3] = { 0.20f, 0.36f, 0.36f };
        const float gain[3] = { 0.075f, 0.13f, 0.12f }, far[3] = { 0.86f, 0.86f, 0.70f };
        float back = 0.0f, full = 0.0f;
        const float u = saturate(a.t / std::max(a.dur, 0.01f));
        if (a.phase == ArmPhase::Wind) {
            // How much of the turn there is room for: with the other man close the
            // shoulder stays back, or the arm would have no way to open.
            const float want = far[k] * (sk.boneLength(rig.lowerarm[0]) + sk.boneLength(rig.hand[0]) + handLen(i));
            const float room = m_hasSpot ? length(m_spot - pose.worldPos[rig.upperarm[i]]) - want : gain[k] * m_phys.scale();
            a.fit = clampf(room / (gain[k] * m_phys.scale()), 0.40f, 1.15f);
            a.sit = clampf(0.40f * gain[k] * m_phys.scale() - room, 0.0f, 0.07f);
            full = 0.25f * smoothstep01((u - 0.50f) / 0.50f);
            back = 1.0f - 4.0f * full;
        } else if (a.phase == ArmPhase::Strike) {
            full = 0.25f + 0.75f * smoothstep01(u / (k == 2 ? 0.75f : 0.45f));
        } else if (a.phase == ArmPhase::Recover) {
            full = 1.0f - smoothstep01(a.t / std::max(a.dur * 0.55f, 0.01f));
        } else full = 1.0f;
        going = going || a.phase != ArmPhase::Recover;
        hips += side * (hipLoad[k] * back - hipFull[k] * full * a.fit);
        turn += side * (trunkLoad[k] * back - trunkFull[k] * full * a.fit);
        sit += a.sit * std::max(back, full);
        dip  += (k == 0 ? 0.008f : 0.022f) * std::max(back, full);
        press += (k == 0 ? 0.03f : 0.05f) * full * a.fit;
    }

    // The hips first, the chest on top of them and a beat later, then the fist:
    // that order is the kinetic chain. It goes fast and comes back slowly.
    follow(m_hipTwist, clampf(hips, -0.42f, 0.42f), going ? 9.5f : 4.0f, dt);
    follow(m_chestTwist, clampf(turn, -0.50f, 0.50f), going ? 7.5f : 3.6f, dt);
    follow(m_leanIn, press - m_recoil * 0.22f + 0.10f * m_open, 5.0f, dt);
    const float stance = std::max(upW, saturate(std::max(armW[0], armW[1])));
    follow(m_sit, sit, 6.0f, dt);
    follow(m_sink, dip + 0.030f * stance, 6.0f, dt);

    for (int i = 0; i < 2; ++i) {
        m_clench[i] = damp(m_clench[i], cfg.clench && armW[i] > 0.10f ? 1.0f : 0.0f, 24.0f, dt);
        if (m_clench[i] > 0.001f)
            pose.localPos[rig.handEnd[i]] = sk.bones[rig.handEnd[i]].bindLocalPos * lerpf(1.0f, kFold, m_clench[i]);
    }

    driveBody(pose, cs, stance);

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
        if (w < 0.004f) { a.hadFist = false; m_elbow[i].on = false; continue; }

        const float side = (i == 0) ? -1.0f : 1.0f;
        const float shove = saturate(a.ext) * (a.phase == ArmPhase::Idle ? 0.0f : 1.0f);
        const Quat clav = Quat::rotY(-side * (0.10f + 0.24f * shove)) *
                          Quat::rotZ(side * (0.05f + 0.12f * shove));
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

        // Elbows tucked in under the hands at the guard. A straight blow goes out
        // over a low elbow, which turns out only at the end with the fist; a hook
        // lifts it to the height of the shoulder first, and the forearm lies flat.
        const float out = outShare(a);
        const bool  hook = a.kind == PunchKind::Hook && a.phase != ArmPhase::Idle;
        const float swivel = lerpf(0.17f, hook ? 1.66f : 0.60f, out);
        // Palms to each other at the guard. Out, the palm of a straight one looks
        // down; a hook lands with the thumb a little up.
        const float pron = lerpf(0.22f, hook ? -0.45f : 1.12f, out);

        writeArm(pose, i, knuckles, swivel, pron, aim, w, dt);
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
