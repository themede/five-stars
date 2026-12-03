// =============================================================================
//  Weapon.cpp - fire control, ammo, dispersion, recoil, cosmetic springs.
// =============================================================================
#include "Weapon.h"
#include "WeaponSystem.h"

namespace pm {

static const float kMaxShotsPerFrame = 16.0f;   // safety net against huge dt

void Weapon::init(const WeaponSpec* spec, int ownerEntity, uint32_t seed) {
    m_spec  = spec;
    m_owner = ownerEntity;
    m_rng.seed(seed);

    m_state = WeaponState::Holstered;
    m_stateTimer = m_stateDuration = 0.0f;
    m_modeIndex = 0;

    m_mag     = spec ? spec->magSize : 0;
    m_chamber = (spec && spec->chamberRound) ? 1 : 0;
    m_reserve = spec ? spec->startReserve : 0;

    m_trigger = m_triggerPrev = m_triggerLatched = false;
    m_shotTimer = 0.0f;
    m_burstLeft = m_shotsFired = 0;
    m_sinceShot = 10.0f;
    m_spread = spec ? spec->spread.base : 0.0f;
    m_bloom = 0.0f;
    m_heat = 0.0f;
    m_dexterity = 1.0f;
    m_jammed = false;
    m_cooked = false;
    m_kickPos.reset(Vec3());
    m_kickRot.reset(Vec3());
    m_sway.reset(Vec3());
}

// ------------------------------------------------------------- input --------
void Weapon::setTrigger(bool down) { m_trigger = down; }

void Weapon::requestReload() {
    if (!valid()) return;
    m_reloadQueued = true;
}

void Weapon::cancelReload() {
    if (m_state != WeaponState::Reloading) return;
    if (m_spec->reload.shellByShell) {
        m_reloadCancel = true;                 // finishes after the current shell
    } else if (!m_reloadSwapped) {
        enterState(WeaponState::Ready, 0.0f);  // nothing moved yet, just abort
    }
}

void Weapon::cycleFireMode() {
    if (!valid() || m_spec->modeCount <= 1) return;
    m_modeIndex = (m_modeIndex + 1) % m_spec->modeCount;
    m_burstLeft = 0;
}

void Weapon::setFireMode(FireMode m) {
    if (!valid()) return;
    for (int i = 0; i < m_spec->modeCount; ++i)
        if (m_spec->modes[i] == m) { m_modeIndex = i; m_burstLeft = 0; return; }
}

void Weapon::equip() {
    if (!valid() || m_state == WeaponState::Ready || m_state == WeaponState::Equipping) return;
    enterState(WeaponState::Equipping, m_spec->equipTime);
}

void Weapon::holster() {
    if (!valid() || m_state == WeaponState::Holstered || m_state == WeaponState::Holstering) return;
    enterState(WeaponState::Holstering, m_spec->holsterTime);
}

void Weapon::giveAmmo(int rounds) {
    if (!valid()) return;
    m_reserve = std::min(m_reserve + rounds, m_spec->reserveMax);
}

void Weapon::setMuzzleTransform(const Vec3& pos, const Quat& rot) {
    m_muzzlePos = pos;
    m_muzzleDir = normalizeSafe(rotate(rot, Vec3(0, 0, 1)), Vec3(0, 0, 1));
    m_muzzleExternal = true;
}

// ------------------------------------------------------------ queries -------
bool Weapon::canFire() const {
    if (!valid() || m_jammed) return false;
    return m_spec->chamberRound ? m_chamber > 0 : m_mag > 0;
}

bool Weapon::magEmpty() const {
    return m_spec->chamberRound ? (m_mag <= 0 && m_chamber <= 0) : m_mag <= 0;
}

float Weapon::reloadDuration() const {
    const ReloadSpec& r = m_spec->reload;
    bool empty = m_spec->chamberRound ? (m_chamber <= 0) : (m_mag <= 0);
    const float t = empty ? r.empty : r.tactical;
    return t * lerpf(1.90f, 1.0f, m_dexterity);
}

void Weapon::consumeAimPunch(float& pitchRad, float& yawRad) {
    pitchRad = m_pendingPitch;
    yawRad   = m_pendingYaw;
    m_pendingPitch = m_pendingYaw = 0.0f;
}

Quat Weapon::viewKickRot() const {
    const Vec3& e = m_kickRot.value;                 // x pitch, y yaw, z roll
    return Quat::rotY(e.y) * Quat::rotX(e.x) * Quat::rotZ(e.z);
}

WeaponPose Weapon::poseFromHand(const Vec3& handPos, const Quat& handRot) const {
    WeaponPose p;
    p.rot = handRot * viewKickRot();
    p.pos = handPos + rotate(p.rot, viewKickPos() - m_spec->gripOffset);
    return p;
}

Vec3 Weapon::leftHandTarget(const WeaponPose& pose) const {
    return pose.pos + rotate(pose.rot, m_spec->leftGripOffset);
}

Vec3 Weapon::sightPos(const WeaponPose& pose) const {
    return pose.pos + rotate(pose.rot, m_spec->sightOffset);
}

// ------------------------------------------------------------- update -------
void Weapon::enterState(WeaponState s, float duration) {
    m_state = s;
    m_stateDuration = duration;
    m_stateTimer = duration;
}

void Weapon::update(float dt, const ShooterState& sh, WeaponSystem& sys) {
    if (!valid() || dt <= 0.0f) return;

    m_time += dt;
    m_sinceShot += dt;

    // Rebase the punch bookkeeping once everything has settled so the numbers
    // never drift away over a long session (the camera only ever sees deltas).
    if (m_sinceShot > 1.0f && std::fabs(m_punchPitch - m_punchPermPitch) < 1e-5f) {
        m_punchPitch -= m_punchPermPitch; m_punchPermPitch = 0.0f;
        m_punchYaw   -= m_punchPermYaw;   m_punchPermYaw   = 0.0f;
    }
    const float punchPitch0 = m_punchPitch, punchYaw0 = m_punchYaw;

    if (!m_muzzleExternal) {
        // No weapon mesh attached yet: fake a barrel in front of the eye.
        m_muzzleDir = normalizeSafe(sh.aimDir, Vec3(0, 0, 1));
        Vec3 right  = normalizeSafe(cross(sh.aimUp, m_muzzleDir), Vec3(1, 0, 0));
        m_muzzlePos = sh.eyePos + m_muzzleDir * 0.42f + right * 0.08f - sh.aimUp * 0.10f;
    }

    // Muzzle collision: trace the barrel from the chest forward. Whatever it
    // runs into pushes the gun back and, deep enough, kills the trigger.
    float obstructed = 0.0f;
    if (m_spec->muzzleCollision) {
        float barrel = m_spec->barrelLength > 0.0f ? m_spec->barrelLength
                                                   : m_spec->muzzleOffset.z;
        if (barrel > 0.05f) {
            Vec3 chest = sh.eyePos - sh.aimUp * 0.18f;
            TraceHit hit;
            if (sys.traceLine(chest, chest + m_muzzleDir * barrel, sh.entity, hit)) {
                obstructed = saturate(1.0f - hit.t / barrel);
                m_muzzlePos = hit.pos - m_muzzleDir * 0.04f;   // keep it out of the wall
            }
        }
    }
    m_obstruction = damp(m_obstruction, obstructed, 16.0f, dt);

    // ADS blend. Sprinting, reloading and a blocked barrel break the sight picture.
    bool adsAllowed = (m_state == WeaponState::Ready || m_state == WeaponState::Reloading)
                      && !sh.sprinting && m_obstruction < 0.35f;
    float adsTarget = (sh.wantsAds && adsAllowed) ? 1.0f : 0.0f;
    // Mass is what you feel when you shoulder a gun: bolting half a kilo onto
    // a 3.4 kg rifle costs about 7 % of the aiming time.
    float massRatio = (m_spec->weightKg + m_att.massAdd) / std::max(m_spec->weightKg, 0.1f);
    float handling = std::sqrt(massRatio);
    float adsRate = 1.0f / std::max(m_spec->adsTime * m_att.adsTimeMul * handling, 0.01f);
    m_ads = moveTowards(m_ads, adsTarget, adsRate * dt);
    m_handling = handling;

    updateSprings(dt, sh);
    updateSpread(dt, sh);
    m_cooked = false;

    // Recoil recovery: after a short delay the aim drifts back toward the part
    // of the kick the spec says is recoverable.
    if (m_sinceShot > m_spec->recoil.recoverDelay) {
        float lambda = m_spec->recoil.recoverSpeed;
        m_punchPitch = damp(m_punchPitch, m_punchPermPitch, lambda, dt);
        m_punchYaw   = damp(m_punchYaw,   m_punchPermYaw,   lambda, dt);
    }
    if (m_sinceShot > 0.4f) m_recoilIndex = 0;      // spray pattern restarts

    switch (m_state) {
        case WeaponState::Holstered:
            break;

        case WeaponState::Equipping:
            m_stateTimer -= dt;
            if (m_stateTimer <= 0.0f) {
                enterState(WeaponState::Ready, 0.0f);
                WeaponEvent e; e.type = WeaponEventType::Equipped;
                e.shooter = m_owner; e.pos = m_muzzlePos;
                sys.pushEvent(e);
            }
            break;

        case WeaponState::Holstering:
            m_stateTimer -= dt;
            if (m_stateTimer <= 0.0f) {
                enterState(WeaponState::Holstered, 0.0f);
                WeaponEvent e; e.type = WeaponEventType::Holstered;
                e.shooter = m_owner; e.pos = m_muzzlePos;
                sys.pushEvent(e);
            }
            break;

        case WeaponState::Reloading:
            // Pulling the trigger on a tube fed gun stops topping it up.
            if (m_spec->reload.shellByShell && m_trigger && !m_triggerPrev && canFire())
                cancelReload();
            updateReload(dt, sys);
            break;

        case WeaponState::Ready: {
            if (m_reloadQueued) {
                m_reloadQueued = false;
                bool full = (m_mag >= m_spec->magSize) &&
                            (!m_spec->chamberRound || m_chamber > 0);
                // A jam is cleared by working the action even if the mag is full.
                if (m_jammed || (!full && m_reserve > 0)) {
                    m_reloadPhase = 0;
                    m_reloadSwapped = false;
                    m_reloadCancel = false;
                    m_jammed = false;   // working the action clears a heat seize
                    enterState(WeaponState::Reloading,
                               m_spec->reload.shellByShell ? m_spec->reload.start
                                                           : reloadDuration());
                    WeaponEvent e; e.type = WeaponEventType::ReloadStart;
                    e.shooter = m_owner; e.pos = m_muzzlePos;
                    e.value = m_stateDuration;
                    sys.pushEvent(e);
                    break;
                }
            }

            // Trigger lock time (a heavy trigger or a hammer that has to fall).
            if (m_trigger && !m_triggerPrev) m_triggerDelay = m_spec->triggerDelay;
            if (m_triggerDelay > 0.0f) m_triggerDelay -= dt;

            m_shotTimer -= dt;
            int guard = 0;
            while (m_shotTimer <= 0.0f && m_triggerDelay <= 0.0f && guard++ < (int)kMaxShotsPerFrame) {
                if (!wantsToFire()) break;
                if (muzzleBlocked()) break;      // pressed into cover: no shot

                if (!canFire()) {
                    if (m_trigger && !m_triggerPrev) {
                        WeaponEvent e; e.type = WeaponEventType::DryFire;
                        e.shooter = m_owner; e.pos = m_muzzlePos; e.dir = m_muzzleDir;
                        sys.pushEvent(e);
                        m_shotTimer = 0.2f;
                        if (m_spec->autoReload && m_reserve > 0) m_reloadQueued = true;
                    }
                    m_burstLeft = 0;
                    break;
                }

                if (fireMode() == FireMode::Burst && m_burstLeft == 0)
                    m_burstLeft = m_spec->burstCount;

                float subDt = std::min(-m_shotTimer, dt);
                fireOnce(sh, sys, subDt);

                float interval = fireInterval() + m_spec->cycleTime;
                if (fireMode() == FireMode::Burst) {
                    if (--m_burstLeft <= 0) { m_burstLeft = 0; interval += m_spec->burstRefire; }
                }
                if (fireMode() != FireMode::Auto) m_triggerLatched = true;
                m_shotTimer += interval;
            }
            if (m_shotTimer < 0.0f) m_shotTimer = 0.0f;   // never bank spare time
            break;
        }
    }

    if (!m_trigger) {
        m_triggerLatched = false;
        if (m_sinceShot > 0.1f) m_shotsFired = 0;
    }
    m_triggerPrev = m_trigger;

    m_pendingPitch += m_punchPitch - punchPitch0;
    m_pendingYaw   += m_punchYaw   - punchYaw0;

    updateHeat(dt, sh, sys);
}

bool Weapon::wantsToFire() const {
    if (m_burstLeft > 0) return true;               // a burst always finishes
    if (!m_trigger) return false;
    if (fireMode() == FireMode::Auto) return true;
    return !m_triggerLatched;                       // semi / burst need a re-pull
}

// ------------------------------------------------------------ reload --------
void Weapon::updateReload(float dt, WeaponSystem& sys) {
    const ReloadSpec& r = m_spec->reload;
    m_stateTimer -= dt;

    if (!r.shellByShell) {
        float progress = m_stateDuration > 0.0f ? 1.0f - m_stateTimer / m_stateDuration : 1.0f;
        if (!m_reloadSwapped && progress >= r.ammoSwapAt) {
            int want = m_spec->magSize - m_mag +
                       ((m_spec->chamberRound && m_chamber == 0) ? 1 : 0);
            int take = std::min(want, m_reserve);
            m_reserve -= take;
            if (m_spec->chamberRound && m_chamber == 0 && take > 0) { m_chamber = 1; --take; }
            m_mag += take;
            m_reloadSwapped = true;
        }
        if (m_stateTimer <= 0.0f) {
            enterState(WeaponState::Ready, 0.0f);
            WeaponEvent e; e.type = WeaponEventType::ReloadEnd;
            e.shooter = m_owner; e.pos = m_muzzlePos; e.count = roundsReady();
            sys.pushEvent(e);
        }
        return;
    }

    // ---- shell by shell ----
    if (m_stateTimer > 0.0f) return;

    if (m_reloadPhase == 0) {                       // opened the action
        m_reloadPhase = 1;
        m_stateDuration = r.insert;
        m_stateTimer = r.insert;
        return;
    }
    if (m_reloadPhase == 1) {
        if (m_spec->chamberRound && m_chamber == 0) m_chamber = 1;
        else m_mag = std::min(m_mag + 1, m_spec->magSize);
        --m_reserve;

        WeaponEvent e; e.type = WeaponEventType::ReloadInsert;
        e.shooter = m_owner; e.pos = m_muzzlePos; e.count = roundsReady();
        sys.pushEvent(e);

        bool full = m_mag >= m_spec->magSize && (!m_spec->chamberRound || m_chamber > 0);
        if (full || m_reserve <= 0 || m_reloadCancel) {
            m_reloadPhase = 2;
            m_stateDuration = r.finish;
            m_stateTimer = r.finish;
        } else {
            m_stateTimer = r.insert;
        }
        return;
    }
    // phase 2: closing the action
    enterState(WeaponState::Ready, 0.0f);
    WeaponEvent e; e.type = WeaponEventType::ReloadEnd;
    e.shooter = m_owner; e.pos = m_muzzlePos; e.count = roundsReady();
    sys.pushEvent(e);
}

// -------------------------------------------------------------- fire --------
void Weapon::consumeRound() {
    if (m_spec->chamberRound) {
        m_chamber = 0;
        if (m_mag > 0) { --m_mag; m_chamber = 1; }   // the action feeds the next one
    } else if (m_mag > 0) {
        --m_mag;
    }
}

void Weapon::fireOnce(const ShooterState& sh, WeaponSystem& sys, float subDt) {
    const AmmoSpec& ammo = m_spec->ammo;

    consumeRound();
    ++m_shotsFired;
    m_sinceShot = 0.0f;
    m_lastLoudness = m_spec->loudness * m_att.loudness;
    m_heat = saturate(m_heat + m_spec->heat.perShot);
    if (m_heat >= m_spec->heat.jam && m_rng.unit() < 0.18f)
        m_jammed = true;

    // The very first aimed shot can be pin point - that is what makes ADS worth
    // the movement penalty.
    float spread = m_spread;
    if (m_shotsFired == 1 && m_ads > 0.99f) spread *= m_spec->spread.firstShotMul;

    ShotRequest req;
    req.ammo        = &ammo;
    req.aimOrigin   = sh.eyePos;
    req.aimDir      = normalizeSafe(sh.aimDir, Vec3(0, 0, 1));
    req.muzzlePos   = m_muzzlePos;
    req.spread      = spread;
    req.velocityMul = m_att.velocityMul;
    req.owner       = m_owner;
    req.subDt       = subDt;
    req.rng         = &m_rng;
    sys.fireShot(req);

    applyRecoil(sh);
    m_bloom = std::min(m_bloom + m_spec->spread.perShot, m_spec->spread.maxBloom);

    WeaponEvent fe;
    fe.type = WeaponEventType::Fire;
    fe.shooter = m_owner;
    fe.pos = m_muzzlePos;
    fe.dir = m_muzzleDir;
    fe.value = m_lastLoudness;
    fe.impulse = m_lastRecoilEnergy;
    fe.count = roundsReady();
    sys.pushEvent(fe);

    if (m_spec->cls != WeaponClass::Launcher) {
        WeaponEvent se;
        se.type = WeaponEventType::ShellEject;
        se.shooter = m_owner;
        se.pos = m_muzzlePos - m_muzzleDir * 0.35f;   // roughly the ejection port
        se.dir = normalizeSafe(cross(sh.aimUp, m_muzzleDir), Vec3(1, 0, 0));
        sys.pushEvent(se);
    }
}

void Weapon::applyRecoil(const ShooterState& sh) {
    const RecoilSpec& rc = m_spec->recoil;

    float mul = m_att.recoilMul;
    mul *= lerpf(1.0f, rc.adsMul, m_ads);
    if (sh.crouched) mul *= rc.crouchMul;
    if (sh.airborne) mul *= rc.airMul;

    float vert = m_rng.range(rc.vertMin, rc.vertMax);
    float horz = m_rng.range(rc.horzMin, rc.horzMax);

    // Physical recoil: the climb comes from the cartridge and the mass of the
    // gun, the authored range only supplies the shot to shot variance. Everything
    // downstream (pattern, stance, cosmetic kick) then scales with it, so
    // bolting on a heavier barrel or a brake changes the whole feel honestly.
    float physScale = 1.0f;
    if (rc.physical) {
        float gunMass = m_spec->weightKg + m_att.massAdd;
        RecoilImpulse ri = computeRecoil(m_spec->ammo, gunMass, rc.holdMass,
                                         rc.boreHeight, rc.gyrRadius, m_att.gasMul);
        // Angle swept while the muzzle is still rising, before the grip wins.
        float physVert = ri.pitchRate * rc.arrestTime * 0.5f;
        float mid = std::max((rc.vertMin + rc.vertMax) * 0.5f, 1e-5f);
        physScale = physVert / mid;
        vert *= physScale;
        horz *= physScale;
        m_lastRecoilEnergy = ri.energy;
    }

    if (!rc.pattern.empty()) {
        int idx = std::min(m_recoilIndex, (int)rc.pattern.size() - 1);
        const RecoilStep& st = rc.pattern[idx];
        vert *= st.vertical * rc.patternScale;                 // multiplier on the random kick
        horz += st.horizontal * rc.patternScale * physScale;   // authored left/right drift
    }
    ++m_recoilIndex;

    vert *= mul;
    horz *= mul;

    m_punchPitch += vert;
    m_punchYaw   += horz;
    m_punchPermPitch += vert * (1.0f - rc.recoverFrac);
    m_punchPermYaw   += horz * (1.0f - rc.recoverFrac);

    // Cosmetic kick: give the critically damped springs a velocity impulse.
    // peak displacement of such a spring is v0 / (omega * e).
    const float omega = TWO_PI * rc.kickFreq;
    const float toPeak = omega * 2.71828f;
    const float cosmetic = toPeak * mul * physScale;
    float side = m_rng.symmetric();
    m_kickPos.vel += Vec3(side * rc.kickUp * 0.4f, rc.kickUp, -rc.kickBack) * cosmetic;
    m_kickRot.vel += Vec3(-rc.kickPitch, side * rc.kickYaw, side * rc.kickRoll) * cosmetic;
}

// ------------------------------------------------------ spread & springs ----
void Weapon::updateSpread(float dt, const ShooterState& sh) {
    const SpreadSpec& sp = m_spec->spread;

    float speed = lengthXZ(sh.velocity);
    float base = sp.base;
    base *= lerpf(1.0f, sp.adsMul, m_ads);
    if (sh.crouched) base *= sp.crouchMul;
    if (sh.sprinting) base *= sp.sprintMul;
    base += speed * sp.moveAdd;
    if (sh.airborne) base += sp.airAdd;
    base *= m_att.spreadMul;

    if (m_sinceShot > sp.recoverDelay)
        m_bloom = std::max(0.0f, m_bloom - sp.recover * dt);

    m_spread = base + m_bloom + m_spec->heat.spreadAdd * m_heat;
}

void Weapon::updateHeat(float dt, const ShooterState& sh, WeaponSystem& sys) {
    if (!valid()) return;
    const HeatSpec& h = m_spec->heat;

    // The barrel sheds heat the moment it is not being fed. Bloom is already
    // gone by then; this is slower, which is the whole point of having both.
    if (m_sinceShot > 0.06f)
        m_heat = damp(m_heat, 0.0f, std::max(h.cool, 0.0f), dt);

    if (m_state != WeaponState::Ready || m_jammed) return;
    if (m_trigger || m_sinceShot < 0.40f) return;
    if (m_heat < h.cookoff || !canFire()) return;

    const float t = saturate((m_heat - h.cookoff) / std::max(1.0f - h.cookoff, 0.05f));
    if (m_rng.unit() >= h.cookoffHz * t * dt) return;

    m_cooked = true;
    fireOnce(sh, sys, 0.0f);
    m_shotTimer = fireInterval();
}

void Weapon::updateSprings(float dt, const ShooterState& sh) {
    const SwaySpec& sw = m_spec->sway;

    m_kickPos.updateCritical(Vec3(), m_spec->recoil.kickFreq, dt);
    m_kickRot.updateCritical(Vec3(), m_spec->recoil.kickFreq, dt);

    float speed = lengthXZ(sh.velocity);
    // A heavier weapon swings wider and settles slower.
    float mul = m_att.swayMul * lerpf(1.0f, sw.adsMul, m_ads) * m_handling;
    float freq = sw.freq / m_handling;

    Vec3 target;
    target.x = -sh.lookRate * sw.lookScale;
    target.y = -speed * sw.moveScale * 0.5f
             + std::sin(m_time * TWO_PI * sw.breathFreq) * sw.breathAmp
             + std::sin(m_time * (4.0f + speed * 1.5f)) * speed * sw.moveScale * 0.35f;
    target.z = -std::fabs(sh.velocity.y) * sw.moveScale;
    target = clampLength(target, sw.maxOffset) * mul;

    m_sway.updateCritical(target, freq, dt);
}

} // namespace pm
