# The anatomical body in the game

26 December 2026. `-newpeople`: the player wears the head, body and skin of `forge/lib/anatomy`, with clothes cut on that body and hair of strands.
Without it the game shows the portrait people on their body of ovals, with their own wardrobe: next to each other in the streets of New York the old
faces still look better, so they stay the default.

## What is where

| | |
| --- | --- |
| `assets/character/new_man`, `new_woman` | `resident.mesh`, maps of `body` and `head`, `hair/*.hair` |
| `assets/character/wardrobe_new` | the 141 garments for each, one `.cloth` file a garment; fabrics are shared with `wardrobe/fabrics.bin` |
| `forge/recipes/person/anatomy_skin.cpp` | writes mesh, maps and the tailor's stand |
| `forge/recipes/person/wardrobe/wstand.h` | reads the stand; `wbody.h` asks it instead of the ovals |
| `src/anim/HelperBones.h` | the helper bones |

Tags in `mat[3]` of the mesh: 111 / 112 head of man / woman, 113 / 114 their eyeballs, 115 skin of the body.

## Making everything anew

    forge\build.bat libs & forge\build.bat anatomy_skin & forge\build.bat wardrobe
    bash forge/cli/newbody.sh               # mesh, maps, stand: about 65 s
    bash tools/wardrobe/make_new.sh         # 282 garments: about 2 min.  ITEMS=puffer,parka WHO=man for a few
    tools\hair\hair.bat build grow & build\forge\hair_grow.exe -new

In this order: clothes and hair are made on the mesh. After a change of the face only the first and the last are needed.

## Which skin

A to D (`maps.md`) were laid on the corrected face and compared in the engine (`proof/game/skins_abcd.jpg`). **D, the mix, is worn.** A and B are even
like wax; C leaves patches of the portrait on the forehead; D has the life of the photo without its patches. The scan in it (`human_skin_5`)
is CC0, see `assets/character/LICENCE.txt`. The portrait in it is our own.

Head and body come out of one bake with one set of pigments, so there is no step at the neck. A darker or lighter person is one colour of the draw,
`exp(-M * change of melanin)`, the same for head and body.

## Clothes

A garment is a thing of its own, hung on the body and taken off again; none is part of the body mesh. At run time a layer is pushed out by what is
under it, over about 6000 cells of skin (`cells.bin`), and skin that is covered is not drawn.

The patterns were not touched. They ask the body how far away it is and which bones move it; the answer now comes from a **stand**, the distance to the
real skin with arms and legs a little apart, instead of from ovals. So all 141 were refitted by changing one file.

Traps found on the way:

* **Under the armpit the side of a thick coat is nearer to the arm than to the ribs.** It took the weights of the arm and tore open when the arm went forward.
  The old wardrobe has this hole too. The cutter now says which side a point is on (`Stand::split`), not the distance.
* The arm has cells of its own; the upper arm must be counted by its helper bones too, or skin under a short sleeve goes missing.
* The plane between arm and trunk must lean outwards below the armpit (`Stand::over`). Carried straight on it cut the waist off at 6 cm, and high
  waistbands went into the body.
* The real seat has a cleft; cloth goes straight across (`bridged` in `wbody.h`), and so does the rib of a hem.
* `arm()` of the stand has to end at the hand: a glove was cut round the hip as well.

## Helper bones

A joint skinned between two bones loses volume when it bends. `withHelpers` splits a pair of weights e, 1-e into e², 2e(1-e), (1-e)², the middle going to a bone that
turns half as far. Bones 92 to 101 are the arms, 102 to 111 the legs (`MAX_BONES` is 112). Files keep the plain bones; the split happens
at upload, for skin of tag 115 and clothes worn on it, so nobody else pays.

## Hair

`HAIR.md`. The new heads have no painted hair and no lash blades, so the grower finds the edge of the lids by looking from the front, and takes the hair line
from the curve the skin maps are made with (`anatomicalLine` in `forge/lib/hair/head.h`, a copy of `hairline()` in `maps_skin.inl`: change both).

## Was and now

`proof/game/old_new_man.jpg`, `old_new_woman.jpg`: New York, same lenses, 14:00 and 21:30; rows `before2` are the default look, rows `fin` are `-newpeople`.
Made with `tools/people_look/game.ps1`, without and with `-More "-newpeople"`.

* **The old faces win.** They are more expressive and better proportioned, and read as a person from ten metres. This is why the new look is behind a flag.
* Better in the new one: no step or dirt at the neck, one skin from head to toe in any tone, open eyes with real lids, brows and lashes that are hair, a body with muscles.
* Clothes are on a par. Closed armpits are better than in the old set.

Weak, in the order it matters: the underside of the nose is flat and the man's jaw heavy; the look is empty when nothing moves the face; short stubble reads as
red specks close by; long skirts and coats puff up when running; nicks the size of a fingertip at the armpits of the thickest coats; palms darken with the tint.

## Measured, 26 December 2026

The work machine, 1920x1080, `-bench 300 -novsync`, face filling the picture, village; only runs with nobody else on the card count:

| | card, ms | frame median, ms | card memory, village | card memory, New York |
| --- | --- | --- | --- | --- |
| default look | 3.90, 3.90, 3.90 | 5.22, 5.39, 5.67 | 4027 MB | 6206 MB |
| `-newpeople` | 3.94, 4.07 | 6.79, 5.48 | 3994 MB | 6046 MB |

In New York the frame time could not be compared: other sessions' games held the card, and both looks then slowed twenty times over.

Tests: `anatomy`, `anatomy_bend`, `anatomy_move`, `anatomy_skin` 0 to 7, wardrobe on both sets, hair 187 of 187: green. `anatomy_shapes` woman: the one red line known from `skin.md`
(strongman 3.2 % light, limit 3). Nine body tests: the same as main, two red there as well (`touch_shape_fit`, `body_fit_logic`).
`proof/game/`: `walk_new_york.jpg`, `face_moves.jpg`, `skin_tones.jpg`.

Hair on the new heads, after the merge: `hair_strands` given the files of `new_man` and `new_woman`: 187 good, 0 bad. `-vkvalidate`, face close up, man and woman: 0 messages.
Brows follow a frown and stubble follows the open jaw (`hair_face.hlsl` knows tags 111 and 112); lashes in a full blink were not caught close enough to judge.
`hair_cards` with its paths turned to the new heads: 22 checks out of limits (buzz, quiff level 1, pixie levels 1 and 2, ponytail, ringlets level 0, waves), mostly the outline.
Nothing in the game draws these cards yet; whoever wires them in for far heads must mend that first.
