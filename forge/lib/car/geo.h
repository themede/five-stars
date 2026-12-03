// From tools/city_cars of the city sessions (wip/city-sessions, 1 December), our own code;
// moved into the forge unchanged except for namespace cc.
// geo.h - geometry core of the car generator.
//
// A car body is an IMPLICIT surface: a handful of height fields (side, top, nose,
// tail, floor, greenhouse) joined with rounded maxima and minima. It is sampled
// into a fine triangle mesh, cut along the shut lines, thinned to a target error
// and given rolled edges. Normals always come from the implicit, never from the
// triangles, so a highlight runs along the flank the way the surface does.
#pragma once
#include <cstdio>
#include <cmath>
#include <vector>
#include <string>
#include <functional>
#include <algorithm>
#include <atomic>
#include <thread>
#include <queue>
#include <unordered_map>
#include <cstring>
#include "../../../src/core/Math.h"
using namespace pm;
namespace cc {
static const float kPi = 3.14159265f;

inline int threads() { static int n = std::max(1u, std::thread::hardware_concurrency()); return n; }
template <class F> void par(int n, F f) {
    std::atomic<int> k(0); std::vector<std::thread> t;
    for (int i = 0; i < std::min(threads(), n); ++i) t.emplace_back([&] { for (;;) { int j = k++; if (j >= n) break; f(j); } });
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

// ---------------------------------------------------------- smooth set ops ---
inline float smax(float a, float b, float k) { if (k < 1e-6f) return std::max(a, b); float h = std::max(k - std::fabs(a-b), 0.f)/k; return std::max(a,b) + h*h*h*k*(1/6.f); }
inline float smin(float a, float b, float k) { return -smax(-a, -b, k); }

// ------------------------------------------------------------------ curves ---
struct V2 { float x = 0, y = 0; V2() {} V2(float a, float b) : x(a), y(b) {} };
inline V2 operator+(V2 a, V2 b) { return V2(a.x+b.x, a.y+b.y); }
inline V2 operator-(V2 a, V2 b) { return V2(a.x-b.x, a.y-b.y); }
inline V2 operator*(V2 a, float s) { return V2(a.x*s, a.y*s); }
inline float dot2(V2 a, V2 b) { return a.x*b.x + a.y*b.y; }
inline float len2(V2 a) { return std::sqrt(dot2(a,a)); }

// y(x) as a clamped cubic B-spline over the given control points. It does not
// pass through the inner points - it is pulled by them - which is exactly what
// makes it free of the ripples an interpolating spline puts into a highlight.
struct Curve {
    std::vector<float> t; float x0 = 0, x1 = 1; bool flat = true; float c = 0;
    Curve() {}
    Curve(float v) : flat(true), c(v) {}
    Curve(std::vector<V2> k) { build(std::move(k)); }
    Curve(std::initializer_list<V2> k) { build(std::vector<V2>(k)); }
    void build(std::vector<V2> k) {
        flat = false; std::sort(k.begin(), k.end(), [](const V2& a, const V2& b) { return a.x < b.x; });
        if (k.size() == 1) { flat = true; c = k[0].y; return; }
        x0 = k.front().x; x1 = k.back().x;
        std::vector<V2> p; p.push_back(k[0]); p.push_back(k[0]);
        for (V2 q : k) p.push_back(q);
        p.push_back(k.back()); p.push_back(k.back());
        std::vector<V2> d; int ns = (int)p.size()-3;
        for (int s = 0; s < ns; ++s) for (int j = 0; j < 64; ++j) {
            float u = j/64.f, b0 = (1-u)*(1-u)*(1-u)/6, b1 = (3*u*u*u-6*u*u+4)/6, b2 = (-3*u*u*u+3*u*u+3*u+1)/6, b3 = u*u*u/6;
            d.push_back(p[s]*b0 + p[s+1]*b1 + p[s+2]*b2 + p[s+3]*b3);
        }
        d.push_back(k.back());
        const int N = 640; t.resize(N+1); size_t j = 0;
        for (int i = 0; i <= N; ++i) {
            float x = x0 + (x1-x0)*i/N; while (j+2 < d.size() && d[j+1].x < x) ++j;
            float w = saturate((x-d[j].x)/std::max(1e-6f, d[j+1].x-d[j].x)); t[i] = lerpf(d[j].y, d[j+1].y, w);
        }
        // the lookup is resampled from a polyline; one pass of smoothing takes
        // the last of its corners out
        for (int it = 0; it < 2; ++it) { std::vector<float> s = t; for (int i = 1; i < N; ++i) s[i] = .25f*t[i-1]+.5f*t[i]+.25f*t[i+1]; t = s; }
    }
    float operator()(float x) const {
        if (flat) return c;
        const int N = (int)t.size()-1; float f = (x-x0)/(x1-x0)*N;
        if (f <= 0) return t[0] + (t[1]-t[0])*std::max(f, -4.f)*0.f; if (f >= N) return t[N];
        int i = std::min(N-1, (int)f); float u = f-i;
        float a = t[std::max(0,i-1)], b = t[i], cc = t[i+1], dd = t[std::min(N,i+2)], m1 = (cc-a)*.5f, m2 = (dd-b)*.5f;
        float u2 = u*u, u3 = u2*u; return (2*u3-3*u2+1)*b + (u3-2*u2+u)*m1 + (-2*u3+3*u2)*cc + (u3-u2)*m2;
    }
};

// A closed outline in one of the views, from points with fillet radii. Signed
// distance, negative inside.
struct P3 { float x, y, r; P3(float a = 0, float b = 0, float c = 0) : x(a), y(b), r(c) {} };
struct Shape {
    std::vector<V2> p; V2 lo, hi;
    Shape() {}
    Shape(const std::vector<P3>& k) { set(k); }
    void finish() { lo = V2(1e9f,1e9f); hi = V2(-1e9f,-1e9f); for (V2 q : p) { lo.x = std::min(lo.x,q.x); lo.y = std::min(lo.y,q.y); hi.x = std::max(hi.x,q.x); hi.y = std::max(hi.y,q.y); } }
    void set(const std::vector<P3>& k) {
        p.clear(); int n = (int)k.size();
        for (int i = 0; i < n; ++i) {
            V2 a(k[(i+n-1)%n].x,k[(i+n-1)%n].y), b(k[i].x,k[i].y), c(k[(i+1)%n].x,k[(i+1)%n].y);
            V2 d1 = a-b, d2 = c-b; float l1 = len2(d1), l2 = len2(d2); if (l1 < 1e-6f || l2 < 1e-6f) { p.push_back(b); continue; }
            d1 = d1*(1/l1); d2 = d2*(1/l2); float cs = clampf(dot2(d1,d2),-1,1), ang = std::acos(cs);
            float d = k[i].r/std::max(1e-4f, std::tan(ang*.5f)); d = std::min(d, std::min(l1,l2)*.49f);
            if (k[i].r <= 0 || d < 1e-5f) { p.push_back(b); continue; }
            V2 s = b+d1*d, e = b+d2*d; int m = std::max(2, (int)std::ceil((kPi-ang)/.12f));
            float hw = std::cos(std::max(.02f,(kPi-ang)*.5f));      // rational quadratic: a true arc
            for (int j = 0; j <= m; ++j) { float u = (float)j/m, b0 = (1-u)*(1-u), b1 = 2*u*(1-u)*hw, b2 = u*u, w = b0+b1+b2; p.push_back((s*b0+b*b1+e*b2)*(1/w)); }
        }
        finish();
    }
    // closed smooth loop through the points
    static Shape smooth(const std::vector<V2>& k, int sub = 10) {
        Shape s; int n = (int)k.size();
        for (int i = 0; i < n; ++i) { V2 a = k[(i+n-1)%n], b = k[i], c = k[(i+1)%n], d = k[(i+2)%n];
            for (int j = 0; j < sub; ++j) { float u = (float)j/sub, u2 = u*u, u3 = u2*u; s.p.push_back(b*(2*u3-3*u2+1) + (c-a)*(.5f*(u3-2*u2+u)) + c*(-2*u3+3*u2) + (d-b)*(.5f*(u3-u2))); } }
        s.finish(); return s;
    }
    static Shape circle(float x, float y, float r, int n = 72) { Shape s; for (int i = 0; i < n; ++i) { float a = 2*kPi*i/n; s.p.push_back(V2(x+r*std::cos(a), y+r*std::sin(a))); } s.finish(); return s; }
    static Shape rect(float x0, float y0, float x1, float y1, float r) { return Shape({ P3(x0,y0,r), P3(x1,y0,r), P3(x1,y1,r), P3(x0,y1,r) }); }
    float operator()(float x, float y) const {
        V2 q(x,y); float ox = std::max(std::max(lo.x-x, x-hi.x),0.f), oy = std::max(std::max(lo.y-y, y-hi.y),0.f);
        if (ox*ox+oy*oy > .09f) return std::sqrt(ox*ox+oy*oy);
        float best = 1e9f; bool in = false; size_t n = p.size();
        for (size_t i = 0, j = n-1; i < n; j = i++) {
            V2 a = p[j], b = p[i], e = b-a, w = q-a; float h = saturate(dot2(w,e)/std::max(1e-12f,dot2(e,e))); V2 d = w-e*h; best = std::min(best, dot2(d,d));
            if (((a.y > y) != (b.y > y)) && (x < (b.x-a.x)*(y-a.y)/(b.y-a.y)+a.x)) in = !in;
        }
        return in ? -std::sqrt(best) : std::sqrt(best);
    }
    Shape grown(float g) const {       // offset outline by moving points along normals
        Shape s; size_t n = p.size(); float area = 0; for (size_t i = 0; i < n; ++i) { V2 a = p[i], b = p[(i+1)%n]; area += a.x*b.y-b.x*a.y; } float sg = area > 0 ? 1.f : -1.f;
        for (size_t i = 0; i < n; ++i) { V2 a = p[(i+n-1)%n], c = p[(i+1)%n], t = c-a; float l = len2(t); if (l < 1e-7f) continue; V2 nn(t.y/l*sg, -t.x/l*sg); s.p.push_back(p[i]+nn*g); }
        s.finish(); return s;
    }
};

// ------------------------------------------------------------------- mesh ---
enum Mat : uint8_t {
    M_PAINT = 0, M_PAINT2, M_PLASTIC, M_GLOSS, M_CHROME, M_ALLOY, M_RUBBER, M_ATLAS, M_CARBON, M_DISC,
    M_CALIPER, M_MIRROR, M_REFLECT, M_HEADBULB, M_TAILBULB, M_INDBULB, M_REVBULB, M_UNDER, M_SOFT, M_SEAT,
    M_STEEL, M_PLATE, M_LINING, M_MESHGRILLE, M_TYRE, M_DECAL, M_SEAT2, M_BLACKHOLE, M_PERSON,
    M_GLASS = 40, M_LENS, M_LENSRED, M_LENSAMBER
};
// what makes a vertex glow: function in the low bits, the side above them
enum Lamp : uint8_t { L_NONE = 0, L_HEAD = 1, L_DRL = 2, L_TAIL = 3, L_BRAKE = 4, L_IND = 5, L_REV = 6, L_TAILBRAKE = 7, L_ROOF = 8, L_BEACON = 9, L_PLATELIGHT = 10, L_LEFT = 32, L_RIGHT = 64, L_REAR = 128 };

struct MV { Vec3 p, n; float u = 0, v = 0; Vec3 t = Vec3(0,0,0); float tw = 1; float ao = 1; uint8_t mat = 0, lamp = 0; };
struct Mesh {
    std::vector<MV> v; std::vector<uint32_t> i;
    void add(const Mesh& m) { uint32_t b = (uint32_t)v.size(); v.insert(v.end(), m.v.begin(), m.v.end()); i.reserve(i.size()+m.i.size()); for (uint32_t k : m.i) i.push_back(b+k); }
    void mat(uint8_t k) { for (MV& q : v) q.mat = k; }
    void lamp(uint8_t k) { for (MV& q : v) q.lamp = k; }
    bool empty() const { return i.empty(); }
    void move(const Vec3& d) { for (MV& q : v) q.p = q.p + d; }
    void rot(const Quat& r, const Vec3& c = Vec3(0,0,0)) { for (MV& q : v) { q.p = c + rotate(r, q.p - c); q.n = rotate(r, q.n); q.t = rotate(r, q.t); } }
    void scale(const Vec3& s) { for (MV& q : v) { q.p = Vec3(q.p.x*s.x, q.p.y*s.y, q.p.z*s.z); q.n = normalizeSafe(Vec3(q.n.x/s.x, q.n.y/s.y, q.n.z/s.z), q.n); } if (s.x*s.y*s.z < 0) flip(false); }
    void flip(bool normals = true) { for (size_t k = 0; k+2 < i.size(); k += 3) std::swap(i[k+1], i[k+2]); if (normals) for (MV& q : v) q.n = q.n*-1.f; }
    Mesh mirrored() const { Mesh m = *this; for (MV& q : m.v) { q.p.x = -q.p.x; q.n.x = -q.n.x; q.t.x = -q.t.x; q.tw = -q.tw; if (q.lamp & (L_LEFT|L_RIGHT)) q.lamp ^= (L_LEFT|L_RIGHT); } m.flip(false); return m; }
    void bounds(Vec3& lo, Vec3& hi) const { lo = Vec3(1e9f,1e9f,1e9f); hi = lo*-1.f; for (const MV& q : v) { lo = minV(lo,q.p); hi = maxV(hi,q.p); } }
    double area() const { double a = 0; for (size_t k = 0; k+2 < i.size(); k += 3) a += .5*length(cross(v[i[k+1]].p-v[i[k]].p, v[i[k+2]].p-v[i[k]].p)); return a; }
    // every triangle turned to agree with its vertex normals
    void orient() { for (size_t k = 0; k+2 < i.size(); k += 3) { Vec3 g = cross(v[i[k+1]].p-v[i[k]].p, v[i[k+2]].p-v[i[k]].p); if (dot(g, v[i[k]].n+v[i[k+1]].n+v[i[k+2]].n) < 0) std::swap(i[k+1], i[k+2]); } }
};

typedef std::function<float(const Vec3&)> Field;

inline Vec3 gradOf(const Field& f, const Vec3& p, float e = 6e-4f) {
    return Vec3(f(p+Vec3(e,0,0))-f(p-Vec3(e,0,0)), f(p+Vec3(0,e,0))-f(p-Vec3(0,e,0)), f(p+Vec3(0,0,e))-f(p-Vec3(0,0,e))) * (.5f/e);
}
inline Vec3 normalOf(const Field& f, const Vec3& p, float e = 1.2e-3f) { return normalizeSafe(gradOf(f,p,e), Vec3(0,1,0)); }
inline Vec3 project(const Field& f, Vec3 p, int it = 4) {
    for (int k = 0; k < it; ++k) { float d = f(p); if (std::fabs(d) < 1e-5f) break; Vec3 g = gradOf(f,p); float l = lengthSq(g); if (l < 1e-6f) break; p = p - g*(clampf(d/l, -.03f, .03f)); }
    return p;
}

// ------------------------------------------------------------ surface nets ---
// symmetric in x by construction: the grid is centred on x = 0
inline void surfaceNets(const Field& f, Vec3 lo, Vec3 hi, float h, Mesh& out) {
    int nxh = (int)std::ceil(hi.x/h)+1; int nx = 2*nxh+1, ny = (int)std::ceil((hi.y-lo.y)/h)+2, nz = (int)std::ceil((hi.z-lo.z)/h)+2;
    float ox = -nxh*h;
    std::vector<float> g((size_t)nx*ny*nz);
    auto at = [&](int x, int y, int z) -> float& { return g[((size_t)z*ny+y)*nx+x]; };
    // coarse first: far from the surface nothing needs the full evaluation
    const int B = 4; int bz = (nz+B-1)/B;
    par(bz, [&](int kz) {
        for (int ky = 0; ky*B < ny; ++ky) for (int kx = 0; kx*B < nxh+1; ++kx) {
            int x0 = kx*B, y0 = ky*B, z0 = kz*B; Vec3 c(ox+(x0+B*.5f)*h, lo.y+(y0+B*.5f)*h, lo.z+(z0+B*.5f)*h);
            float d = f(c); bool far = std::fabs(d) > h*B*2.2f;
            for (int z = z0; z < std::min(nz,z0+B); ++z) for (int y = y0; y < std::min(ny,y0+B); ++y) for (int x = x0; x < std::min(nxh+1,x0+B); ++x) {
                float val = far ? d : f(Vec3(ox+x*h, lo.y+y*h, lo.z+z*h)); at(x,y,z) = val; at(nx-1-x,y,z) = val; }
        } });
    std::vector<int> id((size_t)nx*ny*nz, -1); std::vector<Vec3> pts;
    for (int z = 0; z+1 < nz; ++z) for (int y = 0; y+1 < ny; ++y) for (int x = 0; x+1 < nx; ++x) {
        int m = 0; float c[8]; for (int k = 0; k < 8; ++k) { c[k] = at(x+(k&1), y+((k>>1)&1), z+(k>>2)); if (c[k] < 0) m |= 1<<k; }
        if (m == 0 || m == 255) continue;
        static const int E[12][2] = {{0,1},{2,3},{4,5},{6,7},{0,2},{1,3},{4,6},{5,7},{0,4},{1,5},{2,6},{3,7}};
        Vec3 s(0,0,0); int n = 0;
        for (auto& e : E) { bool a = c[e[0]] < 0, b = c[e[1]] < 0; if (a == b) continue; float t = c[e[0]]/(c[e[0]]-c[e[1]]);
            Vec3 pa((float)(e[0]&1),(float)((e[0]>>1)&1),(float)(e[0]>>2)), pb((float)(e[1]&1),(float)((e[1]>>1)&1),(float)(e[1]>>2)); s = s + pa + (pb-pa)*t; ++n; }
        s = s*(1.f/n); id[((size_t)z*ny+y)*nx+x] = (int)pts.size(); pts.push_back(Vec3(ox+(x+s.x)*h, lo.y+(y+s.y)*h, lo.z+(z+s.z)*h));
    }
    uint32_t base = (uint32_t)out.v.size(); out.v.resize(base+pts.size());
    par((int)((pts.size()+1023)/1024), [&](int k) { for (size_t q = (size_t)k*1024; q < std::min(pts.size(),(size_t)(k+1)*1024); ++q) { Vec3 p = project(f, pts[q]); out.v[base+q].p = p; out.v[base+q].n = normalOf(f,p); } });
    auto quad = [&](int a, int b, int c, int d, bool fl) { if (a < 0||b < 0||c < 0||d < 0) return; if (fl) std::swap(b,d);
        // shorter diagonal
        float d1 = lengthSq(out.v[base+a].p-out.v[base+c].p), d2 = lengthSq(out.v[base+b].p-out.v[base+d].p);
        if (d1 <= d2) for (int k : {a,b,c,a,c,d}) out.i.push_back(base+k); else for (int k : {a,b,d,b,c,d}) out.i.push_back(base+k); };
    auto I = [&](int x, int y, int z) { return id[((size_t)z*ny+y)*nx+x]; };
    for (int z = 1; z+1 < nz; ++z) for (int y = 1; y+1 < ny; ++y) for (int x = 1; x+1 < nx; ++x) {
        float c = at(x,y,z); bool in = c < 0;
        if (in != (at(x+1,y,z) < 0)) quad(I(x,y-1,z-1),I(x,y,z-1),I(x,y,z),I(x,y-1,z), !in);
        if (in != (at(x,y+1,z) < 0)) quad(I(x-1,y,z-1),I(x-1,y,z),I(x,y,z),I(x,y,z-1), !in);
        if (in != (at(x,y,z+1) < 0)) quad(I(x-1,y-1,z),I(x,y-1,z),I(x,y,z),I(x-1,y,z), !in);
    }
    out.orient();
}

// split the edges across which the normal turns more than `ang`
inline void refine(const Field& f, Mesh& m, float ang, float minLen, int passes) {
    float cs = std::cos(ang);
    for (int it = 0; it < passes; ++it) {
        std::unordered_map<uint64_t,uint32_t> mid; std::vector<std::pair<uint32_t,uint32_t>> todo;
        auto key = [](uint32_t a, uint32_t b) { if (a > b) std::swap(a,b); return ((uint64_t)a<<32)|b; };
        for (size_t k = 0; k+2 < m.i.size(); k += 3) for (int e = 0; e < 3; ++e) { uint32_t a = m.i[k+e], b = m.i[k+(e+1)%3];
            if (dot(m.v[a].n,m.v[b].n) > cs || length(m.v[a].p-m.v[b].p) < minLen) continue; uint64_t q = key(a,b); if (mid.count(q)) continue; mid[q] = (uint32_t)(m.v.size()+todo.size()); todo.push_back({a,b}); }
        if (todo.empty()) break;
        size_t b0 = m.v.size(); m.v.resize(b0+todo.size());
        par((int)((todo.size()+255)/256), [&](int j) { for (size_t q = (size_t)j*256; q < std::min(todo.size(),(size_t)(j+1)*256); ++q) { MV w = m.v[todo[q].first]; w.p = project(f,(m.v[todo[q].first].p+m.v[todo[q].second].p)*.5f); w.n = normalOf(f,w.p); m.v[b0+q] = w; } });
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
// keep the part where s(p) < 0. New vertices sit on the surface.
inline void compact(Mesh& m) {
    std::vector<uint32_t> r(m.v.size(), ~0u); std::vector<MV> v; for (uint32_t& k : m.i) { if (r[k] == ~0u) { r[k] = (uint32_t)v.size(); v.push_back(m.v[k]); } k = r[k]; } m.v.swap(v);
}
inline Mesh clip(const Field& f, const Mesh& m, const Field& s, bool snap = true) {
    Mesh o; o.v = m.v; std::vector<float> d(m.v.size());
    par((int)((d.size()+1023)/1024), [&](int k) { for (size_t q = (size_t)k*1024; q < std::min(d.size(),(size_t)(k+1)*1024); ++q) d[q] = s(m.v[q].p); });
    if (snap) {     // pull the nearest vertices onto the line instead of leaving slivers
        std::vector<float> el(m.v.size(), 1e9f); for (size_t k = 0; k+2 < m.i.size(); k += 3) for (int e = 0; e < 3; ++e) { uint32_t a = m.i[k+e], b = m.i[k+(e+1)%3]; if ((d[a] < 0) == (d[b] < 0)) continue; float l = length(m.v[a].p-m.v[b].p); el[a] = std::min(el[a],l); el[b] = std::min(el[b],l); }
        par((int)((d.size()+1023)/1024), [&](int k) { for (size_t q = (size_t)k*1024; q < std::min(d.size(),(size_t)(k+1)*1024); ++q) {
            if (el[q] > 1e8f || std::fabs(d[q]) > el[q]*.28f) continue; Vec3 p = o.v[q].p; bool ok = false;
            for (int it = 0; it < 3; ++it) { float e = 4e-4f, v0 = s(p); if (std::fabs(v0) < 2e-5f) { ok = true; break; } Vec3 g = gradOf(s,p,e); Vec3 n = o.v[q].n; g = g-n*dot(g,n); float l = lengthSq(g); if (l < 1e-4f) break; p = project(f, p-g*(clampf(v0/l,-.01f,.01f)), 3); }
            if (ok || std::fabs(s(p)) < 8e-5f) { if (length(p-o.v[q].p) < el[q]*.5f) { o.v[q].p = p; o.v[q].n = normalOf(f,p); d[q] = 0; } } } });
    }
    std::unordered_map<uint64_t,uint32_t> cut;
    auto cutv = [&](uint32_t a, uint32_t b) -> uint32_t {
        uint64_t q = a < b ? ((uint64_t)a<<32)|b : ((uint64_t)b<<32)|a; auto it = cut.find(q); if (it != cut.end()) return it->second;
        float ta = 0, tb = 1, da = d[a], db = d[b]; Vec3 pa = o.v[a].p, pb = o.v[b].p, p = pa; float t = da/(da-db);
        for (int k = 0; k < 7; ++k) { p = project(f, pa+(pb-pa)*t, 3); float v = s(p); if (std::fabs(v) < 2e-5f) break; if ((v < 0) == (da < 0)) { ta = t; } else { tb = t; } float tn = t; (void)tn; t = (ta+tb)*.5f; if (k == 0) t = clampf(t,ta,tb); }
        MV w = o.v[a]; w.p = p; w.n = normalOf(f,p); uint32_t id = (uint32_t)o.v.size(); o.v.push_back(w); d.push_back(0); cut[q] = id; return id;
    };
    for (size_t k = 0; k+2 < m.i.size(); k += 3) {
        uint32_t t[3] = { m.i[k],m.i[k+1],m.i[k+2] }; int in = 0; for (uint32_t q : t) if (d[q] <= 0) ++in; bool strictly = d[t[0]] < 0 || d[t[1]] < 0 || d[t[2]] < 0;
        if (in == 3) { if (strictly || s((o.v[t[0]].p+o.v[t[1]].p+o.v[t[2]].p)*(1/3.f)) < 0) o.i.insert(o.i.end(),{t[0],t[1],t[2]}); continue; }
        if (!strictly) continue;
        std::vector<uint32_t> poly; for (int e = 0; e < 3; ++e) { uint32_t a = t[e], b = t[(e+1)%3]; if (d[a] <= 0) poly.push_back(a); if ((d[a] < 0 && d[b] > 0) || (d[a] > 0 && d[b] < 0)) poly.push_back(cutv(a,b)); }
        if (poly.size() < 3) continue; if (poly.size() == 4) { float d1 = lengthSq(o.v[poly[0]].p-o.v[poly[2]].p), d2 = lengthSq(o.v[poly[1]].p-o.v[poly[3]].p); if (d2 < d1) { std::rotate(poly.begin(),poly.begin()+1,poly.end()); } }
        for (size_t q = 1; q+1 < poly.size(); ++q) o.i.insert(o.i.end(),{poly[0],poly[q],poly[q+1]});
    }
    compact(o); return o;
}
inline void dropIslands(Mesh& m, double minArea) {
    std::vector<uint32_t> p(m.v.size()); for (size_t k = 0; k < p.size(); ++k) p[k] = (uint32_t)k;
    std::function<uint32_t(uint32_t)> fd = [&](uint32_t a) { while (p[a] != a) { p[a] = p[p[a]]; a = p[a]; } return a; };
    for (size_t k = 0; k+2 < m.i.size(); k += 3) { uint32_t a = fd(m.i[k]); p[fd(m.i[k+1])] = a; p[fd(m.i[k+2])] = a; }
    std::unordered_map<uint32_t,double> ar; for (size_t k = 0; k+2 < m.i.size(); k += 3) ar[fd(m.i[k])] += .5*length(cross(m.v[m.i[k+1]].p-m.v[m.i[k]].p, m.v[m.i[k+2]].p-m.v[m.i[k]].p));
    std::vector<uint32_t> ni; for (size_t k = 0; k+2 < m.i.size(); k += 3) if (ar[fd(m.i[k])] >= minArea) ni.insert(ni.end(),{m.i[k],m.i[k+1],m.i[k+2]});
    m.i.swap(ni); compact(m);
}

// ------------------------------------------------------------- decimation ---
struct Quad { double a[10] = {}; void add(const Quad& o) { for (int k = 0; k < 10; ++k) a[k] += o.a[k]; }
    void plane(double x, double y, double z, double w, double s) { double q[4] = {x,y,z,w}; int k = 0; for (int i = 0; i < 4; ++i) for (int j = i; j < 4; ++j) a[k++] += q[i]*q[j]*s; }
    double eval(const Vec3& p) const { double x=p.x,y=p.y,z=p.z; return a[0]*x*x+2*a[1]*x*y+2*a[2]*x*z+2*a[3]*x+a[4]*y*y+2*a[5]*y*z+2*a[6]*y+a[7]*z*z+2*a[8]*z+a[9]; }
    bool best(Vec3& p) const { double m[3][4] = {{a[0],a[1],a[2],-a[3]},{a[1],a[4],a[5],-a[6]},{a[2],a[5],a[7],-a[8]}};
        double det = m[0][0]*(m[1][1]*m[2][2]-m[1][2]*m[2][1])-m[0][1]*(m[1][0]*m[2][2]-m[1][2]*m[2][0])+m[0][2]*(m[1][0]*m[2][1]-m[1][1]*m[2][0]);
        double s = a[0]+a[4]+a[7]; if (std::fabs(det) < 1e-5*s*s*s) return false; double r[3];
        for (int c = 0; c < 3; ++c) { double t[3][3]; for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) t[i][j] = j == c ? m[i][3] : m[i][j]; r[c] = (t[0][0]*(t[1][1]*t[2][2]-t[1][2]*t[2][1])-t[0][1]*(t[1][0]*t[2][2]-t[1][2]*t[2][0])+t[0][2]*(t[1][0]*t[2][1]-t[1][1]*t[2][0]))/det; }
        p = Vec3((float)r[0],(float)r[1],(float)r[2]); return true; } };
struct DecOpt { float err = 5e-4f; float maxEdge = .09f; float spread = .45f; float border = 60; float borderErr = 0; };
// Edge collapse. When `f` is given the surviving vertex is put back on it.
inline void decimate(const Field* f, Mesh& m, const DecOpt& o) {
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
    std::vector<uint32_t> map(nv); for (size_t k = 0; k < nv; ++k) map[k] = (uint32_t)k;
    while (!pq.empty()) {
        E e = pq.top(); pq.pop(); if (e.va != ver[e.a] || e.vb != ver[e.b] || e.a == e.b) continue; if (e.c > 900) break;
        uint32_t a = e.a, b = e.b; if (bord[b] && !bord[a]) std::swap(a,b);
        Vec3 p; double c = target(a,b,p); (void)c; if (bord[a] && bord[b]) { /* both on the border: must be a border edge */ }
        if (f && !(bord[a])) p = project(*f,p,3); else if (f && bord[a] && bord[b]) p = project(*f,p,3);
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
        m.v[a].p = p; m.v[a].n = n; Q[a].add(Q[b]); if (bord[b]) bord[a] = 1; map[b] = a;
        for (uint32_t t : vt[b]) { if (dead[t]) continue; uint32_t* k = &m.i[t*3]; bool ha = k[0]==a||k[1]==a||k[2]==a; if (ha) { dead[t] = 1; continue; } for (int j = 0; j < 3; ++j) if (k[j]==b) k[j] = a; vt[a].push_back(t); }
        vt[b].clear(); std::vector<uint32_t> keep; for (uint32_t t : vt[a]) if (!dead[t]) keep.push_back(t); vt[a].swap(keep); ++ver[a]; ++ver[b];
        std::vector<uint32_t> nb; for (uint32_t t : vt[a]) for (int j = 0; j < 3; ++j) if (m.i[t*3+j] != a) nb.push_back(m.i[t*3+j]); std::sort(nb.begin(),nb.end());
        // count = 1 means a border edge
        for (size_t i = 0; i < nb.size();) { size_t j = i; while (j < nb.size() && nb[j]==nb[i]) ++j; ec[key(a,nb[i])] = (int)(j-i); push(a,nb[i]); i = j; }
    }
    std::vector<uint32_t> ni; for (size_t t = 0; t < dead.size(); ++t) if (!dead[t]) ni.insert(ni.end(),{m.i[t*3],m.i[t*3+1],m.i[t*3+2]}); m.i.swap(ni); compact(m);
}

// ------------------------------------------------------------ rolled edges ---
// Border loops, in triangle winding order.
inline std::vector<std::vector<uint32_t>> loops(const Mesh& m) {
    std::unordered_map<uint64_t,int> ec; for (size_t k = 0; k+2 < m.i.size(); k += 3) for (int e = 0; e < 3; ++e) { uint32_t a = m.i[k+e], b = m.i[k+(e+1)%3]; ec[((uint64_t)a<<32)|b] = 1; }
    std::unordered_map<uint32_t,std::vector<uint32_t>> nx; for (auto& e : ec) { uint32_t a = (uint32_t)(e.first>>32), b = (uint32_t)e.first; if (!ec.count(((uint64_t)b<<32)|a)) nx[a].push_back(b); }
    std::vector<std::vector<uint32_t>> out;
    while (!nx.empty()) { std::vector<uint32_t> l; uint32_t s = nx.begin()->first, c = s; for (;;) { auto it = nx.find(c); if (it == nx.end()) break; l.push_back(c); uint32_t n = it->second.back(); it->second.pop_back(); if (it->second.empty()) nx.erase(it); c = n; if (c == s) break; } if (l.size() >= 3) out.push_back(l); }
    return out;
}
struct Edge { float r = .0025f; float depth = .012f; float under = 0; int steps = 2; std::function<float(const Vec3&)> ledge; };
// Adds the roll, the return and, with `under`, a ledge that runs on beneath the
// neighbour so nothing can be seen through the gap.
inline void flange(Mesh& m, const Edge& e, uint8_t deepMat) {
    auto L = loops(m);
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
        for (size_t q = 0; q < rows.size(); ++q) { base[q] = (uint32_t)m.v.size(); for (size_t k = 0; k < n; ++k) { MV w = m.v[l[k]]; float ou = rows[q].o; if (q == rows.size()-1 && e.under > 0 && e.ledge) ou = e.r+(ou-e.r)*e.ledge(P[k]); w.p = P[k]+O[k]*(ou*st[k])-N[k]*rows[q].d; w.n = normalizeSafe(O[k]*rows[q].no+N[k]*rows[q].nn,N[k]); w.mat = rows[q].mt; if (q >= (size_t)S+1) w.ao = .35f; m.v.push_back(w); } }
        for (auto& s : strips) for (size_t k = 0; k < n; ++k) { uint32_t a = base[s.first]+(uint32_t)k, b = base[s.first]+(uint32_t)((k+1)%n), c = base[s.second]+(uint32_t)k, d = base[s.second]+(uint32_t)((k+1)%n);
            size_t at = m.i.size(); for (uint32_t x : {a,b,d,a,d,c}) m.i.push_back(x);
            for (size_t q = at; q < m.i.size(); q += 3) { Vec3 g = cross(m.v[m.i[q+1]].p-m.v[m.i[q]].p,m.v[m.i[q+2]].p-m.v[m.i[q]].p); if (dot(g,m.v[m.i[q]].n+m.v[m.i[q+1]].n+m.v[m.i[q+2]].n) < 0) std::swap(m.i[q+1],m.i[q+2]); } }
    }
}

// ----------------------------------------------------------- primitives -----
// All primitives are built around the origin; move()/rot() place them.
static int LOD = 0;
inline int seg(int n, int lo) { return std::max(lo, LOD == 0 ? n : LOD == 1 ? (n+1)/2 : n/4); }

inline Mesh rbox(const Vec3& h, float r, uint8_t mat, int rs = 2) {
    if (LOD >= 1) rs = 1; Mesh m; r = std::min(r, std::min(h.x,std::min(h.y,h.z))*.999f); if (LOD == 2) r = 0;
    for (int f = 0; f < 6; ++f) {
        Vec3 ax, ay, az; switch (f) { case 0: ax=Vec3(0,0,-1);ay=Vec3(0,1,0);az=Vec3(1,0,0);break; case 1: ax=Vec3(0,0,1);ay=Vec3(0,1,0);az=Vec3(-1,0,0);break; case 2: ax=Vec3(1,0,0);ay=Vec3(0,0,-1);az=Vec3(0,1,0);break; case 3: ax=Vec3(1,0,0);ay=Vec3(0,0,1);az=Vec3(0,-1,0);break; case 4: ax=Vec3(1,0,0);ay=Vec3(0,1,0);az=Vec3(0,0,1);break; default: ax=Vec3(-1,0,0);ay=Vec3(0,1,0);az=Vec3(0,0,-1);break; }
        Vec3 ha(std::fabs(ax.x)*h.x+std::fabs(ax.y)*h.y+std::fabs(ax.z)*h.z, std::fabs(ay.x)*h.x+std::fabs(ay.y)*h.y+std::fabs(ay.z)*h.z, std::fabs(az.x)*h.x+std::fabs(az.y)*h.y+std::fabs(az.z)*h.z);
        auto coords = [&](float hh) { std::vector<float> c; if (r <= 0) return std::vector<float>{-hh,hh}; for (int k = 0; k <= rs; ++k) c.push_back(-hh+r*(1-std::cos(kPi*.25f*k/rs)/std::cos(0.f))*(1/(1-std::cos(kPi*.25f)))*(.2929f)); std::vector<float> o = { -hh }; for (int k = 1; k <= rs; ++k) o.push_back(-hh + r*k/rs); std::vector<float> q = o; for (int k = rs; k >= 1; --k) q.push_back(hh - r*k/rs); q.push_back(hh); return q; };
        std::vector<float> cx = coords(ha.x), cy = coords(ha.y); uint32_t b = (uint32_t)m.v.size(); int nu = (int)cx.size(), nv = (int)cy.size();
        for (float y : cy) for (float x : cx) { Vec3 q = ax*x+ay*y+az*ha.z; Vec3 in(clampf(q.x,-(h.x-r),h.x-r),clampf(q.y,-(h.y-r),h.y-r),clampf(q.z,-(h.z-r),h.z-r)); MV w; w.n = r > 0 ? normalizeSafe(q-in,az) : az; w.p = r > 0 ? in+w.n*r : q; w.u = x/ha.x*.5f+.5f; w.v = .5f-y/ha.y*.5f; w.t = ax; w.mat = mat; m.v.push_back(w); }
        for (int y = 0; y+1 < nv; ++y) for (int x = 0; x+1 < nu; ++x) { uint32_t a = b+y*nu+x, c = a+nu; for (uint32_t k : {a,a+1,c+1,a,c+1,c}) m.i.push_back(k); }
    }
    m.orient(); return m;
}
// profile (axis, radius) revolved round X; uv: u round, v along the profile
struct LP { float x, r; bool hard = false; };
inline Mesh lathe(const std::vector<LP>& pr, int segs, uint8_t mat, float a0 = 0, float a1 = 2*kPi) {
    segs = seg(segs, 8); Mesh m; std::vector<float> s(pr.size(),0); for (size_t k = 1; k < pr.size(); ++k) s[k] = s[k-1]+std::sqrt(sq(pr[k].x-pr[k-1].x)+sq(pr[k].r-pr[k-1].r)); float L = std::max(1e-6f,s.back());
    struct R { float x, r, nx, nr, v; }; std::vector<R> rows; std::vector<uint8_t> join;
    auto nrm = [&](size_t k) { float dx = pr[k+1].x-pr[k].x, dr = pr[k+1].r-pr[k].r, l = std::max(1e-9f,std::sqrt(dx*dx+dr*dr)); return V2(-dr/l, dx/l); };
    for (size_t k = 0; k < pr.size(); ++k) {
        if (k == 0) { V2 n = nrm(0); rows.push_back({pr[k].x,pr[k].r,n.x,n.y,0}); join.push_back(1); continue; }
        if (k+1 == pr.size()) { V2 n = nrm(k-1); rows.push_back({pr[k].x,pr[k].r,n.x,n.y,1}); join.push_back(0); continue; }
        V2 a = nrm(k-1), b = nrm(k); if (pr[k].hard) { rows.push_back({pr[k].x,pr[k].r,a.x,a.y,s[k]/L}); join.push_back(0); rows.push_back({pr[k].x,pr[k].r,b.x,b.y,s[k]/L}); join.push_back(1); }
        else { V2 c = a+b; float l = std::max(1e-6f,len2(c)); rows.push_back({pr[k].x,pr[k].r,c.x/l,c.y/l,s[k]/L}); join.push_back(1); }
    }
    for (R& q : rows) for (int j = 0; j <= segs; ++j) { float u = (float)j/segs, a = a0+(a1-a0)*u; MV w; w.p = Vec3(q.x,std::cos(a)*q.r,std::sin(a)*q.r); w.n = Vec3(q.nx,std::cos(a)*q.nr,std::sin(a)*q.nr); w.u = u; w.v = q.v; w.t = Vec3(0,-std::sin(a),std::cos(a)); w.mat = mat; m.v.push_back(w); }
    for (size_t k = 0; k+1 < rows.size(); ++k) { if (!join[k]) continue; for (int j = 0; j < segs; ++j) { uint32_t a = (uint32_t)k*(segs+1)+j, c = a+segs+1; for (uint32_t q : {a,a+1,c+1,a,c+1,c}) m.i.push_back(q); } }
    m.orient(); return m;
}
// a closed outline in XY extruded along Z, with a bevel
inline std::vector<uint32_t> earclip(const std::vector<V2>& p) {
    std::vector<int> id; int n = (int)p.size(); double ar = 0; for (int i = 0; i < n; ++i) { V2 a = p[i], b = p[(i+1)%n]; ar += (double)a.x*b.y-(double)b.x*a.y; }
    for (int i = 0; i < n; ++i) { int k = ar > 0 ? i : n-1-i; if (!id.empty()) { V2 d = p[id.back()]-p[k]; if (std::fabs(d.x)+std::fabs(d.y) < 1e-7f) continue; } id.push_back(k); }
    std::vector<uint32_t> out; auto cr = [&](int a, int b, int c) { return ((double)p[b].x-p[a].x)*((double)p[c].y-p[a].y)-((double)p[b].y-p[a].y)*((double)p[c].x-p[a].x); };
    while (id.size() > 3) { int best = -1, m = (int)id.size(); double bq = -1e30; bool clean = false;
        for (int i = 0; i < m; ++i) { int a = id[(i+m-1)%m], b = id[i], c = id[(i+1)%m]; double k = cr(a,b,c); if (k <= 0) continue; bool ok = true; for (int q : id) { if (q==a||q==b||q==c) continue; if (cr(a,b,q) > 1e-12 && cr(b,c,q) > 1e-12 && cr(c,a,q) > 1e-12) { ok = false; break; } }
            V2 d1 = p[a]-p[b], d2 = p[b]-p[c], d3 = p[a]-p[c]; double q = k/std::max(1e-18,(double)std::max(dot2(d1,d1),std::max(dot2(d2,d2),dot2(d3,d3)))); if ((ok && !clean) || (ok == clean && q > bq)) { best = i; bq = q; clean = ok; } }
        if (best < 0) { id.erase(id.begin()); continue; } int a = id[(best+m-1)%m], b = id[best], c = id[(best+1)%m]; out.insert(out.end(),{(uint32_t)a,(uint32_t)b,(uint32_t)c}); id.erase(id.begin()+best); }
    if (id.size() == 3) out.insert(out.end(),{(uint32_t)id[0],(uint32_t)id[1],(uint32_t)id[2]}); return out;
}
inline Mesh extrude(const Shape& s, float half, float bev, uint8_t mat, bool back = true) {
    Mesh m; std::vector<V2> o = s.p; if (LOD > 0) { std::vector<V2> q; size_t st = LOD == 1 ? 2 : 4; for (size_t k = 0; k < o.size(); ++k) if (o.size() < 12 || k%st == 0) q.push_back(o[k]); o = q; }
    int n = (int)o.size(); float ar = 0; for (int i = 0; i < n; ++i) { V2 a = o[i], b = o[(i+1)%n]; ar += a.x*b.y-b.x*a.y; } if (ar < 0) std::reverse(o.begin(),o.end());
    std::vector<V2> nn(n); for (int i = 0; i < n; ++i) { V2 t = o[(i+1)%n]-o[(i+n-1)%n]; float l = std::max(1e-7f,len2(t)); nn[i] = V2(t.y/l,-t.x/l); }
    bev = std::min(bev,half*.9f); struct R { float z, in, nz; }; std::vector<R> rows = { {-half,bev,-.92f},{-half+bev,0,-.25f},{half-bev,0,.25f},{half,bev,.92f} }; if (!back) { rows[0].z = -half; rows[0].in = 0; rows[0].nz = 0; rows[1].nz = 0; }
    for (R& r : rows) for (int i = 0; i <= n; ++i) { V2 p = o[i%n], q = nn[i%n]; MV w; w.p = Vec3(p.x-q.x*r.in,p.y-q.y*r.in,r.z); float k = std::sqrt(std::max(0.f,1-r.nz*r.nz)); w.n = Vec3(q.x*k,q.y*k,r.nz); w.mat = mat; w.t = Vec3(-q.y,q.x,0); w.u = p.x; w.v = p.y; m.v.push_back(w); }
    for (int j = 0; j < 3; ++j) for (int i = 0; i < n; ++i) { uint32_t a = j*(n+1)+i, c = a+n+1; for (uint32_t q : {a,a+1,c+1,a,c+1,c}) m.i.push_back(q); }
    std::vector<V2> in = o; for (int i = 0; i < n; ++i) in[i] = in[i]-nn[i]*bev; auto tri = earclip(in);
    for (int c = 0; c < (back ? 2 : 1); ++c) { uint32_t b = (uint32_t)m.v.size(); for (V2 p : in) { MV w; w.p = Vec3(p.x,p.y,c ? -half : half); w.n = Vec3(0,0,c ? -1.f : 1.f); w.t = Vec3(1,0,0); w.u = p.x; w.v = p.y; w.mat = mat; m.v.push_back(w); } for (uint32_t t : tri) m.i.push_back(b+t); }
    m.orient(); return m;
}
// a tube along a polyline; section is a superellipse hw x ht, `up` orients it
inline Mesh sweep(std::vector<Vec3> p, float hw, float ht, uint8_t mat, bool closed = false, Vec3 up = Vec3(0,1,0), int sides = 10, float pw = 1.f, bool caps = true, std::function<float(float)> taper = nullptr) {
    sides = std::max(4, LOD == 0 ? sides : LOD == 1 ? sides*2/3 : 4); Mesh m; int n = (int)p.size(); if (n < 2) return m; float L = 0; std::vector<float> s(n,0); for (int i = 1; i < n; ++i) { L += length(p[i]-p[i-1]); s[i] = L; }
    Vec3 pu = up;
    for (int i = 0; i < n; ++i) { Vec3 t = closed ? p[(i+1)%n]-p[(i+n-1)%n] : p[std::min(n-1,i+1)]-p[std::max(0,i-1)]; t = normalizeSafe(t,Vec3(0,0,1)); Vec3 x = cross(pu,t); if (lengthSq(x) < 1e-4f) x = cross(Vec3(.3f,.2f,1),t); x = normalize(x); Vec3 y = cross(t,x); if (dot(y,pu) < 0) { } pu = y; float k = taper ? taper(L > 0 ? s[i]/L : 0) : 1.f;
        for (int j = 0; j <= sides; ++j) { float a = 2*kPi*j/sides, c = std::cos(a), q = std::sin(a); float cx = signf(c)*std::pow(std::fabs(c),pw), cy = signf(q)*std::pow(std::fabs(q),pw); MV w; w.p = p[i]+x*(cx*hw*k)+y*(cy*ht*k); w.n = normalizeSafe(x*(cx/std::max(hw,1e-4f))+y*(cy/std::max(ht,1e-4f)),y); w.u = (float)j/sides; w.v = s[i]; w.t = t; w.mat = mat; m.v.push_back(w); } }
    for (int i = 0; i+1 < n+(closed ? 1 : 0); ++i) for (int j = 0; j < sides; ++j) { uint32_t a = i*(sides+1)+j, c = ((i+1)%n)*(sides+1)+j; for (uint32_t q : {a,a+1,c+1,a,c+1,c}) m.i.push_back(q); }
    if (!closed && caps) for (int e = 0; e < 2; ++e) { int i = e ? n-1 : 0; Vec3 t = normalizeSafe(e ? p[n-1]-p[n-2] : p[0]-p[1],Vec3(0,0,1)); uint32_t b = (uint32_t)m.v.size(); MV c; c.p = p[i]; c.n = t; c.mat = mat; m.v.push_back(c); for (int j = 0; j <= sides; ++j) { MV w = m.v[i*(sides+1)+j]; w.n = t; m.v.push_back(w); } for (int j = 0; j < sides; ++j) for (uint32_t q : {b,b+1+j,b+2+j}) m.i.push_back(q); }
    m.orient(); return m;
}
// Catmull-Rom through points
inline std::vector<Vec3> smoothPath(const std::vector<Vec3>& k, int sub, bool closed = false) {
    std::vector<Vec3> o; int n = (int)k.size(); if (LOD > 0) sub = std::max(1,sub/(LOD*2)); auto I = [&](int i) { return closed ? ((i%n)+n)%n : std::max(0,std::min(n-1,i)); };
    for (int i = 0; i < (closed ? n : n-1); ++i) for (int j = 0; j < sub; ++j) { float u = (float)j/sub, u2 = u*u, u3 = u2*u; Vec3 a = k[I(i-1)], b = k[I(i)], c = k[I(i+1)], d = k[I(i+2)]; o.push_back(b*(2*u3-3*u2+1)+(c-a)*(.5f*(u3-2*u2+u))+c*(-2*u3+3*u2)+(d-b)*(.5f*(u3-u2))); }
    if (!closed) o.push_back(k.back()); return o;
}
// free grid from a function of (u,v)
inline Mesh gridOf(int nu, int nv, uint8_t mat, const std::function<Vec3(float,float)>& f, bool flipN = false, bool lodded = true) {
    if (lodded) { nu = seg(nu,2); nv = seg(nv,2); } Mesh m;
    for (int j = 0; j <= nv; ++j) for (int i = 0; i <= nu; ++i) { float u = (float)i/nu, v = (float)j/nv, e = 1e-3f; MV w; w.p = f(u,v); Vec3 du = f(std::min(1.f,u+e),v)-f(std::max(0.f,u-e),v), dv = f(u,std::min(1.f,v+e))-f(u,std::max(0.f,v-e)); w.n = normalizeSafe(cross(du,dv),Vec3(0,1,0)); if (flipN) w.n = w.n*-1.f; w.t = normalizeSafe(du,Vec3(1,0,0)); w.u = u; w.v = v; w.mat = mat; m.v.push_back(w); }
    for (int j = 0; j < nv; ++j) for (int i = 0; i < nu; ++i) { uint32_t a = j*(nu+1)+i, c = a+nu+1; for (uint32_t q : {a,a+1,c+1,a,c+1,c}) m.i.push_back(q); }
    m.orient(); return m;
}
// planar uv into an atlas rectangle given in the mesh's own axes
inline void uvPlanar(Mesh& m, const Vec3& o, const Vec3& ux, const Vec3& uy, float w, float h, float u0, float v0, float u1, float v1) {
    for (MV& q : m.v) { float a = dot(q.p-o,ux)/w, b = dot(q.p-o,uy)/h; q.u = u0+(u1-u0)*saturate(a); q.v = v0+(v1-v0)*saturate(b); q.t = normalizeSafe(ux-q.n*dot(ux,q.n),ux); Vec3 bt = cross(q.n,q.t); q.tw = dot(bt,uy) < 0 ? -1.f : 1.f; }
}
inline void uvRect(Mesh& m, float u0, float v0, float u1, float v1) { for (MV& q : m.v) { q.u = u0+(u1-u0)*q.u; q.v = v0+(v1-v0)*q.v; } }
} // namespace cc
