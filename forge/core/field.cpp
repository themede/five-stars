// field.cpp - see field.h. Algorithms as in tools/city_cars/geo.h (wip branch).
#include "field.h"
#include <unordered_map>
#include <queue>

using forge::parallelFor;

void TriMesh::compact() {
    std::vector<uint32_t> r(v.size(), ~0u); std::vector<FV> nv;
    for (uint32_t& k : i) { if (r[k] == ~0u) { r[k] = (uint32_t)nv.size(); nv.push_back(v[k]); } k = r[k]; }
    v.swap(nv);
}
Vec3 gradOf(const Field& f, const Vec3& p, float e) {
    return Vec3(f(p+Vec3(e,0,0))-f(p-Vec3(e,0,0)), f(p+Vec3(0,e,0))-f(p-Vec3(0,e,0)), f(p+Vec3(0,0,e))-f(p-Vec3(0,0,e))) * (.5f/e);
}
Vec3 project(const Field& f, Vec3 p, int it) {
    for (int k = 0; k < it; ++k) { float d = f(p); if (std::fabs(d) < 1e-5f) break; Vec3 g = gradOf(f,p); float l = lengthSq(g); if (l < 1e-6f) break; p = p - g*(clampf(d/l, -.03f, .03f)); }
    return p;
}
static void parChunks(size_t n, size_t chunk, const std::function<void(size_t)>& f) {
    parallelFor((int)((n + chunk - 1)/chunk), [&](int k) { for (size_t q = (size_t)k*chunk; q < std::min(n, (size_t)(k+1)*chunk); ++q) f(q); });
}

