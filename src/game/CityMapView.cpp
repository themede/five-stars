// CityMapView.cpp - the city as a model on a table. See CityMapView.h.
#include "CityMapView.h"
#include "../world/NewYorkRender.h"
#include "../world/Roads.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
constexpr uint32_t kShadowMap = 4096;

struct ViewCB { Mat4 viewProj, light; float eye[4], fwd[4], sun[4], screen[4], haze[4]; };
struct ThingCB { float wall[4], roof[4]; };
struct RibbonVertex { Vec3 pos; float col[4]; float uv[2]; };

float linear(float c) { return c <= 0.04045f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f); }

// One look: what the walls are, what lies flat, how much of the mesh's own colour stays.
struct Look { float wall[3], roof[3], keep; bool rise; };
const Look kHouse  = { { .60f, .62f, .67f }, { .74f, .76f, .80f }, .55f, true };
const Look kMetal  = { { .46f, .52f, .58f }, { .52f, .58f, .64f }, .20f, false };
const Look kPaved  = { { .37f, .40f, .45f }, { .37f, .40f, .45f }, .10f, false };
const Look kDeck   = { { .30f, .32f, .36f }, { .30f, .32f, .36f }, .00f, false };
const Look kGreen  = { { .30f, .47f, .32f }, { .30f, .47f, .32f }, .25f, false };
const Look kGlass  = { { .33f, .43f, .54f }, { .33f, .43f, .54f }, .00f, false };
const Look kTree   = { { .25f, .43f, .28f }, { .36f, .56f, .37f }, .00f, false };
const Look kLand   = { { .31f, .34f, .38f }, { .31f, .34f, .38f }, .00f, false };
const Look kSea    = { { .10f, .25f, .36f }, { .10f, .25f, .36f }, .00f, false };
const Look kRoad[4] = {
    { { .52f, .55f, .60f }, { .52f, .55f, .60f }, 0, false },      // street
    { { .70f, .72f, .76f }, { .70f, .72f, .76f }, 0, false },      // avenue
    { { .96f, .64f, .22f }, { .96f, .64f, .22f }, 0, false },      // highway
    { { .84f, .56f, .24f }, { .84f, .56f, .24f }, 0, false } };    // ramp
const float kHaze[3] = { .12f, .26f, .36f };

const Look& lookOf(NySkin s) {
    switch (s) {
    case NySkin::Metal:    return kMetal;
    case NySkin::Pavement: return kPaved;
    case NySkin::Asphalt:  return kDeck;
    case NySkin::Grass:    return kGreen;
    default:               return kHouse;
    }
}

void sheet(SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d) {
    const uint32_t at = (uint32_t)m.verts.size();
    for (const Vec3& p : { a, b, c, d }) {
        SimpleVertex v;
        v.pos = p; v.nrm = Vec3(0, 1, 0); v.col = Vec3(.4f);
        m.verts.push_back(v);
    }
    for (uint32_t i : { 0u, 1u, 2u, 0u, 2u, 3u }) m.idx.push_back(at + i);
}
void sheet(SimpleMeshData& m, float x0, float z0, float x1, float z1, float y) {
    sheet(m, Vec3(x0, y, z1), Vec3(x1, y, z1), Vec3(x1, y, z0), Vec3(x0, y, z0));
}

// A crown: two rings between a foot and a tip, six sides.
void crown(SimpleMeshData& m, const NyTree& t) {
    const uint32_t at = (uint32_t)m.verts.size();
    const float r = std::max(t.radius, 1.0f), mid = std::max(t.height - r, 0.6f * t.height);
    const Vec3 c(t.pos.x, t.pos.y + mid, t.pos.z);
    auto put = [&](const Vec3& n) {
        SimpleVertex v;
        v.pos = c + n * r; v.nrm = n; v.col = Vec3(.4f);
        m.verts.push_back(v);
    };
    put(Vec3(0, -1, 0));
    for (float lift : { -.35f, .5f })
        for (int k = 0; k < 6; ++k) {
            const float a = (float)k * PI / 3.0f + (float)t.seed + lift, w = std::sqrt(1.0f - lift * lift);
            put(Vec3(std::cos(a) * w, lift, std::sin(a) * w));
        }
    put(Vec3(0, 1, 0));
    for (uint32_t k = 0; k < 6; ++k) {
        const uint32_t a = 1 + k, b = 1 + (k + 1) % 6;
        for (uint32_t i : { 0u, a, b, a, a + 6, b, b, a + 6, b + 6, a + 6, 13u, b + 6 }) m.idx.push_back(at + i);
    }
}

