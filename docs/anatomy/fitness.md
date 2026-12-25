# Bodies that change: the rules

Session **anat-fitness**, 25 December 2026, section 9 of [PLAN.md](PLAN.md). Rules only: nothing is in the game yet, see "Wiring".

| File | What |
| --- | --- |
| `src/game/Fitness.h/.cpp` | the state of a body, living, eating, conversion, people by figure and by place, bytes |
| `src/game/FitLife.h` | the same from frame to frame: clock, the moment to make the body again, one word for the save |
| `src/game/BodyMass.h/.cpp` | mass, share, centre and thickness of the sixteen parts, centre of mass |
| `tests/fitness_rules.cpp` | twelve parts; `fitness_rules.exe 3` runs one (0 to 11), `-line` prints the story of one man |
| `forge/tests/fitness_volume.cpp` | volume of the finished skin against the weight; `tools\anatomy\fitness_volume.bat -people -keep DIR` |
| `tests/fitness_view.cpp` | the same story on the body the game wears today, needs the graphics card |

```
node tools\phys\ctest.js fitness_rules --wx --dir build_fitness
node tools\phys\ctest.js fitness_view --wx --dir build_fitness
```

## How it works

* **State** (`FitBody`, plain data): kilograms of fat and of muscle for ten groups; fuel at hand (glycogen), stomach, protein,
  remembered training and soreness by group, sleep debt, habitual movement, the heart, and the fat the body is used to.
  Everybody carries what ordinary life leaves them with (`nature`) and the most that training can build (`ceiling`).
* **Mass** = bones and organs (by height and sex) + muscle + 1.18 x fat. Those 0.18 kg are the water and protein around the fat.
* **Energy.** Food goes to the stomach, then to fuel. Rest, movement and digestion take from fuel. Fuel over half flows into tissue
  within a day and a half, fuel under half is refilled from tissue. How much muscle goes with the fat depends on the fat there is
  (Forbes): lean people gain and lose more muscle. Training and protein protect muscle, deep hunger doubles its loss.
* **Training.** Hard sets a week, remembered for ten days, set a goal between ordinary life and the ceiling, and the muscle
  approaches it over years. The nearer, the slower. Food, protein, sleep and age decide how much of that happens. A sore muscle
  gets less out of the next set. Without training the muscle fades within about a year, in bed within months.
* **Time.** Inputs are collected until ten minutes of the body's clock are full; then one fixed step is made. A frame, a night and
  a month walk through the same steps. Two days at 60 and at 12 frames a second and in one call differ by less than a milligram.
  A frame costs about 30 ns, a skipped month about 1 ms, a year 10 to 18 ms (computer busy).
* **One factor**, `FitRules::pace`: how many days of growing and shrinking one day of the clock stands for. Meals and sleep stay on
  the clock. The energy books are kept for the clock's share, so they balance at any pace.
* **Under 18** only hunger and sleep work: fat and muscle stay where `BodySpec` put them.

## What was checked

"Own": the model was tuned with that study in sight, so agreement only shows that the form fits. "Other": it was not.
The rule that a body defends its usual fat (`kDefend`) was added after CALERIE came out at -11 kg, and it helps Minnesota too. All green on 25 December.

| | Published | Model |
| --- | --- | --- |
| own: +1000 kcal, 84 of 100 days: weight, fat, lean | 8.1 (4.3 to 13.3), 5.4, 2.7 kg | 7.7, 4.9, 2.8 |
| own: 12 weeks of lifting, lean | 1.4 to 1.6 kg | 1.6 |
| own: 90 days in bed: thighs, calves | -18%, -29% | -17%, -27% |
| own: oxygen after 3 weeks in bed | -27% | -24% |
| own: two years of 12% less food: weight, fat, lean | -7.6, -5.4, -2.0 kg | -9.0, -6.5, -2.4 |
| own: Minnesota, 24 weeks of hunger: weight left | 76% | 73% |
| own: the same, resting energy left | 60% | 75%: a real body saves harder |
| other: 1 MJ a day less, in the end; share in the first year | 10 kg; half | 9.5 kg; .57 |
| other: lifting on 500 kcal under | no gain | -0.2 kg |
| own: eleven years of training, lean index | about 25 | 25.0 |
| other: no food at all, days | 45 to 73 | 76 |

In the Minnesota run activity falls from well over ordinary to four fifths of it; the steps are a guess, and the result depends on them.
A year of 500 kcal too much gives 11 kg. A year of training gives 6.1 kg of lean mass, two years 10.7; the test allows 4 to 9 and 7 to 14.
**No study of two years of training with kilograms was found**; those bounds are what coaches say, from memory.

One man of 25, 1.80 m, helped beyond the natural ceiling (`fitness_rules.exe -line`):

