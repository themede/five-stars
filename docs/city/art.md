# City art: what is painted, where it comes from, what is left

The Village (`-village`) is drawn by the modules below. Midtown (`-times`) has newer paving,
towers and street furniture of its own; it takes only the street furniture models. The boxes in
`City` stay the collision everywhere: nothing here moves one.

| module | draws | set in `assets/city/` | off switch |
| --- | --- | --- | --- |
| `StreetProps` | benches, bins, hydrants, fences, crates, signs in place of their boxes | `props` | remove the set |
| `Terrain`, `Grass` | soil, turf, paths, sand; blades, clover, fallen leaves | `ground` | `-oldground` |
| `RoadsLayout`, `RoadsVisual` | asphalt with patches and cracks, kerbs, walks, covers, tree pits | `roads` | `-oldground` |
| `Facades` | houses, the academic block and the church, with rooms behind the glass | `facades` | `-oldhouses` |
| `CityTrees` | grown trees, hedges, flower beds, reeds on the plants of `Vegetation` | `trees2` (older: `trees`), [trees.md](trees.md) | `-oldtrees` |

A set that is missing is not an error: the module says so in the debugger output and the game draws
what it drew before. `-gpulog` writes `gpu_timings.txt`, milliseconds by pass.

## Making the sets

`assets/city` is not in git (about 750 MB as PNG). Every set is made by a generator in `tools/`;
nothing is downloaded. From the repository root:

```
tools\city_props\build.bat gen
build_props\city_props_gen.exe -out assets\city\props
tools\city_facades\build.bat tex
build_facades\texgen.exe assets\city\facades
tools\city_trees\build.bat gen
build_trees\city_trees_gen.exe assets\city\trees2
tools\city_ground\build.bat gen
build_ground\ground_gen.exe assets\city\ground
tools\city_roads\build_gen.bat
```

The road generator takes its output folder as the first argument, like the others.
`pack.js` in `city_ground` and `city_roads` only makes the PNG files smaller.

The first start encodes props, roads and facades to BC formats and keeps the result beside the set
(`props.cache`, `roads.cache`, `facades.cache`, 250 MB together). A repainted set is encoded again
by itself; a cache can be deleted at any time.

The `view` targets of the tools' `build.bat` were written for the Direct3D 11 renderer and no longer
build. Look at a set in the game instead: `person.exe -village -shot 3 -cam "x,y,z,tx,ty,tz;..."`.

## Not ported, still in the tree

These are left out of the build (see `CMakeLists.txt`). None is deleted; that is the owner's call.

| file | why |
| --- | --- |
| `src/game/CarBodyModel.*`, `shaders/car.hlsl`, `tools/city_cars` | superseded by the vehicle framework; needs chassis kinds and `ChassisSpec` fields that `src/vehicle` does not have |
| `tests/traffic_mix.cpp`, `tests/vehicle_classes.cpp` | test those same chassis kinds, so they do not compile |
| `src/game/PeopleFormat.h`, `tools/people` | superseded by the residents made in the forge; nothing reads the format |
| fountain and pool entries of `shaders/props.hlsl` | for a Landmarks module that was never written |
