// =============================================================================
//  weapon_smoke.cpp - console harness for the weapon module.
//
//  Builds without D3D or a window: it drives Weapon + WeaponSystem against the
//  analytic TestWorld and prints what happens. Useful for tuning specs and as a
//  regression check.
//
//  cl /std:c++17 /EHsc /I src tests\weapon_smoke.cpp src\weapon\*.cpp
// =============================================================================
#include <cstdio>
#include "../src/weapon/Weapon.h"
#include "../src/weapon/WeaponSystem.h"

using namespace pm;

static int   g_checks = 0, g_failed = 0;
static void check(bool ok, const char* what) {
    ++g_checks;
    if (!ok) { ++g_failed; std::printf("  FAIL: %s\n", what); }
}

// First queued event of a type, or null.
static const WeaponEvent* firstEvent(const WeaponSystem& sys, WeaponEventType type) {
    for (const WeaponEvent& e : sys.events()) if (e.type == type) return &e;
    return nullptr;
}

static ShooterState makeShooter(const Vec3& eye, const Vec3& aim) {
    ShooterState s;
    s.entity = 0;
    s.eyePos = eye;
    s.aimDir = normalize(aim);
    s.aimUp  = Vec3(0, 1, 0);
    return s;
}

// Fires exactly one round from a fresh weapon and returns the aim climb it
// produced, in radians. Same seed every time, so configurations compare fairly.
static float singleShotClimb(const WeaponSpec& spec, WeaponSystem& sys, const Attachments* att);

// Counts the events of one type currently queued (the caller clears the queue).
static int drain(WeaponSystem& sys, WeaponEventType type, float* sumValue = nullptr) {
    int n = 0;
    for (const WeaponEvent& e : sys.events())
        if (e.type == type) { ++n; if (sumValue) *sumValue += e.value; }
    return n;
}

static float singleShotClimb(const WeaponSpec& spec, WeaponSystem& sys, const Attachments* att) {
    const float dt = 1.0f / 120.0f;
    Weapon w;
    w.init(&spec, 0, 1234u);
    if (att) w.setAttachments(*att);
    w.equip();

    ShooterState sh = makeShooter(Vec3(0, 1.65f, -5.0f), Vec3(0, 0, 1));
    for (int i = 0; i < 200; ++i) w.update(dt, sh, sys);   // equip, then settle

    float pitch = 0, yaw = 0;
    w.consumeAimPunch(pitch, yaw);                         // discard the idle drift
    w.setTrigger(true);
    w.update(dt, sh, sys);
    w.setTrigger(false);
    w.consumeAimPunch(pitch, yaw);
    return pitch;
}

