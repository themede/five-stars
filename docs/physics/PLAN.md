# Physics: plan

Cars crumple and break for real, people fall and get up with a body rather than a pose,
objects fly apart into pieces. All our own, on our own solver, without anyone else's
code. The idea is taken from soft-body car simulators: a car is a lattice of nodes and
beams, not a rigid box with dent stickers on it.

Drawn up 3 December 2026. The user allowed everything to be done without confirmation.
Progress and proof: `docs/physics/STATUS.md`, pictures in `docs/physics/proof/`.

---

## 1. What exists now

| Where | What it does | Assessment |
| --- | --- | --- |
| `src/vehicle/Chassis.*` | rigid body with 6 degrees of freedom, 4 ray wheels, Pacejka, ABS/TCS/ESC, water, 240 Hz | good, verified by `vehicle_chassis`. We keep it |
| `Chassis::solveCollisions` | car body against the world: a rectangle in XZ against AABB | weak: the car body shape does not change after a crash, a post and a wall differ only by the number `radius` |
| `src/damage/Deform.*` | up to 40 spherical dents in the car body frame | good for small things (a bullet, a poke), bad for large ones: no frame bending, the nose does not get shorter |
| `src/damage/VehicleDamage.*` | panels (in place / hanging / torn off), glass, tyres, camber, engine, lights, events | good semantic layer. Decisions are made from joules and heuristics, not from what actually bent |
| `src/damage/Debris.*` | boxes with contact at 8 corners, pairs by SAT, sleep, water, wind | good. This is a ready-made solver for small rigid bodies |
| `src/damage/Breakable.*` | a fence as a strength reserve, a chain of neighbours, debris as boxes | works, but there are no pieces: the barrier vanishes and throws out random chunks |
| `src/game/Objects.*` | crates and bins as debris that can be pushed | good, but lives in four lists at once |
| `src/anim/Knockdown.*` | a fall as an inverted pendulum, the race for the capture point, getting up along a trajectory | the race (fell or stayed up) is good and tested. The fall itself is a pose, not a body: the arms do not brace, the body does not break over a kerb |
| `src/game/Crowd.*`, `CarContact.*` | people are circles in XZ, a car pushes them and knocks them down | good for walking. A car hit ends in a pendulum pose |
| `src/game/Traffic.*` | cars drive on rails, a crash = sliding in 2D | good for the traffic flow. Traffic cars do not physically collide |
| Threads | not a single one | the whole frame on one core |
| Save, network | car: type, place, angle. No damage in either | needs adding |

The branch `wip/city-sessions` (not verified): car classes (16 kinds), tyre and gearbox
settings, `bodyOffsetZ` (car body box not centred on the centre of mass), `CarBodyModel`
with car parts from a file. There is no damage there. The lattice generator has to
understand `bodyOffsetZ` when this branch arrives in `main`.

## 2. What we keep and what we change

| We keep | Why |
| --- | --- |
| Chassis: suspension, tyres, transmission, engine, assists | driving is verified by numbers, soft node tyres would give different and worse handling |
| `VehicleDamage` as the semantic layer and its events | the game, sound, smoke and HUD already read these events |
| `DentField` for small dents | a lattice with a 15–20 cm spacing will not show a bullet mark or a parking-lot poke |
| The race for balance from `Knockdown` | it decides "stayed up or fell", and that is already proven by tests |
| Getting up from `Knockdown` | becomes the target pose for a body that gets up by itself |
| Crowd circles and `CarContact` | for walking and pushing this is correct and cheap |
| Traffic rails | a hundred cars in the distance must not cost any physics |
| `Debris` | becomes a facade over the new solver, the API does not change |

| We change | To what |
| --- | --- |
| Car body collisions with the world | lattice nodes and skin triangles against the world and other cars |
| Crumples by energy | crumples by lattice deformation: beams yield and break |
| Hanging door, camber, lost wheel, glass by heuristics | by what happened to the beams of the hinge, the glass frame, the hub mounts |
| Rebuilding the mesh from a dent field on the CPU | the vertex shader assembles the vertex from lattice nodes |
| A fall as a pendulum pose | an active body of 16 parts with joints and motors |
| Fence and bench as AABB with a strength reserve | pieces cut in advance, linked by bonds with strength |
| `IBarrier` (the car asks the barrier in the middle of the solve) | not needed: the pieces physically stand in the way, the bonds break by themselves |

There is no third-party physics engine and there will not be one. We rely on published
work (XPBD, small sub steps, sequential impulses with warm starting and soft correction
springs), the code is all our own.

