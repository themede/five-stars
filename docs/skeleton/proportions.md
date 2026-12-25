# Proportions: what bodies there are and how we know it

Session 1 `skel-measure` from [PLAN.md](PLAN.md). Files: `src/anim/BodyPlan.{h,cpp}`, `tests/body_plan*.cpp`.

`planFor(BodySpec)` answers one question: where this person's joints are and how thick the body is around them.
Age 2–90 years, both sexes, height 0.78–2.30 m. Height and age are independent: an eight-year-old 1.40 tall
and an adult 1.40 tall are different bodies.

---

## 1. The rule

One for the whole body:

```
size = share(age, sex) × median height(age, sex) × (height / median height)^b × (1 + s·z)
```

* **share** is taken from measurements of people of that age (section 3);
* **b** says how a body part follows height among people of the same age. Legs grow faster than height
  (b = 1.18), the head hardly grows (0.35). Hence "the tall are long-legged, the short are big-headed";
* **s** is the measured spread, **z** is the number of standard deviations from `BodySpec`
  (`legs, arms, shoulders, hips, head, hands, feet`, clipped at ±2.5).

Between the knots at 2, 3, 4, 6, 8, 10, 12, 14, 16, 18 and 21 years runs a monotone cubic spline: no jumps,
no kinks, no overshoot past the neighbouring knots. After 21 the shares do not change. Sex is blended linearly
between the two curves, so the girls' growth spurt comes out earlier by itself (10–12 years against 12–14).

## 2. Sources

