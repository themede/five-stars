#include "Jumper.h"
#include <cmath>

namespace pm {

// The normal is taken over 70 cm: beside a ledge it is the ledge that tilts it, and
// a drop of 2.5 m was felt as 1.9 m/s. Steeper than a hill it is not the ground.
static Vec3 underfoot(const Vec3& n) { return n.y < 0.87f ? Vec3(0, 1, 0) : n; }

float Jumper::apexOf(float v, float g) {
    g = std::max(g, 1.0e-4f);
    return (v * v) / (2.0f * g);
}

void Jumper::init() {
    reset();
}

void Jumper::reset() {
    m_st = JumpState();
    m_air = false;
    m_y = 0.0f;
    m_vy = 0.0f;
    m_buffer = 0.0f;
    m_coyote = 0.0f;
    m_apex = 0.0f;
    m_airTime = 0.0f;
    m_jumped = false;
    m_bend = 0.0f;
    m_bending = false;
}

void Jumper::setBody(const Physique& p) {
    m_phys = p;
}

float Jumper::takeoffSpeed() const {
    return cfg.takeoff * m_phys.strengthPerKg();
}

float Jumper::absorbSpeed(float grip, float limp, float horizSpeed) const {
    float a = 4.40f;
    a *= lerpf(0.55f, 1.0f, clampf(grip, 0.14f, 1.0f));
    a *= lerpf(1.0f, 0.62f, saturate(limp));
    a *= lerpf(1.0f, 0.72f, saturate((horizSpeed - 1.50f) / 2.60f));
    return std::max(a, 2.20f);
}

float Jumper::giveWay(float grip, float limp, float horizSpeed, bool jumped) const {
    float v = 7.40f;                                       // a drop of 2.8 m
    v *= lerpf(0.42f, 1.0f, saturate((grip - 0.14f) / 0.46f));
    v *= lerpf(1.0f, 0.62f, saturate(limp));
    v *= lerpf(1.0f, 0.90f, saturate((horizSpeed - 1.50f) / 4.50f));
    if (!jumped) return v;
    // His own best jump never folds him, on ice or lame, down to `sureDrop` below
    // where it began.
    const float own = takeoffSpeed() * (1.0f + cfg.runBoost);
    return std::max(v, std::sqrt(own * own + 2.0f * cfg.gravity * cfg.sureDrop));
}

float Jumper::landingEffort(float impactVy) const {
    // His own best jump, off a run, costs him nothing.
    const float own = 1.05f * takeoffSpeed() * (1.0f + cfg.runBoost);
    if (impactVy <= own) return 0.0f;
    return 1.80f + 1.30f * (impactVy - own);
}

void Jumper::cancel(Character* body) {
    const bool wasAir = m_air;
    m_bend = 0.0f;
    m_bending = false;
    m_st = JumpState();
    m_air = false;
    m_vy = 0.0f;
    m_buffer = 0.0f;
    m_coyote = 0.0f;
    m_apex = 0.0f;
    m_airTime = 0.0f;
    m_jumped = false;
    // Only release the height we were writing. Calling this every frame
    // while swimming would steal the float height the water just set.
    if (body && wasAir) {
        body->setFloating(false, body->groundHeight());
        body->setLiftVel(0.0f);
    }
}

void Jumper::beginAir(float y, float vy, bool jumped) {
    m_air = true;
    m_y = y;
    m_vy = vy;
    m_apex = 0.0f;
    m_airTime = 0.0f;
    m_jumped = jumped;
    m_bending = false;
    if (jumped) {
        m_buffer = 0.0f;
        m_coyote = 0.0f;
    }
}

void Jumper::applyAir(Character& body, float y) {
    body.setFloating(true, y);
    body.setLiftVel(m_vy);
    body.setMedium(cfg.airSpeed, cfg.airAccel, cfg.airTurn);
}

void Jumper::update(float dt, Character& body, const JumpInput& in) {
    if (dt <= 0.0f) return;
    dt = clampf(dt, 1.0f / 480.0f, 1.0f / 15.0f);

    m_st.tookOff = false;
    m_st.landed = false;
    m_st.landVy = 0.0f;
    m_st.windup = 0.0f;

    // A body on the ground belongs to the knockdown solver. Holding a hop
    // across that would float the ragdoll a metre up.
    if (body.down()) {
        if (m_air) cancel(&body);
        return;
    }

    const float ground = body.groundHeight();
    float y = m_air ? m_y : body.state().pos.y;

    if (in.pressed) m_buffer = cfg.buffer;
    else            m_buffer = std::max(0.0f, m_buffer - dt);

    auto takeoff = [&]() {
        float v = takeoffSpeed();
        const float run = saturate(body.state().speed /
                                   std::max(body.config.sprintSpeed, 0.1f));
        v *= 1.0f + cfg.runBoost * run;
        if (body.winded()) v *= 0.84f;
        // The legs push the ground they are on. Flat: world-up. A slope
        // spends some of that impulse along the plane, so the hop is
        // shorter and the body is already travelling downhill/uphill.
        const Vec3 n = underfoot(body.groundNormal());
        const Vec3 boost = n * v;
        const Vec3 cur = body.state().velocity;
        body.setVelocity(Vec3(cur.x + boost.x, 0.0f, cur.z + boost.z));
        // Coyote: the feet have already dropped a little. Launch from here,
        // not from the bed - teleporting back up is the same cheat as the
        // snap this module exists to replace.
        if (!m_air) y = std::max(y, ground);
        beginAir(y, boost.y, true);
        m_st.tookOff = true;
    };

    if (!m_air) {
        m_coyote = cfg.coyote;
        // A stair, a kerb, the foot of a ramp: a leg is long enough for that.
        if (y - ground > cfg.stepOff && y - ground <= cfg.stepDown) y = ground;

        // Standing, a jump comes out of bent knees. The bend is short, the stick
        // works all through it, and somebody already moving does not have one.
        bool go = m_buffer > 0.0f;
        if (go && !m_bending && cfg.windup > 0.0f && body.state().speed < 0.6f) {
            m_bending = true;
            m_bend = 0.0f;
        }
        if (m_bending) {
            m_bend += dt;
            go = m_bend >= cfg.windup;
            m_st.windup = saturate(m_bend / std::max(cfg.windup, 1.0e-3f));
        }
        if (y - ground > cfg.stepOff) {
            beginAir(y, 0.0f, false);
        } else if (go) {
            takeoff();
        } else {
            m_st.airborne = false;
            m_st.height = 0.0f;
            m_st.vy = 0.0f;
            m_st.apex = 0.0f;
            m_st.airTime = 0.0f;
            m_st.falling = false;
            m_y = ground;
            body.setLiftVel(0.0f);
            return;
        }
    }

    // A press in the coyote window is still a jump, even if the hop started
    // as a fall. After that window the only way down is gravity.
    if (m_air && !m_jumped && m_coyote > 0.0f && m_buffer > 0.0f)
        takeoff();

    if (m_air)
        m_coyote = std::max(0.0f, m_coyote - dt);

    // Kinematic integrate so the apex is v^2/2g minus a rounding error, not
    // minus half a timestep of semi-implicit drift.
    y += m_vy * dt - 0.5f * cfg.gravity * dt * dt;
    m_vy -= cfg.gravity * dt;
    m_airTime += dt;
    m_apex = std::max(m_apex, y - ground);

    if (y <= ground && m_vy <= 0.0f) {
        // As fast as he was at the ground, not a frame's fall later: at 15 fps that
        // is .65 m/s, enough to turn a roll into a fall.
        const float past = std::min(ground - y, -m_vy * dt);
        m_vy = -std::sqrt(std::max(m_vy * m_vy - 2.0f * cfg.gravity * past, 0.0f));
        // The plane takes the normal, the body keeps the tangent. A vertical
        // drop onto a slope is how you start sliding without a shove.
        const Vec3 n = underfoot(body.groundNormal());
        Vec3 vel(body.state().velocity.x, m_vy, body.state().velocity.z);
        const float vn = dot(vel, n);
        if (vn < 0.0f) vel -= n * vn;

        m_st.landed = true;
        m_st.landVy = vn;
        m_st.airborne = false;
        m_st.height = 0.0f;
        m_st.vy = 0.0f;
        m_st.apex = m_apex;
        m_st.airTime = m_airTime;
        m_st.falling = false;
        m_st.tookOff = false;
        y = ground;
        m_y = ground;
        m_vy = 0.0f;
        m_air = false;
        m_own = m_jumped;
        m_jumped = false;
        m_airTime = 0.0f;
        body.setFloating(false, ground);
        body.setLiftVel(0.0f);
        body.setVelocity(vel);
        // Buffered hop: the press arrived on the way down. Fire now so a
        // landing and a takeoff can share a frame without eating the tap.
        if (m_buffer > 0.0f) {
            takeoff();
            y = m_y;
            y += m_vy * dt - 0.5f * cfg.gravity * dt * dt;
            m_vy -= cfg.gravity * dt;
            m_y = y;
            m_airTime = dt;
            applyAir(body, y);
            m_st.airborne = true;
            m_st.height = std::max(0.0f, y - ground);
            m_st.vy = m_vy;
            m_st.falling = false;
            m_st.apex = std::max(0.0f, y - ground);
            m_st.airTime = dt;
        }
        return;
    }

    m_y = y;
    m_st.airborne = true;
    m_st.height = y - ground;
    m_st.vy = m_vy;
    m_st.apex = m_apex;
    m_st.airTime = m_airTime;
    m_st.falling = !m_jumped;
    applyAir(body, y);
}

} // namespace pm