## 3. Architecture

### 3.1 One world, one solver

`src/phys/` is the world in which everything that moves lives: car lattice nodes, rigid
bodies (parts of people, debris, fence pieces, crates), joints and bonds.

There is one world: shared islands, shared sub steps, a shared thread pool. There are two
solvers, according to what each does better:

* **Lattices (cars): XPBD with small sub steps.** On each sub step: predict positions,
  one iteration over beams and node contacts, recompute velocities from positions.
  Stiffness is set by compliance, not by the iteration count, so steel and rubber are
  solved by the same code, and nothing blows up at a large mass ratio.
* **Rigid bodies (people, debris, crates): sequential velocity impulses, on the same
  sub steps.** Contacts are searched once per outer step with a margin, joints and
  contacts are solved in one loop: warm start (the impulse of the previous sub step),
  a solve with a soft spring against drift and penetration, a position step, a
  "relaxation" pass that removes the correction velocity. At first bodies were also
  solved by positions (XPBD); boxes at rest rocked, a tower fell, an arm on the ground
  crept: a position pass cannot divide weight between corners in one go and cannot
  "take back" a shift already made, and velocity friction does not hold a shift made by
  a joint after it. Details in STATUS.md, Ph2.

The coupling of lattices with bodies (a person against a car, Ph9) goes through an
impulse: the node-body contact is solved on the node side by positions, and the body is
given the impulse λ/h at the contact point; for that sub step the body is a moving shape
as far as the node is concerned.

Constraint types:

| Constraint | Where |
| --- | --- |
| distance with plasticity and breaking | car beams |
| compression only / length limits | support beams (nodes do not pass through each other) |
| hinge, cone with twist, universal | human joints, door hinges |
| angular motor (PD to a target orientation) | human muscles |
| bond with strength | fence pieces, benches |
| contact with friction | nodes: by positions; bodies: by velocities, with rolling and spinning friction |

### 3.2 Time

* The outer step is constant, **1/240 s** (the same as the chassis), with an accumulator
  and interpolation for rendering. `-shot` runs at 1/60, that is, exactly 4 steps.
* Sub steps by island type: a crashing car 8 (1920 Hz), a person 4 (960 Hz), debris 2
  (480 Hz). An island of mixed types takes the largest.
* We do not do more than 6 outer steps per frame: when a frame stalls, time slows down
  rather than going into a spiral.

### 3.3 Islands, sleep, threads

* Every outer step bodies are gathered into islands (union over joints and candidate
  contact pairs). An island is solved by one thread as a whole, so the result does not
  depend on which thread took it: single-threaded and multi-threaded runs match bit for
  bit.
* An island falls asleep if its total kinetic energy stays below a threshold for 0.5 s.
  A sleeping island costs zero. It is woken by contact with an awake one or by an
  external impulse.
* Our own task system: `hardware_concurrency - 2` worker threads (18 on the 265KF:
  8 performance cores and 12 efficiency cores, no hyperthreads). The most expensive
  islands are handed out first. The main thread only waits for the results to be
  collected.

### 3.4 Collisions

* **Statics** are cut into 64 m cells, each with its own AABB tree (built at load time,
  later delivered ready-made by the forge). Shapes: box, rotated box, convex hull of up
  to 32 vertices, triangle mesh, height field. Today's city (the `SolidBox` lists) goes
  in there unchanged.
* **Dynamics**: a 4 m hash grid, fat AABBs once per outer step, pairs and islands from
  that.
* Contact candidates are collected once per outer step with a margin for the distance
  travelled in a step; on sub steps there is only a cheap exact test.
* Shape pairs: sphere (node), capsule (body part), box, convex, triangle, height field.
  Separately: a node against a triangle of another car and a capsule against car
  triangles. This way a car wraps around a post thinner than the node spacing: the post
  is a capsule, and it presses on the skin triangles instead of slipping between nodes.
* There is no tunnelling at 1920 Hz: at 100 km/h a node travels 1.4 cm per sub step with
  a radius of 3 cm. Bullets remain rays, as now.

### 3.5 The car: lattice plus chassis

A car lattice: 200–300 nodes, 1200–2000 beams, 300–500 skin triangles. Groups: frame,
bumpers, bonnet, boot lid, doors, wings, roof and pillars, radiator, engine, wheel
subframes, glass.

Beam types: frame, skin, brace, support (compression only), hinge, latch, mount (hub,
engine), glass frame. Each has: stiffness, damping, yield limit in compression and in
tension (compression is lower: sheet folds more easily than it stretches), hardening,
breaking threshold.

