# Exhaust, smoke, and the car at speed

Since 2026-12-26. Files: `src/game/CarExhaust.*` (what leaves the pipes),
`src/game/CarPlay.cpp` `updateEffects` (tyres, radiator, fire), `shaders/weather.hlsl`
kinds 12 (smoke) and 13 (fire), `shaders/post.hlsl` `onRide`. Test: `tests/car_exhaust.cpp`.

## Where it comes out

`assets/cars/pipes/<Car>.txt`, a line a pipe: place, direction, radius, in body space from the
road. No file: one pipe at the back on the left. Electric cars have none. Everybody has it: the
player's car, traffic, buses, cars that leave the kerb; nothing further than 65 m.

## What it is made of

| What | When |
| --- | --- |
| steam | frost, rain, a cold pipe: thick below zero, gone in summer and once the pipe is warm |
| blue haze | always a little, more from old engines and under the pedal |
| soot | diesels: the pedal goes down faster than the turbo follows; at full load too if old |
| the first puff | on starting |
| flames | each `pops` of the engine: pedal up, shifts of the sporty ones; they light the street |

Soot is nearly black (.008): asphalt itself is about .1, so a smoke of .1 cannot be seen over
it. It hangs (`Puff::dense`) where steam melts.

Tyre smoke is laid by the way gone, not by the clock, so the trail does not break into balls.
A wet road gives none.

## Sharp at speed

The motion blur and the TAA took every pixel for something that stands in the world, so the
player's car was smeared along with the street, the cabin too. `PostFX::ride()` gets the box
of the car once a frame: what lies in it is moved with it, and the street does not pick up its
paint. Only this one car; traffic is still smeared as if it stood, motorcycles are not in it.

## Look at it

`-car -vehicle <id> -carat 270,560.5,90 -carcam 60,9,1.6,8 -keys n2,w3`: 10 the truck (soot), 3
Muscle (tyres, `-keys n1,w4`), 4 Rally at night (`-night`, `-keys w1,n1,w1,n2`: flames), 24
Comet with `-chill -10` (steam). Take a frame at least every 0.1 s: a flame lives 0.07 s.
