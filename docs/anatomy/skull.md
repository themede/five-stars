# Skull and neck (session anat-skull, 25 December 2026)

Files: `skull.h`, `skull_frame.inl` (the head ruler), `skull_shapes.inl` (drawing tools), `skull_bones.inl`, `skull_neck.inl`,
`skull_muscles.inl`. Drawn from nothing: no mesh, scan or old head was read.

## How it is made

* **Ruler.** `HeadFrame`: millimetres, x from the midline, y above the Frankfurt plane (world y 1.673), z forward.
  `HeadFrame(who).toWorld(...)` gives metres, `HeadFrame(female)` the typical person. The man is drawn; `shift()` bends him into this
  person (below); then the woman goes through a gentle warp (narrower, shorter
  face), and what differs in form is written out separately (list below).
* **Braincase and upper jaw** (`Star`): the smoothest closed surface through about 55 and 30 given points. Move a point, the
  bone follows. Ridges, sockets, mastoid and openings are added or cut after that.
* **Lower jaw** (`Bent`): a side view outline on a plate bent along the arch of the jaw, with thickness and lean.
* **Neck**: seven different bones in their own frames (`Vertebra`): the atlas is a ring, the axis has the tooth, C3 to C6 have split
  spines and holes for the artery, C7 ends at the mark `c7`. Discs, cricoid and windpipe are extra parts.
* **Muscles** (`bundle`): rows of points, origin first, insertion last; flat fibres run between them, are laid on what lies below and smoothed.

Sizes, mm (bone, measured on the meshed parts; 5 to 6 mm of soft tissue on each side is an assumption):

| | man | woman |
| --- | --- | --- |
| braincase length | 188 (head about 199) | 183 (head about 194) |
| braincase breadth | 141 (head about 151) | 133 (head about 143) |
| across the cheekbone arches | 133 | 125 |
| across the jaw joints | 123 | 116 |
| chin to top of the bone | 219 | 206 |
| across the angles of the jaw with the masseters | 110 | 79 (at y 1.61, just above her angle) |

The neck, mm, bones and muscles of this part without trapezius, platysma and skin, tape at y 1.57, ordinary person: man 342 round (107 broad, 100 deep), woman 307 (92, 97).
With 5 mm of skin and fat about 373 and 338. Published (ANSUR II, 6 068 people, worked over in [2]): 387 and 329 for the middle person, 95 % range 358 to 414 and 302 to 358.
[2] gives a neck length (neck link) of 112 (man, 178 cm) and 108 (woman, 165 cm), nearly the same for both sexes, and does not say how it is taken; I read it as ear to the bump of C7, upright.
Ours is 154 from the ear canal to `c7`. See Wiring 7.

[2] Fichera and others, conference paper on the female and male neck from ANSUR II, table 2, https://research.chalmers.se/publication/552208/file/552208_Fulltext.pdf.
The columns of that table are printed out of line; the reading above follows the text (woman 95 %: 34 cm, man 5 %: 37.5 cm).

Targets for length, breadth and eyeball are from `PLAN.md`. Chords, breadths and heights of the face, sizes of the neck
bones and all points between them are **general craniometry and anatomy from memory**, not looked up.

Different in form, man / woman: brow ridge and glabella strong / flat; forehead leans back / upright, full and round; sockets squarer / rounder; angle
of the jaw turned out, sharper / smooth, more open and higher; her face narrows more towards the chin (`xScale`), the chin is lower built and narrow; arches of the cheekbones lighter; mastoid, neck line and shield cartilage
large / small.

## People differ (`Who::v`, `Who::age`)

`HeadFrame::shift()` moves every point of the head smoothly, so bones, marks and muscles cannot part. Values are clamped to 2.5 spreads.
One spread (standard deviation) is, on a man:

| | one spread | source |
| --- | --- | --- |
| headLength | 6.4 mm of the length | table [1]: 6.4 (women 6.8) |
| headHeight | 5 mm | table [1]: 5.4 (women 4.8) |
| cheekWidth | 4.1 mm across the arches, cheekbone 1.6 mm forward | table [1]: 4.4 (women 3.6) |
| brow | glabella 1.2 mm, woman .7; ridge heavier, sockets squarer | table [1]: 1.04, women .40; the woman's is too large here |
| socketHeight | 2.7 mm of the opening | table [1]: 2.7 right, 3.4 left |
| headWidth, jawWidth, faceLength | 5, 5.6, 6 mm | memory |
| forehead, chin, bite, jawAngle, eyeSpacing | 4.2 forward, 2.9 forward, 2.3 forward, 4.4 down and 3.1 back, 2.3 between the eyes, mm | memory |
| noseWidth, noseLength, noseBridge | 7 % of the opening, 2.4, 2.1 mm | memory |
| eyeTilt | slant of the socket | guess |
| boneThick | rims, arch and lower jaw stouter, neck bones 3.5 % | guess |

