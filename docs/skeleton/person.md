# The whole person: mass, strength, population, viewer

Session 5 (`skel-lab`) of [PLAN.md](PLAN.md). Started 23 December 2026, numbers taken 24 December.

## What is where

| File | What is in it |
| --- | --- |
| `src/game/Physique.*` | mass, strength, speed, centre of mass from 2 to 90 years. Calls nothing in `BodyPlan.cpp` |
| `src/game/Person.*` | the whole person: `makePerson(BodySpec)` gives the mass and the joints of one and the same body; `randomPerson`; a record of 16 bytes |
| `tests/skeleton_stage.h` | the shared scene for pictures: a row of people, a ruler, a scale of heads, head, hand and foot close up |
| `tests/person_row.cpp` | the shortest example of the scene, easy to copy |
| `tests/skeleton_view.cpp` | a window with sliders, pictures from the command line, a self test of the panel |
| `tests/person_logic.cpp`, `tests/body_size.cpp` | checks of the numbers |
| `tests/person_volume.cpp` | how much body is drawn against how much it weighs |
| `docs/skeleton/proof/person_*.png` | the final pictures, 24 December, 16:05 |

## State

Done: the scene, `Physique` by age, `Person`, the population, the record, the viewer, three closing rounds, the final row.
The adult of `makePhysique` and `randomPhysique` is the same as before, bit for bit (4961 and 20,000 bodies). Nothing of this
is in the game yet, see "Wiring".

## Numbers

Taken 24 December about 16:00 on the other sessions' files of that time.

| What was checked | Allowed | Got |
| --- | --- | --- |
| mass of a typical child of 2-20 against the CDC median, worst | 5% | 2.5% |
| man of 30, 1.79 m, against `makePhysique`: mass, strength, centre of mass | 0 | 0 |
| **volume of the body on the screen against its mass:** children 2-16, worst | 8% | 6% |
| adults of usual build, 1.50-2.05 m, and 75 years old | 6% | 4% |
| BMI 17-33 | 7% | 3% |
| BMI 36-48 | 10% | 7% |
| centre of mass of children against the one measured on a board, % of height | | 0.38 |
| the same from joints and mass shares | | 0.92 |
| grip against Dodds 2014 | | 6.7% |
| usual walk against the tables, worst row | | 4.3% |
| time over 20 m relative to an adult, worst row | | 8.4% |
| height of the population at the 5th, 50th and 95th percentile, worst | 3.5 cm | 2.4 cm |
| median weight of the population, worst | 5% | 4.4% |
| 5th and 95th percentile of weight, worst (boys of 16-17) | 10% | 9.5% |
| the default street, 18-85 years | | 1.68 ± 0.098 m, 82.9 ± 20.7 kg |
| of them drawn and weighed lighter than they should be | 0 | 0.0% |
| strength per kilogram: five years old, man of 80 (adult 1) | | 0.62, 0.64 |
| 100,000 random `BodySpec`, bad ones among them | 0 bad | 0 |
| 20,000 people through the bytes and back; one spoiled bit | 0; always caught | 0; always caught |

Volume is measured like this: rays go through the dressed mesh refitted to the person, and every part of the body is compared
with the same part of a man of 30, 1.79 m. Clothes count as body, so the comparison is relative. Single parts are further off:
the arms of a two year old are drawn 1.4 times fuller than their share of the mass, the head 0.83; mass shares at that age are
continued beyond the table, so which of the two is right is not known.

Unchanged against the output before the edits, line by line: `body_types`, `character_logic`, `crowd_collision`, `thermal`,
`wound`, `jump_logic`, the old part of `body_size`. `body_plan` is green. `melee_fight` is green with other numbers: another
session was editing `Melee.cpp` on 24 December.

## The viewer

Build it with `node tools\phys\ctest.js skeleton_view --wx --dir build_skel_lab --no-run`, then run
`build_skel_lab\skeleton_view.exe` from the root of the repository.

Drag to turn, wheel for a close-up, `S` a picture, `R` a random person, `Esc` out. A picture without the window:
`skeleton_view.exe -age 6 -height 1.15 -female 1 -shot six`; a row of ages `-row`, the row of the plan `-plan`, a street
`-street 7`, walking `-walk`, running `-run`. The full list is at the top of the file. Self test of the panel: `-selftest`,
frame time: `-bench`.

