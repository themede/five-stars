# Street trees and fallen leaves

How the trees along the streets are made, how they turn in autumn, and what lies under them.

## Bake first

The pack is not in git (about 150 MB). It is grown by our own tool, nothing is downloaded:

    tools\city_trees\build.bat gen
    build_trees\city_trees_gen.exe assets\city\trees2

A minute and a half. `-mesh` after the folder grows the meshes again and keeps the pictures (15 s).
The game takes `assets/city/trees2`; a folder without it shows the older `assets/city/trees`, whose
crowns turn in one colour, and no leaves lie about. `-firsttrees` asks for the older pack on purpose.

## The kinds

`TreeKind` (`src/world/TreeKinds.h`), each with its own outline, bark, leaf and autumn:

| kind | outline | leaf | falls |
| --- | --- | --- | --- |
| plane | wide, a few heavy boughs, patched bark | five points, large | yellow to brown |
| elm | a vase: forks low, boughs run up and out | small, toothed | yellow |
| honey locust | flat and airy, much sky in it | many small leaflets | gold, early |
| pin oak | a cone, the lowest boughs hang | deep lobes | red to brown, late |
| pear | a narrow egg | round, glossy | orange, red, purple, last of all |
| ginkgo | young, by the avenues | a fan | clear yellow |

`treeKindOf` picks by how tall and wide the city planted the tree, then by its seed. The plan of the
seasons and the renderer ask the same function, so the leaves under a tree are its own.

## How one grows

`tools/city_trees/species.h` says where the boughs go: `limb()` forks and forks again, each piece as
thick as what it still has to carry. At the ends hang masses of leaves (`Clump`), and twigs grow
towards points inside them (`grow.h`). So the sky shows between the masses, not evenly through a ball.
The trunk widens into roots, has knots and leans a little; the bark has relief in the mesh.

`city_trees_gen <folder> -look elm` draws a kind in six seconds without the game (`look.h`);
`-turn .7` in autumn, `-bare .5` half bare, `-lod 2` from afar.

## Autumn, leaf by leaf

The data picture of a twig keeps a number for every leaf on it. `tree.hlsl` holds that number against
how far the crown has turned (`seasonCrown`): the leaf is green, on its way, or down. One crown has
green, gold and brown in it at once and thins out by single leaves; some twigs fall whole.
Colours per kind and stage are in `treeFall`. Against the sun the light comes through in the colour of
the leaf.

## What lies on the ground

`NySeasonsLeaves.*`. A fallen leaf is the picture the crown wears, bent as it dries. Where they lie
thick there is a smooth low bank with a picture of leaves several deep (slice `kLeafBed`); its rim
goes under the ground and is cut leaf by leaf (`leafAlpha` in `tree.hlsl`), so it has no edge.

| thing | where |
| --- | --- |
| carpet | under a tree: a bank in its pit, patches further out, a line where the kerb stopped them |
| drift | in the gutter against the kerb, and against walls |
| heap | raked together, some with a rake in them |
| sacks | paper sacks by the kerb, shut or open |
| foot | caught in the bark at the foot of the stem |

They are drawn by `CityTrees::drawLying` with the shader of the trees, so they get wet, snowed on and
lit from behind like the ones still up. They throw no shadow.

## What it costs

RTX 5070, 1600 x 900, autumn noon, milliseconds of the card for all trees, their shadows and the leaves on
the ground (the quickest quarter of the frames; other programs were running):

| place | older pack | now |
| --- | --- | --- |
| a street, 97 trees | 0.18 | 0.33 |
| under the trees of the church, 238 in sight | not measured yet | 0.79 |

Video memory: 18 MB more in pictures (2561 before, 2579 now). The pack on disk is 150 MB, 123 before.
A tree is 35 000 to 52 000 triangles up to 17 m away, 8 000 to 12 000 up to 38 m, about 2 000 up to 74 m,
and one flat picture from there to 420 m. The leaves on the ground are drawn one by one up to 24 m, a
tenth as many but larger up to 60 m.

`tools\city_trees\measure.ps1` measures it: with trees and without by turns within one start.

## Look and test

`tools\city_trees\shoot.ps1 -Out build_look\x -Sets autumn,rain,summer,bare` photographs fixed places.
`tests/ny_leaves.cpp`: leaves lie on the ground and are the size of leaves, banks have no edge, a crown
loses what the calendar says. `ny_leaves list 455 -641 80` prints what lies within 80 m of a place.

## Traps

- A picture taken right after the camera jumped less than 300 m may show no leaves: they load in the
  background then. A longer jump, or a walk, waits for them. `shoot.ps1` keeps its places in such an order;
  with `-Only` put one far away in between.
- The gloss of a leaf is held down in `shadeLeaf`; without that single leaves turn chalk white in the sun.
- `kBedGain` stands in `NySeasonsLeaves.cpp` and as 2.5 in `tree.hlsl`.
- `kGroupOf` in `CityTrees.cpp` keeps the order of `TreeKind`; `kLeafCells` and `kLeafBed` are checked
  against the pictures when the tool is built.
- The scene repeats the dither of the prepass. What is drawn in one must be drawn in the other, in the
  same order, or holes appear.
- The park has its own fallen leaves (`Grass`, `NyGreen`).
