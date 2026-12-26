# The `person` engine — Vulkan, procedural locomotion, weapons, weather, a car, the sea

A small engine in C++17 and Vulkan 1.3. A third-person character walks across a plane;
**there are no animation files at all** — the skeleton, the body mesh and every pose are
computed by code. That is what gives the "life": the gait is tied to the distance
travelled rather than to a clip timer, so at any speed and in any turn the feet do not
slide.

## Building and running

```bash
build.bat
```

```bash
run.bat
```

You need: MSVC (Build Tools), Windows SDK, CMake and the Vulkan SDK (`VULKAN_SDK`; its
`dxc` compiles the shaders, and the code needs its headers). The script finds
`vcvars64.bat` by itself, configures CMake with the Ninja generator and puts `person.exe`
in `build\`. The HLSL shaders are compiled to SPIR-V during the build
(`build\shaders\spv\`, the list is in
`shaders/spirv.txt`), but
editing is live too — you edit a `.hlsl`, press **F5** in the game, `dxcompiler.dll`
recompiles and overwrites the `.spv`, with no rebuild.

A development build and `build.bat` leave the computer room: 60% of the cores and at most
70% of the graphics card (`tools/load/cap.ps1`, `src/gpu/LoadGuard.h`; the rules are in
`CLAUDE.md`). `PM_FULL_LOAD=1` turns that off in the game for measuring frame time; a
packaged build never has it.

## Controls

| | |
|---|---|
| `WASD` | movement relative to the camera |
| `Shift` / `Ctrl` | sprint / walk |
| mouse, wheel | camera, zoom |
| `F1` | skeleton (bones + joint axes) |
| `F2` | wireframe |
| `F3` | IK debugging: contact points, predicted foot placement, knees; also the road graph, the traffic, the pedestrian graph and the **car body points** (rest / sliding / impact) |
| `F4` | ambient occlusion and contact shadows on/off |
| `F10` | screen-space reflections (SSR) on/off |
| `F11` | point light shadows on/off |
| `Y` | temporal anti-aliasing (TAA) on/off |
| `F5` | recompile the shaders |
| `F6` | bloom on/off |
| `F7` | auto exposure on/off (when turned off it picks up the current stop) |
| `F8` | tonemapper: ACES → Hable → Reinhard → no curve |
| `[` / `]` | exposure a quarter stop darker / brighter |
| `,` / `.` | time of day half an hour back / forward |
| `N` | start/stop the clock (a day in about 16 minutes) |
| RMB | aiming (the torso turns to the camera, strafing opens up) |
| LMB | fire |
| `R` / `B` | reload / change fire mode |
| `0` | put the weapon away / take it out again. With empty hands the mouse means something else: |
| LMB (no weapon) | punch. From behind the guard — a jab, with the hands down — a cross or a hook |
| RMB (no weapon) | block: takes hits on the arms, but you cannot punch out of it |
| `1`..`6` | pistol, SMG, assault rifle, shotgun, sniper rifle, grenade launcher |
| `K` / `L` | next weather preset / return to the auto cycle |
| `F` | get into a car / get out (you have to stand next to it) |
| `V` | swap the parked car for the next of the seven |
| `G` | repair the car and raise the knocked-down barriers |
| `T` | demo autopilot (goes through all the gaits, turns and shooting by itself; at the wheel it has its own autopilot) |
| `` ` `` | **studio panel**: weather, time of day, world, graphics, debugging. While it is open, the mouse belongs to it; `Esc` closes the panel first |
| `F12` | save a frame to `shot<n>.bmp` (from the swap chain, not from the screen) |
| `F9` | reset |
| `Esc` | pause menu (`-menu <page>` starts in it): go on, controls, picture and sound, save, quit |

Online (two windows on one machine or two machines on a LAN):

```
person.exe -host
person.exe -join 127.0.0.1
```

| | |
|---|---|
| `-host [port]` | open a city, the default port is 27015 |
| `-join host[:port]` | join someone else's city |
| `-lan` | find a host on the local network and join it |
| `-name Nick` | how the others see you |

