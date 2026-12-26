#include "Surface.h"
#include "BlockCompress.h"
#include "Png.h"
#include <algorithm>
#include <cmath>
#include <cctype>
#include <cstring>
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
const char* const kHeightKeys[]    = { "tile_height" };   // ours only: a library's scale is unknown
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

    Slot slots[6] = {
        { &out.albedo,    kAlbedoKeys,    (int)(sizeof(kAlbedoKeys)    / sizeof(char*)) },
        { &out.normal,    kNormalKeys,    (int)(sizeof(kNormalKeys)    / sizeof(char*)) },
        { &out.roughness, kRoughnessKeys, (int)(sizeof(kRoughnessKeys) / sizeof(char*)) },
        { &out.occlusion, kOcclusionKeys, (int)(sizeof(kOcclusionKeys) / sizeof(char*)) },
        { &out.metallic,  kMetallicKeys,  (int)(sizeof(kMetallicKeys)  / sizeof(char*)) },
        { &out.height,    kHeightKeys,    (int)(sizeof(kHeightKeys)    / sizeof(char*)) },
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
//  The CPU half: decoding, checking, resampling and packing. Shared by both
//  backends; nothing below touches the GPU until the section marked GPU.
// ---------------------------------------------------------------------------
namespace {

// Linear mean luminance of an sRGB colour map. The modulate path divides by
// this, so the scan contributes its VARIATION and the mesh keeps the colour.
float linearMean(const std::vector<uint8_t>& rgba) {
    double acc = 0.0;
    const size_t px = rgba.size() / 4;
    for (size_t i = 0; i < px; ++i) {
        const uint8_t* p = &rgba[i * 4];
        double lum = 0.0;
        const double w[3] = { 0.2126, 0.7152, 0.0722 };
        for (int c = 0; c < 3; ++c) {
            const double v = (double)p[c] / 255.0;
            lum += w[c] * ((v <= 0.04045) ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4));
        }
        acc += lum;
    }
    float mean = px ? (float)(acc / (double)px) : 1.0f;
    if (mean < 0.005f) mean = 0.005f;
    return mean;
}

// The same map with the mean hue of pale stone and the brightness it had.
void turnPale(std::vector<uint8_t>& rgba) {
    float lin[256];
    for (int i = 0; i < 256; ++i) { const float v = (float)i / 255.0f; lin[i] = v <= 0.04045f ? v / 12.92f : std::pow((v + 0.055f) / 1.055f, 2.4f); }
    double sum[3] = {};
    for (size_t i = 0; i < rgba.size(); i += 4) for (int c = 0; c < 3; ++c) sum[c] += lin[rgba[i + (size_t)c]];
    const double grey = 0.2126 * sum[0] + 0.7152 * sum[1] + 0.0722 * sum[2], stone[3] = { 1.10, 0.99, 0.79 };
    for (int c = 0; c < 3; ++c) {
        if (sum[c] <= 0.0) continue;
        uint8_t to[256];
        for (int i = 0; i < 256; ++i) {
            const float v = std::min((float)(lin[i] * stone[c] * grey / sum[c]), 1.0f);
            to[i] = (uint8_t)std::lround(255.0f * (v <= 0.0031308f ? v * 12.92f : 1.055f * std::pow(v, 1.0f / 2.4f) - 0.055f));
        }
        for (size_t i = (size_t)c; i < rgba.size(); i += 4) rgba[i] = to[rgba[i]];
    }
}

// What SurfaceTexture::load sends to the GPU: the three textures the shaders
// read, RGBA8 at the scan's own size. An empty image is a map the folder lacks.
struct SurfaceImages {
    int width = 0, height = 0;
    float albedoMean = 1.0f;
    bool relief = false;             // the alpha of `normal` is a height
    std::vector<uint8_t> albedo, normal, orm;
};

bool prepareSurface(const SurfaceMaps& maps, SurfaceImages& out, std::string& error) {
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

    out.width = any->width;
    out.height = any->height;
    for (const PngImage* p : { &albedo, &normal, &rough, &occl, &metal }) {
        if (p->empty()) continue;
        if (p->width != out.width || p->height != out.height) {
            error = "surface: maps are different sizes";
            return false;
        }
    }

    if (!rough.empty() || !occl.empty() || !metal.empty()) {
        // r occlusion, g roughness, b metalness - the glTF packing, so an
        // imported ORM map can be dropped in later without moving channels.
        // The defaults matter: no occlusion map means no occlusion, not black.
        out.orm.assign((size_t)out.width * (size_t)out.height * 4, 255);
        for (size_t i = 0; i < out.orm.size() / 4; ++i) {
            out.orm[i * 4 + 0] = occl.empty()  ? 255 : occl.rgba[i * 4];
            out.orm[i * 4 + 1] = rough.empty() ? 255 : rough.rgba[i * 4];
            out.orm[i * 4 + 2] = metal.empty() ? 0   : metal.rgba[i * 4];
            out.orm[i * 4 + 3] = 255;
        }
    }

    if (!albedo.empty()) {
        // Same contract as SurfaceArray, just for a single bound surface.
        if (maps.pale) turnPale(albedo.rgba);
        out.albedoMean = linearMean(albedo.rgba);
        out.albedo = std::move(albedo.rgba);
    }

    if (!normal.empty()) {
        if (maps.flipGreen)
            for (size_t i = 1; i < normal.rgba.size(); i += 4)
                normal.rgba[i] = (uint8_t)(255 - normal.rgba[i]);
        // The height travels in the alpha of the normal map, which was unused.
        PngImage height;
        if (maps.deep > 0 && !maps.height.empty() && loadPng(maps.height, height, err) &&
            height.width == out.width && height.height == out.height) {
            for (size_t i = 0; i < normal.rgba.size(); i += 4) normal.rgba[i + 3] = height.rgba[i];
            out.relief = true;
        }
        out.normal = std::move(normal.rgba);
    }
    return true;
}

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

// What SurfaceArray::setSlice sends to the GPU: one layer of each array, every
// map resampled to the array's size and the material maps packed into one.
struct SliceImages {
    std::vector<uint8_t> albedo, normal, orm;   // size x size RGBA8, empty when absent
    float meanLin = 1.0f;
    int bits = 0;                               // 1 colour, 2 normal, 4 material
};

bool prepareSlice(const SurfaceMaps& maps, int size, SliceImages& out, std::string& error) {
    PngImage albedo, normal, rough, occl, metal;
    std::string err;
    if (!maps.albedo.empty()    && !loadPng(maps.albedo, albedo, err))   { error = err; return false; }
    if (!maps.normal.empty()    && !loadPng(maps.normal, normal, err))   { error = err; return false; }
    if (!maps.roughness.empty() && !loadPng(maps.roughness, rough, err)) { error = err; return false; }
    if (!maps.occlusion.empty() && !loadPng(maps.occlusion, occl, err))  { error = err; return false; }
    if (!maps.metallic.empty()  && !loadPng(maps.metallic, metal, err))  { error = err; return false; }

    if (!albedo.empty()) {
        // The mean brightness of the scan, in LINEAR light because that is
        // what the shader will sample. It is what lets the scan modulate a
        // garment colour instead of replacing it: divide by this and the
        // map contributes its VARIATION - weave, wear, dirt - while the
        // colour keeps coming from the game. A shirt is blue because the
        // character is wearing a blue shirt, not because someone
        // photographed one.
        out.meanLin = linearMean(albedo.rgba);
        resample(albedo.rgba, albedo.width, albedo.height, out.albedo, size, size);
        out.bits |= 1;
    }
    if (!normal.empty()) {
        if (maps.flipGreen)
            for (size_t i = 1; i < normal.rgba.size(); i += 4)
                normal.rgba[i] = (uint8_t)(255 - normal.rgba[i]);
        resample(normal.rgba, normal.width, normal.height, out.normal, size, size);
        out.bits |= 2;
    }
    if (!rough.empty() || !occl.empty() || !metal.empty()) {
        // The three single channel maps arrive at whatever size each was
        // authored at, so each is resampled on its own before being packed.
        std::vector<uint8_t> ro, go, bo;
        if (!occl.empty())  resample(occl.rgba,  occl.width,  occl.height,  ro, size, size);
        if (!rough.empty()) resample(rough.rgba, rough.width, rough.height, go, size, size);
        if (!metal.empty()) resample(metal.rgba, metal.width, metal.height, bo, size, size);
        out.orm.assign((size_t)size * (size_t)size * 4, 255);
        for (size_t i = 0; i < out.orm.size() / 4; ++i) {
            out.orm[i * 4 + 0] = ro.empty() ? 255 : ro[i * 4];
            out.orm[i * 4 + 1] = go.empty() ? 255 : go[i * 4];
            out.orm[i * 4 + 2] = bo.empty() ? 0   : bo[i * 4];
            out.orm[i * 4 + 3] = 255;
        }
        out.bits |= 4;
    }

    if (!out.bits) { error = "surface array: slice has no usable maps"; return false; }
    return true;
}

} // namespace

