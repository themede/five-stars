# Making a part of New York

The district is a layout (`NewYork.h`) plus parts: files that each add one kind of
thing and know nothing about the renderer, the physics or `main.cpp`. This page is
the whole contract. Read `src/world/NyDetail.h`, `src/world/NewYork.h` and
`tests/ny_sample.cpp` with it.

## The rules

1. A part is `src/world/Ny<Name>.h/.cpp` (several files when it is large; keep a
   file under about 1500 lines) with one entry,
   `void buildNy<Name>(const NewYork& city, const RoadNet& net, NyDetail& out);`,
   and, when something moves, `std::unique_ptr<NyMover> make...()`. Everything else
   in it is in an anonymous namespace. It is deterministic: own `uint32_t` seed.
2. Its test is `tests/ny_<name>.cpp`. Nothing else is edited. Someone else wires it.
3. Namespace `pm`, C++17, `/W4 /WX`, ASCII source, comments that say why, in the
   style of the files beside it. `near` and `far` are Windows macros.
4. **Real things, real sizes, in metres.** New York's own architecture and street
   furniture, invented names and signs. No real brand, no real company or
   institution name, nothing from any game set in New York.
5. **Code that makes something visible or does something.** No filler, no pasted
   variants of one function, no long tables of coordinates where a rule would do.

## Space

x east, z north, y up. Left handed: `cross(up, dir)` is the right hand side of
`dir`. Ground is y = 0, the pavement is the same height as the road.

* Avenues run north at x = -600, -330, -60, 200, 430, 630 (`ny::kAvenueX`), two
  lanes each way. Kerbs 7.2 m either side of the centre, building line 12 m.
* Streets run east at `ny::streetZ(k)`, 80 m apart, k = 0..24, from z = -960 to 960;
  k = 15 (z = 240) is not a street but the crosstown expressway. Building line at
  `ny::streetHalf(k)` from the centre: 8.5 m, or 11 m for a `wideStreet(k)`. Kerb at
  4.6 m, or 7.0 m.
* `NyBlock`: `x0..x1, z0..z1` building lines, `px0..px1, pz0..pz1` kerbs. A facade
  box's front is at the building line. Never put anything on a roadway (between
  kerbs) unless it hangs at 5.5 m or more, and leave 2 m of pavement clear to walk.
* Sites for named buildings: `city.site(NySite::...)`, an empty paved block of about
  236 x 63 m, building line to building line.
* River Drive, elevated, at x = 705 along z; the crosstown on z = 240, 7 m up, then
  the bridge east of x = 765 (the shore). `city.decks().ceiling(x, z, 0)` is the
  underside of whatever deck is over a point, 1e9 when none; `decks().below(...)`
  the surface. Ramps come down to street level: ask, do not assume.
* The park: `ny::kParkX0..X1, kParkZ0..Z1`. Water surface about y = -0.35 (see
  `Water.h`), river from x = 765 to about 1400 and beyond.
* The player starts at (-69.5, 0, -148) facing +z.

## Geometry

* Use `nymesh::`. `facing`, `tri`, `box`, `block`, `rod`, `drum`, `ball`, `lathe`,
  `prism` cannot come out inside out; `quad` can. Sheets seen from both sides need
  two faces. Do not overlap coplanar faces: they flicker. Lift by 0.01 m at the
  least, more for things seen from afar (0.03 m up close is invisible, z-fighting
  is not).
* Tint is linear, over the skin's own texture: brick (.42,.17,.12), limestone
  (.62,.57,.48), painted iron (.05,.07,.06), dark roof (.115,.115,.12), white paint
  (.7,.7,.7). Nothing above 0.85.
* Glass: `CityRender::bakeFacade` makes real window panes with lit rooms, but needs
  the whole engine to link. A part that has glass of its own uses `NySkin::Metal`,
  tint about (.05,.07,.09), slightly set back from its frame.
