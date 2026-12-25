// =============================================================================
//  RoadsVisual.cpp - loading the painted sets, and drawing the street with them.
//
//  The tiles are PNG on disk and block compressed in memory. The encoder is the
//  plain range fit - noise like asphalt forgives it - and it runs on every core,
//  so the whole set costs about what decoding the PNGs does.
// =============================================================================
#include "RoadsVisual.h"
#include "../render/BlockCompress.h"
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

template <class T> void drop(T*& p) { if (p) { p->release(); p = nullptr; } }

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

// All mips of all layers, in createTextureMips' order.
struct Packed { Bc f; std::vector<std::vector<uint8_t>> data; int mips = 0; };

gpu::Texture* uploadArray(gpu::Device* dev, const Packed& p, int size, int layers, VkFormat fmt, float& mb) {
    std::vector<const void*> data;
    size_t bytes = 0;
    for (const std::vector<uint8_t>& d : p.data) { data.push_back(d.data()); bytes += d.size(); }
    gpu::TextureDesc td;
    td.width = td.height = (uint32_t)size;
    td.layers = (uint32_t)layers;
    td.mips = (uint32_t)p.mips;
    td.format = fmt;
    mb += (float)bytes / 1048576.0f;
    return dev->createTextureMips(td, data.data());
}

gpu::Texture* upload2D(gpu::Device* dev, const std::vector<Image>& mips, bool oneChannel) {
    std::vector<std::vector<uint8_t>> narrow(mips.size());
    std::vector<const void*> data;
    for (size_t i = 0; i < mips.size(); ++i) {
        if (oneChannel) {
            narrow[i].resize((size_t)mips[i].w * mips[i].h);
            for (size_t k = 0; k < narrow[i].size(); ++k) narrow[i][k] = mips[i].px[k * 4];
        }
        data.push_back(oneChannel ? narrow[i].data() : mips[i].px.data());
    }
    gpu::TextureDesc td;
    td.width = (uint32_t)mips[0].w; td.height = (uint32_t)mips[0].h;
    td.mips = (uint32_t)mips.size();
    td.format = oneChannel ? VK_FORMAT_R8_UNORM : VK_FORMAT_R8G8B8A8_UNORM;
    return dev->createTextureMips(td, data.data());
}

// Words laid out in rows of kTableWidth texels, for Load() by index. The rows
// are mirrored in shaders/road.hlsl.
constexpr uint32_t kTableWidth = 1536;           // whole decals, three texels each, to a row
gpu::Texture* uploadTable(gpu::Device* dev, const void* data, size_t bytes, VkFormat fmt, size_t texel) {
    const size_t row = (size_t)kTableWidth * texel, rows = std::max<size_t>(1, (bytes + row - 1) / row);
    std::vector<uint8_t> px(rows * row, 0);
    if (bytes) memcpy(px.data(), data, bytes);
    gpu::TextureDesc td;
    td.width = kTableWidth; td.height = (uint32_t)rows;
    td.format = fmt;
    const void* p = px.data();
    return dev->createTexture(td, &p);
}

struct CBRoadGPU {
    float grid[4];
    float gridDim[4];
    float ctl[4];
    float tile[20][4];
};

