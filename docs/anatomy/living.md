# Living bodies: soft flesh and living skin

Branch `claude/anat-living-a007c7`, from `anat/base` cbc1bb2. 2026-12-25.

| Part | Files |
|---|---|
| Working muscles | `src/anim/MuscleWork.*`, `muscleBulge()` in `shaders/living.hlsli` |
| Soft flesh | `src/anim/SoftFlesh.*`, `softFlesh()` in `shaders/living.hlsli` |
| Living skin | `src/game/SkinState.*`, `livingSkin()` in `shaders/living.hlsli` |
| Skin light (step 0) | `shaders/pbr.hlsli`, `shaders/skinned.hlsl`, `src/render/Textures.*` |
| Tests | `tests/soft_flesh.cpp`, `tests/skin_state.cpp`, `tests/muscle_work.cpp`, `tests/save_load.cpp` (build lines in their headers) |
| Pictures | `docs/anatomy/proof/living/` |

## Step 0: the skin light of 4dbd804 is kept

Only `shaders` and `src/render` were taken. By day it is clearly better: the orange glow in the corner of the eye and under
the jaw is gone and the cheek has form. By night the two are nearly equal (`1_light_old_new.jpg`: old left, new right).
Its own cost was not separated from the rest.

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
| tan, five regions, paler under clothes, saved with the game | sun, shade, `skinCover(outfit)`; browns in weeks, fades in weeks |
| veins on the arms | little fat (`FigureShape`) first, then trained arms, work and heat |

The maps were painted with a tan of .35 (`kPaintedTan`), so at that value the shader changes nothing. Colour is absorbed
(`exp(-soak)`), not painted over, and scaled by how light the skin is, so that dark skin should not turn grey or pink.

Veins are nineteen fixed lines per arm after the usual plate of superficial veins (cephalic, basilic, median cubital, branches),
shifted a little per person. Sweat and rain are one thing for the skin: a patchy film, drops that fade before they are finer than
a pixel, runs that follow the slope of the surface and never go uphill. Skin gets 7 % darker in rain, cloth 32 %.

## Working muscles

Twenty bellies (`BellyPlace`), each with a pull of 0 .. 1 found from the pose: the moment that weight, load and acceleration put on
the joint, over what such a person can hold. `m_open` and `m_bend` add what throws a limb (Hill), the shank's own inertia drives the
thigh in the air. Thickness follows the pull along a saturating curve, tense muscles also tremble less as flesh. Strength and size of
the swelling come from `FigureShape`; body mass and height scale the legs.

| Measured in `muscle_work` | |
|---|---|
| a blow at 20 / 30 / 144 fps against 60 | 1.00 / 1.007 / 1.003 |
| front of the thigh in a squat | .26 of the most |
| the broad back in a swimming stroke | .22 |
| rise of a working thigh, bodybuilder | 4.4 mm |

Not there: abdominals, shin, neck, shoulder. Numbers were taken from memory of de Leva 1996 (segment masses), Hodges 2003 (thickness
against effort), Mikkelsen 2010 (bump without tangents); they were not looked up again.

## Data

96 bytes a person behind the bone palette: `gFlesh[3]`, `gMuscle[2]`, `gSkinLook`. All zero means off. The player always has it,
flesh and muscles of others within 18 m; their skin fades out between 14 and 18 m instead of switching.

## The new body of `anatomy_skin`

Measured on three exports (man, woman, figure 7) with the same joints as today's body.

| mm | today | new | done |
|---|---|---|---|
| arm axis x | 177 | 175 .. 180 | nothing |
| belly front z, ordinary / very stout | 105 | 105 / 238 .. 256 | zones run on outwards (`fromZone`), centre lowered to y 985 |
| breast, buttock, calf, thigh | | 121, -126, -82, +-90 | nothing |
| collar, hem, leg heights | 1476, 1262 .. 1286, 880 .. 920 | the same | nothing |
| eyes, lips | portrait head | 1690, 1620 | `lvHeadOf()` maps the new head onto the portrait's |

Nothing else has to move. The new head is known by its slice 101 above y 1545: if the skin session changes that, `lvNewHead()` must follow.

## Cost on the graphics card

About **.15 ms a frame** for one person who fills the picture with everything on (1440 x 810, vsync on, effects off and on in turn).
Other sessions slow single runs down, so only pairs are used in which the `ao` pass, which has nothing to do with this work, took the
usual .36 to .38 ms in both runs:

