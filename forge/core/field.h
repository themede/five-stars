// field.h - shapes as fields: signed distance, meshing, cutting, simplifying.
//
// A FIELD is a function of position, negative inside the shape. Fields combine
// with smooth minimum and maximum, so a car body or a cast iron leg is a few
// lines of maths instead of hand-placed vertices. surfaceNets samples a field
// into a closed triangle mesh whose vertices sit ON the surface and whose
// normals come from the field, not the triangles. Then:
//   refine      splits edges where the surface bends faster than the grid;
//   clip        keeps the part where a second field is negative (panel cut);
//   flange      rolls the cut edge under, like pressed sheet metal;
//   decimate    collapses edges (quadric error) down to a distance budget:
//               the same simplifier makes LOD levels and far copies.
// From the city cars tool of 1 December, moved onto its own mesh type.
#pragma once
#include "base.h"

typedef std::function<float(const Vec3&)> Field;

// --------------------------------------------------------------- set ops ---
inline float smax(float a, float b, float k) { if (k < 1e-6f) return std::max(a, b); float h = std::max(k - std::fabs(a-b), 0.f)/k; return std::max(a,b) + h*h*h*k*(1/6.f); }
inline float smin(float a, float b, float k) { return -smax(-a, -b, k); }
inline float sdSphere(const Vec3& p, float r) { return length(p) - r; }
inline float sdBox(const Vec3& p, const Vec3& h, float r = 0) {
    Vec3 q(std::fabs(p.x)-h.x+r, std::fabs(p.y)-h.y+r, std::fabs(p.z)-h.z+r);
    return length(Vec3(std::max(q.x,0.f),std::max(q.y,0.f),std::max(q.z,0.f))) + std::min(std::max(q.x,std::max(q.y,q.z)),0.f) - r;
}
inline float sdCapsule(const Vec3& p, const Vec3& a, const Vec3& b, float r) {
    Vec3 pa = p-a, ba = b-a; float h = saturate(dot(pa,ba)/std::max(1e-12f,dot(ba,ba))); return length(pa-ba*h) - r;
}
// Torus round the z axis: ring radius R, tube radius r.
inline float sdTorusZ(const Vec3& p, float R, float r) { float q = std::sqrt(p.x*p.x + p.y*p.y) - R; return std::sqrt(q*q + p.z*p.z) - r; }

// ------------------------------------------------------------------ mesh ---
struct FV { Vec3 p, n; uint8_t mat = 0; float ao = 1; };
struct TriMesh {
    std::vector<FV> v; std::vector<uint32_t> i;
    void add(const TriMesh& m) { uint32_t b = (uint32_t)v.size(); v.insert(v.end(), m.v.begin(), m.v.end()); i.reserve(i.size()+m.i.size()); for (uint32_t k : m.i) i.push_back(b+k); }
    void flip(bool normals = true) { for (size_t k = 0; k+2 < i.size(); k += 3) std::swap(i[k+1], i[k+2]); if (normals) for (FV& q : v) q.n = q.n*-1.f; }
    void bounds(Vec3& lo, Vec3& hi) const { lo = Vec3(1e9f,1e9f,1e9f); hi = lo*-1.f; for (const FV& q : v) { lo = minV(lo,q.p); hi = maxV(hi,q.p); } }
    double area() const { double a = 0; for (size_t k = 0; k+2 < i.size(); k += 3) a += .5*length(cross(v[i[k+1]].p-v[i[k]].p, v[i[k+2]].p-v[i[k]].p)); return a; }
    size_t tris() const { return i.size()/3; }
    // enclosed volume, m^3: positive when cross(b-a, c-a) points out of the solid
    double volume() const { double s = 0; for (size_t k = 0; k+2 < i.size(); k += 3) { const Vec3 &a = v[i[k]].p, &b = v[i[k+1]].p, &c = v[i[k+2]].p; s += (double)dot(a, cross(b, c)); } return s/6; }
    // every triangle turned to agree with its vertex normals
    void orient() { for (size_t k = 0; k+2 < i.size(); k += 3) { Vec3 g = cross(v[i[k+1]].p-v[i[k]].p, v[i[k+2]].p-v[i[k]].p); if (dot(g, v[i[k]].n+v[i[k+1]].n+v[i[k+2]].n) < 0) std::swap(i[k+1], i[k+2]); } }
    void compact();     // drops vertices no triangle uses
};

