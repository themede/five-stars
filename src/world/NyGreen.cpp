#include "NyGreen.h"
#include "NySeasons.h"
#include "../render/Renderer.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm {
namespace {

constexpr float kLawnY = 0.016f;             // where NewYork::buildPark draws the flat one
constexpr float kSee = 260.0f;

float unit(uint32_t a, uint32_t b) {
    uint32_t h = a * 374761393u + b * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (float)((h ^ (h >> 16)) & 0xffffff) / 16777216.0f;
}

// What its leaves look like on the ground (linear): the colour the crown turns.
Vec3 leafLying(const NyTree& t) { return seasonCrown(300, (uint32_t)t.seed).tint * Vec3(0.150f, 0.165f, 0.105f); }

// A row of setts along everything that is edged: most of them level, some sunk,
// some leaning, a few gone.
void layEdging(const NyGreenPlan& plan, GrassField& grass) {
    constexpr float kStep = 0.235f, kOut = 0.055f;
    uint32_t n = 0;
    for (const NyGreenPlan::Paved& q : plan.paved) {
        if (!q.edged) continue;
        auto put = [&](const Vec3& p, const Vec3& along) {
            ++n;
            const float a = unit(n, 1), b = unit(n, 2), c = unit(n, 3);
            const float slow = std::sin(p.x * 0.63f + 2.0f * std::sin(p.z * 0.31f)) * std::sin(p.z * 0.57f + 0.8f);      // where the ground has given way
            if (a < 0.05f + 0.10f * std::max(0.0f, slow)) return;
            if (p.x < plan.lawn.x0 + 0.5f || p.x > plan.lawn.x1 - 0.5f || p.z < plan.lawn.z0 + 0.5f || p.z > plan.lawn.z1 - 0.5f) return;
            for (const NyGreenPlan::Paved& o : plan.paved) if (&o != &q && NyGreenPlan::toEdge(o, p) < 0.10f) return;
            float up = q.y + 0.019f + 0.018f * (b - 0.5f) - 0.030f * std::max(0.0f, slow);
            if (c > 0.90f) up -= 0.024f;
            const Vec3 side = cross(Vec3(0, 1, 0), along);
            const float grey = 0.60f + 0.34f * unit(n, 4), warm = unit(n, 5);
            grass.addStone(p + side * (0.035f * (unit(n, 6) - 0.5f)) + Vec3(0, up, 0), std::atan2(along.x, along.z) + HALF_PI + 0.16f * (unit(n, 7) - 0.5f), 0.90f + 0.18f * unit(n, 8),
                           Vec3(0.475f + 0.05f * warm, 0.460f, 0.450f - 0.04f * warm) * grey, 0.05f + 0.16f * std::max(0.0f, slow) + (c > 0.94f ? 0.14f : 0.0f), n);
        };
        auto run = [&](const Vec3& a, const Vec3& b) {
            const float len = lengthXZ(b - a);
            const Vec3 d = normalizeSafe(b - a, Vec3(1, 0, 0));
            const int k = std::max(1, (int)std::lround(len / kStep));
            for (int i = 0; i < k; ++i) put(a + d * (len * ((float)i + 0.5f) / (float)k), d);
        };
        if (q.kind == NyGreenPlan::Rect) {
            const float x0 = q.p[0].x - kOut, z0 = q.p[0].z - kOut, x1 = q.p[1].x + kOut, z1 = q.p[1].z + kOut;
            run(Vec3(x0, 0, z0), Vec3(x1, 0, z0)); run(Vec3(x0, 0, z1), Vec3(x1, 0, z1));
            run(Vec3(x0, 0, z0), Vec3(x0, 0, z1)); run(Vec3(x1, 0, z0), Vec3(x1, 0, z1));
        } else if (q.kind == NyGreenPlan::Disc) {
            const int k = (int)std::lround(TWO_PI * (q.r + kOut) / kStep);
            for (int i = 0; i < k; ++i) {
                const float a = TWO_PI * (float)i / (float)k;
                put(q.p[0] + Vec3(std::sin(a), 0, std::cos(a)) * (q.r + kOut), Vec3(std::cos(a), 0, -std::sin(a)));
            }
        } else if (q.kind == NyGreenPlan::Walk) {
            auto off = [&](size_t i, float s) {
                const Vec3 u = normalizeSafe(q.p[std::min(i + 1, q.p.size() - 1)] - q.p[i ? i - 1 : 0], Vec3(0, 0, 1));
                return q.p[i] + cross(Vec3(0, 1, 0), u) * (s * (q.r + kOut));
            };
            for (float s : { -1.0f, 1.0f })
                for (size_t i = 0; i + 1 < q.p.size(); ++i) {
                    const Vec3 a = off(i, s), b = off(i + 1, s);
                    // On the inside of a bend a row of its own would lie on the path.
                    if (NyGreenPlan::toEdge(q, (a + b) * 0.5f) > 0.0f) run(a, b);
                }
        }
    }
}

} // namespace

