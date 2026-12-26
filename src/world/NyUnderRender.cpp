#include "NyUnderRender.h"
#include "NySubway.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
constexpr float kLid = -0.62f;             // what is wholly lower than this is the subway's own
constexpr float kMouth = 45.0f;            // from a stair in the pavement, close enough to look down it
constexpr float kDrop = 30.0f;             // a patch goes when it is this much further than it came at
constexpr size_t kPerFrame = 700000;       // bytes sent up in one frame: a third of a millisecond

uint32_t ten(float v, float lo, float hi) { return (uint32_t)(clampf((v - lo) / (hi - lo), 0.0f, 1.0f) * 1023.0f + 0.5f); }
float back(uint32_t v, float lo, float hi) { return lo + (hi - lo) * (float)(v & 1023u) / 1023.0f; }
}

NyUnderRender::Small NyUnderRender::pack(const SimpleVertex& v) {
    auto root = [](float c) { return std::sqrt(std::max(c, 0.0f)); };        // finer in the dark, where it is seen
    Small s;
    s.pos = v.pos;
    s.nrm = ten(v.nrm.x, -1.0f, 1.0f) | ten(v.nrm.y, -1.0f, 1.0f) << 10 | ten(v.nrm.z, -1.0f, 1.0f) << 20;
    s.col = ten(root(v.col.x), 0.0f, 1.05f) | ten(root(v.col.y), 0.0f, 1.05f) << 10 | ten(root(v.col.z), 0.0f, 1.05f) << 20;
    for (int i = 0; i < 4; ++i) s.tan[i] = v.tan[i];
    return s;
}
SimpleVertex NyUnderRender::unpack(const Small& s) {
    SimpleVertex v;
    v.pos = s.pos;
    v.nrm = normalizeSafe(Vec3(back(s.nrm, -1.0f, 1.0f), back(s.nrm >> 10, -1.0f, 1.0f), back(s.nrm >> 20, -1.0f, 1.0f)), Vec3(0, 1, 0));
    const Vec3 c(back(s.col, 0.0f, 1.05f), back(s.col >> 10, 0.0f, 1.05f), back(s.col >> 20, 0.0f, 1.05f));
    v.col = Vec3(c.x * c.x, c.y * c.y, c.z * c.z);
    for (int i = 0; i < 4; ++i) v.tan[i] = s.tan[i];
    const Vec3 t = normalizeSafe(Vec3((float)s.tan[0], (float)s.tan[1], (float)s.tan[2]), Vec3(1, 0, 0));
    v.uv[0] = dot(s.pos, t); v.uv[1] = dot(s.pos, cross(v.nrm, t));
    return v;
}

void NyUnderRender::take(NyDetail& d) {
    const std::vector<NyRect>& own = nysub::ground();
    auto ours = [&](const Vec3& p) {
        for (const NyRect& r : own) if (p.x > r.x0 - 3.0f && p.x < r.x1 + 3.0f && p.z > r.z0 - 3.0f && p.z < r.z1 + 3.0f) return true;
        return false;
    };
    for (NyPart& part : d.parts) {
        Vec3 lo, hi;
        part.bounds(lo, hi);
        if (lo.y > kLid || !ours((lo + hi) * 0.5f)) {
            // A patch may be centred outside and still hold a piece of a tunnel.
            bool any = false;
            for (const NyRect& r : own) any = any || (lo.y < kLid && lo.x < r.x1 && hi.x > r.x0 && lo.z < r.z1 && hi.z > r.z0);
            if (!any) continue;
        }
        Patch q;
        q.lo = Vec3(1e9f, 1e9f, 1e9f); q.hi = Vec3(-1e9f, -1e9f, -1e9f);
        q.range = part.range;
        for (int s = 0; s < kSkins; ++s) {
            SimpleMeshData& from = s < (int)NySkin::Count ? part.skin[s] : part.glow;
            if (from.idx.empty()) continue;
            // Triangle by triangle: a stair's upper steps stay with the street.
            std::vector<int> to(from.verts.size(), -1);
            std::vector<char> mine(from.verts.size(), 0);
            bool rest = false, some = false;
            for (size_t i = 0; i < from.verts.size(); ++i) mine[i] = from.verts[i].pos.y < kLid && ours(from.verts[i].pos);
            std::vector<uint32_t> stay;
            for (size_t i = 0; i + 2 < from.idx.size(); i += 3) {
                const uint32_t* t = &from.idx[i];
                if (mine[t[0]] && mine[t[1]] && mine[t[2]]) {
                    some = true;
                    for (int j = 0; j < 3; ++j) {
                        int& n = to[t[j]];
                        if (n < 0) { n = (int)q.verts[s].size(); const SimpleVertex& v = from.verts[t[j]]; q.verts[s].push_back(pack(v)); q.lo = minV(q.lo, v.pos); q.hi = maxV(q.hi, v.pos); }
                        q.idx[s].push_back((uint32_t)n);
                    }
                } else { rest = true; stay.insert(stay.end(), t, t + 3); }
            }
            if (!some) continue;
            q.verts[s].shrink_to_fit(); q.idx[s].shrink_to_fit();
            if (!rest) { from.verts = {}; from.idx = {}; continue; }
            SimpleMeshData left;
            std::fill(to.begin(), to.end(), -1);
            for (uint32_t i : stay) {
                if (to[i] < 0) { to[i] = (int)left.verts.size(); left.verts.push_back(from.verts[i]); }
                left.idx.push_back((uint32_t)to[i]);
            }
            from = std::move(left);
        }
        for (int s = 0; s < kSkins; ++s) q.bytes += q.verts[s].size() * sizeof(PackedVertex) + q.idx[s].size() * 4;
        if (!q.bytes) continue;
        for (int s = 0; s < kSkins; ++s) m_stats.kept += q.verts[s].size() * sizeof(Small) + q.idx[s].size() * 4;
        m_all.push_back(std::move(q));
    }
    d.parts.erase(std::remove_if(d.parts.begin(), d.parts.end(), [](const NyPart& p) { return p.empty(); }), d.parts.end());
    m_stats.patches = (int)m_all.size();
}

