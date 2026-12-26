# Stream `flow`: traffic that thinks

Branch `claude/ny-flow-dc060a`. Everything goes through one door, `src/game/Flow.h`.
`Flow::enabled = false` gives the traffic as it was before; without a plan set on the `RoadNet`
and with `Traffic::cfg.thinks` false every changed file behaves as it did.

## What there is

| File | What it does |
| --- | --- |
| `src/world/FlowLights.*` | A `SignalPlan` for `RoadNet`: one common cycle, offsets that carry a green along an avenue, greens shared by queue, a left arrow when somebody could not get over, a start for people, all-walk at three corners, an officer's pattern. Each cycle is decided one ahead, so `lightRemaining` is the truth for whoever is crossing. |
| `src/game/FlowRoute.*` | Which way may follow which, which left turns are not allowed, and A* over ways with what each has cost lately. A street counts as jammed only for what goes beyond one red more than usual; pricing every bad red made drivers zigzag, and doubled the long waits. |
| `src/game/FlowPilot.*` | An errand for every driver by the hour, a way to it, the lane for the turn after the next, another way when it stands ahead. |
| `src/game/FlowKerb.*` | Looks for a place, backs in, goes round the block, stands in the second row; cars that pull out join the traffic. Up to three drivers at a time are asked over to a free place in sight of the player, or nobody would ever be seen to park. |
| `src/game/FlowNarrow.*` | Two directions through one lane, in turns: past a lorry, a wreck, cones. |
| `src/game/FlowJam.*` | Walks every queue to its head and its cause; tells the router; sends an officer; undoes a locked junction. |
| `src/game/FlowCrash.*` | After an accident: onlookers, police, cones and flares, the tow lorry, the road given back. |
| `src/game/FlowBus.*` | Headways by the hour, people at the stops, buses that bunch and hold, a bus lane by day. |
| `src/game/FlowBike.*` | Cyclists and couriers in the strip beside the parked cars. Only where there is one: less than 1.4 m and nobody rides. |
| `src/game/FlowFare.*` | People who hail a cab, cars ordered by telephone, passengers set down. |
| `src/game/FlowSchool.*` | The school bus with its red lamps: both sides stop. |
| `src/game/FlowCabby.*` | The driver of the player's cab: five characters, remarks on what happens, stories. |

In `Traffic`: `TrafficOrder` (what the above ask of a car), left turns that yield to oncoming cars and
wait for their gap inside the junction, crossings shared by the lane instead of the whole width, lane
changes that need road to happen in. In a street with one lane the driver who turns left is let over
after about seven seconds, since everybody behind stands as long as he does.

## How it is measured

`tests/flow_measure.cpp [seeds] [seconds] [fps] [threads] [place]`: the whole street at six places and
hours, with buses, services, walkers on the crossings and a called cab. `WHY=1` says what the first car
of every queue waits for, `TELL=1` lists each crash and long wait, `TRACE=<car>[,<car>]` prints a car's
approach, `FLOW_WITHOUT=lights,manners,routes,kerb,jam,crash` leaves a part out, `FLOW_ASLEEP=1` leaves
out all of it. `tests/flow_base.cpp` is the same against the code before this stream (needs the old
headers and library). `tests/flow_parts.cpp [seconds]` hunts for faults in each part alone.

The older tests (`traffic_flow`, `city_service`, `drivers_*` and so on) run with this stream switched
off. They prove that nothing old broke; they say nothing about the new behaviour.
