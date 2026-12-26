# A hundred textures (stream `textures-100`)

The user, 2026-12-26: take one texture at a time and bring it to the level of the park path; at least a
hundred rounds. This page is the list and the journal.

## A round

1. Look: the tile on its own (`forge textures <name> --maps game`) and the place in the street.
2. Say in one line what is wrong with it.
3. Paint it again, or paint the kind that is missing.
4. Bake into **this worktree's own copy**. `assets/materials/<name>` is a link to a shared folder: replace
   the link with a folder first, never bake through it.
5. `forge textures <name> --check` with no FAIL, then a before / after picture of the same place.
6. A line in the journal below.

What counts is the picture from a man's height, then from across the street. A tile that is only better
under a magnifying glass is not a round.

Rules that hold for every tile: `docs/forge/TEXTURES.md`; clean material only, dirt is a layer of its own
(`docs/city/surfaces.md`); the mean colour of a tinted tile stays, or every tint in the city shifts.

Card memory: a packed 2048 px tile is 17 MB, 34 with relief, a 1024 px one a quarter of that. The whole
list may add 700 MB at most.

## The order

By how much of the city wears it. Square metres counted by `tests/ny_surfaces.cpp`: brick walls 4.1 million,
face brick 2.1, stone 2.0 and as much again in the parts made by hand, grass 1.6, sand 1.3, metal 1.1 and
1400 things, brownstone 0.9, pavement 0.8, roofs 2.8.

### 1-20: what is everywhere, painted again

| # | tile | where | what is wrong or missing |
|---|---|---|---|
| 1 | `brick` | most houses | one red for four million square metres |
| 2 | `limestone` | towers, landmarks, ground floors | flat blocks, no tooling, no veins |
| 3 | `asphalt` | every road | even grey, no lanes worn by wheels |
| 4 | `sidewalk` | every pavement | holes like worms from close by |
| 5 | `facebrick` | flats, offices | check after the textures session |
| 6 | `bark` | every street tree | smooth, like plastic |
| 7 | `foliage` | every crown | flat pieces of card |
| 8 | `iron` | lamps, fences, stairs, bins | no paint layers, no chips |
| 9 | `window` | flats | the same pane everywhere |
| 10 | `storefront` | every shop | the same |
| 11 | `brownstone` | row houses | check after the textures session |
| 12 | `roofing` | every flat roof | check after the textures session |
| 13 | `plaster` | side walls, rooms | one crack that comes back |
| 14 | `oak` | benches, doors, furniture | one wood for everything |
| 15 | `door` | every entrance | one door |
| 16 | `awning` | shops | no folds, no fading |
| 17 | `castconcrete` | bridges, garages, yards | no board marks |
| 18 | `brickpaint` | side walls | paint without edges |
| 19 | `glazedtile` | subway | no crazing, no chipped corners |
| 20 | `lawn` | every lawn but the park | flat |

### 21-45: walls, the kinds that are missing

| # | tile | where |
|---|---|---|
| 21 | brick, dark brown with burnt headers | tenements before 1900 |
| 22 | brick, orange, wide pale joint | tenements |
| 23 | brick, buff | flats of the twenties |
| 24 | brick, white glazed | flats of the sixties, light wells |
| 25 | brick, black, ironspot | new flats |
| 26 | brick, old, repointed in patches | side walls |
| 27 | brick, bricked-up windows and scars of a torn-down house | party walls |
| 28 | terracotta, ornamental | cornices, twenties |
| 29 | granite, polished red | shop bases |
| 30 | granite, flamed grey | bases, steps |
| 31 | granite, rock-faced | foundations, park walls |
| 32 | marble, white veined | lobbies, banks |
| 33 | travertine | plazas, lobbies |
| 34 | bluestone sills and lintels | row houses |
| 35 | cast iron front, painted | lofts |
| 36 | concrete, board marked | sixties |
| 37 | concrete panels, exposed stones | towers |
| 38 | curtain wall spandrels | glass towers |
| 39 | anodized aluminium | glass towers |
| 40 | stucco, rough cast | second borough |
| 41 | clapboard, painted | frame houses |
| 42 | shingles, asbestos grey | frame houses |
| 43 | vinyl siding | frame houses |
| 44 | concrete block | yards, garages |
| 45 | corrugated steel | works, hangars |

### 46-65: ground, the kinds that are missing

| # | tile | where |
|---|---|---|
| 46 | asphalt, old, stones showing | side streets |
| 47 | asphalt, crazed | bus stops, crossings |
| 48 | asphalt, patched trench | every second street |
| 49 | asphalt, new and black | a few blocks |
| 50 | concrete roadway with joints | bus lanes, bridges |
| 51 | setts | old streets by the river |
| 52 | sidewalk, old with stones showing | tenements |
| 53 | sidewalk, new and pale | towers |
| 54 | sidewalk, dark with mica | midtown |
| 55 | bluestone flags | row houses |
| 56 | granite kerb | everywhere |
| 57 | hexagonal pavers | park side |
| 58 | plaza pavers | plazas |
| 59 | brick paving, herringbone | squares |
| 60 | road paint, worn | every crossing |
| 61 | cellar hatch, diamond plate | shops |
| 62 | manhole and valve covers | roads |
| 63 | grates over the subway | pavements |
| 64 | gravel and roof ballast | roofs, yards |
| 65 | beach sand, damp and dry | shore |

