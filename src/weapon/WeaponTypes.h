// =============================================================================
//  WeaponTypes.h - data model of the gunplay engine.
//
//  Everything here is plain data: a WeaponSpec fully describes how a gun feels
//  (fire control, ammo, ballistics, spread, recoil, sway, timings) and carries
//  no runtime state. Weapon (Weapon.h) is the state machine that drives a spec,
//  WeaponSystem (WeaponSystem.h) owns the bullets those shots produce.
//
//  Units are SI: metres, seconds, kilograms, radians, joules.
//  Coordinate conventions follow Math.h (left handed, +Y up, +Z forward).
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "../core/Math.h"

namespace pm {

// ---------------------------------------------------------------- RNG -------
// Deterministic per weapon stream: same seed + same inputs = same spray.
// Keeps recoil/spread reproducible for replays and for netcode reconciliation.
struct Rng {
    uint32_t s = 0x9E3779B9u;

    void seed(uint32_t v) { s = v ? v : 0x9E3779B9u; }
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float unit()  { return (float)(next() >> 8) * (1.0f / 16777216.0f); }  // [0,1)
    float range(float a, float b) { return a + (b - a) * unit(); }
    float symmetric() { return unit() * 2.0f - 1.0f; }                     // [-1,1)
};

// ------------------------------------------------------------ enums ---------
enum class WeaponClass { Pistol, SMG, Rifle, Shotgun, Sniper, MachineGun, Launcher };

enum class FireMode { Single, Burst, Auto };

enum class WeaponState { Holstered, Equipping, Ready, Reloading, Holstering };

// How a shot is resolved. Hitscan is instant (with a visual tracer), Bullet is
// a simulated projectile with drag/gravity/wind, Grenade also bounces + fuses.
enum class ProjectileKind { Hitscan, Bullet, Grenade };

enum class Surface : uint8_t {
    Default, Dirt, Sand, Grass, Wood, Stone, Concrete, Metal, ThinMetal,
    Glass, Water, Flesh, Foliage, Count
};

enum class HitZone : uint8_t { Body, Head, Neck, Arm, Hand, Leg, Foot, Count };

// ------------------------------------------------------------ specs ---------
struct AmmoSpec {
    std::string name = "9x19";
    ProjectileKind kind = ProjectileKind::Hitscan;

    float mass           = 0.008f;  // kg (bullet mass, drives kinetic energy)
    float caliber        = 0.009f;  // m  (used for the penetration area)
    float muzzleVelocity = 380.0f;  // m/s
    float gravityScale   = 1.0f;

    // ---- aerodynamics ----
    // formFactor scales the G1 reference drag curve: ~0.4 for a sleek boat tail
    // match bullet, ~1.0 for a round nose pistol slug. Leave it at 0 to fall
    // back to the crude constant below.
    float formFactor = 0.0f;
    float dragK      = 0.0009f;     // legacy 1/m: dv/dt = -dragK * |v-wind| * (v-wind)
    float spinDrift  = 0.0f;        // m of gyroscopic drift after 1 s, + = right twist
    float transonicYaw = 0.0f;      // rad/s of wobble while falling through Mach 1

    // ---- internal ballistics: these two produce the recoil ----
    float powderMass = 0.0004f;     // kg of propellant burnt per shot
    float gasFactor  = 1.7f;        // muzzle gas leaves this much faster than the bullet

    // Damage is defined at the muzzle and falls off with travelled distance.
    float damage        = 26.0f;
    float falloffStart  = 25.0f;    // m, full damage up to here
    float falloffEnd    = 80.0f;    // m, minDamageFrac from here on
    float minDamageFrac = 0.4f;
    float armorPierce   = 0.35f;    // 0..1, fraction of armour ignored
    float impulse       = 14.0f;    // N*s handed to ragdolls / physics props

    // Terminal ballistics.
    int   maxPenetrations = 2;      // solid surfaces a single round may cross
    float penetrationPower = 1.0f;  // scales the energy budget for penetration
    float ricochetChance   = 0.35f; // probability at a perfectly grazing angle

    // Shotguns: several projectiles per trigger pull.
    int   pellets      = 1;
    float pelletSpread = 0.0f;      // rad, cone half angle on top of the weapon spread

    // Launchers.
    float fuseTime      = 0.0f;     // s, > 0 means it detonates on its own
    float explodeRadius = 0.0f;     // m, > 0 means it detonates on impact
    float explodeDamage = 0.0f;
    float bounce        = 0.4f;     // grenade restitution
    float rollFriction  = 0.55f;

