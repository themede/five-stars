#if !PM_VULKAN   // the Direct3D 11 backend; the Vulkan one is ShaderUtilVk.cpp
#include "ShaderUtil.h"
#include <d3dcompiler.h>

#pragma comment(lib, "d3dcompiler.lib")

namespace pm {

template <class T> static void safeRelease(T*& p) { if (p) { p->Release(); p = nullptr; } }

void GpuProgram::release() { safeRelease(vs); safeRelease(ps); safeRelease(il); }

bool compileGpuProgram(ID3D11Device* dev, const std::wstring& path,
                       const char* vsEntry, const char* psEntry,
                       const D3D11_INPUT_ELEMENT_DESC* layout, UINT layoutCount,
                       GpuProgram& out, std::string& error) {
    UINT flags = D3DCOMPILE_ENABLE_STRICTNESS;
#ifdef _DEBUG
    flags |= D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
#else
    flags |= D3DCOMPILE_OPTIMIZATION_LEVEL3;
#endif

    ID3DBlob* vsb = nullptr; ID3DBlob* psb = nullptr; ID3DBlob* err = nullptr;

    HRESULT hr = D3DCompileFromFile(path.c_str(), nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE,
                                    vsEntry, "vs_5_0", flags, 0, &vsb, &err);
    if (FAILED(hr)) {
        error = err ? (const char*)err->GetBufferPointer() : "vertex shader compile failed";
        safeRelease(err); safeRelease(vsb);
        return false;
    }
    safeRelease(err);

    hr = D3DCompileFromFile(path.c_str(), nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE,
                            psEntry, "ps_5_0", flags, 0, &psb, &err);
    if (FAILED(hr)) {
        error = err ? (const char*)err->GetBufferPointer() : "pixel shader compile failed";
        safeRelease(err); safeRelease(vsb); safeRelease(psb);
        return false;
    }
    safeRelease(err);

    GpuProgram p;
    dev->CreateVertexShader(vsb->GetBufferPointer(), vsb->GetBufferSize(), nullptr, &p.vs);
    dev->CreatePixelShader(psb->GetBufferPointer(), psb->GetBufferSize(), nullptr, &p.ps);
    if (layout && layoutCount) {
        dev->CreateInputLayout(layout, layoutCount, vsb->GetBufferPointer(),
                               vsb->GetBufferSize(), &p.il);
    }
    safeRelease(vsb); safeRelease(psb);

    if (!p.vs || !p.ps) { p.release(); error = "shader object creation failed"; return false; }

    out.release();
    out = p;
    error.clear();
    return true;
}

} // namespace pm

#endif // !PM_VULKAN
