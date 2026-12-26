// SignLights.cpp - see SignLights.h.
#include "SignLights.h"
#include "../render/MeshBuilder.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_map>

namespace pm {
namespace {

// The glow of one patch, seen along each of the three axes from either side.
struct Patch {
    Vec3 light[6], mid[6];          // projected area times colour; middle, weighted by it
    float weight[6] = {};
    Vec3 lo[6], hi[6];
    Patch() { for (int i = 0; i < 6; ++i) { lo[i] = Vec3(1e9f, 1e9f, 1e9f); hi[i] = Vec3(-1e9f, -1e9f, -1e9f); } }
};
uint64_t cellKey(const Vec3& p, float size) {
    const auto part = [size](float v) { return (uint64_t)((int64_t)std::floor(v / size) + (1 << 20)) & 0x1FFFFF; };
    return part(p.x) | part(p.y) << 21 | part(p.z) << 42;
}
float axisOf(const Vec3& v, int a) { return a == 0 ? v.x : a == 1 ? v.y : v.z; }

template <class Take> void patches(const SimpleMeshData& m, float size, std::unordered_map<uint64_t, Patch>& to, Take take) {
    for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
        const SimpleVertex &a = m.verts[m.idx[i]], &b = m.verts[m.idx[i + 1]], &c = m.verts[m.idx[i + 2]];
        Vec3 col;
        if (!take(a, col)) continue;
        Vec3 n = cross(b.pos - a.pos, c.pos - a.pos) * 0.5f;      // as long as the triangle is large
        if (dot(n, a.nrm) < 0) n = n * -1.0f;
        const Vec3 mid = (a.pos + b.pos + c.pos) * (1.0f / 3.0f);
        Patch& p = to[cellKey(mid, size)];
        for (int k = 0; k < 3; ++k) {
            const float s = axisOf(n, k);
            if (std::fabs(s) < 1e-7f) continue;
            const int at = 2 * k + (s < 0);
            const float area = std::fabs(s), w = area * (col.x + col.y + col.z + 1e-4f);
            p.light[at] = p.light[at] + col * area;
            p.mid[at] = p.mid[at] + mid * w;
            p.weight[at] += w;
            for (const SimpleVertex* v : { &a, &b, &c }) { p.lo[at] = minV(p.lo[at], v->pos); p.hi[at] = maxV(p.hi[at], v->pos); }
        }
    }
}

void lampsOf(const std::unordered_map<uint64_t, Patch>& from, bool window, const std::vector<Vec3>& known, float bulb, float least,
             std::vector<SignLight>& out) {
    for (const auto& one : from) {
        const Patch& p = one.second;
        // It faces along the axis most of it is seen from, on both sides if it has two.
        float all[3];
        for (int k = 0; k < 3; ++k) all[k] = p.weight[2 * k] + p.weight[2 * k + 1];
        const int axis = all[1] > 1.2f * std::max(all[0], all[2]) ? 1 : all[0] > all[2] ? 0 : 2;
        const float strongest = std::max(p.weight[2 * axis], p.weight[2 * axis + 1]);
        for (int side = 0; side < 2; ++side) {
            const int at = 2 * axis + side;
            if (p.weight[at] <= 0 || p.weight[at] < 0.12f * strongest) continue;
            SignLight l;
            l.light = p.light[at];
            if (0.2126f * l.light.x + 0.7152f * l.light.y + 0.0722f * l.light.z < least) continue;
            l.pos = p.mid[at] * (1.0f / p.weight[at]);
            l.out = Vec3(axis == 0 ? 1.0f : 0.0f, axis == 1 ? 1.0f : 0.0f, axis == 2 ? 1.0f : 0.0f) * (side ? -1.0f : 1.0f);
            const Vec3 d = p.hi[at] - p.lo[at];
            l.radius = clampf(0.25f * (axis == 0 ? d.y + d.z : axis == 1 ? d.x + d.z : d.x + d.y), 0.15f, 2.5f);
            l.window = window;
            bool taken = false;
            for (const Vec3& k : known) taken = taken || lengthSq(k - l.pos) < bulb * bulb;
            if (!taken) out.push_back(l);
        }
    }
}
} // namespace

void SignLights::gather(const SimpleMeshData& glow, const std::vector<Vec3>& known, float bulb) {
    if (glow.idx.empty()) return;
    Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
    for (const SimpleVertex& v : glow.verts) { lo = minV(lo, v.pos); hi = maxV(hi, v.pos); }
    std::vector<Vec3> here;
    for (const Vec3& k : known)
        if (k.x > lo.x - 2 && k.x < hi.x + 2 && k.y > lo.y - 2 && k.y < hi.y + 2 && k.z > lo.z - 2 && k.z < hi.z + 2) here.push_back(k);
    std::unordered_map<uint64_t, Patch> cells;
    patches(glow, kPatch, cells, [](const SimpleVertex& v, Vec3& col) { col = v.col; return col.x + col.y + col.z > 0.02f; });
    lampsOf(cells, false, here, bulb, kLeast, m_all);
}

