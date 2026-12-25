// =============================================================================
//  AirReact.cpp - windmill, get ready, land.
// =============================================================================
#include "AirReact.h"

namespace pm {

using namespace fallkit;

const char* landingName(LandingKind k) {
    switch (k) {
    case LandingKind::None:   return "none";
    case LandingKind::Absorb: return "absorb";
    case LandingKind::Roll:   return "roll";
    case LandingKind::Buckle: return "buckle";
    case LandingKind::Break:  return "break";
    case LandingKind::Flat:   return "flat";
    }
    return "?";
}

void AirReact::init(const HumanRig& rig, const Physique& phys, uint32_t seed) {
    m_rig = &rig;
    m_phys = phys;
    m_rng = mixSeed(seed + 0x9E3779B9u);
    m_want.init(rig.skel);
    m_from.init(rig.skel);
    m_roll.init(&rig, phys);
}

float AirReact::rnd01() {
    m_rng = m_rng * 1664525u + 1013904223u;
    return (float)((m_rng >> 8) & 0xFFFFFF) / 16777216.0f;
}

void AirReact::begin(const BodySense& s, const BodyEvent& why) {
    // Thrown up again off a landing nobody walks away from: still that landing.
    const bool again = why.kind == BodyEventKind::None && m_land.staysDown;
    if (!again) m_land = BodyLanding();
    m_phase = Phase::Flail;
    m_roll.reset();
    m_clock = m_since = m_steady = m_ready = 0.0f;
    m_topY = s.com.y;
    m_velBefore = s.comVel;
    m_agoFree = m_leftFree = 0.0f;
    m_yaw = s.yaw;
    m_wasUp = !feetTouch(s);
    m_wheel = lerpf(0.6f, 1.8f, rnd01());             // the arms are thrown up first
    m_run = rnd01() * TWO_PI;
    const float hurt = 1.0f - saturate(s.health / 100.0f);
    m_delay = lerpf(0.10f, 0.15f, rnd01()) * (1.0f + 0.7f * hurt + 0.5f * saturate(s.strain));
    if (why.kind == BodyEventKind::None) m_delay *= 0.35f;
    if (m_rig) m_ease.begin(*m_rig, s);
}

static bool onGround(const PartSense& p) { return p.touching && p.touchNormal.y > 0.35f; }

bool AirReact::feetTouch(const BodySense& s) {
    return onGround(s.at(Part::FootL)) || onGround(s.at(Part::FootR));
}

float AirReact::timeToFeet(const BodySense& s) const {
    const float k = m_rig ? m_rig->scale : 1.0f;
    // Where the body will be, not where it is: off a roof these differ.
    float t = 0.3f;
    for (int it = 0; it < 3; ++it) {
        const Vec3 at(s.com.x + s.comVel.x * t, s.com.y, s.com.z + s.comVel.z * t);
        const float legs = 0.93f * k;        // the com is this high as straight legs touch
        const float gap = std::max(s.com.y - groundUnder(s, at) - legs, 0.0f);
        const float v = -s.comVel.y;
        t = (-v + std::sqrt(std::max(v * v + 2.0f * kGravity * gap, 0.0f))) / kGravity;
    }
    return t;
}

float AirReact::legSpeed(const BodySense& s) const {
    // 6.3 m/s is a two metre drop: about what a fit adult can land and walk
    // away from without a roll. A leg that cannot carry weight does not help.
    const float legs = 1.0f - 0.5f * std::max(s.limp[0], s.limp[1]) - 0.25f * std::min(s.limp[0], s.limp[1]);
    return 6.3f * std::sqrt(clampf(m_phys.strengthPerKg(), 0.7f, 1.3f)) *
           std::sqrt(std::max(ability(s), 0.0f)) * std::max(legs, 0.2f);
}

LandingKind AirReact::choose(const BodySense& s, float down, float along, float tilt) const {
    if (ability(s) <= 0.0f) return LandingKind::Break;
    if (down > 11.0f) return LandingKind::Break;         // six metres and more
    if (tilt > 0.95f) return LandingKind::Flat;
    const float legs = legSpeed(s);
    // Speed along the ground is what a roll is made of; it also takes the feet
    // away from a landing that would otherwise have held.
    const bool canRoll = along > 2.2f && down < 1.55f * legs && ability(s) > 0.45f;
    if (canRoll && (down > 0.80f * legs || along > 4.5f)) return LandingKind::Roll;
    if (down < legs) return LandingKind::Absorb;
    return LandingKind::Buckle;
}

// ---------------------------------------------------------------------------
void AirReact::flail(const BodySense& s, float dt, Shape& o) {
    const float able = ability(s);
    // Pitching forwards, the arms go round forwards too: what they take the
    // trunk does not have. The other way when tipping back.
    const float pitch = dot(s.at(Part::Chest).spin, rotate(s.at(Part::Chest).rot, Vec3(1, 0, 0))) +
                        2.0f * dot(s.up, Vec3(std::sin(m_yaw), 0, std::cos(m_yaw)));
    const float way = pitch >= -0.2f ? 1.0f : -1.0f;
    m_wheel += way * TWO_PI * 1.60f * dt;
    m_run += TWO_PI * 1.45f * dt;
    o.bend = 0.12f;
    o.nod = 0.30f;                                        // looking at where it is going
    for (int i = 0; i < 2; ++i) {
        const float a = m_wheel + (i ? 2.2f : 0.0f);     // never quite together, never opposite
        o.raise[i] = 1.45f - 1.35f * std::cos(a) * able;
        o.spread[i] = 0.95f - 0.60f * std::sin(a) * able;
        o.elbow[i] = 0.40f + 0.25f * std::sin(a + 0.8f);
        const float b = m_run + (i ? PI : 0.0f);
        o.hip[i] = 0.45f + 0.80f * std::sin(b) * able;
        o.knee[i] = 0.90f + 0.65f * std::sin(b - 1.1f) * able;
        o.splay[i] = 0.12f;
        o.ankle[i] = 0.35f;
    }
}

void AirReact::ready(const BodySense& s, float t, BodyGoal& goal) {
    const HumanRig& rig = *m_rig;
    const float k = rig.scale;
    // The feet lead a little in the direction of travel: the ground is going
    // to stop them and the body will come over the top.
    const float along = lengthXZ(s.comVel);
    const Vec3 dir = normalizeSafe(Vec3(s.comVel.x, 0, s.comVel.z), Vec3(0, 0, 0));
    const float vn = std::max(-s.comVel.y + kGravity * t, 1.0f);
    const float lead = clampf(0.45f * along / vn, 0.0f, 0.42f) * 0.9f * k;
    const Vec3 face(std::sin(s.yaw), 0, std::cos(s.yaw));
    const Vec3 rightOf(std::cos(s.yaw), 0, -std::sin(s.yaw));
    for (int i = 0; i < 2; ++i) {
        const float side = i == 0 ? -1.0f : 1.0f;
        const Vec3 hip = hipPos(rig, s, i);
        LimbReach& r = goal.reach[(int)Limb::FootL + i];
        r.at = Vec3(s.com.x + rightOf.x * side * 0.13f * k + dir.x * lead + face.x * (i ? 0.04f : -0.04f) * k,
                    hip.y - 0.84f * rig.legReach - rig.ankleHeight,
                    s.com.z + rightOf.z * side * 0.13f * k + dir.z * lead + face.z * (i ? 0.04f : -0.04f) * k);
        r.normal = s.groundN;
        r.weight = m_ready;
    }
}

void AirReact::touch(const BodySense& s) {
    m_since = 0.0f;
    if (m_land.staysDown) {              // the bounce of a landing already written down
        m_phase = Phase::Buckle;
        return;
    }
    // It went on falling between that frame and the ground.
    m_velBefore.y -= kGravity * std::min(m_agoFree, m_leftFree);
    m_agoFree = 0.0f;
    m_land.down = std::max(-dot(m_velBefore, s.groundN), 0.0f);
    m_land.along = length(m_velBefore + s.groundN * m_land.down);
    m_land.tilt = tiltOf(s);
    m_land.height = std::max(m_topY - s.com.y, 0.0f);
    m_land.airTime = m_clock;
    m_land.kind = choose(s, m_land.down, m_land.along, m_land.tilt);
    m_yaw = s.yaw;

    // What it did to the legs: nothing under what they can take, everything at
    // twice that.
    const float legs = std::max(legSpeed(s), 1.0f);
    const float over = saturate((m_land.down * (m_land.kind == LandingKind::Roll ? 0.72f : 1.0f) - 1.12f * legs) /
                                (0.85f * legs));
    const float lx = rnd01();
    m_land.leg[0] = saturate(over * (0.75f + 0.5f * lx));
    m_land.leg[1] = saturate(over * (1.25f - 0.5f * lx));
    m_land.staysDown = m_land.kind == LandingKind::Break;

    switch (m_land.kind) {
    case LandingKind::Absorb: m_phase = Phase::Absorb; break;
    case LandingKind::Roll:   m_phase = Phase::Roll; break;
    default:                  m_phase = Phase::Buckle; break;
    }
    const float hipY = 0.5f * (hipPos(*m_rig, s, 0).y + hipPos(*m_rig, s, 1).y);
    m_legLen = clampf(hipY - s.groundY - m_rig->ankleHeight, 0.35f * m_rig->legReach, 0.985f * m_rig->legReach);
    // A deeper squat for a harder landing.
    m_low = m_rig->legReach * lerpf(0.80f, 0.42f, saturate(m_land.down / legs));
}

// ---------------------------------------------------------------------------
//  The legs take all of it. They hold a length that shortens while there is
//  still speed to take and then grows back to standing; a little of the
//  balance is given as a helping hand, because nobody topples off a squat.
// ---------------------------------------------------------------------------
BodyMode AirReact::absorb(const BodySense& s, float dt, BodyGoal& goal) {
    const HumanRig& rig = *m_rig;
    const float k = rig.scale;
    const float down = std::max(-s.comVel.y, 0.0f);
    const bool sinking = down > 0.25f && m_since < 0.5f;
    if (sinking) m_legLen = std::max(m_legLen - 0.80f * down * dt, m_low);
    else         m_legLen = std::min(m_legLen + (0.40f + 0.60f * saturate((m_legLen - m_low) / (0.3f * k))) * k * dt,
                                     0.975f * rig.legReach);
    const float fold = saturate((0.975f * rig.legReach - m_legLen) / (0.5f * rig.legReach));

    Shape sh;
    sh.bend = 0.15f + 0.55f * fold;
    sh.nod = -0.10f - 0.25f * fold;
    for (int i = 0; i < 2; ++i) {
        sh.raise[i] = 0.10f + 0.85f * fold;      // the arms go forward as the seat goes back
        sh.spread[i] = 0.18f + 0.30f * fold;
        sh.elbow[i] = 0.35f + 0.35f * fold;
    }
    writeShape(sh, rig, m_want);
    for (int i = 0; i < 2; ++i) {
        // The sole is asked for a point under the ground by as much as the leg
        // is still shorter than it wants to be: that is the push.
        const PartSense& foot = s.at(sided(Part::FootL, i));
        const Vec3 hip = hipPos(rig, s, i);
        const float ground = groundUnder(s, foot.pos + Vec3(0, 0.05f, 0));
        LimbReach& r = goal.reach[(int)Limb::FootL + i];
        r.at = Vec3(foot.pos.x, std::min(ground, hip.y - rig.ankleHeight - m_legLen), foot.pos.z);
        r.normal = s.groundN;
        r.weight = 1.0f;
    }
    m_ease.towards(m_want, 28.0f, dt);
    m_ease.write(goal.pose);
    goal.setStrength(1.0f);
    goal.stiffness = 1.3f;
    goal.aid = lerpf(0.35f, 0.75f, saturate(m_since / 0.35f));
    goal.aidYaw = m_yaw;
    // What speed there was goes on as a walk.
    // The feet are where they are, though, and the weight has to stay over them.
    const Vec3 v(s.comVel.x, 0, s.comVel.z);
    Vec3 off = (s.at(Part::FootL).pos + s.at(Part::FootR).pos) * 0.5f - s.com;
    off.y = 0.0f;
    goal.aidVel = clampLength(v, 1.4f) * 0.55f + clampLength(off * 3.5f, 1.0f);

    const float hipY = 0.5f * (hipPos(rig, s, 0).y + hipPos(rig, s, 1).y) - s.groundY;
    // With speed left the next thing is a step, and stepping is not done here:
    // it is over as soon as the legs are long enough to take one.
    const bool go = m_land.along > 0.8f && !sinking && hipY > 0.74f * rig.hipHeight && tiltOf(s) < 0.55f;
    const bool standing = go || (hipY > 0.90f * rig.hipHeight && tiltOf(s) < 0.35f && std::fabs(s.comVel.y) < 0.6f);
    m_steady = standing ? m_steady + dt : 0.0f;
    if (standing && m_land.upAfter < 0.0f) m_land.upAfter = m_since;
    if (m_steady > 0.10f) return BodyMode::Balance;      // upright: the feet can have it
    if (tiltOf(s) > 0.95f || (onGround(s.at(Part::Pelvis)) && m_since > 0.1f)) return BodyMode::Fall;
    if (m_since > 1.6f) return BodyMode::Balance;
    return BodyMode::Air;
}

BodyMode AirReact::roll(const BodySense& s, float dt, BodyGoal& goal) {
    AcroWorld w;
    w.groundY = lowestAlong(s, normalizeSafe(Vec3(s.comVel.x, 0, s.comVel.z), s.fwd));
    w.solid = s.world;
    if (!m_roll.active() && m_roll.end() == RollEnd::None) {
        RollStart r;
        r.entry = RollEntry::Feet;
        poseFromSense(*m_rig, s, m_from);
        r.from = &m_from;
        r.comVel = m_velBefore;
        r.yaw = s.yaw;
        r.heading = std::atan2(m_velBefore.x, m_velBefore.z);
        // The harder the landing, the longer it takes to come up out of it.
        r.vigour = lerpf(1.0f, 0.5f, saturate((m_land.down - 4.0f) / 4.0f)) * lerpf(0.7f, 1.0f, ability(s));
        if (!m_roll.begin(r, w)) {
            m_land.kind = LandingKind::Buckle;
            m_phase = Phase::Buckle;
            return buckle(s, dt, goal);
        }
    }
    // A dive is over in a second. A landing from this high is heavier: it goes
    // over as fast as it came and then takes its time getting up.
    const float heavy = saturate((m_land.down - 4.0f) / 4.0f);
    m_roll.update(dt * lerpf(1.0f, 0.57f, heavy * smoothstep01((m_roll.u() - 0.15f) / 0.55f)), w, m_want);
    withinReason(*m_rig, s, m_want);
    goal.pose = m_want;
    goal.path = m_roll.pathWeight();
    goal.setStrength(1.0f);
    if (m_roll.active()) return BodyMode::Air;
    switch (m_roll.end()) {
    case RollEnd::Running:
    case RollEnd::Crouched:
        m_land.upAfter = m_since;
        return BodyMode::Balance;
    default:
        return BodyMode::Fall;       // a wall, an edge: the physics has it from here
    }
}

// ---------------------------------------------------------------------------
//  The knees give. For the first moment the legs still brake with all they
//  have, then the fall is FallReact's.
// ---------------------------------------------------------------------------
BodyMode AirReact::buckle(const BodySense& s, float dt, BodyGoal& goal) {
    const bool broken = m_land.kind == LandingKind::Break;
    Shape sh;
    sh.bend = 0.55f; sh.nod = 0.25f;
    for (int i = 0; i < 2; ++i) {
        sh.raise[i] = 0.75f; sh.spread[i] = 0.45f; sh.elbow[i] = 0.70f;
        sh.hip[i] = 1.45f; sh.knee[i] = 2.00f; sh.splay[i] = 0.18f; sh.ankle[i] = -0.45f;
    }
    writeShape(sh, *m_rig, m_want);
    m_ease.towards(m_want, 16.0f, dt);
    m_ease.write(goal.pose);
    const float able = ability(s);
    goal.setStrength((broken ? 0.25f : 0.85f) * able);
    const float legs = broken ? 0.12f : 0.50f;
    for (int i = 0; i < 2; ++i) {
        goal.strength[idx(Part::ThighL) + i] = legs * able;
        goal.strength[idx(Part::ShinL) + i] = legs * able;
        goal.strength[idx(Part::FootL) + i] = legs * able;
    }
    goal.strength[idx(Part::Head)] = 0.8f * able;
    const float hipY = s.at(Part::Pelvis).pos.y - s.groundY;
    if (m_since > (broken ? 0.06f : 0.14f) || hipY < 0.45f * m_rig->hipHeight || tiltOf(s) > 1.0f)
        return able > 0.0f ? BodyMode::Fall : BodyMode::Limp;
    return BodyMode::Air;
}

BodyMode AirReact::update(const BodySense& s, float dt, BodyGoal& goal) {
    if (!m_rig) return BodyMode::Fall;
    dt = clampf(dt, 1.0f / 480.0f, 1.0f / 15.0f);
    m_clock += dt;
    m_agoFree += dt;
    m_topY = std::max(m_topY, s.com.y);
    const bool onFeet = feetTouch(s);
    if (!onFeet) m_wasUp = true;
    const float able = ability(s);

    if (m_phase == Phase::Flail || m_phase == Phase::Ready) {
        const float t = timeToFeet(s);
        // A heel that clips the edge on the way past it is not a landing.
        const bool near = s.com.y - groundUnder(s, s.com) < 1.20f * m_rig->scale;
        const bool feet = onFeet && m_wasUp && near;
        const bool other = near && (onGround(s.at(Part::Pelvis)) || onGround(s.at(Part::Chest)) ||
                                    onGround(s.at(Part::Head)) || onGround(s.at(Part::Belly)));
        if (feet || (other && m_wasUp)) {
            touch(s);
            if (!feet) { m_land.kind = m_land.down > 11.0f ? LandingKind::Break : LandingKind::Flat; m_phase = Phase::Buckle; }
        } else {
            if (able <= 0.0f) {                         // a fall nobody is awake for
                goal.setStrength(0.0f);
                goal.stiffness = 0.2f;
                if (!s.supported) m_velBefore = s.comVel;
                return BodyMode::Air;
            }
            // A third of a second out the fighting stops.
            const float want = 1.0f - smoothstep01((t - 0.20f) / 0.22f);
            m_ready = damp(m_ready, want, 14.0f, dt);
            m_phase = m_ready > 0.5f ? Phase::Ready : Phase::Flail;
            Shape a, b;
            flail(s, dt, a);
            b.bend = 0.22f; b.nod = 0.35f;
            for (int i = 0; i < 2; ++i) {
                b.raise[i] = 0.75f; b.spread[i] = 0.85f; b.elbow[i] = 0.55f;
                b.hip[i] = 0.35f; b.knee[i] = 0.45f; b.splay[i] = 0.10f; b.ankle[i] = 0.35f;
            }
            writeShape(mix(a, b, m_ready), *m_rig, m_want);
            if (m_ready > 0.01f) ready(s, t, goal);
            const bool awake = m_clock >= m_delay;
            if (awake) m_ease.towards(m_want, lerpf(20.0f, 14.0f, m_ready), dt);
            m_ease.write(goal.pose);
            goal.setStrength((awake ? 0.85f : 0.45f) * able);
            if (awake && tiltOf(s) < 1.3f) {
                // Turning the feet under takes more than two arms can show, so
                // the pelvis is helped: a torque only, nothing holds it up.
                goal.aid = 0.22f * able;
                goal.aidVel = Vec3(s.comVel.x, 0, s.comVel.z);
                goal.aidYaw = m_yaw;
            }
            // The speed it is going to land with is the last one it had in
            // free flight. A leg is stiff: a fast frame can see all of the
            // speed gone before the contact is reported, and nobody in free
            // flight ever slows down.
            if (!s.supported && (s.comVel.y < m_velBefore.y + 0.4f || t > 0.15f)) {
                m_velBefore = s.comVel;
                m_agoFree = 0.0f;
                m_leftFree = t;
            }
            // The body has gone over: it will not be the feet that arrive.
            if (t < 0.22f && tiltOf(s) > 1.15f && m_wasUp) return BodyMode::Fall;
            // It never left, or only skipped: that is somebody else's business.
            if (!m_wasUp && m_clock > 0.25f) return BodyMode::Balance;
            return BodyMode::Air;
        }
    }

    m_since += dt;
    m_land.impact.add(s, dt);
    switch (m_phase) {
    case Phase::Absorb: return absorb(s, dt, goal);
    case Phase::Roll:   return roll(s, dt, goal);
    default:            return buckle(s, dt, goal);
    }
}

} // namespace pm
