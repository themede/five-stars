# Leg and foot

Region 4 of [PLAN.md](PLAN.md), first round, 25 December 2026. Branch `claude/anat-leg-dd1efa`, cut from `anat/base` at 3a6bed2.
Pictures: [proof/leg](proof/leg) (own CPU preview of the same fields, one colour per muscle; not frames of the viewer).

## What is built

| File | Holds |
| --- | --- |
| `leg.h` | `bones()`, `muscles()` |
| `leg_shape.inl` | tools: `Rope` (a muscle by its beads), `Rings` (a shaft by its cross-sections), `Form`, `Baked` (field on a grid), `Flesh` |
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

## Marks

Changed (m = man, f = woman): femur_lat x f .132; femur_med x f .058; tibial_tuberosity (.095, .452, .034);
fibula_head x f .127; malleolus_lat x m .1275, f .1252; malleolus_med x f .0643; heel z -.054.
New: trochanter_minor (.110, .872, -.021); gluteal_tuberosity (m .138, f .142, .842, -.011);
gerdy (m .120, f .117, .463, .018); pes_anserinus (.075, .444, .013).

## State of the checks

`tools\anatomy\test.bat leg` and `leg -f`: 50 wanted, 0 missing, 2 FAIL, the same two for both sexes:

* `rectus_femoris: touches 1 bones` - its upper end needs the pelvis of anat-trunk (aiis).
* `adductors: touches 1 bones` - upper end needs pubis and ischium.

Green, but with an upper end that also hangs free until the pelvis is there, so **not proven**: `sartorius` (asis),
`gracilis` (pubis), `biceps_femoris`, `semitendinosus`, `semimembranosus` (ischium).

Two conditions of PLAN.md section 7 are **not met** in the viewer:

* **`mesh` has FAIL** (muscles of both sexes, bones of the woman; bones of the man only warn). Flipped edges: man 1236,
  woman 1330. They come from `out.orient()` at the end of `surfaceNets`, `forge/core/field.cpp:62`: on a scratch copy without
  that line the same shapes give 0 flipped edges in every part of both sexes. anat-skull found the same. One closed bubble
  inside the woman's `semitendinosus` stays inside out even then. What also stays: edges of 3+ triangles (warn), and the
  viewer's 8 (man) and 24 (woman) open edges, whose cause was not found; the scratch mesher has none.
* **Under 20 s**: muscles of both legs take 43 to 45 s of "build" (unwrap included), on a computer shared with other
  sessions. Meshing and thinning of one side alone took 4 to 6 s on six threads.

## What failed on the way

* Ridges added to the femur as separate shapes came loose: the shaft is now cross-sections.
* Muscles cut by plain distance got flat faces and ragged borders: borders now use the share of the own thickness.
* Smoothing everything on a grid deleted fine tendons.
* Dark patches in the bellies were real holes: the box ended on the surface. Boxes now have 3.5 to 4 mm of room.
* `forge look` showed an old build: it does not notice changes in `forge/lib/anatomy`. Run `forge\build.bat anatomy` first.

## Wiring (for the lead)

1. **After merging the newer `anat/base` this region does not compile**: `brawn()` in `leg_flesh.inl:7` reads `Who::muscle`, which is gone.
   Smallest fix, not tried: `const float m = .5f*(b.who.shape.muscle[kThighMuscles] + b.who.shape.muscle[kCalfMuscles]);`
   clamped to 0 .. 1 in place of `b.who.muscle`. The merge itself has no text conflict.
2. `forge/core/field.cpp:62`: drop `out.orient()` or make it keep triangles that already agree with their neighbours.
3. Viewer: mesh side 1 only and mirror it; mesh parts in parallel.
4. Forge: watch `forge/lib/anatomy` for changes.

## Left

* Everything the newer plan asks: seeds 1 to 6, own thickness for thigh and calf groups, `muscle` and `fat` up to 2,
  figures 1 to 7, age, tense muscles. Built and looked at here: `muscle` 0, .5 and 1 only.
* Upper ends against the real pelvis; `rectus_femoris` should then start at the new mark `aiis`.
* Looks: toes are a little beaded; short toe extensors break up where the long tendons cross them; faint ripples on
  `vastus_lateralis` and the deep flexors; short flexors of the sole are one part.
