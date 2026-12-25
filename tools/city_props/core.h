// core.h - geometry and unwrap core of the street furniture generator.
// Grown out of tools/soldier/core.h. What is new here:
//   * a rigid transform beside the bend (exact normals on a fifteen metre arch)
//   * pieces that SHARE one rectangle of the atlas - a slat, a picket, a block of
//     marble - so the texels go where the eye is
//   * what a shared rectangle cannot hold (occlusion, a tint, soot) lives in the
//     vertex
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
#include <map>
#include <set>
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
struct Cell { float d1, d2; int id; };
inline Cell cells(const Vec3& p) {
    int x = (int)std::floor(p.x), y = (int)std::floor(p.y), z = (int)std::floor(p.z);
    Cell r = { 9, 9, 0 };
    for (int k = -1; k <= 1; ++k) for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) {
        int a = x+i, b = y+j, c = z+k;
        Vec3 q(a + hf(a,b,c), b + hf(a+57,b,c), c + hf(a,b+91,c));
        float d = length(q - p); if (d < r.d1) { r.d2 = r.d1; r.d1 = d; r.id = (int)(hsh(a,b,c) & 0xffff); } else if (d < r.d2) r.d2 = d;
    }
    return r;
}
inline float worley(const Vec3& p) { Cell c = cells(p); return c.d2 - c.d1; }   // 0 on a border
// repeatable numbers for the builders
struct Rnd { uint32_t s; Rnd(uint32_t k) : s(k * 2654435761u + 12345u) {} float f() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s & 0xffffff) / (float)0xffffff; } float r(float a, float b) { return a + (b - a) * f(); } int i(int n) { return std::min(n - 1, (int)(f() * n)); } };

// ------------------------------------------------------------------ types ---
struct S { Vec3 P, N; float a, b, W, H, u, v, edge, d, ao; int seed;
    float la() const { return W >= H ? a : b; }      // along the long side
    float lc() const { return W >= H ? b : a; }      // across it
    float L() const { return W >= H ? W : H; }
    float C() const { return W >= H ? H : W; }
    float border() const { return std::min(std::min(a, W - a), std::min(b, H - b)); } };
struct M { Vec3 c = Vec3(.5f,.5f,.5f); float r = .8f, m = 0, h = 0, ao = 1, alpha = 1; };
typedef std::function<void(const S&, M&)> Paint;
typedef std::function<Vec3(const Vec3&)> Warp;
typedef std::function<Vec3(float,float)> Surf;
typedef std::function<float(float,float)> Disp;

struct Xf {
    Vec3 o = Vec3(0,0,0), x = Vec3(1,0,0), y = Vec3(0,1,0), z = Vec3(0,0,1);
    Vec3 pt(const Vec3& p) const { return o + x*p.x + y*p.y + z*p.z; }
    Vec3 vec(const Vec3& p) const { return x*p.x + y*p.y + z*p.z; }
};
inline Xf operator*(const Xf& a, const Xf& b) { Xf r; r.o = a.pt(b.o); r.x = a.vec(b.x); r.y = a.vec(b.y); r.z = a.vec(b.z); return r; }
inline Xf mv(float x, float y, float z) { Xf r; r.o = Vec3(x,y,z); return r; }
inline Xf mv(const Vec3& p) { Xf r; r.o = p; return r; }
inline Xf rot(const Quat& q) { Xf r; r.x = rotate(q,Vec3(1,0,0)); r.y = rotate(q,Vec3(0,1,0)); r.z = rotate(q,Vec3(0,0,1)); return r; }
inline Xf rx(float a) { return rot(Quat::rotX(a)); }
inline Xf ry(float a) { return rot(Quat::rotY(a)); }
inline Xf rz(float a) { return rot(Quat::rotZ(a)); }
inline Xf mirX() { Xf r; r.x = Vec3(-1,0,0); return r; }
inline Xf mirZ() { Xf r; r.z = Vec3(0,0,-1); return r; }
// local Z up the world's Y: what every lathe on the street wants
inline Xf zUp() { Xf r; r.x = Vec3(1,0,0); r.y = Vec3(0,0,1); r.z = Vec3(0,1,0); return r; }
// local Z along a direction
inline Xf zTo(const Vec3& o, const Vec3& dir) {
    Xf r; r.o = o; r.z = normalize(dir); Vec3 u = std::fabs(r.z.y) < .9f ? Vec3(0,1,0) : Vec3(1,0,0);
    r.x = normalize(cross(u, r.z)); r.y = cross(r.z, r.x); return r;
}

