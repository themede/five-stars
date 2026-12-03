// charts.cpp - see charts.h.
#include "charts.h"
#include <unordered_map>

static int axisOf(const Vec3& n) {
    float ax = std::fabs(n.x), ay = std::fabs(n.y), az = std::fabs(n.z);
    if (ax >= ay && ax >= az) return n.x >= 0 ? 0 : 1;
    if (ay >= az) return n.y >= 0 ? 2 : 3;
    return n.z >= 0 ? 4 : 5;
}
// chart coordinates in metres for an axis; (a,b) right-handed as seen from outside
static void flatOf(int axis, const Vec3& p, float& a, float& b) {
    switch (axis) {
        case 0: a = -p.z; b = p.y; break;   // looking along -x at the +x face
        case 1: a =  p.z; b = p.y; break;
        case 2: a =  p.x; b = -p.z; break;
        case 3: a =  p.x; b = p.z; break;
        case 4: a =  p.x; b = p.y; break;
        default: a = -p.x; b = p.y; break;
    }
}

int addTriMesh(const TriMesh& m, const ChartOptions& o) {
    size_t nt = m.tris(); if (!nt) return 0;
    // weld by position so charts connect across split normals
    std::vector<uint32_t> wid(m.v.size());
    { std::unordered_map<uint64_t,uint32_t> cell; const float k = 1/1e-5f;
      for (size_t q = 0; q < m.v.size(); ++q) { const Vec3& p = m.v[q].p; int x = (int)std::floor(p.x*k), y = (int)std::floor(p.y*k), z = (int)std::floor(p.z*k);
          uint64_t h = ((uint64_t)(uint32_t)x*73856093ull) ^ ((uint64_t)(uint32_t)y*19349663ull << 20) ^ ((uint64_t)(uint32_t)z*83492791ull << 40);
          auto it = cell.find(h); if (it == cell.end()) { cell[h] = (uint32_t)q; wid[q] = (uint32_t)q; } else wid[q] = it->second; } }
    std::vector<int> axis(nt); std::vector<Vec3> tn(nt); std::vector<float> ta(nt); double total = 0;
    for (size_t t = 0; t < nt; ++t) { const Vec3 &a = m.v[m.i[t*3]].p, &b = m.v[m.i[t*3+1]].p, &c = m.v[m.i[t*3+2]].p; Vec3 g = cross(b-a, c-a);
        axis[t] = axisOf(g); tn[t] = normalizeSafe(g, Vec3(0,1,0)); ta[t] = .5f*length(g); total += ta[t]; }
    // union-find over triangles sharing a welded edge and an axis
    std::vector<uint32_t> par(nt); for (size_t t = 0; t < nt; ++t) par[t] = (uint32_t)t;
    auto fd = [&](uint32_t x) { while (par[x] != x) { par[x] = par[par[x]]; x = par[x]; } return x; };
    { std::unordered_map<uint64_t,uint32_t> first;
      for (size_t t = 0; t < nt; ++t) for (int e = 0; e < 3; ++e) {
          uint32_t a = wid[m.i[t*3+e]], b = wid[m.i[t*3+(e+1)%3]]; if (a > b) std::swap(a,b); uint64_t key = ((uint64_t)a<<32)|b;
          auto it = first.find(key); if (it == first.end()) { first[key] = (uint32_t)t; continue; }
          if (axis[it->second] == axis[t]) par[fd((uint32_t)t)] = fd(it->second);
      } }
    // Slivers: where three axis regions meet on a curved surface the regions
    // fray into small charts. A chart under the threshold joins the neighbour
    // it shares most edges with, if none of its triangles turns more than ~75
    // degrees from that neighbour's axis (a real small face, like the end of a
    // bar, stays its own chart).
    {   static const Vec3 AX[6] = {Vec3(1,0,0),Vec3(-1,0,0),Vec3(0,1,0),Vec3(0,-1,0),Vec3(0,0,1),Vec3(0,0,-1)};
        const double thr = std::max((double)o.minChartArea, total*.004);
        std::unordered_map<uint64_t,std::pair<uint32_t,uint32_t>> edgeTris;          // welded edge -> two triangles
        for (size_t t = 0; t < nt; ++t) for (int e = 0; e < 3; ++e) { uint32_t a = wid[m.i[t*3+e]], b = wid[m.i[t*3+(e+1)%3]]; if (a > b) std::swap(a,b); uint64_t key = ((uint64_t)a<<32)|b;
            auto it = edgeTris.find(key); if (it == edgeTris.end()) edgeTris[key] = {(uint32_t)t, UINT32_MAX}; else it->second.second = (uint32_t)t; }
        for (int pass = 0; pass < 8; ++pass) {
            std::unordered_map<uint32_t,double> area; for (size_t t = 0; t < nt; ++t) area[fd((uint32_t)t)] += ta[t];
            std::vector<std::pair<double,uint32_t>> small; for (auto& c : area) if (c.second < thr) small.push_back({c.second, c.first});
            if (small.empty()) break; std::sort(small.begin(), small.end()); bool merged = false;
            for (auto& sc : small) { uint32_t r = fd(sc.second); if (r != sc.second) continue;
                std::unordered_map<uint32_t,int> nb; for (auto& e : edgeTris) { if (e.second.second == UINT32_MAX) continue; uint32_t ra = fd(e.second.first), rb = fd(e.second.second);
                    if (ra == r && rb != r) nb[rb]++; else if (rb == r && ra != r) nb[ra]++; }
                std::vector<std::pair<int,uint32_t>> cand; for (auto& q : nb) cand.push_back({-q.second, q.first}); std::sort(cand.begin(), cand.end());
                for (auto& c : cand) { const Vec3& d = AX[axis[c.second]]; bool ok = true; for (size_t t = 0; t < nt && ok; ++t) if (fd((uint32_t)t) == r && dot(tn[t], d) < .26f) ok = false;
                    if (ok) { par[r] = c.second; merged = true; break; } } }
            if (!merged) break;
        } }
    // curvature edge factor per welded vertex: largest convex bend over its edges
    std::vector<float> kmax(m.v.size(), 0);
    for (size_t t = 0; t < nt; ++t) for (int e = 0; e < 3; ++e) {
        const FV &A = m.v[m.i[t*3+e]], &B = m.v[m.i[t*3+(e+1)%3]]; Vec3 d = B.p - A.p; float l2 = lengthSq(d); if (l2 < 1e-14f) continue;
        float k = dot(B.n - A.n, d)/l2; uint32_t a = wid[m.i[t*3+e]], b = wid[m.i[t*3+(e+1)%3]]; kmax[a] = std::max(kmax[a], k); kmax[b] = std::max(kmax[b], k);
    }
    std::unordered_map<uint32_t,std::vector<uint32_t>> charts; std::vector<uint32_t> order;
    for (size_t t = 0; t < nt; ++t) { uint32_t r = fd((uint32_t)t); auto& c = charts[r]; if (c.empty()) order.push_back(r); c.push_back((uint32_t)t); }
    // Sparse charts: a frame round a door opening, a ring, an L shape fill a
    // small part of their rectangle, and the packer pays for the rectangle.
    // Such a chart is cut in two across its longer side, each half split into
    // its connected parts, again until every chart covers 45% of its rectangle
    // (or is under 14 x 14 cm, or ten cuts deep).
    std::vector<std::pair<int, std::vector<uint32_t>>> split;          // axis, triangles
    {   auto components = [&](const std::vector<uint32_t>& tris) {
            std::unordered_map<uint32_t,uint32_t> loc; for (uint32_t t : tris) loc[t] = (uint32_t)loc.size();
            std::vector<uint32_t> p(tris.size()); for (size_t k = 0; k < p.size(); ++k) p[k] = (uint32_t)k;
            auto f = [&](uint32_t x) { while (p[x] != x) { p[x] = p[p[x]]; x = p[x]; } return x; };
            std::unordered_map<uint64_t,uint32_t> first;
            for (uint32_t t : tris) for (int e = 0; e < 3; ++e) { uint32_t a = wid[m.i[t*3+e]], b = wid[m.i[t*3+(e+1)%3]]; if (a > b) std::swap(a,b); uint64_t key = ((uint64_t)a<<32)|b;
                auto it = first.find(key); if (it == first.end()) first[key] = loc[t]; else p[f(loc[t])] = f(it->second); }
            std::unordered_map<uint32_t,size_t> slot; std::vector<std::vector<uint32_t>> out;
            for (uint32_t t : tris) { uint32_t r = f(loc[t]); auto it = slot.find(r); if (it == slot.end()) { slot[r] = out.size(); out.push_back({}); out.back().push_back(t); } else out[it->second].push_back(t); }
            return out; };
        std::function<void(int, std::vector<uint32_t>&, int)> cut = [&](int ax, std::vector<uint32_t>& tris, int depth) {
            float a0 = 1e9f, b0 = 1e9f, a1 = -1e9f, b1 = -1e9f; double area = 0;
            for (uint32_t t : tris) { area += ta[t]; for (int e = 0; e < 3; ++e) { float a, b; flatOf(ax, m.v[m.i[t*3+e]].p, a, b); a0 = std::min(a0,a); a1 = std::max(a1,a); b0 = std::min(b0,b); b1 = std::max(b1,b); } }
            double box = (double)(a1-a0)*(b1-b0);
            if (depth >= 10 || box < .02 || area >= .45*box) { split.push_back({ax, std::move(tris)}); return; }
            bool alongA = (a1-a0) >= (b1-b0); float mid = alongA ? (a0+a1)*.5f : (b0+b1)*.5f;
            std::vector<uint32_t> lo, hi;
            for (uint32_t t : tris) { float s = 0; for (int e = 0; e < 3; ++e) { float a, b; flatOf(ax, m.v[m.i[t*3+e]].p, a, b); s += alongA ? a : b; } (s/3 < mid ? lo : hi).push_back(t); }
            if (lo.empty() || hi.empty()) { split.push_back({ax, std::move(tris)}); return; }
            for (std::vector<uint32_t>* h : {&lo, &hi}) for (std::vector<uint32_t>& c : components(*h)) cut(ax, c, depth + 1);
        };
        for (uint32_t r : order) cut(axis[r], charts[r], 0);
    }
    int added = 0;
    for (auto& sp : split) {
        const std::vector<uint32_t>& tris = sp.second; int ax = sp.first;
        TriMesh cm; std::unordered_map<uint32_t,uint32_t> remap; std::vector<float> ed;
        for (uint32_t t : tris) for (int e = 0; e < 3; ++e) { uint32_t q = m.i[t*3+e]; auto it = remap.find(q);
            if (it == remap.end()) { remap[q] = (uint32_t)cm.v.size(); cm.v.push_back(m.v[q]); ed.push_back(saturate(kmax[wid[q]]*o.edgeRadius)); cm.i.push_back((uint32_t)cm.v.size()-1); } else cm.i.push_back(it->second); }
        float a0 = 1e9f, b0 = 1e9f, a1 = -1e9f, b1 = -1e9f;
        for (const FV& q : cm.v) { float a, b; flatOf(ax, q.p, a, b); a0 = std::min(a0,a); a1 = std::max(a1,a); b0 = std::min(b0,b); b1 = std::max(b1,b); }
        if (LOD > 0 && o.lodErr[LOD] > 0 && cm.tris() > 4) {
            // simplify inside the chart; the border stays where level 0 had it
            for (size_t q = 0; q < cm.v.size(); ++q) cm.v[q].ao = ed[q];        // carry the edge factor through
            DecOpt d; d.err = o.lodErr[LOD]; d.border = 1e6f; d.maxEdge = 1; d.spread = .9f; decimate(nullptr, cm, d);
            ed.resize(cm.v.size()); for (size_t q = 0; q < cm.v.size(); ++q) { ed[q] = cm.v[q].ao; cm.v[q].ao = 1; }
        }
        Piece P; P.W = std::max(1e-3f, a1-a0); P.H = std::max(1e-3f, b1-b0);
        for (size_t q = 0; q < cm.v.size(); ++q) { Vtx v; v.p = cm.v[q].p; v.n = normalizeSafe(cm.v[q].n, Vec3(0,1,0)); float a, b; flatOf(ax, v.p, a, b);
            v.a = a-a0; v.b = b-b0; v.u = v.a/P.W; v.v = v.b/P.H; v.edge = ed[q]; P.v.push_back(v); }
        P.ix = cm.i; finalizePiece(P); ++added;
    }
    return added;
}

int addField(const Field& f, Vec3 lo, Vec3 hi, float h, float err, const ChartOptions& o) {
    TriMesh m; surfaceNets(f, lo, hi, h, m);
    if (err > 0) { DecOpt d; d.err = err; d.maxEdge = .05f; decimate(&f, m, d); }
    return addTriMesh(m, o);
}
