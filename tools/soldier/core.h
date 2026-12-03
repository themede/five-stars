// core.h - geometry and unwrap core of the soldier generator
#pragma once
#include <cstdio>
#include <cmath>
#include <vector>
#include <string>
#include <functional>
#include <algorithm>
#include <atomic>
#include <thread>
#include <cstring>
#include "../../src/core/Math.h"
using namespace pm;
static const float kPi = 3.14159265f;
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }

// ------------------------------------------------------------------ noise ---
inline uint32_t hsh(int x, int y, int z) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)z * 2147483647u;
    h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; h *= 2246822519u; return h ^ (h >> 13);
}
inline float hf(int x, int y, int z) { return (float)(hsh(x, y, z) & 0xffffff) / (float)0xffffff; }
inline float noise(const Vec3& p) {
    int x = (int)std::floor(p.x), y = (int)std::floor(p.y), z = (int)std::floor(p.z);
    float fx = p.x - x, fy = p.y - y, fz = p.z - z;
    float u = fx*fx*fx*(fx*(fx*6-15)+10), v = fy*fy*fy*(fy*(fy*6-15)+10), w = fz*fz*fz*(fz*(fz*6-15)+10);
    auto g = [&](int i, int j, int k) {
        uint32_t h = hsh(x+i, y+j, z+k) & 15;
        float dx = fx - i, dy = fy - j, dz = fz - k;
        float a = h < 8 ? dx : dy, b = h < 4 ? dy : ((h == 12 || h == 14) ? dx : dz);
        return ((h & 1) ? -a : a) + ((h & 2) ? -b : b);
    };
    float x00 = lerpf(g(0,0,0), g(1,0,0), u), x10 = lerpf(g(0,1,0), g(1,1,0), u);
    float x01 = lerpf(g(0,0,1), g(1,0,1), u), x11 = lerpf(g(0,1,1), g(1,1,1), u);
    return lerpf(lerpf(x00, x10, v), lerpf(x01, x11, v), w);
}
inline float fbm(Vec3 p, int o) { float s = 0, a = 0.5f; for (int i = 0; i < o; ++i) { s += a * noise(p); p = p * 2.03f + Vec3(17.1f, 3.7f, 9.2f); a *= 0.5f; } return s; }
inline float sst(float a, float b, float x) { float t = saturate((x - a) / (b - a)); return t*t*(3-2*t); }
inline float fr(float x) { return x - std::floor(x); }
inline Vec3 mulv(const Vec3& a, const Vec3& b) { return Vec3(a.x*b.x, a.y*b.y, a.z*b.z); }
inline float worley(const Vec3& p) {   // 0 on a cell border
    int x = (int)std::floor(p.x), y = (int)std::floor(p.y), z = (int)std::floor(p.z);
    float d1 = 9, d2 = 9;
    for (int k = -1; k <= 1; ++k) for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) {
        int a = x+i, b = y+j, c = z+k;
        Vec3 q(a + hf(a,b,c), b + hf(a+57,b,c), c + hf(a,b+91,c));
        float d = length(q - p); if (d < d1) { d2 = d1; d1 = d; } else if (d < d2) d2 = d;
    }
    return d2 - d1;
}

// ------------------------------------------------------------------ types ---
struct BW { int b[4] = {0,0,0,0}; float w[4] = {1,0,0,0}; };
struct S { Vec3 P, N; float a, b, W, H, u, v, edge, d, ao; };
struct M { Vec3 c = Vec3(.5f,.5f,.5f); float r = .8f, m = 0, h = 0, ao = 1; };
typedef std::function<void(const S&, M&)> Paint;
typedef std::function<BW(const Vec3&)> Wfn;
typedef std::function<Vec3(const Vec3&)> Warp;
typedef std::function<Vec3(float,float)> Surf;
typedef std::function<float(float,float)> Disp;

struct Vtx { Vec3 p, n, t; float tw = 1, a = 0, b = 0, u = 0, v = 0, d = 0, edge = 0, sx = 1, sy = 1, ao = 1; BW w; };
struct Piece {
    int atlas = 0, group = 1; float dens = 1, W = 1, H = 1; bool rot = false;
    std::vector<Vtx> v; std::vector<uint32_t> ix; Paint paint; Disp disp;
    int px = 0, py = 0, pw = 0, ph = 0;
    float ax(const Vtx& q) const { return rot ? q.b : q.a; }
    float ay(const Vtx& q) const { return rot ? q.a : q.b; }
    float AW() const { return rot ? H : W; }
    float AH() const { return rot ? W : H; }
};
struct Ctx { int atlas = 0, group = 1; float dens = 1; Paint paint; Wfn w; Warp warp; float gstep = 0.016f; };
static Ctx G;
static std::vector<Piece> PCS;
// Detail level being generated. Every level emits the same pieces in the same
// order with the same unwrap, so the coarse ones reuse the atlas of the fine one.
static int LOD = 0;
static std::vector<uint8_t> ROT0;      // unwrap orientation chosen at level 0
inline int lodDiv(int n, int lo) { return std::max(lo, LOD == 0 ? n : LOD == 1 ? (int)(n/1.75f) : (int)(n/3.6f)); }

