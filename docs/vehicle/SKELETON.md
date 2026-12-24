# The vehicle skeleton: how to add a vehicle and dress it

A vehicle is a text file. The physics, the dents, what hangs and falls off, and
the places for models and textures are all made from it. No code is needed.

| Layer | Where | What it does |
| --- | --- | --- |
| Skeleton | `assets/vehicles/<name>.txt` | parts, what holds them, weights, axles |
| Physics | made from the skeleton | drives, bends, tears, comes to rest |
| Shell | made from the skeleton | plain panels, until there is a model |
| Dress | `assets/vehicles/<name>/` | models and textures, one folder a part |

## A new vehicle

1. Copy the nearest one: `pickup.txt` to `farm_pickup.txt`. Inside, `name` has to
   be the file's own name.
2. Change what differs: size, mass, axles, parts. Every word is explained at the
   top of `src/vehicle/VehicleFile.h`.
3. Check it: `node tools\phys\ctest.js veh_skin --wx --check farm_pickup`. A
   mistake is named with its line.
4. Look at it, then scrape it along a wall:
   `node tools\phys\shots.js kit_one_farm_pickup kit_scrape_farm_pickup`. The
   pictures land in `build_phys\shots`.
5. Drive it in the game: `build\person.exe -newcar farm_pickup`. It is the
   player's car: get in, hit something, get out. Without a name it is the usual
   car on the same physics.

Cars, SUVs, pickups, vans, trucks, tractors, trailers and buses go the same way:
there are fourteen to copy from. For those fourteen the files are written from
the catalogue in `src/vehicle/VehicleDef.cpp`, and the `vehicle_def` test says so
if they differ. To change one for good, change it there and run
`vehicle_def.exe --write`; for anything else make a file of your own.

## Textures

Put a folder of maps (`*_Color.png`, `*_NormalDX.png`, `*_Roughness.png`) here:

- `farm_pickup/paint/`: all the paint of this vehicle;
- `farm_pickup/door_fl/paint/`: only that door;
- `paint/`: every vehicle. The nearest folder wins.

Instead of `paint` it can be `trim`, `metal`, `glass`, `rubber`, `lens`, `cloth`.

## Models

1. Get the template: `node tools\phys\ctest.js veh_skin --wx --template farm_pickup door_fl`.
   It is a `.glb` with the plain panel, the room there is and the axes. Without
   `door_fl` it is the whole vehicle.
2. Make the model over it and save it as `farm_pickup/door_fl/<any name>.glb`.
   Remove `template.glb`.
3. Check it with `--check farm_pickup`: too big, open where it should be shut,
   inside out, a picture that cannot be read.

The model bends, gets scratched, hangs and falls off with its part. A part
without a model keeps its plain panel, so a vehicle can be dressed bit by bit.

## In code

`vehicleNamed(name, err)` in `src/vehicle/VehicleFile.h` gives the vehicle by its
name, a file before the catalogue. `allVehicleNames()` lists them.