| Month | Life | kg | fat | muscle, kg | shape: fat, chest | total strength | sprint | stamina |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 0 | thin | 61 | 10% | 26 | .12, .15 | .90 | 1.08 | 1.06 |
| 18 | ate and sat | 90 | 29% | 31 | .86, .29 | .91 | .90 | .82 |
| 30 | diet and gym | 73 | 13% | 33 | .25, .43 | 1.03 | 1.04 | 1.25 |
| 78 | trained hard | 102 | 15% | 56 | .31, 1.53 | 1.44 | 1.01 | .82 |
| 84 | ready for the stage | 94 | 9% | 56 | .10, 1.54 | 1.45 | 1.05 | 1.06 |
| 96 | stopped | 80 | 14% | 39 | .26, .74 | 1.18 | 1.02 | .93 |
| 128 | ran and ate little | 63 | 11% | 27 | .16, .18 | 1.01 | 1.05 | 1.39 |

Largest change of the picture in one day: .0033 of the scale.

### The scale of `fatShareOf()`

Good as it stands: a man of 60 to 79 has 30.9% on average and a woman 42.4% (DXA), which is .9 and 1 on the scale; men on the
stage 5.8 to 10.7%; index 40 in a man 33.6 to 37.6%. **One request:** a woman's 0 is 13%, but women on the stage were measured down
to 8.1%. 10% would leave room for them. Nothing here has to change with it: the scale is only read through the function.

Muscle 2 of `FigureShape` is a lean index of about 28 at 1.79 m. Tested competitors have 25.1; over 25 takes drugs (Kouri 1995). The
heaviest professionals are beyond the scale. For a woman figure 4 is well over the tested 18.3.

## Figures and places

Means of 400 men and 400 women each (`figurePerson`):

| | man: m, kg, index, fat, muscle | woman: m, kg, index, fat, muscle |
| --- | --- | --- |
| ordinary | 1.75, 71, 23.0, 15%, 32 | 1.62, 57, 21.7, 23%, 21 |
| thin | 1.75, 58, 18.7, 10%, 25 | 1.62, 46, 17.5, 17%, 17 |
| runner | 1.76, 68, 21.7, 9%, 34 | 1.62, 53, 20.2, 16%, 23 |
| athlete | 1.78, 82, 25.6, 11%, 43 | 1.65, 65, 23.7, 19%, 29 |
| bodybuilder | 1.76, 94, 30.3, 7%, 59 | 1.63, 72, 27.3, 14%, 40 |
| strongman | 1.84, 141, 41.3, 30%, 61 | 1.71, 116, 39.8, 38%, 41 |
| stout | 1.75, 95, 30.9, 33%, 32 | 1.61, 80, 30.4, 41%, 21 |
| obese | 1.76, 140, 45.3, 48%, 34 | 1.62, 120, 45.8, 54%, 23 |

`randomFit(rng, place)`: a street is 89% people of the population as they are today, a gym 61% athletes and heavier, an iron gym 45%
bodybuilders. The shares are **chosen, not measured**. With `special = 0` the spec and the `Physique` are `randomPerson()` bit for bit,
and in any street everybody who comes out ordinary is exactly who they were. One step of `rng`, as before.

## Numbers

Read in the source or its abstract, 25 December:

* **Energy of fat 39.5 and lean 7.6 MJ/kg, cost of building them 750 and 960 kJ/kg, rest 13 kJ per kg of fat and 92 per kg of lean,
  digestion 10%, activity in proportion to weight, the form C/F of the partition:** Hall et al. 2011, Lancet 378:826, web appendix.
* **Rule of 100 kJ a day for a kilogram, half in a year:** the same work, read in The Conversation.
* **Overfeeding of twins:** Bouchard 1990 (PubMed 2336074). **Two years of less food:** Das 2017, CALERIE 2 (Duke Scholars 1227404).
* **Hunger:** Minnesota experiment, table in UN University Press, "The range of adaptation": 70 to 53.2 kg, fat 9.9 to 3.3 kg, rest 1595 to 964 kcal.
* **Lifting:** Benito 2020 (doi 10.3390/ijerph17041285), 1.56 kg; a review of lean mass gain, 1.4 kg in 12 weeks, quartiles 1 to 2.
* **Sets a week:** Schoenfeld, 5.4, 6.6 and 9.8% for under 5, 5 to 9 and 10 or more. **Deficit:** Murphy and Koehler 2022.
* **Bed:** Alkner and Tesch 2004; oxygen: the Dallas study of 1968. **Limit 25:** Kouri 1995. **Competitors:** review of 2023 (PubMed 36727905).
* **MET of every activity:** Compendium 2011, the table itself. Carrying loads (4 to 8) is an estimate.
* **Muscles of the arm and shoulder:** Holzbaur 2007, table 2. **Muscle 38.4 and 30.6% of the mass:** Janssen 2000, from a search excerpt.
* **Oxygen when obese:** 22 against 34 ml/kg/min; 20.3 at index 41.7. **Speed with a load:** 4 to 5% for each tenth of the weight. Both from search excerpts.
* **Fat of the population:** NCHS series 11 no. 250 and Heo 2012 (PubMed 22301924), from their summaries.

