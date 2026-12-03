#include "Textures.h"
#include "../core/Math.h"
#include <cmath>
#include <algorithm>

namespace pm {

float detailTilesPerMetre(Detail d) {
    switch (d) {
        case Detail::Skin:     return 70.0f;   // pores
        case Detail::Cloth:    return 26.0f;   // a cotton weave is ~1 mm
        case Detail::Denim:    return 18.0f;
        case Detail::Leather:  return 14.0f;
        case Detail::Hair:     return 30.0f;
        case Detail::Concrete: return 2.2f;
        default:               return 1.6f;    // ground
    }
}

// ----------------------------------------------------------------- noise ----
// Everything below is built on one hash. Tiling matters more than quality here:
// a seam in a detail map repeated twenty times across a shirt is obvious, so
// every generator wraps its coordinates at the texture size.
static float hash2(int x, int y, int seed) {
    uint32_t h = (uint32_t)(x * 374761393) + (uint32_t)(y * 668265263) + (uint32_t)seed * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (float)((h ^ (h >> 16)) & 0xFFFFFF) / (float)0xFFFFFF;
}

static float smoothf(float t) { return t * t * (3.0f - 2.0f * t); }

// Value noise on a lattice of `period` cells, wrapping so the result tiles.
// Separate periods per axis, because hair is the one material whose structure
// is fast in one direction and slow in the other - strands, not a field.
static float valueNoise(float x, float y, int px, int py, int seed) {
    float fx = x * px, fy = y * py;
    int x0 = (int)std::floor(fx), y0 = (int)std::floor(fy);
    float tx = smoothf(fx - x0), ty = smoothf(fy - y0);
    auto at = [&](int i, int j) {
        return hash2(((i % px) + px) % px, ((j % py) + py) % py, seed);
    };
    float a = at(x0, y0),     b = at(x0 + 1, y0);
    float c = at(x0, y0 + 1), d = at(x0 + 1, y0 + 1);
    return (a + (b - a) * tx) + ((c + (d - c) * tx) - (a + (b - a) * tx)) * ty;
}

static float fbm2(float x, float y, int px, int py, int octaves, int seed) {
    float sum = 0.0f, amp = 0.5f, norm = 0.0f;
    for (int o = 0; o < octaves; ++o) {
        sum += valueNoise(x, y, px, py, seed + o * 17) * amp;
        norm += amp;
        amp *= 0.5f;
        px *= 2; py *= 2;
    }
    return sum / std::max(norm, 1e-5f);
}

static float fbm(float x, float y, int basePeriod, int octaves, int seed) {
    return fbm2(x, y, basePeriod, basePeriod, octaves, seed);
}

// Tiling Worley: distance to the nearest of one feature point per cell.
static float worley(float x, float y, int period, int seed, float& second) {
    float fx = x * period, fy = y * period;
    int x0 = (int)std::floor(fx), y0 = (int)std::floor(fy);
    float best = 1e9f, next = 1e9f;
    for (int j = -1; j <= 1; ++j)
        for (int i = -1; i <= 1; ++i) {
            int cx = x0 + i, cy = y0 + j;
            int wx = ((cx % period) + period) % period;
            int wy = ((cy % period) + period) % period;
            float px = cx + hash2(wx, wy, seed);
            float py = cy + hash2(wx, wy, seed + 991);
            float dx = px - fx, dy = py - fy;
            float d = std::sqrt(dx * dx + dy * dy);
            if (d < best) { next = best; best = d; }
            else if (d < next) { next = d; }
        }
    second = next;
    return best;
}

// ------------------------------------------------------------- materials ----
// Each generator returns a height in 0..1 plus how much the surface roughens
// and how deep the cavity is at that point.
struct Sample { float height; float rough; float cavity; };

static Sample sampleSkin(float u, float v) {
    // Pores: small dimples, never a bump. Plus a much broader wrinkle field, so
    // the highlight breaks up instead of sliding across a perfect sphere.
    float second;
    float pores = worley(u, v, 40, 11, second);
    float dimple = 1.0f - std::exp(-pores * 9.0f);
    float broad = fbm(u, v, 5, 3, 5);

    Sample s;
    s.height = dimple * 0.75f + broad * 0.25f;
    s.rough  = 0.5f + (1.0f - dimple) * 0.16f;     // pores read wetter, not drier
    s.cavity = 0.82f + dimple * 0.18f;
    return s;
}

static Sample sampleWeave(float u, float v, float threads, float skew, float grain) {
    // A plain weave is two thread sets crossing; what makes it read as fabric
    // is that the one on top alternates every cell, so the highlight is a grid
    // of short strokes and not a lattice of dots.
    float su = u + v * skew;
    float cu = su * threads, cv = v * threads;
    int ci = (int)std::floor(cu), cj = (int)std::floor(cv);
    float fu = cu - ci, fv = cv - cj;

    bool warpOnTop = ((ci + cj) & 1) == 0;
    float warp = std::sin(fu * 3.14159265f);        // rounded thread cross-section
    float weft = std::sin(fv * 3.14159265f);
    float h = warpOnTop ? (warp * 0.75f + weft * 0.25f) : (weft * 0.75f + warp * 0.25f);

    float fuzz = fbm(u, v, 48, 3, 23);
    Sample s;
    s.height = h * 0.8f + fuzz * grain;
    s.rough  = 0.5f + (1.0f - h) * 0.10f + (fuzz - 0.5f) * 0.10f;
    s.cavity = 0.62f + h * 0.38f;                   // the gaps between threads
    return s;
}

static Sample sampleLeather(float u, float v) {
    float second;
    float d = worley(u, v, 11, 77, second);
    float crack = second - d;                        // ridge between cells
    float grain = fbm(u, v, 24, 3, 41);

    Sample s;
    float cell = smoothf(std::min(crack * 2.4f, 1.0f));
    s.height = cell * 0.85f + grain * 0.15f;
    s.rough  = 0.5f - cell * 0.12f + (grain - 0.5f) * 0.08f;   // creases are matte
    s.cavity = 0.55f + cell * 0.45f;
    return s;
}

static Sample sampleConcrete(float u, float v) {
    float second;
    float agg = worley(u, v, 9, 131, second);
    float pits = fbm(u, v, 32, 4, 57);

    Sample s;
    s.height = (1.0f - std::exp(-agg * 3.0f)) * 0.55f + pits * 0.45f;
    s.rough  = 0.5f + (pits - 0.5f) * 0.22f;
    s.cavity = 0.70f + s.height * 0.30f;
    return s;
}

static Sample sampleGround(float u, float v) {
    float coarse = fbm(u, v, 6, 4, 83);
    float fine   = fbm(u, v, 40, 3, 97);

    Sample s;
    s.height = coarse * 0.7f + fine * 0.3f;
    s.rough  = 0.5f + (fine - 0.5f) * 0.18f;
    s.cavity = 0.72f + s.height * 0.28f;
    return s;
}

static Sample sampleHair(float u, float v) {
    // Strands: fast across the fibres, slow along them. That anisotropy is the
    // whole point - an isotropic noise on a head reads as dirt, not hair.
    float strand = fbm2(u, v, 72, 5, 3, 151);
    float fine   = fbm2(u, v, 144, 9, 2, 167);

    Sample s;
    s.height = strand * 0.72f + fine * 0.28f;
    s.rough  = 0.5f - (s.height - 0.5f) * 0.20f;    // the raised fibres catch light
    s.cavity = 0.58f + s.height * 0.42f;
    return s;
}

static Sample sampleSlice(Detail d, float u, float v) {
    switch (d) {
        case Detail::Skin:     return sampleSkin(u, v);
        case Detail::Cloth:    return sampleWeave(u, v, 26.0f, 0.0f,  0.18f);
        case Detail::Denim:    return sampleWeave(u, v, 20.0f, 0.55f, 0.26f);  // twill: skewed
        case Detail::Leather:  return sampleLeather(u, v);
        case Detail::Hair:     return sampleHair(u, v);
        case Detail::Concrete: return sampleConcrete(u, v);
        default:               return sampleGround(u, v);
    }
}

// Bump strength per slice, in height units per tile. Skin has to stay tiny or
// a face turns into a golf ball; concrete can take a lot.
static float sliceRelief(Detail d) {
    switch (d) {
        case Detail::Skin:     return 0.35f;
        case Detail::Cloth:    return 1.10f;
        case Detail::Denim:    return 1.45f;
        case Detail::Leather:  return 1.30f;
        case Detail::Hair:     return 1.05f;
        case Detail::Concrete: return 2.20f;
        default:               return 1.60f;
    }
}

// ---------------------------------------------------------------------------
// Mip 0 of every slice, tightly packed RGBA8 rows, one vector per slice. Only
// mip 0: the rest of the chain is filtered down on the GPU after the upload.
static void generateDetailSlices(int size, std::vector<std::vector<uint8_t>>& pixels) {
    const int slices = (int)Detail::Count;
    const int n = size * size;

    pixels.assign((size_t)slices, std::vector<uint8_t>());

    std::vector<float> height((size_t)n);
    std::vector<Sample> samples((size_t)n);

    for (int s = 0; s < slices; ++s) {
        const Detail d = (Detail)s;
        const float relief = sliceRelief(d);

        for (int y = 0; y < size; ++y)
            for (int x = 0; x < size; ++x) {
                float u = (float)x / (float)size;
                float v = (float)y / (float)size;
                Sample sm = sampleSlice(d, u, v);
                samples[(size_t)y * size + x] = sm;
                height[(size_t)y * size + x] = sm.height;
            }

        pixels[(size_t)s].resize((size_t)n * 4);
        for (int y = 0; y < size; ++y)
            for (int x = 0; x < size; ++x) {
                // Central differences on the wrapped height field. The scale
                // folds in the texel size, so relief stays in height-per-tile
                // and does not change when the map resolution does.
                auto H = [&](int i, int j) {
                    int wx = ((i % size) + size) % size;
                    int wy = ((j % size) + size) % size;
                    return height[(size_t)wy * size + wx];
                };
                float dhdx = (H(x + 1, y) - H(x - 1, y)) * 0.5f * (float)size;
                float dhdy = (H(x, y + 1) - H(x, y - 1)) * 0.5f * (float)size;

                float nx = -dhdx * relief / (float)size;
                float ny = -dhdy * relief / (float)size;
                float nz = 1.0f;
                float inv = 1.0f / std::sqrt(nx * nx + ny * ny + nz * nz);
                nx *= inv; ny *= inv;

                const Sample& sm = samples[(size_t)y * size + x];
                uint8_t* p = &pixels[(size_t)s][((size_t)y * size + x) * 4];
                p[0] = (uint8_t)std::clamp((nx * 0.5f + 0.5f) * 255.0f + 0.5f, 0.0f, 255.0f);
                p[1] = (uint8_t)std::clamp((ny * 0.5f + 0.5f) * 255.0f + 0.5f, 0.0f, 255.0f);
                p[2] = (uint8_t)std::clamp(sm.rough * 255.0f + 0.5f, 0.0f, 255.0f);
                p[3] = (uint8_t)std::clamp(sm.cavity * 255.0f + 0.5f, 0.0f, 255.0f);
            }
    }
}


// =============================================================================
//  Pre-integrated subsurface scattering
//
//  Skin is not opaque. Light goes in, bounces around under the surface and
//  comes back out somewhere else, which is why the terminator on a face is a
//  soft red band rather than the hard grey edge a Lambert term gives - and why
//  a nose lit from behind glows at the rim.
//
//  Doing that per pixel means blurring irradiance across the surface. Penner's
//  insight is that for a LOCALLY SPHERICAL surface the answer only depends on
//  two numbers: N.L, and how tightly the surface curves. So the whole integral
//  can be precomputed into a small table once and read back with one sample.
//  Nothing here depends on the scene, so it is built at startup and never
//  touched again.
// =============================================================================
namespace {

// d'Eon's six Gaussian fit of the classic skin diffusion profile. Variances are
// in millimetres squared, so every distance below is in millimetres. Red
// travels furthest by a wide margin - that is the entire reason the effect
// reads as flesh and not as a blur.
struct SssGaussian { float variance; float w[3]; };
const SssGaussian kSkinProfile[6] = {
    { 0.0064f, { 0.233f, 0.455f, 0.649f } },
    { 0.0484f, { 0.100f, 0.336f, 0.344f } },
    { 0.1870f, { 0.118f, 0.198f, 0.000f } },
    { 0.5670f, { 0.113f, 0.007f, 0.007f } },
    { 1.9900f, { 0.358f, 0.004f, 0.000f } },
    { 7.4100f, { 0.078f, 0.000f, 0.000f } },
};

void diffusionProfile(float rMillimetres, float out[3]) {
    out[0] = out[1] = out[2] = 0.0f;
    const float r2 = rMillimetres * rMillimetres;
    for (const SssGaussian& g : kSkinProfile) {
        const float gauss = std::exp(-r2 / (2.0f * g.variance)) /
                            std::sqrt(2.0f * 3.14159265f * g.variance);
        for (int c = 0; c < 3; ++c) out[c] += g.w[c] * gauss;
    }
}

// The table, RGBA8, size x size: N.L from -1 to 1 across, curvature from zero
// to sssMaxCurvature() down.
void generateSssLut(int size, std::vector<uint8_t>& pixels) {
    pixels.assign((size_t)size * size * 4, 0);

    for (int y = 0; y < size; ++y) {
        // Row 0 is a flat surface: no curvature, so no scattering to integrate
        // and the answer is plain saturate(N.L).
        const float curvature = (float)y / (float)(size - 1) * DetailMaps::sssMaxCurvature();
        const float radiusMm = (curvature > 1e-4f) ? (1000.0f / curvature) : 1.0e6f;

        for (int x = 0; x < size; ++x) {
            const float ndotl = (float)x / (float)(size - 1) * 2.0f - 1.0f;
            const float theta = std::acos(clampf(ndotl, -1.0f, 1.0f));

            float sum[3] = { 0, 0, 0 };
            float norm[3] = { 0, 0, 0 };

            // Walk a ring around the shading point. Each step is a place the
            // light could have entered before scattering to here; how much of
            // it survives the trip is the profile at that arc distance.
            const int steps = 256;
            for (int i = 0; i < steps; ++i) {
                const float a = (-PI + (PI * 2.0f) * (float)i / (float)(steps - 1)) * 0.5f;
                const float dist = 2.0f * radiusMm * std::sin(a * 0.5f);

                float w[3];
                diffusionProfile(std::fabs(dist), w);
                const float lit = std::max(std::cos(theta + a), 0.0f);
                for (int c = 0; c < 3; ++c) { sum[c] += lit * w[c]; norm[c] += w[c]; }
            }

            uint8_t* p = &pixels[((size_t)y * size + x) * 4];
            for (int c = 0; c < 3; ++c) {
                const float v = (norm[c] > 1e-8f) ? sum[c] / norm[c] : std::max(ndotl, 0.0f);
                p[c] = (uint8_t)clampf(v * 255.0f + 0.5f, 0.0f, 255.0f);
            }
            p[3] = 255;
        }
    }
}

} // namespace

// ------------------------------------------------------------------- GPU ----
// Everything above is the CPU making pixels; from here on they go to the GPU.
#if PM_VULKAN

bool DetailMaps::build(gpu::Device* dev, gpu::Device* /*ctx*/, int size) {
    m_size = size;
    std::vector<std::vector<uint8_t>> pixels;
    generateDetailSlices(size, pixels);

    // Mip 0 of every slice goes in with the texture, and the device box
    // filters the rest of the chain on the GPU - what GenerateMips did, in one
    // call instead of a create, an upload per slice and a filter.
    std::vector<const void*> layers(pixels.size());
    for (size_t s = 0; s < pixels.size(); ++s) layers[s] = pixels[s].data();

    gpu::TextureDesc td;
    td.width = td.height = (uint32_t)size;
    td.layers = (uint32_t)pixels.size();
    td.mips = 0;                         // full chain
    td.format = VK_FORMAT_R8G8B8A8_UNORM;
    m_tex = dev->createTexture(td, layers.data(), true);
    if (!m_tex) return false;

    return buildSssLut(dev, 128);
}

bool DetailMaps::buildSssLut(gpu::Device* dev, int size) {
    std::vector<uint8_t> pixels;
    generateSssLut(size, pixels);

    // One mip: it is a lookup table, not an image, and a mip of it would mean
    // averaging answers for different curvatures together.
    gpu::TextureDesc td;
    td.width = td.height = (uint32_t)size;
    td.format = VK_FORMAT_R8G8B8A8_UNORM;
    const void* data[1] = { pixels.data() };
    m_sssTex = dev->createTexture(td, data);
    return m_sssTex != nullptr;
}

void DetailMaps::shutdown() {
    // Released, not destroyed: the device frees them once no frame still in
    // flight can be reading them.
    if (m_sssTex) { m_sssTex->release(); m_sssTex = nullptr; }
    if (m_tex)    { m_tex->release();    m_tex = nullptr; }
    m_size = 0;
}

#else

template <class T> static void safeRelease(T*& p) { if (p) { p->Release(); p = nullptr; } }

bool DetailMaps::build(ID3D11Device* dev, ID3D11DeviceContext* ctx, int size) {
    m_size = size;
    const int slices = (int)Detail::Count;
    std::vector<std::vector<uint8_t>> pixels;
    generateDetailSlices(size, pixels);

    D3D11_TEXTURE2D_DESC td = {};
    td.Width = td.Height = (UINT)size;
    td.MipLevels = 0;                    // full chain, filled by GenerateMips
    td.ArraySize = (UINT)slices;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
    td.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;
    if (FAILED(dev->CreateTexture2D(&td, nullptr, &m_tex))) return false;

    if (FAILED(dev->CreateShaderResourceView(m_tex, nullptr, &m_srv))) return false;

    // With MipLevels = 0 the surface count is not known until the texture
    // exists, so mip 0 of every slice is uploaded rather than passed at create
    // time, and the rest is filled in on the GPU.
    D3D11_TEXTURE2D_DESC got;
    m_tex->GetDesc(&got);
    for (int s = 0; s < slices; ++s) {
        UINT sub = D3D11CalcSubresource(0, (UINT)s, got.MipLevels);
        ctx->UpdateSubresource(m_tex, sub, nullptr, pixels[(size_t)s].data(), (UINT)size * 4, 0);
    }
    ctx->GenerateMips(m_srv);

    if (!buildSssLut(dev, 128)) return false;
    return true;
}

void DetailMaps::shutdown() {
    safeRelease(m_sssSrv); safeRelease(m_sssTex);
    safeRelease(m_srv);
    safeRelease(m_tex);
    m_size = 0;
}

bool DetailMaps::buildSssLut(ID3D11Device* dev, int size) {
    std::vector<uint8_t> pixels;
    generateSssLut(size, pixels);

    D3D11_TEXTURE2D_DESC td = {};
    td.Width = td.Height = (UINT)size;
    td.MipLevels = td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_IMMUTABLE;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA sr = {};
    sr.pSysMem = pixels.data();
    sr.SysMemPitch = (UINT)size * 4;
    if (FAILED(dev->CreateTexture2D(&td, &sr, &m_sssTex))) return false;
    return SUCCEEDED(dev->CreateShaderResourceView(m_sssTex, nullptr, &m_sssSrv));
}

#endif

} // namespace pm
