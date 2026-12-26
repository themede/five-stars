#include "Character.h"

namespace pm {

void Character::init(const Vec3& pos, float yaw) {
    m_st = CharacterState();
    m_st.pos = pos;
    m_st.yaw = yaw;
    m_st.maxSpeed = config.sprintSpeed;
    m_prevVel = Vec3();
    m_targetSpeedSmoothed = 0.0f;
    m_effort = 0.0f;
    m_strain = 0.0f;
    m_hurtScale = 1.0f;
    m_heatScale = 1.0f;
    m_winded = false;
    m_panting = 0.0f;
    m_gaitUsed = 1;
    m_gaitCap = 2;
    m_recover = 0.0f;
    m_down = false;
    m_crouchHeld = false;
    m_crouchDrive = 0;
    m_aimLock = false;
    m_groundN = Vec3(0, 1, 0);
    m_slideExcess = 0.0f;
    m_wind = Vec3();
    m_liftVel = 0.0f;
    m_wet = 0.0f;
    m_sink = 0.0f;
    m_wadeMM = m_wade = 0.0f;
}

void Character::setGroundNormal(const Vec3& n) {
    Vec3 u = normalizeSafe(n, Vec3(0, 1, 0));
    // A wall is not a walkable plane. Keep the feet on the ground they
    // already have rather than trying to stand on a facade.
    m_groundN = (u.y < 0.20f) ? Vec3(0, 1, 0) : u;
}

// The reference numbers in MoveConfig describe one particular body. This bends
// them onto another one, and it multiplies rather than assigns so that the
// per-person variation a crowd adds on top survives.
//
//   speed  - legs are pendulums: an equal gait is an equal Froude number, so
//            the comfortable speed goes with sqrt(leg length).
//   accel  - force over mass, and muscle force grows as cross section while
//            the weight to be moved grows as volume. Light people start faster.
//   brake  - the same contact patch has to shed more momentum, so a heavy body
//            takes longer to stop, and that is what makes weight legible.
//   turn   - the same torque has to swing a bigger moment of inertia.
void Character::applyPhysique(const Physique& p) {
    m_phys = p;

    // First call freezes the reference numbers as they stand. Every later
    // call starts from that snapshot, so a reset cannot stack sqrt(leg) on
    // itself and quietly turn a person into a horse.
    if (!m_haveBase) {
        m_baseConfig = config;
        m_haveBase = true;
    } else {
        config = m_baseConfig;
    }

    const float v = p.speedScale();
    config.walkSpeed   *= v;
    config.jogSpeed    *= v;
    config.sprintSpeed *= p.sprintScale();

    const float a = p.accelScale();
    config.accelGround *= a;
    config.brake       *= a;
    config.cutWalk     *= a;
    config.cutRun      *= a;
    config.plantAccel  *= a;

    const float t = p.turnScale();
    config.turnRateStand *= t;
    config.turnRateDash  *= t;
    config.turnRateWalk  *= t;
    config.turnRateJog   *= t;
    config.turnRateRun   *= t;
    config.turnAccel     *= t;
    config.turnAccelRun  *= t;

    m_st.maxSpeed = config.sprintSpeed;
    publishSpeed();
}

void Character::absorbLand(float impactVy) {
    // A skip onto the same plane is nothing. A standing hop is a dip.
    // A metre drop is a stumble the next two plants have to pay for.
    const float u = saturate((impactVy - 1.80f) / 5.20f);
    if (u < 0.04f) return;
    m_recover = std::max(m_recover, u);
}

void Character::setDown(bool down) {
    m_down = down;
    if (!down) return;
    m_crouchHeld = false;
    m_st.crouch = m_crouchDrive = 0;
    // Keep the velocity. The knockdown solver is about to carry the body
    // with it - a stagger is a few running steps, a fall slides - and if
    // this zeroes the speed the rest of the world sees a ghost. Steering
    // stops; the motion does not.
    m_st.hasInput = false;
    m_st.angVel = 0.0f;
    m_st.accel = Vec3();
    m_st.accelFwd = m_st.accelSide = 0.0f;
    m_targetSpeedSmoothed = 0.0f;
}

void Character::publishSpeed() {
    m_st.velocity.y = 0.0f;
    m_st.speed = lengthXZ(m_st.velocity);
    m_st.speedNorm = saturate(m_st.speed / std::max(config.sprintSpeed, 0.1f));
    const Vec3 right(std::cos(m_st.yaw), 0.0f, -std::sin(m_st.yaw));
    m_st.sideVel = dot(m_st.velocity, right);
}

void Character::setVelocity(const Vec3& v) {
    m_st.velocity = Vec3(v.x, 0.0f, v.z);
    publishSpeed();
    // The solver is writing the motion, not jerking the body: do not let
    // next frame's accel read this as a shove.
    m_prevVel = m_st.velocity;
}

void Character::addImpulse(const Vec3& v) {
    m_st.velocity += v;
    publishSpeed();
    // prevVel is left alone on purpose: the spike in accel IS the lean
    // from being shoved.
}

void Character::update(const Vec3& moveDirIn, int gait, float dt) {
    if (dt <= 0.0f) return;
    dt = clampf(dt, 1.0f / 480.0f, 1.0f / 15.0f);

    // On the ground the body belongs to the knockdown solver. Do not steer
    // and do not integrate - the solver writes the position - but KEEP the
    // velocity it published. Zeroing it here made every sliding body look
    // stationary to the crowd, the traffic and the animals.
    // Wet soles dry in the air. Wind takes the water off; a still
    // corridor does not. Floating means the sea is still writing it.
    if (!m_floating && m_wet > 1.0e-4f) {
        const float dry = 0.16f + 0.22f * saturate(lengthXZ(m_wind) / 10.0f);
        m_wet = damp(m_wet, 0.0f, dry, dt);
    }

    if (m_down) {
        m_st.hasInput = false;
        m_st.angVel = damp(m_st.angVel, 0.0f, 10.0f, dt);
        m_st.pos.y = bodyY();
        publishSpeed();
        m_st.accel = dampV(m_st.accel, Vec3(), 12.0f, dt);
        m_st.accelFwd = m_st.accelSide = 0.0f;
        m_slideExcess = 0.0f;
        return;
    }

    Vec3 moveDir = moveDirIn;
    moveDir.y = 0.0f;
    float inputMag = lengthXZ(moveDir);
    bool hasInput = inputMag > 0.05f;
    if (hasInput) moveDir = moveDir * (1.0f / inputMag);
    inputMag = clampf(inputMag, 0.0f, 1.0f);

    // Brake before getting low. Two damped stages let a released key
    // reverse the motion in mid-squat without snapping the joints.
    const bool lowering = m_crouchHeld && !m_floating;
    if (lowering || m_st.crouch > .35f) gait = 0;
    if (lowering || m_crouchDrive > 0 || m_st.crouch > 0) {
        const float speed = m_st.speed / std::max(config.walkSpeed,.25f);
        const float target = lowering ? 1.f-smoothstep01(saturate((speed-1.15f)*.63f)) : 0.f;
        const float rate = lowering ? 11.5f : 9.5f;
        m_crouchDrive = damp(m_crouchDrive,target,rate,dt);
        m_st.crouch = damp(m_st.crouch,m_crouchDrive,rate,dt);
        if (!lowering && m_st.crouch < .0001f) m_st.crouch = m_crouchDrive = 0;
    }

    // The legs are not a tap. Sprinting is work, and a body that has been
    // doing it cannot keep the top gait. Recovery is faster standing still
    // than jogging it off.
    // It is the sprinting that costs, not the wish: a winded runner still asked
    // to sprint is jogging, pants for a while and then gets his breath back in it.
    if (hasInput && gait >= 2 && !m_winded)
        m_effort = saturate(m_effort + dt / (9.0f * m_stamina));
    else if (hasInput && gait >= 2) {
        m_panting = std::max(0.0f, m_panting - dt);
        if (m_panting <= 0.0f) m_effort = saturate(m_effort - dt * m_stamina / 9.0f);
    } else if (hasInput)
        m_effort = saturate(m_effort - dt * m_stamina / 5.5f);
    else
        m_effort = saturate(m_effort - dt * m_stamina / 3.2f);

    const float spent = saturate(m_effort + 0.70f * m_strain);
    if (spent > 0.90f) {
        if (!m_winded) m_panting = 3.0f;
        m_winded = true;
    }
    if (spent < 0.52f) m_winded = false;

    if (!m_down) {
        const float recT = hasInput ? 0.90f : 0.48f;
        m_recover = saturate(m_recover - dt / recT);
    }

    int useGait = (gait <= 0) ? 0 : (gait >= 2 ? 2 : 1);
    useGait = (useGait < m_gaitCap) ? useGait : m_gaitCap;
    if (m_winded || m_strain > 0.72f) useGait = (useGait < 1) ? useGait : 1;
    if (m_recover > 0.62f) useGait = 0;
    else if (m_recover > 0.28f && useGait > 1) useGait = 1;
    m_gaitUsed = useGait;

    float gaitSpeed = (useGait <= 0) ? config.walkSpeed
                    : (useGait == 1) ? config.jogSpeed
                                     : config.sprintSpeed;

    // Whatever the body is moving through: water caps the speed long before
    // the gait does.
    gaitSpeed *= m_mediumSpeed * m_hurtScale * m_heatScale;

    // The street's own water: a puddle over the soles is work at every step.
    const float deep = smoothstep01((m_wadeMM - 10.0f) / 38.0f);
    m_wade = (deep > 0.0f || m_wade > 1.0e-3f) ? damp(m_wade, deep, 9.0f, dt) : 0.0f;
    if (m_wade > 0.0f)
        gaitSpeed *= 1.0f - m_wade * lerpf(0.12f, 0.26f, saturate(m_st.speed / std::max(config.sprintSpeed, 1.0f)));

    // Somebody hurt who has run himself empty sinks toward a walk. Healthy legs
    // still jog: a sprint that ends slower than a jog is no use to anybody.
    if (useGait == 1 && spent > 0.75f)
        gaitSpeed = lerpf(gaitSpeed, config.walkSpeed * m_mediumSpeed * m_hurtScale * m_heatScale,
                          saturate((spent - 0.75f) / 0.25f) * saturate(m_strain / 0.40f));
    else if (useGait >= 2)
        gaitSpeed *= lerpf(1.0f, 0.84f, saturate((m_effort - 0.55f) / 0.35f));
    gaitSpeed *= lerpf(1.0f, 0.70f, m_recover);
    gaitSpeed *= lerpf(1.0f, .64f, m_st.crouch);

    m_st.hasInput = hasInput;
    m_st.maxSpeed = config.sprintSpeed;

    // ---------------------------------------------------------------- turning
    // Aiming pins the facing to the camera; otherwise the body steers at the
    // movement input.
    float inputYaw = m_aimLock ? m_aimYaw
                   : (hasInput ? std::atan2(moveDir.x, moveDir.z) : m_st.yaw);
    m_st.inputYaw = inputYaw;

    float turnError = wrapPi(inputYaw - m_st.yaw);
    m_st.turnError = turnError;

    float speedNorm = saturate(m_st.speed / config.sprintSpeed);

    // Fast turning at a standstill, walking arcs, wide arcs at a sprint.
    // Do not lerp stand→run by sprint-normalised speed: a walk is ~23% of a
    // sprint and would inherit almost the pivot rate, which is what drags a
    // planted foot across the body before the other leg can step.
    float walkU = saturate(m_st.speed / std::max(config.walkSpeed, 0.25f));
    float runU  = saturate((m_st.speed - config.walkSpeed) /
                           std::max(config.sprintSpeed - config.walkSpeed, 0.25f));
    // Running is another matter: the feet are off the ground half the time.
    const float jogU = saturate((m_st.speed - 1.25f * config.walkSpeed) /
                                std::max(config.jogSpeed - 1.25f * config.walkSpeed, 0.25f));
    const float runs = (m_aimLock ? 0.0f : 1.0f) * smoothstep01(jogU) * (1.0f - m_st.crouch);
    const float overJog = saturate((m_st.speed - config.jogSpeed) /
                                   std::max(config.sprintSpeed - config.jogSpeed, 0.25f));
    // Somebody told to run off the other way throws himself round to it.
    const bool dash = hasInput && useGait > 0 && !m_aimLock && m_st.crouch < 0.05f;
    float maxTurnRate = lerpf(dash ? config.turnRateDash : config.turnRateStand,
                              lerpf(lerpf(config.turnRateWalk, 0.82f * config.turnRateWalk, runU),
                                    lerpf(config.turnRateJog, config.turnRateRun, overJog), runs),
                              smoothstep01(walkU));

    // A near reversal is a pivot: allow a sharper heading change, but the
    // boost shrinks with speed so a walking 180 is extra steps, not a spin.
    float sharp = saturate((std::fabs(turnError) - 1.6f) / 1.4f);
    float sharpBoost = lerpf(1.35f, 1.15f, speedNorm);
    maxTurnRate = lerpf(maxTurnRate, maxTurnRate * sharpBoost, sharp);

    // Poor grip means the feet cannot deliver the sideways force a turn needs.
    const float grip = soleGrip();
    maxTurnRate *= lerpf(0.55f, 1.0f, grip) * m_mediumTurn;
    maxTurnRate *= lerpf(1.f, .79f, m_st.crouch);
    // A gale weathervanes the body. The feet still plant the turn, they
    // just cannot plant it as fast.
    maxTurnRate *= lerpf(1.0f, 0.72f, saturate((lengthXZ(m_wind) - 4.0f) / 16.0f));

    float desiredAngVel = 0.0f;
    if (hasInput || m_aimLock)
        desiredAngVel = clampf(turnError * lerpf(config.turnGain, config.turnGainRun, runs),
                               -maxTurnRate, maxTurnRate);

    m_st.angVel = damp(m_st.angVel, desiredAngVel,
                       lerpf(config.turnAccel, config.turnAccelRun, dash ? std::max(runs, 1.0f - walkU) : runs), dt);
    m_st.yaw = wrapPi(m_st.yaw + m_st.angVel * dt);

    const Vec3 before = m_st.velocity;
    const float holds = saturate((grip - 0.30f) / 0.55f);
    // The speed comes round with the body. Not in a reversal: nobody runs a
    // half circle to go back, he stops on a foot and leaves the other way.
    if (!m_aimLock && hasInput && m_st.speed > 0.1f) {
        const float hairpin = smoothstep01((std::fabs(turnError) - 1.75f) / 0.70f);
        m_st.velocity = rotate(Quat::rotY(m_st.angVel * dt * config.carry * (1.0f - hairpin) * holds), m_st.velocity);
    }

    // --------------------------------------------------------------- velocity
    Vec3 fwd(std::sin(m_st.yaw), 0.0f, std::cos(m_st.yaw));
    Vec3 right(std::cos(m_st.yaw), 0.0f, -std::sin(m_st.yaw));

    // Slow down while turning hard - you cannot sprint around a hairpin.
    // (Aiming is exempt: there the facing is pinned, not steered.)
    float turnCost = m_aimLock ? 0.0f : saturate(std::fabs(turnError) / PI);
    float speedScale = lerpf(1.0f, config.turnSlowdown, turnCost * turnCost);
    // A runner brakes into a corner at once, not over his next strides.
    const float corner = smoothstep01((std::fabs(turnError) - 0.50f) / 1.90f);
    // How much of a runner he is goes by the speed, and the speed by this: taken at the
    // speed of the moment, the two chased each other and he shook at every frame of a
    // tight turn. So it is the speed at which they agree.
    float intoCorner = lerpf(1.0f, config.turnBrakeRun, runs * corner);
    if (runs > 0.0f && corner > 0.0f) {
        const float top = m_targetSpeedSmoothed;
        const auto braked = [&](float v) {
            const float j = saturate((v - 1.25f * config.walkSpeed) /
                                     std::max(config.jogSpeed - 1.25f * config.walkSpeed, 0.25f));
            return lerpf(1.0f, config.turnBrakeRun, smoothstep01(j) * (1.0f - m_st.crouch) * corner);
        };
        float lo = 0.0f, hi = 1.0f;
        for (int k = 0; k < 12; ++k) {
            const float mid = 0.5f * (lo + hi);
            (braked(mid * top) > mid ? lo : hi) = mid;
        }
        intoCorner = 0.5f * (lo + hi);
    }
    if (m_aimLock) speedScale *= 0.62f;                  // you do not sprint while aiming

    float targetSpeed = hasInput ? gaitSpeed * inputMag * speedScale : 0.0f;

    // A body does not walk into a 180. The feet plant the heading
    // first; only once the error is small do they push the new way.
    // At speed the mass is already committed, so this stays out of it.
    if (hasInput && !m_aimLock) {
        const float pivotFirst = saturate((std::fabs(turnError) - 0.55f) / 1.40f);
        const float still = 1.0f - saturate(m_st.speed /
            (0.55f * std::max(config.walkSpeed, 0.25f)));
        targetSpeed *= 1.0f - pivotFirst * still * 0.97f;
    }

    // Gravity along the ground, and the air moving past the body. Both
    // are a shove the shoes have to hold; together they are one leftover.
    const Vec3 gWorld(0.0f, -9.81f, 0.0f);
    const Vec3 gTan = gWorld - m_groundN * dot(gWorld, m_groundN);
    const Vec3 gXZ = m_floating ? Vec3() : Vec3(gTan.x, 0.0f, gTan.z);
    const float gH = lengthXZ(gXZ);
    const float hold = grip * 0.85f * 9.81f * std::max(m_groundN.y, 0.15f);

    Vec3 aWind;
    if (!m_floating) {
        const Vec3 rel(m_wind.x - m_st.velocity.x, 0.0f, m_wind.z - m_st.velocity.z);
        const float relS = lengthXZ(rel);
        // Same ½ ρ Cd A |v| v the wind field already uses on cloth and cars.
        const float q = 0.5f * 1.225f * 1.15f * m_phys.dragArea() /
                        std::max(m_phys.mass, 1.0f);
        aWind = rel * (q * relS);
    }
    const Vec3 pull = gXZ + aWind;
    const float pullLen = lengthXZ(pull);
    const Vec3 pullDir = (pullLen > 1.0e-4f) ? pull * (1.0f / pullLen) : Vec3();

    if (hasInput && gH > 0.02f) {
        const float climb = -dot(moveDir, gXZ) / 9.81f;   // + = walking uphill
        targetSpeed *= clampf(1.0f - climb * 0.65f, 0.42f, 1.22f);
    }
    {
        const float wS = lengthXZ(m_wind);
        if (hasInput && wS > 1.5f) {
            const float into = -dot(moveDir, m_wind) / wS;
            targetSpeed *= clampf(1.0f - into * saturate((wS - 2.0f) / 16.0f) * 0.48f,
                                  0.45f, 1.12f);
        }
    }

    // A gait change is plants, not a gear. Dropping a sprint is two
    // or three strides of leftover; picking one up is faster because
    // you chose it. Releasing the stick forgets the target so the
    // next walk starts from a plant, not from the old run.
    if (!hasInput)
        m_targetSpeedSmoothed = damp(m_targetSpeedSmoothed, 0.0f, 8.0f, dt);
    else if (targetSpeed < m_targetSpeedSmoothed - 0.15f)
        m_targetSpeedSmoothed = damp(m_targetSpeedSmoothed, targetSpeed, 1.55f + 6.0f * m_wade, dt);
    else
        m_targetSpeedSmoothed = damp(m_targetSpeedSmoothed, targetSpeed, useGait > 0 ? 7.0f : 3.40f, dt);

    // Free movement follows the facing (no strafing); while aiming the body is
    // locked to the camera and the feet are allowed to go sideways.
    Vec3 targetVel = m_aimLock ? moveDir * m_targetSpeedSmoothed
                               : fwd * (m_targetSpeedSmoothed * intoCorner);
    if (!hasInput) targetVel = Vec3();

    // Standing still is Coulomb friction, not the walking brake. The brake
    // is "how fast you stop choosing to walk" and would hold any slope.
    // Shoes hold mu g cosθ; anything above that is a slide, so do not
    // spend the brake killing the downhill the shoes already lost.
    const bool sliding = !hasInput && pullLen > hold + 0.05f;
    if (sliding)
        targetVel = pullDir * std::max(0.0f, dot(m_st.velocity, pullDir));

    // Reversing into your own momentum is braking, not accelerating the
    // other way. Without this a 180° hold keeps the old speed while the
    // body pivots, and you slide through the turn instead of shedding it.
    const bool reversing = hasInput && m_st.speed > 0.15f &&
                           dot(targetVel, m_st.velocity) < 0.0f;
    // A walk dies in a plant. A sprint is a few more: stopU is how much
    // of the body is still a runner, squared so the mass only shows at
    // speed. A 180 is a choice - that one still uses the full brake.
    const float stopU = saturate(m_st.speed / std::max(config.sprintSpeed, 1.0f));
    // A walker lets the last step carry him: stopped inside a tenth of a second the
    // body stands while its feet are still a stride apart.
    const float strolls = 1.0f - smoothstep01((m_st.speed / std::max(config.walkSpeed, 0.25f) - 1.0f) / 0.8f);
    const float stopRate = lerpf(config.brake, config.brake * config.coast,
                                 stopU * stopU) * lerpf(1.0f, 0.42f, hasInput || m_aimLock ? 0.0f : strolls);
    const bool launching = hasInput && !reversing &&
                           m_targetSpeedSmoothed > m_st.speed;
    float rate = !hasInput ? stopRate
               : reversing ? config.brake
               : (launching ? config.accelGround
                            : stopRate * 0.7f);
    if (launching) {
        const float launchU = saturate(m_st.speed /
            std::max(config.walkSpeed, 0.25f));
        rate *= lerpf(useGait > 0 ? config.departRun : config.depart, 1.0f, launchU * launchU);
        rate *= lerpf(1.0f, 0.45f, m_recover);
    }
    rate *= lerpf(0.35f, 1.0f, grip) * m_mediumAccel;   // ice / wet: long slides, lazy starts
    if (sliding) rate *= 0.15f;          // only kill the sideways leftover
    if (m_aimLock || sliding) {
        Vec3 dv = targetVel - m_st.velocity;
        float dvLen = lengthXZ(dv);
        float maxDv = rate * dt;
        m_st.velocity = (dvLen <= maxDv || dvLen < 1e-6f) ? targetVel
                                                          : m_st.velocity + dv * (maxDv / dvLen);
    } else {
        // Facing is a choice. The mass is still going the old way
        // until the plants take the leftover across the feet. One
        // vector chase made a 90 at a sprint the same job as a brake.
        const float along0 = dot(m_st.velocity, fwd);
        const float side0  = dot(m_st.velocity, right);
        const float alongT = dot(targetVel, fwd);
        const float busy   = saturate(std::fabs(side0) /
                                      (0.70f * std::max(config.walkSpeed, 0.25f)));
        const float alongRate = rate * lerpf(1.0f, 0.55f, busy);
        const float cut = lerpf(config.cutWalk, config.cutRun, stopU * stopU)
                        * lerpf(0.35f, 1.0f, grip) * m_mediumAccel;
        const float along = moveTowards(along0, alongT, alongRate * dt);
        const float side  = moveTowards(side0, 0.0f, cut * dt);
        m_st.velocity = fwd * along + right * side;
        // Turned, braked and pushed off with the same two feet.
        if (hasInput && runs > 0.0f) {
            const float most = lerpf(40.0f, config.plantAccel, runs) * lerpf(0.35f, 1.0f, grip);
            m_st.velocity = before + clampLength(m_st.velocity - before, most * dt);
        }
    }
    m_st.velocity.y = 0.0f;

    // Whatever the gait did not spend holding the slope or the air,
    // gravity and the wind keep. Walking downhill on ice, or standing
    // in a gale on it, is why the feet lose you.
    m_slideExcess = 0.0f;
    if (pullLen > 0.02f) {
        const float leftover = std::max(0.0f, pullLen - hold);
        if (leftover > 0.0f)
            m_st.velocity += pullDir * (leftover * dt);
        const float wantAlong = hasInput
            ? std::max(0.0f, dot((m_aimLock ? moveDir : fwd) * m_targetSpeedSmoothed, pullDir))
            : 0.0f;
        m_slideExcess = std::max(0.0f, dot(m_st.velocity, pullDir) - wantAlong);
    }

    m_st.pos += m_st.velocity * dt;
    m_st.pos.y = bodyY();
    publishSpeed();

    // ------------------------------------------------------------ derivatives
    Vec3 rawAccel = (m_st.velocity - m_prevVel) * (1.0f / dt);
    m_prevVel = m_st.velocity;
    // The shoes cancelled this, but the body still leaned against it:
    // into a headwind, up a hill. Without the brace, a held stance has
    // no accel and the gait stands bolt upright in a gale.
    const Vec3 brace = (pullLen > 1.0e-4f)
                     ? pullDir * (-std::min(pullLen, hold)) : Vec3();
    m_st.accel = dampV(m_st.accel, rawAccel + brace, 12.0f, dt);

    m_st.accelFwd  = dot(m_st.accel, fwd);
    m_st.accelSide = dot(m_st.accel, right);
}

float Character::pushOut(const Vec3& delta, const Vec3& normal) {
    return pushOut(delta, normal, Vec3());
}

float Character::pushOut(const Vec3& delta, const Vec3& normal, const Vec3& surfaceVel) {
    m_st.pos += delta;
    m_st.pos.y = bodyY();

    const Vec3 n(normal.x, 0.0f, normal.z);
    float vn = dot(m_st.velocity - surfaceVel, n);
    float cancelled = 0.0f;
    if (vn < 0.0f) {
        cancelled = -vn;
        m_st.velocity -= n * vn;           // keep only the sliding part
        publishSpeed();
        // The controller must not think it is still accelerating into the wall.
        m_prevVel = m_st.velocity;
    }
    return cancelled;
}

} // namespace pm