inline Warp frame(const Vec3& o, const Vec3& x, const Vec3& y, const Vec3& z) {
    return [=](const Vec3& p) { return o + x * p.x + y * p.y + z * p.z; };
}
inline Warp at(const Vec3& o) { return frame(o, Vec3(1,0,0), Vec3(0,1,0), Vec3(0,0,1)); }
inline Warp atRot(const Vec3& o, float rx, float ry, float rz) {
    Quat q = Quat::rotY(ry) * Quat::rotX(rx) * Quat::rotZ(rz);
    return frame(o, rotate(q, Vec3(1,0,0)), rotate(q, Vec3(0,1,0)), rotate(q, Vec3(0,0,1)));
}
inline Warp comp(const Warp& outer, const Warp& inner) { return [=](const Vec3& p) { return outer(inner(p)); }; }
struct With { Ctx save; With() : save(G) {} ~With() { G = save; } };

inline void finalizePiece(Piece& P) {
    P.atlas = G.atlas; P.group = G.group; P.dens = G.dens; P.paint = G.paint; P.rot = P.H > P.W; if (LOD == 0) ROT0.push_back(P.rot); else if (PCS.size() < ROT0.size()) P.rot = ROT0[PCS.size()] != 0;
    if (G.warp) {
        const float e = 4e-4f;
        for (Vtx& q : P.v) {
            Vec3 n = normalizeSafe(q.n, Vec3(0,1,0));
            Vec3 t1 = normalize(std::fabs(n.y) < .9f ? cross(n, Vec3(0,1,0)) : cross(n, Vec3(1,0,0)));
            Vec3 t2 = cross(n, t1);
            Vec3 p0 = G.warp(q.p);
            Vec3 d1 = (G.warp(q.p + t1*e) - G.warp(q.p - t1*e)), d2 = (G.warp(q.p + t2*e) - G.warp(q.p - t2*e));
            Vec3 dn = (G.warp(q.p + n*e) - p0);
            Vec3 nn = normalizeSafe(cross(d1, d2), dn);
            if (dot(nn, dn) < 0) nn = nn * -1.0f;
            q.n = nn; q.p = p0;
        }
    }
    std::vector<Vec3> T(P.v.size()), B(P.v.size()); std::vector<float> c(P.v.size(), 0);
    for (Vec3& q : T) q = Vec3(0,0,0);
    for (Vec3& q : B) q = Vec3(0,0,0);
    for (size_t i = 0; i + 2 < P.ix.size(); i += 3) {
        uint32_t &i0 = P.ix[i], &i1 = P.ix[i+1], &i2 = P.ix[i+2];
        Vec3 e1 = P.v[i1].p - P.v[i0].p, e2 = P.v[i2].p - P.v[i0].p;
        Vec3 g = cross(e1, e2);
        if (dot(g, P.v[i0].n + P.v[i1].n + P.v[i2].n) < 0) { std::swap(i1, i2); std::swap(e1, e2); }
        float x1 = P.ax(P.v[i1]) - P.ax(P.v[i0]), x2 = P.ax(P.v[i2]) - P.ax(P.v[i0]);
        float y1 = P.ay(P.v[i1]) - P.ay(P.v[i0]), y2 = P.ay(P.v[i2]) - P.ay(P.v[i0]);
        float det = x1*y2 - x2*y1; if (std::fabs(det) < 1e-12f) continue;
        Vec3 t = (e1*y2 - e2*y1) * (1/det), b = (e2*x1 - e1*x2) * (1/det);
        for (uint32_t k : { i0, i1, i2 }) { T[k] = T[k] + t; B[k] = B[k] + b; c[k] += 1; }
    }
    for (size_t i = 0; i < P.v.size(); ++i) {
        Vtx& q = P.v[i]; float k = c[i] > 0 ? 1/c[i] : 1;
        q.sx = std::max(.05f, length(T[i])*k); q.sy = std::max(.05f, length(B[i])*k);
        Vec3 t = T[i] - q.n*dot(T[i], q.n);
        q.t = normalizeSafe(t, normalizeSafe(cross(q.n, Vec3(0.3f,1,0.2f)), Vec3(1,0,0)));
        q.tw = dot(cross(q.n, q.t), B[i]) < 0 ? -1.0f : 1.0f;
        if (G.w) q.w = G.w(q.p);
    }
    PCS.push_back(std::move(P));
}