[1] Jantz, Mahfouz, Shirley, Abdel Fatah, NIJ report 240688, table 2 (140 men, 81 women, Americans of European ancestry),
https://www.ojp.gov/pdffiles1/nij/grants/240688.pdf. Other peoples have other means; nothing here covers that.
The same table says our arches (man 133, woman 125) now fit (131.6 and 124.2), and that our woman's braincase is long (183, table 177): PLAN's
head length of 195 mm asks for it.

Nine forms have no number of their own and are made of the difference of two others (`HeadFrame::third`, one spread again, never past 2.5): corners of the vault (headWidth, headHeight),
breadth of the forehead (forehead, jawWidth), breadth of the chin (jawAngle, chin), height of the cheekbones (cheekWidth, faceLength), breadth of the ramus (boneThick, bite), height of the chin (bite, noseWidth),
length of the mastoid (boneThick, eyeSpacing), breadth of the socket (noseBridge, socketHeight), height of the tooth line (faceLength, noseLength);
a long low head carries a bun behind. Sizes of these are guesses, chosen by eye.

Told apart? Seeds 1 to 12, men, rms over 24 marks of the bone, mean of all pairs: 5.6 mm (4.8 before), from the front alone 3.9 (3.0 before); the closest pair from the front, 1 and 11, 1.9 (1.6).
In profile all twelve are clear; from the front 1 and 11 still look like brothers. The spreads are those of real people, so the rest is up to nose, lips, lids and fat.

Age (`Who::age`), from 35 on, full at 75 (at 90 1.4 times as much), typical man, mm. Directions from general knowledge, amounts guessed:

* sockets 1.4 higher; the upper inner corner opens by 2, the lower outer by 2.3 and sinks back 1.5;
* the face beside the nose sinks back 2.2, nose opening 3 % wider, tooth line .9 back;
* the edges that bear the teeth draw back 1.2 (upper) and 1.6 (lower): marks `prosthion` and `infradentale` go with them, the `bite_*` marks nearly stay, so more of each tooth shows;
* angle of the jaw 1.7 higher and 1.2 forward, its body 1.6 thinner outside in front of the angle;
* temple muscle 30 % thinner, masseter 18 %, neck 12 %, face 10 %.

All teeth are taken as kept; a toothless jaw is not done. `uneven()` comes later: everything here is even and mirrored.

## Muscles follow the build (`Who::shape`)

`kNeckMuscles` rules all: the neck fully, chewing muscles by about half, the face hardly. Past 1 a neck muscle grows a round belly in the middle of its breadth,
its ends stay thin, its strands run together. Width of the neck at y 1.58 without trapezius and skin against the jaw with the masseters, mm:

| muscle | man: neck, jaw | woman: neck, jaw |
| --- | --- | --- |
| .15 (thin) | 108, 108 | 92, 79 |
| .5 (ordinary) | 110, 110 | 94, 79 |
| 1 (athlete) | 115, 111 | 97, 79 |
| 1.6 (strongman) | 122, 113 | 107, 79 |

`fat` changes nothing here; that is the skin's.

### Edges under the skin

What shows through fat must have no hard edge. `Look::in, out, from, to` (shares of breadth and length) let a muscle sink into what it lies on until nothing
stands out; the sunk part is at most 1.1 mm thick. Used by `frontalis` (about 2 mm high, halves run together up to the middle of the forehead), `temporalis`, `corrugator`, `mentalis`
(one flat pad), `procerus`, front and lower edge of `masseter`, the two depressors and the outer edge of `orbicularis_oculi`. The two zygomatic muscles are thinner and lie deep, between the pads of fat.

### Tense (`Who::tense[kNeckMuscles]`)

