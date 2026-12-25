// core.h - noise, pieces and weights of the people generator.
// Grown out of tools/soldier/core.h; what is new is that a piece knows which
// atlas slice and palette region it lives in, may share its rectangle with a
// mirrored twin, and may be a hair card. The plain solids (loft, box, extrude,
// lathe, sweep) are in solids.h.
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
#include "../../src/anim/Skeleton.h"
#include "../../src/game/PeopleFormat.h"
using namespace pm;
static const float kPi = 3.14159265f;
static HumanRig RIG;

static int NT = std::max(1u, std::thread::hardware_concurrency());
template <class F> void par(int n, F f) {
    std::atomic<int> k(0); std::vector<std::thread> t;
    for (int i = 0; i < NT; ++i) t.emplace_back([&] { for (;;) { int j = k++; if (j >= n) break; f(j); } });
    for (auto& x : t) x.join();
}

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
inline float gauss(float x, float s) { return std::exp(-sq(x/s)); }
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
inline float worleyD(const Vec3& p, float* id = nullptr) {  // distance to the cell centre
    int x = (int)std::floor(p.x), y = (int)std::floor(p.y), z = (int)std::floor(p.z);
    float d1 = 9; float best = 0;
    for (int k = -1; k <= 1; ++k) for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) {
        int a = x+i, b = y+j, c = z+k;
        Vec3 q(a + hf(a,b,c), b + hf(a+57,b,c), c + hf(a,b+91,c));
        float d = length(q - p); if (d < d1) { d1 = d; best = hf(a+13,b+7,c+3); }
    }
    if (id) *id = best;
    return d1;
}
struct Rng {
    uint32_t s;
    Rng(uint32_t x) : s(x*2654435761u + 12345u) { if (!s) s = 1; }
    uint32_t u() { s ^= s<<13; s ^= s>>17; s ^= s<<5; return s; }
    float f() { return (u()>>8)/16777216.f; }
    float r(float a, float b) { return a+(b-a)*f(); }
    float n() { return (f()+f()+f()-1.5f)*1.1547f; }
};

// ------------------------------------------------------------------ types ---
struct BW { int b[4] = {0,0,0,0}; float w[4] = {1,0,0,0}; };
inline BW mixBW(const BW& A, const BW& B, float t) {
    float w[32] = {};
    for (int i = 0; i < 4; ++i) { w[A.b[i]] += A.w[i]*(1-t); w[B.b[i]] += B.w[i]*t; }
    BW o; float s = 0;
    for (int k = 0; k < 4; ++k) {
        int m = 0; for (int i = 1; i < 26; ++i) if (w[i] > w[m]) m = i;
        o.b[k] = w[m] > 1e-4f ? m : 0; o.w[k] = std::max(0.f, w[m]); s += o.w[k]; w[m] = -1;
    }
    for (float& x : o.w) x /= std::max(s, 1e-6f);
    return o;
}
// S: surface sample handed to a paint. a,b metres along the piece, u,v 0..1.
struct S { Vec3 P, N; float a, b, W, H, u, v, edge, d, ao; };
// M: c is a MULTIPLIER on the palette colour (1 = the colour itself) unless the
// region is prDirect, where it is the colour. mask: secondary colour, or cover.
struct M { Vec3 c = Vec3(1,1,1); float r = .8f, h = 0, ao = 1, mask = 0; };
typedef std::function<void(const S&, M&)> Paint;
typedef std::function<BW(const Vec3&)> Wfn;
typedef std::function<Vec3(const Vec3&)> Warp;
typedef std::function<Vec3(float,float)> Surf;
typedef std::function<float(float,float)> Disp;

struct Vtx {
    Vec3 p, n, t; float tw = 1, a = 0, b = 0, u = 0, v = 0, d = 0, edge = 0, sx = 1, sy = 1, ao = 1;
    BW w; uint8_t an[4] = {0,0,0,0};
};
struct Piece {
    int slice = 0, region = prTopA, cls = pcCotton, group = 1, share = -1;
    bool card = false, rot = false;
    float dens = 1, W = 1, H = 1, aoDist = .12f;
    std::vector<Vtx> v; std::vector<uint32_t> ix; Paint paint; Disp disp;
    int px = 0, py = 0, pw = 0, ph = 0;
    float ax(const Vtx& q) const { return rot ? q.b : q.a; }
    float ay(const Vtx& q) const { return rot ? q.a : q.b; }
    float AW() const { return rot ? H : W; }
    float AH() const { return rot ? W : H; }
};
struct Ctx {
    int slice = 0, region = prTopA, cls = pcCotton, group = 1; float dens = 1;
    Paint paint; Wfn w; Warp warp; float gstep = 0.016f;
    bool mirror = false, card = false, keepW = false; int share = -1; float an[4] = {0,0,0,0}; float aoDist = .12f;
};
static Ctx G;
static std::vector<Piece> PCS;          // pieces of the part being built
static int LOD = 0;
static std::vector<uint8_t> ROT0;       // unwrap orientation chosen at level 0, per part
inline int lodDiv(int n, int lo) { return std::max(lo, LOD == 0 ? n : LOD == 1 ? (int)(n/1.9f) : (int)(n/4.2f)); }
struct With { Ctx save; With() : save(G) {} ~With() { G = save; } };

