# The wardrobe

141 garments for the player, on both people, chosen on the character screen
(Tab in the game, `-select` on the command line).

| slot | items | | slot | items |
|---|---|---|---|---|
| tops | 31 | | neck (scarf, tie, chain, headphones) | 7 |
| outerwear | 23 | | belts, fanny pack | 4 |
| legs | 25 | | bags | 4 |
| shoes | 18 | | gloves | 4 |
| headwear | 15 | | wrist | 5 |
| glasses | 5 | | | |

Every item is a mesh of its own (the test compares them). 31 fabrics and 27
patterns are in use. Colours are a separate choice, 826 item and colour pairs.

## Where things are

- `src/game/WardrobeItems.h`: the one table. Id, name, slot, layer, materials, dyes.
- `src/game/WardrobeFabrics.h`, `shaders/cloth.hlsl`: fabrics, patterns, stitching.
- `src/game/Wardrobe.*`: reads, fits the layers, draws. `src/game/Dresser.*`: the screen.
- `forge/recipes/person/wardrobe/`: the cuts. `upper.h`, `lower.h`, `shoes.h`,
  `hats.h`, `extras.h` build from the body's distance field; `wardrobe.cpp` has one
  entry per id; `wfile.h` thins, measures and saves.
- `assets/character/wardrobe`: 140 MB, made by `tools/wardrobe/make.sh` (`BODY=1` also
  remakes the bare bodies). A run for both people takes about a minute and a half.

## Adding an item

A row in `WardrobeItems.h` and a cut with the same id in `wardrobe.cpp`, then
`ITEMS=the_id tools/wardrobe/make.sh`. Look at it with
`WEAR="the_id,jeans_straight" WHO=man tools/people_look/look.sh out torso,walk`, run
`tools/wardrobe/build_test.bat` and `build\wardrobe.exe`.

## How layers stay apart

Only what is worn is in memory, about 26 MB on the card with its fabrics. Layers are fitted once, when the
outfit changes (6 to 16 ms):

1. Each garment stores, for some 6000 cells of the skin, how high it lies. From the
   inside out a layer is lifted over the ones below or squeezed under the ones above.
2. The cells are as coarse as a button, so `pressUnder` then goes vertex by vertex
   against the cloth that really lies above.
3. A covered vertex also takes the bone weights of the cloth above it. Without this
   two layers that are clear of each other at rest cross at the first step.
4. What is deep under cloth is not drawn. Under an open jacket one more cell in from
   the edge stays, because the front swings.

5. Things round the neck are lifted as one and then raised off lapels and buttons
   (`evenAlong`, `raiseOver`). Lifted cell by cell they tear at the turn from neck to
   shoulder.

Hems that span both legs use the two thighs, the pelvis higher up and the calves only
behind (`weightAt` in `wbody.h`). Four bones are stored: a fifth would be dropped here
and there and leave the hem ragged. Skirts rank after boots, so they are never tucked in.

Over the fork every layer, the skin included, passes from one thigh to the other over the
same width (`weightAt`, and the same line in `resident_body.h`). Before that, standing with
one leg set back pushed shirt and trousers out through the coat at the seat. Look at outfits
from behind in the game's own standing pose, the studio's straight one hides it.

The neck belongs to the head and the shader greys bare skin more than a face, so
`bodymaps.js` paints the body to come out in the colour of the neck and lets that fade to
the hands. A new head: run `body.sh` again.

The turned-in side of a hem is thinner than what the fit moves, and can slip through
its own front. It is flagged (`kind.z`) and the shader drops its back.

## Command line and save

`-wear cap:1,tee_crew:2` dresses the player (`item:colour`), `-wearslot 3` opens the
screen on a row, `-nowardrobe` keeps the clothes baked into the resident mesh, which is
also what happens when the assets are missing. `-wardrobe <dir>` tries another export.
The save has a line per slot and person: `wear man top tee_crew 3`. An id that a build
does not know leaves the default for that slot.

- Gloves take their bones from the nearest point of the bare hand, so they bend with the fingers. Their shape and
  the cuffs come from the field of `hands.h` (`HANDS_SHAPE_ONLY`); a new hand means `tools/wardrobe/body.sh` and then
  `make.sh`, for both people.
- Ray traced light sees one plain copy of everything worn (`Wardrobe::rayCopy`, level 1, colour of the dye, no weave).

## The anatomical body

The same patterns cut on another body: `wardrobe -stand <file>` takes shape and weights from a stand made of the real skin, `tools/wardrobe/make_new.sh` makes all of it into
`assets/character/wardrobe_new`. See `docs/anatomy/game.md`. The game wears it unless started with `-oldpeople`.

## Known limits

- Cloth is skinned, not simulated: a coat does not swing by itself.
- Collars stand a little off the neck at the back.
- `LOD2` has no chain and no round glasses, they are thinner than a pixel at 30 m.
