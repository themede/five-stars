#include "DriveCamera.h"

namespace pm {

// Smooth, never repeating within a drive, -1..1.
static float tremble(float t, float seed) {
    return 0.5f * std::sin(t * 41.0f + seed) + 0.3f * std::sin(t * 67.3f + 2.1f * seed) + 0.2f * std::sin(t * 23.7f + 4.7f * seed);
}

void DriveCamera::update(float dt, const Vehicle& car) {
    if (dt <= 0.0f) return;
    const Quat q = car.rotation(), toCar = conjugate(q);
    const Vec3 v = car.velocity();
    const Vec3 gained = v - m_was;
    m_was = v;
    m_yaw = quatYawOf(q);
    m_speed = car.speed();
    m_time += dt;
    const int wheels = std::min(car.wheelCount(), 8);
    // Got in, or was put somewhere else: nothing pushed it there.
    if (!m_on || lengthSq(gained) > 40.0f * 40.0f) {
        const bool first = !m_on;
        if (first) reset();
        m_on = true;
        m_was = v;
        for (int i = 0; i < wheels; ++i) m_squash[i] = car.wheel(i).compression;
        return;
    }

    const Vec3 a = rotate(toCar, gained / dt);
    const auto held = [](float x, float most) { return clampf(x, -most, most); };
    const float soft = 1.0f - std::exp(-9.0f * dt);
    m_accel += (Vec3(held(a.x, 14.0f), held(a.y, 40.0f), held(a.z, 16.0f)) - m_accel) * soft;
    m_yawRate = damp(m_yawRate, car.angularVel().y, 8.0f, dt);
    // Only a car that is going forwards slides; backwards it is reversing.
    const float going = saturate((m_speed - 3.0f) / 5.0f);
    m_slide = damp(m_slide, held(car.driftAngle(), 1.0f) * going, 6.0f, dt);

    m_back.updateCritical(held(-0.055f * m_accel.z, 0.62f), 1.1f, dt);
    m_side.updateCritical(held(-0.020f * m_accel.x, 0.25f), 1.1f, dt);
    m_headBack.updateCritical(held(-0.0075f * m_accel.z, 0.085f), 2.4f, dt);
    m_headSide.updateCritical(held(-0.0070f * m_accel.x, 0.075f), 2.2f, dt);
    m_look.updateCritical(held(0.34f * m_yawRate + 0.45f * m_slide, 0.34f) * going, 1.3f, dt);
    m_roll.updateCritical(held(0.0024f * m_accel.x, 0.030f), 1.4f, dt);

    // The knock: a head on a neck, or a lens on an arm, that the body leaves
    // behind when it is thrown up. Stepped finely: it is a stiff spring.
    float moved = 0.0f;
    for (int i = 0; i < wheels; ++i) {
        const float c = car.wheel(i).compression;
        moved += std::fabs(c - m_squash[i]);
        m_squash[i] = c;
    }
    const float stroke = moved / (dt * (float)std::max(wheels, 1));          // m/s, the mean of the springs
    m_rough = damp(m_rough, saturate((stroke - 0.03f) / 0.45f), stroke > 0.03f + 0.45f * m_rough ? 14.0f : 3.5f, dt);
    const int steps = std::max(1, (int)std::ceil(dt * 240.0f));
    const float h = dt / (float)steps, up = held(a.y, 45.0f);
    for (int i = 0; i < steps; ++i) {
        m_bounceV += (-0.85f * up - 620.0f * m_bounce - 15.0f * m_bounceV) * h;
        m_bounce = held(m_bounce + m_bounceV * h, 0.10f);
    }

    // The hands.
    const float hit = saturate((length(a) - 14.0f) / 45.0f);
    m_low = std::max(damp(m_low, 0.0f, 7.0f, dt), std::max(hit, 0.55f * m_rough));
    const float slip = saturate((car.skid() - 0.25f) / 0.75f) * saturate(std::fabs(m_speed) / 6.0f);
    m_high = damp(m_high, std::max(0.38f * slip, car.absWorking() && m_speed > 2.0f ? 0.45f : 0.0f), 14.0f, dt);
}

CharacterState DriveCamera::follow(CharacterState cs) const {
    if (!m_on) return cs;
    const Vec3 fwd(std::sin(cs.yaw), 0.0f, std::cos(cs.yaw)), side(fwd.z, 0.0f, -fwd.x);
    cs.pos += fwd * m_back.value + side * m_side.value;
    cs.accel = fwd * m_accel.z + side * m_accel.x;
    cs.accelFwd = m_accel.z;
    cs.accelSide = m_accel.x;
    // The arm falls in behind with two thirds of a second to spare, and would
    // look out of every corner. It is told where the car will be instead.
    const float going = saturate((m_speed - 3.0f) / 5.0f);
    // In a slide it only makes the time up and looks where the car goes, so that
    // the tail is seen hanging out.
    const float out = std::max(std::fabs(m_slide) - 0.10f, 0.0f);
    const float ahead = lerpf(0.95f, 0.62f, saturate(out / 0.15f));
    cs.yaw = wrapPi(cs.yaw + clampf(ahead * m_yawRate, -0.85f, 0.85f) * going + signf(m_slide) * 1.15f * out);
    return cs;
}

DriveCamera::Shake DriveCamera::chase() const {
    Shake s;
    const float fast = saturate((std::fabs(m_speed) - 22.0f) / 35.0f);
    const float t = 0.30f * fast * fast + 0.85f * m_rough;
    s.by = Vec3(0.014f * t * tremble(m_time, 0.3f), 0.016f * t * tremble(m_time, 1.9f) + 1.7f * m_bounce, 0.0f);
    s.yaw = 0.0022f * t * tremble(m_time, 3.1f);
    s.pitch = 0.0026f * t * tremble(m_time, 5.3f) - 0.25f * m_bounce;
    s.roll = m_roll.value + 0.0030f * t * tremble(m_time, 7.7f);
    return s;
}

DriveCamera::Shake DriveCamera::head() const {
    Shake s;
    const float fast = saturate((std::fabs(m_speed) - 18.0f) / 35.0f);
    const float t = 0.35f * fast + 0.80f * m_rough;
    s.by = Vec3(m_headSide.value + 0.003f * t * tremble(m_time, 0.3f),
                clampf(0.55f * m_bounce, -0.045f, 0.045f) + 0.004f * t * tremble(m_time, 1.9f) - 0.10f * std::fabs(m_headBack.value),
                m_headBack.value);
    s.yaw = m_look.value + 0.0010f * t * tremble(m_time, 3.1f);
    s.pitch = -0.16f * m_headBack.value + 0.0016f * t * tremble(m_time, 5.3f);
    s.roll = 0.9f * m_roll.value + 0.0016f * t * tremble(m_time, 7.7f);
    return s;
}

} // namespace pm
