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
her bellies .815, hands `HandFrame::girth`. Arm length comes from the rig.

Girth over bones and muscles alone (convex tape, seed 0, muscle .5), and what is left for fat and skin inside the targets of section 6:

| cm | upper arm, y 1.31 to 1.28 | room | forearm, y 1.11 | room | wrist, y .92 |
| --- | --- | --- | --- | --- | --- |
| man | 27.2 (target 31.8) | 7.3 mm | 24.7 (target 28.5) | 6.0 mm | 13.2 |
| woman | 22.6 (target 27.5) | 8.0 mm | 20.6 (target 24.5) | 6.2 mm | |

## People differ, train, pull and age

* **Bones** (`boneThick`): .06 of the thickness per deviation, elbow and wrist marks with them. That is 3.7 mm on an elbow of
  62 mm. **Hand** (`hands`): .06 of thickness of bones and muscles; the joints stay on `handFrame()`, so length and
  spread of the fingers do not change. Both spreads are from memory (elbow and hand breadth differ by 5 to 6%), to be checked.
* **Muscle** (`Size::grow`, `amp`): by group, .84 at 0, 1 at .5, 1.17 at 1, and at 2: shoulder 1.80, upper arm 1.62, forearm 1.42.
  All growth is by height: full over the middle of the limb, .40 at the elbow, .25 at the wrist. All flesh at one height
  moves out together, so neighbours are pushed and not swallowed. Depth grows faster than breadth (power 1.2 against .9), the joining
  radius of the heads stays: a big arm shows its heads. Factors were chosen by the girths below, which are from memory.
* **Tension** (`Flesh::pulled`): each head draws together by a fifth along its own line and is thickened until its volume is
  what it was. Tendons of biceps, triceps, inner wrist and back of the hand lift by 1 to 5 mm.
* **Age** (45 to 80, smooth): finger joints up to 20% thicker, knuckles 10%; muscles of the hand 26% thinner, those between the
  bones 38% and 1.6 mm deeper. Loss of muscle elsewhere is `shape.muscle`'s, or it would count twice.
* Bones do not depend on muscle, except 1 mm on the deltoid's crest above 1.

| muscles and bones, cm | thin (1) | ordinary | athlete (3) | bodybuilder (4) | the same, tense | strongman (5) |
| --- | --- | --- | --- | --- | --- | --- |
| man, upper arm y 1.31 | 25 | 27 | 32 | 44 | 46 | 40 |
| man, forearm y 1.11 | 23 | 25 | 29 | 35 | 36 | 33 |
| woman, upper arm | 21 | 23 | | 36 | | |

Measured with a tape that reads up to .5 cm too much. Skin over a dry bodybuilder should add about 2 cm (an estimate, no skin built yet).

## Checks, and what is red

| Check | Man | Woman |
| --- | --- | --- |
| figures 0 to 7, slack and tense, 30 and 75 years; seeds 1 to 6, also as tense old bodybuilders (88 runs) | 44 of 44 green | `carpal_4` in each, nothing else |
| seeds 7 to 30 | 24 of 24 green | the same |
| scratch copy with the real bones of anat-leg (8fe5078) and anat-trunk (7800aaf), 6 runs | `phalanx_3_3`, 18 to 21% | `phalanx_3_3`, 23 to 26% |

`carpal_4` is the pisiform, 29 to 31% in the **sketch** of the femur. In the scratch copy the flesh of leg and trunk got a stand-in
for `shape`, since those branches still use the old `muscle`.

Pictures in `proof/arm/`: `bones`, `muscles` (man above, woman below), `shoulder_hand` (man), `people` (slender, seeds 1, 2, 3, 5, heavy;
hands slender, typical, heavy), `figures` (1, 0, 3, 4, 5, 7), `tense_age` (slack and tense; wrist and back of the hand: ordinary,
tense, 75 years). They come from a small CPU viewer over the same fields, because the cameras of `forge look` stand for a whole
body; its sheets were looked at too.

1. **The hand hangs inside the hip.** The arm hangs at x = .175, the trochanter lies at .153 to .158 on the height of the
   wrist, and the fingers of `handFrame()` close towards the body. With the sketch of the femur the woman's pisiform is in
   it; with the real femur the pisiform is free and the tip of the middle finger is 18 to 26% in the bone. Wrist, frame
   and hip are given, so no shape of the hand can cure it. See Wiring 1 and 2.
2. **`mesh` in the sheet says FAIL**: 112 flipped edges in the man's bones, 1314 with muscles, and 8 to 16 small holes. Nothing is inside out.
   The repair of `surfaceNets` on `claude/mystifying-hawking-1596d0` (a45ed70, not joined; its numbers are in `SURFACE_NETS.md` there) reports
   6 and 972, and no holes in the tense bodybuilder (12 before). By its account the rest are creases on thin rims of the muscles.

3. **Time**: the arm with muscles took 24 s to build on a fairly free processor, 40 to 100 s with other sessions at work. The plan says 20.

## Wiring

1. `forge/tests/anatomy.cpp`: do not hold a part of the hand against bones of the leg (or test the arms turned out).
2. `skin.h`: arms and trunk + legs have to be two unions, or the skin grows the hands to the thighs in the bind pose.
   Inside the hand a blend of 3 mm or less: with 12 mm the fingers grow together.
3. Join `claude/mystifying-hawking-1596d0` (`surfaceNets`); it changes the vertices of other recipes, so it is the lead's decision.
4. `iliotibial_tract` is built by both anat-leg and anat-trunk.
5. `forge/cli/forge.cpp:126`: `forge look anatomy` rebuilds only when the recipe, `core` or `parts` change, not `forge/lib/anatomy/*.h`
   and `*.inl`. It then shows the old shapes without a word. Until fixed: delete `build/forge/forge_anatomy.exe` first.

## What failed on the way

* Muscles cut exactly at the bone's surface: feather edges, ragged borders, parts inside out.
* A finger tendon as one part: the grid over its box is 2.5 mm, the ribbon came out in pieces.
* Bellies scaled towards the axis of the limb: at `muscle` 0 they sank into the radius. The middle now moves half as far.
* A supraspinatus that grew to all sides came through the thin blade: loose bits and hollows behind it. It grows up and back now.

## Left

* Thicker rims where muscles meet bones, to get rid of the last flipped edges.
* Numbers are from memory; compare with published measurements in the review.
* No lumbricals, no retinacula. The palm between the bones and the tendon sheet is hollow: a fat pad there is anat-skin's.
* The rear deltoid is lumpy where its slips meet under the corner of the acromion; the inner edge of infraspinatus and
  subscapularis is scalloped. Both lie under trapezius, fat and skin.
* The bones do not thin with age. On old hands the tendon of the little finger shows as a dot in its pad.

