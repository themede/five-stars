# Falling and climbing, round two: review and plan

Written 2026-12-25 from the joined build (cb5f1bd). The user asked: look carefully at how the character
falls, climbs and so on, and let him climb onto an object when his height allows it, with the animation.
`PLAN.md` is the first round: its contract (`src/body/BodyTypes.*`), traps and numbers still hold.

## What the frames show

Pictures: `proof/round2/before_*.png`. Filmed with `-vault`, `-touchdemo 5`, `-walldemo -walltrip`, `-jumpdemo`.

| No. | Fault | Where it comes from |
| --- | --- | --- |
| 1 | He cannot get ONTO anything. Every climb ends on the ground on the far side, and nothing thicker than 1.2 m or higher than 0.78 of his height is offered at all | `findVault` in `src/anim/Vault.cpp`: `maxThickness`, `maxHeightFrac`, `o.land` always behind the box |
| 2 | Over a fence the hands do not hold it: the arms spread sideways in the air, then he sits above the boards with both knees up. The weight is on nothing | `Vault::write` pose |
| 3 | A trip is a plank: the whole body turns as one piece, is level in the air at knee height, the arms hang down and reach nothing | `src/anim/Knockdown.*` is a pendulum pose. The real body (`src/body/ActiveBody.*`) is not included by the game |
| 4 | Every body lies the same: face down, a star with both arms and legs spread evenly | the same |
| 5 | Getting up has no support: from flat to kneeling with both feet in the air and the hands off the ground, then the pelvis rises straight up. No hand pushes, no foot is put under | `Knockdown` get-up path; `src/body/GetUp.*` exists and is not used |
| 6 | A fall from a height, landing with a roll, a dive, a hang from a wall exist only in tests | `src/body/{AirReact,Dive,Climb,HoodSlide}.*`, 14 000 lines, only `HitReact` is in the game |
| 7 | The camera ends up inside his back when he lands behind the fence | camera follow during `heroVault` |

## Sessions

Each works in its own worktree and branch, cut from `body/round2`. One file has one owner.

| Name | Job | Owns |
| --- | --- | --- |
| `climb-onto` | up onto an object by height and stand there; the vault with hands that hold; stepping and hopping down | `src/anim/Vault.*`, `tests/vault*.cpp`, `docs/body/onto.md` |
| `climb-wall` | walls above his reach from the ground: jump, hang, shimmy, pull up, lower himself, let go | `src/body/Climb.*`, `tests/body_climb*.cpp`, `docs/body/wall.md` |
| `fall-real` | the fall on the physical body in the game: arms, knees, sides, stairs, slopes | `src/body/{ActiveBody,BodyDirector,FallReact,FallKit,FallRoll,Tumble,Collapse,BodyPerson}.*`, their tests, `docs/body/fall.md` |
| `get-up` | getting up from any lying pose with hands and feet that carry; stumbling and catching himself | `src/body/{GetUp,Balance,BalancePose,Stumble}.*`, their tests, `docs/body/getup.md` |
| `air-land` | the jump, the running jump, falling from a height, landing by height, roll and dive | `src/anim/Jump.*`, `src/game/Jumper.*`, `src/body/{AirReact,Dive,HoodSlide}.*`, `tests/jump_*.cpp`, `docs/body/air.md` |

Already running, do not edit their files: `gait-crooked` (`Locomotion.*`, `HeroMotion.*`, `Alive.*`),
`people-bump` (`Crowd.*`, `Knockdown.*`, the touch code), `punch-arms` (`Melee.*`, `Hands.*`).
`src/body/BodyTypes.*` and `Probe.h` are shared: add a field with a default, never rename.
`src/main.cpp` is everybody's: small local hooks, listed under `## Wiring` in the session's document.

## Who decides what Space does

`climb-onto` owns the decision, one function that looks at the edge ahead, the height of the body and the
room on top and answers: walk, step up, vault over, climb onto, hang (handed to `climb-wall`), or jump.
Heights are shares of the body's height, so a tall and a short person get different answers:

| Edge | Move |
| --- | --- |
| up to .10 | the gait takes it |
| .10 to .30 | one foot up, stand on it |
| .30 to .55 | a hand on the edge, a foot up, stand; at a run a jump onto it |
| .55 to .80 | both hands, push up, knee or foot on the edge, stand |
| .80 to 1.35 | jump, hang, pull up (`climb-wall`) |
| above | no climb: a plain jump |

Thin things (up to .5 m) with free ground behind are vaulted at a run and climbed onto from a stand only
where there is room for the feet; without room he goes over. The numbers are a start, the frames decide.

## Accepted when

1. Films in the game from the side, the back and the player's camera, before and after, for every row above
   that the session owns; for 1.55, 1.79 and 1.96 m; at 30, 60 and 144 frames per second.
2. A planted hand or foot stays within 2 cm of its spot and of the surface while it carries weight; nothing
   goes more than 2 cm into the ground or the object; no bone jumps on a hand-over.
3. Tests of the module are no worse than at the start (`PLAN.md`, section 9 has the starting numbers).
4. Afterwards the lead session merges the five on one branch, runs all movement tests and films it again.

Later, after these: falling out of a moving car, hits by a car on the physical body, pedestrians who climb.