const gpu::VertexElement kRoadInput[] = {
    { "POSITION", 0, VK_FORMAT_R32G32B32_SFLOAT,  0 },
    { "NORMAL",   0, VK_FORMAT_R8G8B8A8_SNORM,   12 },
    { "TANGENT",  0, VK_FORMAT_R8G8B8A8_SNORM,   16 },
    { "TEXCOORD", 0, VK_FORMAT_R32G32_SFLOAT,    20 },
    { "TEXCOORD", 1, VK_FORMAT_R32G32_SFLOAT,    28 },
    { "TEXCOORD", 2, VK_FORMAT_R32G32_SFLOAT,    36 },
    { "TEXCOORD", 3, VK_FORMAT_R8G8B8A8_UINT,    44 },
    { "TEXCOORD", 4, VK_FORMAT_R32_SFLOAT,       48 },
};
static_assert(sizeof(RoadVertex) == 52 && sizeof(RoadDecal) == 48, "read by shaders/road.hlsl as they are");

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
    std::vector<std::string> path;
    for (int j = 0; j < kLayerCount * 6; ++j) path.push_back(root + "\\" + kLayers[j / 6].name + "\\" + kLayers[j / 6].name + kMap[j % 6]);

    const Bc fmt[4] = { Bc::Color, Bc::TwoChannel, Bc::TwoChannel, Bc::OneChannel };
    Packed pk[4];
    int mips = 1;
    while ((kTileSize >> mips) > 0) ++mips;
    for (int k = 0; k < 4; ++k) {
        pk[k].f = fmt[k];
        pk[k].mips = mips;
        pk[k].data.resize((size_t)kLayerCount * mips);
    }
    // An image to a layer and map, as bc::readCache keeps them.
    const std::string cache = root + "\\roads.cache";
    const uint64_t key = bc::stampFiles(path);
    std::vector<bc::Encoded> kept;
    bool hit = bc::readCache(cache, key, kept) && kept.size() == (size_t)kLayerCount * 4;
    for (const bc::Encoded& i : kept) hit = hit && i.w == kTileSize && i.h == kTileSize && i.mips.size() == (size_t)mips;
    if (hit) {
        for (size_t j = 0; j < kept.size(); ++j)
            for (int m = 0; m < mips; ++m) pk[j % 4].data[(j / 4) * mips + m] = std::move(kept[j].mips[(size_t)m]);
        m_stats.decodeMs = (float)(nowMs() - t0);
    } else {
        parallel(kLayerCount * 6, [&](int j) {
            Src& s = src[(size_t)(j / 6)];
            PngImage* dst[6] = { &s.col, &s.nrm, &s.rgh, &s.ao, &s.met, &s.dsp };
            std::string e;
            loadPng(path[(size_t)j], *dst[j % 6], e);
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
            }
        });
        m_stats.encodeMs = (float)(nowMs() - t1);

        kept.assign((size_t)kLayerCount * 4, bc::Encoded{ kTileSize, kTileSize, {} });
        for (size_t j = 0; j < kept.size(); ++j)
            for (int m = 0; m < mips; ++m) kept[j].mips.push_back(pk[j % 4].data[(j / 4) * mips + m]);
        bc::writeCache(cache, key, kept);
    }

    const VkFormat vk[4] = { VK_FORMAT_BC3_SRGB_BLOCK, VK_FORMAT_BC5_UNORM_BLOCK, VK_FORMAT_BC5_UNORM_BLOCK, VK_FORMAT_BC4_UNORM_BLOCK };
    for (int k = 0; k < 4; ++k) {
        m_tex[k] = uploadArray(r.device(), pk[k], kTileSize, kLayerCount, vk[k], m_stats.textureMB);
        if (!m_tex[k]) { error = "roads: texture array creation failed"; return false; }
    }

    PngImage sym;
    if (!loadPng(root + "\\symbols\\symbols_Mask.png", sym, error)) return false;
    Image im;
    im.w = sym.width; im.h = sym.height; im.px = sym.rgba;
    m_symbols = upload2D(r.device(), mipChain(std::move(im), false), true);
    if (!m_symbols) error = "roads: symbol sheet upload failed";
    return m_symbols != nullptr;
}

bool RoadsVisual::buildNoise(gpu::Device* dev) {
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
    m_noise = upload2D(dev, mipChain(std::move(im), false), false);
    return m_noise != nullptr;
}

