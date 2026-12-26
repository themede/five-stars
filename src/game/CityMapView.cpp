// CityMapView.cpp - the city as a model on a table. See CityMapView.h.
#include "CityMapView.h"
#include "../world/NewYorkRender.h"
#include "../world/Roads.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace pm {
namespace {
constexpr uint32_t kShadowMap = 4096;

struct ViewCB { Mat4 viewProj, light; float eye[4], fwd[4], sun[4], screen[4], haze[4], more[4]; };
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
    switch (nyBase(s)) {
    case NySkin::Metal:    return kMetal;
    case NySkin::Pavement: return kPaved;
    case NySkin::Asphalt:  return kDeck;
    case NySkin::Grass:    return kGreen;
    default:               return kHouse;
    }
}

// Quiet paint, sRGB: what a kind of house is built of, and the shade of its part of town.
Vec3 kindPaint(NyZone z) {
    switch (z) {
    case NyZone::Tower:      return Vec3(.60f, .65f, .72f);
    case NyZone::Midrise:    return Vec3(.72f, .67f, .60f);
    case NyZone::Tenement:   return Vec3(.70f, .52f, .46f);
    case NyZone::Brownstone: return Vec3(.62f, .48f, .40f);
    case NyZone::Warehouse:  return Vec3(.64f, .55f, .44f);
    case NyZone::Loft:       return Vec3(.66f, .53f, .45f);
    case NyZone::Frame:      return Vec3(.72f, .72f, .60f);
    case NyZone::Shops:      return Vec3(.75f, .67f, .52f);
    case NyZone::Flats:      return Vec3(.69f, .56f, .50f);
    case NyZone::Quay:
    case NyZone::Shore:      return Vec3(.54f, .62f, .67f);
    case NyZone::Fair:       return Vec3(.74f, .64f, .66f);
    default:                 return Vec3(.77f, .74f, .67f);      // stone: what was built to be looked at
    }
}
struct PartOfTown { const char* name; Vec3 paint; };
const PartOfTown kParts[] = {
    { "MIDTOWN", { .60f, .66f, .75f } },       { "WEST SIDE", { .75f, .60f, .48f } },   { "EAST SIDE", { .73f, .56f, .56f } },
    { "WEST VILLAGE", { .62f, .67f, .52f } },  { "ALPHABET YARDS", { .74f, .68f, .47f } }, { "UPTOWN", { .66f, .59f, .72f } },
    { "THE COOPERAGE", { .72f, .57f, .44f } }, { "ROPEWALK HEIGHTS", { .74f, .54f, .50f } }, { "LARKIN AVENUE", { .73f, .67f, .50f } },
    { "BREAKWATER", { .56f, .68f, .69f } },    { "ANVIL TOWN", { .60f, .62f, .66f } },  { "MERIDIAN GARDENS", { .61f, .69f, .55f } },
    { "LONGARCH", { .72f, .59f, .66f } },      { "ORCHARD VILLAGE", { .75f, .70f, .56f } } };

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
        !compileGpuProgram(dev, path, "VSMain", "PSGlass", solid, 3, m_glass, m_err) ||
        !compileGpuProgram(dev, path, "VSRibbon", "PSReveal", ribbon, 3, m_open, m_err) ||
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
    SimpleMeshData sea, land, lawns, trees, roads[4];
    sheet(sea, -14000, -14000, 16000, 14000, -2.0f);
    for (const NyRect& r : NewYork::land()) sheet(land, r.x0, r.z0, r.x1, r.z1, -.06f);
    for (const NyBlock* b : plan.allBlocks()) for (const NyTree& t : b->trees) crown(trees, t);
    // The park is grown by NyGreen and has no sheet of its own any more: here it needs one.
    for (const NyBlock* b : plan.allBlocks())
        for (const NyBox& x : b->boxes)
            if (x.skin == NySkin::Grass && !x.drawn) sheet(lawns, x.center.x - x.half.x, x.center.z - x.half.z, x.center.x + x.half.x, x.center.z + x.half.z, x.center.y + x.half.y);
    for (const NyTree& t : moreTrees) crown(trees, t);
    for (int i = 0; i < net.linkCount(); ++i) road(roads[(int)net.link(i).cls], net, net.link(i));
    up(m_sea, sea); up(m_land, land); up(m_trees, trees);
    if (!lawns.idx.empty()) up(m_lawns, lawns);
    for (int i = 0; i < 4; ++i) up(m_roads[i], roads[i]);
    if (!m_cbView || !m_cbThing || !m_sea.vb || !m_land.vb) { m_err = "city map: no room for its meshes"; release(); return false; }
    m_city = &city;
    tint(plan);
    return true;
}