float NyUnderRender::away(const Patch& p, const Vec3& e) const {
    const float dx = std::max(std::max(p.lo.x - e.x, e.x - p.hi.x), 0.0f), dz = std::max(std::max(p.lo.z - e.z, e.z - p.hi.z), 0.0f);
    const float dy = std::max(std::max(p.lo.y - e.y, e.y - p.hi.y), 0.0f);
    return std::sqrt(dx * dx + dz * dz + 4.0f * dy * dy);        // a line passing underneath is further than it looks
}
bool NyUnderRender::awake(const Vec3& e) const {
    if (e.y < kLid) return true;
    if (e.y > 60.0f) return false;
    for (const nysub::Stair& q : nysub::allStairs()) if (lengthSq(q.mouth - e) < kMouth * kMouth) return true;
    return false;
}

void NyUnderRender::update(Renderer& gfx, const Vec3& eye, bool wait) {
    m_awake = awake(eye);
    auto drop = [&](int i) {
        Patch& p = m_all[(size_t)i];
        for (GpuMesh& m : p.mesh) m.release();
        p.up = false;
        m_stats.onCard -= p.bytes;
    };
    if (!m_awake) {
        for (int i : m_up) drop(i);
        m_up.clear();
        m_stats.loaded = 0;
        return;
    }
    const float reach = eye.y < kLid ? 1e9f : kMouth + 10.0f;       // from the street only what is under the stair
    auto want = [&](const Patch& p, float more) { return away(p, eye) < std::min((p.range > 0.0f ? p.range : 240.0f) + 4.0f, reach) + more; };
    for (size_t i = 0; i < m_up.size(); )
        if (!want(m_all[(size_t)m_up[i]], kDrop)) { drop(m_up[i]); m_up[i] = m_up.back(); m_up.pop_back(); } else ++i;
    // The nearest first, and of two as near the one that is seen from further off.
    static thread_local std::vector<std::pair<float, int>> queue;
    queue.clear();
    for (int i = 0; i < (int)m_all.size(); ++i) {
        const Patch& p = m_all[(size_t)i];
        if (!p.up && want(p, 0.0f)) queue.push_back({ away(p, eye) - 0.3f * p.range, i });
    }
    std::sort(queue.begin(), queue.end());
    size_t sent = 0;
    for (const auto& q : queue) {
        Patch& p = m_all[(size_t)q.second];
        if (!wait && sent && sent + p.bytes > kPerFrame) break;
        for (int s = 0; s < kSkins; ++s) {
            if (p.idx[s].empty()) continue;
            std::vector<SimpleVertex> v(p.verts[s].size());
            for (size_t i = 0; i < v.size(); ++i) v[i] = unpack(p.verts[s][i]);
            p.mesh[s] = gfx.createSimpleMesh(v, p.idx[s]);
        }
        p.up = true;
        m_up.push_back(q.second);
        m_stats.onCard += p.bytes;
        sent += p.bytes;
    }
    m_stats.onCardMost = std::max(m_stats.onCardMost, m_stats.onCard);
    m_stats.loaded = (int)m_up.size();
}

void NyUnderRender::draw(Renderer& gfx, bool depthOnly, const Vec3& eye) {
    if (!m_awake || m_up.empty()) return;
    const bool shadow = depthOnly && !gfx.inDepthPrepass();
    const Frustum view(gfx.passViewProj());
    static thread_local std::vector<const Patch*> seen;
    seen.clear();
    for (int i : m_up) {
        const Patch& p = m_all[(size_t)i];
        const float far_ = (p.range > 0.0f ? p.range : 240.0f) * (shadow ? 0.6f : 1.0f);
        if (away(p, eye) < far_ && view.sees(p.lo, p.hi)) seen.push_back(&p);
    }
    static const Material kinds[(int)NySkin::Count] = {
        Materials::stone(), Materials::stone(), Materials::stone(), Materials::gunmetal(),
        Materials::wood(), Materials::concrete(), Materials::concrete(), Materials::dirt() };
    int draws = 0;
    gfx.setClean(true);                                  // no soot from the street down here; it has its own
    for (int s = 0; s < kSkins; ++s) {
        const bool glow = s == (int)NySkin::Count;
        if (shadow && (glow || s == (int)NySkin::Pavement)) continue;
        bool set = depthOnly;
        for (const Patch* p : seen) {
            if (!p->mesh[s].vb) continue;
            if (!set) {
                Material m;
                if (glow) { m.roughness = 0.35f; m.emissive = 7.2f; }
                else {
                    m = kinds[s];
                    if (s == (int)NySkin::Metal) { m.metallic = 0.35f; m.roughness = 0.55f; }
                }
                gfx.setMaterial(m);
                gfx.setSurface(glow ? nullptr : m_tiles.skin[s]);
                set = true;
            }
            gfx.drawStatic(p->mesh[s], Mat4::identity(), Vec3(1), depthOnly);
            ++draws;
        }
    }
    gfx.setClean(false);
    if (!depthOnly) { gfx.setSurface(nullptr); m_stats.drawn = (int)seen.size(); m_stats.draws = draws; }
}

void NyUnderRender::release() {
    for (int i : m_up) for (GpuMesh& m : m_all[(size_t)i].mesh) m.release();
    m_up.clear(); m_all.clear();
    m_stats = Stats{};
}

} // namespace pm