bool RoadsVisual::buildBuffers(gpu::Device* dev) {
    const RoadsLayout& L = m_layout;
    m_mesh.vb = dev->createBuffer(L.verts.size() * sizeof(RoadVertex), gpu::BufVertex, L.verts.data());
    m_mesh.ib = dev->createBuffer(L.idx.size() * sizeof(uint32_t), gpu::BufIndex, L.idx.data());
    m_mesh.indexCount = (uint32_t)L.idx.size();
    m_mesh.stride = sizeof(RoadVertex);

    m_decals = uploadTable(dev, L.decals.data(), L.decals.size() * sizeof(RoadDecal), VK_FORMAT_R32G32B32A32_UINT, 16);
    m_cellIndex = uploadTable(dev, L.cellIndex.data(), L.cellIndex.size() * 4, VK_FORMAT_R32_UINT, 4);
    gpu::TextureDesc td;
    td.width = (uint32_t)L.gridW; td.height = (uint32_t)L.gridH;
    td.format = VK_FORMAT_R32_UINT;
    const void* cells = L.cells.data();
    m_cells = dev->createTexture(td, &cells);
    td.width = (uint32_t)L.ctlW; td.height = (uint32_t)L.ctlH;
    td.format = VK_FORMAT_R8G8B8A8_UNORM;
    const void* control = L.control.data();
    m_control = dev->createTexture(td, &control);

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
    m_cb = dev->createConstantBuffer(sizeof(cb));
    m_cb->update(&cb, sizeof(cb));

    gpu::SamplerDesc sd;
    sd.anisotropy = 8.0f;
    sd.address = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    sd.mipBias = -0.35f;
    m_wrap = dev->sampler(sd);
    m_clamp = dev->sampler(gpu::SamplerDesc());
    return m_mesh.vb && m_mesh.ib && m_decals && m_cells && m_cellIndex && m_control;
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

    if (m_prog < 0) {
        ShaderProgramDesc d;
        d.file = L"road.hlsl";
        d.vsScene = d.vsPrepass = "VSRoad";
        d.psScene = "PSRoad"; d.psPrepass = "PSRoadPre";
        d.vsShadow = nullptr;                    // flat ground casts nothing
        d.layout = kRoadInput;
        d.layoutCount = (uint32_t)(sizeof(kRoadInput) / sizeof(kRoadInput[0]));
        m_prog = r.registerProgram(d);
        if (m_prog < 0) { error = r.lastError(); release(); return false; }
    }
    if (!loadTiles(r, assetRoot + "\\city\\roads", error)) { release(); return false; }
    if (!buildNoise(r.device()) || !buildBuffers(r.device())) { error = "roads: upload failed"; release(); return false; }
    return true;
}

void RoadsVisual::release() {
    m_mesh.release();
    for (gpu::Texture*& t : m_tex) drop(t);
    drop(m_control); drop(m_noise); drop(m_symbols);
    drop(m_decals); drop(m_cells); drop(m_cellIndex);
    drop(m_cb);
    m_layout.clear();
    m_stats = Stats();
}

// ================================= draw ======================================
void RoadsVisual::draw(Renderer& r) const {
    if (!m_mesh.vb) return;
    if (r.pass() == RenderPass::Rays) {
        gpu::RayDraw d;
        d.vb = m_mesh.vb; d.ib = m_mesh.ib; d.stride = m_mesh.stride; d.count = m_mesh.indexCount;
        d.rec.format = (uint32_t)gpu::RayFormat::Road;
        d.rec.tex[0] = r.rayTexture(m_tex[0]->srv());
        r.addRay(d);
        return;
    }
    if (!r.bindProgram(m_prog)) return;
    gpu::Device* dev = r.device();
    gpu::Texture* const t[10] = { m_tex[0], m_tex[1], m_tex[2], m_tex[3], m_control, m_noise, m_symbols, m_decals, m_cells, m_cellIndex };
    for (int i = 0; i < 10; ++i) dev->setTexture(10 + i, t[i]->srv());
    dev->setSampler(4, m_wrap);
    dev->setSampler(5, m_clamp);
    dev->setCB(11, m_cb);
    dev->setVertexBuffer(m_mesh.vb, m_mesh.stride);
    dev->setIndexBuffer(m_mesh.ib);
    dev->drawIndexed(m_mesh.indexCount);
    r.endProgram();
}

} // namespace pm