// ---------------------------------------------------------------------------
//  GPU
// ---------------------------------------------------------------------------

namespace {

void releaseGpu(gpu::Texture*& t) { if (t) { t->release(); t = nullptr; } }

// Mips are generated rather than loaded. A surface with no mips shimmers into
// noise about four metres away, and a scan almost never ships them. The device
// filters an sRGB texture in linear light, as GenerateMips did, so the colour
// map does not darken towards the distance.
gpu::Texture* makeTexture(gpu::Device* dev, const uint8_t* rgba, int w, int h, bool srgb) {
    gpu::TextureDesc td;
    td.width = (uint32_t)w; td.height = (uint32_t)h;
    td.mips = 0;                      // the full chain
    td.format = srgb ? VK_FORMAT_R8G8B8A8_SRGB : VK_FORMAT_R8G8B8A8_UNORM;
    const void* data[1] = { rgba };
    return dev->createTexture(td, data, true);
}

// D3D cleared a new texture to zero; Vulkan leaves it undefined. Every layer
// starts out zero here, mips included, so a slice that never gets a scan holds
// the same thing it did under D3D - not that anything reads it, its map bits
// being zero, but finish() filters the whole array and should filter zeroes.
gpu::Texture* makeArray(gpu::Device* dev, bool srgb, int size, int slices) {
    const std::vector<uint8_t> zero((size_t)size * (size_t)size * 4, 0);
    std::vector<const void*> layers((size_t)slices, zero.data());
    gpu::TextureDesc td;
    td.width = td.height = (uint32_t)size;
    td.layers = (uint32_t)slices;
    td.mips = 0;
    td.format = srgb ? VK_FORMAT_R8G8B8A8_SRGB : VK_FORMAT_R8G8B8A8_UNORM;
    return dev->createTexture(td, layers.data(), true);
}

// A tile block compressed and everything else load() learns from its pictures. Reading and
// encoding one takes half a second, and a city wears sixty: kept beside the tile, as
// bc::readCache keeps the facades. The relief stays RGBA8, one level.
struct PackedSurface {
    int width = 0, height = 0;
    float albedoMean = 1.0f;
    bool relief = false;
    bc::Encoded map[3];                 // colour, normal, orm; no mips: a map the folder lacks
};

bool packSurface(const SurfaceMaps& maps, PackedSurface& out, std::string& error) {
    std::vector<std::string> from;
    for (const std::string* p : { &maps.albedo, &maps.normal, &maps.roughness, &maps.occlusion, &maps.metallic, &maps.height }) if (!p->empty()) from.push_back(*p);
    if (from.empty()) { error = "surface: nothing decoded"; return false; }
    const bool deep = maps.deep > 0 && !maps.height.empty();
    const std::string cache = from[0].substr(0, from[0].find_last_of("\\/") + 1) + (maps.pale ? "packed_pale" : "packed") + (deep ? "_deep.cache" : ".cache");
    const uint64_t key = bc::stampFiles(from) * 4 + (maps.flipGreen ? 2 : 0) + 1;
    std::vector<bc::Encoded> kept;
    if (bc::readCache(cache, key, kept) && kept.size() == 4 && kept[3].mips.size() == 1 && kept[3].mips[0].size() == sizeof(float) + 1) {
        std::memcpy(&out.albedoMean, kept[3].mips[0].data(), sizeof(float));
        out.relief = kept[3].mips[0][sizeof(float)] != 0;
        out.width = kept[3].w; out.height = kept[3].h;
        for (int i = 0; i < 3; ++i) out.map[i] = std::move(kept[(size_t)i]);
        return true;
    }
    SurfaceImages img;
    if (!prepareSurface(maps, img, error)) return false;
    out.width = img.width; out.height = img.height;
    out.albedoMean = img.albedoMean; out.relief = img.relief;
    if ((img.width & 3) || (img.height & 3)) { error = "surface: a side that is no multiple of four"; return false; }
    std::vector<uint8_t>* pixels[3] = { &img.albedo, &img.normal, &img.orm };
    const bc::MapKind kinds[3] = { bc::MapKind::Colour, bc::MapKind::Normal, bc::MapKind::Orm };
    kept.assign(4, bc::Encoded());
    for (int i = 0; i < 3; ++i) {
        kept[(size_t)i].w = img.width; kept[(size_t)i].h = img.height;
        if (pixels[i]->empty()) continue;
        if (i == 1 && img.relief) { kept[1].mips.push_back(std::move(*pixels[1])); continue; }
        bc::Level all; all.w = img.width; all.h = img.height; all.rgba = std::move(*pixels[i]);
        kept[(size_t)i].mips = bc::compress(std::move(all), kinds[i], 1);
    }
    kept[3].w = img.width; kept[3].h = img.height;
    kept[3].mips.assign(1, std::vector<uint8_t>(sizeof(float) + 1));
    std::memcpy(kept[3].mips[0].data(), &out.albedoMean, sizeof(float));
    kept[3].mips[0][sizeof(float)] = img.relief ? 1 : 0;
    bc::writeCache(cache, key, kept);
    for (int i = 0; i < 3; ++i) out.map[i] = std::move(kept[(size_t)i]);
    return true;
}

} // namespace

