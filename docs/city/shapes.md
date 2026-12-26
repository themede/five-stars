# The small shapes of New York

What stands within reach of the player used to be boxes with razor edges and round things of
five sides. This page says what replaced them, what to call when something new is made, and
what it costs. Surfaces are in `surfaces.md`, dirt in its section there.

## Before and after

Same place, same light, left the old build (13:00, clear, 2026-12-26).

| | |
| --- | --- |
| rubbish on the pavement | ![](preview_shapes/bags.jpg) |
| beside the stoops: a cellar hatch where a plain block of stone stood | ![](preview_shapes/area.jpg) |
| or a railed area with an ash can | ![](preview_shapes/hatch.jpg) |
| under the River Drive and the crosstown | ![](preview_shapes/drive.jpg) |
| the crosstown with its parking lot | ![](preview_shapes/cross.jpg) |
| pumpkins on the steps | ![](preview_shapes/pumpkins.jpg) |
| newspaper boxes on Meridian Avenue | ![](preview_shapes/papers.jpg) |
| the hangars of Marsh Point | ![](preview_shapes/hangar.jpg) |
| the ferry house in Kings | ![](preview_shapes/landing.jpg) |
| the jetties | ![](preview_shapes/rocks.jpg) |
| gravel on a barge | ![](preview_shapes/dock.jpg) |
| parapets seen from the roofs | ![](preview_shapes/coping.jpg) |
| netting on a scaffold, bags, hatches along a row | ![](preview_shapes/netting.jpg) |

## What to use

`src/world/NyShapes.h`, namespace `pm::nymesh`. `nystreet::Kit` has the same in the frame of
the thing being made (`k.dressed`, `k.sack`, `k.tyre`, `k.hung`).

| call | for |
| --- | --- |
| `dressed` | any block somebody can stand next to: its edges are cut off at 45 degrees and catch the light. `under` for what stands clear of the ground |
| `rock` | broken stone. A lump cut by a dozen planes, then every edge and corner worn; `sides` under 10 gives a small one with fewer |
| `heap` | gravel, sand, earth, coal: round, lying at its own slope. Scrap metal is `mound` in `NyHarbourKit.h`, all corners |
| `sack` | a tied rubbish bag |
| `hung` | netting or canvas between poles; the wind is in it, its foot hangs in a bow |
| `tyre` | a wheel's rubber, or its rim |
| `glazed` | a window without a room behind it: glass, a frame, bars, a sill |
| `soften` | shares the light between sheets that meet at less than so many degrees |

`rod`, `lathe`, `ball` and `drum` (`NyDetail.h`) are round to the light now, whatever they were
asked for. Their corners are shared between the sheets, so a pot takes about half of the memory
it did. Coarse ones get a few more sides, but only from 0.30 m of radius and below 12 m: rails
and the legs of tables have enough, and nobody counts the sides of a pinnacle. A lathe of eight
sides wider than 1.3 m stays an octagon: those are bandstands and turrets.

None of the shapes draws from the maker's random numbers. They take theirs from the place they
stand in, so putting one in does not move anything else in the street.

## What changed where

* `CityRender.cpp`, `areaway()`: beside a stoop three houses in five have a sloping steel cellar
  hatch between stone cheeks, the others a railed area with ash cans. The block before it had no
  solid, and these have none.
* `NyRoofsPlant.cpp`, `coping()`: a parapet has a coping of separate stones that fall towards the
  roof, each its own shade. None on a side that a taller house closes.
* `HighwayRender.cpp`: the deck from below is ribbed zinc between plate girders with stiffeners,
  on columns and caps with cut edges. `NyUnderpass.cpp` hangs and paints the rest: bracing, rain
  pipes, lamps behind bars, stripes and letters on the columns, parking bays with wheel stops.
* `NewYork::posts()`: the lamps that get a post. Those over a deck stood on the ground before and
  their posts went up through the roadway.
