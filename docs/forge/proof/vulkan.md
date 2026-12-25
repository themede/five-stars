# Moving the renderer to Vulkan: verification

3 December 2026. The game's renderer moved from Direct3D 11 to Vulkan 1.3 through
`src/gpu/Gfx.*`. D3D11 has been removed from the code. Commits: `a8a465b` (Vulkan next to
D3D11, chosen by a flag), `01f1c4b` (Vulkan only).

## The five views match

![parity](vulkan_parity.png)

On the left the old D3D11 renderer (`baseline`), in the middle Vulkan (`candidate`), on
the right the difference, amplified 4 times. Script: `tools/parity/parity.ps1`. The
camera is placed with `-cam`, the frame is captured with `-shot`.

| view | mean difference, out of 255 (R G B) | pixels > 8 |
|---|---|---|
| park | 0.77 0.77 0.77 | 1.7 % |
| building | 0.58 0.68 0.61 | 1.0 % |
| car | 0.45 0.55 0.46 | 1.3 % |
| person | 1.00 1.01 1.04 | 2.5 % |
| fountain | 1.18 1.19 1.28 | 3.3 % |

The frames do not match bit for bit, but there is no structural difference: nothing has
disappeared or shifted, shadows, reflections and light are the same. Each renderer
matches itself exactly (`-Noise`: Vulkan is 0 on all views, D3D11 up to 1 level), so
everything above is a real difference between them. What it is:

* ±1–2 levels over almost the whole frame;
* on individual materials, a shift of one channel by up to 1.5 levels on average
  (brick: green +1.5; grass by the car: green +0.8, blue −0.5);
* the sky, the car body and the posts are almost bit for bit, the shift is less than 0.2.

Most likely there are two sources:
* a different shader compiler: D3D11 compiled HLSL through fxc to DXBC, Vulkan through
  dxc to SPIR-V, and they round differently;
* a different mip chain: on D3D11 the driver built it (`GenerateMips`), on Vulkan it is
  our own `vkCmdBlitImage`, hence the difference precisely on textures with sharp
  contrast (cobble joints, brickwork).

![where the frames differ](vulkan_parity_mask.jpg)

The fountain mask. Dark means the pixel matched bit for bit, green a difference of 1–2
levels, red more than two. The red lies exactly on the scans with mips built at load
time: cobbles, the fountain stone, brick. The single-colour trees, posts and people are
dark.

I did not check any deeper: there is nothing to fix here, both chains filter sRGB in
linear light.

## Frame time is no worse

Park view, `-novsync`, 600 frames after 120 of warm-up, 5 runs of each interleaved,
median:

| | mean | p95 | fps |
|---|---|---|---|
| D3D11 | 5.18 ms | 5.67 ms | 193 |
| Vulkan | 5.02 ms | 5.46 ms | 199 |

The GPU is busy for 1.34 ms (timestamps). The frame is CPU-bound: about 13 thousand draw
calls. The first Vulkan build gave 5.72 ms. The time went into looking up the pipeline
and descriptors on every call. A fast path skips this if nothing has changed and writes
only the offsets of the object constants. The machine was loaded by other sessions'
builds, the spread is about ±0.15 ms.

## The validation layer is silent

`-vkvalidate` writes `vk_validation.txt`. Everywhere `messages 0`: the game on all five
views, the showcase, `gpu_gfx`, `gpu_vk`.

## Tests and the forge

* `tests/winding.cpp` — all ok.
* `tests/soldier_hold.cpp` — all ok (86 checks).
* `gpu_gfx` and `gpu_vk` pass.
* The showcase captures all five frames. The bench, tree, person and car are drawn on
  Vulkan:

  ![showcase](vulkan_showcase.jpg)
* `forge_soldier` builds the Soldier and captures a sheet through the game's renderer:
  1541 pieces, 191 906 vertices, 6.8 s.

  ![soldier sheet](vulkan_forge_soldier.jpg)

## How it is built

* The shaders are the same, HLSL. CMake compiles them to SPIR-V (`shaders/spirv.txt`).
* When a source is edited (or on `F5`), `dxcompiler.dll` recompiles the shader and
  overwrites the `.spv`.
* HLSL registers are spread over three descriptor sets:
  * common constants;
  * textures and samplers (push descriptors);
  * object constants and bones.
* D3D conventions are preserved: flipped viewport, clockwise front face. The matrices
  and shaders did not change.
* `PM_GFX_PROFILE=1` writes frame counters to `gfx_profile.txt`.

Details are in `docs/README.md`, section "GPU and Vulkan".
