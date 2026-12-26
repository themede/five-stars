// MeshReduce.cpp - see the header.
#include "MeshReduce.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <queue>
#include <unordered_map>

namespace pm {
namespace {

struct Quadric {
    double a[10] = {};          // xx xy xz xw yy yz yw zz zw ww
    void plane(double x, double y, double z, double w, double k) {
        a[0] += k * x * x; a[1] += k * x * y; a[2] += k * x * z; a[3] += k * x * w;
        a[4] += k * y * y; a[5] += k * y * z; a[6] += k * y * w;
        a[7] += k * z * z; a[8] += k * z * w; a[9] += k * w * w;
    }
    void add(const Quadric& o) { for (int i = 0; i < 10; ++i) a[i] += o.a[i]; }
    double at(const Vec3& p) const {
        const double x = p.x, y = p.y, z = p.z;
        return a[0] * x * x + 2 * a[1] * x * y + 2 * a[2] * x * z + 2 * a[3] * x + a[4] * y * y + 2 * a[5] * y * z + 2 * a[6] * y + a[7] * z * z + 2 * a[8] * z + a[9];
    }
    bool best(Vec3& p) const {
        const double A = a[0], B = a[1], C = a[2], D = a[4], E = a[5], F = a[7];
        const double c0 = D * F - E * E, c1 = C * E - B * F, c2 = B * E - C * D, det = A * c0 + B * c1 + C * c2, size = A + D + F;
        if (std::fabs(det) < 1e-4 * size * size * size) return false;
        const double x = -a[3], y = -a[6], z = -a[8];
        p = Vec3((float)((c0 * x + c1 * y + c2 * z) / det), (float)((c1 * x + (A * F - C * C) * y + (B * C - A * E) * z) / det),
                 (float)((c2 * x + (B * C - A * E) * y + (A * D - B * B) * z) / det));
        return std::isfinite(p.x + p.y + p.z);
    }
};
struct Tri { int v[3]; uint32_t src[3]; bool gone = false; };
struct Fold { double cost; int a, b; uint32_t ageA, ageB; Vec3 to; bool operator<(const Fold& o) const { return cost > o.cost; } };

uint64_t edgeKey(int a, int b) { return a < b ? (uint64_t)a << 32 | (uint32_t)b : (uint64_t)b << 32 | (uint32_t)a; }

class Reducer {
public:
    Reducer(const SimpleMeshData& m, const ReduceHow& how) : m_from(m), m_how(how) { weld(); dropSmall(); weigh(); }
    SimpleMeshData run() { fold(); return out(); }

private:
    // Corners closer than `weld` become one: a shut line is closed before anything is folded.
    void weld() {
        const float cell = std::max(m_how.weld, 1.0e-4f), near2 = cell * cell;
        std::unordered_map<uint64_t, std::vector<int>> seen;
        seen.reserve(m_from.verts.size());
        std::vector<int> id(m_from.verts.size());
        const auto q = [&](float v) { return (int64_t)std::floor((double)v / cell); };
        const auto key = [](int64_t x, int64_t y, int64_t z) { return (uint64_t)(x & 0x1FFFFF) << 42 | (uint64_t)(y & 0x1FFFFF) << 21 | (uint64_t)(z & 0x1FFFFF); };
        for (size_t i = 0; i < m_from.verts.size(); ++i) {
            const Vec3& p = m_from.verts[i].pos;
            const int64_t x = q(p.x), y = q(p.y), z = q(p.z);
            int best = -1;
            float away = near2;
            for (int64_t a = x - 1; a <= x + 1; ++a) for (int64_t b = y - 1; b <= y + 1; ++b) for (int64_t c = z - 1; c <= z + 1; ++c) {
                const auto k = seen.find(key(a, b, c));
                if (k == seen.end()) continue;
                for (int w : k->second) if (lengthSq(m_at[(size_t)w] - p) < away) { away = lengthSq(m_at[(size_t)w] - p); best = w; }
            }
            if (best < 0) { best = (int)m_at.size(); m_at.push_back(p); seen[key(x, y, z)].push_back(best); }
            id[i] = best;
        }
        for (size_t i = 0; i + 2 < m_from.idx.size(); i += 3) {
            Tri t;
            for (int k = 0; k < 3; ++k) { t.src[k] = m_from.idx[i + (size_t)k]; t.v[k] = id[t.src[k]]; }
            if (t.v[0] != t.v[1] && t.v[1] != t.v[2] && t.v[2] != t.v[0]) m_tri.push_back(t);
        }
        m_live = (int)m_tri.size();
    }
    void dropSmall() {
        if (m_how.small <= 0) return;
        std::vector<int> up(m_at.size());
        for (size_t i = 0; i < up.size(); ++i) up[i] = (int)i;
        auto root = [&](int i) { while (up[(size_t)i] != i) i = up[(size_t)i] = up[(size_t)up[(size_t)i]]; return i; };
        for (const Tri& t : m_tri) { up[(size_t)root(t.v[0])] = root(t.v[1]); up[(size_t)root(t.v[1])] = root(t.v[2]); }
        std::vector<Vec3> lo(m_at.size(), Vec3(1e9f)), hi(m_at.size(), Vec3(-1e9f));
        for (size_t i = 0; i < m_at.size(); ++i) { const size_t r = (size_t)root((int)i); lo[r] = minV(lo[r], m_at[i]); hi[r] = maxV(hi[r], m_at[i]); }
        for (Tri& t : m_tri) { const size_t r = (size_t)root(t.v[0]); if (length(hi[r] - lo[r]) < m_how.small) { t.gone = true; --m_live; } }
    }
    Vec3 cross3(const Tri& t) const { return cross(m_at[(size_t)t.v[1]] - m_at[(size_t)t.v[0]], m_at[(size_t)t.v[2]] - m_at[(size_t)t.v[0]]); }
    void weigh() {
        m_q.resize(m_at.size());
        m_age.assign(m_at.size(), 0);
        m_of.resize(m_at.size());
        struct Side { int tris = 0, tri = 0; bool seam = false; };
        std::unordered_map<uint64_t, Side> sides;
        sides.reserve(m_tri.size() * 2);
        for (size_t i = 0; i < m_tri.size(); ++i) {
            const Tri& t = m_tri[i];
            if (t.gone) continue;
            const Vec3 c = cross3(t);
            const float two = length(c);
            const Vec3 n = two > 1e-12f ? c / two : Vec3(0, 1, 0);
            const double w = -(double)dot(n, m_at[(size_t)t.v[0]]);
            for (int k = 0; k < 3; ++k) {
                m_q[(size_t)t.v[k]].plane(n.x, n.y, n.z, w, (double)two * .5);
                m_of[(size_t)t.v[k]].push_back((int)i);
                Side& s = sides[edgeKey(t.v[k], t.v[(k + 1) % 3])];
                if (s.tris++) {
                    const SimpleVertex &p = m_from.verts[m_tri[(size_t)s.tri].src[0]], &q = m_from.verts[t.src[0]];
                    s.seam = s.seam || s.tris > 2 || lengthSq(p.col - q.col) > .01f || p.uv[0] != q.uv[0];
                }
                s.tri = (int)i;
            }
        }
        // An open edge, or one between two colours, is held by a plane that stands on it.
        for (const auto& s : sides) {
            const int a = (int)(s.first >> 32), b = (int)(uint32_t)s.first;
            if (s.second.tris == 1 || s.second.seam) {
                const Tri& t = m_tri[(size_t)s.second.tri];
                const Vec3 e = m_at[(size_t)b] - m_at[(size_t)a], n = normalizeSafe(cross(e, normalizeSafe(cross3(t), Vec3(0, 1, 0))), Vec3(0));
                const double w = -(double)dot(n, m_at[(size_t)a]), k = (double)lengthSq(e) * (s.second.tris == 1 ? 8.0 : 2.0);
                m_q[(size_t)a].plane(n.x, n.y, n.z, w, k);
                m_q[(size_t)b].plane(n.x, n.y, n.z, w, k);
            }
            offer(a, b);
        }
    }
    void offer(int a, int b) {
        Quadric q = m_q[(size_t)a];
        q.add(m_q[(size_t)b]);
        const Vec3 &p = m_at[(size_t)a], &r = m_at[(size_t)b], mid = (p + r) * .5f;
        Fold f;
        f.a = a; f.b = b; f.ageA = m_age[(size_t)a]; f.ageB = m_age[(size_t)b];
        f.to = mid;
        f.cost = q.at(mid);
        Vec3 s;
        if (q.best(s) && lengthSq(s - mid) < 1.5f * lengthSq(r - p)) { const double c = q.at(s); if (c < f.cost) { f.cost = c; f.to = s; } }
        for (const Vec3* e : { &p, &r }) { const double c = q.at(*e); if (c < f.cost) { f.cost = c; f.to = *e; } }
        f.cost = std::max(f.cost, 0.0) + 1e-9 * (double)lengthSq(r - p);       // on a flat sheet: the short ones first
        m_next.push(f);
    }
    // Would a triangle that stays turn over, or become a needle?
    bool turns(int v, int other, const Vec3& to) const {
        for (int i : m_of[(size_t)v]) {
            const Tri& t = m_tri[(size_t)i];
            if (t.gone || t.v[0] == other || t.v[1] == other || t.v[2] == other) continue;
            Vec3 p[3];
            for (int k = 0; k < 3; ++k) p[k] = t.v[k] == v ? to : m_at[(size_t)t.v[k]];
            const Vec3 was = cross3(t), is = cross(p[1] - p[0], p[2] - p[0]);
            const float a = length(was), b = length(is);
            if (a < 1e-12f) continue;
            if (b < 1e-9f || dot(was, is) < .25f * a * b) return true;
        }
        return false;
    }
    void fold() {
        std::vector<int> around;
        while (m_live > m_how.triangles && !m_next.empty()) {
            const Fold f = m_next.top();
            m_next.pop();
            if (m_age[(size_t)f.a] != f.ageA || m_age[(size_t)f.b] != f.ageB) continue;
            if (turns(f.a, f.b, f.to) || turns(f.b, f.a, f.to)) continue;
            m_at[(size_t)f.a] = f.to;
            m_q[(size_t)f.a].add(m_q[(size_t)f.b]);
            ++m_age[(size_t)f.a]; ++m_age[(size_t)f.b];
            for (int i : m_of[(size_t)f.b]) {
                Tri& t = m_tri[(size_t)i];
                if (t.gone) continue;
                for (int& v : t.v) if (v == f.b) v = f.a;
                if (t.v[0] == t.v[1] || t.v[1] == t.v[2] || t.v[2] == t.v[0]) { t.gone = true; --m_live; continue; }
                m_of[(size_t)f.a].push_back(i);
            }
            m_of[(size_t)f.b].clear();
            auto& mine = m_of[(size_t)f.a];
            mine.erase(std::remove_if(mine.begin(), mine.end(), [&](int i) { return m_tri[(size_t)i].gone; }), mine.end());
            around.clear();
            for (int i : mine) for (int v : m_tri[(size_t)i].v) if (v != f.a) around.push_back(v);
            std::sort(around.begin(), around.end());
            around.erase(std::unique(around.begin(), around.end()), around.end());
            for (int v : around) offer(f.a, v);
        }
    }
    SimpleMeshData out() const {
        SimpleMeshData o;
        const float sharp = std::cos(m_how.crease * PI / 180.0f);
        std::vector<Vec3> n(m_tri.size());
        for (size_t i = 0; i < m_tri.size(); ++i) if (!m_tri[i].gone) n[i] = cross3(m_tri[i]);
        struct Known { int v; uint32_t src; Vec3 nrm; uint32_t at; };
        std::unordered_map<int, std::vector<Known>> known;
        for (size_t i = 0; i < m_tri.size(); ++i) {
            const Tri& t = m_tri[i];
            const float a = length(n[i]);
            if (t.gone || a < 1e-9f) continue;
            for (int k = 0; k < 3; ++k) {
                Vec3 s(0);
                for (int j : m_of[(size_t)t.v[k]]) if (!m_tri[(size_t)j].gone && dot(n[(size_t)j], n[i]) >= sharp * length(n[(size_t)j]) * a) s += n[(size_t)j];
                s = normalizeSafe(s, n[i] / a);
                const SimpleVertex& c = m_from.verts[t.src[k]];
                auto& here = known[t.v[k]];
                uint32_t at = UINT32_MAX;
                for (const Known& q : here) {
                    const SimpleVertex& d = o.verts[q.at];
                    if (dot(q.nrm, s) > .9998f && lengthSq(d.col - c.col) < 1e-5f && d.uv[0] == c.uv[0]) { at = q.at; break; }
                }
                if (at == UINT32_MAX) {
                    SimpleVertex v = c;
                    v.pos = m_at[(size_t)t.v[k]];
                    v.nrm = s;
                    Vec3 g = cross(Vec3(0, 1, 0), s);
                    g = lengthSq(g) < 1e-6f ? Vec3(1, 0, 0) : normalize(g);
                    v.tan[0] = (int8_t)(g.x * 127); v.tan[1] = (int8_t)(g.y * 127); v.tan[2] = (int8_t)(g.z * 127); v.tan[3] = 127;
                    at = (uint32_t)o.verts.size();
                    o.verts.push_back(v);
                    here.push_back({ t.v[k], t.src[k], s, at });
                }
                o.idx.push_back(at);
            }
        }
        return o;
    }

