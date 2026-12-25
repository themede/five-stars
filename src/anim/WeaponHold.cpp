#include "WeaponHold.h"
#include "TrunkClear.h"
#include <algorithm>
#include <cmath>

namespace pm {

// Where the bar the hand is closed round passes, from the wrist, on the
// reference body. The palm faces the thigh in the bind pose, so it is towards
// the midline: -x on the right hand, +x on the left.
static const float kBarIn   = 0.036f;
static const float kBarDown = 0.083f;

// The right hand against the weapon, as a fixed relation: needed the other way
// round when it is the hand that leads (a fall, the blend in and out).
static void rightHandAxes(const Vec3& gx, const Vec3& gy, const Vec3& gz, const Vec3& axis,
                          Vec3& hx, Vec3& hy, Vec3& hz) {
    hz = normalize(gx * axis.x + gy * axis.y + gz * axis.z);
    hy = normalizeSafe(cross(hz, gx), gz * -1.0f);
    hx = cross(hy, hz);
}

void WeaponHold::init(const HumanRig* rig) {
    m_rig = rig;
    reset();
}

void WeaponHold::reset() {
    m_weight = m_aim = m_sprint = m_sling = m_slide = 0.0f;
    m_weightT = m_aimT = 0.0f;
    m_change = 1.0f;
    m_can = 1.0f;
    m_fresh = true;
    m_pos = Vec3(0, 0, 0);
    m_rot = Quat::identity();
}

void WeaponHold::solveArm(Pose& p, int side, const Vec3& gripWorld,
                          const Vec3& hx, const Vec3& hy, const Vec3& hz,
                          const Vec3& pole) const {
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    const float k = rig.handScale;
    const float in = ((side == 1) ? -kBarIn : kBarIn) * k;
    const Vec3 wrist = gripWorld - hx * in + hy * (kBarDown * k);

    const Vec3 sh = p.worldPos[rig.upperarm[side]];
    const float L1 = sk.boneLength(rig.lowerarm[side]);
    const float L2 = sk.boneLength(rig.hand[side]);
    const Vec3 d = wrist - sh;
    const float dl = clampf(length(d), std::fabs(L1 - L2) + 0.01f, (L1 + L2) * 0.995f);
    const Vec3 u = normalizeSafe(d, Vec3(0, -1, 0));
    Vec3 v = normalizeSafe(pole - u * dot(pole, u), Vec3(0, -1, 0));
    const float ca = clampf((L1 * L1 + dl * dl - L2 * L2) / (2.0f * L1 * dl), -1.0f, 1.0f);
    const float sa = std::sqrt(std::max(0.0f, 1.0f - ca * ca));
    Vec3 mid = sh + u * (L1 * ca) + v * (L1 * sa);
    const Vec3 end = sh + u * dl;

    // Short arms across a wide chest: the elbow swings out round the line from the
    // shoulder to the hand until the sleeve lies on the ribs, not in them.
    v = clearElbow(TrunkClear(rig, p), rig, rotate(p.worldRot[rig.chest], Vec3(1, 0, 0)), side, sh, wrist, L1, L2, v);
    mid = sh + u * (L1 * ca) + v * (L1 * sa);

    // The inside of the elbow faces away from the pole, so bind +Z does too.
    p.setWorldRot(sk, rig.upperarm[side], boneLook(normalizeSafe(mid - sh, Vec3(0, -1, 0)), v * -1.0f));
    p.computeWorld(sk);
    // The forearm splits its roll between the elbow plane and the wrist, the
    // way the two bones in it do. All of it at the wrist wrings the cuff.
    const Vec3 fd = normalizeSafe(end - mid, Vec3(0, -1, 0));
    const Vec3 a = normalizeSafe(v * -1.0f - fd * dot(v * -1.0f, fd), hz);
    const Vec3 b = normalizeSafe(hz - fd * dot(hz, fd), a);
    p.setWorldRot(sk, rig.lowerarm[side], boneLook(fd, normalizeSafe(a * 0.55f + b * 0.45f, a)));
    p.computeWorld(sk);
    p.setWorldRot(sk, rig.hand[side], quatFromBasis(hx, hy, hz));
    p.computeWorld(sk);
}

// A ramp that takes `seconds` from end to end, and its eased value.
static float rampTo(float& t, bool on, float up, float down, float dt) {
    t = on ? std::min(1.0f, t + dt / up) : std::max(0.0f, t - dt / down);
    return smoothstep01(t);
}

void WeaponHold::changeGrip(const WeaponGrip& to, bool fresh, float dt) {
    const auto same = [](const Vec3& a, const Vec3& b) { return lengthSq(a - b) < 1e-10f; };
    const bool other = !(same(to.right, m_gripTo.right) && same(to.left, m_gripTo.left) &&
                         same(to.rightAxis, m_gripTo.rightAxis) && same(to.leftAxis, m_gripTo.leftAxis) &&
                         same(to.leftPalm, m_gripTo.leftPalm) && to.longGun == m_gripTo.longGun && to.carry == m_gripTo.carry);
    // A box is not a gun: nothing to travel from.
    if (fresh || to.carry || m_gripTo.carry) {
        m_grip = m_gripTo = m_gripFrom = to; m_change = 1.0f; m_long = m_longFrom = to.longGun ? 1.0f : 0.0f;
        return;
    }
    if (other) { m_gripFrom = m_grip; m_longFrom = m_long; m_change = 0.0f; }
    m_gripTo = to;
    m_change = std::min(1.0f, m_change + dt / 0.40f);
    const float t = smoothstep01(m_change);
    m_grip = to;
    if (t >= 1.0f) { m_long = to.longGun ? 1.0f : 0.0f; return; }
    m_long = lerpf(m_longFrom, to.longGun ? 1.0f : 0.0f, t);
    const WeaponGrip& f = m_gripFrom;
    m_grip.right = lerp(f.right, to.right, t);         m_grip.left = lerp(f.left, to.left, t);
    m_grip.rightAxis = lerp(f.rightAxis, to.rightAxis, t);
    m_grip.leftAxis = lerp(f.leftAxis, to.leftAxis, t); m_grip.leftPalm = lerp(f.leftPalm, to.leftPalm, t);
    m_grip.back = lerpf(f.back, to.back, t);           m_grip.thick = lerpf(f.thick, to.thick, t);
}

// Nobody shoots a rifle square on: the chest turns the firing shoulder back and
// the other one forward, which makes room for the stock and lets the support hand
// reach. And when the aim is off to a side, the chest goes after it as far as it
// can. Each vertebra turns about the line to the neck, so the head stays where it
// is and looks where it looked.
void WeaponHold::turnToAim(const WeaponHoldInput& in, float s, float dt, Pose& pose) {
    const HumanRig& rig = *m_rig;
    const Quat cq = pose.worldRot[rig.chest];
    const Vec3 l = rotate(conjugate(cq), in.aimDir);
    const float yaw = std::atan2(l.x, l.z);
    // What is behind the back cannot be aimed at, and there is no left or right to
    // it either: the gun waits low until the body has come round far enough.
    // A long gun swings less to the side of the firing arm: the other one is too short.
    const float most = yaw > 0.0f ? lerpf(1.25f, 0.80f, m_long) : 1.20f;
    const float can = 1.0f - smoothstep01((std::fabs(yaw) - most) / 0.55f);
    m_can = s < 0.002f ? can : damp(m_can, can, 18.0f, dt);
    s *= m_can;
    if (s < 0.002f) return;
    const float turn = s * clampf(yaw + 0.62f * m_long, -0.60f, 0.80f);
    const Quat neck = pose.worldRot[rig.neck];
    const int bone[2] = { rig.spine2, rig.chest };
    for (int i = 0; i < 2; ++i) {
        const Vec3 axis = normalizeSafe(pose.worldPos[rig.neck] - pose.worldPos[bone[i]], Vec3(0, 1, 0));
        pose.setWorldRot(rig.skel, bone[i], Quat::axisAngle(axis, turn * 0.5f) * pose.worldRot[bone[i]]);
        pose.computeWorld(rig.skel);
    }
    pose.setWorldRot(rig.skel, rig.neck, neck);
    pose.computeWorld(rig.skel);
}

void WeaponHold::update(float dt, const WeaponHoldInput& in, const WeaponGrip& wanted, Pose& pose) {
    if (!m_rig) return;
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    // The hand is as long as the hand is; where the weapon is held goes across by
    // the shoulders, up by the trunk and out by the arm. The weapon stays its size.
    const float k = rig.handScale;
    // Short arms do not let it in through the ribs: half way at most.
    const float kx = rig.shoulderScale, ky = rig.trunkScale;
    const float kz = std::max(rig.armScale, 0.5f * (rig.armScale + rig.scale));

    changeGrip(wanted, m_fresh || m_weight <= 0.0f, dt);
    const WeaponGrip& grip = m_grip;
    const bool hold = in.armed && in.hands && !in.slung;
    if (m_fresh) {
        // First frame: be there, do not swing up from a hanging arm.
        m_weightT = hold ? 1.0f : 0.0f;
        m_aimT = hold && !grip.carry ? saturate(in.aim) : 0.0f; m_sprint = in.sprint; m_sling = in.slung ? 1.0f : 0.0f;
        m_fresh = false;
    }
    m_weight = rampTo(m_weightT, hold, 0.22f, 0.17f, dt);
    m_aim    = rampTo(m_aimT, hold && !grip.carry && in.aim > 0.5f, 0.15f, 0.28f, dt);
    m_sprint = damp(m_sprint, saturate(in.sprint), 7.0f, dt);
    m_sling  = damp(m_sling, in.slung ? 1.0f : 0.0f, 9.0f, dt);

    pose.computeWorld(sk);
    // While the hands change guns the muzzle goes down and comes up again.
    const float dip = m_change < 1.0f ? sq(std::sin(PI * m_change)) : 0.0f;
    turnToAim(in, m_aim * m_weight, dt, pose);
    const float s = m_aim * m_can * (1.0f - 0.25f * dip);
    const Vec3 chest = pose.worldPos[rig.chest];
    const Quat cq = pose.worldRot[rig.chest];
    const Vec3 cr = rotate(cq, Vec3(1, 0, 0)), cu = rotate(cq, Vec3(0, 1, 0)), cf = rotate(cq, Vec3(0, 0, 1));
    auto C = [&](const Vec3& l) { return cr * l.x + cu * l.y + cf * l.z; };
    auto basis = [&](const Vec3& dir, const Vec3& upRef) {
        const Vec3 z = normalizeSafe(dir, cf);
        const Vec3 x = normalizeSafe(cross(upRef, z), cr);
        return quatFromBasis(x, cross(z, x), z);
    };

    // ---- where the weapon wants to be ----
    // Low ready: grip off the sternum, muzzle across the body and down. At a
    // sprint it comes up to port arms, because a muzzle that low meets a knee.
    const float lg = m_long;
    Vec3 readyOff  = lerp(Vec3(0.060f, -0.170f, 0.300f), Vec3(0.120f, -0.140f, 0.255f), lg);
    Vec3 readyDir  = lerp(Vec3(-0.18f, -0.42f, 1.0f),    Vec3(-0.42f, -0.20f, 1.0f), lg);
    const Vec3 sprintOff = lerp(Vec3(0.070f, -0.140f, 0.250f), Vec3(0.105f, -0.105f, 0.235f), lg);
    const Vec3 sprintDir = lerp(Vec3(-0.45f, 0.30f, 0.90f),    Vec3(-0.90f, 0.42f, 0.62f), lg);
    readyOff = lerp(readyOff, sprintOff, m_sprint);
    readyDir = normalize(lerp(normalize(readyDir), normalize(sprintDir), m_sprint)) - Vec3(0.0f, 0.25f * dip, 0.0f);
    Vec3 readyPos = chest + C(Vec3(readyOff.x * kx, readyOff.y * ky, readyOff.z * kz));
    Quat readyRot = basis(C(readyDir), C(Vec3(-0.10f, 1.0f, 0.0f)));
    if (grip.carry) {
        // In front of the belly and clear of it, level whatever the back does;
        // a little higher and closer at a run.
        const float belly = 0.125f * std::max(rig.plan.at(BodyZone::Belly).z, rig.plan.at(BodyZone::Waist).z);
        const float out = std::max(belly + grip.half.z + 0.015f, lerpf(0.30f, 0.26f, m_sprint) * kz);
        readyPos = chest + cu * (lerpf(-0.190f, -0.150f, m_sprint) * ky) + cf * out;
        // Crouched, the knees come up to where it is.
        const float lap = std::max(pose.worldPos[rig.calf[0]].y, pose.worldPos[rig.calf[1]].y)
                        + 0.080f * rig.plan.at(BodyZone::Thigh).z + 0.065f * k;
        readyPos.y += clampf(lap - readyPos.y, 0.0f, 0.20f * ky);
        readyRot = basis(Vec3(cf.x, cf.y * 0.1f, cf.z), Vec3(0, 1, 0));
    }

    // The aim line, held to what a torso can turn to: past that the body has to
    // come round first, and until it does the muzzle waits at the limit.
    Vec3 l(dot(in.aimDir, cr), dot(in.aimDir, cu), dot(in.aimDir, cf));
    const float yaw = clampf(std::atan2(l.x, l.z), -1.15f, 0.95f);
    const float pit = clampf(std::asin(clampf(l.y, -1.0f, 1.0f)), -0.95f, 0.95f);
    const Vec3 aim = C(Vec3(std::sin(yaw) * std::cos(pit), std::sin(pit), std::cos(yaw) * std::cos(pit)));
    const Quat aimRot = basis(aim, Vec3(0, 1, 0));
    const Vec3 ar = rotate(aimRot, Vec3(1, 0, 0));
    // A long gun goes into the hollow of the shoulder and swings about it; a short
    // one is held out before the breastbone.
    const Vec3 pocket = pose.worldPos[rig.upperarm[1]] + C(Vec3(-0.045f * kx, -0.015f * ky, 0.129f * rig.plan.at(BodyZone::Chest).z));
    const Vec3 aimPos = lerp(chest + ar * (0.030f * kx) + cu * (0.060f * ky) + aim * (0.400f * kz),
                             pocket + aim * grip.back, lg);

    Vec3 want = lerp(readyPos, aimPos, s);
    Quat wrot = slerp(readyRot, aimRot, s);
    const Vec3 gx = rotate(wrot, Vec3(1, 0, 0)), gy = rotate(wrot, Vec3(0, 1, 0)), gz = rotate(wrot, Vec3(0, 0, 1));
    // Within reach of both arms, or not at all: a hand a palm's width off the
    // handguard is the one thing nobody misses. First the support hand takes a
    // shorter hold, the way anybody does on a long gun, and only then is the
    // weapon drawn in - drawn in first, it folds the firing arm flat.
    m_slide = 0.0f;
    {
        Vec3 hx, hy, hz, lz = normalize(gx * grip.leftAxis.x + gy * grip.leftAxis.y + gz * grip.leftAxis.z);
        rightHandAxes(gx, gy, gz, grip.rightAxis, hx, hy, hz);
        Vec3 lx = gx * grip.leftPalm.x + gy * grip.leftPalm.y + gz * grip.leftPalm.z;
        lx = normalizeSafe(lx - lz * dot(lx, lz), gy);
        const Vec3 ly = cross(lz, lx);
        const float reach = 0.985f * (sk.boneLength(rig.lowerarm[0]) + sk.boneLength(rig.hand[0]));
        const float kSlideMax = 0.210f * lg;
        {
            const Vec3 wl = want + gx * grip.left.x + gy * grip.left.y + gz * grip.left.z
                          - lx * (kBarIn * k) + ly * (kBarDown * k);
            const Vec3 d = wl - pose.worldPos[rig.upperarm[0]];
            const float along = dot(d, lz), over = lengthSq(d) - reach * reach;
            if (over > 0.0f) m_slide = clampf(along - std::sqrt(std::max(along * along - over, 0.0f)), 0.0f, kSlideMax);
        }
        // Out of the chest first, then within reach: a stock that touches the vest
        // is seen by nobody, a hand off the gun by everybody.
        if (!grip.carry && m_weight > 0.0f) {
            const TrunkClear trunk(rig, pose);
            for (int it = 0; it < 4; ++it) {
                float worst = 0.002f; Vec3 way;
                for (int n = 0; n < 5; ++n) {
                    Vec3 out;
                    const float in2 = trunk.inside(want + gz * (-grip.back + 0.11f * (float)n), grip.thick, &out);
                    if (in2 > worst) { worst = in2; way = out; }
                }
                // ... and both fists under it off a thigh that comes up.
                for (int n = 0; n < 4; ++n) {
                    Vec3 out;
                    const Vec3 at = n == 3 ? want + gz * (grip.left.z - m_slide) - gy * (0.080f * k) : n == 2 ? want - gy * (0.110f * k) : want + gz * (-grip.back + 0.10f * (float)n) - gy * 0.03f;
                    const float in2 = trunk.insideLegs(at, grip.thick, &out);
                    if (in2 > worst) { worst = in2; way = normalizeSafe(out + cu, cu); }
                }
                if (worst <= 0.002f) break;
                want = want + way * worst;
            }
        }
        for (int it = 0; it < 12; ++it) {
            const Vec3 wr = want + gx * grip.right.x + gy * grip.right.y + gz * grip.right.z
                          + hx * (kBarIn * k) + hy * (kBarDown * k);
            const Vec3 wl = want + gx * grip.left.x + gy * grip.left.y + gz * grip.left.z
                          - lx * (kBarIn * k) + ly * (kBarDown * k) - lz * m_slide;
            const Vec3 dr = wr - pose.worldPos[rig.upperarm[1]], dl = wl - pose.worldPos[rig.upperarm[0]];
            const float or_ = length(dr) - reach, ol = length(dl) - reach;
            if (or_ <= 0.0f && ol <= 0.0f) break;
            if (or_ > 0.0f) want = want - normalizeSafe(dr, gz) * or_;
            if (ol > 0.0f)  want = want - normalizeSafe(dl, gz) * ol;
        }
    }
    auto W = [&](const Vec3& p) { return want + gx * p.x + gy * p.y + gz * p.z; };
    auto D = [&](const Vec3& d) { return gx * d.x + gy * d.y + gz * d.z; };

    // ---- hands onto it ----
    if (m_weight > 0.0f) {
        Pose p = pose;
        Vec3 hx, hy, hz;
        rightHandAxes(gx, gy, gz, grip.rightAxis, hx, hy, hz);
        solveArm(p, 1, W(grip.right), hx, hy, hz, C(Vec3(0.75f, -0.75f, -0.45f)));

        hz = normalize(D(grip.leftAxis));
        hx = D(grip.leftPalm);
        hx = normalizeSafe(hx - hz * dot(hx, hz), gy);
        hy = cross(hz, hx);
        solveArm(p, 0, W(grip.left) - hz * m_slide, hx, hy, hz, C(Vec3(-0.65f, -0.85f, -0.10f)));

        for (int i = 0; i < 2; ++i) {
            const int b[3] = { rig.upperarm[i], rig.lowerarm[i], rig.hand[i] };
            for (int j = 0; j < 3; ++j)
                pose.localRot[b[j]] = (m_weight >= 1.0f) ? p.localRot[b[j]]
                                    : slerp(pose.localRot[b[j]], p.localRot[b[j]], m_weight);
        }
        pose.computeWorld(sk);
    }

    // ---- and where it actually is ----
    if (m_weight >= 1.0f) {
        m_pos = want;
        m_rot = wrot;
        return;
    }
    // Not both hands: it stays in the right one, which is what carries it
    // through a fall and through the blend either side of a hold.
    {
        const Quat hq = pose.worldRot[rig.hand[1]];
        Vec3 ax, ay, az;                             // hand axes in weapon space
        rightHandAxes(Vec3(1, 0, 0), Vec3(0, 1, 0), Vec3(0, 0, 1), grip.rightAxis, ax, ay, az);
        const Quat handInGun = quatFromBasis(ax, ay, az);
        const Quat q = normalize(hq * conjugate(handInGun));
        const Vec3 bar = pose.worldPos[rig.hand[1]] + rotate(hq, Vec3(-kBarIn, -kBarDown, 0.0f) * k);
        Vec3 pos = bar - rotate(q, grip.right);
        Quat rot = q;

        if (m_sling > 0.001f) {
            // Across the back, muzzle down past the left hip: against the jacket. The
            // pack it once lay on is only something to put on now, and it goes into that one.
            const Vec3 sp = chest + C(Vec3(0.085f * kx, 0.010f * ky, -0.175f * rig.plan.at(BodyZone::Chest).z));
            const Quat sr = basis(C(Vec3(-0.42f, -0.90f, 0.06f)), C(Vec3(0.90f, -0.42f, -0.25f)));
            const float t = smoothstep01(m_sling);
            pos = lerp(pos, sp, t);
            rot = slerp(rot, sr, t);
        }
        m_pos = pos;
        m_rot = rot;
    }
}

} // namespace pm
