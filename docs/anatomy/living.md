# Living bodies: soft flesh and living skin

Branch `claude/anat-living-a007c7`, from `anat/base` cbc1bb2. 2026-12-25.

| Part | Files |
|---|---|
| Soft flesh | `src/anim/SoftFlesh.*`, `softFlesh()` in `shaders/living.hlsli` |
| Living skin | `src/game/SkinState.*`, `livingSkin()` in `shaders/living.hlsli` |
| Skin light (step 0) | `shaders/pbr.hlsli`, `shaders/skinned.hlsl`, `src/render/Textures.*` |
| Tests | `tests/soft_flesh.cpp`, `tests/skin_state.cpp` (build lines in their headers) |
| Pictures | `docs/anatomy/proof/living/` |

## Step 0: the skin light of 4dbd804 is kept

Only `shaders` and `src/render` were taken. By day it is clearly better: the orange glow in the corner of the eye and under
the jaw is gone and the cheek has form. By night the two are nearly equal (`1_light_old_new.jpg`: old left, new right).
No cost could be measured, see below.

## Soft flesh

Eleven zones: belly, two each of breast, buttock, thigh, upper arm, cheek. Each is a mass on a damped spring, hung on one
bone and driven only by how that point moves in the world, so steps, landings, falls and blows need no code of their own.

* **How much.** From `FigureShape` (fat, muscle group), sex, how firmly clothes hold (`hold`) and optionally `tense` per
  muscle group. 3 Hz is a heavy belly, 9 Hz a muscle. The `Kind` table in `SoftFlesh.cpp` holds the numbers. `ride` there
  (belly and breast 1, buttock .9, thigh .55, arm .40, cheek .14) is there because limbs and head are thrown about harder
  than the trunk: without it arms and cheeks sat at their limit during a run.
* **Steady.** The step is the exact solution of the spring, not an integration. A jump of more than 18 m/s in one frame, a
  frame longer than .25 s or the first frame resets it. Travel is softly limited (belly 34 mm); the packed range is 48 mm.
* **One place for every pass.** `skin()` in `common.hlsli` applies it, so scene, prepass, shadow, cloth and ray tracing
  agree and clothes move with the skin. Zones are found from the bind position; no new vertex data.

| Measured | |
|---|---|
| swing at 15 / 144 fps against 60 | .949 / 1.0025 |
| very stout belly, bodybuilder, in the test | 23 mm, .02 mm |
| tense against slack muscle | .17 |
| still after | 2.6 s |
| 200 000 wild uneven frames | always a number, never past .97 of the limit |
| worst stretch of the surface (1 is a fold) | .73 |
| landing recorded in the game, stout belly | 25 mm down, 19 mm back, almost still in .5 s |

## Living skin

`SkinState` eases slow numbers 0 .. 1 towards what the body goes through; the shader makes colour, shine and relief of them.
Hits are not an input: nobody flashes red.

| Shows | Comes from |
|---|---|
| blush: cheeks, nose, ears, then neck and chest | effort, core heat; cold air and shame on the face alone |
| pallor, bluish lips | cold skin, fear, blood loss; cold core |
| sweat: film, drops, then runs | `BodyHeat::sweat`, effort; rain and the sea wash it off |
| goosebumps, in the normal only | cold skin, fear |
| tan, five regions, paler under clothes | sun, shade, `skinCover(outfit)`; browns in weeks, fades in weeks |
| veins on the arms | little fat and trained arms, more with work and heat |

The maps were painted with a tan of .35 (`kPaintedTan`), so at that value the shader changes nothing. Colour is absorbed
(`exp(-soak)`), not painted over, and scaled by how light the skin is, so that dark skin should not turn grey or pink.

## Data

64 bytes a person behind the bone palette: `gFlesh[3]` (eleven offsets, 10 bits an axis, and a switch) and `gSkinLook`
(16 bytes). All zero means off. The player always has it; people within 18 m of the camera do; the rest pay nothing.

## Cost on the graphics card

Below what could be measured. Face close-up, vsync on, six runs each with everything off and with everything on (figure 7,
all effects). The card's clock and the other sessions move single runs by a factor of two, so the best run of each is compared:

| ms, best run | shadow cascades | prepass | scene |
|---|---|---|---|
| off | 1.216 | .381 | 1.236 |
| on | 1.074 | .369 | 1.188 |
| light before step 0 (two runs), living off | 1.075 | .356 | 1.088 |

"On" is not really cheaper; that is the noise. In the last three pairs, measured against a pass that draws no people, "on" had
the dearer scene in two and the cheaper one in the third. Settle it on a quiet card before giving it to more people.

## Looking at it

    -figure 0..7          the player's flesh hangs like that Figure's (the mesh does not change)
    -living spent         or cold, afraid, calm, or blush=1,sweat=.5,veins=1,tan=.8 : holds the skin so
    -noliving             both off for everybody

## Wiring

Changes in files of others, all small:

* `shaders/common.hlsli`: two fields at the end of the bone buffer, the include, one line in `skin()`.
* `shaders/pbr.hlsli`: the static `gFlesh` became `gFleshN`, the name was needed for the buffer.
* `src/render/Renderer.*`: `setBones(..., const FleshPose* = nullptr, const SkinLook* = nullptr)` and the buffer.
* `src/main.cpp`: `heroLiving`, `crowdLiving`, the three flags, both `setBones` calls. A game day is 1440 s.
* `src/anim/BodyShape.h`, `forge/lib/anatomy/anatomy.h`: the struct is now **`FigureShape`**. `src/touch/BodyShape.h`
  already had a `pm::BodyShape` and the game includes both. Branches that use the old name (Fitness, Carriage) must rename.

To do when the branches are joined:

* **New body mesh:** the zone table (`fleshPlace` and its twin in `living.hlsli`) and the heights in `livingSkin()` are places
  of today's bind pose. If the new one differs, move them; `soft_flesh` compares the two tables.
* **Fitness:** give its shape to `LivingBody::be()` when it changes. Now the shape is guessed from height, mass and age.
* **Tense muscles:** pass them as `tense` to `fleshBody()`. Nothing gives them yet.
* **Passers-by** have no `BodyHeat`: `skinInAir()` guesses from air, effort and `fleeTimer`.
* `shame` has no source yet. No sliders were added to `DevPanel`.

## Not done, not seen

* Not looked at in the game: a blow, a driver, passers-by close up, dark complexions.
* Tan has straight T-shirt borders by region, not by the outline of the garment.
* A new game day of tan is not saved with the game.

Found on the way, older than this branch: the hem of `tank` on the woman follows her arms when she lifts them; a seam at the
wrist; a bright orange line on the lower eyelid at night.
