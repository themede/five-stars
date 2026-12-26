# The forge, for an agent

How to make a thing for the game with the forge and know it is right without a
person looking. The plan is `docs/forge/PLAN.md`, what is done is
`docs/forge/STATUS.md`, the core is described in `docs/README.md` (section
"The Forge"). This page is the working loop.

## Once

```
forge\build.bat                  libraries, forge.exe, every recipe
forge\build.bat tests            and build\forge\forge_test_core.exe (run it: every check must say ok)
```

`build\forge\forge.exe` compiles recipes itself after that (it reads the Visual
Studio environment once into `build\forge\vcenv.txt` and rebuilds the core
libraries when a file in `forge\core` or `forge\lib\parts` is newer, and the
recipe also when one in `forge\lib\anatomy` is).

## The loop

```
forge new  hydrant --from park_bench     copy a recipe (same folder, names replaced)
forge look hydrant                       build, run, render: sheet.png + numbers.txt
forge watch hydrant --grab               window that redoes everything on each save
forge diff hydrant                       look again and compare with the last look
forge vary hydrant height=0.6..1.0 x5    five values of a knob side by side
forge check                              every recipe's checks, one line each
```

Everything a command writes goes to `build\forge\look\<recipe>\`:

| File | What |
| --- | --- |
| `sheet.png` | all shots, the wire, unwrap and maps tiles, the numbers and every check line (red FAIL, yellow warn, green ok, grey n/a) |
| `numbers.txt` | the same numbers and check lines as text, plus the knobs (`*` = set) |
| `prev_sheet.png`, `prev_numbers.txt` | the look before (diff compares with it) |
| `diff.png` | was / now / difference x4, per shot |
| `vary.png` | one camera, one tile per value |
| `window.png` | `watch --grab`: the window after each pass, status and errors included |

**Look at `sheet.png` after every change that matters** (the Read tool shows
it). Numbers say the mesh is closed; only the picture says it looks like the
thing. Read the check lines too: a sheet can look fine and still FAIL.

`look` exits 0 when no check fails, 2 when one does, 1 when the recipe does not
build or run. `check` exits 1 if any recipe fails.

### watch

Each save of the recipe (or of the core) gets two passes:

1. **quick draft** (`-quick`): occlusion with 16 rays, maps at half the draft
   size, no levels of detail. Measured: bench 1.6 s from save to sheet,
   soldier 3.6 s.
2. **full draft** with every check, right after: bench 3.3 s, soldier 8.7 s.

A save during either pass stops it and starts over. A compile error, a crash
(the exception is named) or a run over 180 s leaves the last good picture on
screen with the error in red. `--grab` writes `window.png` after each pass, so
an agent can see what the window shows. Run it in the background and read the
lines it prints (`quick sheet … s after the save`, `full sheet …`, `FAILED …`).

## The checks

| Line | FAIL / warn when | Usual cause |
| --- | --- | --- |
| `mesh` | FAIL: a closed part inside out, winding that flips between neighbours. warn: zero-area triangles, holes (a nearly closed part with a few open edges), edges with 3+ triangles | a piece mirrored without `flipPiece`, a profile drawn the wrong way round, rows that sit on one another (a sharp box made zero-area strips until stage 2) |
| `unwrap` | FAIL: over 0.5% of texels claimed twice, over 5% of the area blurry (under half the atlas's texels per metre) or squeezed (texels twice as long one way); gap between pieces under 4 texels. warn: 0.01%, 1%, 8 texels | a warp that stretches a piece after its unwrap, a field chart with steep sides |
| `colour` | warn: linear albedo under 0.02, darker than coal (over 5% of the area), or over 0.85, brighter than fresh snow (over 1%); metal with reflectance under 0.3, or metalness between 0.2 and 0.8 (over 5%) | sRGB colours picked by eye: sRGB 0.15 is linear 0.02 |
| `skin` | FAIL: weights that do not sum to one, bones the skeleton does not have | a weight function that forgets a bone |
| `seams` | warn: over 5% of the seam length on smooth surface jumps 20/255 above the texture's own grain | a paint that uses each piece's own unwrap (`s.a`, `s.b`) where the surface goes on; use `s.P` (position) for anything that crosses pieces |
| `lod` | FAIL: over 5% of the silhouette changes by more than a pixel at the distance the level takes over (1080p, the game's lens); warn over 2%. FAIL also when a level builds a different number of pieces | `if (LOD) return;` around a piece: build every piece at every level, just coarser |
| `budget` | FAIL: over the recipe's `budget` | n/a until budgets are set (they stay parameters for now) |
| `thing` | FAIL: no mass, an action's socket missing, a facing that is not level, collision outside the bounds | |
| `knobs` | warn: `--set` of a key the recipe never asked for, or not a number | a typo |

Each failing line names one place (`one at x y z`, metres in the recipe's
frame). `FORGE_DEBUG_LOD=1` makes the lod check write its silhouette masks
(`lod<k>_dir<d>.png`, level 0 red, level k green) into the current folder.

## Writing a recipe

A recipe is one `.cpp` under `forge\recipes\<group>\` ending in
`FORGE_MAIN(make)`; `make` fills a `Recipe` (`forge/core/run.h`):

- `build` makes every piece and runs again for each level of detail with the
  global `LOD` = 1, 2: make the same pieces, coarser.
- `setup` runs once before (rigs, lofts, tables; read the knobs here).
- `data` runs once after: `mass`, `sound`, `collideBox / Capsule / Sphere /
  Hull` with a surface material, `edgeLine`, `socket`, `action` (`forge/core/thing.h`).
- `atlases`: `{sizeHi, sizeLo, dir, prefix}` per atlas; drafts bake at
  `sizeLo`, `-hi -export` at `sizeHi`.
- `view.shots`: own shots, or none and the sheet frames five from the bounds.

The context `G` carries what the next piece gets: `G.paint` (a `Paint`,
`forge/core/paint.h`), `G.warp` (where it goes: `at`, `atRot`, `frame`,
`comp`), `G.atlas`, `G.dens` (texel density factor), `G.gstep` (mesh step,
metres), `G.w` (skin weights). `With k;` saves `G` and restores it at the end
of the scope. Primitives: `addBox`, `addLathe`, `addExtrude`, `addLoft`,
`addSweep`, `addCable`, `addGrid`, `addField` (any distance field, cut into
charts), `addTriMesh`.

Knobs instead of numbers for anything worth trying:

```
static float len; static int slats;
r.setup = [] { len = param("length", 1.86f, 1.2f, 2.4f, "length"); slats = iparam("seat_slats", 5, 3, 7); };
```

Then `forge look x --set length=2.4` and `forge vary x length=1.2..2.4 x5`.

## Textures

`forge textures` bakes the tileable materials of `forge/lib/materials/*.h` and
draws them. Four families: `walls`, `ground`, `organic`, `floors`.

```
forge textures                        all materials on one sheet, 2x2 repeats
forge textures brick,oak              those two, each with its own pictures
forge textures walls                  a family
forge textures brick --seed 7         another seed (0..65535), same recipe
forge textures brick --size 512       smaller and faster while you try things
forge textures brick --at .25,.7      where the true-size crop looks (u,v of the tile)
forge textures brick --export         also write the game's maps to assets/materials
```

After a change to a material header: `forge\build.bat cli`, then the command. Or
keep `--watch` open, see below.

Walls are shown the way the game hangs them: the first row of a map is at the
foot of the wall and u runs to the left, so water runs towards smaller v. `--at`
and the spots of the checks are places in the files.

Pictures of one material go to `build\forge\look\textures\<name>\`:

| File | What |
| --- | --- |
| `sheet.png` | the tile, 2x2 with the seams in the middle, 4x4, two crops at true pixel size (one on the seams), the maps, what the checks found |
| `numbers.txt` | the check lines |
| `crop.png` | 1024x1024 texels, one picture pixel per texel |
| `repeat.png` | 4x4 repeat, 1536 px: look here for anything the eye catches again and again |
| `diff.png` | was / now / difference x4: tile, 4x4, crop, normal, roughness |
| `now\`, `prev\`, `pin\` | the maps themselves (`_s7` added for seed 7) |

A run compares with the bake before it. Baking the same thing twice does not
lose the earlier one: `prev` changes only when the maps do. For a longer piece
of work keep a fixed reference:

```
forge textures brick --pin            keep this bake; later runs compare with it
forge textures brick                  was = the pinned one
forge textures brick --base prev      was = the bake before
forge textures brick --base game      was = the maps the game has now
```

### In the game's light

The flat sheets cannot show shine or relief. `--light` renders the maps with the
game's own renderer on a wall, a ground plane, a ball and a column:

```
forge textures asphalt --light        light.png: day, wall close, ground against the sun,
                                      night under a lamp, wall from far, wet day, ground
                                      from above, wet night; light_diff.png: was / now
forge textures --light                light.png and far.png with every material
```

Cameras, sun, lamp and exposure never move, so two pictures differ only by the
maps. The day is the game's clear sky (blue shade is right), wet shots use its
rain. The three cards are 4, 18 and 80 % reflectance: nothing natural is darker
than the first or brighter than the last. Tiles under 0.2 m (cloth, skin, hair)
get the same stage at a quarter of its size; the line under the sheet gives the
distances. Colours are the map's own; tinting by the game is not applied. Look
at `far.png` for repeats, at the ball for shine, at the night shots for relief.

### Checks

Every run over named materials judges them, prints what is not ok and puts all
the lines on `sheet.png` and into `numbers.txt`. For numbers alone:

```
forge textures --check                a table of all materials, then every warn and FAIL
forge textures brick,oak --check      those two; exit code 2 when something fails
forge textures --check --maps game    the maps the game has now, nothing is baked
forge textures brick --check --maps now     the last bake looked at, judged again
```

`--maps now|prev|pin|game` also works without `--check`: look at files, not at a bake.

| Line | Looks for | warn / FAIL |
| --- | --- | --- |
| `seam` | a line across the wrap, against the liveliest lines inside; a joint on the edge is fine when others inside are like it | 1.2 / 1.6 |
| `repeat` | what the eye finds again in every repeat: blotches wider than an eighth of the tile, and lone spots, a tenth of it wide, with no double elsewhere in it | 1.15 / 1.85 |
| `albedo` | linear reflectance under 0.02 (coal) or over 0.85 (snow) | 5 % / 40 % dark, 1 % / 20 % bright |
| `metal` | texels neither metal nor not; bare metal darker than any metal is | 15 %, 30 % of the metal, warn only |
| `rough` | mirror-like texels that flicker, one number instead of a map | 1 % / all of them |
| `maps` | texels stuck at 0 or 255, a map with nothing in it | 0.5 % / 5 % |
| `relief` | slopes too faint or too steep; slopes no surface can have (green flipped); bumps where the occlusion has hollows (inside out) | 65° / 80°, 20 % / 35 % |
| `detail` | texels too coarse for two metres, or a size that holds nothing | warn only |
| `mips` | what is left 15 m away: one flat colour, or a rough wall that turns shiny | warn only |
| `drift` | mean colour against the game's version, in steps the eye sees | 3 / 8 |
| `time` | seconds of a bake, other work on the machine taken out | 2 / 3 s |

The last row of `sheet.png` shows where the numbers come from: the 4x4 repeat
with frames around the lone spots (red strong, yellow weak), the blotches alone,
and the height behind the normal map. To bring `repeat` down, take the framed
thing out, make several of its kind, or remove tone areas wider than an eighth
of the tile. `window`, `storefront`, `door` and `manhole` are one picture on one
object, so `seam` and `repeat` do not apply; a new one of that kind goes into
`isPanel` in `forge/cli/tex_check.h`. `asphalt_patched` is laid in one row along
the street (`isStrip` there), so only what comes back along it counts.
Thresholds and reasons stand in `forge/core/tilecheck.cpp`, each with a bad and a
good texture in `forge/tests/tilecheck.cpp`. A warn is a question for your eyes,
not an order.

### Knobs, variants, seeds

A knob is a number a material asks for instead of having it written in. Declare
it at the top of the build function, never inside the paint (that runs on every
thread at once):

```cpp
#include "../../core/param.h"
...
inline Swatch wall(int size, int seed) {
    const float joint = param("brick.joint", .010f, .004f, .020f, "joint width, m");
    const int rows    = iparam("brick.rows", 32, 8, 64, "courses in the tile");
    return paint(size, seed, [=](...) { ... joint ... rows ... });
}
```

That is key, usual value, lowest, highest, and a label. The default is what the
game gets; a value outside the limits is clamped. Put the material's name in
front, so that two materials never share a key; on the command line the short
form is enough. `forge/cli/tex_sample.h` is a small complete example, the
material `sample`. It is never part of a run over everything.

```
forge textures sample                            prints the knobs with their limits
forge textures sample --set joint=.01 --set worn=1
forge textures sample --vary joint=.004..0.012 x5      five steps side by side: vary.png
forge textures sample --vary joint=.004..0.012 --vary worn=0..1 x3     columns and rows
forge textures sample --vary joint=.004..0.012 --at .5,.5     the same at true pixel size
forge textures brick --seeds 6                   seeds 1..6 on one sheet: seeds.png
forge textures brick,oak --check --seeds 4       the numbers of every seed
```

`--light` adds `vary_light.png`, the same in the game's day. Under every sheet
stand the check numbers of each variant. A misspelt knob is an error that names
the right ones. `--set` is for looking: `--export` refuses it, so write the value
you like into the header as the new default.

Seeds are kept apart, so pin seeds 1, 2 and 3 before a change and compare each
with itself after it.

### A window that follows the source

```
forge textures brick --watch          also brick,oak and --set, --seed, --size
```

The material stands on the stage of `--light` and is rebuilt on every save of a
material header or of `forge/core`. No `build.bat` is needed: only the materials
are compiled, 5 to 8 s from the save to the picture, twice that on a busy machine.
While it does not compile, the last good picture stays and the error is written
over it. The checks and `sheet.png` follow a moment later. The words are also printed to
the console, and `--grab` writes what the window shows to `window.png`.

| | |
| --- | --- |
| left drag, right drag, wheel | look, slide, go closer |
| `1`..`8` | the eight views of `light.png` |
| `L`, `W` | night with a lamp, wet |
| `Space` (hold) | the maps before the last change |
| `P` | keep the maps on show as "before", until `P` again |
| `Tab` | the next material |
| `S`, `R`, `Esc` | write `light.png`, build again, quit |

## Rules

- Original work only: no downloads, no third-party code, no assets or designs
  taken from other games or real brands.
- Measure, do not estimate: put the number on the sheet or in the log.
- A stage or a thing is done when the sheet was looked at, every check line
  is ok or explained, and `forge_test_core` still passes.
- `forge_soldier -hi -export` must keep giving the game's files (mesh byte for
  byte, maps pixel for pixel, `docs/forge/STATUS.md` says how it is compared)
  unless the change is meant to alter the soldier.