## Joining the round (noted 2026-12-25)

The new walk went into `origin/main` as `8a173f9` after this branch was cut from `cb5f1bd`. None of the round's
sessions has it yet.

1. Merge `origin/main` into `body/round2` first, then the sessions' branches one at a time.
2. Files the walk changed that the round may touch: `anim/Vault.cpp` (climb-onto changes it too), `body/ActiveBody.cpp`,
   `body/Stumble.cpp`, `touch/Underfoot.*` (`walk()` takes a non-const `Locomotion&`), `game/Character.cpp`, `main.cpp`.
3. Retake the on-foot rows of `skeleton_gait_same`.
4. Red rows the walk brought, as its session reports them (not rerun here): `touch_floor` 3, `people_run` 1,
   `touch_fist` +2, `touch_contact` +3, `body_hits` +1; better: `body_balance` 1 fewer, `soldier_hold` 2 fewer.
   `punch-arms` reports `touch_fist` green on its own branch, without the walk: run it again on the joined one.

## The player is steady, the others react (the user's word, 2026-12-25: "like GTA, like RDR 2")

One body and one solver for everybody, but not one threshold. The player keeps control; the reaction is shown on
the people round him. The numbers in this table are the lead's reading of that wish, the films decide.

| What happens | The player | An NPC |
| --- | --- | --- |
| walks into somebody | shoulder and a hand, keeps walking | shoulder turns, looks round, says something |
| jogs into somebody | loses a little speed, one arm pushes off | staggers one to three steps, sometimes falls |
| sprints into somebody | a stagger at most, runs on, NEVER falls | goes down by balance, away from the push, hands first |
| steps on or over a lying person, a kerb, a step | a broken step, never a fall | may trip |
| runs into a wall, a bench, a car that stands | hands up, a stagger back, no fall | stagger, a fall at a sprint |
| wet ground, ice, out of water, out of a standing car | a slip that he catches | may fall |
| a punch | flinch, a stagger; down only from a finishing blow | by strength and health, down more easily |
| jumps down | up to 1.2 of his height: knees; up to 2.5: a roll at a run or a hard landing; above: a real fall | the same, one class worse |
| a moving car, an explosion, thrown out of a car, health gone | a real fall on the physical body | the same |

* For the player a stagger never takes the stick away for longer than .35 s, and he steers during it.
* After a real fall he is up quickly (about 1.5 s from lying still); an NPC takes his time, by age and hurt.
* An NPC who fell reacts afterwards: gets up, looks at who did it, is angry or leaves.
* No reaction starts before the touch, nobody flies, nobody turns red.
* A test per row, with the player: `active()` never reaches a falling phase in the rows that say so, at 15 to 144
  frames per second, at any speed he can run.

Places in `main.cpp` (as of `cb5f1bd`) that put the player down for small things and have to become a stagger:
`heroFall.trip` after leaving a car (traction or limp), after water, after a climb (`tripStrength`),
`overSomebody`, `stumble` on a kerb, `slam` against a wall, and `bumped`.
Owner of the player's thresholds in `Knockdown` and of these places: `people-bump`. A landing from a height: `air-land`.
A climb: `climb-onto`. `fall-real` and `get-up` take over only once a real fall has been decided.

## Three reviews after joining (asked for by the user, at least three)

Each one is films of the game plus tests, a written list of faults, the faults mended, the films taken again.

1. Bumps: every row of the table above, player against NPC, singly and in a crowd, all speeds.
2. Falls, getting up, landings and climbs: hands and feet that carry, three heights of body, slopes and stairs.
3. A whole walk through the city with the player's own camera: moves one after another, hand-overs, control lost,
   frame time, and everything the first two reviews changed.

### What the reviews found (2026-12-25)

Films: `node tools/review/film.js <1..4> [case,case]`, sheets in `build_review/<TAG>/<round>/`.

| Round | Fault | Cause | After |
| --- | --- | --- | --- |
| 1 | A sprint straight into somebody stopped the player dead twice, two seconds in all (6.3, 0.4, 3.8, -0.3 m/s) | one frame after the push the other one was a wall again (`spare`), and the falling body stopped him a second time | 6.3, 4.0, 6.0, 6.2 m/s: `BodyParting::barge`, `PushConfig::barge`, `past`; whoever falls in front of him is shouldered aside (`FloorPeople::falling`) |
| 1 | In a crowd of nine he stuck for good | the same | through in about a second, never under 3.5 m/s, two of them fall |
| 1 | A jog pushed somebody along in front of him for a second | the push had no side to it | they go off to the side they are on |
| 1 | Everybody near the player looked at the sky | 1.55 m of height put into a direction | they look at the face |
| 2 | nothing to mend: falls forwards and back, rises, drops of 1.6 to 6 m, boxes to the waist and the chest, a wall of 2.3 m | | |
| 2 | the same for 1.55 m and 1.96 m, and stairs up and down: nothing to mend | | |
| 3 | nothing to mend: 46 s of keys with the player's camera, no jump of the hips over 1.2 m/s in a frame but one shoulder into a passer-by | | |

`touch_bump` has a row for it: "and runs on through him", red on the old source (0.87 s under half his pace), 0 s now.

Not looked at: more than 16 people down at once, a second blow to somebody lying, death, a fall on stairs.
