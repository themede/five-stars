# tex-view: viewing, comparison, knobs, checks

The commands are described in `forge/AGENT.md`, section "Textures".

## Round 1: see and compare

Before: one picture `sheet.png` for all cases, one material at a time, nothing to compare
with the previous version.

After:

- several names at once (`brick,oak`) and families (`walls`, `ground`, `organic`);
- each material has its own folder: a sheet of nine pictures, a piece at actual
  size (1024 points), a 4×4 repeat (1536 points);
- before / after / difference against the previous bake, against a pinned one (`--pin`) or against the one
  in the game (`--base game`; from a worktree the maps are read from the main folder);
- bakes of two different seeds are not mixed up, a repeated run without changes does not
  erase the previous version.

Checked: oak matched the game's maps point for point (0 of 255). Brick at 1024
against 2048: 13 % of the tile's points shifted by more than 8, in the 4×4 repeat none.
A run of two materials with pictures takes 7.7 s with a busy processor.

Noticed: the baking time of one brick on a shared machine wanders from 0.95 to 4.75 s,
so the 3 s limit has to be measured in processor time, not by the clock.

## Round 2: honest light

Before: the `lit` picture knows only colour and slope. Gloss, metal, a wet
surface and the view from afar cannot be judged from it.

After: `--light` draws the maps with the game's renderer itself. A wall, ground, a sphere and a column,
eight shots: day, the wall close up, the ground against the sun, night under a lamp, the wall from
15 m, a wet day, the ground underfoot, a wet night. There is before / after / difference for
the first four. Without names it produces a common sheet of all materials, `light.png` and
`far.png`. Fabric, leather and hair are shown on a scene four times smaller.

Exposure is pinned: with automatic exposure asphalt and plaster come out equally
grey. On the wall there are three cards, 4, 18 and 80 % reflectance.

Time: eight shots of one material 0.2–2 s, all twenty with baking 14 s.

What is visible at once and was not visible before:

- asphalt: the cracks shine against the sun brighter than the roadway itself, the roughness in
  them is lower than around;
- from 15 m the repeat leaps out in limestone, asphalt, earth, setts,
  lawn and foliage, more weakly in plaster and brick;
- iron looks like a painted wall with rusty speckles, there is no metal in the maps;
- leather, denim and hair are almost single-coloured from a metre away, their relief lives only close up.

Found along the way:

- the game's shader multiplies the unwrap by the length of the packed tangent, and that equals
  one to within half a percent. At a height of 4 m the brick courses on a round
  column bent by 2 cm. In the scene this is fixed, in the game it remains;
- puddles on wet ground in the game are regular 0.6 m squares (`puddleMask` in
  `shaders/common.hlsli`).

## Round 3: checks by numbers

Before: "the repeat is visible", "too dark" was decided by eye, anew every time.

After: `forge/core/tilecheck.*`, ten rows per material: seam, repeat, colour,
roughness, clipped maps, relief, detail, view from afar, colour shift
against the game, time. Each says ok, warn or FAIL and shows a number. They are printed
by any run by name, and `--check` gives only the table (exit code 2 if
something failed). `--check --maps game` judges the maps lying in the game now.
The last row of `sheet.png` shows where the number comes from: frames around spots without a
twin, the blurred spots alone and the height reconstructed from the normal map.

Verification on what is known to the eye (the game's maps before the sessions' work):

| Repeat | Number | By eye in 4×4 |
| --- | --- | --- |
| setts 3.61, pavement 3.35, limestone 2.91, earth 2.76, iron 2.63, foliage 2.50, asphalt 1.99 | FAIL | leaps out |
| brick 1.77, plaster 1.75, lawn 1.69, hair 1.69, leather of goods 1.19 | warn | visible if you look |
| oak 1.08, bark 1.07, wool 0.81, skin 0.72, denim 0.55 | ok | even |

After the neighbours' work: asphalt 1.99 → 0.26, earth 2.76 → 0.65, lawn 1.69 → 0.50,
plaster 1.75 → 0.91, setts 3.61 → 1.25, leather of goods 1.19 → 0.62.

Tests: `forge_test_tilecheck`, 63 lines, for each check a spoiled and a
good texture, 7 s.

What had to be fixed along the way:

- a height step at the tile edge looks in the normal map like a stripe two points wide,
  not like a jump. The first version let it through, now there is a separate test;
- concrete got a FAIL for a seam in roughness, but there it is an honest joint of formwork sheets,
  and there is the same one in the middle. Now one twin inside is enough;
- the shop front got a FAIL for the joint of two frames. A window, a shop front, a door and a hatch are one
  picture on one object, their seam and repeat are not judged;
- time is measured by the processor: on a busy machine the clock lies by a factor of five.

34 materials are checked in 27 s on a free machine.

## Round 4: knobs, variants, live window

Before: to compare a 4 mm and a 12 mm joint, you had to edit a number in the code, build and
remember the picture.

After:

- **knobs**. A material asks for a number through `param()`, and it can be set from outside:
  `--set joint=.01`. How to declare one is shown by the sample material `sample`
  (`forge/cli/tex_sample.h`), it does not go into the game. A typo in a knob name is an
  error, the list of correct names comes back in reply. The material name before a knob
  (`oak.tones`, that is how `tex-organic` did it) may be left out of the command;
