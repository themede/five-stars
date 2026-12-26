# Getting in, getting out, sitting down

## Keys

- **F** by a car: walk to the door, open it, step in, shut it. In the car: out again.
- **F** by a bench or a cafe chair, with no car nearer: sit; **F** or a movement key: stand up.
- **J**: hail the yellow cab; by the cab: get in; at the end of the ride: pay and get out.
- F again, or a movement key, while still on the way to the car: change of mind.

## Where things are

| File | What it does |
|---|---|
| `src/anim/VehicleEntry.*` | the climb in and out: feet, hips, hands, the door's angle |
| `src/game/DoorWalk.*` | the walk round the car to the door; what blocks a door or a place to stand |
| `src/game/CarPlay.*` | picks the door, owns the driver's pose, hands it back to the gait |
| `src/game/CrashDoor.h` | which door of a crash engine vehicle (`-newcar`) is the driver's |
| `src/anim/SitDown.*` | turning the back to a seat, sitting, standing up |
| `src/game/SeatUse.*` | benches, cafe chairs and the passenger's seat of the cab |

If the driver's door has no room to open (a wall, a car parked too close) the
far door is used, and the body slides across. If both are blocked the player
stays outside; somebody already inside always gets out by the roomier side.

`CarPlay::m_driverPose` is still read for 0.26 s after the climb out, by
`handOver()`. Nothing else may write to it then: it once held the seated pose,
and the player flashed back into the seat.

## Time waits for the limbs

The move is written once, for a middling body and a car of a usual height. The
rest is made to fit in `VehicleEntry::update`:

- A frame in which a hand, a knee or a foot would go faster than `kLimbPace`
  (6.9 m/s) or be set going harder than `kLimbPush` (250 m/s2) is worked out
  again with less time in it, up to three times. A short person therefore takes
  a little longer over the sill of the SUV, and nothing else changes.
- The hips are led by both feet; when the foot still in the car lets go, they
  come after the other one at `kHipPace` (3.9 m/s) and not in one frame.
- The door follows the last foot in, so it is never further off than it must be.
- `doorHold`: where the pull of a door is lower and further than an arm goes
  (bus, lorry), it is held higher up and nearer, by as little as will do.

## The hands on the wheel

`src/anim/WheelHands.h` knows where both hands are on the rim, `Seated` puts the
arms there and `CarPlay` turns the rim by the same angle, the car's own steering
angle (`kRimLock`: 2.6 rad to a side).

- A hand holds the rim and turns with it, from a quarter to three (`kHome`).
- Before its arm runs out it lets go, comes round and takes the rim again, while
  the other one holds. Never both at once. The faster the wheel, the faster that.
- On the way back to straight the rim runs through the hands.
- A wheel held still gets both hands back to a quarter to three, one by one.
- The fingers open for a hand that is off (`HandCue::loose`).

Look at it: `-village -vehicle 20 -car -cockpit -cockpitlook 0,-30 -keys
"n1.4,d1.0,n0.7,a1.3,n0.8"`; from beside the driver, `-cockpitlook
"-62,-14,.62,.62,.30"`. Tests: `tests/wheel_hands.cpp` (all cars, three heights,
15 to 144 Hz), `tests/seated_pose.cpp`, `tests/hand_pose.cpp`.

## Looking at it

`-entrydemo <from>[,<view>[,<kind>[,<height>[,<drive>]]]]` presses the keys and
holds the camera; the list is in `src/game/EntryDemo.h`. With pictures:

    person.exe -entrydemo 5,4 -shot 10 -sequence -nohud

Look at every second frame around a hand-over: a flash of a tenth of a second
does not show on a sheet of every tenth.

## Tests

- `tests/vehicle_entry.cpp`: all 32 cars and the crash engine's seven bodies, both
  doors, three heights, 30/60/144 Hz.
- `tests/sit_down.cpp`: bench and chair, three heights, 30/60/144 Hz.

Some limits are wider for crash engine vehicles and for a person of 1.55 m: the
hand may be 14 cm from the handle, a joint may move at 9.6 m/s.

## Known limits

- A bus has no climb: the player walks to the front door and is cut to the seat.
- The cab has no driver figure and no rear door; the front passenger seat is used.
- The cab's four stops are set by hand in `main.cpp`, on 7th Avenue.
- Passers-by walk through the standing cab: the crowd does not know of it.
- A car body from a user's own model has no door of its own to open.
