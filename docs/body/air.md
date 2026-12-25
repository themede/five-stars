# The air and the landing

Session `air-land` of `ROUND2.md`, 2026-12-25. Everything the player's body does from the moment the
jump key goes down until he runs on: `src/body/AirBody.*`. Heights and speeds of the jump itself stay
with `Jumper`, the seams between one owner of the body and the next with `HeroMotion`.

## What was wrong

- A jump had no preparation that could be seen, and from a stand the legs were not straight at take-off.
- In the air he went on running, with the same knees and arms from a stand, a walk and a sprint.
- From 1.5 m he landed on straight legs. From 3.5 m, standing, he sat in the air and then simply stood.
- On the move he fell flat from 2.5 m at a sprint and from 3.5 m at a jog, although the roll was written.
- Next to a ledge the ground normal is tilted by the ledge itself, so `Jumper` felt a drop of 2.5 m as
  1.9 m/s. A normal steeper than 30 degrees (y < 0.87) is now taken as up, for take-off and landing.

## What he does now

**Before.** From a stand the knees fold for 0.08 s with the arms going back, and push for 0.08 s, faster and
faster, so the speed he leaves with is not given to him in one frame. That is 0.16 s from key to lift-off
(it was 0.07). On the move there is no wait: he leaves from the foot he is on.

**In the air** three shapes, one spring on every channel, so a change of plan is a movement:
push (all long), top (from a stand the knees come up; at a run it is a long stride, opposite arm forward),
reach (legs out under him, arms out). The eyes are on the spot he will come down on. A foot that is still
over the edge stays on it until the heel is past. In a long drop he treads air and swings his arms; if he
cannot land on his feet he also pitches towards the ground with the arms before his face.

**Landing** is chosen by the drop, in shares of his own height ("The player is steady" in `ROUND2.md`):

| Drop | 1.79 m tall | On the move (over 2.2 m/s) | Standing or walking |
| --- | --- | --- | --- |
| to 1.2 of his height | 2.15 m | the knees take it, he goes on | the knees take it |
| to 2.5 | 4.5 m | over the shoulder, up, runs on | hands and knees, then up over one foot |
| more | | falls | falls |

Nothing else fells him: a lame leg brings the roll or the hands sooner (from 0.7 of his height), and on ice or a bad leg
a landing the old `Jumper::giveWay` would have failed is a **slip he catches**: knees, one arm thrown up, a sway of
the hips, 0.7 s, with the stick his own all the time. On hands and knees the stick waits: 1.5 s, or 1.1 s
if he is asked to move. A roll leaves a quarter of the bruise of the same landing, hands and knees 70 %.
A roll that finds no room becomes hands and knees, not a fall.

The speed at the touch is now the speed at the ground. `Jumper` used to add up to a whole frame of falling, 0.65 m/s at
15 fps, so the same drop was a roll at 60 fps and a fall at 15.

**The dive is on `X`** on foot (free there: in a car it is the radio): ahead or to either side, off a stand or
a run, over the shoulder and up. Nobody dives backwards: with the stick behind him he goes to the nearer side.

## Left out

- **The slide over a bonnet.** On the worst rows the thigh goes 23 cm into the metal, a foot 7 cm into the
  road, and a calf jumps 53 cm in one frame at 144 fps. That is a rewrite of the entry, not a correction.
  `HoodSlide.*` is unchanged and unused.
- **`AirReact.*`** is not used. It steers a physical body; these landings are paths, like the vault. It is of use
  to `fall-real` if a long drop is to be on the physics before the ground.
- **Rolling backwards** (`RollEntry::Back`): a foot jumps 11 cm at the end of it, so the game never asks for it.

## Numbers

`tests/jump_land.cpp`: drops of 0.5, 1, 1.5, 2.5, 3.5 and 8 m; stand, walk, jog, sprint; 1.55, 1.79, 1.96 m tall;
15, 30, 36, 60, 144 fps; 770 m from the origin, not along an axis. 360 runs, no failures.
Then 3120 drops of 0.1 to 2.75 heights, stepping and leaping off, dry, on ice, lame and both: he goes down from
more than 2.5 heights every time and from less never.

| | worst | allowed |
| --- | --- | --- |
| rolling or kneeling, deepest in the ground | 1.7 cm | 2 |
| running on after it, deepest sole | 0.3 cm | 2 |
| a palm off its spot or off the ground | 0.9 cm | 2 |
| a bone off its own way in 1/144 s where the owner of the body changes | 3.5 cm | 5 |
| ... in the roll | 6.5 cm | 9 |