void road(SimpleMeshData& m, const RoadNet& net, const RoadLink& L) {
    // What matters more lies on top where two meet.
    const float lift = L.cls == RoadClass::Street ? .05f : L.cls == RoadClass::Avenue ? .09f : L.cls == RoadClass::Ramp ? .25f : .32f;
    const float half = L.halfWidth() * (L.fast() ? 1.0f : .92f);
    const Vec3 up(0, lift, 0);
    if (L.shape < 0) {
        const Vec3 a = net.node(L.a).pos + up, b = net.node(L.b).pos + up, s = L.right * half;
        sheet(m, a - s, b - s, b + s, a + s);
        return;
    }
    const RoadShape& S = net.shape(L.shape);
    for (size_t i = 0; i + 1 < S.p.size(); ++i)
        sheet(m, S.p[i] + up - S.right[i] * half, S.p[i + 1] + up - S.right[i + 1] * half,
                 S.p[i + 1] + up + S.right[i + 1] * half, S.p[i] + up + S.right[i] * half);
}
}

bool CityMapView::create(Renderer& gfx, const NewYorkRender& city, const NewYork& plan, const RoadNet& net,
                         const std::vector<NyTree>& moreTrees) {
    release();
    m_gfx = &gfx;
    gpu::Device* dev = gfx.device();
    static const gpu::VertexElement solid[] = {
        { "POSITION", 0, VK_FORMAT_R32G32B32_SFLOAT, 0 },
        { "NORMAL",   0, VK_FORMAT_A2B10G10R10_SNORM_PACK32, 12 },
        { "COLOR",    0, VK_FORMAT_R32G32B32_SFLOAT, 16 } };
    static const gpu::VertexElement ribbon[] = {
        { "POSITION", 0, VK_FORMAT_R32G32B32_SFLOAT, 0 },
        { "COLOR",    0, VK_FORMAT_R32G32B32A32_SFLOAT, 12 },
        { "TEXCOORD", 0, VK_FORMAT_R32G32_SFLOAT, 28 } };
    const std::wstring path = gfx.shaderDir() + L"citymap.hlsl";
    if (!compileGpuProgram(dev, path, "VSMain", "PSMain", solid, 3, m_solid, m_err) ||
        !compileGpuProgram(dev, path, "VSShadow", "PSShadow", solid, 3, m_caster, m_err) ||
        !compileGpuProgram(dev, path, "VSFull", "PSCompose", nullptr, 0, m_compose, m_err) ||
        !compileGpuProgram(dev, path, "VSRibbon", "PSRibbon", ribbon, 3, m_ribbon, m_err)) { release(); return false; }
    m_cbView = dev->createConstantBuffer(sizeof(ViewCB));
    m_cbThing = dev->createConstantBuffer(sizeof(ThingCB));
    gpu::SamplerDesc sd;
    sd.compare = true;
    sd.mip = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    m_compare = dev->sampler(sd);

    auto up = [&](GpuMesh& to, const SimpleMeshData& from) { to = gfx.createSimpleMesh(from.verts, from.idx); };
    SimpleMeshData sea, land, trees, roads[4];
    sheet(sea, -14000, -14000, 16000, 14000, -2.0f);
    for (const NyRect& r : NewYork::land()) sheet(land, r.x0, r.z0, r.x1, r.z1, -.06f);
    for (const NyBlock* b : plan.allBlocks()) for (const NyTree& t : b->trees) crown(trees, t);
    for (const NyTree& t : moreTrees) crown(trees, t);
    for (int i = 0; i < net.linkCount(); ++i) road(roads[(int)net.link(i).cls], net, net.link(i));
    up(m_sea, sea); up(m_land, land); up(m_trees, trees);
    for (int i = 0; i < 4; ++i) up(m_roads[i], roads[i]);
    if (!m_cbView || !m_cbThing || !m_sea.vb || !m_land.vb) { m_err = "city map: no room for its meshes"; release(); return false; }
    m_city = &city;
    return true;
}

