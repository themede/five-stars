# The soft parts of the face

Session anat-face, 25 December 2026. Files: `forge/lib/anatomy/face.h`, `face_eye.inl`, `face_nose.inl`,
`face_mouth.inl`, `face_ear.inl`, `face_skin.inl` (soft layer between them), `face_move.inl` (blink, jaw, lips), `face_pose.inl` (moods), `face_people.inl` (descent); the viewer `tools/anatomy/face_look.bat`. Everything is drawn from our own curves
and numbers; no ready-made head was read or measured.

## What is built

| Part | Form |
| --- | --- |
| `eyeball` | ball of 11.8 mm radius with the cornea as a second sphere (7.8 mm) that stands 1 mm out |
| `iris`, `tear_line`, `caruncle` | shallow cone with a pupil 3 mm behind the cornea; wet edge on the lower lid; the pink corner |
| `upper_lid`, `lower_lid` | folds 1.8 to 1.9 mm thick lying on the ball, with crease and the fold above it |
| `eye_fat`, `cheek_fat` | cushion behind the ball and pads under the lower lid; malar pad running down to the lip, buccal pad |
| `nose_septum`, `nose_side`, `nose_tip` | plate in the midline; upper side cartilages; lower ones: foot, columella, dome, wing |
| `nose_wing` | the comma of fat and fibre round the nostril |
| `upper_lip`, `lower_lip` | elliptic roll that carries the red, border ridge, tubercle, columns of the philtrum, sinking corners |
| `teeth_upper`, `teeth_lower`, `gum_*` | 14 separate crowns each, incisors, canines, premolars, molars; gums with points between the teeth |
| `tongue` | root to tip, with its furrow |
| soft layer, no part of its own | thickness added to the head's skin by `dress`: round the mouth 4 to 5 mm, chin, between the brows, cheekbone, beside the nose; philtrum; the cheek behind the fold from nose to mouth |
| `ear` | plate folded into helix, antihelix with two crura, scapha, concha, tragus, antitragus, lobe; canal |

`iris`, `tear_line`, `caruncle`, `nose_side` and `gum_*` are additions to the list of the shared test.

## How to use it

```
face::soft(b)                    parts of the person in b.who: man or woman, variation, age, shape.fat
face::soft(b, eyeOpen)           the same with the eyes 1 open to 0 shut
face::dress(b, head)             whole skin: `head` is a field WITHOUT nose, lips, lids and ears
face::carve(b, p, d)             only the openings
face::moveOf(b, p)               what the vertex at p needs to blink, speak and smile
face::formOf(b)->mouth.red(p)    1 on the red of the lips, for painting
```

`Look::of(who)` turns `Who` into the measures of the face; nothing else in the face reads `Who::v`.

**Prefer `dress` to `carve`.** The lids need the head's flesh moved out of the way first. `carve` on a skin that has
grown over the eyes cuts a deep hole instead of laying a lid on the ball. A head given to `dress` must leave out parts of
`Layer::Skin`, `Layer::Eye`, `Layer::Tooth` and all `nose_*`: they already hold their final thickness and take no fat.

## Named edges, for lids and lips that move

`face::formOf(b)->edges["..."]`, metres, model space, side +X.

| Name | Points | Curve |
| --- | --- | --- |
| `lid_upper`, `lid_lower` | 41, inner to outer corner | the edges as `eyeOpen` has them |
| `lid_shut` | 41, same order | where they meet when shut, close to the lower lid |
| `lid_crease` | 41, same order | crease of the open upper lid |
| `lip_slit` | 10, midline to corner | line between the lips |
| `lip_border_upper`, `lip_border_lower` | 10, same order | border of the red |

## The face that moves

`face::Mover m(b)`, built after `skull::muscles` and `soft`. `m.posed(p, pose, kind, normal)` says where a point goes; `m.shape(points, pose)`
gives the ways as a list for storing. The numbering of points never changes, so one mesh carries every shape.
`Pose` is the game's `pm::FacePose` plus `stretch`, `flare`, `chin`. `face::mood(name)`: rest, blink, down, up, aside, open, wide, oh, smile,
laugh, anger, fear, pain, effort, surprise, sad.

* Kinds: Skin, Skull, Jaw, Tongue, Ball, Wet (lining of the mouth and the lids).
* Skin follows the `pull_*` marks of the skull's muscles; lids slide on the ball and follow the gaze; lips and lining stay out of the teeth.
* The jaw opens .30 rad at 1 and glides 5 mm forward. `skull::Mover` has its own, finer jaw: joining the two is not done.
* **Pass the normal of the resting skin**: at the slit it alone tells upper from lower lip. Move before `uneven()`.
* The game mesh has no teeth and tongue yet; the viewer adds the parts `teeth_*`, `gum_*`, `tongue`.
* Lead: `moveFace` in `shaders/common.hlsli` still has the constants of the two old heads (`portraitLocal`, `faceBall`, slit, pivot).
* No review and no test of its own yet; looked at in pictures only (`moods.jpg`). The old check `-moves` covers blink and jaw shares.

