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
  `adductor_pollicis`. Deltoid is ten slips in three heads; triceps three heads, biceps two. `thumb_extensors` is one part.
* **Tendons** are parts of their own (`<muscle>_tendon`, layer Tendon). Finger tendons are cut at the joints
  (`_tendon`, `_tendon_1` ...), because the grid over a box round a bent finger is coarser than a tendon.
* `giveMuscle` cuts a muscle clear of every bone present, ribs included. Neighbours overlap below the surface on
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

GIRTHS

