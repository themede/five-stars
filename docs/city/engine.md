# Renderer: what a city module can use

For a module that draws with a shader of its own. The API is `src/render/Renderer.h` and
`src/gpu/Gfx.h`; `src/world/FacadesRender.cpp` is a complete example.

## 1. A program

```cpp
ShaderProgramDesc d;
d.file = L"facade.hlsl";           // in shaders\
d.layout = kLayout;                // gpu::VertexElement[]; stream 1 = per instance
d.layoutCount = 10;
d.psShadow = "PSShadow";           // only if the shadow is cut out by alpha
int prog = gfx.registerProgram(d); // -1 = error, the text is in gfx.lastError()
```

* Default entry points: `VSMain/PSMain`, `VSPrepass/PSPrepass`, `VSShadow`. A null vertex shader
  means the module is not in that pass.
* Every entry point also needs a line in `shaders/spirv.txt`, or a release build will not find it.
* F5 recompiles registered programs; they belong to the renderer and are not released.

## 2. A draw

The same function is called in every pass: cascades, lamp shadows, prepass, scene.

```cpp
if (!gfx.bindProgram(prog)) return;            // not in this pass
gpu::Device* dev = gfx.device();
dev->setTexture(10, tex->srv());
dev->setCB(11, constants);
dev->setVertexBuffer(vb, stride);
dev->setIndexBuffer(ib);
dev->setInstanceData(list, bytes, stride);     // this frame's; setInstanceBuffer for a static one
dev->drawIndexedInstanced(indices, copies, firstIndex, baseVertex, firstInstance);
gfx.endProgram();
```

* Registers a module may use: textures `t10..t19`, samplers `s4`, `s5`, constant buffers `b9`, `b11`.
  Both stages share one table. A constant buffer holds at most 8192 bytes; there are no structured
  buffers, so a longer table is a texture read with `Load`.
* Samplers belong to the device. Everything else is freed with `release()`.

## 3. The shader

`shaders/passes.hlsli` says what each pass expects; `pbr.hlsli` has the lighting.

* The scene returns linear radiance with alpha 1.
* The prepass returns `packPrepass(N, roughness, metallic, worldPos)`.
* The prepass must place vertices EXACTLY as the scene does: mark the position `precise`, or use
  one vertex shader for both.
* A cut-out may write `SV_Coverage`; the scene must then write the same mask as the prepass.

## 4. Pass and culling

```cpp
gfx.pass()                     // Shadow / SpotShadow / PointShadow / Prepass / Scene
gfx.visible(center, radius)    // against the frustum of the current pass
gfx.visibleBox(mn, mx)
gfx.passTexel()                // size of a shadow map texel in metres, 0 outside the sun's shadows
gfx.shadowCascade()
```

The level of detail in the prepass and in the scene must match.

## 5. Conventions

Metres, left-handed, row vectors. Front side: `cross(e1, e2)` points OUTWARD.

## 6. Textures

`src/render/BlockCompress.h` turns painted sets into BC5 and BC7 and keeps the result on disk
(`readCache`, `writeCache`). `createTextureMips` uploads ready mips, layer by layer.

## 7. Timings

`person.exe -gpulog` writes `gpu_timings.txt` into the working folder: GPU and CPU milliseconds by
pass. From code: `gfx.profiler()`.