struct Vtx { Vec3 p, n, t; float tw = 1, a = 0, b = 0, u = 0, v = 0, d = 0, edge = 0, sx = 1, sy = 1, ao = 1, shel = 1; };
struct Piece {
    int model = 0; float dens = 1, W = 1, H = 1; bool rot = false, cut = false;
    int maxLod = 2, owner = -1, detail = 1, index = 0; float emis = 0, tint = 0; Vec3 mul = Vec3(1,1,1); float bright = 0;
    std::vector<Vtx> v; std::vector<uint32_t> ix; Paint paint; Disp disp;
    int px = 0, py = 0, pw = 0, ph = 0;
    float ax(const Vtx& q) const { return rot ? q.b : q.a; }
    float ay(const Vtx& q) const { return rot ? q.a : q.b; }
    float AW() const { return rot ? H : W; }
    float AH() const { return rot ? W : H; }
};
struct Ctx {
    int model = 0; float dens = 1; Paint paint; Warp warp; Xf xf; float gstep = 0.10f;
    std::string share; int shareIdx = 0;
    int maxLod = 2, detail = 1; float emis = 0, tint = 0; Vec3 mul = Vec3(1,1,1); bool cut = false;
};
static Ctx G;
static std::vector<Piece> PCS;
static std::map<std::string, int> SHARE;
// Detail level being generated. Every level emits the same pieces in the same
// order with the same unwrap, so the coarse ones reuse the atlas of the fine one.
static int LOD = 0;
static std::vector<uint8_t> ROT0;      // unwrap orientation chosen at level 0
inline int lodDiv(int n, int lo) { return std::max(lo, LOD == 0 ? n : LOD == 1 ? (int)(n/1.8f) : (int)(n/3.8f)); }

struct With { Ctx save; With() : save(G) {} ~With() { std::string k = G.share; int i = G.shareIdx; G = save; G.share = k; G.shareIdx = i; } };
struct Put { Xf save; Put(const Xf& x) : save(G.xf) { G.xf = save * x; } ~Put() { G.xf = save; } };
struct Share { std::string s; int i; Share(const std::string& k) : s(G.share), i(G.shareIdx) { G.share = k; G.shareIdx = 0; } ~Share() { G.share = s; G.shareIdx = i; } };
#define CAT_(a,b) a##b
#define CAT(a,b) CAT_(a,b)
#define PUT(x) Put CAT(put_,__COUNTER__)(x)
#define SHARED(k) Share CAT(sh_,__COUNTER__)(k)
inline std::string S_(const char* n, int i) { char b[64]; snprintf(b,64,"%s%d",n,i); return b; }

inline void finalizePiece(Piece& P) {
    P.index = (int)PCS.size();
    P.model = G.model; P.dens = G.dens; P.paint = G.paint; P.cut = G.cut; P.maxLod = G.maxLod; P.detail = G.detail; P.emis = G.emis; P.tint = G.tint; P.mul = G.mul;
    P.rot = P.H > P.W; if (LOD == 0) ROT0.push_back(P.rot); else if (PCS.size() < ROT0.size()) P.rot = ROT0[PCS.size()] != 0;
    if (!G.share.empty()) {
        std::string key = G.share + "#" + std::to_string(G.shareIdx++);
        auto it = SHARE.find(key);
        if (it == SHARE.end()) SHARE[key] = P.index;
        else { P.owner = it->second; P.rot = PCS[P.owner].rot; if (LOD == 0) ROT0.back() = P.rot; }
    }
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
    for (Vtx& q : P.v) { q.p = G.xf.pt(q.p); q.n = normalizeSafe(G.xf.vec(q.n), Vec3(0,1,0)); }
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
    }
    PCS.push_back(std::move(P));
}

