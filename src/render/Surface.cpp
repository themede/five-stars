#include "Surface.h"
#include "Png.h"
#include <algorithm>
#include <cmath>
#include <cctype>
#include <filesystem>
#include <vector>

namespace pm {
namespace {

std::string lowered(const std::string& s) {
    std::string r = s;
    for (char& c : r) c = (char)std::tolower((unsigned char)c);
    return r;
}

// Scored rather than matched: a file called "Asphalt031_2K-PNG_NormalDX.png"
// contains "normal" and so does "..._NormalGL.png", and only a preference
// between them picks the right one. Higher wins; zero means no.
int scoreFor(const std::string& lowerName, const char* const* keys, int count) {
    for (int i = 0; i < count; ++i)
        if (lowerName.find(keys[i]) != std::string::npos) return count - i;
    return 0;
}

struct Slot {
    std::string* target;
    const char* const* keys;
    int count;
    int best = 0;
};

// A displacement or height map contains "disp"/"height" and nothing else here
// should claim it - but "Displacement" also contains no other keyword, so the
// only real risk is a colour map called "diffuse_ao" or similar. Keys are
// ordered most specific first within each slot.
const char* const kAlbedoKeys[]    = { "basecolor", "base_color", "albedo", "diffuse", "_color", "colour" };
const char* const kNormalKeys[]    = { "normaldx", "normal_dx", "normalgl", "normal" };
const char* const kRoughnessKeys[] = { "roughness", "_rough", "gloss" };
const char* const kOcclusionKeys[] = { "ambientocclusion", "occlusion", "_ao", "-ao" };
const char* const kMetallicKeys[]  = { "metallic", "metalness", "_metal" };

} // namespace

bool findSurfaceMaps(const std::string& folder, SurfaceMaps& out, std::string& error) {
    namespace fs = std::filesystem;
    error.clear();

    std::error_code ec;
    if (!fs::is_directory(folder, ec)) {
        error = "surface: " + folder + " is not a folder";
        return false;
    }

    Slot slots[5] = {
        { &out.albedo,    kAlbedoKeys,    (int)(sizeof(kAlbedoKeys)    / sizeof(char*)) },
        { &out.normal,    kNormalKeys,    (int)(sizeof(kNormalKeys)    / sizeof(char*)) },
        { &out.roughness, kRoughnessKeys, (int)(sizeof(kRoughnessKeys) / sizeof(char*)) },
        { &out.occlusion, kOcclusionKeys, (int)(sizeof(kOcclusionKeys) / sizeof(char*)) },
        { &out.metallic,  kMetallicKeys,  (int)(sizeof(kMetallicKeys)  / sizeof(char*)) },
    };

    for (const fs::directory_entry& e : fs::directory_iterator(folder, ec)) {
        if (!e.is_regular_file()) continue;
        const std::string path = e.path().string();
        const std::string name = lowered(e.path().filename().string());
        if (name.size() < 4 || name.substr(name.size() - 4) != ".png") continue;

        for (Slot& s : slots) {
            const int score = scoreFor(name, s.keys, s.count);
            if (score > s.best) { s.best = score; *s.target = path; }
        }
    }

    if (out.albedo.empty() && out.normal.empty() && out.roughness.empty()) {
        error = "surface: no recognisable maps in " + folder +
                " (expected names containing colour / normal / roughness)";
        return false;
    }
    // A GL normal map is the same data with the green channel mirrored, so the
    // fix is a flag rather than a refusal.
    out.flipGreen = !out.normal.empty() &&
                    lowered(out.normal).find("normalgl") != std::string::npos;
    return true;
}

// ---------------------------------------------------------------------------
namespace {

template <class T> void safeRelease(T*& p) { if (p) { p->Release(); p = nullptr; } }

// Mips are generated rather than loaded. A surface with no mips shimmers into
// noise about four metres away, and a scan almost never ships them.
bool makeTexture(ID3D11Device* dev, ID3D11DeviceContext* ctx,
                 const uint8_t* rgba, int w, int h, bool srgb,
                 ID3D11Texture2D** tex, ID3D11ShaderResourceView** srv) {
    D3D11_TEXTURE2D_DESC td = {};
    td.Width = (UINT)w; td.Height = (UINT)h;
    td.MipLevels = 0;                 // 0 with GENERATE_MIPS = the full chain
    td.ArraySize = 1;
    td.Format = srgb ? DXGI_FORMAT_R8G8B8A8_UNORM_SRGB : DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    // A render target bind flag on a texture nothing renders to looks wrong and
    // is required: GenerateMips is a render operation.
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
    td.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;
    if (FAILED(dev->CreateTexture2D(&td, nullptr, tex))) return false;
    if (FAILED(dev->CreateShaderResourceView(*tex, nullptr, srv))) return false;

    ctx->UpdateSubresource(*tex, 0, nullptr, rgba, (UINT)w * 4, 0);
    ctx->GenerateMips(*srv);
    return true;
}

} // namespace

bool SurfaceTexture::load(ID3D11Device* dev, ID3D11DeviceContext* ctx,
                          const SurfaceMaps& maps, std::string& error) {
    release();
    error.clear();
    m_tiles = maps.tilesPerMetre;
    m_normalStrength = maps.normalStrength;
    m_modulate = maps.modulate;
    m_albedoMean = 1.0f;

    PngImage albedo, normal, rough, occl, metal;
    std::string err;

    if (!maps.albedo.empty() && !loadPng(maps.albedo, albedo, err)) { error = err; return false; }
    if (!maps.normal.empty() && !loadPng(maps.normal, normal, err)) { error = err; return false; }
    if (!maps.roughness.empty() && !loadPng(maps.roughness, rough, err)) { error = err; return false; }
    if (!maps.occlusion.empty() && !loadPng(maps.occlusion, occl, err)) { error = err; return false; }
    if (!maps.metallic.empty() && !loadPng(maps.metallic, metal, err)) { error = err; return false; }

    // Everything has to agree on a size, because they are sampled with one set
    // of coordinates. Mismatched maps in one folder mean the folder holds two
    // different surfaces, and guessing which is which would be worse than this.
    const PngImage* any = nullptr;
    for (const PngImage* p : { &albedo, &normal, &rough, &occl, &metal })
        if (!p->empty()) { any = p; break; }
    if (!any) { error = "surface: nothing decoded"; return false; }

    m_width = any->width;
    m_height = any->height;
    for (const PngImage* p : { &albedo, &normal, &rough, &occl, &metal }) {
        if (p->empty()) continue;
        if (p->width != m_width || p->height != m_height) {
            error = "surface: maps are different sizes";
            release();
            return false;
        }
    }
    m_name = maps.albedo.empty() ? maps.normal : maps.albedo;

    if (!albedo.empty()) {
        // Linear mean of the colour map. The modulate path divides by this so
        // the scan contributes its variation and the mesh keeps the colour -
        // same contract as SurfaceArray, just for a single bound surface.
        double acc = 0.0;
        const size_t px = albedo.rgba.size() / 4;
        for (size_t i = 0; i < px; ++i) {
            const uint8_t* p = &albedo.rgba[i * 4];
            double lum = 0.0;
            const double w[3] = { 0.2126, 0.7152, 0.0722 };
            for (int c = 0; c < 3; ++c) {
                const double v = (double)p[c] / 255.0;
                lum += w[c] * ((v <= 0.04045) ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4));
            }
            acc += lum;
        }
        if (px) m_albedoMean = (float)(acc / (double)px);
        if (m_albedoMean < 0.005f) m_albedoMean = 0.005f;

        if (!makeTexture(dev, ctx, albedo.rgba.data(), m_width, m_height, true,
                         &m_albedoTex, &m_albedoSRV)) {
            error = "surface: colour texture creation failed"; release(); return false;
        }
    }

