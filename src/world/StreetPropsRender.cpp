// =============================================================================
//  StreetPropsRender.cpp - the GPU half of StreetProps and Landmarks: loading
//  the mesh file and the painted atlas, and one instanced draw per model, level
//  and pass.
//
//  The atlas is block compressed on the way in. Two 4096 sets uncompressed are
//  half a gigabyte of video memory for pavement furniture; as BC7 and BC5 they
//  are an eighth of that and cheaper to sample. The encoder is the smallest one
//  that keeps the quality: BC7 mode 6 (one line through the block, sixteen
//  steps, seven bit ends with a parity bit) and plain BC5 for the normals. It
//  runs on every core and is faster than the PNG decoder feeding it.
// =============================================================================
#include "StreetProps.h"
#include "../render/Renderer.h"
#include "../render/Png.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <thread>

namespace pm {
namespace {

template <class T> void safeRelease(T*& p) { if (p) { p->Release(); p = nullptr; } }

const uint32_t kMagic   = 0x4C504D50u;   // "PMPL"
const uint32_t kVersion = 1u;

struct FileVertex {
    float   pos[3];
    int16_t nrm[4];
    int8_t  tan[4];
    float   uv[2], duv[2];
    uint8_t c0[4], c1[4];
};
static_assert(sizeof(FileVertex) == 48, "the mesh file holds this struct as it is");

struct FileModel {
    char  name[32];
    float half[3], pivot[3], lo[3], hi[3];
    uint32_t lod[kPropLods][4];          // first, opaque, cut, base
};

// What one copy looks like to the shader. Rows of the transposed 3x4.
struct GpuInstance {
    float r[3][4];
    float p[3][4];
    float tint[4];                       // rgb, w = emissive strength
    float misc[4];                       // x seed
};

template <class F> void parallel(int n, F f) {
    const int threads = std::max(1, std::min(n, (int)std::thread::hardware_concurrency()));
    if (threads <= 1) { for (int i = 0; i < n; ++i) f(i); return; }
    std::atomic<int> next(0);
    std::vector<std::thread> t;
    for (int k = 0; k < threads; ++k)
        t.emplace_back([&] { for (;;) { const int i = next++; if (i >= n) break; f(i); } });
    for (std::thread& x : t) x.join();
}

// ------------------------------------------------------- block compression ---
struct Bits {
    uint64_t lo = 0, hi = 0; int n = 0;
    void put(uint32_t v, int c) {
        for (int i = 0; i < c; ++i, ++n) {
            const uint64_t b = (v >> i) & 1u;
            if (n < 64) lo |= b << n; else hi |= b << (n - 64);
        }
    }
};

void bc7Block(const uint8_t px[16][4], uint8_t out[16]) {
    float mean[4] = {};
    for (int i = 0; i < 16; ++i) for (int c = 0; c < 4; ++c) mean[c] += px[i][c];
    for (float& v : mean) v *= 1.0f / 16.0f;
    float cov[4][4] = {};
    for (int i = 0; i < 16; ++i) {
        float d[4];
        for (int c = 0; c < 4; ++c) d[c] = px[i][c] - mean[c];
        for (int a = 0; a < 4; ++a) for (int b = a; b < 4; ++b) cov[a][b] += d[a] * d[b];
    }
    for (int a = 0; a < 4; ++a) for (int b = 0; b < a; ++b) cov[a][b] = cov[b][a];
    float ax[4] = { 1.0f, 1.0f, 1.0f, 0.5f };
    for (int it = 0; it < 6; ++it) {
        float v[4] = {}, l = 0.0f;
        for (int a = 0; a < 4; ++a) { for (int b = 0; b < 4; ++b) v[a] += cov[a][b] * ax[b]; l = std::max(l, std::fabs(v[a])); }
        if (l < 1e-6f) break;
        for (int a = 0; a < 4; ++a) ax[a] = v[a] / l;
    }
    float len2 = 0.0f;
    for (float v : ax) len2 += v * v;
    float lo = 1e9f, hi = -1e9f;
    for (int i = 0; i < 16; ++i) {
        float t = 0.0f;
        for (int c = 0; c < 4; ++c) t += (px[i][c] - mean[c]) * ax[c];
        t /= std::max(len2, 1e-6f);
        lo = std::min(lo, t); hi = std::max(hi, t);
    }
    // Ends on a grid of seven bits plus one parity bit for the four channels.
    int e[2][4]; int pb[2];
    for (int k = 0; k < 2; ++k) {
        float v[4];
        for (int c = 0; c < 4; ++c) v[c] = clampf(mean[c] + ax[c] * (k ? hi : lo), 0.0f, 255.0f);
        float bestErr = 1e9f; int best = 0;
        for (int p = 0; p < 2; ++p) {
            float err = 0.0f;
            for (int c = 0; c < 4; ++c) { const float q = clampf(std::floor((v[c] - p) * 0.5f + 0.5f), 0.0f, 127.0f) * 2.0f + p; err += (q - v[c]) * (q - v[c]); }
            if (err < bestErr) { bestErr = err; best = p; }
        }
        pb[k] = best;
        for (int c = 0; c < 4; ++c) e[k][c] = (int)clampf(std::floor((v[c] - best) * 0.5f + 0.5f), 0.0f, 127.0f);
    }
    float a[4], d[4], dd = 0.0f;
    for (int c = 0; c < 4; ++c) { a[c] = (float)(e[0][c] * 2 + pb[0]); d[c] = (float)(e[1][c] * 2 + pb[1]) - a[c]; dd += d[c] * d[c]; }
    static const int w[16] = { 0, 4, 9, 13, 17, 21, 26, 30, 34, 38, 43, 47, 51, 55, 60, 64 };
    int idx[16];
    for (int i = 0; i < 16; ++i) {
        float t = 0.0f;
        if (dd > 1e-6f) { for (int c = 0; c < 4; ++c) t += (px[i][c] - a[c]) * d[c]; t = clampf(t / dd, 0.0f, 1.0f); }
        int k = (int)(t * 15.0f + 0.5f);
        const float target = t * 64.0f;
        if (k > 0  && std::fabs(w[k - 1] - target) < std::fabs(w[k] - target)) --k;
        if (k < 15 && std::fabs(w[k + 1] - target) < std::fabs(w[k] - target)) ++k;
        idx[i] = k;
    }
    if (idx[0] & 8) {                    // the first index is stored one bit short
        for (int& k : idx) k = 15 - k;
        for (int c = 0; c < 4; ++c) std::swap(e[0][c], e[1][c]);
        std::swap(pb[0], pb[1]);
    }
    Bits b;
    b.put(1u << 6, 7);
    for (int c = 0; c < 4; ++c) { b.put((uint32_t)e[0][c], 7); b.put((uint32_t)e[1][c], 7); }
    b.put((uint32_t)pb[0], 1); b.put((uint32_t)pb[1], 1);
    b.put((uint32_t)idx[0], 3);
    for (int i = 1; i < 16; ++i) b.put((uint32_t)idx[i], 4);
    std::memcpy(out, &b.lo, 8); std::memcpy(out + 8, &b.hi, 8);
}

void bc4Block(const uint8_t v[16], uint8_t out[8]) {
    int lo = 255, hi = 0;
    for (int i = 0; i < 16; ++i) { lo = std::min(lo, (int)v[i]); hi = std::max(hi, (int)v[i]); }
    out[0] = (uint8_t)hi; out[1] = (uint8_t)lo;      // hi > lo: the eight step palette
    uint64_t bits = 0;
    const int range = hi - lo;
    for (int i = 0; i < 16; ++i) {
        int k = 0;
        if (range > 0) {
            const int s = (int)((float)(hi - v[i]) / (float)range * 7.0f + 0.5f);   // 0 = hi, 7 = lo
            k = s == 0 ? 0 : (s == 7 ? 1 : s + 1);
        }
        bits |= (uint64_t)k << (i * 3);
    }
    for (int i = 0; i < 6; ++i) out[2 + i] = (uint8_t)(bits >> (i * 8));
}

struct Level { int w = 0, h = 0; std::vector<uint8_t> rgba; };

struct SrgbTables {
    float toLin[256]; uint8_t toSrgb[4096];
    SrgbTables() {
        for (int i = 0; i < 256; ++i) { const float v = i / 255.0f; toLin[i] = v <= 0.04045f ? v / 12.92f : std::pow((v + 0.055f) / 1.055f, 2.4f); }
        for (int i = 0; i < 4096; ++i) { const float v = (i + 0.5f) / 4096.0f; const float s = v <= 0.0031308f ? v * 12.92f : 1.055f * std::pow(v, 1.0f / 2.4f) - 0.055f; toSrgb[i] = (uint8_t)clampf(s * 255.0f + 0.5f, 0.0f, 255.0f); }
    }
};

enum class MapKind { Colour, Normal, Orm, Detail };

Level half(const Level& s, MapKind kind) {
    static const SrgbTables T;
    Level d; d.w = std::max(1, s.w / 2); d.h = std::max(1, s.h / 2);
    d.rgba.resize((size_t)d.w * d.h * 4);
    parallel((d.h + 63) / 64, [&](int band) {
        for (int y = band * 64; y < std::min(d.h, band * 64 + 64); ++y) for (int x = 0; x < d.w; ++x) {
            const uint8_t* p[4]; int n = 0;
            for (int j = 0; j < 2; ++j) for (int i = 0; i < 2; ++i)
                p[n++] = &s.rgba[((size_t)std::min(s.h - 1, y * 2 + j) * s.w + std::min(s.w - 1, x * 2 + i)) * 4];
            uint8_t* q = &d.rgba[((size_t)y * d.w + x) * 4];
            if (kind == MapKind::Colour) {
                for (int c = 0; c < 3; ++c) {
                    const float v = (T.toLin[p[0][c]] + T.toLin[p[1][c]] + T.toLin[p[2][c]] + T.toLin[p[3][c]]) * 0.25f;
                    q[c] = T.toSrgb[std::min(4095, (int)(v * 4096.0f))];
                }
                q[3] = (uint8_t)((p[0][3] + p[1][3] + p[2][3] + p[3][3] + 2) / 4);
            } else {
                for (int c = 0; c < 4; ++c) q[c] = (uint8_t)((p[0][c] + p[1][c] + p[2][c] + p[3][c] + 2) / 4);
            }
        }
    });
    return d;
}

// Every mip of one image, compressed.
std::vector<std::vector<uint8_t>> compress(Level base, MapKind kind, int minSize) {
    std::vector<std::vector<uint8_t>> out;
    for (;;) {
        const int bw = std::max(1, (base.w + 3) / 4), bh = std::max(1, (base.h + 3) / 4);
        std::vector<uint8_t> enc((size_t)bw * bh * 16);
        parallel((bh + 15) / 16, [&](int band) {
            for (int by = band * 16; by < std::min(bh, band * 16 + 16); ++by) for (int bx = 0; bx < bw; ++bx) {
                uint8_t px[16][4];
                for (int j = 0; j < 4; ++j) for (int i = 0; i < 4; ++i)
                    std::memcpy(px[j * 4 + i], &base.rgba[((size_t)std::min(base.h - 1, by * 4 + j) * base.w + std::min(base.w - 1, bx * 4 + i)) * 4], 4);
                uint8_t* q = &enc[((size_t)by * bw + bx) * 16];
                if (kind == MapKind::Normal) {
                    uint8_t r[16], g[16];
                    for (int i = 0; i < 16; ++i) { r[i] = px[i][0]; g[i] = px[i][1]; }
                    bc4Block(r, q); bc4Block(g, q + 8);
                } else bc7Block(px, q);
            }
        });
        out.push_back(std::move(enc));
        if (base.w <= minSize || base.h <= minSize) break;
        base = half(base, kind);
    }
    return out;
}

ID3D11ShaderResourceView* upload(ID3D11Device* dev, int w, int h, DXGI_FORMAT fmt,
                                 const std::vector<std::vector<std::vector<uint8_t>>>& slices,
                                 size_t& bytes) {
    D3D11_TEXTURE2D_DESC td = {};
    td.Width = (UINT)w; td.Height = (UINT)h;
    td.MipLevels = (UINT)slices[0].size();
    td.ArraySize = (UINT)slices.size();
    td.Format = fmt;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_IMMUTABLE;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    std::vector<D3D11_SUBRESOURCE_DATA> sd;
    for (const auto& s : slices) for (size_t m = 0; m < s.size(); ++m) {
        D3D11_SUBRESOURCE_DATA d = {};
        d.pSysMem = s[m].data();
        d.SysMemPitch = (UINT)(std::max(1, (std::max(1, w >> m) + 3) / 4) * 16);
        sd.push_back(d);
        bytes += s[m].size();
    }
    ID3D11Texture2D* tex = nullptr;
    ID3D11ShaderResourceView* srv = nullptr;
    if (FAILED(dev->CreateTexture2D(&td, sd.data(), &tex))) return nullptr;
    dev->CreateShaderResourceView(tex, nullptr, &srv);
    tex->Release();
    return srv;
}

const D3D11_INPUT_ELEMENT_DESC kLayout[] = {
    { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,    0,  0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    { "NORMAL",   0, DXGI_FORMAT_R16G16B16A16_SNORM, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    { "TANGENT",  0, DXGI_FORMAT_R8G8B8A8_SNORM,     0, 20, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,       0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    { "TEXCOORD", 1, DXGI_FORMAT_R32G32_FLOAT,       0, 32, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    { "COLOR",    0, DXGI_FORMAT_R8G8B8A8_UNORM,     0, 40, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    { "COLOR",    1, DXGI_FORMAT_R8G8B8A8_UNORM,     0, 44, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    { "INSTANCE", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1,  0, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
    { "INSTANCE", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 16, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
    { "INSTANCE", 2, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 32, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
    { "INSTANCE", 3, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 48, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
    { "INSTANCE", 4, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 64, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
    { "INSTANCE", 5, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 80, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
    { "INSTANCE", 6, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 96, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
    { "INSTANCE", 7, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 112, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
};

} // namespace

// ------------------------------------------------------------------ loading ---
bool PropLibrary::load(Renderer& gfx, const std::string& dir, const std::string& name,
                       const std::string& detail, std::string& error) {
    release();
    error.clear();
    const auto t0 = std::chrono::steady_clock::now();
    ID3D11Device* dev = gfx.device();

    const std::string path = dir + "\\" + name + ".mesh";
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "rb") != 0 || !f) { error = "props: " + path + " is missing"; return false; }
    uint32_t head[6] = {};
    bool ok = fread(head, 4, 6, f) == 6 && head[0] == kMagic && head[1] == kVersion &&
              head[2] == (uint32_t)sizeof(FileVertex) && head[3] < 512 && head[4] < 20000000u && head[5] < 60000000u;
    std::vector<FileModel> models;
    std::vector<FileVertex> verts;
    std::vector<uint32_t> idx;
    if (ok) {
        models.resize(head[3]); verts.resize(head[4]); idx.resize(head[5]);
        ok = fread(models.data(), sizeof(FileModel), models.size(), f) == models.size() &&
             fread(verts.data(), sizeof(FileVertex), verts.size(), f) == verts.size() &&
             fread(idx.data(), 4, idx.size(), f) == idx.size();
    }
    fclose(f);
    if (!ok || verts.empty() || idx.empty()) { error = "props: " + path + " is damaged or from another build (run tools/city_props)"; return false; }

    for (const FileModel& m : models) {
        PropModelInfo i;
        i.name.assign(m.name, strnlen(m.name, sizeof(m.name)));
        i.half  = Vec3(m.half[0], m.half[1], m.half[2]);
        i.pivot = Vec3(m.pivot[0], m.pivot[1], m.pivot[2]);
        i.lo = Vec3(m.lo[0], m.lo[1], m.lo[2]);
        i.hi = Vec3(m.hi[0], m.hi[1], m.hi[2]);
        i.centre = (i.lo + i.hi) * 0.5f;
        i.radius = length(i.hi - i.lo) * 0.5f;
        for (int l = 0; l < kPropLods; ++l) {
            i.lod[l].first = m.lod[l][0]; i.lod[l].opaque = m.lod[l][1];
            i.lod[l].cut = m.lod[l][2];   i.lod[l].base = m.lod[l][3];
            if ((size_t)i.lod[l].first + i.lod[l].opaque + i.lod[l].cut > idx.size() || i.lod[l].base >= verts.size()) {
                error = "props: " + path + " is damaged"; release(); return false;
            }
        }
        m_models.push_back(i);
    }
    auto buffer = [&](const void* data, size_t bytes, UINT bind) {
        D3D11_BUFFER_DESC bd = {};
        bd.ByteWidth = (UINT)bytes; bd.Usage = D3D11_USAGE_IMMUTABLE; bd.BindFlags = bind;
        D3D11_SUBRESOURCE_DATA sr = {}; sr.pSysMem = data;
        ID3D11Buffer* b = nullptr;
        dev->CreateBuffer(&bd, &sr, &b);
        m_gpuBytes += bytes;
        return b;
    };
    m_vb = buffer(verts.data(), verts.size() * sizeof(FileVertex), D3D11_BIND_VERTEX_BUFFER);
    m_ib = buffer(idx.data(), idx.size() * 4, D3D11_BIND_INDEX_BUFFER);
    if (!m_vb || !m_ib) { error = "props: buffers"; release(); return false; }

    // Five maps and the detail strip, decoded side by side.
    const char* suffix[5] = { "_Color.png", "_NormalDX.png", "_Roughness.png", "_AmbientOcclusion.png", "_Metallic.png" };
    PngImage img[6];
    std::string err[6];
    parallel(6, [&](int i) {
        const std::string p = i < 5 ? dir + "\\" + name + suffix[i] : detail;
        loadPng(p, img[i], err[i]);
    });
    for (int i = 0; i < 6; ++i)
        if (img[i].empty()) { error = err[i].empty() ? "props: a map is missing" : err[i]; release(); return false; }
    const int W = img[0].width, H = img[0].height;
    for (int i = 1; i < 5; ++i)
        if (img[i].width != W || img[i].height != H) { error = "props: maps of different sizes in " + dir; release(); return false; }

    Level colour{ W, H, std::move(img[0].rgba) }, normal{ W, H, std::move(img[1].rgba) }, orm;
    orm.w = W; orm.h = H; orm.rgba.resize((size_t)W * H * 4);
    for (size_t i = 0; i < (size_t)W * H; ++i) {
        orm.rgba[i * 4 + 0] = img[3].rgba[i * 4];
        orm.rgba[i * 4 + 1] = img[2].rgba[i * 4];
        orm.rgba[i * 4 + 2] = img[4].rgba[i * 4];
        orm.rgba[i * 4 + 3] = 255;
    }
    m_albedo = upload(dev, W, H, DXGI_FORMAT_BC7_UNORM_SRGB, { compress(std::move(colour), MapKind::Colour, 32) }, m_gpuBytes);
    m_normal = upload(dev, W, H, DXGI_FORMAT_BC5_UNORM, { compress(std::move(normal), MapKind::Normal, 32) }, m_gpuBytes);
    m_orm    = upload(dev, W, H, DXGI_FORMAT_BC7_UNORM, { compress(std::move(orm), MapKind::Orm, 32) }, m_gpuBytes);
    {
        const int dw = img[5].width, n = img[5].height / std::max(1, dw);
        std::vector<std::vector<std::vector<uint8_t>>> slices;
        for (int s = 0; s < n; ++s) {
            Level l{ dw, dw, std::vector<uint8_t>(img[5].rgba.begin() + (size_t)s * dw * dw * 4, img[5].rgba.begin() + (size_t)(s + 1) * dw * dw * 4) };
            slices.push_back(compress(std::move(l), MapKind::Detail, 4));
        }
        if (!slices.empty()) m_detail = upload(dev, dw, dw, DXGI_FORMAT_BC7_UNORM, slices, m_gpuBytes);
    }
    if (!m_albedo || !m_normal || !m_orm || !m_detail) { error = "props: texture upload failed"; release(); return false; }
    m_loadMs = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count();
    return true;
}

void PropLibrary::release() {
    safeRelease(m_vb); safeRelease(m_ib);
    safeRelease(m_albedo); safeRelease(m_normal); safeRelease(m_orm); safeRelease(m_detail);
    m_models.clear();
    m_gpuBytes = 0;
}

int PropLibrary::find(const char* name) const {
    for (size_t i = 0; i < m_models.size(); ++i)
        if (m_models[i].name == name) return (int)i;
    return -1;
}

bool PropSet::initPrograms(Renderer& gfx, std::string& error) {
    ShaderProgramDesc d;
    d.file = L"props.hlsl";
    d.layout = kLayout;
    d.layoutCount = (uint32_t)(sizeof(kLayout) / sizeof(kLayout[0]));
    d.instanced = true;
    m_prog = gfx.registerProgram(d);
    if (m_prog < 0) { error = gfx.lastError(); return false; }
    // The same with a hole punched through it: mesh, leaves.
    d.psScene = "PSMainCut"; d.psPrepass = "PSPrepassCut"; d.psShadow = "PSShadowCut";
    m_progCut = gfx.registerProgram(d);
    if (m_progCut < 0) { error = gfx.lastError(); return false; }

    m_streamCap = 8192;
    D3D11_BUFFER_DESC bd = {};
    bd.ByteWidth = m_streamCap * (UINT)sizeof(GpuInstance);
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    gfx.device()->CreateBuffer(&bd, nullptr, &m_stream);

    // Anisotropic, and stopped two mips short of where the charts of the atlas
    // would run into each other.
    D3D11_SAMPLER_DESC sd = {};
    sd.Filter = D3D11_FILTER_ANISOTROPIC;
    sd.MaxAnisotropy = 8;
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sd.MaxLOD = 5.0f;
    sd.MipLODBias = -0.35f;
    gfx.device()->CreateSamplerState(&sd, &m_samp);
    if (!m_stream || !m_samp) { error = "props: buffers"; return false; }
    return true;
}

bool StreetProps::load(Renderer& gfx, const std::string& dir, std::string& error) {
    if (!m_lib.load(gfx, dir, "props", dir + "\\detail.png", error)) return false;
    return initPrograms(gfx, error);
}

// ------------------------------------------------------------------ drawing ---
void PropSet::draw(Renderer& gfx) {
    if (!m_lib.valid() || m_prog < 0 || !gfx.passActive()) return;
    const RenderPass pass = gfx.pass();
    const bool camera = pass == RenderPass::Prepass || pass == RenderPass::Scene;
    const bool lampPass = pass == RenderPass::SpotShadow || pass == RenderPass::PointShadow;
    m_stats = PropStats();
    m_stats.instances = (int)m_inst.size();

    // Pick: what is in the pass, at which level. The key sorts by model and
    // level, so one instanced draw takes one run of it.
    m_pick.clear();
    for (uint32_t i = 0; i < (uint32_t)m_inst.size(); ++i) {
        const Instance& in = m_inst[i];
        if (!in.shown || in.model < 0) continue;
        // A lamp does not stand in its own light.
        if (lampPass && in.fixture > 0.0f) continue;
        const float r = in.radius;
        if (!camera && in.lodDist > r * 45.0f + 12.0f) continue;
        if (camera && in.lodDist > r * 170.0f + 20.0f) continue;
        if (!gfx.visible(in.centre, r)) continue;
        // From the surface, not from the middle: the arch is eight metres thick
        // as far as a sphere knows.
        const float d = std::max(0.0f, in.lodDist - r);
        const float n0 = clampf(r * 5.0f, 5.0f, 20.0f), n1 = clampf(r * 20.0f, 16.0f, 70.0f);
        int lod = d < n0 ? 0 : (d < n1 ? 1 : 2);
        if (!camera) lod = std::max(lod, (pass == RenderPass::Shadow && gfx.passTexel() < 0.02f && d < n0) ? 1 : 2);
        m_pick.push_back(((uint32_t)in.model * 4u + (uint32_t)lod) << 16 | i);
    }
    if (m_pick.empty()) return;
    std::sort(m_pick.begin(), m_pick.end());

    ID3D11DeviceContext* ctx = gfx.context();
    const uint32_t n = (uint32_t)std::min<size_t>(m_pick.size(), m_streamCap);
    const bool wrap = m_streamPos + n > m_streamCap;
    if (wrap) m_streamPos = 0;
    D3D11_MAPPED_SUBRESOURCE ms;
    if (FAILED(ctx->Map(m_stream, 0, wrap ? D3D11_MAP_WRITE_DISCARD : D3D11_MAP_WRITE_NO_OVERWRITE, 0, &ms))) return;
    GpuInstance* out = (GpuInstance*)ms.pData + m_streamPos;
    for (uint32_t k = 0; k < n; ++k) {
        const Instance& in = m_inst[m_pick[k] & 0xffffu];
        GpuInstance g;
        for (int r = 0; r < 3; ++r) for (int c = 0; c < 4; ++c) {
            g.r[r][c] = in.world.m[c][r];
            g.p[r][c] = in.prev.m[c][r];
        }
        g.tint[0] = in.tint.x; g.tint[1] = in.tint.y; g.tint[2] = in.tint.z;
        g.tint[3] = in.fixture * m_night;
        g.misc[0] = in.seed; g.misc[1] = m_time; g.misc[2] = m_night; g.misc[3] = 0.0f;
        out[k] = g;
    }
    ctx->Unmap(m_stream, 0);
    const uint32_t first = m_streamPos;
    m_streamPos += n;

    gfx.setMaterial(Material());
    ID3D11ShaderResourceView* srv[4] = { m_lib.m_albedo, m_lib.m_normal, m_lib.m_orm, m_lib.m_detail };
    ID3D11Buffer* vbs[2] = { m_lib.m_vb, m_stream };
    const UINT strides[2] = { (UINT)sizeof(FileVertex), (UINT)sizeof(GpuInstance) };
    const UINT offsets[2] = { 0, 0 };

    for (int cut = 0; cut < 2; ++cut) {
        bool bound = false;
        for (uint32_t k = 0; k < n;) {
            const uint32_t key = m_pick[k] >> 16;
            uint32_t e = k;
            while (e < n && (m_pick[e] >> 16) == key) ++e;
            const PropModelInfo& m = m_lib.m_models[key / 4u];
            const PropModelInfo::Lod& l = m.lod[key % 4u];
            const uint32_t count = cut ? l.cut : l.opaque;
            if (count) {
                if (!bound) {
                    if (!gfx.bindProgram(cut ? m_progCut : m_prog)) break;
                    ctx->IASetVertexBuffers(0, 2, vbs, strides, offsets);
                    ctx->IASetIndexBuffer(m_lib.m_ib, DXGI_FORMAT_R32_UINT, 0);
                    ctx->PSSetShaderResources(20, 4, srv);
                    ctx->PSSetSamplers(5, 1, &m_samp);
                    bound = true;
                }
                ctx->DrawIndexedInstanced(count, e - k, l.first + (cut ? l.opaque : 0u), (INT)l.base, first + k);
                ++m_stats.draws;
                m_stats.triangles += count / 3 * (e - k);
            }
            k = e;
        }
    }
    m_stats.drawn = (int)n;
}

} // namespace pm
