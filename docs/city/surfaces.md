# Surfaces of New York, second set

What each part of the city is made of beyond brick, stone and plaster, where two of
them meet, and what has to be baked to see it.

## Bake first

The tiles in `assets/materials` are not in git. After pulling this change:

    forge textures floors --export
    forge textures facebrick,brownstone,glazedtile,hexpavers,lawn,oak --export

Worktrees may share these files through links: give the worktree its own copy before
baking, or the pictures of every other worktree change too. A tile that was not baked
falls back to the one the place wore before (`nyBase` in `src/world/NewYork.h`), so
nothing breaks, it only looks as it did.

## The surfaces

`NySkin` (`src/world/NewYork.h`) has these after the first eight:

| skin | tile | where |
| --- | --- | --- |
| Terrazzo | `terrazzo`, new | floors of the terminal, lobbies, school, museum, subway halls |
| Carpet | `carpet`, new | cinema, hotel passages, offices, rugs in flats |
| Lino | `linoleum`, new | diner, hospital, shops, kitchens |
| Roofing | `roofing`, new | every flat roof: felt a metre wide, tar along the laps |
| FaceBrick | `facebrick`, new | every other brick house, in pale tints (`brickwork()` in `NewYork.cpp`) |
| Sand | `sand`, new | the beach and the dunes, painted plaster before |
| WallTile | `glazedtile` | walls and columns of the subway |
| Brownstone | `brownstone` | the row houses that are named after it |
| Hexes | `hexpavers` | paths of the parks |
| Soil | `soil`, the ground's own | beds, pots, tree pits, painted plaster before |

`lawn` and `oak` were baked again: more straw and clumps in the grass, more grain in the wood.

The recipes are in `forge/lib/materials/floors.h` and `walls_masonry.h` (`FaceBrick`).

### Colour

The city multiplies a tile by a tint, and the tints were picked over limestone and
plaster, which are warm. A tile with another mean hue shifts every tint: brown stone made
them red, grey terrazzo made them lilac. `SurfaceMaps::pale` gives a map the mean hue of
pale stone when it is loaded. New neutral tiles should be loaded with it.

### Memory

`SurfaceMaps::packed` compresses the maps on the card (BC7 colour and roughness, BC5
normal). A 2048 px tile takes 17 MB instead of 67, one with relief 34. `-rawtiles` turns
it off, for a comparison.

## Where two surfaces meet

Two flat sheets that meet in a ruled line look like cardboard. `src/world/NyEdges.cpp`:

- a kerb of granite between every pavement and road, lowered at the corners where people
  cross. The ground stays flat for physics, so it is 6 cm high at most and has a dark face.
- a gutter that holds dirt, torn towards the lane.
- dirt along the foot of the walls and behind the kerb, except round parks, squares and
  landmarks, where the building line has no wall on it.

The dirt is not a texture. `NyEdges` writes how much of it lies at a vertex into the green
of the vertex colour (20 + amount), `edgeDirt` in `shaders/pbr.hlsli` tears it with noise
in world metres. Anything flat can use it: give the vertices of its outer edge 20.0.
`shaders/rt_scene.hlsli` knows the mark too; another shader that reads the vertex colour of
the city has to learn it.

## Windows of the flats

All glass in New York is drawn with the plate glass of a shop, so flats had holes for
windows. `NewYorkRender::bakeFar` marks the windows of homes (2.2 and up where a home is 2,
in steps of .04 for the paint of the house) and `sashes()` in `shaders/ground.hlsl` draws a
frame, two sashes and, on some houses, glazing bars. The pane sits 12 cm back in the wall.

## Checks

    bash tools/city/test.sh ny_surfaces

fails when a skin is worn by less than 3000 m2 of the city, that is, when a tile is loaded
for nothing. `ny_surfaces where <skin>` tells where a skin lies, by squares of 400 m.