    if (!normal.empty()) {
        if (maps.flipGreen)
            for (size_t i = 1; i < normal.rgba.size(); i += 4)
                normal.rgba[i] = (uint8_t)(255 - normal.rgba[i]);
        if (!makeTexture(dev, ctx, normal.rgba.data(), m_width, m_height, false,
                         &m_normalTex, &m_normalSRV)) {
            error = "surface: normal texture creation failed"; release(); return false;
        }
    }

    if (!rough.empty() || !occl.empty() || !metal.empty()) {
        // r occlusion, g roughness, b metalness - the glTF packing, so an
        // imported ORM map can be dropped in later without moving channels.
        // The defaults matter: no occlusion map means no occlusion, not black.
        std::vector<uint8_t> orm((size_t)m_width * (size_t)m_height * 4, 255);
        for (size_t i = 0; i < orm.size() / 4; ++i) {
            orm[i * 4 + 0] = occl.empty()  ? 255 : occl.rgba[i * 4];
            orm[i * 4 + 1] = rough.empty() ? 255 : rough.rgba[i * 4];
            orm[i * 4 + 2] = metal.empty() ? 0   : metal.rgba[i * 4];
            orm[i * 4 + 3] = 255;
        }
        if (!makeTexture(dev, ctx, orm.data(), m_width, m_height, false,
                         &m_ormTex, &m_ormSRV)) {
            error = "surface: material texture creation failed"; release(); return false;
        }
    }
    return true;
}

