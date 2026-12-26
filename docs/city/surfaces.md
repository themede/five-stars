# Surfaces of New York, second set

What each part of the city is made of beyond brick, stone and plaster, where two of
them meet, and what has to be baked to see it.

## Bake first

The tiles in `assets/materials` are not in git. After pulling this change:

    forge textures walls --export
    forge textures ground --export
    forge textures floors --export
    forge textures oak --export

All of them: the old tiles had soot, drips, gum and tide marks in the picture, the new
ones are the clean material (see "Dirt").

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

The brick tile is red itself. The big buildings (market, hangars, works) were tinted with the
colour of brick on top of it and came out scarlet; `overBrick()` in `NewYorkRender.cpp` brings
such a tint to the one the houses wear. Tints for the brick skin are picked like `kBrickTint`:
close to grey, the tile brings the red.

### Memory

`SurfaceMaps::packed` compresses the maps on the card (BC7 colour and roughness, BC5
normal). A 2048 px tile takes 17 MB instead of 67, one with relief 34. `-rawtiles` turns
it off, for a comparison.

On Third Avenue (`-at -60,-700,0 -bench 300`, 1920 wide, RTX 5070, 2026-12-26) the game
held 6251 MB at its peak before this change and 5803 MB after it, with ten more surfaces
and the dirt (68 MB of it) on the card. A frame took 12.5 ms (median) before and 12.1 after,
on a machine other games were running on.

## Dirt

A tile is clean. So is every surface in the shaders: nothing in `pbr.hlsli` or
`ground.hlsl` paints soot on a wall because it is a wall. Dirt is a thing of its own,
laid over the city where the place asks for it (`src/world/NyGrime.h`):

| kind | where |
| --- | --- |
| Skirt | on the floor at the foot of walls and steps, behind the kerb, in the gutter |
| Foot | what splashes up the bottom of a wall |
| Streak | under some window sills and cornices |
| Oil | in the lanes, thick where cars wait for the light |
| Gum, Stain | on the pavement, a piece every few metres |
| Pond | silt and tide marks on flat roofs, over the felt that `NyRoofsPlant` rolls out |

A piece is a quad a few millimetres over the surface with a kind, a size, a seed and an
amount at each corner. `shaders/grime.hlsl` draws its shape from noise in world metres and
says how much of the light is left; the blend multiplies (`Blend::Multiply`,
`Renderer::drawGrime`). So it takes the light, the shadow, the rain and the haze of what it
lies on, needs no texture and costs nothing where there is none. About a third of the
houses are kept clean, about as many are dirty (`kept()`).

Walls are read off the finished mesh (`NyGrime::walls`), not off the plan of the block:
houses stand back from the building line, and dust laid along that line was a ruled stripe
in the middle of the pavement. The dust runs out where a wall ends in the open.

`-nodirt` runs the city washed, `-dirt 1.5` dirtier; the slider is in the developer panel
under the render effects. It costs the card 0.1 ms of 5.2:
`-bench 600 -dirtcost` with `PM_GFX_PROFILE=1` turns it off and on within one run and says so. A new kind of dirt is a value of `Grime`, a branch in the shader
and a place that lays it. Do not put it into a tile.

## Where two surfaces meet

Two flat sheets that meet in a ruled line look like cardboard. `src/world/NyEdges.cpp` lays
a kerb of granite between every pavement and road, lowered at the corners where people
cross. The ground stays flat for physics, so it is 6 cm high at most and has a dark face.

## Windows of the flats

All glass in New York is drawn with the plate glass of a shop, so flats had holes for
windows. `NewYorkRender::bakeFar` marks the windows of homes (2.2 and up where a home is 2,
in steps of .04 for the paint of the house) and `sashes()` in `shaders/ground.hlsl` draws a
frame, two sashes and, on some houses, glazing bars. The pane sits 12 cm back in the wall.

## Checks

    bash tools/city/test.sh ny_surfaces

fails when a skin is worn by less than 3000 m2 of the city, that is, when a tile is loaded
for nothing. `ny_surfaces where <skin>` tells where a skin lies, by squares of 400 m.

    bash tools/city/test.sh ny_grime

bakes every block and fails when dust lies away from a wall, a step or a kerb, when a piece
hangs over a hole or lies under the felt of a roof, or when there are over 400 000 pieces
(it prints how many, by kind, and what they weigh on the card).
