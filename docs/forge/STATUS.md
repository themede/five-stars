# The Forge: progress of the work

What has been done under `PLAN.md`, stage by stage, with measurements on this machine
(RTX 5070, Core Ultra 7 265KF, 64 GB, Windows 11, MSVC 18 + Ninja).
A stage counts as handed in only when its "Done when" is proven by a number, a shot or a
test.

---

## Stage 0. Order in the project — DONE 3 December 2026

### What was done

**Git.** Repository in `C:\projects\person`, branch `main`:

| Commit | What is inside |
| --- | --- |
| `92c27e1` | the sources of 30 November before the Soldier and before the city sessions (snapshot `person_snapshots/2026-11-30_before_city` + tests, build scripts and assets of that time) |
| `8fe057b` | the Soldier: the edits from `soldier_edit_scripts` (eng1–eng3, doc) applied to the snapshot exactly — the result matched the tree's files byte for byte; plus `Soldier.*`, `WeaponHold.*`, `tests/soldier_hold.cpp`, `tools/soldier`, `assets/character/soldier`, this plan |
| the next one | inside-out meshes (below) |

Branch `wip/city-sessions` (`1d8325e`): everything the eight stopped sessions wrote, in
one commit: 85 new files and 35 changed (`src/world/*`, `src/render/*`,
`src/vehicle/*`, `CarBodyModel.*`, `Traffic.*`, shaders, `tools/city_*`,
`tools/people`, `docs/city`, two new tests). They are not in `main`.
Their `build_*` folders were deleted after the commit.

Return to any version: `git checkout <commit>` (list: `git log --oneline --all`).

**What did not get into history and why** (it lies on disk, nothing is lost):

- `assets/city/` — 237 MB of the city sessions' textures. Over the 200 MB threshold, so
  excluded locally (`.git/info/exclude`) until the user decides.
- 19 folders of ambientCG scans (`assets/asphalt031` … `assets/wood048`, 205 MB) and
  `assets/_dl` — downloaded CC0 scans, `tools/fetch_assets.ps1` puts them there again;
  in `.gitignore`.
- Of the assets in `main`: the Soldier 81 MB, skin 15 MB, eye, Kenney cars, CesiumMan —
  about 105 MB in all.