// ------------------------------------------------------------------- grid ---
inline void addGrid(int nu, int nv, float W, float H, bool closedU, const Surf& base, const Disp& disp, float sgn = 1.0f, float edgeBand = 0.0f) {
    nu = lodDiv(nu, closedU ? 8 : 4); nv = lodDiv(nv, 3);
    Piece P; P.W = W; P.H = H; P.disp = disp;
    auto nrm = [&](const Surf& f, float u, float v) {
        float eu = 0.25f/nu, ev = 0.25f/nv;
        float u0 = u-eu, u1 = u+eu, v0 = std::max(0.f, v-ev), v1 = std::min(1.f, v+ev);
        if (!closedU) { u0 = std::max(0.f,u0); u1 = std::min(1.f,u1); } else { u0 = fr(u0); u1 = fr(u1); }
        Vec3 n = cross(f(u1,v)-f(u0,v), f(u,v1)-f(u,v0));
        if (lengthSq(n) < 1e-18f) { float vv = v < .5f ? v + 2*ev : v - 2*ev; n = cross(f(u1,vv)-f(u0,vv), f(u,std::min(1.f,vv+ev))-f(u,std::max(0.f,vv-ev))); }
        return normalizeSafe(n, Vec3(0,1,0)) * sgn;
    };
    Surf full = base;
    if (disp) full = [&](float u, float v) { float uu = closedU ? fr(u) : u; return base(uu,v) + nrm(base,uu,v)*disp(uu,v); };
    for (int j = 0; j <= nv; ++j) for (int i = 0; i <= nu; ++i) {
        float u = (float)i/nu, v = (float)j/nv; Vtx q;
        float uu = (closedU && i == nu) ? 0.f : u;
        q.p = full(uu, v); q.n = nrm(full, uu, v); q.u = u; q.v = v; q.a = u*W; q.b = v*H;
        q.d = disp ? disp(uu, v) : 0;
        if (edgeBand > 0) { float e = std::min(v, 1-v)*H; if (!closedU) e = std::min(e, std::min(u,1-u)*W); q.edge = 1 - saturate(e/edgeBand); }
        P.v.push_back(q);
    }
    for (int j = 0; j < nv; ++j) for (int i = 0; i < nu; ++i) {
        uint32_t a = j*(nu+1)+i, b = a+1, c = a+nu+1, d = c+1;
        for (uint32_t k : { a, b, d, a, d, c }) P.ix.push_back(k);
    }
    finalizePiece(P);
}

