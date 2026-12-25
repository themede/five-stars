#include "HeroMotion.h"
#include <cmath>

namespace pm {

// How fast what is left dies out, Hz.
static constexpr float kHipsHz = 2.4f, kBonesHz = 3.0f, kFeetHz = 5.0f;
static constexpr float kFloorHz = 6.0f;

static Vec3 turnOf(const Quat& to, const Quat& from) {
    Quat q = to * conjugate(from);
    if (q.w < 0.0f) q = Quat(-q.x, -q.y, -q.z, -q.w);
    const Vec3 v(q.x, q.y, q.z);
    const float s = length(v);
    return s < 1.0e-6f ? v * 2.0f : v * (2.0f * std::atan2(s, q.w) / s);
}

static Quat turnBy(const Vec3& v) {
    const float a = length(v);
    return a < 1.0e-6f ? Quat::identity() : Quat::axisAngle(v * (1.0f / a), a);
}

static float flatCb(void* user, float, float) { return *static_cast<const float*>(user); }

void HeroMotion::init(HumanRig* rig, Locomotion* loco) {
    m_rig = rig;
    m_loco = loco;
    m_hop.init(rig);
    m_ridePose.init(rig->skel);
    reset();
}

void HeroMotion::reset() {
    m_hop.reset();
    m_lead = -1;
    m_floor.reset(0.0f);
    m_level = true;
    m_tread[0].reset(Vec3()); m_tread[1].reset(Vec3());
    forget();
}

void HeroMotion::setHeightQuery(Locomotion::HeightFn fn, void* user) {
    m_fn = fn;
    m_user = user;
    if (m_loco) m_loco->setHeightQuery(fn ? softCb : nullptr, this);
}

// ---------------------------------------------------------------------------
//  Stairs
// ---------------------------------------------------------------------------
static constexpr float kEdge = 0.36f;      // as Jumper::stepDown: deeper is not a step

// Walked out from where he stands: what lies beyond a drop, or on top of a wall,
// is no place for a foot, and a foot that asks gets the last ground before it.
float HeroMotion::reachable(float x, float z) const {
    const float y = m_fn(m_user, x, z);
    if (std::fabs(y - m_standY) < 0.30f) return y;
    const Vec3 d(x - m_standAt.x, 0.0f, z - m_standAt.z);
    const int n = std::min(1 + (int)(lengthXZ(d) / 0.12f), 24);
    float at = m_standY;
    for (int i = 1; i <= n; ++i) {
        const float u = (float)i / (float)n;
        const float here = m_fn(m_user, m_standAt.x + d.x * u, m_standAt.z + d.z * u);
        if (std::fabs(here - at) > kEdge) return at;
        at = here;
    }
    return at;
}

float HeroMotion::softCb(void* self, float x, float z) {
    const HeroMotion& m = *static_cast<const HeroMotion*>(self);
    const float y = m.reachable(x, z);
    if (m.m_level) return y;
    const float r = 0.12f;
    const float a = m.reachable(x - m.m_way.x * r, z - m.m_way.z * r);
    const float b = m.reachable(x + m.m_way.x * r, z + m.m_way.z * r);
    if (a == y && b == y) return y;
    float sum = 0.5f * (a + b);
    const int n = 12;
    for (int i = 1; i < n; ++i) {
        const float d = r * (2.0f * (float)i / (float)n - 1.0f);
        sum += m.reachable(x + m.m_way.x * d, z + m.m_way.z * d);
    }
    return sum / (float)n;
}

void HeroMotion::setAim(bool on, const Vec3& dir) {
    m_aim = on; m_aimDir = dir;
    m_loco->setAim(on, dir);
}
void HeroMotion::setLook(const Vec3& dir) {
    m_look = dir;
    m_loco->setLook(dir);
}
void HeroMotion::setBurden(float rain, float comfort, float spent, float armed) {
    m_burden[0] = rain; m_burden[1] = comfort; m_burden[2] = spent; m_burden[3] = armed;
    m_loco->setBurden(rain, comfort, spent, armed);
}
void HeroMotion::feed(Locomotion& loco) const {
    loco.setAim(m_aim, m_aimDir);
    loco.setLook(m_look);
    loco.setBurden(m_burden[0], m_burden[1], m_burden[2], m_burden[3]);
}

float HeroMotion::floorUnder(const CharacterState& cs, float groundY, bool grounded, float dt) {
    m_standY = groundY;
    m_standAt = cs.pos;
    if (cs.speed > 0.3f) m_way = cs.velocity * (1.0f / cs.speed);
    m_level = true;
    if (!m_fn || !m_rig || !grounded || std::fabs(m_floor.value - groundY) > 0.60f) {
        m_floor.reset(groundY);
        if (grounded) m_walkY = groundY;
        return groundY;
    }
    // The mean over a tread and a bit, taken a little ahead: exactly as far as
    // the spring after it is late. Walked out from the feet, so that a drop
    // deeper than a leg goes down ends it - nobody sinks before the edge.
    const Vec3 dir = cs.speed > 0.3f ? cs.velocity * (1.0f / cs.speed)
                                     : Vec3(std::sin(cs.yaw), 0.0f, std::cos(cs.yaw));
    const float half = 0.42f * m_rig->scale, ahead = cs.speed * 2.0f / (TWO_PI * kFloorHz);
    const float stride = 0.105f * m_rig->scale;
    float sum = 0.0f, all = 0.0f;
    bool level = true;
    for (float d : { -1.0f, 1.0f, 1.6f, 2.2f }) {
        const Vec3 p = cs.pos + dir * (d * m_rig->scale);
        m_level = m_level && std::fabs(m_fn(m_user, p.x, p.z) - groundY) < 1.0e-4f;
    }
    for (int way = -1; way <= 1; way += 2) {
        const float to = half + ahead * (float)way;
        float y = groundY;
        bool open = true;
        for (float d = way < 0 ? stride : 0.0f; d <= to; d += stride) {
            if (open) {
                const Vec3 p = cs.pos + dir * (d * (float)way);
                const float here = m_fn(m_user, p.x, p.z);
                m_level = m_level && std::fabs(here - groundY) < 1.0e-4f;
                if (std::fabs(here - y) > kEdge) open = false;
                else y = here;
            }
            const float w = 1.0f - std::fabs(d * (float)way - ahead) / half;
            if (w <= 0.0f) continue;
            sum += w * y; all += w;
            level = level && y == groundY;
        }
    }
    const float want = all > 0.0f ? sum / all : groundY;
    m_floor.updateCritical(want, kFloorHz, dt);
    if (level && std::fabs(m_floor.value - groundY) < 1.0e-4f) m_floor.reset(groundY);
    return m_walkY = m_floor.value;
}

// ---------------------------------------------------------------------------
//  The air
// ---------------------------------------------------------------------------
void HeroMotion::launch(const JumpState& hop, const CharacterState& cs) {
    const bool again = m_flying;            // straight out of one jump into the next
    m_flying = true;
    m_kick = true;
    if (!again) {
        m_ride = *m_loco;
        m_ride.setHeightQuery(flatCb, &m_flat);
        m_flat = m_walkY;               // what he left, not what is under him now
        m_ridePos = cs.pos;
        m_rideYaw = cs.yaw;
        m_rideStep = 0.0f;
        m_hop.reset();
        m_rideW = smoothstep01((cs.speed / m_rig->scale - 0.9f) / 1.6f);
        if (!m_ride.moving()) m_rideW = 0.0f;
    }
    // The next foot to come down, unless it is all but down already.
    const float cad = std::max(m_ride.cadence(), 0.5f);
    const float left[2] = { (1.0f - m_ride.legDebug(0).phase) / cad, (1.0f - m_ride.legDebug(1).phase) / cad };
    int lead = left[0] < left[1] ? 0 : 1;
    if (left[lead] < 0.09f) lead = 1 - lead;
    m_lead = lead;
    m_ridePhase = m_ride.legDebug(lead).phase;
    (void)hop;
}

void HeroMotion::air(const JumpState& hop, const CharacterState& cs, float dt, Pose& pose) {
    if (!m_flying || hop.tookOff) launch(hop, cs);
    m_hop.update(hop, cs, dt, pose);
    if (m_rideW < 0.001f && !m_aim) return;

    const HumanRig& rig = *m_rig;
    const float g = 9.81f;
    const float toLand = (hop.vy + std::sqrt(std::max(hop.vy * hop.vy + 2.0f * g * std::max(hop.height, 0.0f), 0.0f))) / g;

    // The clock of the stride runs so that its foot and the body's come down together.
    float step = dt;
    if (m_rideW > 0.001f) {
        const float phase = m_ride.legDebug(m_lead).phase;
        const float left = phase < m_ridePhase - 0.5f ? 0.0f
                         : (1.0f - phase) / std::max(m_ride.cadence(), 0.5f);
        step = left < 0.012f ? 0.0f : dt * std::min(left / std::max(toLand, 0.02f), 1.0f);
        if (left > 0.0f) m_ridePhase = phase;
    }
    m_rideStep += step;
    if (m_rideStep >= 1.0f / 480.0f || m_ridePose.worldPos[rig.head].y == 0.0f) {
        const float s = std::max(m_rideStep, 1.0f / 480.0f);
        m_rideStep = 0.0f;
        CharacterState r = cs;
        r.velocity = rotate(Quat::rotY(wrapPi(m_rideYaw - cs.yaw)), cs.velocity);
        r.yaw = m_rideYaw;
        r.angVel = r.turnError = 0.0f;
        r.accel = Vec3(); r.accelFwd = r.accelSide = 0.0f;
        r.hasInput = true;
        r.crouch = 0.0f;
        m_ridePos += r.velocity * s;
        r.pos = m_ridePos;
        const Quat back = Quat::rotY(wrapPi(m_rideYaw - cs.yaw));
        m_ride.setAim(m_aim, rotate(back, m_aimDir));
        m_ride.setLook(rotate(back, m_look));
        m_ride.setGroundY(m_flat);
        m_ride.update(r, s, m_ridePose);
        Locomotion::Footstep st; while (m_ride.consumeFootstep(st)) {}
        Locomotion::Snag sn;     while (m_ride.consumeSnag(sn)) {}
    }

    // Both roots are under the body with its heading, so the rest just mixes.
    // A long way down a stride has nothing to land on any more: the legs hang.
    const float whole = hop.airTime + toLand;
    const float w = m_rideW * (1.0f - 0.75f * smoothstep01((whole - 0.95f) / 0.35f));
    for (int i = 0; i < rig.skel.count(); ++i) {
        if (i == rig.root) continue;
        const bool leg = i == rig.pelvis || i == rig.thigh[0] || i == rig.thigh[1] || i == rig.calf[0] ||
                         i == rig.calf[1] || i == rig.foot[0] || i == rig.foot[1] || i == rig.toe[0] || i == rig.toe[1];
        // Arms are of one or of the other: half way between a swing and arms held
        // out the joints have two ways round, and change their mind.
        const bool arm = i == rig.upperarm[0] || i == rig.upperarm[1] || i == rig.lowerarm[0] || i == rig.lowerarm[1];
        const float k = m_aim && !leg ? 1.0f : arm ? (m_rideW > 0.5f ? 1.0f : 0.0f) : w;
        pose.localRot[i] = slerp(pose.localRot[i], m_ridePose.localRot[i], k);
    }
    pose.localPos[rig.pelvis] = lerp(pose.localPos[rig.pelvis], m_ridePose.localPos[rig.pelvis], w);

    // The knees come up under a body that flies higher than a stride does.
    const float high = w * std::sin(PI * saturate(hop.airTime / std::max(whole, 0.05f))) * saturate(whole / 0.70f);
    if (high > 0.001f) for (int i = 0; i < 2; ++i) {
        const float thigh = i == m_lead ? 0.42f : 0.10f, knee = i == m_lead ? 0.30f : 0.45f;
        pose.localRot[rig.thigh[i]] = Quat::rotX(-thigh * high) * pose.localRot[rig.thigh[i]];
        pose.localRot[rig.calf[i]] = pose.localRot[rig.calf[i]] * Quat::rotX(knee * high);
    }
    pose.computeWorld(rig.skel);
}

// ---------------------------------------------------------------------------
//  Back to the gait
// ---------------------------------------------------------------------------
void HeroMotion::land(const CharacterState& cs, int lead, float dt) {
    m_flying = false;
    if (!m_loco) return;
    const float step = 1.0f / 60.0f;
    m_flat = m_loco->groundY();
    CharacterState run = cs;
    run.angVel = run.turnError = 0.0f;
    run.accel = Vec3(); run.accelFwd = run.accelSide = 0.0f;
    run.hasInput = cs.speed > 0.4f;
    if (!run.hasInput) { run.velocity = Vec3(); run.speed = run.speedNorm = run.sideVel = 0.0f; }

    const auto runUp = [&](Locomotion& l, const Vec3& from, int frames, int until) {
        l.setHeightQuery(flatCb, &m_flat);
        run.pos = from;
        l.reset(run);
        feed(l);
        int n = 0;
        while (n < frames) {
            run.pos += run.velocity * step;
            l.update(run, step, m_ridePose);
            ++n;
            Locomotion::Footstep st;
            bool down = false;
            while (l.consumeFootstep(st)) down |= st.side == until;
            Locomotion::Snag sn; while (l.consumeSnag(sn)) {}
            if (down && n > 45) break;
        }
        return n;
    };
    int frames = 24;
    if (run.hasInput) {
        // Once to learn when that foot comes down, once more to be there.
        m_ride = *m_loco;
        frames = runUp(m_ride, cs.pos, 110, lead < 0 ? 0 : lead);
    }
    runUp(*m_loco, cs.pos - run.velocity * (step * (float)frames + dt), frames, -1);
    m_loco->setHeightQuery(m_fn ? softCb : nullptr, this);
}

// ---------------------------------------------------------------------------
//  The seam
// ---------------------------------------------------------------------------
void HeroMotion::begin(const Pose& pose, float dt) {
    const HumanRig& rig = *m_rig;
    const int n = rig.skel.count();
    m_turn.resize((size_t)n);
    const float inv = 1.0f / std::max(m_lastDt, 1.0e-4f);
    const bool two = m_seen > 1;
    // Where the last pose was on its way to be now, against where this one is.
    const auto turn = [&](Turn& t, const Quat& last, const Quat& before, const Quat& now) {
        t.vel = two ? clampLength(turnOf(last, before) * inv, 14.0f) : Vec3();
        t.off.reset(turnOf(turnBy(t.vel * dt) * last, now));
        t.was = now;
    };
    const auto place = [&](Place& p, const Vec3& last, const Vec3& before, const Vec3& now) {
        p.vel = two ? clampLength((last - before) * inv, 16.0f) : Vec3();
        p.off.reset(last + p.vel * dt - now);
        p.was = now;
    };
    for (int i = 0; i < n; ++i) {
        if (i == rig.root) continue;
        if (i == rig.pelvis) turn(m_turn[i], m_last.worldRot[i], m_before.worldRot[i], pose.worldRot[i]);
        else                 turn(m_turn[i], m_last.localRot[i], m_before.localRot[i], pose.localRot[i]);
    }
    place(m_hips, m_last.worldPos[rig.pelvis], m_before.worldPos[rig.pelvis], pose.worldPos[rig.pelvis]);
    for (int i = 0; i < 2; ++i) {
        const int f = rig.foot[i];
        turn(m_sole[i], m_last.worldRot[f], m_before.worldRot[f], pose.worldRot[f]);
        place(m_ankle[i], m_last.worldPos[f], m_before.worldPos[f], pose.worldPos[f]);
        const int c = rig.calf[i];
        place(m_knee[i], m_last.worldPos[c], m_before.worldPos[c], pose.worldPos[c]);
    }
    // That far apart it was a teleport.
    m_on = length(m_hips.off.value) < 1.0f;
    m_fresh = true;
    m_age = 0.0f;
    m_dip.reset(0.0f);
}

// Heel and ball against the ground. The next tread beside the toes is a wall and
// not ground, unless it is no more than `heave` higher.
float HeroMotion::under(const Vec3& ankle, const Quat& sole, float heave) const {
    const float base = reachable(ankle.x, ankle.z);
    float in = 0.0f;
    const float at[2] = { -0.055f * m_rig->scale, m_rig->plan.ballZ };
    for (float z : at) {
        const Vec3 p = ankle + rotate(sole, Vec3(0.0f, -m_rig->ankleHeight, z));
        const float y = reachable(p.x, p.z);
        in = std::max(in, (y - base < heave ? y : base) - p.y);
    }
    return in;
}

// Toes that would be in the next riser go back, a foot more up than down goes on.
void HeroMotion::placeFeet(bool walking, const CharacterState& cs, float dt, const Pose& pose) {
    for (int i = 0; i < 2; ++i) {
        Vec3 want;
        const Locomotion::LegDebug& leg = m_loco->legDebug(i);
        if (walking && m_fn && !m_level && (!leg.swinging || leg.left < 0.10f)) {
            const Vec3 c = leg.swinging ? leg.predicted : leg.contact;
            const Vec3 fwd(std::sin(cs.yaw), 0.0f, std::cos(cs.yaw));
            const float toe = 1.35f * m_rig->plan.ballZ, heel = 0.03f * m_rig->scale;
            for (int k = 0; k <= 16; ++k) {
                const float b = 0.0125f * (float)((k + 1) / 2) * (k & 1 ? -1.0f : 1.0f);
                const Vec3 p = c + fwd * b, t = p + fwd * toe, h = p - fwd * heel;
                const float y = reachable(p.x, p.z);
                if (reachable(t.x, t.z) - y > 0.05f || reachable(h.x, h.z) - y > 0.05f) continue;
                want = fwd * b;
                want.y = y - softCb(this, c.x, c.z);
                break;
            }
        }
        // On uneven ground the gait lets a foot go from where the leg would have it,
        // not from where it stood: up to 12 cm in a frame. It keeps its way instead.
        const Vec3 raw = pose.worldPos[m_rig->foot[i]];
        if (m_on && m_fresh) {
            m_footWas[i] = raw - cs.velocity * dt;      // the seam has seen to this frame
        } else if (walking && m_fn && !m_level && m_seen > 1) {
            const Vec3 way = (m_foot[i] - m_footWas[i]) * (dt / std::max(m_lastDt, 1.0e-4f));
            const Vec3 jump = m_foot[i] + way - raw;
            const float d = length(jump);
            // One catch is one frame: its way on is the one it had before.
            const bool caught = d > 0.03f + 6.0f * dt && d < 0.60f;
            if (caught) m_tread[i].value += jump;
            m_footWas[i] = caught ? raw - way : m_foot[i];
        } else {
            m_footWas[i] = m_foot[i];
        }
        m_foot[i] = raw;
        m_tread[i].updateCritical(want, 9.0f, dt);
        // A running leg swings from the hips, and before a step down they are
        // already lower than the ground it swings over.
        if (walking && m_fn && !m_level && leg.swinging) {
            const float in = under(pose.worldPos[m_rig->foot[i]] + m_tread[i].value, pose.worldRot[m_rig->foot[i]], 0.20f);
            if (in > 0.0f) { m_tread[i].value.y += std::min(in, 6.0f * dt); m_tread[i].vel.y = std::max(m_tread[i].vel.y, 0.0f); }
        }
        if (lengthSq(want) == 0.0f && length(m_tread[i].value) < 2.0e-4f) m_tread[i].reset(Vec3());
    }
}

void HeroMotion::finish(MoveMode mode, const CharacterState& cs, float windup, float dt, Pose& pose) {
    if (!m_rig) return;
    const HumanRig& rig = *m_rig;
    dt = clampf(dt, 1.0f / 480.0f, 1.0f / 15.0f);
    if (m_mode != MoveMode::None && m_seen > 0 && (mode != m_mode || m_kick)) {
        begin(pose, dt);
    } else if (m_on) {
        const float inv = 1.0f / dt;
        const int n = rig.skel.count();
        const auto turn = [&](Turn& t, const Quat& now, float hz) {
            // How the new pose moves is known only now: the difference in speed
            // is carried over from here on.
            if (m_fresh) t.off.vel = t.vel - clampLength(turnOf(now, t.was) * inv, 14.0f);
            t.off.updateCritical(Vec3(), hz, dt);
        };
        const auto place = [&](Place& p, const Vec3& now, float hz) {
            if (m_fresh) p.off.vel = p.vel - clampLength((now - p.was) * inv, 16.0f);
            p.off.updateCritical(Vec3(), hz, dt);
        };
        for (int i = 0; i < n; ++i)
            if (i != rig.root) turn(m_turn[i], i == rig.pelvis ? pose.worldRot[i] : pose.localRot[i], kBonesHz);
        place(m_hips, pose.worldPos[rig.pelvis], kHipsHz);
        for (int i = 0; i < 2; ++i) {
            turn(m_sole[i], pose.worldRot[rig.foot[i]], kFeetHz);
            place(m_ankle[i], pose.worldPos[rig.foot[i]], kFeetHz);
            place(m_knee[i], pose.worldPos[rig.calf[i]], kFeetHz);
        }
        m_fresh = false;
        m_age += dt;
        if (m_age > 0.90f) m_on = false;
    }
    m_kick = false;
    m_mode = mode;

    m_dip.updateCritical(windup > 0.0f ? -0.20f * rig.scale : 0.0f, 4.0f, dt);
    if (windup <= 0.0f && std::fabs(m_dip.value) < 1.0e-4f) m_dip.reset(0.0f);
    placeFeet(mode == MoveMode::Gait, cs, dt, pose);
    if (m_on || m_dip.value != 0.0f || lengthSq(m_tread[0].value) + lengthSq(m_tread[1].value) > 0.0f ||
        m_lift[0] + m_lift[1] > 0.0f) apply(cs, dt, pose);

    if ((int)m_last.worldPos.size() != rig.skel.count()) { m_last.init(rig.skel); m_before.init(rig.skel); }
    std::swap(m_before, m_last);
    m_last = pose;
    m_lastDt = dt;
    m_seen = std::min(m_seen + 1, 2);
}

void HeroMotion::apply(const CharacterState& cs, float dt, Pose& pose) {
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    Vec3 ankle[2], bent[2];
    Quat sole[2];
    for (int i = 0; i < 2; ++i) {
        ankle[i] = pose.worldPos[rig.foot[i]];
        bent[i] = pose.worldPos[rig.calf[i]];
        sole[i] = pose.worldRot[rig.foot[i]];
    }
    Vec3 hips = pose.worldPos[rig.pelvis];
    Quat pelvis = pose.worldRot[rig.pelvis];
    if (m_on) {
        for (int i = 0; i < sk.count(); ++i)
            if (i != rig.root && i != rig.pelvis) pose.localRot[i] = normalize(turnBy(m_turn[i].off.value) * pose.localRot[i]);
        pelvis = normalize(turnBy(m_turn[rig.pelvis].off.value) * pelvis);
        Vec3 off = m_hips.off.value;
        off.y = std::max(off.y, -0.40f * rig.hipHeight);
        hips += off;
        for (int i = 0; i < 2; ++i) {
            ankle[i] += m_ankle[i].off.value;
            bent[i] += m_knee[i].off.value;
            sole[i] = normalize(turnBy(m_sole[i].off.value) * sole[i]);
        }
    }
    for (int i = 0; i < 2; ++i) ankle[i] += m_tread[i].value;
    if (m_dip.value != 0.0f) {
        hips.y += m_dip.value;
        const float bow = -m_dip.value / rig.scale;
        pose.localRot[rig.spine1] = Quat::rotX(1.6f * bow) * pose.localRot[rig.spine1];
        for (int i = 0; i < 2; ++i)
            pose.localRot[rig.upperarm[i]] = Quat::rotX(3.2f * bow) * pose.localRot[rig.upperarm[i]];
    }
    const Quat root = conjugate(pose.worldRot[rig.root]);
    pose.localRot[rig.pelvis] = root * pelvis;
    pose.localPos[rig.pelvis] = rotate(root, hips - pose.worldPos[rig.root]);
    pose.computeWorld(sk);

    const Vec3 right(std::cos(cs.yaw), 0.0f, -std::sin(cs.yaw));
    for (int i = 0; i < 2; ++i) {
        // Heel and ball stay out of the ground.
        const float in = m_fn && (m_on || m_dip.value != 0.0f) ? under(ankle[i], sole[i], 0.12f) : 0.0f;
        // Past the edge of what held it up, a foot sinks to the ground below. It was
        // there in the next frame: 14 cm off a crate.
        m_sink[i] = std::min(m_sink[i] + 12.0f * dt, 2.0f);
        const float held = m_lift[i] - m_sink[i] * dt;
        if (in >= held) { m_lift[i] = in; m_sink[i] = 0.0f; }
        else m_lift[i] = held;
        ankle[i].y += m_lift[i];
        // The knee is carried over the seam like the rest; in a straight leg it is
        // where a hinge would take it.
        const Vec3 hip = pose.worldPos[rig.thigh[i]];
        const Vec3 pole = bent[i] - lerp(hip, ankle[i], 0.5f)
                        + cross(normalizeSafe(ankle[i] - hip, Vec3(0, -1, 0)), right) * (0.05f * rig.scale);
        solveTwoBoneIK(pose, sk, rig.thigh[i], rig.calf[i], ankle[i], pole, rig.thighLen, rig.calfLen, 1.0f);
        pose.localRot[rig.foot[i]] = conjugate(pose.worldRot[rig.calf[i]]) * sole[i];
    }
    pose.computeWorld(sk);
}

} // namespace pm
