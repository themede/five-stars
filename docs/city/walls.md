# The walls of Midtown

The tiles in `assets/materials` are baked, not stored in git. After pulling a change to
`forge/lib/materials`, bake them again, otherwise the game shows the old pictures, and a
tower whose tile was never baked (brownstone, castconcrete, glazedtile, brickpaint)
falls back to brick:

    forge textures walls --export

Worktrees may share these files through hard links. Remove the link before baking, or
the bake changes the pictures of every worktree.

`tools/city_look/shoot.ps1` photographs every wall from a fixed place,
`sheet.ps1` lays two sets side by side, `towers.js` tells which tower wears which wall.

Measured 2026-12-25, street view at 1600x900, 300 frames, two runs each, old against new:
median 4.26 / 4.31 ms against 4.38 / 4.20 ms, video memory 3.0 GB against 4.1 GB
(the old set was partly 512 px and lacked four walls).

## Relief, bond and recessed windows (2026-12-25, second pass)

- `tiles::Tile::deep` makes the bake write `tile_Height.png`. The game keeps it in the
  alpha of the normal map (no extra memory) and `walkRelief` in `shaders/pbr.hlsli` walks
  the eye's ray through it up to 26 m, then the sun's ray out of it for the joints' own
  shadow. A folder without the file draws flat, as before.
- `across`, `rows` describe the bond. `bondShift` takes every brick or block from a random
  place of the tile that fits the bond, so a wall does not repeat. It must agree with
  `locate()` of the recipe. Plaster and concrete have no units and still repeat.
- Office windows sit 17 cm back in the wall. This is worked out in `shaders/ground.hlsl`;
  the geometry is still a flat panel. Shop windows are not recessed.
- Measured with the card free: old against new, street 4.12 / 4.08 ms, a metre and a half
  from the wall 4.02 / 4.28 ms, median at 1600x900.
- Timings taken while another session holds the card mean nothing: the same build gave
  4 ms and 34 ms within minutes. Check `nvidia-smi` first.
