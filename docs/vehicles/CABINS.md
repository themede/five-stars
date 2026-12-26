# Cabins of their own for the other nineteen cars

2026-12-26. All 32 player cars have bodies after real cars, but only thirteen got a cabin of
their own (Vortice, Tempesta, Riviera, Fiamma, Meridian, Monarque, Luft75, Falke, Stallion,
Comet, Kairo, Shiden, Flux). The other nineteen share one dashboard, one screen and one pair
of seats in different colours. Each of them gets its own, one session per car, all in this
folder: `C:\projects\person\.claude\worktrees\cars-cabins`, branch `cars/cabins`.

## The cars

| id | Car | Model | After | What the source model has inside | What it must look like |
|---:|---|---|---|---|---|
| 0 | Hatchback | mini | Fiat 500 (Nuova) | nothing | painted metal dash, ONE round dial pod behind a thin two-spoke wheel, a row of small switches, open shelf under the dash, thin vinyl seats, tiny lever and the levers between the seats |
| 1 | HotHatch | turbo | Ford Focus Concept (2010) | nothing | V-shaped centre stack with the screen on top, tall angular side vents, two deep tubes for the dials, small display between, sport seats |
| 2 | Sports | gt | Ferrari 458 Italia | complete, the best of all | big yellow tach in the middle, a screen on each side of it, controls on the wheel, no stalks, the bridge console |
| 3 | Muscle | v8 | Dodge Challenger (2008) | complete, plain | four round dials in one trapezoid hood, slab dash, big lever, wide seats |
| 4 | Rally | stage | Subaru Impreza WRX STI | complete | central tach, swept dash with a contrasting arc, bucket seats, hand brake |
| 5 | Van | cargo | Mercedes-Benz Sprinter | nothing | high dash with trays on top, lever on the dash, one seat and a bench for two, partition, ribbed load space |
| 6 | EV | volt | an electric saloon of no make | nothing | one slim display across, floating bridge console, flat floor, light trim |
| 7 | Sedan | executive | Mercedes-Benz S-Class | nothing | two wide displays under one hood, wood band, round metal vents, armchairs, a real rear bench with an armrest |
| 8 | Wagon | estate | Audi RS6 Avant | complete, coarse | digital dials, two stacked touch screens, wide flat vents, honeycomb sport seats, load space |
| 9 | SUV | trail | Land Rover Series III / Defender | complete, right-hand drive | flat metal bulkhead with a shelf, small dial binnacle, thin big wheel, three seats in front, long levers, bare metal floor |
| 10 | BoxTruck | boxtruck | a light box truck | the empty box | wide flat dash, large flat wheel, driver's sprung seat and a double one, engine hump, back wall with a window or none |
| 11 | CityBus | citybus | Etalon A079 | driver's place, seats, rails | driver's desk with rows of rocker switches, very big flat wheel, half door and partition, passenger seats and rails kept |
| 13 | Arco | arco | Lamborghini Countach LPI 800-4 | a wheel and little else | digital dials, portrait screen in a sloping console, hexagons, flap over the start button, square-quilted seats |
| 14 | Cuneo | cuneo | Lamborghini Countach LP500 S | nothing | one long rectangular box of many round dials, flat wide leather tunnel with an open gate, low seats with separate pads |
| 15 | Saetta | saetta | Lamborghini Gallardo (2004) | complete, coarse | two big dials under a hood, three small ones in the middle of the dash, square vents, open gate |
| 27 | Sora | sora | Honda NSX (1990) | rough seats | very low dash that flows from the door round the driver, big analogue cluster, console falling in one sweep |
| 28 | Regent | regent | Rolls-Royce Ghost | complete, right-hand drive | wood and thick leather, round chrome vents, a clock, three dials with a power reserve, thin wheel, column selector, rear armchairs |
| 30 | Vector | vector | Tesla Cybertruck | nothing | one flat slab across, one large landscape screen, no dials behind the squared wheel (speed on the screen), light bar, wide flat console |
| 31 | Summit | summit | Jeep Compass (2022) | complete, detailed | tablet screen above a slim vent line, digital dials, stitched band across, tall lever, five seats |

Not part of this: the street traffic of New York (`src/world/NyCars*`, never entered by the
player), motorcycles, and the bare truck frames of `assets/vehicles`.

## Whose files are whose

A session has ONE car and writes only these:

- `src/game/cabins/<Car>Cabin.inl`: the cabin; keep everything in `namespace <car>Cab`;
- `tools/vehicles/cabins/<file>.mjs`: what it takes out of the source model (optional);
- `assets/cars/<file>.glb`, `<file>-traffic.glb`: only through `cabin.mjs convert`;
- `docs/vehicles/cabins/<car>*`;
- Sports has its own converter, `tools/vehicles/prepare-gt.mjs`, and owns it.

