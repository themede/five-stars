# Weapon module

Gunplay engine: fire control, ammo, dispersion, recoil, ballistics, impacts.
It depends only on `core/Math.h` — no renderer, no physics, no character code.
`WeaponDebug.cpp` is the single optional file that touches `render/Renderer.h`.

```
WeaponTypes.h    data: AmmoSpec / WeaponSpec / ShooterState / Attachments + RNG
WeaponSpecs.cpp  presets: pistol, SMG, assault rifle, shotgun, sniper, launcher
Ballistics.*     IWorld trace interface, surface table, penetration & damage maths,
                 TestWorld (ground + boxes + capsules) for headless testing
Weapon.*         one gun: state machine, ammo, spread, recoil, cosmetic springs
WeaponSystem.*   bullets in flight, impact resolution, tracers, event queue
WeaponDebug.*    optional line drawing (tracers, impacts, spread cone, trajectory)
```

## Frame order

```cpp
WeaponSystem sys;  sys.init(&world, seed);
WeaponSpec  spec = makeAssaultRifle();      // keep it alive, Weapon stores a pointer
Weapon      gun;   gun.init(&spec, playerEntityId, seed);
gun.equip();

// every frame
sys.setWind(weather.wind());                // weather module hook
gun.setTrigger(input.fire);
if (input.reload) gun.requestReload();
if (input.switchMode) gun.cycleFireMode();

gun.setMuzzleTransform(muzzleWorldPos, muzzleWorldRot);   // from the right hand bone
gun.update(dt, shooterState, sys);          // may fire shots into the system
sys.update(dt);                             // moves bullets, resolves hits

for (const WeaponEvent& e : sys.events()) { /* sound, vfx, decals, health */ }
sys.clearEvents();
```

## Contract with the character module

Character → weapon, once per frame, in `ShooterState`: eye position, aim
direction (recoil already folded in), aim up, velocity, look rate, crouched /
airborne / sprinting / wantsAds, owner entity id.

Weapon → character:

| call | use |
|---|---|
| `consumeAimPunch(pitch, yaw)` | add the returned **delta** to the camera angles; recovery arrives as a negative delta |
| `adsFrac()`, `zoom()` | camera FOV blend and the aim pose weight |
| `viewKickPos()`, `viewKickRot()`, `swayOffset()` | additive offsets for the weapon / arms |
| `poseFromHand(handPos, handRot)` | world transform of the weapon body |
| `leftHandTarget(pose)` | IK target for the support hand |
| `sightPos(pose)` | where the eye has to end up in ADS |
| `state()`, `stateProgress()` | which animation to play and how far it is |
| `spreadAngle()` | crosshair size |
| `obstruction()`, `muzzleBlocked()` | raise the barrel when it runs into cover |
| `lastRecoilEnergy()`, `handling()` | camera shake, and how heavy the gun feels |

Shots are traced from the **eye** and drawn from the **muzzle**: aiming stays
honest while the visuals come out of the barrel. Simulated rounds spawn at the
muzzle and converge on the point the eye ray hits.

Because the camera already consumes the recoil punch, `ShooterState::aimDir`
carries it, so the weapon never applies it twice.

## Physics

**Integration.** Drag is stepped in closed form (`dragStepSpeed`, the exact
solution of `dv/dt = -k·v²`), not with explicit Euler. That matters the moment a
round enters water, where the deceleration is in the hundreds of thousands of
g and Euler would throw the bullet backwards at Mach 27.

**Water.** Crossing a `Surface::Water` face flips the round into the water as a
medium: 998 kg/m³, sound at 1480 m/s, and an 8× factor for the cavitation and
tumbling a supersonic bullet starts doing the instant it goes under. A .338
dies 0.9 m below the surface. Shallow angles still skip off the surface, which
is what the water entry in the ricochet table is for. Hitscan rounds cannot
model that deceleration, so they are given the range their energy buys — about
a metre — and end there.

**Aerodynamics.** A round is decelerated by `½·ρ·Cd(M)·A/m·v²` against the air,
not by a magic constant. `Cd` comes from the G1 reference drag curve scaled by
`AmmoSpec::formFactor` (~0.42 for a match boat tail, ~1.1 for buckshot), so the
transonic hump around Mach 1 is there and the speed of sound moves with the
temperature. `spinDrift` adds Litz's `t^1.83` gyroscopic drift. Leaving
`formFactor` at 0 falls back to the old `dragK` constant.

