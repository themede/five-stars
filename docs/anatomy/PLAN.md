# A person built from the inside: bones, muscles, body, face

Written 25 December 2026. Branch `anat/base`. The user's order: geometry of the skeleton, of the muscles and of the
body made **completely anew, by us**; patching the present heads and bodies is not enough. Textures are made anew too (section 11).

## 1. Decision

* The shape of a person follows from what is inside: bones stand on the joints of our rig, muscles run from bone to
  bone, fat lies over them, skin over all of it. Change the muscle or the fat and the outline follows.
* **No ready-made body or head is a source of the shape**: not ICT-FaceKit (refused by the user), not MakeHuman, not the
  present `.cage` and `.body` files, not the old `lib/human/head.h`. Reading how others solved a thing is fine, and so
  are published measurements. Write down where a number comes from; a number from memory is called that.
* The 26 bones, their names, numbers and bind pose do not change. Animations, clothes and physics stand on them.
* The game wears only the skin mesh. Bones and muscles are the tool that makes it and are not shipped.
* The present people stay in the game until the new ones are better **in frames of the game**.

## 2. The foundation (done)

| File | What | Owner |
| --- | --- | --- |
| `forge/lib/anatomy/anatomy.h` | `Body`, `Part`, landmarks; `Strand` (tube of flat section), `belly` (muscle with tendons), `sheet` (fan of fibres), `unite` | lead |
| `forge/lib/anatomy/landmarks.inl` | about 50 named points where regions meet; joints come from the rig, the rest are from general knowledge | see section 4 |
| `src/anim/BodyShape.h` | muscle groups, fat, ready figures; shared by the forge and the game | lead |
| `forge/lib/anatomy/person.h` | puts the regions together in the right order | lead |
| `forge/recipes/person/anatomy.cpp` | the viewer: bones, muscles or skin, one region or all | lead |
| `forge/tests/anatomy.cpp`, `tools/anatomy/test.bat` | the shared check; the name lists in it are the task of each session | lead |

```
forge\build.bat libs   then   forge\build.bat cli                      once in a new worktree
build\forge\forge.exe look anatomy --set region=1 --set layer=0        sheet in build\forge\look\anatomy
tools\anatomy\test.bat skull                                           or trunk, arm, leg, face; -f: the woman
```

State on 25 December: every region holds one or two sketches that show how a part is added. The check fails on
purpose (213 failures): the parts are not there yet.

## 3. Who does what

| Session | Builds | Own files |
| --- | --- | --- |
| **anat-skull** | skull with sockets, cheekbones and jaw; seven neck bones; muscles of face, jaw and neck | `skull.h`, `skull_*.inl`, `docs/anatomy/skull.md` |
| **anat-face** | eyeballs, lids, nose cartilage, lips, ears, teeth, tongue, fat pads; the openings in the skin | `face.h`, `face_*.inl`, `docs/anatomy/face.md` |
| **anat-trunk** | spine, ribs, breastbone, pelvis; muscles of chest, back, belly and buttocks | `trunk.h`, `trunk_*.inl`, `docs/anatomy/trunk.md` |
| **anat-arm** | collarbone, shoulder blade, arm, 27 bones of the hand; their muscles | `arm.h`, `arm_*.inl`, `docs/anatomy/arm.md` |
| **anat-leg** | thigh, kneecap, shin, 26 bones of the foot; their muscles | `leg.h`, `leg_*.inl`, `docs/anatomy/leg.md` |
| **anat-skin** | fat by place and sex, breast, folds, navel, nails; the clean game mesh, its unwrap, weights and levels | `skin.h`, `skin_*.inl`, `forge/recipes/person/anatomy_skin.cpp`, `forge/tests/anatomy_skin.cpp`, `docs/anatomy/skin.md` |
| **anat-fitness** | how eating, training and time change muscle and fat; figures for NPCs; section 9 | `src/game/Fitness.*`, `tests/fitness*.cpp`, `docs/anatomy/fitness.md` |

