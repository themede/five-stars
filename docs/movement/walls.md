# Running into things and falling (2026-12-24)

Rule: the player is steered. A wall is slid along, a post or the end of a bench is
gone round, a square hit is a short brace with the hands, and control stays.

## Numbers

`tests/wall_run.cpp`, 60 fps rows (30 and 144 agree). "Lost" is seconds without
control. "Along" is ground covered along the wall, as a share of a free run.

| Case | Before | Now |
|---|---|---|
| Wall 0-30 deg off square, jog | lost 2.7 s | 0 |
| Wall 0-30 deg, sprint | falls, lost 3.4-3.5 s | 0, no fall |
| Wall 45 deg, along: walk / jog / sprint | 0.20 / 0.19 / 0.11 | 0.95 / 0.95 / 0.95 |
| Wall 30 deg, along: walk / jog / sprint | 0.12 / 0.11 / 0.21 | 0.79 / 0.82 / 0.83 |
| Wall 60 deg, sprint | lost 2.6 s, along 0.15 | 0, along 1.00 |
| Post, bollard, iron bench end, jog | lost 2.0-2.7 s, never past it | 0, along 0.98-0.99 |
| The same, sprint | falls, lost 3.4 s | 0, along 0.99-1.00 |
| Corner of a house, sprint | falls, lost 3.5 s | 0, along 1.00 |
| Inner corner 20-70 deg, jog | lost 1.0-1.9 s | 0 |
| Parked car, square: jog / sprint | lost 2.7 s / falls, 3.4 s | 0 / 0 |
| 260 kg crate: jog / sprint | lost 1.1 s / falls, 2.9 s | 0 / 0 |
| Kerb 15-20 cm, steps, jog and sprint | falls, lost 2.7-3.0 s | 0, along 0.97-1.00 |
| Arms and hands inside a wall, worst | 0.37 m | 0.05 m |
| Pose jump when the body changes hands | up to 0.68 m | up to 0.14 m |
| Getting up: gap under the lowest part of him, off face / back | 0.27 / 0.46 m | 0.05 / 0.16 m (bone centres; flesh touches) |

The test has 97 failures on the old code and none now.

## What was wrong, worst first

1. Any contact over a small speed went to `Knockdown` as a blow, so a jog into a wall
   was a stagger of 2-3 s and a sprint was a fall.
2. Nothing turned the stick along a wall: at 45 deg he stood and pushed.
3. A lip of 14 cm or more at a jog always tripped him to the ground.
4. The arms were driven through the wall during a stagger.
5. The pose jumped when `Knockdown` took the body or gave it back.
6. Getting up he hung in the air: the body turned about its feet with the legs folded.

## How it works

`src/game/WallMeet.*`, the player only, in frame order:

- `steer` before `hero.update`: bends the stick along a wall, goes round what ends
  within 0.80 m, stands up to a wall within about 21 deg of square.
- `soften` after it: the arms take the last of the speed (17 m/s2), on up to two walls.
- `shoved` / `met`: his own speed into a thing counts as a wall; what the thing
  brought with it is still a blow.
- `layer` after `crowd.touch`: palms on the wall by IK, a bow of the trunk, elbows and
  hands kept out of nearby faces. A hand that is busy (a weapon) is left alone.

`Knockdown`:

- `slam`: what the hands did not take. Below 4.3 m/s nothing; above it sound legs take
  a step (0.72 s). It puts him down only on ice, on a bad leg or worn out.
- `stumble`: a lip under the toe costs pace, not control. It is `trip()` only on ice, on
  a bad leg, worn out, or winded at a near sprint. People in the crowd use it too.
- `handOver`: 0.22 s blend between `Knockdown` and the gait, both ways.
- Getting up rests on whichever of knees, hands or soles is lowest.
- The player rises in 1.5 s, 1.2 s with the stick held; wounds and shock lengthen it.

## People never put the player down

The user's rule. `Knockdown::cfg.peopleProof` is on for the player only: `bumped` (somebody
ran or fell into him) is a shove of at most 1.4 m/s and `overSomebody` (somebody under his
feet) a few short strides. No stagger, no trip, the stick stays his. At a sprint the way
is bent round a lying trunk too, as it already was at a walk and a jog. Blows in a fight,
shots and cars are untouched, and pedestrians still fall.

`tests/people_run.cpp`: one standing, a queue, a sprinter from three sides, one lying at
three angles, a heap, a man falling onto him, a crowd with a third of it on the ground;
every gait, 30/60/144 fps, sound, on ice, hurt, spent. Never off his feet and never without
control. With the old rules (`people_run before`) he falls when a sprinter hits him, and at
a sprint over anybody lying down: up to 5 s without control, 8 s of 20 in a crowd.

In the game: `-touchdemo 2 -wallgait 2` (head on), `-touchdemo 4 -wallgait 2` (lying).

## Look at it

`-walldemo [deg off square] -wallkind 0|1|2 -wallgait 0..2 -wallview <deg>`, plus
`-walltrip` for a fall on the way and `-weapon <n>` for a gun in hand. Add
`-sequence -nohud -shot 3.4` for frames. `wall_run.exe table` prints every row;
`/DWALLS_BEFORE` builds the old frame order (use the old `src` for old numbers).

## Not good yet

- A toe can be up to 0.10 m inside the wall in a tight corner. The feet belong to `Locomotion`,
  which knows nothing of walls: it would need a plane that feet may not cross.
- Turned boxes (`CityBox.yaw`: fountain stones and two benches on `-village`) collide as
  if they were not turned. The default map has none.
- A light bench pushed broadside at a walk overlaps the body by up to 0.21 m.
- A hard landing still calls `trip()` (the jump session has it).
- Stopped by a falling man on ice, the player stands for up to about 1 s before he is under way.
- With a gun in hand he stops at the wall without a brace; the barrel is not kept out of it.
