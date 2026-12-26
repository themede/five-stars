# The people of the street

Until 26 December 2026 everybody but the player was a smooth figure in flat colours made by `TfTailor` (`src/game/Townsfolk*`).
Now they are made of what the player is made of: the anatomical bodies, their skin (map D of `docs/anatomy/maps.md`, the user's
choice), and the garments of the wardrobe. The old figures stay behind `-oldfolk`; `-plainfolk` is what it always was.

## Who somebody is

One number, as before. The low bits are the model and tint of `Townsfolk`; bits 16 and up hold one of 24 faces. `Townsfolk::whoIs`
turns the number into `street::Who`: the persona of the cast, the outfit of its dress and tint, a number of one's own (`salt`).
Weather, hour, place and trade still choose the dress; nothing of that was touched.

## How one is made (`StreetPeople::cook`, on three threads of low priority)

1. `dressFor` (StreetDress.cpp): the outfit in terms of the wardrobe, each piece in the nearest dye, coloured as the outfit says.
2. `fitOutfit` (WardrobeFit.cpp): layers over each other, hidden skin and cloth cut away. The same code dresses the player.
3. The head of the body, moved by `shapeFace` (StreetBody.cpp): jaw, chin, cheeks, nose, lips, brow, length, age, child.
   The eyes stay in place, because the shader looks for them there.
4. `sewExtras` (StreetExtras.cpp): what the wardrobe has not got. Then `growHair` (StreetHair.cpp): strand cards.
5. `Build`: fat, muscle, child, woman, old back, put on skin, cloth and hair alike, so nothing comes through anything.
6. `coarser` (StreetFar.cpp): clustering of the points for far off, colours in the points, no maps.

Skin tone, brows, stubble, beard, the roots of the hair, lips, spots and folds of age are laid on in `shaders/street_skin.hlsl`
from sixteen rows of numbers per person. No picture is made for anybody: all share the maps of two bodies and one set of fabrics.

## Levels

| | from | what | shadow and rays |
| --- | --- | --- | --- |
| near | 0 to 4.5 m, 40 people at most, cooked when asked for | second level of body, face and garments, maps, live face | coarse |
| mid | to 14 m | third level, maps, live face | coarse |
| coarse | to 32 m | clustered at about 3 cm | coarser |
| coarser | beyond | clustered at about 8 cm | itself |

220 people are kept; the one not seen for longest goes. Three go to the card per frame. Until somebody is cooked the old figure is drawn.

## Numbers

Before (Fifth Avenue, 13 h, 1440x810, RTX 5070, `-bench 400`): 16.7 ms mean, 13.9 median, 30.9 for the slowest twentieth; card memory 5493 MiB.
After: see the end of this file once measured.