// ------------------------------------------------------------ surface nets ---
// A cell gets one vertex for every group of inside corners joined by the cell's
// edges, so two thin parts passing through one cell do not share a vertex.
// Corner k of a cell is (k&1, k>>1&1, k>>2); CellGroups.of[mask][k] is the group
// of inside corner k, counted from 0 in the order of the lowest corner.
namespace {
struct CellGroups {
    uint8_t of[256][8] = {}, count[256] = {};
    CellGroups() { for (int m = 0; m < 256; ++m) { int seen = 0;
        for (int k = 0; k < 8; ++k) { if (!(m>>k&1) || (seen>>k&1)) continue;
            int g = 1<<k; for (int was = 0; was != g;) { was = g; for (int c = 0; c < 8; ++c) if (g>>c&1) g |= m & (1<<(c^1) | 1<<(c^2) | 1<<(c^4)); }
            for (int c = 0; c < 8; ++c) if (g>>c&1) of[m][c] = count[m];
            seen |= g; ++count[m]; } } }
};
}
void surfaceNets(const Field& f, Vec3 lo, Vec3 hi, float h, TriMesh& out) {
    int nxh = (int)std::ceil(std::max(std::fabs(lo.x), std::fabs(hi.x))/h)+1; int nx = 2*nxh+1, ny = (int)std::ceil((hi.y-lo.y)/h)+2, nz = (int)std::ceil((hi.z-lo.z)/h)+2;
    float ox = -nxh*h;
    std::vector<float> g((size_t)nx*ny*nz);
    auto at = [&](int x, int y, int z) -> float& { return g[((size_t)z*ny+y)*nx+x]; };
    // coarse first: far from the surface nothing needs the full evaluation
    const int B = 4; int bz = (nz+B-1)/B;
    parallelFor(bz, [&](int kz) {
        for (int ky = 0; ky*B < ny; ++ky) for (int kx = 0; kx*B < nx; ++kx) {
            int x0 = kx*B, y0 = ky*B, z0 = kz*B; Vec3 c(ox+(x0+B*.5f)*h, lo.y+(y0+B*.5f)*h, lo.z+(z0+B*.5f)*h);
            float d = f(c); bool far = std::fabs(d) > h*B*2.2f;
            for (int z = z0; z < std::min(nz,z0+B); ++z) for (int y = y0; y < std::min(ny,y0+B); ++y) for (int x = x0; x < std::min(nx,x0+B); ++x)
                at(x,y,z) = far ? d : f(Vec3(ox+x*h, lo.y+y*h, lo.z+z*h));
        } });
    static const CellGroups groups;
    std::vector<int> id((size_t)nx*ny*nz, -1); std::vector<uint8_t> mask(id.size(), 0); std::vector<Vec3> pts;   // id: the cell's first vertex
    for (int z = 0; z+1 < nz; ++z) for (int y = 0; y+1 < ny; ++y) for (int x = 0; x+1 < nx; ++x) {
        int m = 0; float c[8]; for (int k = 0; k < 8; ++k) { c[k] = at(x+(k&1), y+((k>>1)&1), z+(k>>2)); if (c[k] < 0) m |= 1<<k; }
        if (m == 0 || m == 255) continue;
        static const int E[12][2] = {{0,1},{2,3},{4,5},{6,7},{0,2},{1,3},{4,6},{5,7},{0,4},{1,5},{2,6},{3,7}};
        const size_t cell = ((size_t)z*ny+y)*nx+x; id[cell] = (int)pts.size(); mask[cell] = (uint8_t)m;
        for (int gr = 0; gr < groups.count[m]; ++gr) {
        Vec3 s(0,0,0); int n = 0;
        for (auto& e : E) { bool a = c[e[0]] < 0, b = c[e[1]] < 0; if (a == b || groups.of[m][e[a ? 0 : 1]] != gr) continue; float t = c[e[0]]/(c[e[0]]-c[e[1]]);
            Vec3 pa((float)(e[0]&1),(float)((e[0]>>1)&1),(float)(e[0]>>2)), pb((float)(e[1]&1),(float)((e[1]>>1)&1),(float)(e[1]>>2)); s = s + pa + (pb-pa)*t; ++n; }
        s = s*(1.f/n); pts.push_back(Vec3(ox+(x+s.x)*h, lo.y+(y+s.y)*h, lo.z+(z+s.z)*h)); }
    }
    uint32_t base = (uint32_t)out.v.size(); out.v.resize(base+pts.size());
    parChunks(pts.size(), 1024, [&](size_t q) { Vec3 p = project(f, pts[q]); out.v[base+q].p = p; out.v[base+q].n = normalOf(f,p); });
    auto quad = [&](int a, int b, int c, int d, bool fl) { if (a < 0||b < 0||c < 0||d < 0) return; if (fl) std::swap(b,d);
        // shorter diagonal
        float d1 = lengthSq(out.v[base+a].p-out.v[base+c].p), d2 = lengthSq(out.v[base+b].p-out.v[base+d].p);
        if (d1 <= d2) for (int k : {a,b,c,a,c,d}) out.i.push_back(base+k); else for (int k : {a,b,d,b,c,d}) out.i.push_back(base+k); };
    // an edge along x needs cells on both sides in y and z only: starting at 1 in x too would leave a hole where the surface comes within h of the low side
    for (int z = 0; z+1 < nz; ++z) for (int y = 0; y+1 < ny; ++y) for (int x = 0; x+1 < nx; ++x) {
        float c = at(x,y,z); bool in = c < 0; int px, py, pz;      // p: the inside end of the grid edge
        auto I = [&](int cx, int cy, int cz) { const size_t q = ((size_t)cz*ny+cy)*nx+cx; return id[q] < 0 ? -1 : id[q] + groups.of[mask[q]][(px-cx) | (py-cy)<<1 | (pz-cz)<<2]; };
        auto end = [&](int dx, int dy, int dz) { px = in ? x : x+dx; py = in ? y : y+dy; pz = in ? z : z+dz; };
        if (y && z && in != (at(x+1,y,z) < 0)) { end(1,0,0); quad(I(x,y-1,z-1),I(x,y,z-1),I(x,y,z),I(x,y-1,z), !in); }
        if (x && z && in != (at(x,y+1,z) < 0)) { end(0,1,0); quad(I(x-1,y,z-1),I(x-1,y,z),I(x,y,z),I(x,y,z-1), !in); }
        if (x && y && in != (at(x,y,z+1) < 0)) { end(0,0,1); quad(I(x-1,y-1,z),I(x,y-1,z),I(x,y,z),I(x-1,y,z), !in); }
    }
    out.orient();
}

// ----------------------------------------------------------------- refine ---
void refine(const Field& f, TriMesh& m, float ang, float minLen, int passes) {
    float cs = std::cos(ang);
    for (int it = 0; it < passes; ++it) {
        std::unordered_map<uint64_t,uint32_t> mid; std::vector<std::pair<uint32_t,uint32_t>> todo;
        auto key = [](uint32_t a, uint32_t b) { if (a > b) std::swap(a,b); return ((uint64_t)a<<32)|b; };
        for (size_t k = 0; k+2 < m.i.size(); k += 3) for (int e = 0; e < 3; ++e) { uint32_t a = m.i[k+e], b = m.i[k+(e+1)%3];
            if (dot(m.v[a].n,m.v[b].n) > cs || length(m.v[a].p-m.v[b].p) < minLen) continue; uint64_t q = key(a,b); if (mid.count(q)) continue; mid[q] = (uint32_t)(m.v.size()+todo.size()); todo.push_back({a,b}); }
        if (todo.empty()) break;
        size_t b0 = m.v.size(); m.v.resize(b0+todo.size());
        parChunks(todo.size(), 256, [&](size_t q) { FV w = m.v[todo[q].first]; w.p = project(f,(m.v[todo[q].first].p+m.v[todo[q].second].p)*.5f); w.n = normalOf(f,w.p); m.v[b0+q] = w; });
        std::vector<uint32_t> ni; ni.reserve(m.i.size()*2);
        for (size_t k = 0; k+2 < m.i.size(); k += 3) {
            uint32_t t[3] = { m.i[k],m.i[k+1],m.i[k+2] }, h[3]; int n = 0;
            for (int e = 0; e < 3; ++e) { auto itf = mid.find(key(t[e],t[(e+1)%3])); h[e] = itf == mid.end() ? ~0u : itf->second; if (h[e] != ~0u) ++n; }
            if (n == 0) { ni.insert(ni.end(),{t[0],t[1],t[2]}); continue; }
            if (n == 3) { ni.insert(ni.end(),{t[0],h[0],h[2], h[0],t[1],h[1], h[2],h[1],t[2], h[0],h[1],h[2]}); continue; }
            int s = 0; if (n == 1) { while (h[s] == ~0u) ++s; uint32_t a=t[s],b=t[(s+1)%3],c=t[(s+2)%3]; ni.insert(ni.end(),{a,h[s],c, h[s],b,c}); continue; }
            while (h[s] != ~0u) ++s; uint32_t a=t[s],b=t[(s+1)%3],c=t[(s+2)%3],hb=h[(s+1)%3],hc=h[(s+2)%3]; ni.insert(ni.end(),{a,b,hb, a,hb,hc, hc,hb,c});
        }
        m.i.swap(ni);
    }
}

