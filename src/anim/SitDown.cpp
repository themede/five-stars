// See SitDown.h.
#include "SitDown.h"
#include "VehicleEntry.h"
#include <algorithm>
#include <cmath>

namespace pm {

namespace {
constexpr float kStep = 0.33f, kAir = 0.30f, kFade = 0.24f;
const Vec3 kUp(0.0f, 1.0f, 0.0f);
float ramp(float t, float a, float b) { return smoothstep01((t - a) / std::max(b - a, 1.0e-3f)); }
void copyPose(const Pose& a, Pose& b) {
    b.localPos = a.localPos; b.localRot = a.localRot; b.worldPos = a.worldPos; b.worldRot = a.worldRot;
}
} // namespace

void SitDown::init(HumanRig* rig) {
    m_rig = rig;
    m_seated.init(rig);
    if (rig) for (Pose* p : { &m_fromPose, &m_seatPose, &m_own }) p->init(rig->skel);
    reset();
}

void SitDown::reset() {
    m_stage = Stage::None;
    m_leave = m_finished = false;
    m_u = m_rate = m_fade = 0.0f;
}

float SitDown::standY() const { return m_rig->plan.pelvisY - 0.018f * m_rig->legScale; }

Vec3 SitDown::ankle(const Vec3& c, float yaw, int side) const {
    return c + rotate(Quat::rotY(yaw), Vec3((side ? 1.0f : -1.0f) * 1.25f * m_rig->hipHalfWidth, m_rig->ankleHeight, 0));
}

void SitDown::sit(const SeatPlace& s, const Vec3& feet, float yaw, const Pose* from) {
    if (!m_rig) return;
    const HumanRig& rig = *m_rig;
    reset();
    m_seat = s;
    const Quat q = Quat::rotY(s.yaw);
    m_chair = chairFor(rig, s.at, q, s.height, s.depth);
    m_chair.elbows = true;
    // Where the feet are in the seat is where they stand before it: nothing has
    // to shuffle on the way down. Behind a low table that is closer in.
    const Vec3 mid = (m_chair.pedal[0] + m_chair.pedal[1]) * 0.5f - s.at;
    const float z = std::max(std::min(dot(mid, rotate(q, Vec3(0, 0, 1))), s.room - 0.13f), s.depth);
    m_stand = s.at + rotate(q, Vec3(0, 0, z));
    for (int i = 0; i < 2; ++i) m_chair.pedal[i] = ankle(m_stand, s.yaw, i);

    m_feet = feet;
    m_yaw = yaw;
    m_hip0 = standY();
    for (int i = 0; i < 2; ++i) { m_foot[i] = ankle(feet, yaw, i); m_footYaw[i] = yaw; }
    if (from && (int)from->worldPos.size() >= rig.skel.count()) {
        copyPose(*from, m_fromPose);
        m_fade = kFade;
        for (int i = 0; i < 2; ++i) {
            m_foot[i] = from->worldPos[rig.foot[i]];
            m_footYaw[i] = quatYawOf(from->worldRot[rig.foot[i]]);
        }
    }
    m_stage = Stage::In;
    plan(m_stand, s.yaw);
}

// Pairs of steps from where the feet are to `to`, turning on the way.
void SitDown::plan(const Vec3& to, float yaw) {
    m_from0 = m_feet;
    m_to0 = to;
    m_yaw0 = m_yaw;
    const float turn = wrapPi(yaw - m_yaw);
    m_yaw1 = m_yaw + turn;
    m_t = 0.0f;
    const Vec3 way(to.x - m_feet.x, 0, to.z - m_feet.z);
    const int pairs = std::min(kMost / 2, std::max(1, std::max((int)std::ceil(std::fabs(turn) / 1.75f),
                                                               (int)std::ceil(length(way) / 0.46f))));
    // The foot on the side it goes to leads; one still in the air lands first.
    const Vec3 right = rotate(Quat::rotY(m_yaw + 0.5f * turn), Vec3(1, 0, 0));
    int lead = dot(way, right) + 0.35f * turn > 0.0f ? 1 : 0;
    const float up = m_foot[1].y - m_foot[0].y;
    if (std::fabs(up) > 0.04f) lead = up > 0.0f ? 1 : 0;
    m_steps = 0;
    for (int k = 1; k <= pairs; ++k) {
        const float f = (float)k / (float)pairs, y = m_yaw + turn * f;
        for (int j = 0; j < 2; ++j) {
            const int i = j ? 1 - lead : lead;
            m_step[m_steps++] = Step{ i, ankle(m_feet + (to - m_feet) * f, y, i), y };
        }
    }
}

void SitDown::stand() {
    if (!active() || m_leave) return;
    m_leave = true;
    if (m_stage == Stage::In) {
        // Turn back from wherever it is: the step under way comes down first.
        if (canWalkOff()) { m_stage = Stage::None; m_finished = true; }
    }
}

void SitDown::update(float dt, Pose& out) {
    if (!m_rig || !active()) return;
    const HumanRig& rig = *m_rig;
    dt = clampf(dt, 1.0f / 480.0f, 1.0f / 15.0f);
    m_idle += dt;
    // Looks about a little: nobody sits like a post.
    m_chair.steerNorm = m_stage == Stage::Down && m_u >= 1.0f ? 0.55f * std::sin(m_idle * 0.43f) * std::sin(m_idle * 0.19f + 0.6f) : 0.0f;
    m_seated.update(m_chair, dt, m_seatPose);
    m_fade = std::max(0.0f, m_fade - dt);
    m_planted[0] = m_planted[1] = true;

    if (m_stage == Stage::Down) {
        // The way down and up is one line gone along at a body's own pace, so a
        // change of mind is a slowing and a turn, not a jump.
        const float want = m_leave ? -1.0f / 1.05f : 1.0f / 1.20f;
        m_rate += clampf(want - m_rate, -5.0f * dt, 5.0f * dt);
        m_u = clampf(m_u + m_rate * dt, 0.0f, 1.0f);
        if (m_u >= 1.0f) m_rate = 0.0f;
        const Vec3 fwd = rotate(Quat::rotY(m_seat.yaw), Vec3(0, 0, 1));
        const Vec3 a = m_stand + kUp * standY(), b = m_seatPose.worldPos[rig.pelvis];
        const float back = smootherstep01(m_u / 0.86f), down = smootherstep01((m_u - 0.05f) / 0.95f);
        Vec3 pelvis = lerp(a, b, back);
        pelvis.y = lerpf(a.y, b.y, down);
        const float bend = 0.78f * std::sin(PI * smoothstep01(m_u / 0.98f));
        const float pitch[2] = { 0, 0 };
        solve(pelvis, m_seat.yaw, bend, ramp(m_u, 0.50f, 1.0f), m_foot, m_footYaw, pitch, m_seatPose, out);
        m_feet = m_stand;
        m_yaw = m_seat.yaw;
        if (m_leave && m_u <= 0.0f) {
            m_stage = Stage::Out;
            // Off towards the open, looking there.
            const Vec3 off = m_seat.clear - m_stand;
            const float side = wrapPi(std::atan2(off.x, off.z) - m_seat.yaw);
            plan(m_seat.clear, m_seat.yaw + side);
        }
        (void)fwd;
        return;
    }

    // ---- stepping ---------------------------------------------------------------
    m_t += dt;
    Vec3 foot[2] = { m_foot[0], m_foot[1] };
    float yaw[2] = { m_footYaw[0], m_footYaw[1] }, pitch[2] = { 0, 0 };
    for (int j = 0; j < m_steps; ++j) {
        const Step& s = m_step[j];
        const float u = (m_t - kStep * (float)j) / kAir;
        if (u <= 0.0f) break;
        const float e = smootherstep01(u), h = std::sin(PI * saturate(u));
        foot[s.foot] = lerp(foot[s.foot], s.to, e) + kUp * (0.075f * h * rig.legScale);
        yaw[s.foot] += wrapPi(s.yaw - yaw[s.foot]) * e;
        pitch[s.foot] = u < 1.0f ? 0.45f * std::sin(PI * std::min(u * 1.6f, 1.0f)) : 0.0f;
        if (u < 1.0f) m_planted[s.foot] = false;
    }
    const float total = kStep * (float)(m_steps - 1) + kAir;
    const float p = smoothstep01((m_t + 0.05f) / (total + 0.10f)), p0 = smoothstep01(0.05f / (total + 0.10f));
    const float k = saturate((p - p0) / (1.0f - p0));
    Vec3 c = lerp(m_from0, m_to0, k);
    m_yaw = m_yaw0 + (m_yaw1 - m_yaw0) * k;
    m_feet = c;
    solve(c + kUp * (standY() - 0.012f * std::sin(PI * k)), m_yaw, 0.0f, 0.0f, foot, yaw, pitch, m_seatPose, out);
    if (m_t < total) return;
    for (int i = 0; i < 2; ++i) { m_foot[i] = foot[i]; m_footYaw[i] = yaw[i]; }
    m_yaw = wrapPi(m_yaw1);
    m_feet = m_to0;
    if (m_stage == Stage::In) {
        m_stage = Stage::Down;
        m_u = m_rate = 0.0f;
    } else {
        m_stage = Stage::None;
        m_finished = true;
    }
}

void SitDown::solve(const Vec3& hip, float yaw, float bend, float seat, const Vec3* foot, const float* footYaw,
                    const float* footPitch, const Pose& seated, Pose& out) {
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    const float fade = smoothstep01(m_fade / kFade);
    const Quat hipRot = Quat::rotY(yaw) * Quat::rotX(0.55f * bend);
    Vec3 pelvis = fade > 0.0f ? lerp(hip, m_fromPose.worldPos[rig.pelvis], fade) : hip;
    // The hips stay where both legs reach; a foot in the air asks for less.
    Vec3 at[2] = { foot[0], foot[1] };
    for (int pass = 0; pass < 6; ++pass)
        for (int i = 0; i < 2; ++i) {
            const Vec3 joint = pelvis + rotate(hipRot, Vec3((i ? 1.0f : -1.0f) * rig.hipHalfWidth, rig.plan.hipY - rig.plan.pelvisY, 0));
            const Vec3 to = at[i] - joint;
            const float gap = length(to) - 0.988f * rig.legReach;
            if (gap > 0.0f) pelvis += normalizeSafe(to, kUp * -1.0f) * gap;
        }

    m_own.resetToBind(sk);
    m_own.localPos[rig.root] = pelvis;
    m_own.localRot[rig.root] = hipRot;
    m_own.localPos[rig.pelvis] = Vec3();
    m_own.localRot[rig.spine1] = Quat::rotX(0.02f + 0.20f * bend);
    m_own.localRot[rig.spine2] = Quat::rotX(0.02f + 0.15f * bend);
    m_own.localRot[rig.chest]  = Quat::rotX(0.10f * bend);
    m_own.localRot[rig.neck]   = Quat::rotX(-0.25f * bend);
    m_own.localRot[rig.head]   = Quat::rotX(0.04f - 0.30f * bend);
    m_own.computeWorld(sk);
    for (int i = 0; i < 2; ++i) {
        // Arms hang, and go for the knees as the trunk comes over them.
        // Not into a table that is there.
        const float reach = m_seat.room < 0.9f ? 0.15f : 0.75f;
        const Quat hang = Quat::rotY(yaw) * Quat::rotX(-0.05f - reach * bend) * Quat::rotZ((i ? 1.0f : -1.0f) * 0.12f);
        m_own.setWorldRot(sk, rig.upperarm[i], hang);
        m_own.computeWorld(sk);
        m_own.localRot[rig.lowerarm[i]] = Quat::rotX(-0.22f - 0.45f * bend);
    }
    m_own.computeWorld(sk);
    if (seat > 0.0f) blendBodies(rig, m_own, seated, seat, m_own);
    if (fade > 0.0f) blendBodies(rig, m_own, m_fromPose, fade, m_own);
    copyPose(m_own, out);
    out.localPos[rig.root] = pelvis;
    out.computeWorld(sk);

    const Vec3 ahead(std::sin(yaw), 0, std::cos(yaw)), right(ahead.z, 0, -ahead.x);
    // The legs are solved to the end, towards the knees and the soles of the
    // seated pose: mixing the angles instead dips the feet into the floor.
    const float k = ramp(seat, 0.30f, 1.0f);
    for (int i = 0; i < 2 && seat < 1.0f; ++i) {
        at[i] = lerp(at[i], seated.worldPos[rig.foot[i]], k);
        const float down = saturate((standY() - (pelvis.y - at[i].y + rig.ankleHeight)) / 0.45f);
        const Vec3 pole = ahead + kUp * (0.9f * down) + right * ((i ? 0.16f : -0.16f) * (1.0f + down));
        const Vec3 knee = seated.worldPos[rig.calf[i]] - (seated.worldPos[rig.thigh[i]] + seated.worldPos[rig.foot[i]]) * 0.5f;
        solveTwoBoneIK(out, sk, rig.thigh[i], rig.calf[i], at[i], lerp(normalizeSafe(pole, ahead), normalizeSafe(knee, ahead), k),
                       rig.thighLen, rig.calfLen, 1.0f);
        Quat flat = Quat::rotY(footYaw[i]) * Quat::rotX(footPitch[i]);
        if (fade > 0.0f) flat = slerp(flat, m_fromPose.worldRot[rig.foot[i]], fade);
        flat = slerp(flat, seated.worldRot[rig.foot[i]], k);
        out.localRot[rig.foot[i]] = conjugate(out.worldRot[rig.calf[i]]) * flat;
    }
    out.computeWorld(sk);
}

} // namespace pm
