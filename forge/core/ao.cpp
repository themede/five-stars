// ao.cpp - see ao.h. Same rays, same BVH split as the soldier generator had (tools/soldier until stage 1).
#include "ao.h"

void Bvh::build(const std::vector<Piece>& pieces) {
    tr.clear(); ti.clear(); nodes.clear();
    for (const Piece& P : pieces) for (size_t i = 0; i+2 < P.ix.size(); i += 3) { Tri t; t.a = P.v[P.ix[i]].p; t.e1 = P.v[P.ix[i+1]].p-t.a; t.e2 = P.v[P.ix[i+2]].p-t.a; t.group = P.group; tr.push_back(t); }
    ti.resize(tr.size()); for (size_t i = 0; i < ti.size(); ++i) ti[i] = (int)i;
    if (!tr.empty()) buildNode(0,(int)ti.size());
}
int Bvh::buildNode(int s, int n) {
    int id = (int)nodes.size(); nodes.push_back(Node()); Vec3 lo(1e9f,1e9f,1e9f), hi(-1e9f,-1e9f,-1e9f), cl = lo, ch = hi;
    for (int i = s; i < s+n; ++i) { const Tri& t = tr[ti[i]]; Vec3 b = t.a+t.e1, c = t.a+t.e2; lo = minV(lo,minV(t.a,minV(b,c))); hi = maxV(hi,maxV(t.a,maxV(b,c))); Vec3 m = (t.a+b+c)*(1/3.f); cl = minV(cl,m); ch = maxV(ch,m); }
    nodes[id].lo = lo; nodes[id].hi = hi; nodes[id].s = s; nodes[id].n = n; nodes[id].l = nodes[id].r = -1;
    if (n <= 6) return id;
    Vec3 d = ch-cl; int ax = d.x > d.y ? (d.x > d.z ? 0 : 2) : (d.y > d.z ? 1 : 2);
    auto key = [&](int i) { const Tri& t = tr[i]; Vec3 m = t.a*3.f+t.e1+t.e2; return ax == 0 ? m.x : ax == 1 ? m.y : m.z; };
    int h = n/2; std::nth_element(ti.begin()+s, ti.begin()+s+h, ti.begin()+s+n, [&](int a, int b) { return key(a) < key(b); });
    int l = buildNode(s,h); int r = buildNode(s+h,n-h); nodes[id].l = l; nodes[id].r = r; nodes[id].n = 0; return id;
}
float Bvh::trace(const Vec3& o, const Vec3& d, float tmax, int mask) const {
    if (nodes.empty()) return tmax;
    Vec3 inv(1/(std::fabs(d.x)<1e-9f?1e-9f:d.x),1/(std::fabs(d.y)<1e-9f?1e-9f:d.y),1/(std::fabs(d.z)<1e-9f?1e-9f:d.z)); int st[64], sp = 0; st[sp++] = 0; float best = tmax;
    while (sp) { const Node& n = nodes[st[--sp]];
        float t1=(n.lo.x-o.x)*inv.x,t2=(n.hi.x-o.x)*inv.x,a=std::min(t1,t2),b=std::max(t1,t2); t1=(n.lo.y-o.y)*inv.y;t2=(n.hi.y-o.y)*inv.y;a=std::max(a,std::min(t1,t2));b=std::min(b,std::max(t1,t2)); t1=(n.lo.z-o.z)*inv.z;t2=(n.hi.z-o.z)*inv.z;a=std::max(a,std::min(t1,t2));b=std::min(b,std::max(t1,t2));
        if (b < std::max(a,0.f) || a > best) continue;
        if (n.l >= 0) { st[sp++] = n.l; st[sp++] = n.r; continue; }
        for (int i = n.s; i < n.s+n.n; ++i) { const Tri& t = tr[ti[i]]; if (!(t.group & mask)) continue; Vec3 p = cross(d,t.e2); float det = dot(t.e1,p); if (std::fabs(det) < 1e-14f) continue; float iv = 1/det; Vec3 q = o-t.a; float u = dot(q,p)*iv; if (u < 0 || u > 1) continue; Vec3 r = cross(q,t.e1); float v = dot(d,r)*iv; if (v < 0 || u+v > 1) continue; float x = dot(t.e2,r)*iv; if (x > 1e-4f && x < best) best = x; } }
    return best;
}

// The ray count is a template constant: /fp:fast turns a division by a constant
// into a multiply, and the shipped maps were baked that way.
template <int N> static void aoPiece(const Bvh& bvh, Piece& P, float R, int mask) {
    for (Vtx& v : P.v) { Vec3 n = v.n, t = normalize(std::fabs(n.y)<.9f?cross(n,Vec3(0,1,0)):cross(n,Vec3(1,0,0))), b = cross(n,t); Vec3 o = v.p+n*.0012f; float s = 0;
        for (int i = 0; i < N; ++i) { float u1 = (i+.5f)/N, u2 = fr(i*.61803399f); float r = std::sqrt(u1), a = 2*kPi*u2; Vec3 d = t*(r*std::cos(a))+b*(r*std::sin(a))+n*std::sqrt(1-u1); float h = bvh.trace(o,d,R,mask); s += h >= R ? 1.f : std::pow(h/R,.6f); }
        v.ao = std::pow(s/N,1.15f); }
}
void bakeAO(const AoOptions& opt) {
    Bvh bvh; bvh.build(PCS);
    forge::parallelFor((int)PCS.size(), [&](int k) { Piece& P = PCS[k]; int mask = opt.sees ? opt.sees(P.group) : -1; float R = opt.radius ? opt.radius(P) : .16f;
        switch (opt.rays) { case 16: aoPiece<16>(bvh,P,R,mask); break; case 32: aoPiece<32>(bvh,P,R,mask); break; default: aoPiece<96>(bvh,P,R,mask); break; } });
}
