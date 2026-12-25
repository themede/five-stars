# Falling: the physical body in the game

Session `fall-real` of `ROUND2.md`, branch `claude/fall-real-f97fb2`, 2026-12-25.
Code: `src/body/{BodyDirector,FallReact,FallRoll,FallKit,ActiveBody,BodyWorld}.*`, the seam `src/anim/FallBody.h`,
the films `src/game/FallDemo.h` and `tools/body/film.js`. Tests: `tests/body_fall.cpp`, `tests/body_fall_hand.cpp`,
pictures without the game `tests/body_fall_view.cpp`.

## Who does what

`Knockdown` still decides that somebody falls and with what push. From "the feet are gone" until he stands, the sixteen
parts of `BodyDirector` have him. Pose to physics starts from the speeds of the last two drawn poses, so no bone jumps.
`-nobody` leaves the old pendulum, for comparison.

**Only the player falls this way so far.** People nearby need the seam inside `Knockdown.*` and `Crowd.*`, which belong to
`people-bump`; see "Not done".

## What a fall is made of

| Fall | What happens |
| --- | --- |
| Forward, a trip | one knee gives first, palms go to the ground ahead of the chest, one shoulder leads, cheek down |
| Trip at a sprint | over the shoulder and on the feet again, only out of a run and only on the level |
| Backward | sits down into it, chin tucked, the arms slap beside him |
| Sideways | arm and hip take it, the trunk curls away from the ground |
| Slip | the soles have no grip for 0.45 s and the feet run on ahead (`kSlipTurn`): he sits down on his back |
| Stairs | down to the bottom, or lies across them; never comes up out of the roll on them |

Rest is drawn anew each time (`FallReact::Rest`): which leg is drawn up and how far, where the hands stay, how far he
rolls. After 0.70 s on the ground the muscles are at 15 %, the feet turn out, the neck lets go last.

`phase()` says Down as soon as he lies flat and slow for 0.15 s, though the limbs still settle, and every fall tells one
landing even when the hands let him down softly. A limp body is put to sleep with the goal it has
(`ActiveBody::sleep`); before, the next goal was news to it and it woke in the same frame, for ever.

## Numbers

ok / FAIL. The start is dbefb47, measured by this session on the same machine, or the table in `PLAN.md` section 9 for `body_hits`.

| Test | At the start | Now | Still red |
| --- | --- | --- | --- |
| `body_fall` | 79 / 14 | 88 / 5 | hands first in 77 / 87 / 87 % of falls at 30 / 60 / 144 fps (30 fps was 80); the 46 kg body in 57 %; 22.9 mm into a stair edge, 20 allowed |
| `body_core_director` | 24 FAIL | 17 FAIL | drawn joints past the limit in the stagger, two runs not identical |
| `body_core_many` | 3 FAIL | 1 FAIL | the last body asleep after 8.0 s; the two cost lines were red only on a busy machine |
| `body_hits` | 74 / 14 | 75 / 13 | the car, not this session's |
| `body_acro` | same lines | same lines | diffed against the start: identical |
| `body_balance` | 38 / 18 | 38 / 18 | the same count, diffed identical earlier on the branch |
| `body_types`, `body_fall_logic`, `body_core` | green | green | |
| `body_fall_hand` (new) | - | 60 / 1 | 1 of 180 falls takes 3.18 s until Down, 3.0 allowed |

`body_fall_hand` runs the game's order of a frame at 15, 20, 30, 60 and 144 fps, for 1.55, 1.79 and 1.96 m, at the origin
and 1 km from it. `body_fall -far` has the same five red lines as at the origin.

**Cost.** Sixteen bodies kept awake, the machine quiet: 2.7 ms a frame (limit 3.0), 3.2 with both hands reaching (limit
3.5), 0.1 asleep. Beside other sessions 2.8 to 3.2 and 3.6 to 4.1.

## Wiring

`src/main.cpp`:

- after the props are loaded: `BodyWorld bodyWorld`, the stairs as boxes, `BodyPerson heroParts`, `-nobody`
- after `ground.setWater`: `bodyWorld.setGround` with the bed of the sea; not `Ground::heightCb`, which has the stairs in it too
- after `debris.setHulls`: `bodyWorld.movers`, the cars
- after `hero.update`: `bodyWorld.sync` and `step`
- in the branch `heroFall.active()`: `take`, `setPerson`, `carry`, `landedAt`; after the gait `heroParts.after`
- `-falldemo`, its camera, `-shotas`, `-shotfrom`, `-shotfast`, and `-tall` (climb-wall and climb-onto have the same one: keep one)

When the seam moves into `Knockdown`: `setFallBody(FallBody*)`, `FallBody.h` stops including `Knockdown.h`, and
`FallDemo::why` goes, which guesses the push from the change of speed. A lost shove is `Kind::Race`; people-bump's
`loseShove()` has its speeds. get-up asks that its `RiseHook` takes over at Down; then let go of the parts there instead of
running the director's own `GetUp`.

## Looking at it

    node tools\body\film.js --view side 1 4 5 6 10
    node tools\body\film.js --tag before --args "-nobody" 1 4 5 6 10

`--view side|wide|front|back|top|player`, `--hz 30`, `--args "-tall 1.55"`. The kinds are listed in `FallDemo.h`. One game at a
time: on a full card a kind takes about a minute.

Before and after: `proof/round2/fall/ground.jpg`, `sides.jpg`, `stairs.jpg`; heights, 20 fps and the player's camera:
`sizes.jpg`. Filmed at 20, 30, 60 and 144 fps.

## Not done

- People nearby still fall with the pendulum. What it takes, about 60 lines in files of `people-bump` and one new one:
  - `Knockdown`: `setFallBody(shared_ptr<FallBody>)`; at the top of `update()`, once for each fall, `take()` with the pose
    as last drawn, then `carry()` instead of the pendulum; tilt, rise and landing copied back; `keepPose()` when he stands;
    `hit`, `knock`, `holdDown` and `reset` forwarded; `watch()` for the finished pose of every other frame.
  - `Crowd`: a maker like get-up's `setRise`, `watch()` after `touch()`, no `HitReact` layer while he is carried.
  - a `FallBody` per actor that makes its `BodyPerson` at the first fall within 60 m of the eye. `BodyCompany` already
    lets no more than 16 fall at once; the rest keep the pendulum. It has to `sync()` the boxes before `take()`: they
    are not compared while nobody is down.
- Until the seam is in, a second blow while the player is falling or lying does not reach the parts.
- Loose crates are not solid to a falling body; cars are, and are not moved by it.
- The steps after his balance before the fall belong to get-up's `StepHook`; this branch does not have it.
- Not filmed: a kerb, `-touchdemo 5`, `-walldemo -walltrip` (kinds 16 and 17 of `-falldemo` are the falls at a wall). The game
  itself was not filmed 1 km from the origin; the tests were run there.
- A sliding palm was not measured against the 2 cm of ROUND2.md.