## Descent

`face::descend(who.v, Descent::African)` before the body is built shifts existing `Variation` numbers; the person's own numbers stay on top.
Seven values, `Any` changes nothing. Directions (nose width and bridge, lips, fold of the lid, cheek width, bite) are textbook
knowledge from memory, the amounts are ours and unchecked. A high `lidFold` with a low `noseBridge` draws skin over the inner corner of the eye.
Some young people get bags under the eyes, from a mixture of their other numbers. Crooked noses come from `noseBend` through `uneven()`.

## Landmarks added (skin points, owner: face)

`nose_root`, `subnasale`, `pronasale`, `alare`, `stomion`, `cheilion`, `tragion` come from `faceMarks(b)` in
`landmarks.inl`. It hangs them on the bone marks `nasion`, `nose_spine`, `nose_side`, `bite_front`, `bite_canine` and
`ear_canal`, with typical places while the skull does not set them, so the face moves with the skull.
`endocanthion`, `exocanthion` and `face_id` (number of the Form, not a place) are set by `soft`. `soft` also moves the mark `eye` back by
2.4 mm (woman 2.9): the first place stood 19 mm before the outer rim of bone, a stare; people have 16 to 17. The muscles are built
before that and still use the old place.

## Spread: how people differ

One sd of each `Variation` number. "Read" means read in a search summary or abstract, not in the full paper.

| Number | One sd | Where from |
| --- | --- | --- |
| `noseLength` | 2.2 % here, 1.6 mm by the bone | read: 3.8 of 49.4 mm, 3.6 of 47.5. Both used to give it in full, and long noses lay on the lip |
| `noseWidth` | 2.5 % here, 7 % by the bone | read: 2.71 of 32.3, 2.92 of 35.2 (Folia Morphologica; which column is which sex is not certain) |
| tip forward | .9 mm by length, 1.0 by bridge, -.3 by tip | split is ours; read: whole sd 2.0 / 1.9 mm |
| `noseBridge`, `noseTip` | 1.3 mm, 1.5 mm | memory |
| `lips` | 24 % man, 20 % woman | read: upper red 5.9 +- 1.62 (pubmed 35290428), 6.47 +- 1.36 (39198279) |
| `mouthWidth` | 7.5 % | read: 3.92 of 48.9, 4.06 of 51.6 (Folia Morphologica) |
| `eyeSize` | 4 % wide, 7.5 % high | memory |
| `eyeTilt` | 2.2 degrees | memory, no source found |
| `lidFold` | crease and covering fold | memory |
| `earSize` | 6.5 % | read: 57.62 +- 5.03, both sexes together; within one sex from memory |

* **Age**, from 30 on, at 75 years: the fold sags over the crease, most at the outer corner; the eye opens 23 % less; a
  bag of about 1.3 mm with a groove of about the same depth under it; lips thinner by half of their fullness factor (upper red 27 % lower), their
  border and the philtrum flatter, corners 2.3 mm lower; upper lip 1.6 mm longer while the teeth stay; tip of the nose 2.0 mm lower; the ear grows
  .22 mm a year (Heathcote 1995, through a review); cheek fat 3.2 mm lower. The directions are
  published, the amounts other than the ear's are from memory. The crease from
  nose to mouth and wrinkles belong to anat-skin (`skin_fat.inl`, `years`); here only the cheek behind it grows fuller.
* **`shape.fat`**: hollow cheeks and deep eyes when dry, full cheeks and narrower eyes when stout; amounts from memory.
  `shape.muscle` changes nothing here. The double chin belongs to anat-skin.

## Numbers

Read on 25 December 2026 in search summaries, not in the papers themselves (the main source, PMC6571015, is behind a
bot check), so take them as a guide:

| Measure | Published, mm | Here, man / woman |
| --- | --- | --- |
| eye opening, corner to corner | 30.9 / 29.6 (South Indian); 23.5 to 29 (Turkish volunteers) | 28.4, both |
| between the inner corners | 31.4 +- 2.5 (White, review PMC10371930) | 31.8 / 29.4, follows the skull's `eye` |
| opening height | 9.4 / 10.3 (cited in the same search) | 9.5 / 10.1 |
| nose width | 36.6 / 31.2 (BMC Oral Health 2019, s12903-019-0898-y) | 35.6 / 31.6 |
| root to tip | 49.4 / 47.5; tip stands out 21.0 / 20.2 (source population not named) | 52.4 / 50.7; 19.3 / 17.3 |
| mouth width | 51.1 / 47.3 (BMC Oral Health 2019) | 51.0 / 47.6 |
| red of the lips, upper | 5.9 / 6.5 (pubmed 35290428, 39198279) | 5.2 / 6.5, seen from the front |
| red of the lips, lower | 11.2 / 11.6 (same) | 9.2 / 9.8: seen from the front, not along the curve |
| ear | 57 to 63 high, 30 to 32 wide (pubmed 12900628, 36051810, 10731092) | 63.5 x 34 / 59 x 31 |
| upper front teeth, width | 8.7, 6.8, 7.8 (pubmed 25858215) | 8.6, 6.7, 7.8 |

