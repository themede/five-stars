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
5. `NeckSeam`: the lower edge of the head is put back on the body after shaping, with a strip of skin behind the joint.
   `Build`: fat, muscle, child, woman, old back, put on skin, cloth and hair alike, so nothing comes through anything.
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

220 people are kept; the one not seen for longest goes. Three to twelve go to the card per frame, the nearest first. Until somebody is cooked the old figure is drawn.

## Numbers

Fifth Avenue, 13 h, 1440x810, RTX 5070, old figures and new people by turns of twelve frames within one run
(`-folkcost -bench 1400 -novsync` with `PM_GFX_PROFILE=1`; other programs slow both alike, so the difference holds on a busy machine):

| run | card, old | card, new | frame, old | frame, new |
| --- | --- | --- | --- | --- |
| 1 | 2.67 ms | +0.51 | 10.51 ms | +0.10 |
| 2 | 3.03 ms | +0.47 | 13.20 ms | +0.10 |

Medians; the lower quarter says +0.46 and +0.54 on the card, +0.19 and -0.05 for the frame. Runs of one kind after another were
useless that day: the old figures alone gave from 14 to 114 ms.

Card memory: 5173 MiB against 4981 with `-oldfolk`, that is 192 more. The player wears the portrait body unless `-newpeople` is given, so
the street brings its own two bodies: their maps in block compression, the fabrics shared with the player's wardrobe (704 more without that).

## Who is one of them

Pedestrians, queues, events, everyday scenes, seasons, trade, people of the towers and the subway, police, wardens, medics, firefighters,
tow crews, riders of motorcycles, scooters, pedicabs, carriages, and other players in New York. The services are the last of the cast,
have no share, and `lookFor` never picks them: they are sent for by name.

Nobody sits in cars, taxis and buses: there never was a figure there. Riders beyond 38 m are the baked ones. The old city
outside New York has no Townsfolk. Whoever has not been cooked yet is an old figure for a moment; the nearest are cooked first.

## Pictures and flags

`-folkcam` puts a `-cam` view (ahead, aside, eye, look, which, 0, fov @hour) before a walker and follows them. `-oldfolk`: the old figures.
`tools/street/view.bat` builds a viewer without the city: `street_view.exe out.png the_banker,the_lawyer front,neck,body 400`.

## The files the game needs

`assets/character/new_man`, `new_woman`, `wardrobe_new` (about 200 MB) are in git; docs/anatomy/game.md says how they are
baked. Without them the street goes back to the old figures by itself.

## Before and after

Left the old figures, right the new people, same camera, hour and persons: `proof_street/near.jpg` (2, 5 and 15 m), `street.jpg`, `rain.jpg`, `night.jpg`.

## Weak

* Full and long beards are cards that read as shingles within a metre. Tight dark hairdos have a toothed line at the forehead.
* Blouses and turtlenecks of women break under a coat, so they are not worn there.
* A headscarf can let a spot of the blouse through at the back. Walkers in couples sometimes overlap, as they did before.
* A person who comes round a corner on a slow machine can be an old figure for a few frames.