**Recoil.** With `RecoilSpec::physical`, the kick is momentum conservation:
the bullet (every pellet of it) plus the powder gas leave at `muzzleVelocity`,
the gun takes the opposite momentum, and because the bore sits `boreHeight`
above the pivot that momentum also spins the weapon up about the shoulder. The
muzzle climbs for `arrestTime` before the grip wins. `vertMin/vertMax` then only
shape the shot to shot variance, and the result scales the whole authored block
including the cosmetic springs. Free recoil energies come out where the rifle
tables put them: 5.7 J for a 9 mm pistol, 5.9 J for a carbine, 26 J for a 12
gauge, 36 J for a .338.

Consequences you get for free: a heavier weapon kicks less and aims slower, a
muzzle brake (`Attachments::gasMul`) tames the gas share of the impulse, nine
pellets of buckshot recoil like nine pellets, and `lastRecoilEnergy()` is a
ready made camera shake input.

## Contract with the weather module

- `sys.setWind(vec)` — drag works against the air, so wind bends long shots.
  Point it at the same vector that fills `WeatherConstants::wind`.
- `sys.setWeather(tempC, pressurePa, wind)` or `sys.setAtmosphere(...)` — air
  density and the speed of sound. Freezing dense air costs a .338 about 25 m of
  reach per second of flight against a hot day at 3000 m, and doubles down on
  the wind drift. `Atmosphere::atAltitude()` builds an ISA profile.
- `sys.setGravity(g)` for the same reason.

## Muzzle collision

Every frame the barrel is traced from the chest forward (`barrelLength`, or
`muzzleOffset.z` when it is 0). Whatever it runs into pulls the muzzle back to
the contact point, blocks ADS past 35 % and kills the trigger past
`obstructionBlock` — so nobody shoots through the wall they are leaning on.
Set `WeaponSpec::muzzleCollision = false` to turn it off per weapon.

## Implementing IWorld

Supply `trace(a, b, ignoreEntity, TraceHit&)`. Fill `surface`, `entity`, `zone`
and `armor` in the hit — they drive penetration, hit zone multipliers and armour
reduction. `traceExit` has a default (trace backwards from beyond the wall) that
is correct for convex geometry; override it if your collision reports back faces.

`overlapSphere(center, radius, ignore, out)` is what explosions use to find
their victims. Its default returns nothing, in which case a blast is only an
`Explosion` event and damages no one.

## Events

Every event carries `shotId`, the trigger pull it came from, so a shotgun blast
or a burst can be grouped without bookkeeping on the game side. Hitscan shots
also get one `ShotResult` per trigger pull with the number of hits, the total
damage and whether any of it was a head hit — that is the hitmarker, already
summed.

`Whizz` fires when a round passes within `setSuppressionRadius()` (2.5 m by
default, 0 turns it off) of somebody who did not fire it: `value` is how close
it came, `impulse` how much energy it still had. Drive AI suppression and the
supersonic crack off it. `Splash` is a water entry, otherwise it behaves like
`Impact`.

Health is **not** owned by the module: it emits `WeaponEventType::Damage` with
victim, zone, amount, direction and `impulse` (N·s along `dir`, for ragdolls and
physics props). Bullets and blasts both go through that same event. An
`Explosion` event still arrives first, with epicentre, radius and peak damage,
for the VFX and the camera shake.

Blast damage falls off quadratically to zero at the radius and is sampled at
three heights per target, so a wall between the grenade and a body cuts the
damage proportionally — or to nothing under full cover.

## Test

```
cl /std:c++17 /EHsc /W4 tests\weapon_smoke.cpp src\weapon\Weapon.cpp src\weapon\WeaponSystem.cpp src\weapon\Ballistics.cpp src\weapon\WeaponSpecs.cpp
```

Drives the whole module against `TestWorld` and checks rate of fire, burst mode,
semi-auto trigger latching, reloads (magazine and shell-by-shell), recoil climb
and recovery, hit zones, penetration, hit impulse, pellet spread, bullet drop,
wind drift, grenade detonation, blast falloff and cover, muzzle collision, the
transonic drag curve, air density, spin drift, free recoil energy, underwater
ballistics, suppression, shot aggregation and replay determinism (the same seed
has to produce a bit identical burst).
