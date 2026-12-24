# People touching: the plan and what came of it

Two people meet with their bodies: a shoulder, an arm, a chest, a fist. Not with the air around them, and not
through each other.

Written 24 December 2026 after the user said that movement and contact with other characters made no sense. Four
parallel sessions, three rounds each, then wired into the game by the lead session.

## 1. Before and after

`tests/touch_base.cpp` puts capsules on the bones of the finished pose and measures what a viewer sees. "Before" was
taken with rough capsules, about 1 cm off; "after" with those measured on the mesh (`BodyShape`), at 60 frames a second.

| What | Before | After | Goal |
| --- | --- | --- | --- |
| Pressed together: face, back, side; the other one 1.55 / 1.79 / 1.96 m | 25-33 cm of air | -1.0 to +0.5 cm | -1 to +4 cm |
| Walking at 3.3 m/s into somebody standing | hand 16 cm in the chest, 16 frames | 0.4 cm at most | 2 cm, 2 frames |
| Running at 6.2 m/s into somebody standing | thigh 12 cm in the thigh, 52 frames | 2.7 cm for one frame; they are knocked over | 2 cm, 2 frames |
| The one walked into | chest turns 5 degrees, slides 1.29 m | turns 15-26 degrees, moves 0.42 m at most | 10-35 degrees, 0.5 m |
| A punch that counts | fist 2-26 cm away from the skin | 1 cm into it, every time | within 2 cm |
| Walking over somebody lying down | shin 18 cm in the chest, 38 frames | never inside | 3 cm |
| Raising the fists | forearm 13 cm through the own chest | 5 cm | not in the plan; seen in the game |

`touch_floor` has harder cases than the last-but-one row and is still red in three of them, see section 3.

The old `crowd_collision` and `melee_fight` were green all along: they check cylinders and impulses, not the body
on the screen.

## 2. How it works

```
cylinders (who is near) --> BodyShape of both --> touchBodies: where, with what, how deep
                                                       |
              +------------------+---------------------+-------------------+
              v                  v                     v                   v
        bodies parted       the pose gives       the fist stops       step over
        (BodyContact)       way (Brush)          on the skin (Fist)   whoever lies (Underfoot)
```

The order of a frame, in `Crowd` and `main.cpp`: `think` -> `resolve` (floor, tackles from 3.6 m/s, parting, walls and
cars) -> `animate` (gait or fall, feet, fists, `HitReact`) -> `touch` (`Brush`, then the last parting of the poses) ->
`resolveFight`. Who wires something new keeps this order: `touch` needs finished poses.

Parts of the body come from `src/body/BodyTypes.h`. Reactions to a hit are `HitReact` and `Knockdown`; there is no
second system. Details: [shape.md](shape.md), [brush.md](brush.md), [fist.md](fist.md), [floor.md](floor.md). Their
"wiring" sections are done; they stay as a description of what was inserted.

To look at it in the game, with the pictures landing in the current folder:

```powershell
person.exe -touchdemo 1 -shot 4.6 -sequence -notraffic -fists -nohud
```

1 is a shoulder at a walk, 2 straight on at a jog, 3 punches, 4 somebody lying down. Run it from the root of the
repository.

## 3. Still red or not good

| Where | What |
| --- | --- |
| `touch_contact` | 7 red: 4 of the pressed cases, 3 of six people in a huddle (one or two frames 21-44 mm deep, 1-3 mm of shaking) |
| `touch_brush` | 9 red, the same nine as before wiring |
| `touch_fist` | 4 red: a fist up to 2.4 cm deep where 2 is allowed |
| `touch_floor` | 3 red: over the shins 4.3 cm at a walk and 3.7 at a jog where 3 is allowed; getting up 0.25 m from somebody standing 7.0 cm for 48 frames, since trips go forwards (3393c10) |
| the hand in a punch | the drawn hand is open for a few frames instead of a fist |
| the reaction to a hit | starts after 0.10 s, the goal was 0.05 |
| from 0.9 m on | the player's punch does not reach, and nobody takes the step in for them |
| people of other ages | the crowd is still grown-ups of `randomPhysique`; [../skeleton/person.md](../skeleton/person.md) has the lines |