// ------------------------------------------------------------------- clip ---
TriMesh clip(const Field& f, const TriMesh& m, const Field& s, bool snap) {
    TriMesh o; o.v = m.v; std::vector<float> d(m.v.size());
    parChunks(d.size(), 1024, [&](size_t q) { d[q] = s(m.v[q].p); });
    if (snap) {     // pull the nearest vertices onto the line instead of leaving slivers
        std::vector<float> el(m.v.size(), 1e9f); for (size_t k = 0; k+2 < m.i.size(); k += 3) for (int e = 0; e < 3; ++e) { uint32_t a = m.i[k+e], b = m.i[k+(e+1)%3]; if ((d[a] < 0) == (d[b] < 0)) continue; float l = length(m.v[a].p-m.v[b].p); el[a] = std::min(el[a],l); el[b] = std::min(el[b],l); }
        parChunks(d.size(), 1024, [&](size_t q) {
            if (el[q] > 1e8f || std::fabs(d[q]) > el[q]*.28f) return; Vec3 p = o.v[q].p; bool ok = false;
            for (int it = 0; it < 3; ++it) { float e = 4e-4f, v0 = s(p); if (std::fabs(v0) < 2e-5f) { ok = true; break; } Vec3 g = gradOf(s,p,e); Vec3 n = o.v[q].n; g = g-n*dot(g,n); float l = lengthSq(g); if (l < 1e-4f) break; p = project(f, p-g*(clampf(v0/l,-.01f,.01f)), 3); }
            if (ok || std::fabs(s(p)) < 8e-5f) { if (length(p-o.v[q].p) < el[q]*.5f) { o.v[q].p = p; o.v[q].n = normalOf(f,p); d[q] = 0; } } });
    }
    std::unordered_map<uint64_t,uint32_t> cut;
    auto cutv = [&](uint32_t a, uint32_t b) -> uint32_t {
        uint64_t q = a < b ? ((uint64_t)a<<32)|b : ((uint64_t)b<<32)|a; auto it = cut.find(q); if (it != cut.end()) return it->second;
        float ta = 0, tb = 1, da = d[a], db = d[b]; Vec3 pa = o.v[a].p, pb = o.v[b].p, p = pa; float t = da/(da-db);
        for (int k = 0; k < 7; ++k) { p = project(f, pa+(pb-pa)*t, 3); float v = s(p); if (std::fabs(v) < 2e-5f) break; if ((v < 0) == (da < 0)) ta = t; else tb = t; t = (ta+tb)*.5f; }
        FV w = o.v[a]; w.p = p; w.n = normalOf(f,p); uint32_t id = (uint32_t)o.v.size(); o.v.push_back(w); d.push_back(0); cut[q] = id; return id;
    };
    for (size_t k = 0; k+2 < m.i.size(); k += 3) {
        uint32_t t[3] = { m.i[k],m.i[k+1],m.i[k+2] }; int in = 0; for (uint32_t q : t) if (d[q] <= 0) ++in; bool strictly = d[t[0]] < 0 || d[t[1]] < 0 || d[t[2]] < 0;
        if (in == 3) { if (strictly || s((o.v[t[0]].p+o.v[t[1]].p+o.v[t[2]].p)*(1/3.f)) < 0) o.i.insert(o.i.end(),{t[0],t[1],t[2]}); continue; }
        if (!strictly) continue;
        std::vector<uint32_t> poly; for (int e = 0; e < 3; ++e) { uint32_t a = t[e], b = t[(e+1)%3]; if (d[a] <= 0) poly.push_back(a); if ((d[a] < 0 && d[b] > 0) || (d[a] > 0 && d[b] < 0)) poly.push_back(cutv(a,b)); }
        if (poly.size() < 3) continue;
        if (poly.size() == 4) { float d1 = lengthSq(o.v[poly[0]].p-o.v[poly[2]].p), d2 = lengthSq(o.v[poly[1]].p-o.v[poly[3]].p); if (d2 < d1) std::rotate(poly.begin(),poly.begin()+1,poly.end()); }
        for (size_t q = 1; q+1 < poly.size(); ++q) o.i.insert(o.i.end(),{poly[0],poly[q],poly[q+1]});
    }
    o.compact(); return o;
}
void dropIslands(TriMesh& m, double minArea) {
    std::vector<uint32_t> p(m.v.size()); for (size_t k = 0; k < p.size(); ++k) p[k] = (uint32_t)k;
    auto fd = [&](uint32_t a) { while (p[a] != a) { p[a] = p[p[a]]; a = p[a]; } return a; };
    for (size_t k = 0; k+2 < m.i.size(); k += 3) { uint32_t a = fd(m.i[k]); p[fd(m.i[k+1])] = a; p[fd(m.i[k+2])] = fd(m.i[k]); }
    std::unordered_map<uint32_t,double> ar; for (size_t k = 0; k+2 < m.i.size(); k += 3) ar[fd(m.i[k])] += .5*length(cross(m.v[m.i[k+1]].p-m.v[m.i[k]].p, m.v[m.i[k+2]].p-m.v[m.i[k]].p));
    std::vector<uint32_t> ni; for (size_t k = 0; k+2 < m.i.size(); k += 3) if (ar[fd(m.i[k])] >= minArea) ni.insert(ni.end(),{m.i[k],m.i[k+1],m.i[k+2]});
    m.i.swap(ni); m.compact();
}

