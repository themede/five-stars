// =============================================================================
//  ShaderUtil.h - runtime HLSL compilation, shared by Renderer and PostFX.
//  Shaders are compiled from source at startup and on F5, so a .hlsl edit shows
//  up without rebuilding the executable.
// =============================================================================
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d11.h>
#include <string>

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
// shaders running instead of dropping to a black screen. A null `psEntry` is a
// depth-only program.
bool compileGpuProgram(ID3D11Device* dev, const std::wstring& path,
                       const char* vsEntry, const char* psEntry,
                       const D3D11_INPUT_ELEMENT_DESC* layout, UINT layoutCount,
                       GpuProgram& out, std::string& error);

} // namespace pm
