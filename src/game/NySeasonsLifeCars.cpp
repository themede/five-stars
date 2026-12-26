// See NySeasonsLifeCars.h.
#include "NySeasonsLifeCars.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include "../world/LandHeight.h"
#include "../world/NySeasonsPlan.h"

namespace pm {
namespace {
constexpr float kNothing = -1.0f;
const Vec3 kWhite(.86f, .89f, .94f);
// Every fourth one has been driven today, or its owner is careful: the glass is clear.
bool wipedGlass(uint32_t seed) { return nyseason::chance(seed, 641) < .4f; }

// The highest point of a mesh over each knot of a grid, and whether that is glass.
struct Grid {
    int nx, nz; float x0, z0, dx, dz;
    std::vector<float> y; std::vector<uint8_t> glass;
    int at(int i, int j) const { return j * nx + i; }
    void lay(const SimpleMeshData& m, bool gloss) {
        for (size_t t = 0; t + 2 < m.idx.size(); t += 3) {
            const Vec3 &a = m.verts[m.idx[t]].pos, &b = m.verts[m.idx[t + 1]].pos, &c = m.verts[m.idx[t + 2]].pos;
            const float area = (b.x - a.x) * (c.z - a.z) - (c.x - a.x) * (b.z - a.z);
            if (std::fabs(area) < 1e-7f) continue;                 // upright: nothing lies on it
            // Dark windows are drawn in the gloss of a coarse model; chrome there is bright.
            const Vec3& k = m.verts[m.idx[t]].col;
            const bool  dark = gloss && std::max(k.x, std::max(k.y, k.z)) < .25f;
            const int i0 = std::max(0, (int)std::ceil((std::min(a.x, std::min(b.x, c.x)) - x0) / dx)),
                      i1 = std::min(nx - 1, (int)std::floor((std::max(a.x, std::max(b.x, c.x)) - x0) / dx));
            const int j0 = std::max(0, (int)std::ceil((std::min(a.z, std::min(b.z, c.z)) - z0) / dz)),
                      j1 = std::min(nz - 1, (int)std::floor((std::max(a.z, std::max(b.z, c.z)) - z0) / dz));
            for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) {
                const float x = x0 + dx * (float)i, z = z0 + dz * (float)j;
                const float v = ((x - a.x) * (c.z - a.z) - (c.x - a.x) * (z - a.z)) / area,
                            w = ((b.x - a.x) * (z - a.z) - (x - a.x) * (b.z - a.z)) / area;
                if (v < -1e-4f || w < -1e-4f || v + w > 1.0001f) continue;
                const float h = a.y + (b.y - a.y) * v + (c.y - a.y) * w;
                float& top = y[(size_t)this->at(i, j)];
                if (h > top) { top = h; glass[(size_t)this->at(i, j)] = dark; }
            }
        }
    }
};
}

