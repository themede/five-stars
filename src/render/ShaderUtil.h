// =============================================================================
//  ShaderUtil.h - shader programs, shared by Renderer, PostFX, IBL, SSAO, DevUI.
//
//  Shaders are HLSL, compiled to SPIR-V by the SDK's dxc.
//  CMake compiles every entry point listed in shaders/spirv.txt into
//  <build>/shaders/spv/<file>.<entry>.spv, and that is what is loaded. When the
//  .hlsl (or anything it includes) is newer than its .spv, or the .spv is
//  missing, the source is compiled at run time through dxcompiler.dll from the
//  Vulkan SDK - so an edit still shows up on F5 without rebuilding.
// =============================================================================
#pragma once
#include <string>
#include <cstdint>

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

// One stage alone, found the same way: for the compute passes, whose pipelines
// are not Programs. `profile` is what dxc calls the target, e.g. L"cs_6_5".
bool loadShaderStage(const std::wstring& path, const char* entry, const wchar_t* profile,
                     std::vector<uint32_t>& out, std::string& error);

// Where the precompiled SPIR-V is: <exe>/shaders/spv if it exists, else the
// build's own folder (PM_SPIRV_DIR).
const std::wstring& spirvDir();

} // namespace pm

