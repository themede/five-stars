# The residents: how they look and how to judge it

Two players (`man`, `woman`) and two passers-by (`ped_man`, `ped_woman`), all from the
recipe `forge/recipes/person/citizen.cpp`. Shipped files: `assets/character/<who>/`.

| Part | File |
|---|---|
| Shape of the head, the two portrait plates laid on it | `forge/lib/portrait/head.h` |
| Hair: guides, locks, hairline. A passer-by gets 34% of the cards | `forge/lib/portrait/groom.inl` |
| Clothes fitted as one surface (`fitLast`), creases freed of folds (`untangle`) | `citizen.cpp` |
| Hair cover and light, softer light on faces (`Surface.soft`) | `shaders/common.hlsli`, `skinned.hlsl`, `pbr.hlsli` |

## Look

    FORGE_DRAFT=1 tools/people_look/go.sh p1 front,quarter@20.5     rebuild, draft export, photograph (~20 s)
    tools/people_look/look.sh p1 front,side                         photograph the last export (~3 s)
    WHO=ped_man,ped_woman tools/people_look/go.sh p2 front,body     the crowd
    build\person.exe -people <dir>                                  the game with another set of people

Pictures go to `build_people/<name>/`. Look at 7:00, 13:00, 17:30 and 20:30: a face that
is good at noon can be hard in lamp light. Look from `above` too, that is where slits show.

## Measure

`tests/soldier_hold.cpp` must be all ok: it catches triangles folded over in the armpit and
the groin, which no picture shows. `tests/body_fit_logic.cpp` has three failures on the
players, as it had before this work, but the shoulder of the 75 year old is now worse:
man 0.0031 m (was 0.0026) and 0.39 (was 0.27), woman 0.0031 (was 0.0022) and 0.35 (was 0.25).
The unwrap failure moved from the head to the upper arm: 1.51 and 1.49 (was 1.39 and 1.42).

Cost, 1440x810, RTX 5070, interleaved runs of 300 frames at 13:00: 3.75 ms a frame
against 3.1 to 3.4 ms with the old people. Run it when nothing else uses the card: another
session holding 9.5 GB of video memory gave 16 ms.

## Judge it in the game, not in the studio

The studio hides the two faults that made people look cut out and pasted in:

* Light of their own. Skin and cloth in `skinned.hlsl` had extra sky added on top of the
  image based light, so a face in the shade was the brightest thing in the street. Keep
  those terms small.
* Depth of field by unfiltered depth. The colour is antialiased and the depth is not, so
  the outline turned to steps. `PSDepthOfField` leaves a pixel next to something sharp alone.

Take frames in the shade, in the sun and at night:
`person.exe -woman -hour 13 -front 0.75 -turn 25 -shot 2 -nohud`.

## Joined on 2026-12-25

Face, hands and the standing pose are in, on top of main 7852803. The four residents were
exported once after that; whoever changes `head.h`, `live.inl`, `hands.h` or `citizen.cpp`
exports all four again (about two minutes) and commits them together with the code.

* A mesh now has finger slots (32 and up). Code that indexes rig bones with a mesh's bones
  goes through `rigBone()` in `src/anim/Hands.h`.
* Known red: `body_fit_logic` 3 checks for the men, 4 for the women (cloth at the shoulder at 75, the neck
  at 2.05 m, the forearm normal at 10, the unwrap of the upper arm at 14); `touch_shape_fit`
  woman 16.3, ped_man 16.0, ped_woman 16.6 mm against a limit of 16: the capsules of
  `BodyShape.cpp` were fitted to the old bodies and wait for `touch_shape_fit fit`.
* Speed of the joined build is not measured yet: the card was full of other sessions.
