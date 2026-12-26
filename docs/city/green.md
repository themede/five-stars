# Living ground: Hamilton Green and every lawn of the city (stream `green`)

The park used to be a flat green rectangle with paths laid on it and boxes for hedges. Now the lawn is
grown: soil and grass creep over the paving, the hedges have leaves, the blades move with the wind and
the leaves lie under the tree they fell from.

## What is where

| | File |
|---|---|
| what a park tells about itself: paths, paved discs, hedges, trees | `src/world/NyGreenPlan.h` (pure data) |
| who fills it in | `src/world/NyPark.cpp`, into `NyDetail::greens`; loose hedges into `NyDetail::hedges` |
| who makes it live | `src/world/NyGreen.*`: owns the ground, the grass and the hedges of one park |
| ground: masks, edge, soil, litter, painted leaves | `src/world/Terrain.*`, `shaders/terrain.hlsl` |
| blades, tufts, clover, twigs, leaves, edging stones | `src/world/Grass.*`, `shaders/grass.hlsl` |
| hedges | `src/world/Hedge.*`, `shaders/hedge.hlsl` |

`CityTerrain` and `GrassField` are the ones the first city has always had. New York could not use them
because they were tied to the middle of the world and to one flat city. `TerrainSettings::overlay` with
`originX`, `originZ` lays the same ground over somebody else's paving, anywhere. With `overlay` off and
the origin at 0 they do what they did.

## How the edge works

- The masks hold, for every point, the distance to the paving **plus how far the soil has grown over it**
  (7 to 36 cm, from two noises). It is never less than 7.5 cm over the paving, so no gap can open.
- The paving goes on being drawn underneath. The ground lies 6 mm over it near an edge and the pixel
  shader cuts it (`terHold`): tongues of soil, then crumbs, then single grains of 4 mm. The prepass cuts
  by the same function, or the two would disagree. Never where there is no paving under it.
- Grass stops at a line of its own (`creep`): in places it hangs over the slabs, in places it is trodden
  back and bare earth shows. Benches, lamps and gates wear the ground round them; short cuts are trodden
  between the paths.
- A row of small stones runs along the paths (`layEdging`). Most are level, some have sunk or lean, some
  are gone. They stop at crossings.

## Hedges

A dark lumpy hull with leaves standing out of it, all made in the vertex shader from one line per two
metres of hedge; no meshes are kept. 13,000 leaves for two metres close by, fewer and larger with the
distance, none past 78 m, where the hull alone has the same colour. Only the hull casts shadows. The old
box stays inside as a thin core with stems, for collisions and for the far view.

The clipped hedges in front of the landmarks (`Site::hedge`) are the same thing: a hedge needs only the
wind and the noise that the park has loaded.

## Lawns, shrubs and hedges everywhere else

Nobody in the city's files has to ask for it. When the city is built, `NyGreenery::take` goes through the
meshes in the `Grass` skin that stand outdoors and takes out what a plant can be made of:

| what a file draws | what stands there |
|---|---|
| a `ball(`, a dome, a cone, two pyramids foot to foot, anything turned on an upright axis | a leafy shrub of that size (`HedgeField::addShrub`) |
| a box longer than wide | a clipped hedge (`HedgeField`) |
| a level or gently sloping sheet, a block's `NyBox` of lawn | soil, grass, a torn edge, tufts at the walls (`NyLawns`, `NyLawnField`) |

A file that knows better puts it into `NyDetail::shrubs` (middle, half widths, turn, foot, colour) or
`NyDetail::hedges` itself. Left alone: what stands in a room, stems, single leaves, vegetables
smaller than a hand, drums and pots.

| | File |
|---|---|
| finding the plants and the sheets | `src/world/NyGreenery.*` |
| how the ground lies on a lawn, without a graphics card | `src/world/NyLawns.*` |
| the window of 256 m that goes with the eye | `src/world/NyLawnField.*`, `shaders/lawn.hlsl` |

- The flat sheet goes on being drawn, for the far view and until a block is painted. The ground lies 6 mm over it
  **as far as the sheet goes** and comes down to the paving only past its edge; if it comes down sooner, the
  sheet shows as a pale straight strip along every wall.
- From 86 to 104 m the ground gives way to the sheet, grain by grain.
- White lines of a pitch, laid on the grass, stay visible: thin pieces up to 3 cm over a lawn leave the grass under them.
- Hills are laid before the flat lawn beneath them.
- **Two kilometres from the middle of the world a corner times `gViewProj` is wrong by up to a centimetre of
  depth**, more than the 6 mm. Every shader takes the corner from the eye first: `toClip` in `common.hlsli`.
  A new shader has to use it, or its things shimmer against the others.

## The time of the year

`NyGreen::setDay`: leaves come down in October and lie through the winter, thin out by the summer; the
grass goes a little to straw. A leaf has the colour its tree turns (`seasonCrown`), or is already brown.
Close by the leaves are small meshes, farther they are painted on the ground.

## What it costs

RTX 5070, 1600x900, standing on the lawn at one in the afternoon, 2026-12-26. Off and on by turns within one run,
the quickest tenth of the frames, for other games run on the same card:

| | card |
|---|---|
| everything else in the picture | 1.86 ms |
| ground: soil, edges, leaves | +0.47 |
| 608 thousand blades of grass | +0.81 |
| hedges in sight | +0.01 |
| all of it | +1.28 |

The time from frame to frame did not change (6.73 ms, +0.01): there the processor is what the card waits for.
85 MB on the card. Nothing stands in for what is switched off, so the true price is a little lower.

## To look and to measure

```
tools\green\shoot.ps1   -Out build_look\now -Sky dry,rain,snow -Views path,edge,hedge -Hours 13,17.6
tools\green\measure.ps1 -Views path,lawn
```

`tests/ny_green.cpp` holds the promises of this page without a graphics card: no gap at any edge, clean paving
half a metre in, hedges in soil, the same twice running. `tests/ny_lawns.cpp` does it for the rest of the city: every
lawn covered, nowhere the sheet above the ground, nothing up a kerb, no plant in a room; `ny_lawns where` lists where they are.

`-oldground` turns all of it off (the flat lawn comes back), `-noveg` leaves the ground without plants.
`-bench` writes the sizes and the counts of the green into `bench.txt`.
