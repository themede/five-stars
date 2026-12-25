# How passers-by move

The street uses the player's walk and run. This note is about what drives them: `src/game/Pedestrian.*` decides
where to go, the steering half of `src/game/Crowd.cpp` decides how to get there past everything else.
Checked by `tests/crowd_motion.cpp`: `node tools/phys/ctest.js crowd_motion`, about a minute and a half.

## Before and after

The game's own Theatre District, 44 people, 22 cars, the same 12 seeds of 60 s (8.2 person hours), before
(`a43402a`) and after. City runs are chaos: compare totals over seeds, never two runs of one seed.

| | 30 fps | 60 fps | 144 fps |
|---|---|---|---|
| heading trembles, a minute of walking | 58.3 → 25.4 | 56.0 → 25.4 | 55.2 → 26.2 |
| speed trembles, a minute of walking | 23.8 → 9.8 | 20.9 → 9.8 | 21.0 → 10.6 |
| spins on the spot, a person hour | 4.0 → 2.4 | 4.4 → 1.0 | 1.8 → 1.6 |
| stuck, s a person hour | 50.0 → 6.9 | 73.1 → 5.8 | 64.3 → 6.2 |
| pressed on a wall, s a person hour | 48.2 → 3.1 | 70.8 → 1.7 | 60.6 → 2.4 |
| shoulder to shoulder, s a person hour | 77.9 → 37.7 | 73.4 → 38.0 | 66.7 → 35.1 |
| one inside another, s a person hour | 10.8 → 4.8 | 9.0 → 4.5 | 9.1 → 5.2 |
| running on the pavement, share of time | 0.31 → 0.03 | 0.32 → 0.03 | 0.32 → 0.03 |
| running over a crossing, share of time | 0.82 → 0.29 | 0.83 → 0.29 | 0.83 → 0.32 |
| pace when free, m/s (sd) | 2.10 (0.88) → 1.47 (0.37) | 2.09 (0.88) → 1.48 (0.39) | 2.11 (0.88) → 1.46 (0.34) |
| falls, a person hour | 10.7 → 1.3 | 9.7 → 0.9 | 9.4 → 1.2 |
| crossings, a person hour | 131 → 100 | 136 → 102 | 138 → 103 |

A tremble is the turn rate reversing by more than 0.35 rad/s, or the speed by more than 0.15 m/s; one clean step
round somebody counts as about one, so the figure does not go to zero in a busy street. Measured human pace is
1.34 m/s, sd 0.26 (Weidmann), about 1.30 in New York. Steps do not fall together, before or after.

`think()` for 44 people, one thread, runs of old and new in turn on a loaded machine: median 242 → 207 µs a frame.

The new test fails 62 of its checks on the old code and none now.

## What was wrong, worst first

1. **A pull to the right, switched on and off at the kerb.** Everybody wove ±7° on an empty pavement. Now a person
   has a lane of their own and aims at a point ahead on it.
2. **A third of the street jogged for ever,** and nearly all ran over crossings. Now only the most hurried jog; a
   road is crossed at a brisk walk, with a trot when the light or the gap needs one.
3. **A facade met at a slant was projected whole,** 35 m on and 23 across, and sent people into the planter in front
   of it. Now only the part of a box that lies in the next steps counts. Boxes too close to pass between are one
   obstacle, the side chosen belongs to that obstacle, and whoever touches a face slides along it.
4. **The side somebody is passed on was chosen every frame,** and the corrections for each neighbour were added up.
   Now it is chosen once a meeting, and on either side the largest wish is the one obeyed. Somebody slower ahead is
   followed at a walking distance or overtaken for good.
5. **The waiting place was overshot and shared.** Each has a place of their own at the kerb, beside or behind those
   already there.
6. **Route points** gave a frame of no direction and a 90° jump; new goals lay behind the walker.
7. **Flight was straight away from the shooter,** wall or not. Now sixteen ways are scored for distance, room and
   traffic. Afterwards they pick a new errand and walk fast until the fright (14 s) wears off.
8. **Only the person hit noticed a shot.** `Crowd::alarm` is called from the weapon's fire event: within 22 m
   they run, each after a moment of their own; further off they hurry.
9. **A herd overrode the last second of the light.** The law-abiding now judge the light themselves.

## Changed in existing tests

`city_life`: the "hurried walker jogs" case uses haste 0.99 instead of 0.92, because the threshold rose to 0.97. The
"lawful walker" case runs 120 s instead of 60: the walker no longer stops dead on arrival, so their second crossing
falls on a later light.

## Still not good

- Kerbs are where people still touch: two streams leave and arrive through the same two metres.
- Partners share a goal but start apart, so few pairs actually walk together.
- Overtaking still costs about two turns.
- Fewer crossings an hour than before: people walk rather than run and wait for the light.
- `traffic_mix` does not compile, before this change as well.