void SeasonCarSnow::shape(NyCarId id, bool wiped, bool rough, SimpleMeshData& out) {
    const NyCarInfo& f = nyCarInfo(id);
    const NyCarModel m = makeNyCar(id, 1, 0);
    Grid g;
    g.nx = rough ? 6 : 10; g.nz = std::max(10, (int)(f.len / (rough ? .27f : .19f)) + 1);
    g.x0 = -.5f * f.wide + .07f; g.z0 = -.5f * f.len + .07f;
    g.dx = -2 * g.x0 / (float)(g.nx - 1); g.dz = -2 * g.z0 / (float)(g.nz - 1);
    g.y.assign((size_t)(g.nx * g.nz), kNothing); g.glass.assign(g.y.size(), 0);
    g.lay(m.paint, false); g.lay(m.trim, false); g.lay(m.gloss, true);

    // A field of the grid holds snow where it is no steeper than a windscreen.
    std::vector<uint8_t> full((size_t)((g.nx - 1) * (g.nz - 1)), 0);
    std::vector<uint8_t> round(g.y.size(), 0);
    for (int j = 0; j + 1 < g.nz; ++j) for (int i = 0; i + 1 < g.nx; ++i) {
        const int k[4] = { g.at(i, j), g.at(i + 1, j), g.at(i + 1, j + 1), g.at(i, j + 1) };
        float lo = 1e9f, hi = -1e9f; int glass = 0;
        for (int q : k) { lo = std::min(lo, g.y[(size_t)q]); hi = std::max(hi, g.y[(size_t)q]); glass += g.glass[(size_t)q]; }
        if (lo < .45f || hi - lo > .85f * std::max(g.dz, g.dx) || (wiped && glass >= 2)) continue;
        full[(size_t)(j * (g.nx - 1) + i)] = 1;
        for (int q : k) ++round[(size_t)q];
    }
    // As thick as a hand in the middle and nothing at the edge, which is a little under the tin.
    std::vector<Vec3> at(g.y.size()), n(g.y.size());
    for (int j = 0; j < g.nz; ++j) for (int i = 0; i < g.nx; ++i) {
        const int k = g.at(i, j);
        const float lump = .022f * std::sin((float)j * 1.7f + (float)id) * std::cos((float)i * 1.3f + (float)j * .4f);
        at[(size_t)k] = Vec3(g.x0 + g.dx * (float)i, g.y[(size_t)k] + (round[(size_t)k] == 4 ? .105f + lump : -.012f), g.z0 + g.dz * (float)j);
    }
    auto tri = [&](int a, int b, int c) {
        const Vec3 q = cross(at[(size_t)b] - at[(size_t)a], at[(size_t)c] - at[(size_t)a]), u = q.y < 0 ? -q : q;
        for (int k : { a, b, c }) n[(size_t)k] = n[(size_t)k] + u;
    };
    for (int j = 0; j + 1 < g.nz; ++j)
        for (int i = 0; i + 1 < g.nx; ++i)
            if (full[(size_t)(j * (g.nx - 1) + i)]) {
                tri(g.at(i, j), g.at(i + 1, j), g.at(i + 1, j + 1));
                tri(g.at(i, j), g.at(i + 1, j + 1), g.at(i, j + 1));
            }
    std::vector<int> as(g.y.size(), -1);
    auto put = [&](int k) {
        if (as[(size_t)k] < 0) {
            as[(size_t)k] = (int)out.verts.size();
            SimpleVertex v{};
            v.pos = at[(size_t)k]; v.nrm = normalizeSafe(n[(size_t)k], Vec3(0, 1, 0)); v.col = kWhite;
            out.verts.push_back(v);
        }
        out.idx.push_back((uint32_t)as[(size_t)k]);
    };
    // Wound as the car's own top is, whichever way round that may be.
    int up = 0;
    for (size_t t = 0; t + 2 < m.paint.idx.size(); t += 3) {
        const SimpleVertex &a = m.paint.verts[m.paint.idx[t]], &b = m.paint.verts[m.paint.idx[t + 1]], &c = m.paint.verts[m.paint.idx[t + 2]];
        if (a.nrm.y > .8f) up += cross(b.pos - a.pos, c.pos - a.pos).y > 0 ? 1 : -1;
    }
    for (int j = 0; j + 1 < g.nz; ++j) for (int i = 0; i + 1 < g.nx; ++i) if (full[(size_t)(j * (g.nx - 1) + i)]) {
        const int a = g.at(i, j), b = g.at(i + 1, j), c = g.at(i + 1, j + 1), d = g.at(i, j + 1);
        const bool asIs = (cross(Vec3(g.dx, 0, 0), Vec3(g.dx, 0, g.dz)).y > 0) == (up > 0);
        if (asIs) { put(a); put(b); put(c); put(a); put(c); put(d); } else { put(a); put(c); put(b); put(a); put(d); put(c); }
    }
}

const SimpleMeshData& SeasonCarSnow::shapeOf(NyCarId id, bool wiped, bool rough) {
    const int key = (int)id * 4 + (wiped ? 2 : 0) + (rough ? 1 : 0);
    const auto it = m_shapes.find(key);
    if (it != m_shapes.end()) return it->second;
    SimpleMeshData& m = m_shapes[key];
    shape(id, wiped, rough, m);
    return m;
}

void SeasonCarSnow::put(SeasonPatch& to, NyCarId id, bool wiped, bool rough, const Mat4& at) {
    const SimpleMeshData& from = shapeOf(id, wiped, rough);
    SimpleMeshData& m = to.part.of(NySkin::Plaster);
    const uint32_t base = (uint32_t)m.verts.size();
    const Vec3 o = transformPoint(at, Vec3());
    for (SimpleVertex v : from.verts) {
        v.pos = transformPoint(at, v.pos);
        v.nrm = transformPoint(at, v.nrm) - o;
        m.verts.push_back(v);
    }
    for (uint32_t i : from.idx) m.idx.push_back(base + i);
}

std::vector<SeasonPlace> SeasonCarSnow::kerbs(const CurbCars& curb) {
    std::vector<SeasonPlace> out;
    out.reserve(curb.places().size());
    for (size_t i = 0; i < curb.places().size(); ++i) {
        const CurbPlace& c = curb.places()[i];
        out.push_back(nyseason::placeOf(SeasonItem::CarSnow, SeasonSet::Snow, Land::plan(c.at), c.yaw, Vec3(.92f, 1.5f, .5f * c.len), (uint32_t)i));
    }
    return out;
}

