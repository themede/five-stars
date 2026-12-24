# tex-organic: wood, bark, foliage, leather, fabrics, hair

The numbers are printed by a private viewer: the mean colour of the map, the brightness spread (sd) and
the stripes: how far the mean brightness of one sixteenth of the tile departs from the overall one,
separately by rows and by columns.

## Round 1: wood, bark, hair

The weakest: oak looks like ripples, all planks have the same wave; the bark is assembled from
short dashes in even rows; the hair has a dark stripe across every repeat.

| Material | Before | After |
| --- | --- | --- |
| `oak` | one function for the whole tile, 512 points | 20 planks, each cut from its own trunk: rings, pores, rays, knots, end cracks, staggered butt joints; 2048 points. Mean colour .501 .442 .383, now .516 .451 .387 |
| `bark` | the same function stood upright, 512 | forking furrows between long plates, layered flaking, lichen; 1024. Mean .502 .443 .384, now .498 .440 .380 |
| `hair` | noise, row stripe .018 | 31 locks, hairs run through the whole tile and converge where a lock narrows, 70 separate stray hairs; row stripe .002 |

New tools in `organic_tools.h`: noise with its own period on each axis,
cells with the distance to every border in metres, drawing thin lines over a
finished relief, baking finer than the map with subsequent downsampling.

What did not work the first time: height was taken from the nearest cell border, and at
the forks of the furrows a dotted step appeared. Now the lowest of all
borders is taken, there is no step. The planks at first had a tone spread of ±12 %, in a 4×4 repeat
it read as stripes; ±7.5 % was kept.

Seeds 1, 2, 3 reviewed, `forge_test_tile` passes.

## Round 2: foliage, shoe leather, human skin, plane bark

The weakest: all leaves are the same shape; the shoe leather has the same pattern of
"dry mud"; human skin is almost flat. For the first time I looked in the game's lighting
(`--light` from `tex-view`): contrast there is higher than on a flat sheet.

| Material | Before | After |
| --- | --- | --- |
| `foliage` | 576 identical leaves | 760 twigs, about 6000 leaves from old and dark in the depth to young in front; veins, curl, undersides, a rare yellow leaf; 1024 points. Mean .491 .537 .435, now .492 .534 .414 |
| `leather` | veins along noise zeros | grain of two sizes, tight and loose in places, pores, creases in one direction, worn tops, scratches. Mean .466 .451 .437, now .477 .462 .448 |
| `skin` | a coarse mesh and sparse dots | furrows of two orders, pores with a rim, soft blood patches under the skin, no coloured streaks |
| `plane_bark` | did not exist | plane-tree bark: 330 scales fall off in turn, each wound has its own age and colour |

What did not work the first time: random places for the twigs gave bald patches that are visible at once
in the repeat; now the places are taken from an even sequence. The old edges of the scales
showed through fresh wounds; now a wound lays one smooth layer. Cream
with dark brown looked like camouflage in the game's lighting, the contrast is halved.

Taken from the neighbours: laying objects, random numbers and levelling large blotches
from `ground_tools.h`, viewing in the game's lighting, the fast baking of `tex-core`.

## Round 3: clothing and the city's planks

The weakest: in wool and jeans the loops and threads were even, as on a diagram, without
twist, nap or wear; there were only three kinds of clothing; there was only one wood, while the city has grey, painted and varnished planks.

Fabrics are built thread by thread: each thread goes over and under its neighbour, it has its own
thickness, its own dye and its own stray fibres. Knitwear is built from loops.

| Material | Before | After |
| --- | --- | --- |
| `wool` | even loops of the common generator | two knitted loops per row, thread twist, nap. Mean .663 .656 .645, now .682 .674 .661 |
| `denim` | even twill of the common generator | three-by-one twill, blue warp and white weft, wear along the thread. Mean .588, now .576 |
| `jersey`, `canvas`, `tweed`, `corduroy`, `suede` | did not exist | T-shirt, canvas, herringbone tweed, corduroy, suede; all neutral for tinting |
| `grey_planks` | did not exist | boardwalk decking: bleached by the sun, soft layers washed out by rain, black streaks from the nails |
| `painted_planks` | did not exist | old paint: cracks along the grain, lifts at the ends, knots and nails, the previous coat underneath |
| `walnut` | did not exist | dark varnished planks: a bar counter, a door |

What did not work the first time: the suede looked like camouflage and was rewritten; the wear
of the jeans gave a brick pattern; the loop in the knitwear could not be read.

The game's lighting showed what remained for round 4: from afar the repeat is visible at once on
the painted and grey planks, on the oak and on the plane bark. The new
`textures --check` check counts it the same way: of 17 materials four fail on
repeat, the foliage fails on relief steepness.

## Round 4: the view from afar

The weakest: of 17 materials four failed the repeat check, the foliage
failed on relief, and the planks, bark and leaves wore a black fringe.

- **Planks are laid as on a building site.** Butt joints and nails lie on joists every
  40 cm, adjacent rows are not cut on the same joist. Tone, warmth and wear are handed out
  to the planks so that dark ones do not gather together (the idea is taken from `deal` in
  `tex-ground`, but for a long plank its whole area counts, not the middle).