// ------------------------------------------------------------------- loft ---
struct LN { Vec3 c; float rx, rz, pw, tilt; };
struct Loft {
    std::vector<LN> n; std::vector<float> s; float len = 0;
    Disp shape;
    Loft() {}
    Loft(std::vector<LN> k) : n(std::move(k)) {
        s.push_back(0);
        for (size_t i = 1; i < n.size(); ++i) { len += length(n[i].c - n[i-1].c); s.push_back(len); }
    }
    static float cr(float a, float b, float c, float d, float t) {
        float m1 = (c-a)*.5f, m2 = (d-b)*.5f, t2 = t*t, t3 = t2*t;
        return (2*t3-3*t2+1)*b + (t3-2*t2+t)*m1 + (-2*t3+3*t2)*c + (t3-t2)*m2;
    }
    LN node(float t) const {
        float x = saturate(t)*len; size_t i = 0; while (i+2 < n.size() && s[i+1] < x) ++i;
        float k = (x - s[i]) / std::max(1e-6f, s[i+1]-s[i]);
        const LN &a = n[i ? i-1 : 0], &b = n[i], &c = n[i+1], &d = n[std::min(i+2, n.size()-1)];
        LN r; r.c = Vec3(cr(a.c.x,b.c.x,c.c.x,d.c.x,k), cr(a.c.y,b.c.y,c.c.y,d.c.y,k), cr(a.c.z,b.c.z,c.c.z,d.c.z,k));
        r.rx = std::max(.0005f, cr(a.rx,b.rx,c.rx,d.rx,k)); r.rz = std::max(.0005f, cr(a.rz,b.rz,c.rz,d.rz,k));
        r.pw = lerpf(b.pw,c.pw,k); r.tilt = cr(a.tilt,b.tilt,c.tilt,d.tilt,k);
        return r;
    }
    Vec3 P(float u, float t) const {     // u: 0 back, .25 +x, .5 front, .75 -x
        LN k = node(t); float ph = 2*kPi*u, x = std::sin(ph), z = -std::cos(ph);
        auto se = [&](float c) { return signf(c)*std::pow(std::fabs(c), k.pw); };
        float ex = shape ? shape(fr(u), t) : 0;
        Vec3 F(0, std::sin(k.tilt), std::cos(k.tilt));
        return k.c + Vec3(1,0,0)*((k.rx+ex)*se(x)) + F*((k.rz+ex)*se(z));
    }
    Vec3 N(float u, float t) const {
        float e = .002f; Vec3 n = cross(P(u+e,t)-P(u-e,t), P(u,std::min(1.f,t+e))-P(u,std::max(0.f,t-e)));
        n = normalizeSafe(n, Vec3(0,0,1)); Vec3 o = P(u,t) - node(t).c; if (dot(n,o) < 0) n = n*-1.f; return n;
    }
    float tOfY(float y) const {
        float lo = 0, hi = 1; bool up = n.back().c.y > n.front().c.y;
        for (int i = 0; i < 24; ++i) { float m = (lo+hi)*.5f; bool below = node(m).c.y < y; if (below == up) lo = m; else hi = m; }
        return (lo+hi)*.5f;
    }
    float circ() const {
        float s2 = 0;
        for (int k = 1; k < 8; ++k) { float t = k/8.f, c = 0; Vec3 pr = P(0,t); for (int i = 1; i <= 48; ++i) { Vec3 q = P(i/48.f,t); c += length(q-pr); pr = q; } s2 = std::max(s2,c); }
        return s2;
    }
    // local x along the circumference, y up, z out of the surface
    Warp wrap(float uc, float yc, float off = 0) const {
        std::vector<float> arc(513); float t = tOfY(yc); Vec3 pr = P(0,t); arc[0] = 0;
        for (int i = 1; i <= 512; ++i) { Vec3 q = P(i/512.f,t); arc[i] = arc[i-1]+length(q-pr); pr = q; }
        const Loft L = *this; float tot = arc[512];
        float f0 = fr(uc)*512; int i0 = std::min(511,(int)f0); float s0 = lerpf(arc[i0],arc[i0+1],f0-i0);
        return [=](const Vec3& p) {
            float sv = s0 + p.x; float w = sv/tot; w -= std::floor(w); sv = w*tot;
            int lo = 0, hi = 512; while (hi-lo > 1) { int m = (lo+hi)/2; if (arc[m] <= sv) lo = m; else hi = m; }
            float u = (lo + (sv-arc[lo])/std::max(1e-6f,arc[hi]-arc[lo]))/512.f;
            float tt = L.tOfY(yc + p.y);
            return L.P(u,tt) + L.N(u,tt)*(p.z+off);
        };
    }
};
inline void addLoft(const Loft& L, float t0, float t1, float step, const Disp& disp, float off = 0) {
    float c = L.circ(), h = L.len*(t1-t0);
    int nu = std::max(12, (int)(c/step)), nv = std::max(2, (int)(h/step));
    float tm = (t0+t1)*.5f;
    Vec3 a = L.P(.5f,tm), b = L.P(.51f,tm), d = L.P(.5f,tm+.01f);
    float sg = dot(cross(b-a,d-a), L.N(.5f,tm)) > 0 ? 1.f : -1.f;
    Surf base = [&](float u, float v) { float t = lerpf(t0,t1,v); Vec3 p = L.P(u,t); if (off != 0) p = p + L.N(u,t)*off; return p; };
    addGrid(nu, nv, c, h, true, base, disp, sg);
}

