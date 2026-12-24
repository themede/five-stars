# Texture generator: five sessions, five rounds

The task from the user (23 December 2026): improve the engine that creates textures.
Five sessions work at the same time, each goes through five rounds. Everything good that
one of them produces is taken by the others, and the best variant stays. Do not wait for
confirmations along the way; make technical decisions yourselves.

Starting point: the `tex/base` branch. Twenty materials, `forge textures` bakes them all
in 6.7 s. The maps match those in the game.

## Who owns what

You may edit only your own files. If an edit is needed in someone else's file, write the
request in your journal in the "Requests" section with the session's name; the owner
will read it at the exchange.

| Session | Files | About |
| --- | --- | --- |
| `tex-core` | `forge/core/noise.h`, `swatch.*`, `tile.*`, new `forge/core/texops.*`, `forge/tests/tile.cpp`, `forge/tests/texops.cpp` | the tools materials are made from, and map baking |
| `tex-view` | `forge/cli/textures.h`, new `forge/cli/tex_*.h`, `forge/core/tilecheck.*`, `forge/tests/tilecheck.cpp`, the textures section in `forge/AGENT.md` | viewing, comparison, knobs, automatic checks |
| `tex-walls` | `forge/lib/materials/walls.h`, new `forge/lib/materials/walls_*.h`, the walls section in `src/render/MaterialTiles.h` | brick, stone, plaster, metal, windows, doors |
| `tex-ground` | `forge/lib/materials/ground.h`, new `ground_*.h`, the ground section in `MaterialTiles.h` | asphalt, pavement, cobbles, soil, lawn |
| `tex-organic` | `forge/lib/materials/organic.h`, new `organic_*.h`, the organic section in `MaterialTiles.h` | wood, bark, foliage, skin, fabrics, hair |

Nobody touches the common `forge/lib/materials.h`, `forge/lib/materials/common.h`,
`forge/cli/forge.cpp`, `forge/build.bat` and this file.
The build picks up `.cpp` files in `forge/core` and `forge/tests` by itself.

## One round

1. **Look.** Bake your materials and open the pictures: one tile, a 2×2 and 4×4 repeat,
   a large piece at actual size. Write down the three weakest spots.
2. **Improve.** Fix them or add a capability that is missing.
3. **Compare.** Old and new side by side with the same `--seed` and two others. If the
   new one is worse, bring back the old one and write down why.
4. **Check.** `forge_test_tile.exe` and all new tests pass, there are no seams.
5. **Record.** A line in the journal `docs/forge/textures/<session>.md`: what changed,
   the number before and after. Then commit to your branch.
6. **Exchange.** Merge into your branch the latest commits of the four neighbouring
   branches and use what appeared in the next round. Do not wait for the neighbours:
   take what is already committed.

Neighbouring branches: `git for-each-ref --format="%(refname)" refs/heads | grep -E "tex-(core|view|walls|ground|organic)"`.
The files do not overlap, so a conflict means that someone went outside their bounds:
keep the file owner's version.

After the exchange, rebuild and make sure the neighbours have not broken anything of
yours.

## Rules

- Only your own work: download nothing, do not take others' code or textures, do not
  depict real brands or lettering.
- Work only in your own working tree. Write nothing in `C:\projects\person`: other
  sessions are working there at the same time. Reading is allowed.
- Do not add `assets/materials` to commits, it is 185 MB. Add files by name, without
  `git add -A`.
- Commit message: one line of the form `forge: ...`, without a body and without a
  signature. Push nothing to the server and do not merge into `main` or `tex/base`.
- One and the same `seed` gives one and the same texture. A tile is seamless along both
  axes.
- Map size no more than 2048. One material bakes in no longer than 3 s.
- The processor is shared with other sessions. In the loop, bake only your own materials
  and build only what is needed: after editing materials, `forge\build.bat cli` is
  enough. The libraries (`libs`) are built once at the start and after changes in
  `forge/core`.

## How textures get into the game

The loading code is not committed yet; it can be read in the main folder:
`C:\projects\person\src\main.cpp`, search for `loadTile`.

- Brick, limestone, plaster, pavement, oak, bark, foliage and iron are **tinted**: the
  game divides the map by its average colour and multiplies by the object's colour. Keep
  the average colour close to the current one.
- Asphalt, cobbles, soil and lawn are shown in their own colour.
- Skin, wool, denim, shoe leather and hair are coloured by the character's palette, so
  they stay neutral.
- The window, shopfront and door are applied whole to a single object. The shader
  recognises the transparent part by the low roughness of the glass
  (`shaders/interior.hlsli` in the main folder); do not raise its value.
- Do not change the names of existing tiles, their size in metres or the map file names.
  New materials may be added; they will be connected to the game after the merge.
