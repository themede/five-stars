# Shoulder, arm and hand

Session anat-arm, 25 December 2026. Contract: `PLAN.md`. Files: `forge/lib/anatomy/arm.h`, `arm_tools.inl` (tubes,
lumps, joining), `arm_bones.inl`, `arm_hand.inl`, `arm_muscles.inl`, `arm_flesh.inl` (soft pads), `arm_bend.inl` (helper bones for
bends, not included by `arm.h`).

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
* **Soft pads** (`arm_flesh.inl`, layer Fat): `armpit_fat`, `arm_back_fat` (only where there is any: women, the stout, the old), `finger_fat_1..5`, `palm_fat` (palm, both balls, webs, wrist), `elbow_fat` (front of the elbow and between
  the long muscles). Written as sizes ON THE SKIN; what `skin.h` lays over a hand is taken off (`skin` in `armFat`). **If `Flesh::thickness()`
  changes below the wrist, change that line too**, or every finger changes its width.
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
* **Muscle** (`Size::grow`, `amp`): by group, .84 at 0, 1 at .5, 1.17 at 1, and at 2: shoulder 1.80, upper arm 1.62, forearm 1.42 (woman 1.52, 1.42, 1.32).
  All growth is by height: full over the middle of the limb, .40 at the elbow, .25 at the wrist. All flesh at one height
  moves out together, so neighbours are pushed and not swallowed. Depth grows faster than breadth (power 1.2 against .9), the joining
  radius of the heads stays: a big arm shows its heads. Factors were chosen by the girths below, which are from memory.
* **Tension** (`Flesh::pulled`): each head draws together by a fifth along its own line and is thickened until its volume is
  what it was. Tendons of biceps, triceps, inner wrist and back of the hand lift by 1 to 5 mm.
* **Age** (45 to 80, smooth): finger joints up to 27% thicker, knuckles 14%; muscles of the hand 26% thinner, those between the
  bones 38% and 1.6 mm deeper. The bellies of the arm are 13% thinner at 80; what a person loses
  by not training is `shape.muscle`'s.
* Bones do not depend on muscle, except 1 mm on the deltoid's crest above 1.

| muscles and bones, cm | thin (1) | ordinary | athlete (3) | bodybuilder (4) | the same, tense | strongman (5) |
| --- | --- | --- | --- | --- | --- | --- |
| man, upper arm y 1.31 | 25 | 27 | 32 | 44 | 46 | 40 |
| man, forearm y 1.11 | 23 | 25 | 29 | 35 | 36 | 33 |
| woman, upper arm | 21 | 23 | | 36 | | |

Measured with a tape that reads up to .5 cm too much. Skin over a dry bodybuilder should add about 2 cm (an estimate, no skin built yet).

## Checks

`tools\anatomy\test.bat arm` with the real leg and trunk: figures 0 to 7, slack and tense, 30 and 75 years, seeds 1 to 6, both sexes: **88 of 88 green**
(after the last change), and at the edges: 90 years, figure 7, tense figure 4. `carpal_4` was only the sketch of the femur; fingers in the thigh are allowed in the pose of the rig.

The shape of the older pictures in `proof/arm/` (`bones`, `muscles`, `tense_age`) is from before the two rounds: bones and muscles
without the pads. `review_before` and `review_after` show the finished skin (man, woman, figures 4 and 7).
`bends`: upper two rows with the bones of the game, lower two with the helper bones.

**Bad input.** 22 cases outside the range (variation +-2.5 and 50, muscle and fat -3 and 9, age 5 and 300, tense -4 and 9, both sexes):
no value that is not a number, no empty part, longest box .39 m, 236 to 238 parts. Not a number as input was not tried.

**Time.** Building the parts takes no time; asking their fields does. A tube now asks its nearest piece first and leaves out the pieces
that cannot be nearer, a shape leaves out bones too far to cut it. The vertices are the same (checksum over all meshes of one arm).
Meshing one arm took 5.5 s of processor time before and takes 4.4 to 4.9 s now, with six more parts (179 against 198 thousand vertices): a small gain.
The clock time of a whole build was not compared, the computer was full (33 to 43 s for one arm).
These numbers are from before the rounds. After them one arm took 87 s by the clock on a computer still fuller, which says nothing about the code;
processor time, vertices and memory were not measured again. The game does not draw these parts, only the skin over them.

## Rounds of review (25 December)

Each round: the finished skin on the whole person, reviewed by an agent that did not know our opinion.
Published sizes: ANSUR II as quoted by secondary sources, not looked up in the report itself.