| ms, whole frame | off | on | more |
|---|---|---|---|
| final code | 3.627 | 3.762 | .135 |
| final code | 3.630 | 3.787 | .157 |
| code of round 1 | 3.580 | 3.736 | .156 |
| code of round 1 | 3.574 | 3.745 | .171 |

Most of it is in the shadow cascades (about .1, the vertices of flesh and muscles). The other pairs were disturbed. The card was
never quite free, and a crowd close to the camera was not measured. One run of the series ended at once without output; its exit code was not kept,
Windows logged no crash, and it did not happen again in the ten or more runs after it.

## Looking at it

    -figure 0..7          the player's flesh hangs like that Figure's (the mesh does not change)
    -living spent         or cold, afraid, calm, or blush=1,sweat=.5,veins=1,tan=.8 : holds the skin so
    -noliving             both off for everybody

## Wiring

Changes in files of others, all small:

* `shaders/common.hlsli`: two fields at the end of the bone buffer, the include, one line in `skin()`.
* `shaders/pbr.hlsli`: the static `gFlesh` became `gFleshN`, the name was needed for the buffer.
* `src/render/Renderer.*`: `setBones(..., const FleshPose*, const SkinLook*, const MusclePose*)`, all optional, and the buffer.
* `src/game/Save.*`: `tan[2][5]`, one `tan` line per sex; old saves load as before.
* `src/main.cpp`: `heroLivings[2]`, `crowdLiving`, `remoteLiving` (other players), the flags, all `setBones` calls. A game day is 1440 s.
* `src/anim/BodyShape.h`, `forge/lib/anatomy/anatomy.h`: the struct is now **`FigureShape`**. `src/touch/BodyShape.h`
  already had a `pm::BodyShape` and the game includes both. Branches that use the old name (Fitness, Carriage) must rename.

Still open for whoever joins the branches:

* **Passers-by** have no `BodyHeat`: `skinInAir()` guesses from air, effort and `fleeTimer`.
* `shame` has no source yet. No sliders were added to `DevPanel`.

## Two rounds of review (25 December)

Each round: frames of the game, a reviewer who knew nothing of this file, corrections from the most visible down, tests.

**Round 1**, 15 findings. Corrected: light shining through arms and trunk; sweat runs like cracks and running uphill; no wet shine on dark
skin and dark blotches (the shader mirrored house walls in wet skin); blush like two discs of rouge; a shelf under a stout belly; blush and
sweat gone too soon after a run; no veins on lean people; no hamstrings or back; only a car counted as a seat; leg effort blind to weight;
skirts counted as trousers; other players without life. The orange stripe on the lower lid at night (light on the lid's shelf) is gone.
The tan of the other sex was lost on saving; found on the way.

**Round 2**, 12 findings. Corrected: veins were closed loops, now they fork; skin went dark in rain like cloth; sweat was an even lacquer;
square patches; white dashes at the edge of an arm; fear turned skin to marble and paled dark skin as much as fair; stepping on a bench
counted as hanging, swimming did not use the back; runs on legs were hair thin; thighs worked twice too hard in a step; flesh of somebody
who lies sank into the ground; goosebumps on palms; undefined `smoothstep` order; one broken number stayed in the skin for good.

**Still bad or not there**

* A breast moves about 9 mm in a run. Without a bra published figures are several times that; a bra is assumed for everyone.
* Flesh that lies is only held back, it is not pressed flat.
* Tan borders are straight, by region and not by the garment.
* Seen in frames of the final code: man, woman, figures 1, 2, 4 and 7, age 75, seeds 3 and 5, 15 m, dark skin, rain, fear, cold, night,
  a blow, a landing of the very stout man, a driver. Hanging and the squat were last seen in round 1.
* Never seen in a frame: swimming, stepping on a bench, flesh of somebody who lies, runs on bare legs near by, other players in a
  joined game. Those rest on the code and, for swimming and lying, on tests.
* Skin looks browner in rain than in the sun. That is the light: under a dry grey sky it is the same (153/111/90 against 149/111/91).

Pictures: `2_` arm and `3_` rain and night, left before round 2, right after; `4_` age 75, seed 3, figure 1, woman, 15 m, grey sky; `5_` landing; `6_` cold.

**Belongs to others**: square patch round the lips, line and pit on the neck of the new head, torn elbow and flat lower edge of the very
stout belly (all the same with `-noliving`); the hem of `tank` follows a woman's arms; a seam at the wrist; the red tint of a man who is
hit is in this branch's base only, main has dropped it.
