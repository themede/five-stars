# tex-ground: asphalt, pavement, setts, earth, lawn

The session's common toolset: `forge/lib/materials/ground_tools.h`.
A surface is assembled from separate objects (stones, clods, grass blades) that are
laid one after another and wrapped across the edge of the tile.

"Blotchiness" below: the spread of brightness of a tile blurred to 8×8 cells, in percent
of the mean. It is what the eye uses to find a repeat from afar; less means better.

## Round 1: asphalt, earth, lawn

Three weak spots: black ragged holes instead of cracks, and the same pattern in the earth;
a lawn of identical little worms; clouds that make a 4×4 repeat visible at once.

After:

- **asphalt**: crushed stone of two sizes (4–16 mm) packed tight and rolled flush,
  with bitumen and sand between; the tops are worn by wheels and shine a little, some
  stones are knocked out. Thin branching cracks 2–5 mm wide instead of holes;
- **earth**: clods from 4 to 48 mm with rounded faces, pebbles, rootlets,
  dry stalks;
- **lawn**: about 40 thousand separate grass blades in tufts, folded lengthwise, with dry
  cut ends; earth shows between them, 10 % are dry, a slight lean to one side;
- large blotches are taken out (`even`): the game itself puts its own large spots on the ground.

| | Blotchiness, % | Average colour | Baking, s |
| --- | --- | --- | --- |
| asphalt | 4.2 → 0.6 | .312 .319 .333 → .302 .304 .311 | 0.7 |
| earth | 3.6 → 0.4 | .507 .463 .394 → .468 .415 .344 | 0.2 |
| lawn | 6.3 → 0.8 | .292 .340 .208 → .297 .333 .197 | 0.2 |

Earth and lawn are now 1024 points instead of 512: a grass blade 3 mm wide does not fit
in 512 points.

## Round 2: pavement and setts

Three weak spots: blue and yellow slabs look painted, and the "stone" is noise;
the concrete has no traces of work or life; the tone of the slabs alternates and gives away the repeat.

After:

- **granite** is assembled from crystals of three minerals (feldspar, quartz, mica),
  each with its own colour, gloss and height. The slabs are grey, slightly warmer or colder
  than one another; each row is cut its own way; a 9 mm joint with sand, the edges worn and
  chipped in places, darker at the joint;
- **pavement**: broom finish across the direction of walking, a smooth 5 cm trowel border,
  a rounded shoulder at the joint, every third joint wide with a bitumen strip, sand grains,
  pores, chips, chewing gum, a few thin cracks;
- spilled stains were at first sharp and counted towards the 4×4 repeat, so they became
  soft and pale.

| | Blotchiness, % | Average colour | Baking, s |
| --- | --- | --- | --- |
| setts | 4.8 → 2.1 | .531 .527 .505 → .533 .521 .495 | 0.6 (was 2.9) |
| pavement | 4.8 → 1.2 | .555 .545 .525 → .558 .548 .527 | 0.5 (was 1.0) |

For these two the pattern of joints is also part of the blotchiness, so it does not fall to zero.

## Round 3: what the street was missing

Viewing in the game's lighting (`--light` from tex-view) showed that the wear patches on
the asphalt from round 1 read as suede. They are weakened by half, blotchiness
0.6 → 0.3 %.

New materials, all our own, without any lettering:

| Name | What it is | Size | Baking, s |
| --- | --- | --- | --- |
| `setts` | split granite setts of old streets: pillowed, with worn tops, sand and moss in the joints | 2.4 m, 2048 | 0.5 |
| `hexpavers` | hexagonal pavers along the park | 2.8 m, 2048 | 0.8 |
| `gravel` | crushed stone in four layers, dust on the shoulders of the stones | 1.6 m, 1024 | 0.2 |
| `leaves` | fallen leaves on the ground: plane, oak, ginkgo, small ones; veins, dry edges, stalks | 2.0 m, 2048 | 0.8 |
| `asphalt_patched` | a trench closed with fresh asphalt, bitumen along the joint; old cracks filled with bitumen, a crack network | 4.8 m, 2048 | 1.8 |
| `manhole` | a cast-iron cover in asphalt, its own pattern: a star of diamonds in a ring of slanted bars | 0.8 m, 1024 | 0.2 |

Weak spots along the way and what was done: the leaves were lemon-coloured with a black outline
(toned down, the edge lowered to the ground); the bitumen on cracks wriggled like a worm (now
a polyline of short segments); an old crack ran on top of the new trench (order
fixed); some stones had a bluish cast.

`asphalt_patched` is laid as a strip along the street, not over an area: the trench runs along
the u axis and repeats every 4.8 m. `manhole` is one cover per 0.8 m square,
the corners are filled with the same asphalt.