// The blocks come first in the list of chunks, in the plan's own order; what follows
// - the named houses, bridges, decks - is stone of the part of town it stands in.
void CityMapView::tint(const NewYork& plan) {
    const std::vector<const NyBlock*> blocks = plan.allBlocks();
    const std::vector<NewYorkRender::Chunk>& chunks = m_city->chunks();
    std::vector<int> keys;
    m_tints.clear();
    m_wears.assign(chunks.size(), 0);
    for (size_t i = 0; i < chunks.size(); ++i) {
        const NyZone zone = i < blocks.size() ? blocks[i]->zone : NyZone::Landmark;
        const Vec3 at = i < blocks.size() ? blocks[i]->centre() : (chunks[i].lo + chunks[i].hi) * .5f;
        int part = -1;
        float best = 1e18f;
        const bool afloat = i >= blocks.size() && at.x > 700.0f && at.x < 1950.0f;      // piers, ships, the bridge
        for (const NyLabel& l : plan.labels()) {
            if (afloat || l.rank != 0 || lengthXZ(l.pos - at) >= best) continue;
            for (int k = 0; k < (int)(sizeof(kParts) / sizeof(kParts[0])); ++k)
                if (!std::strcmp(kParts[k].name, l.text)) { part = k; best = lengthXZ(l.pos - at); }
        }
        const int key = (int)zone * 64 + part + 1;
        size_t t = 0;
        while (t < keys.size() && keys[t] != key) ++t;
        if (t == keys.size()) {
            const Vec3 kind = kindPaint(zone), full = part < 0 ? kind : lerp(kind, kParts[part].paint, .5f);
            // Three quarters of the colour: it is still a model, not a toy.
            const Vec3 wall = lerp(Vec3((full.x + full.y + full.z) / 3.0f), full, .74f);
            const Vec3 roof = lerp(wall, Vec3(.80f, .80f, .80f), .42f) + Vec3(.05f);
            keys.push_back(key);
            m_tints.push_back({ { wall.x, wall.y, wall.z }, { roof.x, roof.y, roof.z } });
        }
        m_wears[i] = (int)t;
    }
}

