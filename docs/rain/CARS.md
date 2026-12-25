# Cars in the rain (stream 3)

What a car does with the water of `StreetWater`, and where it is written.

| what | where |
| --- | --- |
| what so many millimetres do to a tyre: wedge, floating speed, drag | `src/vehicle/TyreWater.h` |
| the same in the chassis, per wheel (`setWheelWater`, `WheelState::afloat`, `waterDrag`) | `src/vehicle/Chassis.cpp` |
| reading the field ahead of a wheel, pushing it out of the way, the grip without puddles | `src/game/CarWater.*` |
| traffic: speed, gaps, planned braking on the wet | `Traffic::brakePlan`, `brakeMost`, `think` |
| traffic's wheels in the field, the puddle its driver sees | `src/game/TrafficWater.cpp` |
| spray on the body, distances the drops have run, the wipers' clock | `src/game/BodyWater.h` |
| drawing it: beads, runs, spray, swept glass, blades | `src/game/CarRain.*`, `shaders/car_rain.hlsl` |

## Order in a frame

`StreetWater::update`, then for the player's car `feel` (depth per wheel), the chassis,
`push`; then `Traffic::update` and `Traffic::wade`. `hits()` is complete after that.

## Things to know

- **The same water once.** Cars get `gripWithoutPuddles(weather)`, not
  `Weather::traction()`: the wet film, ice and snow stay in the number, the puddles are
  felt wheel by wheel. The walker still gets `traction()`.
- The depth is read just past what the wheel itself has pushed away. Read under the wheel
  it depends on the frame rate.
- A long frame is pushed in pieces of 0.25 m (`carwater::roll`), so 30 Hz throws what
  144 Hz does. A fast wheel makes several hits a frame.
- `WaterHit::who`: 9000 the player's car, 1000 + index a traffic car (the index is good
  for that frame only).
- A wheel that spins on the spot throws nothing: a push of kind `Tyre` needs length.
- The rough term for the sea in `Chassis.cpp` (`m_waterY`) is as it was, for fording.
- `shaders/car.hlsl` is drawn by nobody (only `CarBodyModel`, which is not in the build):
  real cars go through `ground.hlsl`. So the drops are a layer of their own over it,
  after `flushGlass`, and nothing at all is drawn on a dry day.
- Tests: `tests/car_rain.cpp`.