From memory, not looked up: rest by Mifflin-St Jeor (used to set the constant 300 kcal); 0.7% a year less after sixty; muscle lost with
age (5% by 50, 18% by 70, 36% by 90) and growth halved by 80; protein full at 1.6 g/kg; 62 kcal of glycogen per kg of muscle; essential
fat; oxygen 1% a year less after 30; days of survival without food; weights and calories of dishes (`foodOf`).

Chosen to fit: the constants of `kForbes`, `kDefend`, `kThrift`; all times (`k...Days`) except those tuned to the studies above; muscle
shares of legs and trunk; how much each group bears the own weight; sets an hour for running, swimming, climbing and fighting.
Known differences: everybody answers the same, though twins gained 4 to 13 kg on the same food; no water swings; no muscle memory;
no menopause except in where fat settles; an injury does not stop training.

## What today's body cannot show

![one man on the present body](proof/fitness/present_body.png)

It knows only mass over height squared. The man of 98 kg with 34% fat and the same man at 110 kg with 56 kg of muscle are the **same
shape**, one a little wider: no belly, no shoulders, no chest. The trained man even gets the thicker belly. The mannequin of the test
scene also hides the difference between 61 and 98 kg more than it should. So weight can go into the game now, bodybuilders have to wait
for the new body, which takes `shapeOf()` as it is.

`BodySpec::build` ends at index 48. Heavier people have their true mass in `Physique`, and a body drawn for 48.

## Weight of the parts

`bodyMassOf()`: the ordinary man and woman are de Leva 1996, table 4 (read; the foot from memory). Muscle over or under the ordinary goes to the parts
where the group lies, fat by sex and `fatPlace`; both tables of places are **chosen, not measured**. Children follow `segmentShares(age)`.
Obese people: more trunk, less shank, hand and forearm, as Chambers 2010 (from a search excerpt).

The volume of the skin was measured against the weight for 20 people. Today 12 are off by more than 5%, with
[wiring/skin_girths.patch](wiring/skin_girths.patch) 1, the obese woman at 5.0 (`proof/fitness/volume_*.txt`). The patch is a request to anat-skin; the picture was not looked at.

## Wiring

For the lead. Two patches against the branch, checked with `git apply --check`.

**[wiring/fitness.patch](wiring/fitness.patch)**: the player's body lives. `main.cpp`, `Save`, `Character`, `DevPanel`; it compiled with `/W3`, the game was
**not started** with it. Flags `-figure N`, `-lived days`, `-fitpace`. What to know:

* A day of the body is 48 real minutes (`FitLife::kClock`), in the living layer of `main.cpp` 24. One has to change.
* `selfKept` is on: until there is food and a bed the player eats what he spends. With both in the game set it to false.
* On the move counts a quarter (`kBusy`): eight minutes of jogging would be four hours of the body's clock.
* A woman as the player becomes weaker and slower than today. That is a decision about the game, not made here.
* `heroWounds.init` is not repeated when the body changes: it would heal him. It keeps the first weight.
* Changes under ten minutes of the body's clock (20 s of play) are lost with each save and load.

**[wiring/weight.patch](wiring/weight.patch)**: the physics takes how many times heavier each part is than usual, on top of the table of `BodyTypes.cpp`.
Tested with `body_core` in a copy: today's bodies print the same. **Two faults are open with it** and absent without it: `path` of the very stout
draws a toe at 9.5 to 10.8 m/s (limit 9), and a hand of the thin man leaves its part by 0.070 m in one landing (limit 0.06).
`HitReact.cpp:215` and `Dive.cpp:211` still use the table.

**Food, exercise.** `eat(body, foodOf(Food::Burger))` returns the share that fitted; under a half the item stays. `hungerOf`: over .4 it is time to eat,
over .7 nothing is left in the blood. `lifting(kPushDay)` and the others for as long as a bench is used; ten to twenty hard sets a week for a group is all a body can use.

**The user chose pace 10**; two years of training are about 58 hours of play. **The player may pass the natural limit**: `beyondNature(body, true)`.
Its price for health is open and costs nothing now.

**NPCs, `src/game/Crowd.cpp:123`.** `const FitPerson who = randomFit(m_rng, place); a.phys = who.who.phys;`. Keep `who.shape`, or only
`nearestFigure(who.shape)` to share eight ready mixes; drop `who.body`. The crowd is chaotic: compare over many seeds. NPCs do not live through `live()`.

**Net.** `packSpec` (16 bytes) and `packShape` (14) in `Hello` and `Roster`; eight people are over `kOnlinePktMax` = 192, so one packet a person, and
`kOnlineVersion` goes up. `fitFromShape` and `personOf` give the kilograms on the other side.
