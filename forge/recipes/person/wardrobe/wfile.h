// wfile.h - from the finished garment to the file the game reads.
//
// THE CLOTH FILE (.cloth, "PMCL" version 1), little endian:
//   uint32 magic, version, flags, cellCount, hatCount, 3 x { vertices, indices }
//   per level: ClothVertex[vertices]; uint16[indices] (padded to 4 bytes)
//   CellSpan[cellCount]: what the garment covers, on the cells of cells.bin
//   float[hatCount]: a hat's inside, metres from the middle of the skull, 24 x 48 directions
// ClothVertex and CellSpan are declared in src/game/WardrobeFile.h, shared with the game.
#pragma once
#include "wparts.h"
#include "../../../../src/game/WardrobeFile.h"

namespace wear {

struct Bvh2 {
    struct Node { Vec3 lo, hi; int l = -1, r = -1, s = 0, n = 0; }; std::vector<Node> nd; std::vector<int> id; std::vector<Vec3> a, e1, e2;
    void add(const Vec3& A, const Vec3& B, const Vec3& C) { a.push_back(A); e1.push_back(B - A); e2.push_back(C - A); }
    void build() { id.resize(a.size()); for (size_t i = 0; i < id.size(); ++i) id[i] = (int)i; nd.clear(); if (!id.empty()) node(0, (int)id.size()); }
    int node(int s, int n) {
        Node q; q.lo = Vec3(1e9f,1e9f,1e9f); q.hi = q.lo*-1.f; for (int i = s; i < s+n; ++i) { int k = id[i]; for (Vec3 p : {a[k], a[k]+e1[k], a[k]+e2[k]}) { q.lo = minV(q.lo,p); q.hi = maxV(q.hi,p); } } q.s = s; q.n = n; int me = (int)nd.size(); nd.push_back(q);
        if (n > 6) { Vec3 d = q.hi - q.lo; int ax = d.x > d.y ? (d.x > d.z ? 0 : 2) : (d.y > d.z ? 1 : 2); auto key = [&](int k) { Vec3 c = a[k]*3.f + e1[k] + e2[k]; return ax == 0 ? c.x : ax == 1 ? c.y : c.z; }; std::nth_element(id.begin()+s, id.begin()+s+n/2, id.begin()+s+n, [&](int x, int y) { return key(x) < key(y); }); int l = node(s, n/2), r = node(s+n/2, n - n/2); nd[me].l = l; nd[me].r = r; }
        return me;
    }
    // nearest hit along a unit direction, or tmax; `tri` tells which
    float trace(const Vec3& o, const Vec3& d, float tmax, int* tri = nullptr) const {
        if (nd.empty()) return tmax; int st[64], sp = 0; st[sp++] = 0; Vec3 inv(1/(std::fabs(d.x) < 1e-9f ? 1e-9f : d.x), 1/(std::fabs(d.y) < 1e-9f ? 1e-9f : d.y), 1/(std::fabs(d.z) < 1e-9f ? 1e-9f : d.z));
        while (sp) { const Node& q = nd[st[--sp]]; Vec3 t0 = mulv(q.lo - o, inv), t1 = mulv(q.hi - o, inv), mn = minV(t0,t1), mx = maxV(t0,t1); float n = std::max(std::max(mn.x,mn.y),std::max(mn.z,0.f)), f = std::min(std::min(mx.x,mx.y),std::min(mx.z,tmax)); if (n > f) continue;
            if (q.l >= 0) { st[sp++] = q.l; st[sp++] = q.r; continue; }
            for (int i = q.s; i < q.s+q.n; ++i) { int k = id[i]; Vec3 pv = cross(d, e2[k]); float det = dot(e1[k], pv); if (std::fabs(det) < 1e-14f) continue; float iv = 1/det; Vec3 tv = o - a[k]; float u = dot(tv,pv)*iv; if (u < 0 || u > 1) continue; Vec3 qv = cross(tv, e1[k]); float v = dot(d,qv)*iv; if (v < 0 || u+v > 1) continue; float t = dot(e2[k],qv)*iv; if (t > 0 && t < tmax) { tmax = t; if (tri) *tri = k; } } }
        return tmax;
    }
};

// How open to the sky each vertex is, in the stand, with the body in the way.
inline void occlude(Out& o, const TriMesh* body, float radius, int rays) {
    Bvh2 b; for (size_t k = 0; k + 2 < o.i.size(); k += 3) if (!o.v[o.i[k]].laid) b.add(o.v[o.i[k]].p, o.v[o.i[k+1]].p, o.v[o.i[k+2]].p);
    if (body) for (size_t k = 0; k + 2 < body->i.size(); k += 3) b.add(body->v[body->i[k]].p, body->v[body->i[k+1]].p, body->v[body->i[k+2]].p);
    b.build(); const int N = (int)o.v.size();
    forge::parallelFor((N + 255)/256, [&](int job) { for (int i = job*256; i < std::min(N, job*256 + 256); ++i) { OV& v = o.v[i]; Vec3 a = normalizeSafe(cross(v.n, std::fabs(v.n.y) < .9f ? Vec3(0,1,0) : Vec3(1,0,0)), Vec3(1,0,0)), c = cross(v.n, a); float s = 0;
        for (int k = 0; k < rays; ++k) { float r2 = (k + .5f)/rays, w = 2.399963f*k, r = std::sqrt(r2), h = std::sqrt(1 - r2); Vec3 d = a*(r*std::cos(w)) + c*(r*std::sin(w)) + v.n*h; float t = b.trace(v.p + v.n*.0012f, d, radius); s += t >= radius ? 1.f : .75f*sq(t/radius); }
        v.ao *= lerpf(.12f, 1.f, s/rays); } });
}

// ------------------------------------------------------------- fewer triangles ---
// Half-edge collapse on the finished vertices: a seam between two pieces of the
// pattern only shortens along itself, so the unwrap and the stitching survive.
struct Quad { double a = 0, b = 0, c = 0, d = 0, e = 0, f = 0, g = 0, h = 0, i = 0, j = 0, w = 0;
    void plane(const Vec3& n, const Vec3& p, double W) { double D = -(double)dot(n, p); a += W*n.x*n.x; b += W*n.x*n.y; c += W*n.x*n.z; d += W*n.x*D; e += W*n.y*n.y; f += W*n.y*n.z; g += W*n.y*D; h += W*n.z*n.z; i += W*n.z*D; j += W*D*D; w += W; }
    void add(const Quad& q) { a += q.a; b += q.b; c += q.c; d += q.d; e += q.e; f += q.f; g += q.g; h += q.h; i += q.i; j += q.j; w += q.w; }
    double at(const Vec3& p) const { double x = p.x, y = p.y, z = p.z; return std::max(0., a*x*x + 2*b*x*y + 2*c*x*z + 2*d*x + e*y*y + 2*f*y*z + 2*g*y + h*z*z + 2*i*z + j)/std::max(w, 1e-20); } };

inline void thin(std::vector<OV>& v, std::vector<uint32_t>& ix, float err, float maxEdge, float turn, size_t target) {
    std::unordered_map<uint64_t, std::vector<uint32_t>> hash; std::vector<uint32_t> pid(v.size()); std::vector<Vec3> P; std::vector<Quad> Q;
    auto key = [](const Vec3& p) { return ((uint64_t)(uint32_t)(int)std::lround(p.x*2e5f) & 0x1fffff) << 42 | ((uint64_t)(uint32_t)(int)std::lround(p.y*2e5f) & 0x1fffff) << 21 | ((uint64_t)(uint32_t)(int)std::lround(p.z*2e5f) & 0x1fffff); };
    std::unordered_map<uint64_t, uint32_t> weld; for (size_t i = 0; i < v.size(); ++i) { auto t = weld.emplace(key(v[i].p), (uint32_t)P.size()); if (t.second) P.push_back(v[i].p); pid[i] = t.first->second; }
    Q.resize(P.size()); std::vector<std::array<uint32_t,3>> T;
    for (size_t k = 0; k + 2 < ix.size(); k += 3) { std::array<uint32_t,3> t{ix[k], ix[k+1], ix[k+2]}; if (pid[t[0]] == pid[t[1]] || pid[t[1]] == pid[t[2]] || pid[t[0]] == pid[t[2]]) continue; T.push_back(t); }
    auto nrm = [&](uint32_t a, uint32_t b, uint32_t c) { return cross(P[b] - P[a], P[c] - P[a]); };
    for (auto& t : T) { Vec3 g = nrm(pid[t[0]], pid[t[1]], pid[t[2]]); float l = length(g); if (l < 1e-14f) continue; for (uint32_t x : t) Q[pid[x]].plane(g*(1/l), P[pid[x]], l); }
    // a seam and an open edge stay where they are sewn: a wall stands along each
    { std::unordered_map<uint64_t, std::array<uint32_t,3>> ed; auto ek = [](uint32_t a, uint32_t b) { if (a > b) std::swap(a, b); return ((uint64_t)a << 32) | b; };
      auto wall = [&](uint32_t a, uint32_t b, uint32_t c) { Vec3 e = P[b] - P[a], g = nrm(a, b, c), n = cross(e, g); float l = length(n); if (l < 1e-16f) return; n = n*(1/l); const double w = 2.5*lengthSq(e); Quad q; q.plane(n, P[a], w); q.w = 0; Q[a].add(q); Q[b].add(q); };
      for (auto& t : T) for (int j = 0; j < 3; ++j) { uint32_t A = t[j], B = t[(j+1)%3], a = pid[A], b = pid[B], c = pid[t[(j+2)%3]]; auto it = ed.find(ek(a,b)); if (it == ed.end()) { if (a < b) ed[ek(a,b)] = {A, B, c}; else ed[ek(a,b)] = {B, A, c}; continue; } uint32_t lo = a < b ? A : B, hi = a < b ? B : A; if (it->second[0] != lo || it->second[1] != hi) { wall(a, b, c); if (it->second[2] != ~0u) wall(a, b, it->second[2]); } it->second[2] = ~0u; }
      for (auto& q : ed) if (q.second[2] != ~0u) wall(pid[q.second[0]], pid[q.second[1]], q.second[2]); }
    const float cosT = std::cos(turn);
    for (int pass = 0; pass < 60 && T.size() > target; ++pass) {
        std::vector<std::vector<uint32_t>> inc(P.size()); for (uint32_t k = 0; k < T.size(); ++k) for (uint32_t x : T[k]) inc[pid[x]].push_back(k);
        struct Op { float cost; uint32_t u, to; }; std::vector<Op> ops; std::vector<Op> found(P.size(), Op{1e9f,0,0});
        // what happens to every corner of u if it goes to `to`: pairs (old wedge, new wedge)
        auto plan = [&](uint32_t u, uint32_t to, std::vector<std::pair<uint32_t,uint32_t>>& map, bool check) -> bool {
            map.clear(); int shared = 0; std::vector<uint32_t> wed; std::unordered_map<uint32_t,int> cnt;
            for (uint32_t k : inc[u]) { uint32_t mine = 0, other = ~0u; for (uint32_t x : T[k]) { if (pid[x] == u) mine = x; else ++cnt[pid[x]]; if (pid[x] == to) other = x; } if (std::find(wed.begin(), wed.end(), mine) == wed.end()) wed.push_back(mine); if (other != ~0u) { ++shared; bool seen = false; for (auto& m : map) if (m.first == mine) { if (m.second != other) return false; seen = true; } if (!seen) map.push_back({mine, other}); } }
            if (shared == 0 || shared > 2 || wed.size() > 2 || map.size() != wed.size()) return false;
            int border = 0; for (auto& c : cnt) { if (c.second == 1) ++border; if (c.second > 2) return false; } if (border && (shared != 1 || border != 2)) return false;
            if (!check) return true;
            for (uint32_t k : inc[u]) { uint32_t q[3]; bool has = false; int at = 0; for (int j = 0; j < 3; ++j) { q[j] = pid[T[k][j]]; if (q[j] == to) has = true; if (q[j] == u) at = j; } if (has) continue; Vec3 o = nrm(q[0],q[1],q[2]); q[at] = to; Vec3 n = nrm(q[0],q[1],q[2]); float l = length(n), lo = length(o); if (l < 1e-13f || dot(n, o) < cosT*l*lo) return false; for (int j = 0; j < 3; ++j) if (length(P[q[j]] - P[q[(j+1)%3]]) > maxEdge) return false; Vec3 vn(0,0,0); uint32_t wv = 0; for (auto& m : map) if (m.first == T[k][at]) wv = m.second; for (int j = 0; j < 3; ++j) vn = vn + v[j == at ? wv : T[k][j]].n; if (dot(n, vn) < .25f*l*length(vn)) return false;
                // needles shade badly
                float e = 0; for (int j = 0; j < 3; ++j) e = std::max(e, length(P[q[j]] - P[q[(j+1)%3]])); float eo = 0; q[at] = u; for (int j = 0; j < 3; ++j) eo = std::max(eo, length(P[q[j]] - P[q[(j+1)%3]])); if (l/(e*e) < .06f && l/(e*e) < .8f*lo/(eo*eo)) return false; }
            // the ring of common neighbours must be the two wing tips and nothing else
            int common = 0; std::unordered_map<uint32_t,int> nu; for (uint32_t k : inc[u]) for (uint32_t x : T[k]) nu[pid[x]] = 1; for (uint32_t k : inc[to]) for (uint32_t x : T[k]) { auto it = nu.find(pid[x]); if (it != nu.end() && it->second == 1 && pid[x] != u && pid[x] != to) { ++common; it->second = 2; } } return common == shared; };
        forge::parallelFor((int)(P.size()+511)/512, [&](int job) { std::vector<std::pair<uint32_t,uint32_t>> map; for (uint32_t u = job*512; u < std::min((size_t)job*512+512, P.size()); ++u) { if (inc[u].empty()) continue; std::vector<std::pair<float,uint32_t>> c;
            for (uint32_t k : inc[u]) for (int j = 0; j < 3; ++j) { uint32_t to = pid[T[k][j]]; if (to == u) continue; bool dup = false; for (auto& q : c) dup |= q.second == to; if (dup) continue; float l2 = lengthSq(P[to] - P[u]); float cost = (float)Q[u].at(P[to]); float nd = 1 - dot(v[T[k][0]].n*(pid[T[k][0]] == u) + v[T[k][1]].n*(pid[T[k][1]] == u) + v[T[k][2]].n*(pid[T[k][2]] == u), v[T[k][j]].n); cost += std::max(0.f, nd)*l2*.05f + l2*1e-6f; if (cost < err*err) c.push_back({cost, to}); }
            std::sort(c.begin(), c.end()); for (auto& q : c) if (plan(u, q.second, map, true)) { found[u] = Op{q.first, u, q.second}; break; } } });
        for (const Op& o : found) if (o.cost < 1e8f) ops.push_back(o); if (ops.empty()) break;
        std::sort(ops.begin(), ops.end(), [](const Op& a, const Op& b) { return a.cost < b.cost || (a.cost == b.cost && a.u < b.u); });
        std::vector<char> used(P.size(), 0); std::vector<char> dead(T.size(), 0); size_t live = T.size(), did = 0; std::vector<std::pair<uint32_t,uint32_t>> map;
        for (const Op& o : ops) { if (live <= target) break; bool free_ = !used[o.u] && !used[o.to]; for (uint32_t k : inc[o.u]) for (uint32_t x : T[k]) if (used[pid[x]]) free_ = false; if (!free_ || !plan(o.u, o.to, map, false)) continue;
            for (uint32_t k : inc[o.u]) for (uint32_t x : T[k]) used[pid[x]] = 1; for (uint32_t k : inc[o.to]) for (uint32_t x : T[k]) used[pid[x]] = 1;
            for (uint32_t k : inc[o.u]) { bool has = false; for (uint32_t x : T[k]) has |= pid[x] == o.to; if (has) { dead[k] = 1; --live; continue; } for (uint32_t& x : T[k]) for (auto& m : map) if (x == m.first) { x = m.second; break; } } Q[o.to].add(Q[o.u]); ++did; }
        size_t k = 0; for (size_t i = 0; i < T.size(); ++i) if (!dead[i]) T[k++] = T[i]; T.resize(k); if (!did) break;
    }
    std::vector<int> id(v.size(), -1); std::vector<OV> nv; ix.clear(); for (auto& t : T) for (uint32_t x : t) { if (id[x] < 0) { id[x] = (int)nv.size(); nv.push_back(v[x]); } ix.push_back((uint32_t)id[x]); } v.swap(nv);
}

inline void octa(const Vec3& n, int16_t o[2]) { float s = std::fabs(n.x) + std::fabs(n.y) + std::fabs(n.z); float x = n.x/s, y = n.y/s; if (n.z < 0) { float a = (1 - std::fabs(y))*(x < 0 ? -1 : 1), b = (1 - std::fabs(x))*(y < 0 ? -1 : 1); x = a; y = b; } o[0] = (int16_t)std::lround(clampf(x,-1,1)*32767); o[1] = (int16_t)std::lround(clampf(y,-1,1)*32767); }
inline uint8_t u8(float x) { return (uint8_t)std::lround(clampf(x, 0, 1)*255); }

struct SaveOpt { size_t tris[3] = {11500, 4200, 1300}; float err[3] = {.0005f, .0020f, .0065f}, edge[3] = {.034f, .075f, .16f}; uint32_t flags = 0; bool ao = true; const TriMesh* body = nullptr; std::function<float(const Vec3&)> cover; std::vector<float> hat; bool open = false, trunk = false; float aoR = .11f; };

// The nearest cell that is not an arm: what goes round the body has nothing to do with the arm beside it.
inline int trunkCell(const Vec3& p) { int best = 0; float bd = 1e9f; for (size_t i = 0; i < CELLS.stand.size(); ++i) { if ((CELLS.part[i] == 1 || CELLS.part[i] == 2) && CELLS.stand[i].y < 1.40f) continue; const float d = lengthSq(CELLS.stand[i] - p); if (d < bd) { bd = d; best = (int)i; } } return best; }

// Between a sleeve and the side of a coat the nearest cell may be that of the other one; it faces the other way, and cloth lifted along
// it goes in instead of out. `arm`: which of the two the cloth belongs to.
inline int cellOf(const Vec3& p, bool arm) { const int c = CELLS.nearest(p); auto isArm = [](int i) { return CELLS.part[i] == 1 || CELLS.part[i] == 2; }; if (!STAND.on || c < 0 || p.y > 1.36f || isArm(c) == arm) return c;
    int best = c; float bd = sq(.11f); for (size_t i = 0; i < CELLS.stand.size(); ++i) { if (isArm((int)i) != arm) continue; const float d = lengthSq(CELLS.stand[i] - p); if (d < bd) { bd = d; best = (int)i; } } return best; }

inline bool save(const std::string& path, Out o, const SaveOpt& so, std::string& report) {
    using namespace pm; const bool head = o.headBone >= 0;
    if (!head) CELLS.pose();
    { size_t bad = 0; for (const OV& v : o.v) if (!(std::fabs(v.p.x) < 9 && std::fabs(v.p.y) < 9 && std::fabs(v.p.z) < 9 && std::fabs(v.n.x + v.n.y + v.n.z) < 9)) { if (!bad++) fprintf(stderr, " first bad: slot %d stitch %d chart %d s %.3f %.3f %.3f u %.3f v %.3f\n", v.slot, v.stitch, v.chart, v.s.x, v.s.y, v.s.z, v.u, v.v); } if (bad) { report += " NOT A NUMBER in the mesh"; return false; } }
    if (so.ao) occlude(o, so.body, so.aoR, 64);
    // what the garment covers
    std::vector<CellSpan> span; if (!head) { span.assign(CELLS.stand.size(), CellSpan{255,0,0,0}); Bvh2 b; for (size_t k = 0; k + 2 < o.i.size(); k += 3) b.add(o.v[o.i[k]].p, o.v[o.i[k+1]].p, o.v[o.i[k+2]].p); b.build();
        std::vector<char> onArm(o.i.size()/3); forge::parallelFor((int)(onArm.size()+255)/256, [&](int job) { for (size_t k = job*256; k < std::min(onArm.size(), (size_t)job*256+256); ++k) { const int c = CELLS.nearest((o.v[o.i[k*3]].p + o.v[o.i[k*3+1]].p + o.v[o.i[k*3+2]].p)*(1/3.f)); onArm[k] = CELLS.part[c] == 1 || CELLS.part[c] == 2; } });
        forge::parallelFor((int)(span.size()+63)/64, [&](int job) { for (size_t i = job*64; i < std::min(span.size(), (size_t)job*64+64); ++i) { if (so.open) continue; Vec3 p = CELLS.stand[i], n = CELLS.standN[i]; if (so.cover) { float dep = so.cover(p); if (dep > 0) { span[i] = CellSpan{ 3, 14, (uint8_t)std::min(255.f, dep*1000 + 40), 0 }; continue; } } int t = -1; const float in = .006f; float d = b.trace(p - n*in, n, .28f, &t); if (t < 0) continue; const bool arm = CELLS.part[i] == 1 || CELLS.part[i] == 2; if (p.y < 1.20f && arm != (onArm[t] != 0)) continue;      // a hand beside the hip does not wear the trousers
            { const Vec3& ts = o.v[o.i[t*3]].s; if (ts.y < .50f && p.y < .55f && ts.x*p.x < 0) continue; }      // nor one foot the other's shoe
            const float lo = std::max(0.f, d - in); int t2 = -1; float back = b.trace(p + n*(lo + .05f), n*-1.f, .05f, &t2); const float hi = t2 < 0 ? lo : std::max(lo, lo + .05f - back);
            float dep = 0; for (int j = 0; j < 3; ++j) dep += o.v[o.i[t*3+j]].sb/3; if (o.v[o.i[t*3]].laid) dep = .001f*span[i].depth; span[i] = CellSpan{ (uint8_t)std::min(254.f, lo*1000), (uint8_t)std::min(254.f, std::ceil(hi*1000)), (uint8_t)std::min(255.f, dep*1000), 0 }; } });
        // Cloth that spans both legs closes the fold between them, where a ray from the skin meets the other leg first.
        // Such a cell takes what its neighbours beside it have, deeper by as much as it lies further in.
        if (o.skirt > .05f) { const std::vector<CellSpan> had = span; auto fold = [&](size_t i) { const Vec3& p = CELLS.stand[i]; return CELLS.part[i] != 1 && CELLS.part[i] != 2 && p.y > .60f && p.y < .95f && std::fabs(p.x) < .075f; };
            for (size_t i = 0; i < span.size(); ++i) { if (!fold(i)) continue; const Vec3& p = CELLS.stand[i]; if (had[i].lo != 255 && had[i].lo < 45 && std::fabs(CELLS.standN[i].z) > .85f) continue;
                float sum = 0, lo = 0, hi = 0, dep = 0; bool below = false;
                for (size_t j = 0; j < had.size(); ++j) { const Vec3& q = CELLS.stand[j]; if (j == i || had[j].lo > 60 || CELLS.part[j] == 1 || CELLS.part[j] == 2 || q.z*p.z < 0 || std::fabs(CELLS.standN[j].z) < .75f || std::fabs(q.y - p.y) > .030f || std::fabs(q.x - p.x) > .10f) continue;
                    if (q.y < p.y + .004f) below = true; const float w = 1/(sq(q.x - p.x) + sq(q.y - p.y)*4 + 1e-4f), in_ = 1000*std::max(0.f, std::fabs(q.z) - std::fabs(p.z)); sum += w; lo += w*(had[j].lo + in_); hi += w*(had[j].hi + in_); dep += w*had[j].depth; }
                if (sum <= 0 || !below) continue; span[i] = CellSpan{ (uint8_t)std::min(254.f, lo/sum), (uint8_t)std::min(254.f, std::ceil(hi/sum)), (uint8_t)std::min(255.f, dep/sum), 0 }; } } }
    // the stand lowered into the bind pose; weights and heights are read before that
    struct Skin { BW w; uint16_t cell; int16_t h; }; std::vector<Skin> sk(o.v.size()); const std::vector<OV> stood = o.v;      // a turned edge moves with the cloth it is turned from
    forge::parallelFor((int)(o.v.size()+255)/256, [&](int job) { for (size_t i = job*256; i < std::min(o.v.size(), (size_t)job*256+256); ++i) { OV& q = o.v[i]; Skin& s = sk[i];
        const OV& bq = q.base >= 0 ? stood[q.base] : q; if (head) { s.w.b[0] = o.headBone; s.w.w[0] = 1; for (int k = 1; k < 4; ++k) { s.w.b[k] = 0; s.w.w[k] = 0; } s.cell = 0xffff; s.h = 0; q.wr = clampf(q.wr,0,1); continue; }
        s.w = weightAt(q.s, o.skirt, q.boot); s.cell = (uint16_t)(so.trunk ? trunkCell(q.held ? q.s : bq.p) : cellOf(q.held ? q.s : bq.p, carryOf(q.s).arm > .5f)); s.h = (int16_t)(q.held ? 60 : clampf(BODY.at(bq.p)*1e4f, -3000, 30000));      // a bag moves in one piece
        const Carry c = carryOf(q.s); q.p = lower(q.p, c, q.s.x); q.n = normalizeSafe(lower(q.n, c, q.s.x, true), q.n); q.t = normalizeSafe(lower(q.t, c, q.s.x, true), q.t); } });
    // With the arm down the cloth of the armpit lies in a fold, and the side of it that was turned over has to know.
    for (int go = 0; go < 4 && !head; ++go) {
        auto face = [&](size_t t) { const Vec3 a = o.v[o.i[t]].p; return cross(o.v[o.i[t+1]].p - a, o.v[o.i[t+2]].p - a); };
        std::vector<char> bad(o.v.size(), 0); size_t n = 0; for (size_t t = 0; t + 2 < o.i.size(); t += 3) if (dot(face(t), o.v[o.i[t]].n + o.v[o.i[t+1]].n + o.v[o.i[t+2]].n) < 0) { ++n; for (int j = 0; j < 3; ++j) bad[o.i[t+j]] = 1; }
        if (!n) break;
        if (go < 3) { std::vector<Vec3> g(o.v.size(), Vec3(0,0,0)); for (size_t t = 0; t + 2 < o.i.size(); t += 3) { const Vec3 f = face(t); for (int j = 0; j < 3; ++j) g[o.i[t+j]] = g[o.i[t+j]] + f; } for (size_t i = 0; i < o.v.size(); ++i) if (bad[i]) o.v[i].n = normalizeSafe(g[i], o.v[i].n); continue; }
        // along the fold itself a corner cannot face both ways: it is given twice
        for (size_t t = 0; t + 2 < o.i.size(); t += 3) { const Vec3 f = face(t); if (dot(f, o.v[o.i[t]].n + o.v[o.i[t+1]].n + o.v[o.i[t+2]].n) >= 0) continue; for (int j = 0; j < 3; ++j) { OV q = o.v[o.i[t+j]]; if (dot(q.n, f) > 0) continue; q.n = normalizeSafe(f, q.n); const Skin k = sk[o.i[t+j]]; o.i[t+j] = (uint32_t)o.v.size(); o.v.push_back(q); sk.push_back(k); } }
    }
    for (size_t i = 0; i < o.v.size(); ++i) o.v[i].anchor = Vec3((float)i, 0, 0);          // which Skin a survivor keeps
    std::vector<ClothVertex> V[3]; std::vector<uint16_t> I[3]; std::vector<OV> v = o.v; std::vector<uint32_t> ix = o.i;
    for (int l = 0; l < 3; ++l) {
        if (l == 2) { size_t k = 0; for (size_t t = 0; t + 2 < ix.size(); t += 3) if (!v[ix[t]].rigid) { for (int j = 0; j < 3; ++j) ix[k+j] = ix[t+j]; k += 3; } ix.resize(k); }
        float e = so.err[l]; for (int go = 0; go < 6; ++go) { thin(v, ix, e, so.edge[l]*(1 + .25f*go), l == 0 ? .62f : l == 1 ? .8f : 1.1f, go ? so.tris[l] : (size_t)0); if (ix.size()/3 <= so.tris[l]*11/10) break; e *= 1.5f; }
        if (v.size() > 65535) { report += " TOO MANY VERTICES"; return false; }
        for (const OV& q : v) { const Skin& s = sk[(size_t)q.anchor.x]; ClothVertex c; memset(&c, 0, sizeof c);
            c.pos[0] = (uint16_t)std::lround(clampf((q.p.x + 1)/2, 0, 1)*65535); c.pos[1] = (uint16_t)std::lround(clampf(q.p.y/2, 0, 1)*65535); c.pos[2] = (uint16_t)std::lround(clampf((q.p.z + 1)/2, 0, 1)*65535);
            octa(q.n, c.nrm); Vec3 t = normalizeSafe(q.t - q.n*dot(q.t, q.n), normalizeSafe(cross(q.n, Vec3(.3f,1,.2f)), Vec3(1,0,0))); c.tan[0] = (int8_t)std::lround(t.x*127); c.tan[1] = (int8_t)std::lround(t.y*127); c.tan[2] = (int8_t)std::lround(t.z*127); c.ao = u8(q.ao);
            c.uv[0] = (uint16_t)std::lround(clampf((q.u + 1)/8, 0, 1)*65535); c.uv[1] = (uint16_t)std::lround(clampf((q.v + 1)/8, 0, 1)*65535);
            int sum = 0; for (int k = 0; k < 4; ++k) { c.bone[k] = (uint8_t)s.w.b[k]; c.weight[k] = u8(s.w.w[k]); sum += c.weight[k]; } int big = 0; for (int k = 1; k < 4; ++k) if (c.weight[k] > c.weight[big]) big = k; c.weight[big] = (uint8_t)(c.weight[big] + 255 - sum);
            c.sa = u8(q.sa/.0625f); c.sb = u8(q.sb/.0625f); c.kind = (uint8_t)(q.slot | q.stitch << 3); c.wrinkle = u8(q.wr); c.cell = s.cell; c.height = s.h; V[l].push_back(c); }
        // Thinned far enough a sleeve can grow onto the side it hangs against: such a triangle would stretch across the first swing of the arm.
        auto tied = [&](uint32_t a, uint32_t b) { const ClothVertex &p = V[l][a], &q = V[l][b]; int alone = 0, far_ = 0, arm = 0; for (int x = 0; x < 4; ++x) { int w = p.weight[x]; for (int y = 0; y < 4; ++y) if (q.weight[y] && q.bone[y] == p.bone[x]) w -= q.weight[y]; alone += std::max(w, 0); if ((p.bone[x] >= 10 && p.bone[x] <= 12) || (p.bone[x] >= 15 && p.bone[x] <= 17)) far_ += p.weight[x]; if ((q.bone[x] >= 10 && q.bone[x] <= 12) || (q.bone[x] >= 15 && q.bone[x] <= 17)) far_ -= q.weight[x]; arm += (p.bone[x] >= 9 && p.bone[x] <= 12) || (p.bone[x] >= 14 && p.bone[x] <= 17) ? p.weight[x] : 0; arm -= (q.bone[x] >= 9 && q.bone[x] <= 12) || (q.bone[x] >= 14 && q.bone[x] <= 17) ? q.weight[x] : 0; } return alone <= 215 || std::abs(far_) < 40 || std::abs(arm) < 40; };      // from the forearm to its own upper arm is the elbow, not the side
        for (size_t t = 0; t + 2 < ix.size(); t += 3) if (tied(ix[t], ix[t+1]) && tied(ix[t+1], ix[t+2]) && tied(ix[t+2], ix[t])) for (int j = 0; j < 3; ++j) I[l].push_back((uint16_t)ix[t+j]);
    }
    ClothHeader h; memset(&h, 0, sizeof h); h.magic = kClothMagic; h.version = kClothVersion; h.flags = so.flags; h.cells = (uint32_t)span.size(); h.hat = (uint32_t)so.hat.size(); for (int l = 0; l < 3; ++l) { h.level[l].vertices = (uint32_t)V[l].size(); h.level[l].indices = (uint32_t)I[l].size(); }
    FILE* f = nullptr; if (fopen_s(&f, path.c_str(), "wb") || !f) { report += " CANNOT WRITE " + path; return false; } fwrite(&h, sizeof h, 1, f); const uint16_t pad = 0;
    for (int l = 0; l < 3; ++l) { fwrite(V[l].data(), sizeof(ClothVertex), V[l].size(), f); fwrite(I[l].data(), 2, I[l].size(), f); if (I[l].size() & 1) fwrite(&pad, 2, 1, f); }
    fwrite(span.data(), sizeof(CellSpan), span.size(), f); fwrite(so.hat.data(), 4, so.hat.size(), f); const long bytes = ftell(f); fclose(f);
    int cov = 0; for (auto& c : span) cov += c.lo != 255; char b[160]; std::snprintf(b, sizeof b, "tris %zu/%zu/%zu, %.0f KB, covers %d cells", I[0].size()/3, I[1].size()/3, I[2].size()/3, bytes/1024.f, cov); report += b; return true;
}

inline bool saveCells(const std::string& path) {
    using namespace pm; FILE* f = nullptr; if (fopen_s(&f, path.c_str(), "wb") || !f) return false; uint32_t h[3] = { kCellMagic, kClothVersion, (uint32_t)CELLS.bind.size() }; fwrite(h, 4, 3, f);
    for (size_t i = 0; i < CELLS.bind.size(); ++i) { BodyCell c; c.pos[0] = CELLS.bind[i].x; c.pos[1] = CELLS.bind[i].y; c.pos[2] = CELLS.bind[i].z; c.nrm[0] = CELLS.nrm[i].x; c.nrm[1] = CELLS.nrm[i].y; c.nrm[2] = CELLS.nrm[i].z; c.part = CELLS.part[i]; fwrite(&c, sizeof c, 1, f); } fclose(f); return true;
}

} // namespace wear