void SurfaceTexture::release() {
    safeRelease(m_albedoSRV); safeRelease(m_albedoTex);
    safeRelease(m_normalSRV); safeRelease(m_normalTex);
    safeRelease(m_ormSRV);    safeRelease(m_ormTex);
    m_width = m_height = 0;
    m_albedoMean = 1.0f;
    m_modulate = false;
    m_name.clear();
}


// ---------------------------------------------------------------------------
namespace {

// Box-average down, bilinear up. Not a good resampler; it does not need to be,
// because the result is immediately mipped and then tiled several times per
// metre. What it must not do is alias, hence the box average on the way down
// rather than picking nearest.
void resample(const std::vector<uint8_t>& src, int sw, int sh,
              std::vector<uint8_t>& dst, int dw, int dh) {
    dst.assign((size_t)dw * (size_t)dh * 4, 255);
    if (sw <= 0 || sh <= 0) return;

    for (int y = 0; y < dh; ++y) {
        const int y0 = (int)((int64_t)y * sh / dh);
        const int y1 = (y + 1 >= dh) ? sh : (int)((int64_t)(y + 1) * sh / dh);
        for (int x = 0; x < dw; ++x) {
            const int x0 = (int)((int64_t)x * sw / dw);
            const int x1 = (x + 1 >= dw) ? sw : (int)((int64_t)(x + 1) * sw / dw);
            int acc[4] = { 0, 0, 0, 0 };
            int n = 0;
            for (int sy = y0; sy < (y1 > y0 ? y1 : y0 + 1) && sy < sh; ++sy) {
                for (int sx = x0; sx < (x1 > x0 ? x1 : x0 + 1) && sx < sw; ++sx) {
                    const uint8_t* p = &src[((size_t)sy * (size_t)sw + (size_t)sx) * 4];
                    acc[0] += p[0]; acc[1] += p[1]; acc[2] += p[2]; acc[3] += p[3];
                    ++n;
                }
            }
            uint8_t* q = &dst[((size_t)y * (size_t)dw + (size_t)x) * 4];
            if (n) { for (int c = 0; c < 4; ++c) q[c] = (uint8_t)(acc[c] / n); }
        }
    }
}

bool makeArray(ID3D11Device* dev, bool srgb, int size, int slices,
               ID3D11Texture2D** tex, ID3D11ShaderResourceView** srv) {
    D3D11_TEXTURE2D_DESC td = {};
    td.Width = (UINT)size; td.Height = (UINT)size;
    td.MipLevels = 0;
    td.ArraySize = (UINT)slices;
    td.Format = srgb ? DXGI_FORMAT_R8G8B8A8_UNORM_SRGB : DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
    td.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;
    if (FAILED(dev->CreateTexture2D(&td, nullptr, tex))) return false;
    return SUCCEEDED(dev->CreateShaderResourceView(*tex, nullptr, srv));
}

} // namespace

bool SurfaceArray::init(ID3D11Device* dev, ID3D11DeviceContext* ctx, std::string& error) {
    release();
    m_dev = dev; m_ctx = ctx;
    error.clear();
    if (!makeArray(dev, true,  kSize, kSlices, &m_albedoTex, &m_albedoSRV) ||
        !makeArray(dev, false, kSize, kSlices, &m_normalTex, &m_normalSRV) ||
        !makeArray(dev, false, kSize, kSlices, &m_ormTex,    &m_ormSRV)) {
        error = "surface array: texture creation failed";
        release();
        return false;
    }
    // Defaults for every slice that never gets a scan: no maps, so the shader
    // leaves them to the procedural detail path.
    for (int i = 0; i < kSlices; ++i) {
        m_params[i][0] = 1.0f; m_params[i][1] = 1.0f;
        m_params[i][2] = 0.0f; m_params[i][3] = 0.0f;
    }
    return true;
}