bool SurfaceTexture::load(gpu::Device* dev, gpu::Device* /*ctx*/,
                          const SurfaceMaps& maps, std::string& error) {
    release();
    error.clear();
    m_tiles = maps.tilesPerMetre;
    m_normalStrength = maps.normalStrength;
    m_modulate = maps.modulate;
    m_fitBox = maps.fitBox;
    m_weathering = maps.weathering;
    m_albedoMean = 1.0f;

    m_across = maps.across;
    m_rows = maps.rows;
    m_name = maps.albedo.empty() ? maps.normal : maps.albedo;

    PackedSurface p;
    if (maps.packed && packSurface(maps, p, error)) {
        if (maps.soft && p.width >= 2048) {
            if (p.relief && !p.map[1].mips.empty()) {             // kept as one level: halved here
                std::vector<uint8_t> half;
                resample(p.map[1].mips[0], p.width, p.height, half, p.width / 2, p.height / 2);
                p.map[1].mips[0] = std::move(half);
            }
            for (bc::Encoded& m : p.map) if (m.mips.size() > 1) m.mips.erase(m.mips.begin());
            p.width /= 2; p.height /= 2;
        }
        m_width = p.width;
        m_height = p.height;
        m_albedoMean = p.albedoMean;
        m_deep = p.relief ? maps.deep : 0.0f;
        gpu::Texture** to[3] = { &m_albedoTex, &m_normalTex, &m_ormTex };
        const VkFormat format[3] = { VK_FORMAT_BC7_SRGB_BLOCK, VK_FORMAT_BC5_UNORM_BLOCK, VK_FORMAT_BC7_UNORM_BLOCK };
        for (int i = 0; i < 3; ++i) {
            if (p.map[i].mips.empty()) continue;
            if (i == 1 && p.relief) *to[i] = makeTexture(dev, p.map[1].mips[0].data(), m_width, m_height, false);
            else {
                size_t bytes = 0;
                std::vector<bc::Mips> one(1);
                one[0] = std::move(p.map[i].mips);
                *to[i] = bc::upload(dev, m_width, m_height, format[i], one, bytes);
            }
            if (!*to[i]) { error = "surface: texture creation failed"; release(); return false; }
        }
        return true;
    }

    error.clear();
    SurfaceImages img;
    if (!prepareSurface(maps, img, error)) { release(); return false; }
    m_width = img.width;
    m_height = img.height;
    m_albedoMean = img.albedoMean;
    m_deep = img.relief ? maps.deep : 0.0f;

    if (!img.albedo.empty()) {
        m_albedoTex = makeTexture(dev, img.albedo.data(), m_width, m_height, true);
        if (!m_albedoTex) { error = "surface: colour texture creation failed"; release(); return false; }
    }
    if (!img.normal.empty()) {
        m_normalTex = makeTexture(dev, img.normal.data(), m_width, m_height, false);
        if (!m_normalTex) { error = "surface: normal texture creation failed"; release(); return false; }
    }
    if (!img.orm.empty()) {
        m_ormTex = makeTexture(dev, img.orm.data(), m_width, m_height, false);
        if (!m_ormTex) { error = "surface: material texture creation failed"; release(); return false; }
    }
    return true;
}

