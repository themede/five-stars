# Jumps, landings, vaults and steps

Reworked 2026-12-24. Measured by `tests/jump_feel.cpp`, which runs the frame of
`main.cpp` (ground, vault, jumper, controller, landing, pose) at 30, 60 and
144 fps. A "jolt" is how much a joint's velocity changes in one frame, m/s.

Since 2026-12-25 the crouch, the pose in the air and what a landing looks like by its
height are in `docs/body/air.md`; the numbers below about edges are from before that.

## What was wrong, worst first

1. **Every jump at a jog or a sprint ended on the ground.** The landing speed the
   legs could take was below the speed of the player's own take-off. The same rule
   felled him after a fence, a crate, and any edge from 0.45 m up at a sprint.
2. **Kerbs, the first stair and the foot of a slope tripped him** at a jog and a
   sprint: the gait's snag always becomes a fall when moving.
3. **The pose was replaced in one frame** at take-off, landing and both ends of a
   vault. The gait was reset to a standing man on every frame in the air.
4. **Knees bent backwards in a hop.** `JumpPose` gave the IK a world position where
   it wants a direction, so the pose depended on the place in the city.
5. **Stairs down were a chain of falls**: each tread of 17 cm was an edge.
6. **Vaults** went through the box, stood in the ground, leaned back and threw
   away the speed.
7. A second press 180 ms before the ground was lost.

## Before and after

| | before | after |
|---|---|---|
| jumps at a jog or sprint that end in a fall | 36 of 36 | 0 of 36 |
| time off his feet after one | 1.4 s | 0 |
| speed kept over the landing (dry ground) | - (fell) | 100 % |
| key to lift-off, moving, 30 / 60 / 144 fps | 33 / 17 / 7 ms | the same |
| key to lift-off, standing | one frame | 76-100 ms (knees go down first); 167 ms since 2026-12-25, a crouch that can be seen |
| hips / hand / foot jolt at a hand-over | 11-16 / 65-70 / up to 89 | up to 2.7 / 8 / 6.4 |
| knee bent backwards in a hop | 36 cm | 0 |
| walking down stairs: time in the air | 6.4 s | 0 |
| edge that knocks him down, sprint / jog / walk | 0.45 / 0.8 / 1.2 m | none up to 2.0 m |
| sole inside the ground in a vault | 5.8-11 cm | 0.3 cm |
| leg through the box | 15-44 cm | 0 |
| speed kept over a vault at a sprint | 0.13-0.21 (low crate 0.53) | 0.72-0.92 |
| bench of 0.5 m, from a stand | 1.27 s | 0.90 s |
| failed checks: hop, air, edge, stairs, vault | 27, 4, 41, 28, 176 | 0 |

The checks were extended after the "before" run (knees, a foot on an edge), so
the last row compares slightly different sets; the new ones only make it stricter.

## How it works

- `src/anim/HeroMotion.*` owns the seams. A copy of the gait keeps running in the
  air on a slowed clock, so the foot that was next lands next. On landing the real
  gait is run up out of sight and stopped on that foot. What is left between two
  poses is carried over with its speed and dies out in a few tenths of a second.
- `HeroMotion::floorUnder` gives the hips stairs as a slope; the standing foot is
  then put on its real tread. Drops up to 0.36 m (`Jumper::stepDown`) are steps.
- `Jumper::giveWay` decides a fall (see below); `landingEffort` decides how much the landing slows him: nothing
  for his own jump. A bruise starts at 5.6 m/s (a drop of 1.6 m).
- `Vault`: a foot goes on top of what has a top, both legs go round a thin rail.
- The player's snag is switched off in `main.cpp`. Passers-by still have it.

## A jump never ends in a fall

The user's rule, later on 2026-12-24. From the take-off (or the start of a vault)
until 1 s after the landing (`Jumper::cfg.sureTime`) the player is
`Knockdown::setSure`: `trip` and `slip` do nothing, and running people and walls do
not knock him down (`Crowd`). Cars, fists, bullets and blasts still do.

| | before | after |
|---|---|---|
| falls in 48 jumps on flat ice / lame on ice | 24 / 36 | 0 / 0 |
| falls in 48 jumps down a flight of steps, dry | 12 | 0 |
| falls in 48 jumps off a kerb, lame | 13 | 0 |

48 jumps = four paces, 30 / 60 / 144 fps, four places: `jump_feel.exe sure`, over
flat ground, kerbs, steps and a 1.2 m platform, each dry, on ice, lame and both.
In the game, `-jumppeople 1|2|3` puts people in the way: no falls at 30, 60, 144 fps.

A real drop still fells and hurts him. **Since 2026-12-25 only one of more than 2.5 of his own height does**, off a
jump or not, on ice or lame (`docs/body/air.md`); before that it was:

- **off a jump** when the landing is more than 2.3 m below the take-off (2.5 m for a
  jump from a stand), whatever the ground;
- **walking off an edge** as before: 2.8 m on dry ground, 2.3 m at a sprint; on ice from
  about 0.5 m, because that is not a jump;
- a bruise from 5.6 m/s, a drop of 1.6 m; a hard one from 7 m/s, 2.5 m. Unchanged by this rule.

## Look at it

    person.exe -jumpdemo -nohud -notraffic          stand, walk, jog, sprint
    person.exe -jumpdemo -jumppeople 2 -hz 30 -shot 10.2   people lying there; the log is jumpdemo.txt
    person.exe -stairdemo -nohud -notraffic         red steps, up at a jog, down at a walk
    person.exe -vault -front 3.4 -turn 90           a fence from a stand

Add `-shot <seconds> -sequence` to save every other frame. Test parts run apart:
`jump_feel.exe hop|sure|air|edge|stairs|vault [-v | -vv]`.

## Still open

- Landing on somebody at a sprint the rear leg is drawn out long for a moment (`Underfoot` keeps it off them).
- More than a second after a landing, running on over somebody lying still trips him
  (`Underfoot::consumeTrip`, contact on foot: another session has it).
- A foot still jolts up to 16 m/s going over a chest-high crate at a sprint, and
  a knee up to 25. In one case (that crate, 35 degrees) a knee is 6.5 cm behind its line.
- The hand limit for vaults is looser at 30 fps (x 0.6): a fast reach is mostly one frame.
- Going down stairs at a walk he bends his knees deeper than a person would.
- He cannot stand on static things such as benches: the controller has no floor there.
- High walls: `src/body/Climb.*` can climb them, the game does not use it.
- The camera gets the stepped height on stairs, not the smoothed one.
- A landing makes no footstep sound of its own.

## Wanted from Locomotion and Character

- `Locomotion::shift(Vec3)`, to move planted feet: it would replace the run-up out
  of sight (`HeroMotion::land` runs the gait twice, up to 220 updates in a frame).
- On uneven ground a running foot leaves from where the leg angles put it, up to
  16 cm from where it stood (`swingRunningLegs`). `HeroMotion` catches it for the
  player; passers-by still show it.
- The snag fires at the foot of a ramp too and always ends in a fall for a moving
  body. That is wrong for passers-by as well.
