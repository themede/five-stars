// =============================================================================
//  Weapon.h - the runtime of a single gun.
//
//  One Weapon = one instance of a WeaponSpec: its state machine (equip, fire,
//  reload, holster), its ammo, its dispersion, its recoil and its cosmetic
//  spring motion. It produces shots; WeaponSystem turns those into bullets.
//
//  Threading of responsibilities with the character module:
//    character -> Weapon : ShooterState every frame (eye, aim, velocity, stance)
//    Weapon -> character : aim punch (camera), ADS blend, viewmodel kick/sway,
//                          left hand IK target, muzzle transform.
// =============================================================================
#pragma once
#include "WeaponTypes.h"

namespace pm {

class WeaponSystem;

class Weapon {
public:
    void init(const WeaponSpec* spec, int ownerEntity, uint32_t seed);

    // ---- input -------------------------------------------------------------
    void setTrigger(bool down);
    void requestReload();
    void cancelReload();
    void cycleFireMode();
    void setFireMode(FireMode m);
    void equip();                      // Holstered -> Equipping -> Ready
    void holster();
    void giveAmmo(int rounds);
    void setAttachments(const Attachments& a) { m_att = a; }

    // Cold fingers are not a faster magazine change. 1 = full hands,
    // 0 = skin around 16 C. Stretches reloadDuration(); the action is
    // the same, it just takes longer.
    void setDexterity(float d) { m_dexterity = saturate(d); }
    float dexterity() const { return m_dexterity; }

    // The character can hand over the real muzzle transform (from the hand bone
    // or the weapon mesh). If it never does, the muzzle is derived from the eye.
    void setMuzzleTransform(const Vec3& pos, const Quat& rot);

    // ---- per frame ---------------------------------------------------------
    void update(float dt, const ShooterState& shooter, WeaponSystem& sys);

    // ---- state -------------------------------------------------------------
    const WeaponSpec& spec() const { return *m_spec; }
    bool  valid() const { return m_spec != nullptr; }
    WeaponState state() const { return m_state; }
    FireMode fireMode() const { return m_spec->modes[m_modeIndex]; }
    bool  isReady() const { return m_state == WeaponState::Ready; }
    bool  isReloading() const { return m_state == WeaponState::Reloading; }
    bool  canFire() const;
    float stateProgress() const { return m_stateDuration > 0.0f
                                       ? saturate(1.0f - m_stateTimer / m_stateDuration) : 1.0f; }

    int   ammoInMag() const { return m_mag; }
    int   chambered() const { return m_chamber; }
    int   roundsReady() const { return m_mag + m_chamber; }
    int   reserve() const { return m_reserve; }
    int   shotsFired() const { return m_shotsFired; }      // since the trigger was pulled
    // Spec time, stretched by cold fingers. The magazine does not change.
    float reloadDuration() const;

    // ---- outputs for camera / animation / HUD ------------------------------
    // Current dispersion half angle, radians (already includes bloom + stance).
    float spreadAngle() const { return m_spread; }
    // 0 = hip fire, 1 = fully aimed down sights.
    float adsFrac() const { return m_ads; }
    float zoom() const { return lerpf(1.0f, m_att.zoom, m_ads); }

    // The camera adds this delta to its own pitch/yaw, then the value is
    // cleared. Recovery shows up here as a negative delta pulling back down.
    void  consumeAimPunch(float& pitchRad, float& yawRad);

    // Cosmetic: local space offset/rotation for the weapon (and the arms).
    Vec3  viewKickPos() const { return m_kickPos.value + m_sway.value; }
    Quat  viewKickRot() const;
    Vec3  swayOffset() const { return m_sway.value; }

    // ---- sockets -----------------------------------------------------------
    WeaponPose poseFromHand(const Vec3& handPos, const Quat& handRot) const;
    Vec3 muzzlePos() const { return m_muzzlePos; }
    Vec3 muzzleDir() const { return m_muzzleDir; }
    Vec3 leftHandTarget(const WeaponPose& pose) const;
    Vec3 sightPos(const WeaponPose& pose) const;

