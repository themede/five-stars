# Vehicle credits

## Sports coupe

`gt.glb` and `gt-traffic.glb` are adaptations of [Ferrari 458 Italia by vicent091036](https://sketchfab.com/models/57bf6cc56931426e87494f554df1dab6).
The [source mesh](https://github.com/mrdoob/three.js/blob/dev/examples/models/gltf/ferrari.glb) comes from the [Three.js car example](https://threejs.org/examples/webgl_materials_car.html).

The model is credited under [Creative Commons Attribution 4.0 International](https://creativecommons.org/licenses/by/4.0/) in the [WIYO model credits](https://www.wiyo.ae/credits) and [RaceOps credits](https://raceops.com/about). The original Sketchfab listing was unavailable when these files were prepared. Retain this attribution when sharing these adaptations.

The conversion removes badges, lettering, original wheels and steering wheel. It separates the opening panels, lights and glazing, changes the materials and reduces the triangle count for two levels of detail. The game fits the model to its own chassis and adds a hardtop, side and rear glass, rear wing, instruments, wheels, brakes and steering. Manufacturer and model names identify the source. No endorsement is implied.

The other starter models are covered by [Kenney's licence](LICENCE.txt).

## Rebuilding the geometry

The game loads the included GLBs directly. To rebuild them with Node.js 22, save the linked Three.js source GLB locally, replace `path/to/source.glb` below with its path, and run these commands from the project root.

```sh
npm install --prefix tools/vehicles --ignore-scripts
node tools/vehicles/prepare-gt.mjs path/to/source.glb assets/cars/gt
```

The script checks the source revision before separating the connected components. Set the environment variable `INFO` to an integer to inspect that many components per material.

## City fleet

Each row covers both the player model and the corresponding `-traffic.glb` model.
The artists published these works under [Creative Commons Attribution 4.0 International](https://creativecommons.org/licenses/by/4.0/), as recorded in the original GLB metadata distributed by [Objaverse](https://huggingface.co/datasets/allenai/objaverse). The original title, author, link and licence are also embedded in each converted GLB.

| Model | Original work | Creator |
| --- | --- | --- |
| `mini.glb` | [Fiat 500](https://sketchfab.com/3d-models/fiat-500-e1844792ba984d40a7af37c90223bb17) | [danilo2222255](https://sketchfab.com/danilo2222255) |
| `turbo.glb` | [Ford Focus Concept](https://sketchfab.com/3d-models/ford-focus-concept-70fbe62656ec4bd0b136c4a52ee39904) | [Ezequiel.Bohemio](https://sketchfab.com/Ezequiel.Bohemio) |
| `v8.glb` | [Dodge Challenger](https://sketchfab.com/3d-models/dodge-challenger-749497d4a4054240b81305d120b6d18d) | [DodgeMexico](https://sketchfab.com/DodgeMexico) |
| `stage.glb` | [Subaru Impreza WRX STI](https://sketchfab.com/3d-models/subaru-impreza-wrx-sti-b47d5a1932e348adb1544ba4c064db80) | [Christopher_Gaming](https://sketchfab.com/Christopher_Gaming) |
| `cargo.glb` | [Mercedes-Benz Sprinter](https://sketchfab.com/3d-models/mercedes-benz-sprinter-152f62800be34652af0545487129ca2e) | [Savelliy 07](https://sketchfab.com/savelliy07) |
| `volt.glb` | [Generic Electric sedan vector](https://sketchfab.com/3d-models/generic-electric-sedan-vector-95f32d0d23bf4db48b1b28843385685f) | [Antonis_zks](https://sketchfab.com/Antonis_zks) |
| `executive.glb` | [Mercedes S-class](https://sketchfab.com/3d-models/mercedes-s-class-8095e37cc664438d9e0995481280da97) | [SipanBareyan](https://sketchfab.com/sipanbareyan) |
| `estate.glb` | [AUDI RS6](https://sketchfab.com/3d-models/audi-rs6-78fdc001b19042acabfd2629a2b0388f) | [Lhawetto](https://sketchfab.com/pippinudenovo) |
| `trail.glb` | [Land Rover Defender Series III "Brand New"](https://sketchfab.com/3d-models/land-rover-defender-series-iii-brand-new-86a37531f3b2492da2fbd57da9dbe85a) | [Tapocheck13](https://sketchfab.com/Tapocheck13) |
| `boxtruck.glb` | [Light Box Truck](https://sketchfab.com/3d-models/light-box-truck-low-poly-model-cbc508a5ad424d79b2f2c8a3de7e1cd3) | [Daniel Zhabotinsky](https://sketchfab.com/DanielZhabotinsky) |
| `citybus.glb` | [Etalon A079 bus](https://sketchfab.com/3d-models/etalon-a079-bus-low-poly-easy-stylised-a1a4bc64ec224ba18208829f36a8d47d) | [Dzhusi one](https://sketchfab.com/dzhusione) |

The adaptations separate moving panels, glazing and lighting, remove the original running wheels and manufacturer markings, replace surface materials and simplify the traffic meshes. The conversions add light guides, reflectors, grilles, glass and trim where needed. The game fits each body to its existing chassis, seats, instruments and running gear. All changes are by the project. The original names identify the sources and imply no endorsement.

The bus retains the passenger interior and is mirrored for left-hand driving position. The truck has new side markings. Both conversions separate the cab door skins and replace the driver's station, wheels, lights and instruments. The simulator adds two custom rear-drive chassis with dual rear tyres.

After installing the dependencies above, run the following from the repository root to reproduce the eleven conversions. The optional `--fetch` flag downloads missing originals to the specified source directory. Without that flag the script runs offline. It checks each file's SHA-256 before using revision-specific component IDs.

```sh
node tools/vehicles/prepare-fleet.mjs build/fleet/donors assets/cars --fetch
```

## Cabins and street cars

The cabins of all 32 cars are the project's own geometry, built at load time in `src/game/cabins` and `src/game`; where a source model had an interior it is left out, except the passenger room of the bus. The parked and driving cars of the streets are the same adaptations, reduced further at load time by `src/game/StreetFleet.cpp`: the credits above cover them too. A maker's script left on the tail of `vortice.glb` was taken off with `tools/vehicles/strip-lettering.mjs`.

## Checking the fleet

The game fits the imported panels, glass and lights to each chassis and adjusts the fenders and body contours in `src/game/CarForm.inl`. It builds the extra trim, steps, roof equipment and bumper parts at load time. The van conversion also keeps the cab stretch above the wheel arch. The coupe and rally traffic conversions discard overlapping inner faces on selected panels before simplification. The game smooths panel highlights and fits recessed grilles and roof inserts in `CarSurfaces.inl` and `CarInserts.inl`.

The [bodywork](../../docs/vehicles/fleet.jpg), [profile](../../docs/vehicles/profiles.jpg), [headlight](../../docs/vehicles/fronts.jpg), [cab](../../docs/vehicles/cabins.jpg) and [rear](../../docs/vehicles/rear.jpg) galleries use the same model order as the game. In a clean screenshot directory, run the built executable with the following options, using a separate directory per view. Each run writes 32 BMPs in save ID order.

```text
person.exe -fleet -nohud -shot 0.035 -nodof -nowild -notraffic -novsync -msaa 4 -turn 10
person.exe -fleet -nohud -shot 0.035 -nodof -nowild -notraffic -novsync -msaa 4 -turn -40
person.exe -fleet -nohud -shot 0.035 -nodof -nowild -notraffic -novsync -msaa 4 -nose -turn 32
person.exe -fleet -nohud -shot 0.035 -nodof -nowild -notraffic -novsync -msaa 4 -turn -97
person.exe -fleet -nohud -shot 0.035 -nodof -nowild -notraffic -novsync -msaa 4 -cockpit
```

The game still accepts external overrides in the original vehicle slots. If a particular model looks different, check for a replacement in its slot. The stock player and traffic models use the named meshes above. The procedural bodies remain available as a fallback for missing files.

## Additional vehicles

See the [vehicle catalogue](../../docs/vehicles/catalog.md) for selection IDs, [bodies](../../docs/vehicles/expansion.jpg), [lighting](../../docs/vehicles/expansion-lights.jpg), [rear views](../../docs/vehicles/expansion-rear.jpg) and [all 32 driver views](../../docs/vehicles/cockpits-32.jpg). The original galleries above document the first twelve cars.

The following 20 bodies and their traffic meshes use [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) source geometry from [Objaverse](https://huggingface.co/datasets/allenai/objaverse). Each row links to the original model and its author. These are adaptations for the game. The files omit source textures, use a new set of finishes, separate moving panels and glazing, and add light guides and simplified traffic geometry. The game provides its own running gear and live instruments. The playable Vortice, Fiamma, Meridian and Flux also adapt the credited interior meshes, including steering wheels, door trim, dashboards, consoles and seats. Fiamma uses the credited La Ferrari interior, mirrored for left-hand drive, with a new instrument display, shift lights and mirror insert. Meridian adapts the credited P1 GTR single-seat tub, driver bucket, steering plate and grips, console, dash, door liners and extinguisher for left-hand drive. The digital cluster, shift lights, switchgear and trim were added for the game. The playable Tempesta adapts the credited Huracán front buckets, dashboard, instrument hood, console, door linings, headliner, interior mirror, column and steering wheel. The cockpit is mirrored for left-hand drive. Both levels of detail use revised window and mirror finishes. The conversions align these parts with the driver rig and use new materials and graphics. Source names identify the original work and imply no endorsement.

Stallion uses the steering wheel, dashboard, seats, tunnel, door liners and cabin shell of the credited Stage 3 model by monsefzz. The conversion mirrors the interior for left-hand drive and fits it to the game's driver and door hinges. The gauges, display, automatic selector and trim materials were made for the game.

| Asset | Original model | Artist |
|---|---|---|
| vortice | [Aventador](https://sketchfab.com/3d-models/aventador-b07aa40cfa734421a03045f675288a14) | [sebastian33](https://sketchfab.com/sebastian33) |
| arco | [2021 Lamborghini Countach LPI 800-4](https://sketchfab.com/3d-models/2021-lamborghini-countach-lpi-800-4-d76b94884432422b966d1a7f8815afb5) | [Lexyc16](https://sketchfab.com/Lexyc16) |
| cuneo | [Lamborghini Countach lp500s - Special 500k views](https://sketchfab.com/3d-models/lamborghini-countach-lp500s-special-500k-views-32e9ee8d129e4c2992e1753b4fc3094c) | [SDC PERFORMANCE™️](https://sketchfab.com/3Duae) |
| saetta | [Free Lamborghini Gallardo 2004](https://sketchfab.com/3d-models/free-lamborghini-gallardo-2004-e6a7d7e98f4c46ca841eb930184b0f09) | [Desiccated_Lemon](https://sketchfab.com/Desiccated_Lemon) |
| tempesta | [Lamborghini huracan](https://sketchfab.com/3d-models/lamborghini-huracan-dc5d8c922ada44cc87d4bd4f7d147929) | [jkazulyblanco](https://sketchfab.com/jkazulyblanco) |
| riviera | [Ferrari Testarossa](https://sketchfab.com/3d-models/ferrari-testarossa-82b38bec977044be82822ce598abafc6) | [Lexyc16](https://sketchfab.com/Lexyc16) |
| fiamma | [Ferrari La Ferrari](https://sketchfab.com/3d-models/ferrari-la-ferrari-d2402e4651544341937c98ceab989f53) | [bluoppVR](https://sketchfab.com/bluoppVR) |
| meridian | [Free McLaren P1 GTR](https://sketchfab.com/3d-models/free-mclaren-p1-gtr-d805bec04cf5407fa7c036c20c726d39) | [Desiccated_Lemon](https://sketchfab.com/Desiccated_Lemon) |
| monarque | [Bugatti Veyron 16.4 Super Sport - Lowpoly](https://sketchfab.com/3d-models/bugatti-veyron-164-super-sport-lowpoly-0ee4c65face949efa4500deb17c79150) | [andikapratamaw](https://sketchfab.com/andikapratamaw) |
| luft75 | [FREE 1975 Porsche 911 (930) Turbo](https://sketchfab.com/3d-models/free-1975-porsche-911-930-turbo-8568d9d14a994b9cae59499f0dbed21e) | [Karol Miklas](https://sketchfab.com/karolmiklas) |
| falke | [Mercedes-Benz AMG GT-R (2017)](https://sketchfab.com/3d-models/mercedes-benz-amg-gt-r-2017-2c21b97ff3dc4fc3b1ef9e4bb0164318) | [SimonStrikesBack](https://sketchfab.com/SimonStrikesBack) |
| stallion | [Ford Mustang ROUSH 2019 - Stage 3](https://sketchfab.com/3d-models/ford-mustang-roush-2019-stage-3-c3be292e50774be98bac9de749579d80) | [monsefzz](https://sketchfab.com/monsefzz) |
| comet | [Ford Mustang Mach 1 (free model)](https://sketchfab.com/3d-models/ford-mustang-mach-1-free-model-f16c3daf03e84b49b4075d51767226dd) | [Aidan6604](https://sketchfab.com/Aidan6604) |
| kairo | [Mazda RX-7 FD](https://sketchfab.com/3d-models/mazda-rx-7-fd-d35ff630df614771b82e7b2f59035b1e) | [Lexyc16](https://sketchfab.com/Lexyc16) |
| shiden | [Toyota Supra](https://sketchfab.com/3d-models/toyota-supra-d316c7fee53d42208c391ea5693ae252) | [Willy Decarpentrie](https://sketchfab.com/skudgee) |
| sora | [Honda NSX 1990](https://sketchfab.com/3d-models/honda-nsx-1990-1cc15628a00a4739a6b6c01128927c8d) | [Lexyc16](https://sketchfab.com/Lexyc16) |
| regent | [Rolls Royce Ghost](https://sketchfab.com/3d-models/rolls-royce-ghost-1f614e803fc24946b83bdc2dd9926d62) | [kurojishi](https://sketchfab.com/kurojishi) |
| flux | [2020 Porsche Taycan](https://sketchfab.com/3d-models/2020-porsche-taycan-875072396ef541e3b106152e6dea6978) | [martin002](https://sketchfab.com/martin002) |
| vector | [Tesla Cybertruck](https://sketchfab.com/3d-models/tesla-cybertruck-1ab0c3f248fa47019c4311abce9731a0) | [PolyDucky](https://sketchfab.com/salphytheunemployed) |
| summit | [Jeep Compass 2022 Lowpoly](https://sketchfab.com/3d-models/jeep-compass-2022-lowpoly-e4087350c4d84d8391de09b405c96488) | [Davidson](https://sketchfab.com/a0930582398) |

After installing the dependencies above, run the following from the repository root. The output includes the C++ table of matching axles, paint, powertrain settings and lamp mounts. Copy it with the GLBs to keep geometry and gameplay in sync.

```powershell
node tools/vehicles/prepare-fleet.mjs build/fleet/donors build/fleet/expanded --expansion --fetch
Copy-Item build/fleet/expanded/*.glb assets/cars
Copy-Item build/fleet/expanded/FleetData.inl src/vehicle
```

For a single car, append `--only=vortice` or `--only=flux` to the conversion command. A single-car export writes the two GLBs and leaves the fleet table alone. The optional `steer` node uses steering-wheel space. The `cab_` materials are excluded from traffic meshes. The catalogue's [comparison viewer](../../docs/vehicles/interiors.html) includes the driver view and a preview captured with `-fleet -shot 0.035 -cockpit -cabinsurvey -cabinpitch -0.41 -nohud -nodof -notraffic -nowild -novsync -msaa 4`.

In `expansion.json`, `fit` records the forward direction, body width, hub height, roof height, and front and rear hub Z in the normalized 4400 mm frame. `spec` lists length, width, height, mass, front weight fraction, tyre radius and width, clearance and cabin offset in SI units. `drive` lists torque scale, front drive share, spoke count, rim radius fraction, blade width, twist, split spokes and sRGB paint. Glass, lamp and skip lists refer to connected mesh indices. Paint, omit and trim lists refer to material indices.
