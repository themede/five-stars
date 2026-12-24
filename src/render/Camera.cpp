#include "Camera.h"

namespace pm {

static constexpr float kPitchMin = -0.95f;
static constexpr float kPitchMax =  1.15f;
static constexpr float kFovMin   =  0.18f;
static constexpr float kFovMax   =  1.32f;

void ThirdPersonCamera::init(const CharacterState& cs) {
    m_yaw = cs.yaw;
    m_pitch = 0.16f;
    m_dist = m_distBase;
    m_occlude = m_dist;
    m_orbitLocked = false;
    m_bobPhase = 0.0f;
    m_idleTime = 0.0f;
    m_lookRate = 0.0f;
    m_shoulder = 0.0f;
    m_ads = 0.0f;
    Vec3 focus = cs.pos + Vec3(0.0f, focusHeight + focusLift, 0.0f);
    m_focus.reset(focus);
    m_fovSpring.reset(1.05f);
    m_fov = 1.05f;
    rebuildBasis();
    m_pos = focus - m_fwd * m_dist;
    keepAboveFloor();
}

void ThirdPersonCamera::setOrbit(float yawRad, float pitchRad) {
    m_yaw = wrapPi(yawRad);
    m_pitch = clampf(pitchRad, kPitchMin, kPitchMax);
}

void ThirdPersonCamera::lockOrbit(float yawRad, float pitchRad) {
    setOrbit(yawRad, pitchRad);
    m_orbitYaw = m_yaw;
    m_orbitPitch = m_pitch;
    m_orbitLocked = true;
}

void ThirdPersonCamera::lookAt(const Vec3& world) {
    Vec3 d = world - m_focus.value;
    if (lengthSq(d) < 1e-8f) return;
    d = normalize(d);
    m_yaw = wrapPi(std::atan2(d.x, d.z));
    m_pitch = clampf(-std::asin(clampf(d.y, -1.0f, 1.0f)), kPitchMin, kPitchMax);
}

void ThirdPersonCamera::applyLook(float mdx, float mdy, const CharacterState& cs, float dt) {
    if (m_orbitLocked) {
        m_yaw = m_orbitYaw;
        m_pitch = m_orbitPitch;
        m_idleTime = 0.0f;
        m_lookRate = damp(m_lookRate, 0.0f, 12.0f, dt);
        return;
    }

    const bool manual = (std::fabs(mdx) > 0.0f || std::fabs(mdy) > 0.0f);
    m_yaw = wrapPi(m_yaw + mdx * sensitivity);
    // Close in, looking down puts the lens through the body. Raise the floor
    // of the pitch as the arm comes in so a shouldered shot cannot do that.
    const float close = saturate((2.3f - m_dist) / 1.3f);
    const float pitchMin = lerpf(kPitchMin, -0.38f, close * (1.0f - m_ads));
    m_pitch = clampf(m_pitch + mdy * sensitivity, pitchMin, kPitchMax);

    if (manual) m_idleTime = 0.0f;
    else        m_idleTime += dt;

    // Settle behind the character once the player stops steering the camera.
    // (never while aiming: there the body follows the camera, and auto align
    //  would turn that into a feedback loop)
    if (m_idleTime > 0.7f && cs.speed > 1.0f && m_ads < 0.05f) {
        float w = saturate((m_idleTime - 0.7f) * 0.7f) * saturate(cs.speed / 3.0f);
        m_yaw = dampAngle(m_yaw, cs.yaw, 1.5f * w, dt);
    }

    m_lookRate = damp(m_lookRate,
                      std::sqrt(mdx * mdx + mdy * mdy) * sensitivity / std::max(dt, 1e-4f),
                      10.0f, dt);
}

void ThirdPersonCamera::rebuildBasis() {
    const float cp = std::cos(m_pitch), sp = std::sin(m_pitch);
    m_fwd = normalize(Vec3(std::sin(m_yaw) * cp, -sp, std::cos(m_yaw) * cp));
    m_right = normalizeSafe(cross(Vec3(0, 1, 0), m_fwd), Vec3(1, 0, 0));
    m_up = cross(m_fwd, m_right);
}

void ThirdPersonCamera::placeArm(float dt) {
    // With something close behind, a short arm shows nothing but a back. The eye goes
    // up and past the shoulder that has room instead, as far as there is room for it.
    const Vec3 middle = m_focus.value + m_right * (m_shoulder + frameShift);
    const float tight = m_trace && !m_orbitLocked ? saturate((1.9f - m_occlude) / 1.0f) * (1.0f - m_ads) : 0.0f;
    m_tight = damp(m_tight, tight, 6.0f, dt);
    Vec3 focus = middle;
    if (m_trace && m_tight > 0.01f) {
        const auto room = [&](float side) {
            float t = 0.75f;
            const Vec3 to = middle + m_right * (side * 0.75f) + Vec3(0, 0.22f, 0);
            return m_trace(m_traceUser, middle, to, t) ? std::max(t - collisionRadius, 0.0f) : 0.75f;
        };
        const float right = room(1.0f), left = room(-1.0f);
        if (m_side > 0 ? left > right + 0.25f : right > left + 0.25f) m_side = -m_side;
        const float free = std::min(m_side > 0 ? right : left, 0.58f);
        m_sideStep = damp(m_sideStep, m_side * free, 6.0f, dt);
        if (m_sideStep * m_side > free) m_sideStep = m_side * free;
        focus += m_right * (m_sideStep * m_tight) + Vec3(0, 0.22f * m_tight * (free / 0.58f), 0);
    }
    const float wanted = std::max(m_dist, 0.35f);
    float allowed = wanted;

    if (m_trace) {
        const Vec3 dest = focus - m_fwd * wanted;
        float tHit = wanted;
        if (m_trace(m_traceUser, focus, dest, tHit)) {
            allowed = std::max(tHit - collisionRadius, 0.35f);
            allowed = std::min(allowed, wanted);
        }
    }

    // Pull in on the hit this frame so a wall never sits in front of the
    // near plane. Recovery is damped, or a doorway strobes the boom.
    if (allowed < m_occlude)
        m_occlude = allowed;
    else
        m_occlude = damp(m_occlude, allowed, 5.0f, dt);

    m_aimed = focus;
    m_pos = focus - m_fwd * m_occlude;
}

void ThirdPersonCamera::keepAboveFloor() {
    if (m_pos.y >= floorHeight) return;
    m_pos.y = floorHeight;
    Vec3 to = m_aimed - m_pos;
    if (lengthSq(to) < 1e-6f) return;
    m_fwd = normalize(to);
    m_right = normalizeSafe(cross(Vec3(0, 1, 0), m_fwd), Vec3(1, 0, 0));
    m_up = cross(m_fwd, m_right);
}

void ThirdPersonCamera::update(const CharacterState& cs, float mdx, float mdy, float wheel, float dt) {
    dt = clampf(dt, 1.0f / 480.0f, 1.0f / 15.0f);

    applyLook(mdx, mdy, cs, dt);

    m_distBase = clampf(m_distBase - wheel * 0.45f, minDistance, maxDistance);
    float distTarget = m_distBase + 0.55f * saturate(cs.speedNorm);
    distTarget = lerpf(distTarget, 1.25f, m_ads);          // shoulder the camera in
    m_dist = damp(m_dist, distTarget, 6.0f, dt);

    m_shoulder = damp(m_shoulder, m_ads * 0.42f, 6.0f, dt);

    // The focus leads the character so you see where you are going. Aiming kills
    // the lead: the reticle has to sit still. A little of the acceleration is
    // folded in so a hard brake does not leave the frame looking at empty road.
    Vec3 lead = (cs.velocity + cs.accel * 0.10f) * (0.14f * (1.0f - m_ads));
    const float chest = lerpf(focusHeight, focusHeight + 0.14f, m_ads) + focusLift;
    Vec3 focusTarget = cs.pos + Vec3(0.0f, chest, 0.0f) + lead;
    m_focus.updateCritical(focusTarget, lerpf(2.2f, 5.5f, m_ads), dt);

    float fovTarget = (fovOverride > 0.05f)
        ? fovOverride
        : (1.02f + 0.20f * cs.speedNorm * cs.speedNorm * (1.0f - m_ads));
    fovTarget = lerpf(fovTarget, 0.80f / clampf(m_zoom, 1.0f, 8.0f), m_ads);
    fovTarget = clampf(fovTarget, kFovMin, kFovMax);
    m_fovSpring.updateCritical(fovTarget, 1.6f, dt);
    m_fov = clampf(m_fovSpring.value, kFovMin, kFovMax);

    rebuildBasis();
    placeArm(dt);
    keepAboveFloor();

    // Camera-side bob only. The character's own motion is untouched: this is
    // a few centimetres on the lens, faded out the moment the shot has to be
    // still (aim, orbit lock, a car, or an explicit bobScale of zero).
    const float bobAmp = 0.014f * saturate(cs.speed / 3.2f) * (1.0f - m_ads) *
                         (m_orbitLocked ? 0.0f : 1.0f) * bobScale;
    m_bobPhase += cs.speed * 1.85f * dt;
    if (bobAmp > 1e-4f) {
        m_pos += m_right * (std::sin(m_bobPhase)        * bobAmp)
               + m_up    * (std::sin(m_bobPhase * 2.0f) * bobAmp * 0.55f);
        keepAboveFloor();
    }
    if (m_fixedOn) applyFixedView();
}

void ThirdPersonCamera::applyFixedView() {
    m_pos = m_fixedEye;
    m_fwd = normalizeSafe(m_fixedTarget - m_fixedEye, Vec3(0, 0, 1));
    m_right = normalizeSafe(cross(Vec3(0, 1, 0), m_fwd), Vec3(1, 0, 0));
    m_up = cross(m_fwd, m_right);
    if (m_fixedFov > 0.0f) m_fov = clampf(m_fixedFov, 0.11f, kFovMax);      // down to a 200 mm lens
    m_occlude = 1.0f;                              // near plane 8 cm
    m_focus.reset(m_fixedTarget);                  // focusDistance() = the target, for the DOF
}

void ThirdPersonCamera::snap(const CharacterState& cs) {
    m_dist = std::max(m_distBase, 0.35f);
    m_occlude = m_dist;
    const float chest = focusHeight + focusLift;
    m_focus.reset(cs.pos + Vec3(0.0f, chest, 0.0f));
    if (fovOverride > 0.05f) {
        m_fovSpring.reset(fovOverride);
        m_fov = fovOverride;
    }
    rebuildBasis();
    placeArm(1.0f / 60.0f);
    keepAboveFloor();
    if (m_fixedOn) applyFixedView();
}

Mat4 ThirdPersonCamera::view() const {
    Vec3 up(0, 1, 0);
    if (m_fixedOn && m_roll != 0.0f) {
        const Vec3 r = normalizeSafe(cross(up, m_fwd), Vec3(1, 0, 0));
        up = cross(m_fwd, r) * std::cos(m_roll) - r * std::sin(m_roll);
    }
    return matLookAtLH(m_pos, m_pos + m_fwd, up);
}

Mat4 ThirdPersonCamera::proj(float aspect) const {
    // Near plane follows the arm in: a fixed 6 cm clip eats the shoulder when
    // the boom has been pushed up against a wall.
    const float n = clampf(m_occlude * 0.08f, 0.045f, nearMax);
    return matPerspectiveLH(m_fov, aspect, n, farPlane);
}

} // namespace pm
