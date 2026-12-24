# The Forge: plan for an asset editor

A tool for making materials, models and textures for any of our games. It has two users:
Claude, through commands and recipes, and you, through a window with sliders. The engine
is our own, on Vulkan (it was D3D11 until 3 December), with no Unreal and no third-party
code.

Written 1 December 2026. This is a plan; no code has been written from it yet.

---

## 1. Why: what slows us down now

Measurements on this machine (RTX 5070, Core Ultra 7 265KF, 64 GB), Soldier 4096:

| Step of one edit | Now | Target |
| --- | --- | --- |
| Compiling the generator | 7.1 s | 0 for a material, up to 1.5 s for a shape |
| Occlusion (AO) | 2.3 s | up to 0.3 s on the GPU |
| Baking the maps | 5–11 s | up to 0.5 s, draft up to 0.1 s |
| Writing PNG | 1–2.6 s | 0 in a draft |
| Shots, 10 angles | 11–19 s | up to 1 s, one combined sheet |
| **The whole loop** | **30–45 s** | **2–3 s** |

| Amount of work | Now | Target |
| --- | --- | --- |
| Code per hero or area | 640–1730 lines | 50–150 lines per thing |
| Code per new material | 10–20 lines of C++ and a rebuild | 10–20 lines of text |
| Pictures per check | 5–10 | 1 |
| Mesh errors | seen by eye, after shooting | a check catches them before shooting |

The "Target" column is a guideline for accepting stages, not a promise.

The main loss is not even the seconds but the repetition. On 30 November eight sessions
wrote eight generators in one evening, almost 9700 lines. Noise is there in 7 of 8, PNG
writing in 6, atlas packing in 5, occlusion, lofts, solids of revolution and a viewer in 4.

## 2. What has been decided

1. **One common tool**, not a generator per area. It lives in `forge/`, does not depend
   on the game, and writes into the `assets/` of any project.
2. **A material is text that turns into a shader** and is computed on the GPU. A layer
   body is written in ordinary HLSL expressions, so there is no need to invent a
   language of our own.
3. **A shape is a short C++ recipe** that is reloaded on the fly. The full power of the
   language, zero work on an interpreter. The heavy library is built in advance with
   optimisation; a recipe compiles separately and quickly.
4. **Parameters are declared once** (`param("wear", 0.3, 0, 1)`). The sliders in the
   window, the command-line keys and the variants all come from them by themselves.
5. **Viewing goes through the game's renderer.** What you see in the forge is what will
   be in the game.
6. **The source is the recipe, not the PNG.** The maps can always be rebaked at any
   size. Manual edits (brush, decals) are stored as a separate layer and are not lost.
7. **The main graphics API is Vulkan; we are leaving DirectX** (the user's decision of
   3 December). Reasons: the low level gives full control over how each thing is drawn
   and baked, and Vulkan works on Linux and macOS (through MoltenVK), not only on
   Windows. The shaders stay in HLSL and are compiled to SPIR-V with `dxc -spirv` from
   the Vulkan SDK, so the 3.8 thousand lines of the current shaders move over almost as
   they are. GPU baking and texture compression (stages 3–4) are written on Vulkan
   compute from the start. The forge viewer draws through the game's renderer, so it
   moves to Vulkan together with the game. The window and input go behind our own
   platform layer (Win32 now, Linux and macOS later).

## 3. How it is built

```
material recipe (.fmat) ──► HLSL generator ──► layers on GPU ─┐
                                                              ├─► baking ──► maps ──► BC compression ─► .fpk
shape recipe (.cpp) ──► mesh ──► unwrap ──► LOD ──────────────┘        │
                                   │                                   ▼
                                   └──► checks ──► report      sheet of shots, window, game (live)
```

### Folders

```
forge/core/        maths, noise, mesh, unwrap, LOD, baking, files
forge/gpu/         baking shaders and the material function library
forge/editor/      window: viewport, layers, sliders, library
forge/cli/         commands for Claude and scripts
forge/lib/materials/*.fmat     material library
forge/lib/parts/*.cpp          part library
forge/recipes/<game>/*.cpp     recipes for the things of a particular game
forge/AGENT.md     instructions for Claude: commands, functions, rules, examples
```

### Material recipe

```
material painted_metal
param color = #7a1f1f
param wear  = 0.35  [0..1]   "Edge chips"
param rust  = 0.20  [0..1]   "Rust"
param dust  = 0.30  [0..1]   "Dust"

layer steel  { color #8c8f94  metal 1  rough 0.35  height brushed(0.4mm)*0.02mm }
layer paint  { color color*(1+0.06*fbm(8mm))  rough 0.45+0.1*fbm(30mm)
               mask 1 - chips(edge, wear, 12mm)   height 0.08mm*mask }
layer rust   { color #6b3a1e  rough 0.9
               mask rust*runs_below(chips, 40mm)  height 0.2mm*fbm(3mm) }
layer dust   { color #9a8a6e  rough 0.95  mask dust*(0.6*up + 0.4*cavity)*fbm(60mm) }
```