// ------------------------------------------------------------------- grid ---
inline void addGrid(int nu, int nv, float W, float H, bool closedU, const Surf& base, const Disp& disp = Disp(), float sgn = 1.0f, float edgeBand = 0.0f) {
    nu = lodDiv(nu, closedU ? 6 : 1); nv = lodDiv(nv, 1);
    Piece P; P.W = W; P.H = H; P.disp = disp;
    auto nrm = [&](const Surf& f, float u, float v) {
        float eu = 0.25f/nu, ev = 0.25f/nv; eu = std::min(eu, .02f); ev = std::min(ev, .02f);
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
// flat plate, centred, facing +z
inline void addPlate(float w, float h) { addGrid(std::max(1,(int)(w/G.gstep)), std::max(1,(int)(h/G.gstep)), w, h, false, [=](float u, float v) { return Vec3((.5f-u)*w,(v-.5f)*h,0); }, Disp(), -1.f); }
// relief: a plate displaced towards +z by f(x,y) in metres, fine at level 0
inline void addRelief(float w, float h, int nu, int nv, const std::function<float(float,float)>& f) {
    addGrid(nu, nv, w, h, false, [=](float u, float v) { return Vec3((.5f-u)*w,(v-.5f)*h,0); }, [=](float u, float v) { return f((u-.5f)*w,(v-.5f)*h); }, -1.f);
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
    float circ() const {
        float s2 = 0;
        for (int k = 1; k < 8; ++k) { float t = k/8.f, c = 0; Vec3 pr = P(0,t); for (int i = 1; i <= 48; ++i) { Vec3 q = P(i/48.f,t); c += length(q-pr); pr = q; } s2 = std::max(s2,c); }
        return s2;
    }
};
inline void addLoft(const Loft& L, float t0, float t1, float step, const Disp& disp = Disp()) {
    float c = L.circ(), h = L.len*(t1-t0);
    int nu = std::max(12, (int)(c/step)), nv = std::max(2, (int)(h/step));
    float tm = (t0+t1)*.5f;
    Vec3 a = L.P(.5f,tm), b = L.P(.51f,tm), d = L.P(.5f,tm+.01f);
    float sg = dot(cross(b-a,d-a), L.N(.5f,tm)) > 0 ? 1.f : -1.f;
    Surf base = [&](float u, float v) { return L.P(u, lerpf(t0,t1,v)); };
    addGrid(nu, nv, c, h, true, base, disp, sg);
}

// ------------------------------------------------------------ rounded box ---
// faces: bit0 +x, 1 -x, 2 +y, 3 -y, 4 +z, 5 -z
inline void addBox(const Vec3& h, float r, int faces = 63, float puff = 0) {
    r = std::min(r, std::min(h.x, std::min(h.y, h.z))*.999f);
    auto coords = [&](float hh) {
        std::vector<float> c; float in = hh - r; int n = std::max(1, (int)(2*in/(G.gstep*(LOD ? (LOD == 1 ? 1.8f : 4.f) : 1.f))));
        if (LOD == 2) { n = std::max(1, (int)(2*hh/(G.gstep*4))); for (int i = 0; i <= n; ++i) c.push_back(-hh + 2*hh*i/n); return c; }
        if (LOD == 1) { c.push_back(-hh); for (int i = 0; i <= n; ++i) c.push_back(-in + 2*in*i/n); c.push_back(hh); return c; }
        c.push_back(-hh); if (r > .006f) c.push_back(-hh + r*.42f);
        for (int i = 0; i <= n; ++i) c.push_back(-in + 2*in*i/n);
        if (r > .006f) c.push_back(hh - r*.42f);
        c.push_back(hh); return c;
    };
    for (int f = 0; f < 6; ++f) {
        if (!(faces & (1<<f))) continue;
        Vec3 ax, ay, az; float hx, hy, hz;
        switch (f) {
            case 0: ax = Vec3(0,0,1); ay = Vec3(0,1,0); az = Vec3(1,0,0); hx = h.z; hy = h.y; hz = h.x; break;
            case 1: ax = Vec3(0,0,-1); ay = Vec3(0,1,0); az = Vec3(-1,0,0); hx = h.z; hy = h.y; hz = h.x; break;
            case 2: ax = Vec3(1,0,0); ay = Vec3(0,0,1); az = Vec3(0,1,0); hx = h.x; hy = h.z; hz = h.y; break;
            case 3: ax = Vec3(1,0,0); ay = Vec3(0,0,-1); az = Vec3(0,-1,0); hx = h.x; hy = h.z; hz = h.y; break;
            case 4: ax = Vec3(-1,0,0); ay = Vec3(0,1,0); az = Vec3(0,0,1); hx = h.x; hy = h.y; hz = h.z; break;
            default: ax = Vec3(1,0,0); ay = Vec3(0,1,0); az = Vec3(0,0,-1); hx = h.x; hy = h.y; hz = h.z; break;
        }
        std::vector<float> cx = coords(hx), cy = coords(hy);
        Piece P; P.W = 2*hx; P.H = 2*hy; int nu = (int)cx.size()-1, nv = (int)cy.size()-1;
        for (int j = 0; j <= nv; ++j) for (int i = 0; i <= nu; ++i) {
            Vec3 q = ax*cx[i] + ay*cy[j] + az*hz; Vtx v;
            if (LOD == 2) { v.p = q; v.n = az; }
            else {
                Vec3 in(clampf(q.x,-(h.x-r),h.x-r), clampf(q.y,-(h.y-r),h.y-r), clampf(q.z,-(h.z-r),h.z-r));
                Vec3 n = normalizeSafe(q-in, az); v.n = n; v.p = in + n*r;
            }
            float kx = cx[i]/hx, ky = cy[j]/hy;
            if (puff != 0) {
                float g = (1-kx*kx)*(1-ky*ky); v.p = v.p + az*(puff*g);
                v.n = normalize(v.n + (ax*(2*kx*(1-ky*ky)/hx) + ay*(2*ky*(1-kx*kx)/hy))*puff);
            }
            v.a = cx[i]+hx; v.b = cy[j]+hy; v.u = v.a/P.W; v.v = v.b/P.H;
            v.edge = LOD == 2 ? 0.f : saturate((1 - dot(v.n,az))*6);
            P.v.push_back(v);
        }
        for (int j = 0; j < nv; ++j) for (int i = 0; i < nu; ++i) {
            uint32_t a = j*(nu+1)+i, b = a+1, c = a+nu+1, d = c+1;
            for (uint32_t k : { a, b, d, a, d, c }) P.ix.push_back(k);
        }
        finalizePiece(P);
    }
}
inline void box(float cx, float cy, float cz, float hx, float hy, float hz, float r = .004f, int faces = 63, float puff = 0) { PUT(mv(cx,cy,cz)); addBox(Vec3(hx,hy,hz), r, faces, puff); }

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
        int k = std::max(1,(int)std::ceil(ang/((c.r > .03f ? .22f : .5f)*(LOD ? (LOD == 1 ? 2.2f : 4.f) : 1.f))));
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
        if (best < 0) { id.erase(id.begin()); continue; }
        int a = id[(best+m-1)%m], b = id[best], c = id[(best+1)%m]; out.push_back(a); out.push_back(b); out.push_back(c); id.erase(id.begin()+best);
    }
    if (id.size() == 3) { out.push_back(id[0]); out.push_back(id[1]); out.push_back(id[2]); }
    return out;
}
// profile in local XY, extruded along Z by +-half. caps: bit0 +z, bit1 -z
inline void addExtrude(std::vector<P2> prof, float half, float bev, int caps = 3, int segZ = 1) {
    bev = std::min(bev, half*.9f); for (P2& q : prof) q.r = std::max(q.r, bev*1.25f);
    std::vector<PN> o = fillet(prof); int n = (int)o.size(); bev = std::min(bev, half*.9f);
    Piece P; std::vector<float> s(n+1,0);
    for (int i = 0; i < n; ++i) { const PN &a = o[i], &b = o[(i+1)%n]; s[i+1] = s[i]+std::sqrt(sq(a.x-b.x)+sq(a.y-b.y)); }
    P.W = s[n]; P.H = 2*half;
    struct R { float z, in, nz; bool fine; };
    std::vector<R> rows; segZ = LOD == 2 ? 1 : segZ;
    if (LOD < 2) { rows.push_back({-half,bev,-.92f,false}); if (LOD == 0) rows.push_back({-half+bev*.3f,bev*.3f,-.7f,false}); }
    float e = LOD < 2 ? bev : 0;
    for (int k = 0; k <= segZ; ++k) rows.push_back({ -half+e + (2*half-2*e)*k/segZ, 0, 0, true });
    if (LOD < 2) { if (LOD == 0) rows.push_back({half-bev*.3f,bev*.3f,.7f,false}); rows.push_back({half,bev,.92f,false}); }
    for (R& rr : rows) for (int i = 0; i <= n; ++i) {
        const PN& q = o[i%n]; Vtx v; v.p = Vec3(q.x-q.nx*rr.in, q.y-q.ny*rr.in, rr.z);
        float k = std::sqrt(std::max(0.f,1-rr.nz*rr.nz)); v.n = Vec3(q.nx*k,q.ny*k,rr.nz);
        v.a = s[i]; v.b = rr.z+half; v.u = v.a/P.W; v.v = v.b/P.H; v.edge = rr.fine ? ((&rr == &rows[0] || rr.z <= -half+e+1e-5f || rr.z >= half-e-1e-5f) ? .35f : 0.f) : 1.f;
        P.v.push_back(v);
    }
    for (int j = 0; j+1 < (int)rows.size(); ++j) for (int i = 0; i < n; ++i) {
        if (s[i+1]-s[i] < 1e-7f) continue;
        uint32_t a = j*(n+1)+i, b = a+1, c = a+n+1, d = c+1; for (uint32_t k : {a,b,d,a,d,c}) P.ix.push_back(k);
    }
    finalizePiece(P);
    float cb = LOD < 2 ? bev : 0;
    std::vector<PN> in = o; for (PN& q : in) { q.x -= q.nx*cb; q.y -= q.ny*cb; }
    std::vector<uint32_t> tri = earclip(in);
    float x0=1e9f,x1=-1e9f,y0=1e9f,y1=-1e9f; for (PN& q : in) { x0=std::min(x0,q.x); x1=std::max(x1,q.x); y0=std::min(y0,q.y); y1=std::max(y1,q.y); }
    for (int c = 0; c < 2; ++c) {
        if (!(caps & (1<<c))) continue;
        Piece C; C.W = x1-x0; C.H = y1-y0;
        for (PN& q : in) { Vtx v; v.p = Vec3(q.x,q.y,c ? -half : half); v.n = Vec3(0,0,c ? -1.f : 1.f); v.a = c ? q.x-x0 : x1-q.x; v.b = q.y-y0; v.u = v.a/C.W; v.v = v.b/C.H; v.edge = 0; C.v.push_back(v); }
        C.ix = tri; finalizePiece(C);
    }
}

