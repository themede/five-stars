# Leg and foot

Region 4 of [PLAN.md](PLAN.md), 25 December 2026. Branch `claude/anat-leg-dd1efa`, with `anat/whole` at bb11f53 merged in.
Pictures: [proof/leg](proof/leg). Bones and muscles are an own CPU preview from before the review; `review_*` show the real game skin before and after it
(rows: hip; sitting and crouching; knee straight, 90, 130 degrees; foot; lower leg. f woman, mg4 bodybuilder, fg7 very stout woman, mg1 thin man).

## What is built

| File | Holds |
| --- | --- |
| `leg.h` | `bones()`, `muscles()` |
| `leg_shape.inl` | tools: `Rope` (a muscle by its beads), `Rings` (a shaft by its cross-sections), `Form`, `Baked` (field on a grid), `Flesh` |
| `leg_who.inl` | what this person changes: bones, foot, calf, muscle, tension, age |
| `leg_bones.inl` | femur, patella, tibia, fibula |
| `leg_foot.inl` | the 26 bones of the foot, long and cross arch |
| `leg_flesh.inl` | muscles, tendons, ligaments, fat between them |
| `leg_soft.inl` | fat with a shape of its own: hip, seat, groin, inner knee, ankle, foot, toes |

All 50 parts the check asks for, and besides them `quadriceps_tendon`, `iliotibial_tract`, `knee_ligaments` (Tendon),
`knee_pad`, `achilles_pad`, `thigh_septa`, `calf_septa` and the parts of `leg_soft.inl` (Fat).

Muscles are ropes with a thin start and end that swell until they meet; the border lies where both are equally far from
their own surface. Bones and tendons win over muscle. A sleeve rounds the outside. The nine thick bellies are sampled on a
1.5 mm grid and smoothed; tendons and thin muscles on a 1.1 mm grid without smoothing, which ate them.

The woman is not a scaled man: slimmer bones (.91), condyles closer together and trochanter further out, so the thigh runs
in more steeply; foot .93 as wide; muscle .955 as thick.

## Numbers

The girths and volumes of flesh in this file were measured before the review and not again; the girths with skin were, and still meet their targets
(except the calf of the bodybuilder: 45.0 cm against 43.8 wanted).

Shapes, origins and insertions are general anatomical knowledge **from memory**, no source was opened. The same goes for
the sex factors above. Joints come from the rig. No body model was used.

Girth of the flesh alone in cm, `muscle` .5; the target with skin is from PLAN.md section 6:

| Place | Man | Target | Woman | Target |
| --- | --- | --- | --- | --- |
| thigh, y .83 | 50.8 | 57.5 | 48.5 | 59.5 |
| calf, y .36 | 33.1 | 37.2 | 31.6 | 37.2 |
| ankle, y .115 | 21.5 | 22.3 | 21.0 | 22.2 |

That leaves for fat and skin about 11, 7 and 1 mm on the man, 18, 9 and 2 mm on the woman. **The ankle is tight.**
The sole has 10 to 11 mm between bone and floor, partly filled by `foot_sole`.
Volume of both legs: bones 2.5 l, muscles 12.7 l (man); 2.1 l, 11.6 l (woman).

## People, muscle, tension, age

All of it is in `leg_who.inl` (`Build`); seed 0 is unchanged by it. **Every spread is a guess from general knowledge of body
measurements, from memory; no table was opened.** One standard deviation:

| Number | Effect | Why this much |
| --- | --- | --- |
| `boneThick` | 5% on the thickness of all leg bones and the marks on them | knee and ankle breadth differ by about 5% |
| `feet` | breadth 5%, bones top to bottom 4%, inner arch 2 mm higher | ball of the foot about 100 +- 5 mm |
| `calf` | calf muscle 6.5% thicker and 9 mm further down | girth of the calf about 37 +- 2.6 cm, part of it fat |
| `age` 45 to 85 | muscle down to 89%, up to 2 mm less over knee and ankle, arch 5 mm lower | general knowledge, rounded |

Muscle (`kThighMuscles`, `kCalfMuscles`): 0 to .5 is 82 to 100% in thickness, .5 to 1 is 100 to 110%; 1 to 2 goes on to 130% (thigh) and 133% (calf).
Only bellies grow: a bead thinner than about 4 mm is tendon and keeps its size. Above 1 the heads stand out of the sleeve,
the thigh moves outwards and back, and no flesh comes nearer to the middle of the body than 3.5 mm. The rough line of the femur grows up to 1.5 mm.
Tense: the belly gathers in its middle and leaves its ends, tendons behind the knee and the achilles come out 2 to 3.5 mm.
Volume grows by 3 to 4% instead of 0.

Girth of the flesh, cm:

| Person | Thigh | Calf | Ankle |
| --- | --- | --- | --- |
| man, seed 0 / tense / 75 years | 50.8 / 50.7 / 46.7 | 33.1 / 34.5 / 30.8 | 21.5 / 21.8 / 21.5 |
| man thin / bodybuilder | 47.3 / 64.0 | 31.2 / 44.3 | 21.5 / 21.5 |
| woman, seed 0 / bodybuilder | 48.6 / 61.9 | 31.6 / 42.3 | 21.1 / 21.1 |
| man, seed 4 / seed 5 | 47.9 / 50.0 | 28.8 / 35.0 | 21.4 / 21.3 |


## Marks

All side marks also move with `boneThick`; the values here are seed 0.
Changed (m = man, f = woman): femur_lat x f .132; femur_med x f .058; tibial_tuberosity (.095, .452, .034);
fibula_head x f .127; malleolus_lat x m .1275, f .1252; malleolus_med x f .0643; heel z -.054.
New: trochanter_minor (.110, .872, -.021); gluteal_tuberosity (m .138, f .142, .842, -.011);
gerdy (m .120, f .117, .463, .018); pes_anserinus (.075, .444, .013).