**Plasticity.** After a sub step each beam's strain is computed. Above the yield limit
the rest length shifts towards the current one (the metal stayed bent), and the limit
grows by the hardening. Above the threshold the beam breaks. Plastic work accumulates by
group: this is how `VehicleDamage` knows how many joules the radiator absorbed and how
many the door.

**The hybrid with the chassis, the main decision of the plan.** Driving stays on the
proven rigid chassis. The lattice sleeps while the car body is not touching anything:
this is free, and handling does not change by a single percent. As soon as a skin node
comes closer to something than the margin, the lattice wakes up:

1. node velocities = body velocity + rotation;
2. suspension forces go into the strut top nodes, tyre forces into the hub nodes (a torn
   off hub stops holding the car up by itself);
3. every outer step the rigid body is derived from the lattice again: centre of mass,
   momentum, angular momentum, rotation by shape matching against its current rest
   shape;
4. when the contacts are over and the lattice has calmed down, it falls asleep with the
   new rest shape, and the chassis drives on.

After a crash the lattice hands the chassis what got bent: the displacement of the wheel
mounting points (wheelbase and track), camber and toe from the hub axis, the steering
from the tie rod node, a torn off wheel. A crooked car drives crooked not because it is
written that way but because that is how its wheels stand.

The node masses must give the same mass, centre of mass and moments of inertia as
`ChassisSpec` (within 5%), otherwise the "asleep / awake" transition would jerk the car.

**Car against car.** The nodes of one against the triangles of the other and the reverse,
both lattices in one island. Traffic on rails, when there is a threat of contact (or a
loss of control), turns into a real car: chassis plus lattice with its velocity. Only an
intact car far from the player goes back onto the rails.

**What counts as broken** (decided by `VehicleDamage`, but from the lattice):

| What | By what sign |
| --- | --- |
| door, bonnet, boot hang | the latch beams broke |
| torn off | the hinge beams broke: the part goes into debris with its own dented shape |
| bumper, mirror torn off | the mounts broke |
| glass | the glass frame is skewed beyond a threshold or a direct hit. The windscreen (laminated) cracks and stays, the side and rear ones shatter and fall out |
| headlight | the nodes of its triangle shifted plastically by more than 1.5 cm or a direct hit |
| radiator, engine | plastic work in their groups, the block being pushed in |
| wheel knocked out, torn off | the hub axis moved off rest; the mounts broke |
| door jammed | the doorway is skewed beyond a threshold: you can only get out through another one |

A hanging door, while the lattice sleeps, is a small rigid body on a hinge (`phys`), not
a formula in `VehicleDamage`.

### 3.6 How the mesh follows the lattice

Each render vertex is bound to a lattice triangle: two barycentric coordinates and an
offset along the normal. The vertex shader assembles it from three nodes, and the normal
is rotated by the same rotation as the triangle. The nodes of all cars lie in one
structured buffer (256 nodes per car, 16 bytes per node), an intact car reads the shared
rest shape of its type. The binding is computed at load time (under 10 ms per car) and
is checked by the forge.

**Changed during the work (Ph6).** Binding to triangles is not suitable: the lattice is
coarse (hundreds of nodes per car body), the loft bends by itself between nodes, and a
vertex seated on a triangle drifted by 9 cm on average. A vertex is carried by the four
nearest nodes of its part (`src/phys/SkinBind`): the weight is by inverse square distance
with a cut-off at the fifth node (the weight is continuous, there are no seams), each node
with its own rotation: the polar part from neighbouring beams, Müller's 2016 iteration.
It is computed on the CPU and only while the lattice is moving (0.17 ms per car per
frame), then `Renderer::updateDynamicMesh` on top; a sleeping car draws the last mesh.
A shader with a node buffer is not needed. The lattice is built to fit the drawn car
body (`CarProfile`, measured by `src/game/CarSkin`): windows, doors, bonnet and roof
line are where they are drawn; the load-bearing part (bulkhead, longitudinals, engine)
follows `CarDims`. The Kenney models (`assets/cars`) are 1.5–1.8 times larger than the
dimensions in `ChassisSpec`; which of them to draw over the lattice is a decision for
Ph12.

Small on top of large: `DentField` stays (bullets, pokes) and is added in the same
shader. Creases are denser where a lattice triangle is compressed: a fold is where the
metal has really folded. Within one part the metal crumples but does not tear; only the
joints between parts tear.

