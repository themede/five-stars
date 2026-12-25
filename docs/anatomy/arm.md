# Shoulder, arm and hand

Session anat-arm, 25 December 2026. Contract: `PLAN.md`. Files: `forge/lib/anatomy/arm.h`, `arm_tools.inl` (tubes,
lumps, joining), `arm_bones.inl`, `arm_hand.inl`, `arm_muscles.inl`.

## What is built

* **Bones**: S-shaped collarbone; shoulder blade (hollow plate, borders, spine, acromion, coracoid, pear-shaped socket
  fitted to the head of the humerus); humerus (head, two tubercles and the groove, deltoid tuberosity, epicondyles,
  trochlea, capitulum, two fossae); ulna (olecranon, notch, coronoid, styloid); radius (dished head, tuberosity, bow,
  styloid, Lister's tubercle); eight carpals, five metacarpals, fourteen phalanges.
* **Joint surfaces are made by subtraction** (`Shape::fit`): the socket is the head plus a gap, the notch is the
  trochlea plus a gap. Move one bone and the other still fits. Neighbouring carpals meet halfway between each other.
* **Every finger joint is `handFrame()`** (`src/anim/Hands.h`), man and woman separately: the centre of a knuckle is the
  point the game bends the finger about. The last phalanx ends 3 mm before the tip in the frame, which is the skin's.
* **Muscles**: all 23 names of the test, plus `anconeus`, `supinator`, `flexor_pollicis_longus`, `pronator_quadratus`,
  `adductor_pollicis`. Deltoid is eleven slips in three heads; triceps three heads, biceps two. `thumb_extensors` is one part.
* **Tendons** are parts of their own (`<muscle>_tendon`, layer Tendon). Finger tendons are cut at the joints
  (`_tendon`, `_tendon_1` ...), because the grid over a box round a bent finger is coarser than a tendon.
* `giveMuscle` cuts a muscle back to 2.7 mm under the surface of every bone present, ribs included. Neighbours overlap below the surface on
  purpose, so nothing is empty between them. **Do not add up muscle volumes: overlaps count twice.**
* Forearm in the bind pose is halfway between palm up and palm down: radius in front at the wrist, ulna behind, the
  elbow hinge along X. Flexors lie on the body's side (-X), extensors outside (+X).

## Marks

| Mark | Before | Now | Why |
| --- | --- | --- | --- |
| `ac_joint` | none | .168 (woman .162), 1.489, .004 | new: outer end of the collarbone; **trapezius** ends here |
| `humerus_lat`, `humerus_med` | .205, .143 | woman .201, .147 | narrower elbow |
| `deltoid_tuberosity` | .188 | woman .186 | thinner shaft |
| `olecranon` | .173, z -.026 | .168, woman z -.023 | the trochlea is on the inner half |
| `radial_styloid` | y wrist+.004, z .025 | .177, wrist-.004, z .0235 (woman .0205) | it reaches lower than the ulna's |
| `ulnar_styloid` | .173, wrist+.006, z -.025 | .172, wrist+.004, z -.0235 (woman -.0205) | |

`acromion`, `coracoid`, `scapula_low`, `scapula_top`, `scapula_spine` are **unchanged**. The blade lies in the plane through
`scapula_low`, `scapula_top` and (.148, 1.440, -.010), about 45 degrees to the front; ribs must stay on its inner side.

## Sizes

From general anatomical knowledge (from memory, not from a data set): head of the humerus 48 mm, width over the
epicondyles 62 mm, blade 145 mm high, radius 32 mm wide at the wrist. The woman's bones are .87 of the man's in thickness,
her bellies .815, hands `HandFrame::girth`. `muscle` 0 to 1 scales the bellies by .84 to 1.16. Arm length comes from the rig.

Girth over bones and muscles alone (convex tape, `muscle` .5), and what is left for fat and skin inside the targets of section 6:

| cm | upper arm, y 1.31 to 1.28 | room | forearm, y 1.11 | room | wrist, y .92 |
| --- | --- | --- | --- | --- | --- |
| man | 27.2 (target 31.8) | 7.3 mm | 24.7 (target 28.5) | 6.0 mm | 13.2 |
| woman | 22.6 (target 27.5) | 8.0 mm | 20.6 (target 24.5) | 6.2 mm | |

## People differ

The code reads `Who::v.boneThick` (bones, 4.5% of thickness per deviation, marks of elbow and wrist with them) and `hands`
(thickness of bones and muscles of the hand, 4.5%; the joints stay on `handFrame()`). The 4.5% is from memory of the spread of
elbow and hand breadth, to be checked. `Variation` is on `anat/base` since 89132d9 and not on this branch; `armHeavy` and
`armHands` in `landmarks.inl` give 0 without it, so the same files work before and after the join.

## Checks, and what is red

| Check | Man | Woman |
| --- | --- | --- |
| `tools\anatomy\test.bat arm` on this branch | green, 55 parts, none missing | one red: `carpal_4`, 30% in the sketch of the femur |
| scratch copy: `anat/base` 89132d9 + these files, seeds 0 to 6 | green | only the same `carpal_4` |
| the same with the bones of anat-leg (8c8544d) and anat-trunk (457071c) | `phalanx_3_3` | `phalanx_3_3` |

`carpal_4` is the pisiform. The scratch rows need no merge here: the copies were put together outside the tree.

Pictures in `proof/arm/`: man and woman, bones and muscles, six sides each; the man's shoulder and hand close up. They come from a
small CPU viewer over the same fields, because the cameras of `forge look` stand for a whole body; its sheets
were looked at too and show the same shapes. People of different seeds are not pictured: `Variation` is not on this branch.

1. **The hand hangs inside the hip.** The arm hangs at x = .175, the trochanter lies at .153 to .158 on the height of the
   wrist, and the fingers of `handFrame()` close towards the body. With the sketch of the femur the woman's pisiform is in
   it; with the real femur the pisiform is free and the tip of the middle finger is 20 to 25% in the bone. Wrist, frame
   and hip are given, so no shape of the hand can cure it. See Wiring 1 and 2.
2. **`mesh` in the sheet says FAIL**, man: 112 flipped edges in the bones, 1314 with muscles; nothing is inside out. With
   muscles there are also 16 small holes (78 open edges), whose cause was not looked for. The flipped edges: `surfaceNets` puts one vertex into a cell even if the surface passes
   it twice; the edges there get four triangles. Tried in a scratch copy: one vertex for each separate piece of inside in a
   cell takes the parts with faults (both sexes) from 93 to 28, and leaves one bone, `phalanx_1_2`. The other 27 are thin
   rims of muscles against bones, and tendons. See Wiring 3.

## Wiring

1. `forge/tests/anatomy.cpp`: do not hold a part of the hand against bones of the leg (or test the arms turned out).
2. `skin.h`: arms and trunk + legs have to be two unions, or the skin grows the hands to the thighs in the bind pose.
   Inside the hand a blend of 3 mm or less: with 12 mm the fingers grow together.
3. `forge/core/field.cpp`, `surfaceNets`: a vertex for each piece of inside in a cell. It changes the vertices of every
   recipe that uses it, so it is the lead's decision.
4. `iliotibial_tract` is built by both anat-leg and anat-trunk.
5. `forge/cli/forge.cpp:126`: `forge look anatomy` rebuilds only when the recipe, `core` or `parts` change, not `forge/lib/anatomy/*.h`
   and `*.inl`. It then shows the old shapes without a word. Until fixed: delete `build/forge/forge_anatomy.exe` first.

## What failed on the way

* Muscles cut exactly at the bone's surface: feather edges, ragged borders, parts inside out.
* A finger tendon as one part: the grid over its box is 2.5 mm, the ribbon came out in pieces.
* Bellies scaled towards the axis of the limb: at `muscle` 0 they sank into the radius. The middle now moves half as far.

## Left

* Numbers are from memory; compare with published measurements in the review.
* No lumbricals, no retinacula. The palm between the bones and the tendon sheet is hollow: a fat pad there is anat-skin's.
* The rear deltoid is lumpy where its slips meet under the corner of the acromion; the inner edge of infraspinatus and
  subscapularis is scalloped. Both lie under trapezius, fat and skin.
* `age` is not used.