// ------------------------------------------------------------- decimation ---
namespace {
struct Quad { double a[10] = {}; void add(const Quad& o) { for (int k = 0; k < 10; ++k) a[k] += o.a[k]; }
    void plane(double x, double y, double z, double w, double s) { double q[4] = {x,y,z,w}; int k = 0; for (int i = 0; i < 4; ++i) for (int j = i; j < 4; ++j) a[k++] += q[i]*q[j]*s; }
    double eval(const Vec3& p) const { double x=p.x,y=p.y,z=p.z; return a[0]*x*x+2*a[1]*x*y+2*a[2]*x*z+2*a[3]*x+a[4]*y*y+2*a[5]*y*z+2*a[6]*y+a[7]*z*z+2*a[8]*z+a[9]; }
    bool best(Vec3& p) const { double m[3][4] = {{a[0],a[1],a[2],-a[3]},{a[1],a[4],a[5],-a[6]},{a[2],a[5],a[7],-a[8]}};
        double det = m[0][0]*(m[1][1]*m[2][2]-m[1][2]*m[2][1])-m[0][1]*(m[1][0]*m[2][2]-m[1][2]*m[2][0])+m[0][2]*(m[1][0]*m[2][1]-m[1][1]*m[2][0]);
        double s = a[0]+a[4]+a[7]; if (std::fabs(det) < 1e-5*s*s*s) return false; double r[3];
        for (int c = 0; c < 3; ++c) { double t[3][3]; for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) t[i][j] = j == c ? m[i][3] : m[i][j]; r[c] = (t[0][0]*(t[1][1]*t[2][2]-t[1][2]*t[2][1])-t[0][1]*(t[1][0]*t[2][2]-t[1][2]*t[2][0])+t[0][2]*(t[1][0]*t[2][1]-t[1][1]*t[2][0]))/det; }
        p = Vec3((float)r[0],(float)r[1],(float)r[2]); return true; } };
}
void decimate(const Field* f, TriMesh& m, const DecOpt& o) {
    size_t nv = m.v.size(); if (m.i.size() < 12) return; std::vector<Quad> Q(nv); std::vector<std::vector<uint32_t>> vt(nv); std::vector<uint8_t> dead(m.i.size()/3,0), bord(nv,0); std::vector<uint32_t> ver(nv,0);
    auto key = [](uint32_t a, uint32_t b) { if (a > b) std::swap(a,b); return ((uint64_t)a<<32)|b; };
    std::unordered_map<uint64_t,int> ec; ec.reserve(m.i.size()*2);
    for (size_t t = 0; t < m.i.size()/3; ++t) { for (int e = 0; e < 3; ++e) { vt[m.i[t*3+e]].push_back((uint32_t)t); ec[key(m.i[t*3+e],m.i[t*3+(e+1)%3])]++; } }
    for (size_t t = 0; t < m.i.size()/3; ++t) {
        uint32_t k[3] = { m.i[t*3],m.i[t*3+1],m.i[t*3+2] }; Vec3 g = cross(m.v[k[1]].p-m.v[k[0]].p, m.v[k[2]].p-m.v[k[0]].p); float l = length(g); if (l < 1e-12f) continue; Vec3 n = g*(1/l); double d = -dot(n,m.v[k[0]].p);
        for (uint32_t q : k) Q[q].plane(n.x,n.y,n.z,d,l*.5);
        for (int e = 0; e < 3; ++e) { uint32_t a = k[e], b = k[(e+1)%3]; if (ec[key(a,b)] != 1) continue; bord[a] = bord[b] = 1; Vec3 ed = m.v[b].p-m.v[a].p; float el = length(ed); if (el < 1e-9f) continue; Vec3 bn = normalizeSafe(cross(ed,n),n); double bd = -dot(bn,m.v[a].p); Q[a].plane(bn.x,bn.y,bn.z,bd,(double)el*el*o.border); Q[b].plane(bn.x,bn.y,bn.z,bd,(double)el*el*o.border); }
    }
    struct E { double c; uint32_t a, b, va, vb; bool operator<(const E& x) const { return c > x.c; } }; std::priority_queue<E> pq;
    auto target = [&](uint32_t a, uint32_t b, Vec3& p) -> double {
        Quad q = Q[a]; q.add(Q[b]); Vec3 pa = m.v[a].p, pb = m.v[b].p;
        if (bord[a] && !bord[b]) p = pa; else if (bord[b] && !bord[a]) p = pb;
        else { if (!q.best(p) || length(p-(pa+pb)*.5f) > length(pb-pa)*1.2f) { Vec3 c = (pa+pb)*.5f; double e0 = q.eval(pa), e1 = q.eval(pb), e2 = q.eval(c); p = e0 < e1 ? (e0 < e2 ? pa : c) : (e1 < e2 ? pb : c); } }
        return std::max(0.0,q.eval(p)); };
    auto push = [&](uint32_t a, uint32_t b) { Vec3 p; double c = target(a,b,p); float l = length(m.v[a].p-m.v[b].p); if (bord[a] && bord[b] && ec.count(key(a,b)) && ec[key(a,b)] != 1) c += 1e3; pq.push({ c + 1e-9*l*l, a, b, ver[a], ver[b] }); };
    for (auto& e : ec) push((uint32_t)(e.first>>32),(uint32_t)e.first);
    float cs = std::cos(o.spread); double lim = (double)o.err*o.err;
    while (!pq.empty()) {
        E e = pq.top(); pq.pop(); if (e.va != ver[e.a] || e.vb != ver[e.b] || e.a == e.b) continue; if (e.c > 900) break;
        uint32_t a = e.a, b = e.b; if (bord[b] && !bord[a]) std::swap(a,b);
        Vec3 p; target(a,b,p);
        if (f && (!bord[a] || bord[b])) p = project(*f,p,3);
        Vec3 n = f ? normalOf(*f,p) : normalizeSafe(m.v[a].n+m.v[b].n,m.v[a].n);
        // area weighted quadric -> distance: divide by the area behind it
        double ar = 0; for (uint32_t t : vt[a]) if (!dead[t]) { uint32_t* k = &m.i[t*3]; ar += .5*length(cross(m.v[k[1]].p-m.v[k[0]].p,m.v[k[2]].p-m.v[k[0]].p)); } for (uint32_t t : vt[b]) if (!dead[t]) { uint32_t* k = &m.i[t*3]; ar += .5*length(cross(m.v[k[1]].p-m.v[k[0]].p,m.v[k[2]].p-m.v[k[0]].p)); }
        double er = e.c/std::max(1e-9,ar*.5); if (er > lim) continue;
        // link condition: the two may share exactly the triangles of their edge
        int shared = 0; for (uint32_t t : vt[b]) if (!dead[t]) { uint32_t* k = &m.i[t*3]; if (k[0]==a||k[1]==a||k[2]==a) ++shared; } if (shared < 1 || shared > 2) continue;
        { std::vector<uint32_t> na, nb; for (uint32_t t : vt[a]) if (!dead[t]) for (int j = 0; j < 3; ++j) na.push_back(m.i[t*3+j]); for (uint32_t t : vt[b]) if (!dead[t]) for (int j = 0; j < 3; ++j) nb.push_back(m.i[t*3+j]);
          std::sort(na.begin(),na.end()); na.erase(std::unique(na.begin(),na.end()),na.end()); std::sort(nb.begin(),nb.end()); nb.erase(std::unique(nb.begin(),nb.end()),nb.end()); int com = 0; size_t i = 0, j = 0; while (i < na.size() && j < nb.size()) { if (na[i] < nb[j]) ++i; else if (nb[j] < na[i]) ++j; else { if (na[i] != a && na[i] != b) ++com; ++i; ++j; } } if (com != shared) continue; }
        bool bad = false;
        for (int s = 0; s < 2 && !bad; ++s) for (uint32_t t : vt[s ? b : a]) { if (dead[t]) continue; uint32_t* k = &m.i[t*3]; bool ha = k[0]==a||k[1]==a||k[2]==a, hb = k[0]==b||k[1]==b||k[2]==b; if (ha && hb) continue;
            Vec3 q[3], nn[3]; for (int j = 0; j < 3; ++j) { bool mv = k[j]==a||k[j]==b; q[j] = mv ? p : m.v[k[j]].p; nn[j] = mv ? n : m.v[k[j]].n; }
            Vec3 g0 = cross(m.v[k[1]].p-m.v[k[0]].p,m.v[k[2]].p-m.v[k[0]].p), g1 = cross(q[1]-q[0],q[2]-q[0]); float l1 = length(g1); if (l1 < 1e-10f) { bad = true; break; }
            if (dot(g0,g1) < .2f*length(g0)*l1) { bad = true; break; } Vec3 gn = g1*(1/l1);
            for (int j = 0; j < 3; ++j) { if (dot(nn[j],nn[(j+1)%3]) < cs || dot(gn,nn[j]) < cs*.94f) { bad = true; break; } if (length(q[j]-q[(j+1)%3]) > o.maxEdge) { bad = true; break; } }
            float e0 = length(q[1]-q[0]), e1 = length(q[2]-q[1]), e2 = length(q[0]-q[2]); float mx = std::max(e0,std::max(e1,e2)); if (l1 < mx*mx*.035f) bad = true; }
        if (bad) continue;
        m.v[a].p = p; m.v[a].n = n; Q[a].add(Q[b]); if (bord[b]) bord[a] = 1;
        for (uint32_t t : vt[b]) { if (dead[t]) continue; uint32_t* k = &m.i[t*3]; bool ha = k[0]==a||k[1]==a||k[2]==a; if (ha) { dead[t] = 1; continue; } for (int j = 0; j < 3; ++j) if (k[j]==b) k[j] = a; vt[a].push_back(t); }
        vt[b].clear(); std::vector<uint32_t> keep; for (uint32_t t : vt[a]) if (!dead[t]) keep.push_back(t); vt[a].swap(keep); ++ver[a]; ++ver[b];
        std::vector<uint32_t> nb; for (uint32_t t : vt[a]) for (int j = 0; j < 3; ++j) if (m.i[t*3+j] != a) nb.push_back(m.i[t*3+j]); std::sort(nb.begin(),nb.end());
        // count = 1 means a border edge
        for (size_t i = 0; i < nb.size();) { size_t j = i; while (j < nb.size() && nb[j]==nb[i]) ++j; ec[key(a,nb[i])] = (int)(j-i); push(a,nb[i]); i = j; }
    }
    std::vector<uint32_t> ni; for (size_t t = 0; t < dead.size(); ++t) if (!dead[t]) ni.insert(ni.end(),{m.i[t*3],m.i[t*3+1],m.i[t*3+2]}); m.i.swap(ni); m.compact();
}