From memory, not checked: radii of ball and cornea, iris, lid thickness, lower teeth, molars, cartilage thickness, tilt of eye and ear.

## Looking

`tools\anatomy\face_look.bat build` once, then for example
`tools\anatomy\face_look.bat out.png -shots eye|nose|mouth|ear|teeth|head|all [-f] [-parts] [eyeOpen=0]`.
It runs on the processor, a few seconds a sheet. `-seed N` and `-figure 1..7` pick a person, and any
number of `Variation` can be set by name. The head there is a stand-in made of our own sections, stretched by the same
`Variation`, only for looking. `-real` puts the face on the skull and muscles of the region instead; `-mesh` meshes
every part and counts faults; `-skin` puts it on the whole skin with fat and folds, `-sizes` prints depths and
measures, `-moves` tries blink and jaw; `-pose name,name|all [-close] [-fresh]` draws the game mesh in a mood (`-fresh` after any change of shape); `-descent 1..6`; `-uneven` shows the face after `uneven()`; `-lids` measures the gap between lids and ball.

Proof, `proof/face/`: `before_after` (same cameras, man and woman, middle age and 75; the "before" side has no age folds,
the viewer did not draw them then), `people_seeds` (seeds 1 to 12 at 20 and 75, figures 1 and 7; made just before the last touch to the tragus),
`eye` (man, shut, woman, man of 75), `parts_teeth`; those four are from round 2.
`rounds_3_4` (game mesh, before and after) and `moods` (moods, faces of different descent) show the last state.

## Checks

* `test.bat face`, seeds 0 to 6, figures 1 to 7, ages 18, 55, 75, 90 and seeds 1 to 6 at 75, man and woman: 48 runs, 0 failed.
* `face_look -mesh`, grid 0.7 mm, the same 48 people and 8 extremes (every number at +-2.5 sd, also at age 90 with fat 0
  and 2): no part open or inside out. A few edges with three or more triangles stay where surfaces nearly touch (lids,
  teeth, gums, ear, dome of the nose).
* `face_look -lids`, the same 56: after `uneven()` no lid point enters the eyeball, cornea included; the smallest gap is .07 mm.
* `face_look -moves`, the same 56: lids meet within .1 mm, deepest .03 mm into the ball, upper lip 0 and lower lip 1 of the jaw.
* After rounds 3 and 4 all of these were run again on the final shape, 0 failed; the lining of the mouth changed once more, then 6 people again.
* `forge_test_anatomy_skin`: red for the wasted woman's waist and chest and for one triangle at the ear of man 3 at 75, the same numbers
  without rounds 3 and 4; other red lines are its time limit on a busy machine. `anatomy_shapes`: two red lines at crotch and armpit of the mixed bodies.
* `forge look anatomy_skin --nolod --set real=1`: mesh ok, `unwrap 1` FAIL (.339 % at the mouth), before rounds 3 and 4; not run since.
* **Red**: some triangles are turned over, see Wiring 1. The `mesh` line of `forge look anatomy --set region=5` said FAIL
  when last run, before the variation went in; not run since.
* **Not tested**: face motion in the game; `forge look anatomy` after these rounds.

## Four rounds of review

Each round was looked at by a fresh reviewer on the varying skull with fat (`-skin`).

| Round | Found | Corrected |
| --- | --- | --- |
| 1 | nose length and width counted twice (bone and skin), no root, tip and wings one sausage, flat gap to the cheek | factors cut, root filled, wider sides that run into the cheek, own wings |
| 1 | stare: ball 19 mm before the outer rim, outer corner too far forward | ball 2.4 / 2.9 mm back, corner back, upper lid 1.8 / 1.1 mm over the iris, lower .2 |
| 1 | lips stuck on, shelf under the lower one | soft layer round the mouth, softer border, philtrum, wider corners |
| 1 | ear a plate with a gap | closer, front edge grows out of the cheek |
| 2 | stout: mouth in a trench; dent under the nostril; boxy underside of the nose | lips go forward with fat; sill; rounded |
| 2 | pit at the inner corner, pink wedge at the outer one, double fold, sausage bag | filled, narrowed, fold varies along the lid, bag fades outwards |
| 2 | woman: a man's distance from nose to mouth; old lips too full; extremes collide | mouth 1.7 mm higher, fuller upper red, shorter nose; lips thin with age; limits |
| after | small holes before the ear canal and by the lobe | tragus solid behind, foot of the ear lower |
| 3 borders | band of fat hung over the upper lid, eye in a trench: the head's fat bridged the sockets, 10 mm too thick at the root of the nose | `Soft::room` limits how far the head may come forward round the eye; anat-skin also closes less there |
| 3 | stout lips drowned; no furrow behind the wing; inner corner an open wedge | `roomMouth`; furrow 1.1 mm; larger caruncle |
| 4 woman | cheekbone a shelf over a hollow | 2.7 mm under it (man 1.5), one round form |
| 4 | lower face as wide as a man's, broad flat chin | drawn in up to 2.6 mm a side between jaw angle and chin; narrower chin |
| 4 | brow one straight bar | glabella 1.3 mm flatter, softer upper edge of the socket |

