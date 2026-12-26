#include "NyGreen.h"
#include "NySeasons.h"
#include "../render/Renderer.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm {
namespace {

constexpr float kLawnY = 0.016f;             // where NewYork::buildPark draws the flat one
constexpr float kSee = 260.0f, kSeeHedge = 130.0f;

float unit(uint32_t a, uint32_t b) {
    uint32_t h = a * 374761393u + b * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (float)((h ^ (h >> 16)) & 0xffffff) / 16777216.0f;
}

// What its leaves look like on the ground (linear): the colour the crown turns.
Vec3 leafLying(const NyTree& t) { return seasonCrown(300, (uint32_t)t.seed).tint * Vec3(0.150f, 0.165f, 0.105f); }

// Metres to the edge of one paved piece, negative inside.
float toEdge(const NyGreenPlan::Paved& q, const Vec3& p) {
    auto line = [&](const Vec3& a, const Vec3& b) {
        const Vec3 u = b - a, o = p - a;
        return lengthXZ(o - u * clampf(dot(o, u) / std::max(dot(u, u), 1e-6f), 0.0f, 1.0f));
    };
    switch (q.kind) {
    case NyGreenPlan::Rect: {
        const float dx = std::max(q.p[0].x - p.x, p.x - q.p[1].x), dz = std::max(q.p[0].z - p.z, p.z - q.p[1].z);
        return dx > 0 && dz > 0 ? std::sqrt(dx * dx + dz * dz) : std::max(dx, dz);
    }
    case NyGreenPlan::Disc: return lengthXZ(p - q.p[0]) - q.r;
    case NyGreenPlan::Walk: {
        float d = 1e9f;
        for (size_t i = 0; i + 1 < q.p.size(); ++i) d = std::min(d, line(q.p[i], q.p[i + 1]));
        return d - q.r;
    }
    default: {
        float d = 1e9f;
        bool in = false;
        for (size_t i = 0, k = q.p.size() - 1; i < q.p.size(); k = i++) {
            d = std::min(d, line(q.p[k], q.p[i]));
            if ((q.p[i].z > p.z) != (q.p[k].z > p.z) && p.x < (q.p[k].x - q.p[i].x) * (p.z - q.p[i].z) / (q.p[k].z - q.p[i].z) + q.p[i].x) in = !in;
        }
        return in ? -d : d;
    }
    }
}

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
            for (const NyGreenPlan::Paved& o : plan.paved) if (&o != &q && toEdge(o, p) < 0.10f) return;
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
                    if (toEdge(q, (a + b) * 0.5f) > 0.0f) run(a, b);
                }
        }
    }
}

} // namespace

bool NyGreen::create(Renderer& r, const NewYork& city, const NyGreenPlan& plan, const std::vector<NyGreenPlan::Hedge>& elsewhere, const std::string& dir, bool plants, std::string& error) {
    release();
    m_lawn = plan.lawn;
    TerrainSettings& s = m_terrain.settings;
    const Vec3 mid(0.5f * (m_lawn.x0 + m_lawn.x1), 0, 0.5f * (m_lawn.z0 + m_lawn.z1));
    s.overlay = true;
    s.originX = mid.x; s.originZ = mid.z;
    s.halfSize = 0.5f * std::max(m_lawn.x1 - m_lawn.x0, m_lawn.z1 - m_lawn.z0) + 1.0f;
    s.base = kLawnY;
    s.maskSize = 1536;
    s.trails = 34;
    s.grassDistance = m_grass.settings.drawDistance;
    m_terrain.addLawn({ m_lawn.x0, m_lawn.z0, m_lawn.x1, m_lawn.z1 });
    for (const NyGreenPlan::Paved& q : plan.paved)
        switch (q.kind) {
        case NyGreenPlan::Rect: m_terrain.addPavedRect({ q.p[0].x, q.p[0].z, q.p[1].x, q.p[1].z }, q.y); break;
        case NyGreenPlan::Disc: m_terrain.addPavedDisc(q.p[0], q.r, q.y); break;
        case NyGreenPlan::Walk: m_terrain.addWalk(q.p, q.r, q.y); break;
        default:                m_terrain.addPavedShape(q.p, q.y); break;
        }
    auto inside = [&](const Vec3& p) { return p.x > m_lawn.x0 && p.x < m_lawn.x1 && p.z > m_lawn.z0 && p.z < m_lawn.z1; };
    std::vector<NewYork::Solid> stand;
    city.solidsNear(mid, s.halfSize * 1.45f, stand);
    for (const NewYork::Solid& q : stand) if (inside(q.center) && q.surface != Surface::Grass) m_terrain.addSolid(q.center, q.half);
    for (const NyTree& t : plan.trees) m_terrain.addTree(t.pos, t.radius, 0.021f * t.height, leafLying(t));
    for (const NyGreenPlan::Hedge& h : plan.hedges) {
        const float g = h.half + 0.16f;
        m_terrain.addBed({ std::min(h.a.x, h.b.x) - g, std::min(h.a.z, h.b.z) - g, std::max(h.a.x, h.b.x) + g, std::max(h.a.z, h.b.z) + g });
        m_hedges.add(h.a + Vec3(0, kLawnY, 0), h.b + Vec3(0, kLawnY, 0), h.half, h.high);
    }
    for (const NyGreenPlan::Hedge& h : elsewhere) {
        m_hedges.add(h.a, h.b, h.half, h.high);
        m_far.push_back((h.a + h.b) * 0.5f);
    }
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
    std::string why;
    if ((!plan.hedges.empty() || !elsewhere.empty()) && !m_hedges.create(r, m_grass, why)) error = why;
    return true;
}

void NyGreen::release() {
    m_hedges.release(); m_hedges.clear(); m_far.clear();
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
    for (const Vec3& p : m_far) if (lengthSq(p - eye) < sq(kSeeHedge)) return true;
    return false;
}

void NyGreen::update(Renderer& r, float dt, const Wind& wind, const Vec3& eye, const Vec3& fwd, float fovY, float aspect) {
    m_live = m_shown && ready() && m_grass.ready() && within(eye);
    if (!m_live) return;
    m_grass.update(r, dt, wind, eye, fwd, fovY, aspect);
    m_hedges.update(r, eye, fwd, fovY, aspect);
}

void NyGreen::draw(Renderer& r, bool withGround) {
    if (withGround && m_shown) m_terrain.draw(r);
    if (!m_live) return;
    m_grass.draw(r);
    m_hedges.draw(r);
}

std::string NyGreen::report() const {
    char s[256];
    std::snprintf(s, sizeof s, "green: ground %.1f MB, bake %.2f s, load %.2f s; %d tiles of grass, %d things lying, built in %.2f s; %d lengths of hedge; now %d blades, %d things, %d hedge leaves",
                  (double)m_terrain.gpuBytes() / 1048576.0, m_terrain.bakeSeconds(), m_terrain.loadSeconds(), m_grass.tileCount(), m_grass.scatterCount(), m_grass.buildSeconds(),
                  m_hedges.lengths(), m_grass.lastBlades(), m_grass.lastScatter(), m_hedges.lastLeaves());
    return s;
}

} // namespace pm