bool SeasonCarSnow::stands(uint32_t place) const {
    return m_curb && m_cap > .3f && place < m_curb->places().size() && !m_curb->isLoose((int)place) && m_curb->carAt((int)place).here;
}

void SeasonCarSnow::update(const CurbCars& curb, const Vec3& eye, float cap, int day) {
    const auto t0 = std::chrono::steady_clock::now();
    m_curb = &curb;
    m_cap = cap;
    ++m_frame;
    m_out.clear();
    m_stats = Stats{};
    if (cap <= .02f) { m_rows.clear(); m_loose.clear(); return; }
    const float drop = (1 - cap) * .13f;
    int built = 0;
    for (int c : curb.awake()) {
        const CurbCars::Cell& cell = curb.cells()[(size_t)c];
        auto off = [&](const Vec3& lo, const Vec3& hi) {
            const float x = std::max(std::max(lo.x - eye.x, eye.x - hi.x), 0.0f), z = std::max(std::max(lo.z - eye.z, eye.z - hi.z), 0.0f);
            return std::sqrt(x * x + z * z);
        };
        if (off(cell.lo, cell.hi) > kRange) continue;
        for (int gi : cell.groups) {
            const CurbCars::Group& g = curb.groups()[(size_t)gi];
            const float d = off(g.lo, g.hi);
            if (d > kRange) continue;
            auto& row = m_rows[gi];
            if (!row) { row = std::make_unique<Row>(); row->patch.id = m_next++; row->patch.layer = SeasonLayer::Cap; row->patch.range = kRange; }
            row->frame = m_frame;
            // The same cars at the same coarseness as last time?
            const bool wasRough = row->what & 1, rough = wasRough ? d > kFine - 3 : d > kFine;
            uint64_t what = 1469598103934665603ull;
            for (int i = 0; i < g.count; ++i) {
                const CurbCar q = curb.carAt(g.first + i);
                const uint32_t v = q.here && !curb.isLoose(g.first + i) ? q.seed * 64u + (uint32_t)q.model + 1u : 0u;
                what = (what ^ v) * 1099511628211ull;
            }
            what = (what << 1) | (rough ? 1u : 0u);
            if (what != row->what && built < 3) {
                ++built;
                row->what = what;
                row->patch.part = NyPart();
                row->cars = 0;
                for (int i = 0; i < g.count; ++i) {
                    const CurbCar q = curb.carAt(g.first + i);
                    if (!q.here || curb.isLoose(g.first + i)) continue;
                    put(row->patch, q.model, wipedGlass(q.seed + (uint32_t)day), rough, curb.pose(g.first + i, q).world());
                    ++row->cars;
                }
                row->patch.part.bounds(row->patch.lo, row->patch.hi);
                ++row->patch.version;
            }
            if (!row->cars) continue;
            row->patch.drop = drop;
            m_out.push_back(&row->patch);
            m_stats.cars += row->cars;
            m_stats.tris += row->patch.part.tris();
        }
    }
    for (auto it = m_rows.begin(); it != m_rows.end();) it = it->second->frame == m_frame ? std::next(it) : m_rows.erase(it);

    // Those that move, blink or are broken go by themselves: the snow of the model, wherever it is now.
    size_t used = 0;
    for (const CurbPose& p : curb.loose()) {
        if (lengthXZ(p.pos - eye) > kRange) continue;
        const int key = (int)p.model;
        Loose* l = nullptr;
        for (size_t i = used; i < m_loose.size(); ++i)
            if (m_loose[i]->patch.day == key) {
                std::swap(m_loose[used], m_loose[i]);
                l = m_loose[used].get();
                break;
            }
        if (!l) {
            m_loose.push_back(std::make_unique<Loose>());
            std::swap(m_loose[used], m_loose.back());
            l = m_loose[used].get();
            l->patch.id = m_next++; l->patch.layer = SeasonLayer::Cap; l->patch.range = kRange; l->patch.day = key;
            put(l->patch, p.model, true, false, Mat4::identity());
            l->patch.version = 1;
        }
        l->patch.moves = true;
        l->patch.at = p.world();
        l->patch.lo = p.pos - Vec3(3.6f, 0, 3.6f); l->patch.hi = p.pos + Vec3(3.6f, 3, 3.6f);
        l->patch.drop = drop;
        l->frame = m_frame;
        m_out.push_back(&l->patch);
        m_stats.tris += l->patch.part.tris();
        ++m_stats.cars; ++used;
    }
    m_loose.resize(used);
    m_stats.rebuilt = built;
    m_stats.microseconds = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count();
}

} // namespace pm