The body on the screen is the mannequin of `assets/character/ped_*`, put on the person by `refitMesh`, with the shape of a
child's head. Up to 13 years everybody has the mesh without a woman's shape. "Dressed" shows people from 16 on with textures;
children stay a mannequin, because the faces on the textures are grown up.

## What is left

1. **The frame after a slider moves** is usually 20-40 ms, but 115-190 ms happened. A person standing in the window takes
   4-10 ms. All of it goes into `refitMesh` on the processor, which other sessions kept at 100% then. Not measured on a free machine.
2. **Old people walk upright.** Standing in the scene they stoop by `plan.stoop`; `Locomotion.cpp` does not read it (session 4).
3. **Occlusion in creases is off in the scene.** `SSAO` reads depth in 16 bits. At the distance of this scene that is steps of up to
   16 mm, and rings ran over the body like on a sawn tree. Far people in the game may have the same; not checked.
4. **A row of 11-20 people is small in the window:** it is one line there. A picture breaks it into lines by itself.
5. **Somebody who stoops is about 1 cm below their label.** The height of the plan is measured with the posture already, and the
   scene bends the back once more. As expected (session 1).
6. **BMI above 48** (a build over 5) is cut: there is neither data beyond nor room in the record.

## What is measured and what is chosen

Chosen, not measured:

* how the lengths of legs and arms go together in a random person, 0.5;
* ages in the street: even up to 60, then rarer, a quarter by 85;
* the running speed of a two year old; the years in between as running slows with age (a line between the measured points);
* mass shares at 2-4 years are continued beyond Jensen's table, which starts at six. The tables are used as a change relative to
  18 years and not directly: that made the centre of mass agree with the measured one (2.5% of height before, 0.92 after);
* strength per kilogram is constant below five years: nobody measured grip there.

Only from a search excerpt, the paper itself not read: the fastest walk of adults by age, the centre of mass of adults at 56.7 and
56.1% of height, running speed at 3-6 years.

## Sources

Read in the tables themselves:

* **BMI, height and weight from 2 to 20:** CDC 2000 growth charts, files `bmiagerev`, `statage`, `wtage` (cdc.gov/growthcharts).
* **Height, mass and BMI with percentiles, both sexes:** Fryar et al., Anthropometric Reference Data, United States 2015-2018,
  NCHS Vital and Health Statistics 3(46), tables 1, 3, 5, 7, 9, 11, 13, 14, 15.
* **Grip from 5 years to old age:** Dodds et al. 2014, PLoS ONE 9:e113637, 12 British studies.
* **Body fat:** Deurenberg 1991 (PubMed 2043597), good from 7 to 83 years.
* **Mass shares of the parts:** Jensen 1986 and 1989, from the summary `wspr/body-segment-param`.
* **Centre of mass of a standing child:** Snyder 1975, NIST anthrokids tables.
* **Walk of adults:** Bohannon, Andrews 2011, Physiotherapy 97:182. **Walk of children:** collected by session 4, [motion.md](motion.md).
* **20 metres from a stand, children:** Dueñas-Dorado 2026, Frontiers 8:1825451.

## Rounds

| Round | Before | After |
| --- | --- | --- |
| before the rounds | on the plain mesh a child's mouth and teeth were behind the back of the head; rings from the occlusion | finished people from `assets/character`, clean |
| | the outline of the adult 2.6 cm too high | agrees with the person of 1.79 m |
| | a woman's shape widened at the hips twice | fitted from `meshPlan(1)` |
| | old people stood upright | they stoop, arms hang plumb |
| **1. Opened the window, used the mouse** | a frame with a moving slider 61 ms, the body lags | 17-43 ms in several runs (machine busy with other sessions): a light mesh while the slider moves |
| | a new graphics buffer on every move, up to 214 ms | written into the old one, the card adds up to 3 ms |
| | a short click was lost, three buttons of six did nothing | all six work |
| | the person turned when the panel was pressed, sometimes showing their back | no longer |
| | when the computer hung for a moment the end of a slider's move was lost | it arrives where the button was let go |
| **2. Volume against mass** | nothing to measure it with | `person_volume`: children 6%, adults 4% |
| | above a BMI of 33 the body did not get wider: 154 kg drawn as 73% | 94% (session 3 took the stop out of `BodyFit` after this) |
| | every third adult lighter than they should be: street 78.8 kg | 0.0%, street 82.9 kg (session 1 added `BodySpec::bmi`) |
| **3. Fresh files, the row of the plan** | girls of 4-12 got the shape of a grown woman | the common mesh up to 13 |
| | `makePerson` did not take a BMI given directly | it does, off by 0.0005 |
| | no final row | seven sheets in `proof`, another run gives the same file |