// ------------------------------------------------------------ rounded box ---
// faces: bit0 +x, 1 -x, 2 +y, 3 -y, 4 +z, 5 -z
inline void addBox(const Vec3& h, float r, int faces = 63, float puff = 0) {
    r = std::min(r, std::min(h.x, std::min(h.y, h.z))*.999f);
    auto coords = [&](float hh) {
        std::vector<float> c; float in = hh - r; int n = std::max(1, (int)(2*in/(G.gstep*(LOD ? (LOD == 1 ? 2.f : 4.f) : 1.f))));
        if (LOD == 2) { c.push_back(-hh); for (int i = 1; i < n+1; ++i) c.push_back(-hh + 2*hh*i/(n+1)); c.push_back(hh); return c; }
        if (LOD == 1) { c.push_back(-hh); for (int i = 0; i <= n; ++i) c.push_back(-in + 2*in*i/n); c.push_back(hh); return c; }
        c.push_back(-hh); c.push_back(-hh + r*.45f);
        for (int i = 0; i <= n; ++i) c.push_back(-in + 2*in*i/n);
        c.push_back(hh - r*.45f); c.push_back(hh); return c;
    };
    for (int f = 0; f < 6; ++f) {
        if (!(faces & (1<<f))) continue;
        Vec3 ax, ay, az; float hx, hy, hz;
        switch (f) {
            case 0: ax = Vec3(0,0,1); ay = Vec3(0,1,0); az = Vec3(1,0,0); hx = h.z; hy = h.y; hz = h.x; break;
            case 1: ax = Vec3(0,0,1); ay = Vec3(0,1,0); az = Vec3(-1,0,0); hx = h.z; hy = h.y; hz = h.x; break;
            case 2: ax = Vec3(1,0,0); ay = Vec3(0,0,1); az = Vec3(0,1,0); hx = h.x; hy = h.z; hz = h.y; break;
            case 3: ax = Vec3(1,0,0); ay = Vec3(0,0,1); az = Vec3(0,-1,0); hx = h.x; hy = h.z; hz = h.y; break;
            case 4: ax = Vec3(1,0,0); ay = Vec3(0,1,0); az = Vec3(0,0,1); hx = h.x; hy = h.y; hz = h.z; break;
            default: ax = Vec3(1,0,0); ay = Vec3(0,1,0); az = Vec3(0,0,-1); hx = h.x; hy = h.y; hz = h.z; break;
        }
        std::vector<float> cx = coords(hx), cy = coords(hy);
        Piece P; P.W = 2*hx; P.H = 2*hy; int nu = (int)cx.size()-1, nv = (int)cy.size()-1;
        for (int j = 0; j <= nv; ++j) for (int i = 0; i <= nu; ++i) {
            Vec3 q = ax*cx[i] + ay*cy[j] + az*hz;
            Vec3 in(clampf(q.x,-(h.x-r),h.x-r), clampf(q.y,-(h.y-r),h.y-r), clampf(q.z,-(h.z-r),h.z-r));
            Vec3 n = normalizeSafe(q-in, az); Vtx v; v.n = n; v.p = in + n*r;
            float kx = cx[i]/hx, ky = cy[j]/hy;
            if (puff > 0) {
                float g = (1-kx*kx)*(1-ky*ky); v.p = v.p + az*(puff*g);
                v.n = normalize(v.n + (ax*(2*kx*(1-ky*ky)/hx) + ay*(2*ky*(1-kx*kx)/hy))*puff);
            }
            v.a = cx[i]+hx; v.b = cy[j]+hy; v.u = v.a/P.W; v.v = v.b/P.H;
            v.edge = saturate((1 - dot(n,az))*6);
            P.v.push_back(v);
        }
        for (int j = 0; j < nv; ++j) for (int i = 0; i < nu; ++i) {
            uint32_t a = j*(nu+1)+i, b = a+1, c = a+nu+1, d = c+1;
            for (uint32_t k : { a, b, d, a, d, c }) P.ix.push_back(k);
        }
        finalizePiece(P);
    }
}

