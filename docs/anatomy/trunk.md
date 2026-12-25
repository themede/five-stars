# The trunk: spine, ribs, pelvis and their muscles

Session anat-trunk, 25 December 2026, branch `claude/anat-trunk-d84fc8`, built on `anat/base` at 3a6bed2.
Pictures: `docs/anatomy/proof/trunk/`.

## What is built

| File | What |
| --- | --- |
| `trunk.h` | the order of building; `trunk::inside(b)`, the filling of chest, belly and pelvis for the skin |
| `trunk_shapes.inl` | `Ribbon` (tube whose flat side turns), `Plate` (sheet of varying thickness on a grid of points, can be draped), `Hull` (outside of the rib cage, inside of the belly wall), `snap` (puts an end on a neighbour's bone) |
| `trunk_bones.inl` | 17 vertebrae, discs, 24 ribs, 20 cartilages, breastbone, sacrum, tail bone, hip bones |
| `trunk_muscles.inl` | the 17 muscles of the list and 4 tendons, from the inside out |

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
* **Woman**: ribs 0.90 across, own hull table, sacrum 7% broader, hip bones and sit bones further apart, crest 8 mm lower,
  muscles above the belt 0.76 as thick.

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

New: `aiis` (.103 / .105, .974, .037), `symphysis`, `xiphoid_joint`, `navel`. The socket is a sphere of 27.5 mm round `j_hip`.

## Where the numbers come from

All sizes are **from memory of general anatomy**, not looked up: heights and widths of vertebrae, thickness of discs, length and
slope of ribs, breastbone 5 + 11 + 3 cm, pelvis 28 cm across the crests, muscle thickness. They were then fitted to the marks,
to the joints of the rig and to the girths of section 6. Check them against published tables in the review.

## Measured

`tools\anatomy\test.bat trunk` and `trunk -f`: 60 of 60 parts, 0 failed. The same with the arm, leg and skull of the
neighbours as they were in the afternoon of 25 December (a copy outside the repository), man and woman: 0 failed.

Girth of bones and muscles, tape over the hollows, `muscle` .5. "Clothed" adds 9 mm all round for the man and 11 mm for the woman,
the fat of the present sketch in `skin.h` and 2 mm of skin:

| cm | man | clothed | target | woman | clothed | target |
| --- | --- | --- | --- | --- | --- | --- |
| chest, y 1.30 | 91.9 | 97.5 | 100.5 | 81.4 | 88.3, no breast | 91.5 |
| waist, y 1.11 | 75.8 | 81.5 | 79.5 | 66.7 | 73.6 | 70 |
| hips, y .94 | 92.4 | 98.1 | 96 | 93.9 | 100.8 | 100 |

Muscles from 0 to 1 move the man's chest from 89.5 to 94.3 and his waist from 74.2 to 77.0.
All four corners of muscle and fat mesh without an empty part; the shared test only runs the middle one.

## What failed on the way

* Taut sheets bridge the hollow of the waist (4 cm too wide): `Meat::waist` draws them in.
* A chord between two points of the belly edge cuts in front of the body where the waist is hollow: the front edge of the
  inner oblique is laid on the hull.
* Sheets thinner than 4.6 mm come out of the 2.5 mm grid with holes: that is the smallest thickness now, thicker than a real tendon sheet.

## Red

* `mesh` in the sheet says **FAIL** for the trunk: about 700 flipped edges with muscles, 200 with bones alone. The cause is not
  the shapes: `surfaceNets` winds its quads rightly, then `out.orient()` (`forge/core/field.cpp:62`) turns single triangles by
  their vertex normals. anat-skull found the line. With triangles wound alike in a trial copy of the viewer, mine fell from 704 to 66;
  the rest sits in cells that hold two surfaces.

## Wiring (for the lead)

1. `forge/core/field.cpp:62`: no `out.orient()` after `surfaceNets`, or turn whole pieces and not single triangles.
   `finalizePiece` (`forge/core/shape.cpp:51` and `:85`) turns by normals as well.
2. The viewer needs shots of the trunk alone from front, side and back: now only `t_front` is close.
3. `forge look` does not see changes in `forge/lib/anatomy/`: touch `forge/recipes/person/anatomy.cpp` first.
4. `skin.h`: unite `trunk::inside(b)` with the parts, or the skin has an inner side.

## Left

* **The contract has grown since 3a6bed2** (`Who::shape`, `v`, `age`, `tense`, seeds 0 to 6, figures 1 to 7). None of it is here
  yet, and `Who::muscle` is gone there: `Meat` in `trunk_muscles.inl` is the only place that reads it. `anat/base` was not
  merged because the plan says to wait for the word.
* The fold of the great chest muscle at the armpit is lumpy where its fibres cross.
* The upper arm at x .175 leaves too little room beside a chest of this girth: arm and flank overlap in the bind pose.
* The woman's waist is about 5% over the target, the man's chest 3% under.
* The deep muscles between hip bone and femur (piriformis and the others) are not built: they are not on the list and are covered.