### 3.7 The person: an active body

16 parts: pelvis, belly, chest, head, 2 upper arms, 2 forearms, 2 hands, 2 thighs,
2 shins, 2 feet. Shapes: capsules, feet and pelvis as boxes. Masses by anthropometric
fractions of this person's mass, sizes from their height (`Physique`, `HumanRig`):
everyone falls with their own body.

Modes:

| Mode | Who drives | When |
| --- | --- | --- |
| animation | gait, as now | always, while nothing has happened |
| active body | physics, motors pull towards the animation pose | push, hit, stumble, fall |
| reaction | physics, the target pose is built on the fly | falling: hands to where the ground will be, head tucked in, bracing |
| limp | physics, weak motors | unconscious, dead |
| getting up | physics, strong motors, the target is the getting-up path from `Knockdown` | lay down, calmed down, alive |

**Handover animation → physics.** The bones of the current pose become bodies, part
velocities are taken from the last two poses. The character controller gives the body up
(`Character::setDown`, as now), physics writes the position.

**Physics → animation.** When the body is on its feet and getting up has ended: the
pelvis gives the character's position and rotation, the pose blends from the physical one
to the gait over 0.25 s.

**Balance.** The race for the capture point from `Knockdown` decides whether to take a
step and where; the leg motors take the step. While the race is not lost, the pelvis is
supported by a small "helping hand" that weakens with the force of the hit. Race lost:
the helping hand lets go, the fall reaction starts.

**Stumbling.** While a person moves by animation, the path of the swing foot is checked
against edges (kerb, step, a person lying down). The foot caught above its clearance:
the body switches to active mode with the foot stopped against the edge.

**Hits.** The hit on each part is recorded as an impulse; head, chest, pelvis and legs
are translated into `HitZone` and go into `BodyWounds::hitBlunt`. A fall from a balcony
breaks whatever you landed on.

Far from the player (beyond 60 m) the old `Knockdown` pendulum remains: it is cheap and
already right in timing.

### 3.8 Objects that break

An object is pieces and bonds between them. An intact object stands as static (zero
cost). A hit computes the impulse through each bond; a bond above its strength breaks,
and the pieces become rigid bodies. A bond with the ground breaks the same way: a fence
post is pulled out rather than disappearing. A piece that falls on the neighbouring span
can finish breaking it (this already exists in `Breakable`, the idea stays).

Debris falls asleep, small bits fade out after a while, large ones stay lying. The pool
is limited; in an open world debris 150 m from the player is removed when nobody is
looking at it.

### 3.9 Wiring into the game

* `VehicleDamage::events()` remain the input for sound, smoke and HUD.
* Hits on people go into `Wound`, sound into `Mix::impact`, witnesses into `Wanted`.
* `Crowd` keeps pushing circles; a strong hit hands the person over to physics.
* **Save**: version 2, new lines are optional, old files can be read. Car: the lattice
  rest shape (node offsets in mm), broken beams, part states. Broken objects: which
  bonds are broken and where the pieces lie.
* **Network**: each car and each body is computed by its owner (the player who drives,
  or the session host for passers-by). Everyone else gets the body state 20 times a
  second and node offsets only after a change (up to 1.5 KB per crash).

## 4. Budgets

Target: 60 frames at 2560×1440 on an RTX 5070 and a Core Ultra 7 265KF.

| How many at once | Usually | Worst case (stress scene) |
| --- | --- | --- |
| cars with an awake lattice | 1–3 | 12 (pile-up) |
| real cars with a sleeping lattice | up to 40 | 40 |
| cars on rails | 100+ | 100+ |
| active human bodies | 0–4 | 32 |
| people on animation | up to 200 | 200 |
| moving debris and pieces | up to 50 | 150 (pool of 512) |
| intact destructible objects | thousands | thousands (static, zero) |

| Cost | Target |
| --- | --- |
| an awake car, one core | ≤ 0.5 ms per frame |
| an active human body | ≤ 0.15 ms per frame |
| 150 moving debris | ≤ 0.5 ms total |
| all physics, wall clock, stress scene | ≤ 4 ms (in parallel on worker threads) |
| physics on the main thread | ≤ 1 ms |
| deformation in the shader, 40 cars | ≤ 0.3 ms GPU |
| frame in the stress scene | 99% of frames ≤ 16.6 ms over 60 s |
| memory per car | ≤ 100 KB |
| network: a body in motion / a crash | ≤ 4 KB/s / ≤ 1.5 KB one-off |