In the panel (`\`, the «Мир» tab) — Host / LAN / Leave, without flags.

At the wheel:

| | |
|---|---|
| `W` / `S` | throttle / brake; on a stationary car `S` engages reverse, `W` goes forward again |
| `A` / `D` | steering |
| `Space` | handbrake |
| mouse, wheel | camera (the boom is longer than the pedestrian's), zoom |

In the water:

| | |
|---|---|
| `WASD` | swim (in the shallows — the same steps, only slower) |
| `Shift` | front crawl at full effort |
| `Ctrl` | dive: exhale and a stroke downwards |
| `Space` | push upwards, for air |

City art of the Village, how its sets are made and what turns it off: [city/art.md](city/art.md).

Command line flags: `-demo -skel -ik -wire -car -sea -fists -noscan`
`-nosoldier` (the previous player body), `-aim` (hold the aim without a mouse, for
screenshots), `-weapon <1..6>` (which weapon to start with)
(`-fists` — start with empty hands; under `-demo` the character works the punching bag by
itself)
`-rt off|low|high` turns on ray tracing on a card that can, see
[render/RAYTRACING.md](render/RAYTRACING.md); how signs, windows and lamps light the street is in
[render/LIGHT.md](render/LIGHT.md);
and the weather: `-clear -cloudy -overcast -fog -rain -storm -snow -blizzard`.
The `-night` flag starts at 21:30, when the lamps are lit.
The `-dev` flag opens the dev panel right at startup (`-dev 3` — right on the needed
tab) — otherwise it does not get into
`-shot`, because in a screenshot run there is nobody to press `` ` ``.
The `-front` flag turns the camera to face the character — the boom always follows from
behind, and without this the face cannot be looked at from a script. `-front <metres>`
additionally pulls the boom in and raises the point of attention to eye level, and `-turn
<degrees>` swings that same shot to the side: a feature placed on a curved surface cannot
be checked head-on — it looks right regardless of whether it lies on the surface or hangs
next to it.
The `-cam ex,ey,ez,tx,ty,tz[,fov°]` flag puts the camera at point `e` and looks at point
`t`, whatever the player is doing: with `-shot` this is how the same corner of a house or
a fountain is shot before and after a change (for example
`-shot 3 -nodof -cam -36,1.7,-30,-46,5,-41` — the corner of the house by the park).
The `-sea` flag puts the character on the sand right by the water; together with `-demo`
the autopilot walks into the sea by itself, swims out, dives, surfaces and comes back to
the shore.

## Structure

```
src/core/Math.h          vectors, quaternions, matrices, springs
src/core/Window.*        Win32 window, raw mouse input
src/gpu/Vk.*             Vulkan: instance, device, queues, swapchain, validation
src/gpu/Gfx.*            immediate-mode device over Vulkan: buffers, textures, pipelines on demand
src/render/Renderer.*    game rendering on gpu::Device: shadows, skinning, scene, lines, particles
src/render/PostFX.*      HDR target, metering, adaptation, bloom, tonemapping
src/render/IBL.*         sky capture into a cubemap, prefiltering, BRDF LUT
src/render/Textures.*    procedural detail maps (height → normal)
src/render/SSAO.*        depth prepass, ambient occlusion, contact shadows
src/render/RtEffects.*   ray traced shadows, reflections, ambient light, and their denoiser
src/gpu/RayScene.*       acceleration structures over the renderer's own meshes
src/render/Shadows.*     shadow cascade fitting
src/render/Gltf.*        glTF 2.0 import and export (static geometry)
src/render/Json.*        a small JSON reader, just enough for glTF
src/render/ShaderUtil.*  HLSL → SPIR-V: prebuilt .spv, and when the source is edited — dxcompiler.dll at runtime
src/render/MeshBuilder.* procedural geometry of the body and the scene
src/render/Camera.*      third-person camera on a spring
src/render/DevUI.*       on-screen overlay: fonts, rounded shapes, immediate-mode widgets
src/render/Quality.h     the four quality presets, for the panel and the command line
src/game/DevPanel.*      dev panel: weather, clock, render, debugging — what it shows
src/game/Hud.*           game overlay: the crosshair is the cone, the speedometer is the chassis
src/anim/Skeleton.*      bone hierarchy, pose, human rig (26 bones, scaled to height)
src/anim/Melee.*         hand strikes: jab, cross, hook, block
src/anim/WeaponHold.*    two-handed weapon grip on top of any pose
src/game/Soldier.*       the player's look: a soldier with an unwrap, LODs and an assault rifle
src/game/Physique.*      a person's height and weight and everything that follows from them
src/anim/Locomotion.*    all the procedural animation
src/anim/Seated.*        pose at the wheel: cockpit, hands on the rim, pedals
src/anim/Knockdown.*     knockdown: falling, lying, getting up
src/anim/Vault.*         climbing over: the path over the lip, landing on the other side
src/game/Character.*     movement controller with inertia
src/game/BodyHeat.*      heat balance: core and skin, watts, not a slider
src/game/Crowd.*         NPCs: steering behaviour and pushing bodies apart
src/game/CarContact.*    person against car: a box that drives and turns
src/game/Pedestrian.*    the pedestrian's brain: route, kerb, a gap in the traffic
src/game/CarPlay.*       the car as a game object: mesh, getting in, wiring into everything
src/world/Roads.*        road graph: lanes, junction arcs, traffic lights
src/world/RoadsRender.*  the same graph: asphalt, markings, traffic light heads
src/world/Sidewalks.*    a second graph: pavements, corners, crossings, routes along them
src/world/SidewalksRender.* the same graph in debug view (F3)
src/game/Traffic.*       traffic engine: drivers, overtaking, right of way, crashes
src/game/TrafficRender.* the same traffic: car bodies by vehicle type, headlights, brake lights
src/world/Wind.*         wind engine: field, gusts, turbulence, wind shadow
src/world/Weather.*      weather engine (a separate team)
src/world/Fire.*         fire field: fuel, spark, wind, rain
src/world/Water.*        water engine: waves, bed, buoyancy (simulation)
src/world/WaterRender.*  the same water: surface mesh, constants, spray
src/game/Swimmer.*       body in water: phases, buoyancy, lungs, breathing
src/game/Jumper.*        take-off and landing: impulse along the normal, falling off a ledge
src/game/Animal.*        an animal's body: step, flight, Coulomb, sink, wind
src/game/AnimalAI.*      brain: fear, hunting, flocking
src/game/Wildlife.*      population: spawning, streaming, the ground under the paws
src/anim/AnimalGait.*    gait and wings from the Froude number
src/anim/AnimalRig.*     quadruped / bird skeleton
src/anim/Swim.*          swimming pose: front crawl, treading water, dive, glide
src/weapon/*             weapon and ballistics engine (a separate team)
src/vehicle/Engine.*     motor: torque curve, turbo, thermals (a separate team)
src/vehicle/Drivetrain.* clutch, torque converter, gearbox, differential
src/vehicle/Chassis.*    suspension, tyres, steering, brakes, aero, rigid body
src/vehicle/CarTuning.* parts for a car: six, in three steps, and the test drive that measures them
src/damage/Deform.*      dent field: plastic deformation of the car body
src/damage/VehicleDamage.* panels, glass, tyres, motor: what a crash does to a car
src/damage/Debris.*      debris: everything that has come off something and is now on its own
src/damage/Breakable.*   destructible barriers: fence, guard rail, posts
src/game/CarBody.*       car geometry by part: car body, panels, glass
src/net/Wire.h           packets: pose, handshake, hit — numbers, not JSON
src/net/Socket.*         a single UDP datagram
src/net/Session.*        host / join / LAN, 20 Hz snapshot, interpolation
src/net/Remotes.*        the other player as Character + Locomotion in this city
src/world/StreetProps.*  models in place of the street furniture boxes
src/world/Terrain.*, Grass.*  painted ground and what grows on it
src/world/RoadsLayout.*, RoadsVisual.*  asphalt, kerbs, walks, covers
src/world/Facades*       houses in place of the building boxes
src/world/CityTrees.*    grown trees and flower beds
shaders/pbr.hlsli        BRDF, IBL, shadeSurface
shaders/ibl.hlsl         environment generation
shaders/prepass.hlsl     depth and normals
shaders/ao.hlsl          AO and contact shadows
shaders/rt_*             ray tracing: the scene, the traced passes, the denoiser, skinning
shaders/post.hlsl        the whole HDR back end in one file
shaders/water.hlsl       sea surface: Gerstner, reflection, absorption, foam
shaders/                 the rest of the HLSL
```

## How the modules are wired together

Weapons, weather, the car and water were written separately and **know nothing about each
other or about the character** — all the joining lives in `main.cpp` (for the car — in a
thin layer `src/game/CarPlay.*`, see the section "Car"). The wiring points:

**One set of props — three systems.** `struct Prop` (centre + half extents) is at the
same time: drawn by the renderer, added to `TestWorld` as a box for bullet tracing, and
registered in the weather as a `Shelter` — no rain falls under an awning. One geometry
edit — all three agree.

**Weather → render.** `weather.applyTo(fc)` overrides the sky, the sun colour, ambient,
shadow strength and fog; `gfx.setWeatherConstants(weather.constants())` puts
wetness/snow/flash/wind into `b3`, from where all the shaders read them;
`weather.render(gfx, camPos)` draws the precipitation with instancing.

**Weather → character.** `weather.traction()` goes into `Character::setTraction()`: on
ice, acceleration, braking and turn rate are cut — you skid.

**Weather → ballistics.** `wsys.setWind(weather.out().wind)` — in a storm at 17 m/s
long-range shots drift off.

**Weather → wind → everything in the air.** The weather does not own the wind, it sets it
(`src/world/Wind.*`, see the section "Wind") and hands it the awnings as obstacles.
From there one field feeds everyone: precipitation and dust fly in it (`airAt`), bullets
drift, the car rocks, and under an awning and behind a wall there is a lull, because the
wind shadow is computed from the same `Prop` boxes. For those who need more than one
vector — `weather.windField()`: the gust at a point, the depth of the lull, dynamic
pressure, `Sway`.

**Animation → weapons.** The gun is not glued to the camera: `Locomotion` hands out
`gripPos()/gripRot()`, and `main` computes the muzzle from them and calls
`gun.setMuzzleTransform()`. That is why breathing, stepping and torso lean automatically
end up in the tracers.

**Weapons → camera.** `gun.consumeAimPunch()` → `cam.addAimPunch()` (recoil, and the
return comes through the same channel with the opposite sign), `gun.adsFrac()/zoom()` →
`cam.setAim()` (the camera moves in to the shoulder and narrows the FOV).

**The aim layer of the animation.** On RMB `Character` switches into `aimLock`: the torso
is pinned to the camera, and velocity is decoupled from the facing direction — only this
way does strafing not break the inertial model. `Locomotion::applyAimLayer()` turns the
chest and head further to the aim elevation and solves two-bone IK of **both arms** to
the grip and the fore-end. The layer is computed last, on top of the finished gait, and
is blended in by weight — so the step underneath it carries on living. Guns and fists on the
move, with the numbers: [movement/arms.md](movement/arms.md), `tests/arms_move.cpp`.

**Weather → sea.** `water.setWind(weather.out().wind)`: the wind builds the wave
spectrum, and the sea follows it with a real delay — a storm does not raise the waves at
once and does not let them settle at once either. Meanwhile rain ripples the surface.

**Sea → ground.** The bed and the shore are one analytic function, and it is **also** the
terrain: the ground mesh is built from it, locomotion plants the feet by it, drops fall
on it. The beach, the sandbar and the bed cannot drift apart, because they are one and
the same.

**Sea → character.** Water is a medium: three multipliers in `Character::setMedium`
(speed, acceleration, turning) and body height via `setFloating`. The controller stays
the same — both on land and in water it turns towards the input direction.

**Ground → character.** The height is where the feet stand. The normal is where the slope
pushes them: uphill the same muscle buys less speed, downhill more. Standing still, this
is no longer a "brake on walking" but the friction of the sole: `μ g cosθ`. Steeper than
the sole can hold (ice on a steep beach) — the body slides down. `GroundFeel::sink` is
metres, not a pose: sand sets the foot and the tyre patch below the crust, a crate still
wins as the higher surface. The crowd reads the same normal from the same height
function. Hooves and paws get the same Coulomb (`μ ≈ 0.70`), and the same ground:
weather × `feel.traction`, `sink` sets the pad below the crust, a crate is still the lid.
Ice on a slope carries a deer down, dry hooves hold that hill, and a lip higher than
35 cm is a fall, not a teleport. A shot bird falls rather than hangs. The wind is the
same `½ ρ Cd A |v| v` as for the sole: into the muzzle it is work, stronger than the pads
can hold — leftover. For a bird `speed` is airspeed, the ground track is air plus wind.

**Heat → legs and hands.** `BodyHeat` is two nodes (core / skin) and the watts between
them and the world: metabolism, clothing, convection, evaporation, immersion (~25×). Air
and water are the weather's temperature, the wind is the same `windAt`, the sun is the
clock, shade is the room. Fire is not a second sun: `heatAt` burns the skin, shade does
not hide it. A grenade and a burning tank spill petrol on the asphalt, grass burns by
itself. `staminaMul` goes into the step (`heatScale`), `dexterity` into the reload and
the fist. Core below 32 °C or above 40 °C — the body collapses.

**Body → everything else.** `Physique` (height + weight) is an input, not a character
card: `Character::applyPhysique` takes speeds and acceleration from it,
`HumanRig::build(height)` the bone lengths, `Knockdown::setBody` the pendulum length and
mass, `Melee::setBody` the arm length and punch weight, the crowd the body radius. One
roll of the dice per person, from then on everything agrees by itself.

**Punch → knockdown.** `Melee` does not know the word "damage". It hands out a fist with
a position, velocity and effective mass; the world computes an **impulse** from them and
passes it to `Knockdown::hit` — the same entry the car's bumper uses. That is why a fist
and a "Škoda" differ in magnitude, not in code.

**Events.** `WeaponSystem` is a queue: `events()` is read once a frame (tracers, hits,
ricochets) and must be cleared with `clearEvents()`, otherwise it grows without limit.

**Crowd ↔ traffic — through crossings, and no other way.** The traffic engine still does
not know the word "pedestrian", and the pedestrian engine the words "traffic car".
Between them stands a third object: the **crossing** (`src/world/Sidewalks.h`). A
pedestrian writes two numbers on it — "I am standing here" and "I am about to go" — and
the driver reads them and sees a stationary car at the stop line, that is, exactly what a
red light already is to him. In the other direction people are given a list of cars with
a position and a **prediction** of where the car will be in a second
(`Traffic::predict`), not with its heading: a car in a turn faces the kerb but is driving
onto the crossing, and a person reading the heading steps under its wheels.

**Traffic → everything else.** Through the same channel and in the same currency. Once a
frame the traffic is given a list of circles (the player's car, the player, the crowd) —
it does not know who they are, it has only a radius and an id. In return it hands out
impacts in **joules**, and they go where bullet energy already goes: the impulse into
`Vehicle::addImpulse`, the dent into the damage engine. But a person and a car do not
meet here: traffic reports about people, but `Crowd::resolve` is responsible for the body
— there every car in the street (your own, traffic, another player's, a wrecked one) is a
rigid body, and a bumper hit goes into the same solver that drops people from a fist. Not
a single new door.

## Height and weight (`src/game/Physique.*`)

Every person — the player and any NPC — has **two** numbers: height in metres and weight
in kilograms. Everything else is derived from them rather than tuned separately. Three
pieces of physics do all the work:

* **body volume.** A person is water: `mass / 1010 kg/m³`. Hence the body width, that
  is, the radius with which they collide in a crowd. A heavy person takes up more room
  not because it is written that way, but because there is more of them.
* **the Froude number.** A leg is a pendulum, the same gait corresponds to the same
  `v²/gL`, so the comfortable speed goes as `sqrt(leg length)`. A tall person walks
  faster **with the same number of steps** — exactly what happens when a tall one and a
  short one walk side by side.
* **strength scaling.** Muscle strength grows with cross-section (`mass^2/3`), while the
  whole mass has to be moved. So acceleration and turn rate fall with weight, and a light
  person gets off the mark more sharply.

One roll of the dice sets the height, a second the build (`build`, −1 thin … +1 stocky),
and from them the BMI and mass. Then: `Character::applyPhysique` bends the speeds,
acceleration, braking and turning; `HumanRig::build(height)` builds **its own skeleton** of
that length; `Knockdown::setBody` takes the pendulum length and mass; `Melee::setBody`
the arm length and punch weight.

**Why its own skeleton and not a scale on the matrices.** Height used to be cosmetic: the
gait was computed on a 1.79 m rig, and the skinning matrices were multiplied by a scale
about the feet. It looks right and it **slides**: the stance foot stands still in world
coordinates, but on screen it is `root + s·(foot − root)`, and the root moves away
at full speed, so the foot slips at `(1−s)` of the walking speed. For a 1.55 m person
that is 13 % — invisible and wrong.

Now everyone has their own `HumanRig`, built for their height, and the whole gait —
stride length, stance width, foot lift height, leg reach — is computed in their own
dimensions. The mesh, meanwhile, stays **one**: `Pose::skinningMatrices` takes the
`invBind` of the rig around which the mesh was drawn, scales the geometry already **in
bone space** (the only place where uniform scaling does not tear a joint) and puts it
where this body's bone is.

## Crowd and collisions

Every NPC is **the same** `Character` + `Locomotion` + `Melee` as the player: the same
inertial model, the same gait, the same leg IK, the same fists. Only the source of the
movement direction differs — a small steering brain instead of WASD. There is no separate
"simplified" code for NPCs.

So that the crowd does not read as clones, each one has their own height and weight (see
above), and on top of that their own speeds, turn rate, stride length, arm swing, stance
width, toe-out, character (`nerve` — will wade into a fight or run away), hurry, caution,
attitude to traffic lights — and one of six colour schemes.

**In the city the same brain gets a map.** `Crowd::setCity` replaces walking in circles
with a pedestrian: a route along the pavements, waiting at the kerb, a gap in the
traffic, getting out from under a car — all of it in `src/game/Pedestrian.*`, see the
section "Pedestrians". The body, controller, gait and fists are the very same: only the
source of the answer to the question "where to step" changes.

**The order within a frame matters:** first the steering behaviour and controllers
(`think`), then pushing all bodies apart (`resolve`), and only then animation
(`animate`). If you animate before resolving collisions, the feet will be planted at a
position that no longer exists, and will slide.

Two levels:

1. **Avoidance is a forecast, not a field.** There used to be a repulsion field of a
   metre and a half here: it switched on when a person was already almost up against
   someone, and every frame pulled now left, now right — the crowd moved like bumper
   cars. Now everyone ahead is first met in the head: two circles on straight lines
   either will meet or will not, `|x − v·t| = R` gives the **time to contact**, and the
   point of closest approach gives by how much they miss. The lateral velocity which by
   the moment of contact turns the miss into `R` (both radii plus 20 cm for the
   shoulders) is the answer — exactly as large as needed, so it does not jitter from
   frame to frame. The horizon is 3.2 s, that is, the step aside begins some five metres
   away. Two who both avoid take half each; the player does not avoid, and the NPC takes
   the whole miss on itself.
   * **The side rule.** By which side the other is already coming from; head on — to the
     right. Both see the same geometry and apply the same rule, so they part on the first
     try: the "pavement dance" is two people with different rules.
   * **Boxes** — a crate, a kiosk, a car across the pavement, a wall — are passed by the
     near edge: the corners are projected onto the path and across it. The choice of side
     is remembered (`passBias`), so that a box in the middle is not passed now on the
     left, now on the right. Stationary and crawling (up to 2.5 m/s) cars are passed the
     same way; a moving one is already the pedestrian's `Dodge`.
   * **Giving way.** A standing person who is being walked at (by the player or a
     passer-by) takes half a step aside — sideways, without turning, by the same
     geometry, but only for someone who will get there within 1.6 s: otherwise a
     standing crowd would shuffle for every passer-by ten metres away.
   * **Not onto the carriageway.** Whoever is not crossing the road does not go out onto
     the asphalt either by avoiding or by stepping aside: the lateral part of the detour
     that leads off the pavement is discarded (braking remains), and the "give way" step
     is towards the pavement.
   * **Queue at the kerb.** If the spot that a person waiting at a crossing is walking up
     to is already taken by someone standing, that someone is the start of the queue, and
     nobody pushes into them.
   * **Smoothly.** The result is not fed to the legs directly but is caught up with
     (`Actor::steer`, 6.5/s, in danger 16/s). The length of this vector is the throttle,
     so a turnaround goes through a slow spot, that is, it is a pivot, not a jerk. The
     brake acts only on forward motion, not on a step aside — otherwise two people in a
     doorway would press into each other at low speed, unable to part.
   * **Stuck — changed their mind.** 2.4 s of pushing without moving: go round the other
     side and take a new route.
2. **Resolution** — bodies as circles in XZ. A pair is pushed apart by the penetration
   depth, **weighted by real mass** — nobody has a privileged mass any more, the player
   used to have 3, now he weighs as much as he weighs, and 100 kg move 50 kg exactly
   twice as hard as the other way round. Velocity directed into the contact is
   **cancelled** — otherwise the body would grind into the wall. Two relaxation passes:
   one is enough for a pair, the second sorts out a heap. World blocks are circle against
   AABB, and a block counts as solid only if it really stands at body height: you walk
   under a high awning.

**A car is a rigid body, for everyone and always** (`src/game/CarContact.*`,
`Crowd::meetCars`). A car used to be three different things: for traffic — a rail with a
box, for the player's car — a box pushing people out by the nearest face, for the crowd —
a wall while it stood still, and a **ghost** as soon as it went faster than walking pace.
A queue creeping up to a crossing passed through the people standing on it, and the
player, who was not in that list at all, passed through any traffic car. Now a car is one
thing: a box in the ground plane that drives and turns, and every car in the street (your
own, traffic, another player's, a wreck) meets every body (player and NPC) with one piece
of code:

* the car body's velocity is taken **at the point of contact**: `v + ω × r`. A car pulling
  out of a side street swings its tail sideways with a speed its centre does not have —
  and the tail catches someone standing on the kerb. For traffic on a rail `yawRate` is
  the path curvature multiplied by the speed;
* the body is **carried**, not damped to zero: only the speed with which the body enters
  the car body faster than the car body moves away is removed (`Character::pushOut` with
  a surface velocity). A bumper at walking pace backs a person up rather than swallowing
  them;
* a fast car travels more than a body width per frame. If the centre of the body is
  already inside, the face it came in through is found by **rewinding one frame of
  relative motion** — otherwise a bonnet at 50 km/h would squeeze a person out through a
  side it never touched;
* a hit is **one** hit: a bumper that arrived faster than 1.2 m/s goes into
  `Knockdown::strike` at bumper height, after which for half a second the car only pushes
  the body out. Traffic used to report a touch on every frame of overlap, and the game hit
  again every frame — a crawling queue took thirty hits a second off the person standing
  in front of it. And velocity on impact is transferred only through the solver:
  "carrying" the body with the bumper and hitting it at the same time threw it twice as
  far;
* someone lying on the road is below the bumper: the car **drives over** them rather than
  pushing them along the street in front of the grille. They feel the wheels, once per
  pass;
* a driver is not pushed out by their own car (`VehicleSense::rider`), and whom exactly
  the player knocked down can be seen from `Actor::hitByRider`, which the wanted system
  reads.

Someone standing in a traffic queue no longer "reports a collision" every frame — they are
simply not inside the car body.

NPCs are registered in the weapon world as capsules, positions are updated every frame —
bullets really do hit them. The `Damage` event brings a flinch (highlight), a knock-back
by impulse and ~4 seconds of fleeing from the shooter. There is no death — health simply
regenerates. But they really are knocked off their feet: the car and a sprinting player
put a person on the ground, and they get up by themselves — see the section "Knockdown".
There is still no full ragdoll: the body falls as a single pendulum, not as a chain of
bones.

### Test

Avoidance works so well that in an ordinary run bodies hardly touch, and the resolution
code would remain untested. So it is tested directly — `tests/crowd_collision.cpp`: a
heap of 8 bodies at one point must come apart, a heavy body must move a light one more
than it moves itself, two identical ones equally, a wall must push out and cancel
velocity, an awning must not get in the way, and 16 bodies in a tight area over 30 seconds
must not produce penetration deeper than a couple of centimetres. (The same test shows
what the forecast gave instead of the field: over the same 30 seconds there were 181 body
contacts instead of 2066.)

```bash
cl /nologo /std:c++17 /EHsc /O2 tests\crowd_collision.cpp src\game\Crowd.cpp src\game\CarContact.cpp src\game\Character.cpp src\game\Physique.cpp src\anim\Locomotion.cpp src\anim\Skeleton.cpp src\anim\Knockdown.cpp src\anim\Melee.cpp src\game\Pedestrian.cpp src\world\Sidewalks.cpp src\world\Roads.cpp src\damage\Wound.cpp src\world\Ground.cpp src\world\Water.cpp /Fobuild\tobj\ /Fe:build\crowd_collision.exe
```

People against cars and people against people — `tests/street_bodies.cpp`. The contact
geometry itself: a body already inside a fast car leaves over the bonnet and not through
the near side; the tail of a car turning on the spot moves at speed `ω·L`. A player
running into the side of a parked car stops at the side instead of passing through; a
driver is not pushed out by their own car. A crawling bumper backs up the person standing
in front of it without dropping them, and an NPC steps out of its way by itself. A car at
32 km/h knocks a person down — with **one** hit, without dragging them along the street
and without their staying inside the car body while on their feet; someone lying down it
drives over rather than pushes. The tail of a turning car pushes a standing person the way
it is moving. And steering: two walking head on part without touching, each to the right,
starting from 4+ m and without a "dance"; a standing person gives the player half a step
sideways without turning; two streams of six people cross at right angles without a single
touch; a car across the path is walked round without ever leaning on the car body.

```bash
cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\street_bodies.cpp src\game\Crowd.cpp src\game\CarContact.cpp src\game\Character.cpp src\game\Physique.cpp src\anim\Locomotion.cpp src\anim\Skeleton.cpp src\anim\Knockdown.cpp src\anim\Melee.cpp src\game\Pedestrian.cpp src\world\Sidewalks.cpp src\world\Roads.cpp src\damage\Wound.cpp src\world\Ground.cpp src\world\Water.cpp /Fobuild\tobj\ /Fe:build\street_bodies.exe
```

How it looks over the long run (the same city as in `city_life`: 14 people and 18 cars,
72 runs of two minutes each, old behaviour → new): people knocked down by cars, 47 hit
frames → 0; frames where a person on their feet stands inside a car body, 142 → 0; about
half as many body overlaps; almost three times fewer reversals of turn direction while
moving (that very "yawing"); almost half as many pointless excursions onto the
carriageway; waiting time at crossings the same.

And the fact that height and weight really do reach all the systems, rather than staying a
number on a card, is checked by `tests/body_size.cpp` — 28 checks, almost all of them
**comparisons of two people**: a rig exactly the person's height and with the same
proportions, weight from height and build, width from volume, the tall one faster and with
a longer stride, the heavy one accelerating worse and turning more slowly, a small body
falling faster than a big one, one and the same shove putting the light one down and not
the heavy one — and above all, **the stance foot does not slide at any height**: what is
measured is not the pose but the position of a mesh bone after skinning, because the pose
was precisely what hid the old bug.

```bash
cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\body_size.cpp src\game\Physique.cpp src\game\Character.cpp src\anim\Skeleton.cpp src\anim\Locomotion.cpp src\anim\Knockdown.cpp /Fobuild\tobj\ /Fe:build\body_size.exe
```

## Knockdown (`src/anim/Knockdown.*`)

A body that has lost its balance is not an animation but a **falling object**: an inverted
pendulum rotating about its own feet. Gravity does the work, the hit only sets the initial
angular velocity, so the duration of the fall depends on the strength of the hit, not on a
clip timer. Nothing is scripted. The pendulum length is **this person's height**, so a
small body reaches the ground noticeably sooner than a big one from the same shove.

**But most hits do not drop a person, and it is interesting why.** A standing person is an
unstable pendulum that stays up by moving its feet. So a hit starts a **race**: the centre
of mass moves away from the support, and the feet run back under it. There is a point on
the ground — the **capture point**, `com + com'/√(g/l)` — where, if you put a foot there
now, the body stops at exactly zero. Got there in time — staggered, took a couple of steps
and walked on; did not — nothing can help any more.

This race is the whole difference between "staggered" and "fell", and it is what decides,
not a threshold constant: a short person has a shorter step and loses the race where a
tall one wins; a beaten person's legs do not carry them, and they fall from a hit that
would only rock a fresh one (`cfg.stepSpeed` is cut by health). And a hit below the knee
starts no race at all — there is nothing to move, the legs are what was taken away.

Hence two entries into the solver instead of one:

* `knock(dv, height)` — "the legs are taken away", no race: a car, a leg sweep, a
  shoulder at full sprint. Exactly what there was before.
* `hit(impulse, height)` — the hit as it is, **as an impulse in kg·m/s**. It is divided
  by this body's mass, so one and the same shoulder puts down 50 kg and hardly moves
  100 kg — and then the race decides, `None`, `Stagger` or `Fall`.
* `trip(strength)` — balance lost without an offender: a kerb, a step, someone lying on
  the asphalt. The impulse is the body's own momentum applied at the ankle, that is, the
  same case as a leg sweep; so at a sprint you fly far, and at a walk you just sit down.

While falling, the body **carries off its own velocity too** (`carryOwnSpeed`), and a
downed person can be hit again: a hit on someone lying shifts them and restarts the timer,
and a hit on someone getting up drops them back.

**Where a person flies is decided by the height of the hit, not by its strength.** The
impulse acts relative to the centre of mass (0.55 of the height), and the sign of the
lever arm decides everything:

* above the centre of mass (a push in the chest, a shoulder on the run) — the head goes
  **away** from the hit, the person falls face forward;
* below the centre of mass (a bumper on the shins, a leg sweep) — the legs are knocked
  forward, and the body topples **backwards, onto what hit it**. That is exactly why a car
  scoops a pedestrian onto the bonnet rather than throwing them flat;
* exactly at the centre of mass — hardly rotates: the person is just pushed, and topples
  slowly, from their own imbalance by then.

The torso, meanwhile, is **in any case carried in the direction of the hit** — which is
why on a bumper hit the feet travel forwards and the shoulders backwards.

**Getting up is not physics but a decision.** Standing up is an intention, so instead of a
pose what is scripted is a **trajectory**: the lean, the depth of the crouch and where the
feet will go. The body rises where the pelvis lay, not where it was knocked down: the legs
are drawn in underneath. The crouch itself is paid for by the knees — the pelvis lowers,
and both leg segments tilt by `phi`, where `(L1+L2)·cos(phi) = reach − crouch`. Without
this the feet simply go through the floor in the last half metre.

**One important geometric detail.** The body rotates about a horizontal axis, so its local
X always stays horizontal, while local Z turns from "forward" into "down" (face down) or
"up" (on the back). So any limb movement along Z has to be **damped as the body lies
down**, otherwise the hands of a falling person end up half a metre under the asphalt. The
arms are therefore spread **sideways** the more, the flatter the body lies.

All the pose channels (spine, head, shoulders, elbows, hips, knees) go through the same
critically damped springs as the gait — a change of phase is a change of intention, not a
jump.

**Wiring.** `Character::setDown()` — the controller hands the body entirely to the solver
while it is on the ground, and the solver returns the position through `teleport()`. If
someone lying down is pushed (crowd, car, wall) — the shift is transferred to the rotation
axis, the body moves as a whole. What knocks down: a car (`Crowd::meetCars`, any, at
bumper height), anyone who ran into you (`Crowd::resolve` computes a real impulse
`mass × closing speed` and passes it to `hit`), and fists (`Crowd::resolveFight`).

### Test

`tests/fall_and_rise.cpp` — a shove ≠ a fall, fall time from the strength and height of
the hit, the body lies **on** the ground (the test names the deepest bone — that is how it
caught the hands and the toe under the asphalt), lies stretched out rather than folded,
gets up where the pelvis lay, fall direction from the height of the hit, frame rate
independence, the body moving when a downed one is pushed, and sliding down a slope
(clothing holds by Coulomb, the excess is the slope). The race for balance is checked by
`tests/body_size.cpp` (one shove, two weights) and `tests/melee_fight.cpp` (does not drop
a fresh one, drops a beaten one).

```bash
cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\fall_and_rise.cpp src\anim\Knockdown.cpp src\anim\Skeleton.cpp src\game\Character.cpp src\game\Physique.cpp /Fobuild\tobj\ /Fe:build\fall_and_rise.exe
```

## Fighting (`src/anim/Melee.*`)

A punch is not a clip either. It is a hand travelling to a point, and a torso turning
further to put its weight into it. Everything interesting follows from that:

* **how far you reach** is your arm. A tall person hits from where a short one cannot
  reach, and the short one has to close the distance first;
* **how fast the fist flies** is strength per arm mass: `√(strength_per_kg × height)`. A big one
  hits harder and slower, a light one faster and weaker;
* **how heavy it lands** is the effective mass behind the knuckles times their speed. A
  jab is the arm. A cross is the arm with a turn of the shoulder. A hook is the arm with
  the whole torso, which is why it is slow, short and the one that puts people down.

Three punches, a block and that is all:

| | weight behind the punch | reach | fist speed | impulse (75 kg) |
|---|---|---|---|---|
| jab | 3.2 % of mass | full | ~12 m/s | ~40 N s |
| cross | 7.0 % | full | ~11 m/s | ~80 N s |
| hook | 12.5 % | 80 % (the elbow does not straighten) | ~7 m/s | ~90 N s |

**There are no damage figures in the module.** The layer hands out a fist with a position,
velocity and effective mass, and the world turns that into an **impulse** — the same
currency `Knockdown` already accepts from a bumper. A punch and a "Škoda" differ by two
orders of magnitude, not by the code they go through.

Hence an important consequence, and a correct one: **one punch does not put down a healthy
person**. 90 N s on 75 kg is 1.2 m/s for the centre of mass, and the race for balance is
lost from about 2.3 m/s. The person is rocked, takes a couple of steps and stands. What
puts them down is that a beaten body **does not manage to move a foot in time**: health
cuts `stepSpeed`, and the same hook that only rocked a fresh one wins the race against a
tired one. At zero health the legs give out altogether.

**The block** is an honest trade: it holds ~70 % of the impulse and all of the knockdown,
but you cannot punch out of it, and it works only against someone in front of you.

**A layer on top of the gait.** `Melee::update` runs **last**, on the finished pose, like
the aim layer: it reads the shoulder where the gait put it — with breathing, step and
lean. It does not touch the pelvis and legs at all, so under a punch the body keeps
walking, and the leg IK below stays untouched. The torso turns further through springs,
and the chest arrives a beat later than the hips — that is the kinetic chain, and so a
punch thrown off lost balance weighs nothing.

**NPCs fight by themselves.** Each one has a `nerve`: having been hit in the face, they
either wade in to answer or run away — character, the difference in weight and how much is
left of them decide. In a fight they keep the distance of their arm, punch with a ragged
rhythm and hold the block between punches. Sometimes two start up on their own. Whoever
has fallen is not hit.

**Wiring.** `Crowd::resolveFight` is called **after** `animate`, for the same reason that
`resolve` comes after `think`: the pose delivers the punch, so the pose has to exist. The
player arrives there from the street — he is not in the crowd, but his fist is the same.
What he is hit for comes off the `playerHealth` it is given; it returns nothing, so that the
same blow cannot be taken off a second time outside.

**Whose fist it was.** `Crowd::punches()` lists every blow of the last `resolveFight`: who
threw it (`by`, 0 is the player), who took it, the health it cost and whether it was the
last of it. The crowd fights among itself, so a health bar that went down is not evidence
against the player: `reportFists` (`src/game/FistCrime.h`) tells the police only of the
blows that are his.

### Test

`tests/melee_fight.cpp` — 39 checks: the fist goes out to arm's length and comes back, a
jab is faster than a hook, a hook is heavier than a cross, a hook is shorter, impulse in
tens of newton-seconds (not thousands), a big one reaches farther and hits heavier and
slower, 30 fps against 240, a punch finds a body and does not find air, a block cuts the
damage and does not let you fall, a fresh one stayed up — a beaten one fell, two fight and
one of them gets the worse of it, and sixteen people remain people for twenty seconds and
do not fall through the asphalt.

```bash
cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\melee_fight.cpp src\anim\Melee.cpp src\anim\Knockdown.cpp src\anim\Locomotion.cpp src\anim\Skeleton.cpp src\game\Crowd.cpp src\game\CarContact.cpp src\game\Character.cpp src\game\Physique.cpp src\game\Pedestrian.cpp src\world\Sidewalks.cpp src\world\Roads.cpp src\damage\Wound.cpp src\world\Ground.cpp src\world\Water.cpp /Fobuild\tobj\ /Fe:build\melee_fight.exe
```

`tests/fist_crime.cpp` — two strangers fight, and one kills another, next to an unarmed
player and nothing is reported; the player's own punch is still an assault, a murder, a
policeman hit and a policeman killed. Run it with `node tools/phys/ctest.js fist_crime --wx`.

### Low frame rate and NaN (`tests/slow_frames.cpp`, `tests/state_guard.cpp`)

All the "living" movements rest on the springs `Spring1`/`Spring3` from `core/Math.h`.
Their step is exact: it is the closed-form solution of the equation over `dt`, not a
velocity increment. The increment (`vel += a * dt`) is stable only while
`omega * dt < 0.83`: a 5 Hz spring in the soldier's hips swung up below 38 frames per
second, went off to infinity and became NaN. From there such a fist "reached" the player,
because any comparison with NaN is false, and from the player the NaN went into the
camera, the weather and the exposure. Write a new spring through `Spring1`, and write
rejections in contact checks as `if (!(dist < r)) return`, not
`if (dist >= r) return`.

The second line of defence is `game/StateGuard`: after every stage of the frame it checks
the player, the crowd, the camera and the weather, returns whatever broke to its state at
the start of the frame and writes to `state_guard.log` after which stage and to whom it
happened. No file means nothing broke. If it appeared, look for the bug in the named
stage.

```bat
cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include tests\slow_frames.cpp src\anim\Melee.cpp src\anim\Knockdown.cpp src\anim\Locomotion.cpp src\anim\Skeleton.cpp src\anim\Jump.cpp src\game\Crowd.cpp src\game\CarContact.cpp src\game\Character.cpp src\game\Physique.cpp src\game\Pedestrian.cpp src\world\Sidewalks.cpp src\world\Roads.cpp src\damage\Wound.cpp src\world\Ground.cpp src\world\Water.cpp /Fobuild\tobj\ /Fe:build\slow_frames.exe
cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /Gy /I%VULKAN_SDK%\Include tests\state_guard.cpp src\game\StateGuard.cpp src\game\BodyHeat.cpp src\render\Camera.cpp src\world\Weather.cpp src\world\Wind.cpp src\anim\Melee.cpp src\anim\Knockdown.cpp src\anim\Locomotion.cpp src\anim\Skeleton.cpp src\game\Crowd.cpp src\game\CarContact.cpp src\game\Character.cpp src\game\Physique.cpp src\game\Pedestrian.cpp src\world\Sidewalks.cpp src\world\Roads.cpp src\damage\Wound.cpp src\world\Ground.cpp src\world\Water.cpp /Fobuild\tobj\ /link /OPT:REF /OUT:build\state_guard.exe
```

## Car

Three layers, each knowing nothing about the layer above: `Engine` (the motor on its own)
→ `Drivetrain` (clutch, gearbox, differential) → `Chassis` (four wheels on springs and
the car body between them) → `CarPlay` (everything that makes it a game object). A cold
motor has thicker oil — viscous friction grows, and the same throttle when cold pulls
weaker not only because of the mixture. The turbo is spun by the **exhaust**
(`cylinderFill ×` revs), not by the throttle position: a part-open throttle at 4000 rpm
gives boost, a fully open one at idle does not.

**The chassis is not "a car drives forward" but six degrees of freedom.** Every force is
applied **at the point where it really acts**: spring and tyre at the contact patch, aero
at the axles. So weight transfer under braking, roll in a corner, understeer on the
throttle and a handbrake slide come out by themselves, and none of them exists in the code
as a separate case.

* **Spring stiffness is not typed in by hand.** The ride frequency is set (1.35 Hz front,
  1.5 rear) and `k = m·(2πf)²` is computed from the mass on the corner. So the car stays
  sensible at any mass, and the top mount of the strut is placed so that under static load
  the centre of mass ends up exactly at `cgHeight` — spawning does not turn into a drop
  test of the dampers.
* **The anti-roll bar** works on the **difference** of compression across an axle: it adds
  load to the loaded (outer) wheel and takes it off the inner one. That is the very knob
  used to balance a car.
* **The tyre** is the Pacejka formula on longitudinal slip and on slip angle, then both
  forces are clipped by a single **friction circle**: the contact patch has one grip
  budget for everything. Plus **load sensitivity**: the harder a tyre is pressed, the less
  it gives per newton — hence weight transfer always costs total grip.
  `GroundFeel::sink` lowers the patch into sand; a crate above the crust stays a crate.
* **Lateral force builds up with distance travelled, not with time** (relaxation 0.45 m)
  and is limited by what can physically cancel the corner's lateral velocity in a step.
  Without these two things a stiff tyre at low speed rings at the step frequency.
* **The wheel is integrated semi-implicitly**: tyre stiffness and brakes go into the
  denominator. Explicitly they are so stiff that in one step they drag a 0.9 kg·m² wheel
  through the whole working slip range.
* **The brakes are set so that they can lock a wheel** (6–8.6 kN m on both axles). Whether
  it locks or not is decided by the tyre model, not by a limiter: from 100 km/h the sports
  car stops in ~41 m, and that is a result, not a constant.
* The step is fixed, 240 Hz with the frame chunked, so at 30 and at 240 fps the car drives
  the same.
* **The patch normal comes from the terrain.** The height under each wheel was already its
  own, but the spring and the tyre pushed vertically, so a car on the beach tilted and
  stood: gravity had no component down the slope. Now the normal is computed by central
  differences of the same height function (and of crate lids). The strut intersects that
  plane, the force goes along the normal. A tightened handbrake holds a ten per cent
  slope, neutral rolls by itself.

**Car body against the world is a rectangle in XZ by the separating axis theorem**, not
"does a corner of the car body lie inside a box". A post thinner than the car fits between
the corners, and a corner test lets it straight through — exactly that happened with the
awning's props. The vertical is not touched at all: ground and kerbs are the suspension's
business, otherwise the car body and the springs start fighting over the same top face and
the car rattles on a kerb. Height is checked separately, so the car drives under a high
awning and runs into a wall.

**Wiring is at exactly the same points as for the other modules.** `Weather::traction()`
goes into `Vehicle::setGrip` (on ice the launch is three times slower), the wind into
`setWind`, the props into `setBlocks` as the same list of boxes as for the crowd, the car
body updates its AABB in `TestWorld` every frame, so bullets really do hit the car
(`Surface::ThinMetal` — they go through the doors). The crowd is pushed apart by the car
body **after** `Crowd::resolve` and **before** `animate` — for the same reason the crowd
itself is arranged that way: the feet must be planted at the final position.

**The camera does not know it is following a car.** `CarPlay::cameraState()` hands the
same spring boom an ordinary `CharacterState`, only with the car's speeds: `speedNorm` is
computed from 30 m/s instead of 6, so the FOV opens up under acceleration by itself. Only
the boom length changes — 7.5 m for the car instead of 3.4.

**The speedometer is the chassis, not a picture.** At the wheel the HUD draws a cluster: a
speed needle (0–240 km/h), a rev needle up to the limiter, the gear, ABS / TCS / ESC
lamps. The needle angle is computed from the same `speedKmh` and `engineRpm` that
`Vehicle` already has. The same numbers are on the «Мир» tab in the dev panel.

**The car mesh is lofted from the same `ChassisSpec` the physics is computed with.** The
seven car bodies (hatch, hot hatch, sports car, muscle car, rally, van, electric) differ
not by separate models but by numbers: the van is tall and wallowy because it has a high
`bodyHeight` and centre of mass, not because a different silhouette was drawn for it.

### Driver

At the wheel sits **the same character and the same mesh**, just with a different bone
palette. `src/anim/Seated.*` is a separate small solver, not the gait with the legs
switched off: in `Locomotion` the body is derived **from the feet**, while seated the
problem is the reverse — the pelvis is nailed to the seat, and four limbs have to reach
three fixed points (the wheel, which turns, and two pedals).

* **The cockpit is computed from the chassis specification** (`cockpitFor` by `cgHeight`,
  ground clearance and width), so the low sports car and the tall van seat the driver
  correctly without manual fitting. The steering wheel mesh, the hands and the seat read
  one and the same structure — they cannot drift apart.
* **The hands are on the rim by construction**: the grip point is computed from an angle
  on the rim, and the same angle is subtracted in the steering wheel matrix. But only up
  to ~60°: beyond that a real driver shuffles their grip rather than twisting a shoulder,
  so the angle is clamped — otherwise IK silently hits the arm's limit and the palm comes
  off the rim.
* **The body is thrown by the car's real acceleration**, not by a "braking animation":
  `m_accel` is converted into the car body's frame, passes through a spring and turns the
  pelvis, spine and head. The sign matters: braking means acceleration backwards, the
  torso is thrown **forward**.
* The skeleton root is placed in the car body frame, so the driver gets the car's roll and
  pitch for free, without a single line about roll.
* The eyes lead into the turn — the same idea as in the gait.

### Skid marks and smoke

Both effects take `WheelState::skid` — the very number the tyre model has already
computed. This is not a "speed effect" but physics drawing itself: rubber is laid down
only where the patch really went past the limit, and the smoke is thicker the harder it
was driven there. Ring buffers — the old fades by itself, nothing grows without limit. The
marks are drawn with **their own** flush with a depth test: they lie on the ground, while
the debug overlay is deliberately drawn on top of everything.

### Test

`tests/seated_pose.cpp` — 21 checks of the pose: hands exactly on the rim (including with
the wheel turned over and the car rotated), feet on the pedals, head under the roof, knees
bend up, elbows down, braking throws the chest forward, a turn sideways. It was this test
that caught two defects that looked fine in a screenshot: the crown of the head a
centimetre into the roof and a torso leaning back under braking.

```bash
cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\seated_pose.cpp src\anim\Seated.cpp src\anim\Skeleton.cpp /Fobuild\tobj\ /Fe:build\seated_pose.exe
```

`tests/vehicle_chassis.cpp` — the chassis plus car body contacts: static ride height and
weight distribution, 0–100 for three cars, braking distance and weight transfer to the
nose, steady-state cornering, handbrake slide, frame rate independence, hitting a wall and
driving up a kerb, launching on ice, a slope under the wheels (car body tilt, patch
normal, neutral rolls, handbrake holds), and separately — a hit is a point on the nose,
pressing against a wall is rest, a corridor is two slides. Water: a dry hull holds ~45% of
the draught, a ford up to the hubs can still be driven and does not stall the motor, after
`floodTime` the cabin fills with water and the car sinks, the current carries a floating
car body, the grille under water is a wet intake.

```bash
cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\vehicle_chassis.cpp src\vehicle\Chassis.cpp src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp /Fobuild\tobj\ /Fe:build\vehicle_chassis.exe
```

## Damage and destruction (`src/damage/*`)

Five things that in life happen with one impact, and so live side by side in the code too:
the car body dents, parts are torn off, glass breaks, tyres are punctured and a barrier is
knocked down. Spreading them over five systems would mean answering one and the same
question five times — **where exactly did the hit land**.

The module's only currency is **joules**. Not "damage", not per cent: the chassis already
computes the effective mass and closing speed at a contact, the weapon already knows how
much energy a bullet has left. Nothing is recomputed or made up at the seam.

### Dents are a field, not another mesh (`Deform.*`)

A wrecked car is the same mesh with a few craters pressed into it. `DentField` stores up
to 40 dents: point, direction and depth **in the car body's frame**, with smooth falloff
around. Any vertex asks the field where it has been moved, and the answer is continuous —
panels never tear along a seam, as happens with per-pixel or per-triangle damage.

Two properties matter more than the shape of the falloff:

* **Plasticity.** A dent does not straighten itself, and a repeat hit on the same spot
  **deepens** the first rather than putting a second identical one next to it. So a wall
  you poke again and again ends up crumpling a wing instead of covering it with identical
  pits. Only the *additional* metal travel is paid for: two hits at 20 km/h are not one
  hit at 40.
* **Boundedness.** Steel folds, it does not flow: deeper than `maxDepth` a panel has
  nothing to give, and the remaining energy must go somewhere else — into the body's
  velocity or into tearing the panel off. That decision is made by `VehicleDamage`, not by
  the field.

Depth from energy is an exponential `maxDepth·(1 − e^(−E/(k·S)))`. It is the shape that
matters: the first joules fold metal easily, the last hardly move it, because the crumple
zone is already compressed. A linear law would mean that a hit at 100 km/h goes right
through the car. The crumple zones are set by geometry: the nose and tail fold by 30 cm,
the cabin by 13, the roof by 6.

A quarter of the travel is not a fold but a **wrinkle**: a deterministic hash of the
vertex position, so it does not crawl on every mesh rebuild.

### What a crash does to a car (`VehicleDamage.*`)

One class holds five states, and they are not independent — the same hit that folded a
wing opens a door, bursts the tyre under it and pulls the steering off.

* **Panels** — bumpers, bonnet, boot lid, doors, mirrors. Each has its own strength, its
  own hinge and three states: on the car → hanging → torn off. The interesting one is the
  middle: a hanging door swings **on the car's own acceleration** (flies open under
  braking, slams shut on the throttle — decided by the sign of the hinge axis), bangs
  against the stop, wears out at speed and finally tears off by itself.
* **Glass** does not dent — which is why it is not in the dent field. It is whole exactly
  up to the moment it stops being whole: laminated glass takes two or three holes, and
  then gives up the whole pane at once. A frame bent by 5.5 cm knocks out glass nobody
  shot at.
* **Tyres.** A puncture is a **leak**: the wheel goes down while it is being driven on,
  and the faster it is driven, the faster. A cut from a kerb is an immediate burst. A flat
  wheel is not a special case: it is a wheel of smaller radius, with less grip and six
  times the rolling resistance (`WheelState::inflation`). The car's pull towards the
  punctured wheel **does not come from anywhere** — it is not in the code: one corner
  simply rolls more heavily than the other three.
* **Motor.** A hit on the nose goes through the radiator into the block: first steam, then
  power loss with misfires, then a stop. In the chassis this arrives as an **input** (less
  throttle, ignition off, steering off centre), not as a correction to the result — the
  physics does not know at all that something is broken.

### Debris (`Debris.*`)

A torn-off door, windscreen glass and pieces of a broken fence are one and the same
problem: a small box tumbles to the ground and stays there. The solver is deliberately
**per-corner**, eight contacts per piece, not a sphere at the centre: that is what makes a
door lie down flat, rock and come to rest, rather than roll away like a ball. Lying on a
face is a stable state that comes out of the arithmetic, not out of a rule.

A pool of fixed size, old asleep ones are evicted first, glass fades by itself after a few
seconds. Pieces are blown by the same wind as everything else.

### Barriers (`Breakable.*`)

A destructible barrier is three things at once, and they must change **at one and the same
moment**: a piece of material with a strength reserve, a solid that the car, the crowd and
bullets collide with, and a heap of debris once it has stopped being the first two.

So `BreakableWorld` itself implements `IBarrier`, which the chassis asks **inside** its
collision solver: "will this block survive me?" — the answer destroys the barrier on the
spot, and the car drives through empty space. If the solid outlived the barrier by even
one physics sub step, the car would bounce off a fence it had just knocked down. The game
is told about this by a single callback, because the solid lies in several lists at once,
and only the game knows which.

The materials are calibrated against one landmark: 1.5 t at 30 km/h is ~52 kJ, and that
much must knock down a wooden fence, fold a guard rail and **lose** to a concrete block.

### The width of a hit comes from the obstacle, not from the energy

The one number that most affects what a crash looks like: `BodyImpact::radius` — the
contact width, taken from the **face of what was driven into**. A post passes everything
through one point, a wall spreads the same energy over the whole nose. This cannot be
derived from the energy, and without this number a fence "blankets" the headlights, and a
bollard leaves the same dent as a concrete block.

This gives for free things that would otherwise have to be written as separate rules:
hitting a wall at 25 km/h — a wide shallow fold across the whole front and **both
headlights smashed**; the same hit into a bollard — a narrow deep crater between the
headlights, and **both intact**; driving through a plank fence — a wide 7 cm dent and not
one broken headlight.

### Headlights and lamps (`LampGeom`)

A lamp is three things in one place: a lens that is drawn, a box that gets hit, and light
that it casts. A broken headlight must stop shining in the same frame in which it stopped
being lit, and nothing in the engine should have to arrange that by hand.

Lamp glass does not dent: it is whole until the metal around it folds. The rule is the
same one that knocks out a side window because of a bent frame — `depthAt(lamp position)`,
plus a direct hit. At night this shows at once: the right headlight shot out — and the car
drives on the left one alone.

The brake lights are the only lamp on the car that obeys the controls: `CarPlay` already
knows that the driver is on the pedal. By day the lens **is lit but casts no light** —
twenty watts of red against the sun do not light the road, and the lamp gets into the list
of light sources only once it has got dark.

### Corners (`TyreDamage::camber`, `lost`)

A hit on a wheel above 18 kJ knocks the geometry out, above 62 kJ tears off the hub.

Camber is not cosmetic. A tilted tyre pushes sideways **towards the lean** (camber
thrust), even when driving dead straight: `fy += mu·N·0.55·camber`. So after a crash the
car does not drive straight however you hold it — and that is one line in the tyre model,
not a "pull" written on top. No wheel — in its place is a bare hub: radius 0.42 of the
original, grip 0.14, rolling resistance ×26.

### Bare metal

Paint does not fold. Deeper than a couple of centimetres of travel it is stripped off the
fold, and under it is steel with primer — `DeformMesh::refresh` blends the vertex colour
into grey with a deterministic grain. Without this, the smooth deformation of a perfectly
painted panel reads from some angles as a glint rather than as damage.

### Debris knocks people down

A piece of fence flying at head height drops a person **on the same terms as a car**: the
same fall solver, from the height at which they were reached. The threshold is 80 J, so
that a shard of glass drops nobody. Having bounced off a body, a piece loses almost all
its speed: otherwise one throw would lay out the whole street.


### Wiring

Nothing new is introduced for the sake of this module:

* `Vehicle::impacts()` — what the car body **hit** during the frame, in joules (effective
  contact mass × closing speed). A head-on hit dents, a glancing one scratches.
* `Vehicle::contacts()` — what the car body is **touching** right now: rest, sliding or
  that same impact. Corners sitting in a box go as separate points, SAT is still one per
  block. Traffic writes here through `noteContact`, not as a second impact.
* `WeaponEventType::Impact::value` — the energy the bullet has left. The same currency.
* Explosion → `blast()`: glass outwards, nearby wheels, panels away.
* A detached panel → `DebrisPiece` with the car's velocity, drawn with **its own** mesh by
  the debris transform (`meshId` tells the others not to draw a box on top of it).

### Geometry by part (`src/game/CarBody.*`)

The car body used to be a single loft inside `CarPlay.cpp`. It was bound to fall apart on
the day it became able to fall apart itself: a bumper that flies off must be a separate
mesh with its own axis, and burst glass a pane, not a strip of triangles in the middle of
the roof.

Everything is built **in the car's own frame** — the one that `DentField` crumples — so a
deformed panel is that same panel with all its vertices run through `displace`, and
nothing needs to be transformed twice.

Two shapes are at work: a loft (cross-sections along the length — that is the shell) and a
**cut-out** of the same loft by (z, angle), raised by a centimetre and given thickness.
The bonnet, the door skin and the windscreen are one and the same cut-out of one and the
same surface, so they lie **on** the car, not next to it, for any `CarKind` and for free.
The glass and the damage model read one `paneSpan` table — what you shoot at is what you
see.

The meshes of deformable parts lie in dynamic vertex buffers and are rebuilt **only when
the dent field has changed**: an intact car costs nothing, and a wrecked one costs one
pass over a few hundred vertices at the moment of impact. Normals are recomputed from the
deformed triangles: a dent with the old normals reads as a sticker, not as damage.

### Test

`tests/damage_engine.cpp` — 102 checks on numbers that the compiler will not check and the
eye cannot judge from a screenshot: by how much a hit at 30 km/h folds the nose, whether a
second hit deepens the first, in how many seconds a shot-through wheel goes down, whether
a car with a punctured front wheel pulls **left** when coasting, whether a hanging door
manages to tear off by itself, whether a door settles on the ground and stays lying there,
whether a hit into a wall breaks both headlights where a bollard breaks neither, whether a
bent corner drags the car off straight, and whether a wooden fence loses to a car that
concrete is too much for.

```bash
cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\damage_engine.cpp src\damage\Deform.cpp src\damage\Debris.cpp src\damage\VehicleDamage.cpp src\damage\Breakable.cpp src\vehicle\Chassis.cpp src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp /Fobuild\tobj\ /Fe:build\damage_engine.exe
```

`tests/damage_view.cpp` — the same, but as a picture: the car accelerates, its glass, a
wheel and the right headlight are shot through, it breaks through a fence and runs into
concrete, then the sun sets - and it meets the last frame on its left headlight alone. Six
BMPs and a status line for each. It deliberately **does not link** anything from
`src/anim`, `src/game` (except `CarBody`) and `src/world`: a visual test living in one
process with half the engine reports that the engine started, not that the thing under test
works — and when someone else's module is mid-edit, it does not report even that.

```bash
cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include /DUNICODE /D_UNICODE /DPM_SHADER_DIR=L\"C:/projects/person/shaders/\" tests\damage_view.cpp src\core\Window.cpp src\gpu\Vk.cpp src\gpu\Gfx.cpp src\render\Renderer.cpp src\render\RtEffects.cpp src\gpu\RayScene.cpp src\render\ShaderUtil.cpp src\render\PostFX.cpp src\render\IBL.cpp src\render\Textures.cpp src\render\SSAO.cpp src\render\Shadows.cpp src\render\Png.cpp src\render\Jpeg.cpp src\game\CarBody.cpp src\damage\Deform.cpp src\damage\Debris.cpp src\damage\VehicleDamage.cpp src\damage\Breakable.cpp src\vehicle\Chassis.cpp src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp /Fobuild\tobj\ /Fe:build\damage_view.exe /link user32.lib gdi32.lib
```

In the game itself: `-wreck` starts the car already wrecked, `G` repairs it and raises the
barriers back, `F12` (and `-shot <seconds>`) saves a frame **from the swap chain** — what
the renderer drew gets into the file, whatever lies on top of the window.

**`-shot` is reproducible.** A screenshot run goes at a fixed step of 1/60 and does not
listen to the mouse — otherwise "the frame at second 3.0" turns out to be a different
frame every time: another camera, another step phase, other traffic — and subtracting two
such frames is meaningless. The mouse was the main cause here: it is captured, so the
camera was aimed by wherever it had been moved during the run. Now two runs with the same
flags match pixel for pixel (max 3 out of 765 on the channel sum — the remainder of
exposure adaptation and dithering), and the difference from any change is visible by
direct subtraction. `-realtime` brings back the old behaviour.

## Traffic (`src/world/Roads.*`, `src/game/Traffic.*`)

The seventh engine: a city where other people's cars drive. Like the rest, it knows
nothing about the character, the crowd or the player's car: it is given circles with
identifiers and returns what it ran into.

It is split in two along the same line as the water: **`Roads`** is the graph, the lane
geometry and the traffic light cycles (only `Math.h`), **`Traffic`** is the drivers. The
rendering of each is moved into a separate file (`RoadsRender.cpp`, `TrafficRender.cpp`),
so all the driving builds and runs headless; see the test below.

### A lane is not stored, it is computed

A road is an **edge** between two **nodes** with a number of lanes in each direction.
A lane has no vertices and no spline: it is three numbers, `LaneRef{edge, direction,
index}`, and its geometry is computed from the positions of the two nodes at the moment
of asking. Everything else follows from this:

* a car is a **scalar on a straight line**: a `LaneRef` plus the distance travelled along
  it. Not a point that then has to be matched to the road;
* a hundred cars asking "where am I" sixty times a second cost nothing;
* a road is moved by moving a node.

Lanes are numbered **from the centre line outwards**: index 0 runs next to oncoming
traffic and is also the overtaking one, the highest index is by the kerb. Traffic keeps to
the right, so "pull out to overtake" is `index - 1`, and "return to your lane" is `+ 1`.

A straight lane and an arc through a junction are **one and the same shape** (`PathSpan`,
a quadratic Bezier). So a left turn across a junction is nowhere a special case: the same
code drives both along a lane and along an arc.

The excess at a node is cut off: lanes end `radius` short of the centre, and the asphalt
inside belongs to all branches at once; that is where the stop line is.

### Traffic lights

A junction has one phase per axis: while one axis has green, the other has red, and
between them there is amber and an **all-red** (1.8 s), so that whoever has already turned
has time to get through. The cycle is short (8 / 2.4 / 1.8 s): a block is 60–70 metres,
and a long green has time to build up a queue on the cross axis that backs up into the
previous junction.

Traffic lights are not placed everywhere, only where they are needed: three or more
branches **and** at least one multi-lane road. A T-junction of two single-lane streets
stays unsignalled, and that is a separate piece of code, which is the reason it exists
(see "priority" below).

Amber is not decoration but a window in which the driver makes a decision: can I get
through, and if not, can I stop in time. Whoever can do neither chooses; roughly every
eighth one (`recklessFrac`) chooses wrong.

### The longitudinal model: IDM

Speed is computed by the Intelligent Driver Model. One formula gives free flow, driving
in traffic, a smooth stop at a red and a queue that sets off from the head, and all this
only because every time it is fed "the gap to and speed of whatever is ahead". So in the
engine **a red light is a standing car**, a crashed car is a standing car, and a person on
the road is a very slow car. There are no special cases for any of them.

A car stops with its **nose** at the stop line, not its centre: a junction is several
metres wide, and a car frozen astride its own stop line stands in the way of the very road
it is waiting for.

### Who is ahead

Queues are built per lane anew every frame, so a driver looks only at their own lane and
at the one they are turning into. A car that has already entered a junction is listed in
the queue of **the lane it left**, at a distance beyond its end; so "someone ahead in the
junction" is found by the same scan as "someone ahead in my lane", and this code does not
need to know about junctions. A car in the middle of a lane change is listed **in both**
lanes: for everyone behind, it is in both.

### Overtaking

The driver gets fed up: while there is someone ahead who is slower than them and close,
`patience` builds up, and after a second or a second and a half (aggressive ones sooner)
they move to the overtaking lane if there is a window there. The window is computed for
**the whole lane change**, not its start: someone catching up from behind at 8 m/s eats
twelve metres while we move sideways. The driver gives the clear road back: they move to
the right when it is clear ahead.

A lane change is a lateral offset that travels to the end and **becomes** the new lane;
the steering wheel and body turn further by the rate of that offset, so an overtake is
visible from the car, not only from its trajectory.

### Junctions: three rules, zero random crashes

1. **Lane discipline.** Right turns are made from the rightmost lane, left turns from the
   leftmost. This is not politeness: otherwise two cars from one approach leave along arcs
   that cross in the middle of the junction. On a bend in the road (a node with two
   branches) lanes are, on the contrary, preserved; otherwise both would merge into one.
2. **"Look before you pull out".** Green says that the cross axis has been stopped, not
   that the junction is empty. Before pulling out, the arc is compared with the arcs of
   those already inside (and of those who decided to go in the same second): if they
   cross, we wait.
3. **Do not enter where you cannot leave.** If there is no room beyond the junction for
   the length of the arc plus a car, the car waits before the stop line. Without this the
   queue parks a car in the middle of the junction, and the next green on the other axis
   drives straight into it.

At an unsignalled junction priority by arrival is added to this: a car claims the junction
before entering and releases it on exit.

### Giving way to a pedestrian

A crossing lies **on the stop line**, the same place where the lane ends. This is not a
coincidence but the reason giving way did not become separate code: a car braking before a
red and a car braking before a crossing stop at the same point, and both do it with one
line: "a standing car ahead". The only difference is the offset: before a traffic light
they stop with the nose almost on the line, before an occupied crossing a metre and a half
further back, because people are about to walk on the white stripes, and a bumper parked
on them would have to be walked around.

There are three rules, and each answers its own question:

1. **The crossing on my approach is occupied**: I stop, however late I noticed it. That is
   what brakes are for.
2. **Someone is standing at it and is about to walk**: I give way if I can still stop
   calmly, and only where there is **no one else to decide it**: at a signalled crossing
   the order is already assigned by the light, and a driver braking on green for everyone
   standing at the kerb is not politeness, it is a traffic jam.
3. **The crossing is on the road I am turning into**: I give way to a waiting person too:
   the same green that sent me into the turn is a green man for them. And **without
   entering the junction**: a car frozen in the middle of a turn blocks the road it left
   as well. But if someone steps onto the crossing when the turn has already begun, the
   car stops right in the junction; the alternative is worse.

A person who ends up on the carriageway **not** at a crossing (ran from a fight, fell, is
walking around a crash) does not fit this scheme and should not: drivers already see them
as a circle in the corridor ahead of the bumper, by the same mechanism that was written
for the player and their car.

### A driver is not a servo

Two delays, and they are different things. The **pedal** moves at human speed
(`accelLag`), so a car does not go from zero to full acceleration in one frame. And
**reaction**: a standing driver sets off not at the moment the one in front does, but
their own 0.35–1.05 s later (aggressive ones sooner). That is exactly why a queue at a
green pulls away **as a wave**, not as a block, and the fourth car gets through the
junction while the eighth does not.

Neither delay **affects braking**. A driver who is slow on the brake is a driver who will
drive into something, and that is a different sort of realism.

Grip (`setGrip`) comes from the weather: the same number the character's feet and the
wheels of the player's car get. In rain the desired speed drops, the following distance
grows (distance, not reflexes; that is what real people do) and the permitted lateral
acceleration in a turn drops.

### A crash is going off the rails

While all is well, a car is a scalar on a lane. At the moment of impact it stops being
one: it gets a velocity and an angular velocity from the lever arm of the impact, and from
then on moves as a free body. Locked wheels hold `μ g cosθ`, the same Coulomb as a shoe
sole and a lying body: on dry asphalt that is ~0.78 g, times weather × `feel.traction`,
and on ice the same crash travels further, and on a slope the rubber cannot hold,
downhill. `GroundFeel::sink` sets the box down into sand, not onto the crust. Height is no
longer `cgHeight` above zero: the box sits on the same ground function as feet and tyres,
otherwise driving out onto the beach hangs in the air.

It also **stays** in the queue of its lane, with zero speed. So nothing special had to be
written for "drive around the crash": a queue builds up behind, the drivers get fed up,
and they go around using the same overtaking code. A crashed car is additionally visible
to everyone as an obstacle in the corridor ahead of the bumper; that is for when it has
been spun sideways or thrown into a junction.

Collisions are computed as OBB against OBB in the ground plane (SAT on four axes): a car
is twice as long as it is wide, and a circle in its place lies exactly where the touches
in a queue happen. A light nudge is separated positionally, a hit with a closing speed
above 2 m/s is already a crash, for both cars.

**The player's car is a box too** (`TrafficObstacle::halfLength/halfWidth/fwd`).
It used to be given to traffic as a circle with a radius of one and a half widths: at the
doors it is a metre wider than the car, at the bumpers half a metre shorter, that is, it
lies exactly where cars touch. Traffic "crashed" into the player's car standing half a
metre away, and did not notice its bumper in its own. Now it is the same rectangle as
between traffic cars (`Traffic::collideBox`). And a touch below crash speed no longer stays
on the traffic side only: before, the traffic car moved back along its rail, while the
player's car simply drove through a standing one at low speed. The rail lets a traffic car
yield only along the lane, so it takes half of the overlap if it was hit end-on, and
nothing if in the door; the rest goes to the game as a **soft** `TrafficImpact` (`soft`,
`depth`), and `main` pushes the player's car out (`Vehicle::nudge`) and kills its closing
speed with an impulse at the point of contact.

**Nose over the stop line.** A car that braked late stands with its nose in the junction,
and yet is still listed in its lane, so neither the queue nor the junction check sees it,
and a green on the cross street drove into its bonnet. Now that nose (only the nose, a
circle at the bumper, not around the whole car) is visible in the corridor ahead of the
bumper to those whose way it is in.

### Spawn and despawn

Cars appear in a ring 55–135 m from the camera and only where the player will not see them
appear: either outside the view cone or further than 90 m. They disappear behind your back
(beyond 90 m outside the cone) or beyond 170 m in any direction. Wrecks are removed only
when nobody is looking at them; cars do not evaporate in the rear-view mirror.

Spawn has no right to put a car in a hopeless position: appearing twenty metres before a
red at fifty kilometres an hour is not a driver's mistake but a streaming mistake, so the
initial speed is cut down by the braking distance to the nearest stop line.

### How it is drawn

Roads, markings and stop lines are generated from the same numbers the drivers read: a
wider road means wider asphalt, more lanes mean the dashed lines are spread further apart.

The car bodies are not new geometry: every traffic car is lofted from the same
`ChassisSpec` as the player's car, by the same `CarBody` functions. The difference is in
the subdivision: `CarPlay` draws thirteen meshes per car, because the player's door falls
off and glass shatters, while a traffic car does not need that: its body, eight panels and
four windows are **merged into one mesh per kind of car** at startup. Five calls per car
instead of seventeen is exactly what makes twenty-five cars in six passes of the frame
affordable. The colour comes as a tint, so there are seven meshes (by the number of
kinds), and as many cars on the street as you like.

At night the headlights come on: the five nearest cars get a real light source, the rest
get emissive headlight glass, which at a hundred metres is the whole headlight. Brake
lights are lit in the daytime too (that is what a driver reads the flow ahead by), and a
crashed car flashes its hazard lights.

### Wiring

Once a frame `main.cpp` gathers the list of obstacles: the player's car (as a box), the
player (if not at the wheel) and the whole crowd (as circles). Back comes a
`TrafficImpact`: point, normal, closing speed and energy **in joules**, that is, in the
same currency that both the weapons and the damage engine already speak. So a traffic hit
on the player's car goes through the same doors as a grenade launcher hit: the impulse into
`Vehicle`, the energy into a dent; a soft touch gives a push-out and an impulse without a
dent.

Traffic still reports about people (and brakes and gets scared itself), but the **body**
does not answer here: a meeting of a person and a car is `Crowd::resolve`, where all the
cars of the street from the same `VehicleSense` list (with the body's instantaneous
velocity and `yawRate`) are rigid bodies, and a bumper hit goes once into the same solver
that drops people from a punch. Before, `main` hit the run-over person on every frame
of overlap, all over again.

### Test

```bash
cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\traffic_flow.cpp ^
   src\world\Roads.cpp src\world\Sidewalks.cpp src\world\Ground.cpp ^
   src\world\Water.cpp src\game\Traffic.cpp ^
   src\vehicle\Chassis.cpp src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp ^
   /Fobuild\tobj\ /Fe:build\traffic_flow.exe
```

It checks what you cannot see from a car window: whether junction arcs meet the lanes to
within a centimetre, whether there is ever green on two crossing roads at once, whether
the city holds out without a single crash for fifteen hundred car-seconds, whether the
flow is the same at 30 and 120 Hz, whether a fast car overtakes a slow one and returns to
its lane, whether cars give way to each other at an unsignalled T-junction, whether a
crashed car stops and is later removed, whether it travels further on ice than on dry,
whether dry rubber holds the slope that an icy one slides off, whether the box settles
into sand and not onto the crust, and whether nothing appears in front of the player's
eyes. And the player's car as a box: standing 40 cm from the door it does not touch (the
circle did), pressed against the door at low speed it is a soft contact that goes wholly
to the player's car and does not shift the traffic car sideways off its rail, while a hit
to the rear at 6 m/s is a crash with the overlap returned.

The check "never seizes up completely" (minimum average city speed above 1.5 m/s) did not
pass before these changes either (1.44): this is long-standing behaviour of the junctions,
not of the pedestrians.

In the game itself: `-town` puts the player on the pavement by the first avenue,
`-notraffic` turns traffic off entirely, `F3` draws the graph: lane centre lines with
direction arrows, the arc the car has already committed to, and the rectangle it actually
collides with.


## Pedestrians (`src/world/Sidewalks.*`, `src/game/Pedestrian.*`)

Above the same ground lie **two graphs**, and they have different shapes. Cars have lanes,
one-way, with junctions that meter them. People have a **kerb line** along every road,
stitched at the corners, and the only places where the two graphs touch are the
**crossings**. Everything else follows from this, so the crowd became an urban one not
from new behaviour but from a new notion: the ground is no longer uniform.

### The second graph is also derived, not drawn

Four corners per road (two sides × two ends), a pavement along each side, a crossing
across each branch of each node, and "fillets" stitching the corners. Nothing is authored:
move a road node and the pavements follow it.

The only place with any thought in it is precisely the fillets. The obvious way (take the
junction corners, sort them by angle around the centre and connect neighbours) **looks
right and is wrong**: at a crossroads two corners on opposite sides of one branch are not
neighbours by angle, and such an edge leads people right down the middle of the very road
they were about to cross. So it is the **branches** that are sorted, and each adjacent
pair of branches gives exactly one corner, the one between them. And if there is more than
half a turn between adjacent branches (the outer side of a bend, the "back" of a
T-junction), a straight line would again cut across the asphalt, so an intermediate point
is placed there on the bisector, outside the junction.

A route is Dijkstra over this graph, and a crossing costs **more than its length**:
signalled +7 m, unsignalled +16 m. So a route keeps to its own side of the street instead
of zigzagging, and makes a detour for the sake of a traffic light; after all, a person
really does count a crossing not as "four metres of pavement" but as a decision.

### Five states

| | |
|---|---|
| `Walk` | follows the route: pavements, corners, keeping to the right side |
| `Wait` | stands at the kerb, head turned to the traffic, and decides |
| `Cross` | on the crossing, and not intending to linger there |
| `Retreat` | ended up on the carriageway with no business there: back to the nearest kerb |
| `Dodge` | a car will be here in a second and a half |

The order of checks in a frame is the behaviour itself: **first** what is coming at me,
**then** where I am allowed to stand at all, and only **after that** where I was going. A
person who consults their route before the bus is a person who gets run over, and a crowd
of those reads as a crowd of sleepwalkers.

### The decision at the kerb is a window, not a timer

A crossing is first "walked" in the head: it is divided into points, and for each the
person compares **when I will be there** with **when the nearest car will be there**.
The smallest difference is the window they are being offered. This gives for free what
nobody wrote: a wide road is crossed on a larger window than a narrow one, and a short and
slow person on a larger one than a tall one, because the speed used is their own.

Green (more precisely, red for that road) **does not cancel the check** but only halves
the margin: the light says that the cross axis has been stopped, not that the junction is
empty, and a car turning across the crossing is driving on its own green. A standing car,
on the other hand, does not count: people cross in front of standing cars every day, and a
car that stopped **to give way** would otherwise turn out to be exactly what prevents
crossing. It counts only if it really is standing **on** the crossing; then people walk
around it instead of walking into its side. "On" means the stripes are under the body, not
a nose a hand's breadth over the line: such a nose is walked around (the crossing goes
around the nose anyway, and the car is now solid). Before, that nose was counted as a wall,
and the whole kerb stood there green after green, and with it the turning car that was
waiting for them to go. A standing car is not counted as a threat at all: a threat is what
is moving; otherwise you walk past the side of a parked one and leap away from it at a
run.

At the kerb people stand **half a step from the edge**, not on it: the corner of a turning
car passes over the kerb line. The body is turned to the crossing and holds there, the head
looks to the sides and at what is coming (before, the whole body looked: the person spun
back and forth on the spot like a sprinkler). Whoever comes up to a kerb where people are
already standing lines up behind them rather than pressing into them.

The margin melts with waiting time: by the twentieth second the most cautious person in
the crowd takes the window that the boldest took in the first. Roughly every sixth one
does not look at the traffic light at all: they wait for a window, not for the green man.

A wide road (and any signalled one) is crossed **at a jog**, and the main thing here is
that both the window and the remaining green are computed at **this** speed: a plan made
at a strolling pace is exactly what gets a person caught on the centre line.

### Something went wrong

`Dodge` is not "run away" but **get off the trajectory**. Where to is decided once, when
the car is noticed, and by **playing it out**: across its path in both directions, onwards
as they were going, and back; each option is run through in the head for a second and a
half at the speed the legs already have, against where the car **will be** along its path
(not where its nose points: a car turning left is aimed into one street but arrives from
another). The option furthest from the bumper wins; a kerb at the end adds a little.
Before, "across the current heading" was chosen, and a person running across the road
turned around to meet the turn. And it is a **hop aside**, not a turn: the body stays
facing the car, the legs go straight where they are sent. Turning while running, a person
described an arc: along the lane, into that very car.

On the crossing the window is **rechecked on the move**, against what is driving: the car
has turned, or was closer than it seemed. A threat check at the point where the person
stands sees a car only when they have already stepped into its lane, so if it is safe here
but the lane ahead is not, the person **stops on the line** and lets it pass, as everyone
does on a wide street. For no longer than five seconds; then back to the kerb.

After that the person either returns to the pavement (`Retreat`) or goes on; the route is
thrown away in the process, because it was built from a place where the person no longer
is. Someone knocked off their feet loses the route for the same reason.

### Sixteen people for a city

The crowd **follows the player**: whoever was left more than 75 m behind is quietly moved
back, onto a pavement 26–58 m away, but not into the field of view and no closer than
46 m; the same trick and the same reason as for traffic. The city is alive where it is
being looked at.

Without `setCity` none of this happens: the crowd strolls in a circle as it used to, which
is exactly what an empty world and half of the tests need.

### Test

```bash
cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\city_life.cpp ^
   src\world\Roads.cpp src\world\Sidewalks.cpp src\game\Traffic.cpp ^
   src\game\Pedestrian.cpp src\game\Crowd.cpp src\game\CarContact.cpp ^
   src\game\Character.cpp src\game\Physique.cpp src\anim\Locomotion.cpp ^
   src\anim\Skeleton.cpp src\anim\Knockdown.cpp src\anim\Melee.cpp ^
   src\vehicle\Chassis.cpp src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp ^
   src\damage\Wound.cpp src\world\Ground.cpp src\world\Water.cpp ^
   /Fobuild\tobj\ /Fe:build\city_life.exe
```

It checks what you cannot see from the pavement: whether even one metre of the pedestrian
graph lies on asphalt (that very fillet mistake is caught exactly here), whether a
crossing sits exactly on the stop line, whether a route to the other side uses exactly one
crossing and one along its own side uses none; whether a person steps under a moving car
(no: the minimum time to it over the whole run is infinity), whether they wait for it to
pass and then cross, whether a law-abiding one steps off the kerb on green for cars;
whether the flow stops before an occupied crossing and whether the cars crash into each
other while doing so. And the main thing: **twenty-eight person-minutes** of a crowd and
eighteen cars on the same streets (**three different seeds**, because behaviour that works
on one set of people is not behaviour but coincidence): a fifth of a person's time is
spent on the carriageway (that is what the grid of blocks costs), but **for no reason**,
fractions of a percent, and in two minutes nobody is run over, and nobody on their feet is
inside a car body for a single frame. Cars are handed to people here the same way as in
the game: after traffic has moved, and with the body's instantaneous velocity.

## Online (`src/net/*`)

The city is already one and the same on every machine: Greenwich Village is code, not a
map file. What was missing was another body on the same street.

The host listens on UDP (27015 by default). The client sends Hello, gets a slot and a spawn
point around the host's anchor. From then on everyone publishes their pose twenty times a
second: metres, velocity, heading, health, flags (aiming, falling, at the wheel) and, if at
the wheel, the kind of car and the steering angle. The host repeats others' poses to the
rest: a star, not a mesh, so as not to solve NAT in every frame. The pose itself stays its
owner's: the host does not rewind someone else's gait.

`Roster` carries the names of all slots, otherwise client B would never learn client A's
name: only the host sees Hello. `World` carries the host's clock and weather once every
half second, so an evening on one machine is an evening on the other.

On the receiver a pose is two snapshots and a clock. Sampling at `now − 100 ms` keeps the
step when a datagram is lost; a short extrapolation by velocity keeps the person from
freezing on the road. The body is the same as the crowd's: `Character` + `Locomotion`, so
another player walks with planted feet instead of sliding as a capsule. At the wheel it is
the same lofted car as traffic's, with `SeatedPose` in the cabin. A collision pushes only
us and the NPCs: the next packet will overwrite the other player's pose anyway. A punch or
a bullet goes as a `Hit` packet to the target's machine, and that machine publishes the
health itself. The name hangs over the head while the person is in frame.

LAN: `-lan` broadcasts Discover, the host replies with Announce, the client joins the first
address that answers. Host and exit are also in the "Мир" ("World") panel.

```bash
cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\online_city.cpp ^
   src\net\Socket.cpp src\net\Session.cpp ^
   /Fobuild\tobj\ /Fe:build\online_city.exe /link ws2_32.lib
```

It checks what cannot be seen from the pavement: the pose's metres survive packing, the
host on loopback hands out a slot, the guest's walking arrives at the host, a sample
between two snapshots lies between them, silence frees the slot, a hit reaches the one who
was aimed at.

## Wind (`src/world/Wind.*`)

Wind is a separate engine, not a vector inside the weather. The weather **controls** it
(speed, direction, gustiness, turbulence) and gives it the canopies as obstacles; everyone
else asks it for the field: "where is the air going here and now". The module knows about
neither the renderer nor the character, only `core/Math.h`.

The field is a pure function of `(point, time)` plus a list of obstacles: no state
accumulates between frames, with the same seed two machines see the same gust in the same
second, and it can be sampled from anywhere.

**What is in it and why:**

1. **Mean flow.** Speed at a reference height of 10 m (as in weather reports) and a
   direction; both wander slowly, the more so the rougher the air.
2. **Boundary layer.** `u(h) = u₁₀ · ln(h/z₀) / ln(10/z₀)`. Wind falls off towards the
   ground not linearly but logarithmically, so at head height it is still fresh when the
   grass barely stirs. `z₀` is the surface roughness: `roughnessLength(Terrain::…)`, from
   0.0002 m (water) to 1.6 m (city). The difference between them is the difference between
   "it blows you away on the embankment" and "it is calm in the courtyard". With height
   the direction also turns slightly (the Ekman spiral).
3. **Gusts.** Not a global scalar: the pattern of lulls and squalls is **frozen** into the
   air and carried along with the flow (Taylor's hypothesis). A gust reaches a point 40 m
   downwind exactly `40/U` seconds later: first it bends the tree, then the flag behind it.
   For this the pattern offset is integrated (`m_advect`) instead of being computed as
   `speed · time`: otherwise a change of wind would snap all the gusts of the world at
   once. A gust also arrives with a somewhat turned direction.
4. **Turbulence.** A set of Fourier modes, each with a direction perpendicular to its wave
   vector, so the divergence of the sum is **identically zero** for any number of modes.
   This is not decoration: a field with compression gathers particles into clumps and eats
   out voids, which shows at once on dust (the test measures `div v`; it is at the level of
   rounding noise). Amplitudes follow the Kolmogorov cascade (−5/3, octave to octave
   `2^(−1/3)`), turnover time is `k^(−2/3)`, so small eddies flicker and large ones roll
   slowly. Intensity grows towards the ground as `1/ln(h/z₀)`, so `σ` across the layer is
   almost constant, exactly as on an anemometer.
5. **Obstacles.** Behind a bluff body there is a wake: a momentum deficit, deep for the
   first two body heights and fading by six (a solid fence leaves a fifth of the wind
   behind it, which is what fences are put up for), a return flow right at the leeward
   wall (litter sticks to it, smoke is carried **back** to the wall), back-pressure and an
   updraught on the windward face, and a speed-up over the ridge: on a roof in a storm it
   is worse than beside it. `porosity` makes a hedge out of a wall: 0 is a blank wall, 0.55
   a screen that is half as strong.

**Queries:**

| | |
|---|---|
| `velocity(p)` | the whole field, obstacles included |
| `velocityFast(p)` | the same without going through the boxes, for thousands of particles |
| `sample(p)` | velocity, gust, intensity, shelter and velocity pressure at once |
| `force(p, area, cd)` / `forceOn(p, vel, area, cd)` | drag, N; the second by **relative** wind |
| `speedAt(h)`, `gustAt(p)`, `shelterAt(p)` | profile, gust envelope, wind shadow depth |
| `beaufort()`, `chill(t)`, `loudness(p)` | Beaufort number, wind chill index (Environment Canada), loudness for audio |

`Sway` is the response of one flexible thing (a branch, a flag, a reed, an aerial): a
damped oscillator in the horizontal plane, driven by the velocity pressure of **the** wind
that is at this point, plus flutter across the flow. So a gust front passing along a row
of trees bends them one after another, for free. `lean()` returns a ready tilt quaternion,
`tip()` returns where the end has moved to.

**Wiring.** `Weather::updateWind()` only fills in `WindParams` and calls
`Wind::update(dt, camera)`; `windAt/airAt/windForce` are thin wrappers. `addShelter()`
registers a box both as a canopy against rain and as an obstacle for the air,
`setGroundHeightFn()` is passed through to the same place: the boundary layer is measured
from the ground. `weather.windField()` hands the engine out to those for whom one vector
is not enough. The debug grid of arrows (the weather debug key) colours an arrow by the
depth of the wind shadow: green is clean flow, red is behind a canopy.

### Test

`tests/wind_field.cpp` is 55 checks: the logarithmic profile against the formula and
against roughness (city against open water), the ten-minute mean equals the requested one
with gusts of ±60%, full determinism by seed and agreement of 30 and 240 fps, zero
divergence, a gust arriving downwind precisely after `distance/speed` (correlation 0.96
against 0.47 at zero lag), `σ_u` equals the requested intensity, wind
shadow/back-pressure/return flow/speed-up over the ridge/hedge, the force `½ρc_dAv²`
(51 N on a person at 10 m/s, four times on doubling, zero when running downwind at its
speed), the Beaufort table and the wind chill index, and `Sway`: the settled angle equals
the static one, it bends downwind, does not throw a reed about wildly in a hurricane and
agrees at 10 and 240 fps.

```bash
cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\wind_field.cpp src\world\Wind.cpp /Fobuild\tobj\ /Fe:build\wind_field.exe
```

## Water and swimming

The fifth engine in the project, assembled like the others: physics separately, "the body
in it" separately, the pose separately.

```
src/world/Water.*        waves, bed, buoyancy, spray: knows nothing about people
src/world/WaterRender.*  the same water from the renderer's side (see "How it is drawn")
src/game/Swimmer.*       body in water: phases, lungs, breathing: the counterpart of CarPlay
src/anim/Swim.*          how it looks: the counterpart of Seated and Knockdown
shaders/water.hlsl       the surface
```

A car drinks from the same pool, not a second one: every frame `CarPlay::setWater` gives
the chassis the height, density and drift, and the chassis answers with Archimedes,
quadratic drag and a flooded cabin. A grille under water kills the ignition.

### Spectrum: the wind makes the sea, not a slider

Wave amplitudes are not hard-coded anywhere. Six Gerstner components take their energy
from the Pierson–Moskowitz spectrum for the current wind: peak at `ω_p = 0.855 g / U`,
significant height `Hs = 0.21 U²/g`. So strengthening the wind both raises the wave and
**lengthens** it: at 3 m/s it is a ripple 20 cm high, at 14 m/s rollers of about four
metres with a length of hundreds of metres.

The wind comes from the weather engine (`water.setWind(weather.out().wind)`), and the sea
follows it with a delay: `seaStateLag`, because a real sea builds up and settles over
hours, not in one frame. The spectrum is rebuilt only when the state has really shifted.

The steepness of each component is normalised so that `Σ Q k A ≤ 1`: exactly at this
limit the crests become sharp, but the surface does not yet fold over into itself.

### The pool: shoreline and bed

The shore is a straight line with a "wandering" edge (two sines along the shore), the bed
drops away from it exponentially: `bed(d) = -maxDepth · (1 - e^(-d/slopeLen))`, where `d`
is the distance into the sea. On land the function returns exactly 0, so **it is also the
relief of the ground**: `MeshBuilder::buildGround` builds the mesh from it,
`Character::setGroundHeight` puts legs on it, `Locomotion::setGroundY` the feet, the
weather engine drops raindrops on it. One formula is the beach, the shallows, the bed and
what people walk on.

The water level is 35 cm **below** the ground plane. That difference is the beach: a strip
of wet sand that the swash runs over.

### Where shoals, refraction and surf come from

None of this is drawn by hand. There is one fact: in shallow water the period of a wave is
preserved, and the speed is not. `Water::localise()` solves the full dispersion relation
`ω² = g k th(kd)` by fixed point (4 iterations), and everything else falls out by itself:

* **shoaling**: the ratio of group velocities, `A = A₀ √(c_g0 / c_g)`: near the shore the
  wave grows;
* **refraction**: Snell along the depth contours, `sin θ / c = const`: the crests turn
  towards the beach, **however the wind blows**. That is exactly why a wave always comes
  ashore almost parallel to the shore;
* **breaking**: a wave is never higher than ~0.78 of the depth (the McCowan criterion).
  The amplitude is clipped at this ceiling, and everything that went over it becomes foam.
  What turns white is **the sea, not a single component**: six waves of 15 cm each are a
  metre of moving water, and in a metre of depth they all break together.

Foam lives on the **crest**: between crests the water stays transparent, otherwise the
whole surf turns into a solid white sheet.

### Swash

A broken wave does not stop at the waterline: it runs up the sand and drains back. This is
a separate term: one oscillation at the peak period, about half the bore height high
(Hunt's rule), fading out into the sea.

The swash is **clipped at ground level**. The reason is not oceanographic but geometric:
the land here is one plane at y = 0, and water that rose above it would flood the world to
the horizon. So the waterline wanders along the beach but never steps over it.

### Buoyancy, lungs and breathing (`Swimmer`)

No "swimming animation with physics on top". The body is 78 kg at a density of 985 kg/m³
against the sea's 1025: a person floats with about 4% of themselves out of the water. Two
consequences follow at once, and they are what make the behaviour alive:

* **The lungs are ballast.** A full breath is an extra 2.5 litres of displacement;
  breathe out and the same body sinks. So a dive here is not a "down" button but an exhale
  plus a stroke, and staying down costs air.
* **Keeping afloat is work.** The body surfaces crown first while the face stays under
  water; so a swimmer who is doing nothing keeps working their legs slightly all the time
  to hold the mouth in the air. This is a small regulator, not a constant.

Air is spent faster under load, and when it runs out, control by the dive key is taken
away: the body goes up by itself (`panicking`), takes a breath, and only then obeys again.

The phase is decided by **the depth of the bed**, not by a trigger volume: while the feet
reach, you walk (`Wading`); once they stop reaching, you swim (`Surface`/`Under`). The
thresholds are spread apart (1.42 / 1.15 m), otherwise the body would stand up and lie down
on every wave. A column of water under the body is not yet a swim: a jump over a canal
holds Y until the soles meet the surface, and the entry inherits the vertical speed of the
jump.

The horizontal is still computed by the ordinary `Character`: water is three multipliers
(`setMedium`: speed, acceleration, turning), not a second controller. The body height is
given by `setFloating`, just as `Knockdown` gives the position of a lying person. `Jumper`
writes there too: the legs push the ground along the normal, the landing keeps the
tangential part, and `liftVel` is the speed with which the body then enters the water.
`Vault` is a path, not a jump, but the ground on the two sides of a fence differs, and the
gait inherits the speed of the path, not zero.

### Pose (`src/anim/Swim.*`)

The pose is built in a **vertical bind frame** and laid on its side by the root. In this
frame `+Y` is along the spine, that is, "forward" for a lying body, and `+Z` is out of the
chest, that is, "down". So a crawl here is literally "the arm swings over the head and
pulls down past the hip", which is what it is if you lie down.

The stroke phase comes from the **distance travelled**, like the step: you swim faster, the
arms go round more often, and nobody sets that. Further: the elbow is always above the
hand (a dropped elbow is the only thing that turns swimming into drowning), the body rolls
onto the pulling arm, the head turns for a breath in time with the recovery, the legs beat
a six-beat crawl kick with a lag at the knee (that is the whip), and `prone` smoothly
turns all of this into "treading water" upright.

### How it is drawn

The surface is a grid that travels with the camera, with a step growing quadratically:
55 cm at the swimmer's face and tens of metres at the horizon with 181×181 vertices. The
vertex shader computes **the same** set of waves and **the same** formula as
`Water::sample` on the CPU (`localiseWave` is a line-by-line mirror of `Water::localise`).
That is the contract: nobody synchronises anything, there is one surface, it is just
computed in two places, so the swimmer swims in exactly the water that is visible.

The rest:

* **LOD.** A wave shorter than a few grid cells is not drawn but damped, and the normal
  tips towards the vertical with distance. Whatever is smaller than a pixel goes into
  roughness; otherwise the sea turns into moire.
* **Reflection uses its own Fresnel**, not the engine's split-sum LUT: almost the whole
  sea is seen at an angle of two or three degrees, which is exactly the angle where the
  LUT runs out of resolution and the water becomes asphalt. For a single smooth dielectric
  boundary Schlick is accurate anyway (F₀ = 0.02).
* **Absorption.** The depth prepass says how far behind the surface the bed lies; that is
  the length of the light's path in the water. Hence turquoise in the shallows and near
  black in the deep, without a single texture. The water therefore **does not take part in
  the prepass**, otherwise it would hide its own bed from itself.
* **Under water** everything changes: `applyFog` turns into absorption and scattering
  (there is no red after just a couple of metres), `shadeSurface` adds caustics and
  filters the light by the column of water above the point, and the surface itself from
  below is a mirror with a circle of sky in the middle (Snell's window, 48.6°).
* **Spray, foam and bubbles** go through the same instanced shader as precipitation
  (`shaders/weather.hlsl`, kinds 5–7), that is, in one draw call.

What remains: the surface from below still shows moire; this is geometric aliasing of the
grid, which is fixed by TAA (stage 5b in the renderer plan), not by the shader; and there
is no refraction through the surface, only absorption: it needs a copy of the colour
target.

### Wiring

* **Weather → water.** The wind builds the spectrum; rain ripples the surface.
* **Water → ground.** The bed is relief: the mesh, the steps, the raindrops.
* **Water → character.** Three medium multipliers, body height, drift by the current and
  the orbital velocity of the wave. A column of water under the body is not a swim: while
  the soles are above the surface, the jump holds Y, and the entry inherits its `liftVel`.
* **Water → camera.** `cam.floorHeight` drops to the bed, otherwise the camera will not
  dive after the body.
* **Water → all shaders.** `b6`: level, waves, shore, camera submersion.

### Test

`tests/water_swim.cpp` is 44 checks, from the spectrum to the pose: `Hs` matches the wind,
the sum of steepnesses does not fold the surface over, the bed joins the land exactly on
the shoreline, the Gerstner inversion hits its own water column to within a centimetre, a
shallow-water wave is limited by the depth and turns white, a passive body settles exactly
at the density ratio (Archimedes), the full cycle "walked in, swam, dived, surfaced,
walked out" runs to the end, the air runs out and the body surfaces by itself, a jump over
the pool does not become a swim until the soles meet the surface, the result does not
depend on the frame rate (30 against 120), and the pose lies horizontal and strokes.

```bash
cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\water_swim.cpp src\world\Water.cpp src\game\Swimmer.cpp src\game\Character.cpp src\anim\Swim.cpp src\anim\Skeleton.cpp /Fobuild\tobj\ /Fe:build\water_swim.exe
```

### What to tune

`WaterSettings` and `Shore` in `src/world/Water.h`: level, wind, steepness, number of
waves, current; the shape of the beach: `distance` (where the descent starts), `slopeLen`
(how steep), `maxDepth`, `wobbleAmp` (how crooked the shore is). `SwimConfig` in
`src/game/Swimmer.h`: body density, lung volume, "can the feet reach" thresholds, stroke
force and air supply.

## Conventions

Left-handed system (as in D3D): **+X right, +Y up, +Z forward**. Matrices are row-major,
row vector: `v' = v * M`. In HLSL it is `row_major float4x4` and `mul(float4(p,1), M)`,
with no transposing on the CPU.

**There is one triangle winding for the whole engine** (`src/render/MeshOrient.h`, since
3 December 2026): for a front-facing triangle `cross(b - a, c - a)` points the same way as
the normals of its vertices, that is, OUTWARDS from the body. The rasteriser culls the
back face. Before, half of the generators (`buildBox`, `CarBody`, the torso, trees made of
boxes) wound the other way, and houses, cars and crates were drawn inside out. Now
`Renderer::create*Mesh` and `DeformMesh::create` turn every triangle according to the
normals, so only one thing is required of a generator: correct normals. A two-sided part
(strands, an ear, a leaf) is TWO layers, the back one with its own vertices and flipped
normals. Test: `tests/winding.cpp` (the "Renderer" section).

In the bind pose **all local bone rotations are identity**, and the limb bones point along
local `-Y`. So `boneLook(dir, fwdRef)` from `Math.h` unambiguously sets both the direction
of a bone and its twist.

## Materials and lighting (`shaders/pbr.hlsli`, `src/render/IBL.*`)

The model is Cook-Torrance: GGX + height-correlated Smith + Schlick on the specular,
Burley on the diffuse. The parametrisation is standard: **base color, roughness,
metallic**.

What is important to know before editing:

* **roughness is perceptual**, GGX alpha = roughness². If you turn alpha directly,
  everything below 0.5 feels the same.
* metals have no diffuse, and F0 is taken from base color; for dielectrics the colour stays
  in the diffuse, and a flat 4% is reflected.
* **the diffuse carries 1/π.** Surfaces are about three times darker from this than with
  the old home-made Lambert. That is correct, and exactly this is cancelled by the auto
  exposure from stage 1, which is also why `middleGrey` came down to the photographic 0.18.
* `shadeSurface()` moved from `common.hlsli` to `pbr.hlsli`, to where the BRDF it needs
  lives.

### Where the environment comes from

Classic IBL starts with an HDRI photograph. There is none here and none is needed: **the
sky is already an analytic function**, so the environment is rendered from `skyColour()`
itself into a cubemap. Hence the main property: the light cannot drift apart from the
background: when the weather engine makes the sky stormy grey, the ambient on the
character turns grey in the same frame, and there is no second set of numbers that has to
be kept in agreement.

Three products that the shaders read:

| slot | what | how it is obtained |
|---|---|---|
| `t1` | irradiance cube 16² | cosine convolution, **already divided by π** |
| `t2` | prefiltered cube 128², 6 mips | GGX, roughness grows with the mip |
| `t3` | BRDF LUT 128² RG16F | split-sum DFG, independent of the scene, built once |

Details that are easy to lose:

* The prefilter samples **a mip chosen by the sample density**, not mip 0. Without this the
  sun disc, a few very bright texels, leaks into the rough mips as a scatter of sparkling
  dots.
* The irradiance convolution uses **cosine importance sampling**, so the estimate is
  directly equal to E/π, exactly the factor Lambert needs, and it saves a division in every
  shader.
* The capture sits at the start of the shadow pass: it is the first point of the frame
  where both the frame and the weather constants are already uploaded, without which
  `skyColour()` cannot be computed.
* Rebuilding happens **only when the sky has moved** (`lightDir`, `lightColor`, `sky`,
  `wet`, `atmos` are compared). In static weather that is 1 rebuild per run; in a storm,
  several times a second, because lightning really does change the scene's lighting.
* The old ambient scalar `gLightDir.w` survived as **IBL intensity**, so that the weather
  engine still has a lever.

### Materials

Per-draw through `Renderer::setMaterial()`: ground, props, weapons. On the character the
material travels **in the vertices** (`SkinVertex::mat`): the body is one mesh, but skin,
fabric, hair and shoe leather are by no means one material. The numbers are in
`MeshBuilder.cpp`, `kRough*`.

### Detail maps (`src/render/Textures.cpp`)

There are still no texture files. Micro-relief is generated at startup as a **height
field**, from which the normal is computed by central differences; this is less than
carrying pictures around, and lets a material be described by the few numbers that really
define it.

One `Texture2DArray`, a layer per material class. Channels: `rg` is the normal in tangent
space, `b` the roughness delta, `a` cavity.

| layer | how it is made |
|---|---|
| Skin | Worley pits (a pore is always a depression, never a bump) plus a broad field of wrinkles, so that the highlight does not ride over a perfect sphere |
| Cloth | plain weave: two systems of threads, and **the top one alternates** cell by cell, hence a grid of short strokes rather than a lattice of dots |
| Denim | the same weave with a shift: twill |
| Leather | Worley ridges between cells, deep cavity in the cracks |
| Hair | the noise is **anisotropic**: fast across the fibres, slow along. Isotropic noise on a head reads as dirt, not as hair |
| Concrete | Worley aggregate + fbm pores |
| Ground | two-scale fbm |

Everything tiles: a seam in a map repeated twenty times on a shirt is visible at once, so
both value noise and Worley wrap the coordinates by the period.

### Tangent space

`SkinVertex` and `SimpleVertex` carry **UVs in metres** and a tangent (signed bytes, `w`
is the sign of the bitangent). Metric UVs are the key decision: one tiling frequency per
material works both on a thigh and on a finger, because U runs along the circumference of
the ring, and V along the travelled length of the chain.

* the tangent is **skinned together with the position**, otherwise the detail would float
  over the skin when a limb bends;
* in the shader it is orthogonalised by Gram-Schmidt: normals are recomputed after
  lofting, so the recorded tangent is not strictly perpendicular to the normal the shading
  uses;
* for props `gWorld` carries scale, so the tangent and bitangent are first transformed
  **unnormalised**, and their lengths multiply the UVs; otherwise a box stretched to four
  metres would show a texture four times coarser.

This is where all the microstructure on the body comes from: the geometry has none at all,
it is lofted tubes.

A wet surface no longer tweaks specPower/specAmt: water does exactly two things: it darkens
the albedo (the film holds light that would otherwise scatter out) and smooths the
micro-relief. In roughness/metallic that is one parameter for each, and the correct
behaviour at grazing angles comes out by itself. The hand-written Fresnel "wet asphalt
mirrors the sky" from `ground.hlsl` is removed: the BRDF does it now.

## Local light and time of day

Before this there was one source in the whole world, the sun. Now there are **punctual
lights**: point lights and spotlights, up to 32 in a constant buffer, looped over right in
the pixel shader (`evalPunctualLights` in `pbr.hlsli`). Clustering is not needed: it starts
to pay off at hundreds of sources, and at tens it is cheaper to just cull by range.

* **Attenuation** is inverse square, windowed to zero at the range limit. A real source's
  falloff never reaches zero, so some cut-off is inevitable; without the window a lamp
  noticeably **clicks** when a surface crosses its radius.
* **The spotlight cone** is smoothed between the inner and outer angle, squared, so that
  the penumbra falls off like light and not like a linear ramp. The angles are given in
  degrees and converted to cosines on the CPU, so that the shader does not call `acos` per
  pixel.
* **Spotlights have shadows**, point lights do not. One perspective map is enough for
  spotlights, point lights need a cube one: six passes per source for the sake of a small
  low lamp. Details below.
* **Emission** (`Material::emissive`): so that the lamp itself glows, rather than light
  appearing out of nowhere, and so that bloom has something to spread from. It is added
  after shading but **before the fog**: the lamp is not lit by the scene, it is its own
  light, but behind the haze it still has to be.

### Spotlight shadows

One 2048² atlas, a 4×4 grid of 512² tiles, up to 8 shadow-casting spotlights per frame.
There are usually more sources in a scene than tiles, so the slots are handed to **the
ones nearest the camera**: a lamp behind your back is the one whose missing shadow nobody
will notice.

What is easy to break here:

* the projection's field of view equals the **full** outer angle of the cone, not the half
  angle; otherwise the frustum does not cover what the lamp lights, and the shadow is cut
  off in a ring;
* the lamp looks straight down, exactly where the usual world up degenerates, so the
  reference vector switches near the poles;
* the atlas is cleared **once**, on tile zero. Clearing on each would wipe the neighbouring
  lamps already drawn next to it;
* a tile is shrunk inwards by one and a half texels. The comparison sampler filters across
  the boundary, and without the inset the neighbouring lamp's contents leak into one lamp's
  shadow;
* the PCF step is scaled by **the tile size**, not the atlas size, otherwise the filter
  would come out four times wider than intended.

Offset along the normal, as with the cascades, and for the same reason: a depth bias large
enough to remove acne would tear the shadow away from the feet.

### Point light shadows

The coloured fills near the floor are point lights, and they need a shadow more than any:
they hang at knee height, so someone standing in such a fill is lit from below and casts a
shadow the length of the whole floor. Without it the colour simply passes through the
body, and the person stops standing on the ground.

Each such lamp gets a **real cube**, six faces in one layer of a 512² `TextureCubeArray`,
up to four lamps per frame, the nearest to the camera. That is six depth passes per lamp,
the most expensive thing in the frame by number of draw calls, so there are few slots and
they are handed out the same way as the spotlight tiles.

Why a cube and not two paraboloid tiles in the same atlas (three times cheaper and usually
the first thing that comes to mind): the paraboloid distortion is applied **at the
vertex**, while the ground and walls here are a dozen very large triangles, so all the
distortion would fall between vertices and the shadow would simply be wrong. The second
argument is seams: filter taps at the edge of a face go over to the neighbouring face, and
only the hardware cube path knows how to get there. In an atlas of six tiles they go into
whichever lamp was packed next to it.

No matrix is needed at all when sampling: the direction from the lamp to the pixel **is**
the query. All six faces share one projection and differ only in which axis they call
"forward", so the depth written by a face is reconstructed by one line of arithmetic: the
dominant axis of the vector is the view z of that face. The shader only needs to know near
and far.

The bias is given **in metres and only then projected**, not added to the projected value.
A constant shift in post-projection depth is fractions of a millimetre at the far plane
and several metres at the near one; that is exactly how a lamp gets clean shadows across
the whole room and acne right under itself.

`F11` turns them off, `-nopoint` is the same from the command line.

### Time of day

The weather engine owns the colour of the sky and the sun, but **leaves the direction of
the sun to the application**. So the day cycle is built on top: it moves the sun and
scales what the weather has already produced, and the weather does not need to know about
it.

The sky had to be redone too: the zenith and the light from below were constants, now they
are **derived from the horizon colour** (the coefficients are chosen so that for a clear
day they reproduce the former numbers exactly). Otherwise towards night the horizon
darkened while the dome stayed blue.

The night sky is not black but very dark blue, deliberately: pure black would be metered as
emptiness and drag the exposure up to the ceiling.

The lamps come up as the sun sets, and not with a switch: dusk, where both the sun and the
lamps are weak, is the most interesting light of the day, and the exposure has to ride
through it.

## Textures (`src/render/Png.*`, `src/render/Surface.*`)

The engine reads PNG itself. There is not a single third-party library in the project,
and the alternative is to push every texture through an offline conversion before you can
even look at it. A texture that has to be converted first is a texture people stop
experimenting with.

PNG, not JPEG: a normal map does not survive JPEG, block artefacts become creases in the
lighting, and scan libraries always offer PNG. Besides, a JPEG decoder would be several
times larger: Huffman, the inverse DCT and chroma upsampling against just Huffman and
LZ77 here.

Supported: bit depths 8 and 16, colour types 0 (grey), 2 (RGB), 3 (palette, 8-bit
indices), 4 (grey+alpha) and 6 (RGBA). Not supported: Adam7 interlacing and palettes
narrower than 8 bits. Both are rejected with a message rather than decoded incorrectly.
Inflate is written in full (RFC 1951: stored, fixed and dynamic Huffman) plus the zlib
wrapper with the adler32 check.

### How this was verified

A decoder can only be checked against **someone else's** decoder: a self-consistent test
will happily agree with its own bug in inflate.

```
cl /nologo /std:c++17 /EHsc /W4 /O2 tests\png_decode.cpp src\render\Png.cpp /Fobuild\tobj\ /Fe:build\png_decode.exe
build\png_decode.exe assets\asphalt031\*.png
```

The test writes the decoded RGBA to a raw file alongside; then the same PNG is read by
System.Drawing and compared pixel by pixel. On a set of six 2048² maps: the four 8-bit
ones matched **exactly, 0 of 4,194,304 pixels**, the two 16-bit ones differ by exactly
1/255: one of the System.Drawing paths drops the low byte, while here it is rounded. That
is noise, and rounding is the more correct choice.

### Surfaces

`SurfaceTexture` takes a folder with an unpacked set (ambientCG, Poly Haven, Megascans)
and finds the maps by name: Color/Albedo/BaseColor/Diffuse, NormalDX/NormalGL/Normal,
Roughness, AmbientOcclusion, Metallic.

The scans in `assets/` load by themselves: clothing (and hair, the same cotton, otherwise
the top of the head stays plastic), dirt on the plots, grass on the lawn, paving tiles on
the paths, asphalt, brick on the walls, stone on the arch and the fountain, bark on the
trunks and leaves on the crown cards, wood, metal, rubber and orange peel on the car
paint. The car body is the Kenney Car Kit (CC0) from `assets/cars`, if the folder is
there; otherwise a lofted mesh. On walls the brickwork mip is cut, and between the floors
there is a lime band, otherwise from the fountain the house is a box again. The flags
below still override a particular folder. `-noscan` brings back the flat procedural look.

```
person.exe -clear -ground assets/asphalt031 -groundtiles 0.5
```

`-groundtiles` is how many times the set repeats per metre. It is the only number that is
not in the files: a scan knows its resolution but not the size of what was photographed.

Three decisions, each of which done the other way round is a classic mistake:

* **Colour is loaded as `_SRGB`, everything else as `UNORM`.** A roughness map read
  through the sRGB curve is off by about a stop in the midtones, and a normal map read
  the same way bends every surface towards the viewer.
* **Roughness, occlusion and metalness are packed into one RGBA texture** (glTF order: r
  occlusion, g roughness, b metal). Three grey files are three samples and three mip
  chains for one byte each.
* **A scan REPLACES the colour rather than multiplying it**, for ground and asphalt.
  What the mesh carried was a stand-in for exactly this measurement, and multiplying
  counts the surface's own darkness twice: subtly enough to be taken for a lighting bug.
  For brick, wood, metal and rubber the scan **modulates** the mesh colour (like
  clothing): a brown facade stays brown, a red car stays red. `SurfaceMaps::modulate`.

Mips are generated (`GENERATE_MIPS`) rather than loaded: a scan almost never contains
them, and a surface without mips turns into noise at about four metres.

### Scans on the character

The character is a single draw call, and every vertex already carries the number of its
material (skin, cloth, denim, shoe leather, hair). So the textures come as **arrays**
indexed by that same number: exactly the same shape as the procedural detail maps they
replace. Binding one surface at a time would mean cutting the character into five meshes
for the sake of one index.

```
person.exe -clear -shirt assets/fabric062 -jeans assets/fabric077 -shoes assets/leather011
```

Without these flags the same three folders are picked up automatically if they are in
`assets/`.

Flags: `-skin`, `-shirt`, `-jeans`, `-shoes`, `-hair`, plus `-weartiles <n>`, a common
multiplier for the repeats.

Everything is brought to one size at load time (512²), because the layers of an array
must match. This is a real loss (a 4K scan in a 512 layer loses detail), and here it is
worth it: the cloth repeats several times per metre, so there are far more texels per
centimetre than the file size might suggest.

**Here a scan MODULATES the colour rather than replacing it**, unlike on the ground, and
deliberately so. Asphalt is asphalt, its scan is the colour. But a shirt is blue because
the character wears a blue shirt, and a scan of white cotton must not repaint it white.
Dividing by the scan's own mean luminance (computed in linear light at load time and kept
in `w` of the layer parameters) leaves exactly its **variation** (weave, wear, dirt),
while the colour comes from the mesh.

**Two mistakes I lost time on, and both looked like shader bugs:**

1. (Back on D3D11.) `D3D11CalcSubresource` indexes `mip + array * mipLevels`, and passing
   1 there instead of the real mip count means writing every layer into a MIP of layer
   zero. The layers themselves stay cleared, that is, black. All the clothing came out
   completely black, and it looks like a shading problem, not a loading one.
2. The first repeat values were **seven times finer** than needed. At ten repeats per
   metre the weave is finer than the screen can resolve, the mip chain averages it out,
   and the shirt comes back perfectly smooth, which reads as "the texture did not load"
   rather than "it is too fine". This has to be checked by shooting one frame at several
   scales in a row: at ×0.15 the weave is clearly visible, at ×0.7 it is not there at all.

### Which convention the normal map uses

DirectX (green = −dh/dv in image row order), the same as the engine's own procedural
maps. You cannot check this by eye: a flipped green turns every dent into a bump, and it
looks plausible until something casts a shadow. It is checked against the gradient of the
height map from the same set: over 84,681 samples NormalDX matched in sign with both
−dh/du and −dh/dv, while NormalGL is opposite in green. So the loader prefers the
`NormalDX` file, and flips green only for `NormalGL`.

### What this gives

The scene with asphalt meters **0.97 EV darker** (the exposure opens from 0.64× to
1.26×), which means the scan's albedo really takes part in the lighting and is not just
drawn. That is exactly what you expect: asphalt has a reflectance of about 0.08, and the
procedural plane was pale.

Not there yet: JPEG, block-compressed DDS, and texture reading in the glTF importer,
which still takes only numbers from the material.

## glTF import (`src/render/Gltf.*`)


```bash
person.exe -model path/to/thing.gltf
```

Reads `.gltf` with an external `.bin`, `.gltf` with an embedded base64 buffer and binary
`.glb`. It takes positions, normals, UVs, tangents, indices and material parameters (base
color, metallic, roughness), walks the scene by nodes and **bakes the node transform into
the vertices**.

### Scope: meshes, not characters

Importing a skeleton is pointless. The engine animates on **its own rig of 26 bones**,
and every pose in it is computed, not played back: a foreign skeleton would have to be
retargeted onto this rig before the character takes a single step. That is a separate
stage. What gets loaded is what does not move by itself: props, cars, buildings,
environment, which is exactly what an engine without an asset pipeline lacks.

### Coordinate systems

glTF is right-handed, Y up, forward −Z. The engine is **left-handed**, Y up, forward +Z.
So for every imported position and normal Z is inverted **and** the triangle winding is
reversed. Do one without the other and you get the model inside out.

Node matrices in glTF are column-major for a column vector; here they are row-major for a
row vector, that is, transposed. A mistake here is especially nasty because rotations
keep looking right while translation drifts off.

### The exporter and why it exists

`saveGltf()` writes a mesh back. It appeared not as a feature but as **a way to test the
importer**: there is not a single asset in the repository, and without it the loader
would have stayed unverified, which is exactly why I put it off for so long. The test
`tests/gltf_roundtrip.cpp` writes a known cube, reads it back and compares everything,
including the two things that break silently: the change of coordinate system and the
winding.

Along the way the exporter is useful in its own right: the procedural character can be
taken out into Blender and looked at.

```bash
cl /nologo /std:c++17 /EHsc /O2 tests\gltf_roundtrip.cpp src\render\Gltf.cpp src\render\Json.cpp /Fobuild\tobj\ /Fe:build\gltf_roundtrip.exe
```

**A side note.** The test reports that in the cube from `MeshBuilder::buildBox` **8 of
12** triangles are wound against their own normals as measured by `cross(b-a, c-a)`. The
face basis in the table mixes chirality: for the ±Y faces `cross(u,v) = -n`, for the rest
`+n`. Visually the boxes are intact, so this apparently does not affect on-screen
winding, but anyone who decides to derive normals from the winding will trip over it.

### The reference material table (`assets/material_grid.gltf`)

The first real asset file in the project, and it is generated too:
`tests/make_material_grid.cpp` writes a row of dielectric spheres and a row of metal
ones, roughness from 0.05 to 0.95 across each, on a slab.

```
cl /nologo /std:c++17 /EHsc /O2 tests\make_material_grid.cpp src\render\Gltf.cpp src\render\Json.cpp /Fobuild\tobj\ /Fe:build\make_material_grid.exe
build\make_material_grid.exe
person.exe -clear -model assets/material_grid.gltf -inspect
```

`-inspect` points the camera at the imported model instead of the character: a reference
is useless if whoever is blocking it is standing in focus.

Why: all the spheres are one shape under one light, so everything they differ by is the
BRDF. A highlight that does not widen smoothly from left to right is a broken roughness
remap; a metal row that looks like grey plastic is F0 not taken from the base colour; a
first sphere that does not mirror the scene is the reflection threshold, not the
material. The sweep is linear in **perceptual** roughness: the engine itself squares it
for the GGX alpha, and a sweep linear in alpha would spend five steps out of seven on
matte.

It is also the case a single blob does not cover: fifteen primitives with fifteen
materials will tell at once whether the material of primitive 3 made it to primitive 3.
For this a `saveGltf` overload for several parts was added to the exporter.

**Where I slipped up here, twice in a row.** The sphere came out with its winding
inverted, and this is almost unnoticeable: the silhouette of a sphere stays a circle
however you turn it inside out, all you see is that the light is somehow flipped. And in
the box the triangle pairs `(0,2,1)` and `(1,2,3)`, with the four corners walked
cyclically, give the halves of one face **opposite orientation**, so exactly half of
every face looks inwards. Neither shows up in wireframe or changes the silhouette.

So the generator checks itself: it reads the written file back and, besides positions,
materials and normals, checks **every triangle against the normals of its own
vertices**. That is what caught both mistakes: 41670 of 41676, then 6 of 41676. The
correct answer: `0 of 41676`.

### Skinned import: someone else's character

`loadGltfSkinned` in `src/render/Gltf.*` reads a model with a skeleton and weights, which
is what all this was started for: so that a character made by someone else can walk in
the engine.

```
person.exe -clear -person assets/people/CesiumMan.glb
```

Plus `-personheight <m>` and `-personat <m>`. The scale is set **by height**: the model
may have been modelled in any units, and the only thing you can be sure of about a person
is how tall they are.

**The mesh and the skeleton do not have to start in the same space, and this is the main
trap.** A vertex lives in the mesh's own space, and the inverse bind matrix carries it
into the bone. So `inverseBind * bindWorld` is the "mesh → world" transform, and it is
**the same for all bones**, which is exactly what makes it checkable. CesiumMan shows
this head-on: its mesh is modelled Z-up, while the skeleton carries a node that stands
everything upright, and before import the two are ninety degrees apart. The importer
computes this transform, checks that all the bones agree and bakes it into the vertices,
after which everything further lives in one space.

**Chirality applies to the skeleton too.** glTF is right-handed. You have to convert
positions, normals **and every bone matrix**, the latter by conjugation with
diag(1,1,−1), that is, by flipping the sign of those elements that have exactly one index
equal to two. Convert the mesh and forget the matrices and you get a mirrored model with
the correct pose; it reads as an animation bug and is not one.

Weights are renormalised: an exporter that quantised them to bytes often leaves the sum
slightly below one, and then the mesh is imperceptibly pulled towards the origin.

### How this was checked

```
cl /nologo /std:c++17 /EHsc /O2 tests\gltf_skin.cpp src\render\Gltf.cpp src\render\Json.cpp src\render\Png.cpp /Fobuild\tobj\ /Fe:build\gltf_skin.exe
build\gltf_skin.exe assets\people\CesiumMan.glb
```

Four checks, and the first does almost all the work:

1. **In the bind pose `bindWorld * inverseBind` must be the identity.** This one identity
   checks at once the node hierarchy, the multiplication order, the transposition from
   column to row form and the chirality conversion, and each of these mistakes leaves the
   model plausible to look at and wrong in substance.
2. Composing `bindLocal` up the parents must give back `bindWorld`: this catches a parent
   reference pointing at the wrong bone, which the first check does not see.
3. Exactly one root (otherwise there is a cycle in the parent references).
4. The weights add up to 255.

On CesiumMan: 3273 vertices, 4672 triangles, 19 bones, height 1.507 m, all four checks at
zero.

What is still missing: **JPEG**, and this model's texture is precisely a JPEG and lives
inside the `.glb`, so the character has no colour map for now. And **retargeting**: the
model is drawn in the bind pose, because the next piece of work is to make the engine's
own animation move a foreign skeleton.

## Body shape

A limb described by its two ends is a cone, and a cone reads as a stick however you light
it. What makes a person is where the limb is **thickest**, and in two places that is not
where it seems:

* **the forearm at its belly is wider than the elbow**, and the elbow is wider than the
  arm right above it: it is bony, and does not continue the taper but sticks out of it;
* **the calf is wider than the knee** and sits **high**, in the upper third of the shin,
  not in the middle, and it is deeper front to back than it is wide.

Remove these two and everything tapers evenly from shoulder to wrist and from hip to
ankle. That is the stick.

The torso is not a barrel, and all three cues are about the **ratio** of width to depth,
not about size: the ribcage is noticeably wider than it is deep, the waist much less so;
the waist is the narrowest point and sits **high**, right under the ribs; the shoulders
are an almost flat shelf on top. The last matters more than the rest: if you go from the
chest ring straight to the neck, you get a conical collar and a fold where the arms
attach. The shelf is set by a ring with a low superellipse exponent (0.62), so that the
top is a plane and not an arc.

### The hand

At arm's length a hand is thirty pixels, and thirty pixels of cone is the loudest "this
is a mannequin" signal a body has: louder than the face, because there are two hands and
they are always in frame.

Detail is not what is needed. What is needed is **holes in the silhouette**. Four
separate fingers with air between them read as a hand at any distance at which a smooth
blob reads as a mitten. Two numbers decide everything: a finger is about 16 mm across,
and they sit 21 mm apart. At 22 mm and 20 mm they merge into one mass, and from there no
anatomy helps: the gaps have already closed.

The arm hangs, so the palm faces the thigh. That sets the axes: the fingers spread front
to back, the palm's thickness runs across the body, the thumb points forward. The other
way round and the hand is turned ninety degrees, which looks broken, not merely simple.
In practice: `ringFrame` for a vertical limb gives r1 along X (across the body) and r2
along Z (front to back), so a wrist is `r1 < r2`, not the reverse.

## The face



Everything else on this body is a limb, and a limb honestly is a tube. The head is not.
An egg with a hairline reads as a mannequin from any distance, and that is what kept the
character synthetic however much the lighting improved.

There are still no asset files. The skull is the same loft, but the rings are shaped
level by level: **width and depth are given as separate numbers at every level**, and
that is the whole difference between a head and an egg: narrow at the chin, widest at the
cheekbones, deeper than wide over the whole height.

What a loft cannot express (a protruding nose, set-in eyes) is made as separate small
pieces welded to the same head bone, so they follow the neck without any extra rigging:
nose, brow ridges, eyeballs with irises, lips, ears.

### Traps

The first version put all the features **inside the skull**. The front surface of the
face lies at `z = the ring centre + its depth radius`, about 0.103 at eye level. I placed
the eyes at 0.073, and they ended up entirely inside the head; only the tip of the nose
stuck out, looking like a patch stuck on. Hence the constant `kFaceZ` and the comment
above it: every feature must be measured from the surface, not from the axis.

The second fix was the size of the eyes. A real eye shows a **strip** of white, not a
hemisphere; with a large bright white the model goggles. The first attempt went to the
other extreme: the iris was blown up to nearly the whole eye, and the face became
doll-like. The working ratio is a 12 mm iris on a 23 mm eyeball, and the strip of white
is opened by the lids, not by the size of the pupil.

### Eyelids, lash line and eyebrows

An eye without lids is a bead lying on the cheek. Two things make a real eye readable:
the skin **overlaps** the eyeball from above and below, and that overlap ends in a dark
line. Most of the work is done by the lash line; the lid itself mainly provides the
shadow above it.

So everything around the eye is computed from the eyeball itself, not from the face. The
centre and radius are named once (`kEyeR`, `kEyeX`, `kEyeY`, `kEyeZ`), the lids and
lashes live on a sphere of slightly larger radius, and the tables of their nodes are
written **in eye radii**, not in metres. Change the size of the eye and the lids follow.

Two numbers that set the expression:

* **a 12 mm iris on a 23 mm eyeball.** Err on the large side and the only thing the face
  can express is surprise.
* **the edge of the upper lid (centre minus half-height) must cross the top of the
  iris.** A lid that does not touch the iris is exactly what people mean when they say
  the model is goggling.

The lash line is placed not at a fixed offset but **on the lid's own edge**, so retuning
the lid drags the lashes along. The lower lashes are noticeably lighter than the upper
ones: drawn with the same weight, they give the face eyeliner.

### Eyebrows and the brow ridge

The ridge is what really casts the shadow that reads as a face, but a tube with a large
vertical radius sticks out at the top too, and then it is no longer a ridge but a
caterpillar lying on the face. The ridge is made low and sunk in: only its middle band
comes out.

The eyebrow is the only feature up there whose shape does not repeat the skull, so the
expression rests on it. The inner ends are set 35 mm apart: closer, and the face frowns
permanently, however you sculpt it.

The eyebrow hair is placed **through the surface of the ridge itself** (`ridgeSurface`),
not by its own set of numbers. The ridge is described as data (`ridge[]`), and both the
tube and the eyebrow read the same array.

### Traps: the ring tilts

The first version of `ridgeSurface` assumed that the ridge ring stands vertically at a
given `x`, and took the point as `z + depth radius`. But the ridge goes back towards the
temple, `addTube` builds rings **perpendicular to the tangent**, and outwards from the
middle the ring is noticeably tilted. The outer half of each eyebrow ended up inside the
ridge.

Head-on it looked decent. Move the camera by 38° and the eyebrow fell apart into three
separate little strokes. That is exactly why `-turn` appeared: a feature set on a curved
surface cannot be checked head-on.

The cure is for `ridgeSurface` to build **the same ring frame** as `addTube` (`ringFrame`
from the segment direction) and to take the point by angle on the ring, not by height
above the axis.

### How to look at it

```bash
person.exe -clear -front 0.55 -shot 3.0
person.exe -clear -front 0.55 -turn 38 -shot 3.0
```

`-front` turns the camera round to the face (the boom always follows), and the number
after it is the boom length in metres: it also raises the point of attention from the
chest to eye level, otherwise the whole face takes up ninety pixels and an eyelid cannot
be made out. `-turn` swings the frame to the side: **the second frame is mandatory**,
since anything set on a curved surface looks right head-on in any case. `-shot` saves the
frame and exits.


## Screen-space reflections (SSR)

The scene already contains all the reflections needed (the lamp, the sign, the person),
just not in the right place. SSR shoots the reflected ray through the depth buffer and,
having found the surface the ray would hit, takes the pixel from there. Cheap, and
strictly limited to what is on screen: anything off frame, behind the camera or blocked
by something else simply has no reflection. That is the honest limit of the method.

Toggled with `F10`.

### The prepass was repacked

For a reflection to know how sharp it should be, per-pixel roughness was needed. Instead
of a second render target, the normal is packed **octahedrally** into two channels, and
roughness took the freed third:

```
rg  normal, octahedral
b   perceptual roughness
a   linear depth along the view axis
```

The error of octahedral encoding in 16 bits is far below what a reflection or occlusion
can show, and a second MSAA resolve and an extra strip of memory were not needed at all.

### The trap I stepped into

The first version **did nothing**, and it looked convincing. The prepass wrote the
material's roughness (0.94 for the ground), while the SSR threshold is at 0.32. That is,
on wet asphalt, exactly what all this was started for, tracing never ran even once. The
bright streak on the floor that I took for a reflection turned out to be the old
highlight: it was visible with SSR off too.

The cure is that the prepass **must** run `applyWeatherSurface()`, the very same function
as the shading pass. Rain turns 0.9 into 0.08, and that is what decides whether to trace.
Without it a wet street reports itself as dry chalk.

I then checked not by eye: toggling `F10` changes the lower half of the frame twice as
much as 300 ms of scene animation.

### What else is worth knowing

* A fade at the screen edge is mandatory, otherwise reflections break off in a hard line
  exactly where the frame ends, and the eye catches on precisely that.
* The thickness window: the depth buffer stores a surface, not a body. Without an
  assumption about its thickness, any ray passing behind a thin object will report a hit
  on it.
* The step grows geometrically: fine where the contact reflection lives, and coarse in
  the distance, where a fixed step wastes all the samples.
* **Metals are not distinguished**: the prepass has no channel left for metallic, so a
  mirror metal reflects the same 4% as a dielectric. Noticeable only on the gun barrel.

## Camera: DOF, motion blur, colour grading, grain

A real lens focuses at one distance, and a real shutter is open for a finite time. The
eye reads the absence of both as synthetic: that is the difference between a "render" and
a "shot". All of it lives in `PostFX` and is fed by the prepass geometry buffer; without
it both effects simply do not switch on.

**Motion blur** is reprojection based: where the pixel was in the previous frame sets the
direction and length of the smear. It knows only about **camera** motion, because
per-object velocity vectors are not stored anywhere. For a camera circling the character
that is honest; for a car crossing the frame it is wrong. The smear length is capped,
otherwise a sharp mouse jerk rubs the whole frame into mush, and the cost of the samples
stops buying anything.

**Depth of field** is the circle of confusion from the distance to the focal plane,
gathered with a Poisson disc. The key detail: each sample is weighted by **its own** blur
radius, not the centre one. That is what stops a blurred background smearing a sharp
foreground, while still letting the background spill past its own edge: the asymmetry a
real lens has. Focus comes from `main.cpp` and holds on whoever the camera follows.

**Colour grading happens in linear light, before the tone curve.** Do it afterwards, on
display values, and you get the look of "a photo with a filter": the curve has already
decided what contrast the frame has, and the grade starts arguing with it. Contrast here
pivots around 0.18 grey in log2, so it opens the shadows and closes the highlights
symmetrically instead of just scaling.

**Grain** grows in the shadows. Real film is the other way round, but on screen it is the
dark end that shows banding and flat gradients, and noise pays off most there.

## Cascaded shadows (`src/render/Shadows.*`)

A single shadow map stretched over the whole range spends almost all its resolution on
ground the camera barely sees. So the frustum is cut by distance into four slices, each
with its own map: a `Texture2DArray` of four layers.

Two decisions are the defining ones, and both are about **stability**, not quality:

* a cascade is fitted to the **bounding sphere** of the frustum slice, not to its
  corners. The sphere does not change size when the camera turns, so the projection is
  constant under rotation. Fitting to corners gives a shadow that crawls every time the
  player turns their head.
* the centre is then **snapped to whole texels** of that cascade. Without this the map
  shifts by fractions of a texel every frame and every shadow boundary shimmers, which is
  far more distracting than a slightly softer edge.

The split is a mix of logarithmic (correct for perspective) and uniform (which stops the
first cascade collapsing into centimetres), lambda 0.75.

### Normal offset instead of depth bias

The sample point is shifted outwards along the normal by about one cascade texel. This
removes acne at the source (the receiver stops falling inside its own quantised depth)
and, unlike depth bias, **does not detach the shadow from the object** casting it. The
hardware bias is cut from 900/2.5 to 250/1.6: the normal offset now does all the work.

### PCSS

First a blocker search (8 samples), then PCF over a Poisson disc (16). For a directional
light the penumbra is simply proportional to the distance between blocker and receiver,
so the shadow is sharp where an object touches the ground and soft higher up. A Poisson
disc, not a grid: a regular kernel turns a soft edge into visible bands, while scattered
samples turn it into grain, which the eye takes for noise.

The number of the current cascade travels in a **separate constant buffer** (`b7`), not
in the frame one: it changes between passes, and the frame constants do not.

## Depth prepass, AO and contact shadows (`src/render/SSAO.*`)

Before shading, the scene is drawn once more: depth and normals only. The buffer carries
**the world normal in rgb and LINEAR depth along the view axis in a**, not hardware
depth. This is deliberate: the hardware buffer is non-linear and needs projection
constants to invert, while linear depth in the same sample as the normal lets you
reconstruct the world position with **one texture read and a multiply**: the ray through
the pixel is normalised so that its forward component is exactly 1, and
`worldPos = camPos + ray * viewZ`. Not a single inverse matrix.

Along the way the prepass fills the real depth buffer, so the shading pass gets early-Z,
and `beginScenePass()` **no longer clears** depth.

Two effects from one buffer:

* **AO** is horizon-based (HBAO): walk outwards along several screen directions and track
  the maximum angle a sample raises above the tangent plane. Chosen over a hemisphere
  sampler because it needs no random kernel and degrades into a smooth gradient, not into
  noise.
* **Contact shadows** are a short screen-space ray towards the sun that catches occluders
  a 2048² shadow map over thirteen metres cannot resolve. This is what puts a foot **on**
  the floor rather than above it.

Four things that are easy to get wrong, and how it is done here:

1. **AO multiplies ambient, contact multiplies the sun.** These are different channels on
   purpose: dimming direct light with AO is a classic mistake that turns the scene muddy.
2. **The sampler is point, not linear.** A filtered normal or depth between two surfaces
   is a value that exists on neither of them, and the horizon search reacts to it as to a
   solid occluder.
3. **The MSAA resolve takes sample 0, not the average.** Averaging a silhouette would
   give a depth belonging to neither foreground nor background, and AO answers such a
   false depth with a dark halo.
4. **A bare wall must not occlude itself.** Until 2026-12-26 it did, by up to a tenth close
   by and a fifth beyond twelve metres, and the errors lined up into nested thin arcs, seen on
   plain walls under room lamps (`docs/render/occlusion_arcs.jpg`). The lamps and their
   shadow maps had no part in it. Two roundings did: a sample was placed anywhere in its
   pixel though the depth is that of the middle, and depth is a 16-bit float, in steps of
   4 mm from 4 to 8 metres and 8 mm from 8 to 16. So a sample is moved to the middle of its
   pixel, and only what rises over the plane by more than the two depths can be wrong by
   counts. It takes both: either one alone leaves a pattern.

When AO is off, the buffer is **cleared to white** rather than replaced with a 1×1
texture. The saving from 1×1 looks obvious and is a trap: the shader reads the buffer
through `Load()`, which returns zero outside the texture instead of clamping the
coordinate, so every pixel but one would be fully occluded. That is exactly how it looked
until I fixed it.

The settings are `AOSettings` in `src/render/SSAO.h`.

## Temporal anti-aliasing (TAA)

The projection is shifted by fractions of a pixel every frame, and the frames are
averaged: over a few frames the pixel ends up sifted over its whole area. The offset
comes from the Halton sequence (bases 2 and 3, period 8): any prefix of it is already
spread evenly over the pixel, so the average is unbiased after four frames too, not only
at the end of the full cycle. A regular grid would crawl.

The jitter is inserted **in `setFrameConstants`**, as a shift in clip space, so that the
main pass and the depth prepass are offset identically and do not disagree about what
lies where. Shadow passes project with their own matrices and are deliberately left
alone: the shadow map is filtered in its own space, and jitter there would only make its
edges crawl. The convention is row vectors, so it is "viewProj, then the shift", and the
shift is multiplied by w, which is exactly why it equals a constant number of pixels and
does not shrink with distance.

The resolve itself sits **before** the lens effects, not after. The history must be the
history of the SCENE: if you accumulate after DOF, the blur compounds from frame to
frame, because each frame blurs what the previous one already blurred.

What makes it tolerable rather than "soapy":

* **Clipping by variance, not by min/max.** The extreme values of nine samples give a box
  noticeably larger than the set of colours actually present, and ghosts pass through
  such a box; and on an almost still silhouette you get the opposite trouble: one odd
  neighbour widens the box, and the history stops being corrected at all. The mean plus
  or minus ~one standard deviation describes the same neighbourhood much more tightly.
* **Clip, not clamp.** Moving the history along a straight line towards the current
  colour keeps its hue; clamping the channels one by one invents a colour that was in no
  frame, which on a coloured lamp reads as fringing.
* **YCoCg.** The box is axis-aligned, and in RGB such a box describes the neighbourhood's
  colour set poorly. In YCoCg the luma axis carries most of the variation, and the box
  lies along it.
* **Catmull-Rom when reading the history.** Bilinear sampling is the reason TAA is
  usually blamed for softness: every frame the history is resampled with a fractional
  shift and blurred a little, and that blur accumulates. Five bilinear samples instead of
  nine is the standard trick.
* **Inverse luminance weighting (Karis).** Otherwise one very bright history sample
  dominates the average and flickers: the arithmetic mean of HDR values is not what the
  eye averages, and one "firefly" dot survives eight frames.
* **The first frame after a reset goes with zero feedback.** A history of black is not
  "no history" but a dark frame that then takes a second to fade out. `F9` (teleport)
  resets it too.

There are no object velocities in the engine, so reprojection knows only about the camera,
and a moving character is saved by neighbourhood clipping. That is honest for a camera
flying round the hero, and it is also the limit: per-object velocity remains the next
step, and it will also fix motion blur, which today likewise handles only the camera.

### How much this gives

Measured on the character's silhouette (sum of second differences of luminance along the
vertical: a staircase gives a lot, a smooth edge almost nothing), frame
`-night -clear -shot 3.0`:

| | "staircase" |
|---|---|
| no anti-aliasing | 4.51 |
| 4×MSAA | 4.36 |
| TAA only | 4.00 |
| 4×MSAA + TAA | 3.95 |

That is, **TAA on its own does three times more than 4×MSAA**, and this is expected: MSAA
smooths geometry edges and is blind to a highlight crawling along a wet kerb, because
that is entirely inside one triangle.

In cost (`-novsync`, night, clear): 4×MSAA without TAA 748 fps, 4×MSAA + TAA 610, no
MSAA + TAA 618. So TAA costs about 0.3 ms, and removing MSAA does not pay off: on this
scene everything is bound by the CPU long before the GPU, so MSAA is almost free. That is
why both are left on by default. `-msaa <n>` limits multisampling, `-msaa 1` removes it
entirely; `Y` and `-notaa` switch TAA off.

## HDR backend (`src/render/PostFX.*`, `shaders/post.hlsl`)

The scene is drawn **not into the backbuffer** but into `R16G16B16A16_FLOAT` with linear
radiance that is clamped nowhere: the sun disc sits at 60, and that is fine. Then comes
the chain:

```
MSAA resolve → luminance metering → eye adaptation → bloom → tonemapping → sRGB
```

Two consequences follow that are easy to miss. First: **no scene shader tonemaps any
more**: they output light, not pixels; `tonemap()` from `common.hlsli` was removed on
purpose. Second: the sRGB encoding at the very end is the only gamma in the whole engine,
so all the lighting arithmetic finally happens in linear space, where adding two light
sources really means adding two light sources.

* **MSAA moved to the HDR target**, the swap chain is now single-sample: resolving after
  tonemapping would mean throwing away the very range all this was done for. The resolve
  is our own, weighted by `1/(1+luma)`: with plain averaging one blown-out sample drags
  the whole pixel to white and the anti-aliasing of that edge is lost.
* **Metering** is log luminance into a 256² pyramid averaged by `GenerateMips`. The mean
  of logarithms is the geometric mean, the very one that stops a single lamp deciding the
  exposure of the whole room.
* **Adaptation** is computed in logarithm and ping-ponged through a 1×1 texture, so one
  stop takes the same time in a dark scene and in a bright one. Faster upwards, slower
  downwards, like the eye.
* **Exposure** puts the metered average at `middleGrey` = the photographic `0.18`. This
  became the correct default only with the arrival of PBR: with diffuse at 1/π and a real
  BRDF, the relation between scene radiance and a correctly exposed frame is the same as
  for a camera. Before that it was 0.5.
* **Bloom** is a 6-level pyramid, down with the 13-tap Jimenez filter with Karis
  averaging (without it a single-pixel highlight survives to the very bottom and flickers
  as a fat blob), up with a 3×3 tent and additive blending. The threshold is taken
  **after** exposure, that is, measured in stops above white on screen, not in raw
  radiance; otherwise the same setting would mean different things under different light.
* **ACES** (Stephen Hill's fit) was taken not for the shoulder but for the colour path:
  bright saturated colours go to white like film rather than clipping one channel at a
  time and turning into neon.
* **Dithering** with triangular noise on output: in the dark part of the curve adjacent
  8-bit codes are far enough apart to band.

All the settings are `PostSettings` in `src/render/PostFX.h`.

A known limitation: debug lines and tracers are drawn **before** post-processing, that
is, they go through exposure and tonemapping together with the scene. This suits the
tracers (they bloom), but not so much the debug overlay: in a very dark scene it gets
brighter. That "separate LDR pass after `present`" now exists: the dev panel (below)
occupies it, and the lines could be sent through it too if wanted.

## Studio panel (`src/render/DevUI.*`, `src/game/DevPanel.*`)

Opened with the `` ` `` key (or the `-dev` flag, which is also the only way to get it into a
`-shot`; `-dev 3` opens the fourth page). A rail of five pages on the left: **Weather, Time,
World, Graphics, Debug**. The header is the drag handle and always shows the frame rate, the
clock and the weather; the cross, `Esc` or the same key closes it.

The panel does nothing by itself. Every row points at the variable the engine already runs on,
so a value changed with a hotkey shows up on the same frame, and anything that is an action
(reset, screenshot, shader rebuild, repair, next car, close) is a flag in `DevBindings` that
the application carries out where it handles the key. A row or a card with a hotkey shows it.

### Where it is drawn

Into the back buffer after tone mapping and before present, through
`Renderer::setOverlay(fn, user)`: the panel must not be exposed, bloomed or smeared by TAA, and
it does land in screenshots. The HUD, the minimap, the dialogue box, the showcase and the
skeleton viewer draw through the same layer, so they share its fonts and its smooth lines.

### Shapes and text in one draw call

A vertex carries either a glyph (uv into the atlas) or a **rounded box** (offset from the
centre, half size, radius, stroke, softness), and `devui.hlsl` computes the box's coverage from
the distance to its edge. A corner, a switch, a shadow and a diagonal line are the same
primitive, sharp at any DPI, with no textures.

The atlas has five faces, rasterised by GDI at start-up: body, strong, title, small, and the
Windows icon font (Segoe Fluent Icons, or MDL2 on Windows 10). They are **proportional**: use
`measureText`, never a character count. A code point missing from `kTextRanges` in
`DevUI.cpp` prints as `?`; a new icon goes into `uiicon` and `kIcons`.

Strings are wide everywhere, and a .cpp with Cyrillic in it needs a UTF-8 BOM: a narrow literal
goes through the system code page.

### Layout

Immediate mode: a widget lays itself out, tests the mouse and writes the value in one call.
Plates whose height is known only at the end are reserved first and written afterwards.

* `beginWindow / endWindow`: the rail, the header and a body that **scrolls** when the page is
  taller than the screen. Rows are cut at the edge of the body and cannot be clicked past it.
* `beginCard / endCard` group rows; `stat` tiles pair up two to a line; `choice` is a grid with
  every option in sight.
* The wheel scrolls the page. `Shift` + wheel turns the slider under the cursor: otherwise
  rolling down a page would change every slider that passed under the pointer.
* Arrows move the focus and bring its row into view, left and right change the value, `Enter`
  presses. The focus ring shows only while the keyboard is being used.
* `beginPanel`, `section` and `tabs` are still there for small tool windows.

### Quality presets

`src/render/Quality.h` holds low, medium, high and ultra, once: the Graphics page and the
`-quality` flag (which the launcher passes) both read it. A preset switches only effects that
cost frame time; exposure, contrast and the tone mapper are taste and stay as they are. "Back to
the picture as at start" returns to what this run began with, flags included.

### Test

```
cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include tests\devui_panel.cpp
   src\render\DevUI.cpp src\render\ShaderUtil.cpp src\gpu\Gfx.cpp src\gpu\Vk.cpp
   /Fobuild\tobj\ /Fe:build\devui_panel.exe user32.lib gdi32.lib
```

No device is created. Each check aims a synthetic click at the rectangle the layout reported a
frame earlier, which is the bug a screenshot cannot show: drawn here, tested there. Covered:
the slider's groove and its number, option arrows, buttons, folding, tabs, dragging, the
keyboard, and for the window: scrolling to both ends, rows out of sight not answering, the
focus always brought into view, the rail, the cross and the choice grid.

## Pause menu and the player's keys

`Esc` opens `src/game/PauseMenu`. The game asks for keys by their default name
(`win.keyDown('W')` is "forward"), and `Window` looks the real one up in `src/core/KeyMap.h`,
so code that reads input knows nothing about rebinding. A new key needs one line in
`kKeyActions` to appear in the menu. Menus read `rawDown`/`rawPressed`: arrows, Enter and
Escape never move. No two actions share a key: taking a used one swaps the two, and a debug
shortcut on a taken key is off meanwhile. `Esc`, `F1`..`F12` and the backtick cannot be taken.
Every change is written at once to `controls.txt` in the working folder, beside `person.sav`
(the launcher starts the game in the player's folder, which survives updates and removal).

The world is paused by not running it: the loop shows the last frame again
(`Renderer::presentHeld`) under the menu, because a zero time step divides by zero in many
places. Online it keeps running. Picture and sound set here last until the game is closed;
the launcher's settings are the lasting ones.

Test: `tests/pause_menu.cpp`.

### English and Russian

The text in the code stays as it was written: menus in Russian, what is on screen during play in
English. `DevUI` passes every string it draws or measures through `tr()` in `src/core/Lang.h`,
which has a table for each direction. A number is written `#` there, and parts divided by two
spaces are looked up one by one. A string in no table is drawn as it is, so **a new string needs a
line there**; `node tests/lang_coverage.js` names the Russian ones that have none.

The language is the one picked in the pause menu (`language` in `controls.txt`), else the
launcher's `-lang en|ru`, else that of Windows. The launcher has its own table,
`launcher/lib/lang.ts`, where a missing line does not compile.

## Launcher (`launcher/`)

Installs, updates, checks, configures and starts the game. **Rust (Tauri 2)** does the work,
**Next.js** exported to plain files is the window; nothing needs Node on the player's machine.

```
cd launcher
npm install
npm run dev              the window alone in a browser, over made-up data (?state=new|none|update)
npx tauri dev            the real thing
npx tauri build          src-tauri/target/release/five-stars-launcher.exe and an installer
```

### Making a release

```
build.bat Release package
node tools/release/launcher.js
node tools/release/pack.js 0.1.0 "what is new | что нового"
```

`build_pkg/release/` then holds the zip, `manifest.json` with the hash of every file, and the
installer as `FiveStars-Setup.exe`, the name the download link in the root README.md uses. Upload
**all three** to a GitHub release, not marked as a pre-release (`latest` skips those): the launcher reads
`releases/latest/download/manifest.json`. Files, "For developers", can point it at any other https
address or at a `manifest.json` on the disk, and can start a `person.exe` of one's own instead.
A packaged build (`PM_PACKAGE`) has no source paths in it and runs from its SPIR-V alone. Only
assets tracked by git are packed, without `assets/people` (test fixtures, one of them CC BY).

### What it promises

* A download that is stopped or cut goes on from the same byte.
* The archive is checked as a whole, then every file as it is unpacked into `game.new`. Only a
  complete game is swapped in; until then the old one is untouched, and an update cut between
  the two renames is put back at the next start.
* Nothing outside the manifest is written, and no folder without the launcher's own
  `install.json` is ever deleted.
* The manifest and the archive come over https, or from this machine. The hashes guard against
  damage, not against whoever controls the address: packages are not signed.
* Saves and screenshots are in `player`, apart from the game, and survive updates and removal.

Everything lives in `%LOCALAPPDATA%\com.fivestars.launcher`; `FIVE_STARS_HOME` moves it.

### Who asks what

The launcher installs, sets up and finds servers. The district, the character, the hour, the
weather and the save are chosen on the game's own start screen (`src/game/StartMenu`).
Quality, vertical sync and volume live in one place, the game's `player/settings.txt`: the
launcher changes only the lines it knows (`src-tauri/src/game_settings.rs`), and not while
the game runs. Its copy of the quality presets is held against `Settings.cpp` by a test.

### The first page and the developer's part

The pictures behind the window are the game's own New York: `tools/launcher/shots.ps1` takes
candidates, the chosen ones are `public/ny-1.jpg` and so on (`app/backdrop.tsx`). They take
turns only on the first page and stand still while the game runs. "What's new" is the `notes` of
the newest manifest, or of the installed one without a connection: the first three there, all of
them under Files. A build of one's own and the address of the manifest are at the bottom of
Files, under "For developers", shut unless a build of one's own is in use.

### Servers

A server is somebody's running game (`-host`), up to eight players on one local network.
`src-tauri/src/servers.rs` sends the game's own Discover on UDP 27015 from every adapter;
a host answers with its name, players, port and a `ServerCard` (`src/net/Wire.h`): district,
places, version, title. An older host sends no card and an older guest skips it. Before
joining, the launcher asks the server once more, so the game opens in the host's district and
a full or silent server is reported without starting anything.

### Flags it uses

`-launched`, `-menu`, `-fullscreen` (borderless), `-res 1600x900`, `-rt`, `-lang en|ru`, `-name`,
`-build <version>`, `-server "<title>"`, `-slot`, `-host` or `-join` with the district. With
`-launched` the game does not start itself again (start screen, loading a save): it leaves the
words in `restart.txt`, returns 75, and the launcher starts it with the same settings. Flags are matched as whole words after
the program's own path, so a folder called `my-car` no longer starts the game at the wheel.

### Test

`cargo test` in `launcher/src-tauri`: install, update, rollback, a dropped download, hostile
archives, foreign folders, the command line. `node launcher/tests/e2e.mjs` clicks through the
real launcher and the real game; `node launcher/tests/servers.e2e.mjs` does the same for the
servers, with a script as the player on the other side.

## Renderer

* the swap chain is single-sample, 4x MSAA on the HDR target (falling back to 1x if the
  driver does not provide it);
* shadows: 4 cascades of 2048², sphere fitting, texel snapping, normal offset and PCSS;
  details in the section "Cascaded shadows";
* skinning on the GPU: a palette of 96 `invBind * boneWorld` matrices, 4 weights per
  vertex (indices `R8G8B8A8_UINT`, weights `R8G8B8A8_UNORM`), plus the material in the
  same `R8G8B8A8_UNORM`, metric UVs and a `R8G8B8A8_SNORM` tangent: a vertex is 60 bytes;
* the sky is a fullscreen triangle from `SV_VertexID`, the ray is reconstructed from the
  camera basis;
* the ground is a procedural grid with anti-aliasing through `fwidth` and distance fade;
* debug line rendering with a dynamic buffer.

### Winding test (`tests/winding.cpp`)

Builds a box, the ground, a person, eight animals and seven cars (body, panels, glass,
headlights, chrome, wheel, steering wheel), cuts every mesh into pieces by welding
positions, and for each piece measures where it faces from its own centre: by winding and
by normals. A piece whose normals face inwards is inside out under any loading. The
allowance for a person is 3 pieces: the inner layers of the ears and the lower lip
honestly face their own centre.

```
cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include /DUNICODE /D_UNICODE
   /DPM_SHADER_DIR=L\"C:/projects/person/shaders/\" tests\winding.cpp
   src\render\MeshBuilder.cpp src\render\AnimalMesh.cpp src\anim\Skeleton.cpp
   src\anim\AnimalRig.cpp src\anim\AnimalGait.cpp src\game\Animal.cpp src\game\CarBody.cpp
   src\damage\Deform.cpp src\damage\VehicleDamage.cpp src\vehicle\Chassis.cpp
   src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp src\gpu\Vk.cpp src\gpu\Gfx.cpp
   src\render\Renderer.cpp src\render\RtEffects.cpp src\gpu\RayScene.cpp src\render\ShaderUtil.cpp src\render\PostFX.cpp src\render\IBL.cpp
   src\render\Textures.cpp src\render\SSAO.cpp src\render\Shadows.cpp src\render\Png.cpp
   src\render\Jpeg.cpp src\core\Window.cpp /Fobuild\tobj\ /Fe:build\winding.exe
   /link user32.lib gdi32.lib
build\winding.exe -v
```

## Character mesh

The body is **lofted straight along the skeleton** in the bind pose: each part is a chain
of nodes (position, driving bone, cross-section half sizes, superellipse "squareness").
The rings between two nodes blend the weights at the joint, which is exactly why knees
and elbows bend rather than collapse. The shoes are the same procedure with a
near-rectangular cross-section. The normals are recomputed from the finished geometry.

## Soldier (`src/game/Soldier.*`, `src/anim/WeaponHold.*`, `forge/recipes/person/soldier.cpp`)

The player is a modelled soldier with its own unwrap, not a loft. The mesh is made on the
same rig (26 bones, bind pose, 1.79 m), so it takes the same bone palette: gait, car,
falling and swimming drive it without knowing it is different. The crowd and network
players are still lofts. The files are in `assets/character/soldier`: `soldier.mesh`
(three LODs of the body and the rifle), `body/` 4096 and `rifle/` 2048. If there are no
files, or the `SkinVertex` build differs, the old body is drawn and the game does not
crash.

What matters to know if you touch it:

* **A unique unwrap is a negative `tilesPerMetre`.** Then the shaders take
  `applyUniqueSurface`: UVs are not scaled, the colour is replaced, the mip is limited
  where neighbouring atlas pieces would start to blend. In `ground.hlsl` the normal path
  multiplies UV by the length of the int8 tangent; for an atlas that is a shift of a dozen
  texels.
* **LOD.** The prepass and the scene must draw the same mesh: the scene tests against the
  depth the prepass wrote. Shadows always take the coarsest one. The passes can be told
  apart by `Renderer::inDepthPrepass()`. Levels: 296 / 94 / 24 thousand triangles.
* **Sky fill** in `skinned.hlsl` for slice 100 is the same idea as for the face:
  otherwise dark gear against the sun becomes a black silhouette.

**Grip.** The aiming layer in `Locomotion` puts the wrist on the pistol grip, but without
aiming the weapon just hung on a swinging arm. `WeaponHold` runs last, on the finished
pose: it decides where the weapon is (low ready, across the chest when sprinting, the
line of sight) and closes both hands on it. The hands are modelled clenched around the Z
axis of the bone, so a grip is a point and an axis (`WeaponGrip`). The weapon leads, the
hands follow. If the left arm does not reach, it first takes hold shorter, and only then
is the weapon drawn towards the body. In water and when climbing over, the rifle is on
the back; when falling it stays in the right hand. A shot without aiming raises the
barrel for 0.7 s.

Only the rifle has a model; the other five weapons are still the old boxes.

### Generator

The soldier is made by The Forge: the recipe `forge/recipes/person/soldier.cpp` on the
shared core `forge/core` (section "The Forge" below). `forge\build.bat soldier` builds
`build\forge\forge_soldier.exe`; running it with `-hi -export` writes `soldier.mesh` and
the maps into the current folder, `-hi` without export shoots the soldier from ten sides
into `sheet.png`. `node forge/cli/pack.js <from> <to> <prefix>` compresses the PNGs
losslessly (`soldier_body_`, `soldier_rifle_`). A repeated export matches the files in
`assets/character/soldier` byte for byte, compression included. LODs are obtained by
building again with a smaller mesh and the same atlas packing.

### Test

```
cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\soldier_hold.cpp
   src\anim\WeaponHold.cpp src\anim\Skeleton.cpp src\game\Physique.cpp
   /Fobuild\tobj\ /Fe:build\soldier_hold.exe
```

The mesh file (weights, bones, UVs, normals against winding) and the grip: at the ready,
when sprinting and when aiming both hands must lie on the weapon closer than 4 mm at any
height.

## GPU and Vulkan (`src/gpu/Vk.*`, `src/gpu/Gfx.*`)

The only graphics API is Vulkan (decision of 3 December, item 7 in `docs/forge/PLAN.md`:
low level and Linux/macOS). Direct3D 11 has been removed from the code. `src/gpu` is the
only layer that talks to the graphics card. `Vk.*` is the instance and device, buffers,
images, synchronization2 barriers, compute pipelines, submit with wait, timing by
timestamps. `Gfx.*` is `gpu::Device` on top of it, an immediate-mode device on which the
whole game renderer (`Renderer`, `PostFX`, `IBL`, `SSAO`, `DevUI`), the Showcase and The
Forge's snapshots stand.

* **Vulkan is loaded at run time** (`vulkan-1.dll`, `libvulkan.so.1`,
  `libvulkan.1.dylib`) rather than linked: the build needs only the headers. The whole API
  surface the engine uses is an X-list of functions in `Vk.h`; a new function is one line
  in it.
* **Vulkan 1.3 is needed** (dynamic rendering, synchronization2, timeline semaphores in
  core). On this machine: RTX 5070, a driver with Vulkan 1.4.
* **The validation layer** is switched on by `Context::Options::validation`; every
  warning and error is counted (`validationMessages()`), the tests require zero.
* **Shaders are HLSL, compiled to SPIR-V** by the compiler from the Vulkan SDK (the `dxc`
  from the Windows SDK is built without SPIR-V):
  `dxc -T cs_6_0 -E main -spirv -fspv-target-env=vulkan1.3 file.hlsl -Fo file.spv`.
* **Vulkan SDK** 1.4.363.1 is installed in `C:\VulkanSDK\1.4.363.1` (the `VULKAN_SDK`
  variable): headers, `dxc`, `glslc`, the validation layer. A player does not need the
  SDK, only a driver.

### How the render device works (`Gfx.*`)

The renderer writes as before: it sets the program, textures, constants and state, then
draws. `gpu::Device` turns this into Vulkan 1.3 with dynamic rendering:

* **Pipelines are built on demand** from the program, vertex format, raster, blending,
  depth and target formats, and are cached. None are built during a frame.
* **Bindings are HLSL registers laid out over three sets.** Set 0 is the shared constant
  buffers `b0`, `b3`..`b11` (dynamic offsets, once per pass). Set 1 is push descriptors:
  textures `t0`..`t19` at bindings 0..19, samplers `s0`..`s5` at 20..25. Set 2 is what
  changes on every call: the object `b1` and the bones `b2`. The dxc arguments for this
  are `gpu::shaderArgs()`, the same ones as in `CMakeLists.txt`.
* **Constants** are written into the frame's ring buffer, a call gets only the offset.
* **The fast draw path.** If the program, textures and state have not changed since the
  previous call, the device does not look up either the pipeline or the descriptors again:
  only the new set 2 offsets and the draw itself. The city is about 13 thousand calls a
  frame, and this is exactly what decides whether the frame is faster than on D3D11.
* **D3D conventions are kept** (`-fvk-use-dx-position-w`, a viewport with negative
  height, front face clockwise): shaders and matrices did not change.

**Shaders.** Every entry point from `shaders/spirv.txt` is built by CMake into
`build\shaders\spv\<file>.<entry>.spv`. At startup the `.spv` is taken if the source and
everything it includes are no newer. Otherwise (or on `F5`) the source is compiled by
`dxcompiler.dll` from the SDK and the `.spv` is overwritten. Tools without CMake (tests,
The Forge) fill their cache this way from the first run. If the device rejects a `.spv`
(for example, one built for the old binding layout), it is recompiled from source.

**Switches and variables:**
* `-vkvalidate`: the Khronos validation layer, every message is counted and written to
  `vk_validation.txt` on exit. A scripted run requires zero.
* `PM_GFX_NO_RAYS=1`: the card is taken for one without ray queries (the RTX card on the
  graphics page greys out, `-rt` is ignored).
* `PM_GFX_PROFILE=1`: `gfx_profile.txt` with frame time, GPU time by timestamps, wait,
  acquire, submit and present, and per frame the draw calls, pipeline changes, descriptor
  pushes, barriers, passes and new pipelines (the first 120 frames are skipped).

**The move from D3D11 (3 December).** Five views (`tools/parity/parity.ps1`: park, house,
car, person, fountain) match the old renderer with no structural difference: the mean
deviation is 0.4–1.3 out of 255 per channel. Not bit for bit: each of the two matches
itself exactly, and the difference between them is the rounding of a different compiler
(fxc → dxc) and scan mips built differently. The validation layer is silent in the game
on all five views, in the Showcase, in `gpu_gfx` and `gpu_vk`. Frame time, park view,
`-novsync`, 600 frames after 120 of warm-up, median of five interleaved runs: Vulkan
5.02 ms (p95 5.46), D3D11 5.18 ms (p95 5.67). The GPU is busy 1.34 ms, the frame is bound
by the CPU. Screenshots and numbers: `docs/forge/proof/vulkan.md`.

### Render device test

```
set B=-spirv -fspv-target-env=vulkan1.3 -fvk-use-dx-layout -fvk-use-dx-position-w
set R=-fvk-bind-register b1 0 0 2 -fvk-bind-register t3 0 3 1 -fvk-bind-register s2 0 23 1
dxc -T vs_6_0 -E VSMain %B% %R% tests\gpu_gfx.hlsl -Fo build\gpu_gfx_vs.spv
dxc -T ps_6_0 -E PSMain %B% %R% tests\gpu_gfx.hlsl -Fo build\gpu_gfx_ps.spv
cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include tests\gpu_gfx.cpp
   src\gpu\Gfx.cpp src\gpu\Vk.cpp /Fobuild\tobj\ /Fe:build\gpu_gfx.exe
build\gpu_gfx.exe
```

No window, under the validation layer: a call with a constant buffer, a texture with mips
and a depth test, D3D conventions (clip y axis up, front face clockwise, pixel shader
inputs by semantic), state changes between calls and frames, readback.

### Compute test

```
dxc -T cs_6_0 -E hashFill   -spirv -fspv-target-env=vulkan1.3 tests\gpu_vk.hlsl -Fo build\gpu_vk_hash.spv
dxc -T cs_6_0 -E noiseImage -spirv -fspv-target-env=vulkan1.3 tests\gpu_vk.hlsl -Fo build\gpu_vk_noise.spv
cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include tests\gpu_vk.cpp src\gpu\Vk.cpp
   /Fobuild\tobj\ /Fe:build\gpu_vk.exe
build\gpu_vk.exe
```

A device with the validation layer; The Forge's noise hash over 16 million values matches
the CPU bit for bit; gradient noise into a 2048×2048 RGBA32F image through a storage
image and the copy back matches to within 1.3e-6; the validation layer is silent.

## The Forge (`forge/`)

Our own tool for the game's things: a C++ recipe builds the shape, the core lays out the
unwrap, computes occlusion, bakes the maps, writes a mesh with three LODs and a game data
file, and shoots the thing through the game's renderer. Plan and progress:
`docs/forge/PLAN.md`, `docs/forge/STATUS.md`.

```
forge\build.bat            libraries, forge.exe and all recipes
forge\build.bat park_bench a single recipe (forge\recipes\*\park_bench.cpp)
forge\build.bat tests      libraries and forge\tests\*.cpp
build\forge\forge_test_core.exe         core checks, with numbers
build\forge\forge_park_bench.exe -hi -export   full-size maps, .mesh and .thing
```

Recipes are worked with through `build\forge\forge.exe`: it compiles the recipe itself
and runs it as a separate process, so an error or a crash in a recipe does not bring down
the window:

```
forge look  <recipe> [--set k=v] [--hi] [--nolod]   sheet of snapshots, numbers, checks
forge watch <recipe> [--grab]                       window, rebuild on every save
forge diff  <recipe>                                before / after / difference by frame
forge vary  <recipe> key=a..b x5                    variants of a knob on one sheet
forge check [<recipe>...]                           checks of all recipes
forge new   <name> --from <recipe>                  copy of a recipe under a new name
```

Everything is written into `build\forge\look\<recipe>\` (`sheet.png`, `numbers.txt`,
`diff.png`, `vary.png`, `window.png`). On every save `watch` makes a quick draft (16-ray
occlusion, half-size maps, no LOD) and right after it the full one; a new save stops the
run in progress. How an agent should use this: `forge/AGENT.md`.

The recipe's own switches: `-draft <folder>` (draft for forge.exe), `-quick`, `-hi` (full
atlas size), `-export` (mesh and `.thing`, no window), `-nowrite` (do not write maps),
`-nolod`, `-set key=value`, `-noview`. Every run writes `forge.log` with the time of each
step.

**Core** (`forge/core`): `shape` is pieces and primitives (box, loft, extrusion, body of
revolution, sweep, cable), the context `G` in `With k;` scopes; `field` is distance
fields, a mesh from a field (surface nets), simplification, cutout, edge flange, profiles
on a plane (`curve2`, `Sampled2`, `sdExtrude`); `charts` turns any mesh into pieces with
an unwrap by projection along the axes (scraps at three-axis junctions are glued to a
neighbour), LOD simplifies inside a piece with a pinned boundary; `ao` is occlusion by
rays over a BVH; `atlas` is packing and baking; `paint` is materials (cloth, plastic,
metal, wood, enamelled cast iron, zinc); `mesh` is the `PMSK` file; `thing` is the game
data; `param` is the recipe's knobs (`param`, `iparam`, `-set`); `check` is the checks
(mesh, unwrap, colour, skinning, seams, LOD, budget) and the sheet tiles (wireframe,
unwrap, maps); `draft` is the draft the recipe hands to the `forge` program; `view` is the
viewer and the sheet of snapshots; `run` is the standard recipe run.

**A thing** is a mesh plus data for the world. The recipe fills `Recipe::data`: mass,
sound, collision shapes (box, capsule, sphere, convex) with a surface material (`wood`,
`metal`, … as `Surface` in the engine), edges, sockets (name, kind, position, rotation)
and action points (where to stand, where to look, which socket). With `-export`, next to
the `.mesh` a text `<name>.thing` is written (format in `forge/core/thing.h`), and
`checkThing` checks the data: mass is set, the action sockets exist, the gaze is
horizontal, the collision does not go outside the bounds. An error in the data is return
code 2.

**Snapshots.** A recipe without its own frames gets five, framed to the bounds (three
quarters front, front, side, three quarters back, close-up). After them the sheet always
has the same ones: against the light, night (moon and lamp), 15 m with the LOD the game
shows from that distance, and a data frame: the data as lines (collision in light blue,
edges in yellow, action points in green with a gaze arrow, sockets as axes). Behind the
frames are the wireframe, the unwrap with texel density as colour and the map grid. The
scene (floor, background, shadow distance) stretches to fit the size of the thing. Two
runs of one recipe give frames identical to the pixel.

## Controller (`Character.cpp`)

The character **does not strafe**. It turns towards the input, and velocity follows the
facing direction:

* turn rate falls with movement speed: standing, the turn is sharp; at a sprint the arc
  is wide;
* angular velocity itself goes through a damper, so a turn accelerates and dies away
  rather than switching on instantly;
* on a near about-turn (>~90°) a sharper turn is allowed, but speed pays for it: a
  "pivot";
* on a sharp turn the target speed is cut: nobody sprints through a bend.

## Locomotion (`Locomotion.cpp`)

The layers are computed in order.

**1. Timing.** The cycle length `stride` grows with speed, cadence = `speed / stride`.
The phase is advanced by **distance travelled**, not by time.

**2. Foot placement.** The stance foot is rigidly fixed in the world: there is no sliding
by construction. The lift-off moment is limited not only by the stance fraction as a
function of speed but also by the **maximum travel of the stance foot** (`contactTravel`):
if the foot drifts back further than the leg can reach, IK starts pulling the pelvis down
and the character crouches forever. This same limit also creates the flight phase of
running.

The next placement point is predicted every frame: the body position is integrated
forward **along the turn arc** (4 sub steps with the current angular velocity), so the
leg leads into the turn instead of dragging sideways. At speed the feet converge towards
the centre line, and in a bend they are placed inwards, for the lean.

The foot roll is a real one: heel contact → flat → lift-off over the toe, with the pivot
travelling from heel to toe, and the ankle computed **relative to that point**. This also
almost entirely compensates for the pelvis sag on a long step.

**3. Standing still**, a foot is moved on an event: if the current support has drifted
from the desired stance by more than a threshold (in distance or angle), a short
adjusting step. Hence turning on the spot is done by stepping over, not by spinning on
the floor.

**4. The body is derived from the feet.** Not the other way round:

* the pelvis is drawn towards the centre of support (weighted by stance phases), hence
  the sway;
* the pelvis rotation is taken from the difference of the feet's fore-and-aft positions;
* the chest counter-rotates against the pelvis and **lags** on a fast turn, the head
  leads: the classic "the body catches up with the gaze";
* the arms swing in antiphase to the leg on the same side, also from the foot positions;
* the lean into a bend comes from the real centripetal formula `atan(v·ω / g)`, the
  forward lean from the longitudinal acceleration;
* at foot contact an impulse is thrown into the vertical pelvis spring: the impact and
  the absorbing of the landing;
* the pelvis height is then squeezed down iteratively: it drops just enough for both legs
  to reach. A natural "bob" comes out by itself, without a curve.

Almost all of this goes through critically damped springs (`Spring1`, `Spring3`), which
is why movements have inertia and do not snap.

**5. Leg IK** is a two-bone solution by the law of cosines, the knee pole points forward
and slightly outwards, more strongly forward in the swing phase. The toes bend further at
lift-off.

## What to tune

`LocoConfig` in `src/anim/Locomotion.h` and `MoveConfig` in `src/game/Character.h` hold
all the gait and control numbers, with comments. The most noticeable:
`contactTravelSlow/Fast` (step length against pelvis sag), `armSwingGain`,
`leanTurnScale`, `spineCounterYaw`, `turnRateStand/Run`.

## Showcase (tests/showcase.cpp)

A separate window: the engine's main things stand on one small paved square and are lit
by the real pipeline (cascaded shadows, IBL sky light, SSAO and contact shadows,
post-processing). There stand a bench from The Forge, a plane tree from the city tree
generator, a person walking on their own skeleton with their own gait (skinning on the
GPU), and a CarBody car on a turntable. At night the headlights shine as spotlights with
shadows. The Showcase uses only the public API of `Renderer` and `DevUI` and links only
the modules of these four things: without the world, the crowd and the game loop.

Controls:
* the left mouse button rotates the camera, the right one pans, the wheel zooms;
* `1`..`5`: everything, bench, tree, person, car;
* space pauses the animation, `Tab` hides the panel;
* `F5` reloads shaders, `F12` takes a screenshot, `Esc` quits.

Panel tabs:
* **Scene:** frame, FOV, animation and its speed, gait, appearance (six palettes and the
  soldier), car model, turntable, choice of tree.
* **Light:** time of day, sun rotation, sun and sky strength.
* **Render:** exposure, bloom, SSAO, contact shadows, TAA, DOF, motion blur, SSR,
  wireframe, tone curve, contrast, saturation, grain.
* **Info:** frame time, triangles, step and cadence, what is missing.

`showcase.exe -shot 3` runs 3 seconds of 1/60 s steps. Then it writes
`showcase_overview`, `_bench`, `_tree`, `_person`, `_car` (.bmp) and `showcase.log` into
the working folder and exits. Finished frames are in `docs/forge/proof/showcase_*.png`.

Build: the `cl` line in the file header, run from the root in a vcvars64 shell. The exe
is put into `build_showcase\`, not `build\`. The renderer takes shader sources from
`PM_SHADER_DIR` (the build line points to `shaders\` in the root), and puts SPIR-V next to
the exe in `build_showcase\shaders\spv\`.

What the Showcase reads:
* `build_showcase\bench\`: on the first run the bench is exported by
  `build\forge\forge_park_bench.exe -hi -export`;
* `assets\city\trees\trees.pmtm`;
* `assets\character\soldier\`;
* the scans `pavingstones070`, `grass001`, `bark001`.

If something is missing, the panel says so, and the rest is drawn.

Notes:
* The renderer has no alpha test, so the leaves are made as geometry. Real leaves are
  scattered over the generator's foliage cards: 6 vertices and 4 triangles per leaf. The
  leaf normal is blended with the bent normal of the crown, and occlusion is baked from
  the tree.
* An open square sees the whole sky, while a street sees only a strip between the houses.
  With the game's balance the sky here overpowers the sun, and the shadows are not
  visible. So by default the sun is ×3.5 and the sky ×0.6 (the "Light" tab).
* The clock-driven sun stays on the −Z side all day, that is, behind the scene. A 100°
  rotation brings it round to the camera.
* The DOF sharpness band grows with camera distance. Otherwise the wide shot is half
  blurred.
* The person walks in a circle and looks into the turn, so they are shot from that side.
  In `-shot` mode the frame is taken when the circle has turned them to face the sun.

## People from the inside out

`forge/lib/anatomy` builds a person from bones, muscles and skin, all our own; `forge look anatomy` shows it. Plan and
owners: [anatomy/PLAN.md](anatomy/PLAN.md). Not used by the game yet.