void NyGreen::lay(const NewYork& city, const NyGreenPlan& plan, CityTerrain& ground) {
    const NyRect& lawn = plan.lawn;
    TerrainSettings& s = ground.settings;
    const Vec3 mid(0.5f * (lawn.x0 + lawn.x1), 0, 0.5f * (lawn.z0 + lawn.z1));
    s.overlay = true;
    s.originX = mid.x; s.originZ = mid.z;
    s.halfSize = 0.5f * std::max(lawn.x1 - lawn.x0, lawn.z1 - lawn.z0) + 1.0f;
    s.base = kLawnY;
    s.maskSize = 1536;
    s.trails = 34;
    ground.addLawn({ lawn.x0, lawn.z0, lawn.x1, lawn.z1 });
    for (const NyGreenPlan::Paved& q : plan.paved)
        switch (q.kind) {
        case NyGreenPlan::Rect: ground.addPavedRect({ q.p[0].x, q.p[0].z, q.p[1].x, q.p[1].z }, q.y); break;
        case NyGreenPlan::Disc: ground.addPavedDisc(q.p[0], q.r, q.y); break;
        case NyGreenPlan::Walk: ground.addWalk(q.p, q.r, q.y); break;
        default:                ground.addPavedShape(q.p, q.y); break;
        }
    std::vector<NewYork::Solid> stand;
    city.solidsNear(mid, s.halfSize * 1.45f, stand);
    for (const NewYork::Solid& q : stand)
        if (q.center.x > lawn.x0 && q.center.x < lawn.x1 && q.center.z > lawn.z0 && q.center.z < lawn.z1 && q.surface != Surface::Grass) ground.addSolid(q.center, q.half);
    for (const NyTree& t : plan.trees) ground.addTree(t.pos, t.radius, 0.021f * t.height, leafLying(t));
    for (const NyGreenPlan::Hedge& h : plan.hedges) {
        const float g = h.half + 0.16f;
        ground.addBed({ std::min(h.a.x, h.b.x) - g, std::min(h.a.z, h.b.z) - g, std::max(h.a.x, h.b.x) + g, std::max(h.a.z, h.b.z) + g });
    }
}

bool NyGreen::create(Renderer& r, const NewYork& city, NyDetail& detail, const std::string& dir, bool plants, std::string& error) {
    release();
    if (detail.greens.empty()) { error = "green: no park"; return false; }
    const NyGreenPlan& plan = detail.greens[0];
    m_lawn = plan.lawn;
    lay(city, plan, m_terrain);
    m_terrain.settings.grassDistance = m_grass.settings.drawDistance;
    for (const NyGreenPlan::Hedge& h : plan.hedges) m_hedges.add(h.a + Vec3(0, kLawnY, 0), h.b + Vec3(0, kLawnY, 0), h.half, h.high);
    if (!m_terrain.createGpu(r, dir, error)) return false;
    if (!plants) return true;

    layEdging(plan, m_grass);
    // Leaves lie under the tree they fell from, in the colour it turned.
    const std::vector<NyTree> trees = plan.trees;
    m_grass.leafColour = [trees](float x, float z, float roll) {
        const NyTree* t = nullptr;
        float best = 1e9f;
        for (const NyTree& k : trees) {
            const float d = (sq(k.pos.x - x) + sq(k.pos.z - z)) / sq(k.radius);
            if (d < best) { best = d; t = &k; }
        }
        const Vec3 brown(0.40f, 0.27f, 0.17f);
        if (!t || best > 12.0f) return lerp(brown, Vec3(0.56f, 0.42f, 0.20f), roll);
        const Vec3 c = leafLying(*t);
        const Vec3 fresh(std::pow(saturate(c.x), 1 / 2.2f), std::pow(saturate(c.y), 1 / 2.2f), std::pow(saturate(c.z), 1 / 2.2f));
        if (roll > 0.82f) return lerp(fresh, Vec3(0.62f, 0.50f, 0.26f), 0.7f);
        return roll < 0.55f ? lerp(fresh, brown, 0.40f + 1.0f * roll) * (0.80f + 0.4f * roll) : fresh * (0.70f + 0.30f * roll);
    };
    if (!m_grass.create(r, m_terrain, error)) return true;         // bare ground is still ground

    // ---- the rest of the town
    NyGreenery found;
    found.take(detail);
    for (const NyGreenPlan::Hedge& h : detail.hedges) m_hedges.add(h.a, h.b, h.half, h.high);
    for (const NyGreenery::Row& h : found.rows) m_hedges.add(h.a, h.b, h.half, h.high, h.tint);
    for (const std::vector<NyShrub>* list : { &detail.shrubs, &found.shrubs })
        for (const NyShrub& s : *list) {
            const float own = unit((uint32_t)(int)std::floor(s.c.x * 16.0f), (uint32_t)(int)std::floor(s.c.z * 16.0f));      // most are clipped now and then
            m_hedges.addShrub(s.c, s.half, s.turn, s.foot, s.loose >= 0.0f ? s.loose : 0.25f + 0.75f * own, s.tint);
        }
    std::string why;
    if (m_hedges.lengths() && !m_hedges.create(r, m_grass, why)) error = why;
    NyLawns lawns;
    lawns.build(city, detail, found.sheets, m_lawn);
    m_lawnSec = lawns.buildSeconds();
    why.clear();
    if (lawns.any() && !m_lawns.create(r, m_terrain, std::move(lawns), why)) error = why;
    m_grass.setMore(m_lawns.ready() ? &m_lawns : nullptr);
    return true;
}

