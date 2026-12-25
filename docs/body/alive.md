# Alive: the body between two movements

`src/anim/Alive.h/.cpp`, test `tests/alive_layer.cpp`. A layer over the finished pose of `Locomotion`; it reads the gait
and never writes it. The player has it; the crowd does not (one `Alive` per actor and the same call would do).

## What was wrong (filmed 2026-12-24, `proof/alive_before.jpg`)

- Both knees bent, and the one under the weight bent more than the free one: about to sit down.
- Shoulders level, arms two equal slabs, nothing in the silhouette said which leg carried.
- The hips changed sides every 2.5-4.6 s, which reads as fidgeting. Breath was too small to be seen.
- After a sprint he was a statue within half a second.

## What the layer does

| Part | How |
| --- | --- |
| Ease | hips over one leg (70 % of the weight), that knee about 8-10 deg, the other one loose; hips and shoulders tilted 5.4 and 2.9 deg against each other; the leg changes every 6-13 s |
| Feet | a sole on the ground is never moved. The loose foot takes a small step of its own; the gait gets the offset back while it swings that foot |
| Breath | 14 a minute at rest, about 30 after a ten second sprint, settles over most of a minute; ribs and collarbones, the head stays level |
| Gaze | eyes at 4.5 Hz, head at 0.95, chest at 0.55; what is behind him is let go of smoothly. A camera left alone for 1-3 s lets him look about by himself |
| Follow | head, shoulders, elbows and hands are late for a start, a stop, a corner; at a steady sprint the layer moves the hands by about 5 mm and the feet by nothing |
| Idles | look round, roll the shoulders, stretch the neck, pull a cuff: every 9-21 s, gone 0.13 s after an order to move |

Weight goes to exactly zero in 0.15 s (`AliveInput::allow = 0`) for aim, fists, guard, a fall, water, air, a vault and a
seat; from then on the pose is untouched to the last bit. In a crouch only the standing part goes.

## For the face

`heroAlive.gaze()` after `update`: `dir` (world), `yaw` (+ to his right) and `pitch` (+ up) against the **head**, already without
what the head has turned, limited to 0.60 rad; `jump` is 1 as a big shift of the gaze starts and dies in 0.15 s - people
blink there. `breath()` (0..1) and `breathEffort()` are there for a mouth or steam. Nothing draws the eyes from it yet.

## Wiring

`main.cpp`: after `loco.update` and `heroUnder.walk`, before the fists and `WeaponHold`, so both still have the last word.
Where the gait does not own the pose it is called with `allow = 0`, which keeps the lungs and the eyes going.
`HeroMotion` (claude/move-jump-5c9847) is not on this branch: call `Alive` after it and pass `allow = 0` while it blends.

## Looking at it

- `-alivedemo [s]`: stands, looks left and right (7-13 s), sprints and stops (14-19 s), shoulders (26), cuff (30), neck (35),
  looks round (39.5). The number starts it that many seconds in.
- `-noalive`: the same without the layer.
- `-sequence n`: with `-shot`, a picture every n-th tick (2 without a number).
- No quotes round the value of `-cam`: the quote becomes part of it and the first view is lost.

## Not done

- The crowd still stands the old way.
- In the cuff idle the hands pass in front of the hips on the way up and down, and the gloves touch.