void SurfaceTexture::release() {
    releaseGpu(m_albedoTex);
    releaseGpu(m_normalTex);
    releaseGpu(m_ormTex);
    m_width = m_height = 0;
    m_albedoMean = 1.0f;
    m_modulate = false;
    m_deep = 0;
    m_across = m_rows = 0;
    m_fitBox = m_weathering = false;
    m_name.clear();
}

bool SurfaceArray::init(gpu::Device* dev, gpu::Device* /*ctx*/, std::string& error) {
    release();
    m_dev = dev;
    error.clear();
    m_albedoTex = makeArray(dev, true,  kSize, kSlices);
    m_normalTex = makeArray(dev, false, kSize, kSlices);
    m_ormTex    = makeArray(dev, false, kSize, kSlices);
    if (!m_albedoTex || !m_normalTex || !m_ormTex) {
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

    SliceImages img;
    if (!prepareSlice(maps, kSize, img, error)) return false;

    // Mip 0 of this one layer, in order with whatever the frame has recorded
    // so far. The rest of each chain is rebuilt in finish(), once for all
    // the slices.
    const uint32_t layer = (uint32_t)slice;
    if (!img.albedo.empty()) m_dev->updateTexture(m_albedoTex, layer, img.albedo.data());
    if (!img.normal.empty()) m_dev->updateTexture(m_normalTex, layer, img.normal.data());
    if (!img.orm.empty())    m_dev->updateTexture(m_ormTex,    layer, img.orm.data());

    m_params[slice][0] = maps.tilesPerMetre;
    m_params[slice][1] = maps.normalStrength;
    m_params[slice][2] = (float)(img.bits | (maps.modulate ? 8 : 0));
    m_params[slice][3] = img.meanLin;
    m_any = true;
    return true;
}

void SurfaceArray::finish() {
    if (!m_dev || !m_any) return;
    m_dev->generateMips(m_albedoTex);
    m_dev->generateMips(m_normalTex);
    m_dev->generateMips(m_ormTex);
}

void SurfaceArray::release() {
    releaseGpu(m_albedoTex);
    releaseGpu(m_normalTex);
    releaseGpu(m_ormTex);
    m_any = false;
}


} // namespace pm