void CityMapView::release() {
    m_city = nullptr;
    for (GpuMesh* m : { &m_sea, &m_land, &m_trees, &m_roads[0], &m_roads[1], &m_roads[2], &m_roads[3] }) m->release();
    for (gpu::Texture** t : { &m_color, &m_depth, &m_shadow }) if (*t) { (*t)->release(); *t = nullptr; }
    for (gpu::ConstantBuffer** c : { &m_cbView, &m_cbThing }) if (*c) { (*c)->release(); *c = nullptr; }
    m_solid.release(); m_caster.release(); m_compose.release(); m_ribbon.release();
}

// Made when the map is first opened, and again when the window has another size.
bool CityMapView::targets(int width, int height) {
    gpu::Device* dev = m_gfx->device();
    if (!m_shadow) {
        gpu::TextureDesc d;
        d.width = d.height = kShadowMap;
        d.format = VK_FORMAT_D32_SFLOAT;
        d.usage = gpu::UsageDepth | gpu::UsageSampled;
        m_shadow = dev->createTexture(d);
    }
    if (m_color && ((int)m_color->width() != width || (int)m_color->height() != height))
        for (gpu::Texture** t : { &m_color, &m_depth }) { (*t)->release(); *t = nullptr; }
    if (!m_color) {
        gpu::TextureDesc d;
        d.width = (uint32_t)width; d.height = (uint32_t)height;
        d.format = VK_FORMAT_R16G16B16A16_SFLOAT;
        d.samples = std::max(2u, std::min(4u, dev->maxSamples(d.format)));
        d.usage = gpu::UsageColor | gpu::UsageSampled;
        m_color = dev->createTexture(d);
        d.format = VK_FORMAT_D32_SFLOAT;
        d.usage = gpu::UsageDepth | gpu::UsageSampled;
        m_depth = dev->createTexture(d);
    }
    return m_shadow && m_color && m_depth;
}

void CityMapView::casters(const Mat4& viewProj, const Vec3& eye, bool shadow) {
    gpu::Device* dev = m_gfx->device();
    const Frustum view(viewProj);
    size_t& tris = shadow ? m_stats.shadowTris : m_stats.tris;
    auto wear = [&](const Look& k) {
        if (shadow) return;
        ThingCB c;
        for (int i = 0; i < 3; ++i) { c.wall[i] = linear(k.wall[i]); c.roof[i] = linear(k.roof[i]); }
        c.wall[3] = k.keep; c.roof[3] = &k == &kGlass ? 2.0f : k.rise ? 1.0f : 0.0f;
        m_cbThing->update(&c, sizeof(c));
    };
    auto put = [&](const GpuMesh& m) {
        if (!m.vb || !m.ib) return;
        dev->setVertexBuffer(m.vb, m.stride);
        dev->setIndexBuffer(m.ib);
        dev->drawIndexed(m.indexCount);
        tris += m.indexCount / 3;
    };
    static thread_local std::vector<const NewYorkRender::Chunk*> seen;
    seen.clear();
    for (const NewYorkRender::Chunk& c : m_city->chunks()) {
        if (c.hi.y < -.5f || c.lo.x > c.hi.x) continue;                       // under the ground, or empty
        if (c.range > 0.0f) {
            const float dx = std::max(std::max(c.lo.x - eye.x, eye.x - c.hi.x), 0.0f);
            const float dz = std::max(std::max(c.lo.z - eye.z, eye.z - c.hi.z), 0.0f);
            if (dx * dx + dz * dz + eye.y * eye.y > sq(2.2f * c.range)) continue;
        }
        if (view.sees(c.lo, c.hi)) seen.push_back(&c);
    }
    if (!shadow) {
        m_stats.chunks = (int)seen.size();
        wear(kSea); put(m_sea);
        wear(kLand); put(m_land);
        for (int i = 0; i < 4; ++i) { wear(kRoad[i]); put(m_roads[i]); }
    }
    for (int s = 0; s < (int)NySkin::Count; ++s) {
        const bool flat = s == (int)NySkin::Pavement || s == (int)NySkin::Grass;
        if (shadow && flat) continue;
        wear(lookOf((NySkin)s));
        for (const NewYorkRender::Chunk* c : seen) put(c->mesh[s]);
    }
    wear(kTree); put(m_trees);
    if (shadow) return;
    gpu::RasterState on;                             // panes lie on their walls
    on.depthBias = -14.0f; on.slopeBias = -.5f;
    dev->setRaster(on);
    wear(kGlass);
    for (const NewYorkRender::Chunk* c : seen) {
        const Vec3 q(clampf(eye.x, c->lo.x, c->hi.x), clampf(eye.y, c->lo.y, c->hi.y), clampf(eye.z, c->lo.z, c->hi.z));
        if (length(q - eye) < 1300.0f) put(c->panes);
    }
}

