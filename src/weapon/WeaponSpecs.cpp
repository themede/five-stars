// =============================================================================
//  WeaponSpecs.cpp - hand tuned presets.
//
//  Numbers are meant to be readable and physical: a 5.56 leaves the barrel at
//  920 m/s with 4 grams of lead, a 12 gauge throws nine pellets at 400 m/s.
//  Feel is then dialled in with spread/recoil, not by faking the ballistics.
// =============================================================================
#include "WeaponTypes.h"

namespace pm {

const char* weaponClassName(WeaponClass c) {
    switch (c) {
        case WeaponClass::Pistol:     return "pistol";
        case WeaponClass::SMG:        return "smg";
        case WeaponClass::Rifle:      return "rifle";
        case WeaponClass::Shotgun:    return "shotgun";
        case WeaponClass::Sniper:     return "sniper";
        case WeaponClass::MachineGun: return "machinegun";
        case WeaponClass::Launcher:   return "launcher";
    }
    return "weapon";
}

const char* fireModeName(FireMode m) {
    switch (m) {
        case FireMode::Single: return "single";
        case FireMode::Burst:  return "burst";
        case FireMode::Auto:   return "auto";
    }
    return "?";
}

// ------------------------------------------------------------- pistol -------
WeaponSpec makePistol() {
    WeaponSpec w;
    w.name = "M9";
    w.cls  = WeaponClass::Pistol;

    w.ammo.name = "9x19";
    w.ammo.kind = ProjectileKind::Hitscan;
    w.ammo.mass = 0.0080f;
    w.ammo.caliber = 0.0090f;
    w.ammo.muzzleVelocity = 380.0f;
    w.ammo.formFactor = 0.95f;          // round nose, draggy
    w.ammo.powderMass = 0.00040f;
    w.ammo.gasFactor = 1.6f;
    w.ammo.damage = 26.0f;
    w.ammo.falloffStart = 18.0f;
    w.ammo.falloffEnd = 60.0f;
    w.ammo.minDamageFrac = 0.45f;
    w.ammo.armorPierce = 0.20f;
    w.ammo.maxPenetrations = 1;
    w.ammo.penetrationPower = 0.9f;
    w.ammo.impulse = 11.0f;
    w.ammo.tracerEvery = 0;
    w.ammo.maxRange = 200.0f;

    w.modes[0] = FireMode::Single;
    w.modeCount = 1;
    w.rpm = 450.0f;
    w.magSize = 15;
    w.startReserve = 60;
    w.reserveMax = 120;

    w.reload.tactical = 1.55f;
    w.reload.empty = 2.20f;
    w.equipTime = 0.40f;
    w.holsterTime = 0.28f;
    w.adsTime = 0.18f;

    w.spread.base = 0.0060f;
    w.spread.adsMul = 0.22f;
    w.spread.perShot = 0.0040f;
    w.spread.maxBloom = 0.045f;
    w.spread.recover = 0.14f;

    w.recoil.physical = true;
    w.recoil.boreHeight = 0.030f;       // low bore axis, but tiny inertia
    w.recoil.holdMass = 1.5f;           // two hands, no shoulder
    w.recoil.gyrRadius = 0.20f;
    w.recoil.vertMin = 0.0075f; w.recoil.vertMax = 0.0125f;
    w.recoil.horzMin = -0.0035f; w.recoil.horzMax = 0.0035f;
    w.recoil.recoverFrac = 0.92f;
    w.recoil.recoverSpeed = 11.0f;
    w.recoil.kickBack = 0.030f; w.recoil.kickUp = 0.012f;
    w.recoil.kickPitch = 0.085f;

    w.sway.lookScale = 0.014f;
    w.muzzleOffset = Vec3(0.0f, 0.02f, 0.20f);
    w.leftGripOffset = Vec3(-0.03f, -0.03f, 0.05f);
    w.weightKg = 0.95f;
    w.loudness = 55.0f;
    return w;
}

// ---------------------------------------------------------------- smg -------
WeaponSpec makeSMG() {
    WeaponSpec w = makePistol();
    w.name = "MP5";
    w.cls  = WeaponClass::SMG;

    w.ammo.damage = 24.0f;
    w.ammo.muzzleVelocity = 400.0f;
    w.ammo.falloffStart = 22.0f;
    w.ammo.falloffEnd = 70.0f;
    w.ammo.tracerEvery = 5;

    w.modes[0] = FireMode::Auto;
    w.modes[1] = FireMode::Burst;
    w.modes[2] = FireMode::Single;
    w.modeCount = 3;
    w.burstCount = 3;
    w.rpm = 800.0f;
    w.magSize = 30;
    w.startReserve = 120;
    w.reserveMax = 240;

    w.reload.tactical = 2.0f;
    w.reload.empty = 2.7f;
    w.equipTime = 0.50f;
    w.adsTime = 0.20f;

    w.spread.base = 0.0045f;
    w.spread.adsMul = 0.30f;
    w.spread.perShot = 0.0022f;
    w.spread.maxBloom = 0.050f;
    w.spread.recover = 0.11f;

    w.recoil.boreHeight = 0.040f;
    w.recoil.holdMass = 2.0f;           // shouldered now
    w.recoil.gyrRadius = 0.217f;
    w.recoil.vertMin = 0.0045f; w.recoil.vertMax = 0.0075f;
    w.recoil.horzMin = -0.0028f; w.recoil.horzMax = 0.0028f;
    w.recoil.recoverFrac = 0.88f;
    w.recoil.kickFreq = 9.0f;

    w.muzzleOffset = Vec3(0.0f, 0.02f, 0.38f);
    w.leftGripOffset = Vec3(0.0f, -0.05f, 0.22f);
    w.weightKg = 2.9f;
    w.loudness = 70.0f;
    return w;
}

// ------------------------------------------------------- assault rifle ------
WeaponSpec makeAssaultRifle() {
    WeaponSpec w;
    w.name = "AR-15";
    w.cls  = WeaponClass::Rifle;

    w.ammo.name = "5.56x45";
    w.ammo.kind = ProjectileKind::Hitscan;
    w.ammo.mass = 0.0040f;
    w.ammo.caliber = 0.0057f;
    w.ammo.muzzleVelocity = 920.0f;
    w.ammo.formFactor = 0.55f;          // modern spitzer
    w.ammo.spinDrift = 0.040f;
    w.ammo.powderMass = 0.00170f;
    w.ammo.gasFactor = 1.7f;
    w.ammo.damage = 33.0f;
    w.ammo.falloffStart = 55.0f;
    w.ammo.falloffEnd = 150.0f;
    w.ammo.minDamageFrac = 0.55f;
    w.ammo.armorPierce = 0.45f;
    w.ammo.maxPenetrations = 3;
    w.ammo.penetrationPower = 1.15f;
    w.ammo.ricochetChance = 0.30f;
    w.ammo.impulse = 18.0f;
    w.ammo.tracerEvery = 4;
    w.ammo.maxRange = 500.0f;

    w.modes[0] = FireMode::Auto;
    w.modes[1] = FireMode::Burst;
    w.modes[2] = FireMode::Single;
    w.modeCount = 3;
    w.burstCount = 3;
    w.rpm = 700.0f;
    w.magSize = 30;
    w.startReserve = 150;
    w.reserveMax = 300;

    w.reload.tactical = 2.15f;
    w.reload.empty = 2.95f;
    w.equipTime = 0.60f;
    w.holsterTime = 0.40f;
    w.adsTime = 0.24f;

    w.spread.base = 0.0038f;
    w.spread.adsMul = 0.20f;
    w.spread.moveAdd = 0.0018f;
    w.spread.perShot = 0.0020f;
    w.spread.maxBloom = 0.048f;
    w.spread.recover = 0.10f;
    w.spread.firstShotMul = 0.0f;

    w.recoil.physical = true;
    w.recoil.boreHeight = 0.050f;       // straight stock, that is why it is flat
    w.recoil.holdMass = 2.5f;
    w.recoil.gyrRadius = 0.28f;
    w.recoil.vertMin = 0.0055f; w.recoil.vertMax = 0.0085f;
    w.recoil.horzMin = -0.0022f; w.recoil.horzMax = 0.0022f;
    w.recoil.recoverFrac = 0.82f;
    w.recoil.recoverSpeed = 8.0f;
    w.recoil.adsMul = 0.72f;
    w.recoil.kickBack = 0.040f;
    w.recoil.kickPitch = 0.075f;
    w.recoil.kickFreq = 8.0f;

    // Classic spray: a hard climb for the first rounds, then a lazy S drift.
    // vertical is a multiplier of the random kick, horizontal is radians.
    w.recoil.pattern = {
        { 1.60f,  0.0000f }, { 1.45f,  0.0006f }, { 1.30f,  0.0012f },
        { 1.15f,  0.0016f }, { 1.05f,  0.0014f }, { 0.95f,  0.0004f },
        { 0.85f, -0.0010f }, { 0.80f, -0.0018f }, { 0.75f, -0.0020f },
        { 0.70f, -0.0014f }, { 0.68f, -0.0002f }, { 0.66f,  0.0010f },
        { 0.64f,  0.0018f }, { 0.62f,  0.0016f }, { 0.60f,  0.0008f },
    };
    w.recoil.patternScale = 1.0f;

    w.muzzleOffset = Vec3(0.0f, 0.03f, 0.52f);
    w.leftGripOffset = Vec3(0.0f, -0.05f, 0.30f);
    w.sightOffset = Vec3(0.0f, 0.075f, 0.24f);
    w.weightKg = 3.4f;
    w.loudness = 110.0f;
    return w;
}

// ------------------------------------------------------------ shotgun -------
WeaponSpec makeShotgun() {
    WeaponSpec w;
    w.name = "M870";
    w.cls  = WeaponClass::Shotgun;

    w.ammo.name = "12ga buck";
    w.ammo.kind = ProjectileKind::Hitscan;
    w.ammo.mass = 0.0035f;              // one pellet
    w.ammo.caliber = 0.0084f;
    w.ammo.muzzleVelocity = 400.0f;
    w.ammo.formFactor = 1.10f;          // a sphere, it sheds speed fast
    w.ammo.powderMass = 0.00180f;
    w.ammo.gasFactor = 1.6f;
    w.ammo.damage = 14.0f;              // per pellet, nine of them
    w.ammo.falloffStart = 8.0f;
    w.ammo.falloffEnd = 32.0f;
    w.ammo.minDamageFrac = 0.20f;
    w.ammo.armorPierce = 0.10f;
    w.ammo.maxPenetrations = 1;
    w.ammo.penetrationPower = 0.6f;
    w.ammo.pellets = 9;
    w.ammo.pelletSpread = 0.030f;
    w.ammo.impulse = 9.0f;
    w.ammo.tracerEvery = 0;
    w.ammo.maxRange = 120.0f;

    w.modes[0] = FireMode::Single;
    w.modeCount = 1;
    w.rpm = 90.0f;
    w.cycleTime = 0.35f;                // pumping the action
    w.magSize = 7;
    w.chamberRound = true;
    w.startReserve = 40;
    w.reserveMax = 80;
    w.autoReload = false;

    w.reload.shellByShell = true;
    w.reload.start = 0.45f;
    w.reload.insert = 0.42f;
    w.reload.finish = 0.50f;

    w.equipTime = 0.65f;
    w.adsTime = 0.26f;

    w.spread.base = 0.0090f;
    w.spread.adsMul = 0.55f;
    w.spread.perShot = 0.0060f;
    w.spread.maxBloom = 0.040f;
    w.spread.recover = 0.16f;

    w.recoil.physical = true;           // nine pellets of payload: it shows
    w.recoil.boreHeight = 0.055f;
    w.recoil.holdMass = 2.5f;
    w.recoil.gyrRadius = 0.223f;
    w.recoil.vertMin = 0.020f; w.recoil.vertMax = 0.030f;
    w.recoil.horzMin = -0.007f; w.recoil.horzMax = 0.007f;
    w.recoil.recoverFrac = 0.90f;
    w.recoil.recoverSpeed = 6.0f;
    w.recoil.kickBack = 0.090f;
    w.recoil.kickUp = 0.030f;
    w.recoil.kickPitch = 0.170f;
    w.recoil.kickFreq = 5.5f;

    w.muzzleOffset = Vec3(0.0f, 0.02f, 0.56f);
    w.weightKg = 3.6f;
    w.loudness = 130.0f;
    return w;
}

// ------------------------------------------------------- sniper rifle -------
WeaponSpec makeSniperRifle() {
    WeaponSpec w;
    w.name = "AWM";
    w.cls  = WeaponClass::Sniper;

    // Simulated round: drop, drag and wind all matter at these ranges.
    w.ammo.name = ".338 LM";
    w.ammo.kind = ProjectileKind::Bullet;
    w.ammo.mass = 0.0163f;
    w.ammo.caliber = 0.0086f;
    w.ammo.muzzleVelocity = 900.0f;
    w.ammo.formFactor = 0.42f;          // long boat tail match bullet
    w.ammo.spinDrift = 0.100f;          // ~10 cm right after a second of flight
    w.ammo.transonicYaw = 0.020f;       // it gets shaky falling back below Mach 1
    w.ammo.powderMass = 0.00450f;
    w.ammo.gasFactor = 1.75f;
    w.ammo.gravityScale = 1.0f;
    w.ammo.damage = 115.0f;
    w.ammo.falloffStart = 300.0f;       // simulation already handles the physics
    w.ammo.falloffEnd = 900.0f;
    w.ammo.minDamageFrac = 0.75f;
    w.ammo.armorPierce = 0.70f;
    w.ammo.maxPenetrations = 4;
    w.ammo.penetrationPower = 1.6f;
    w.ammo.ricochetChance = 0.20f;
    w.ammo.impulse = 42.0f;
    w.ammo.tracerEvery = 0;
    w.ammo.maxRange = 1500.0f;
    w.ammo.maxLifetime = 4.0f;

    w.modes[0] = FireMode::Single;
    w.modeCount = 1;
    w.rpm = 50.0f;
    w.cycleTime = 0.95f;                // working the bolt
    w.magSize = 5;
    w.startReserve = 30;
    w.reserveMax = 60;

    w.reload.tactical = 2.6f;
    w.reload.empty = 3.4f;
    w.equipTime = 0.80f;
    w.holsterTime = 0.50f;
    w.adsTime = 0.34f;

    w.spread.base = 0.020f;             // brutal from the hip
    w.spread.adsMul = 0.010f;
    w.spread.moveAdd = 0.0040f;
    w.spread.perShot = 0.010f;
    w.spread.maxBloom = 0.060f;
    w.spread.recover = 0.09f;
    w.spread.firstShotMul = 0.0f;

    w.recoil.physical = true;
    w.recoil.boreHeight = 0.070f;       // tall scope, long lever
    w.recoil.holdMass = 2.5f;
    w.recoil.gyrRadius = 0.216f;
    w.recoil.vertMin = 0.030f; w.recoil.vertMax = 0.042f;
    w.recoil.horzMin = -0.006f; w.recoil.horzMax = 0.006f;
    w.recoil.recoverFrac = 0.95f;
    w.recoil.recoverSpeed = 5.0f;
    w.recoil.kickBack = 0.110f;
    w.recoil.kickUp = 0.035f;
    w.recoil.kickPitch = 0.200f;
    w.recoil.kickFreq = 5.0f;

    w.sway.lookScale = 0.030f;
    w.sway.breathAmp = 0.0060f;
    w.sway.adsMul = 0.45f;              // the scope shows every heartbeat

    w.muzzleOffset = Vec3(0.0f, 0.03f, 0.70f);
    w.leftGripOffset = Vec3(0.0f, -0.06f, 0.34f);
    w.weightKg = 6.5f;
    w.loudness = 160.0f;
    return w;
}

// --------------------------------------------------- grenade launcher -------
WeaponSpec makeGrenadeLauncher() {
    WeaponSpec w;
    w.name = "M79";
    w.cls  = WeaponClass::Launcher;

    w.ammo.name = "40mm HE";
    w.ammo.kind = ProjectileKind::Grenade;
    w.ammo.mass = 0.230f;
    w.ammo.caliber = 0.040f;
    w.ammo.muzzleVelocity = 76.0f;
    w.ammo.formFactor = 1.20f;          // a blunt fat grenade
    w.ammo.powderMass = 0.02000f;
    w.ammo.gasFactor = 1.5f;
    w.ammo.damage = 20.0f;              // the direct hit, the blast does the rest
    w.ammo.explodeRadius = 6.0f;
    w.ammo.explodeDamage = 130.0f;
    w.ammo.fuseTime = 0.0f;             // detonates on contact
    w.ammo.bounce = 0.25f;
    w.ammo.impulse = 120.0f;
    w.ammo.maxRange = 400.0f;
    w.ammo.maxLifetime = 12.0f;
    w.ammo.tracerEvery = 1;

    w.modes[0] = FireMode::Single;
    w.modeCount = 1;
    w.rpm = 30.0f;
    w.magSize = 1;
    w.chamberRound = false;
    w.startReserve = 8;
    w.reserveMax = 16;

    w.reload.tactical = 2.8f;
    w.reload.empty = 2.8f;
    w.equipTime = 0.70f;
    w.adsTime = 0.30f;

    w.spread.base = 0.0060f;
    w.spread.adsMul = 0.35f;
    w.spread.perShot = 0.0f;

    w.recoil.physical = true;
    w.recoil.boreHeight = 0.060f;
    w.recoil.holdMass = 2.5f;
    w.recoil.gyrRadius = 0.236f;
    w.recoil.vertMin = 0.035f; w.recoil.vertMax = 0.045f;
    w.recoil.recoverFrac = 0.95f;
    w.recoil.kickBack = 0.120f;
    w.recoil.kickPitch = 0.220f;
    w.recoil.kickFreq = 4.5f;

    w.muzzleOffset = Vec3(0.0f, 0.02f, 0.44f);
    w.weightKg = 2.9f;
    w.loudness = 140.0f;
    return w;
}

} // namespace pm