All in `forge/lib/anatomy/` unless a path is given. Everything else belongs to the lead or to other sessions of the
project: no edits in `src/`, `shaders/`, `forge/core/`, `citizen.cpp`, the wardrobe or the assets.

A muscle belongs to the region whose list in `forge/tests/anatomy.cpp` names it, even if it ends in another one: the
trapezius is the trunk's, the deltoid the arm's. The other end is reached through a landmark.

## 4. Rules

1. Work in your own worktree and commit on your own branch, often, one subject line. No merging and no pushing: the lead joins.
2. **Landmarks.** You may correct a mark of your region in `landmarks.inl` (the comments there name the owner) and add
   marks. Do not move a joint (`j_...`) or rename a mark. List every changed mark in your document: neighbours use it.
3. Need a change in `anatomy.h`, `person.h`, the viewer or the shared test? Put a helper into your own file and write the
   request under `## Wiring` in your document.
4. Author on +X and mirror with `Body::pair`. A field is negative inside, about metric near the surface, and its box
   holds all of it. Read `b.who` for sex and `shape` (`src/anim/BodyShape.h`: `shape.muscle[group]`, `shape.fat`): a woman is not a scaled man (pelvis, ribs, jaw, brow, shoulders).
   All four corners (muscle, fat at 0 and 2) and figures 1 to 7 must give a sound person, slack and tense (`-tense`), at 20 and at 75 years.
5. Look at the sheet after each change that matters, from the front, side and back. Compare with anatomical plates
   from knowledge or the web; do not copy meshes or pictures into the project. Numbers alone passed the last bad head.
6. The computer is shared by many sessions: the graphics card is nearly full. One heavy command at a time, end only
   processes you started, temporary things into the scratch folder.
7. Documents in English and short: what is built, sources of the numbers, what failed, what is left.

8. **People differ.** Every region reads `Who::v` (`Variation`: skull, face, build), `age` and `shape`.
   A number moves the landmarks first and the parts follow, so skull, face muscles, nose and skin stay together.
   `personWho(seed, female)` makes a person by number. Look at several at once in every round, not only at seed 0;
   `-seed 1` to `-seed 6` have to be as green as the typical person, and look like six different people.
   Height, limb lengths and joint places come from `BodyPlan`; the body is authored at 1.79 m.
9. The lead adds to the shared files while you work: `git merge anat/base` into your branch when told to. Merge nothing else.
## 5. When a region is done

* `tools\anatomy\test.bat <region>` is green for the man and the woman: every part exists, fits its box, bones meet,
  muscles are attached at both ends and do not run through bones.
* The sheet shows recognisable bones, not tubes: condyles, crests, processes, arches, sockets. A muscle has its true
  origin, insertion and fibre direction, and its neighbours fill the gaps: no holes between muscles where a body has none.
* Green and believable for seeds 0 to 6, man and woman; a sheet or two of different people side by side is in the proof.
* The whole region meshes in under 20 s in the viewer.
* `mesh` in the sheet has no FAIL for your parts.
* Pictures of the result (man and woman, bones and muscles) in `docs/anatomy/proof/<region>/`, at most six, under 1 MB each.

Up to five rounds each: bones roughly → bones right → muscles → man and woman, thin and strong → faults seen in the sheet.

## 6. Targets for the finished body

Girths, cm, at 1.79 m, `muscle` .5, `fat` .3 (from `docs/forge/BODY.md`, chosen for the two leads; 3% off is fine):

| | hips | waist | chest | upper arm | forearm | thigh | calf | ankle |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| man | 96 | 79.5 | 100.5 | 31.8 | 28.5 | 57.5 | 37.2 | 22.3 |
| woman | 100 | 70 | 91.5 | 27.5 | 24.5 | 59.5 | 37.2 | 22.2 |

