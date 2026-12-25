# The head: what is wrong and the plan

Written 2026-12-25 from gfx/people (c6f8c75) and claude/people-face-695389 (63d89e1).
How the residents are made and photographed: [PEOPLE.md](PEOPLE.md).

**In one line:** a good photograph lies on a crude mask. The photo hides it from the front in soft
light; a side light, a turn of the head or a smile shows it. So: shape first, then maps, then shader.

## 1. How it is made now

`forge/lib/portrait/head.h` lofts one tube from collar to crown (352 x 226 quads) and pushes the nose,
eyes, lips and ears out of it with bell curves (`features`, `pinna`). Colour is two generated portraits,
front and side, projected on it. The face branch cuts the eyes and mouth out of the tube and sews in
lids, eyeballs, teeth and a tongue (`live.inl`), moved by `src/anim/FaceMotion.h`.

## 2. What is wrong

"Seen" is in the pictures, "measured" is from the shipped meshes and maps, "code" is read, not measured.

### Shape: proof/head/clay_man.png, clay_woman.png (no hair, no maps)

| # | Fault | Basis |
|---|---|---|
| G1 | The cheek is flat terraces running level from the mouth to the ear. No cheekbone turning into a cheek, no fold from nose to mouth | seen |
| G2 | The nose is a wedge: no wings, no rim, nostrils are only painted | seen |
| G3 | Lips are level ridges; no bow, no corners, no volume | seen |
| G4 | No brow ridge, no orbit, no temple; the forehead is a cylinder and the skull is boxy from the front | seen |
| G5 | The ear is a relief on the side of the head: nothing behind it, no gap to the skull, so no shadow and no light through it | seen, code |
| G6 | A hard crease runs from the lobe down the neck; on the woman there is an open slit in it | seen |
| G7 | The jaw has no underside that leads into the neck; the neck is a pipe without muscles or collar bones | seen |
| G8 | Triangles are spread evenly, about 1.7 mm on the eye, lips, cheek and ear alike. 158,752 on the skin is plenty, they are in the wrong places | measured |
| G9 | Both sexes and all passers-by share one skull; only width, height and colour differ | code |

### Lids and mouth: proof/head/lids_mouth.png (face branch, photographed again today)

| # | Fault | Basis |
|---|---|---|
| M1 | A closed upper lid is a smooth plastic patch with a visible edge: no skin on it | seen |
| M2 | The corners of the open mouth end in a thin grey flap; behind the teeth it is pure black | seen |
| M3 | A smile moves the lips, but the cheeks have no volume to lift | seen |
| M4 | A level cut runs through the man's eyebrow where two parts of the map meet | seen |

### Maps: proof/head/maps_man.png

| # | Fault | Basis |
|---|---|---|
| T1 | The normal map has only fine even noise (2.4 degrees rms). Pores, forehead lines and lip creases are in the COLOUR and nowhere in the relief, so they do not answer to light | seen, measured |
| T2 | Roughness is one value for the whole face plus two dark ovals at the eyes. Lips, nose and beard are patched in the shader by formula | seen, code |
| T3 | The front of the face gets 11% of a 3072 sheet, about 1000 x 1000 texels. The bald scalp under the hair and empty space take most of it | measured |
| T4 | The portraits carry their own shadows (sockets, beside the nose, under the lip). They stay when the sun moves | seen |
| T5 | Two photos meet in front of the ear: a dark line from temple to jaw, blur on the sides of the nose and jaw | seen |
| T6 | Head and body maps go to the card uncompressed: about 150 MB for one head, 67 MB for one body, though `BlockCompress` is in the engine | code, computed |

### Shader: `shaders/skinned.hlsl`, `pbr.hlsli`

| # | Fault | Basis |
|---|---|---|
| S1 | The scattering table ends at curvature 12 per metre. The median is 15 on the cheek and 41 to 45 on the nose, so most of the face reads its last column: nose, ear and cheek scatter alike | measured |
| S2 | Curvature is taken per pixel from the normal WITH its bumps (`fwidth(N)`): it is noisy and changes with distance | code |
| S3 | The same normal feeds diffuse and highlight. Light under the skin should be soft while the shine stays sharp | code |
| S4 | The highlight is GGX plus a `pow(N.H, 72)` added on top, not two proper lobes; pores do not widen it | code |
| S5 | Light through the ear is guessed from curvature. There is no thickness map | code |
| S6 | Beard and brows are flat paint | seen |

### Hair

H1: the man's hair is a cap of thick ribbons with bent, angular ends on the forehead; the edge above the fade
is a step. H2: the woman's front roots start on a hard line. H3: hair is 95,802 triangles on the man and
214,794 on the woman, more than the whole face.

## 3. Decision: a real head mesh instead of the tube

| Way | For | Against |
|---|---|---|
| A. Keep tuning the bells | nothing new | 30 passes gave today's result; ears, nostrils and lips cannot come out of a tube |
| B. Model our own base head in the forge | all ours | the most work, and it is sculpting by formula again |
| **C. Take an open base head once and fit it to our portraits (recommended)** | loops round eyes and mouth, real ears, nostrils and a mouth inside, made for animation | one download that needs the user's yes; licence to be checked at the source first |

First candidate for C: the MakeHuman base mesh, published as CC0 as far as I know (the project already ships a CC0
iris from there). It is only the starting shape: faces, maps and fitting stay ours. If the user says no, B with
the same stages.

What survives: `FaceMotion`, the eyeball shader, `faceFolds`, the portraits, the hair guides, the 26 bones.
What goes: `features`, `pinna`, the ring patches of `live.inl`.
What must hold: pupils, lip line and chin stay at today's millimetres, because `common.hlsli` and
`BodyFit` have them as numbers. The head's unwrap changes ONCE, in stage 1, and is then frozen.