    // Free recoil energy of the last shot, in joules - the number rifle tables
    // print. ~5 J for a carbine, ~30 J for a magnum. Drives camera shake and
    // tells the animation how hard the shoulder was hit.
    float lastRecoilEnergy() const { return m_lastRecoilEnergy; }
    // >1 means the weapon handles heavier than its bare spec (attachments).
    float handling() const { return m_handling; }

    // How far away this shot can be heard, for AI. 0 while not firing.
    float lastShotLoudness() const { return m_lastLoudness; }
    float timeSinceShot() const { return m_sinceShot; }

    // 0 = clear, 1 = the muzzle is fully buried in geometry. The animation
    // module uses it to raise the barrel; past the spec threshold the weapon
    // refuses to fire and cannot be aimed.
    float obstruction() const { return m_obstruction; }
    bool  muzzleBlocked() const {
        return m_spec && m_obstruction >= m_spec->obstructionBlock;
    }

    // Barrel / chamber temperature, 0 cold .. 1 glowing. Cook-off and a jam
    // are read off this, not off the shot counter: a slow semi stays cool,
    // a mag dump does not.
    float heat() const { return m_heat; }
    bool  jammed() const { return m_jammed; }
    bool  cookedOff() const { return m_cooked; }   // true the frame a round cooked

private:
    void  enterState(WeaponState s, float duration);
    void  updateReload(float dt, WeaponSystem& sys);
    void  updateSprings(float dt, const ShooterState& sh);
    void  updateSpread(float dt, const ShooterState& sh);
    void  updateHeat(float dt, const ShooterState& sh, WeaponSystem& sys);
    void  fireOnce(const ShooterState& sh, WeaponSystem& sys, float subDt);
    void  applyRecoil(const ShooterState& sh);
    void  consumeRound();
    bool  wantsToFire() const;
    float fireInterval() const { return 60.0f / std::max(m_spec->rpm, 1.0f); }
    bool  magEmpty() const;

    const WeaponSpec* m_spec = nullptr;
    Attachments m_att;
    Rng   m_rng;
    int   m_owner = -1;

    // state machine
    WeaponState m_state = WeaponState::Holstered;
    float m_stateTimer = 0.0f, m_stateDuration = 0.0f;
    int   m_modeIndex = 0;

    // ammo
    int m_mag = 0, m_chamber = 0, m_reserve = 0;

    // fire control
    bool  m_trigger = false, m_triggerPrev = false;
    bool  m_triggerLatched = false;      // semi auto: needs a release first
    float m_shotTimer = 0.0f;            // <= 0 means the action is ready
    float m_triggerDelay = 0.0f;
    int   m_burstLeft = 0;
    int   m_shotsFired = 0;
    float m_sinceShot = 10.0f;
    float m_lastLoudness = 0.0f;
    bool  m_reloadQueued = false;

    // reload
    int   m_reloadPhase = 0;             // shell by shell: 0 start, 1 insert, 2 finish
    bool  m_reloadSwapped = false;
    bool  m_reloadCancel = false;

    // dispersion / recoil
    float m_spread = 0.0f, m_bloom = 0.0f;
    float m_punchPitch = 0.0f, m_punchYaw = 0.0f;       // current aim punch
    float m_punchPermPitch = 0.0f, m_punchPermYaw = 0.0f; // where it recovers to
    float m_pendingPitch = 0.0f, m_pendingYaw = 0.0f;   // not handed to the camera yet
    int   m_recoilIndex = 0;

    // cosmetic springs
    Spring3 m_kickPos, m_kickRot, m_sway;
    float   m_ads = 0.0f;
    float   m_time = 0.0f;
    float   m_handling = 1.0f;
    float   m_lastRecoilEnergy = 0.0f;

    // muzzle
    Vec3  m_muzzlePos, m_muzzleDir = Vec3(0, 0, 1);
    bool  m_muzzleExternal = false;
    float m_obstruction = 0.0f;

    float m_heat = 0.0f;
    float m_dexterity = 1.0f;
    bool  m_jammed = false;
    bool  m_cooked = false;          // one-shot: cook-off this frame
};

} // namespace pm
