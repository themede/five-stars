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
5. **Rays were there and nobody saw them.** The launcher had a switch, the game's own settings
   had none, and the bounce met neon tubes by chance: sparkle instead of light.

## Stages

| | what | where |
|---|---|---|
| 1 | Every few metres of glowing wall become a lamp: as strong as the glass is large and bright, facing the way it faces. The strongest 28 near the eye burn, the weakest fade, nothing pops | `src/world/SignLights.*`, `NewYorkRender::addSignLights` |
| 2 | Room for 64 lamps | `kMaxLights`, `PM_MAX_LIGHTS` |
| 3 | Lit boards dimmed to where their names can be read | `NySignsFront`, `NySignsBlades` |
| 4 | Lamps seen through the air: cones, breath of colour, beams | `shaders/lamphaze.hlsl`, `Renderer::drawLampHaze` |
| 5 | Rays: signs cast shadows, and their light comes back off the walls. A sign is asked by name, so its glow is not counted twice | `rt_trace.hlsl`, `RayLamp` |
| 6 | "Ray tracing" in the game's own settings | `Opt::Rays` |
| 7 | The same views before, after, and with rays; frame time | `tools/light/shots.sh` |

Rays stay off until asked for: they cost milliseconds and half a gigabyte
([RAYTRACING.md](RAYTRACING.md)).

## How to look

```
bash tools/light/shots.sh build_city after wet                    # one preset
RT="off high" bash tools/light/shots.sh build_city after wet      # every view twice in one run
```

`-nosignlight` and `-nolamphaze` take stages 1 and 4 out again. A view of `-cam` may end in
`#off`, `#low` or `#high` to choose the rays for that picture alone.
