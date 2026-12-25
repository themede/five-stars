# The soft parts of the face

Session anat-face, 25 December 2026. Files: `forge/lib/anatomy/face.h`, `face_eye.inl`, `face_nose.inl`,
`face_mouth.inl`, `face_ear.inl`; the viewer `tools/anatomy/face_look.bat`. Everything is drawn from our own curves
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
| `ear` | plate folded into helix, antihelix with two crura, scapha, concha, tragus, antitragus, lobe; canal |

`iris`, `tear_line`, `caruncle`, `nose_side` and `gum_*` are additions to the list of the shared test.

## How to use it

```
face::soft(b)                    parts with the usual face of a man or a woman
face::soft(b, look)              another person: see Look in face.h
face::dress(b, head)             whole skin: `head` is a field WITHOUT nose, lips, lids and ears
face::carve(b, p, d)             only the openings
face::formOf(b)->mouth.red(p)    1 on the red of the lips, for painting
```

`Look`: noseLength, noseWidth, noseTip, noseHump, lipFull, mouthWidth, eyeTilt, eyeOpen, crease, earSize, earOut.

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

Blink: point i of `lid_upper` goes to point i of `lid_shut` while staying on the bed (`Eye::onBed`), not on a straight
line, which would pass through the ball. `eyeOpen` from 1 to 0 gives the shape at each step.
Jaw: the lower lip, `teeth_lower`, `gum_lower` and the tongue turn with it about the skull's `jaw_condyle`; the upper
ones stay. The slit is a plane cut 0.2 mm wide between separately blended lips, so they part without tearing.
An open mouth itself is not built.

## Landmarks added (skin points, owner: face)

`nose_root`, `pronasale`, `subnasale`, `alare`, `stomion`, `cheilion`, `tragion` in `landmarks.inl`; `endocanthion`,
`exocanthion` and `face_id` (number of the Form, not a place) are set by `soft`. No mark of others is changed. If the
skull's `bite_front` and `ear_canal` exist, the teeth and the canal follow them.

## Numbers

Read on 25 December 2026 in search summaries, not in the papers themselves (the main source, PMC6571015, is behind a
bot check), so take them as a guide:

| Measure | Published, mm | Here, man / woman |
| --- | --- | --- |
| eye opening, corner to corner | 30.9 / 29.6 (South Indian); 23.5 to 29 (Turkish volunteers) | 29.2 across the face, both |
| between the inner corners | 31.4 +- 2.5 (White, review PMC10371930) | 31.8, follows the skull's `eye` |
| opening height | 9.4 / 10.3 (cited in the same search) | 9.9 / 10.3 |
| nose width | 36.6 / 31.2 (BMC Oral Health 2019, s12903-019-0898-y) | 35.6 / 31.6 |
| root to tip | 49.4 / 47.5; tip stands out 21.0 / 20.2 (source population not named) | 51.9 / 50.5; 21.4 / 19.8 |
| mouth width | 51.1 / 47.3 (BMC Oral Health 2019) | 51.0 / 47.6 |
| red of the lips, upper | 5.9 / 6.5 (pubmed 35290428, 39198279) | 6.3 / 7.0 |
| red of the lips, lower | 11.2 / 11.6 (same) | 8.7 / 9.3: seen from the front, not along the curve |
| ear | 57 to 63 high, 30 to 32 wide (pubmed 12900628, 36051810, 10731092) | 63.5 x 34 / 59 x 31 |
| upper front teeth, width | 8.7, 6.8, 7.8 (pubmed 25858215) | 8.6, 6.7, 7.8 |

From memory, not checked: radii of ball and cornea, iris, lid thickness, lower teeth, molars, cartilage thickness, tilt of eye and ear.

## Looking

`tools\anatomy\face_look.bat build` once, then for example
`tools\anatomy\face_look.bat out.png -shots eye|nose|mouth|ear|teeth|head|all [-f] [-parts] [eyeOpen=0]`.
It runs on the processor, a few seconds a sheet. The head there is a stand-in made of our own sections, only for
looking. `-real` puts the face on the skull and muscles of the region instead; `-mesh` meshes every part and counts faults.

Proof, `proof/face/`: `man_woman`, `eye` (man, shut, woman), `nose_mouth` (man, then the woman's mouth), `ear`,
`parts_teeth`, `different_people`. The last row of that one stands on the skull of `claude/anat-skull-a5be9a` at
549108a in a scratch copy; the ragged places are its unfinished muscles.

## Checks

* `test.bat face` and `face -f`: 0 failed.
* `face_look -mesh`, grid 0.7 mm, man and woman, fat 0, .3 and 1: no part open or inside out. `muscle` changes nothing here. A few edges with three or more triangles stay where
  surfaces nearly touch (teeth, gums, ear, dome of the nose).
* **Red**: the `mesh` line of `forge look anatomy --set region=5` says FAIL, see Wiring.

## Wiring

1. `anatomy.cpp`, `makeMeshes`: the grid is a fourteenth of the box, up to 2.5 mm, and a lid is 1.9 mm thick. Parts of
   `Layer::Skin`, `Eye`, `Cartilage` and `Tooth` need `h = .0007f`. Tried and put back on 25 December, before the teeth
   were freed from their gum core: open edges 308 to 0, flipped edges 3236 to 1551, but still FAIL and the run went from
   3 s to 70 s. Not tried again after the last changes.
2. `skin.h`: use `face::dress` as described above.
3. The game mesh needs its own loops round lids, lips and nostrils; the slit and the lid edge are finer than any grid.

## What failed on the way

* `pow(sin(pi*u), .8)` at u = 1 is not a number, because the sine is slightly below zero. It broke the outer eye corner.
* A flat `Strand` shows ribs where it bends. `face::Tube` measures the way along the curve with the larger radius.
* Skipping a tube outside its box made a shelf over the nose tip: the skipped value and the true one differed at the border.
* Lids bounded by the present opening left the ball bare when shut. They are bounded by the open eye now (`zone`).

## Left

* Brows, lashes, wrinkles, an open mouth, a smile (muscles pull, PLAN.md section 7).
* The look on the finished skull, muscles and fat has not been judged, only on unfinished ones.
* Wings of a very wide nose (noseWidth 1.3) look a little like a bar from the front.