void CityMapView::release() {
    m_city = nullptr;
    for (GpuMesh* m : { &m_sea, &m_land, &m_lawns, &m_trees, &m_roads[0], &m_roads[1], &m_roads[2], &m_roads[3] }) m->release();
    for (gpu::Texture** t : { &m_color, &m_depth, &m_shadow, &m_reveal }) if (*t) { (*t)->release(); *t = nullptr; }
    for (gpu::ConstantBuffer** c : { &m_cbView, &m_cbThing }) if (*c) { (*c)->release(); *c = nullptr; }
    m_tints.clear(); m_wears.clear();
    m_glass.release(); m_open.release();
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
        for (gpu::Texture** t : { &m_color, &m_depth, &m_reveal }) { (*t)->release(); *t = nullptr; }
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
        d.samples = 1;
        d.format = VK_FORMAT_R32G32_SFLOAT;
        d.usage = gpu::UsageColor | gpu::UsageSampled;
        m_reveal = dev->createTexture(d);
    }
    return m_shadow && m_color && m_depth && m_reveal;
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
    // Houses in the paint of their street; metal takes only a little of it.
    auto wearTint = [&](Look k, int t, float much) {
        if (shadow) return;
        for (int i = 0; i < 3; ++i) {
            k.wall[i] = lerpf(k.wall[i], m_tints[(size_t)t].wall[i], much);
            k.roof[i] = lerpf(k.roof[i], m_tints[(size_t)t].roof[i], much);
        }
        wear(k);
    };
    auto put = [&](const GpuMesh& m) {
        if (!m.vb || !m.ib) return;
        dev->setVertexBuffer(m.vb, m.stride);
        dev->setIndexBuffer(m.ib);
        dev->drawIndexed(m.indexCount, m.first);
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
    const NewYorkRender::Chunk* first = m_city->chunks().data();
    auto tintOf = [&](const NewYorkRender::Chunk* c) { return m_wears[(size_t)(c - first)]; };
    if (!shadow) std::sort(seen.begin(), seen.end(), [&](const auto* a, const auto* b) { return tintOf(a) != tintOf(b) ? tintOf(a) < tintOf(b) : a < b; });
    if (!shadow) {
        m_stats.chunks = (int)seen.size();
        wear(kSea); put(m_sea);
        wear(kLand); put(m_land);
        wear(kGreen); put(m_lawns);
        for (int i = 0; i < 4; ++i) { wear(kRoad[i]); put(m_roads[i]); }
    }
    for (int s = 0; s < (int)NySkin::Count; ++s) {
        const NySkin under = nyBase((NySkin)s);
        const bool flat = under == NySkin::Pavement || under == NySkin::Grass;
        if (shadow && flat) continue;
        const Look& look = lookOf((NySkin)s);
        const float much = &look == &kHouse ? 1.0f : &look == &kMetal ? .35f : 0.0f;
        if (much == 0.0f) wear(look);
        int worn = -1;
        for (const NewYorkRender::Chunk* c : seen) {
            if (!c->mesh[s].vb) continue;
            if (much > 0.0f && tintOf(c) != worn) { worn = tintOf(c); wearTint(look, worn, much); }
            put(c->mesh[s]);
        }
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
    v.more[0] = (float)m_color->desc().samples; v.more[1] = v.more[2] = v.more[3] = 0;
    m_cbView->update(&v, sizeof(v));

    dev->setCB(9, m_cbView);
    dev->setCB(11, m_cbThing);
    dev->setBlend(gpu::Blend::Opaque);
    dev->setTopology(gpu::Topology::Triangles);
    dev->setDepth(gpu::DepthState());
    dev->clearTextures(10, 4);

    gpu::RasterState bias;
    bias.cull = VK_CULL_MODE_NONE;
    bias.depthBias = 2.0f; bias.slopeBias = 2.0f;
    dev->setRaster(bias);
    dev->setRenderTargets(nullptr, 0, m_shadow->target());
    dev->clearDepth(m_shadow->target(), 1.0f);
    dev->setViewport(0, 0, (float)kShadowMap, (float)kShadowMap);
    dev->setProgram(m_caster.prog);
    casters(v.light, cam.eye, true);

    // ---- the way and the marker, laid out before the houses that will let them through
    static thread_local std::vector<RibbonVertex> rib, open;
    rib.clear(); open.clear();
    auto quad = [](std::vector<RibbonVertex>& to, const RibbonVertex& a, const RibbonVertex& b, const RibbonVertex& c, const RibbonVertex& d) {
        for (const RibbonVertex* p : { &a, &b, &c, &a, &c, &d }) to.push_back(*p);
    };
    const float unit = (float)height / 1080.0f, sharp = cam.distance * map.pixelsPerMetre();
    auto deep = [&](const Vec3& p) { return dot(p - cam.eye, cam.fwd); };
    auto pixel = [&](const Vec3& p) { return std::max(deep(p), zn) / sharp; };              // metres
    const std::vector<Vec3>& way = map.route();
    // The strip faces the eye: as wide on the screen from anywhere, or as a lane close to.
    auto flat = [&](const Vec3& d) { return Vec3(dot(d, cam.right), dot(d, cam.up), 0); };
    auto seen2 = [&](const Vec3& a, const Vec3& b) {
        const float za = std::max(deep(a), zn), zb = std::max(deep(b), zn);
        return normalizeSafe(flat(b - cam.eye) * (1.0f / zb) - flat(a - cam.eye) * (1.0f / za), Vec3(0, 0, 0));
    };
    auto edge = [&](size_t i) {
        const bool in = i > 0 && deep(way[i - 1]) > zn, on = i + 1 < way.size() && deep(way[i + 1]) > zn;
        Vec3 a = in ? seen2(way[i - 1], way[i]) : Vec3(0, 0, 0), b = on ? seen2(way[i], way[i + 1]) : a;
        if (!in) a = b;
        const Vec3 t = normalizeSafe(a + b, b);
        const float half = std::max(5.5f * unit * pixel(way[i]), 2.4f) / std::max(dot(t, b), .5f);
        return (cam.right * t.y - cam.up * t.x) * half;
    };
    auto ground = [&](size_t i) {
        const Vec3 a = i > 0 ? way[i] - way[i - 1] : way[i + 1] - way[i], b = i + 1 < way.size() ? way[i + 1] - way[i] : a;
        const Vec3 da = normalizeSafe(Vec3(a.x, 0, a.z), Vec3(0, 0, 1)), db = normalizeSafe(Vec3(b.x, 0, b.z), da);
        const Vec3 t = normalizeSafe(da + db, da);
        return Vec3(t.z, 0, -t.x) * (std::max(12.0f, 30.0f * unit * pixel(way[i])) / std::max(dot(t, da), .5f));      // mitred
    };
    for (size_t i = 0; i + 1 < way.size(); ++i) {
        const Vec3 up(0, .9f, 0), g0 = ground(i), g1 = ground(i + 1);
        auto strip = [](const Vec3& p, float u) { return RibbonVertex{ p, { 0, 0, 0, 1 }, { u, 0 } }; };
        quad(open, strip(way[i] - g0, -1), strip(way[i + 1] - g1, -1), strip(way[i + 1] + g1, 1), strip(way[i] + g0, 1));
        if (deep(way[i]) <= zn || deep(way[i + 1]) <= zn) continue;
        const Vec3 s = edge(i), e = edge(i + 1);
        auto at = [](const Vec3& p, float u) { return RibbonVertex{ p, { .16f, .62f, 1.0f, 1.0f }, { u, -1 } }; };
        quad(rib, at(way[i] + up - s, -1), at(way[i + 1] + up - e, -1), at(way[i + 1] + up + e, 1), at(way[i] + up + s, 1));
    }
    if (map.hasMarker()) {
        const Vec3 foot = map.marker(), tip = foot + Vec3(0, std::max(70.0f, .16f * cam.distance), 0);
        const Vec3 right = cam.right * std::max(13.0f * unit * pixel(foot), 5.0f);
        auto at = [](const Vec3& p, float u, float w) { return RibbonVertex{ p, { 1.0f, .36f, .46f, .95f }, { u, w } }; };
        quad(rib, at(foot - right, -1, 0), at(tip - right, -1, 1), at(tip + right, 1, 1), at(foot + right, 1, 0));
        const float r = std::max(20.0f, 46.0f * unit * pixel(foot));
        auto spot = [&](float u, float w) { return RibbonVertex{ foot + Vec3(u * r, 0, w * r), { 1, 0, 0, 1 }, { u, w } }; };
        quad(open, spot(-1, -1), spot(-1, 1), spot(1, 1), spot(1, -1));
    }
    if (!open.empty()) {
        gpu::View* to = m_reveal->target();
        const float nothing[4] = {};
        gpu::RasterState both;
        both.cull = VK_CULL_MODE_NONE;
        gpu::DepthState none;
        none.test = none.write = false;
        dev->setRaster(both);
        dev->setDepth(none);
        dev->setBlend(gpu::Blend::Additive);
        dev->setRenderTargets(&to, 1, nullptr);
        dev->clearColor(to, nothing);
        dev->setViewport(0, 0, (float)width, (float)height);
        dev->setProgram(m_open.prog);
        dev->setVertexData(open.data(), open.size() * sizeof(RibbonVertex), (uint32_t)sizeof(RibbonVertex));
        dev->draw((uint32_t)open.size());
        dev->setBlend(gpu::Blend::Opaque);
        dev->setDepth(gpu::DepthState());
    }

    gpu::View* color = m_color->target();
    const float sky[4] = { haze.x, haze.y, haze.z, 1.0f };
    dev->setRaster(gpu::RasterState());
    dev->setRenderTargets(&color, 1, m_depth->target());
    dev->clearColor(color, sky);
    dev->clearDepth(m_depth->target(), 1.0f);
    dev->setViewport(0, 0, (float)width, (float)height);
    dev->setProgram(open.empty() ? m_solid.prog : m_glass.prog);
    if (!open.empty()) dev->setTexture(13, m_reveal->srv());
    dev->setTexture(10, m_shadow->srv());
    dev->setSampler(4, m_compare);
    casters(v.viewProj, cam.eye, false);
    dev->setTexture(10, nullptr);
    dev->setTexture(13, nullptr);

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

    if (!rib.empty()) {
        dev->setBlend(gpu::Blend::AlphaUI);
        dev->setProgram(m_ribbon.prog);
        dev->setVertexData(rib.data(), rib.size() * sizeof(RibbonVertex), (uint32_t)sizeof(RibbonVertex));
        dev->draw((uint32_t)rib.size());
    }
    dev->clearTextures(11, 2);
}

} // namespace pm