void NyGreen::release() {
    m_grass.setMore(nullptr);
    m_lawns.release();
    m_hedges.release(); m_hedges.clear();
    m_grass.release();
    m_terrain.releaseGpu(); m_terrain.clear();
    m_day = -1;
}

void NyGreen::setDay(int day) {
    if (day == m_day) return;
    m_day = day;
    // The litter rots down over the summer and is new in October.
    const float fall = saturate(seasonShare(SeasonSet::Leaves, day)), bare = 1.0f - seasonCrown(day, 7).full;
    const float lying = saturate(0.22f + 0.78f * std::max(fall, 0.55f * bare));
    m_terrain.setSeason(0.45f + 0.60f * lying, 0.20f * (1.0f - seasonCrown(day, 7).full) + 0.10f * fall, lying);
    m_grass.setLeaves(lying);
}

bool NyGreen::within(const Vec3& eye) const {
    const float dx = std::max({ m_lawn.x0 - eye.x, eye.x - m_lawn.x1, 0.0f }), dz = std::max({ m_lawn.z0 - eye.z, eye.z - m_lawn.z1, 0.0f });
    if (dx * dx + dz * dz + eye.y * eye.y < sq(kSee)) return true;
    return m_lawns.within(eye) || m_hedges.within(eye);
}

void NyGreen::update(Renderer& r, float dt, const Wind& wind, const Vec3& eye, const Vec3& fwd, float fovY, float aspect) {
    m_live = m_shown && ready() && m_grass.ready() && within(eye);
    if (!m_live) return;
    if (m_lawns.ready()) m_lawns.update(r, eye, fwd, fovY, aspect, patient);
    m_grass.update(r, dt, wind, eye, fwd, fovY, aspect);
    m_hedges.update(r, eye, fwd, fovY, aspect);
}

void NyGreen::draw(Renderer& r, bool withGround) {
    if (withGround && (m_shown & Ground)) m_terrain.draw(r);
    if (!m_live) return;
    if (withGround && (m_shown & Ground)) m_lawns.draw(r);
    if (m_shown & Grass) m_grass.draw(r);
    if (m_shown & Hedges) m_hedges.draw(r);
}

std::string NyGreen::report() const {
    char s[512];
    std::snprintf(s, sizeof s, "green: ground %.1f MB, bake %.2f s, load %.2f s; %d tiles of grass, %d things lying, built in %.2f s; %d lengths of hedge and shrubs; now %d blades, %d things, %d hedge leaves; "
                  "other lawns %.0f m2 known in %.2f s, %.1f MB kept, %.1f MB on the card, %d tiles drawn, %d blocks to paint",
                  (double)m_terrain.gpuBytes() / 1048576.0, m_terrain.bakeSeconds(), m_terrain.loadSeconds(), m_grass.tileCount(), m_grass.scatterCount(), m_grass.buildSeconds(),
                  m_hedges.lengths(), m_grass.lastBlades(), m_grass.lastScatter(), m_hedges.lastLeaves(),
                  m_lawns.lawns().area(), m_lawnSec, (double)m_lawns.lawns().bytes() / 1048576.0, (double)m_lawns.gpuBytes() / 1048576.0, m_lawns.drawn(), m_lawns.waiting());
    return s;
}

} // namespace pm