Head: length 195 to 200 mm, breadth 151 (man) and 142 (woman), eyeball radius 12 mm. All of this is seed 0; others vary around it.
Muscles and bones have to leave room for the fat and 2 mm of skin inside these girths.

## 7. After the regions (lead)

1. **Join**: merge the six branches onto `anat/base`, repair the borders (neck, shoulder, groin, wrist), whole-body sheet.
2. **Skin for the game**: loops round eyes, mouth and joints, unwrap, levels, vertex count no higher than the shipped people.
3. **Bending**: pose the bones, move the muscle ends with them, shorten and thicken the bellies; what plain skinning gets
   wrong at elbow, knee, shoulder and hip becomes stored corrections. Tests: `soldier_hold`, `body_fit_logic` (ages 8, 35, 75).
4. **Face that moves**: a smile is the zygomaticus pulling, not a bell curve; the shapes are baked from the face muscles.
5. **Maps**: pores, colour and roughness on the new unwrap; made anew, section 11; no baked light. The skin light on
   `gfx/face` (4dbd804) comes in here, after a look in the game.
6. **Hair**, brows, lashes, stubble on the new head. Real strands, never painted into the skin (section 11).
7. **Clothes**: put the new body behind `torsoField`, `legField`, `armField`, `trunkField` of the wardrobe, rebuild the 141 garments.
8. **In the game**: frames by day and at night, close and in the crowd, cost against today; then origin/main.

## 8. Assembly, review, improvement (the order of the user, 25 December)

1. **Assemble** one whole man and one whole woman, then twelve different people (`personWho`, six of each sex).
2. **Review by fresh eyes.** Not by those who built it: separate reviewers get only the pictures, the numbers and this
   section, one each for skeleton, muscles, head and face, body as a whole, and variety. Each lists faults by weight, with
   the place, the picture and what is right in nature. Measurements are compared with published ones, sources written down.
3. **Improve**: the heavy faults go back to the regions, then the review is repeated on new pictures. At least three
   rounds; it ends when a round finds no heavy fault.
4. **Review in the game**: frames by day and night, close, walking and in a crowd, beside the present people.

5. **Show the user** (asked on 25 December), only after the last review and its improvements: was and now side by side, same
   camera, light, place and size, frames **of the game** and not of the studio. "Was" is the build of 73a1db5 with its shipped
   people, "now" is the new one. Face from front, three quarters and side, by day and at night; eyes and mouth close; whole
   figure from front, side and back; walking; then different people, figures 1 to 7, 20 and 75 years. Under it in plain
   words: what got better, what did not, what is still weak, what it costs in frame time. No picture is chosen to flatter.
What the variety review asks: are twelve skulls told apart without skin and hair; do long and round heads, narrow and wide
jaws, high and flat noses all look like living people; does nobody look like a scaled copy; do 1.50 m and 2.00 m, thin and
stout, 20 and 75 years hold up through `BodyPlan` and `BodyFit`? Children need their own skull (large vault, small face,
no brow): built after the join, from the same parts.

**Variety in the game**: all people share one mesh numbering, so a person is a mix of a few stored shapes, not a mesh and a set
of maps of their own. That keeps a varied crowd affordable; the cost is measured before the number of shapes is fixed.

## 9. Bodies that change: gaining, losing, training (the user, 25 December)

People grow stout and thin, train and waste away; there are bodybuilders, strongmen, runners and very stout people among
the NPCs. One vocabulary, `src/anim/BodyShape.h`: ten muscle groups 0 .. 2, fat 0 .. 2 and where it settles;
`figureShape()` gives ready figures. `Who::shape` carries it here; `--set figure=1..7` shows it, `-figure 1..7` tests it.

* **Flesh** (every region): a muscle takes its thickness from its own group. Beyond 1 a belly grows round and long, shows
  its heads and pushes its neighbours; it does not merely scale. Bones keep their length; heavy muscle roughens the crests.
