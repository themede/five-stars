#include "CarBodyModel.h"
#include "../render/Png.h"
#include <d3dcompiler.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <thread>

namespace pm {
namespace {

const uint32_t kMagic   = 0x52434D50u;   // "PMCR"
const uint32_t kVersion = 3u;

template <class T> void safeRelease(T*& p) { if (p) { p->Release(); p = nullptr; } }

struct File {
    FILE* f = nullptr;
    ~File() { if (f) fclose(f); }
    template <class T> bool read(T* dst, size_t n) { return fread(dst, sizeof(T), n, f) == n; }
};

double seconds() {
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}

float toLinear(float c) {
    return c <= 0.04045f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f);
}

uint32_t mix32(uint32_t h) {
    h ^= h >> 16; h *= 0x7feb352dU; h ^= h >> 15; h *= 0x846ca68bU; h ^= h >> 16;
    return h;
}
float frnd(uint32_t seed, uint32_t k) {
    return (float)(mix32(seed * 2654435761u + k * 40503u + 1u) & 0xFFFFFF) / 16777215.0f;
}

} // namespace

const char* carModelName(CarKind k) {
    static const char* n[] = { "hatchback", "hothatch", "sports", "muscle", "rally", "van", "ev",
                               "sedan", "executive", "estate", "suv", "pickup", "taxi", "police",
                               "minibus", "boxtruck" };
    const int i = (int)k;
    return (i >= 0 && i < (int)(sizeof n / sizeof n[0])) ? n[i] : "sedan";
}

// ================================ look =======================================
CarLook carLook(CarKind kind, uint32_t seed, const Vec3& paint) {
    CarLook l;
    l.paint = Vec3(toLinear(saturate(paint.x)), toLinear(saturate(paint.y)), toLinear(saturate(paint.z)));
    const float lum = 0.2126f * l.paint.x + 0.7152f * l.paint.y + 0.0722f * l.paint.z;
    l.seed = frnd(seed, 1);

    // Most paint has metal in it; white and cab yellow mostly do not.
    const float r = frnd(seed, 2);
    l.flake = (lum > 0.55f) ? (r < 0.45f ? 0.35f : 0.0f)
                            : (r < 0.80f ? 0.45f + 0.5f * frnd(seed, 3) : 0.0f);
    l.dirt = 0.05f + 0.50f * sq(frnd(seed, 4));
    l.coatRough = lerpf(0.045f, 0.10f, frnd(seed, 5));
    l.tint = 0.25f + 0.65f * frnd(seed, 6);

    // Rims: silver, a darker silver, or black on the ones that pretend.
    const float rr = frnd(seed, 7);
    const bool fast = kind == CarKind::Sports || kind == CarKind::Muscle || kind == CarKind::HotHatch ||
                      kind == CarKind::Rally || kind == CarKind::Executive;
    if (rr < (fast ? 0.35f : 0.62f))      l.rim = Vec3(0.52f, 0.53f, 0.55f);
    else if (rr < (fast ? 0.65f : 0.85f)) l.rim = Vec3(0.17f, 0.17f, 0.18f);
    else                                  l.rim = Vec3(0.022f, 0.022f, 0.024f);

    const float ci = frnd(seed, 8);
    if (ci < 0.62f)      l.cabin = Vec3(0.030f, 0.030f, 0.032f);
    else if (ci < 0.80f) l.cabin = Vec3(0.155f, 0.150f, 0.140f);
    else if (ci < 0.93f) l.cabin = Vec3(0.290f, 0.230f, 0.165f);
    else                 l.cabin = Vec3(0.175f, 0.065f, 0.030f);

    l.paint2 = Vec3(0.010f, 0.010f, 0.011f);
    l.sporty = fast;
    switch (kind) {
    case CarKind::Taxi:
        l.flake = 0.0f; l.dirt = 0.18f + 0.45f * frnd(seed, 4); l.coatRough = 0.10f;
        l.rim = Vec3(0.30f, 0.30f, 0.31f); l.cabin = Vec3(0.028f, 0.028f, 0.030f); l.tint = 0.2f;
        break;
    case CarKind::Police:
        l.flake = 0.0f; l.rim = Vec3(0.10f, 0.10f, 0.105f); l.dirt *= 0.4f;
        l.cabin = Vec3(0.03f, 0.03f, 0.033f);
        l.paint2 = (lum > 0.3f) ? Vec3(0.012f, 0.028f, 0.095f) : Vec3(0.72f, 0.73f, 0.74f);
        break;
    case CarKind::Van: case CarKind::BoxTruck: case CarKind::Minibus:
        l.flake *= 0.3f; l.rim = Vec3(0.30f, 0.30f, 0.30f);
        l.dirt = 0.15f + 0.5f * frnd(seed, 4); l.coatRough = 0.12f;
        if (kind == CarKind::BoxTruck) l.paint2 = Vec3(0.70f, 0.70f, 0.69f);
        break;
    case CarKind::Sports: case CarKind::Executive:
        l.dirt *= 0.35f; l.coatRough = 0.045f;
        break;
    case CarKind::Muscle:
        l.paint2 = frnd(seed, 9) < 0.5f ? Vec3(0.75f, 0.75f, 0.74f) : Vec3(0.008f, 0.008f, 0.008f);
        break;
    case CarKind::Rally:
        l.paint2 = Vec3(0.72f, 0.72f, 0.72f); l.flake = 0.0f;
        l.rim = Vec3(0.62f, 0.60f, 0.52f); l.dirt = 0.5f;
        break;
    default: break;
    }
    return l;
}