* `NyStreetCars.cpp`: cars in lots and yards are the models of `NyCars.h` at their middle detail,
  without their undersides; wrecks take the coarse one (`car(k, c, paint, 2)`).
* `NyStreetItems.cpp`, `NyStreetFronts.cpp`: bicycles, meters, pay boxes, newspaper boxes, bollards,
  tubs with leaves and flowers, cans, bags, netting.
* `KingsBeach.cpp`, `NyShoreSand.cpp`: the jetties have small stones wedged between the great ones.
* `QueensAirSheds.cpp`, `KingsWater.cpp`: windows with frames and bars. The panes of the hangars
  lay 2 cm off the wall and were cut by it.
* Small overlaps the new layout of triangles brought to light: a spotlight's lens, the headlamps of
  the patrol car, the wires of the paper lantern, pebbles in the aquarium.

Solids are where they were. The rows of cars in the yards keep the boxes they had.

## What it costs

`tests.sh cost` counts the whole of New York's parts, before and after:

| | before | after | |
| --- | --- | --- | --- |
| vertices | 48.97 million | 44.92 million | -8.3 % |
| triangles | 22.08 million | 23.44 million | +6.1 % |
| memory of both | 2494 MB | 2325 MB | -6.8 % |
| triangles within range, row houses | 2.00 million | 2.05 million | +2.5 % |
| tenements | 2.10 | 2.15 | +2.3 % |
| under the drive | 2.02 | 2.06 | +2.0 % |
| midtown | 2.38 | 2.41 | +1.1 % |
| Kings beach, Kings houses | 2.00, 1.99 | 2.03, 2.01 | +1.4, +1.1 % |
| Meridian Avenue, the airfield | 2.00, 1.93 | 2.03, 1.95 | +1.1, +0.9 % |

FRAME

Limits of the tests that were raised on purpose, all of them counts of triangles: `ny_street` 1,350,000
in Manhattan, 600,000 in Kings and 135,000 in range; `ny_roofs` 1,000,000 and 80,000 in range;
`ny_kings` 650,000 a piece; `ny_queens_homes` 1,040,000; `ny_queens_shops` 640,000;
`ny_queens_works` 80,000 in range for the repair yard, 62,000 for the churches and the studios.

City tests against the old build: nothing new is red, `ny_shore` is green now. `street_scenes` says
"nobody appears before one's eyes -> 1": a jogger at -19.7, 6.9 steps out of nothing 42 m away.
The old code does the same in 14 walks of 16 that start a few metres apart; the test's own start
was one of the two that miss it.

## Traps

* Depth is coarse over the length of a part. The airfield is one part as long as itself, and there
  2 cm between a pane and its bar are not enough: `glazed(..., relief)` with 2.5.
* The granite tile has joints of paving in it. Broken rock takes `Stucco`, tinted dark.
* `Decks` keeps upright boxes round the columns. A column of a slanting ramp stands inside a wider
  box, so nothing is painted on those.
* Where one highway crosses another the columns of the upper one go through the lower deck: no
  pipes, no lamps and no bracing there (`crossed`).
* The tests for "two sheets in one plane" sample a few points of each triangle. A new way of
  cutting the same lid into triangles can find an overlap that was always there.
* Coping stones keep off a roof somebody lives on (`lived()` in `NyRoofs.cpp`).

## Looking at it

    bash tools/shapes/shoot.sh <out> [place ...]      pictures from views.txt; VIEWS=tools/shapes/close.txt for the close ones
    bash tools/shapes/tests.sh lib|run|cost|diff      the city tests against one build, and what the parts weigh
    bash tools/shapes/bench.sh <old.exe> <new.exe>    two builds by turns on one card

## Not done

* Trees, lawns, hedges and the park have their own work and were not touched.
* Terrace hedges (`NyStreetFronts.cpp`, `cafe`) are still balls.
* The deck of the gravel barge and the big sheds of the docks are plain boxes.