bool SurfaceArray::setSlice(int slice, const SurfaceMaps& maps, std::string& error) {
    error.clear();
    if (!m_dev || slice < 0 || slice >= kSlices) { error = "surface array: bad slice"; return false; }

    PngImage albedo, normal, rough, occl, metal;
    std::string err;
    if (!maps.albedo.empty()    && !loadPng(maps.albedo, albedo, err))   { error = err; return false; }
    if (!maps.normal.empty()    && !loadPng(maps.normal, normal, err))   { error = err; return false; }
    if (!maps.roughness.empty() && !loadPng(maps.roughness, rough, err)) { error = err; return false; }
    if (!maps.occlusion.empty() && !loadPng(maps.occlusion, occl, err))  { error = err; return false; }
    if (!maps.metallic.empty()  && !loadPng(maps.metallic, metal, err))  { error = err; return false; }

    int mapBits = 0;
    const UINT rowPitch = (UINT)kSize * 4;
    // The mip COUNT, not 1. D3D11CalcSubresource indexes mip + array * mipLevels,
    // so passing 1 writes each layer into a MIP of layer zero instead, and the
    // layers themselves stay at their cleared value. Every garment came out pure
    // black, which looks like a shading bug and is an upload one.
    UINT kMips = 1; for (int m = kSize; m > 1; m >>= 1) ++kMips;
    std::vector<uint8_t> tmp;

    float meanLin = 1.0f;
    if (!albedo.empty()) {
        // The mean brightness of the scan, in LINEAR light because that is
        // what the shader will sample. It is what lets the scan modulate a
        // garment colour instead of replacing it: divide by this and the
        // map contributes its VARIATION - weave, wear, dirt - while the
        // colour keeps coming from the game. A shirt is blue because the
        // character is wearing a blue shirt, not because someone
        // photographed one.
        double acc = 0.0;
        const size_t px = albedo.rgba.size() / 4;
        for (size_t i = 0; i < px; ++i) {
            const uint8_t* p = &albedo.rgba[i * 4];
            double lum = 0.0;
            const double w[3] = { 0.2126, 0.7152, 0.0722 };
            for (int c = 0; c < 3; ++c) {
                const double v = (double)p[c] / 255.0;
                lum += w[c] * ((v <= 0.04045) ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4));
            }
            acc += lum;
        }
        if (px) meanLin = (float)(acc / (double)px);
        if (meanLin < 0.005f) meanLin = 0.005f;
        resample(albedo.rgba, albedo.width, albedo.height, tmp, kSize, kSize);
        m_ctx->UpdateSubresource(m_albedoTex, D3D11CalcSubresource(0, (UINT)slice, kMips),
                                 nullptr, tmp.data(), rowPitch, 0);
        mapBits |= 1;
    }
    if (!normal.empty()) {
        if (maps.flipGreen)
            for (size_t i = 1; i < normal.rgba.size(); i += 4)
                normal.rgba[i] = (uint8_t)(255 - normal.rgba[i]);
        resample(normal.rgba, normal.width, normal.height, tmp, kSize, kSize);
        m_ctx->UpdateSubresource(m_normalTex, D3D11CalcSubresource(0, (UINT)slice, kMips),
                                 nullptr, tmp.data(), rowPitch, 0);
        mapBits |= 2;
    }
    if (!rough.empty() || !occl.empty() || !metal.empty()) {
        // The three single channel maps arrive at whatever size each was
        // authored at, so each is resampled on its own before being packed.
        std::vector<uint8_t> ro, go, bo;
        if (!occl.empty())  resample(occl.rgba,  occl.width,  occl.height,  ro, kSize, kSize);
        if (!rough.empty()) resample(rough.rgba, rough.width, rough.height, go, kSize, kSize);
        if (!metal.empty()) resample(metal.rgba, metal.width, metal.height, bo, kSize, kSize);
        std::vector<uint8_t> orm((size_t)kSize * (size_t)kSize * 4, 255);
        for (size_t i = 0; i < orm.size() / 4; ++i) {
            orm[i * 4 + 0] = ro.empty() ? 255 : ro[i * 4];
            orm[i * 4 + 1] = go.empty() ? 255 : go[i * 4];
            orm[i * 4 + 2] = bo.empty() ? 0   : bo[i * 4];
            orm[i * 4 + 3] = 255;
        }
        m_ctx->UpdateSubresource(m_ormTex, D3D11CalcSubresource(0, (UINT)slice, kMips),
                                 nullptr, orm.data(), rowPitch, 0);
        mapBits |= 4;
    }

    if (!mapBits) { error = "surface array: slice has no usable maps"; return false; }
    m_params[slice][0] = maps.tilesPerMetre;
    m_params[slice][1] = maps.normalStrength;
    m_params[slice][2] = (float)mapBits;
    m_params[slice][3] = meanLin;
    m_any = true;
    return true;
}

void SurfaceArray::finish() {
    if (!m_ctx || !m_any) return;
    m_ctx->GenerateMips(m_albedoSRV);
    m_ctx->GenerateMips(m_normalSRV);
    m_ctx->GenerateMips(m_ormSRV);
}

void SurfaceArray::release() {
    safeRelease(m_albedoSRV); safeRelease(m_albedoTex);
    safeRelease(m_normalSRV); safeRelease(m_normalTex);
    safeRelease(m_ormSRV);    safeRelease(m_ormTex);
    m_any = false;
}

} // namespace pm