// =============================== CarModel ====================================
bool CarModel::load(Renderer& gfx, const std::string& path, std::string& error) {
    release();
    File in;
    if (fopen_s(&in.f, path.c_str(), "rb") != 0 || !in.f) { error = "car: " + path + " is missing"; return false; }

    uint32_t head[8] = {};
    if (!in.read(head, 8) || head[0] != kMagic || head[1] != kVersion ||
        head[2] != (uint32_t)sizeof(CarVertex) || head[3] != (uint32_t)kCarLods ||
        head[4] != (uint32_t)kCarParts || head[5] != (uint32_t)sizeof(CarLayout)) {
        error = "car: " + path + " was written for another build (run tools/city_cars)";
        return false;
    }
    m_vtx = head[6];
    m_idx = head[7];
    if (m_vtx > 4000000u || m_idx > 24000000u) { error = "car: " + path + " is damaged"; return false; }

    std::vector<uint32_t> table((size_t)kCarLods * kCarParts * 2);
    std::vector<float> box((size_t)kCarLods * kCarParts * 6);
    if (!in.read(&m_lay, 1) || !in.read(table.data(), table.size()) || !in.read(box.data(), box.size())) {
        error = "car: " + path + " is truncated";
        return false;
    }
    m_vtxAt = (uint32_t)ftell(in.f);
    m_idxAt = m_vtxAt + m_vtx * (uint32_t)sizeof(CarVertex);

    std::vector<CarVertex> v(m_vtx);
    std::vector<uint32_t> idx(m_idx);
    if (!in.read(v.data(), v.size()) || !in.read(idx.data(), idx.size())) {
        error = "car: " + path + " is truncated";
        return false;
    }
    for (uint32_t i : idx) if (i >= m_vtx) { error = "car: " + path + " is damaged"; return false; }

    // Opaque parts of a level are written back to back, then its glass.
    for (int l = 0; l < kCarLods; ++l) {
        m_opaque[l] = CarRange();
        m_glass[l] = CarRange();
        for (int p = 0; p < kCarParts; ++p) {
            CarRange& r = m_part[l][p];
            const size_t t = (size_t)l * kCarParts + p;
            r.first = table[t * 2];
            r.count = table[t * 2 + 1];
            r.lo = Vec3(box[t * 6], box[t * 6 + 1], box[t * 6 + 2]);
            r.hi = Vec3(box[t * 6 + 3], box[t * 6 + 4], box[t * 6 + 5]);
            if ((uint64_t)r.first + r.count > m_idx) { error = "car: " + path + " is damaged"; return false; }
            // Wheels, hubs and the rim turn on their own: never part of the lump.
            if (p >= kCarWheel && p <= kCarSteer) continue;
            if (r.count == 0) continue;
            CarRange& g = carPartIsGlass(p) ? m_glass[l] : m_opaque[l];
            if (g.count == 0) { g.first = r.first; g.count = r.count; continue; }
            const uint32_t end = std::max(g.first + g.count, r.first + r.count);
            g.first = std::min(g.first, r.first);
            g.count = end - g.first;
        }
    }
    m_radius = 0.5f * length(Vec3(m_lay.width, m_lay.height,
                                  m_lay.wheelbase + m_lay.frontOverhang + m_lay.rearOverhang));

    D3D11_BUFFER_DESC bd = {};
    bd.ByteWidth = (UINT)(v.size() * sizeof(CarVertex));
    bd.Usage = D3D11_USAGE_IMMUTABLE;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA sd = {};
    sd.pSysMem = v.data();
    if (FAILED(gfx.device()->CreateBuffer(&bd, &sd, &m_vb))) { error = "car: no vertex buffer"; return false; }
    bd.ByteWidth = (UINT)(idx.size() * sizeof(uint32_t));
    bd.BindFlags = D3D11_BIND_INDEX_BUFFER;
    sd.pSysMem = idx.data();
    if (FAILED(gfx.device()->CreateBuffer(&bd, &sd, &m_ib))) { release(); error = "car: no index buffer"; return false; }
    m_path = path;
    return true;
}