    // Presentation.
    float tracerSpeed  = 340.0f;    // m/s of the visual streak for hitscan shots
    float tracerLength = 6.0f;      // m
    int   tracerEvery  = 3;         // every Nth round leaves a tracer (0 = none)
    float maxRange     = 400.0f;    // hard cull distance
    float maxLifetime  = 6.0f;      // s
};

struct SpreadSpec {
    float base        = 0.0035f;    // rad, standing still, hip fire
    float adsMul      = 0.25f;
    float crouchMul   = 0.75f;
    float moveAdd     = 0.0016f;    // rad per m/s of horizontal speed
    float airAdd      = 0.030f;     // rad while airborne
    float sprintMul   = 2.2f;
    // Bloom: every shot opens the cone, it closes again while not firing.
    float perShot      = 0.0022f;
    float maxBloom     = 0.055f;
    float recover      = 0.10f;     // rad per second
    float recoverDelay = 0.07f;     // s of no firing before recovery starts
    float firstShotMul = 0.0f;      // multiplier for the first ADS shot (0 = pin point)
};

// Heat in the barrel and the chamber. Bloom is the cone opening from the
// last few shots; this is the metal itself, which is why a mag dump is still
// loose a second after the trigger is up and why a round left in a glowing
// chamber can go off on its own.
struct HeatSpec {
    float perShot    = 0.038f;  // 0..1 added by one round
    float cool       = 0.28f;   // 1/s toward cold while not firing
    float spreadAdd  = 0.00035f;// rad of extra cone at heat 1. Kept tiny so a
                                // short burst is still bloom, not a cooked barrel
    float cookoff    = 0.90f;   // heat where a chambered round can cook off
    float cookoffHz  = 0.70f;   // attempts per second at heat 1
    float jam        = 2.00f;   // heat that can seize the action. >1 = never
};

struct RecoilStep { float vertical = 0.0f, horizontal = 0.0f; };

struct RecoilSpec {
    // ---- physical recoil ----
    // With `physical` on, the vertical kick is derived from the cartridge, the
    // mass of the gun and the geometry below, so a heavier barrel or a lighter
    // load changes the climb by itself. vertMin/vertMax then only shape the
    // shot to shot variance, and the rest of the block still scales the result.
    bool  physical   = false;
    float boreHeight = 0.05f;      // m, bore axis above the shoulder pivot
    float holdMass   = 2.5f;       // kg of arms/shoulder turning with the gun
    float gyrRadius  = 0.28f;      // m, radius of gyration of that system
    float arrestTime = 0.020f;     // s the muzzle climbs before the grip stops it

    // Per shot kick applied to the aim (the camera consumes it, see Weapon::aimPunch).
    float vertMin = 0.006f, vertMax = 0.010f;      // rad
    float horzMin = -0.003f, horzMax = 0.003f;     // rad

    // Optional authored spray pattern, indexed by the shot counter of a burst.
    // Values are multipliers layered on top of the random kick above.
    std::vector<RecoilStep> pattern;
    float patternScale = 1.0f;

    // Recovery: the aim drifts back toward where it pointed before the burst.
    float recoverDelay = 0.12f;     // s after the last shot
    float recoverSpeed = 9.0f;      // exponential lambda
    float recoverFrac  = 0.85f;     // 1 = fully returns, 0 = fully permanent

    float adsMul    = 0.70f;
    float crouchMul = 0.85f;
    float airMul    = 1.60f;

    // Viewmodel kick (springs, purely cosmetic - drives the arms/weapon pose).
    float kickBack  = 0.035f;       // m
    float kickUp    = 0.012f;       // m
    float kickPitch = 0.070f;       // rad
    float kickYaw   = 0.020f;       // rad
    float kickRoll  = 0.030f;       // rad
    float kickFreq  = 7.0f;         // Hz of the critically damped spring
};

struct SwaySpec {
    float lookScale  = 0.020f;      // m of lag per rad/s of view rotation
    float moveScale  = 0.016f;      // m of lag per m/s of movement
    float maxOffset  = 0.09f;       // m
    float freq       = 3.2f;        // Hz
    float breathAmp  = 0.0035f;     // m
    float breathFreq = 0.35f;       // Hz
    float adsMul     = 0.30f;
};

struct ReloadSpec {
    bool  shellByShell = false;     // pump/lever guns: interruptible, one at a time
    float tactical     = 2.1f;      // s, magazine kept (a round is chambered)
    float empty        = 2.8f;      // s, bolt release needed
    float ammoSwapAt   = 0.62f;     // 0..1 of the duration where ammo actually moves
    float start        = 0.5f;      // shell by shell: time before the first shell
    float insert       = 0.45f;     // shell by shell: per shell
    float finish       = 0.55f;     // shell by shell: pump / close the action
};

// Attachment effects are folded into one multiplier block so the runtime never
// has to know what a "suppressor" is - the game fills this in.
struct Attachments {
    float massAdd     = 0.0f;       // kg: a heavier gun kicks less and aims slower
    float gasMul      = 1.0f;       // muzzle device: a brake or can tames the gas
    float spreadMul   = 1.0f;
    float recoilMul   = 1.0f;
    float adsTimeMul  = 1.0f;
    float swayMul     = 1.0f;
    float velocityMul = 1.0f;
    float loudness    = 1.0f;       // 0.25 suppressed, 1 bare muzzle
    float zoom        = 1.0f;       // optic magnification, 1 = iron sights
    bool  suppressed  = false;
};

struct WeaponSpec {
    std::string name = "weapon";
    WeaponClass cls  = WeaponClass::Rifle;
    AmmoSpec    ammo;

