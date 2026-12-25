# Rain: people (stream 4)

What people and the street's water know about each other. Code: `src/game/WetBody.h`
(wetness, grip, what a shoe and a body do to water, all inline because the crowd is
linked into many tests), `src/game/WetGear.*` (umbrella, newspaper, drops off people),
`Crowd::feelRain / rainErrand / roundPuddle / meetSpray / rainArm`, the wet part of
`shaders/skinned.hlsl`. Test: `node tools/phys/ctest.js wet_people --wx`.

## In the frame

1. `refreshRainWorld()` after the weather; people read depth, rain and roofs through `RainWorld`.
2. Every foot that lands calls `StreetWater::push(..., 0.11 m, WaterHitKind::Foot, entity)`
   with the speed of the ankle, for the player (entity 0) and people within 34 m of the camera.
   A body that comes down pushes with `WaterHitKind::Body`.
3. `Crowd::meetSpray()` and the player's `sprayOnto()` read `hits()` of kind `Tyre`. They have
   to run after every push of the frame and before the next `StreetWater::update()`.

## Numbers (from the test)

| | |
|---|---|
| litres a step throws, walk / jog / sprint | 0.009 / 0.065 / 0.144 |
| shoulders soaked | 76 s of rain, 28 s of storm |
| dry again | about 7 min under a roof, 3 min in a warm wind |
| stop from a sprint | 2.19 m dry, 2.58 m wet |
| sprint through 45 mm | 78 % of the speed |

`Weather::traction()` already counts the wet street; `shoeGrip()` only adds the difference
between this puddle and the average one, and wet soles on a dry floor.

## For the other streams

- `WetGear::canopies()` lists the open umbrellas (apex, up, radius): rain stops on them
  and runs off the edge. Nothing draws that yet.
- `gBodyWet`, `gBodyWetLow` are the last eight floats of `CBBones`. `gBodyWetLow.w = 0`
  means "no wetness of its own" and gives the old look by the street's wetness.
- A person is soaked by a car only if the car pushes with `WaterHitKind::Tyre`.

## Pictures

`-wetpeople` stands six people before the camera, soaked and dry by turns.
`tools/rain_shot.ps1` with `-village -storm -puddles 1 -wetpeople -shot 1.5 -cam ...`.

## Not done

- The player has no umbrella. Other players over the network keep the street's wetness.
- `WalkNet::roadwayDepth()` answers zero everywhere off the road, not a negative distance:
  a margin has to go into the point that is asked about.
- No picture of a dry day before and after; the test compares a dry crowd to the last bit, not the image.

`people_steps_joined.png` is a trial join with the sky stream (d5efa79), which draws the drops:
a jog through 10 mm. `people_run.png` is this branch alone, where nothing draws them yet.