// --------------------------------------------------------------- extrude ---
struct P2 { float x, y, r; };     // r = fillet radius
struct PN { float x, y, nx, ny; };
inline std::vector<PN> fillet(const std::vector<P2>& in) {
    std::vector<PN> o; int n = (int)in.size();
    float area = 0; for (int i = 0; i < n; ++i) { const P2 &a = in[i], &b = in[(i+1)%n]; area += a.x*b.y - b.x*a.y; }
    float s = area > 0 ? 1.f : -1.f;
    for (int i = 0; i < n; ++i) {
        const P2 &p = in[(i+n-1)%n], &c = in[i], &q = in[(i+1)%n];
        float ax = c.x-p.x, ay = c.y-p.y, bx = q.x-c.x, by = q.y-c.y;
        float la = std::sqrt(ax*ax+ay*ay), lb = std::sqrt(bx*bx+by*by); ax/=la; ay/=la; bx/=lb; by/=lb;
        float n1x = ay*s, n1y = -ax*s, n2x = by*s, n2y = -bx*s;
        float cs = clampf(ax*bx+ay*by,-1,1), ang = std::acos(cs);
        float d = c.r*std::tan(ang*.5f), mx = std::min(la,lb)*.48f; if (d > mx) d = mx;
        if (ang < .02f) { o.push_back({c.x,c.y,n1x,n1y}); continue; }
        if (c.r <= 0) { o.push_back({c.x,c.y,n1x,n1y}); o.push_back({c.x,c.y,n2x,n2y}); continue; }
        int k = std::max(1,(int)std::ceil(ang/((c.r > .019f ? .16f : .5f)*(LOD ? (LOD == 1 ? 2.2f : 4.f) : 1.f))));
        float sx = c.x-ax*d, sy = c.y-ay*d, ex = c.x+bx*d, ey = c.y+by*d;
        for (int j = 0; j <= k; ++j) {
            float t = (float)j/k;
            float x = (1-t)*(1-t)*sx + 2*t*(1-t)*c.x + t*t*ex, y = (1-t)*(1-t)*sy + 2*t*(1-t)*c.y + t*t*ey;
            float nx = lerpf(n1x,n2x,t), ny = lerpf(n1y,n2y,t), l = std::sqrt(nx*nx+ny*ny); if (l < 1e-5f) { nx = n1x; ny = n1y; l = 1; }
            o.push_back({x,y,nx/l,ny/l});
        }
    }
    return o;
}
inline std::vector<uint32_t> earclip(const std::vector<PN>& p) {
    std::vector<int> id; int n = (int)p.size(); double area = 0;
    for (int i = 0; i < n; ++i) { const PN &a = p[i], &b = p[(i+1)%n]; area += (double)a.x*b.y-(double)b.x*a.y; }
    for (int i = 0; i < n; ++i) { int k = area > 0 ? i : n-1-i; if (!id.empty()) { const PN &q = p[id.back()]; if (std::fabs(q.x-p[k].x)+std::fabs(q.y-p[k].y) < 1e-6f) continue; } id.push_back(k); }
    std::vector<uint32_t> out;
    auto cr = [&](int a, int b, int c) { return ((double)p[b].x-p[a].x)*((double)p[c].y-p[a].y)-((double)p[b].y-p[a].y)*((double)p[c].x-p[a].x); };
    while (id.size() > 3) {
        int best = -1; double bq = -1e30; bool clean = false; int m = (int)id.size();
        for (int i = 0; i < m; ++i) {
            int a = id[(i+m-1)%m], b = id[i], c = id[(i+1)%m]; double ar = cr(a,b,c); if (ar <= 0) continue;
            bool ok = true; for (int q : id) { if (q==a||q==b||q==c) continue; if (cr(a,b,q) > 1e-10 && cr(b,c,q) > 1e-10 && cr(c,a,q) > 1e-10) { ok = false; break; } }
            double la = sq(p[a].x-p[b].x)+sq(p[a].y-p[b].y), lb = sq(p[b].x-p[c].x)+sq(p[b].y-p[c].y), lc = sq(p[a].x-p[c].x)+sq(p[a].y-p[c].y); double q = ar/std::max(1e-18,std::max(la,std::max(lb,lc)));
            if ((ok && !clean) || (ok == clean && q > bq)) { best = i; bq = q; clean = ok; }
        }
        if (best < 0) { for (int i = 0; i < m && best < 0; ++i) best = i; id.erase(id.begin()+best); continue; }
        int a = id[(best+m-1)%m], b = id[best], c = id[(best+1)%m]; out.push_back(a); out.push_back(b); out.push_back(c); id.erase(id.begin()+best);
    }
    if (id.size() == 3) { out.push_back(id[0]); out.push_back(id[1]); out.push_back(id[2]); }
    return out;
}
// profile in local XY, extruded along Z by +-half. caps: bit0 +z, bit1 -z
inline void addExtrude(std::vector<P2> prof, float half, float bev, int caps = 3) {
    bev = std::min(bev, half*.9f); for (P2& q : prof) q.r = std::max(q.r, bev*1.25f);
    std::vector<PN> o = fillet(prof); int n = (int)o.size(); bev = std::min(bev, half*.9f);
    Piece P; std::vector<float> s(n+1,0);
    for (int i = 0; i < n; ++i) { const PN &a = o[i], &b = o[(i+1)%n]; s[i+1] = s[i]+std::sqrt(sq(a.x-b.x)+sq(a.y-b.y)); }
    P.W = s[n]; P.H = 2*half;
    struct R { float z, in, nz; };
    R rows[6] = { {-half,bev,-.92f},{-half+bev*.3f,bev*.3f,-.7f},{-half+bev,0,0},{half-bev,0,0},{half-bev*.3f,bev*.3f,.7f},{half,bev,.92f} };
    const bool thin = LOD > 0;
    for (int j = 0; j < 6; ++j) for (int i = 0; i <= n; ++i) {
        const PN& q = o[i%n]; Vtx v; v.p = Vec3(q.x-q.nx*rows[j].in, q.y-q.ny*rows[j].in, rows[j].z);
        float k = std::sqrt(std::max(0.f,1-rows[j].nz*rows[j].nz)); v.n = Vec3(q.nx*k,q.ny*k,rows[j].nz);
        v.a = s[i]; v.b = rows[j].z+half; v.u = v.a/P.W; v.v = v.b/P.H; v.edge = (j==2||j==3) ? .35f : 1.f;
        P.v.push_back(v);
    }
    for (int j = 0; j < 5; ++j) for (int i = 0; i < n; ++i) {
        if (s[i+1]-s[i] < 1e-7f) continue;
        if (thin && (j == 1 || j == 4)) continue;      // one bevel strip instead of two
        int j1 = (thin && (j == 0 || j == 3)) ? j+2 : j+1;
        uint32_t a = j*(n+1)+i, b = a+1, c = j1*(n+1)+i, d = c+1; for (uint32_t k : {a,b,d,a,d,c}) P.ix.push_back(k);
    }
    finalizePiece(P);
    std::vector<PN> in = o; for (PN& q : in) { q.x -= q.nx*bev; q.y -= q.ny*bev; }
    std::vector<uint32_t> tri = earclip(in); if ((int)tri.size()/3 < n/2) { FILE* dbg = fopen("ear.log","a"); fprintf(dbg,"earclip %d of %d\n",(int)tri.size()/3,n); fclose(dbg); }
    float x0=1e9f,x1=-1e9f,y0=1e9f,y1=-1e9f; for (PN& q : in) { x0=std::min(x0,q.x); x1=std::max(x1,q.x); y0=std::min(y0,q.y); y1=std::max(y1,q.y); }
    for (int c = 0; c < 2; ++c) {
        if (!(caps & (1<<c))) continue;
        Piece C; C.W = x1-x0; C.H = y1-y0;
        for (PN& q : in) { Vtx v; v.p = Vec3(q.x,q.y,c ? -half : half); v.n = Vec3(0,0,c ? -1.f : 1.f); v.a = q.x-x0; v.b = q.y-y0; v.u = v.a/C.W; v.v = v.b/C.H; v.edge = 0; C.v.push_back(v); }
        C.ix = tri; finalizePiece(C);
    }
}