Drives the neck and also masseter and temple muscle (they have no group of their own). The ends stay on the bone, the belly draws together and thickens, the tendons get
longer and narrower, neck muscles pull straight and stand out. The temple muscle takes half of it. Not tense: face muscles, `platysma`, `digastric`, `mylohyoid`.
Measured, slack to tense, volume and largest level cut: ordinary man volume within 5 %, cut +12 to +28 %; bodybuilder volume within 9 %
(measured before the last corrections). Ordinary man again after them: volume within 5 %, `masseter` +9 %; cut +5 to +28 %.

## Lines of pull of the face

Skin moves from `to` towards `from`; wrinkles lie across that line. Head millimetres of the typical man (x from the midline, y above the Frankfurt plane, z forward);
for anyone else read the marks `pull_<muscle>_from`, `pull_<muscle>_to`.

| Muscle | from | to | direction of pull | wrinkles |
| --- | --- | --- | --- | --- |
| `frontalis` | 24, 94, 65 | 20, 38, 95 | +.06, +.87, -.48 | level lines over the forehead |
| `corrugator` | 5, 33, 101 | 26, 44, 96 | -.86, -.46, +.20 | upright folds between the brows |
| `orbicularis_oculi` | 11, 20, 89 | 47, 14, 81 | a ring; the outer corner goes in: -.96, +.16, +.23 | rays from the outer corner, fine arcs under the lid |
| `nasalis` | 15, -29, 88 | 6, -8, 104 | +.32, -.75, -.58 | fine lines over the side of the nose |
| `levator_labii` | 24, 1, 89 | 16, -38, 90 | +.21, +.98, -.03 | upper part of the fold from nose to mouth |
| `zygomaticus_minor` | 40, -9, 80 | 21, -41, 90 | +.49, +.83, -.25 | fold from nose to mouth |
| `zygomaticus_major` | 49, -12, 63 | 28, -53, 81 | +.42, +.83, -.36 | the same fold lower down, arcs in the cheek |
| `buccinator` | 34, -50, 52 | 28, -54, 79 | +.20, +.15, -.97 | upright line beside the corner of the mouth |
| `orbicularis_oris` | 28, -54, 76 | 0, -54, 97 | a ring; closes to the middle | short rays from the lips |
| `depressor_anguli` | 29, -88, 69 | 28, -57, 79 | +.04, -.95, -.31 | line down from the corner of the mouth (lies along the pull: it is the edge of the cheek above) |
| `depressor_labii` | 19, -88, 85 | 12, -66, 88 | +.31, -.94, -.15 | level fold under the lower lip |
| `procerus` | 2, 36, 101 | 2, 9, 94 | +.01, +.97, +.24 | level fold at the root of the nose |
| `mentalis` | 4, -68, 88 | 4, -92, 94 | -.02, +.97, -.23 | level fold above the chin, dimpled chin |
| `platysma` | 80, -192, 39 | 35, -71, 70 | +.34, -.91, -.23 | level rings of the neck; its edges make the upright bands |

The wrinkles column is general knowledge. `risorius` is not built.

## Marks for the neighbours (`landmarks.inl`)

| Mark | What |
| --- | --- |
| `eye` | centre of the eyeball, radius 12 mm. The man's is unchanged; the woman's is new: (.0303, 1.690, .0850) |
| `orbit_top/in/low/out`, `orbit_top_in/top_out/low_in/low_out` | eight points of the socket rim |
| `nasion`, `rhinion` | upper and lower end of the nasal bones on the midline |
| `nose_top/side/low`, `nose_spine` | the nose opening and the spine under it (`nose_top` is 2.5 mm off the bone) |
| `prosthion`, `infradentale` | edge of the tooth-bearing bone, upper and lower |
| `bite_front/canine/premolar/molar/back` | where upper and lower teeth meet; the bone ends about 9 mm above and below |
| `chin_front`, `chin`, `jaw_angle`, `jaw_condyle` (centre), `jaw_coronoid`, `jaw_canal` | the lower jaw |
| `malar`, `zygoma` | front of the cheekbone; widest point of its arch |
| `glabella`, `vertex`, `euryon`, `inion`, `ear_canal`, `mastoid` | the braincase |
| `pull_<muscle>_from`, `pull_<muscle>_to` | made with the muscles (`skull::muscles`): what stands still, what is pulled |

