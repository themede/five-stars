# A person built from the inside: bones, muscles, body, face

Written 25 December 2026. Branch `anat/base`. The user's order: geometry of the skeleton, of the muscles and of the
body made **completely anew, by us**; patching the present heads and bodies is not enough. Textures may be reused.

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
   holds all of it. Read `b.who` for sex, `muscle` and `fat`: a woman is not a scaled man (pelvis, ribs, jaw, brow, shoulders).
   All four corners (`muscle`, `fat` at 0 and 1) must give a sound person.
5. Look at the sheet after each change that matters, from the front, side and back. Compare with anatomical plates
   from knowledge or the web; do not copy meshes or pictures into the project. Numbers alone passed the last bad head.
6. The computer is shared by many sessions: the graphics card is nearly full. One heavy command at a time, end only
   processes you started, temporary things into the scratch folder.
7. Documents in English and short: what is built, sources of the numbers, what failed, what is left.

## 5. When a region is done

* `tools\anatomy\test.bat <region>` is green for the man and the woman: every part exists, fits its box, bones meet,
  muscles are attached at both ends and do not run through bones.
* The sheet shows recognisable bones, not tubes: condyles, crests, processes, arches, sockets. A muscle has its true
  origin, insertion and fibre direction, and its neighbours fill the gaps: no holes between muscles where a body has none.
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

Head: length 195 to 200 mm, breadth 151 (man) and 142 (woman), eyeball radius 12 mm.
Muscles and bones have to leave room for the fat and 2 mm of skin inside these girths.

## 7. After the regions (lead)

1. **Join**: merge the six branches onto `anat/base`, repair the borders (neck, shoulder, groin, wrist), whole-body sheet.
2. **Skin for the game**: loops round eyes, mouth and joints, unwrap, levels, vertex count no higher than the shipped people.
3. **Bending**: pose the bones, move the muscle ends with them, shorten and thicken the bellies; what plain skinning gets
   wrong at elbow, knee, shoulder and hip becomes stored corrections. Tests: `soldier_hold`, `body_fit_logic` (ages 8, 35, 75).
4. **Face that moves**: a smile is the zygomaticus pulling, not a bell curve; the shapes are baked from the face muscles.
5. **Maps**: pores, colour and roughness on the new unwrap; old textures as a source; no baked light. The skin light on
   `gfx/face` (4dbd804) comes in here, after a look in the game.
6. **Hair**, brows, lashes, stubble on the new head.
7. **Clothes**: put the new body behind `torsoField`, `legField`, `armField`, `trunkField` of the wardrobe, rebuild the 141 garments.
8. **In the game**: frames by day and at night, close and in the crowd, cost against today; then origin/main.

Risks: a field body can look like a flayed figure under a thin skin (the fat layer decides, so anat-skin starts at once
on stand-ins); steps 3 and 7 are the most work; the repaired heads on `gfx/face` are the fallback if the new head is late.
