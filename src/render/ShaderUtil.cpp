// ShaderUtil.cpp - shader programs: SPIR-V from the build, or HLSL compiled at run time. See ShaderUtil.h.
#include "ShaderUtil.h"
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <unknwn.h>
#include <dxc/dxcapi.h>
#include <cstdio>
#include <vector>
#include <algorithm>

namespace pm {

void GpuProgram::release() {
    if (prog) { prog->release(); prog = nullptr; }
}

namespace {

std::string narrow(const std::wstring& w) {
    if (w.empty()) return std::string();
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s((size_t)n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &s[0], n, nullptr, nullptr);
    return s;
}
std::wstring widen(const char* s) {
    std::wstring w;
    while (s && *s) w.push_back((wchar_t)(unsigned char)*s++);
    return w;
}
std::wstring folderOf(const std::wstring& p) {
    const size_t s = p.find_last_of(L"\\/");
    return s == std::wstring::npos ? L"." : p.substr(0, s);
}
std::wstring fileOf(const std::wstring& p) {
    const size_t s = p.find_last_of(L"\\/");
    return s == std::wstring::npos ? p : p.substr(s + 1);
}
bool writeTime(const std::wstring& p, uint64_t& t) {
    WIN32_FILE_ATTRIBUTE_DATA d;
    if (!GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &d)) return false;
    t = ((uint64_t)d.ftLastWriteTime.dwHighDateTime << 32) | d.ftLastWriteTime.dwLowDateTime;
    return true;
}
bool isFolder(const std::wstring& p) {
    const DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}
bool readFile(const std::wstring& p, std::vector<char>& out) {
    FILE* f = nullptr;
    if (_wfopen_s(&f, p.c_str(), L"rb") != 0 || !f) return false;
    fseek(f, 0, SEEK_END); const long n = ftell(f); fseek(f, 0, SEEK_SET);
    out.resize(n > 0 ? (size_t)n : 0);
    const bool ok = n <= 0 || fread(out.data(), 1, (size_t)n, f) == (size_t)n;
    fclose(f);
    return ok;
}

// Written beside a temporary name and moved over the old file, so a second
// process reading the same folder never sees half a module.
void writeSpirv(const std::wstring& p, const std::vector<uint32_t>& code) {
    const std::wstring dir = folderOf(p);
    if (!isFolder(dir)) {
        if (!CreateDirectoryW(folderOf(dir).c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) return;
        if (!CreateDirectoryW(dir.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) return;
    }
    wchar_t tag[32]; swprintf_s(tag, L".%lu.tmp", GetCurrentProcessId());
    const std::wstring tmp = p + tag;
    FILE* f = nullptr;
    if (_wfopen_s(&f, tmp.c_str(), L"wb") != 0 || !f) return;
    const bool ok = fwrite(code.data(), 4, code.size(), f) == code.size();
    fclose(f);
    if (!ok || !MoveFileExW(tmp.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING)) DeleteFileW(tmp.c_str());
}

// The newest write time of a source and of everything it pulls in with a
// quoted #include, so that touching common.hlsli makes every shader that
// includes it stale, not just the file that was opened.
uint64_t newestSource(const std::wstring& path, int depth, std::vector<std::wstring>& seen) {
    uint64_t t = 0;
    if (!writeTime(path, t) || depth > 8) return t;
    for (const std::wstring& s : seen) if (_wcsicmp(s.c_str(), path.c_str()) == 0) return t;
    seen.push_back(path);
    std::vector<char> text;
    if (!readFile(path, text)) return t;
    text.push_back('\0');
    const std::wstring dir = folderOf(path);
    for (const char* p = text.data(); (p = strstr(p, "#include")) != nullptr; ) {
        p += 8;
        while (*p == ' ' || *p == '\t') ++p;
        if (*p != '"') continue;
        const char* e = strchr(p + 1, '"');
        if (!e) break;
        const std::wstring inc = dir + L"\\" + widen(std::string(p + 1, e).c_str());
        t = std::max(t, newestSource(inc, depth + 1, seen));
        p = e + 1;
    }
    return t;
}

// ------------------------------------------------------------ the compiler --
// dxcompiler.dll from the Vulkan SDK, loaded the first time a source has to be
// compiled - a build whose SPIR-V is current never loads it at all.
struct Dxc {
    bool tried = false;
    HMODULE dll = nullptr;
    IDxcCompiler3* compiler = nullptr;
    IDxcUtils* utils = nullptr;
    IDxcIncludeHandler* include = nullptr;
    std::string error;
};

HMODULE loadDxc() {
    wchar_t env[MAX_PATH];
    DWORD n = GetEnvironmentVariableW(L"VULKAN_SDK", env, MAX_PATH);
    if (n > 0 && n < MAX_PATH) {
        if (HMODULE h = LoadLibraryW((std::wstring(env) + L"\\Bin\\dxcompiler.dll").c_str())) return h;
    }
    // No variable (a process started before the SDK was installed): the newest
    // SDK in its default place.
    std::wstring best;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(L"C:\\VulkanSDK\\*", &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && fd.cFileName[0] != L'.' && wcscmp(fd.cFileName, best.c_str()) > 0)
                best = fd.cFileName;
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    if (!best.empty())
        if (HMODULE m = LoadLibraryW((L"C:\\VulkanSDK\\" + best + L"\\Bin\\dxcompiler.dll").c_str())) return m;
    return LoadLibraryW(L"dxcompiler.dll");     // next to the exe, or on PATH
}

Dxc& dxc() {
    static Dxc d;
    if (d.tried) return d;
    d.tried = true;
    d.dll = loadDxc();
    if (!d.dll) { d.error = "dxcompiler.dll not found (install the Vulkan SDK or set VULKAN_SDK)"; return d; }
    auto create = (DxcCreateInstanceProc)(void*)GetProcAddress(d.dll, "DxcCreateInstance");
    if (!create || FAILED(create(CLSID_DxcCompiler, IID_PPV_ARGS(&d.compiler))) ||
        FAILED(create(CLSID_DxcUtils, IID_PPV_ARGS(&d.utils))) ||
        FAILED(d.utils->CreateDefaultIncludeHandler(&d.include))) {
        d.error = "dxcompiler.dll would not start";
    }
    return d;
}

bool compileHlsl(const std::wstring& path, const char* entry, const wchar_t* profile,
                 std::vector<uint32_t>& out, std::string& error) {
    Dxc& d = dxc();
    if (!d.compiler) { error = d.error; return false; }
    IDxcBlobEncoding* src = nullptr;
    if (FAILED(d.utils->LoadFile(path.c_str(), nullptr, &src)) || !src) { error = "cannot read " + narrow(path); return false; }

    std::vector<std::wstring> args = gpu::shaderArgs();
    const std::wstring went = widen(entry);
    args.insert(args.end(), { L"-E", went, L"-T", profile, L"-I", folderOf(path), L"-O3", path });
    std::vector<LPCWSTR> argv;
    for (const std::wstring& a : args) argv.push_back(a.c_str());

    DxcBuffer buf = { src->GetBufferPointer(), src->GetBufferSize(), DXC_CP_ACP };
    IDxcResult* res = nullptr;
    HRESULT hr = d.compiler->Compile(&buf, argv.data(), (UINT32)argv.size(), d.include, IID_PPV_ARGS(&res));
    src->Release();
    if (FAILED(hr) || !res) { error = "dxc failed on " + narrow(path); return false; }
    HRESULT status = E_FAIL;
    res->GetStatus(&status);
    IDxcBlobUtf8* msgs = nullptr;
    res->GetOutput(DXC_OUT_ERRORS, IID_PPV_ARGS(&msgs), nullptr);
    std::string text = (msgs && msgs->GetStringLength()) ? std::string(msgs->GetStringPointer(), msgs->GetStringLength()) : std::string();
    if (msgs) msgs->Release();
    bool ok = false;
    if (SUCCEEDED(status)) {
        IDxcBlob* obj = nullptr;
        res->GetOutput(DXC_OUT_OBJECT, IID_PPV_ARGS(&obj), nullptr);
        if (obj && obj->GetBufferSize() >= 20 && obj->GetBufferSize() % 4 == 0) {
            out.resize(obj->GetBufferSize() / 4);
            memcpy(out.data(), obj->GetBufferPointer(), obj->GetBufferSize());
            ok = true;
        }
        if (obj) obj->Release();
    }
    res->Release();
    if (!ok) error = text.empty() ? "dxc produced no SPIR-V for " + narrow(path) + " " + entry : text;
    return ok;
}

int g_fromSource = 0;

// One stage: the precompiled SPIR-V if it is current, the source otherwise.
// `fresh` skips the SPIR-V; `cached` says whether it was the SPIR-V.
bool loadStage(const std::wstring& path, const char* entry, const wchar_t* profile,
               std::vector<uint32_t>& out, std::string& error, bool fresh = false, bool* cached = nullptr) {
    if (cached) *cached = false;
    const std::wstring spv = spirvDir() + fileOf(path) + L"." + widen(entry) + L".spv";
    uint64_t spvTime = 0, srcTime = 0;
    const bool haveSpv = writeTime(spv, spvTime);
    bool haveSrc = writeTime(path, srcTime);
    if (haveSrc) { std::vector<std::wstring> seen; srcTime = newestSource(path, 0, seen); }
    if (haveSpv && !fresh && (!haveSrc || srcTime <= spvTime)) {
        std::vector<char> bytes;
        if (readFile(spv, bytes) && bytes.size() >= 20 && bytes.size() % 4 == 0) {
            out.resize(bytes.size() / 4);
            memcpy(out.data(), bytes.data(), bytes.size());
            if (cached) *cached = true;
            return true;
        }
        if (!haveSrc) { error = "unreadable SPIR-V " + narrow(spv); return false; }
    }
    if (!haveSrc) { error = "no SPIR-V (" + narrow(spv) + ") and no source (" + narrow(path) + ")"; return false; }
    if (!compileHlsl(path, entry, profile, out, error)) return false;
    ++g_fromSource;
    // Kept, so the next run loads it: a tool built without CMake has no other
    // SPIR-V, and an edited shader is compiled once rather than every launch.
    writeSpirv(spv, out);
    return true;
}

} // namespace

bool loadShaderStage(const std::wstring& path, const char* entry, const wchar_t* profile,
                     std::vector<uint32_t>& out, std::string& error) {
    return loadStage(path, entry, profile, out, error);
}

const std::wstring& spirvDir() {
    static std::wstring dir;
    if (!dir.empty()) return dir;
    wchar_t exe[MAX_PATH];
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    const std::wstring local = folderOf(exe) + L"\\shaders\\spv\\";
    if (isFolder(local)) { dir = local; return dir; }
#ifdef PM_SPIRV_DIR
    dir = PM_SPIRV_DIR;
    if (!dir.empty() && dir.back() != L'\\' && dir.back() != L'/') dir += L"\\";
#else
    dir = local;
#endif
    return dir;
}

bool compileGpuProgram(gpu::Device* dev, const std::wstring& path,
                       const char* vsEntry, const char* psEntry,
                       const gpu::VertexElement* layout, uint32_t layoutCount,
                       GpuProgram& out, std::string& error) {
    if (!dev) { error = "no device"; return false; }
    std::vector<uint32_t> vs, ps;
    std::string err;
    bool vsCached = false, psCached = false;
    // rt_* sources may trace rays, which takes shader model 6.5 (CMakeLists.txt says the same).
    const bool rays = fileOf(path).compare(0, 3, L"rt_") == 0;
    const wchar_t* vsm = rays ? L"vs_6_5" : L"vs_6_0";
    const wchar_t* psm = rays ? L"ps_6_5" : L"ps_6_0";
    if (!loadStage(path, vsEntry, vsm, vs, err, false, &vsCached)) { error = narrow(fileOf(path)) + " " + vsEntry + ": " + err; return false; }
    if (psEntry && !loadStage(path, psEntry, psm, ps, err, false, &psCached)) { error = narrow(fileOf(path)) + " " + psEntry + ": " + err; return false; }
    gpu::Program* p = dev->createProgram(vs, vsEntry, ps, psEntry, layout, layoutCount, err);
    // SPIR-V that is current by date but the device refuses - kept from an
    // older binding layout, say: the source decides, and replaces it.
    if (!p && (vsCached || psCached) && GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES) {
        if (!loadStage(path, vsEntry, vsm, vs, err, true)) { error = narrow(fileOf(path)) + " " + vsEntry + ": " + err; return false; }
        if (psEntry && !loadStage(path, psEntry, psm, ps, err, true)) { error = narrow(fileOf(path)) + " " + psEntry + ": " + err; return false; }
        p = dev->createProgram(vs, vsEntry, ps, psEntry, layout, layoutCount, err);
    }
    if (!p) { error = narrow(fileOf(path)) + ": " + err; return false; }
    out.release();
    out.prog = p;
    error.clear();
    return true;
}

} // namespace pm
