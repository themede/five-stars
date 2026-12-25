# Rain: the plan

Rain that falls, lands, gathers, and is felt. One rule above the rest: **what is seen
and what is felt is the same water.** A puddle on the screen slows the car, splashes
under the shoe and closes again behind both.

## Where it stood (2026-12-25, before)

| What | How it was | Why it looked wrong |
| --- | --- | --- |
| Falling rain | 6000 quads, thick white streaks | sticks in the air, no depth, no sheets in the wind |
| Landing | a flat white ring | a sticker on the ground, no crown, no drops |
| Puddles | noise in the shader, from one number | a whole square turned into one mirror, no edge, no depth |
| Filling | every surface at once | nothing gathers: no gutter, no hollow, no drain |
| Cars | one grip for the whole map | a puddle under a wheel means nothing |
| People | one grip, the whole body wet at once | no splash, no wet trouser legs, nobody minds the rain |
| Sound | one loop | the same under a roof, on a car, in a puddle |

## The base (done, branch `rain/base`)

`src/world/StreetWater.*`: the depth of standing water in every 0.25 m of a 96 m window
round the camera. Read its header first: it is the contract.

- `depthMM(x, z)`, `depthAlongMM(a, b)`: ask.
- `push(a, b, vel, width, kind, who)`: go through it. The water moves aside, part of it
  flies, and a `WaterHit` says where, how fast and how many litres.
- `hits()`: everything thrown this frame, for the effects and the sound.
- Shaders: `streetWater(p)` (mm, stir) and `streetWaterWeight(p)` in `common.hlsli`, `t20`.
- `-puddles <0..1>` starts with the hollows that full; `-storm -puddles 0` shows them fill.
- `tests/street_water.cpp`: volume is kept, a track closes, no dependence on frame rate.
- `tools/rain_shot.ps1`: photographs, waiting for room on the card.

Order in a frame: `update()` after the weather, pushes from cars and people, `hits()` read
by effects and sound, `upload()` before drawing.

## Four streams

Each has its own branch from `rain/base` and its own files. `src/main.cpp` is shared: only
add short blocks, marked `// rain: <stream>`. Anybody who needs a change in `StreetWater.*`
keeps it small, keeps the test green and names it in the report.

### 1. `rain-ground`: puddles, wet streets, running water
Files: `shaders/road.hlsl`, `terrain.hlsl`, `ground.hlsl`, the wet part of `common.hlsli`,
`src/world/StreetWater.*`.
1. The edge of a puddle: dark damp rim, thin film, then depth; the relief of slabs and
   asphalt breaks the line. No cell pattern of the 0.25 m grid may show.
2. Depth is seen: the bottom shows through shallow water, deep water is darker and muddier;
   Fresnel does the mirror, so straight down one sees the ground.
3. Rings where drops land: random in time and place, spreading and dying, more in heavier
   rain; waves from `stir` where a wheel or foot has just been.
4. The gutter runs: flow along the kerb to the drains, drains swallow it.
5. Filling and drying in the right order: pores darken, film, hollows, joined puddles;
   then crowns dry first and puddles last.
6. Under roofs, awnings and trees it stays dry or drips.
7. Beyond the 48 m window no seam.

### 2. `rain-sky`: falling rain, splashes, sound
Files: `src/world/Weather.*`, `shaders/weather.hlsl`, new `src/world/SplashFx.*`, `src/audio/*`.
1. Thin, translucent streaks with a real length for the exposure; many near and far layers;
   sheets drifting with the gusts; lit by lamps, signs and headlights at night.
2. A landing is a small crown and droplets thrown on arcs, not a disc. On standing water a
   ring and a jet, on dry stone a burst, on a car roof a mist.
3. `SplashFx` turns `StreetWater::hits()` into water in the air: fans from tyres, a splash
   from a shoe, droplets that fall by gravity and carry the wind.
4. Drips from awnings, ledges, umbrellas and trees, still falling after the rain stops.
5. Sound by what it falls on: open street, under a roof, inside a car; puddle steps and
   tyre hiss from `hits()`.
6. Haze that thickens with rain without washing the picture out.

### 3. `rain-cars`: cars
Files: `src/vehicle/Chassis.*`, `src/game/CarPlay.*`, `src/game/Traffic.*`, `shaders/car.hlsl`.
1. Every wheel asks for its own depth. Wet film takes a little grip, millimetres take more
   with speed, and past the aquaplaning speed (tread, pressure, depth) the tyre floats.
2. Water drags: one side of the car in a deep gutter pulls it to that side.
3. Every wheel pushes, the player's and the traffic's; the track closes behind it.
4. Drivers slow down, leave larger gaps, and brake earlier on wet roads.
5. On the body: beads, running drops, wipers that wipe, spray on the flanks.
6. Tests: braking distance dry/wet/deep, aquaplaning only above the speed, pull to the side.

### 4. `rain-people`: people
Files: `src/game/Character.*`, `src/game/Crowd.*`, `src/anim/*` as little as possible,
`shaders/skinned.hlsl`, new `src/game/WetBody.*`.
1. Each foot that lands asks for the depth and pushes: a tap at a walk, a splash at a run.
2. Wetness is a person's own: shoulders and hair first, trouser legs from puddles, drying
   slowly under a roof; darker cloth, shinier skin, drops falling from the hands and hem.
3. A shoe slips on the wet: longer stops, a slide when turning hard at a sprint; running
   through deep water costs speed.
4. The passers-by react: hurry, hunch, hold something overhead or carry an umbrella, step
   round deep puddles, stand under awnings; a passing car's fan soaks and angers them.
5. Somebody who falls in a puddle splashes with the whole body and gets up wet.
6. Tests: a step at three speeds, wetting and drying times, a path round a puddle.

## Done means

- Before and after pictures from the same place, day and night, on Times Square and in
  the village; a sequence of a puddle filling; a car through a puddle; a run through one.
- The stream's tests and `street_water` are green; `-vkvalidate` reports no messages.
- Costs: the whole of rain within 2 ms of GPU time and 1 ms of CPU time in a storm.
- A dry day looks exactly as it did.

## Joining

Order: ground, sky, cars, people. After each: build, all rain tests, the same photographs.
Then `rain/base` is offered for the common build.