// ------------------------------------------------------------ rolled edges ---
std::vector<std::vector<uint32_t>> borderLoops(const TriMesh& m) {
    std::unordered_map<uint64_t,int> ec; for (size_t k = 0; k+2 < m.i.size(); k += 3) for (int e = 0; e < 3; ++e) { uint32_t a = m.i[k+e], b = m.i[k+(e+1)%3]; ec[((uint64_t)a<<32)|b] = 1; }
    std::unordered_map<uint32_t,std::vector<uint32_t>> nx; for (auto& e : ec) { uint32_t a = (uint32_t)(e.first>>32), b = (uint32_t)e.first; if (!ec.count(((uint64_t)b<<32)|a)) nx[a].push_back(b); }
    std::vector<std::vector<uint32_t>> out;
    while (!nx.empty()) { std::vector<uint32_t> l; uint32_t s = nx.begin()->first, c = s; for (;;) { auto it = nx.find(c); if (it == nx.end()) break; l.push_back(c); uint32_t n = it->second.back(); it->second.pop_back(); if (it->second.empty()) nx.erase(it); c = n; if (c == s) break; } if (l.size() >= 3) out.push_back(l); }
    return out;
}
void flange(TriMesh& m, const Flange& e, uint8_t deepMat) {
    auto L = borderLoops(m);
    for (auto& l : L) {
        size_t n = l.size(); std::vector<Vec3> P(n), N(n), O(n), T(n); uint8_t mat0 = m.v[l[0]].mat;
        for (size_t k = 0; k < n; ++k) { P[k] = m.v[l[k]].p; N[k] = m.v[l[k]].n; }
        for (size_t k = 0; k < n; ++k) { Vec3 d1 = P[k]-P[(k+n-1)%n], d2 = P[(k+1)%n]-P[k]; Vec3 t = normalizeSafe(normalizeSafe(d1,Vec3(1,0,0))+normalizeSafe(d2,Vec3(1,0,0)), Vec3(1,0,0)); T[k] = t; O[k] = normalizeSafe(cross(t,N[k]),Vec3(1,0,0)); }
        // which way is out of the patch: away from the triangles
        { float s = 0; std::unordered_map<uint32_t,int> on; for (size_t k = 0; k < n; ++k) on[l[k]] = (int)k; int cnt = 0;
          for (size_t k = 0; k+2 < m.i.size() && cnt < 400; k += 3) for (int j = 0; j < 3; ++j) { auto it = on.find(m.i[k+j]); if (it == on.end()) continue; Vec3 c = (m.v[m.i[k]].p+m.v[m.i[k+1]].p+m.v[m.i[k+2]].p)*(1/3.f)-P[it->second]; s += dot(c,O[it->second]); ++cnt; } if (s > 0) for (Vec3& q : O) q = q*-1.f; }
        // corners: stretch so the offset line keeps its distance
        std::vector<float> st(n,1.f); for (size_t k = 0; k < n; ++k) { Vec3 d1 = normalizeSafe(P[k]-P[(k+n-1)%n],T[k]); float c = std::max(.6f,dot(d1,T[k])); st[k] = 1/c; }
        struct R { float o, d, no, nn; uint8_t mt; }; std::vector<R> rows; int S = std::max(1,e.steps);
        for (int k = 0; k <= S; ++k) { float a = kPi*.5f*k/S; rows.push_back({ e.r*std::sin(a), e.r*(1-std::cos(a)), std::sin(a), std::cos(a), mat0 }); }
        rows.push_back({ e.r, e.depth, 1, 0, deepMat == 255 ? mat0 : deepMat });
        std::vector<std::pair<int,int>> strips; for (int k = 0; k < S+1; ++k) strips.push_back({k,k+1});
        if (e.under > 0) { rows.push_back({ e.r, e.depth, 0, 1, deepMat == 255 ? mat0 : deepMat }); rows.push_back({ e.r+e.under, e.depth, 0, 1, deepMat == 255 ? mat0 : deepMat }); strips.push_back({S+2,S+3}); }
        std::vector<uint32_t> base(rows.size());
        for (size_t q = 0; q < rows.size(); ++q) { base[q] = (uint32_t)m.v.size(); for (size_t k = 0; k < n; ++k) { FV w = m.v[l[k]]; float ou = rows[q].o; if (q == rows.size()-1 && e.under > 0 && e.ledge) ou = e.r+(ou-e.r)*e.ledge(P[k]); w.p = P[k]+O[k]*(ou*st[k])-N[k]*rows[q].d; w.n = normalizeSafe(O[k]*rows[q].no+N[k]*rows[q].nn,N[k]); w.mat = rows[q].mt; if (q >= (size_t)S+1) w.ao = .35f; m.v.push_back(w); } }
        for (auto& s : strips) for (size_t k = 0; k < n; ++k) { uint32_t a = base[s.first]+(uint32_t)k, b = base[s.first]+(uint32_t)((k+1)%n), c = base[s.second]+(uint32_t)k, d = base[s.second]+(uint32_t)((k+1)%n);
            size_t at = m.i.size(); for (uint32_t x : {a,b,d,a,d,c}) m.i.push_back(x);
            for (size_t q = at; q < m.i.size(); q += 3) { Vec3 g = cross(m.v[m.i[q+1]].p-m.v[m.i[q]].p,m.v[m.i[q+2]].p-m.v[m.i[q]].p); if (dot(g,m.v[m.i[q]].n+m.v[m.i[q+1]].n+m.v[m.i[q+2]].n) < 0) std::swap(m.i[q+1],m.i[q+2]); } }
    }
}

