// =============================================================================
//  Tumble.cpp - down the stairs, down the slope.
// =============================================================================
#include "Tumble.h"

namespace pm {

using namespace fallkit;

void Tumble::init(const HumanRig& rig, const Physique& phys, uint32_t seed) {
    m_rig = &rig;
    m_phys = phys;
    m_rng = mixSeed(seed + 0x9E3779B9u);
    m_want.init(rig.skel);
}

Tumble::Grade Tumble::gradeAt(const BodySense& s, const Vec3& com) {
    Grade g;
    const float k = s.height / kRefHeight;
    const float r = 0.50f * k;
    // From above the body, so that the step it lies on is seen from outside.
    const float top = com.y + 0.30f * k;
    const auto h = [&](float dx, float dz) {
        return groundUnder(s, Vec3(com.x + dx, top, com.z + dz));
    };
    const float c = h(0, 0);
    // A wall or a parapet beside the body is not a slope: anything taller than
    // the body lies high is left out, and so is a sheer drop past a roof edge.
    const auto fit = [&](float v) { return clampf(v, c - 1.1f * r, c + 1.1f * r); };
    // A straight line through five heights each way: one tread more or less
    // under the outermost probe must not read as another slope.
    const float hx[4] = { fit(h(-r, 0)), fit(h(-0.5f * r, 0)), fit(h(0.5f * r, 0)), fit(h(r, 0)) };
    const float hz[4] = { fit(h(0, -r)), fit(h(0, -0.5f * r)), fit(h(0, 0.5f * r)), fit(h(0, r)) };
    const float gx = ((hx[3] - hx[0]) + 0.5f * (hx[2] - hx[1])) / (2.5f * r);
    const float gz = ((hz[3] - hz[0]) + 0.5f * (hz[2] - hz[1])) / (2.5f * r);
    const float rise = std::sqrt(gx * gx + gz * gz);
    g.angle = std::atan(rise);
    g.down = rise > 0.02f ? Vec3(-gx / rise, 0, -gz / rise) : Vec3(0, 0, 0);
    g.drop = rise;
    // How far the ground is from that line: nothing on a slope, half a riser
    // on a staircase.
    for (int i = 0; i < 4; ++i) {
        const float x = (i < 2 ? -1.0f : 1.0f) * (i == 0 || i == 3 ? r : 0.5f * r);
        g.steps = std::max(g.steps, std::max(std::fabs(hx[i] - c - gx * x), std::fabs(hz[i] - c - gz * x)));
    }
    // The foot of it: how much lower the ground gets over the next metre and a half.
    if (rise > 0.02f)
        for (float d = 0.4f; d < 1.6f; d += 0.3f) g.below = std::max(g.below, c - h(g.down.x * d * k, g.down.z * d * k));
    return g;
}

bool Tumble::wanted(const BodySense& s) {
    const Grade g = gradeUnder(s);
    return !holds(g);
}

void Tumble::begin(const BodySense& s, const BodyEvent&) {
    m_log.reset();
    m_clock = m_slow = m_heave = m_heaveRest = 0.0f;
    m_heaves = 0;
    m_done = false;
    m_roll.reset(0.0f);
    m_brake.reset(0.0f);
    m_grade = gradeUnder(s);
    if (m_rig) m_ease.begin(*m_rig, s);
}

// ---------------------------------------------------------------------------
//  Nobody slides down a staircase like a plank. The edges catch what drags and
//  the rest goes over it: the body comes round across the stairs and goes on
//  as a roll, curled up, one shoulder after the other. The edges do most of
//  it; the pelvis is helped round with a torque a push of the free leg gives.
// ---------------------------------------------------------------------------
void Tumble::downStairs(const BodySense& s, float w, Shape& o, BodyGoal& goal) const {
    const Vec3 up(0, 1, 0), way = m_grade.down;
    const Vec3 along = normalizeSafe(Vec3(s.up.x, 0, s.up.z), Vec3(way.z, 0, -way.x));
    const float across = std::sqrt(std::max(1.0f - sq(dot(along, way)), 0.0f));     // 1 = lying across
    // The nearer of the two ways to lie across it.
    const Vec3 side = Vec3(way.z, 0, -way.x) * (dot(along, Vec3(way.z, 0, -way.x)) >= 0.0f ? 1.0f : -1.0f);
    const float turn = std::atan2(dot(cross(along, side), up), dot(along, side));
    const Quat over = Quat::axisAngle(cross(up, way), 0.35f + 0.75f * across) * Quat::axisAngle(up, 0.8f * turn);
    goal.pose.localRot[(size_t)m_rig->pelvis] = Quat::rotY(-s.yaw) * over * s.at(Part::Pelvis).rot;
    goal.pose.localPos[(size_t)m_rig->pelvis].y = 0.05f;
    goal.aid = 0.45f * w;
    goal.aidYaw = s.yaw;
    // Falling down a staircase feeds itself: what the edges take, the drop gives back.
    goal.aidVel = way * std::max(dot(s.comVel, way), 1.3f);

    Shape c;
    const Vec3 lowIn = rotate(conjugate(s.at(Part::Chest).rot), way);
    const float to = lowIn.x >= 0.0f ? 1.0f : -1.0f;       // the side that leads
    const int lead = to > 0.0f ? 1 : 0, last = 1 - lead;
    c.bend = 0.50f; c.nod = 0.75f; c.twist = 0.35f * to; c.tip = 0.25f * to;
    c.raise[lead] = 1.30f; c.spread[lead] = 0.10f; c.elbow[lead] = 1.70f;
    c.raise[last] = 1.45f; c.spread[last] = 0.15f; c.elbow[last] = 1.20f;
    c.hip[lead] = 0.95f; c.knee[lead] = 1.35f;
    c.hip[last] = 0.60f; c.knee[last] = 0.85f;
    c.splay[lead] = c.splay[last] = 0.10f; c.ankle[lead] = c.ankle[last] = 0.3f;
    o = mix(o, c, w);
}

BodyMode Tumble::update(const BodySense& s, float dt, BodyGoal& goal) {
    if (!m_rig) return BodyMode::Fall;
    dt = clampf(dt, 1.0f / 480.0f, 1.0f / 15.0f);
    m_clock += dt;
    m_log.add(s, dt);
    m_grade = gradeUnder(s);
    const float able = ability(s);

    const float speed = length(s.comVel);
    const Vec3 spin = s.at(Part::Pelvis).spin * 0.5f + s.at(Part::Chest).spin * 0.5f;
    const float turning = length(spin);
    const bool holds = Tumble::holds(m_grade);

    // Rolling is turning; sliding is moving without it. On level ground both
    // die away with the speed.
    const float roll = saturate((turning - 1.6f) / 2.4f) * saturate(speed / 1.2f + 0.2f);
    const float brake = saturate((speed - 0.25f) / 0.9f) * (1.0f - roll);
    settle(m_roll, roll, 3.5f, dt);
    settle(m_brake, brake, 3.0f, dt);
    const float wr = saturate(m_roll.value), wb = saturate(m_brake.value) * (1.0f - wr);

    // Which side of the body is on the ground: brake with what is there.
    const Side2 g = groundSide(s, 0.05f);
    const float prone = saturate(0.5f + 0.9f * g.z);     // 1 = face down

    Shape tuck;
    tuck.bend = 0.75f; tuck.nod = 0.80f;
    for (int i = 0; i < 2; ++i) {
        tuck.raise[i] = 1.75f; tuck.spread[i] = 0.25f; tuck.elbow[i] = 2.05f;
        tuck.hip[i] = 1.25f; tuck.knee[i] = 1.45f; tuck.splay[i] = 0.12f;
        tuck.ankle[i] = 0.2f;
    }
    Shape star;
    star.bend = lerpf(0.20f, -0.10f, prone);
    star.nod = lerpf(0.65f, -0.45f, prone);
    star.turn = 0.35f * prone;
    for (int i = 0; i < 2; ++i) {
        star.raise[i] = lerpf(-0.25f, 0.45f, prone);
        star.spread[i] = 1.05f;
        star.roll[i] = lerpf(1.2f, -0.2f, prone);
        star.elbow[i] = lerpf(0.35f, 0.95f, prone);
        star.hip[i] = lerpf(0.55f, -0.05f, prone);
        star.splay[i] = 0.45f;
        star.knee[i] = lerpf(0.75f, 0.25f, prone);
        star.ankle[i] = lerpf(-0.35f, -0.30f, prone);    // heels, or toes, dig in
    }
    Shape lie;                                            // a body at ease, a little curled
    lie.bend = 0.12f; lie.nod = 0.10f;
    for (int i = 0; i < 2; ++i) {
        lie.raise[i] = 0.25f; lie.spread[i] = 0.55f; lie.elbow[i] = 0.55f;
        lie.hip[i] = 0.25f; lie.knee[i] = 0.45f; lie.splay[i] = 0.18f; lie.ankle[i] = 0.35f;
    }
    Shape sh = mix(mix(lie, star, wb), tuck, wr);
    float strength = lerpf(0.22f, 0.60f, std::max(wb, wr));
    float rate = 9.0f;
    const bool aidPose = m_heave <= 0.0f && !holds && m_grade.steps > 0.02f && speed > 0.20f && able > 0.0f;
    if (aidPose) {
        const float w = smoothstep01((m_grade.steps - 0.02f) / 0.04f) * smoothstep01((speed - 0.20f) / 0.5f) * able;
        downStairs(s, w, sh, goal);
        strength = lerpf(strength, 0.60f, w);
    }

    // Caught on an edge: hardly moving, on ground that does not hold a body.
    const bool slow = speed < 0.35f && turning < 0.9f;
    m_slow = slow ? m_slow + dt : 0.0f;
    m_heaveRest = std::max(0.0f, m_heaveRest - dt);
    if (m_heave <= 0.0f && slow && !holds && m_slow > (m_grade.steps > 0.02f ? 0.12f : 0.22f) && m_heaveRest <= 0.0f && able > 0.0f) {
        m_heave = 0.45f;
        m_heaveRest = 0.75f;
        ++m_heaves;
        // Over towards the low side: which of the body's sides that is.
        const Vec3 lowIn = rotate(conjugate(s.at(Part::Pelvis).rot), m_grade.down);
        m_heaveSide = lowIn.x >= 0.0f ? 1.0f : -1.0f;
    }
    if (m_heave > 0.0f) {
        m_heave -= dt;
        // The high side's arm and leg swing across, the shoulders lead.
        const int high = m_heaveSide > 0.0f ? 0 : 1;
        const int low = 1 - high;
        sh = tuck;
        sh.nod = 0.6f;
        sh.twist = 0.55f * m_heaveSide;
        sh.raise[high] = 1.5f; sh.spread[high] = -0.55f; sh.elbow[high] = 0.35f;
        sh.raise[low] = 0.5f;  sh.spread[low] = 0.3f;    sh.elbow[low] = 1.2f;
        sh.hip[high] = 1.45f;  sh.knee[high] = 0.9f;     sh.splay[high] = -0.35f;
        sh.hip[low] = 0.35f;   sh.knee[low] = 0.6f;
        strength = 1.0f;
        rate = 16.0f;
        goal.aid = 0.35f * able;
        goal.aidVel = m_grade.down * 1.1f;
        goal.aidYaw = s.yaw;
    }

    writeShape(sh, *m_rig, m_want);
    m_ease.towards(m_want, rate, dt);
    const Quat over = goal.pose.localRot[(size_t)m_rig->pelvis];
    m_ease.write(goal.pose);
    if (aidPose) goal.pose.localRot[(size_t)m_rig->pelvis] = over;
    goal.setStrength(strength * std::max(able, 0.0f));
    goal.strength[idx(Part::Head)] = std::max(strength, 0.6f) * able;
    goal.stiffness = lerpf(0.6f, 1.0f, std::max(wr, wb));

    if (!s.conscious || !s.alive) return BodyMode::Limp;
    // Lying still on ground that holds.
    m_done = holds && m_slow > 0.40f;
    return m_done ? BodyMode::Lie : BodyMode::Fall;
}

} // namespace pm
