// ny_walk.h - can a person get there? A flood over the tops of the solids, a stride
// at a time; and the district as plain boxes, to stand round a part in a picture.
#pragma once
#include "ny_view.h"
#include <deque>
#include <map>

namespace pm {

class NyWalker {
public:
    static constexpr float kCell = 0.2f, kStep = 0.205f, kTall = 1.75f, kWide = 0.22f;
    float landX = ny::kShoreX;                 // the ground is at 0 west of this

    NyWalker(const NewYork& city, const NyDetail& d, const Vec3& lo, const Vec3& hi) : m_lo(lo), m_hi(hi) {
        std::vector<NewYork::Solid> all;
        const Vec3 mid = (lo + hi) * 0.5f;
        city.solidsNear(mid, 0.5f * lengthXZ(hi - lo) + 2.0f, all);
        for (const NewYork::Solid& s : d.solids) all.push_back(s);
        for (const NewYork::Solid& s : all)
            if (s.center.x + s.half.x > lo.x && s.center.x - s.half.x < hi.x && s.center.z + s.half.z > lo.z && s.center.z - s.half.z < hi.z) m_solids.push_back(s);
        m_w = (int)((hi.x - lo.x) / kCell) + 1; m_h = (int)((hi.z - lo.z) / kCell) + 1;
        m_at.resize((size_t)(m_w * m_h)); m_seen.resize(m_at.size());
        for (int i = 0; i < (int)m_solids.size(); ++i) {
            const NewYork::Solid& s = m_solids[(size_t)i];
            const float r = kWide + kCell;
            const int x0 = std::max(0, (int)((s.center.x - s.half.x - r - lo.x) / kCell)), x1 = std::min(m_w - 1, (int)((s.center.x + s.half.x + r - lo.x) / kCell) + 1);
            const int z0 = std::max(0, (int)((s.center.z - s.half.z - r - lo.z) / kCell)), z1 = std::min(m_h - 1, (int)((s.center.z + s.half.z + r - lo.z) / kCell) + 1);
            for (int z = z0; z <= z1; ++z) for (int x = x0; x <= x1; ++x) m_at[(size_t)(z * m_w + x)].push_back(i);
        }
    }
    // Everywhere a walk from `from` leads, never up or down more than one step.
    int flood(const Vec3& from) {
        for (auto& s : m_seen) s.clear();
        std::deque<std::pair<int, float>> open;
        int count = 0;
        auto visit = [&](int c, float y) {
            for (float s : m_seen[(size_t)c]) if (std::fabs(s - y) < 0.05f) return;
            m_seen[(size_t)c].push_back(y);
            open.push_back({ c, y });
            ++count;
        };
        const int cx = (int)((from.x - m_lo.x) / kCell), cz = (int)((from.z - m_lo.z) / kCell);
        float y;
        if (!stand(cx, cz, from.y, y)) return 0;
        visit(cz * m_w + cx, y);
        while (!open.empty()) {
            const auto [c, h] = open.front();
            open.pop_front();
            const int x = c % m_w, z = c / m_w;
            const int dx[4] = { 1, -1, 0, 0 }, dz[4] = { 0, 0, 1, -1 };
            for (int k = 0; k < 4; ++k) {
                const int nx = x + dx[k], nz = z + dz[k];
                if (nx < 0 || nz < 0 || nx >= m_w || nz >= m_h) continue;
                if (stand(nx, nz, h, y)) visit(nz * m_w + nx, y);
            }
        }
        return count;
    }
    bool reached(const Vec3& p, float loose = 0.7f) const {
        const int r = (int)(loose / kCell), cx = (int)((p.x - m_lo.x) / kCell), cz = (int)((p.z - m_lo.z) / kCell);
        for (int z = std::max(0, cz - r); z <= std::min(m_h - 1, cz + r); ++z)
            for (int x = std::max(0, cx - r); x <= std::min(m_w - 1, cx + r); ++x)
                for (float s : m_seen[(size_t)(z * m_w + x)]) if (std::fabs(s - p.y) < 0.16f) return true;
        return false;
    }
private:
    static bool onLand(float x, float z) {
        for (const NyRect& r : NewYork::land()) if (x > std::max(r.x0, ny::kShoreX) && x < r.x1 && z > r.z0 && z < r.z1) return true;
        return false;
    }
    // The floor under a cell for feet at height `h`, if a body fits over it.
    bool stand(int cx, int cz, float h, float& y) const {
        if (cx < 0 || cz < 0 || cx >= m_w || cz >= m_h) return false;
        const float x = m_lo.x + kCell * ((float)cx + 0.5f), z = m_lo.z + kCell * ((float)cz + 0.5f);
        const std::vector<int>& near_ = m_at[(size_t)(cz * m_w + cx)];
        y = x < landX || onLand(x, z) ? 0.0f : -1e9f;
        for (int i : near_) {
            const NewYork::Solid& s = m_solids[(size_t)i];
            const float top = s.center.y + s.half.y;
            if (std::fabs(x - s.center.x) <= s.half.x && std::fabs(z - s.center.z) <= s.half.z && top <= h + kStep) y = std::max(y, top);
        }
        if (y < h - kStep) return false;
        for (int i : near_) {
            const NewYork::Solid& s = m_solids[(size_t)i];
            if (std::fabs(x - s.center.x) > s.half.x + kWide || std::fabs(z - s.center.z) > s.half.z + kWide) continue;
            const float top = s.center.y + s.half.y, low = s.center.y - s.half.y;
            if (top > y + 2 * kStep + 0.02f && low < y + kTall) return false;     // two steps ahead is still a stair
        }
        return true;
    }
    Vec3 m_lo, m_hi;
    int m_w = 0, m_h = 0;
    std::vector<NewYork::Solid> m_solids;
    std::vector<std::vector<int>> m_at;
    std::vector<std::vector<float>> m_seen;
};

// The district round a part: its boxes, its highways as slabs, the river and the grass.
inline std::vector<NyPart> nyStandIn(const NewYork& city) {
    std::vector<NyPart> out(1);
    NyPart& p = out[0];
    for (const NyBlock* pb : city.allBlocks()) {
        const NyBlock& b = *pb;
        for (const NyBox& x : b.boxes) {
            if (!x.drawn) continue;
            if (x.fence) { const bool ew = x.half.x > x.half.z; const float run = ew ? x.half.x : x.half.z; for (float t = -run; t < run; t += .6f) nymesh::beam(p.of(NySkin::Metal), x.center + (ew ? Vec3(t, -x.half.y, 0) : Vec3(0, -x.half.y, t)), x.center + (ew ? Vec3(t, x.half.y, 0) : Vec3(0, x.half.y, t)), .012f, x.tint); nymesh::beam(p.of(NySkin::Metal), x.center + (ew ? Vec3(-run, x.half.y, 0) : Vec3(0, x.half.y, -run)), x.center + (ew ? Vec3(run, x.half.y, 0) : Vec3(0, x.half.y, run)), .025f, x.tint); continue; }
            nymesh::box(p.of(x.skin), x.center, x.half, x.tint);
        }
        nymesh::box(p.of(NySkin::Pavement), Vec3(0.5f * (b.px0 + b.px1), -0.02f, 0.5f * (b.pz0 + b.pz1)), Vec3(0.5f * (b.px1 - b.px0), 0.02f, 0.5f * (b.pz1 - b.pz0)), Vec3(.5f, .5f, .48f));
        for (const NyTree& t : b.trees) {
            nymesh::rod(p.of(NySkin::Wood), t.pos, t.pos + Vec3(0, .5f * t.height, 0), .16f, .1f, Vec3(.2f, .15f, .1f), 6);
            nymesh::ball(p.of(NySkin::Grass), t.pos + Vec3(0, .68f * t.height, 0), Vec3(t.radius, .32f * t.height, t.radius) * .8f, Vec3(.7f, .9f, .5f), 5, 8);
        }
        for (const CityFixture& f : b.fixtures) if (f.kind == FixtureKind::Bench)
            nymesh::box(p.of(NySkin::Wood), f.base + Vec3(0, .43f, 0), f.out.x != 0 ? Vec3(.35f, .43f, 1.27f) : Vec3(1.27f, .43f, .35f), Vec3(.35f, .25f, .15f));
    }
    for (const NyBox& x : city.landmarks()) if (x.drawn) nymesh::box(p.of(x.skin), x.center, x.half, x.tint);
    for (const Decks::Solid& s : city.decks().solids()) nymesh::box(p.of(NySkin::Pavement), s.center, s.half, Vec3(.42f, .42f, .40f));
    nymesh::prism(p.of(NySkin::Stone), [] { std::vector<Vec3> o; for (int i = 0; i < 24; ++i) o.push_back(Vec3(ny::kIslandX + ny::kIslandR * std::cos(TWO_PI * i / 24.0f), 0, ny::kCrossZ + ny::kIslandR * std::sin(TWO_PI * i / 24.0f))); return o; }(), -11, 10, Vec3(.3f, .3f, .3f));
    for (float x = 765; x < 2300; x += 307)
        for (float z = -2400; z < 2600; z += 500) nymesh::facing(p.of(NySkin::Metal), Vec3(0, 1, 0), Vec3(x, -.35f, z), Vec3(x + 307, -.35f, z), Vec3(x + 307, -.35f, z + 500), Vec3(x, -.35f, z + 500), Vec3(.10f, .14f, .15f));
    for (float x = -1500; x < 700; x += 453)
        for (float z = -2000; z < 2000; z += 500) nymesh::facing(p.of(NySkin::Asphalt), Vec3(0, 1, 0), Vec3(x, -.05f, z), Vec3(x + 453, -.05f, z), Vec3(x + 453, -.05f, z + 500), Vec3(x, -.05f, z + 500), Vec3(.7f, .7f, .7f));
    for (const NyRect& r : NewYork::land())
        if (r.x0 > 800) nymesh::box(p.of(NySkin::Asphalt), Vec3(.5f * (r.x0 + r.x1), -5.55f, .5f * (r.z0 + r.z1)), Vec3(.5f * (r.x1 - r.x0), 5.5f, .5f * (r.z1 - r.z0)), Vec3(.7f, .7f, .7f));
    return out;
}
// A mover's models where they are now, as still parts.
inline void nyAppendMover(std::vector<NyPart>& out, const NyMover& m) {
    for (const NyModel& k : m.models)
        for (const Mat4& at : k.at) {
            NyPart p;
            auto put = [&](SimpleMeshData& to, const SimpleMeshData& from) {
                to = from;
                for (SimpleVertex& v : to.verts) { const Vec3 o = transformPoint(at, Vec3()); v.nrm = normalizeSafe(transformPoint(at, v.nrm) - o, Vec3(0, 1, 0)); v.pos = transformPoint(at, v.pos); }
            };
            for (int s = 0; s < (int)NySkin::Count; ++s) put(p.skin[s], k.part.skin[s]);
            put(p.glow, k.part.glow);
            out.push_back(std::move(p));
        }
}
} // namespace pm