| What | Source | How obtained |
| --- | --- | --- |
| Height 2–20 years, median and spread | [CDC 2000, statage.csv](https://www.cdc.gov/growthcharts/data/zscore/statage.csv) | LMS table |
| Mass and BMI 2–20 years | [CDC 2000](https://www.cdc.gov/growthcharts/percentile_data_files.htm), `bmiagerev.csv`, `wtage.csv` | LMS table |
| All segments and girths of children 2–18 years | Snyder et al. 1977, 3900 US children, [NIST raw data](https://math.nist.gov/~SRessler/anthrokids/orig77/individuals.csv) | own calculation from the raw rows, see below |
| Sitting height 6–17 years (check) | NHES II and III, NCHS Vital and Health Statistics, series 11, No. 123, 126, 143 ([list](https://www.cdc.gov/nchs/products/series/series11.htm)) | report tables |
| All segments and girths of adults | ANSUR II, 2012: 4082 men and 1986 women ([men](https://tools.openlab.psu.edu/publicData/ANSUR_II_MALE_Public.csv), [women](https://tools.openlab.psu.edu/publicData/ANSUR_II_FEMALE_Public.csv)) | own calculation from the raw rows |
| Adults and the old by decade; shoulders of children 3–19 years | NHANES III 1988–94, [series 11 No. 249](https://www.cdc.gov/nchs/data/series/sr_11/sr11_249.pdf) | report tables |
| Adult height by decade today | NHANES 2015–18, NCHS series 3 No. 46, tables 9 and 11 ([pdf](https://www.cdc.gov/nchs/data/series/sr_03/sr03-046-508.pdf)) | report tables |
| Loss of height with old age in one and the same person | Sorkin et al. 1999, Am J Epidemiol 150:969 ([PubMed](https://pubmed.ncbi.nlm.nih.gov/10547143/)) | abstract: men 3 cm by 70 and 5 by 80, women 5 and 8 |
| Joints relative to landmarks on the skin | de Leva 1996, J Biomech 29:1223, table 2 ([scan](https://robotics.unibs.it/Antropometria/deLeva-ParametriDinamiciAntropometria.pdf)) | read in the scan |
| Hip joint centre, children and adults | Hara et al. 2016, [Sci Rep 6:37707](https://www.nature.com/articles/srep37707), 157 CT scans | formula from the paper |
| Shoulder joint inwards from the acromion | [BMC Musculoskelet Disord 2023, s12891-023-06172-9](https://bmcmusculoskeletdisord.biomedcentral.com/articles/10.1186/s12891-023-06172-9), 103 healthy adults | 32.9 and 47.2 mm from the glenoid |
| Humeral head radius 24.4 mm (m), 20.8 mm (f) | [Acta Orthopaedica, 10.1080/00016470510030878](https://informahealthcare.com/doi/full/10.1080/00016470510030878) | **only an excerpt from a search**, the paper itself is closed |
| Heel – ankle 70 mm for a 270 mm foot (m) | Hajaghazadeh et al. 2018, [Health Scope 7(3):e14063](https://brieflands.com/articles/healthscope-14063) | tables 1 and 2 |

**Own calculation from the raw data.** For each age: a weighted linear fit of the logarithm of the size against age
and against the ratio of the child's height to the CDC median (for girths also against BMI), discarding outliers beyond 3.5 sigma.
The result is the size of a child of median height, the exponent b and the spread around it. Adults the same way, without age.

In ANSUR II the female sample is about one third African American, and this group has longer legs and arms for the same
height. So that the adults match the NHANES III population, the shares are combined with weights 0.8 to 0.2.

## 3. Shares of median height

Measured, before smoothing. `BodyPlan.cpp` holds the same series, smoothed over age; the difference from these numbers
is no more than 2.2 % (the ankle up to 6.7 %: its own spread in children is 11–25 %). The upper row is boys, the lower girls.

| Size | | 2 | 3 | 4 | 6 | 8 | 10 | 12 | 14 | 16 | 18 | adult | b | s |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| height, m | m | .8645 | .9496 | 1.022 | 1.154 | 1.279 | 1.386 | 1.491 | 1.638 | 1.735 | 1.762 | 1.769 | | 4 % |
| | f | .8498 | .9392 | 1.008 | 1.147 | 1.276 | 1.380 | 1.512 | 1.604 | 1.626 | 1.631 | 1.633 | | 4 % |
| sitting height | m | .6029 | .5838 | .5704 | .5514 | .5359 | .5235 | .5157 | .5092 | .5156 | .5198 | .5230 | .8 | 2.4 % |
| | f | .5954 | .5754 | .5641 | .5505 | .5342 | .5240 | .5164 | .5189 | .5263 | .5288 | .5290 | .8 | 2.5 % |
| hip joint | m | .4385 | .4510 | .4668 | .4902 | .5018 | .5152 | .5258 | .5257 | .5216 | .5187 | .5185 | 1.18 | 2.5 % |
| | f | .4531 | .4638 | .4764 | .4925 | .5062 | .5190 | .5217 | .5218 | .5187 | .5142 | .5170 | 1.18 | 2.5 % |
| top of shin (tibiale) | m | .2327 | .2282 | .2351 | .2485 | .2575 | .2629 | .2694 | .2658 | .2637 | .2587 | .2669 | 1.20 | 2.8 % |
| | f | .2260 | .2398 | .2416 | .2502 | .2556 | .2617 | .2621 | .2598 | .2588 | .2596 | .2688 | 1.20 | 2.8 % |
| ankle | m | .0348 | .0392 | .0385 | .0406 | .0401 | .0399 | .0415 | .0405 | .0415 | .0389 | .0414 | .92 | 7 % |
| | f | .0319 | .0369 | .0391 | .0395 | .0387 | .0377 | .0377 | .0374 | .0384 | .0374 | .0384 | .92 | 7 % |
| jugular notch | m | .7610 | .7598 | .7705 | .7826 | .7923 | .8034 | .8100 | .8088 | .8112 | .8104 | .8195 | 1.07 | 1 % |
| | f | .7613 | .7634 | .7722 | .7830 | .7937 | .8062 | .8066 | .8080 | .8100 | .8103 | .8166 | 1.07 | 1 % |
| acromion – elbow | m | .1882 | .1774 | .1766 | .1825 | .1852 | .1876 | .1900 | .1896 | .1891 | .1907 | .1910 | 1.07 | 3.2 % |
| | f | .1732 | .1751 | .1779 | .1763 | .1790 | .1812 | .1825 | .1848 | .1852 | .1821 | .1909 | 1.07 | 3.2 % |
| elbow – wrist | m | .1389 | .1432 | .1441 | .1475 | .1482 | .1489 | .1512 | .1524 | .1515 | .1521 | .1526 | 1.08 | 3.7 % |
| | f | .1420 | .1396 | .1425 | .1424 | .1412 | .1431 | .1450 | .1444 | .1443 | .1424 | .1468 | 1.08 | 3.7 % |
| hand | m | .1120 | .1132 | .1123 | .1108 | .1088 | .1087 | .1097 | .1096 | .1079 | .1083 | .1101 | .9 | 4 % |
| | f | .1140 | .1118 | .1120 | .1097 | .1081 | .1087 | .1085 | .1070 | .1062 | .1060 | .1103 | .9 | 4 % |
| foot | m | .1562 | .1584 | .1582 | .1568 | .1563 | .1574 | .1582 | .1567 | .1519 | .1520 | .1542 | .9 | 3.5 % |
| | f | .1586 | .1563 | .1574 | .1556 | .1556 | .1561 | .1530 | .1481 | .1460 | .1452 | .1511 | .9 | 3.5 % |
| shoulders (biacromial) | m | .2280 | .2294 | .2279 | .2222 | .2193 | .2175 | .2157 | .2158 | .2187 | .2231 | .2360 | .7 | 4 % |
| | f | .2445 | .2314 | .2263 | .2246 | .2202 | .2193 | .2161 | .2155 | .2190 | .2213 | .2250 | .7 | 4 % |
| half the distance between hip joints | m | .0477 | .0476 | .0485 | .0496 | .0499 | .0507 | .0511 | .0506 | .0499 | .0497 | .0499 | .85 | 5 % |
| | f | .0496 | .0492 | .0495 | .0500 | .0506 | .0513 | .0510 | .0507 | .0503 | .0499 | .0503 | .85 | 5 % |
| head, chin – crown | m | .1930 | .1868 | .1769 | .1609 | .1494 | .1416 | .1358 | .1288 | .1250 | .1257 | .1278 | .35 | 3.5 % |
| | f | .1905 | .1816 | .1749 | .1581 | .1472 | .1407 | .1319 | .1264 | .1262 | .1248 | .1292 | .35 | 3.5 % |
| eyes below the crown | m | .1138 | .1101 | .1037 | .0985 | .0892 | .0840 | .0782 | .0707 | .0673 | .0643 | .0644 | | 7 % |
| | f | .1136 | .1099 | .1023 | .0953 | .0867 | .0803 | .0737 | .0708 | .0712 | .0682 | .0667 | | 7 % |

Children: Snyder 1977. Adults: ANSUR II, combined towards NHANES III. Shoulders at 6–18 years in the code are the mean
of Snyder and NHANES III: the latter is 3–4 % wider in adolescents.

## 4. From a point on the skin to the joint

An anthropometrist measures to bumps that can be felt. A bone in the engine starts at the centre of the joint.

| Joint | How it is computed | From where |
| --- | --- | --- |
| hip, height | mean of two independent routes: 1 − sitting height + 0.040·height (f .0415) and Hara's formula (iliac crest − 9 mm − 0.078·leg length); they differ by less than 0.004 of height | Snyder, Hara 2016 |
| hip, sideways | 8 mm + 0.086·leg length | Hara 2016 |
| knee | lateral femoral epicondyle; in children the top of the shin + 0.0133·height (the amount in adults) | ANSUR II |
| ankle | lateral malleolus; in children the medial one | ANSUR II, Snyder |
| shoulder, down | 10.4 % of the acromion–elbow length below the acromion | de Leva 1996 |
| shoulder, inwards | 0.0055·height inwards from the edge of the acromion (≈10 mm) | 32.9 − (47.2 − head radius) mm |
| elbow | 4.3 % of the acromion–elbow length above the top of the radius | de Leva 1996 |
| wrist | 1.5–2.4 mm below the styloid process | de Leva 1996 |
| clavicle at the sternum | jugular notch | ANSUR II, Snyder |
| base of the neck | 0.38 of the way from the jugular notch to the head joint. The head joint of the mesh is 35 mm below the real one, so the base of the neck too is 30 mm below the C7 vertebra: the neck length stays human (82 mm at height 1.79) | C7 of adults: ANSUR II (.8642 of height m, .8571 f); C7 was not measured in children |
| ball of the foot | 0.486 of foot length forward from the ankle: 0.741 from the heel (ANSUR II) minus 0.255 (Hajaghazadeh) | |
| head | the joint is 0.196·`headSize` below the crown, as in the reference mesh | our reference, not a measurement |

The lower back and chest (`pelvis … chest`) divide the segment from hip to neck in the same shares as the reference. A check that
this is fair for children: the navel of a three-year-old is at 0.232 of this segment, of an adult at 0.238.

## 5. Old age

* Median height falls after 30: `3.0·((age−30)/40)^2.29` cm in men and `4.2·(…)^2.11` in women.
  Men per Sorkin 1999. For women Sorkin gives 5.0; 4.2 is taken, because otherwise women of 70–89 come out
  1–2 cm shorter than in the NHANES III and 2015–18 surveys.
* Legs, arms, head and widths stay as they were at 30, only the trunk shortens.
  This shows in NHANES III: from 30 to 80 years men lost 7.3 cm of height and 5.4 cm of sitting height, women 8.5 and 7.1.
* At the same BMI arms and thighs are thinner (by up to 8–9 %), the waist is wider (by up to 8.5 %): NHANES III, girths by decade.

## 6. What we did not find

* **Adult head height.** There is no open-access table that gives it directly. 0.1278 (m) and 0.1292 (f) are derived: eyes
  114 mm below the crown plus nasion–chin 123 mm minus 11 mm from the nasion to the pupil (the last from Snyder,
  14–18 years). The error may be within ±5 mm. The code has 0.1272 and 0.1276, so that the head share never grows with age.
* **Sitting height at 4–8 years.** NHANES III gives 1.3–1.6 % of height less than Snyder and NHES (those agree
  with each other to within 0.2 %). Snyder and NHES were taken.
* **The acromion in children** was not measured by Snyder; it is taken the same share above the jugular notch as in adults.
* **Vertebra heights** nobody has measured from outside; the reference shares are used.
* **Kyphosis by age in degrees.** The Zappalá 2021 paper is behind a login, of Fon 1980 only the abstract is available. So
  the plan gives no number for the stoop of old age: the trunk shortening is there, the tilt of the rib cage is not.

## 7. Rounds

| Round | Was | Now |
| --- | --- | --- |
| 1 | a height table from memory; one leg share and one head share | CDC height by year; 12 measured bone curves and 17 girths; height, age and sex independent |
| 1 | the crown of the mesh 26 mm above the height, eyes 27 mm above the measured ones | the head joint is placed so that the crown is exactly at the height (field `headSize`) |
| 2 | there were no checks against the sources | `tests/body_plan.cpp` compares with the raw tables: height 2–20 years ±0.36 cm, sitting height ±0.0042 (and ±0.0033 against NHES), head, arm, hand, shoulders, pelvis, foot no worse than 2.6 % |
| 2 | the head share grew from 16 years to adult (different studies) | flat from 18 years, no farther than 2.2 % from the measured |
| 2 | of 100,000 random bodies 2496 had a neck shorter than a fifth of what is needed (an adult 0.8 m tall) | 0: between the notch and the head joint 4 % of height always remains, real people have 7 % there |
| 3 | `flesh` by eye: one "thickness" number for the whole body | girths at 17 places by age, sex, height and BMI against a 1.79 m man with BMI 23, for whom the meshes are dressed; the 1.79 adult stays ×1.00 |
| 3 | girths were not checked after fitting onto the mesh | `tests/body_plan_girth.cpp`: a tape on the resident's mesh against the measured girths, 11 ages, both sexes, 7 places: pelvis, waist, chest, thigh, shin, upper arm, forearm agree within 1–6.5 % |
| 3 | a two-year-old's neck was flattened 1.72 times more than it was narrowed | 1.40: the base of the neck is lower, the neck length is kept |