The user mentioned the number "5–10" without saying of what. If it is players on the
network, the budgets above hold 10 players with cars; if it is kilometres of world, it
does not affect physics (static cells are loaded as you move).

## 5. What an asset carries: data for the forge

Until the forge can do it, the engine builds the same data itself: the lattice from
`ChassisSpec`, the body from `HumanRig` and `Physique`, the pieces from the prop's boxes.
And it writes them in the same format, so the forge will have a reference. The format is
text, `.fphys`, and later goes into `.fpk` as a section. SI units, the author's car
frame: y = 0 is the road, z = 0 the middle of the wheelbase, +Z forward, +X right,
+Y up.

### 5.1 Car: `phys_car`

```
phys_car 1
mass 1350                         kg; the sum of node masses must match within 1%
cg 0 0 0                          centre of mass; nodes are given from it, hence 0 0 0 within 1 cm
ground -0.52                      where the ground is under a car standing on its wheels
node <id> <x y z> <kg> <radius> <group> [surface] [hub|strut|steer|engine|seat|axle|pinned]
beam <a> <b> <type> <k N/m> <c N·s/m> <yield_comp N> <yield_tens N> <harden> <break> [group [bar]]
     type: frame | skin | brace | support | hinge | latch | mount | glassframe | limit <min> <max>
     yield: the force on the beam in newtons at which the metal yields (0 = does not yield);
     harden: how much the yield grows per unit of plastic strain;
     break: plastic strain as a fraction of length (0.3 = 30%), 0 = does not break;
     limit: free travel as a fraction of length (0.9 1.1)
     bar: an edge without skin but solid (a door opening frame): other cars run into
     it; a line without this word is read, and the beam then touches nothing
fold <p> <a> <b> <c> <stop m> <k N/m> <yield N> <group>
     the section folds along itself: p keeps its place along a-b and a-c until yield
     and does not come closer than the stop
     an optional ninth word, press in N: a panel's point, held at its height over
     a, b, c and dented past that force; k is then the panel's
tri <a> <b> <c> <material> <group>           skin: collisions and render binding
group <name> <kind> [render_part] [tear_off_mass]            all groups before the first node
     kind: body bumper_f bumper_r hood trunk door_fl door_fr door_rl door_rr
          mirror_l mirror_r glass_front glass_rear glass_side* lamp_* radiator engine
          wheel_fl wheel_fr wheel_rl wheel_rr seat_*
wheel <fl|fr|rl|rr> hub <inner> <outer> strut <node> steer <node|-> radius <m> width <m>
hinge <group> <node1> <node2> latch <beam...>
mark <name> <node...>                         nodes by which a hit is measured
glass <group> <laminated|tempered> frame <node...> part <render_part>
lamp <id> tri <triangle> part <render_part>
seat <id> hip <node> wheel <node|->           where a person sits and where the steering wheel is
```

What the engine already writes and reads (Ph4, `writePhysCar` / `readPhysCar` in
`src/phys/CarLattice.cpp`), and what follows from that for `forge`:

* nodes are given from the centre of mass of a car standing on its wheels, Z axis
  forward, Y up; `mass`, `cg` and `ground` are not read by the engine: they are checks
  for `forge check` (mass and centre are computed from the nodes);
* `group`: so far only name and kind; the names the generator gives match the kinds:
  `body bumper_f bumper_r hood radiator engine door_fl door_fr
  [door_rl door_rr] wheel_fl wheel_fr wheel_rl wheel_rr glass_front glass_rear
  glass_side_l glass_side_r`; `render_part` and `tear_off_mass` come with Ph6;
* `beam`: stiffness `k` in N/m (0 means absolutely rigid), damping `c`, two yields,
  hardening, break, group; for `limit` the two travel numbers come right after the type;
* `tri`: material is a number from `PhysMaterial.h`;
* `wheel`: `hub` is two hub nodes, inner and outer (the wheel axis; the outer one is the
  size of the tyre), `strut` is the car body node where the top of the strut sits, `steer`
  is the node by which it is turned (for front wheels the inner hub node, for rear ones
  `-`);
* `mark` is the nodes by which the test and the game measure a hit: `bulkhead` (middle of
  the engine bulkhead), `pillar_b` (bottom of the two middle pillars, crush is measured
  from them), `front` (bumper beam), `cabin` (floor between the front and rear pillars),
  `aperture_fl` … `aperture_rr` (the four corners of a door opening: front pillar bottom
  and top, middle one bottom and top; for rear doors the middle and rear ones);
