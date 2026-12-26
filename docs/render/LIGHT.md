# Light of the street: plan and results

Asked for on 2026-12-26: make the light we have better, connect the rays, and show the
picture before and after both. The place is New York on a rainy evening, the picture on the
first page of the repository.

## What was wrong

Looked at in `build_light/shots/before`, the same camera as `launcher/public/ny-1.jpg`:

1. **What glows does not light.** Neon, lit letters and shop windows were bright surfaces and
   nothing more. The pavement two metres under a red sign was black. One lamp of seven metres
   stood in for all the shops of a street.
2. **32 lamps for everything.** Street lamps, headlights and events shared them, so there was
   no room for signs.
3. **White signs burn out.** A lit board was as bright per metre as a neon tube, and the name
   on it could not be read through its own glow.
4. **No light in the air.** In rain and haze a street lamp was a dot on a pole.
5. **Reflections in dashes.** Without rays a wet street showed signs and windows cut into bars
   as wide as the stride of the search.
6. **Rays were there and nobody saw them.** The launcher had a switch, the game's own settings
   had none, and the bounce met neon tubes by chance: sparkle instead of light.

## Stages

| | what | where |
|---|---|---|
| 1 | Every few metres of glowing wall become a lamp: as strong as the glass is large and bright, facing the way it faces. The strongest 28 near the eye burn, the weakest fade, nothing pops | `src/world/SignLights.*`, `NewYorkRender::addSignLights` |
| 2 | Room for 64 lamps | `kMaxLights`, `PM_MAX_LIGHTS` |
| 3 | Lit boards dimmed to where their names can be read | `NySignsFront`, `NySignsBlades` |
| 4 | Lamps seen through the air: cones, breath of colour, beams | `shaders/lamphaze.hlsl`, `Renderer::drawLampHaze` |
| 5 | Screen reflections find the exact place they hit, and wet ground draws a light out a little towards the eye | `PSReflections` in `shaders/post.hlsl` |
| 6 | Rays: signs cast shadows, and their light comes back off the walls. A sign is asked by name, so its glow is not counted twice | `rt_trace.hlsl`, `RayLamp` |
| 7 | "Ray tracing" in the game's own settings | `Opt::Rays` |
| 8 | The same views before, after, and with rays; frame time | `tools/light/shots.sh`, `tools/light/cost.sh` |

Rays stay off until asked for: they cost milliseconds and half a gigabyte
([RAYTRACING.md](RAYTRACING.md)).

## Decisions worth knowing

* **Neon lights less purely than it looks.** An eye in coloured light takes much of the colour for
  white; the picture has no such eye, and with the tube's own colour a whole street went green.
  The lamp of a sign is mixed 45 % with grey, shop windows are left as they are.
* **A lamp's glow in the air has a ceiling.** Close to a headlight the sum runs away into a white
  wedge over the car's own front.
  A beam that lies along the street has a lower one than a lamp overhead: seen from the side
  at arm's length, its cone was a white wedge over the car it came from (2026-12-26).
* **t6 holds the light of the rays through the whole scene pass.** Water and particles borrow the
  slot for the depth of the prepass and give it back (`Renderer::bindTracedLight`). They used to
  leave it empty; the first smoke drawn between solid things, a car's exhaust, turned everything
  drawn after it black: all the people and the traffic, with rays only (2026-12-26). Smoke is
  drawn after everything solid now.
* **Headlights look ahead.** They are aimed at the road ten metres off and fall away softly from
  the middle. Aimed three metres off with a wide even cone they burnt the asphalt at the bumper
  white and lit nothing beyond.
* **Reflections are smeared in even steps, without noise.** That pass comes after the temporal
  smoothing: noise there stays on the picture as a mesh of dots.
* **Signs cast no shadow without rays.** A shadow map each would cost more than the light. So under
  an awning the pavement is a little too bright; with rays it is not.
* A lamp near a known one (within 0.9 m) is its bulb and is not added again.

## Cost

RTX 5070, 1600x900, `-quality ultra`, the avenue in the rain, 2026-12-26. Time of the card alone,
the tenth part of the frames that nobody disturbed (other programs shared the card; the lower
quarter agrees within 0.15 ms). All five were taken in turn within one run.

| | card, ms | more than the row above |
|---|---|---|
| before | 3.7 | |
| signs and windows light the street | 4.3 | +0.6 |
| and lamps glow in the air | 5.8 | +1.4 |
| and rays, Shadows and mirrors (`low`) | 8.3 | +2.5 |
| and rays, All light (`high`) | 10.0 | +1.7 |

The whole frame took 12 to 14 ms in every one of them: there the processor is what is waited for.
The glow in the air is off in the presets Low and Medium ("Light in the air" in the settings).

## Pictures

Left before, in the middle now, right now with rays.

![The avenue in the rain](light/avenue.jpg)
![The theatre on the corner](light/marquee.jpg)
![Across the crossing](light/corner.jpg)
![A dry night](light/night.jpg)

## How to look

```
bash tools/light/shots.sh build_city after wet                    # one preset
RT="off high" bash tools/light/shots.sh build_city after wet      # every view twice in one run
bash tools/light/cost.sh build_city now                           # milliseconds, all in one run
```

`-nosignlight` and `-nolamphaze` take stages 1 and 4 out again. A view of `-cam` may end in
`#off`, `#low` or `#high` to choose the rays for that picture alone.