// ----------------------------------------------------------------- checks ---
MeshStats meshStats(const TriMesh& m, float weld) {
    MeshStats s; s.tris = m.tris();
    // weld by position so split normals do not count as open edges
    std::vector<uint32_t> id(m.v.size());
    if (weld > 0) {
        std::unordered_map<uint64_t,uint32_t> cell; float k = 1/weld;
        for (size_t q = 0; q < m.v.size(); ++q) { const Vec3& p = m.v[q].p; uint64_t h = ((uint64_t)(uint32_t)(int)std::floor(p.x*k) * 73856093u) ^ ((uint64_t)(uint32_t)(int)std::floor(p.y*k) * 19349663u << 21) ^ ((uint64_t)(uint32_t)(int)std::floor(p.z*k) * 83492791u << 42);
            auto it = cell.find(h); if (it == cell.end()) { cell[h] = (uint32_t)q; id[q] = (uint32_t)q; } else id[q] = it->second; }
    } else for (size_t q = 0; q < id.size(); ++q) id[q] = (uint32_t)q;
    std::unordered_map<uint64_t,int> ec; std::vector<uint8_t> used(m.v.size(), 0);
    for (size_t k = 0; k+2 < m.i.size(); k += 3) {
        uint32_t t[3] = { id[m.i[k]], id[m.i[k+1]], id[m.i[k+2]] };
        if (t[0] == t[1] || t[1] == t[2] || t[0] == t[2] || length(cross(m.v[m.i[k+1]].p-m.v[m.i[k]].p, m.v[m.i[k+2]].p-m.v[m.i[k]].p)) < 1e-14f) { ++s.degenerate; continue; }
        for (int e = 0; e < 3; ++e) { uint32_t a = t[e], b = t[(e+1)%3]; if (a > b) std::swap(a,b); ec[((uint64_t)a<<32)|b]++; used[t[e]] = 1; }
    }
    for (auto& e : ec) { if (e.second == 1) ++s.openEdges; else if (e.second > 2) ++s.nonManifold; }
    for (uint8_t u : used) s.verts += u;
    s.euler = (int)s.verts - (int)ec.size() + (int)(s.tris - s.degenerate);
    return s;
}

