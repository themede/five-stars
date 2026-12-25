# surfaceNets: thin parts, holes, and what is still flipped

25 December 2026. Code: `forge/core/field.cpp`. Tests: `field` in `forge/tests/core.cpp` (both new ones fail on the old code).

## What changed

1. **A vertex per group of inside corners.** A cell had one vertex even if the surface passed it twice, so edges there got four
   triangles. Now each group of inside corners joined by the cell's edges has its own, and a quad takes the vertex of the group
   its own inside corner is in. A cell with one group gets the same vertex as before.
2. **The first layer of the grid.** Grid edges leaving the low side of the box (x, y or z) got no quad, so a part that came
   within one step `h` of that side had a hole, even with its box right. This only adds quads.

## The `mesh` line, before and after

| `anatomy` | flipped | open edges | holes | edges of 3+ |
| --- | --- | --- | --- | --- |
| `anat/base`, bones | 0 → 0 | 0 → 0 | 0 → 0 | 0 → 0 |
| `anat/base`, with muscles | 8 → 0 | 0 → 0 | 0 → 0 | 2 → 0 |
| arm, man, bones | 112 → 6 | 0 → 0 | 0 → 0 | 30 → 0 |
| arm, man, with muscles | 1314 → 972 | 78 → 6 | 16 → 2 | 212 → 8 |
| arm, woman, bones | 60 → 0 | 0 → 0 | 0 → 0 | 16 → 0 |
| arm, woman, with muscles | 868 → 570 | 144 → 8 | 21 → 2 | 170 → 2 |

The arm is e6bd688 in a scratch copy (`region=3`, `layer=0` or `1`, `-nolod`); its tree differs from `anat/base` in
`src/anim/BodyShape.h` and the recipe, not in the core. One arm of the man, 110 parts: 50 had a fault, now 18.

## Why the arm had holes

Not decimation: the open edges are in the mesh before it. Of the man's 78, for both arms:

* 12: the deltoid ends 1.8 mm above the bottom of its box, on a 2.5 mm grid. Point 2 above, fixed.
* 66 were not holes. `checkMesh` leaves out triangles lower than 1 micrometre but still counts their neighbours' edges, which
  then look open. 60 went with the shared vertices. The 6 left are one such triangle in each `brachioradialis_tendon`.
  The check was not changed.

## What is still flipped, and why

* **All of the flipped edges left in the arm are single triangles turned over by `orient()`**, which turns a triangle when it
  disagrees with the field's normals. Without that call the same mesh has 0. They are folds: on thin rims neighbouring vertices
  land past each other. `supraspinatus` has 180 of the 486 of one arm.
* A finer grid does not help: half the step gives 849 instead of 486.
* Taking `orient()` out is not enough: `finalizePiece` turns the same triangles again. It would also change cells with one group.
  The cure is a thicker rim, or a decision about both functions.
* **Edges of 3+ triangles** (8 in the man): two inside corners across a cell's face, joined in both cells. One vertex for each
  group cannot part them; one for each sheet of surface could. Counted: 4 such faces, 4 such edges in one arm.

## Other recipes

Every recipe was run with the old and the new code, default knobs.

| Recipe | Result |
| --- | --- |
| `soldier`, `citizen`, `civilian`, `portrait`, `park_bench`, `plane_tree`, `sedan` | meshes the same byte for byte |
| `human` | 88559 → 88509 triangles; flipped 1289 → 1221, edges of 3+ 101 → 10. At most 0.19% of the pixels of a picture change (the ear). Two specks of 12 triangles, 0.2 mm, used to hang on the head by a shared vertex; now they are parts of their own and the check calls them inside out |
| `wardrobe`, man | level 0 of 126 garments of 141 keeps its shape. Gloves, `beret`, `hard_hat`, `cowboy_boots`, `oxfords`: 99% of the vertices within 0.4 mm. Simulated cloth settles into slightly other folds: worst `jumper_merino`, 99% within 4 mm, most 9 mm |

`sedan` and `tools/city_cars` have their own copy of `surfaceNets` (`forge/lib/car/geo.h`), not changed. The woman's wardrobe
was not run, and the garments were compared by numbers, not by eye.

**Rebuild the wardrobe whole.** `cells.bin` goes from 3420 to 3439 cells, because cells are picked by the number of the vertex.
A garment made now does not fit the old `cells.bin`: the game refuses it ("was made for another body"). The files in `assets`
were not rebuilt and still fit each other.

## Rebuilding after a change in forge/lib/anatomy

`forge look`, `check`, `diff`, `vary` and `watch` now compile the recipe again when an `.h` or `.inl` in `forge/lib/anatomy`
is newer. Checked by touching `landmarks.inl` and `arm.h`. Still missed: the headers in the other folders of `forge/lib`
(`car`, `human`, `people`, `portrait`, `materials`), those beside a recipe, and those in `src`.