## Wiring

Not done yet. Line numbers of 24 December, 16:05, before contact was wired in: go by the piece of code. This is only people,
their mass and the record. The mesh and the palette are in [textures.md](textures.md), `rig.scale` in [rig-rounds.md](rig-rounds.md).
Until the mesh goes through `BodyFit`, items 2-4 would draw adults with somebody else's proportions: switch them on together.

**1. Done:** `BodySpec::bmi` exists and `Person` uses it. Who knows a person's BMI sets `spec.bmi`; `makePerson` turns it into `build`.

**2. `Crowd::init`, `src/game/Crowd.cpp`.** Needs `#include "Person.h"`, and `Person.cpp` in every test that builds `Crowd.cpp`.

```cpp
const Person who = randomPerson(m_rng);      // was: a.phys = randomPhysique(m_rng);
a.phys = who.phys;
a.rig.build(who.plan);                       // was: a.rig.build(a.phys.height);
```

`randomPerson` takes exactly one step of `m_rng`, as before, but the people come out different. No children among them: 18 to 85.
Draw a man or a woman by `who.spec.female > 0.5f`; today the number decides: `pedestrians[(i + group) & 1]` in `main.cpp`.
The crowd is chaotic, compare over dozens of seeds.

**3. `src/net/Remotes.cpp`.** The same with `rng`. All machines get the same person as long as the seed comes from `id`. For a player
to look like themselves send 16 bytes: `packSpec(spec, bytes)` and `unpackSpec(bytes, n, spec)`; on `false` take `BodySpec()`.

**4. The player, `src/main.cpp`.**

```cpp
BodySpec heroSpec;                           // was: makePhysique(1.82f, 0.15f)
heroSpec.height = 1.82f;
heroSpec.build = 0.15f;
Person heroWho = makePerson(heroSpec);
Physique heroBody = heroWho.phys;            // was const
heroRig.build(heroWho.plan);                 // was heroRig.build(heroBody.height)
```

**5. Running, `Character::applyPhysique`.** `config.sprintSpeed *= p.sprintScale();` instead of `*= v`. For the adult of
`makePhysique` both are the same; a child and an old person run slower than the length of the leg suggests.

**6. The panel, `src/game/DevPanel.*`.** The sliders of `BodySpec`, as in `App::panel` of `tests/skeleton_view.cpp`. When one has moved:

```cpp
heroWho = makePerson(heroSpec);
heroMorph.to(heroRig, heroWho.plan, 0.4f);   // RigMorph; every frame heroMorph.step(dt, heroRig, pose, groundY)
heroBody = heroWho.phys;
```

and give `heroBody` again to everybody who keeps it: `hero.applyPhysique`, `fists`, `swimmer`, `jumper`, `heroVault`, `heroFall`
(`setBody`), `heroWounds`, `heroHeat` (`init`). `init` resets wounds and heat; if that is in the way they need a `setBody`.

**7. Saving, `src/game/Save.*`.** An optional line `person` of 32 hex digits (the 16 bytes of `packSpec`) next to `woman`. No line, or
`false` from `unpackSpec`: the hero as before. The version of the file stays.

**8. Mass shares, `partMassShare(Part)` in `src/body/BodyTypes.cpp`** are an adult's. Children need a second function with the age, from
`segmentShares(age)`: pelvis, belly and chest split `trunk` as 0.142 : 0.139 : 0.216, the other parts one to one. Call it in
`acro::comOf` (`Dive.cpp`), `HitReact.cpp`, `CarHit.cpp` and `ActiveBody.cpp` where the centre of mass is taken. Where `ActiveBody.cpp`
already multiplies the share by the girth and length of the part, age is not needed again. From 18 on the numbers are the same.

**9. `Melee::init`.** `makePhysique(rig->height, 0)` knows no age and cuts height at 1.35 m from below. It only matters to those who
do not call `setBody`; call it after `init`.

**10. `src/game/Swimmer.cpp`.** `0.49f * p.scale()` and `0.22f * p.scale()` are pieces of an adult's trunk. For a child take shares of
`p.shoulderHeight() - p.legLength()`: 0.942 and 0.423 of it (at 1.79 m that is the same 0.49 and 0.22).