**Build of `main`.** `build.bat` from an empty `build\` folder: 114 steps, 17 s,
0 errors, 0 warnings. `tests/soldier_hold.cpp`: all checks ok.
The game starts with the Soldier (`-shot 3`: a frame in 14 s, exit 0).

**Inside-out meshes.** The cause is confirmed by measurement: the triangle winding in the
engine was mixed. A new test `tests/winding.cpp` cuts each mesh into pieces and measures
where each piece faces by winding and by normals:

| Generator | Before | After |
| --- | --- | --- |
| `buildBox` (buildings, crates, benches, trees, fountain) | 4 side faces out of 6 inward (8 of 12 triangles) | 0 |
| `CarBody`, all 7 cars: car body, panels, glass, headlights, chrome, wheels, steering wheel | 100% of triangles inward (1664 of 1664 for the car body) | 0 |
| person: torso and shirt | 1496 triangles inward, and the normals inward too (the shirt was also sunk 16 mm into the torso) | 0 |
| animals: tube caps (paws, muzzle, tail) | 66–70 triangles per animal inward (holes) | 0; another 26–41 on tube bends are flipped by the loader |

Fixed at the sources (`buildBox`, `CarBody::emitTri` and the recalculation of dent
normals, `addSculptedTorso`, `addShirtShell`, the caps in `AnimalMesh`), and one rule was
introduced for the whole engine (`src/render/MeshOrient.h`): the front side of a
triangle is the one its vertex normals face. `Renderer::
createSkinMesh/createSimpleMesh` and `DeformMesh::create` turn every triangle by it at
load time, so a new generator is responsible only for the normals. Double-sided parts
(strands, ear) were already two layers with flipped normals; the test confirmed this. The
rasteriser was not touched.

A new flag `-cam ex,ey,ez,tx,ty,tz[,fov]` puts the camera at a point: that is how the
identical before and after frames were taken.

Proof: `docs/forge/proof/stage0_winding.png` (before on the left, after on the right):
the park from the camera behind the back, the corner of a building, `-car`, a passer-by
up close (`-nosoldier`), the fountain. The buildings, car, crates, benches, fountain
stones and tree crowns are now whole; the black hole in the passer-by's chest is gone.

### What remains and was noticed along the way

- After the fix the brick looks a saturated orange: before, it was hidden by the back
  side with normals away from the camera. This is a question of material colour, not of
  geometry, and is solved by the material library (stage 7).
- The shirt of the lofted body now stands 16–28 mm above the torso, as intended in its
  code; on a crowd this shows as bulkier clothing.
- A question for the user: should `assets/city` (237 MB) go into the `wip/city-sessions`
  branch and the ambientCG scans (205 MB) into history.

---

## Stage 1. Common core — DONE 3 December 2026

### What was done

**The `forge/core` core** (2258 lines): pieces and primitives (`shape`), noise (`noise`),
materials (`paint`), fonts (`text`), BVH occlusion (`ao`), atlas packing and baking
(`atlas`), PNG and the sheet of shots (`image`), the `PMSK` mesh file with three LOD
(`mesh`), distance fields and meshing a field from `tools/city_cars` (`field`, after
reading and tests), unwrap of any mesh by axis projection (`charts`), a thing's game data
(`thing`), one viewer through the game's renderer (`view`), the standard recipe run
(`run`). Build: `forge\build.bat`.

**A thing, not a picture.** Besides the shape, a recipe fills `data`: mass, sound,
collision (box, capsule, sphere, convex) with a surface material, edges, sockets, action
points. With `-export` a text `.thing` is written next to the `.mesh`; `checkThing`
catches errors in the data. A recipe without its own frames gets eight, framed to the
bounds; the last one draws the data as lines.

**The Soldier moved to the core** (`forge/recipes/person/soldier.cpp`) and matches what
is in the game:

| What | Result |
| --- | --- |
| `soldier.mesh` (3 LOD of body and rifle) | byte for byte, 22 328 056 bytes |
| 10 maps (body 4096, rifle 2048) | 0 differing pixels in each |
| rifle maps after `forge/cli/pack.js` | files byte for byte with `assets/character/soldier/rifle` |
| full `-hi -export` run | 7.5 s (old generator 9.8 s) |
| viewing, 10 frames and a sheet | 9.8 s |

**`tools/soldier` removed.** It was 1455 lines (`core.h` 428, `body.h` 559, `paint.h`
187, `main.cpp` 251, build and packing). Now: the Soldier recipe is 567 lines and its
parts `forge/lib/parts/gear.*` 49 lines, so the Soldier has 2.4 times less code of its
own, and the rest is the common core on which the bench is built too.
`pack.js` moved to `forge/cli` and became shared.

**An example of the common path is the park bench**
(`forge/recipes/street/park_bench.cpp`, 120 lines): hardwood slats, cast iron end frames
from one distance field (smooth profile curves, the armrest scroll, a ring under it),
galvanised bolt heads. New library materials: `wood` (growth rings along the log axis,
fibres, pores, shrinkage cracks, grey weathering), `castIron` (casting skin, the enamel's
"orange peel", chips down to the iron, rusty drips), `galvanized`.

| Bench measurement | Number |
| --- | --- |
| end frame profile (2D field 740×912 on all cores) | 0.03 s |
| end frame: meshing the field and simplification | 0.23 s, 29,282 triangles, closed, genus 4 |
| assembling all pieces | 0.33 s, 162 pieces |
| baking the 2048 atlas | 0.31 s |
| `-hi -export` in full | 1.5 s |
| LOD | 96,832 / 32,344 / 22,511 triangles |
| mass from volumes | 79 kg (wood 690 kg/m³, cast iron 7150 kg/m³) |
| data | 4 collision boxes, 3 `seat` sockets, 3 `sit` actions |

**Tests** (`forge\build.bat tests`, `build\forge\forge_test_core.exe`): 53 checks on
every part of the core, all pass in 0.47 s. Among them: noise and seamlessness, the
winding of all primitives and of pieces from a field is the same, box area, occlusion
where a cube meets the floor, packing without overlaps, PNG is read by the engine's
decoder without loss, the mesh file reads back byte for byte, a sphere from a field is
closed (Euler 2, area and volume within 1%), simplification holds the surface to 0.01 mm,
cutout and bending of an edge, islands, six maps on a sphere (scraps at the junctions of
three axes are glued to a neighbour), LOD keeps the pieces, the `.thing` file there and
back, the data check, the frames cover the bounds.

**Loop time.** Building the forge from an empty folder 5.8 s, rebuilding one recipe
1.8 s; a bench edit → a sheet of eight frames ≈ 7 s (it was 30–45 s for the Soldier).
The goal of stage 2 is no more than 4 s.

Shots: `docs/forge/proof/stage1_park_bench.png` (eight frames, the last with the data),
`docs/forge/proof/stage1_soldier.png` (the Soldier from the core).

### What changed in the plan

- The example city is now a New York analogue (the user's decision on the evening of
  3 December, replacing the morning's Miami): the plan section, the stage 7 library list
  and the stage 10 acceptance scene have been rewritten.
- The user said that the main graphics API is Vulkan. The move was made on 3 December:
  the game's renderer, the showcase and the forge shots go through `src/gpu/Gfx.*`, D3D11
  has been removed from the code. Numbers and shots are in `docs/forge/proof/vulkan.md`.

---

## Stage 2. Fast loop — DONE 3 December 2026

### What was done

**The `forge` program** (`forge/cli/forge.cpp`, `build\forge\forge.exe`) is one command
for everything: `look`, `watch`, `diff`, `vary`, `check`, `new`. It compiles the recipe
itself (the Visual Studio environment is read once and stored in `build\forge\vcenv.txt`)
and runs it as a separate process with `-draft`; the recipe writes a draft
(`forge/core/draft.*`: meshes in all poses and LOD, maps, data, numbers, checks, knobs),
while the window and renderer live in `forge.exe` and only read drafts. So a compile
error, a crash or a hang of a recipe does not bring down the window: the last successful
build stays in it, with the error in red on top.

**`watch`** makes two passes on every save of a recipe or the core: a quick draft
(`-quick`: occlusion with 16 rays instead of 96, maps at half size, no LOD) and right
after it a full one with all checks. A new save stops the run in progress.

| Edit → sheet (measured by script: file saved → new `sheet.png`) | Quick | Full |
| --- | --- | --- |
| bench, 6 edits of the ring radius | **1.66 s** (1.62–1.66): build 0.66 (cl 0.53 + link 0.12), run 0.57, frames 0.35 | 3.36 s (3.26–3.41) |
| Soldier, 4 edits of the thread colour | **3.65 s** (3.60–3.75): build 1.44 (cl 1.32 + link 0.12), run 1.50, frames 0.66 | 8.70 s (8.58–8.79) |
| before the quick pass, one full pass | bench 2.39 s, Soldier 6.49 s | |
| stage 1 | bench ≈ 7 s | |

The stage condition — no longer than 4 s — is met on both recipes; the Soldier has
0.25 s to spare, which the GPU baking of stage 3 will use up.

| Failure in `watch` (a probe recipe, window captured with `--grab`) | What is seen |
| --- | --- |
| compile error | after 0.31 s: `zz_probe.cpp(122): error C2065: undefined_thing: необъявленный идентификатор` |
| recipe crash | after 0.99 s: `zz_probe crashed: access violation (0xC0000005)` |
| endless loop, then a save | the run is stopped after 0.04–0.07 s, a sheet after 1.6 s |
| a save during the full pass (Soldier) | the full one stopped after 0.09 s, a quick sheet after 3.7 s |
Compiler messages arrive in the console code page (866); they are now converted to UTF-8,
and Russian text is readable in the window.

**Sheet of shots.** Five frames by the bounds (or the recipe's own frames), against the
light, night, 15 m with the LOD that the game shows from there (`far15_lod1`), the data
frame; then a wireframe over the near frame, the unwrap with texel density in colour
(green is as intended, yellow 1.5×, red 2×, blue too little, violet excess, magenta
overlap) and a grid of the six maps (empty texels are dimmed so that the pieces are
visible). Under the pictures are the numbers and each check in its own colour. Two runs
of one recipe give frames identical to the pixel (`diff`: 0.00% of pixels changed in all
nine frames).

**The checks of section 4** (`forge/core/check.*`), each with a line with the level
ok / warn / FAIL / n/a, numbers and one place in metres:

- mesh: inside-out parts, winding that changes between neighbours, degenerate triangles,
  holes, edges with 3+ triangles;
- unwrap: overlap (exact fill rule, a shared edge is given to one side), blurred and
  squashed areas, excess density, padding;
- colour: albedo darker than coal and lighter than snow, metal dark or "half";
- skinning: sum of weights, bones that do not exist;
- seams: a colour jump across a seam beyond the texture's own grain;
- LOD: the silhouette of each level against level zero from the distance at which it
  switches in, in pixels of a 1080p screen;
- budget: n/a while budgets are not set (they stay parameters until the answer about
  "5-10");
- thing data; tile is n/a until stage 6.

**Recipe knobs** (`forge/core/param.*`): `param("length", 1.86f, 1.2f, 2.4f)` instead of
a number; `look --set length=2.4`, `vary length=1.2..2.4 x5`. A value outside the limits
is clamped, a typo in the key is a `knobs` warning. The bench has four knobs: length,
number of seat slats, weathering, chips. At a length of 2.4 m it is 85.4 kg and 4 places
instead of 3.

| Command | Measurement |
| --- | --- |
| `look park_bench` | 2.6 s without compiling, 3.2 s with it |
| `look soldier` | 6.1 s without compiling, 7.3 s with it |
| `diff park_bench` (length 2.4 → 1.86) | 9–49% of pixels changed per frame, "before / after" numbers |
| `vary park_bench seat_slats=3..7 x5` | 5.35 s, five variants with one camera, all checks ok |
| `check` | bench ok (6 ok, 3 n/a, 1.3 s); Soldier FAIL (below, 4.1 s) |

**What the checks found and what was fixed:**

| Where | Finding | Fix |
| --- | --- | --- |
| bench | 288 degenerate triangles at the poles of solids of revolution (bolts) | `addLathe` does not build triangles into a point of radius 0 |
| bench | cast iron darker than coal over 19.9% of the area, galvanising dark | colour of the enamel and the zinc; colour is now 0% |
| core (test) | a sharp box (`addBox` with r = 0) has 1568 zero triangles out of 3656 | rounding rows are not placed when r = 0: 2088 triangles, not one zero |
| Soldier | mesh FAIL: winding changes on 332 edges, 160 degenerate, 29 holes; rifle unwrap FAIL: blurred 5.02%, overlap 0.065%; body: blurred 3.74%, squashed 5.1%; colour: darker than coal 24.1%, rifle metal dark on 99.9% and "half" on 55.2% | left to stage 3: for now the Soldier must match the game's files |

The bench now passes everything: mesh, unwrap, colour, seams (1.2% of length), LOD (0.0%
of silhouette), data (79.1 kg, 4 collision shapes, 3 sockets, 3 actions).

**The Soldier has not changed.** After all the edits of the stage
`forge_soldier -hi -export`: `soldier.mesh` is byte for byte with
`assets/character/soldier` (22 328 056 bytes), 0 differing pixels in all 10 maps.

**Tests** (`build\forge\forge_test_core.exe`): 83 checks (there were 53), all pass in
0.55 s. New: knobs (clamping, rounding, first declaration, typo), mesh check (six faces
weld into one closed part, a flipped face and an inside-out box are FAIL, two knocked-out
triangles are a hole, a removed face is not a hole), unwrap (no overlaps, a folded piece
is FAIL), colour, seams (one colour is ok, a colour from its own unwrap is warn), LOD (a
0.2 mm shift passes, the loss of a 40×20 cm bar is FAIL), budget, the draft file there
and back and a refusal on a truncated file, the composition of the sheet.

**`forge/AGENT.md`** — how an agent makes a thing: the command cycle, what lies where,
how to read the sheet, a table of checks with typical causes, how to write a recipe.

Shots: `docs/forge/proof/stage2_park_bench.png`, `stage2_soldier.png` (sheets),
`stage2_watch_errors.png` (the window on a compile error and on a crash),
`stage2_diff.png`, `stage2_vary.png`.

### What remains and was noticed along the way

- The Soldier's quick sheet is 3.65 s against a threshold of 4 s: compiling its recipe
  is 1.3 s, occlusion and baking are the rest; stage 3 moves baking to the GPU.
- On a recipe crash the name of the exception is visible but not the place; address and
  line come later.
- `vary` runs without LOD for speed; the LOD check is in `look`.
- The findings on the Soldier (above) are work for stage 3, together with its materials.
- Budgets are not set: an answer is needed on what "5-10" means.

---

## Between stages 2 and 3: the showcase at the Soldier's level — 4 December 2026

The user asked, before going further with the plan, to bring up to the Soldier's level
what looked like a "skeleton" in the showcase: the car, the person, the tree. Stage 3
(GPU baking) is postponed until after this showing.

### What was done

Everything was made with forge recipes, the same way as the Soldier: model, unwrap,
painted maps, three LOD. On first launch the showcase itself exports each recipe into
`build_showcase\<name>\` (the `exportForge` function). Exporting with `-hi` (4096 maps)
takes 5–11 s.

| Thing | Recipe | Pieces | Triangles, LOD 0 / 1 / 2 | Texels per metre (4096) | Export |
| --- | --- | --- | --- | --- | --- |
| taxi | `forge/recipes/vehicle/sedan.cpp` | 4265 | 192 269 / 139 906 / 119 153 (car body + wheels) | body 530, wheel 1206 | 9.8 s |
| townsman | `forge/recipes/person/civilian.cpp` | 259 | 139 517 / 46 964 / 14 967 | 1706 | 5.0 s |
| plane tree | `forge/recipes/nature/plane_tree.cpp` | 13 511 | 586 226 / 312 656 / 190 788 (bark 97 016 + leaves 489 210) | bark 402, leaves 938 | 11.2 s |

**Taxi.** The shape is taken from the car generator of the city sessions
(`wip/city-sessions`, their own code). It was moved to `forge/lib/car/` into the `cc`
namespace; before it was wired in, the code was read and checked with sheets. Fixed
during the move:
- a hole under the boot: the interior surface came out past the stern, now it is trimmed
  to it;
- the generator made number plates but did not place them: now the front one stands on
  the bumper, the rear one in its recess;
- the lettering on the roof sign and on the front plate was mirrored.

The recipe paints the car itself: a taxi with chequers and its own fleet number 7K42,
dirt from the wheels, dust on top; there are no third-party brands. One wheel is painted,
the other three are copies of it (see the core below).

**Townsman.** The Soldier's body and lofts were moved out into `forge/lib/parts/body.h`.
`soldier.cpp` now takes them from there, and the numbers of its sheet matched to the
digit: 1541 pieces, 326 000 / 103 458 / 26 988 triangles, 618 and 1218 texels per metre.

The head is the city sessions' people generator (`tools/people`), moved to
`forge/lib/people/` without vertex weights. The hairline is stopped at the jaw, and the
stubble got a knob.

He wears: a hoodie with a cracked EASTPORT print and ribbed bands, jeans with wear and
double seams, white trainers with perforation and MERIDIAN embossing, knitted gloves.
Recipe knobs: `face` (faces 0..11) and the hoodie colour. Fine patterns (twill, knit) are
made with directional noise rather than a periodic function: a pitch of less than three
texels gave moiré. The pitch of the ribbing is no less than 3.2 mm.

**Plane tree** — a street tree grown from a seed rather than sculpted.
- The trunk and four orders of branches grow up, outward and down towards the end. The
  crown envelope stops the growth, so the head is round.
- The bark on the trunk and thick branches is the plane tree's mottled plates: peeling
  grey-brown and under it cream, olive, ochre, with ragged edges. On thin branches the
  bark is smooth, with lenticels. At the roots there is a flare and soil.
- A leaf is a real mesh, both sides in one piece, because the renderer has no alpha
  test. Five lobes, a petiole, veins on top, a light underside.
- Six prototypes of a sprig (a twig and five leaves) are painted once and multiplied to
  2127 places: 10,635 leaves.
- The leaves are turned up and outward from the crown centre, as in a real crown. While
  they faced strictly up, only the dark underside was visible from the side.
- LOD 1 and 2 of a leaf keep only the lobe tips and notches, without the petiole; the
  unwrap is the same.

Knobs: `seed`, `height`, `twigs`.

**Forge core.**
- `instancePieces`: copies of pieces through a transform; a copy has the same atlas
  rectangle and the same paint. The packer, baking, coverage and the unwrap check skip
  copies.
- `addTriMesh` cuts sparse charts (a frame, a ring, an L shape) in half until a chart
  occupies 45% of its rectangle.
- The Soldier has not changed (numbers above); `forge_test_core` — 83 checks, 0 errors.

**Showcase** (`tests/showcase.cpp`): the plane tree, the townsman and the taxi stand
there by default; the old variants remain in the lists.
- `Soldier::load` takes a `ForgeLook`: mesh name, number of parts, map folders. The
  default values are the Soldier, as before.
- The plane tree picks LOD by distance; shadow maps always take LOD 2.

The `showcase.exe -shot 3` shots were reviewed:
- `docs/forge/proof/looks_overview.png`
- `looks_tree.png`
- `looks_person.png`
- `looks_car.png`

Run log:
```
tree: forge plane tree, 9.7 m: bark 97016 tris, leaves 489210 tris
person: forge civilian, 139517 triangles
car: forge taxi, 192269 triangles
```

### What remains and was noticed along the way

- The plane tree is heavy: 586 thousand triangles up close, 191 thousand in shadows. For
  the showcase this will do, for a city it will not. The budget awaits the answer about
  "5-10".
- The shadow side of the crown is dark: the renderer has no leaf translucency, the light
  underside only imitates it. Sprig copies share the prototype's occlusion, so the leaves
  have no occlusion by depth of the crown.
- The mesh check complains about open edges. For the tree this is intended: branch ends
  go into the parent, a leaf is a thin plate. For the taxi the open edges came from the
  geometry of the city generator.
- Taxi: the headlamp spotlights are at about (±0.62, 0.67, 2.12). At night the lamps do
  not glow by themselves, because the glass is painted into the common map. Wheel style 9
  is inside out; style 0 is used.
- Townsman: the hair looks a little like a helmet and shines; in mid-step the sleeve
  shoulder bulges.
- The game was not rebuilt: `Soldier.h` changed only by a default parameter. Its `.cpp`
  is compiled into the showcase with `/W4 /WX`.
- The exports lie in `build_showcase\`, they are not in git: taxi 209 MB, townsman
  154 MB, plane tree 259 MB.