Vec3 gradOf(const Field& f, const Vec3& p, float e = 6e-4f);
inline Vec3 normalOf(const Field& f, const Vec3& p, float e = 1.2e-3f) { return normalizeSafe(gradOf(f,p,e), Vec3(0,1,0)); }
Vec3 project(const Field& f, Vec3 p, int it = 4);           // Newton steps onto the surface

// Samples f on a grid of step h over [lo,hi]. The grid is centred on x = 0, so a
// field symmetric in x gives a mesh symmetric in x.
void surfaceNets(const Field& f, Vec3 lo, Vec3 hi, float h, TriMesh& out);
void refine(const Field& f, TriMesh& m, float ang, float minLen, int passes);
TriMesh clip(const Field& f, const TriMesh& m, const Field& s, bool snap = true);
void dropIslands(TriMesh& m, double minArea);

struct DecOpt {
    float err = 5e-4f;      // largest allowed distance from the original surface, m
    float maxEdge = .09f;   // no edge longer than this after a collapse
    float spread = .45f;    // largest normal turn across a new triangle, radians
    float border = 60;      // how hard open borders are held in place
};
// Edge collapse. When `f` is given the surviving vertex is put back on it.
void decimate(const Field* f, TriMesh& m, const DecOpt& o);

// Border loops, in triangle winding order.
std::vector<std::vector<uint32_t>> borderLoops(const TriMesh& m);
// Rolled edge on every border: a quarter round of radius r, a return of `depth`
// and optionally a ledge `under` that runs beneath the neighbour panel.
struct Flange { float r = .0025f; float depth = .012f; float under = 0; int steps = 2; std::function<float(const Vec3&)> ledge; };
void flange(TriMesh& m, const Flange& e, uint8_t deepMat = 255);

// Mesh checks used by tests and by `forge check`: edges used once (open border)
// and more than twice (non-manifold), and triangles of zero area.
struct MeshStats { size_t tris = 0, verts = 0, openEdges = 0, nonManifold = 0, degenerate = 0; int euler = 0; };
MeshStats meshStats(const TriMesh& m, float weld = 0);

// ---------------------------------------------------------- plane profiles ---
// Many things are a profile drawn in one plane and given a thickness: the side
// of a bench, a gate, a railing, a bracket. The profile is a 2D field made of
// smooth curves; it is sampled once on a fine grid and read back bilinearly, so
// meshing it in 3D costs one 2D pass, not one profile evaluation per 3D sample.
struct Curve2 { std::vector<float> x, y, w; float lo[2] = {0,0}, hi[2] = {0,0}, wMax = 0; };
// A smooth curve through the points (Catmull-Rom), sampled every `step` metres,
// half width w0 at the start blending to w1 at the end.
Curve2 curve2(const std::vector<std::pair<float,float>>& pts, float w0, float w1, float step = .004f);
// Signed distance to the curve's outline: one hard minimum along the curve, so
// a curve is a smooth bar with no bulge where its samples join.
float sdCurve2(const Curve2& c, float x, float y);
// A lower bound of sdCurve2 from the curve's box, for skipping far curves.
inline float boundCurve2(const Curve2& c, float x, float y) { float dx = std::max(std::max(c.lo[0]-x, x-c.hi[0]), 0.f), dy = std::max(std::max(c.lo[1]-y, y-c.hi[1]), 0.f); return std::sqrt(dx*dx+dy*dy) - c.wMax; }
struct Sampled2 {
    float x0 = 0, y0 = 0, h = 1; int nx = 0, ny = 0; std::vector<float> d;
    void build(const std::function<float(float,float)>& f, float x0, float y0, float x1, float y1, float h);   // runs on every thread
    float operator()(float x, float y) const;          // bilinear; outside the grid: distance to it plus the border value
};
// A profile of signed distance d2 extruded +-half along the third axis t, edges rounded by r.
inline float sdExtrude(float d2, float t, float half, float r) { float qx = d2 + r, qy = std::fabs(t) - (half - r); return std::sqrt(sq(std::max(qx,0.f)) + sq(std::max(qy,0.f))) + std::min(std::max(qx,qy), 0.f) - r; }
