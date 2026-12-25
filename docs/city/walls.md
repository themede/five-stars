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