- **variants**. `--vary joint=.004..0.012 x5` puts five steps on one sheet, two
  knobs give columns and rows, `--seeds 6` gives six seeds. Under the sheet are the check
  numbers for each variant. With `--at` a point-for-point crop is visible;
- **window** `--watch`. The material stands in the game's lighting and is rebuilt as soon as
  the file is saved. Only the materials are built, without the rest of the tool. With the mouse
  you can look around, `L` turns on night with a street lamp, `W` wets it, `Space` shows
  "before". If the code does not build, the last good picture stays, the error
  is written over it;
- walls are shown the way the game hangs them: the bottom of the map at the ground, u goes left.
  Before, the drips on my sheets flowed upwards;
- metal: the map is stored, drawn and checked, a new row `metal`.

| From saving to the picture in the window | |
| --- | --- |
| processor 100 % busy with neighbours, seven edits of `sample` | from 7.6 to 17.1 s, average by count 11.1 s |
| a freer machine, `oak` | 5.5 and 6.8 s, of which the build is about 4 s |
| the same edit through `build.bat cli` | 12 s build and then a run |

Checked in practice: a colour edit, an error in the code, the revert, "before", night, the light
sheet from the window, looking around with the mouse, the wheel, exit. Keys and mouse were sent to the window by
a program, nobody tried it by hand. A screenshot of the window: `docs/forge/proof/tex_view.png`
(oak with the knob `tones=3`, the check complains about the repeat, and it is visible).

## Round 5: numbers against the eye

First 40 materials were marked by eye from 4×4 sheets: even (0), visible if you
look (0.5–1), leaps out (1.5–2). One pair of eyes did the marking,
mine, and by then I had already seen some of the old numbers. Then a comparison with the
`repeat` row.

| | before | after |
| --- | --- | --- |
| agreement of ordering with the eye (1 = full) | 0.69 | 0.77 |
| the number disputes the eye | 6 of 40 | 2 of 40: setts 1.09, plywood 0.87 |
| pavement (even by eye) | 1.75, almost FAIL (after the first fix 1.31) | 0.76 |
| bark (loops leap out) | 1.55 | 2.15 FAIL |
| ivy (a rusty leaf and a dark hole) | 1.40 | 2.10 FAIL; after the `tex-core` fix 1.82 |

Why the number was wrong and what was done:

- the piece used to search for lonely spots was 1/20 of the tile: the check caught dots of rust
  that nobody sees, and let through a loop in the bark. Now 1/10;
- a three-slab tile did not fall on the grid, and an even pavement seemed uneven (found by
  `tex-ground`). Now there are two grids, the calmer one counts. What a tile
  repeats within itself no longer counts as blotches;
- `asphalt_patched` is laid as a strip along the street: the trench itself does not count, the cracks
  next to it do (2.75 → 1.2);
- `metal` no longer complains about a couple of dirty rivets.

Verification on what took no part in the fitting, 17 of the game's maps before the sessions' work:
setts 3.7, pavement 3.2, limestone 3.0, asphalt, iron, foliage, earth
2.5–2.6 (all of this leaps out), oak, bark, wool, skin, denim 0.55–1.05
(even). Between them brick 1.95, lawn 1.8, plaster 1.6, leather of goods 1.3,
hair 1.2: visible if you look. The order is the same as in the round 3 table, only
brick is now slightly past the FAIL line.

What the number does not catch: the eye sees the cracks at the patch at once, but the check gives them
only warn. It is also sometimes stricter than the eye: `glazedtile` on seed 3 got 1.89 FAIL for one
bluish tile that is barely visible on the sheet.

The `mips` row ("will shine from afar") was checked against `far.png`: for the glaze, roller shutters
and ivy the floor in the distance really does shine blue, for limestone and concrete it does not.

Total: `forge textures --check --seeds 3`, 24 December, 44 materials with three seeds each,
all the neighbours' branches merged. Of 132 variants 6 failed, 48 ask to be looked at,
78 are clean. Before the neighbours' fixes the same check (the previous setting, one seed)
gave 11 failures on 34 materials.

## Requests

Repeat numbers by seeds 1 / 2 / 3, FAIL from 1.85. Where exactly is shown by the frames in
the last row of `sheet.png`.

- **tex-organic**: `bark` 2.11 / 1.95 / 2.28, FAIL on all three: the large loops
  of cracks are recognisable in every tile. On the borderline, `ivy` 1.82 and `foliage` 1.68 (dark
  clusters).
- **tex-walls**: seed 3 is failed by `brickpaint` 2.11 and `glazedtile` 1.89, seeds
  1 and 2 pass. `rollgate`: edges steeper than 65°. `corrugated`: a quarter of the map is neither
  metal nor non-metal. `storefront`: the frame is marked as metal, but is darker than any
  metal.
- **tex-ground**: `asphalt_patched` 1.21 / 1.27 / 2.08, on seed 3 the cracks are
  more noticeable. The requests about a grid for three slabs and about the strip are done.
- **All owners**: so far only `tex-organic` has knobs. Two or three per material
  (joint width, tone spread, wear) are enough to turn them with `--vary`.
- **The game's renderer, whose owner is not here**: `glazedtile`, `rollgate`, `foliage` and
  `ivy` shine more in the distance than they should. The downscaled copies of the maps lose relief,
  and roughness is not raised to make up for it (`tex-core` writes about the same).