void CarModel::release() {
    safeRelease(m_vb);
    safeRelease(m_ib);
}

Vec3 CarModel::pointToBody(const ChassisSpec& s, const Vec3& p) const {
    // The chassis puts its centre of mass between the axles by the weight split.
    return Vec3(p.x, p.y - s.cgHeight, p.z + (0.5f - s.frontWeight) * s.wheelbase);
}
Mat4 CarModel::toBody(const ChassisSpec& s) const { return matTranslate(pointToBody(s, Vec3())); }

bool CarModel::readPart(int lod, int part, std::vector<CarVertex>& v, std::vector<uint32_t>& idx) const {
    v.clear();
    idx.clear();
    const CarRange& r = m_part[lod][part];
    if (r.count == 0) return false;
    File in;
    if (fopen_s(&in.f, m_path.c_str(), "rb") != 0 || !in.f) return false;
    idx.resize(r.count);
    fseek(in.f, (long)(m_idxAt + r.first * 4u), SEEK_SET);
    if (!in.read(idx.data(), idx.size())) { idx.clear(); return false; }
    uint32_t lo = 0xFFFFFFFFu, hi = 0;
    for (uint32_t i : idx) { lo = std::min(lo, i); hi = std::max(hi, i); }
    v.resize((size_t)hi - lo + 1);
    fseek(in.f, (long)(m_vtxAt + lo * (uint32_t)sizeof(CarVertex)), SEEK_SET);
    if (!in.read(v.data(), v.size())) { v.clear(); idx.clear(); return false; }
    for (uint32_t& i : idx) i -= lo;
    return true;
}

// =============================== CarBodies ===================================
CarBodies& CarBodies::get() {
    static CarBodies s;
    return s;
}

const CarModel* CarBodies::model(CarKind k) const {
    const int i = (int)k;
    if (!m_ready || i < 0 || i >= (int)CarKind::Count) return nullptr;
    return m_model[i].valid() ? &m_model[i] : nullptr;
}

bool CarBodies::acquire(Renderer& gfx, const std::string& assetRoot) {
    ++m_refs;
    if (m_tried || assetRoot.empty()) return m_ready;
    m_tried = true;
    const double t0 = seconds();
    const std::string dir = assetRoot + "\\city\\cars";

    int ok = 0;
    for (int k = 0; k < (int)CarKind::Count; ++k) {
        std::string e;
        if (m_model[k].load(gfx, dir + "\\" + carModelName((CarKind)k) + ".car", e)) ++ok;
        else if (m_error.empty()) m_error = e;
    }
    if (ok == 0 || !compile(gfx) || !loadAtlas(gfx, dir)) { destroy(); return false; }
    m_ready = true;
    m_loadSeconds = (float)(seconds() - t0);
    return true;
}

void CarBodies::releaseRef() {
    if (m_refs > 0 && --m_refs == 0) {
        destroy();
        m_tried = false;
        m_error.clear();
    }
}

void CarBodies::destroy() {
    for (CarModel& m : m_model) m.release();
    safeRelease(m_vs); safeRelease(m_ps); safeRelease(m_psGlass);
    safeRelease(m_vsShadow); safeRelease(m_psShadow);
    safeRelease(m_vsPre); safeRelease(m_psPre);
    safeRelease(m_il); safeRelease(m_instVB); m_instCap = 0;
    safeRelease(m_bsPremul); safeRelease(m_rsTwoSided); safeRelease(m_dsRead);
    for (int k = 0; k < 3; ++k) { safeRelease(m_srv[k]); safeRelease(m_tex[k]); }
    m_items.clear();
    m_inst.clear();
    m_ready = false;
}