- **A drop became a slope** (`gentle`, `settle` in `organic_tools.h`): whatever
  protrudes keeps its shape, a slope piles up at the foot. Shadow is computed from the
  true depth. There is no more black fringe on the leaves, bark and planks. This closes the request
  to `tex-core` about drops.
- `painted_planks` and `grey_planks`: tile 1.6 m → 2.4 m. The paint comes off at the ends,
  nails and cracks, not as one big patch.
- `plane_bark`: 1.2 m → 1.6 m and 2048 points, 520 scales, broken edges.
- `bark`: small cracks branch off a furrow and fade to nothing instead of crawling over
  the plate as lines of one thickness.
- `denim`: the white weft is sunk under the warp, diagonal ribs are visible. Wide stripes
  are removed from all fabrics: a thread differs from its neighbours, not group from group.
- `oak`: the ends are pushed tight together, the knots are smaller and more even.

Repeat score from `textures --check`, seed 1 (up to 1.15 the eye does not notice, from 1.85
the check fails):

| Material | Before | After |
| --- | --- | --- |
| `oak` | 2.77 fails | 1.71 |
| `painted_planks` | 2.86 fails | 1.70 |
| `grey_planks` | 2.43 fails | 1.07 |
| `plane_bark` | 2.42 fails | 1.45 |
| `walnut` | 1.74 | 1.37 |
| `hair` | 1.23 | 1.01 |
| `foliage` | relief fails | passes, repeat 1.14 |
| `bark` | 1.43 | 1.62: got worse, the small cracks stopped breaking up the large pattern |

On seeds 2 and 3 none of the 17 materials fails the check either. I looked at all the
pictures on the first seed, seeds 2 and 3 only by numbers.

What did not work the first time: with two planks in a row the decking looked like
brickwork; small scales turned the plane tree into crushed stone; a butt joint right at the tile edge
gave a visible seam, the joists are shifted by half a step.

## Round 5: ivy, plywood, knobs

The weakest: the greenery in the city was of one kind, the building site had no material of its
own, every material existed in one variant.

- **`ivy`**, ivy on a house wall: 1150 five-lobed leaves, each hanging
  tip down over the stalk of the one below, like roof tiles; stems behind; a few leaves
  have begun to redden and never stand next to each other.
- **`plywood`**, 1.22 × 2.44 m sheets for the building-site fence and boarded-up windows. The veneer
  is rotary-cut: the knife follows the annual rings, hence whorls and islands rather than straight
  stripes. There are knots, boat-shaped patches, screws every foot, greyed edges.
- **Knobs** through `param` from `tex-core`: one material gives different ones.
  Plank materials: `oak.rows`, `oak.tones`, `oak.knots` and likewise for `grey_planks`,
  `painted_planks`, `walnut`. Also `painted_planks.bare` (how much paint has come off),
  `foliage.leaf`, `foliage.slim`, `ivy.leaves`, `ivy.red`, `denim.worn`. Example:
  `forge textures painted_planks --vary painted_planks.bare=0..1 x5`.
- Occlusion is computed by the common `tex::occlusion` from `tex-core` from the true depth,
  it is smoother than before. The slopes under the leaves are smoothed: the teeth of the edge trailed as stripes.
- `denim`: on the "before / after" sheet the previous twill read better than the new one. There are now
  23 by 16 threads per centimetre, as in the real thing, the rib is thin, steep and crisp.
- `walnut`: gloss without blotches. `hair`: brightness returned to the previous. The rows of `oak` and
  `grey_planks` are calmer, there are almost no stripes from afar.

- `tex::calm` taken from `tex-core`: it finds a spot that has no counterpart in the tile
  and mutes it. Enabled for planks, bark, foliage, ivy and plywood. Mean colour and
  relief did not change.

| repeat, seed 1 (less is better, fail from 1.85) | before `calm` | after |
|---|---|---|
| `oak` | 1.62 | 1.32 |
| `painted_planks` | 1.56 | 1.26 |
| `ivy` | 1.53 | 1.32 |
| `walnut` | 1.36 | 1.22 |
| `foliage` | 1.18 | 1.10 |
| `grey_planks` | 0.96 | 0.84 |
| `plywood` | 0.90 | 0.82 |
| `bark` | 1.57 | 1.53 |
| `plane_bark` | 1.40 | 1.39 |

Both columns were taken with the same yardstick. Later `tex-view` refined it: by the new one
`painted_planks` is 1.17, `ivy` 1.26, the others are the same.

A check of all 19 materials on seeds 1, 2 and 3 by the new yardstick: not one failure. Tests `core`,
`texops`, `tile`, `tilecheck` passed.

What did not work the first time: the horizontal joint of the plywood fell on the tile edge, the check
found a seam; the sheet is shifted inside the tile. On the ivy the red leaves gathered in little heaps.

Honestly about the weak points:

- `bark` has the most noticeable repeat (1.5 on all seeds): the furrows themselves give it away, and
  `calm` does not touch relief; `oak`, `ivy`, `plane_bark` stay at 1.2–1.4;
- `foliage` and `ivy` shine a little more from afar than they should;
- I did not look at the new materials in the game itself: they are baked only for viewing, nothing
  is written to `assets/materials`.

## Requests

- `tex-core`, closed: I smooth drops on my side, `gentle` and `settle` in
  `organic_tools.h`. If useful to everyone, they can be moved to `texops`.
- `tex-ground`, closed: the variable `far` is fixed.