Everything is in millimetres and metres, so a material is the same on a bolt and on a
wall. Inputs available to every layer: `pos`, `normal`, `up`, `edge` (curvature),
`cavity` (occlusion), `thickness`, `height_above_ground`, `part_id`, `uv_mm`.

Functions supplied: noise and fractal, cells, fibres, cloth (plain weave, twill, ripstop,
knit), camouflage, brick and tile, planks, paint flaking, chips, scratches, drips,
stains, cracks, stitching, perforation, text, decals.

### Shape recipe

```cpp
ASSET(park_bench) {
    float len   = param("length", 1.8f, 1.2f, 3.0f);
    int   slats = param("slats", 7, 4, 10);
    mat("oiled_oak");
    repeat(slats, [&](int i) { box(len, 90_mm, 35_mm).round(4_mm).at(seat(i)); });
    mat("cast_iron");
    mirrorX([&] { part("bench_leg_ornate").at(len*0.5f, 0, 0); });
    collide_box(len, 0.85_m, 0.6_m);
}
```

Primitives: box, profile extrusion, solid of revolution, sweep along a curve, loft,
surface mesh, distance field with smooth union, subdivision surface, growth (trees),
cloth folds. Operations: mirror, repeat, along a curve, wrap around a surface, cut,
dent, cutting into panels, assembly from parts by sockets.

### Which way to paint

| What | Method | Why |
| --- | --- | --- |
| Hero, weapon, player's car | own unwrap, 2–4K | looked at point blank |
| Furniture, posts, small stuff | shared atlas per set | hundreds of things, one texture |
| Buildings, roads, ground | tile + masks + decals | otherwise there is not enough memory for any city |
| Crowd | shared atlas + colour by number | different people from one set |

All four paths are needed. Right now only the first exists.

### Open world: the main requirement

The user's words of 3 December: the world is open, people walk, get into cars and so on.
So the forge makes not pictures but things for a world that is walked without loading
screens. It follows that:

- **Cells and streaming.** The world is cut into cells; a cell's things are loaded in
  the background with no loading screen. The `.fpk` package is designed for this: mips
  and LOD are loaded separately, coarse ones first.
- **Distant copies of blocks.** Besides the LOD of each thing, a common simplified view
  of a whole block is needed for the far distance; the forge builds it itself.
- **Per-cell budgets**: triangles, draw calls, video memory. The `forge check` check
  counts them.
- **A thing carries game data**, not only a mesh: collision, mass, material for the
  sound of footsteps and hits, sockets (door hinge, seat, steering wheel, wheel hub,
  grip), action points (sit on a bench, open a door, get into a car).
- **Cars**: opening doors on hinges, a visible interior, seats and steering wheel as
  sockets, so that a person can sit down, hold the wheel and get out without a cut.
- **People**: tens and hundreds on screen. A shared atlas, LOD for skeletal meshes down
  to a flat copy, variety by number.
- **Weather and time of day**: wet and dry variants and the night lighting of windows
  and headlights are built into the material rather than painted on later.

The user named the number "5–10". What exactly (network players? kilometres of world?
something else) has to be asked before budgets are set.

### City: a New York analogue (the target for content)

The user's decision of 3 December (in the evening, replacing the morning's Miami): the
game's example city is a New York analogue, designed like the real one. This is the goal
for the content stage, when the assets are made. The current Greenwich Village is already
New York, and that is where we try things out; we do not rewrite its code for the forge,
we fill it with the forge's things.

- Real streets, layout and architecture are allowed. Real brands, logos and shop signs
  are not; we replace them with our own.
- Nothing from games set in New York or its analogue: no design, no maps, no characters,
  no names.