* `glass`, `lamp` and `seat` the engine will start reading in Ph6 and Ph8; until then an
  unknown line is a read error, so `forge` does not write them yet.

Checks (`forge check`, and the same code in the engine test):

* the sum of masses, the centre of mass and the three moments of inertia match
  `ChassisSpec` within 5%;
* the beam graph is connected, every group has a path to the frame;
* the lattice is stiff: 1 s at rest on its wheels, nodes move by less than 1 mm, not one
  beam has yielded;
* there are no beams shorter than 2 cm, every `surface` node has a radius of 2–5 cm;
* the masses of the two nodes of one beam differ by no more than 20 times: one solver
  pass per sub step makes a beam between light nodes no stiffer than m/(2h²), and a heavy
  node on light ones rocks as on a spring (chain test, Ph1); the engine is split across
  several nodes;
* every render vertex binds to a skin triangle no farther than 5 cm away;
* every door has a hinge and a latch, every wheel has mounts to the frame.

### 5.2 Person: `phys_ragdoll`

Stored in fractions: lengths as fractions of height, masses as fractions of mass. The
engine builds a body for each person.

```
phys_ragdoll 1
body <name> bone <rig bone> capsule|box <sizes as fractions of height> mass <fraction>
joint <name> <parent> <child> <cone|hinge|universal> <limits, deg> motor <N·m at 75 kg>
attach_mass <body> <kg>                    a soldier's vest, backpack, weapon
```

Default values (the engine outputs these too, the forge may refine them from the mesh):

| Body | Bone | Mass fraction |
| --- | --- | --- |
| head (with neck) | head | 0.081 |
| chest | chest | 0.216 |
| belly | spine1 | 0.139 |
| pelvis | pelvis | 0.142 |
| upper arm ×2 | upperarm | 0.028 |
| forearm ×2 | lowerarm | 0.016 |
| hand ×2 | hand | 0.006 |
| thigh ×2 | thigh | 0.100 |
| shin ×2 | calf | 0.0465 |
| foot ×2 | foot | 0.0145 |

| Joint | Type | Limits, degrees | Motor, N·m |
| --- | --- | --- | --- |
| neck | cone + twist | forward 50, back 60, sideways 40, twist ±70 | 50 |
| chest–belly | cone + twist | forward 40, back 25, sideways 25, ±30 | 300 |
| belly–pelvis | cone + twist | forward 30, back 20, sideways 20, ±20 | 300 |
| shoulder | cone + twist | forward 150, back 50, out to the side 120, ±80 | 80 |
| elbow | hinge | 0…145 | 60 |
| wrist | universal | ±70, sideways ±25 | 15 |
| hip | cone + twist | forward 120, back 20, outward 45, inward 25, ±40 | 250 |
| knee | hinge | 0…140 | 250 |
| ankle | universal | up 20, down 45, sideways ±20 | 120 |

Checks: the mass fractions add up to 1.0; the bind pose lies inside all limits; the
capsules cover 90% of the vertices of their bone (the forge fits them to the mesh).

### 5.3 Breakable object: `phys_break`

```
phys_break 1
material wood
piece <id> <render_part> box <centre> <half_sizes> [quaternion] | hull <n> <vertices>  mass <kg|auto>
bond <piece_a> <piece_b|ground> at <point> normal <normal> area <m²> strength <J> [shear <J>]
```

Checks: the pieces cover the mesh (volume within 3%), the bond graph is connected down to
the ground, the mass from the material density matches the specified one within 10%.

### 5.4 Materials: `phys_materials`

One shared table: density, friction (pairs), bounce, fracture energy J/m², yield limit
(for beam metal), impact sound and effect. Today's `BreakMaterialInfo` and `Surface`
move there.

### 5.5 World statics

Every thing in a cell carries a collision shape (box, rotated box, convex, mesh), a
surface material per triangle and **edges**: the top edge of a kerb and a step as a
segment. People stumble over edges.

## 6. Stages

Each stage: a module test with printed numbers, frames from the isolated viewer
`tests/phys_view.cpp` (like `damage_view`: it links nothing extra), entries in
`STATUS.md`, a commit. Its own build folder `build_phys`. About 20 sessions.

Before handing over any stage that touches the game, these are green: `vehicle_chassis`,
`vehicle_entry`, `seated_pose`, `damage_engine`, `debris_collide`,
`object_physics`, `fall_and_rise`, `body_size`, `melee_fight`, `crowd_collision`,
`street_bodies`, `save_load`, `online_city`; `city_life` over 36 seeds against the old
build.

