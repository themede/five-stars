# Skin maps of the new people

Session anat-textures, 25 December 2026. Step 1 of PLAN.md section 11: variants for the user to choose from.
Files: `forge/lib/anatomy/maps.h`, `maps_skin.inl` (the layers), `maps_scan.inl`, `maps_photo.inl`; the viewer
`tools/anatomy/skin_look.cpp`, `skin_look_hair.h`, `skin_look_sheet.ps1`. Proof: `docs/anatomy/proof/maps/`.

## The four ways

| | Colour | Relief |
| --- | --- | --- |
| **A** `ours` | two pigments (melanin, blood) by region, mottling, freckles, moles, red threads, beard roots | pores, net of fine lines, folds of forehead, eye corner, lid, neck and lips |
| **B** `scan` | A with few freckles, times the variation of `human_skin_5` | the scan instead of our net; our pores and folds stay |
| **C** `photo` | regions of A; spots, mottling and tint of our cleaned portrait | A |
| **D** `mix` | C with less tint, plus our freckles | A + scan (weaker) + hollows where the picture has dark dots |

All four take the same lips, eyes, brows, lashes, stubble and hair in the pictures: only the skin differs.

* **Placement**: regions hang on the marks (`alare`, `cheilion`, `exocanthion`, `endocanthion`, `malar`, `tragion`, `jaw_angle`, ...)
  and on `Eye::zone`, `Eye::ap`, `Mouth::red`. Patterns are functions of the place in space. No unwrap, no fixed pixels.
* **Portrait** (`forge/lib/portrait/lead_*.png`, ours): inside hand drawn outlines of bare skin only. Broad light and dark is
  thrown away; kept are spots under about 5 mm and the ratio of the channels by place. Outside the outlines pieces of clean
  patches are scattered (three sides, triangles, turned at random), so there is no border at neck, scalp or temple.
  The marks of the portrait are typed by hand in `Photo::load`: a new portrait needs its own.
* **Scan**: 1K, its size in life is not written anywhere; 46 mm was chosen by eye.

## Commands

```
powershell -File C:\projects\person\tools\load\cap.ps1          first, always
forge\build.bat libs   then   tools\anatomy\skin_look.bat build
tools\anatomy\skin_look.bat out.png -way was|ours|scan|photo|mix [-f] [-dark] [-view front|quarter|eye|cheek] [-light side|soft] [-show colour|relief|shine]
powershell -File tools\anatomy\skin_look_sheet.ps1 -Who woman|man|tones      the three sheets of the proof
build\forge\forge.exe look anatomy_skin --nolod --set real=1 --set map=4      the game mesh in the engine (map 1..4 = A..D, dark=1)
```

`-fresh` after any change of shape: the head is kept in `build\forge\skin_look`. A new skin on a kept head takes 2 to 5 s.

## The light of the viewer

On the processor. Diffuse light is spread under the skin with the six bells of d'Eon and Luebke (GPU Gems 3, chapter 14; the
numbers from memory of that table, not reread), two GGX lobes of shine, shine and light held back in the pores, a little light through
the ear, down against the light. Separation of colour into melanin and blood follows the published idea (Donner and Jensen; read in
search summaries only); the factors in `pigment()` were chosen by eye, not fitted to spectra.

**The head in the sheets is not exactly the head of the branch.** The flesh is averaged over about 6 mm and the crease on
the middle line is rounded, so faults of shape are not taken for faults of the skin. `-asis` shows the shape as it is.

## In the engine

`docs/anatomy/proof/maps/engine_d.jpg`: plain skin and D under the present light, and D under the skin light of anat-living (d83f76b, tried
and put back, not in this branch). All by `forge look anatomy_skin --nolod --set real=1 --set female=1`, the last two with `--set map=4`.
The maps arrive: tone, freckles, relief, shine. The new light changes little in this one view; no other view was compared.
Not good yet: cheeks redder than in the viewer, an edge at the temple where hair will be, only the rim of the lips gets lip colour
(outline of the map and lips of the mesh disagree), and the tone breaks where the maps end (y = 1.50).
The mesh is broken at nose, lips and neck, so this picture does not judge the variants. `unwrap` FAILS there (12.16% blurry), with and without the maps.

## Found on the way

1. **The hard change of tone down the forehead and chin is shape, not texture.** The two mirrored halves meet at an angle at
   x = 0. Rounding `|x|` to `sqrt(x^2 + (3 mm)^2)` removes it. For anat-skull / anat-skin.
2. The dark patches on cheeks and jaw in the lead's pictures are partly shape too: muscle edges under the skin.
3. The eyeball is smaller than the opening: at the outer corner a gap shows. The viewer fills it with wet flesh; the mesh needs it.

## Passes

1. First light: overexposed, pink, no pores, brows too thin. 2. Pigments darker, eyes calmer, head smoothed. 3. Finer mottling, scan
stronger, photo speckle halved. 4. Relief too strong and dirty at face distance, dark skin orange: relief halved, melanin curve made
flatter. 5. Paler than the present texture at face distance: warmth, freckles, lips, brows. 6. The four looked alike: each pushed to its own side.

## Cost

Counted, not measured in the game: colour, relief and shine at 4096 x 2048 are about 32 MB per person's head on the card when compressed
(three maps of 8 bits a texel with mips), the same for A to D, because all are baked. B and D may add one shared tile for the finest lines, about 1.4 MB.
Frame time is the same for all four: the same number of maps is read. Baking: about 1 to 1.9 s for 1.6 million points on 11 threads.

## Left (step 2, after the user's choice)

* Bake on the unwrap of anat-skin; texel there is about .13 mm at 4096, so lines finer than that need the shared tile.
* The close crops of the sheets are computed at .05 mm a ray, finer than such a map: the game without the tile will be softer.
* Strands of brows, lashes and stubble exist only in the viewer. Lashes stand like a comb; brows are too even.
* Lips are the least finished part: too even in colour. Ears have no own relief. The body below the neck has no maps yet.
* Age changes the folds (`Who::age`), not yet looked at. Differences by seed: moles and mottling only.