Moved against the foundation: `vertex` (1.805 to 1.796: bone, the scalp comes on top), `inion`, `mastoid`, `jaw_angle`, `chin`,
`zygoma`, `hyoid`, `larynx`, the woman's `eye`. Marks lie within 1.5 mm of the bone except `ear_canal`, `nose_top`,
`infradentale` (2 mm) and the marks inside a bone (`jaw_condyle`, `jaw_coronoid`).

For a smile: pull `pull_zygomaticus_major_to` towards `_from`. For the two ring muscles `from` is the fixed corner
(inner corner of the eye, corner of the mouth), `to` the outer corner and the middle of the lips.

## Extra parts, not in the list of the check

`disc_c2..c7`, `cricoid`, `windpipe`; muscles `mylohyoid` (floor of the mouth), `semispinalis` (the column beside the spines),
`levator_scapulae` (ends at the mark `scapula_top`), `longissimus_capitis`, `longus_colli`, `pharynx` (gullet behind the larynx), `procerus`; glands as `Layer::Fat`:
`parotid_gland` (behind and over the ramus), `submandibular_gland`. Without them the neck has holes and the skin falls in behind and under the jaw. The check does not look at them, because its list
(`forge/tests/anatomy.cpp`) does not name them.

`sternocleidomastoid` has two heads: a cord from the breastbone and a flat sheet from the collarbone, one belly from the middle of the neck up.

## Movement

`skull_move.inl`. One set of rules moves bones, muscles and skin, so they cannot part.

```
skull::Motion m; m.jaw = .5f;                        // 0 shut .. 1 as wide as it goes; also swallow, neck, pull[...]
m = skull::moodOf(skull::Mood::Smile);               // Smile, Anger, Fear, Pain, Effort; second argument: strength
skull::pose(body, m);                                // bones, teeth, tongue, muscles of a finished Body
skull::Mover M(body, m); p = M.onSkin(p);            // one place of the skin, .05 to .08 microseconds
skull::swallowAt(seconds)                            // the throat over time
```

`Mover` must be made from the body at rest. Lids are not moved: that is `face::moveOf().toShut`. A mesh needs an open slit between the lips.

**Jaw.** It turns about `jaw_condyle` while its head slides forward and down. Only the opening is given; the turn follows from it and agrees with people:

| | Here, man / woman | Published |
| --- | --- | --- |
| between the front teeth, more than when shut | 51 / 44.5 mm | 51.3 +- 8.3 / 44.3 +- 6.7 (Khare 2012, PMC3428458, 463 and 431 people) |
| turn at the widest | 33.5 / 30.3 degrees | 34 / 32 (Ferrario 2005, pubmed 15777532, abstract) |
| head of the jaw forward, down | 13.5, 4.2 / 13.5, 3.1 mm | 15.2 +- 3.4; 4.4 / 3.1 (Ingervall 1972, X-ray, 5.6% too large) |

Muscles go with it strand by strand: `temporalis` and `masseter` from bone to jaw, the ring of the mouth and `buccinator` stretch, `platysma` and the floor of the mouth follow the chin. A strand that gets longer gets thinner.

**Pulls.** Fourteen, named in `pullName()`. Each draws the place where the muscle ends towards where it starts, most there and less around it (the way of Waters 1987, from memory).

| Pull | mm at full | From where |
| --- | --- | --- |
| `smile`, corner of the mouth | 11.5; way 49 degrees over level, and back | closed smile 9.4 man, 9.3 woman; out 4.9, up 5.7, back 3.9 (Schutte 2023, PMC9911205). Ours at full is wider than a closed smile, `moodOf` uses .85 |
| `brow_in`, `brow_out` | 8, 7 | 7.9 +- 3.2 / 7.4 +- 3.0 (pubmed 36149617) |
| `frown` | 6 | brow down 4.8 at the outer edge of the iris, women (PMC5300927); inward not found |
| the others | 2 to 9 | by eye |

Moods follow the action units of FACS (secondary source) and for pain the PSPI (PMC3296481: 4, 6 or 7, 9 or 10, 43). For effort nothing whole is published: brow, chewing muscle and `zygomaticus` rise (pubmed 20832447, 25435786, PMC6298643), the rest is by eye.

**Swallowing.** Tongue bone 14.5 up and 12.5 forward (woman 12.5, 10.5), larynx 23 up. Published means of studies: tongue bone up 5.8 to 25, forward 7.6 to 18, larynx up 21 to 34 (Molfenter and Steele 2011, PMC3756522). Up in .35 s (published .39), the whole second by eye.

