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
| `body_core_director` | 24 FAIL | 24 FAIL | 17 before main was merged in; origin/main alone has 24 as well (walk, air and landing work). Not the same 24: the two "asleep" lines are green here, the two "hardest landing told" (9.8 m/s) red; 8.7 without the rule about the knee |
| `body_core_many` | 3 FAIL | 1 FAIL | the last body asleep after 8.0 s; the two cost lines were red only on a busy machine |
| `body_hits` | 74 / 14 | 74 / 14 | the car, not this session's; since the merge also "the place that was hit has moved 4 mm" (0.067 s, 0.05 allowed), cause not looked for |
| `body_acro` | same lines | same lines | diffed against the start: identical |
| `body_balance` | 38 / 18 | 38 / 18 | the same count, diffed identical earlier on the branch |
| `body_types`, `body_fall_logic`, `body_core` | green | green | |
| `body_fall_hand` (new) | - | 60 / 1 | 1 of 180 falls takes 3.15 s until Down, 3.0 allowed |
| `touch_bump`, `fall_and_rise`, `crowd_motion`, `crowd_collision`, `touch_floor_crowd`, `touch_fist_crowd` | same lines | same lines | no FallBody set: line for line as before the hook (but the ms) |

`body_fall_hand` runs the game's order of a frame at 15, 20, 30, 60 and 144 fps, for 1.55, 1.79 and 1.96 m, at the origin
and 1 km from it. `body_fall -far` has the same five red lines as at the origin.

**Cost.** Sixteen bodies kept awake, the machine quiet: 2.7 ms a frame (limit 3.0), 3.2 with both hands reaching (limit
3.5), 0.1 asleep. Beside other sessions 2.8 to 3.3 and 3.3 to 4.1. After the merges, with the
processor at 100%: 2.75 and 3.1 in `body_core_many`; in the game, thirty people shoved over at once, 3.0 (median) and 3.7 (nine frames of
ten) while sixteen are awake.

## Wiring

`src/main.cpp`:

- after the props are loaded: `BodyWorld bodyWorld`, the stairs as boxes, `BodyPerson heroParts`, `-nobody`
- after `ground.setWater`: `bodyWorld.setGround` with the bed of the sea; not `Ground::heightCb`, which has the stairs in it too
- after `debris.setHulls`: `bodyWorld.movers`, the cars
- after `hero.update`: `bodyWorld.sync` and `step`
- `heroFall.setFallBody(&heroParts)`, `crowd.setFallBodies(CrowdFall::make, &bodyWorld)`, `bodyWorld.onWake`: the boxes are compared before the first body falls
- in the branch `heroFall.active()`: `setPerson` while he is carried, then `heroFall.update` as ever; after the gait `heroFall.watch`
- `-falldemo`, its camera, `-shotas`, `-shotfrom`, `-shotfast`, and `-tall` (climb-wall and climb-onto have the same one: keep one)

The seam in `Knockdown` (null by default; who falls is decided there as before):

- `beginFall`, `trip` and `slip` note how the fall began (`m_start`); a lost shove or race is `Kind::Race`, at the speeds of the parts
- `carryFall()` at the top of `update()`: `take()` once for each fall, `carry()` until he stands; phase, tilt, rise and landing are
  copied back. Refused (farther than 60 m, or 16 down already): the pendulum, from the first frame to the last
- `hit` and `knock` on a carried body go to its parts, `holdDown` and `reset` too
- `Crowd::touch` ends with `watch()`; no `HitReact` layer on somebody carried. `src/game/CrowdFall.h` is the body of one actor

At the end of Lie (the first frame that would be Rising) `Knockdown::carryFall` asks get-up's `RiseHook` with the pose just drawn; if it
takes him the parts are let go, if not the director's own `GetUp` goes on. `setWantsUp` (a movement key) reaches `GetUp::setHurry`: up as
soon as he is still. `Knockdown::collapse` is `Kind::Race`: the legs go, nobody pushed.

The player is steady (`cfg.peopleProof`): `-falldemo` 1, 2, 3, 9, 10, 12 and 16 are caught now and no longer falls. A knock (4 to 7), or
`-walldemo -walltrip`, is one.

A roll over the shoulder is not begun from a knee: its path dragged the body along at 10 g and the head hit at 9.8 m/s.

## Looking at it

    node tools\body\film.js --view side 1 4 5 6 10
    node tools\body\film.js --tag before --args "-nobody" 1 4 5 6 10

`--view side|wide|front|back|top|player`, `--hz 30`, `--args "-tall 1.55"`. The kinds are listed in `FallDemo.h`. One game at a
time: on a full card a kind takes about a minute.

Before and after: `proof/round2/fall/ground.jpg`, `sides.jpg`, `stairs.jpg`; heights, 20 fps and the player's camera:
`sizes.jpg`; somebody run into at a sprint: `people.jpg` (`-touchdemo 6 -bump 2,90,0,0,1`, with and without `-nobody`). Filmed at 20, 30, 60 and 144 fps.

Kinds 18 to 23 (2026-12-25): a held key brings him up in half the time; sixteen of thirty fall with the parts and the rest with the pendulum;
a dead man stays down. They found two mistakes. A man who had died and come back fell dead the next time and never got up: he is told he is
alive before the fall takes him, and `mend()` goes with a new life. A shove at somebody lying went into one shin and threw him round by it:
`BodyDirector::push` gives the hips 0.8 m/s of it and the whole of him the rest.

## Not done

- Nobody in the crowd dies for good: at no health he falls, heals and gets up. That was so before the parts.
- Loose crates are not solid to a falling body; cars are, and are not moved by it.
- The steps after his balance before the fall belong to get-up's `StepHook`; this branch does not have it.
- No kerb to fall over: the city has none that is solid (no box of 8 to 45 cm within 200 m of the start). The game itself was not filmed 1 km from the origin; the tests were run there.
- A sliding palm was not measured against the 2 cm of ROUND2.md.
