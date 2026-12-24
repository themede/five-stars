# Renderer: what the city modules can use

A short reference for neighbouring sessions. Everything below is already in `src/render/` and `shaders/`
and will not change names, only be extended.

## 1. Instancing: many copies of one model in one call

```cpp
std::vector<InstanceData> list;
list.push_back(InstanceData::from(world, tint, user));   // world is an ordinary Mat4
GpuInstances trees = gfx.createInstances(list);          // once, for static ones

gfx.setMaterial(m);
gfx.setSurface(&bark);
gfx.drawStaticInstanced(trunkMesh, trees, shadowPass);   // in every pass
```

* The material, surface and program are the same ones `drawStatic` would take.
* Copies outside the current pass (camera, cascade, face of a lamp's cube) are culled
  inside, the module does not need to know about passes.
* If the copies move: `drawStaticInstanced(mesh, data, count, shadowPass)` -
  data for one frame, through a ring buffer.
* `tint` multiplies the vertex colour, `user` (w) is available to your own program.
* Split into groups by place (block, side of a street): a group entirely inside the frame
  is drawn from an immutable buffer, one entirely outside is not drawn at all.

## 2. Foliage and grilles without a program of your own

New fields of `Material`, all off by default:

| field | what it does |
| --- | --- |
| `alphaCut` | cutout by the alpha of the colour map, in ALL passes (scene, prepass, shadows) |
| `twoSided` | both sides, the normal turned towards the viewer |
| `translucency` | light passing through (a leaf against the sun), 0..1 |
| `sway` | metres of swaying per metre of height from the wind, for instances only |

Alpha is taken from the A channel of the surface's colour map (`*_Color.png` in RGBA).

## 3. A module's own program

```cpp
ShaderProgramDesc d;
d.file = L"foliage.hlsl";      // the module's file in shaders\
d.instanced = true;            // vertex SimpleVertex + InstanceData in slot 1
d.twoSided = true;
d.psShadow = "PSShadow";       // only if the shadow is cut out by alpha
int prog = gfx.registerProgram(d);     // -1 = error, the text is in gfx.lastError()

gfx.setProgram(prog);
gfx.drawStaticInstanced(mesh, inst, shadowPass);
gfx.setProgram(-1);
```

* The default entry points: `VSMain/PSMain`, `VSPrepass/PSPrepass`, `VSShadow`.
  `nullptr` instead of a name = it is not drawn in that pass.
* F5 recompiles other people's programs too.
* The shader includes `passes.hlsli` (and `pbr.hlsli` for the scene). There you have ready-made
  `PMVertex`, `PMInstance`, `instancePoint`, `swayPoint`, `packPrepass`,
  `packReflect`, `velocityOf`.
* In the prepass the vertices must be displaced EXACTLY as in the scene: the scene
  compares depth with what the prepass wrote.
* The scene returns `float4(colour, packReflect(roughness, metallic))`. Alpha 1 =
  "no screen-space reflections".
* If you need your own `Draw`: `if (gfx.bindProgram(prog)) { ... gfx.context()->Draw...; }`.
* Module registers: `t20..t31`, `s5..s7`, `b9`, `b13`. The rest is taken by the engine.

## 4. Pass and culling

```cpp
gfx.pass()                     // Shadow / SpotShadow / PointShadow / Prepass / Scene
gfx.passActive()               // false = the pass is skipped this frame, do not walk the lists
gfx.visible(center, radius)    // sphere inside the pass? small stuff below a shadow texel - no
gfx.visibleBox(mn, mx)
gfx.passTexel()                // size of a shadow map texel in metres, 0 outside shadows
gfx.inDepthPrepass()           // LOD in the prepass and the scene must match
```

`drawStatic` and `drawSkinned` now cull by themselves by the model's sphere
(`GpuMesh::boundsCenter/boundsRadius`, computed in `createSimpleMesh`).

The far shadow cascades (the 3rd and 4th) are updated every other frame and once in four frames.

## 5. Faces

Front side: `cross(e1, e2)` points OUTWARD. `MeshBuilder::buildBox` was
inside out (all the city's boxes were drawn from within) - fixed. The same defect was in
`CarBody.cpp`, see Hook.

## 6. Pass timings

`person.exe -gpulog` writes `gpu_timings.txt` into the working folder: GPU ms, CPU ms,
calls, triangles and culled items by pass. From code: `gfx.profiler()`.

## Hook

1. `src/game/CarBody.cpp`, `emitTri`: the hand-modelled car bodies are turned inside out
   (the inside of the far wall is visible). The fix, three lines:

```cpp
// emitTri
const bool flip = dot(g, outward) < 0.0f;
const Vec3 n = normalize(flip ? g * -1.0f : g);
// recomputing normals after deformation, was normalize(g * -1.0f)
const Vec3 nn = normalize(g);
```