| Round | Found | Done |
| --- | --- | --- |
| 1 | hand is a skeleton in skin: no pads, hollow palm, beaded fingers with beaks | all of `arm_flesh.inl` |
| 1 | fingers of the very stout run into each other; a woman's as thick as a man's; end joints too deep | fat counted once, her skin taken off, depth .85 at the end joint |
| 1 | straight elbow thin as a waist | `elbow_fat` |
| 1 | muscle did not go with the years | 9% less at 80 |
| 2 | pit with ridges in the palm, cords into square knuckles | shallower hollow, tendon sheet 2 mm deeper, a layer over it, flat hood over the knuckle |
| 2 | the fatter the hand, the more its tendons stood out | `lift` on the back |
| 2 | palm too narrow and the same for every `hands` | borders follow `hands`: 78 to 92 mm |
| 2 | no head of the ulna, cuff at the thumb, webs too high, gutters in the forearm | bone 4.5 mm outwards, tubes end inside, webs 4 mm lower, pads between the muscles |
| 2 | collarbone and front of the deltoid lost in one slope | collarbone 2 mm forward, front and side slips 1 to 2 mm thicker |
| 3 | cave in front of the armpit, torn crater at the rear of the bodybuilder | `armpit_fat`: front fold, rear fold and a vault between them, on the collarbone, placed in the open pose |
| 3 | the palm ends early, a plate between the fingers | pads under the fingers 3 to 7 mm farther out, thicker saddles |
| 3 | the deltoid of the strong sits like a cap | thicker origin, narrower lower end |
| 4 | a strong woman has a man's muscle; her fingers do not taper; tendons too strong | tops 1.52 / 1.42 / 1.32; `kHerTaper`; tendons .9 mm lower and thinner |
| 4 | no softness at the back of her arm | `arm_back_fat` |
| 5 | the very stout have the hand of the thin; the bodybuilder has everybody's hand | fat on fingers 1.7 mm a unit, tendons buried 2.7 mm a unit; balls of the hand grow with training |
| 5 | round patches on chest and back of figures 5 and 7, hooked hole at the rear armpit | **not the arm**: they stay without the arm's fat, triceps, latissimus and teres. `bothPoses` of the skin |
| 6 | twelve people, one hand a sex | thick knuckles with thin bones of the finger or the other way (`gnarl`: `boneThick` against `hands`), balls of the hand by `calf`. Lengths stay: they are the game's |
| 5 | gutters between the rays on a plump back of the hand | one cushion there from fat .55 on |
| 7 | 75 looks like a leaner 20 | muscle 13% thinner in width (a quarter of the section), tendons stand out more, end joints 27% thicker, soft back of the arm hangs lower |
| 8 | elbow and wrist change in a step; fist with a hollow | wider zones of the helper bones; closed angles for `Hands.cpp`, a small hole stays when seen from the thumb |
| 8 | the skin folds through itself in front of the armpit, arm forward | **open**, for the skin or a stored correction |
| 9 | nothing: 0 of 22 cases bad | |

The user stopped the rounds at four, so 5 to 9 are finished as begun and round 10 was not held.
After the last merge of the skin the rear armpit of the man is smooth and the round patches of figure 7 are gone;
puckers stay at the woman's armpit and a slit at the rear armpit of figure 7.

