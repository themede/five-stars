# tex-core: tools and baking

Everything new lives in `forge/core/texops.h` (operations on a whole picture) and at the
end of `forge/core/noise.h` (flat noise, cells, spots). Above each operation there is a
three-line example. To see them all at once: `forge_test_texops.exe demo`, picture
`build/forge/look/texops/sheet.png`, the example code is in `forge/tests/texops_demo.h`.

## Round 1

Weak spots before the work: cracks come from thresholding noise and look like scraps;
wear and dirt do not know where an object's edge is and where its hollow is; the same
spot is visible in every repeat.

| What | Before | After |
| --- | --- | --- |
| Operations on a finished picture | none | `blur`, `blurAlong`, `warp`, `slopeBlur`, `curvature`, `drips`, `even`, `evenTone`, `setMean`, `norm` |
| Scattering | each material had its own | `spots` (even, without rows), `pack` (large and small without overlap), `scatter` (height decides who is on top) |
| Cracks and scratches | noise threshold | `cracks` grow, branch and taper; with a `weak` map they follow the masonry joints: 95% of the length is in joints against 27% without it |
| Cells | joint thickness depends on stretching | `tex::cells`: distance to the border in metres |
| Stretched noise | repeats inside the tile | `tex::fbm2`: its own period on each axis |
| Metalness map | none | `p.m`, the file `tile_Metallic.png` is written only if the material set it |
| Baking brick at 2048 | 1.67 s at full processor load | 0.50 s |

- The old functions did not change: 74 of 80 maps matched byte for byte, in six there is a
  difference of 1 in 255 at 0.0001% of points. Rebuilding the previous code gives as much.
- On a wall in the game +v points up, so water flows towards smaller v.
- Taken from the neighbours: cells with the border in metres and noise with two periods from
  tex-organic, laying stones by size and brightness levelling from tex-ground,
  its own length for each drip, round spots and average colour from tex-walls.

Discarded: speeding up `noiseTile` itself (three times faster, but the compiler rounds
differently and the maps stop matching; instead of it, the new `tex::fbm2`); cells
in metres instead of a grid (stretched cells got gaps).

## Round 2: baking

Weak spots: crevice occlusion used eight rays and produced stars around
round things; the normal map lost a third of the fine relief; smooth colour
transitions came out in steps; along the edge of a leaf and a stone ran a black-and-white
fringe (a request from tex-organic).

