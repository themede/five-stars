# The sound of the engines

Every car has an engine of its own to the ear (2026-12-26). No recordings: all of it is
computed while it plays. Files: `src/audio/EngineVoice.*`, test `tests/engine_sound.cpp`.

## Hear it

```
node build_drive/cc.mjs build_drive/engine_sound.exe tests/engine_sound.cpp src/audio/EngineVoice.cpp src/audio/Output.cpp src/audio/Mix.cpp src/audio/Hearing.cpp src/vehicle/Drivetrain.cpp src/vehicle/Engine.cpp -- -wav build_drive/sound
```

The folder has to exist. It gets one file a car (`03_Muscle.wav`: ticking over 1.5 s, pulling
through the gears 5 s, pedal up 1.5 s, driven by the powertrain of the game),
`all_in_a_row.wav` (three seconds each, in the order of `CarKind`) and
`muscle_street_seat_free_pipe.wav` (one car from the street, from the seat, with a free pipe).
Without arguments it is the test; `-table` prints a line a car.

## In the game

```cpp
EngineVoice voice;                                      // one, for the player's car
const Engine& e = carplay.car().pt().engine();
voice.fit((int)kind, e.spec());                         // every frame; free unless the car changed
earMix.setEngine(e.audio(), pos, &voice, inside, loud); // before earMix.update()
```

- `inside`: 0 the street, 1 the driver's seat. Lower, duller, about 4 to 12 dB quieter.
- `loud`: 0 as sold, 1 a pipe with nothing in it: louder, brighter, more shots. Meant for an
  exhaust as a tuning part.
- Without a voice `setEngine` is what it was: one plain four for everybody.

A change of car fades in 50 ms by itself. `kOwnEngine` in `Output.cpp` is how loud it all
stands against the rest of the mix.

## How it is made

1. **Cylinders.** Each one pushes a pulse into its own exhaust at its own angle. A cross plane
   eight fires evenly but unevenly in each pipe, hence the burble; a flat plane one is two
   fours; the boxer has one long pair of headers; the odd ten fires at 90 and 54 degrees; the
   rotary has three faces to a rotor. No two firings are quite alike, and at idle some miss.
2. **The pipe.** The pulse runs to the end and part of it comes back (a delay line a pipe), a
   strong wave steepens, the silencer takes the top off, two resonances give the car its vowel.
3. **The rest.** Intake, valve gear, a diesel's knock, turbo and dump valve (or the flutter of
   a car without one), blower, straight cut gears, a cooling fan, a second cam, the starter.
4. **Shots.** Those the physics count (`EngineAudio::pops`: limiter, late fuel), a burp on an
   upshift, and crackle for two seconds after the pedal comes up.
5. **Electric.** Whines tied to the turns of the rotor, the inverter, and for one car a note
   played on purpose. They follow speed and current, driving or braking. Silence at rest.
6. **Level.** On a change of car the voice runs through its own revs once, unheard (about 4 ms),
   and evens itself out, so that it swells with the revs whatever its pipes favour.

What a car is made of is a row of `kCar` in `EngineVoice.cpp`; the meaning of each number is at
`EngineTone` in the header. `level` is the loudness at the top, everything else is character.
Anything outside the fleet (motorcycles, lorries) is read off its `EngineSpec`.

## The engine you hear and the engine that drives

The physics know seven kinds of engine; `kOwnEngines` (below) gives each car of the fleet its
own cylinders and revs on top of them. The sound uses the engine that car really has, at the
revs of the physics, so it agrees with the tachometer. Raise the limiter there and the sound
follows.

## What is measured

The note stands where cylinders x revs put it (within 0.6 %), level follows pedal and revs, no
clipping, no DC, no clicks between blocks or at a change of car, electric cars have nothing
where a firing would be, all 32 differ (the two closest, Muscle and Stallion, by 3 dB a third
of an octave), one engine costs under 0.5 % of a core.

## What is not

- **Nobody has listened to it.** It was made by numbers and by pictures of the spectrum. Whether
  a car sounds like a car, and like that car, only ears can tell. Start with `all_in_a_row.wav`.
- The balance against tyres, wind, city and music in the game.
- There is no sound of tyres rolling, so at speed an electric car is quieter than it should be.
- Other cars on the street are not made by this: they have voices of their own in `CityVoicesRoad`.

## The engine under the voice

A car of the fleet used to run on its base's engine: every supercar was a twin turbo V6
that stopped at 7000. `kOwnEngines` in `src/vehicle/Drivetrain.cpp` now gives seventeen of
them their own cylinders and rev limit. Power is kept (gears, friction and flywheel are
scaled with the revs), so top speed is what it was; the ones that breathe by themselves
have no turbo to wait for and pull best at 70% of their revs, which takes about a second
off their sprint. `autoGear` lets an engine that lives above 7000 up there before it
changes gear. Check with `tests/veh_handling.cpp`, `tests/car_tuning.cpp`: a very strong
rear drive car needed a softer bar at the back to stay catchable.

## The road under it

`AudioMix::setRoad(speed, pos, inside)` every frame for the player's car: tyres on asphalt
(with the speed) and torn air (with its square), one loop, `roadSample` in `Output.cpp`. It is
what an electric car sounds like above sixty. From the seat it is about 4 dB quieter and only
the low part is left. At full gas a V8 stands 12 dB over the road at eighty. Nothing in the
air, nothing when it stands. Test: "the road" in `tests/engine_sound.cpp`, `-table` prints it.
