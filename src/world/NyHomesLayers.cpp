// NyHomesLayers.cpp - no two faces in one plane.
//
// A drawer front on a chest, a tile on a wall, the end of a counter flush with its
// cupboard: drawn where they are measured they share a plane, and the depth buffer
// picks a different one of them in every pixel. Minding that by hand in some
// thousands of places is how one forgets a few, so it is done here, once, when a home
// or a thing is finished: of two faces that lie in one plane and over each other the
// smaller is the detail, and it is lifted off the larger by what a depth buffer sees.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include "NyHomesKit.h"

namespace pm {
namespace nyhome {
namespace {
constexpr float kApart = .0016f;           // nearer than this counts as the same plane
constexpr float kLift = .0024f;            // and this is how far one goes above the other

struct Tri { Vec3 a, b, c; };
struct Sheet {
    SimpleMeshData* mesh = nullptr;
    uint32_t from = 0, to = 0;             // its vertices: no other face uses them
    int   skin = 0;
    Vec3  n, col, lo, hi;
    float area = 0, lift = 0;
    std::vector<Tri> tris;
};

// One face is a run of triangles that follow each other in one plane and one colour.
void sheetsOf(SimpleMeshData& m, int skin, std::vector<Sheet>& out) {
    bool open = false;
    for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
        const uint32_t k[3] = { (uint32_t)m.idx[i], (uint32_t)m.idx[i + 1], (uint32_t)m.idx[i + 2] };
        const uint32_t low = std::min({ k[0], k[1], k[2] }), top = std::max({ k[0], k[1], k[2] });
        const Tri t{ m.verts[k[0]].pos, m.verts[k[1]].pos, m.verts[k[2]].pos };
        Vec3 n = cross(t.b - t.a, t.c - t.a);
        const float twice = length(n);
        if (twice < 1e-7f) { if (open && low <= out.back().to) out.back().to = std::max(out.back().to, top); continue; }
        n = n * (1.0f / twice);
        const Vec3 col = m.verts[k[0]].col;
        const bool shares = open && low <= out.back().to;
        const bool same = open && low <= out.back().to + 1 && dot(n, out.back().n) > .99995f && length(col - out.back().col) < .004f && std::fabs(dot(n, t.a - out.back().tris[0].a)) < .0004f;
        // A bent face shares its corners with the next: it can only be moved as one.
        if (!same && !shares) {
            Sheet s;
            s.mesh = &m; s.skin = skin; s.from = low; s.to = top; s.n = n; s.col = col; s.lo = minV(t.a, minV(t.b, t.c)); s.hi = maxV(t.a, maxV(t.b, t.c));
            out.push_back(s);
            open = true;
        }
        Sheet& s = out.back();
        s.to = std::max(s.to, top); s.from = std::min(s.from, low);
        s.area += .5f * twice;
        s.lo = minV(s.lo, minV(t.a, minV(t.b, t.c))); s.hi = maxV(s.hi, maxV(t.a, maxV(t.b, t.c)));
        s.tris.push_back(t);
    }
}

bool covers(const Tri& t, const Vec3& n, const Vec3& q) {
    return dot(cross(t.b - t.a, q - t.a), n) > 0 && dot(cross(t.c - t.b, q - t.b), n) > 0 && dot(cross(t.a - t.c, q - t.c), n) > 0;
}
bool over(const Sheet& a, const Sheet& b) {
    static const Vec3 kAt[7] = { Vec3(.34f, .33f, .33f), Vec3(.8f, .1f, .1f), Vec3(.1f, .8f, .1f), Vec3(.1f, .1f, .8f), Vec3(.45f, .45f, .1f), Vec3(.1f, .45f, .45f), Vec3(.45f, .1f, .45f) };
    for (const Tri& s : a.tris)
        for (const Tri& t : b.tris)
            for (const Vec3& w : kAt)
                if (covers(t, b.n, s.a * w.x + s.b * w.y + s.c * w.z) || covers(s, a.n, t.a * w.x + t.b * w.y + t.c * w.z)) return true;
    return false;
}
}

void layered(std::vector<SimpleMeshData*> meshes, const std::vector<int>& skins) {
    // A piece that was lifted may meet one drawn a hair above on purpose: look again.
    for (int pass = 0; pass < 6; ++pass) {
        std::vector<Sheet> all;
        for (size_t i = 0; i < meshes.size(); ++i) sheetsOf(*meshes[i], skins[i], all);
        std::stable_sort(all.begin(), all.end(), [](const Sheet& a, const Sheet& b) { return a.area > b.area; });
        std::unordered_map<uint64_t, std::vector<int>> planes;
        auto key = [](const Sheet& s, int off) {
            const double d = (double)s.n.x * s.tris[0].a.x + (double)s.n.y * s.tris[0].a.y + (double)s.n.z * s.tris[0].a.z;
            const uint64_t x = (uint64_t)(int64_t)std::lround(s.n.x * 20 + 32), y = (uint64_t)(int64_t)std::lround(s.n.y * 20 + 32), z = (uint64_t)(int64_t)std::lround(s.n.z * 20 + 32);
            return (x << 58) ^ (y << 52) ^ (z << 46) ^ ((uint64_t)((int64_t)std::floor(d * 50.0) + off + (int64_t(1) << 40)) & ((uint64_t(1) << 46) - 1));
        };
        bool moved = false;
        for (size_t i = 0; i < all.size(); ++i) {
            Sheet& s = all[i];
            float up = 0;
            for (int off = -1; off <= 1; ++off) {
                const auto at = planes.find(key(s, off));
                if (at == planes.end()) continue;
                for (int j : at->second) {
                    const Sheet& b = all[(size_t)j];
                    const float e = kApart;
                    if (s.lo.x > b.hi.x + e || b.lo.x > s.hi.x + e || s.lo.y > b.hi.y + e || b.lo.y > s.hi.y + e || s.lo.z > b.hi.z + e || b.lo.z > s.hi.z + e) continue;
                    if (dot(s.n, b.n) < .9998f || (s.skin == b.skin && length(s.col - b.col) < .012f)) continue;
                    const float above = dot(b.n, s.tris[0].a - b.tris[0].a);
                    if (std::fabs(above) >= kApart || !over(s, b)) continue;
                    up = std::max(up, b.lift + kLift - above);
                }
            }
            s.lift = up;
            planes[key(s, 0)].push_back((int)i);
            if (up <= 0) continue;
            moved = true;
            for (uint32_t v = s.from; v <= s.to; ++v) s.mesh->verts[v].pos = s.mesh->verts[v].pos + s.n * up;
        }
        if (!moved) break;
    }
}

void layered(NyPart& p) {
    std::vector<SimpleMeshData*> m;
    std::vector<int> skins;
    for (int s = 0; s < (int)NySkin::Count; ++s) { m.push_back(&p.skin[s]); skins.push_back(s); }
    m.push_back(&p.glow); skins.push_back(-1);
    layered(m, skins);
}

} // namespace nyhome
} // namespace pm
