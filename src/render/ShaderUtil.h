// =============================================================================
//  ShaderUtil.h - shader programs, shared by Renderer, PostFX, IBL, SSAO, DevUI.
//
//  Vulkan (PM_VULKAN): shaders are HLSL, compiled to SPIR-V by the SDK's dxc.
//  CMake compiles every entry point listed in shaders/spirv.txt into
//  <build>/shaders/spv/<file>.<entry>.spv, and that is what is loaded. When the
//  .hlsl (or anything it includes) is newer than its .spv, or the .spv is
//  missing, the source is compiled at run time through dxcompiler.dll from the
//  Vulkan SDK - so an edit still shows up on F5 without rebuilding.
//
//  Direct3D 11 (the old backend, until it is deleted): D3DCompileFromFile.
// =============================================================================
#pragma once
#include <string>
#include <cstdint>

#if PM_VULKAN
#include "../gpu/Gfx.h"

namespace pm {

struct GpuProgram {
    gpu::Program* prog = nullptr;
    void release();
};

// Builds one program from `path` (the .hlsl in the shader folder). `layout`
// names the vertex inputs by semantic and may be null for passes that make
// their vertices from SV_VertexID. On failure `error` holds the compiler output
// and `out` is left untouched - a failed F5 keeps the old shaders running.
bool compileGpuProgram(gpu::Device* dev, const std::wstring& path,
                       const char* vsEntry, const char* psEntry,
                       const gpu::VertexElement* layout, uint32_t layoutCount,
                       GpuProgram& out, std::string& error);

// Where the precompiled SPIR-V is: <exe>/shaders/spv if it exists, else the
// build's own folder (PM_SPIRV_DIR).
const std::wstring& spirvDir();

} // namespace pm

#else
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d11.h>

namespace pm {

// A compiled vertex + pixel shader pair with its input layout.
struct GpuProgram {
    ID3D11VertexShader* vs = nullptr;
    ID3D11PixelShader*  ps = nullptr;
    ID3D11InputLayout*  il = nullptr;
    void release();
};

// Compiles one file into a program. `layout` may be null for passes that build
// their vertices from SV_VertexID. On failure `error` holds the compiler output
// and `out` is left untouched - that is what lets a failed F5 keep the old
// shaders running instead of dropping to a black screen.
bool compileGpuProgram(ID3D11Device* dev, const std::wstring& path,
                       const char* vsEntry, const char* psEntry,
                       const D3D11_INPUT_ELEMENT_DESC* layout, UINT layoutCount,
                       GpuProgram& out, std::string& error);

} // namespace pm
#endif