// ----------------------------------------------------------------- lathe ---
// profile of (z, r) revolved round local Z. arc: part of the turn
// drop the points of a profile a coarse level would not show
inline std::vector<std::pair<float,float>> thin(const std::vector<std::pair<float,float>>& p) {
    if (LOD == 0 || p.size() < 3) return p; float eps = LOD == 1 ? .0025f : .010f; float mx = 0; for (auto& q : p) mx = std::max(mx, std::fabs(q.second)); eps = std::min(eps, mx*.22f);
    std::vector<uint8_t> keep(p.size(), 0); keep.front() = keep.back() = 1; std::vector<std::pair<int,int>> st; st.push_back({0,(int)p.size()-1});
    while (!st.empty()) { auto r = st.back(); st.pop_back(); float best = 0; int bi = -1; float ax = p[r.first].first, ay = p[r.first].second, bx = p[r.second].first-ax, by = p[r.second].second-ay, l2 = bx*bx+by*by;
        for (int i = r.first+1; i < r.second; ++i) { float px = p[i].first-ax, py = p[i].second-ay, u = l2 > 0 ? saturate((px*bx+py*by)/l2) : 0; float d = std::sqrt(sq(px-bx*u)+sq(py-by*u)); if (d > best) { best = d; bi = i; } }
        if (bi >= 0 && best > eps) { keep[bi] = 1; st.push_back({r.first,bi}); st.push_back({bi,r.second}); } }
    std::vector<std::pair<float,float>> o; for (size_t i = 0; i < p.size(); ++i) if (keep[i]) o.push_back(p[i]); return o;
}
inline void addLathe(const std::vector<std::pair<float,float>>& pr0, int segs = 20, float arc = 1.f, float smooth = .72f) {
    auto pr = thin(pr0); segs = lodDiv(segs, 6);
    Piece P; float mr = 0, len = 0; for (auto& q : pr) mr = std::max(mr,q.second);
    struct R { float z, r, nz, nr, s, e; }; std::vector<R> rows;
    for (size_t i = 0; i+1 < pr.size(); ++i) {
        float dz = pr[i+1].first-pr[i].first, dr = pr[i+1].second-pr[i].second, l = std::sqrt(dz*dz+dr*dr); if (l < 1e-7f) continue;
        rows.push_back({pr[i].first,pr[i].second,-dr/l,dz/l,len,1}); len += l; rows.push_back({pr[i+1].first,pr[i+1].second,-dr/l,dz/l,len,1});
    }
    for (size_t i = 1; i+1 < rows.size(); i += 2) {
        float c = rows[i].nz*rows[i+1].nz+rows[i].nr*rows[i+1].nr;
        if (c > smooth) { float nz = rows[i].nz+rows[i+1].nz, nr = rows[i].nr+rows[i+1].nr, l = std::sqrt(nz*nz+nr*nr); rows[i].nz=rows[i+1].nz=nz/l; rows[i].nr=rows[i+1].nr=nr/l; rows[i].e=rows[i+1].e=.2f; }
    }
    P.W = 2*kPi*mr*arc; P.H = len;
    for (R& r : rows) for (int i = 0; i <= segs; ++i) {
        float u = (float)i/segs, a = 2*kPi*u*arc; Vtx v; v.p = Vec3(std::cos(a)*r.r,std::sin(a)*r.r,r.z); v.n = Vec3(std::cos(a)*r.nr,std::sin(a)*r.nr,r.nz);
        v.a = u*P.W; v.b = r.s; v.u = u; v.v = r.s/len; v.edge = r.e*.6f; P.v.push_back(v);
    }
    for (size_t j = 0; j+1 < rows.size(); ++j) {
        if (rows[j+1].s-rows[j].s < 1e-7f) continue;
        for (int i = 0; i < segs; ++i) { uint32_t a = (uint32_t)j*(segs+1)+i, b = a+1, c = a+segs+1, d = c+1; for (uint32_t k : {a,b,d,a,d,c}) P.ix.push_back(k); }
    }
    finalizePiece(P);
}
typedef std::vector<std::pair<float,float>> Prof;
// Catmull-Rom through the points of a profile
inline Prof curve(const Prof& p, int sub) {
    Prof o; int n = (int)p.size(); if (LOD == 2) return p; if (LOD == 1) sub = std::max(1, sub/2);
    for (int i = 0; i+1 < n; ++i) { auto &a = p[std::max(0,i-1)], &b = p[i], &c = p[i+1], &d = p[std::min(n-1,i+2)];
        for (int k = 0; k < sub; ++k) { float t = (float)k/sub; o.push_back({ Loft::cr(a.first,b.first,c.first,d.first,t), std::max(0.f,Loft::cr(a.second,b.second,c.second,d.second,t)) }); } }
    o.push_back(p.back()); return o;
}