* **Fat** (anat-skin): order of places by sex and `fatPlace`; under .1 veins, ribs and muscle edges show; over 1 folds,
  hanging belly, double chin, thighs that touch, arms held off the trunk.
* **Rules of the game** (session `anat-fitness`, `src/game/Fitness.*`): food, exertion, training and time change kilograms of
  fat and muscle; from them come `BodyShape`, `Physique` (strength, speed, stamina, stability already follow the mass) and
  the picture. Slow, as in life, with one factor for the speed of game time.
* **Picture in the game** (lead): stored shapes on one mesh, mixed **once when the body changes**, not in each frame. Clothes
  follow the same change. NPCs share a small number of ready mixes, so a crowd costs memory, not time.

Done when: one person goes from thin to stout to bodybuilder and back without a jump, tear or clothes cut through;
figures 1 to 7 of both sexes are told apart at 15 m; weight on the scales agrees with the volume of the body within 5%.

## 10. Bodies that live (the user, 25 December)

| What | How | Who |
| --- | --- | --- |
| **Muscles at work** | `Who::tense[group]` 0 .. 1: the belly shortens and thickens at the same volume, the tendon stands out. Each region builds it; anat-skin stores one tense shape per group; in the game the bend of the joint and the load drive it, near people only | regions, anat-skin, then lead |
| **Soft flesh** | belly, breast, buttocks, thighs and cheeks lag behind the bones; amount from `fat`, almost nothing on a dry body; steady from 15 fps up | `anat-living` |
| **Weight in the gait** | stout: wider stance, sway, shorter step; bodybuilder: arms held off, heavy turn; thin: light step; old: stoop, short step | `anat-carriage` |
| **Age** | `Who::age`: bone and flesh in the regions (thin lips, longer nose and ears, sagging lids and cheeks, thin hands), folds in anat-skin along the pull of the face muscles, grey hair and fine wrinkles with the maps (section 7, steps 5 and 6) | all |
| **Living skin** | blush and sweat from effort, pallor and goosebumps from cold, tan, veins on dry and trained bodies | `anat-living` |

Own files: `anat-carriage`: `src/anim/Carriage.*`, `tests/carriage*.cpp`, `docs/anatomy/carriage.md`. `anat-living`:
`src/anim/SoftFlesh.*`, `src/game/SkinState.*`, `shaders/living.hlsli`, `shaders/skinned.hlsl`, `shaders/pbr.hlsli`,
`tests/soft_flesh*.cpp`, `tests/skin_state*.cpp`, `docs/anatomy/living.md`.

**No even faces.** Regions build an even person and mirror it. `uneven()` in `person.h` then shifts the finished vertices by a
millimetre or two (nose, jaw, height of the eyes, cheek); seed 0 stays even. Whoever makes a final mesh applies it.

## 11. Skin maps made anew (the user, 25 December)

The user saw the new head under the present photo maps (`tools\anatomy\face_look.bat out.png -shots head -skin -old man`)
and refused them: fine as a trial, but the maps must be new and more realistic. What is wrong with them: shadows and
light of the photo, beard, brows and lashes are baked in, painted hair lies flat, the lids are those of another eye
(lashes print on the cheek), the skin tone jumps along the middle line and is patched on the neck. `-old` stays a tool for looking only.

1. **Colour** without light or hair: base tone, redness of nose, cheeks, ears and knuckles, thinner bluish skin under the
   eyes, darker lids and lips, freckles, moles, veins; one continuous tone from face to neck to body. Tone and marks come
   from the seed, so people differ; dark and light skin are both checked.
2. **Relief** by region: pores of nose and cheek, fine net of the forehead, lines of lips, lids and knuckles, creases of neck
   and palm. Wrinkles follow `age` and the pull of the muscles. Large folds stay in the mesh.
