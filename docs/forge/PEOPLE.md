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

Cost, 1440x810, RTX 5070, three interleaved runs of 400 frames at 13:00: 3.5 ms a frame
against 3.1 ms with the old people.