- Data about real places (OpenStreetMap under ODbL, building outlines and heights from
  the city's open data) is a download with licence terms. Ask the user before it.

## 4. How I will use it

Commands (each prints one page of results and writes one sheet of pictures):

```
forge new    park_bench --from bench          a blank from a template
forge look   park_bench                       draft 1024, sheet of shots, checks
forge look   park_bench --set wear=0.8        the same recipe with another parameter
forge vary   painted_metal rust=0..1 x6       a row of variants on one sheet
forge diff   park_bench                       before / after / difference
forge bake   park_bench --size 2048           final bake, LOD, compression, package for the game
forge check  --all                            check the whole library
forge watch                                   watches files, the game updates itself
```

**The sheet of shots** is one PNG: front, side, back, three quarters, close-up, against
the light, night, 15 metres, all maps, mesh, unwrap stretch, a table of numbers. Always
the same angles and light, otherwise edits cannot be compared.

**Checks** for what today is caught by eye or not caught at all:

- triangles inverted or degenerate, holes in the mesh;
- unwrap overlapping or stretched, pieces too close;
- uneven texel density;
- weights do not add up, a bone is missing from the skeleton;
- colour outside physical limits (too black, too white), half metal;
- the tile repeats noticeably;
- a seam is visible where pieces join;
- the triangle, texture or memory budget is exceeded;
- the LOD differs in silhouette by more than the threshold.

## 5. How you will use it

The editor window, with a Russian interface:

- **Library:** materials, parts, things. Pictures, search, tags, favourites.
- **Viewport:** the game's renderer, rotation, light and time of day, rain, background,
  comparison of two versions with a wipe.
- **Layers:** turn on, turn off, reorder, opacity, mask.
- **Properties:** sliders and colours from the recipe, random variant, save as.
- **Brush:** paint a mask on top of the model (dirt, wear, blood, paint).
- **Decals and text:** number, logo, patch, graffiti. Placed with the mouse.
- **Camouflage and patterns:** your own palettes, loading a picture as a pattern.
- **Photo to material:** load a shot of a wall, get a seamless tile with relief.
- **Undo and redo** without limits, version history.
- **To the game:** one button, the running game picks it up at once.

## 6. Stages

Each stage is useful by itself: you can stop after any of them. The estimate in working
sessions is approximate.

### Stage 0. Order in the project (0.5 session)
- Set up git, first commit before the edits of the 30 November sessions, second with the
  Soldier.
- Put what the sessions left unfinished into a separate branch; `main` builds again.
- Fix the inside-out meshes (crates, buildings, cars): the cause is known.
- **Done when:** a clean build with one command, the game starts, the buildings are not
  inside out, and you can return to any version with one command.

### Stage 1. Common core (1–2 sessions)
- Assemble `forge/core` from the best of what has already been written (table in
  section 7).
- One viewer, one shot, one mesh format. Tests for every part.
- Move the Soldier onto the core: maps and mesh match the current ones.
- **Done when:** the Soldier builds from the core and `tools/soldier` has shrunk several
  times over.

### Stage 2. Fast loop (1–2 sessions). The biggest win for me
- Reloading shape recipes on the fly, without a restart and with the error shown.
- The `look`, `diff`, `vary` commands, the sheet of shots, the checks from section 4.
- `forge/AGENT.md`.
- **Done when:** a shape edit is visible on the sheet within 4 seconds.

### Stage 3. Materials on the GPU (2–3 sessions)
- Parsing `.fmat`, generating HLSL, a function library with a test for each.
- Baking: positions, normals, curvature, occlusion, thickness, layers, seams.
- The first 20 materials, including all of the Soldier's.
- **Done when:** 4096 with all maps takes under a second and the Soldier is no worse than
  now.

### Stage 4. Package and engine (2 sessions)
- BC1/BC5/BC7 compression on the GPU, mips, the `.fpk` format, streaming.
- One model loader for the whole game instead of a separate one in each module.
- Update in a running game.
- **Done when:** the Soldier takes four times less video memory and the game starts no
  slower than it did before the Soldier.

### Stage 5. Editor window (3 sessions)
- Grow a full interface out of `DevUI`: text input, lists, trees, colour picking,
  drag and drop, undo.
- Library, viewport, layers, sliders, variants, the "to the game" button.
- **Done when:** without me, you change the Soldier's camouflage, wear and patch and see
  it in the game.

### Stage 6. Tiles, masks, decals (2 sessions)
- Layered materials right in the game: up to four tiles by masks with a height-based
  transition.
- Decals on geometry, a shared atlas, a trim atlas (cornices, frames, kerbs).
- Fighting repetition.
- **Done when:** one building and a piece of street done this way hold the Soldier's
  level and fit into 60 frames.

### Stage 7. Library (2–3 sessions, then it keeps growing)
- 60 materials: metal, paint, wood, stone, concrete, brick, cloth, leather, plastic,
  rubber, glass, soil, foliage.
- 100 parts: fasteners, hinges, buckles, handles, wheels, windows, doors, lamps, gratings.
- Right away, what the New York analogue city needs, so that it is ready to be filled:
  - materials: brownstone and its peeling, red and yellow brick with soot and
    efflorescence, limestone, terracotta, cast iron under many layers of paint, granite
    kerbs, concrete pavement slabs with tar joints and patches, asphalt with patches and
    markings, cobbles, glass blocks of pavement vault lights, the riveted steel of
    bridges and elevated lines, roofing felt and bitumen on roofs, the wood of water
    tanks;
  - buildings: brownstones with a "stoop" porch and wrought railings, tenements with
    fire escapes, cast-iron facades, cornices and window pediments, ground-floor
    shopfronts with awnings, water tanks on roofs, Art Deco towers with setbacks;
  - street: fire hydrants and standpipes, steaming manholes, street lamps, traffic
    lights on span wires and mast arms, news stands, food carts, scaffolding and
    sidewalk sheds, subway entrances with railings, elevated line piers, tree pit
    grates, litter bins, park benches, gratings and fences;
  - plants: plane tree, honey locust, ginkgo, ivy on facades, park lawns and hedges.
- **Done when:** a bench, a litter bin and a lamp are each built in under 80 lines.

### Stage 8. Brush, decals, photo to material (2 sessions)
- Painting masks on the model; the layer of manual edits survives rebaking.
- A seamless tile and relief from a photograph.

### Stage 9. Import (1–2 sessions)
- glTF with a skeleton (already there), material scans, transfer onto our unwrap.
- Simplifying third-party meshes for LOD.
- Motion recordings, preparation for a separate animation plan.

### Stage 9b. Things for an open world (2 sessions)
- Game data in the package: collision, mass, sound, sockets, action points.
  Physics is in the format of `docs/physics/PLAN.md`, section 5 (`phys_car`,
  `phys_ragdoll`, `phys_break`, `phys_materials`, statics with edges): `.fphys` goes into
  `.fpk` as a section, unchanged. Car sockets (seat, steering wheel, door hinges, hubs)
  are not duplicated: we take the nodes from `phys_car`. The engine writes the references
  for tests into `assets/phys/`. The export checks the format rules and refuses to write
  a file that breaks them: in `phys_car` the masses of the two nodes of one beam differ
  by no more than 20 times, and beam yield is given as a force in newtons; `phys_ragdoll`
  has 16 parts (table 5.2). The numbers and tables themselves are only in the physics
  plan and are not copied here.
- Cells, background streaming, the distant view of a block, per-cell budgets.
- **Done when:** a person walks two blocks, sits on a bench, gets into a car and drives
  away, without a frame stall for loading.

### Stage 10. Acceptance (1 session)
Two small scenes made with one and the same tool:
1. two blocks of an open world, a New York street: brownstones with stoops, a corner
   shop, a tenement with a fire escape, trees in grates, a hydrant, a road, a car, a
   bench, people; a person walks through them, sits on the bench, then gets into the car
   and drives away;
2. a football goal: turf, net, ball, a player's kit with a number.

If both are made with the forge without changes to its code, it is universal.

**Order by payoff:** 0 → 1 → 2 → 3 → 4, then 5 and 6 in parallel, then the rest.
Stages 2 and 3 give the main gain in my speed; the window for you is stage 5.

## 7. What we take from what is already written

| From | What we take |
| --- | --- |
| `tools/soldier` | primitives, atlas packing, occlusion, LOD with the same unwrap, cloth and metal materials |
| `tools/city_cars` | distance fields, meshing a field, simplification, cutting into panels |
| `tools/city_props` | transform tree, relief, part repetition, font |
| `tools/city_roads`, `tools/city_facades` | seamless noise, height-based occlusion, text by distance field, cracks |
| `tools/city_trees` | branch growth, leaves, distant copies |
| `tools/people` | clothes and body parts (to be checked, a draft) |
| `src/render` (engine session branch) | instancing, alpha cutout, modules' own programs, GPU timing |

The sessions' code has not been checked: the street runtime, for one, was never even
compiled. We take it piece by piece, with a test for each, not wholesale.

## 8. What the forge will not solve

- **Living faces and hair.** A high-quality head blank and a separate plan are needed.
- **People's movement.** For football this is the main thing. Motion recordings and an
  animation system are needed; the forge will only accept them.
- **Taste.** The tool speeds up edits, but a person decides what is beautiful. That is
  why you need the "before / after" wipe and quick variants.
- **Volume.** A big city is hundreds of things. The forge makes each one cheaper, but not
  free.

## 9. Risks

| Risk | What we do |
| --- | --- |
| Sprawl: an editor for the editor's sake | a stage is handed in only with the number from "Done when" |
| A long computation on the GPU crashes the driver | split into tiles, a time limit per call |
| A material shader compiles slowly | cache by content, a draft without the expensive layers |
| Everything starts to look the same | variants by number, own palettes, a manual layer |
| Parallel sessions get in each other's way again | git, one thing is one recipe file, one session edits the core |

## 10. What is needed from you

1. A decision on git: set it up in this folder.
2. After stages 3 and 5: half an hour to look and say what you do not like.
3. Later: where to get motion recordings (buy, capture, free sets).