### Ph0. Baseline measurements
- Build and run the tests above, write down the numbers. A skeleton of `phys_view`.
- **Done when:** a table of baseline numbers in STATUS, `phys_view` writes frames.

### Ph1. Core
- Particles, distances with plasticity and breaking, compression only, contact with a
  plane and boxes, sub steps, sleep, islands, task system.
- **Done when:** a pendulum without damping loses less than 1% of energy per second
  (XPBD loses it to first order in the sub step; more than 32 sub steps is not made
  more accurate by float coordinates themselves); energy does not grow on any step; a
  chain with a load 100 times heavier than the links hangs motionless (no node faster
  than 1 cm/s), with a load 1000 times heavier it stays bounded (stretch < 6%, no NaN);
  a cube lattice at rest for 60 s moves less than 1 mm; single-threaded and 8-thread
  runs match bit for bit; zero memory allocations in a step.

### Ph2. Rigid bodies and joints
- Bodies, hinge, cone with twist, motors, box and capsule contact.
- **Done when:** a tower of 10 boxes stands for 30 s; the hinge limit error is under
  1°; a thrown body of 16 parts lies and falls asleep, jitter at rest under 1 mm/s; a
  box on a slope slides with acceleration g(sin − μ cos) within 5%; the oval limit
  (ankle 45×20°) adds no energy; a body pushed down five steps rolls down without
  energy growth, in one piece, and falls asleep; 10 bodies of 16 parts without sleep
  cost less than 3 ms per frame on one core.
- The whole island falls asleep at once: a box that fell asleep alone would wake its
  neighbour.

### Ph3. World collisions
- A static tree over cells, a hash grid, all shape pairs, node against triangle.
- **Done when:** 1000 bodies over the city are solved, the pair query takes under
  0.5 ms; a node at 100 km/h does not pass through a 10 cm wall or an 8 cm post.
- Added during the work: every body shape at rest on every world shape keeps its height
  to ±1 cm and falls asleep; 1000 bodies after 15 s: none under the ground or inside
  houses, boxes and capsules asleep by 15 s, everything by 40 s; the cell tree and
  kerbs answer the same as brute force; moving one box rebuilds one cell.

### Ph4. Car lattice and hitting a wall
- A lattice generator from `ChassisSpec` (all `CarKind`), writing to `.fphys`.
- **Done when:** a hatchback into a rigid wall, head on:

| Speed | Permanent nose crush | Peak deceleration | Duration | Also |
| --- | --- | --- | --- | --- |
| 30 km/h | 8–20 cm | 15–35 g | 60–120 ms | cabin intact, door opens |
| 60 km/h | 40–70 cm | 30–60 g | 70–120 ms | wheels shifted back, bonnet tented |
| 100 km/h | 85–130 cm | 45–90 g | 70–120 ms | engine in the bulkhead, cabin pushed in 10–40 cm |

  crush grows with speed; the energy balance (kinetic = plastic + elastic + friction +
  remainder) closes within 5%; the frames of the three hits have been looked at.
- Changed during the work: the 5% balance is checked on a fine step (384 sub steps),
  and on the game one (12 sub steps for a car) the check is that energy is not created
  and the projection itself loses less than a fifth (its loss is proportional to the
  step); wheels moving back are checked at 100 km/h, since at 60 km/h the crush does
  not reach them; rest is measured by one-second averages and on the car body while the
  wheels have no dampers (Ph5). Added: a car a kilometre from the origin stands the same
  as at the origin (< 1 mm over 3 s).

### Ph5. Hybrid with the chassis
- Sleep and wake of the lattice, suspension and tyre forces into nodes, deriving the
  body back, bent wheels into the chassis.
- **Done when:** with a sleeping lattice the `vehicle_chassis` numbers are the same
  within 2%; the velocity jump on falling asleep and waking is under 0.05 m/s; after
  30 km/h the car drives away under its own power; after a corner hit the wheel stands
  with camber and the car pulls to one side (a number in the test); after 100 km/h a
  wheel is torn off or turned out by more than 10°.
- Changed during the work: the steering of a bent wheel comes from the hub axis, without
  a separate tie rod node; a car with a torn off wheel does not fall asleep until Ph6;
  the lattice got a rear pillar strut and bonnet hold-downs, internal damping of 30 1/s
  relative to rigid motion. Added: frames of a corner hit (`corner50`). Tyre against a
  wall is in Ph7.