// ---------------------------------------------------------- plane profiles ---
static float crs(float a, float b, float c, float d, float t) { float m1 = (c-a)*.5f, m2 = (d-b)*.5f, t2 = t*t, t3 = t2*t; return (2*t3-3*t2+1)*b + (t3-2*t2+t)*m1 + (-2*t3+3*t2)*c + (t3-t2)*m2; }
Curve2 curve2(const std::vector<std::pair<float,float>>& p, float w0, float w1, float step) {
    Curve2 c; size_t n = p.size(); if (n == 0) return c;
    auto P = [&](int i) { return p[(size_t)std::max(0, std::min((int)n-1, i))]; };
    std::vector<float> len(1, 0);
    for (int i = 0; i+1 < (int)n; ++i) {
        float l = std::sqrt(sq(P(i+1).first-P(i).first) + sq(P(i+1).second-P(i).second)); int k = std::max(1, (int)std::ceil(l/step));
        for (int j = (i ? 1 : 0); j <= k; ++j) { float t = j/(float)k;
            c.x.push_back(crs(P(i-1).first, P(i).first, P(i+1).first, P(i+2).first, t)); c.y.push_back(crs(P(i-1).second, P(i).second, P(i+1).second, P(i+2).second, t)); }
    }
    if (n == 1) { c.x.push_back(p[0].first); c.y.push_back(p[0].second); }
    float total = 0; std::vector<float> s(c.x.size(), 0); for (size_t i = 1; i < c.x.size(); ++i) { total += std::sqrt(sq(c.x[i]-c.x[i-1]) + sq(c.y[i]-c.y[i-1])); s[i] = total; }
    c.lo[0] = c.lo[1] = 1e9f; c.hi[0] = c.hi[1] = -1e9f;
    for (size_t i = 0; i < c.x.size(); ++i) { float w = lerp(w0, w1, total > 0 ? s[i]/total : 0); c.w.push_back(w); c.wMax = std::max(c.wMax, w);
        c.lo[0] = std::min(c.lo[0], c.x[i]); c.hi[0] = std::max(c.hi[0], c.x[i]); c.lo[1] = std::min(c.lo[1], c.y[i]); c.hi[1] = std::max(c.hi[1], c.y[i]); }
    return c;
}
float sdCurve2(const Curve2& c, float x, float y) {
    float best = 1e9f; size_t n = c.x.size();
    if (n == 1) return std::sqrt(sq(x-c.x[0]) + sq(y-c.y[0])) - c.w[0];
    for (size_t i = 0; i+1 < n; ++i) {
        float px = x-c.x[i], py = y-c.y[i], dx = c.x[i+1]-c.x[i], dy = c.y[i+1]-c.y[i], l2 = dx*dx+dy*dy, t = l2 > 0 ? saturate((px*dx+py*dy)/l2) : 0;
        float e = std::sqrt(sq(px-dx*t) + sq(py-dy*t)) - lerp(c.w[i], c.w[i+1], t); best = std::min(best, e);
    }
    return best;
}
void Sampled2::build(const std::function<float(float,float)>& f, float X0, float Y0, float X1, float Y1, float H) {
    x0 = X0; y0 = Y0; h = H; nx = (int)std::ceil((X1-X0)/H) + 1; ny = (int)std::ceil((Y1-Y0)/H) + 1; d.assign((size_t)nx*ny, 0);
    parallelFor(ny, [&](int j) { for (int i = 0; i < nx; ++i) d[(size_t)j*nx + i] = f(x0 + i*h, y0 + j*h); });
}
float Sampled2::operator()(float x, float y) const {
    float fx = (x-x0)/h, fy = (y-y0)/h, cx = std::max(0.f, std::min((float)nx-1.001f, fx)), cy = std::max(0.f, std::min((float)ny-1.001f, fy));
    int i = (int)cx, j = (int)cy; float u = cx-i, v = cy-j; const float* r0 = &d[(size_t)j*nx + i]; const float* r1 = r0 + nx;
    float val = (r0[0]*(1-u) + r0[1]*u)*(1-v) + (r1[0]*(1-u) + r1[1]*u)*v;
    return val + std::sqrt(sq(fx-cx) + sq(fy-cy))*h;
}