void SignLights::gatherWindows(const SimpleMeshData& glass) {
    std::unordered_map<uint64_t, Patch> cells;
    patches(glass, kPatch, cells, [](const SimpleVertex& v, Vec3& col) {
        // CityRender::window: twice the half size and the room plus one, all over sixteen. From a shop up.
        const float room = v.col.z * 16.0f - 1.0f;
        if (room < 2.5f || room > 5.5f || v.pos.y > 7.0f) return false;
        col = Vec3(1.0f, 0.68f, 0.41f);
        return true; });
    lampsOf(cells, true, {}, 0, 0.8f, m_all);
}

void SignLights::finish() {
    const auto at = [](float v) { return (int)std::floor(v / kCell); };
    // The order inside a cell is settled too: a hash map's own is nobody's.
    std::sort(m_all.begin(), m_all.end(), [&](const SignLight& a, const SignLight& b) {
        const int ax = at(a.pos.x), bx = at(b.pos.x), az = at(a.pos.z), bz = at(b.pos.z);
        if (ax != bx) return ax < bx;
        if (az != bz) return az < bz;
        if (a.pos.x != b.pos.x) return a.pos.x < b.pos.x;
        if (a.pos.z != b.pos.z) return a.pos.z < b.pos.z;
        if (a.pos.y != b.pos.y) return a.pos.y < b.pos.y;
        return a.out.x + 2 * a.out.y + 4 * a.out.z < b.out.x + 2 * b.out.y + 4 * b.out.z; });
    m_cells.clear();
    for (size_t i = 0; i < m_all.size(); ++i) {
        const int x = at(m_all[i].pos.x), z = at(m_all[i].pos.z);
        if (m_cells.empty() || m_cells.back().x != x || m_cells.back().z != z) m_cells.push_back({ x, z, (unsigned)i, 0 });
        ++m_cells.back().count;
    }
}

float SignLights::reach(const SignLight& l) { return clampf(std::sqrt(strength(l) / 0.012f), 5.0f, 34.0f); }

void SignLights::pick(const Vec3& eye, const Vec3& ahead, size_t most, bool windows, std::vector<SignLightPick>& out) const {
    out.clear();
    if (!most) return;
    struct Worth { float w; unsigned i; };
    static thread_local std::vector<Worth> some;
    some.clear();
    const float look = 96.0f;
    const int x0 = (int)std::floor((eye.x - look) / kCell), x1 = (int)std::floor((eye.x + look) / kCell);
    const int z0 = (int)std::floor((eye.z - look) / kCell), z1 = (int)std::floor((eye.z + look) / kCell);
    for (int x = x0; x <= x1; ++x) {
        auto c = std::lower_bound(m_cells.begin(), m_cells.end(), std::pair<int, int>(x, z0),
            [](const Cell& a, const std::pair<int, int>& b) { return a.x != b.first ? a.x < b.first : a.z < b.second; });
        for (; c != m_cells.end() && c->x == x && c->z <= z1; ++c)
            for (unsigned i = c->first; i < c->first + c->count; ++i) {
                const SignLight& l = m_all[i];
                if (l.window && !windows) continue;
                const Vec3 to = l.pos - eye;
                const float d = length(to), r = reach(l);
                if (d > look) continue;
                // Behind the eye it matters only as far as its light comes round into view.
                const float back = std::max(-dot(to, ahead) - 0.6f * r, 0.0f);
                const float edge = saturate((look - d) / 24.0f) * saturate(1.0f - back / 6.0f);
                const float w = strength(l) * edge / (30.0f + d * d);
                if (w > 1e-5f) some.push_back({ w, i });
            }
    }
    const auto stronger = [](const Worth& a, const Worth& b) { return a.w != b.w ? a.w > b.w : a.i < b.i; };
    const size_t n = std::min(most, some.size());
    std::partial_sort(some.begin(), some.begin() + (std::ptrdiff_t)std::min(n + 1, some.size()), some.end(), stronger);
    // The first one left out sets the level at which the others have faded to nothing.
    const float cut = some.size() > n ? some[n].w : 0.0f;
    for (size_t i = 0; i < n; ++i) {
        const float share = cut > 0 ? saturate((some[i].w - cut) / (0.6f * cut)) : saturate(some[i].w / 2e-4f);
        if (share > 0.002f) out.push_back({ m_all[some[i].i], share });
    }
}

} // namespace pm