## 4. Stages

Each ends with the same photographs before and after (studio, clay, and the game in sun, shade and at night)
and a green `tests/soldier_hold`. A stage that does not look better in the GAME is not done.

### Stage 0. One base to work on (small)
- Merge face and hands into gfx/people. Conflicts today: `head.h`, `common.hlsli` (face), `skinned.hlsl` (hands).
  origin/main also changed the shaders (ray tracing), so take it in at the same time.
- Tell the clothes session: it edits `citizen.cpp` and `Soldier.*` right now.
- Clay view: `node tools/people_look/clay.js <out dir> man=<resident.mesh>` works on gfx/people. On face-branch
  meshes the lids, collar and shoulders come out with dark cracks, not yet explained: find out which side is wrong.
- **Done when** all four residents export from one branch and the picture has not changed.

### Stage 1. Shape (large, gives the most)
**State 2026-12-25: built on gfx/head.** `tools/people_look/fit_head.js` moves the CC0 MakeHuman head onto the portraits and writes
`forge/lib/portrait/makehuman/*.cage`; `base.inl` subdivides and paints it. Outline within about 1.6 mm down to the jaw (man 2.7 mm at
one place), face 57 to 60% of the sheet. The old head is still there: recipe parameter `tubehead=1`. Not met: skin under 60,000
triangles, and point 6 (sliders for the crowd). Chin, underside of the jaw and throat follow the profile plate within 4 mm (the woman's
chin sits 6 to 8 mm lower than there, where her front plate has it). `proof/head/game_before_after.png`: joined build above, this head below, in the game.
Seen and left: grey light on the throat in shadow (stage 3), seven folded triangles on the man's head when it is worn by an eight-year-old. The rest of the body: `FIGURE.md`.

1. Base head with loops round eyes, mouth, nostrils and ears; mouth bag and lid insides included.
2. Fit: 60 to 80 landmarks on the front and side portraits, smooth deformation between them, then a check of
   the outline against both portraits.
3. Triangles where they matter: about 0.6 mm at lids and lips, 3 mm on the scalp. Total under 60,000 for skin.
4. Neck with its two muscles, throat and collar bones, one surface down into the collar.
5. New unwrap: face at least 45% of the sheet, scalp under hair at most 5%.
6. Four different skulls, plus 10 to 15 sliders (jaw, nose, cheekbones, brow) for the crowd.
- **Closes** G1 to G9, M1 to M3 in shape, T3.
- **Done when** the clay head reads as a particular person without any texture, the outline is within 1.5 mm of
  the portraits, and there are no slits.

### Stage 2. Maps (medium)
1. Take the light out of the portraits: divide out broad shading, leave pigment.
2. Relief from the portraits: pores, lines, lip creases, at two scales; plus one tiling pore map up close.
3. Roughness by zone: forehead and nose shinier, cheeks duller, lips moist, beard rough.
4. Thickness map baked from the mesh (ears, nostrils, lips, lids).
5. Blood map: where a face reddens (cheeks, nose, ears), used by effort, cold and pain.
6. One blend between front and side photo, along a line hidden by hair and beard; skin on the closed lid.
7. BC7 for colour, BC5 for normals: about a quarter to a third of today's memory.
- **Closes** M1, M4, T1, T2, T4 to T6.
- **Done when** under a side light the pores and lines cast shade, and no seam shows at 0.5 m.

### Stage 3. Skin shader (medium; steps 1 to 3 can start before stage 1)
1. Curvature baked per vertex from the smooth shape; table range raised to about 150 per metre, uneven steps.
2. Two normals: blurred for the light under the skin (red more than blue), sharp for the shine.
3. Two highlight lobes with one energy budget; pores widen the lobe with distance.
4. Light through ears and nostrils from the thickness map, with the sun's shadow taken into account.
5. Remove the added terms (`oil`, `fill`, `rim`, `blood`, the extra sky) one by one where the new ones cover them.
6. Try screen-space scattering last, only for the player up close, and only if 1 to 4 still look dry.
- **Closes** S1 to S5.
- **Done when** a white sphere test keeps its energy, and at noon, in shade and under a lamp the face is neither
  waxy nor brighter than the street.

### Stage 4. Eyes, mouth, brows, beard (medium)
1. Lid with thickness, a wet line, the pink corner; lashes thinner, in clumps.
2. A soft shadow of lid and lashes on the eyeball that moves with the lid.
3. Mouth: dark red falling to black instead of plain black, closed corners, gums, wet teeth.
4. Expressions as shape offsets on the new mesh: cheeks rise in a smile, the fold from nose to mouth deepens.
5. Brows and beard as short cards over the paint, player only.
- **Closes** M2, M3, S6.

### Stage 5. Hair (medium)
Finer and more varied cards, softer ends, a broken hairline with short hairs, a real step from top to fade, at
most 60,000 triangles per head. **Closes** H1 to H3.

### Stage 6. Crowd and cost (small)
Faces by slider for passers-by, smooth change between levels, a measured frame.
**Done when** people cost no more than today: 3.75 ms a frame at 1440x810 on the RTX 5070, measured the way
PEOPLE.md says.

## 5. Order and what can run side by side

0, then 1. Beside 1: stage 3 steps 1 to 3 (shader files only) and stage 5 (hair files only). Then 2, the rest of 3, 4, 6.
If only one thing gets done, it is stage 1: better maps and light on today's mask will show the mask more clearly.

## 6. Risks

- Likeness can drop while the mesh changes. Keep the old head behind a flag until stage 2 is done.
- New exports are about 200 MB in git. Commit them once, at the end of stage 2 and of stage 5.
- `BodyFit` reshapes the head for age in the old millimetres: check ages 8, 35 and 75 after stage 1.
