// =============================================================================
//  RoadsVisual.cpp - loading the painted sets, and drawing the street with them.
//
//  The tiles are PNG on disk and block compressed in memory. The encoder is the
//  plain range fit - noise like asphalt forgives it - and it runs on every core,
//  so the whole set costs about what decoding the PNGs does.
// =============================================================================
#include "RoadsVisual.h"
#include "../render/Png.h"
#include "../render/ShaderUtil.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <thread>

namespace pm {
namespace {

template <class T> void drop(T*& p) { if (p) { p->Release(); p = nullptr; } }

template <class F> void parallel(int n, F f) {
    std::atomic<int> k(0);
    std::vector<std::thread> t;
    const int threads = std::max(1, std::min(n, (int)std::thread::hardware_concurrency()));
    for (int i = 0; i < threads; ++i)
        t.emplace_back([&] { for (;;) { const int j = k++; if (j >= n) break; f(j); } });
    for (std::thread& x : t) x.join();
}

double nowMs() {
    using namespace std::chrono;
    return duration<double, std::milli>(steady_clock::now().time_since_epoch()).count();
}

// ---- the sets, in the order shaders/road.hlsl numbers them -----------------
struct LayerInfo { const char* name; float metres, zmin, zmax; };
const LayerInfo kLayers[] = {
    { "asphalt_fresh",  0.90f, -0.004f, 0.0020f },
    { "asphalt_worn",   0.90f, -0.004f, 0.0020f },
    { "asphalt_old",    0.90f, -0.004f, 0.0020f },
    { "asphalt_crazed", 1.20f, -0.010f, 0.0020f },
    { "concrete_new",   1.20f, -0.003f, 0.0015f },
    { "concrete_worn",  1.20f, -0.003f, 0.0015f },
    { "bluestone",      1.50f, -0.004f, 0.0040f },
    { "granite",        0.80f, -0.003f, 0.0020f },
    { "soil",           0.80f, -0.010f, 0.0140f },
    { "manhole_a",      0.80f, -0.020f, 0.0040f },
    { "manhole_b",      0.80f, -0.020f, 0.0040f },
    { "valves",         0.64f, -0.020f, 0.0040f },
    { "drain",          0.96f, -0.020f, 0.0040f },
    { "hatch",          1.60f, -0.020f, 0.0100f },
    { "tactile",        0.61f, -0.004f, 0.0060f },
    { "treepit",        1.20f, -0.050f, 0.0200f },
    { "vent",           1.00f, -0.020f, 0.0040f },
};
constexpr int kLayerCount = (int)(sizeof(kLayers) / sizeof(kLayers[0]));
constexpr int kTileSize = 1024;

// ---- block compression -----------------------------------------------------
void encodeBC4(const uint8_t* v, int stride, uint8_t* out) {
    int lo = 255, hi = 0;
    uint8_t px[16];
    for (int i = 0; i < 16; ++i) {
        px[i] = v[i * stride];
        lo = std::min(lo, (int)px[i]);
        hi = std::max(hi, (int)px[i]);
    }
    out[0] = (uint8_t)hi; out[1] = (uint8_t)lo;
    uint64_t bits = 0;
    if (hi > lo) {
        for (int i = 0; i < 16; ++i) {
            // 0 is hi, 1 is lo, 2..7 step down between them
            const int t = ((hi - px[i]) * 14 + (hi - lo)) / (2 * (hi - lo));
            const int code = (t <= 0) ? 0 : (t >= 7 ? 1 : t + 1);
            bits |= (uint64_t)code << (3 * i);
        }
    }
    for (int i = 0; i < 6; ++i) out[2 + i] = (uint8_t)(bits >> (8 * i));
}

void encodeBC1(const uint8_t* rgba, uint8_t* out) {
    float mean[3] = {}, cov[6] = {};
    for (int i = 0; i < 16; ++i) for (int k = 0; k < 3; ++k) mean[k] += rgba[i * 4 + k] * (1.0f / 16.0f);
    for (int i = 0; i < 16; ++i) {
        const float r = rgba[i * 4] - mean[0], g = rgba[i * 4 + 1] - mean[1], b = rgba[i * 4 + 2] - mean[2];
        cov[0] += r * r; cov[1] += r * g; cov[2] += r * b; cov[3] += g * g; cov[4] += g * b; cov[5] += b * b;
    }
    float ax[3] = { 0.58f, 0.60f, 0.55f };
    for (int it = 0; it < 4; ++it) {
        const float x = ax[0] * cov[0] + ax[1] * cov[1] + ax[2] * cov[2];
        const float y = ax[0] * cov[1] + ax[1] * cov[3] + ax[2] * cov[4];
        const float z = ax[0] * cov[2] + ax[1] * cov[4] + ax[2] * cov[5];
        const float m = std::max(std::fabs(x), std::max(std::fabs(y), std::fabs(z)));
        if (m < 1e-3f) break;
        ax[0] = x / m; ax[1] = y / m; ax[2] = z / m;
    }
    float tmin = 1e9f, tmax = -1e9f;
    const float l2 = ax[0] * ax[0] + ax[1] * ax[1] + ax[2] * ax[2];
    for (int i = 0; i < 16; ++i) {
        const float t = ((rgba[i * 4] - mean[0]) * ax[0] + (rgba[i * 4 + 1] - mean[1]) * ax[1] + (rgba[i * 4 + 2] - mean[2]) * ax[2]) / l2;
        tmin = std::min(tmin, t); tmax = std::max(tmax, t);
    }
    const float inset = (tmax - tmin) * (1.0f / 24.0f);
    tmin += inset; tmax -= inset;
    auto pack = [&](float t) {
        const int r = (int)clampf((mean[0] + ax[0] * t) * 31.0f / 255.0f + 0.5f, 0.0f, 31.0f);
        const int g = (int)clampf((mean[1] + ax[1] * t) * 63.0f / 255.0f + 0.5f, 0.0f, 63.0f);
        const int b = (int)clampf((mean[2] + ax[2] * t) * 31.0f / 255.0f + 0.5f, 0.0f, 31.0f);
        return (uint16_t)((r << 11) | (g << 5) | b);
    };
    uint16_t c0 = pack(tmax), c1 = pack(tmin);
    if (c0 < c1) std::swap(c0, c1);
    out[0] = (uint8_t)c0; out[1] = (uint8_t)(c0 >> 8); out[2] = (uint8_t)c1; out[3] = (uint8_t)(c1 >> 8);
    uint32_t bits = 0;
    if (c0 != c1) {
        int p[4][3];
        auto open = [](uint16_t c, int* q) {
            q[0] = ((c >> 11) & 31) * 255 / 31; q[1] = ((c >> 5) & 63) * 255 / 63; q[2] = (c & 31) * 255 / 31;
        };
        open(c0, p[0]); open(c1, p[1]);
        for (int k = 0; k < 3; ++k) { p[2][k] = (2 * p[0][k] + p[1][k]) / 3; p[3][k] = (p[0][k] + 2 * p[1][k]) / 3; }
        for (int i = 0; i < 16; ++i) {
            int best = 0, bd = 1 << 30;
            for (int c = 0; c < 4; ++c) {
                const int r = rgba[i * 4] - p[c][0], g = rgba[i * 4 + 1] - p[c][1], b = rgba[i * 4 + 2] - p[c][2];
                const int d = r * r + g * g + b * b;
                if (d < bd) { bd = d; best = c; }
            }
            bits |= (uint32_t)best << (2 * i);
        }
    }
    memcpy(out + 4, &bits, 4);
}

// One image with its mip chain, four channels of bytes.
struct Image { int w = 0, h = 0; std::vector<uint8_t> px; };

std::vector<Image> mipChain(Image top, bool srgb) {
    std::vector<Image> out;
    out.push_back(std::move(top));
    while (out.back().w > 1 || out.back().h > 1) {
        const Image& s = out.back();
        Image d;
        d.w = std::max(1, s.w / 2); d.h = std::max(1, s.h / 2);
        d.px.resize((size_t)d.w * d.h * 4);
        for (int y = 0; y < d.h; ++y)
            for (int x = 0; x < d.w; ++x)
                for (int k = 0; k < 4; ++k) {
                    const int x0 = std::min(s.w - 1, x * 2), x1 = std::min(s.w - 1, x * 2 + 1);
                    const int y0 = std::min(s.h - 1, y * 2), y1 = std::min(s.h - 1, y * 2 + 1);
                    const float a = s.px[((size_t)y0 * s.w + x0) * 4 + k], b = s.px[((size_t)y0 * s.w + x1) * 4 + k];
                    const float c = s.px[((size_t)y1 * s.w + x0) * 4 + k], e = s.px[((size_t)y1 * s.w + x1) * 4 + k];
                    float v;
                    // Squared is close enough to linear light for a mip of grey stone.
                    if (srgb && k < 3) v = std::sqrt((a * a + b * b + c * c + e * e) * 0.25f);
                    else v = (a + b + c + e) * 0.25f;
                    d.px[((size_t)y * d.w + x) * 4 + k] = (uint8_t)(v + 0.5f);
                }
        out.push_back(std::move(d));
    }
    return out;
}

enum class Bc { Color, TwoChannel, OneChannel };     // BC3, BC5, BC4
int blockBytes(Bc f) { return f == Bc::OneChannel ? 8 : 16; }

std::vector<uint8_t> compress(const Image& im, Bc f) {
    const int bw = std::max(1, (im.w + 3) / 4), bh = std::max(1, (im.h + 3) / 4);
    std::vector<uint8_t> out((size_t)bw * bh * blockBytes(f));
    uint8_t blk[64];
    for (int by = 0; by < bh; ++by)
        for (int bx = 0; bx < bw; ++bx) {
            for (int j = 0; j < 4; ++j)
                for (int i = 0; i < 4; ++i) {
                    const int x = std::min(im.w - 1, bx * 4 + i), y = std::min(im.h - 1, by * 4 + j);
                    memcpy(blk + (j * 4 + i) * 4, &im.px[((size_t)y * im.w + x) * 4], 4);
                }
            uint8_t* d = &out[((size_t)by * bw + bx) * blockBytes(f)];
            if (f == Bc::Color)           { encodeBC4(blk + 3, 4, d); encodeBC1(blk, d + 8); }
            else if (f == Bc::TwoChannel) { encodeBC4(blk, 4, d); encodeBC4(blk + 1, 4, d + 8); }
            else                          encodeBC4(blk, 4, d);
        }
    return out;
}

// All mips of all layers, packed for CreateTexture2D.
struct Packed { Bc f; std::vector<std::vector<uint8_t>> data; std::vector<int> pitch; int mips = 0; };

ID3D11ShaderResourceView* uploadArray(ID3D11Device* dev, const Packed& p, int size, int layers, DXGI_FORMAT fmt,
                                      ID3D11Texture2D** tex, float& mb) {
    std::vector<D3D11_SUBRESOURCE_DATA> sd(p.data.size());
    size_t bytes = 0;
    for (size_t i = 0; i < p.data.size(); ++i) {
        sd[i].pSysMem = p.data[i].data();
        sd[i].SysMemPitch = (UINT)p.pitch[i];
        sd[i].SysMemSlicePitch = 0;
        bytes += p.data[i].size();
    }
    D3D11_TEXTURE2D_DESC td = {};
    td.Width = td.Height = (UINT)size;
    td.MipLevels = (UINT)p.mips;
    td.ArraySize = (UINT)layers;
    td.Format = fmt;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_IMMUTABLE;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    if (FAILED(dev->CreateTexture2D(&td, sd.data(), tex))) return nullptr;
    D3D11_SHADER_RESOURCE_VIEW_DESC vd = {};
    vd.Format = fmt;
    vd.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
    vd.Texture2DArray.MipLevels = (UINT)p.mips;
    vd.Texture2DArray.ArraySize = (UINT)layers;
    ID3D11ShaderResourceView* srv = nullptr;
    dev->CreateShaderResourceView(*tex, &vd, &srv);
    mb += (float)bytes / 1048576.0f;
    return srv;
}

ID3D11ShaderResourceView* upload2D(ID3D11Device* dev, const std::vector<Image>& mips, DXGI_FORMAT fmt, int bpp, ID3D11Texture2D** tex) {
    std::vector<D3D11_SUBRESOURCE_DATA> sd(mips.size());
    std::vector<std::vector<uint8_t>> narrow(mips.size());
    for (size_t i = 0; i < mips.size(); ++i) {
        if (bpp == 4) sd[i].pSysMem = mips[i].px.data();
        else {
            narrow[i].resize((size_t)mips[i].w * mips[i].h);
            for (size_t k = 0; k < narrow[i].size(); ++k) narrow[i][k] = mips[i].px[k * 4];
            sd[i].pSysMem = narrow[i].data();
        }
        sd[i].SysMemPitch = (UINT)(mips[i].w * bpp);
        sd[i].SysMemSlicePitch = 0;
    }
    D3D11_TEXTURE2D_DESC td = {};
    td.Width = (UINT)mips[0].w; td.Height = (UINT)mips[0].h;
    td.MipLevels = (UINT)mips.size(); td.ArraySize = 1;
    td.Format = fmt;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_IMMUTABLE;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    ID3D11ShaderResourceView* srv = nullptr;
    if (FAILED(dev->CreateTexture2D(&td, sd.data(), tex))) return nullptr;
    dev->CreateShaderResourceView(*tex, nullptr, &srv);
    return srv;
}

ID3D11Buffer* makeBuffer(ID3D11Device* dev, const void* data, size_t bytes, UINT bind, UINT misc = 0, UINT stride = 0) {
    D3D11_BUFFER_DESC bd = {};
    bd.ByteWidth = (UINT)bytes;
    bd.Usage = D3D11_USAGE_IMMUTABLE;
    bd.BindFlags = bind;
    bd.MiscFlags = misc;
    bd.StructureByteStride = stride;
    D3D11_SUBRESOURCE_DATA sd = {};
    sd.pSysMem = data;
    ID3D11Buffer* b = nullptr;
    dev->CreateBuffer(&bd, &sd, &b);
    return b;
}

struct CBRoadGPU {
    float grid[4];
    float gridDim[4];
    float ctl[4];
    float tile[20][4];
};

const D3D11_INPUT_ELEMENT_DESC kRoadInput[] = {
    { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0,  0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    { "NORMAL",   0, DXGI_FORMAT_R8G8B8A8_SNORM,  0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    { "TANGENT",  0, DXGI_FORMAT_R8G8B8A8_SNORM,  0, 16, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,    0, 20, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    { "TEXCOORD", 1, DXGI_FORMAT_R32G32_FLOAT,    0, 28, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    { "TEXCOORD", 2, DXGI_FORMAT_R32G32_FLOAT,    0, 36, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    { "TEXCOORD", 3, DXGI_FORMAT_R8G8B8A8_UINT,   0, 44, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    { "TEXCOORD", 4, DXGI_FORMAT_R32_FLOAT,       0, 48, D3D11_INPUT_PER_VERTEX_DATA, 0 },
};

// ---- tiling noise ------------------------------------------------------------
float latticeNoise(float x, float y, int period, uint32_t seed) {
    const int xi = (int)std::floor(x), yi = (int)std::floor(y);
    const float fx = x - xi, fy = y - yi;
    const float u = fx * fx * fx * (fx * (fx * 6 - 15) + 10), v = fy * fy * fy * (fy * (fy * 6 - 15) + 10);
    auto g = [&](int i, int j) {
        const uint32_t cx = (uint32_t)((xi + i) % period), cy = (uint32_t)((yi + j) % period);
        uint32_t h = cx * 374761393u + cy * 668265263u + seed * 2147483647u;
        h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; h *= 2246822519u; h ^= h >> 13;
        const float a = (float)(h & 0xffff) * (TWO_PI / 65536.0f);
        return std::cos(a) * (fx - i) + std::sin(a) * (fy - j);
    };
    return lerpf(lerpf(g(0, 0), g(1, 0), u), lerpf(g(0, 1), g(1, 1), u), v);
}

} // namespace

// ================================= load ======================================
bool RoadsVisual::loadTiles(Renderer& r, const std::string& root, std::string& error) {
    const double t0 = nowMs();
    struct Src { PngImage col, nrm, rgh, ao, met, dsp; std::string err; };
    std::vector<Src> src((size_t)kLayerCount);
    static const char* const kMap[6] = { "_Color.png", "_NormalDX.png", "_Roughness.png", "_AmbientOcclusion.png", "_Metallic.png", "_Displacement.png" };
    parallel(kLayerCount * 6, [&](int j) {
        Src& s = src[(size_t)(j / 6)];
        PngImage* dst[6] = { &s.col, &s.nrm, &s.rgh, &s.ao, &s.met, &s.dsp };
        const std::string name = kLayers[j / 6].name;
        std::string e;
        loadPng(root + "\\" + name + "\\" + name + kMap[j % 6], *dst[j % 6], e);
    });
    for (int i = 0; i < kLayerCount; ++i) {
        const Src& s = src[(size_t)i];
        for (const PngImage* im : { &s.col, &s.nrm, &s.rgh, &s.ao, &s.met, &s.dsp })
            if (im->width != kTileSize || im->height != kTileSize) {
                error = "roads: " + root + "\\" + kLayers[i].name + " is incomplete (run tools/city_roads)";
                return false;
            }
    }
    const double t1 = nowMs();
    m_stats.decodeMs = (float)(t1 - t0);

    const Bc fmt[4] = { Bc::Color, Bc::TwoChannel, Bc::TwoChannel, Bc::OneChannel };
    Packed pk[4];
    int mips = 1;
    while ((kTileSize >> mips) > 0) ++mips;
    for (int k = 0; k < 4; ++k) {
        pk[k].f = fmt[k];
        pk[k].mips = mips;
        pk[k].data.resize((size_t)kLayerCount * mips);
        pk[k].pitch.resize((size_t)kLayerCount * mips);
    }
    parallel(kLayerCount * 4, [&](int j) {
        const int layer = j / 4, k = j % 4;
        const Src& s = src[(size_t)layer];
        Image im;
        im.w = im.h = kTileSize;
        im.px.resize((size_t)kTileSize * kTileSize * 4);
        for (size_t i = 0; i < (size_t)kTileSize * kTileSize; ++i) {
            uint8_t* d = &im.px[i * 4];
            const size_t o = i * 4;
            switch (k) {
            case 0: d[0] = s.col.rgba[o]; d[1] = s.col.rgba[o + 1]; d[2] = s.col.rgba[o + 2]; d[3] = s.dsp.rgba[o]; break;
            case 1: d[0] = s.nrm.rgba[o]; d[1] = s.nrm.rgba[o + 1]; d[2] = d[3] = 0; break;
            case 2: d[0] = s.rgh.rgba[o]; d[1] = s.ao.rgba[o]; d[2] = d[3] = 0; break;
            default: d[0] = s.met.rgba[o]; d[1] = d[2] = d[3] = 0; break;
            }
        }
        const std::vector<Image> chain = mipChain(std::move(im), k == 0);
        for (int m = 0; m < mips; ++m) {
            const size_t at = (size_t)layer * mips + m;
            pk[k].data[at] = compress(chain[(size_t)m], fmt[k]);
            pk[k].pitch[at] = std::max(1, (chain[(size_t)m].w + 3) / 4) * blockBytes(fmt[k]);
        }
    });
    m_stats.encodeMs = (float)(nowMs() - t1);

    const DXGI_FORMAT dx[4] = { DXGI_FORMAT_BC3_UNORM_SRGB, DXGI_FORMAT_BC5_UNORM, DXGI_FORMAT_BC5_UNORM, DXGI_FORMAT_BC4_UNORM };
    for (int k = 0; k < 4; ++k) {
        m_srv[k] = uploadArray(r.device(), pk[k], kTileSize, kLayerCount, dx[k], &m_tex[k], m_stats.textureMB);
        if (!m_srv[k]) { error = "roads: texture array creation failed"; return false; }
    }

    PngImage sym;
    if (!loadPng(root + "\\symbols\\symbols_Mask.png", sym, error)) return false;
    Image im;
    im.w = sym.width; im.h = sym.height; im.px = sym.rgba;
    m_symbolSRV = upload2D(r.device(), mipChain(std::move(im), false), DXGI_FORMAT_R8_UNORM, 1, &m_symbolTex);
    return m_symbolSRV != nullptr;
}

bool RoadsVisual::buildNoise(ID3D11Device* dev) {
    const int N = 512;
    Image im;
    im.w = im.h = N;
    im.px.resize((size_t)N * N * 4);
    std::vector<float> f((size_t)N * N * 4);
    parallel(N, [&](int y) {
        for (int x = 0; x < N; ++x)
            for (int k = 0; k < 4; ++k) {
                float s = 0.0f, a = 1.0f;
                int fr = 4;
                for (int o = 0; o < 6; ++o) {
                    s += a * latticeNoise((float)x / N * fr, (float)y / N * fr, fr, (uint32_t)(k * 101 + o * 7 + 3));
                    a *= 0.56f;
                    fr *= 2;
                }
                f[((size_t)y * N + x) * 4 + k] = s;
            }
    });
    for (int k = 0; k < 4; ++k) {
        double m = 0, v = 0;
        for (size_t i = 0; i < (size_t)N * N; ++i) m += f[i * 4 + k];
        m /= (double)N * N;
        for (size_t i = 0; i < (size_t)N * N; ++i) v += (f[i * 4 + k] - m) * (f[i * 4 + k] - m);
        const float sd = (float)std::sqrt(v / ((double)N * N));
        for (size_t i = 0; i < (size_t)N * N; ++i)
            im.px[i * 4 + k] = (uint8_t)clampf((0.5f + (f[i * 4 + k] - (float)m) / sd * 0.18f) * 255.0f, 0.0f, 255.0f);
    }
    m_noiseSRV = upload2D(dev, mipChain(std::move(im), false), DXGI_FORMAT_R8G8B8A8_UNORM, 4, &m_noiseTex);
    return m_noiseSRV != nullptr;
}

bool RoadsVisual::buildBuffers(ID3D11Device* dev) {
    const RoadsLayout& L = m_layout;
    m_mesh.vb = makeBuffer(dev, L.verts.data(), L.verts.size() * sizeof(RoadVertex), D3D11_BIND_VERTEX_BUFFER);
    m_mesh.ib = makeBuffer(dev, L.idx.data(), L.idx.size() * sizeof(uint32_t), D3D11_BIND_INDEX_BUFFER);
    m_mesh.indexCount = (uint32_t)L.idx.size();
    m_mesh.stride = sizeof(RoadVertex);

    m_decalBuf = makeBuffer(dev, L.decals.data(), L.decals.size() * sizeof(RoadDecal), D3D11_BIND_SHADER_RESOURCE,
                            D3D11_RESOURCE_MISC_BUFFER_STRUCTURED, sizeof(RoadDecal));
    if (m_decalBuf) dev->CreateShaderResourceView(m_decalBuf, nullptr, &m_decalSRV);
    auto typed = [&](const std::vector<uint32_t>& v, ID3D11Buffer** b, ID3D11ShaderResourceView** s) {
        *b = makeBuffer(dev, v.data(), v.size() * 4, D3D11_BIND_SHADER_RESOURCE);
        D3D11_SHADER_RESOURCE_VIEW_DESC vd = {};
        vd.Format = DXGI_FORMAT_R32_UINT;
        vd.ViewDimension = D3D11_SRV_DIMENSION_BUFFER;
        vd.Buffer.NumElements = (UINT)v.size();
        if (*b) dev->CreateShaderResourceView(*b, &vd, s);
    };
    typed(L.cells, &m_cellBuf, &m_cellSRV);
    typed(L.cellIndex, &m_indexBuf, &m_indexSRV);

    Image im;
    im.w = L.ctlW; im.h = L.ctlH; im.px = L.control;
    std::vector<Image> one;
    one.push_back(std::move(im));
    m_controlSRV = upload2D(dev, one, DXGI_FORMAT_R8G8B8A8_UNORM, 4, &m_controlTex);

    CBRoadGPU cb = {};
    cb.grid[0] = L.gridX; cb.grid[1] = L.gridZ; cb.grid[2] = 1.0f / L.gridCell; cb.grid[3] = RoadsLayout::kLidY;
    cb.gridDim[0] = (float)L.gridW; cb.gridDim[1] = (float)L.gridH; cb.gridDim[2] = RoadsLayout::kKerbTop;
    cb.ctl[0] = L.ctlX; cb.ctl[1] = L.ctlZ;
    cb.ctl[2] = 1.0f / ((float)L.ctlW * L.ctlTexel); cb.ctl[3] = 1.0f / ((float)L.ctlH * L.ctlTexel);
    for (int i = 0; i < kLayerCount; ++i) {
        cb.tile[i][0] = 1.0f / kLayers[i].metres;
        cb.tile[i][1] = kLayers[i].zmax - kLayers[i].zmin;
        cb.tile[i][2] = kLayers[i].zmin;
    }
    m_cb = makeBuffer(dev, &cb, sizeof(cb), D3D11_BIND_CONSTANT_BUFFER);

    D3D11_SAMPLER_DESC sd = {};
    sd.Filter = D3D11_FILTER_ANISOTROPIC;
    sd.MaxAnisotropy = 8;
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
    sd.MaxLOD = D3D11_FLOAT32_MAX;
    sd.MipLODBias = -0.35f;
    dev->CreateSamplerState(&sd, &m_wrap);
    sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sd.MaxAnisotropy = 1;
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sd.MipLODBias = 0.0f;
    dev->CreateSamplerState(&sd, &m_clamp);
    return m_mesh.vb && m_mesh.ib && m_decalSRV && m_cellSRV && m_indexSRV && m_controlSRV && m_cb && m_wrap && m_clamp;
}

bool RoadsVisual::reloadShaders(Renderer& r, std::string& error) {
    const std::wstring file = r.shaderDir() + L"road.hlsl";
    GpuProgram scene, pre;
    const UINT n = (UINT)(sizeof(kRoadInput) / sizeof(kRoadInput[0]));
    std::string e0, e1;
    bool ok0 = false, ok1 = false;
    // Two compiles, two cores: the scene program is the slow one.
    std::thread t([&] { ok1 = compileGpuProgram(r.device(), file, "VSRoad", "PSRoadPre", kRoadInput, n, pre, e1); });
    ok0 = compileGpuProgram(r.device(), file, "VSRoad", "PSRoad", kRoadInput, n, scene, e0);
    t.join();
    if (!ok0 || !ok1) {
        error = !ok0 ? e0 : e1;
        scene.release();
        pre.release();
        return false;
    }
    m_progScene.release(); m_progScene = scene;
    m_progPre.release();   m_progPre = pre;
    return true;
}

bool RoadsVisual::init(Renderer& r, const RoadNet& net, const std::vector<RoadPaving>& paving,
                       const std::string& assetRoot, std::string& error) {
    release();
    const double t0 = nowMs();
    m_layout.build(net, paving);
    if (m_layout.idx.empty()) { error = "roads: the network is empty"; return false; }
    m_stats.layoutMs = (float)(nowMs() - t0);
    m_stats.verts = (int)m_layout.verts.size();
    m_stats.tris = (int)m_layout.idx.size() / 3;
    m_stats.decals = (int)m_layout.decals.size();

    std::string shaderError;
    bool shaderOk = false;
    double shaderMs = 0.0;
    std::thread sh([&] {
        const double s0 = nowMs();
        shaderOk = reloadShaders(r, shaderError);
        shaderMs = nowMs() - s0;
    });
    const std::string root = assetRoot + "\\city\\roads";
    const bool ok = loadTiles(r, root, error) && buildNoise(r.device()) && buildBuffers(r.device());
    sh.join();
    m_stats.shaderMs = (float)shaderMs;
    if (!shaderOk) error = shaderError;
    if (!ok || !shaderOk) { release(); return false; }
    return true;
}

void RoadsVisual::release() {
    m_mesh.release();
    m_progScene.release();
    m_progPre.release();
    for (int k = 0; k < 4; ++k) { drop(m_srv[k]); drop(m_tex[k]); }
    drop(m_controlSRV); drop(m_controlTex);
    drop(m_noiseSRV);   drop(m_noiseTex);
    drop(m_symbolSRV);  drop(m_symbolTex);
    drop(m_decalSRV);   drop(m_decalBuf);
    drop(m_cellSRV);    drop(m_cellBuf);
    drop(m_indexSRV);   drop(m_indexBuf);
    drop(m_cb); drop(m_wrap); drop(m_clamp);
    m_layout.clear();
    m_stats = Stats();
}

// ================================= draw ======================================
void RoadsVisual::drawSurface(Renderer& r, bool depthOnly) const {
    if (!m_mesh.vb) return;
    // Flat ground casts nothing into a cascade.
    if (depthOnly && !r.inDepthPrepass()) return;
    ID3D11DeviceContext* ctx = r.context();

    ID3D11ShaderResourceView* srv[10] = { m_srv[0], m_srv[1], m_srv[2], m_srv[3], m_controlSRV, m_noiseSRV, m_symbolSRV, m_decalSRV, m_cellSRV, m_indexSRV };
    ctx->PSSetShaderResources(40, 10, srv);
    ID3D11SamplerState* smp[2] = { m_wrap, m_clamp };
    ctx->PSSetSamplers(10, 2, smp);
    ctx->VSSetConstantBuffers(12, 1, &m_cb);
    ctx->PSSetConstantBuffers(12, 1, &m_cb);

    const GpuProgram& p = depthOnly ? m_progPre : m_progScene;
    UINT stride = m_mesh.stride, offset = 0;
    ctx->IASetInputLayout(p.il);
    ctx->IASetVertexBuffers(0, 1, &m_mesh.vb, &stride, &offset);
    ctx->IASetIndexBuffer(m_mesh.ib, DXGI_FORMAT_R32_UINT, 0);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx->VSSetShader(p.vs, nullptr, 0);
    ctx->PSSetShader(p.ps, nullptr, 0);
    ctx->DrawIndexed(m_mesh.indexCount, 0, 0);
}

void RoadsVisual::drawSignals(Renderer&, const RoadNet&, bool) const {
}

} // namespace pm
