# The trunk: spine, ribs, pelvis and their muscles

Session anat-trunk, 25 December 2026, branch `claude/anat-trunk-d84fc8`, with `anat/base` merged at 1436fd9.
Pictures: `docs/anatomy/proof/trunk/`.

## What is built

| File | What |
| --- | --- |
| `trunk.h` | the order of building; `trunk::inside(b)`, the filling of chest, belly and pelvis for the skin |
| `trunk_shapes.inl` | `Ribbon` (tube whose flat side turns), `Plate` (sheet of varying thickness on a grid of points, can be draped), `Hull` (outside of the rib cage, inside of the belly wall), `snap` (puts an end on a neighbour's bone) |
| `trunk_form.inl` | `TrunkForm`: how this person's trunk differs. Marks, bones and muscles all go through it; read by `landmarks.inl` |
| `trunk_bones.inl` | 17 vertebrae, discs, 24 ribs, 20 cartilages, breastbone, sacrum, tail bone, hip bones |
| `trunk_muscles.inl` | the 17 muscles of the list, `deep_rotators`, `pelvic_floor` and 4 tendons, from the inside out |

* **Spine**: one curve, back at the chest (deepest at T7), forward at the loin (L3-L4). Every vertebra has a body with a waist,
  pedicles, arch, canal, joint processes, side and back processes; steep at T5-T8, hatchets at the loin.
* **Ribs** leave the spine, touch the side process, turn at the angle and sink forwards along the hull. 1-7 reach the
  breastbone by cartilage, 8-10 join the one above, 11 and 12 end free.
* **Pelvis**: wing with crest and both front spines, socket with rim and pit, spine and tuber of the sit bone, pubis, and the
  hole between the two bars.
* **Muscles** are plates given by lines from origin to insertion, pulled taut and pushed out of whatever lies under them.
  Because of that they follow a neighbour's scapula or femur when it changes. Fibre grooves run along the fibres.
* Added to the list as tendons: `inguinal_ligament`, `linea_alba`, `thoracolumbar_fascia`, `iliotibial_top` (joins the leg's
  `iliotibial_tract`), and as cartilage `discs`, `symphysis_disc`.
* **Woman**: ribs 0.94 across, own hull table, sacrum 7% broader, hip bones and sit bones further apart, crest 8 mm lower, breastbone a tenth shorter,
  muscles above the belt 0.76 as thick.

## People differ

`TrunkForm` moves the marks first; the hull, the ribs, the wing of the hip bone and the muscles use the same functions, so they
cannot part. Joints of the rig, spine, shoulder blade and socket stay. One standard deviation of each number of `Variation`:

| Number | One step | What it stands for |
| --- | --- | --- |
| `ribWidth` | 4.6% of the width of the cage (13 mm in 292); ribs 7% flatter, wider arch | ANSUR II chest breadth SD 18 mm with flesh; CT cage 22 mm in a heavy sample, mostly explained by weight |
| `ribDepth` | 12 mm deeper, 8.5 mm flatter, all at the front | ANSUR II chest depth SD 26 mm with fat; CT cage 18 (15) mm. Less on the flat side: 14 mm gave funnel chests |
| `waist` | 4.5% of the width of the belly wall, 2.5% of the lowest ribs | guess: the part of the waist that is not fat |
| `pelvis` | 8.5 mm a side at the crest, 10 mm for a woman; the crest sinks 5 to 6 mm | ANSUR II bicristal SD 17.5 mm men, 22.3 mm women |
| `boneThick` | 6% on ribs, crest and bars of the pelvis; 5% on the breastbone, 3.6% on vertebrae | guess |
| `buttocks` | 9% on the great gluteal muscle | guess |

Bones alone, girth at y 1.30 and half width of the crest: people 1 to 6 give 77.5 to 79.8 cm and 132 to 141 mm; the extremes among the first 200
numbers (36 broad, 112 narrow, 38 deep, 114 flat, 32 broad hips, 108 narrow hips) 75.2 to 84.1 cm and 129 to 151 mm.
`proof/trunk/people_bones.png`: above people 1 to 6, below those six, from front and side. `figures_muscles.png`: figures 1, 0, 3, 4, 4 tense, 7.

`waist`, `boneThick` and `buttocks` are still guesses: no published number was found.

* **Age**, from 35 to 82: chest up to 6 mm deeper, ribs 3% flatter, discs up to 24% thinner (the bodies take up the height, since the rig fixes
  the spine), low lips on the rims of the vertebrae. The stoop is a pose and is not here. Less muscle comes from `shape`, not from the years.
* **Fat inside the belly** pushes the wall out from fat .5 on: up to 55 mm at the front of a man, 30 mm of a woman; half as much sideways, and the straight muscles part.
* **Heavy muscle** (past 1, glutes or core) thickens the crest and the upper front spine by about a millimetre.

## Muscles by group, and at work

`Flesh` in `trunk_muscles.inl`. Thickness against an ordinary fit person: .60 at 0, 1 at .5, and at 2: chest 1.95, back 2.0, core 1.7, glutes
1.5. The growth fades towards the tendons. Past 1 the edges fill out, clefts and bundles deepen, the broad back muscle stands out sideways
and the cowl rises beside the neck. Psoas, square loin muscle, obliques and straight belly muscle are core; the long back muscles are back;
the tensor of the tract is glutes.

A pulling muscle is drawn together by 15% along its fibres and thickened by the same share; clefts, tendon lines of the belly and fibres
deepen. The volume does not stay exactly: the trunk gains 4 to 6% on ordinary people, 7 to 9% on bodybuilders and very thin ones,
because sheets have a smallest thickness and the bundles of a rope beside the spine only thicken. Bones do not move.

## Marks changed in `landmarks.inl` (man / woman)

| Mark | Now | Before |
| --- | --- | --- |
| rib_low | .110 / .100, 1.140, .052 | .125 / .112, 1.135, .030 |
| l4 | 0, 1.078, -.062, tip of the back process | 0, 1.062, -.058 |
| coccyx | 0, .920, -.054 | 0, .925, -.062 |
| iliac_crest, woman | .143, 1.054, -.008 | .142, 1.062, -.008 |
| asis, woman | .126, 1.002, .058 | .124, 1.008, .058 |
| psis, woman | x .046 | x .043 |
| pubis, woman | x .025 | x .022 |
| ischium, woman | x .066 | x .064 |

`sternal_notch`, `sc_joint`, `xiphoid`, `xiphoid_joint`, `rib_low`, `navel`, `iliac_crest`, `asis` and `psis` now depend on the person; the table is seed 0.

New: `aiis` (.103 / .105, .974, .037), `symphysis`, `xiphoid_joint`, `navel`. The socket is a sphere of 27.5 mm round `j_hip`.

## Against published sizes

Sources: **A** ANSUR II, Natick/TR-15/007, 4082 men, 1986 women; **B** Robinson 2024, Front. Bioeng. Biotechnol. 12:1432911, CT of 1225 men, 494 women;
**C** Diagnostics 2025, 15(13):1649, CT of 50 + 50 (read by a fetch tool, unit inferred). "At our height" scales by stature: man 1.79 / 1.756, woman 1.79 / 1.629.

| mm | published man (SD) | at our height | ours | published woman (SD) | at our height | ours |
| --- | --- | --- | --- | --- | --- | --- |
| width across the crests (A, on bone) | 275 (17.5) | 281 | about 282 | 273 (22) | 300 | about 280 |
| width of the rib cage (B) | 303 (22), 88 kg | - | 292 | 275 (20), 80 kg | 302 | 268 |
| depth of the rib cage (B) | 195 (18) | - | 202 | 178 (15) | 196 | 182 |
| breastbone without its tip (C) | 159 (11) | - | 164 | 133 (10) | 146 | 148 |

* The woman stands 2.5 SD above the mean height, because she shares the rig. Her cage is between the published one and the scaled one on purpose: the
  scaled chest would pass the girth the skin aims at.
* Not found: sacrum, disc height by decade, thickness of upper trapezius, latissimus, gluteus maximus, anything for bodybuilders. Those stay from memory.

## Two rounds of review

Each round: pictures, a reviewer who did not know our opinion, corrections, same cameras again. `proof/trunk/review_man`, `_woman`, `_bodybuilder.png`: above before, below after (bodybuilder: between the rounds and after);
`review_people.png`: after, from above figure 1, 7, 75 years, person 36, person 112.

| Found | Round | Corrected |
| --- | --- | --- |
| Neck like a cobra's hood: trapezius ran straight from skull to shoulder | 1 | fibres go round the neck by rays against the muscles under them, turn out at C6-C7, and are drawn in as well as pushed out |
| Step of 30 mm above the pelvis behind; knobs of the back spines | 1 | the long back muscle lies beside the back spine of the pelvis, not over it; spine 9 mm forward |
| Hips like a violin | 1, 2 | crest of the man 10 mm a side narrower, middle gluteal muscle follows the hollow wing, woman's waist longer and softer |
| Ribs ended 10 cm above the crest: a long tube of a waist | 1 | lower ribs hang deeper, crest and last lumbar level as in life: crest line at L4/L5 |
| Lumps at the armpit, chest like a bib | 1 | fibres no longer cross, lower border rises to the armpit, does not follow the teeth below it |
| Bodybuilder: lumps on the back, breasts, column neck | 1, 2 | growth fades above the blades, chest even from top to bottom, cowl turns out higher |
| **Skinned bodybuilder without buttocks** | 2 | the skin's rays stopped in empty caves under the great gluteal muscle. The caves are filled as in life: `deep_rotators`, `pelvic_floor`, fat in `trunk::inside` |
| `pectoralis_minor` ended short of its bone: a negative sine to a power is no number | 2 | range closed |
| Rib 11 of a narrow person reached the crest; rib 11 behind rib 12 in a narrow waist | 1, 2 | limits |

**Speed** (processor time, woman, trunk only, old and new one after the other): the part that runs on one core, `decimate`, 11.0 -> 7.1 s; all threads together
21.6 -> 21.0 s. A plate has a second, finer table, made only where asked. Building the leg muscles takes 10 s, five times the trunk's: that is the leg's.

## Measured

**After the second round: 0 failed in 46 runs** of `forge_test_anatomy trunk`, men and women: seeds 0 to 4 and 21, 28, 32, 36, 38, 108, 110, 112, 114, 150; figures 1, 3, 4 tense, 5, 7 at 75;
20 and 75 years; tense. The whole person (man, all regions): 0 failed. Bare girths as the skin measures them, and what it aims at: woman waist 65.3 of 70.0, chest 82.8 of 91.5, hips 95.4 of 100;
man 74.2 of 79.5, 88.5 of 100.5, 93.9 of 96. The rest is fat, so the waist no longer overshoots. The table below is from before the reviews.

First round, before the reviews: `tools\anatomy\test.bat trunk`, man and woman, 60 of 60 parts, **0 failed in 44 runs**: seeds 0 to 6; figures 1 to 7; 20 and 75 years; `-tense`
alone, on figure 4, on figure 1 at 75, on figure 7 at 20, on seed 6 at 75; figure 5 at 75.

With the real arm, leg and skull of the neighbours (their folders at 16:50, a copy outside the repository): **0 failed in 30 runs** for the trunk: seeds 0, 4,
the eleven most extreme numbers of the first 200 (21, 28, 32, 34, 36, 38, 108, 110, 112, 114, 150), figure 4, 75 years tense.
The third phalanx of the middle finger runs into a bone there (whole-body run); hand and hip share that room, see arm.md.

The corners (muscle 0 and 2, fat 0 and 2, eight mixtures of sex, age and tension) were meshed and looked at: no empty part. One had four open
edges (saw muscle, woman, muscle 2, tense).

Girth of bones and muscles, tape over the hollows, `muscle` .5. "Clothed" adds 9 mm all round for the man and 11 mm for the woman,
the fat of the present sketch in `skin.h` and 2 mm of skin:

| cm | man | clothed | target | woman | clothed | target |
| --- | --- | --- | --- | --- | --- | --- |
| chest, y 1.30 | 91.9 | 97.5 | 100.5 | 81.4 | 88.3, no breast | 91.5 |
| waist, y 1.11 | 75.8 | 81.5 | 79.5 | 66.7 | 73.6 | 70 |
| hips, y .94 | 92.4 | 98.1 | 96 | 93.9 | 100.8 | 100 |

Bare man, muscle 0, .5, 1 and figure 4: chest 88.5, 91.9, 94.5, 99.8 (without arms and shoulder blades); waist 73.6, 75.7, 77.3, 79.3. Figure 4 tense: 102.8 and 81.0.

## What failed on the way

* Taut sheets bridge the hollow of the waist (4 cm too wide): `Meat::waist` draws them in.
* A chord between two points of the belly edge cuts in front of the body where the waist is hollow: the front edge of the
  inner oblique is laid on the hull.
* Sheets thinner than 4.6 mm come out of the 2.5 mm grid with holes: that is the smallest thickness now, thicker than a real tendon sheet.

* A plate tells no distance beyond 24 mm (`Plate::kBand`). Muscles of a bodybuilder are thicker than that, so draping never found them clear of
  what lies below and pushed them on without end: horns on the chest, lumps on the loin. Nothing waits for more than the band now; the very thickest
  bellies may sink a few millimetres into the muscle below them, where it is not seen.

## Red

* `mesh` in the sheet says **FAIL** for the trunk: about 700 flipped edges with muscles, 200 with bones alone. The cause is not
  the shapes: `surfaceNets` winds its quads rightly, then `out.orient()` (`forge/core/field.cpp:62`) turns single triangles by
  their vertex normals. anat-skull found the line. With triangles wound alike in a trial copy of the viewer, mine fell from 704 to 66;
  the rest sits in cells that hold two surfaces.
  Second round, trunk with muscles: 616 flipped edges on person 0, 694 on figure 4; also 9 and 10 small holes, one at (-.020, 1.402, -.072)
  where the fifth rib meets its vertebra. Whether the holes were there in the first round was not written down.
* **Time**: the build in the viewer took 48 s for person 0 and 31 s for figure 4, against the 20 s asked. The computer was at its load limit with other
  sessions and the heavier body was the faster one, so this says little; to be measured again on a quiet machine.

## Wiring (for the lead)

1. `forge/core/field.cpp:62`: no `out.orient()` after `surfaceNets`, or turn whole pieces and not single triangles.
   `finalizePiece` (`forge/core/shape.cpp:51` and `:85`) turns by normals as well.
2. The viewer needs shots of the trunk alone from front, side and back: now only `t_front` is close.
3. `forge look` does not see changes in `forge/lib/anatomy/`: touch `forge/recipes/person/anatomy.cpp` first.
4. `skin.h`: unite `trunk::inside(b)` with the parts, or the skin has an inner side.

## Left

* Skinned heavy chest is still round below, and the belly of a dry bodybuilder shows its blocks only faintly: the skin closes grooves narrower than 25 mm.
* Seeds 1 to 6 differ by one to three centimetres in the trunk; strongly different trunks come with other numbers, see the lower row of the picture.
* The skin should add fat of the belly on top of the pushed wall, not instead of it: `TrunkForm::gut` is what the wall has already given.
* The upper edge of the broad back muscle is a thin shelf over the tip of the shoulder blade; not seen under the skin.
* Teeth of the outer oblique towards the saw muscle are ragged at close range.
* The broad back muscle of figure 4 reaches x .188 to .195 and stands in the hanging arm: the game has to hold his arms off.
* The upper arm at x .175 leaves too little room beside a chest of this girth: arm and flank overlap in the bind pose.
* The deep turners of the thigh are one sheet with two clefts, not five muscles.
* The skin's rays (`skin_wrap.inl`, `meet`) stop at the first way out of the flesh: any cave left anywhere makes a pit. A test "no muscle outside the skin" would catch it.

## Rounds 3 and 4, and what was begun beyond

The order changed on the way: two rounds, then ten, at last four. Rounds 5, 6, 7 and 9 were already looked at; what could be corrected here was, the rest is handed over.

| Found | Round | Corrected |
| --- | --- | --- |
| Shelf at a woman's hip bone | 3, 4 | crest .134 instead of .141, slimmer `gluteus_medius`, waist runs out slower: one curve |
| Two hollows beside the spine at the last ribs, on everybody | 3, 5, 6 | `erector_spinae` thin on the ribs and thick below them: the back falls 1 to 7 mm every 2 cm, it was up to 11 |
| Trapezius 9 to 10 mm off the muscles of the nape, 23 on the bodybuilder with a bump | 3, skull | a thin sheet on the nape in strong men too: 5 to 8 mm; it grows on the slope to the shoulder |
| Bag-like chest of the bodybuilder | 3 | lower fibres thinner |
| Same muscle at 20 and 75 | 7 | an eighth less at 80 |
| Belly fold jumped by .45 in one frame when both legs passed level sideways or back | 9 | a smooth measure; test: legs turned degree by degree, at most .06 a degree |
| Two lists made anew for every point of the sacrum, a hull asked where none is wanted, sheets under 2.3 mm | 9 | done once, skipped, 2.3 mm |

Pictures: `round3_before_after.png` (man, woman, bodybuilder: before round 3 left, the end right), `round4_before_after.png`, `movement_*.png`.
After the merge with the skull: 18 of 18 runs of the trunk test green, `anatomy_move` green.

## Movement (`trunk_move.inl`, test `forge/tests/anatomy_move.cpp`)

Rules of the bind place, the pose and fat, sex, age. Nothing is stored in the mesh; the same lines can stand in a vertex shader. Pictures: `movement_*.png`
(arms: without and with the blade; sitting: left half without, right half with the fold; breath: 0 and 1).

| What | Use |
| --- | --- |
| `blade(rig, pose, side)` | place of a helper bone; its share of a point is `bladeShare(rest)`, taken from the trunk's bones there (chest, spine, clavicle), never from the arm |
| `collarUp(raised(...))` | turn of the rig's clavicle for whoever poses a raised arm |
| `breath(of, p, a)` | offset of a bind point, times its share of trunk bones; `a = Alive::breath()*lerp(.14, 1, Alive::breathEffort())` |
| `fold(of, p, foldOf(rig, pose))` | the same for a bent or seated belly |

Full breath at the nipple: man +5.7 cm, woman +4.8. Published: 6.6 and 4.9 with a tape (Respiratory Care, doi 10.4187/respcare.02415), 5.0 and 4.2 in another study.
The turn of the blade (52 degrees at most, one for two of the arm after the first 30) is **from memory**: the papers could not be opened.
Not done: the drawn ribs and muscles do not breathe, only the skin does. The top of a raised arm still thins to a stem without the arm's own helper (`arm_bend.inl`).