bool CarBodies::compile(Renderer& gfx) {
    ID3D11Device* dev = gfx.device();
    const std::wstring path = gfx.shaderDir() + L"car.hlsl";
    auto blob = [&](const char* entry, const char* target) -> ID3DBlob* {
        ID3DBlob* b = nullptr;
        ID3DBlob* err = nullptr;
        const HRESULT hr = D3DCompileFromFile(path.c_str(), nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE,
                                              entry, target,
                                              D3DCOMPILE_ENABLE_STRICTNESS | D3DCOMPILE_OPTIMIZATION_LEVEL3,
                                              0, &b, &err);
        if (FAILED(hr)) {
            m_error = err ? (const char*)err->GetBufferPointer() : "car.hlsl did not compile";
            safeRelease(b);
        }
        safeRelease(err);
        return b;
    };
    struct Want { const char* entry; const char* target; };
    static const Want want[7] = {
        { "VSMain", "vs_5_0" }, { "PSMain", "ps_5_0" }, { "PSGlass", "ps_5_0" }, { "VSShadow", "vs_5_0" },
        { "PSShadow", "ps_5_0" }, { "VSPrepass", "vs_5_0" }, { "PSPrepass", "ps_5_0" },
    };
    ID3DBlob* b[7] = {};
    bool got = true;
    for (int k = 0; k < 7 && got; ++k) {
        b[k] = blob(want[k].entry, want[k].target);
        got = b[k] != nullptr;
    }
    if (got) {
        D3D11_INPUT_ELEMENT_DESC d[16] = {};
        UINT n = 0;
        d[n++] = { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 };
        d[n++] = { "NORMAL", 0, DXGI_FORMAT_R16G16B16A16_SNORM, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 };
        d[n++] = { "TANGENT", 0, DXGI_FORMAT_R8G8B8A8_SNORM, 0, 20, D3D11_INPUT_PER_VERTEX_DATA, 0 };
        d[n++] = { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0 };
        d[n++] = { "BLENDINDICES", 0, DXGI_FORMAT_R8G8B8A8_UINT, 0, 32, D3D11_INPUT_PER_VERTEX_DATA, 0 };
        for (UINT k = 0; k < 11; ++k)
            d[n++] = { "INSTANCE", k, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, k * 16u, D3D11_INPUT_PER_INSTANCE_DATA, 1 };
        dev->CreateInputLayout(d, n, b[0]->GetBufferPointer(), b[0]->GetBufferSize(), &m_il);
        dev->CreateVertexShader(b[0]->GetBufferPointer(), b[0]->GetBufferSize(), nullptr, &m_vs);
        dev->CreatePixelShader(b[1]->GetBufferPointer(), b[1]->GetBufferSize(), nullptr, &m_ps);
        dev->CreatePixelShader(b[2]->GetBufferPointer(), b[2]->GetBufferSize(), nullptr, &m_psGlass);
        dev->CreateVertexShader(b[3]->GetBufferPointer(), b[3]->GetBufferSize(), nullptr, &m_vsShadow);
        dev->CreatePixelShader(b[4]->GetBufferPointer(), b[4]->GetBufferSize(), nullptr, &m_psShadow);
        dev->CreateVertexShader(b[5]->GetBufferPointer(), b[5]->GetBufferSize(), nullptr, &m_vsPre);
        dev->CreatePixelShader(b[6]->GetBufferPointer(), b[6]->GetBufferSize(), nullptr, &m_psPre);
    }
    for (int k = 0; k < 7; ++k) safeRelease(b[k]);
    if (!got) return false;

    // Premultiplied, because a pane both adds its reflection and takes light
    // away, and those are two different amounts.
    D3D11_BLEND_DESC bl = {};
    bl.RenderTarget[0].BlendEnable = TRUE;
    bl.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
    bl.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    bl.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    bl.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ZERO;
    bl.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
    bl.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    bl.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    dev->CreateBlendState(&bl, &m_bsPremul);

    D3D11_RASTERIZER_DESC rd = {};
    rd.FillMode = D3D11_FILL_SOLID;
    rd.CullMode = D3D11_CULL_NONE;
    rd.DepthClipEnable = TRUE;
    rd.MultisampleEnable = TRUE;
    dev->CreateRasterizerState(&rd, &m_rsTwoSided);

    D3D11_DEPTH_STENCIL_DESC dd = {};
    dd.DepthEnable = TRUE;
    dd.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    dd.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
    dev->CreateDepthStencilState(&dd, &m_dsRead);

    if (!m_il || !m_vs || !m_ps || !m_psGlass || !m_vsShadow || !m_vsPre || !m_psPre ||
        !m_bsPremul || !m_rsTwoSided || !m_dsRead) {
        m_error = "car.hlsl: object creation failed";
        return false;
    }
    return true;
}