## Four rounds of review (25 December)

Each: pictures of the game skin in nine people, a reviewer who did not know my opinion, corrections, the same cameras again.

| Round | Found, in the leg's own files | Corrected by |
| --- | --- | --- |
| 1 | bodybuilders without buttocks | the skin looks for its outside from the axis of the body and met an open hollow at the pelvic floor; `groin_fat` fills it |
| 1 | pits in the groin of the thin man, open crotch | `groin_fat`, `inguinal_fat`, `femoral_fat` |
| 1 | foot without skin, no arch, beaded toes | `foot_fat`, `toe_fat_1..5`; inner rope of `foot_sole` higher |
| 1 | notch and bump at the hip of the woman | `hip_fat` (and once more in round 2) |
| 1 | calf of the bodybuilder starts like a shelf; thin man too thick | sleeve softer at y .425; muscle 0 is now 82% |
| 2 | pit beside the kneecap, worst in the very stout | `knee_fat` beside and below the kneecap, inner vastus ends thinner |
| 2 | hamstrings start as a knob | first beads deeper and thinner |
| 2 | toes of the stout run into each other | toes take no fat of their own |
| 2 | gap between the thighs too square | sleeve 7 mm (woman), 4 mm (man) further in; **little changed on the skin** |
| 2 | ankle bones do not show | `ankle_fat`; **still only faint** |
| 3 borders | flat square roof of the gap between the legs | `groin_fat` narrower and lower in the middle; **still flat on the skin** |
| 3 borders | hooked ridge at the inner end of the buttock fold | one more bead of `groin_fat` behind; **little changed**, the fold itself is cut by the skin |
| 3 borders | thigh of the bodybuilder starts as a shelf | sleeve grows over y .74 to .88 (was .79 to .90); **little changed** |
| 4 woman | the strongest woman has the muscle of the strongest man | her muscle 2 is 1.20 (thigh), 1.21 (calf) against 1.30, 1.33; bare thigh 58.3 against 65.1 cm. **The skin fills it up again to 70.1**, see below |
| 4 woman | fat of the outer hip stops at a corner in the stout | lower part of `hip_fat` reaches further down |
| 4 woman | a man's cords on her foot | cords 13% thinner below y .12; a cover of .8 mm was tried and taken back (chips at the little toe) |

Sizes in the review are from memory; no survey of body measurements was opened. What belongs to skin and trunk was written down for them.
In `proof/leg/review_*.png` the bent cells before and after are not comparable: the earlier ones were made without the bend correction of the skin.

**The gap between the legs was found three times and three corrections of the flesh did not reach the skin.** Another way is needed: shape the skin there
(a narrow crease along each thigh, a floor bent downwards) instead of what lies under it.

### Deep squat, looked at once

Thigh 108, knee 130 degrees, with the bend correction of the skin. The volume holds. The groin fold ends in a pinched pit on the outer hip, the side of the knee
in a hooked groove with a point, in every figure. **Helper bones are worth having for hip and knee**; the ankle was only bent 22 degrees and showed no fault.
Not started. Slots 102 to 111 (`kLegHelperFirst`) stay reserved.

## State of the checks

`tools\anatomy\test.bat leg`: 34 runs (man and woman: seeds 0 to 6, figures 1 to 7, `-tense`, `-age 75`, figure 4 tense), all 50 parts, **0 failed**.
Whole body: 0 failed for the man, the woman, man and woman of figure 4, woman of figure 7. All on the tree joined with skin and trunk.

Two conditions of PLAN.md section 7 are still **not met** in the viewer (measured after round 2, not again):

* **`mesh` has FAIL**, as before the review: flipped edges 420 (man), 542 (woman), a few parts inside out, 2 holes in the woman, one at the foot.
  In the scratch mesher the flipped edges of one side fell from 648 to 399 (man) and from 700 to 533 (woman).
* **Under 20 s**: "build" took 131 s (man, processor at 88%) and 93 s (woman, 72%), against 36 to 55 s measured earlier on a calmer computer.
  **The viewer is not shown to be faster.** Old and new shapes one after the other on the same busy computer: meshing and thinning one leg took
  15 to 16 s before and 6 to 6.5 s after on six threads; 70 to 76 s before and 53 to 65 s after on one. The rest is the viewer: parts one by one, both sides, unwrap.


## What failed on the way

* Ridges added to the femur as separate shapes came loose: the shaft is now cross-sections.
* Muscles cut by plain distance got flat faces and ragged borders: borders now use the share of the own thickness.
* Smoothing everything on a grid deleted fine tendons.
* Dark patches in the bellies were real holes: the box ended on the surface. Boxes now have 3.5 to 4 mm of room.
* `forge look` showed an old build: it does not notice changes in `forge/lib/anatomy`. Run `forge\build.bat anatomy` first.

## For the lead

Viewer: mesh side 1 only and mirror it; mesh parts in parallel (`makeMeshes`). Not tried in the recipe.

## Left

* Real sources for the spreads. Lengths of single toes do not vary.
* The sole muscles stop at the present size: there is no group for them.
* Ankle bones, the slit of the bent hip, the crease of the knee at 130 degrees: the skin decides them (weights, filling of hollows).
* A chip at the root of the little toe in the stout and very stout.
* Big bellies show faint rings across the fibres, where the pieces of a rope meet.
* Looks: short toe extensors break up where the long tendons cross them; faint ripples on
  `vastus_lateralis` and the deep flexors; short flexors of the sole are one part.
