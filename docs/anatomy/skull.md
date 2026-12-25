# Skull and neck (session anat-skull, 25 December 2026)

Files: `skull.h`, `skull_frame.inl` (the head ruler), `skull_shapes.inl` (drawing tools), `skull_bones.inl`, `skull_neck.inl`,
`skull_muscles.inl`. Drawn from nothing: no mesh, scan or old head was read.

## How it is made

* **Ruler.** `HeadFrame`: millimetres, x from the midline, y above the Frankfurt plane (world y 1.673), z forward.
  `HeadFrame(female).toWorld(...)` gives metres. The man is drawn; the woman goes through a gentle warp (narrower, shorter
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
| braincase length | 188 (head about 199) | 184 (head about 195) |
| braincase breadth | 141 (head about 151) | 133 (head about 143) |
| across the cheekbone arches | 136 | 129 |
| across the jaw joints | 123 | 116 |
| chin to top of the bone | 219 | 208 |

Targets for length, breadth and eyeball are from `PLAN.md`. Chords, breadths and heights of the face, sizes of the neck
bones and all points between them are **general craniometry and anatomy from memory**, not looked up.

Different in form, man / woman: brow ridge and glabella strong / nearly flat; forehead leans back / upright with two bumps; angle
of the jaw turned out, sharper / smooth, more open; chin broad with two corners / narrow; mastoid, neck line and shield cartilage
large / small. `muscle` changes the thickness of chewing and neck muscles, little that of the face. `fat` changes nothing here.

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
`levator_scapulae` (ends at the mark `scapula_top`). Without them the neck has holes.

## Checks

* `tools\anatomy\test.bat skull` and `skull -f`: 0 failed.
* Sheet: reads as a skull and neck from front, side and back; proof in `proof/skull/`.
* Meshing and building in the viewer: 4 s for the bones, 22 s for bones and muscles (busy computer).
* **Not green on the sheet**, so this done criterion is not met: `mesh` FAIL (flipped edges: bones 348 man, 328 woman; with muscles about 11 200
  and 13 100) and, with muscles only, `unwrap` FAIL (overlap 2.2 and 2.7 %, thousands of tiny pieces). `frontalis` and `platysma` look
  full of holes there; on a finer grid (1 mm) they are whole. Cause and cure: Wiring 1 and 2.

## Wiring (requests to the lead)

1. `forge/core/field.cpp:62`: `out.orient()` at the end of `surfaceNets` turns single triangles by their normals, although `quad`
   has wound them correctly. On a scratch copy without that line all my parts have 0 flipped edges (thousands before).
   Edges with 3 and more triangles remain, a warn. Other users of `surfaceNets` were not tried.
2. Viewer: the step comes from the box of a part, so a thin sheet in a big box is meshed at 2.5 mm: `platysma` is 2 mm thick, `frontalis` 3.
   A step per part (about 0.8 mm for them) would show them clean.
3. `forge look` does not rebuild after a change in `forge/lib/anatomy` (`forge/cli/forge.cpp:113` watches the recipe, core headers and libraries)
   and shows the old body. Until that is changed delete `build/forge/forge_anatomy.exe` before a look.
4. `disc_c7` lies under C7 and waits for the first chest bone of anat-trunk; the middle of C7 is at (0, 1.528, -.008), its top looks 17 degrees forward.
5. On this branch breastbone, collarbone, ribs and shoulder blade are missing, so the lower ends of `sternocleidomastoid`, `sternohyoid`,
   `scalenes`, `levator_scapulae` and `platysma` were set by marks and by eye. Look at them after the join.

## Left

* The teeth are missing on purpose (anat-face); without them the mouth looks open.
* No seams between the skull plates, no inside of the braincase, simple base of the skull.
* The upper inner edge of `orbicularis_oculi` is lumpy where it meets `corrugator`; its outer edge is a little ragged.
* The pterygoids, omohyoid and the small muscles under the skull are not built (hidden).
* Pictures in `proof/skull/` named `man_*`, `woman_*` come from a small CPU viewer in the session's scratch folder, `sheet_*` from `forge look`.