    // ---- fire control ----
    FireMode modes[3] = { FireMode::Single, FireMode::Single, FireMode::Single };
    int      modeCount   = 1;
    int      burstCount  = 3;
    float    burstRefire = 0.22f;   // s of forced pause after a burst
    float    rpm         = 600.0f;
    float    triggerDelay= 0.0f;    // s between pulling the trigger and ignition
    float    cycleTime   = 0.0f;    // s of forced pump/bolt action after a shot

    // ---- ammo ----
    int  magSize      = 30;
    bool chamberRound = true;       // supports the classic "mag + 1"
    int  startReserve = 120;
    int  reserveMax   = 300;
    bool autoReload   = true;       // reload by itself when the trigger hits empty

    ReloadSpec reload;
    float equipTime   = 0.55f;
    float holsterTime = 0.35f;
    float adsTime     = 0.22f;

    SpreadSpec spread;
    RecoilSpec recoil;
    SwaySpec   sway;
    HeatSpec   heat;

    // ---- sockets, in weapon local space (+Z is the bore axis) ----
    Vec3 muzzleOffset   = Vec3(0.0f, 0.02f, 0.52f);
    Vec3 ejectOffset    = Vec3(0.04f, 0.02f, 0.12f);
    Vec3 leftGripOffset = Vec3(0.0f, -0.04f, 0.26f);   // IK target for the support hand
    Vec3 sightOffset    = Vec3(0.0f, 0.075f, 0.20f);   // aligned with the eye in ADS
    Vec3 gripOffset     = Vec3(0.0f, -0.02f, 0.0f);    // where the right hand holds it

    // ---- muzzle collision ----
    // Stops the barrel from poking through the wall the shooter leans on: the
    // gun is pushed aside and, past `obstructionBlock`, the trigger goes dead.
    bool  muzzleCollision  = true;
    float barrelLength     = 0.0f;      // m from the chest, 0 = use muzzleOffset.z
    float obstructionBlock = 0.60f;     // 0..1 of the barrel buried in geometry

    float weightKg = 3.4f;
    float loudness = 1.0f;          // metres the shot carries, scaled by AI hearing
};

// ---------------------------------------------------- shooter interface -----
// Filled in by the character controller every frame. The weapon never reads the
// character directly - this struct is the whole contract between the modules.
struct ShooterState {
    int   entity = -1;               // owner id, excluded from traces
    Vec3  eyePos = Vec3(0, 1.65f, 0);
    Vec3  aimDir = Vec3(0, 0, 1);    // normalised, already includes the recoil punch
    Vec3  aimUp  = Vec3(0, 1, 0);
    Vec3  velocity;                  // world velocity of the shooter
    float lookRate = 0.0f;           // rad/s of view rotation, drives sway
    bool  crouched  = false;
    bool  airborne  = false;
    bool  sprinting = false;
    bool  wantsAds  = false;
};

// Where the weapon body ends up in the world once the character's hand is known.
struct WeaponPose {
    Vec3 pos;
    Quat rot = Quat::identity();
};

// --------------------------------------------------------- presets ----------
// Hand tuned specs; keep the returned spec alive (Weapon stores a pointer).
WeaponSpec makePistol();
WeaponSpec makeSMG();
WeaponSpec makeAssaultRifle();
WeaponSpec makeShotgun();
WeaponSpec makeSniperRifle();
WeaponSpec makeGrenadeLauncher();

const char* weaponClassName(WeaponClass c);
const char* fireModeName(FireMode m);
const char* surfaceName(Surface s);

} // namespace pm
