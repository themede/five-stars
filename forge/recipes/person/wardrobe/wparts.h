// wparts.h - what is sewn onto a sheet: pockets, plackets, collars, zips, buttons.
//
// Everything sits on the DRAPED cloth: a part asks the garment where a point of
// its pattern has ended up, and takes the weights of that point, so it bends
// with the cloth it is sewn to. Buttons and buckles keep one anchor and stay rigid.
#pragma once
#include "wcloth.h"

namespace wear {

// Zones of the pattern plane: the shader knows a chest from a back by u.
static const float kZFront = 0, kZBack = 2, kZSleeve = 4, kZOther = 6;
struct SP { Vec3 p, n, s; };                                 // a point of a sheet: place, outward, place on the stand

struct SheetOpt {
    float th = .0014f; int slot = 0, stitch = 0; float W = .1f, H = .1f;          // metres of the pattern
    float u0 = kZOther, v0 = 0; bool both = false, loop = false; float wr = 0; bool rigid = false; bool edgeU = true, edgeV0 = true, edgeV1 = true; bool small_ = false; float lift = 0;
};
// A slab over a grid of points. `both`: it also has a back (a collar), otherwise it lies on something.
inline void sheet(Out& out, int nu, int nv, const std::function<SP(float,float)>& f, const SheetOpt& o) {
    std::vector<SP> g((size_t)(nu+1)*(nv+1)); auto at = [&](int i, int j) -> SP& { return g[(size_t)j*(nu+1) + i]; };
    forge::parallelFor(nv+1, [&](int j) { for (int i = 0; i <= nu; ++i) at(i,j) = f((float)i/nu, (float)j/nv); });
    std::vector<Vec3> N(g.size()), T(g.size());
    for (int j = 0; j <= nv; ++j) for (int i = 0; i <= nu; ++i) {
        int a = o.loop ? (i+nu-1)%nu : std::max(0,i-1), b = o.loop ? (i+1)%nu : std::min(nu,i+1); Vec3 du = at(b,j).p - at(a,j).p, dv = at(i,std::min(nv,j+1)).p - at(i,std::max(0,j-1)).p;
        Vec3 n = normalizeSafe(cross(du, dv), at(i,j).n); if (dot(n, at(i,j).n) < 0) n = n*-1.f; N[(size_t)j*(nu+1)+i] = n; T[(size_t)j*(nu+1)+i] = normalizeSafe(du - n*dot(du,n), Vec3(1,0,0)); }
    const int chart = out.nextChart; out.nextChart += 2; const bool eu = o.edgeU && !o.loop;
    auto edge = [&](float u, float v) { float d = .0625f; if (eu) d = std::min(d, std::min(u, 1-u)*o.W); if (o.edgeV0) d = std::min(d, v*o.H); if (o.edgeV1) d = std::min(d, (1-v)*o.H); return d; };
    auto put = [&](int i, int j, float off, const Vec3& n, float sb, float ao, int c, Vec3 push) {
        const SP& q = at(i,j); OV v; v.s = o.rigid ? at(nu/2, nv/2).s : q.s; v.p = q.p + N[(size_t)j*(nu+1)+i]*off + push; v.n = n; v.t = T[(size_t)j*(nu+1)+i]; v.u = o.u0 + (float)i/nu*o.W; v.v = o.v0 + (float)j/nv*o.H; v.sa = .0625f; v.sb = sb; v.ao = ao; v.slot = o.slot; v.stitch = o.stitch; v.wr = o.wr; v.chart = c; v.rigid = o.small_; v.laid = !o.both; v.boot = out.boot;
        out.v.push_back(v); return (uint32_t)out.v.size() - 1; };
    auto tri3 = [&](uint32_t a, uint32_t b, uint32_t c) { Vec3 G = cross(out.v[b].p - out.v[a].p, out.v[c].p - out.v[a].p), m = out.v[a].n + out.v[b].n + out.v[c].n; if (length(G) < 1e-12f) return; if (dot(G, m) < 0) std::swap(b, c); out.i.push_back(a); out.i.push_back(b); out.i.push_back(c); };
    auto quad = [&](uint32_t a, uint32_t b, uint32_t c, uint32_t d) { tri3(a, b, c); tri3(a, c, d); };
    for (int side = 0; side < (o.both ? 2 : 1); ++side) {
        const uint32_t base = (uint32_t)out.v.size(); const float off = side ? -o.th*.5f : (o.both ? o.th*.5f : o.th) + o.lift;
        for (int j = 0; j <= nv; ++j) for (int i = 0; i <= nu; ++i) put(i, j, off, N[(size_t)j*(nu+1)+i]*(side ? -1.f : 1.f), edge((float)i/nu, (float)j/nv), 1, chart + side, Vec3(0,0,0));
        for (int j = 0; j < nv; ++j) for (int i = 0; i < nu; ++i) { uint32_t a = base + j*(nu+1) + i; quad(a, a+1, a+nu+2, a+nu+1); }
    }
    // the edge: a rounded side right round the border
    std::vector<std::pair<int,int>> ring; std::vector<Vec3> od; const Vec3 zero(0,0,0);
    auto run = [&](std::vector<std::pair<int,int>> r, const std::function<Vec3(int,int)>& outw) {
        uint32_t prev = 0; const float hi = (o.both ? o.th*.5f : o.th) + o.lift, lo = o.both ? -o.th*.5f : -.0008f;
        for (size_t k = 0; k < r.size(); ++k) { int i = r[k].first, j = r[k].second; Vec3 n = N[(size_t)j*(nu+1)+i], w = outw(i,j); w = normalizeSafe(w - n*dot(w,n), n);
            uint32_t a = put(i, j, hi, normalizeSafe(n + w*.35f, n), 0, 1, chart, zero); put(i, j, lerpf(hi, lo, .28f), normalizeSafe(w + n*.5f, w), 0, 1, chart, w*(o.th*.42f)); put(i, j, lerpf(hi, lo, .72f), normalizeSafe(w - n*(o.both ? .5f : .1f), w), 0, .9f, chart, w*(o.th*.42f)); put(i, j, lo, o.both ? normalizeSafe(n*-1.f + w*.35f, w) : w, 0, .7f, chart, zero);
            if (k) for (uint32_t m = 0; m < 3; ++m) quad(prev+m, a+m, a+m+1, prev+m+1); prev = a; } };
    std::vector<std::pair<int,int>> r;
    if (o.edgeV0) { r.clear(); for (int i = 0; i <= nu; ++i) r.push_back({i,0}); run(r, [&](int i, int j) { return at(i,j).p - at(i,j+1).p; }); }
    if (o.edgeV1) { r.clear(); for (int i = 0; i <= nu; ++i) r.push_back({i,nv}); run(r, [&](int i, int j) { return at(i,j).p - at(i,j-1).p; }); }
    if (eu) for (int e = 0; e < 2; ++e) { r.clear(); for (int j = 0; j <= nv; ++j) r.push_back({e*nu,j}); run(r, [&](int i, int j) { return at(i,j).p - at(i + (e ? -1 : 1), j).p; }); }
}

inline SP toSP(const Hit& h) { return { h.p, h.n, h.s }; }
// Where the point (x, y) of a front or a back has ended up.
inline SP onFace(const Cloth& c, float x, float y, bool back) { Hit h = c.ray(Vec3(x, y, back ? -.6f : .6f), Vec3(0, 0, back ? 1.f : -1.f)); if (!h.ok) { h.s = h.p = project(c.field, Vec3(x, y, back ? -.12f : .12f), 6); h.n = Vec3(0,0,back ? -1.f : 1.f); } return toSP(h); }
// The same round a centre line: `dir` from the point `o` outwards.
inline SP onRay(const Cloth& c, const Vec3& o, const Vec3& dir) { Hit h = c.ray(o, dir, false); if (!h.ok) { h.p = h.s = o + dir*.08f; h.n = dir; } return toSP(h); }

// A piece of cloth on the face of the garment: x(u,v), y(u,v) on the stand.
struct Patch { float x0, x1, y0, y1; float point = 0, slope = 0, round = 0; bool back = false; int nu = 10, nv = 10; float puff = 0; };
inline void patch(Out& out, const Cloth& c, const Patch& q, SheetOpt o) {
    o.W = std::fabs(q.x1 - q.x0); o.H = std::fabs(q.y1 - q.y0); if (o.u0 == kZOther) { o.u0 = (q.back ? kZBack : kZFront) + std::min(q.x0, q.x1); o.v0 = q.y0; }
    sheet(out, q.nu, q.nv, [&](float u, float v) {
        float bot = q.y0 - q.point*(1 - std::fabs(2*u - 1)) + q.slope*(u - .5f); float r = q.round; if (r > 0) { float e = std::min(u, 1-u)*o.W; if (e < r) bot += r - std::sqrt(std::max(0.f, r*r - sq(r - e))); }
        SP s = onFace(c, lerpf(q.x0, q.x1, u), lerpf(bot, q.y1, v), q.back); s.p = s.p + s.n*(q.puff*4*u*(1-u)*(1 - sq(1-v))*(v < .98f ? 1.f : 0.f)); return s; }, o);
}

// A solid turned round `axis`: profile of (radius, height) from the middle of the top outwards and down.
inline void turned(Out& out, const Vec3& at, const Vec3& s, Vec3 axis, const std::vector<V2>& prof, int seg, int slot, bool small_ = true, float squash = 1, Vec3 longDir = Vec3(1,0,0)) {
    axis = normalizeSafe(axis, Vec3(0,1,0)); Vec3 a = normalizeSafe(longDir - axis*dot(longDir, axis), normalizeSafe(cross(axis, Vec3(0,1,.1f)), Vec3(1,0,0))), b = cross(axis, a);
    const int chart = out.nextChart++; const uint32_t base = (uint32_t)out.v.size(); const int m = (int)prof.size();
    for (int j = 0; j < m; ++j) { V2 d0 = j ? V2{prof[j].x - prof[j-1].x, prof[j].y - prof[j-1].y} : V2{1e-4f, 0}, d1 = j+1 < m ? V2{prof[j+1].x - prof[j].x, prof[j+1].y - prof[j].y} : d0; float l0 = std::max(1e-6f, std::sqrt(d0.x*d0.x + d0.y*d0.y)), l1 = std::max(1e-6f, std::sqrt(d1.x*d1.x + d1.y*d1.y)); V2 t{d0.x/l0 + d1.x/l1, d0.y/l0 + d1.y/l1};
        for (int i = 0; i <= seg; ++i) { float w = 2*kPi*i/seg, cs = std::cos(w), sn = std::sin(w)*squash; Vec3 r = a*cs + b*sn; OV v; v.s = s; v.p = at + r*prof[j].x + axis*prof[j].y; v.n = normalizeSafe(r*(-t.y) + axis*t.x, axis); v.t = normalizeSafe(cross(axis, r), a); v.u = kZOther + prof[j].x*cs; v.v = prof[j].x*sn + (float)j*.0007f; v.slot = slot; v.chart = chart; v.wr = 0; v.rigid = small_; v.laid = true; v.boot = out.boot; out.v.push_back(v); } }
    for (int j = 0; j+1 < m; ++j) for (int i = 0; i < seg; ++i) { uint32_t q[4] = { base+j*(seg+1)+i, base+j*(seg+1)+i+1, base+(j+1)*(seg+1)+i+1, base+(j+1)*(seg+1)+i }; for (int k = 0; k < 2; ++k) { uint32_t A = q[0], B = q[1+k], C = q[2+k]; Vec3 g = cross(out.v[B].p - out.v[A].p, out.v[C].p - out.v[A].p); if (length(g) < 1e-13f) continue; if (dot(g, out.v[A].n + out.v[B].n + out.v[C].n) < 0) std::swap(B, C); out.i.push_back(A); out.i.push_back(B); out.i.push_back(C); } }
}
// A four-hole button would need its holes painted; a raised rim and a dished middle catch the light the same.
inline void button(Out& out, const SP& p, float r, int slot, float lift = .0012f) { turned(out, p.p + p.n*lift, p.s, p.n, {{0,.0011f},{r*.24f,.0010f},{r*.30f,.0014f},{r*.62f,.0014f},{r*.74f,.0022f},{r*.90f,.0022f},{r,.0012f},{r*.96f,-.0010f}}, 16, slot); }
inline void snap(Out& out, const SP& p, float r, int slot, float lift = .0012f) { turned(out, p.p + p.n*lift, p.s, p.n, {{0,.0024f},{r*.45f,.0023f},{r*.78f,.0017f},{r,.0006f},{r*.98f,-.0010f}}, 14, slot); }

// A cord, a lace, a strap end: a tube through points that already know their weights.
inline void cord(Out& out, const std::vector<SP>& path, float r, int slot, int seg = 7, float flat = 1, bool small_ = true, float vScale = 1) {
    if (path.size() < 2) return; std::vector<SP> q; for (size_t i = 0; i+1 < path.size(); ++i) { const SP &a = path[i ? i-1 : 0], &b = path[i], &c = path[i+1], &d = path[std::min(i+2, path.size()-1)]; for (int k = 0; k < 4; ++k) { float t = k/4.f, t2 = t*t, t3 = t2*t; auto cr = [&](const Vec3& A, const Vec3& B, const Vec3& C, const Vec3& D) { return (B*2.f + (C - A)*t + (A*2.f - B*5.f + C*4.f - D)*t2 + (B*3.f - A - C*3.f + D)*t3)*.5f; }; q.push_back({cr(a.p,b.p,c.p,d.p), normalizeSafe(lerp(b.n, c.n, t), b.n), lerp(b.s, c.s, t)}); } } q.push_back(path.back());
    const int chart = out.nextChart++; const uint32_t base = (uint32_t)out.v.size(); float len = 0; const int m = (int)q.size();
    for (int j = 0; j < m; ++j) { Vec3 t = normalizeSafe(q[std::min(j+1,m-1)].p - q[std::max(j-1,0)].p, Vec3(0,1,0)), nn = normalizeSafe(q[j].n - t*dot(q[j].n,t), normalizeSafe(cross(t, Vec3(1,0,.2f)), Vec3(0,0,1))), b = cross(t, nn); if (j) len += length(q[j].p - q[j-1].p);
        const float cap = (j == 0 || j == m-1) ? .45f : 1;
        for (int i = 0; i <= seg; ++i) { float w = 2*kPi*i/seg; Vec3 d = b*std::cos(w)*cap + nn*(std::sin(w)*flat*cap); OV v; v.s = q[j].s; v.p = q[j].p + d*r; v.n = normalizeSafe(b*(std::cos(w)*flat) + nn*std::sin(w), nn); v.t = normalizeSafe(b*-std::sin(w) + nn*(std::cos(w)*flat), b); v.u = kZOther + i*(2*kPi*r/seg); v.v = len*vScale; v.slot = slot; v.chart = chart; v.wr = 0; v.rigid = small_; v.laid = true; v.boot = out.boot; out.v.push_back(v); } }
    for (int j = 0; j+1 < m; ++j) for (int i = 0; i < seg; ++i) { uint32_t A = base+j*(seg+1)+i, B = A+1, C = B+seg+1, D = A+seg+1; for (int k = 0; k < 2; ++k) { uint32_t a = A, b = k ? C : B, c = k ? D : C; Vec3 g = cross(out.v[b].p - out.v[a].p, out.v[c].p - out.v[a].p); if (dot(g, out.v[a].n + out.v[b].n + out.v[c].n) < 0) std::swap(b, c); out.i.push_back(a); out.i.push_back(b); out.i.push_back(c); } }
    for (int e = 0; e < 2; ++e) { const int j = e ? m-1 : 0; Vec3 t = normalizeSafe(q[e ? m-1 : 0].p - q[e ? m-2 : 1].p, Vec3(0,1,0)); uint32_t c0 = (uint32_t)out.v.size(); OV v = out.v[base + j*(seg+1)]; v.p = q[j].p + t*(r*.4f*flat); v.n = t; out.v.push_back(v); for (int i = 0; i <= seg; ++i) { v = out.v[base + j*(seg+1) + i]; v.n = normalizeSafe(v.n + t, t); out.v.push_back(v); } for (int i = 0; i < seg; ++i) { uint32_t a = c0, b = c0+1+i, c = c0+2+i; Vec3 g = cross(out.v[b].p - out.v[a].p, out.v[c].p - out.v[a].p); if (dot(g, t) < 0) std::swap(b, c); out.i.push_back(a); out.i.push_back(b); out.i.push_back(c); } }
}

// A small rounded block lying on the cloth (a buckle bar, a zip pull, a clasp).
inline void block(Out& out, const SP& p, Vec3 along, float hw, float hl, float ht, int slot, float lift = 0, float rnd = .35f) {
    Vec3 n = p.n, l = normalizeSafe(along - n*dot(along,n), Vec3(0,1,0)), w = cross(l, n); Field f = [=](const Vec3& q) { Vec3 d = q; return sdBox(d, Vec3(hw,hl,ht), std::min(hw,ht)*rnd*2); };
    // eight corners rounded by a superellipsoid grid
    const int A = 16, B = 8, chart = out.nextChart++; const uint32_t base = (uint32_t)out.v.size(); auto pw = [&](float x) { return (x < 0 ? -1.f : 1.f)*std::pow(std::fabs(x), rnd); };
    for (int j = 0; j <= B; ++j) for (int i = 0; i <= A; ++i) { float a = 2*kPi*i/A, b = kPi*((float)j/B - .5f), ca = pw(std::cos(a)), sa = pw(std::sin(a)), cb = pw(std::cos(b)), sb = pw(std::sin(b)); auto q2 = [&](float x) { return (x < 0 ? -1.f : 1.f)*std::pow(std::fabs(x), 2 - rnd); }; Vec3 nn = w*(q2(std::cos(a))*q2(std::cos(b))/hw) + l*(q2(std::sin(a))*q2(std::cos(b))/hl) + n*(q2(std::sin(b))/ht); OV v; v.s = p.s; v.p = p.p + n*(lift + ht) + w*(ca*cb*hw) + l*(sa*cb*hl) + n*(sb*ht); v.n = normalizeSafe(nn, n); v.t = w; v.u = kZOther + ca*cb*hw; v.v = sa*cb*hl + sb*ht; v.slot = slot; v.chart = chart; v.wr = 0; v.rigid = true; v.laid = true; v.boot = out.boot; out.v.push_back(v); }
    for (int j = 0; j < B; ++j) for (int i = 0; i < A; ++i) { uint32_t a0 = base+j*(A+1)+i, q[4] = {a0, a0+1, a0+A+2, a0+A+1}; for (int k = 0; k < 2; ++k) { uint32_t a = q[0], b = q[1+k], c = q[2+k]; Vec3 g = cross(out.v[b].p - out.v[a].p, out.v[c].p - out.v[a].p); if (length(g) < 1e-14f) continue; if (dot(g, out.v[a].n + out.v[b].n + out.v[c].n) < 0) std::swap(b, c); out.i.push_back(a); out.i.push_back(b); out.i.push_back(c); } }
}

// A closed zip up the face: the strip carries the teeth in its fabric, the pull hangs at the top.
inline void zip(Out& out, const Cloth& c, float x, float y0, float y1, int slotTeeth, int slotMetal, float hw = .0065f, bool back = false, float slope = 0) {
    const float L = std::fabs(y1 - y0); SheetOpt o; o.th = .0016f; o.slot = slotTeeth; o.W = hw*2; o.H = L; o.u0 = kZOther; o.small_ = false;
    sheet(out, 4, std::max(6, (int)(L/.012f)), [&](float u, float v) { return onFace(c, x + (u-.5f)*2*hw + slope*(v-.5f)*L, lerpf(y0, y1, v), back); }, o);
    SP p = onFace(c, x + slope*.5f*L, y1 - .010f, back); block(out, p, Vec3(0,1,0), .0042f, .0065f, .0022f, slotMetal, .001f); SP q = onFace(c, x + slope*.5f*L, y1 - .032f, back); q.p = lerp(q.p, p.p, .0f); block(out, q, Vec3(0,1,0), .0032f, .0150f, .0009f, slotMetal, .003f);
}
// The strip a shirt buttons on.
inline void placket(Out& out, const Cloth& c, float x, float hw, float y0, float y1, SheetOpt o) { Patch q{ x-hw, x+hw, y0, y1 }; q.nu = 6; q.nv = std::max(4, (int)(std::fabs(y1-y0)/.012f)); patch(out, c, q, o); }

} // namespace wear
