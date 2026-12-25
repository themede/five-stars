# Rain in the air: drops, landings, thrown water, sound

Stream 2 of [PLAN.md](PLAN.md). Files: `src/world/Weather.*`, `src/world/SplashFx.*`,
`shaders/weather.hlsl`, `src/audio/Mix.*`, `src/audio/Output.cpp`; in `src/main.cpp`
the blocks marked `// rain: sky`.

## Falling

- A drop is drawn as wide as it is, never thinner than a pixel, and what the width
  gains the strength gives back. Thick streaks can only come back by breaking this.
- `rainStreak` is the exposure in seconds, not a length.
- Three depths: a small dense box round the camera (`closeShare`, `closeRadius`), the
  big box every other particle uses, and five shells from 11 to 76 m drawn by one quad
  (`farRain` in the shader). The shells ask the prepass what stands nearer.
- Drops are lit by the sky they show and by every lamp, strongest looking into it.

## Landing

One particle a landing, kind 8. The shader works out seven droplets on ballistic arcs
from its age alone, so a landing costs the processor nothing after it is born.

| `Landing` | When | Looks like |
| --- | --- | --- |
| `Dry` | no film | a flat burst |
| `Wet` | film, less than 0.9 mm | a cup and droplets |
| `Water` | `StreetWater::depthMM` over 0.9 mm | the same, a jet after it, a ring (kind 4) |
| `Roof` | shelters, crates, cars | a low mist |
| `Ice` | below 1 C, and hail | droplets only |

The box round a cone or a turned crate is mostly air at its lid. Small ones take the drop
and show nothing; broad ones show it only in the middle.

Drips: shelters that hang 1.9 to 9 m over the ground drip from their lips by themselves,
trees through `addDripCrown`, anything else through `addDripEdge`. They fill in the rain
and run dry in a couple of minutes after it.

## Thrown water

`SplashFx::update` reads `StreetWater::hits()` once a frame, after every push. The shares
of the parcels add up to the litres of the hit, at any cap. A new source needs nothing
here: push, and it splashes and sounds.

`-splashdemo` with `-puddles 1` sends made-up wheels and a shoe through the wettest place
near the start and points the camera at it; `-splashdemo 2` is the shoe alone, close up.

## Sound

`RainHeard` says what the rain falls on as heard from the camera: roof, car, puddle, or
only drips. Shoes and bodies are `AudioMix::splash`, all tyres together are one loop
between `beginHiss` and `endHiss`, in litres a second, so it does not depend on fps.

## Tests

`tests/rain.cpp`, `tests/splash_fx.cpp`, `tests/audio_mix.cpp`, `tests/audio_out.cpp`.
