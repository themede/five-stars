#include "Camera.h"

namespace pm {

static constexpr float kPitchMin = -0.95f;
static constexpr float kPitchMax =  1.15f;
static constexpr float kFovMin   =  0.18f;
static constexpr float kFovMax   =  1.32f;
static constexpr float kFovRest  =  1.02f;
static constexpr float kFovAim   =  0.80f;    // over the optic's magnification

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
    m_lookDX = m_lookDY = 0.0f;
    m_steer = Vec3();
    m_close = m_lift = 0.0f;
    m_yawSeen = m_yaw;
    m_yawRate = 0.0f;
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

// A count of the mouse is a distance on the screen, not an angle: through a
// sight that magnifies four times the same hand would throw the view about.
float ThirdPersonCamera::aimSlow() const {
    if (!onFoot || m_ads <= 0.0f) return 1.0f;
    const float sight = clampf(kFovAim / clampf(m_zoom, 1.0f, 8.0f), kFovMin, kFovMax);
    return lerpf(1.0f, std::tan(0.5f * sight) / std::tan(0.5f * kFovRest), m_ads);
}

void ThirdPersonCamera::look(float mdx, float mdy) {
    if (m_orbitLocked || m_fixedOn || (mdx == 0.0f && mdy == 0.0f)) return;
    const float s = sensitivity * aimSlow();
    m_yaw = wrapPi(m_yaw + mdx * s);
    m_pitch = clampf(m_pitch + mdy * s, kPitchMin, kPitchMax);
    m_lookDX += mdx;
    m_lookDY += mdy;
    rebuildBasis();
}

void ThirdPersonCamera::applyLook(float mdx, float mdy, const CharacterState& cs, float dt) {
    const float seenX = mdx + m_lookDX, seenY = mdy + m_lookDY;
    m_lookDX = m_lookDY = 0.0f;
    if (m_orbitLocked) {
        m_yaw = m_orbitYaw;
        m_pitch = m_orbitPitch;
        m_idleTime = 0.0f;
        m_lookRate = damp(m_lookRate, 0.0f, 12.0f, dt);
        return;
    }

    const bool manual = (std::fabs(seenX) > 0.0f || std::fabs(seenY) > 0.0f);
    const float turn = sensitivity * aimSlow();
    m_yaw = wrapPi(m_yaw + mdx * turn);
    // Close in, looking down puts the lens through the body. Raise the floor
    // of the pitch as the arm comes in so a shouldered shot cannot do that.
    const float close = saturate((2.3f - m_dist) / 1.3f);
    const float pitchMin = lerpf(kPitchMin, -0.38f, close * (1.0f - m_ads));
    m_pitch = clampf(m_pitch + mdy * turn, pitchMin, kPitchMax);

    if (manual) m_idleTime = 0.0f;
    else        m_idleTime += dt;

    // Settle behind the character once the player stops steering the camera.
    // (never while aiming: there the body follows the camera, and auto align
    //  would turn that into a feedback loop)
    if (m_idleTime > 0.7f && cs.speed > 1.0f && m_ads < 0.05f) {
        float w = saturate((m_idleTime - 0.7f) * 0.7f) * saturate(cs.speed / 3.0f);
        if (!onFoot) {
            m_yaw = dampAngle(m_yaw, cs.yaw, 1.5f * w, dt);
        } else if (lengthXZ(m_steer) > 0.05f) {
            // The keys are relative to the view, so a view that swings after
            // the runner swings his order with it and he runs in a ring: with
            // S held it was two rings in four seconds. What is left is a drift
            // that opens the view to where a sidestep leads, and none at all
            // for somebody running at the lens.
            m_yaw = wrapPi(m_yaw + 0.18f * w * m_steer.x * saturate(1.0f + 2.0f * m_steer.z) * dt);
        } else if (cs.hasInput) {
            // Led by something else (the walk to the car): fall in behind.
            const float off = std::fabs(wrapPi(cs.yaw - m_yaw));
            m_yaw = dampAngle(m_yaw, cs.yaw, 1.5f * w * saturate((2.6f - off) / 0.9f), dt);
        }
    }

    m_lookRate = damp(m_lookRate,
                      std::sqrt(seenX * seenX + seenY * seenY) * turn / std::max(dt, 1e-4f),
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

bool ThirdPersonCamera::sweepBox(const Vec3& from, const Vec3& to, const Vec3& mn, const Vec3& mx,
                                 float radius, bool skipSlim, float& t) {
    // Far most boxes are nowhere near.
    if (std::max(from.x, to.x) + radius < mn.x || std::min(from.x, to.x) - radius > mx.x ||
        std::max(from.z, to.z) + radius < mn.z || std::min(from.z, to.z) - radius > mx.z ||
        std::max(from.y, to.y) + radius < mn.y || std::min(from.y, to.y) - radius > mx.y) return false;
    if (mx.x - mn.x < 0.45f && mx.z - mn.z < 0.45f) {
        const float near_ = 0.30f;
        if (skipSlim || to.x < mn.x - near_ || to.x > mx.x + near_ || to.z < mn.z - near_ || to.z > mx.z + near_)
            return false;
    }
    const Vec3 gap(from.x - clampf(from.x, mn.x, mx.x), from.y - clampf(from.y, mn.y, mx.y),
                   from.z - clampf(from.z, mn.z, mx.z));
    const float clear = length(gap);
    if (clear < 1e-4f) return false;                 // inside it: no way out is better than another
    // A box grown by the ball is wider at its edges than the ball rolls. The
    // start has to be outside of it by the axis it is outside of the box.
    const float side = std::max(std::fabs(gap.x), std::max(std::fabs(gap.y), std::fabs(gap.z)));
    const float r = std::min(radius, 0.98f * side);
    const Vec3 d = to - from;
    const float len = length(d);
    if (len < 1e-5f) return false;
    const float o[3] = { from.x, from.y, from.z }, v[3] = { d.x / len, d.y / len, d.z / len };
    const float lo[3] = { mn.x - r, mn.y - r, mn.z - r }, hi[3] = { mx.x + r, mx.y + r, mx.z + r };
    float t0 = 0.0f, t1 = std::min(t, len);
    for (int i = 0; i < 3; ++i) {
        if (std::fabs(v[i]) < 1e-7f) {
            if (o[i] < lo[i] || o[i] > hi[i]) return false;
            continue;
        }
        float a = (lo[i] - o[i]) / v[i], b = (hi[i] - o[i]) / v[i];
        if (a > b) std::swap(a, b);
        t0 = std::max(t0, a);
        t1 = std::min(t1, b);
        if (t0 > t1) return false;
    }
    t = t0;
    return true;
}

Vec3 ThirdPersonCamera::slide(const Vec3& from, const Vec3& by, float radius) const {
    const float len = length(by);
    if (len < 1e-4f) return from;
    float t = len;
    if (m_sweep && m_sweep(m_sweepUser, from, from + by, radius, t)) t = clampf(t, 0.0f, len);
    return from + by * (t / len);
}

float ThirdPersonCamera::reach(const Vec3& focus, const Vec3& ahead, float wanted, float radius) const {
    float t = wanted;
    if (m_sweep && !m_sweep(m_sweepUser, focus, focus - ahead * wanted, radius, t)) t = wanted;
    // The floor is a wall too: the arm shortens over it instead of tilting.
    if (ahead.y > 1e-3f && focus.y > floorHeight)
        t = std::min(t, (focus.y - floorHeight) / ahead.y);
    return clampf(t, 0.02f, wanted);
}

// The focus leads the runner by most of a metre and stands beside him while he
// aims: next to a wall that point is inside of it, and a ray from inside a box
// finds nothing. The body is the one place known to be free, so everything is
// slid out from there.
void ThirdPersonCamera::placeArmOnFoot(const CharacterState& cs, float dt) {
    const Vec3 body = cs.pos;
    const Vec3 flatR = normalizeSafe(Vec3(m_right.x, 0.0f, m_right.z), Vec3(1, 0, 0));
    const float side = m_shoulder + frameShift + 0.42f * m_close * (1.0f - m_ads);

    Vec3 focus = slide(Vec3(body.x, m_focus.value.y, body.z), Vec3(0.0f, m_lift, 0.0f), lensRadius);
    focus = slide(focus, Vec3(m_focus.value.x - body.x, 0.0f, m_focus.value.z - body.z), lensRadius);
    const Vec3 beside = slide(focus, flatR * side, lensRadius);
    const float cut = std::fabs(side) - length(beside - focus);
    focus = beside;

    // What must not be crossed is obeyed this frame. What is only near is
    // eased to, so most walls have already been met gently.
    const float wanted = std::max(m_dist, 0.35f);
    const float hard = reach(focus, m_fwd, wanted, lensRadius);
    float soft = std::min(hard, reach(focus, m_fwd, wanted, roomRadius));
    m_yawRate = damp(m_yawRate, wrapPi(m_yaw - m_yawSeen) / dt, 25.0f, dt);
    m_yawSeen = m_yaw;
    {
        const float turn = clampf(m_yawRate * foresee, -0.80f, 0.80f);
        const Vec3 go = Vec3(cs.velocity.x, 0.0f, cs.velocity.z) * foresee;
        if (std::fabs(turn) > 0.02f || lengthXZ(go) > 0.05f)
            soft = std::min(soft, reach(slide(focus, go, lensRadius), rotate(Quat::rotY(turn), m_fwd), wanted, lensRadius));
    }
    m_occlude = damp(m_occlude, soft, soft < m_occlude ? 16.0f : 5.0f, dt);
    m_occlude = std::min(m_occlude, hard);
    m_pos = focus - m_fwd * m_occlude;

    // No room behind him: beside the head, and over it where a wall has that
    // side as well. Otherwise the lens is in his chest.
    const float close = saturate((1.15f - std::min(soft, m_occlude)) / 0.70f);
    m_close = damp(m_close, close, 16.0f, dt);
    m_lift = damp(m_lift, std::min(0.24f * close + 1.1f * std::max(cut, 0.0f), 0.55f), 16.0f, dt);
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
    m_rolled = false;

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
        : (kFovRest + 0.20f * cs.speedNorm * cs.speedNorm * (1.0f - m_ads));
    fovTarget = lerpf(fovTarget, kFovAim / clampf(m_zoom, 1.0f, 8.0f), m_ads);
    fovTarget = clampf(fovTarget, kFovMin, kFovMax);
    m_fovSpring.updateCritical(fovTarget, 1.6f, dt);
    m_fov = clampf(m_fovSpring.value, kFovMin, kFovMax);

    rebuildBasis();
    if (onFoot && !m_orbitLocked) placeArmOnFoot(cs, dt);
    else        placeArm(dt);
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

void ThirdPersonCamera::nudge(const Vec3& by, float yaw, float pitch, float roll) {
    m_pos += m_right * by.x + m_up * by.y + m_fwd * by.z;
    m_fwd = normalize(m_fwd + m_right * std::tan(yaw) - m_up * std::tan(pitch));
    m_right = normalizeSafe(cross(Vec3(0, 1, 0), m_fwd), Vec3(1, 0, 0));
    m_up = cross(m_fwd, m_right);
    if (std::fabs(roll) > 1e-5f) {
        const Vec3 r = m_right * std::cos(roll) - m_up * std::sin(roll);
        m_right = r;
        m_up = cross(m_fwd, m_right);
        m_rolled = true;
    }
    if (!m_fixedOn) keepAboveFloor();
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
    if (onFoot && !m_orbitLocked) placeArmOnFoot(cs, 1.0f / 60.0f);
    else        placeArm(1.0f / 60.0f);
    keepAboveFloor();
    if (m_fixedOn) applyFixedView();
}

Mat4 ThirdPersonCamera::view() const {
    Vec3 up(0, 1, 0);
    if (m_rolled) up = m_up;                 // nudge() had the last word
    else if (m_fixedOn && m_roll != 0.0f) {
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