**Neck under effort.** `Motion::neck` tightens the muscles like `Who::tense` and lifts the skin over the sternomastoid (3.2 mm) and the bands of `platysma` (2.2 mm). By eye; no measurement of `platysma` in strain was found.

Test: `forge/tests/skull_move.cpp`, 7 seeds of both sexes, among them a bodybuilder, a person of 80 and the four descents. It checks the opening, the turn, jaw in skull (at most .84% of its surface deeper than 1.5 mm), jaw in cheekbone,
parts out of their box, folds of the skin (volume left at the worst place .28), and jaw through skin 8 mm thick (at least 1.1 mm left).

## Descent

`skull::descend(who.v, skull::Descent::EastAsia, share)` moves the means of fourteen numbers of `Variation` by parts of a standard deviation; Europe is the zero, and the person's own numbers stay on top. Shares can be mixed. Call it after `personWho`.
It touches numbers that anat-face reads too: `noseLength`, `noseWidth`, `noseBridge`, `eyeTilt`. Lids and lips (`lidFold`, `lips`) are left to anat-face.

| | Basis |
| --- | --- |
| EastAsia | Thai series, 126 men and 126 women (PMC13878193), against Brazilians of European ancestry (59, PMC10785597): length -2.3 sd, halved here; nose opening +.9; jaws +.5. Flat root of the nose: Howells 1990, in words only. **It is a South-East Asian series**; brow, cheekbones and slant from memory |
| Africa | Brazilians of African ancestry (35, same paper): length -.7, breadth -.6, height -.5, jaws forward 7 mm (here 1.4 sd, 3.2 mm), nose opening +.5. Root of the nose from memory |
| SouthAsia, America | from memory. No table found |

The differences between two people of one descent are larger than these. Howells' own measurements (28 peoples) would replace the guesses; they are a file to download, which needs the user's word.

## Checks

* `tools\anatomy\test.bat skull`, man and woman: 0 failed for seeds 0 to 6, figures 1 to 7, seeds 7 to 12 as bodybuilder (women: as thin); seeds 0 to 6 tense and at 75 years, figures 1, 3, 4, 5, 7 tense, a thin tense person of 90. 80 runs.
* Sheet: reads as a skull and neck from front, side and back; last seen before the two reviews.
* Viewer: bones at 75 years 13 s in all; tense man with muscles 27 s, of it build 13 (up to twice that on a busy computer).
* After round 7 and the join: 78 of 80 runs green, the two others were `mentalis` of seed 3 (13% too deep, limit 12); corrected, then 36 runs green (seeds 0 to 6 of both sexes at 30 and 75 years, figures 1, 4, 7 and two more). The other 44 were not repeated.
* Not looked at: anything at 15 m; descents under skin; the lead’s viewer after `thin`.
* **Not green on the sheet**, so this done criterion is not met: `mesh` FAIL (flipped edges: bones at 75 years 318; woman with muscles 16 053, and 2 loose specks inside out at the thin edge of `temporalis`) and, with muscles only, `unwrap` FAIL (overlap 3.0 %, thousands of tiny pieces). `frontalis` and `platysma` look
  full of holes there; on a finer grid (1 mm) they are whole. Cause and cure: Wiring 1 and 2.

## Wiring (requests to the lead)

1. `forge/core/field.cpp:62`: `out.orient()` at the end of `surfaceNets` turns single triangles by their normals, although `quad`
   has wound them correctly. On a scratch copy without that line all my parts have 0 flipped edges (thousands before).
   Edges with 3 and more triangles remain, a warn. Other users of `surfaceNets` were not tried.
2. Done (284291c): `Part::thin`, the full thickness of a sheet in metres. The viewer then takes a grid of at most half of it, not under .5 mm. Fifteen of my muscles set it. Region 1: triangles 183 102 to 229 128 (+25%), time 72 to 97 s on a busy computer.
3. `forge look` does not rebuild after a change in `forge/lib/anatomy` (`forge/cli/forge.cpp:113` watches the recipe, core headers and libraries)
   and shows the old body. Until that is changed delete `build/forge/forge_anatomy.exe` before a look.