| What | Before | After |
| --- | --- | --- |
| Occlusion (`tex::occlusion`) | 8 rays, spokes visible | 16 directions, rings smoothed; spokes 0.004 around a ring |
| Ripple 4 points long: how much of the slope remains | 0.64 (by the old method's formula) | 0.86 |
| Smooth colour transition, error after 8×8 averaging | up to 0.5 of 255 (rounding) | 0.09 of 255 |
| Leaf edge in normals | a two-point fringe | no fringe, a bevel two points and wider remains |
| Relief check on `foliage` | fails | passes (together with the tex-organic fix) |

- I looked at `foliage`, `brick`, `rollgate`, `corrugated`, `setts`. In the game's lighting
  the mean difference on the setts is 0.4–1.0 of 255: a quiet gain, and nothing got worse.
- A flat surface of one colour stays flat: the dithering before rounding is turned
  off there. This fixes three `forge_test_tilecheck` checks that
  tex-walls wrote about.
- The baked soldier matched the previous one: 10 maps of 10 and the mesh.

Discarded: simply taking the smaller of the two slopes at a drop (points remained
along a slanted edge); smoothing everything steeper than 52° (the grooves of `rollgate` vanished).
Now the difference is in width: a drop takes one point, a bevel more.

## Round 3: layers, water, threads

| What | Before | After |
| --- | --- | --- |
| Pour sand into the joints | own thresholds in every material | `fill(h, level, softness)` |
| Put one finished material onto another | none | `over`: the relief of both decides the edge |
| Threads, grass blades, leaves thinner than a point | staircase along the edge | `finer` draws k times finer; the lost relief goes into roughness, 0.30 → 0.396 against 0.396 by the formula |
| Rain-washed earth | none | `erode`: gullies, deposits in hollows, scree; mass is preserved, 1024 in 0.8 s |

Discarded: erosion by a film of water over a grid (it produced crumbs instead of gullies);
instead, separate drops with a soft brush. The first version with drops took 6 s,
because the grid was twice as fine as needed.

## Round 4: fewer visible repeats, height map

`calm(s)` looks for whatever has no counterpart in the tile and pulls it towards the most
similar place. The repeat score is from `textures --check` (the eye notices from 1.15, the check
fails from 1.85). I did not change the neighbours' files, only tried:

| Material | Seed 1 | Seed 2 | Seed 7 |
| --- | --- | --- | --- |
| `painted_planks` | 1.71 → 1.29 | 1.79 → 1.29 | 1.59 → 1.08 |
| `oak` | 1.73 → 1.42 | 1.56 → 1.29 | 1.75 → 1.40 |
| `iron` | 1.39 → 0.89 | 1.36 → 1.00 | 1.30 → 0.98 |
| `corrugated` | 1.68 → 1.24 | not measured | not measured |
| `glazedtile` | 1.62 → 1.36 | not measured | not measured |

- `TileRecipe::depth`: optionally `tile_Height.png` is written alongside. The test runs
  the folder through the game's `findSurfaceMaps`: it finds the same maps as without it.
- `forge textures --check` on all materials: there were 6 failures, 2 remain
  (the trench in `asphalt_patched`, which was expected, and the joint in the new `plywood`). The
  neighbours removed the repeats themselves; only the normals at drops are mine here.

Discarded: the first `calm` damped strong contrast. It did not help the planks and oak
at all: there the spot is no more contrasting than the others, there is simply only one like it.

## Requests

- **tex-walls**: `tex::calm(s);` as the last line before `finish()` in
  `corrugated`, `glazedtile`, `iron`. tex-organic already has it.
- **tex-ground**: `sidewalk` has a single crossing of joints in the whole tile,
  hence the repeat score of 1.75. A second crossing will help, `calm` is powerless here.
- **tex-organic**, closed: the joint in `plywood` is fixed.

## Round 5: from the neighbours' feedback

| What | Before | After |
| --- | --- | --- |
| Tones of bricks and slabs | by lot, dark ones gather in clumps | `deal` hands them out evenly: blotches 0.088 → 0.006 |
| A slab or sheet with a sheer edge | lies flat in the picture | `settle`: a slope at the foot, shadow by the true depth |
| Occlusion at 2048, processor time | 2.5 s | 0.6 s, the same picture (difference 0.000003) |

- `settle` grew out of `gentle`, and `deal` out of `balance` in tex-organic: their method,
  but now for any pieces, not only for planks.
- tex-ground has its own `deal` in `ground_tools.h`; I compared both on one masonry layout,
  five seeds. Blotches 0.1 of a tile wide: by lot 0.046, tex-ground's 0.0034 with the
  best wave for this layout, the common one 0.0029, and it needs no wave picked for it.
  Reworking materials for this is not worth it, the difference is small.
- Metal reaches the maps: `manhole`, `iron` and `brushedsteel` write
  `tile_Metallic.png`, `brick` has no such file.
- Sheet with all the operations: `docs/forge/proof/tex_core.png`.

Discarded: the promise that a slope is nowhere steeper than the one set. Right at the edge it
is steeper (1.87 instead of 1), because smoothing removes the stripes from the teeth of the edge.

Result over all 44 materials on seeds 1, 2 and 3 (132 checks): 4 failures, all for
repeat. `asphalt_patched` on three seeds (the trench) and `sidewalk` on seed 3
(2.05, the crossing of joints). All fit within 3 s of time. Tests: `core` 83,
`texops` 59, `tile` and `tilecheck` without failures; the soldier matched the previous one.

What was not done:

- `calm` already works in wood, bark and leaves (tex-organic), but no material calls `deal`,
  `cracks`, `drips` or `erode` yet: by then the neighbours
  had their own tools, and they kept them;
- the game does not read the height map yet;
- `glazedtile`, `rollgate`, `foliage` and `ivy` shine more from afar than they
  should. The cure is in the game: when downscaling maps, roughness must be raised where
  relief has disappeared. These are not my files.
