# Walls above reach: jump, hang, pull up, lower himself, let go

Session `climb-wall` of `ROUND2.md`, branch `claude/climb-wall-971743`.
Code: `src/body/Climb.*` (the motion), `src/game/WallClimb.*` (the player and the boxes of the world),
`src/game/BoxFloor.h` (static boxes are a floor), `src/game/WallYard.h` (a wall for pictures).

## What the player gets

| Key | At the foot of a wall .80 to 1.35 of his height | Hanging | On top, near the edge |
| --- | --- | --- | --- |
| Space | jump, catch the edge, hang (a low edge is caught already half way up and he goes straight on) | pull up | a jump |
| W, towards the wall | walk | pull up | walk |
| A, D, along the wall | walk | hand after hand along the edge | walk |
| S, away from it | walk | held for .25 s: let go | walk |
| C | crouch | let go | turn round, a leg down, hang |

Too high, or too far for this body's jump: no climb, a plain jump. "W" is the way of the camera, so with a
camera at the side W can mean "along".

The hands last about 28 s for a fresh average body, less when he is tired, hurt in the arms or heavy, and
less while he goes along. In the last 3 s the arms shake, then they slip: he falls, and lands through
`heroFall.slip` on his back. Too weak to pull up: he rises a few inches and sinks back.

## How the motion is made

The hands are the fixed points, everything else follows from them. The frame is the edge itself: x along it,
y up, z out of the wall. The way from the hang to standing is one parameter `s` in 0..1 (`Climb::pathAt`).
Lowering is the same way backwards, a low edge is caught at `m_s0 > 0`.

1. **Leap.** The leg on the ground pushes and goes up on the ball of the foot, the other goes to the wall.
   Arms back, past the face, over the edge and down on it. The jump is as high as this edge needs.
2. **Hang.** The palm is on the wall and the fingers are bent over the edge. The body is on springs about the
   hands: it swings in, a little aslant, and settles. With no wall under the edge it is a pendulum and the
   legs hang free. A foot that no longer reaches its place steps, one at a time.
3. **Pull.** The feet walk up the wall one after the other, the elbows go out and up. When the chest is at the
   edge one hand and then the other lets go for a moment and comes down flat on the top (`regrip`).
   The chest goes over, the arms press, the leading leg comes up at the side wide of the hip, he stands up on
   it and the other leg follows.
4. **End.** The feet end exactly where `Locomotion::idlePlant` puts them, with no speed, so the gait has
   nothing to correct. Over a thin fence (top under .55 of a trunk) he keeps 1.6 m/s and goes over.

## Was and is

| Was | Is |
| --- | --- |
| In the game a wall above .78 of his height was only a hop on the spot | the table above |
| Static boxes were not a floor: nobody could stand on one | `BoxFloor` |
| Hands lay on the edge like boards, fingers up in the air | hooked fingers in the hang, flat palms in the press |
| Both hands stayed as they were through the whole pull | they regrip one by one |
| Wall-side knees and elbows jumped when they passed the edge | the way round the edge is round too |
| A foot slid 4 to 7 cm at a step on the wall | it leaves the wall, goes up, comes on again |
| Turning on the top to go down, the planted foot spun under him (16 cm) | it stays as it stands and turns in the air |
| At .80 of height the hands let go as they landed (5 cm jump) | palms flat from the start, they rest first |
| After the climb the gait moved the standing boots by about 5 cm | the climb ends in the gait's own stand |

## Proof

`tests/body_climb.cpp` measures the real skin against the box: 1.55, 1.79 and 1.96 m; 45 climbs each (heights
.80 to 1.34, from a stand, a jog, a sprint; 20, 60, 144 fps), 12 hanging and going along (15 to 144 fps, one
row a kilometre away from the origin), 4 fences of 10 and 25 cm, 9 lowerings. Limits: 2 cm for a hand or
foot off its spot, for hand, foot, leg, trunk in the wall and for skin in the ground; 2.5 cm for the sleeve
at the wrist; 12 cm per (1/60 s) for the change of a bone's way, 18 cm in the first quarter of a second out of
a sprint. Result: 0 failures on 210 runs. `body_acro climb`: 0 failures, was 2; `hang` and `lower`: 0, as before.

    node tools/phys/ctest.js body_climb --wx
    build\...\body_climb.exe -t <body 0..2> <wall/height> <gait -1|1|2> <fps> [hang s] [along] [yaw: down]

Film strips: `proof/round2/wall_*.png`.

## Filming

From the root of the worktree, with a wall in front of the start:

    build\person.exe -village -wallyard 2.3,3,5,0.7 -keys "_0.1,j0.01,_0.9,j0.05,_3" -hz 30 -shot 4 -sequence 2

`-wallyard <height>,<deep>,<wide>,<ahead>,<bottom>`: wall `2.3,3,5`, container `2.59,6,2.4`, fence `2,0.1`,
slab with nothing under it `2.2,3,4,.8,1.9`. `-tall 1.55`: his height. `-hold 2`: the hands last 2 s.
`-at x,z,yaw`: where he starts. A `-keys` script must not begin with a digit (see follow-ups).

## Wiring

In `src/main.cpp`, all of it small:

- `heroWall` next to `heroVault`; `climbs()` is "vault or wall" and replaced `heroVault.active()` where the
  question is whether his body is taken.
- The decision block after the vault's: `heroWall.up()` on Space where the vault has no offer,
  `heroWall.down()` on C.
- `heroFloor`, `setLidQuery` and the player's ground take `BoxFloor` in.
- `heroWall.update()` in the place of the vault's update, `heroMotion.finish(MoveMode::Vault, ...)` and
  `land()` at the end on the top.
- A fall that ends with `heroWall.slipped()` lands through `heroFall.slip`; a hit while he hangs calls
  `knockedOff()` first.
- `heroWall.fingers()` writes over the goals of `handGoals` before `heroHands.update`.
- Flags `-wallyard`, `-tall`, `-hold`; `-keys` and `-at` were asked for with a space in the name and never read.

**For `climb-onto`.** Ask `heroWall.look(hero)`; when `ok`, `height` over his stature is the share in the table
of `ROUND2.md`, and `begin(offer, hero, pose)` starts it. `top == false`: he can hang there but not stand up.
Replace the `spaceTap && !vaultOffer.ok` line with your function, nothing else has to change.

**For `fall-real`.** The seam is `heroWall.slipped()` in the landing block and `knockedOff()`. At `ClimbEnd::Slipped`
`climb().velocity()` is how the hips were moving.

## Left

- `Crowd::pushOutOfWorld` lets go of a body only on boxes lower than 2.55 m. 1.35 of 1.96 m is 2.65 m, so a very
  tall man on a very high box may be pushed off its edge.
- The boxes of the world do not turn, so neither do the edges.
- `src/input/FootInput.h`: a `-keys` script that begins with a digit hangs on its first item.