4. `disc_c7` lies under C7 and waits for the first chest bone of anat-trunk; the middle of C7 is at (0, 1.528, -.008), its top looks 17 degrees forward.
5. A skin with a face: give `Mover::slitAt` the lips’ own curve (`face::formOf(b)->mouth.slitY`). Along a straight line some points of the upper lip go with the jaw, and strings hang across the open mouth.
6. `skin_fat.inl`, `hollow()`: the filling radius changes over the vault and at the temple, and the skin steps there (crown, stripe, ledge above the ear). The bone is even.
   Proof and a likely cure: `anat-skull-crown-step.md` in the shared notes.
7. **The neck is long because the shoulders sit low against the head.** Ear canal to `c7` 154 mm; the army's neck link is 112 for a man of 178 cm. C7 cannot rise alone: its body (y 1.528) sits on T1 (1.500).
   In front chin to notch is 119 mm (bone). Raising T1, first ribs, breastbone and shoulder girdle by 10 to 15 mm would cure most of it; that is rig, anat-trunk and anat-arm together. The amount is an estimate.
8. `trapezius` (anat-trunk): at y 1.57, level with the chin, it is 164 mm broad while the neck under it has 107; it stands off like a wing, tape 447 mm. Its upper part should lie on `splenius` and `levator_scapulae` down to about y 1.53 and only then turn outwards.
9. Hollow cheeks: no bone or muscle was missing in front of `masseter`; the parotid behind it was, and is here now. The slanting hollow from cheekbone to jaw is the gap between `masseter` and `buccinator`: that is `cheek_fat`, which could be fuller (anat-face, anat-skin).
10. The level furrow on the temple (world y 1.713) is `hollow()` again (6); the ledge under it was partly the thick lower edge of `temporalis` and is thinned.

11. Descent: call `skull::descend(who.v, ..)` after `personWho`, chosen by the seed. Movement: the game mesh is moved by `face::Mover` of anat-face; `skull::pose` is for bones and muscles, `skull::Mover::onSkin` for a skin that has no face of its own and for swallowing and neck cords.

## Reviews

Four rounds, as ordered (first two, then ten, then four). Movement (8) was done, and what was begun of figures, people and ages (5 to 7) was finished; code and cost (9) and the last look (10) were not done.

| Round | Found by the reviewer | Corrected | Not mine or left |
| --- | --- | --- | --- |
| 3, 4 borders, woman | jaw edge lost in the neck; straight nape; no Adam’s apple; square chin of the woman | `platysma` lies on the neck instead of hanging from the jaw: under the jaw the skin goes in 13 mm from y 1.62 to 1.58, z .040 (3 before); larynx 5 mm forward in the man; her chin and jaw taper | nape: `trapezius` stood 8 to 11 mm off `splenius` (anat-trunk); larynx and collarbones bridged by the skin |
| 5 to 7 figures, people, ages | thin necks too thick; same face heights and jaw outline; old skull like the young | thin necks thinner (muscle at the thin end .46 instead of .72); wider spread of face height and jaw; with age the socket, jaw angle and jaws go a third further | chin of the very stout, temple edge: skin. Holes above the bodybuilder’s eye are gone since the join with anat-face |

## Left

* `platysma` has a faint ripple where it crosses the front edge of the sternomastoid (1 mm grid, muscles only; not seen through skin).

* The teeth are missing on purpose (anat-face); without them the mouth looks open.
* No seams between the skull plates, no inside of the braincase, simple base of the skull.
* `orbicularis_oculi` now lies inside the lids of anat-face (10.0 mm before the eye centre 9 mm above it, the lid's skin about 10.3; computed for the typical man only).
* `splenius` of a tense bodybuilder is still a little lumpy, under the trapezius.
* A man and a woman of one seed share their traits, as `personWho` gives them.
* The pterygoids, omohyoid, stylohyoid, occipitalis and the small muscles under the skull are not built (hidden).
* The Adam’s apple still does not show in profile: the cartilage is there, 5 mm further forward, but the skin bridges over it.
* In `proof/skull/`: `borders_before_after.png` (man before, man now, woman before, woman now) and `bodybuilder_before_after.png`: rounds 3 and 4 with the newest face, trunk and skin joined, so not all of it is mine; `movement.png` (rest, jaw open, smile, anger, fear, pain, effort; man and woman), `descent.png` (men: Europe, East Asia, Africa, South Asia, America), `tense.png` and `twelve_seeds.png` (both older than round 3). From a small CPU viewer in the session’s scratch folder.
