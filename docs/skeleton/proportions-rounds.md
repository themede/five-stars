# Proportions: the last three rounds, wiring and what is left

Session 1 `skel-measure`, 24 December 2026. This is everything added after commit 7a89924, to be merged into
[proportions.md](proportions.md) by the lead session. In brackets: the section of that file each part belongs to.

`planFor` is final. Since 7a89924 no joint and no bone length has moved. What changed: `flesh[Chest].x/.z`, `flesh[Hand].x`,
the new field `BodySpec::bmi`, `build` up to 5.0, `flesh.x/.z` never over 2.45.

---

## Rounds (section 7)

| Round | Before | After |
| --- | --- | --- |
| 4 | the depth of the chest was worked out from its girth and breadth; at two years it came to 0.37 of the man's against a breadth of 0.56: a flat chest | measured: Taiwanese children of 2–6, NHES II for 6–11, ANSUR II. At two the depth is 0.91 of the breadth, on the mesh's scale, and never under 0.90 at any age; off the measurements by up to 3.8 % |
| 4 | weight could only be given as `build`, cut at 1.6 | the field `BodySpec::bmi`, 10–60, and `build` up to 5.0. No kinks from BMI 13 to 60. A body of 317 kg no longer tears the mesh |
| 4 | the length of the mesh's hand followed its breadth | in `flesh[Hand]`, `2z − x` is the true length of the hand and `z` its true breadth |
| 5 | nobody had looked at the very thin and the very heavy | sheets `plan_weight*`: BMI 13.5–22 at six years, 16–47 grown up. The numbers are right. The drawing stopped widening near a BMI of 31; session 3 has since let it go on |
| 5 | a girl of six was drawn on the woman's mesh, which has a bust | on my sheets the woman's mesh starts at 13; the rule is in "Wiring" |
| 6 | last look at the whole row, front and side, heads, hands, feet, spread of ±2 | nothing to change in the numbers |

## New sources (section 2)