The limits of the last two are this session's own. The speed the ground takes off him is not counted.

| Test | Before | After |
| --- | --- | --- |
| `jump_feel` | green | green; key to lift-off from a stand may now take 195 ms, was 130 (see above) |
| `jump_logic` | green | green |
| `body_acro` | 13 red | 12 red, none worse |
| `body_fall`, `body_hits`, `body_core_director` | 14, 13, 24 red | the same |

`RollStart::drawn` keeps the new legs of the roll to paths that are drawn as they are. Under a physical body
(`AirReact`) the roll is what it was: with the new legs `body_fall` went from 14 red lines to 16.

`body_acro` had 13 red lines on this branch before the first change, not the 10 of `PLAN.md` section 9.
Better: a palm in the ground in a straight dive (24 mm, now under the limit), in a dive to the side 25 -> 21 mm, the knee
152 -> 149 degrees. Still red in `Dive`: joints 0.16 rad past the limit (0.58 in a dive at 135 degrees, which
the game does not ask for), over a kerb 6.5 cm deep and a trunk that jumps 6.8 cm. The rest is `Climb` (2) and
`HoodSlide` (3).

## Wiring

All in `src/main.cpp`, player only.

1. `AirBody heroAir` beside `Jumper`: `init`, `setHeightQuery`, `jumper.cfg.windup = heroAir.cfg.windup`, and
   `heroAir.reset()` wherever `heroMotion.reset()` is.
2. `pathOwns()` = the vault or `heroAir` owns the body. It replaced `heroVault.active()` where the question was
   "is somebody else moving him": stick, aim, doors, crouch, walls, crowd.
3. After the vault decision: `cancel()` when he falls, swims or drives, `setBoxes(vaultWorld)`, and `X` -> `dive`.
   **For `climb-onto`:** the dive must stay after the decision behind Space, and Space is not read while `X` is down.
4. In `if (jumper.state().landed)`: `choose`, `begin`, `hurt`. **For `fall-real`:** the branch
   `how == AirLanding::Fall` throws him down from a height (`heroFall.knock` with `AirBody::fallPush`; the old `trip`
   is gone: ice and a bad leg are `heroAir.slip`);
   the pose at that moment is already pitched forward with the arms out. A roll into a wall ends in `heroFall.slam`.
   With the present `Knockdown` he straightens up before he goes over; that is seen after 8 m.
5. Where the vault writes the controller: the same for `heroAir` (`update`, `feet`, `yaw`, `velocity`).
6. In the pose chain: `finish(Air)` for a roll, `finish(Vault)` for the hands; `heroAir.air` after `heroMotion.air`;
   `heroAir.ground` before `finish(Gait)`, which gets `AirBody::dip(...)` in place of `windup`. `HeroMotion` is unchanged.
   With a weapon drawn the arms in the air stay as `HeroMotion` puts them.

**For the merge with `climb-wall`:** `heroAir` asks the ground through `Ground::heightCb` alone. Once static boxes are a
floor (`src/game/BoxFloor.h` there), give it a query that knows them, or a roll on top of a box looks for the ground
under it. `-tall` is on both branches; keep one.

`BodyShape` of `Dive.h` is called `BodyBalls` now (the same commit is on `fall-real` and `climb-wall`):
`touch/BodyShape.h` has a class of the old name, and the game links both.

## Seen in the game

`docs/body/proof/air/`: `before_after_1.jpg` (3.5 m at a jog, 3.5 m at a sprint, a jump from a stand),
`before_after_2.jpg` (2.5 m and 3.5 m from a stand, 1.5 m at a jog, a jump at a sprint), in pairs of rows; `after_views.jpg` (3.5 m
at a jog from behind, 1.55 m tall, 1.96 m tall, 30 and 144 frames per second, the dive, with a rifle). The stairs film is as it was.

With a rifle the hands let go of it for a roll and for hands and knees, and it goes to the back. It used to hang there 11 cm
off the jacket, where a pack had been: `WeaponHold` puts it on the back now, for swimming and the vault as well.

## Look at it

    person.exe -dropdemo 3.5,1 -turn 180 -nohud -notraffic    height, pace -1..2 (stand, walk, jog, sprint)
    person.exe -dropdemo 0.5,2,1                              the same with a jump off the edge; 2 = a dive
    person.exe -jumpdemo                                      four jumps on the flat; -tall 1.96, -hz 30, -weapon 3
    jump_sheet.exe out.png 3.5 1 0 new 1.79 60 90             a sheet without the game, in under a second
    jump_land.exe -v 1.79 144                                 which bone jumps, where and when