int main() {
    TestWorld world;
    world.groundSurface = Surface::Dirt;
    world.addBox(Vec3(0, 1.0f, 20.0f), Vec3(2.0f, 1.0f, 0.05f), Surface::Wood);       // 10 cm plank
    world.addBox(Vec3(0, 1.0f, 30.0f), Vec3(2.0f, 1.0f, 0.005f), Surface::ThinMetal); // 1 cm sheet
    world.addBox(Vec3(6, 1.5f, 30.0f), Vec3(2.0f, 1.5f, 0.15f), Surface::Concrete);   // 30 cm wall
    world.addCharacter(Vec3(0, 0, 50.0f), 7);

    WeaponSystem sys;
    sys.init(&world, 99u);

    const WeaponSpec pistol  = makePistol();
    const WeaponSpec rifle   = makeAssaultRifle();
    const WeaponSpec shotgun = makeShotgun();
    const WeaponSpec sniper  = makeSniperRifle();
    const WeaponSpec launch  = makeGrenadeLauncher();

    const float dt = 1.0f / 120.0f;

    // ---------------------------------------------------------- fire rate ---
    {
        Weapon w;
        w.init(&rifle, 0, 1u);
        w.equip();
        ShooterState sh = makeShooter(Vec3(0, 1.65f, 0), Vec3(0, 0, 1));

        for (int i = 0; i < 120; ++i) w.update(dt, sh, sys);   // equip time
        check(w.isReady(), "rifle becomes ready after equipping");
        sys.clearEvents();

        w.setTrigger(true);
        int frames = (int)(1.0f / dt);
        for (int i = 0; i < frames; ++i) { w.update(dt, sh, sys); sys.update(dt); }
        int shots = drain(sys, WeaponEventType::Fire);
        std::printf("rifle: %d rounds in 1.0 s (rpm %.0f -> expected ~%.0f)\n",
                    shots, rifle.rpm, rifle.rpm / 60.0f);
        check(shots >= 10 && shots <= 12, "700 rpm gives ~11.7 rounds per second");
        check(w.spreadAngle() > rifle.spread.base, "bloom opened the cone while firing");
        w.setTrigger(false);
        sys.clearEvents();

        // The spray must climb: recoil punch is handed to the camera as deltas.
        float pitch = 0, yaw = 0, total = 0;
        w.setTrigger(true);
        for (int i = 0; i < 60; ++i) {
            w.update(dt, sh, sys);
            w.consumeAimPunch(pitch, yaw);
            total += pitch;
        }
        w.setTrigger(false);
        std::printf("rifle: aim climbed %.2f deg over half a second\n", total * RAD2DEG);
        check(total > 0.0f, "sustained fire pushes the aim up");

        // ... and settle back most of the way once the trigger is released.
        float back = 0;
        for (int i = 0; i < 240; ++i) {
            w.update(dt, sh, sys);
            w.consumeAimPunch(pitch, yaw);
            back += pitch;
        }
        std::printf("rifle: recovered %.2f deg of it\n", -back * RAD2DEG);
        check(back < 0.0f && -back < total, "recoil recovers, but not all of it");
        check(w.spreadAngle() <= rifle.spread.base * 1.05f, "bloom closed again");
        sys.clearEvents();

        // ------------------------------------------------------ fire modes --
        w.setFireMode(FireMode::Burst);
        w.setTrigger(true);
        for (int i = 0; i < 40; ++i) { w.update(dt, sh, sys); }
        w.setTrigger(false);
        for (int i = 0; i < 40; ++i) { w.update(dt, sh, sys); }
        int burst = drain(sys, WeaponEventType::Fire);
        std::printf("rifle: burst fired %d rounds\n", burst);
        check(burst == rifle.burstCount, "burst mode fires exactly burstCount rounds");
        sys.clearEvents();

        w.setFireMode(FireMode::Single);
        w.setTrigger(true);
        for (int i = 0; i < 120; ++i) w.update(dt, sh, sys);   // held down for a second
        w.setTrigger(false);
        check(drain(sys, WeaponEventType::Fire) == 1, "semi auto needs the trigger released");
        sys.clearEvents();

        // ---------------------------------------------------------- reload --
        w.setFireMode(FireMode::Auto);
        int before = w.roundsReady();
        w.setTrigger(true);
        for (int i = 0; i < 600 && w.roundsReady() > 0; ++i) { w.update(dt, sh, sys); sys.update(dt); }
        w.setTrigger(false);
        check(before > w.roundsReady(), "firing consumes ammo");
        sys.clearEvents();

        w.requestReload();
        for (int i = 0; i < 600; ++i) w.update(dt, sh, sys);
        std::printf("rifle: after reload mag=%d chamber=%d reserve=%d\n",
                    w.ammoInMag(), w.chambered(), w.reserve());
        check(w.ammoInMag() == rifle.magSize, "magazine is full again");
        check(w.chambered() == 1, "a round was chambered by the empty reload");
        {
            const float warm = w.reloadDuration();
            w.setDexterity(0.0f);
            check(w.reloadDuration() > warm * 1.7f, "cold fingers stretch the reload");
            w.setDexterity(1.0f);
            check(w.reloadDuration() <= warm + 1.0e-4f, "warm hands restore the spec time");
        }
        sys.clearEvents();
    }

    // ------------------------------------------------- hit, zones, damage ---
    {
        Weapon w;
        w.init(&rifle, 0, 7u);
        w.equip();
        ShooterState sh = makeShooter(Vec3(0, 1.65f, 0), Vec3(0, 0, 1));
        for (int i = 0; i < 120; ++i) w.update(dt, sh, sys);
        sys.clearEvents();

        // Aim at the head of the target 50 m away (capsule top at ~1.8 m).
        sh = makeShooter(Vec3(0, 1.65f, 0), Vec3(0, 1.62f - 1.65f, 50.0f));
        sh.wantsAds = true;
        for (int i = 0; i < 60; ++i) w.update(dt, sh, sys);    // settle into ADS
        sys.clearEvents();

        w.setTrigger(true);
        w.update(dt, sh, sys);
        w.setTrigger(false);
        sys.update(dt);

        float damage = 0.0f;
        int hits = drain(sys, WeaponEventType::Damage, &damage);
        int pens = drain(sys, WeaponEventType::Penetrate);
        const WeaponEvent* dmg = firstEvent(sys, WeaponEventType::Damage);
        std::printf("rifle: %d hits for %.1f damage through %d surfaces, impulse %.1f Ns\n",
                    hits, damage, pens, dmg ? dmg->impulse : 0.0f);
        check(hits >= 1, "the aimed shot hit the target");
        check(pens >= 2, "the round punched through the plank and the wall on the way");
        check(damage > rifle.ammo.damage, "head hits multiply the damage");
        check(dmg && dmg->impulse > 0.0f, "hits carry an impulse for the ragdoll");
        sys.clearEvents();
    }

    // ------------------------------------------------------ shotgun spread --
    {
        Weapon w;
        w.init(&shotgun, 0, 3u);
        w.equip();
        // Angled down so every pellet finds the ground inside its range.
        ShooterState sh = makeShooter(Vec3(0, 1.65f, 0), Vec3(0, -0.12f, 1));
        for (int i = 0; i < 200; ++i) w.update(dt, sh, sys);
        sys.clearEvents();

        w.setTrigger(true);
        w.update(dt, sh, sys);
        w.setTrigger(false);
        sys.update(dt);
        int impacts = drain(sys, WeaponEventType::Impact);
        std::printf("shotgun: one trigger pull produced %d impacts\n", impacts);
        check(impacts >= shotgun.ammo.pellets, "every pellet is resolved");
        sys.clearEvents();

        // Shell by shell reload, one event per shell.
        w.requestReload();
        for (int i = 0; i < 1800; ++i) w.update(dt, sh, sys);
        int inserts = drain(sys, WeaponEventType::ReloadInsert);
        std::printf("shotgun: reloaded %d shells one at a time\n", inserts);
        check(inserts >= 1, "shell by shell reload inserts rounds individually");
        sys.clearEvents();
    }

    // -------------------------------------------------- bullet drop & wind --
    {
        TestWorld openField;
        openField.groundY = -1000.0f;              // nothing to hit: measure flight
        WeaponSystem flight;
        flight.init(&openField, 5u);

        ShotRequest req;
        req.ammo = &sniper.ammo;
        req.aimOrigin = Vec3(0, 2.0f, 0);
        req.aimDir = Vec3(0, 0, 1);
        req.muzzlePos = Vec3(0, 2.0f, 0);
        req.owner = 0;
        flight.fireShot(req);

        for (int i = 0; i < 120; ++i) flight.update(1.0f / 120.0f);   // 1 second
        const Projectile& p = flight.projectiles()[0];
        float drop = 2.0f - p.pos.y;
        std::printf("sniper: after 1 s x=%.2f y-drop=%.2f z=%.1f speed=%.0f m/s\n",
                    p.pos.x, drop, p.pos.z, length(p.vel));
        check(drop > 3.0f && drop < 7.0f, "a second of flight drops about 5 m");
        check(p.pos.z > 600.0f && p.pos.z < 900.0f, "drag bled off some velocity");

        // Same shot in a crosswind: it must drift downwind.
        WeaponSystem windy;
        windy.init(&openField, 5u);
        windy.setWind(Vec3(12.0f, 0, 0));          // straight from the weather module
        windy.fireShot(req);
        for (int i = 0; i < 120; ++i) windy.update(1.0f / 120.0f);
        const Projectile& q = windy.projectiles()[0];
        std::printf("sniper: 12 m/s crosswind pushed it %.2f m sideways\n", q.pos.x);
        check(q.pos.x > 0.5f, "wind drifts the round downrange");
    }

    // ----------------------------------------------------- air & transonic --
    {
        check(dragCoefficientG1(0.80f) < dragCoefficientG1(1.05f),
              "drag spikes when the round goes through Mach 1");
        check(dragCoefficientG1(3.00f) < dragCoefficientG1(1.20f),
              "and eases off again well above it");

        TestWorld openField;
        openField.groundY = -1000.0f;

        ShotRequest req;
        req.ammo = &sniper.ammo;
        req.aimOrigin = req.muzzlePos = Vec3(0, 2.0f, 0);
        req.aimDir = Vec3(0, 0, 1);
        req.owner = 0;

        // Freezing sea level against a hot mountain afternoon.
        WeaponSystem cold, thin;
        cold.init(&openField, 5u);
        thin.init(&openField, 5u);
        Atmosphere winter; winter.temperatureC = -20.0f; winter.pressurePa = 103000.0f;
        cold.setAtmosphere(winter);
        thin.setAtmosphere(Atmosphere::atAltitude(3000.0f, 30.0f));
        cold.fireShot(req);
        thin.fireShot(req);
        for (int i = 0; i < 120; ++i) { cold.update(1.0f / 120.0f); thin.update(1.0f / 120.0f); }

        const Projectile& c = cold.projectiles()[0];
        const Projectile& t = thin.projectiles()[0];
        std::printf("air: %.2f kg/m3 -> %.0f m/s at 1 s, %.2f kg/m3 -> %.0f m/s (%.0f m further)\n",
                    cold.atmosphere().density, length(c.vel),
                    thin.atmosphere().density, length(t.vel), t.pos.z - c.pos.z);
        check(thin.atmosphere().density < cold.atmosphere().density, "thin air is thinner");
        check(length(t.vel) > length(c.vel) && t.pos.z > c.pos.z,
              "the same round flies flatter through thin air");

        // Gyroscopic drift, with not a breath of wind.
        WeaponSystem still;
        still.init(&openField, 5u);
        still.fireShot(req);
        for (int i = 0; i < 120; ++i) still.update(1.0f / 120.0f);
        std::printf("spin: %.0f cm of drift after one second\n",
                    still.projectiles()[0].pos.x * 100.0f);
        check(still.projectiles()[0].pos.x > 0.03f, "a right hand twist walks the round right");
    }

    // ------------------------------------------------------ recoil physics --
    {
        struct Entry { const WeaponSpec* spec; const char* name; float lo, hi; };
        const Entry table[] = {
            { &pistol,           "pistol",   3.0f, 10.0f },
            { &rifle,            "rifle",    3.0f, 12.0f },
            { &shotgun,          "shotgun", 18.0f, 40.0f },
            { &sniper,           "sniper",  25.0f, 50.0f },
        };
        for (const Entry& e : table) {
            const RecoilSpec& rc = e.spec->recoil;
            RecoilImpulse ri = computeRecoil(e.spec->ammo, e.spec->weightKg, rc.holdMass,
                                             rc.boreHeight, rc.gyrRadius);
            std::printf("recoil: %-8s %5.1f J free recoil, gun goes back %.2f m/s, "
                        "muzzle rises %.2f rad/s\n",
                        e.name, ri.energy, ri.gunVelocity, ri.pitchRate);
            check(ri.energy > e.lo && ri.energy < e.hi, "free recoil energy is physical");
        }

        // The physical model must land on what the presets were tuned to.
        // The first round of a spray also carries the pattern multiplier.
        float patMul = rifle.recoil.pattern.empty() ? 1.0f
                                                    : rifle.recoil.pattern[0].vertical;
        float bare = singleShotClimb(rifle, sys, nullptr);
        std::printf("recoil: rifle climbs %.4f rad on the first shot (authored %.4f..%.4f)\n",
                    bare, rifle.recoil.vertMin * patMul, rifle.recoil.vertMax * patMul);
        check(bare > rifle.recoil.vertMin * patMul * 0.8f &&
              bare < rifle.recoil.vertMax * patMul * 1.2f,
              "physical recoil lands on the authored numbers");

        // Bolt on a heavy barrel: same cartridge, calmer gun, slower to aim.
        Attachments heavy;
        heavy.massAdd = 1.5f;
        float loaded = singleShotClimb(rifle, sys, &heavy);
        std::printf("recoil: +1.5 kg drops the climb to %.4f rad (%.0f %%)\n",
                    loaded, 100.0f * loaded / bare);
        check(loaded < bare * 0.85f, "mass tames the kick by itself");

        // A muzzle brake dumps the gas sideways instead of into the shoulder.
        Attachments braked;
        braked.gasMul = 0.45f;
        float tamed = singleShotClimb(rifle, sys, &braked);
        std::printf("recoil: a brake drops it to %.4f rad (%.0f %%)\n",
                    tamed, 100.0f * tamed / bare);
        check(tamed < bare * 0.95f, "venting the gas takes the edge off");
        sys.clearEvents();
    }

    // ------------------------------------------------------- ballistic aim --
    {
        Vec3 from(0, 2, 0), target(0, 2, 300);
        Vec3 vac = solveBallisticAim(from, target, sniper.ammo.muzzleVelocity, 9.81f, Vec3());
        std::printf("sniper: vacuum 300 m holdover is %.2f mil\n",
                    std::atan2(vac.y, vac.z) * 1000.0f);
        check(vac.y > 0.0f, "the vacuum solver aims above a distant target");

        Atmosphere isa;
        isa.recompute();
        BallisticAim held = solveBallisticAimEx(from, target, sniper.ammo, -9.81f,
                                                Vec3(), isa, Vec3());
        float dragMil = std::atan2(held.dir.y, held.dir.z) * 1000.0f;
        std::printf("sniper: drag 300 m holdover is %.2f mil (drop %.2f m, t=%.3f s, "
                    "impact %.0f m/s, miss %.2f m)\n",
                    dragMil, held.drop, held.time, held.impactSpeed, held.miss);
        check(held.dir.y > vac.y, "drag needs more holdover than vacuum");
        check(held.time > 300.0f / sniper.ammo.muzzleVelocity,
              "time of flight is longer than dist/v0");
        check(held.reached && held.miss < 0.35f, "the solver converges on the target");

        // A live round fired along that aim has to pass the target, not 2 m under it.
        TestWorld openAim;
        openAim.groundY = -1000.0f;
        WeaponSystem aimed;
        aimed.init(&openAim, 19u);
        ShotRequest hold;
        hold.ammo = &sniper.ammo;
        hold.aimOrigin = hold.muzzlePos = from;
        hold.aimDir = held.dir;
        hold.owner = 0;
        aimed.fireShot(hold);
        float closest = 1.0e9f;
        for (int i = 0; i < 400 && aimed.liveProjectiles() > 0; ++i) {
            aimed.update(1.0f / 120.0f);
            const Projectile& p = aimed.projectiles()[0];
            Vec3 ab = p.pos - p.prevPos;
            float u = saturate(dot(target - p.prevPos, ab) / std::max(lengthSq(ab), 1e-8f));
            closest = std::min(closest, length(p.prevPos + ab * u - target));
        }
        std::printf("sniper: live round closest approach at 300 m is %.2f m\n", closest);
        check(closest < 0.55f, "a shot aimed by the solver lands on the point");

        // Crosswind: aim into it. 12 m/s from +X walks the bullet right, so the
        // launch has to start left or the same 300 m shot misses by metres.
        BallisticAim intoWind = solveBallisticAimEx(from, target, sniper.ammo, -9.81f,
                                                    Vec3(12.0f, 0, 0), isa, Vec3());
        std::printf("sniper: 12 m/s crosswind holdoff is %.2f mil (calm was %.2f)\n",
                    intoWind.dir.x * 1000.0f, held.dir.x * 1000.0f);
        check(intoWind.dir.x < held.dir.x - 0.0004f, "the solver aims into a crosswind");
        check(intoWind.reached, "and still converges with wind");

        // A mover: lead with the real time of flight, not dist/v0.
        Vec3 runner = target;
        Vec3 runnerVel(4.0f, 0, 0);
        BallisticAim still = solveBallisticAimEx(from, runner, sniper.ammo, -9.81f,
                                                 Vec3(), isa, Vec3());
        BallisticAim lead = solveBallisticAimEx(from, runner, sniper.ammo, -9.81f,
                                                Vec3(), isa, runnerVel);
        check(lead.dir.x > still.dir.x + 0.001f,
              "a target walking right is led further than a still one");
        check(lead.time > 300.0f / sniper.ammo.muzzleVelocity,
              "lead uses a time of flight longer than vacuum");
    }

    // --------------------------------------------- hitscan is not a laser --
    {
        // Two bodies on the same line. Impulse is energyFrac * spec, and
        // energyFrac used to be 1 at every range because the ray never flew.
        TestWorld nearW, farW;
        nearW.addCharacter(Vec3(0, 0, 20.0f), 1);
        farW.addCharacter(Vec3(0, 0, 80.0f), 2);

        WeaponSystem nearS, farS;
        nearS.init(&nearW, 3u);
        farS.init(&farW, 3u);

        ShotRequest nr, fr;
        nr.ammo = fr.ammo = &rifle.ammo;
        nr.aimOrigin = nr.muzzlePos = fr.aimOrigin = fr.muzzlePos = Vec3(0, 1.2f, 0);
        nr.aimDir = fr.aimDir = Vec3(0, 0, 1);
        nr.owner = fr.owner = 0;
        nearS.fireShot(nr);
        farS.fireShot(fr);

        float impNear = 0, impFar = 0, dmgNear = 0, dmgFar = 0;
        for (const WeaponEvent& e : nearS.events())
            if (e.type == WeaponEventType::Damage && e.entity == 1) {
                impNear = e.impulse; dmgNear = e.value;
            }
        for (const WeaponEvent& e : farS.events())
            if (e.type == WeaponEventType::Damage && e.entity == 2) {
                impFar = e.impulse; dmgFar = e.value;
            }
        std::printf("hitscan: 20 m impulse %.2f Ns / dmg %.1f, 80 m %.2f Ns / dmg %.1f\n",
                    impNear, dmgNear, impFar, dmgFar);
        check(impNear > 0.0f && impFar > 0.0f, "both ranges still hit");
        check(impFar < impNear * 0.97f, "hitscan impulse falls with drag");
        check(dmgFar < dmgNear, "and so does the damage");

        // Closed-form helpers agree with the step used in flight.
        float v0 = 900.0f;
        Atmosphere isa; isa.recompute();
        AmmoSpec probe = sniper.ammo;
        float decel = dragDecel(probe, v0, isa);
        float after = dragSpeedAfter(v0, decel, v0 * 0.25f);
        float tof = dragFlightTime(v0, decel, v0 * 0.5f);
        check(after < v0 && after > v0 * 0.7f, "dragSpeedAfter bleeds velocity over distance");
        check(tof > 0.5f, "dragFlightTime is longer than the vacuum clock");
    }

    // ---------------------------------------------------------- explosion ---
    {
        Weapon w;
        w.init(&launch, 0, 11u);
        w.equip();
        ShooterState sh = makeShooter(Vec3(0, 1.65f, 0), Vec3(0, 0, 1));
        for (int i = 0; i < 200; ++i) w.update(dt, sh, sys);
        sys.clearEvents();

        w.setTrigger(true);
        w.update(dt, sh, sys);
        w.setTrigger(false);
        for (int i = 0; i < 600; ++i) { w.update(dt, sh, sys); sys.update(dt); }
        int booms = drain(sys, WeaponEventType::Explosion);
        std::printf("launcher: %d explosion event(s)\n", booms);
        check(booms == 1, "the grenade detonated on impact");
        sys.clearEvents();
    }

    // ------------------------------------------------------- blast damage ---
    {
        TestWorld arena;
        arena.addCharacter(Vec3(2.0f, 0, 10.0f), 1);          // right next to it
        arena.addCharacter(Vec3(20.0f, 0, 10.0f), 2);         // well outside the radius
        arena.addCharacter(Vec3(-2.0f, 0, 10.0f), 3);         // behind a concrete wall
        arena.addBox(Vec3(-1.0f, 1.5f, 10.0f), Vec3(0.3f, 1.5f, 3.0f), Surface::Concrete);

        WeaponSystem blast;
        blast.init(&arena, 4u);
        blast.spawnGrenade(launch.ammo, Vec3(0, 0.30f, 10.0f), Vec3(0, -4.0f, 0), 0);
        for (int i = 0; i < 30; ++i) blast.update(dt);

        float dNear = 0, dFar = 0, dCover = 0, impulse = 0;
        int victims = 0;
        for (const WeaponEvent& e : blast.events()) {
            if (e.type != WeaponEventType::Damage) continue;
            ++victims;
            if (e.entity == 1) { dNear = e.value; impulse = e.impulse; }
            if (e.entity == 2) dFar = e.value;
            if (e.entity == 3) dCover = e.value;
        }
        std::printf("blast: %d victims - near %.0f (impulse %.0f Ns), far %.0f, in cover %.0f\n",
                    victims, dNear, impulse, dFar, dCover);
        check(dNear > 50.0f, "the blast hurts whoever stands next to it");
        check(impulse > 0.0f, "the blast carries an impulse");
        check(dFar == 0.0f, "nothing outside the radius is touched");
        check(dCover == 0.0f, "a concrete wall stops the blast");

        // Same grenade, no cover: the far target still has to survive it.
        TestWorld openArena;
        openArena.addCharacter(Vec3(4.5f, 0, 10.0f), 1);
        WeaponSystem edge;
        edge.init(&openArena, 4u);
        edge.spawnGrenade(launch.ammo, Vec3(0, 0.30f, 10.0f), Vec3(0, -4.0f, 0), 0);
        for (int i = 0; i < 30; ++i) edge.update(dt);
        const WeaponEvent* far = firstEvent(edge, WeaponEventType::Damage);
        std::printf("blast: at 4.5 m of 6 m radius the damage is %.0f\n",
                    far ? far->value : 0.0f);
        check(far && far->value > 0.0f && far->value < launch.ammo.explodeDamage * 0.6f,
              "damage falls off with distance");
    }

    // ------------------------------------------------------------- water ----
    {
        // A deep lake at y = 0. The shot comes in at 45 degrees: shallower than
        // 30 and the round would skip off the surface instead of entering.
        TestWorld lake;
        lake.groundY = -25.0f;
        lake.groundSurface = Surface::Sand;
        lake.addBox(Vec3(0, -12.0f, 40.0f), Vec3(60.0f, 12.0f, 60.0f), Surface::Water);

        WeaponSystem wet;
        wet.init(&lake, 12u);

        ShotRequest req;
        req.ammo = &sniper.ammo;
        req.aimOrigin = req.muzzlePos = Vec3(0, 3.0f, 0);
        req.aimDir = normalize(Vec3(0, -1.0f, 1.0f));
        req.owner = 0;
        wet.fireShot(req);
        for (int i = 0; i < 480 && wet.liveProjectiles() > 0; ++i) wet.update(dt);

        Vec3 entry;
        bool splashed = false;
        for (const WeaponEvent& e : wet.events())
            if (e.type == WeaponEventType::Splash) { splashed = true; entry = e.pos; }
        check(splashed, "breaking the surface raises a Splash event");

        const Projectile& p = wet.projectiles()[0];
        float travelled = length(p.pos - entry);
        std::printf("water: entered at z=%.1f, spent after %.2f m under the surface\n",
                    entry.z, travelled);
        check(!p.active, "the round does not survive the lake");
        check(travelled > 0.2f && travelled < 6.0f,
              "water stops a rifle bullet within a couple of metres");
    }

    // ------------------------------------------- suppression & hitmarkers ---
    {
        TestWorld range;
        range.addCharacter(Vec3(2.0f, 0, 30.0f), 5);       // 2 m off the line of fire
        WeaponSystem sup;
        sup.init(&range, 77u);
        sup.setSuppressionRadius(2.5f);

        ShotRequest req;
        req.ammo = &rifle.ammo;
        req.aimOrigin = req.muzzlePos = Vec3(0, 1.65f, 0);
        req.aimDir = Vec3(0, 0, 1);
        req.owner = 0;
        sup.fireShot(req);

        const WeaponEvent* whizz = firstEvent(sup, WeaponEventType::Whizz);
        std::printf("suppression: round passed %.2f m from entity %d\n",
                    whizz ? whizz->value : -1.0f, whizz ? whizz->entity : -1);
        check(whizz && whizz->entity == 5, "a near miss suppresses whoever it passed");
        check(whizz && whizz->value > 0.5f && whizz->value < 2.5f, "and reports how close");
        sup.clearEvents();

        // Shotgun straight into a body: one trigger pull, one summed result.
        TestWorld point;
        point.addCharacter(Vec3(0, 0, 6.0f), 9);
        WeaponSystem close;
        close.init(&point, 31u);
        ShotRequest buck;
        buck.ammo = &shotgun.ammo;
        buck.aimOrigin = buck.muzzlePos = Vec3(0, 1.65f, 0);
        buck.aimDir = normalize(Vec3(0, -0.65f, 6.0f));    // centre of mass
        buck.owner = 0;
        close.fireShot(buck);

        const WeaponEvent* res = firstEvent(close, WeaponEventType::ShotResult);
        int damageEvents = 0, sameShot = 0;
        for (const WeaponEvent& e : close.events()) {
            if (e.type != WeaponEventType::Damage) continue;
            ++damageEvents;
            if (res && e.shotId == res->shotId) ++sameShot;
        }
        std::printf("hitmarker: %d pellets hit for %.0f damage, %d damage events share shot %d\n",
                    res ? res->count : 0, res ? res->value : 0.0f, sameShot,
                    res ? res->shotId : 0);
        check(res && res->count > 1, "one ShotResult sums the whole pellet spread");
        check(sameShot == damageEvents && damageEvents > 1,
              "every pellet carries the shot id of its trigger pull");
    }

    // ------------------------------------------------------- determinism ----
    {
        auto runOnce = [&](std::vector<float>& out) {
            TestWorld w2;
            w2.addCharacter(Vec3(0.4f, 0, 40.0f), 3);
            WeaponSystem s2;
            s2.init(&w2, 1u);
            Weapon g;
            g.init(&rifle, 0, 4242u);
            g.equip();
            ShooterState sh = makeShooter(Vec3(0, 1.65f, 0), Vec3(0, 0, 1));
            for (int i = 0; i < 120; ++i) g.update(dt, sh, s2);
            g.setTrigger(true);
            for (int i = 0; i < 120; ++i) {
                g.update(dt, sh, s2);
                s2.update(dt);
                for (const WeaponEvent& e : s2.events()) {
                    out.push_back((float)(int)e.type);
                    out.push_back(e.value);
                    out.push_back(e.pos.x);
                    out.push_back(e.pos.z);
                }
                s2.clearEvents();
            }
        };
        std::vector<float> a, b;
        runOnce(a);
        runOnce(b);
        std::printf("determinism: %d event fields recorded, %s\n",
                    (int)a.size(), a == b ? "identical" : "DIVERGED");
        check(!a.empty() && a == b, "the same seed replays the same burst exactly");
    }

    // ---------------------------------------------------- muzzle collision --
    {
        TestWorld room;
        room.addBox(Vec3(0, 1.5f, 0.20f), Vec3(2.0f, 1.5f, 0.10f), Surface::Concrete);
        WeaponSystem close;
        close.init(&room, 8u);

        Weapon w;
        w.init(&rifle, 0, 21u);
        w.equip();
        ShooterState sh = makeShooter(Vec3(0, 1.65f, 0), Vec3(0, 0, 1));
        sh.wantsAds = true;
        for (int i = 0; i < 120; ++i) w.update(dt, sh, close);
        close.clearEvents();

        w.setTrigger(true);
        for (int i = 0; i < 120; ++i) { w.update(dt, sh, close); close.update(dt); }
        int blockedShots = drain(close, WeaponEventType::Fire);
        std::printf("muzzle: obstruction %.2f, %d shots fired into the wall, ads %.2f\n",
                    w.obstruction(), blockedShots, w.adsFrac());
        check(w.muzzleBlocked(), "the barrel reports itself blocked");
        check(blockedShots == 0, "a buried muzzle refuses to fire");
        check(w.adsFrac() < 0.1f, "you cannot aim down sights while pressed into cover");
        close.clearEvents();

        // Step back and the same weapon fires again.
        sh = makeShooter(Vec3(0, 1.65f, -2.0f), Vec3(0, 0, 1));
        for (int i = 0; i < 120; ++i) { w.update(dt, sh, close); close.update(dt); }
        int freeShots = drain(close, WeaponEventType::Fire);
        std::printf("muzzle: after stepping back %d shots went off\n", freeShots);
        check(!w.muzzleBlocked() && freeShots > 0, "the trigger works once the barrel is clear");
        close.clearEvents();
    }

    std::printf("\n%d checks, %d failed\n", g_checks, g_failed);
    return g_failed == 0 ? 0 : 1;
}
