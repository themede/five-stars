# tex-walls: walls and what is set into them

Files: `walls.h` (the list of materials), `walls_kit.h` (tools),
`walls_masonry.h` (brick and stone), `walls_painted.h` (everything under paint).

I have my own viewing, in a temporary folder: light as in the street (sun from the upper
left, sky, highlight, metal), the whole tile, a 1:1 piece and a 4×4 repeat, old and new
side by side. The top of the picture is the top of the wall.

The numbers. "Blotches" is the spread of mean brightness over an 8×8 grid inside the tile: the
smaller it is, the less the repeat is visible on a large wall. "Contrast" is the spread of brightness
over all points.

## Round 1: a material in two passes

The weakest were: plaster (two or three identical spots in every repeat),
iron (grey murk with rusty speckles), brick (all edges identical, dark
bricks clump into stripes).

The main change: a material is now made in the same order as the real one.
First the **form** (bricks, joints, chips), then the **finish** (paint, soot,
wear), and the finish knows what is around a point: a convex edge, a hollow or
a drip from above. Bricks and blocks are handed out by tone so that similar ones do not stand next to each other.

| Material | What it became | Blotches, before → after | Contrast |
| --- | --- | --- | --- |
| brick | bond with a header course every five stretcher courses, each brick has its own firing, seating, edge and chips; the joint is concave and washed out | 0.0436 → 0.0224 | 0.200 → 0.213 |
| limestone | the trace of a toothed chisel inside a smooth margin, shells, soot at the joints; 1024 → 2048 | 0.0442 → 0.0369 | 0.085 → 0.098 |
| plaster | sand, trace of the float, hairline cracks, small flaking; 512 → 2048 | 0.0154 → 0.0084 | 0.032 → 0.029 |
| iron | metal, red lead, paint; ragged chips with a rusty streak, scratches to the metal; 512 → 1024 | 0.0089 → 0.0170 | 0.026 → 0.061 |

New: `brownstone` (sandstone that comes off in sheets) and `brickpaint` (brick under
two coats of paint). The mean colour of the four old materials matches the previous one
to within one unit of 255, this is now held by the baking itself (`Finish::mean`).

Checked on seed 1, 2 and 7. Baking 2048: 0.6–0.7 s.

The blotches of the iron grew: there is more rust, it is more noticeable. That goes to round 4.

The mistake of the round: a parameter named `near` broke the build of `forge.cpp`, because in
`windows.h` it is a macro. My viewer did not include `windows.h` and did not see the error;
now it does.

## Round 2: windows, doors and a new street

The weakest were: the window and door (512 points, soapy, wood without a pattern), there was no
concrete, tile or sheet metal, without which a New York street cannot be put together.

- `window` (512 → 1024): two sashes one above the other, the upper one stands closer and
  casts a shadow on the lower; putty around the glass, joints of the bars, brush strokes along
  each bar, small peeled places. The curtain and blinds are removed from the glass:
  the game itself now draws the room behind the glass, it was coming out as two layers.
- `storefront`: a frame of anodised aluminium with a rubber seal, dust
  at the bottom, traces of hands and a scraper on the glass.
- `door` (512 → 1024): timber with annual rings from `tex-organic`
  (`grown::grainAt`), each bar has its own grain direction; panels with a
  profile; the varnish is worn at the handle, at the bottom and on the edges; a brass plate against
  kicks, a handle and a keyhole.
- New: `castconcrete` (formwork joints, tie holes, bubbles, streaks),
  `glazedtile` (75×150 tile, glaze crazing, chips down to the clay), `corrugated`
  (zinc spangle, self-tapping screws, rust on the cuts), `brushedsteel`, `rollgate`
  (roller shutter: the paint is worn off at the interlocks, zinc under it, then rust).

All panels are computed in the true metres of the thing: window 1.2×1.7, door 1.0×2.1.

| Glass | Before | After |
| --- | --- | --- |
| roughness of `window` | 0.115 | 0.098–0.143 |
| roughness of `storefront` | 0.087 and higher at the dirty edges | 0.072–0.142 |

Before, the dirt on the edges of the shop front raised roughness above 0.15, and the game considered
that place opaque. The frames are now no lower than 0.56, that is, fully opaque.


## Round 3: the view from across the street

The game's renderer (`--light` from `tex-view`) showed what cannot be seen close up. The weakest
were: repeat blotches from 15 m on limestone, brownstone and painted brick;
iron that looks like concrete with rusty speckles; metal was not a separate channel.

- Levelling was added to baking (`Finish::even`): light and dark places wider than
  half a metre are removed, the fine pattern stays. The trick was spotted in `tex-ground`.
- Peeled bricks are handed out over the wall the same way as tone, so they do not
  gather in clumps. Fallen sheets of brownstone differ in hue, not in brightness.