bool CarBodies::loadAtlas(Renderer& gfx, const std::string& dir) {
    // Colour, normal and the three greyscale maps. Decoding is the whole cost
    // of loading the cars, so it runs on as many threads as there are files.
    static const char* names[5] = { "cars_Color.png", "cars_NormalDX.png", "cars_AmbientOcclusion.png",
                                    "cars_Roughness.png", "cars_Metallic.png" };
    ImageRGBA img[5];
    std::string err[5];
    bool ok[5] = {};
    std::thread th[5];
    for (int k = 0; k < 5; ++k)
        th[k] = std::thread([&, k] { ok[k] = loadPng(dir + "\\" + names[k], img[k], err[k]); });
    for (std::thread& t : th) t.join();
    for (int k = 0; k < 5; ++k) if (!ok[k]) { m_error = "cars: " + err[k]; return false; }
    for (int k = 1; k < 5; ++k)
        if (img[k].width != img[0].width || img[k].height != img[0].height) {
            m_error = "cars: the atlas maps differ in size";
            return false;
        }

    const int w = img[0].width, h = img[0].height;
    std::vector<uint8_t> orm((size_t)w * h * 4);
    for (size_t i = 0; i < (size_t)w * h; ++i) {
        orm[i * 4 + 0] = img[2].pixels[i * 4];
        orm[i * 4 + 1] = img[3].pixels[i * 4];
        orm[i * 4 + 2] = img[4].pixels[i * 4];
        orm[i * 4 + 3] = 255;
    }
    const uint8_t* src[3] = { img[0].pixels.data(), img[1].pixels.data(), orm.data() };
    for (int k = 0; k < 3; ++k) {
        D3D11_TEXTURE2D_DESC td = {};
        td.Width = (UINT)w;
        td.Height = (UINT)h;
        td.MipLevels = 0;
        td.ArraySize = 1;
        td.Format = k == 0 ? DXGI_FORMAT_R8G8B8A8_UNORM_SRGB : DXGI_FORMAT_R8G8B8A8_UNORM;
        td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_DEFAULT;
        td.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
        td.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;
        if (FAILED(gfx.device()->CreateTexture2D(&td, nullptr, &m_tex[k])) ||
            FAILED(gfx.device()->CreateShaderResourceView(m_tex[k], nullptr, &m_srv[k]))) {
            m_error = "cars: no atlas texture";
            return false;
        }
        gfx.context()->UpdateSubresource(m_tex[k], 0, nullptr, src[k], (UINT)w * 4, 0);
        gfx.context()->GenerateMips(m_srv[k]);
    }
    return true;
}

// ---------------------------------------------------------------- drawing ---
void CarBodies::addMesh(ID3D11Buffer* vb, ID3D11Buffer* ib, uint32_t first, uint32_t count,
                        const Mat4& world, const CarLook& k) {
    if (!vb || !ib || count == 0) return;
    Item it = { vb, ib, first, count, (uint32_t)m_inst.size() };
    m_items.push_back(it);
    CarInstance c;
    for (int r = 0; r < 3; ++r)
        for (int q = 0; q < 4; ++q) c.w[r][q] = world.m[q][r];
    auto put = [](float* d, const Vec3& v, float w) { d[0] = v.x; d[1] = v.y; d[2] = v.z; d[3] = w; };
    put(c.paint, k.paint, k.flake);
    put(c.paint2, k.paint2, k.dirt);
    c.lampA[0] = k.head; c.lampA[1] = k.tail; c.lampA[2] = k.brake; c.lampA[3] = k.reverse;
    c.lampB[0] = k.indL; c.lampB[1] = k.indR; c.lampB[2] = k.beacon; c.lampB[3] = k.sign;
    put(c.rim, k.rim, k.seed);
    put(c.cabin, k.cabin, k.damage);
    for (int q = 0; q < 4; ++q) c.dead[q] = k.dead[q];
    c.coat[0] = k.coatRough;
    c.coat[1] = k.tint;
    c.coat[2] = 0.0f;
    c.coat[3] = (k.running ? 1.0f : 0.0f) + (k.sporty ? 2.0f : 0.0f);
    m_inst.push_back(c);
}

void CarBodies::addRange(CarKind k, const CarRange& r, const Mat4& world, const CarLook& look) {
    const CarModel* m = model(k);
    if (m) addMesh(m->vb(), m->ib(), r.first, r.count, world, look);
}