Still bad, in the face itself: seen from three quarters a dark red gap stays between ball and inner corner; the brow of a woman is
still rather straight; her nose bridge is a sharp ridge; a very wide old nose (seed 3) is boxy; a line of
light runs round the wing in profile; fine ticks at the corners of the mouth; specks behind the bowl of the ear.

## Wiring

1. `forge/core/field.cpp:62`, `out.orient()` at the end of `surfaceNets`, turns good triangles over: it trusts vertex
   normals, and at a sharp edge those point anywhere. Woman, seed 3, lower lid: 157 edges walked twice the same way with
   it, 32 without: two for each of the 16 pinched edges. The same held for every part of that woman, tried in a scratch
   build. The quads are already wound right, so the call can go; other users of `surfaceNets` were not tried.
2. A volume should be taken about the middle of the part. From the ground, 1.7 m below, a few turned triangles gave a
   lid of 1.4 ml a volume of -26 ml, and so "inside out".
3. `anatomy.cpp`, `makeMeshes`: the grid is a fourteenth of the box, up to 2.5 mm, and a lid is 1.9 mm thick. Parts of
   `Layer::Skin`, `Eye`, `Cartilage` and `Tooth` need `h = .0007f`. Tried and put back on 25 December, before the teeth
   were freed from their gum core: open edges 308 to 0, flipped edges 3236 to 1551, but still FAIL and the run went from
   3 s to 70 s. Not tried again after the last changes.
4. (done by anat-skin: loops round ear, nostril, lips, a pocket for the mouth) Skin maps: `formOf(b)->mouth.red(p)` gives the true border of the red.
5. `skin_fat.inl`, `headHollow`: keep the small radius at the socket and the root of the nose. A larger one brings the band over the lid back until `room` cuts it.
6. Eyeballs after `uneven()`: the shift makes a ball up to .14 mm out of round in seeds 1 to 6 (.30 at 2.5 sd). An eye that
   turns has to stay a true ball: move it whole by `uneven(b, eye)`. Lids then touch it by up to .05 mm in seed 3 (.20 at
   2.5 sd). Taking the whole eye region, lids too, by one shift near the ball would remove both.
7. `meshStats` leaves out needle triangles and then counts their edges as open: upper lip, man of 55, 8 open edges in a
   closed mesh. `project` leaves up to 40 points of a lid mesh more than .05 mm off the surface at sharp edges.
8. `skin_fat.inl`, `hollow()` and `onFace()`: lumpy cheeks, ledges on the temple, bands from eye to ear; few jowls at 75; a seam down the
   midline of forehead and chin, because the slope of the head field is not zero at x = 0.
9. Neck of the athletic woman (figure 4): nearly as wide as the jaw, two sharp cords in front, a dark patch at the angle of the jaw.
10. Eye muscles are built at the old place of the eye, 2.4 to 2.9 mm further forward.
11. Skull: the nasal bones should follow `noseBridge`, or a high bridge is all skin.

## What failed on the way

* `pow(sin(pi*u), .8)` at u = 1 is not a number, because the sine is slightly below zero. It broke the outer eye corner.
* A flat `Strand` shows ribs where it bends. `face::Tube` measures the way along the curve with the larger radius.
* Skipping a tube outside its box made a shelf over the nose tip: the skipped value and the true one differed at the border.
* Lids were kept clear of the white ball only, and the upper one cut .2 mm into the cornea. They are clear of both now.
* Lids bounded by the present opening left the ball bare when shut. They are bounded by the open eye now (`zone`).

## Left

* Brows, lashes, wrinkles. Rounds 5 to 10 (all figures, seeds, ages, movement, cost) were called off by the user.
* A long, sinking nose (noseTip -2, old) looks a little like a bar from the side; very thin lips leave a hairline gap.
* Wings of a very wide nose (noseWidth 1.3) look a little like a bar from the front.