3. **Shine** by region: oily forehead and nose, duller cheeks, wet lips, lid rims and corners of the eye.
4. **Placed by the marks** of the body (`alare`, `cheilion`, `exocanthion`, ...), not by a photo, so any skull and face gets a map that fits.
5. **Hair apart**: brows, lashes, stubble, beard and head hair are strands with roots on the new skin; under them only a
   faint darker scalp. Beard is an option of the person, not of the map.
6. **Eyes**: iris with depth, limbal ring, veins of the white, shadow of the lid.

Starts when the mesh and unwrap of anat-skin pass their checks on the real head. Works with the skin light and living skin of
anat-living (section 10). Done when a close face in the game, by day, in shade and at night, holds at 0.5 m in both sexes and
two skin tones, no seam and no baked shadow is found by fresh eyes, and it is shown to the user beside the trial with the old maps.

## 12. What else makes these people better (plan of 25 December)

Ordered by how much a player sees. Nothing here starts before the rounds of `REVIEW.md` are through, except what is marked **now**,
which belongs to a part already in work. New work of its own goes to a session of its own after the join.

| # | What | Why it is seen | Who, when |
| --- | --- | --- | --- |
| 1 | **A face that moves**: jaw opens, lips close on it, blink, eyes turn and the lids follow, smile, anger, fear, pain, effort; pulled by the muscles we built | a still face is a mask, however good the skin | shapes: anat-face, anat-skull **now**; driving by speech, `Alive::gaze` and fights: own session |
| 2 | **Bends that hold**: shoulder up, elbow, wrist, fist, hip, knee at 120 degrees, neck turned; stored corrections at the ends | the body is seen moving, not standing | anat-skin with arm, leg, trunk **now** |
| 3 | **Skin, hair, brows, lashes, eyes** (section 11) | the first thing seen close | anat-textures; strands: own session |
| 4 | **Women, not altered men**: own proportions, face, fat, hands and gait at every figure | half of the street | all **now** |
| 5 | **Real variety**: faces of different descent (nose, lids, lips, cheekbones, skull), heights 1.50 to 2.00 m, crooked noses, bags under the eyes, double chin | nobody meets the same face twice | regions **now**; store of shapes: lead |
| 6 | **Breath and small life**: ribs and belly move with `Alive::breath`, throat swallows, neck cords tighten with effort | a standing person is alive | trunk and skull give the shape **now**; lead wires |
| 7 | **Contact with the world**: buttocks and thighs flatten on a seat, soles spread, a palm flattens on a wall, clothes press into flesh | people sit, lean and lie all the time | anat-living, after the join |
| 8 | **Marks of what happened**: bruise that comes slowly and turns yellow, cut, scar, swelling, plaster, on the right place of the anatomy; never a red flash | fights and crashes leave something | anat-living with `Wound.h`, after the join |
| 9 | **Clothes on every figure**: the wardrobe follows from thin to very stout and bodybuilder without skin showing through | almost everybody is dressed | own session, after the mesh is steady |
| 10 | **Weight that acts**: mass and its place from the finished body into falls, blows, bumps, seats and car springs | a stout man falls and pushes differently | anat-fitness gives the numbers **now**; lead wires |
| 11 | **Children and teenagers**: own skull and proportions, not scaled adults; only as ordinary passers-by with clothes | a city without children looks empty | own session, last; not before the grown ones are right |
| 12 | **Hair of the body, moles, tattoos, teeth that differ, glasses, piercings** | tells people apart close by | with 3 |
| 13 | **Levels and cost**: near, middle and far mesh, maps by distance, target for 100 people on screen | the city must stay smooth | anat-skin **now**, lead measures |
| 14 | **A person editor** in the studio panel: sliders for skull, face, figure, age, with random and save | the user can make people without code | after the join |

Risks: a field body can look like a flayed figure under a thin skin (the fat layer decides, so anat-skin starts at once
on stand-ins); steps 3 and 7 are the most work; the repaired heads on `gfx/face` are the fallback if the new head is late.