// ----------------------------------------------------------------- sweep ---
// rounded rectangle swept along a path; `out` points to the outer side
inline void addSweep(const std::vector<Vec3>& pts, const std::vector<Vec3>& out, float hw, float ht, bool closed, float step = .03f, float rnd = -1, const std::function<float(float)>& scale = nullptr) {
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
    int rows = std::max(segN == 1 ? 1 : 2,lodDiv((int)(L/step),segN == 1 ? 1 : 2)); Piece P; P.W = ss[m]; P.H = L;
    for (int j = 0; j <= rows; ++j) {
        Vec3 p,o,t; ev(L*j/rows,p,o,t); float sc = scale ? scale((float)j/rows) : 1.f;
        Vec3 x = normalizeSafe(cross(o,t),Vec3(1,0,0)); Vec3 y = normalizeSafe(cross(t,x),o); if (dot(y,o)<0) y = y*-1.f;
        for (int i = 0; i <= m; ++i) {
            const PN& q = sec[i%m]; Vtx v; v.p = p+x*(q.x*sc)+y*(q.y*sc); v.n = normalize(x*q.nx+y*q.ny);
            v.a = ss[i]; v.b = L*j/rows; v.u = v.a/P.W; v.v = v.b/L; v.edge = (std::fabs(q.nx*q.ny)>.05f)?1.f:0.f; P.v.push_back(v);
        }
    }
    for (int j = 0; j < rows; ++j) for (int i = 0; i < m; ++i) {
        if (ss[i+1]-ss[i]<1e-7f) continue;
        uint32_t a=j*(m+1)+i,b=a+1,c=a+m+1,d=c+1; for (uint32_t k:{a,b,d,a,d,c}) P.ix.push_back(k);
    }
    finalizePiece(P);
}
// round tube through points, few sides: wires, spokes, rails
inline void addTube(const std::vector<Vec3>& pts, float r, int sides = 10, bool closed = false, float step = .04f, bool smoothPath = true, const std::function<float(float)>& scale = nullptr) {
    int n = (int)pts.size(), segN = closed ? n : n-1; float L = 0; std::vector<float> cum(1,0);
    for (int i = 0; i < segN; ++i) { L += length(pts[(i+1)%n]-pts[i]); cum.push_back(L); }
    sides = LOD == 0 ? sides : LOD == 1 ? std::max(5,(int)(sides*.6f)) : std::max(3,(int)(sides*.4f));
    auto idx = [&](int i) { return closed ? ((i%n)+n)%n : std::max(0,std::min(n-1,i)); };
    std::vector<Vec3> c; std::vector<float> sAt;
    if (!smoothPath || segN == 1) { for (int i = 0; i < segN+1; ++i) { c.push_back(pts[idx(i)]); sAt.push_back(cum[i]); } }
    else {
        int rows = std::max(2, lodDiv((int)(L/step), 2)); rows = std::max(rows, LOD == 2 ? 2 : segN);
        for (int j = 0; j <= rows; ++j) { float s = L*j/rows; int i = 0; while (i+1 < segN && cum[i+1] < s) ++i; float k = (s-cum[i])/std::max(1e-6f,cum[i+1]-cum[i]);
            const Vec3 &a=pts[idx(i-1)],&b=pts[idx(i)],&d=pts[idx(i+1)],&e=pts[idx(i+2)];
            c.push_back(Vec3(Loft::cr(a.x,b.x,d.x,e.x,k),Loft::cr(a.y,b.y,d.y,e.y,k),Loft::cr(a.z,b.z,d.z,e.z,k))); sAt.push_back(s); }
    }
    int rows = (int)c.size()-1; Piece P; P.W = 2*kPi*r; P.H = L; Vec3 x(0,0,0);
    for (int j = 0; j <= rows; ++j) {
        Vec3 t = closed ? c[j == rows ? 1 : j+1]-c[j == 0 ? rows-1 : j-1] : c[std::min(rows,j+1)]-c[std::max(0,j-1)]; t = normalizeSafe(t,Vec3(0,1,0));
        if (j == 0) x = normalize(std::fabs(t.y)<.9f?cross(t,Vec3(0,1,0)):cross(t,Vec3(1,0,0))); else x = normalizeSafe(x-t*dot(x,t),x);
        Vec3 y = cross(t,x); float rr = r*(scale ? scale((float)j/rows) : 1.f);
        for (int i = 0; i <= sides; ++i) { float a = 2*kPi*i/sides; Vec3 d = x*std::cos(a)+y*std::sin(a); Vtx v; v.p = c[j]+d*rr; v.n = d; v.u = (float)i/sides; v.a = v.u*P.W; v.b = sAt[j]; v.v = v.b/L; P.v.push_back(v); }
    }
    for (int j = 0; j < rows; ++j) for (int i = 0; i < sides; ++i) { uint32_t a=j*(sides+1)+i,b=a+1,cc=a+sides+1,d=cc+1; for (uint32_t k:{a,b,d,a,d,cc}) P.ix.push_back(k); }
    finalizePiece(P);
}
inline void bar(const Vec3& a, const Vec3& b, float r, int sides = 8) { addTube({a,b}, r, sides, false, 1.f, false); }
// square bar between two points
inline void flat4(const Vec3& a, const Vec3& b, const Vec3& out, float hw, float ht, float rnd = .002f) { addSweep({a,b},{out,out},hw,ht,false,1.f,rnd); }
// disc / bolt head, facing local +z
inline void bolt(const Vec3& at, const Vec3& dir, float r, float h, int segs = 8) { PUT(zTo(at,dir)); addLathe({{0,r},{h*.6f,r},{h,r*.72f},{h,0}}, segs); }
inline void hexBolt(const Vec3& at, const Vec3& dir, float r, float h) { PUT(zTo(at,dir)); std::vector<P2> p; for (int i = 0; i < 6; ++i) p.push_back({r*std::cos(i*kPi/3),r*std::sin(i*kPi/3),0}); addExtrude(p,h,.0015f,1); }
inline std::vector<P2> ngon(int n, float r, float fil = 0, float ph = 0) { std::vector<P2> p; for (int i = 0; i < n; ++i) { float a = ph+2*kPi*i/n; p.push_back({r*std::cos(a),r*std::sin(a),fil}); } return p; }
inline std::vector<P2> rrect(float hx, float hy, float r) { return { {-hx,-hy,r},{hx,-hy,r},{hx,hy,r},{-hx,hy,r} }; }
// quad card (two sided when asked), centred, facing +z
inline void addCard(float w, float h, bool both = true) {
    for (int s = 0; s < (both ? 2 : 1); ++s) {
        Piece P; P.W = w; P.H = h;
        for (int j = 0; j < 2; ++j) for (int i = 0; i < 2; ++i) { Vtx v; v.p = Vec3((s?1.f:-1.f)*(i-.5f)*w,(j-.5f)*h,0); v.n = Vec3(0,0,s?-1.f:1.f); v.a = i*w; v.b = j*h; v.u = (float)i; v.v = (float)j; P.v.push_back(v); }
        P.ix = {0,1,3,0,3,2}; finalizePiece(P);
    }
}