### Requests

- **tex-walls**: `near` in `walls_kit.h` and `walls_masonry.h` is a macro from
  `windows.h`, `forge.exe` does not build with them. Rename. Sent
  as a message on 24 December.

## Round 4: repeat and low angle

Three weak spots: light slabs and yellow leaves gather in groups, and a group
is visible in every repeat; the clouds on concrete make a grid from 15 m; `far` in my file
broke the `forge.exe` build (the same kind of Windows macro as `near`).

After:

- **`deal`** in `ground_tools.h`: random tones are handed out to stones so that
  neighbours balance each other. The set of tones is the same, only who got
  which changes. Suits anyone with slabs, bricks, planks, leaves;
- the clouds and spilled stains on the pavement are paler.

Blotchiness, % (seeds 1 / 2 / 3):

| | before | after |
| --- | --- | --- |
| setts | 2.1 / 2.2 / 1.8 | 1.8 / 2.0 / 2.2 |
| pavement | 1.2 / 1.3 / 1.4 | 1.1 / 1.2 / 1.3 |
| split setts | 2.7 / 2.2 / 2.3 | 2.0 / 2.1 / 2.4 |
| hexagons | 1.3 / 1.4 / 1.4 | 1.6 / 1.4 / 1.3 |
| leaves | 3.2 / 3.4 / 3.4 | 3.2 / 3.8 / 3.4 |

Honestly: by this number `deal` gave almost nothing, for stone an 8×8 cell measures
individual slabs, not groups. It was kept because on a 4×4 sheet groups are no
longer visible: by eye one pinkish slab is recognisable in the setts, its colour is muted.

## Round 5: tex-view's checks and gloss

`forge textures ground --check` from tex-view found what the eye let through. Three
weak spots: the lawn and crushed stone are nothing but drops (the relief does not hold in the normal
map, from afar they shine); leaves and chips gather in little heaps; the manhole cover
is not metal.

After:

- **lawn, crushed stone**: softer relief, occlusion carries the depth; roughness is higher,
  they no longer shine from afar. After the new precise normals from tex-core the relief
  was weakened once more;
- **leaves** are laid out evenly (`spaced` in `ground_tools.h`), large ones
  closer to brown, fewer yellow ones;
- **pavement**: every joint has an equal share of small chips, the bitumen strip is narrower and paler,
  the chewing gum is spread evenly;
- **cover**: a metal map. At first it had many half-tones, and the bare iron was
  darker than it gets; now a place is either bare or rusty, the border is ragged.
  Against the sun and at night under a street lamp it shines like cast iron;
- **earth** was 20 % darker than the one in the game. Restored: .468 .415 .344 →
  .504 .454 .387, the previous one had .507 .463 .394;
- **patched asphalt**: the fresh mix is baked as a half-size piece and laid
  twice, 3.1–3.9 → about 1.5 s.

Visibility of repeat by the `repeat` check (less is better: up to 1.15 good, from 1.85
bad), seed 1:

| | before all the work | now |
| --- | --- | --- |
| setts | 3.61 | 1.10 |
| pavement | 3.35 | 1.79 |
| asphalt | 1.99 | 0.26 |
| earth | 2.89 | 0.71 |
| lawn | 1.69 | 0.63 |
| `setts` | new | 1.01 |
| `hexpavers` | new | 0.79 |
| `gravel` | new | 0.33 |
| `leaves` | new | 1.42 |
| `asphalt_patched` | new | 2.75 |

What remained red and yellow, and why:

- **`asphalt_patched`, FAIL**. There is one trench per tile, and it is what you see. A material for
  a strip along the street, not to pave an area with;
- **pavement, borderline** (seeds 1 / 2 / 3: 1.8 / 1.7 / 2.0). The check compares
  pieces on a grid of 128, but there are three slabs, and they do not fall on the grid: the joint at the tile edge
  always looks lonely. The same pavement with four slabs gives 1.2 / 1.0 / 1.4.
  The 1.2 m slab size and the 3.6 m tile size must not be changed, on a 4×4 sheet no repeat is visible;
- **leaves, warning** (1.4 / 1.4 / 1.5): a large plane leaf is recognisable;
- **cover, warning**: the cast pattern has steep faces.

Before-and-after sheet: `docs/forge/proof/tex_ground.png`.

### Requests

- **tex-view**: in the search for lonely spots, take a grid that is also a multiple of three (for example,
  192), otherwise three-slab tiles get penalised unfairly. And a "laid as a strip" mark
  next to `isPanel` for `asphalt_patched`.
- **Whoever will hook it into the game**: lay `asphalt_patched` as a strip along the street
  (the trench runs along the u axis), `manhole` is one cover per 0.8 m square, not a tile.