    const SimpleMeshData& m_from;
    ReduceHow m_how;
    std::vector<Vec3> m_at;
    std::vector<Tri> m_tri;
    std::vector<Quadric> m_q;
    std::vector<uint32_t> m_age;
    std::vector<std::vector<int>> m_of;
    std::priority_queue<Fold> m_next;
    int m_live = 0;
};
} // namespace

SimpleMeshData reduceMesh(const SimpleMeshData& from, const ReduceHow& how) {
    if ((int)from.idx.size() / 3 <= how.triangles && how.small <= 0) return from;
    return Reducer(from, how).run();
}

void mendNormals(SimpleMeshData& m, float crease, float off) {
    const size_t faces = m.idx.size() / 3;
    std::unordered_map<uint64_t, uint32_t> at;
    std::vector<uint32_t> spot(m.verts.size());
    for (size_t i = 0; i < m.verts.size(); ++i) {
        const Vec3& p = m.verts[i].pos;
        const uint64_t k = ((uint64_t)(std::lround(p.x * 1500) & 0x1FFFFF) << 42) | ((uint64_t)(std::lround(p.y * 1500) & 0x1FFFFF) << 21) | (uint64_t)(std::lround(p.z * 1500) & 0x1FFFFF);
        spot[i] = at.emplace(k, (uint32_t)at.size()).first->second;
    }
    // Which way a face looks is what its corners say: the triangles are drawn from both sides.
    std::vector<Vec3> face(faces);
    std::vector<std::vector<uint32_t>> round(at.size());
    for (size_t f = 0; f < faces; ++f) {
        const SimpleVertex &a = m.verts[m.idx[f * 3]], &b = m.verts[m.idx[f * 3 + 1]], &c = m.verts[m.idx[f * 3 + 2]];
        face[f] = cross(b.pos - a.pos, c.pos - a.pos);
        if (dot(face[f], a.nrm + b.nrm + c.nrm) < 0) face[f] = face[f] * -1.0f;
        for (int k = 0; k < 3; ++k) round[spot[m.idx[f * 3 + k]]].push_back((uint32_t)f);
    }
    const float together = std::cos(crease * DEG2RAD), kept = std::cos(off * DEG2RAD);
    std::vector<uint32_t> last(m.verts.size(), ~0u);                      // of a corner that was split: the copy made last
    std::vector<uint8_t> used(m.verts.size(), 0);
    for (size_t f = 0; f < faces; ++f) {
        const Vec3 mine = normalizeSafe(face[f], Vec3());
        if (lengthSq(mine) < .5f) continue;
        for (int k = 0; k < 3; ++k) {
            uint32_t& i = m.idx[f * 3 + k];
            Vec3 sum;
            for (const uint32_t g : round[spot[i]]) if (dot(normalizeSafe(face[g], mine), mine) > together) sum += face[g];
            const Vec3 want = normalizeSafe(sum, mine);
            const Vec3 now = dot(want, normalizeSafe(m.verts[i].nrm, want)) >= kept ? m.verts[i].nrm : want;
            if (!used[i]) { used[i] = 1; if (lengthSq(now - m.verts[i].nrm) > 1e-8f) { last[i] = i; m.verts[i].nrm = now; } continue; }
            if (lengthSq(now - m.verts[i].nrm) < 1e-4f) continue;
            const uint32_t was = i;
            if (last[was] != ~0u && lengthSq(m.verts[last[was]].nrm - now) < 1e-4f) { i = last[was]; continue; }
            SimpleVertex v = m.verts[was];
            v.nrm = now;
            i = last[was] = (uint32_t)m.verts.size();
            m.verts.push_back(v);
        }
    }
}

} // namespace pm