Sizes on the skin, millimetres, breadth x depth (scratch copy of the skin's recipe for the hand):

| | forefinger, middle joint | end joint | palm | wrist, girth |
| --- | --- | --- | --- | --- |
| man | 19.2 x 19.0 | 16.8 x 15.4 | 83 | 169 |
| woman | 17.2 x 19.2 | 15.0 x 16.0 | 74 | 154 |
| very stout man | 23.6 (middle finger) | 20.8 x 20.2 | 89 | 200 |

## Bends (`arm_bend.inl`)

Plain skinning between two bones puts a point on the straight line between its two places: at 125 degrees less than half of
the section is left, the raised shoulder tore. Bones that go part of the way keep it. Five a side, the same for everybody,
computed from the pose, nothing stored:

| Helper | Turns about | How far |
| --- | --- | --- |
| `kShoulder`, `kDeltoid` | shoulder joint | 1/3 and 2/3 from the chest to the upper arm, always round the outside (`raised`), also past 180 degrees |
| `kElbow` | elbow | half |
| `kTurn` | wrist | 55% of the turn of the hand about the forearm: forearm turned without a waist |
| `kWrist` | wrist | half of the bend, all of the turn |

`armbend::places(rig, pose, side, out)` gives the bones, `armbend::shares(t, back)` the weights below the shoulder,
`armbend::shoulder(u, in)` the share of the arm in a point of the shoulder; there the four shares are v^3, 3uv^2, 3u^2v, u^3, and
v^3 goes to the bones of the trunk as the skin has them. More than four bones in a point: the four largest, made up to 1.

Slot in the palette: `kArmHelperFirst + side*5 + helper` (`src/anim/Hands.h`; 92 to 101, left first, the order of the enum).
112 matrices are the ceiling of one constant buffer range, so there will be no further helpers.
Where a rig bone is asked for (damage, attachments: `rigBone()`), a helper stands for:

| Helper | Rig bone | Left | Right | Why |
| --- | --- | --- | --- | --- |
| `kShoulder` | chest | 4 | 4 | a third of the way only: armpit and edge of the chest |
| `kDeltoid` | upper arm | 9 | 14 | two thirds: the cap of the shoulder |
| `kElbow` | forearm | 10 | 15 | same pivot as the forearm |
| `kTurn` | forearm | 10 | 15 | lower half of the forearm, turns but does not bend |
| `kWrist` | hand | 11 | 16 | same pivot as the hand, all of its turn |

In code: `const int of[5] = { 4, 9 + 5*side, 10 + 5*side, 10 + 5*side, 11 + 5*side };` Not compiled or tried by us.

Seen on a man, a woman and figure 7 (scratch viewer, not the game): arm at 88 and 170 degrees to the side, 165 forward, elbow at 90 and 145,
wrist +-60, forearm turned +-85, fist, grip.

What it needs: **skin** weights from these functions; **game** ten matrices: room for them is there (112, commit 722709e), nobody fills them yet.
What is left for a stored correction: the fold in front of the armpit with the arm forward, 88 degrees and more (the skin folds through itself there, longest on the heavy; today's two bones do it too),
the crease in the elbow past 130 degrees.
The game's fist (`Hands.cpp`) is open: 76 to 82 / 98 / 62 degrees leave a hollow. Closed: 94 + finger / 112 / 84, thumb 34, 38, 72, spread -26: the thumb lies over the fingers.

Checked by `forge_test_anatomy_bend` (a second): shares make up one and do not jump, no helper turns more than 1.6 degrees when the arm turns one, -20 to 210 to the side, -20 to 175 forward, +-90 of the forearm.

## Wiring

1. `Flesh::base()` adds 1 mm of fat to a woman down to the fingertips: her finger joints are deeper than wide. None below the wrist would be right.
2. `skin.h`: arms and trunk + legs have to be two unions, or the skin grows the hands to the thighs in the bind pose.
   Inside the hand a blend of 3 mm or less: with 12 mm the fingers grow together.
3. Fat parts cover the tendons in `look anatomy --set layer=1`; a layer without them would show the hand's tendons again.
4. `iliotibial_tract` is built by both anat-leg and anat-trunk.
5. `forge/cli/forge.cpp:126`: `forge look anatomy` rebuilds only when the recipe, `core` or `parts` change, not `forge/lib/anatomy/*.h`
   and `*.inl`. It then shows the old shapes without a word. Until fixed: delete `build/forge/forge_anatomy.exe` first.

## What failed on the way

* Muscles cut exactly at the bone's surface: feather edges, ragged borders, parts inside out.
* A finger tendon as one part: the grid over its box is 2.5 mm, the ribbon came out in pieces.
* Bellies scaled towards the axis of the limb: at `muscle` 0 they sank into the radius. The middle now moves half as far.
* A supraspinatus that grew to all sides came through the thin blade: loose bits and hollows behind it. It grows up and back now.

## Left

* Seen on the skin, not in the arm's files: puckers in the woman's armpit, a slit at the rear armpit of figure 7, a sharp edge of the web under the raised arm of the stout, no relief of the nails.
  The helper bones are in the game since 26 December (`game.md`). Without them: a stem at the raised shoulder, pinched wrist and elbow, and an open fist. List: `anat-arm-skin-faults.md` in the shared notes.
* Not looked at in the game from 15 m, only as whole bodies 280 pixels high: the arms read well there.
* Palm 5 mm narrower than published (knuckles are the game's joints); little change of the deltoid shows through the skin.
* Thicker rims where muscles meet bones, to get rid of the last flipped edges.
* A woman's forearm has no carrying angle (12 to 15 degrees; a man 7 to 10): the rig puts elbow and wrist on one line.
* Random people are alike in muscle and fat (`personWho`, the lead's).
* No lumbricals, no retinacula.
* The rear deltoid is lumpy where its slips meet under the corner of the acromion; the inner edge of infraspinatus and
  subscapularis is scalloped. Both lie under trapezius, fat and skin.
* The bones do not thin with age. On old hands the tendon of the little finger shows as a dot in its pad.