// ----------------------------------------------------------------- lathe ---
// profile of (z, r) revolved round local Z
inline void addLathe(const std::vector<std::pair<float,float>>& pr, int segs = 20) {
    segs = lodDiv(segs, 6);
    Piece P; float mr = 0, len = 0; for (auto& q : pr) mr = std::max(mr,q.second);
    struct R { float z, r, nz, nr, s, e; }; std::vector<R> rows;
    for (size_t i = 0; i+1 < pr.size(); ++i) {
        float dz = pr[i+1].first-pr[i].first, dr = pr[i+1].second-pr[i].second, l = std::sqrt(dz*dz+dr*dr); if (l < 1e-7f) continue;
        rows.push_back({pr[i].first,pr[i].second,-dr/l,dz/l,len,1}); len += l; rows.push_back({pr[i+1].first,pr[i+1].second,-dr/l,dz/l,len,1});
    }
    for (size_t i = 1; i+1 < rows.size(); i += 2) {
        float c = rows[i].nz*rows[i+1].nz+rows[i].nr*rows[i+1].nr;
        if (c > .72f) { float nz = rows[i].nz+rows[i+1].nz, nr = rows[i].nr+rows[i+1].nr, l = std::sqrt(nz*nz+nr*nr); rows[i].nz=rows[i+1].nz=nz/l; rows[i].nr=rows[i+1].nr=nr/l; rows[i].e=rows[i+1].e=.2f; }
    }
    P.W = 2*kPi*mr; P.H = len;
    for (R& r : rows) for (int i = 0; i <= segs; ++i) {
        float u = (float)i/segs, a = 2*kPi*u; Vtx v; v.p = Vec3(std::cos(a)*r.r,std::sin(a)*r.r,r.z); v.n = Vec3(std::cos(a)*r.nr,std::sin(a)*r.nr,r.nz);
        v.a = u*P.W; v.b = r.s; v.u = u; v.v = r.s/len; v.edge = r.e*.6f; P.v.push_back(v);
    }
    for (size_t j = 0; j+1 < rows.size(); ++j) {
        if (rows[j+1].s-rows[j].s < 1e-7f) continue;
        for (int i = 0; i < segs; ++i) { uint32_t a = (uint32_t)j*(segs+1)+i, b = a+1, c = a+segs+1, d = c+1; for (uint32_t k : {a,b,d,a,d,c}) P.ix.push_back(k); }
    }
    finalizePiece(P);
}