| What | Source | How it was obtained |
| --- | --- | --- |
| Chest depth, 2–6 years | Taiwan, 5772 children, J Med Biol Eng 2018, [appendix 2-12](https://media.springernature.com/original/springer-static/esm/art%3A10.1007%2Fs40846-018-0436-4/MediaObjects/40846_2018_436_MOESM3_ESM.docx) | tables 2-1, 2-11 and 2-12, mean of city and country |
| Chest depth, 6–11 years | NHES II, Series 11 [No. 123](https://www.cdc.gov/nchs/products/series/series11.htm), table 15 | table of the report |
| Depth of the chest, waist and buttocks, grown up | ANSUR II, the same rows as before | own fit |
| Kyphosis by age | Fon, Pitt, Thies 1980, as retold in [Sci Rep 2023, s41598-023-27976-8](https://www.nature.com/articles/s41598-023-27976-8) | medians: 27° at 20–29; 40° (women) and 35° (men) at 50–95. The 1980 paper itself is closed |

## Girths and thickness, `flesh` (new, after section 4)

* A flesh of 1 is a clothed man of 1.79 m and BMI 23. All our meshes are made for him; a tape on the meshes confirms it
  (`tests/body_plan_girth.cpp`, run with `-scan`). So the flesh of a man of 1.79 is 1.00 in every zone.
* 10 girths and 7 breadths at 2–18 years come from Snyder 1977, the grown ones from ANSUR II at BMI 23. Each follows weight
  in its own way: waist as BMI^0.68, thigh ^0.60, hips ^0.48, chest ^0.47, neck ^0.33, wrist ^0.25.
* **Chest depth** is nearly the same share of the girth at any age: 0.255 on Taiwanese children of 2–6, 0.227→0.223 (boys)
  and 0.222→0.214 (girls) in NHES at 6–11, 0.235 (men) and 0.258 (women). On children of one age the two surveys differ
  by 11 %, and the middle is taken. For girls of 12–18 the way from child to woman is a smooth line, not a measurement.
* Breadth, depth and girth of the chest come from different surveys and miss each other by up to 6 %. Two thirds of that
  goes to the girth, the rest to breadth and depth.
* The hand: `z` is the measured breadth, `2z − x` the measured length. The thickness of the palm, `x`, is not measured;
  it follows from the two.

## Old age (section 5, one more point)

* The back gets rounder. `BodyPlan::stoop` is what is added to the kyphosis of a 25-year-old: 8° for men and 13° for women
  at 65. The bind pose stays straight. The stature in a plan was measured with the posture in it, so a person drawn bent is
  about 1 cm lower than their `height`.

## What was not found (section 6: replaces the point on kyphosis, adds the rest)

* **Kyphosis by decade.** There are only two medians, 20–29 and 50–95 years, and they are second-hand. The curve between
  them and past 65 is ours, a power of 1.3.
* **Depth of the waist and hips of children** is not measured. It is worked out from girth and breadth, as on an oval.
* **Radius of the head of the humerus** is known from a search excerpt only.
* **Shoes.** `height` is the barefoot stature and the ankle is barefoot too. The sole of a boot adds nothing to the stature.

## A grown person of 1.79: reference against measurements, cm (new section)

| | reference | man | difference | woman | difference |
| --- | --- | --- | --- | --- | --- |
| ankle | 9.0 | 7.3 | −1.7 | 6.8 | −2.2 |
| knee | 50.0 | 50.1 | +0.1 | 51.7 | +1.7 |
| hip joint | 93.0 | 93.0 | 0.0 | 94.0 | +1.0 |
| pelvis | 98.0 | 97.9 | −0.1 | 98.9 | +0.9 |
| chest | 138.0 | 137.1 | −0.9 | 137.7 | −0.3 |
| shoulder joint | 145.0 | 143.4 | −1.6 | 144.1 | −0.9 |
| clavicle | 149.0 | 146.7 | −2.3 | 147.1 | −1.9 |
| base of the neck | 153.0 | 151.7 | −1.3 | 152.3 | −0.7 |
| head joint | 162.0 | 159.9 | −2.1 | 160.8 | −1.2 |
| eyes | 170.0 | 167.7 | −2.3 | 167.9 | −2.1 |
| hip joint from the midline | 9.5 | 8.9 | −0.6 | 8.9 | −0.6 |
| shoulder joint from the midline | 17.5 | 20.0 | **+2.5** | 18.6 | +1.1 |
| upper arm, length | 28.0 | 29.2 | +1.2 | 28.9 | +0.9 |
| forearm, length | 25.0 | 29.0 | **+4.0** | 27.9 | **+2.9** |
| wrist to fingertips | 14.0 | 19.4 | +5.4 | 19.1 | +5.1 |
| ball of the foot, ahead of the ankle | 13.5 | 13.4 | −0.1 | 12.8 | −0.7 |
| head, chin to crown | 23.2 | 22.6 | −0.6 | 21.5 | −1.7 |

The legs and pelvis of the reference are right. Its arms are not: 5 cm shorter than a man's without the hand, on shoulders
5 cm narrower. The difference at the hand is only apparent: `hand_end` of the reference stands on the knuckles, while the
hand of the mesh is 19.6 cm long. The old `build(float)` is what it was, to the bit.

To print it again: `build_skel_measure\body_plan.exe -table`.

## When only the stature is known (new section)

`specFromHeight(height, female)`: from 1.55 m (a woman from 1.44) it is a grown person of 30, below that a child of the age
at which that stature is typical (1.154 m → 6 years). The limit is three standard deviations under the mean: one grown
person in seven hundred is shorter. A short grown person cannot be had this way; fill in a `BodySpec` with an age.
A grown person of 1.40 has a head 1 cm bigger, and wider shoulders and neck, than a child of eight of 1.40.

---

## Wiring

The game calls `planFor` through `Person` ([person.md](person.md), its wiring section). This session has nothing of its own
to put into `main.cpp`, and `CMakeLists.txt` stays as it is. Item 1 of the wiring in `person.md`, the field `bmi`, is
**already done** here.

**1. The woman's mesh is built from `meshPlan(1)`**, the man's from the reference. Otherwise `BodyFit` widens her hips twice.

```cpp
HumanRig meshMan, meshWoman;
meshMan.build();                              // the same as meshPlan(0)
meshWoman.build(meshPlan(1.0f));
const bool herMesh = plan.female > 0.5f && plan.age >= 13.0f;    // her mesh has a bust: girls get the man's
fit.build(herMesh ? meshWoman : meshMan, person, marks);
```

**2. The stoop** is added by whoever poses the person (session 4, `Locomotion.cpp`; on the sheets `stageStand`). On top of
the rotations that are there:

```cpp
const float old = rig.plan.stoop;             // 0 on the young, 0.14 / 0.23 rad at 65
// spine_02 += 0.45 * old, chest += 0.55 * old   about X, forward
// neck -= 0.35 * old, head -= 0.65 * old        the eyes stay level
// both upper arms -= old                        they hang down instead of pointing behind
```

**3. The height slider of the dev panel.** If only the height is moved, call `specFromHeight(h, female)`. If there is an age
slider beside it, fill in the `BodySpec`: the two are independent.

**4. Weight.** If the BMI is known, write `spec.bmi`; if not, `spec.build`. Mass is `plan.bmi * plan.height * plan.height`.

## What is left

**Green.** `body_plan`, `body_plan_girth`, `person_logic`, `rig_build`.

| What | Off the measurements by |
| --- | --- |
| stature, 2–20 years | 0.19 cm (boys), 0.36 cm (girls) |
| stature of the grown and the old | 1.05 cm (men), 0.74 cm (women) |
| sitting height | 0.0042 of the stature |
| head / arm / hand and foot / shoulders / hip joints | 2.2 % / 2.6 % / 1.5 % / 1.1 % / 0.6 % |

* 100 000 random bodies: 0 broken, 0 odd among the likely ones; `planFor` takes 0.6 µs.
* 200 000 grown people from `randomPerson`: 0 % get another BMI than they were given. Mass is 82.9 ± 20.7 kg; without the
  field it would be 78.8 ± 13.6. The mass agrees exactly with the BMI that is drawn. The thickest belly is 2.04 of the mesh's,
  so nobody reaches the stop at 2.45.

**Not done, in numbers.**

* The waist on the mesh, against what the plan asks for: 1.36 of 1.38 (man) and 1.31 of 1.33 (woman) at BMI 37, 1.58 of 1.62
  and 1.52 of 1.57 at 47: up to 3 % thinner. Until 24 December, 15:45, `BodyFit` stopped at 1.22 and 1.13, near a BMI of 31,
  and a third of the street (33.4 % of random grown people are over 31, 7.2 % over 40) was drawn thinner than it weighs.
* The top of the drawn head is 8–9 mm over the stature. Also `BodyFit`, session 3 knows.
* The girth of the chest on the mesh is up to 7.6 % over the measured one (girls of 8 on the man's mesh), the hips of a
  two-year-old 5.5 % under it.
* The eyes are off by up to 4.2 % of their distance to the crown, the ankle by up to 6.6 %. The measurements themselves
  spread wider than that.
* Neighbours' tests on these numbers, 24 December, 16:05, session 3 still editing: `skeleton_gait_logic` 0 red,
  `rig_retarget` 0, `body_fit_logic` 16. The worst there: the unwrap of a two-year-old's neck and head (1.44, limit 1.35) and
  the shoulder seam at 75 years (4.4 mm, limit 2). The head and neck of a two-year-old really are short and wide, so the
  numbers were not bent to suit the unwrap.

**Not checked.** In the game itself: nothing is wired in yet. Children from outside the USA and Taiwan, and grown people over
2.05 m: the same rule goes on there without measurements behind it.