### 66-85: metal, wood, cloth, openings

| # | tile | where |
|---|---|---|
| 66 | painted steel, chipped to rust | fire escapes |
| 67 | galvanized steel | ducts, bins, poles |
| 68 | stainless, brushed | kitchens, carts |
| 69 | bronze, handled | landmark doors |
| 70 | copper, green | roofs, domes |
| 71 | lead and zinc sheets | cornices, roofs |
| 72 | roller gate | shops at night |
| 73 | chain link | yards, courts |
| 74 | water tank staves | roofs |
| 75 | scaffold boards and plywood | building sites |
| 76 | painted wood, layers of paint | shop fronts, doors |
| 77 | dark varnished wood | bars, lobbies |
| 78 | boardwalk planks | shore |
| 79 | piles and pier timber | quays |
| 80 | canvas, striped | awnings, umbrellas |
| 81 | tarpaulin, netting | building sites |
| 82 | windows with blinds and curtains | flats |
| 83 | office windows with lights | towers |
| 84 | shop doors with stickers | shops |
| 85 | posters and torn paper | hoardings |

### 86-100: rooms and what grows

| # | tile | where |
|---|---|---|
| 86 | terrazzo | halls |
| 87 | parquet | flats |
| 88 | small hexagonal floor tiles | bathrooms, old shops |
| 89 | checked linoleum | diners |
| 90 | carpet | hotels, cinema |
| 91 | acoustic ceiling | offices |
| 92 | pressed tin ceiling | old shops |
| 93 | wallpaper | flats |
| 94 | painted wall, scuffed | stairs |
| 95 | subway wall, tiles and band | stations |
| 96 | platform edge, tactile | stations |
| 97 | plane tree bark | avenues |
| 98 | ivy on walls | row houses |
| 99 | fallen leaves along the kerb | every autumn street |
| 100 | bare earth of tree pits | every street tree |

## Journal

Recipes: `forge/lib/materials/{bricks,stones,walks,timber,metals}.h`. A tile of these brings its own colour; the
tint given with it is a grey as bright as the tile (`NyWalls.h`, `NyWalks.h`). Bake with
`forge textures bricks stones walks timber metals --export`, one family at a time.

| round | tile | before | after | repeat, FAIL over 1.85 |
|---|---|---|---|---|
| 1 | bark of street trees | a grey tube | plates and furrows, branches | - |
| 2 | leaves of street trees | cards | single leaves, falling in autumn | - |
| 3 | `brickburnt` | one red | dark, burnt headers, tight black joint | 1.22 |
| 4 | `brickorange` | one red | orange, wide pale joint | ok |
| 5 | `brickwhite` | - | white glaze with crazing and chips | ok |
| 6 | `brickiron` | - | black ironspot | ok |
| 7 | `brickroman` | - | long thin buff brick | ok |
| 8 | `flamedgranite` | limestone in grey | flamed granite: bases, steps, plinths | 1.43 |
| 9 | `redgranite` | - | polished red: feet of towers, shop bases | ok |
| 10 | `rockface` | limestone | split granite: quay, foundations | 1.55 |
| 11 | `marble` | limestone in white | white, slanting veins | 1.73 |
| 12 | `travertine` | - | bands and holes | 1.81 |
| 13 | `terracotta` | limestone | glazed blocks of the twenties | 1.22 |
| 14 | `boardmarked` | smooth concrete | the boards of the form | ok |
| 15 | `pebbled` | - | panels of exposed stones | ok |
| 16 | road (`roadWear`) | curls of noise, like marble | seams along lanes, jagged cracks, tar, cut trenches, worn tracks | - |
| 17 | `walkold` | one concrete | worn to its gravel | ok |
| 18 | `walkdark` | - | black mix with a glitter | ok |
| 19 | `bluestone` | - | split flags of odd widths | 1.81 |
| 20 | `clapboard` | oak board | lapped boards under old paint | ok |
| 21 | `shingles` | oak board | asbestos cement, wavy edge | 1.23 |
| 22 | `vinyl` | oak board | pressed panels | ok |
| 23 | `planks` | oak board | boardwalk and pier, silver from salt | ok |
| 24 | `staves` | oak board | roof tanks, with their hoops | 1.28 |
| 25 | `ironwork` | grey iron | black coats, chips to rust | ok |
| 26 | `patina` | grey iron in green | folded copper sheets | 1.25 |
| 27 | `bronze` | grey iron in yellow | brushed, rubbed bright | ok |
| 28 | `spangled` | grey iron | zinc crystals: ducts, fans, tanks | ok |
| 29 | `zincsheet` | grey iron | soldered squares | 1.35 |
| 30 | `treadplate` | - | hatch of a cellar, two leaves before a shop | ok |

### Traps

- On a wall of the game v grows upwards: a tile hangs upside down. Whatever has a top is painted with `v = 1 - v`.
- A new kind goes at the end of `NySkin`, its tile at the same place in `kinds` in main.cpp, its name in
  `tests/ny_surfaces.cpp`, its stand-in in `nyBase`. That test fails when a kind covers less than 3000 m2.
- Every kind in a chunk is a draw call: a block keeps to three kinds of wall.
- Packed tiles are kept as `packed*.cache` beside their pictures; the first start after a bake encodes them again
  and takes a minute or two on a busy machine.