- Iron: smooth oil paint, a difference in gloss rather than colour; old
  painted-over chips and paint runs are visible; three times fewer rusty places.
- Metal is written into the new `Swatch::Px::m` channel from `tex-core`.

| Blotches | After round 1 | Now |
| --- | --- | --- |
| limestone | 0.0369 | 0.0212 |
| brownstone | 0.0425 | 0.0249 |
| brickpaint | 0.0196 | 0.0109 |
| iron | 0.0170 | 0.0104 |


## Round 4: checking by other eyes

After the merge, `tex-view` had automatic checks
(`forge textures walls --check`), and they found what the eye had let through. The weakest
were: a seam on the concrete and the shop front, a window and door that were too deep, a rusty point on the iron
that was recognisable in every repeat.

- Concrete: the formwork joint lay exactly on the tile edge, the roughness did not meet there.
  The joints are shifted inwards. Shop front: the outer millimetres of the frame are now flat.
- Window and door: ledges became slopes, window depth 48 mm → 30, door 43 → 25.
- Iron: fewer wounds, the rust is brown rather than orange. Painted brick: there are no more
  bricks peeled entirely, the paint edge is not a step.
- Brownstone: the chips looked like contour lines on a map, now they come off in ragged
  sheets. Limestone is more even, without clouds. Plaster: sand grains are visible.

| Check (seed 1) | In the game now | First run, middle of the round | After |
| --- | --- | --- | --- |
| seam `castconcrete` | not in the game | 9.74 FAIL | 0.93 |
| seam `storefront` | 0.86 | 3.08 FAIL | 1.00 |
| steepness `window` | 71° | 84° FAIL | 69° |
| steepness `door` | 77° | 84° FAIL | 69° |
| repeat `iron` | 2.63 FAIL | 2.18 FAIL | 1.37 |
| repeat `limestone` | 2.91 FAIL | 1.77 | 1.51 |
| repeat `brick` | 1.77 | 1.07 | 1.07 |
| repeat `plaster` | 1.75 | 0.73 | 0.73 |
| repeat `brickpaint`, worst of three seeds | not in the game | 2.03 FAIL | 1.61 |

Seeds 1, 2 and 7: not one of the 14 materials has a failure. Warnings remain on
ten or eleven: repeat on seven or eight, steep edges on the window, door and roller shutter,
shine from afar on the tile and roller shutter, the door is 19% lighter than the game's, the relief of the steel
hardly catches light.


## Round 5: the game's lighting

The game's renderer after the merge (`--light`, the walls no longer upside down) showed the last things
that hurt the eye: too yellow brass on the door, dark stripes on the concrete at every
joint, steel without traces of grinding, rusty brownstone with smoky streaks.

- Door: the brass is aged, the gaps and rails and stiles are lighter, so the mean colour again
  matches the game's (it was 19% lighter). The panel relief has no vertical walls.
- Concrete: the formwork joint is now a line, not a stripe; the gravel in the voids is softer.
- Steel: the grinding is visible. Brownstone is chocolate-coloured, the streaks are half as strong.
- Tile: chips are smaller, tone is more even. Corrugated sheet: the screws rust about equally.
- Plaster: the sand is finer and quieter, close up it no longer looks like rice.

| Check, worst of seeds 1, 2, 7 | After round 4 | After |
| --- | --- | --- |
| repeat `glazedtile` | 1.70 | 1.22 |
| repeat `castconcrete` | 1.76 | 1.22 |
| repeat `corrugated` | 1.74 | 1.65 |
| repeat `brownstone` | 1.60 | 1.54 |
| repeat `limestone` | 1.51 | 1.48 |
| colour `door` against the game (seed 1) | 4.3, 19% lighter | within norm |

Not one of the 14 materials has a failure on any of the three seeds. The mean colour of brick,
limestone, plaster and iron is as before: 150 106 85, 183 175 155, 202 192 174, 123 125 126.

What remained weak: the repeat is still recognisable on seven materials (a warning, not a
failure), most strongly on the corrugated sheet and painted brick; the window, door and roller shutter have
steep edges; the tile and roller shutter shine more from afar than they should.

The "before / after" sheet: `docs/forge/proof/tex_walls.png`. "Before" is baked with the previous
recipes at the current map size; in the game plaster is now 512 points, limestone 1024.


## Requests

- To the renderer: `glazedtile` and `rollgate` lose relief in the distance while roughness stays
  the same, so they shine. Roughness in mips that accounts for the lost slopes is needed.
- Closed: the three failures of `forge_test_tilecheck` after merging the `tex-core` and `tex-view`
  branches were fixed by the neighbours in round 4; after the last merge 69 ok, 0 FAIL.