Nobody runs `build.bat`, switches the branch, stashes, resets, pushes or edits anything else
here: nineteen sessions share the folder. A fault in a shared file is reported to the lead
session, not mended on the side. A session of its own needs no other worktree.

## Working

```
node tools/cabins/donor.mjs view <Car> build_cabins/<Car>/donor.png --from=dash   # the source model; list, --pick, --cut ...
node tools/cabins/cabin.mjs convert <Car>     # after changing tools/vehicles/cabins/<file>.mjs
node tools/cabins/cabin.mjs build <Car>       # ten seconds
node tools/cabins/cabin.mjs look <Car>        # nine pictures in seven seconds without the graphics card
node tools/cabins/cabin.mjs test <Car>        # must pass
node tools/cabins/cabin.mjs film <Car>        # the real game; two or three times in all, see below
node tools/cabins/cabin.mjs compare <Car>     # before | after
node tools/cabins/cabin.mjs commit <Car> "cars: ..."
```

`look` has the same eye points as the game, the true geometry, colours and dials, and it
leaves out triangles seen from behind just as the game does: a hole there is a hole in the
game. Any other eye: `--eye=x,y,z --at=x,y,z`, metres, y from the road. It does not show
materials, glass and shadows. `film` does, but there is one graphics card for everybody:
it takes its turn, waits for the card and leaves with code 75 when that takes too long.
Then go on with something else; if it never comes free, say so in the report and the lead
films it. The "before" pictures are taken by the lead into `build_cabins/<Car>/before`.

## The cabin

`src/game/cabins/OwnCabin.inl` says how a file is taken in, `CabinLive.h` what moves and
lights up. Set `kind` to `Own::Whole` and build everything, floor and bulkhead included;
`Own::OnFloor` keeps the shared floor and toe board, which leave gaps at the sills.

- Body space, metres: x right (the driver is on the LEFT, x about -0.36), y up, z forward;
  the road is `d.g`. Where he sits is fixed by `d.cab` (`src/vehicle/Locators.h`): `hip`,
  `wheelHub`, `wheelRot`, `wheelRadius`, the pedals. His eye is `hip + (0,.65,.05)`. The
  hands and feet go to these points, so build the seat, wheel and pedals round them.
- The rim (`m.steering`) is in its own frame: +X to the driver's LEFT, +Y up, +Z to him.
- Helpers: `patch`, `pad`, `disc`, `sweepArc`, `addCyl`, `addBox`, `lcdLegend`,
  `dialPrint::stroke`, `dialPrint::dialNumber`. Lit faces and print go to `m.glow`, bright
  metal to `m.metal`, one unit hand along +Y to `m.needle`, soft and hard trim to `m.cabin`.
  The inside of the doors belongs to `m.panel[PanelDoorL/R]`, it swings with them.
- Materials: `live.covers` ties a colour to a `Cover` (CarTrim.inl).
- Pieces of the source: `tools/cabins/hook.mjs` (read its head; the source looks the other
  way round). A right-hand-drive source: mirror the wheel and dials to the left, do not let
  lettering come out mirrored.
- `body(Design&)` runs after the outside is fitted: mend what is visibly wrong there against
  the real car, leave what is right.
- Examples to learn from and to match in quality: `src/game/ShidenCabin.inl`,
  `StallionCabin.inl`, `FalkeCabin.inl` (with parts of the source), `Luft75Cabin.inl`,
  `CometCabin.inl`, `KairoCabin.inl`, `MonarqueCabin.inl`, `RivieraCabin.inl` (all by hand),
  their pictures `docs/vehicles/*-geometry.jpg`, `*-seat.jpg`, `*-before-after.jpg`.

## Done means

1. The dash, wheel, seats, console, doors' inside, pedals, floor, roof lining, pillars and
   the space behind the seats are this car's own and read at once as the real one.
2. No holes to the outside from any of the nine views, nothing floating, nothing through
   anything else, the road well in sight over the dash from the driver's eye.
3. Rounded and layered where the real thing is: no bare boxes, no ruler-straight slabs
   unless the original is one. Seams, vents, switches, stitching, belts.
4. Speed and revs (or their place in an electric car), gear, fuel and the lamps are live and
   seen from the driver's eye. The lever moves where there is one.
5. No makes, badges or lettering of real brands, inside or out. No downloads.
6. Clean surfaces: dirt is another layer's work.
7. Not heavier than about 220 000 triangles for the cabin; the traffic model does not change
   unless the outside was wrong.
8. `cabin.mjs test` passes, the sheet of `compare` is in `docs/vehicles/cabins/<car>.jpg`
   (or the report says the card was never free), everything is committed with `cabin.mjs commit`.