void CityMapView::render(const CityMap& map, int width, int height) {
    if (!m_city || width < 8 || height < 8 || !targets(width, height)) return;
    gpu::Device* dev = m_gfx->device();
    m_stats = Stats{};
    const MapCamera cam = map.camera();
    const float aspect = (float)width / (float)height;
    const float zn = std::max(.08f * cam.distance, 2.0f);
    ViewCB v;
    v.viewProj = matLookAtLH(cam.eye, cam.eye + cam.fwd, Vec3(0, 1, 0)) *
                 matPerspectiveLH(cam.fov, aspect, zn, 9.0f * cam.distance + 3000.0f);

    // The sun stands to the left of the view's north, so fronts and sides differ. Its
    // map covers what the screen shows, moved in whole texels so that edges hold still.
    const Vec3 sun = normalize(Vec3(-.52f, .74f, -.42f));
    const float reach = clampf(1.25f * cam.distance, 220.0f, 3200.0f), texel = 2.0f * reach / (float)kShadowMap;
    Vec3 mid = cam.centre + normalizeSafe(Vec3(cam.fwd.x, 0, cam.fwd.z), Vec3(0, 0, 1)) * (.30f * cam.distance * -cam.fwd.y);
    const Vec3 side = normalize(cross(Vec3(0, 1, 0), -sun)), top = cross(-sun, side);
    mid = mid - side * std::fmod(dot(mid, side), texel) - top * std::fmod(dot(mid, top), texel);
    const float back = reach + 600.0f;
    v.light = matLookAtLH(mid + sun * back, mid, Vec3(0, 1, 0)) * matOrthoLH(2 * reach, 2 * reach, 1.0f, 2 * back);
    const float tanHalf = std::tan(.5f * cam.fov);
    auto four = [](float* to, const Vec3& a, float w) { to[0] = a.x; to[1] = a.y; to[2] = a.z; to[3] = w; };
    four(v.eye, cam.eye, cam.distance);
    four(v.fwd, cam.fwd, tanHalf);
    four(v.sun, sun, 1.0f / (float)kShadowMap);
    v.screen[0] = (float)width; v.screen[1] = (float)height; v.screen[2] = 1.0f / (float)width; v.screen[3] = 1.0f / (float)height;
    const Vec3 haze(linear(kHaze[0]), linear(kHaze[1]), linear(kHaze[2]));
    four(v.haze, haze, zn);
    m_cbView->update(&v, sizeof(v));

    dev->setCB(9, m_cbView);
    dev->setCB(11, m_cbThing);
    dev->setBlend(gpu::Blend::Opaque);
    dev->setTopology(gpu::Topology::Triangles);
    dev->setDepth(gpu::DepthState());
    dev->clearTextures(10, 3);

    gpu::RasterState bias;
    bias.cull = VK_CULL_MODE_NONE;
    bias.depthBias = 2.0f; bias.slopeBias = 2.0f;
    dev->setRaster(bias);
    dev->setRenderTargets(nullptr, 0, m_shadow->target());
    dev->clearDepth(m_shadow->target(), 1.0f);
    dev->setViewport(0, 0, (float)kShadowMap, (float)kShadowMap);
    dev->setProgram(m_caster.prog);
    casters(v.light, cam.eye, true);

    gpu::View* color = m_color->target();
    const float sky[4] = { haze.x, haze.y, haze.z, 1.0f };
    dev->setRaster(gpu::RasterState());
    dev->setRenderTargets(&color, 1, m_depth->target());
    dev->clearColor(color, sky);
    dev->clearDepth(m_depth->target(), 1.0f);
    dev->setViewport(0, 0, (float)width, (float)height);
    dev->setProgram(m_solid.prog);
    dev->setTexture(10, m_shadow->srv());
    dev->setSampler(4, m_compare);
    casters(v.viewProj, cam.eye, false);
    dev->setTexture(10, nullptr);

    gpu::View* out = dev->backbuffer()->target();
    gpu::RasterState both;
    both.cull = VK_CULL_MODE_NONE;
    gpu::DepthState none;
    none.test = none.write = false;
    dev->setRaster(both);
    dev->setDepth(none);
    dev->setRenderTargets(&out, 1, nullptr);
    dev->setViewport(0, 0, (float)width, (float)height);
    dev->setTexture(11, m_color->srv());
    dev->setTexture(12, m_depth->srv());
    dev->setProgram(m_compose.prog);
    dev->draw(3);

    // The way there, as wide as a lane or as six points of the screen.
    static thread_local std::vector<RibbonVertex> rib;
    rib.clear();
    auto quad = [&](const RibbonVertex& a, const RibbonVertex& b, const RibbonVertex& c, const RibbonVertex& d) {
        for (const RibbonVertex* p : { &a, &b, &c, &a, &c, &d }) rib.push_back(*p);
    };
    const std::vector<Vec3>& way = map.route();
    const float half = std::max(2.4f, 5.0f * (float)height / 1080.0f / map.pixelsPerMetre());
    auto across = [&](size_t i) {
        const Vec3 a = i > 0 ? way[i] - way[i - 1] : way[i + 1] - way[i], b = i + 1 < way.size() ? way[i + 1] - way[i] : a;
        const Vec3 da = normalizeSafe(Vec3(a.x, 0, a.z), Vec3(0, 0, 1)), db = normalizeSafe(Vec3(b.x, 0, b.z), da);
        const Vec3 t = normalizeSafe(da + db, da);
        return Vec3(t.z, 0, -t.x) * (half / std::max(dot(t, da), .5f));       // mitred
    };
    for (size_t i = 0; i + 1 < way.size(); ++i) {
        const Vec3 up(0, .9f, 0), s = across(i), e = across(i + 1);
        auto at = [](const Vec3& p, float u) { return RibbonVertex{ p, { .25f, .78f, 1.0f, 1.0f }, { u, -1 } }; };
        quad(at(way[i] + up - s, -1), at(way[i + 1] + up - e, -1), at(way[i + 1] + up + e, 1), at(way[i] + up + s, 1));
    }
    if (map.hasMarker()) {
        const Vec3 right = normalizeSafe(cross(Vec3(0, 1, 0), cam.fwd), Vec3(1, 0, 0)) * (half * 2.6f);
        const Vec3 foot = map.marker(), tip = foot + Vec3(0, std::max(70.0f, .16f * cam.distance), 0);
        auto at = [](const Vec3& p, float u, float w) { return RibbonVertex{ p, { 1.0f, .36f, .46f, .95f }, { u, w } }; };
        quad(at(foot - right, -1, 0), at(tip - right, -1, 1), at(tip + right, 1, 1), at(foot + right, 1, 0));
    }
    if (!rib.empty()) {
        dev->setBlend(gpu::Blend::AlphaUI);
        dev->setProgram(m_ribbon.prog);
        dev->setVertexData(rib.data(), rib.size() * sizeof(RibbonVertex), (uint32_t)sizeof(RibbonVertex));
        dev->draw((uint32_t)rib.size());
    }
    dev->clearTextures(11, 2);
}

} // namespace pm