### Ph6. Rendering from the lattice, parts, glass
- Vertex binding, shader, `DentField` on top, doors hang and tear off by beams, glass
  cracks and shatters, headlights go out.
- **Done when:** a vertex in the shader matches the CPU reference within 1 mm; 40 cars
  under 0.3 ms GPU; the frames show: a crumpled nose, a hanging door, a cracked
  windscreen, a shattered side window.
- Changed during the work: skinning by nodes is on the CPU (3.6), so instead of "shader
  against CPU" and "40 cars on the GPU" it is: skinning a crumpled car in a frame under
  0.5 ms CPU, a sleeping car is free. Glass goes by plasticity at the frame and the jerk
  of its nodes, not by edge strain (STATUS Ph6).

### Ph7. Car against car and post
- Node against triangle between lattices, capsule post, traffic becomes a car when there
  is a threat of contact; the chassis tyre as a cylinder against statics and lattices.
- **Done when:** a post at 60 km/h goes 40–80 cm into the nose, the nose wraps around it
  (dent width under 50 cm); a side hit at 50 km/h pushes the door in by 15–35 cm; a
  head-on of two cars balances in momentum within 3%; the number of traffic crashes in
  `city_life` has not grown.

### Ph8. Active body
- A body from `HumanRig`, handover there and back, motors, balance, reactions, getting
  up, stumbling over an edge.
- **Done when:** a 60 N·s push sways 75 kg without a fall, 180 N·s knocks it down (the
  thresholds agree with the `Knockdown` race within 15%); running over a 15 cm kerb the
  hands touch the ground before the chest and head, the body gets up in 2.5–4 s no
  farther than 0.5 m from the pelvis and walks on; a fall from a 3.5 m balcony: touch
  speed 8–8.5 m/s, no part more than 2 cm below the ground, no joint more than 5° past
  its limit, wounds go into `Wound`; the frames have been looked at.

### Ph9. Pedestrian and car
- Body capsules against the skin, bonnet dent, windscreen crack, wounds.
- **Done when:** a hatchback at 40 km/h: the legs take the bumper, the head hits the
  bonnet or windscreen after 0.08–0.16 s, throw distance 7–15 m; at 50 km/h 11–20 m;
  the car loses 3–8% of speed; the frames show the toss onto the bonnet.

### Ph10. Breaking objects
- Pieces and bonds, fence and bench from boxes, `Breakable` and `LooseWorld` on top.
- **Done when:** a car at 30 km/h through a wooden fence loses 5–20% of speed and tears
  a span into boards and posts; a bench hit by a car flies apart into slats and legs,
  and survives a punch; all pieces fall asleep within 10 s, none under the ground; a
  concrete block stops the car; the frames have been looked at.

### Ph11. Game, budgets, save, network
- Everything in `main.cpp` by default, levels of detail, save v2, snapshots over the
  network.
- **Done when:** driving, getting in and out, `save_load`, `online_city` are green; a
  dented car saves and loads the same (nodes within 1 mm); the stress scene fits the
  budgets of section 4.

### Ph12. Data from the forge
- The engine reads `.fphys` from the forge instead of its own generators.
- **Done when:** a car, a person and a fence from the forge pass the Ph4, Ph8, Ph10
  tests with the same numbers.

**Order:** Ph0 → Ph1 → Ph2 → Ph3 → Ph4 → Ph5 → Ph6 → Ph7 → Ph8 → Ph9 → Ph10 → Ph11 → Ph12.
The car appears in the game after Ph6, people after Ph9.

## 7. Risks

| Risk | What we do |
| --- | --- |
| The lattice jitters or creeps at rest | a rest test at every stage, falling asleep by energy |
| The asleep / awake transition jerks the car | node mass and inertia equal the chassis, the jump is measured by a test |
| A crash looks like rubber | plasticity with no springback, compression weaker than tension, frames of every hit |
| Threads give different results | an island is solved by one thread, a bit for bit test |
| The city has no collision shapes (only boxes) | boxes will do for now, meshes will come from the forge (stage 9b) |
| Parallel sessions edit `main.cpp` | own build folder, own isolated check window, game edits as short commits |
| Volume: 20 sessions | every stage is useful by itself, one can stop after any of them |

## 8. What is needed from others

* **The Forge** (stage 9b, "game data in the package"): output `phys_car`,
  `phys_ragdoll`, `phys_break`, static shapes with edges as in section 5. Until then the
  engine makes them itself and writes references into `assets/phys/`.
* **The user**: what "5–10" means.
