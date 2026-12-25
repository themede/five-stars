# Leg and foot

Region 4 of [PLAN.md](PLAN.md), 25 December 2026. Branch `claude/anat-leg-dd1efa`, on `anat/base` at 1436fd9.
Pictures: [proof/leg](proof/leg) (own CPU preview of the same fields, one colour per muscle; not frames of the viewer).

## What is built

| File | Holds |
| --- | --- |
| `leg.h` | `bones()`, `muscles()` |
| `leg_shape.inl` | tools: `Rope` (a muscle by its beads), `Rings` (a shaft by its cross-sections), `Form`, `Baked` (field on a grid), `Flesh` |
| `leg_who.inl` | what this person changes: bones, foot, calf, muscle, tension, age |
| `leg_bones.inl` | femur, patella, tibia, fibula |
| `leg_foot.inl` | the 26 bones of the foot, long and cross arch |
| `leg_flesh.inl` | muscles, tendons, ligaments, fat between them |

All 50 parts the check asks for, and besides them `quadriceps_tendon`, `iliotibial_tract`, `knee_ligaments` (Tendon),
`knee_pad`, `achilles_pad`, `thigh_septa`, `calf_septa` (Fat).

Muscles are ropes with a thin start and end that swell until they meet; the border lies where both are equally far from
their own surface. Bones and tendons win over muscle. A sleeve rounds the outside. The nine thick bellies are sampled on a
1.5 mm grid and smoothed; tendons and thin muscles stay exact, because smoothing ate them.

The woman is not a scaled man: slimmer bones (.91), condyles closer together and trochanter further out, so the thigh runs
in more steeply; foot .93 as wide; muscle .955 as thick.

## Numbers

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

Muscle (`kThighMuscles`, `kCalfMuscles`): 0 to 1 is 90 to 110% in thickness; 1 to 2 goes on to 130% (thigh) and 133% (calf).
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

Pictures: `people_seeds_1_6` (six men, six women); `figures`, from the left: man, tense, 75 years, figures 1, 2, 3, 4, 4 tense, 5, 6, 7, woman 4.

## Marks

All side marks also move with `boneThick`; the values here are seed 0.
Changed (m = man, f = woman): femur_lat x f .132; femur_med x f .058; tibial_tuberosity (.095, .452, .034);
fibula_head x f .127; malleolus_lat x m .1275, f .1252; malleolus_med x f .0643; heel z -.054.
New: trochanter_minor (.110, .872, -.021); gluteal_tuberosity (m .138, f .142, .842, -.011);
gerdy (m .120, f .117, .463, .018); pes_anserinus (.075, .444, .013).

## State of the checks

`tools\anatomy\test.bat leg`: 34 runs (man and woman: seeds 0 to 6, figures 1 to 7, `-tense`, `-age 75`, figure 4 tense). Each has 50 parts
wanted, 0 missing and the same 2 FAIL: `rectus_femoris: touches 1 bones` and `adductors: touches 1 bones`.
Both need the pelvis. **With it they are green**: a scratch copy with the trunk of `claude/anat-trunk-d84fc8` (7800aaf) gave 0 failed in all
8 runs tried (man; woman; man seed 3; woman seed 5; man figure 1; woman figure 4; man figure 4 tense; man 75 years). `rectus_femoris` starts at the mark `aiis` when it exists, else below `asis`.

Two conditions of PLAN.md section 7 are **not met** in the viewer:

* **`mesh` has FAIL** (muscles of everyone, bones of some). Flipped edges in the muscles: man 1240, tense woman of
  figure 4 1522. They come from `out.orient()` at the end of `surfaceNets`, `forge/core/field.cpp:62`: on a scratch copy without
  that line the same shapes give 0 flipped edges in every part of both sexes. anat-skull found the same. One closed bubble
  inside the woman's `semitendinosus` stays inside out even then. What also stays: edges of 3+ triangles (warn), and the
  viewer's 4 to 24 open edges, whose cause was not found; the scratch mesher has none.
* **Under 20 s**: muscles of both legs take 36 to 55 s of "build" (unwrap included), on a computer shared with other
  sessions. Meshing and thinning of one side alone took 4 to 6 s on six threads.

## What failed on the way

* Ridges added to the femur as separate shapes came loose: the shaft is now cross-sections.
* Muscles cut by plain distance got flat faces and ragged borders: borders now use the share of the own thickness.
* Smoothing everything on a grid deleted fine tendons.
* Dark patches in the bellies were real holes: the box ended on the surface. Boxes now have 3.5 to 4 mm of room.
* `forge look` showed an old build: it does not notice changes in `forge/lib/anatomy`. Run `forge\build.bat anatomy` first.

## Wiring (for the lead)

1. anat-trunk at 7800aaf still read `Who::muscle` in `trunk_muscles.inl:5` and did not compile with the new `Who`.
2. `forge/core/field.cpp:62`: drop `out.orient()` or make it keep triangles that already agree with their neighbours.
3. Viewer: mesh side 1 only and mirror it; mesh parts in parallel.
4. Forge: watch `forge/lib/anatomy` for changes.

## Left

* Real sources for the spreads. Lengths of single toes do not vary.
* The sole muscles stop at the present size: there is no group for them.
* Weight against volume and the thickness of fat are for anat-skin.
* Seeds 1 to 6 differ in calf, bone and foot; thighs of ordinary people stay much alike until fat is on them.
* Big bellies show faint rings across the fibres, where the pieces of a rope meet.
* Looks: toes are a little beaded; short toe extensors break up where the long tendons cross them; faint ripples on
  `vastus_lateralis` and the deep flexors; short flexors of the sole are one part.