inline Warp frame(const Vec3& o, const Vec3& x, const Vec3& y, const Vec3& z) {
    return [=](const Vec3& p) { return o + x * p.x + y * p.y + z * p.z; };
}
inline Warp at(const Vec3& o) { return frame(o, Vec3(1,0,0), Vec3(0,1,0), Vec3(0,0,1)); }
inline Warp atRot(const Vec3& o, float rx, float ry, float rz) {
    Quat q = Quat::rotY(ry) * Quat::rotX(rx) * Quat::rotZ(rz);
    return frame(o, rotate(q, Vec3(1,0,0)), rotate(q, Vec3(0,1,0)), rotate(q, Vec3(0,0,1)));
}
inline Warp comp(const Warp& outer, const Warp& inner) { return [=](const Vec3& p) { return outer(inner(p)); }; }

inline void tangents(Piece& P) {
    std::vector<Vec3> T(P.v.size()), B(P.v.size()); std::vector<float> c(P.v.size(), 0);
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
}
inline void finalizePiece(Piece& P) {
    P.slice = G.slice; P.region = G.region; P.cls = G.cls; P.group = G.group; P.dens = G.dens;
    P.paint = G.paint; P.share = G.share; P.card = G.card; P.aoDist = G.aoDist;
    P.rot = P.H > P.W;
    if (LOD == 0) ROT0.push_back(P.rot); else if (PCS.size() < ROT0.size()) P.rot = ROT0[PCS.size()] != 0;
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
    if (G.mirror) for (Vtx& q : P.v) { q.p.x = -q.p.x; q.n.x = -q.n.x; }
    tangents(P);
    for (Vtx& q : P.v) {
        if (G.w && !G.keepW) q.w = G.w(q.p);
        for (int j = 0; j < 4; ++j) if (!q.an[j]) q.an[j] = (uint8_t)clampf(G.an[j]*255+.5f,0,255);
    }
    PCS.push_back(std::move(P));
}

#include "solids.h"

// --------------------------------------------------------------- weights ---
inline Wfn rigid(int b) { return [=](const Vec3&) { BW w; w.b[0] = b; return w; }; }
struct CJ { int bone; float y, hw; };
inline BW chainAt(const std::vector<CJ>& c, float y, bool down) {
    float w[8] = {}; int n = (int)c.size(); w[0] = 1;
    for (int k = 1; k < n; ++k) {
        float t = down ? sst(c[k].y+c[k].hw, c[k].y-c[k].hw, y) : sst(c[k].y-c[k].hw, c[k].y+c[k].hw, y);
        for (int j = 0; j < k; ++j) w[j] *= 1-t;
        w[k] = t;
    }
    BW o; float s = 0;
    for (int k = 0; k < 4; ++k) {
        int m = 0; for (int i = 1; i < n; ++i) if (w[i] > w[m]) m = i;
        o.b[k] = w[m] > 1e-4f ? c[m].bone : 0; o.w[k] = std::max(0.f, w[m]); s += o.w[k]; w[m] = -1;
    }
    for (float& x : o.w) x /= s;
    return o;
}
inline Wfn chain(std::vector<CJ> c, bool down) { return [=](const Vec3& p) { return chainAt(c, p.y, down); }; }
inline Wfn wTorso() { return chain({{RIG.pelvis,0,0},{RIG.spine1,1.10f,.07f},{RIG.spine2,1.22f,.07f},{RIG.chest,1.34f,.07f},{RIG.neck,1.535f,.03f}}, false); }
inline Wfn wArm(int i) { return chain({{RIG.clav[i],0,0},{RIG.upperarm[i],1.475f,.065f},{RIG.lowerarm[i],1.17f,.055f},{RIG.hand[i],.920f,.030f}}, true); }
inline Wfn wLeg(int i) { return chain({{RIG.pelvis,0,0},{RIG.thigh[i],.925f,.075f},{RIG.calf[i],.50f,.06f},{RIG.foot[i],.115f,.035f}}, true); }
inline Wfn wBoot(int i) {
    return [=](const Vec3& p) {
        BW w; float a = sst(.085f,.175f,p.y), t = sst(.095f,.145f,p.z)*(1-a);
        w.b[0]=RIG.foot[i]; w.b[1]=RIG.calf[i]; w.b[2]=RIG.toe[i]; w.w[1]=a; w.w[2]=t; w.w[0]=1-a-t; return w;
    };
}

// --------------------------------------------------------- shared painting ---
inline void stitch(float d, float s, M& m, float light = 1.25f, float pitch = .0052f) {
    float w = 1 - sst(.0007f,.0014f,std::fabs(d));
    float dash = sst(.0f,.12f,fr(s/pitch)) * (1 - sst(.62f,.74f,fr(s/pitch)));
    m.h += w*(dash*.0007f - .0004f); m.c = m.c*lerpf(1, light, w*dash*.75f); m.c = m.c*(1 - .30f*w*(1-dash));
}
inline void seam(float d, M& m, float depth = .0012f) {
    float w = std::exp(-sq(d/.0012f)); m.h -= depth*w; m.c = m.c*(1 - .35f*w); m.ao *= 1 - .4f*w;
    m.h += .0006f*std::exp(-sq((std::fabs(d)-.004f)/.0024f));
}
inline float foldWave(const Vec3& P, const Vec3& dir, float wl, float seed, float warp = 1.5f) {
    float ph = dot(P,dir)*2*kPi/wl + warp*2.2f*fbm(P*8.5f + Vec3(seed,seed*.7f,-seed),3);
    float s = .5f+.5f*std::sin(ph); return std::pow(s,1.7f)-.38f;
}