* `glow`: anything that shines at night, coloured by its light. Off in the day, except in a `NyRoom` or below the pavement.
* Lettering is geometry too: build letters from strokes when a sign must read.

## What it may cost

The whole district is about 2.6 M triangles in the far set and is drawn at 3 ms a
frame. Every part and patch is a draw call per skin it uses.

* Collect small things with `NyPatches(80, range)`; range 60 (hydrant size) to 160
  (kiosk size), 300 (rooftop plant). Buildings and bridges: range 0, one part each,
  the fine relief of a large building (over 20,000 triangles) in patches of its own
  with range 250.
* Round things: 6 to 10 sides when thinner than a hand, 12 to 20 when a person could
  stand on it, up to 48 for a dome.
* Totals: a landmark up to 150,000 triangles; a district-wide part up to 600,000 in
  all its patches and no more than about 60,000 inside its range at any one place.
* `solid()`: axis aligned boxes only. Give one to anything a body or a car should
  not pass through, none to anything lower than 0.25 m or thinner than 0.06 m, and
  as few as do the job: the pool holds 1400 boxes within 95 m of the player and the
  buildings use about half. Stairs: one box per step, rise at most 0.2 m.
* `lamps`: a light source each; the engine picks the nearest few. Only real lamps.

## Proof

    bash build_ny/part.sh ny_<name> src/world/Ny<Name>.cpp

builds the test with the layout and runs it (about 20 s). It must print
`0 failed`. Check at least: `nyCheck(d).all() == 0`; triangle and solid budgets;
nothing solid on a roadway and nothing hanging lower than 5.5 m over one; nothing
inside a deck or through a building that is not the part's own; the same twice
running. For something that moves: it never jumps, and it keeps to its track.

Then look. `nyPicture` writes 1280 x 720 BMPs; `bash build_ny/png.sh a.bmp` makes a
PNG to open. Look from where a player stands (eye 1.7 m), from across the street and
from above, find what is wrong or bare, fix it, look again. The picture has no
buildings of the district in it, only the part.

## Rooms, floors and places

Everything below works in the game; a part only fills the vectors of `NyDetail`.

* **Floors.** The top of every solid is something to stand on: a person steps up
  0.45 m at most and falls off an edge. So a floor is a solid box, a stair is a box
  per step (rise 0.15 to 0.19 m), an upper storey is a box with a hole left for the
  stair. A body is 0.35 m in radius and needs 1.85 m of head room; doors at least
  1.1 m wide and 2.2 m high, passages 1.4 m.
* **A building one can enter** is walls as several thin solids (0.15 to 0.4 m) with
  a gap at the door, a ceiling solid, and inside faces to match. No door leaves that
  need opening: hold them open, or leave them out.
* **`rooms`**: the inside of each enclosed space, for its sound, its light and the
  rain. Sky light does not know about roofs, so set `ambient` (0.35 a bright hall
  with windows, 0.2 a shop, 0.12 a cellar) and give it `lamps` of its own. The
  engine lights with the sixteen nearest, so few and strong: one per 6 to 10 m,
  power 60 to 200, range 9 to 16. Their glass is `glow`.
* **`places`**: where F does something: `NyUse` in `NyDetail.h`. Put the spot on a
  floor, clear of solids.
* **Under the ground.** `cuts` takes away the pavement (never a roadway, a lawn or
  the strip along the crosstown); `vaults` says over which rectangle there are rooms
  below. Down there only solids are floors. Leave at least 0.6 m between a ceiling
  and the street, and a wall or a railing round every hole but at the stair.
* **Shops.** `city.shopLots()` are ground floors left open under real houses: a
  rectangle, the side of the street, and the height of the house above (4.4 m). The
  part that fills them builds the front, both side walls, the back and the ceiling.
* `tests/ny_walk.h` walks a body through solids step by step: use it to prove that
  every room can be entered and left. `build_ny/ny_find.exe x z r` lists what is at
  a place; `build_ny/ny_find.exe` alone lists the shop lots.
