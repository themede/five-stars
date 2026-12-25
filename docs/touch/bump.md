# Bumped into: a shoulder, a stagger, a fall

25 December 2026, after the user said that people turn red when hit, stand as if nothing had happened and then
suddenly fly off. Files: `Knockdown::shove`, `Crowd::pushes`, `BodyParting::ram / spare / loose`, `Brush::jolt`,
`tests/touch_bump.cpp`, `tools/bump/film.ps1`.

## What was wrong

| Seen | Why |
| --- | --- |
| People turn red | `flinch` mixed red into their clothes; other players also went red as they lost health |
| Nothing happens at a jog | under 3.6 m/s the parting and the arms stopped the player in front of the body: nothing was left to push with |
| Thrown before the touch, all at once | from 3.6 m/s `bowlInto` fired at 0.85-0.93 m between the centres and gave the whole speed in one frame, 0.5 to 4.2 m/s |
| Feet slide, flat on the floor in 0.45 s | the stagger was a fixed pose carried along, and there was hardly any of it |

## The rules

1. **Nothing about the colour of a person says anything about a hit.**
2. **It starts at the skin.** Whoever comes on is not slowed before the touch (`ram`); the pair is reported from
   1.5 cm off the skin.
3. **The push is what two bodies share out:** closing speed x m1 / (m1 + m2) x `legs`, given over `shoveTime`, never
   more than `most`. Under `felt` it is a shoulder, and `Brush` has it.
4. **After that it is balance.** `Knockdown::shove` is an inverted pendulum in the plane. The support runs after the
   weight as fast as legs can; it either gets under it or the body goes over, at the speed it has by then. Nobody
   decides beforehand who falls.
5. **Feet stand or step.** A planted foot does not move. One steps at a time; one the weight has left behind goes at
   once; a step comes down no further from the hips than the leg reaches.
6. **Chest first, then hips, then feet.** The trunk tips by how high the push landed, twists by how far off the middle.
   Arms go out on the side he is falling to; the head turns to whoever it was.
7. **Run into again while he still staggers**, or pressed on by the player, he goes aside
   and the way is free; nobody is driven along the street in front of whoever pushes.
8. **Afterwards** they turn round and want to know what that was, or walk away quickly: by `nerve`.
9. **The player** loses part of his own share of the speed and his shoulder goes back. He never falls from it.
10. **Passers-by among themselves** only go round and brush shoulders. One of them pushes only when he flees or has
   lost his balance, so people can go down one after another when the player runs into a group.

## The player is steady, the others react

The user's word, 25 December: like GTA, like RDR 2. `KnockdownConfig::peopleProof` is the player.

| What | The player | The others |
| --- | --- | --- |
| A trip, a slip (`trip`, `slip`), after a car or water too | a broken stride: a dip, 12-25 % of the speed, the stick is never taken | a fall |
| A kerb, somebody lying (`stumble`, `overSomebody`) | the same dip | a dip; hurt or on ice a trip |
| Run into (`bumped`) | up to 1.4 m/s aside | `shove` |
| A wall, a bench (`slam`) | a step back on 0.55 of what would put him down, over after `shortStagger`, 0.35 s | the race, lost by whoever is hurt or on ice |
| Health or consciousness gone (`collapse`), a car, a finishing blow | a real fall | the same |

`StepHook` of getting up (branch `claude/get-up-67ffe8`) is to be asked before the broken stride: it draws the same thing better.

**A blow that does not put down** used to swing both legs round a clock with the arms straight out: he stood on one leg
in the air for most of a second. The race still decides, number for number; what is seen of it are the feet of a push
(`Shove::drawn`).

**Somebody in the way.** The legs take back every step to the side that is not where he is going, so at a shoulder the
player stood and pushed for ever (with the new walk at 60 and 144 fps). `BodyParting::apply` keeps 0.55 of a walk, times
how far off the line he is, going round. Straight on he still stops. An arm that has swung round behind somebody
no longer pulls that person back to its owner.

## Numbers

| Where | Name | Value | What it does |
| --- | --- | --- | --- |
| `Crowd.h`, `PushConfig` | `felt` | 0.40 m/s | less is a shoulder |
| | `legs` | 1.15 | whoever runs goes on pushing |
| | `most` | 3.0 m/s | a fall, not a flight |
| | `runs` | 2.4 m/s | who flees faster than this runs into people |
| | `aside` | 0.70 m/s | pressed on, they step out of the way this fast |
| | `again` | 0.70 s | one meeting is one push |
| | `player` | 0.70 | how much of his share the player loses |
| | `cross` | 0.45 m/s | from here on they have something to say about it |
| `Knockdown.h` | `shoveTime` | 0.11 s | the push is handed over in this |
| | `feltAt` | 0.10 s | until the feet answer |
| `Knockdown.cpp` | lean | 0.70 x `leanLimit` | past it he falls |
| | reach of a step | 0.52 x leg | from under the hips |
| | brake | 0.17 x height of the weight | how far in front of it the feet go to stop |

The support aims at the capture point, but no further than the brake. Without that limit he braked with a big lean
back, and when the player caught up he fell onto him, against the push; the first film showed it, the tests did not.
What leans against its own way is a brake and is never counted as a fall.

Who owns the feet: during a shove only `Knockdown`. `Brush` and `BodyParting::settle` used to add their own offsets on
top, which came out as jumps of 3-7 cm (`loose`, `Brush::reset`). The lost pose goes over together with the body
(`m_carry`); before that it stood in the air and the head then came down at 18 m/s.

## Tests

`tests/touch_bump.cpp`: three gaits x his face / side / back / walking towards / walking away x 15, 20, 36, 60, 144 fps
x 1.60 / 1.79 / 1.95 m, 1 km from the origin.

| | Walk | Run | Sprint |
| --- | --- | --- | --- |
| Met, of 75 | 60 | 75 | 75 |
| Went down | 0 | 6 | 60 |
| Steps | 0-6 | 2-12 | 0-8 |
| Moved at most, m | 0.94 | 3.61 | 3.87 |

Limits: chest moving 0.08 s after the touch (0.05 at a run and a sprint), no more speed in a frame than that frame's
part of the push, standing feet under 0.12 m/s, nobody thrown before the touch, whoever falls does not lie back
onto the one who pushed, the player keeps his feet, feels it, and gets past at a walk and a run.
The 15 not met at a walk are people walking away, where the player hardly catches up.

`crowd_collision` [8] used to ask that nobody even staggers at a walk and a jog. It now asks that nobody goes **down**,
because a stagger at a jog is what was wanted.

## To look at it

```powershell
powershell -File tools\bump\film.ps1 -Exe build\person.exe -Tag after
```

14 cases from one fixed lens, one sheet each in `build_bump\film\after`. One case by hand, from the root of the
repository: `person.exe -touchdemo 6 -bump <gait 0..2>,<degrees he is turned>,<his m/s>,<m off the line>,<people>`.
He does not see the player coming; with `-bumpsees` he does.

`tests/player_steady.cpp`: the player through every row of the table at three gaits, 15 to 144 fps, three heights, dry and on ice:
never down, never longer than 0.35 s without the stick; the real falls still are; 144 blows caught on standing feet.
`tools/bump/steady.ps1` films it from behind the player (`-herocam`), with the wall and the blow to the face.
