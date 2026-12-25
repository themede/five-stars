// =============================================================================
//  GetUp.cpp - see GetUp.h.
// =============================================================================
#include "GetUp.h"
#include "Probe.h"
#include "../phys/Static.h"

namespace pm {

namespace {

float sideSign(int side) { return side == 0 ? -1.0f : 1.0f; }
Vec3  flat(const Vec3& v) { return Vec3(v.x, 0.0f, v.z); }

constexpr float kPath = 0.80f;               // how firmly the parts are drawn to the plan
constexpr float kBadLeg = 0.45f;             // limp past this: nothing is put on it
constexpr float kBadArm = 0.40f;

} // namespace

void GetUp::init(const HumanRig& rig, const Physique& phys, uint32_t seed) {
    m_rig = &rig;
    m_phys = phys;
    m_k = rig.legScale;
    m_rng = (seed + 3u) * 3266489917u ^ 0x165667b1u;
    m_poser.init(rig);
    m_stand.init(rig);
    m_still.init(rig.skel);
    m_out.init(rig.skel);
}

float GetUp::rnd() {
    m_rng = m_rng * 1664525u + 1013904223u;
    return (float)((m_rng >> 8) & 0xFFFFFF) / 16777216.0f;
}

void GetUp::begin(const BodySense& s, const BodyEvent& why) {
    if (m_mode == BodyMode::Rise && m_off > 0.0f && lengthSq(why.impulse) > 0.0f) { hit(s, why.impulse); return; }
    m_failed = 0;
    m_drawn = false;
    lie(s, -1.0f);
}

void GetUp::riseFrom(const BodySense& s, const Pose& lying) {
    m_failed = 0;
    m_drawn = true;
    rise(s, lying);
}

void GetUp::hit(const BodySense& s, const Vec3& impulse) {
    m_knock = std::max(m_knock, length(impulse) / std::max(s.mass, 1.0f));
}

// ---------------------------------------------------------------------------
//  Lying
// ---------------------------------------------------------------------------
void GetUp::lie(const BodySense& s, float again) {
    m_mode = BodyMode::Lie;
    m_lieT = m_quiet = m_stir = 0.0f;
    m_standing = false;
    m_fail = 0.0f;
    m_failAt = -1.0f;
    poseFromSense(*m_rig, s, m_still);
    if (again >= 0.0f) { m_pause = again; return; }
    const float hard = saturate((m_land - 1.5f) / 6.0f), hurt = saturate((70.0f - s.health) / 70.0f);
    m_pause = clampf(0.35f + 0.90f * hard + 1.30f * hurt + 0.70f * saturate(s.strain) +
                     0.30f * std::max(s.limp[0], s.limp[1]) + 0.25f * rnd(), 0.35f, 3.2f);
}

// ---------------------------------------------------------------------------
//  The plan of a rise
// ---------------------------------------------------------------------------
Vec3 GetUp::at(float fwd, float side) const { return m_O + m_F * (fwd * m_k) + m_R * (side * m_k); }

Vec3 GetUp::onFloor(const BodySense& s, const Vec3& p) const {
    return Vec3(p.x, floorUnder(s, Vec3(p.x, m_O.y, p.z), 0.30f * m_k), p.z);
}

void GetUp::rise(const BodySense& s, const Pose& from) {
    m_mode = BodyMode::Rise;
    m_poser.start(from, s.at(Part::Pelvis).vel * 0.5f, 0.55f);
    m_out = m_poser.pose();
    plan(s);
}

void GetUp::plan(const BodySense& s) {
    const HumanRig& r = *m_rig;
    const PartSense& pel = s.at(Part::Pelvis);
    const Quat chest = s.at(Part::Chest).rot;
    const Vec3 right = rotate(chest, Vec3(1, 0, 0));
    const float floor0 = floorUnder(s, pel.pos, 0.15f * m_k);
    const float hips = (pel.pos.y - floor0) / m_k;

    // ---- how it lies ---------------------------------------------------------
    const Vec3 upF = flat(s.up), fwF = flat(s.fwd);
    if (s.up.y > 0.80f && hips > 0.75f) m_lying = Lying::Standing;
    else if (s.up.y > 0.50f) m_lying = hips > 0.30f ? Lying::Kneeling : Lying::Sitting;
    else if (s.fwd.y < -0.42f) m_lying = Lying::Front;
    else if (s.fwd.y > 0.55f) m_lying = Lying::Back;
    else m_lying = Lying::Side;
    m_down = right.y < 0.0f ? 1 : 0;

    // Off its front it goes the way its head points, off its back the way its
    // feet do: no turning round on the ground.
    const Vec3 any = yawForward(s.yaw);
    if (m_lying == Lying::Back) m_F = normalizeSafe(-upF, any);
    else if (m_lying == Lying::Front || m_lying == Lying::Side) m_F = normalizeSafe(upF, any);
    else m_F = normalizeSafe(fwF, any);
    m_yaw = std::atan2(m_F.x, m_F.z);
    m_R = yawRight3(m_yaw);
    m_O = Vec3(pel.pos.x, floor0, pel.pos.z);
    m_q0 = pel.rot;

    // ---- who it is -----------------------------------------------------------
    const float hurt = saturate((60.0f - s.health) / 60.0f), limp = std::max(s.limp[0], s.limp[1]);
    const float bmi = s.mass / std::max(s.height * s.height, 0.5f);
    m_slow = clampf(1.0f + 0.30f * saturate(s.strain) + 0.45f * hurt + 0.12f * limp + 0.12f * saturate((bmi - 25.0f) / 12.0f) +
                    0.05f * (rnd() * 2.0f - 1.0f) + 0.10f * (float)m_failed, 0.92f, 1.60f);
    const float spent = std::max(saturate((s.strain - 0.45f) / 0.55f), saturate((45.0f - s.health) / 45.0f));
    m_rest = spent > 0.0f ? 0.35f + 1.1f * spent : 0.0f;
    if (std::fabs(s.limp[0] - s.limp[1]) > 0.15f) m_lead = s.limp[0] < s.limp[1] ? 0 : 1;
    else if (m_lying == Lying::Side) m_lead = 1 - m_down;
    else if (m_lying == Lying::Kneeling)
        m_lead = s.at(Part::ShinL).pos.y > s.at(Part::ShinR).pos.y ? 0 : 1;
    else {
        m_lead = rnd() < 0.5f ? 0 : 1;
        // With something upright on one side, the hand on that side is the one
        // left free for it.
        float near[2] = { 9.0f, 9.0f };
        for (int i = 0; i < 2 && s.world; ++i) {
            SurfaceHit h;
            const Vec3 from = Vec3(m_O.x, floor0 + 0.92f * m_k, m_O.z);
            if (probeWorld(*s.world, from, from + m_R * (sideSign(i) * 0.80f * m_k), h) && std::fabs(h.normal.y) < 0.4f)
                near[i] = length(h.point - from);
        }
        if (near[0] != near[1]) m_lead = near[0] < near[1] ? 1 : 0;
    }
    const int trail = 1 - m_lead;
    const bool lame = s.limp[trail] > kBadLeg;

    // On its back with one leg good: nobody gets out of a squat on that. It
    // turns over on the good side and comes up over the hands.
    m_roll = 0.0f;
    m_front = dot(fwF, m_R) > 0.0f ? 1.0f : -1.0f;
    if (lame && m_lying == Lying::Back) {
        m_lying = Lying::Side;
        m_down = m_weakArm[m_lead] <= kBadArm ? m_lead : trail;
        m_F = normalizeSafe(upF, any);
        m_yaw = std::atan2(m_F.x, m_F.z);
        m_R = yawRight3(m_yaw);
        m_front = dot(right, m_R) * sideSign(m_down) > 0.0f ? 1.0f : -1.0f;
        const Quat prone = Quat::rotY(m_yaw) * Quat::rotX(HALF_PI);
        const Vec3 d(sideSign(m_down), 0, 0);
        m_roll = rotate(prone * Quat::rotY(HALF_PI), d).y < 0.0f ? PI : -PI;
        m_q0 = conjugate(prone * Quat::rotY(m_roll)) * m_q0;     // what is left of how it lay
    }

    // ---- where everything goes -----------------------------------------------
    const bool back = m_lying == Lying::Back || m_lying == Lying::Sitting;
    const float over = m_lying == Lying::Side ? m_front * (m_roll != 0.0f ? 0.26f : 0.13f) : 0.0f;     // it rolls on to its front
    m_O = m_O + m_R * (over * m_k);
    const float ls = sideSign(m_lead), hip = r.hipHalfWidth / m_k;
    m_aft = m_lying == Lying::Front ? 0.18f : (m_lying == Lying::Side ? 0.12f : 0.0f);      // the hips go back over the knees, not the knees forward
    const float foot = (back ? tempo(0.41f, 0.36f) : 0.31f) - m_aft, knee = (back ? 0.05f : -0.23f) - m_aft;
    m_L = at(foot, ls * (hip + 0.03f));
    m_body = StandPose::bodyFor(r, m_lead, m_L, m_yaw);
    const Vec3 clear = clearOfWalls(s, m_body, m_phys.radius() + 0.03f, r.scale, -m_F);
    const Vec3 shift = clampLength(flat(clear - m_body), 0.40f * m_k);
    m_O = m_O + shift;
    m_L = onFloor(s, m_L + shift);
    m_body = StandPose::bodyFor(r, m_lead, m_L, m_yaw);
    m_K = onFloor(s, at(knee, -ls * (hip + 0.02f)));
    if (lame) m_K.y += 0.035f * m_k;

    // ---- the trunk, s and k metres -------------------------------------------
    m_keyN = 0;
    const auto key = [&](float t, float f, float u, float pitch, float bend, float head) {
        m_key[m_keyN++] = { t, f, u, pitch * DEG2RAD, bend, head };
    };
    const Vec3 d0 = pel.pos - m_O;
    m_side0 = dot(d0, m_R);
    m_start = { 0.0f, dot(d0, m_F) / m_k, (pel.pos.y - m_O.y) / m_k, 0.0f, 0.0f, 0.0f };
    m_t0 = -1.0f;
    m_t = 0.0f;
    float T;                                                     // on one knee
    if (back) {
        key(0.35f, 0.00f, 0.120f, -78, 0.18f, 0.40f);
        key(0.65f, 0.00f, tempo(0.130f, 0.122f), -46, 0.42f, 0.35f);
        key(0.95f, 0.00f, tempo(0.152f, 0.125f), -14, 0.42f, 0.00f);
        key(1.22f, 0.06f, tempo(0.215f, 0.200f),  22, 0.50f, -0.25f);          // rocks forward on to both feet
        T = 1.50f;
        m_restAt = 0.98f;
        if (m_lying == Lying::Sitting) m_t = 0.50f;
    } else {
        const float w = m_lying == Lying::Side ? 0.12f : 0.0f;
        if (w > 0.0f) key(0.40f, 0.00f, tempo(0.205f, 0.150f), 84, -0.05f, -0.20f);
        else key(0.35f, 0.00f, tempo(0.140f, 0.125f), 87, -0.16f, -0.25f);
        key(0.70f + w, -0.04f - 0.30f * m_aft, 0.265f, 72, -0.10f, -0.35f);
        key(1.04f + w, -0.03f - m_aft, 0.460f, 80, 0.04f, -0.45f);        // the hips ahead of the knees, not over them: a thigh that comes upright jerks the knee
        if (lame) {
            key(1.26f + w, -0.04f - m_aft, 0.505f, 84, 0.06f, -0.45f);
            key(1.48f + w, -0.04f - m_aft, 0.510f, 74, 0.20f, -0.45f);
        }
        else {
            key(1.26f + w, -0.04f - m_aft, 0.505f, 84, 0.06f, -0.45f);      // room for the knee to come through
            // The hands are on the ground until the foot is.
            if (m_drawn) key(1.48f + w, -0.05f - m_aft, 0.495f, 86, 0.12f, -0.45f);
            else key(1.48f + w, -0.05f - m_aft, 0.520f, 40, 0.18f, -0.25f);
        }
        T = (lame ? 1.80f : tempo(1.92f, 1.80f)) + w;
        m_restAt = T + 0.02f;
        if (m_lying == Lying::Kneeling) { m_t = 1.14f + w; m_t0 = m_t - 0.001f; }
        if (m_roll != 0.0f) { m_t = -0.30f; m_t0 = m_t - 0.001f; }
    }
    m_start.t = m_t;
    m_kneel = T;
    const float q = back || lame || !m_drawn ? 0.0f : 0.14f;                 // sound legs do not wait on the knee
    m_up = T + 0.26f - q;
    m_step = T + 0.52f - q;
    m_end = T + 1.02f - q;
    const float B = dot(m_body - m_O, m_F) / m_k;
    if (back) {                                                  // a squat, the weight over both feet
        key(T, foot - 0.21f, 0.360f, 46, 0.42f, -0.40f);
        key(T + 0.26f, foot - 0.19f, 0.500f, 46, 0.34f, -0.40f);
        key(T + 0.54f, B - 0.13f, 0.720f, 38, 0.26f, -0.32f);
    } else if (lame) {                                           // over the good leg and the hands, the other one trails
        key(T, foot - 0.34f, 0.500f, 68, 0.45f, -0.45f);    // the hands are on the ground still
        key(T + 0.26f, foot - 0.26f, 0.540f, 58, 0.42f, -0.45f);
        key(T + 0.54f, B - 0.13f, 0.720f, 44, 0.32f, -0.35f);
    } else {
        if (m_drawn) key(T, foot - 0.37f, 0.530f, 30, 0.24f, -0.20f);
        else key(T, foot - 0.40f, 0.530f, 16, 0.18f, -0.05f);
        key(T + 0.26f - q, foot - 0.30f, tempo(0.555f, 0.545f), 38, 0.30f, -0.38f);
        key(T + 0.54f - q, B - 0.13f, 0.730f, 37, 0.24f, -0.32f);
    }
    key(T + 0.82f - q, B - 0.03f, 0.900f, 16, 0.12f, -0.12f);
    key(T + 1.04f - q, B, 0.955f, 4, 0.05f, 0.0f);

    // ---- once in a while it does not work the first time ----------------------
    const float weak = 0.75f * saturate((38.0f - s.health) / 38.0f) + 0.5f * saturate((s.strain - 0.75f) / 0.25f);
    m_failAt = !m_drawn && m_failed == 0 && rnd() < weak ? m_up + 0.16f + 0.12f * rnd() : -1.0f;
    m_fail = 0.0f;
    m_wall = m_wallHand = false;
    m_settle = m_path = m_off = m_hitch = m_knock = 0.0f;
    m_standing = false;
    m_poser.floorY = m_O.y;
    m_poser.floorFrom = m_O;
    {
        // The slope, where it is one and not a kerb.
        const float d = 0.45f * m_k;
        const auto rise = [&](const Vec3& way) {
            const float a = onFloor(s, m_O + way * d).y - m_O.y, b = m_O.y - onFloor(s, m_O - way * d).y;
            return std::fabs(a - b) < 0.05f ? 0.5f * (a + b) / d : 0.0f;
        };
        m_poser.floorTilt = Vec3(rise(Vec3(1, 0, 0)), 0.0f, rise(Vec3(0, 0, 1)));
    }
    m_poser.drawn = m_poser.heelGives = m_drawn;
    m_poser.fixHz = tempo(13.0f, 9.0f);
    m_poser.bodyHz = 2.6f;
    m_poser.trunkHz = 2.6f;
    m_poser.limbHz = 2.8f;

    if (m_lying == Lying::Kneeling) {
        const Vec3 kn = m_poser.pose().worldPos[(size_t)r.calf[trail]];
        m_K = onFloor(s, kn);
        m_poser.move(2 + trail, m_poser.kneeAt(trail, m_K, -m_F), 0.25f, 0.0f);
    }
    if (m_lying == Lying::Standing) {                            // nothing to do but find the gait again
        const Vec3 a = m_poser.pose().worldPos[(size_t)r.foot[m_lead]];
        m_L = onFloor(s, a);
        m_body = StandPose::bodyFor(r, m_lead, m_L, m_yaw);
        m_t0 = m_step - 0.01f;
        m_t = m_start.t = m_step;
        m_poser.move(2 + m_lead, m_poser.footAt(m_lead, m_L, StandPose::plantYaw(m_lead, m_yaw)), 0.10f, 0.0f);
    }
}

// Something upright within an arm's length of where it kneels.
void GetUp::findWall(const BodySense& s) {
    m_wall = false;
    if (!s.world) return;
    const int hand = 1 - m_lead;                                 // the other one is on the knee
    if (m_weakArm[hand] > kBadArm) return;
    const float ss = sideSign(hand);
    const Vec3 from = m_K + Vec3(0, 0.92f * m_k, 0);
    float best = 1.0e9f;
    for (const Vec3& d : { m_R * ss, normalizeSafe(m_R * ss + m_F, m_F), m_F }) {
        SurfaceHit h;
        if (!probeWorld(*s.world, from, from + d * (0.62f * m_k), h) || std::fabs(h.normal.y) > 0.4f) continue;
        const float l = length(h.point - from);
        if (l < 0.16f * m_k || l >= best) continue;
        best = l;
        m_wall = true;
        m_wallSide = hand;
        m_wallAt = h.point;
        m_wallN = h.normal;
    }
}

// ---------------------------------------------------------------------------
//  What it leans on, in order
// ---------------------------------------------------------------------------
void GetUp::hands(const BodySense& s) {
    const bool back = m_lying == Lying::Back || m_lying == Lying::Sitting;
    const int trail = 1 - m_lead;
    const float trunk = (m_rig->hipHeight > 0.0f ? 0.47f * m_rig->trunkScale : 0.47f) / m_k;       // hips to shoulders, in k
    const auto good = [&](int i) { return m_weakArm[i] <= kBadArm; };
    const auto palm = [&](int i, float f, float side, const Vec3& fingers, const Vec3& elbow) {
        const Vec3 g = onFloor(s, at(f, side));
        return m_poser.palmAt(i, g, Vec3(0, 1, 0), fingers, g + elbow * m_k);
    };
    const BodyPoser::Place loose;

    // A bad arm stays against the belly the whole way.
    for (int i = 0; i < 2; ++i) {
        BodyPoser::ArmShape& a = m_poser.arm[i];
        if (!good(i)) { a.raise = 0.30f; a.spread = 0.06f; a.elbow = 1.70f; a.turn = 1.15f; }
        else if (m_t >= m_kneel) { a.raise = 0.20f; a.spread = 0.20f; a.elbow = 0.35f; a.turn = 0.0f; }
        else if (back && i == trail) { a.raise = -0.30f; a.spread = 0.30f; a.elbow = 0.70f; a.turn = 0.0f; }       // the one that props it up
        else if (back) { a.raise = 0.55f; a.spread = 0.22f; a.elbow = 0.75f; a.turn = 0.0f; }
    }

    if (back) {
        int post = trail;
        if (!good(post) && good(m_lead)) post = m_lead;
        const int other = 1 - post;
        const float ps = sideSign(post);
        // Down before the trunk comes up over it, or the arm is still on its way
        // to the ground when the ground is where the elbow should be.
        if (now(0.10f) && good(post))
            m_poser.move(post, palm(post, -0.20f, ps * 0.31f, m_R * ps + m_F * 0.6f, m_R * (ps * 0.10f) - m_F * 0.26f + Vec3(0, 0.22f, 0)), 0.40f, 0.03f * m_k);
        if (now(0.62f) && good(other))
            m_poser.move(other, m_poser.onThigh(other, m_lead), 0.36f, 0.02f * m_k);
        if (now(tempo(1.04f, 1.20f)) && good(post)) m_poser.move(post, loose, 0.40f, 0.03f * m_k);
        if (now(m_kneel - 0.02f) && good(m_lead) && post == m_lead)
            m_poser.move(m_lead, m_poser.onThigh(m_lead, m_lead), 0.30f, 0.03f * m_k);
    } else if (m_lying == Lying::Front || m_lying == Lying::Side) {
        const float w = m_lying == Lying::Side ? 0.12f : 0.0f;
        const float reach = trunk - 0.05f - m_aft;
        const auto place = [&](int i) {                          // on all fours
            const float ss = sideSign(i) * (good(1 - i) ? 0.235f : 0.10f);
            return palm(i, reach, ss, m_F + m_R * (sideSign(i) * 0.15f), m_R * (sideSign(i) * 0.26f) - m_F * 0.22f + Vec3(0, 0.24f, 0));
        };
        if (w == 0.0f) {
            for (int i = 0; i < 2; ++i)
                if (now(0.0f + 0.05f * (float)(i == m_lead)) && good(i)) m_poser.move(i, place(i), 0.36f, 0.05f * m_k);
        } else {
            const int d = m_down, u = 1 - d;
            // Knees up in front first: the free shape, before they are put down.
            if (now(m_roll != 0.0f ? -0.30f : 0.0f)) for (int i = 0; i < 2; ++i) { m_poser.leg[i].hip = 0.75f; m_poser.leg[i].knee = 1.25f; }
            const float front = m_front;
            if (now(0.0f) && good(u))
                m_poser.move(u, palm(u, reach - 0.10f, front * 0.17f, m_R * front + m_F * 0.6f, m_F * -0.10f + m_R * (front * -0.05f) + Vec3(0, 0.30f, 0)), 0.36f, 0.05f * m_k);
            if (now(0.10f) && good(d))
                m_poser.move(d, m_poser.elbowAt(d, onFloor(s, at(reach + 0.02f, front * -0.05f)), m_R * front + m_F * 0.7f), 0.34f, 0.02f * m_k);
            if (now(0.62f) && good(d)) m_poser.move(d, place(d), 0.30f, 0.03f * m_k);
            if (now(0.84f) && good(u)) m_poser.move(u, place(u), 0.28f, 0.04f * m_k);
        }
        // Off the ground again: one to the knee, one to a wall or nowhere.
        const bool lame = s.limp[trail] > kBadLeg;
        if (now((lame ? 1.32f : tempo(1.26f, 1.32f)) + w) && good(m_lead)) m_poser.move(m_lead, m_poser.onThigh(m_lead, m_lead), 0.36f, 0.05f * m_k);
        // Long legs take the shoulders out of reach of the ground sooner than the plan says.
        const bool taken = m_drawn && !lame && m_t > 1.15f + w && m_poser.goingTo(trail).kind == BodyPoser::Hold::World && m_poser.stretched(trail);
        if ((now((lame ? m_kneel + 0.16f : 1.40f + w)) || taken) && good(trail) && m_poser.goingTo(trail).kind != BodyPoser::Hold::Free)
            m_poser.move(trail, loose, 0.36f, 0.05f * m_k);
    } else if (now(m_kneel - 0.25f) && good(m_lead)) {
        m_poser.move(m_lead, m_poser.onThigh(m_lead, m_lead), 0.30f, 0.05f * m_k);
    }

    if (now(m_kneel - 0.10f)) {
        findWall(s);
        if (m_wall) {
            const Vec3 sh = m_K + Vec3(0, 0.95f * m_k, 0);
            BodyPoser::Place p = m_poser.palmAt(m_wallSide, m_wallAt, m_wallN, Vec3(0, 1, 0) + m_F * 0.3f,
                                                (sh + m_wallAt) * 0.5f + Vec3(0, -0.25f * m_k, 0));
            p.carry = 0.0f;                                      // it steadies, the legs lift
            m_poser.move(m_wallSide, p, 0.34f, 0.0f);
            m_wallHand = true;
        }
    }
    if (now(m_up + 0.34f) && good(m_lead)) m_poser.move(m_lead, loose, 0.40f, 0.0f);
    if (m_wallHand && now(m_end - 0.16f)) { m_poser.move(m_wallSide, loose, 0.36f, 0.0f); m_wallHand = false; }
}

void GetUp::legs(const BodySense& s) {
    const bool back = m_lying == Lying::Back || m_lying == Lying::Sitting;
    const int trail = 1 - m_lead;
    const float ts = sideSign(trail), hip = m_rig->hipHalfWidth / m_k;
    const bool lame = s.limp[trail] > kBadLeg;
    const auto kneel = [&](int i, const Vec3& g) {
        if (i == trail && lame) {                                // no weight on it: it is dragged along behind, on the side of the shoe
            BodyPoser::Place p = m_poser.footAt(i, onFloor(s, at(-0.82f - m_aft, ts * (hip + 0.05f))), m_yaw + ts * 0.35f, 1.0f);
            p.carry = 0.0f;
            return p;
        }
        return m_poser.kneeAt(i, g, -m_F, true);
    };
    const float toe = StandPose::plantYaw(m_lead, m_yaw);
    if (back) {
        if (now(0.0f)) m_poser.move(2 + m_lead, m_poser.footAt(m_lead, m_L, toe), 0.46f, 0.07f * m_k);
        if (now(0.10f))
            m_poser.move(2 + trail, m_drawn ? m_poser.footAt(trail, onFloor(s, StandPose::plant(*m_rig, trail, m_body, m_yaw)), StandPose::plantYaw(trail, m_yaw))      // where the gait will have it: no step later
                                            : m_poser.footAt(trail, onFloor(s, at(0.33f, ts * (hip + 0.06f))), m_yaw + ts * 0.25f), 0.50f, 0.06f * m_k);
    } else if (m_lying == Lying::Front || m_lying == Lying::Side) {
        const float w = m_lying == Lying::Side ? 0.12f : 0.0f;
        const Vec3 other = onFloor(s, at(-0.21f - m_aft, -ts * (hip + 0.03f)));
        const float early = !m_drawn ? 0.0f : (w > 0.0f ? 0.46f : 0.54f);
        if (now(0.58f + w - early)) m_poser.move(2 + trail, kneel(trail, m_K), 0.50f + early, 0.0f);
        if (now(0.66f + w - early)) m_poser.move(2 + m_lead, kneel(m_lead, other), tempo(0.35f, 0.48f) + early, 0.0f);
        if (now((lame ? 1.22f : tempo(1.02f, 1.22f)) + w)) m_poser.move(2 + m_lead, m_poser.footAt(m_lead, m_L, toe), lame ? 0.52f : tempo(0.42f, 0.52f), 0.03f * m_k);
    } else if (m_lying == Lying::Kneeling) {
        if (now(1.14f)) m_poser.move(2 + m_lead, m_poser.footAt(m_lead, m_L, toe), 0.40f, 0.07f * m_k);
    }
    // The back foot pushes off its toes, then comes to where the gait has it.
    if (now(m_up + tempo(0.02f, 0.10f)) && !lame && !back) {
        const BodyPoser::Place kn = kneel(trail, m_K);
        const Vec3 g = onFloor(s, flat(kn.at) + m_F * (0.10f * m_k));
        m_poser.move(2 + trail, m_poser.footAt(trail, g, m_yaw, 0.95f), tempo(0.16f, 0.20f), 0.0f);
    }
    if (now(m_step + (lame ? -0.10f : tempo(0.10f, 0.02f))) && !(back && m_drawn)) {
        const Vec3 g = onFloor(s, StandPose::plant(*m_rig, trail, m_body, m_yaw));
        m_poser.move(2 + trail, m_poser.footAt(trail, g, StandPose::plantYaw(trail, m_yaw)), lame ? 0.46f : tempo(0.40f, 0.46f), (lame ? 0.05f : 0.08f) * m_k);
    }
}

void GetUp::trunk(float dt) {
    // Between two keys, or between the start and the first one.
    Key a = m_start, b = m_key[0];
    for (int i = 0; i < m_keyN; ++i) {
        if (m_key[i].t <= m_start.t) { b = m_key[std::min(i + 1, m_keyN - 1)]; continue; }
        b = m_key[i];
        if (m_t < b.t) break;
        a = b;
    }
    const float u = b.t > a.t ? smoothstep01((m_t - a.t) / (b.t - a.t)) * 0.5f + saturate((m_t - a.t) / (b.t - a.t)) * 0.5f : 1.0f;
    const bool first = a.t == m_start.t;
    const bool back = m_lying == Lying::Back || m_lying == Lying::Sitting;
    const float in = smoothstep01((m_t - m_kneel) / std::max(m_end - m_kneel, 0.1f));
    // From however it lay into the plan: over the time of the first big move.
    const float turnT = m_lying == Lying::Side ? 0.95f : (m_lying == Lying::Back ? 0.40f : 0.45f);
    const float turn = smoothstep01((m_t - m_start.t) / turnT);
    const float side = dot(m_body - m_O, m_R) * in + m_side0 * (1.0f - turn);
    // One foot steps, the weight is over the other one.
    const float aside = smoothstep01((m_t - m_up) / 0.30f) * (1.0f - smoothstep01((m_t - m_step - 0.24f) / 0.40f));
    const float floor = lerpf(m_O.y, m_L.y, in);
    m_poser.pelvisAt = m_O + m_F * (lerpf(a.fwd, b.fwd, u) * m_k) + m_R * (side + (back || !m_drawn ? 0.0f : aside * sideSign(m_lead) * 0.075f * m_k));
    m_poser.pelvisAt.y = floor + lerpf(a.up, b.up, u) * m_k;
    const Quat face = Quat::rotY(m_yaw);
    // The hip of the leg that comes forward goes up, or there is no room for
    // the knee under it.
    const float swing = m_poser.goingTo(2 + m_lead).kind == BodyPoser::Hold::World && !back ? m_poser.progress(2 + m_lead) : 1.0f;
    const bool room = !back && m_t > tempo(0.98f, 1.08f) && swing >= 1.0f && m_t < m_kneel - 0.4f;
    m_hitch = damp(m_hitch, swing < 0.66f || room ? 0.36f : 0.0f, 11.0f, dt);
    const Quat want = face * Quat::rotZ(sideSign(m_lead) * m_hitch) * Quat::rotX(first ? b.pitch : lerpf(a.pitch, b.pitch, u));
    if (turn >= 1.0f) m_poser.pelvisRot = want;
    else if (m_roll != 0.0f) m_poser.pelvisRot = want * Quat::rotY(m_roll * (1.0f - turn)) * slerp(m_q0, Quat::identity(), turn);
    else m_poser.pelvisRot = slerp(m_q0, want, turn);
    const float breath = m_rest > 0.0f && m_t >= m_restAt ? 0.045f * std::sin(m_off * 5.2f) : 0.0f;
    m_poser.bend = lerpf(a.bend, b.bend, u) + breath;
    m_poser.hipLow = m_drawn && back ? lerpf(0.118f, 0.158f, smoothstep01((m_t - 0.50f) / 0.40f)) : 0.118f;
    m_poser.headPitch = lerpf(a.head, b.head, u) + (breath != 0.0f ? 0.22f : 0.0f);
}

void GetUp::fill(const BodySense& s, BodyGoal& goal, float dt) {
    goal.pose = m_out;
    goal.stiffness = 1.3f;
    goal.setStrength(1.0f);
    // The plan starts from this very pose, so there is nothing to snap to; held
    // back for longer the body would have to catch up with it.
    const float want = m_fail > 0.0f ? 0.0f : kPath * smoothstep01(m_off / 0.16f);
    m_path = m_fail > 0.0f ? damp(m_path, want, 16.0f, dt) : want * (1.0f - 0.75f * smoothstep01((m_knock - 0.10f) / 0.50f));
    goal.path = m_path;
    goal.aid = m_fail > 0.0f ? 0.0f : 0.5f * smoothstep01(m_off / 0.40f);
    goal.aidYaw = m_yaw;
    const Vec3 d = flat(m_poser.pelvisAt - s.at(Part::Pelvis).pos);
    goal.aidVel = clampLength(d * 5.0f, 1.0f);
    if (m_fail > 0.0f) {
        goal.setStrength(0.28f);
        goal.stiffness = 0.5f;
    }
    for (int i = 0; i < 2; ++i)
        if (m_weakArm[i] > kBadArm)
            for (Part p : { Part::UpperArmL, Part::ForearmL, Part::HandL }) goal.strength[(int)sided(p, i)] *= 0.45f;
}

// ---------------------------------------------------------------------------
BodyMode GetUp::update(const BodySense& s, float dt, BodyGoal& goal) {
    dt = clampf(dt, 1.0f / 480.0f, 1.0f / 15.0f);
    if (!s.conscious || !s.alive) return BodyMode::Limp;

    if (m_mode == BodyMode::Lie) {
        m_lieT += dt;
        if (m_hurry) m_pause = std::min(m_pause, 0.15f);
        const float speed = length(s.comVel);
        m_quiet = speed < 0.30f && s.supported ? m_quiet + dt : 0.0f;
        if (s.airTime > 0.25f && s.timeToGround > 0.15f) return BodyMode::Fall;
        // It lies as it fell: until it is still, the pose follows the body.
        if (m_quiet < 0.10f) poseFromSense(*m_rig, s, m_still);
        goal.pose = m_still;
        // Coming to: the head first.
        const float left = m_pause - m_lieT;
        m_stir = damp(m_stir, !m_hold && left < 0.40f && m_quiet > 0.05f ? 1.0f : 0.0f, 6.0f, dt);
        const float nod = (s.fwd.y > 0.0f ? 0.28f : -0.22f) * m_stir;
        for (int b : { m_rig->neck, m_rig->head })
            goal.pose.localRot[(size_t)b] = goal.pose.localRot[(size_t)b] * Quat::rotX(nod);
        goal.pose.computeWorld(m_rig->skel);
        goal.setStrength(0.10f + 0.14f * m_stir);
        goal.stiffness = 0.35f;
        goal.strength[(int)Part::Head] = 0.15f + 0.45f * m_stir;
        // Still enough, or never going to be stiller than this.
        const bool ready = m_quiet > 0.12f || (m_lieT > m_pause + 1.2f && speed < 0.8f);
        if (m_hold || m_lieT < m_pause || !ready) return BodyMode::Lie;
        Pose p;
        poseFromSense(*m_rig, s, p);
        rise(s, p);
    }

    // ---- rising ---------------------------------------------------------------
    m_off += dt;
    if (m_fail > 0.0f) {
        m_fail += dt;
        fill(s, goal, dt);
        if (m_fail > 0.55f && length(s.comVel) < 0.5f) { ++m_failed; lie(s, 0.55f + 0.5f * rnd()); return BodyMode::Lie; }
        return m_fail > 2.0f ? BodyMode::Fall : BodyMode::Rise;
    }
    if (m_failAt > 0.0f && m_t >= m_failAt) { m_fail = dt; m_failAt = -1.0f; }

    // Hit again: down it goes. A lighter knock is felt - it gives way for a
    // moment and goes on. Whatever nobody reported shows as a speed the muscles
    // could not have given it.
    const float jolt = m_off > dt * 1.5f ? length(s.comVel - m_com) : 0.0f;
    m_com = s.comVel;
    if (m_knock > 0.70f || (jolt > 2.4f && !m_drawn)) { m_knock = 0.0f; return BodyMode::Fall; }
    m_knock *= std::exp(-7.0f * dt);

    // Not where it ought to be: the floor went, a car stands there.
    const Vec3 miss = s.at(Part::Pelvis).pos - m_out.worldPos[(size_t)m_rig->pelvis];
    if (m_off > 0.45f && length(miss) > 0.24f * m_k) return BodyMode::Fall;

    m_t0 = m_off <= dt * 1.5f ? m_t0 : m_t;
    if (m_rest > 0.0f && m_t >= m_restAt) m_rest -= dt;
    else if (m_off > dt * 1.5f) m_t += dt / m_slow;
    if (m_t0 > m_t) m_t0 = m_t;
    hands(s);
    legs(s);
    trunk(dt);
    m_poser.update(dt);

    if (!m_standing && m_t >= m_end) {
        m_standing = true;
        m_settle = 0.0f;
        m_stand.begin(m_body, m_yaw, m_L.y);
    }
    if (m_standing) {
        m_stand.update(dt);
        m_settle = std::min(m_settle + dt / 0.34f, 1.0f);
        blendPoses(*m_rig, m_poser.pose(), m_stand.pose(), smootherstep01(m_settle), m_out);
    } else {
        m_out = m_poser.pose();
    }
    fill(s, goal, dt);
    return m_standing && m_settle >= 1.0f ? BodyMode::Animated : BodyMode::Rise;
}

} // namespace pm