void CarBodies::flush(Renderer& gfx, bool depthOnly, bool glass) {
    if (m_items.empty()) return;
    if (!m_ready) { m_items.clear(); m_inst.clear(); return; }
    ID3D11DeviceContext* ctx = gfx.context();
    const bool pre = gfx.inDepthPrepass();

    // Same mesh next to itself: that is what turns into one instanced draw.
    std::stable_sort(m_items.begin(), m_items.end(), [](const Item& a, const Item& b) {
        if (a.vb != b.vb) return std::less<ID3D11Buffer*>()(a.vb, b.vb);
        return a.first < b.first;
    });
    m_sorted.clear();
    for (const Item& it : m_items) m_sorted.push_back(m_inst[it.inst]);

    const uint32_t need = (uint32_t)m_sorted.size();
    if (need > m_instCap) {
        safeRelease(m_instVB);
        m_instCap = std::max(need * 2u, 128u);
        D3D11_BUFFER_DESC bd = {};
        bd.ByteWidth = m_instCap * (UINT)sizeof(CarInstance);
        bd.Usage = D3D11_USAGE_DYNAMIC;
        bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(gfx.device()->CreateBuffer(&bd, nullptr, &m_instVB))) m_instCap = 0;
    }
    D3D11_MAPPED_SUBRESOURCE map = {};
    if (!m_instVB || FAILED(ctx->Map(m_instVB, 0, D3D11_MAP_WRITE_DISCARD, 0, &map))) {
        m_items.clear();
        m_inst.clear();
        return;
    }
    std::memcpy(map.pData, m_sorted.data(), need * sizeof(CarInstance));
    ctx->Unmap(m_instVB, 0);

    ctx->IASetInputLayout(m_il);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx->VSSetShader(pre ? m_vsPre : (depthOnly ? m_vsShadow : m_vs), nullptr, 0);
    ctx->PSSetShader(pre ? m_psPre : (depthOnly ? m_psShadow : (glass ? m_psGlass : m_ps)), nullptr, 0);
    if (!depthOnly && !pre) ctx->PSSetShaderResources(16, 3, m_srv);

    ID3D11BlendState* oldBS = nullptr;
    float oldF[4] = {};
    UINT oldMask = 0;
    ID3D11RasterizerState* oldRS = nullptr;
    ID3D11DepthStencilState* oldDS = nullptr;
    UINT oldRef = 0;
    if (glass) {
        ctx->OMGetBlendState(&oldBS, oldF, &oldMask);
        ctx->RSGetState(&oldRS);
        ctx->OMGetDepthStencilState(&oldDS, &oldRef);
        const float f[4] = { 0, 0, 0, 0 };
        ctx->OMSetBlendState(m_bsPremul, f, 0xFFFFFFFFu);
        ctx->RSSetState(m_rsTwoSided);
        ctx->OMSetDepthStencilState(m_dsRead, 0);
    }

    for (size_t i = 0; i < m_items.size();) {
        size_t j = i;
        while (j < m_items.size() && m_items[j].vb == m_items[i].vb && m_items[j].ib == m_items[i].ib &&
               m_items[j].first == m_items[i].first && m_items[j].count == m_items[i].count) ++j;
        ID3D11Buffer* vbs[2] = { m_items[i].vb, m_instVB };
        const UINT strides[2] = { (UINT)sizeof(CarVertex), (UINT)sizeof(CarInstance) };
        const UINT offs[2] = { 0, 0 };
        ctx->IASetVertexBuffers(0, 2, vbs, strides, offs);
        ctx->IASetIndexBuffer(m_items[i].ib, DXGI_FORMAT_R32_UINT, 0);
        ctx->DrawIndexedInstanced(m_items[i].count, (UINT)(j - i), m_items[i].first, 0, (UINT)i);
        ++m_draws;
        m_tris += m_items[i].count / 3 * (uint32_t)(j - i);
        i = j;
    }

    if (glass) {
        ctx->OMSetBlendState(oldBS, oldF, oldMask);
        ctx->RSSetState(oldRS);
        ctx->OMSetDepthStencilState(oldDS, oldRef);
        safeRelease(oldBS);
        safeRelease(oldRS);
        safeRelease(oldDS);
    }
    ID3D11Buffer* none[2] = {};
    const UINT zero[2] = {};
    ctx->IASetVertexBuffers(0, 2, none, zero, zero);
    m_items.clear();
    m_inst.clear();
}

} // namespace pm
