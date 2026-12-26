# Ray tracing (RTX)

An option over the ordinary renderer: sun shadows, lamp shadows, reflections, ambient
occlusion and one bounce of light, each with its own switch. Off, the picture is the same
as before it existed, pixel for pixel. On a card without ray queries the switches are
greyed out and the game draws as it always did.

**Turning it on.** "Ray tracing" on the display page of the game's settings (Off, Shadows and
mirrors, All light), the card «Трассировка лучей RTX» on the graphics page of the panel
(`` ` ``), the same row in the launcher's settings, or the command line. What the launcher or
the command line chose holds until the player changes the setting:

| | |
|---|---|
| `-rt off\|low\|high` | low: sun, lamps, reflections. high: occlusion and bounce as well |
| `-rtfx sun,lamps,refl,ao,gi` | any of the effects, for measuring (`gi` brings `ao` with it) |
| `-rtview 1..8` | what rays see: 1 shaded, 2 colour, 3 normals, 4 instances, 5 agreement with the depth prepass (green agrees, red is short, blue is long), 6 roughness, 7 a perfect mirror, 8 how far what hides the sun is |
| `-cam "x,y,z,x,y,z@hour#high"` | the rays of that picture alone, so one run gives the same place with and without |
| `-rtcycle` | every mixture of the effects in turn, for `-vkvalidate` |
| `PM_GFX_NO_RAYS=1` | plays a card without rays |

No quality preset turns rays on. They cost several milliseconds and half a gigabyte
(below), and a preset must not hand that to a player who only asked for "Ultra".

## How it works

**The world for rays** (`src/gpu/RayScene.*`). Rays meet the very vertex and index buffers
the rasteriser draws. The renderer walks everything opaque once more (`RenderPass::Rays`)
and hands over draws instead of drawing them: everything near, all round, and big things up
to 420 m, because a reflection looks behind the camera.

| | bottom level structure |
|---|---|
| buildings, roads, props, trees | built once for fast tracing, then compacted |
| dented cars | rebuilt with the quick build in the frames their buffer changed |
| people | skinned by a compute pass, refitted each frame, rebuilt every 48 refits, staggered; within 45 m |
| facade modules | one per size of opening, corners worked out on the GPU |

The top level is rebuilt every frame. Static building is rationed to 1.5 M triangles a
frame: a new district costs a few frames of missing reflections, not a hitch. Unused
structures go after 600 frames (people after 90).

**Cut-outs.** Leaves are traced as geometry with holes: each candidate hit reads the
texture's alpha. Only instances that have holes pay for it.

**Ray queries, not a ray tracing pipeline.** Every ray starts at a pixel of the depth
prepass, and there is one short material reader (`rtSurface`), not a shader per material. In
that case a pipeline brings a shader binding table and a second way to bind everything, and
nothing back: its strength is sorting hits between many different shaders. This was chosen
on those grounds; a pipeline was not built to compare with.

**The passes** (`src/render/RtEffects.*`, `shaders/rt_trace.hlsl`), one ray per pixel each:

* *Sun*: a ray to a random point of the sun's disc. Only the farthest shadow cascade is
  still drawn, for what has no prepass (rain, water, grass).
* *Lamps*: one lamp out of all that reach the pixel, chosen by its share of the light. The
  result is a ratio, light that arrives over light that was sent, so lamp shading is
  untouched. Lamp fittings are masked out: a lamp does not stand in its own light.
* *Signs and shop windows* are lamps too since 2026-12-26 ([LIGHT.md](LIGHT.md)), so they cast
  shadows here. Their glowing meshes carry `RayLamp`: the bounce does not count their glow a
  second time, a mirror still shows it. Shop windows are left to the bounce, which finds the
  lit room behind the glass by itself.
* *Reflections*: by the roughness of the surface, up to 0.36. Rougher surfaces keep the
  environment map. Screen-space reflections are off meanwhile. The film on wet roads is
  smoother in this mode: it was authored for a mirror that ignored roughness.
* *Ambient*: one ray is both occlusion and bounce, as a ratio to the open sky's light.

**The denoiser** is our own (`shaders/rt_denoise.hlsl`): the last frames are found again
through the camera's motion (a mirror's through the point it shows), checked against the
plane of the surface and clamped to the neighbourhood, then a blur of 3 to 5 steps whose
width follows the measured noise. TAA runs on top as before.

NVIDIA's NRD would handle rough reflections and moving objects better, and DLSS Ray
Reconstruction better still. Both come as NVIDIA's own SDKs with their own licences and are
not in this repository; nothing here needs them.

## What to know

* The old shadow maps look only about 40 m towards the sun near the camera
  (`back = radius + 40` in `Shadows.cpp`), so sunlight leaks past taller buildings. Rays do
  not, so some walls that were lit are now in shade. The rays are right.
* What a ray sees is a simplified material: no relief, no decals. Car glass is not in the
  ray world, and neither are smoke, rain, water and grass blades.
* Moving people and cars have no motion vectors, so the history of their shadows relies on
  the neighbourhood clamp.
* Texture detail in a reflection comes from the triangle's own density of texture
  coordinates. Assuming a metre per tile turned billboards into one flat colour.

## Checked

* RT off against the build before it: difference 0.000 at the plaza view.
* `-vkvalidate`: `messages 0` with rays off, with sun and reflections, with everything (Times
  Square on a rainy night, the Village by day), without ray support, and with `-rtcycle`.
* Shimmer, fixed camera, share of pixel values that change by more than 8 between frames:
  rainy night 0.62 % with rays and 1.85 % without, day 2.00 % and 2.11 %.

## Cost

RTX 5070, 1600x900, `-quality ultra`, MSAA 4×, an avenue on a rainy night, time of the card alone
(measured 2026-12-26 with `tools/light/cost.sh`, how is in [LIGHT.md](LIGHT.md)):

| rays | card, ms |
|---|---|
| off | 5.8 |
| low | 8.3 |
| high | 10.0 |

## Pictures

Left without rays, right with everything on.

![Wet street at night](rays/night.jpg)
![Wet street by day](rays/rain.jpg)
![The Village, day and night](rays/village.jpg)
![While running, every other frame](rays/motion.jpg)