// ----------------------------------------------------------------- sweep ---
// rounded rectangle swept along a path; `out` points to the outer side
inline void addSweep(const std::vector<Vec3>& pts, const std::vector<Vec3>& out, float hw, float ht, bool closed, float step = .01f, float rnd = -1) {
    int n = (int)pts.size(); float L = 0; std::vector<float> cum(1,0);
    int segN = closed ? n : n-1;
    for (int i = 0; i < segN; ++i) { L += length(pts[(i+1)%n]-pts[i]); cum.push_back(L); }
    auto idx = [&](int i) { return closed ? ((i%n)+n)%n : std::max(0,std::min(n-1,i)); };
    auto cat = [&](const std::vector<Vec3>& A, int i, float k) {
        const Vec3 &a=A[idx(i-1)],&b=A[idx(i)],&c=A[idx(i+1)],&d=A[idx(i+2)];
        return Vec3(Loft::cr(a.x,b.x,c.x,d.x,k),Loft::cr(a.y,b.y,c.y,d.y,k),Loft::cr(a.z,b.z,c.z,d.z,k));
    };
    auto ev = [&](float s, Vec3& p, Vec3& o, Vec3& t) {
        int i = 0; while (i+1 < segN && cum[i+1] < s) ++i; float k = (s-cum[i])/std::max(1e-6f,cum[i+1]-cum[i]);
        p = cat(pts,i,k); o = cat(out,i,k);
        t = normalizeSafe(cat(pts,i,std::min(1.f,k+.02f))-cat(pts,i,std::max(0.f,k-.02f)),Vec3(0,1,0));
    };
    float r = rnd >= 0 ? rnd : std::min(hw,ht)*.95f;
    std::vector<P2> rect = { {-hw,ht,r},{hw,ht,r},{hw,-ht,r},{-hw,-ht,r} };
    std::vector<PN> sec = fillet(rect);
    int m = (int)sec.size(); std::vector<float> ss(m+1,0);
    for (int i = 0; i < m; ++i) { const PN &a=sec[i],&b=sec[(i+1)%m]; ss[i+1]=ss[i]+std::sqrt(sq(a.x-b.x)+sq(a.y-b.y)); }
    int rows = std::max(2,lodDiv((int)(L/step),2)); Piece P; P.W = ss[m]; P.H = L;
    for (int j = 0; j <= rows; ++j) {
        Vec3 p,o,t; ev(L*j/rows,p,o,t);
        Vec3 x = normalizeSafe(cross(o,t),Vec3(1,0,0)); Vec3 y = normalizeSafe(cross(t,x),o); if (dot(y,o)<0) y = y*-1.f;
        for (int i = 0; i <= m; ++i) {
            const PN& q = sec[i%m]; Vtx v; v.p = p+x*q.x+y*q.y; v.n = normalize(x*q.nx+y*q.ny);
            v.a = ss[i]; v.b = L*j/rows; v.u = v.a/P.W; v.v = v.b/L; v.edge = (std::fabs(q.nx*q.ny)>.05f)?1.f:0.f; P.v.push_back(v);
        }
    }
    for (int j = 0; j < rows; ++j) for (int i = 0; i < m; ++i) {
        if (ss[i+1]-ss[i]<1e-7f) continue;
        uint32_t a=j*(m+1)+i,b=a+1,c=a+m+1,d=c+1; for (uint32_t k:{a,b,d,a,d,c}) P.ix.push_back(k);
    }
    finalizePiece(P);
}
inline void addCable(const std::vector<Vec3>& pts, float r, float step = .008f) {
    std::vector<Vec3> o;
    for (size_t i = 0; i < pts.size(); ++i) {
        Vec3 t = normalizeSafe(pts[std::min(i+1,pts.size()-1)]-pts[i?i-1:0],Vec3(0,1,0));
        Vec3 ref = std::fabs(t.y)<.8f?Vec3(0,1,0):Vec3(0,0,1); o.push_back(normalize(ref-t*dot(ref,t)));
    }
    for (size_t i = 1; i < o.size(); ++i) if (dot(o[i],o[i-1])<0) o[i]=o[i]*-1.f;
    addSweep(pts,o,r,r,false,step);
}
