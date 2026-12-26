// shape.h - pieces, the build context and the primitives that make them.
//
// A thing is built as a list of PIECES. Each piece is a small grid of vertices
// with its own flat unwrap in metres (a along, b across, W x H in total), its
// paint (a function that colours one texel), its skin weights and the atlas it
// goes to. The packer later lays every piece's W x H rectangle into the atlas,
// so a piece is painted at the same texel density as every other piece.
//
// Primitives read the CURRENT CONTEXT `G` (paint, warp, weights, atlas, group,
// density, grid step). A recipe sets what it needs inside a scope opened with
// `With k;`, which restores the context when the scope ends.
//
// Level of detail: every level runs the same recipe and emits the same pieces in
// the same order with the same unwrap; only grid densities drop (lodDiv). So the
// coarse levels reuse the atlas baked for level 0.
#pragma once
#include "noise.h"

// ------------------------------------------------------------------ types ---
struct BW { int b[4] = {0,0,0,0}; float w[4] = {1,0,0,0}; };            // bones and weights
// What a paint sees at one texel: position and normal (model space), unwrap
// coordinates in metres (a,b) and 0..1 (u,v), piece size, edge factor,
// displacement already in the mesh (d) and baked occlusion.
// fw: how wide one atlas texel is, in unwrap metres (what a swatch filters to).
struct S { Vec3 P, N; float a, b, W, H, u, v, edge, d, ao; float fw = 0; };
// What a paint writes: sRGB colour, roughness, metalness, height in metres, extra occlusion.
struct M { Vec3 c = Vec3(.5f,.5f,.5f); float r = .8f, m = 0, h = 0, ao = 1, open = 0; };   // open: least light left where a part was baked shut (inside of a mouth)
typedef std::function<void(const S&, M&)> Paint;
typedef std::function<BW(const Vec3&)> Wfn;
typedef std::function<Vec3(const Vec3&)> Warp;
typedef std::function<Vec3(float,float)> Surf;
typedef std::function<float(float,float)> Disp;

struct Vtx { Vec3 p, n, t; float tw = 1, a = 0, b = 0, u = 0, v = 0, d = 0, edge = 0, sx = 1, sy = 1, ao = 1; BW w; float rootToTip = 0, lockLength = 0, across = 1;
    Vec3 motion = Vec3(1,1,1); };                           // what a face vertex does when the face moves: SkinVertex::col, read by common.hlsli moveFace()
// shade: the byte the game's skinned shader reads to know how a surface lights
// (Renderer.h SkinVertex::mat[3]): 100 the maps alone, 101 skin (the maps, then
// scatter, oil and blood in the shade), 103 an eye (the maps, then a wet cornea).
// 102 cloth (the maps, then a sheen of fibres at grazing angles: velvet, wool, denim).
enum { kShadeMaps = 100, kShadeSkin = 101, kShadeCloth = 102, kShadeEye = 103,
       kShadeFaceMan = 104, kShadeFaceWoman = 105, kShadeStrand = 106,
       kShadeLiveMan = 107, kShadeLiveWoman = 108, kShadeBallMan = 109, kShadeBallWoman = 110,
       kShadeHeadMan = 111, kShadeHeadWoman = 112, kShadeEyeMan = 113, kShadeEyeWoman = 114, kShadeBody = 115 };   // the people of lib/anatomy: head with everything on it that moves, eyeballs, the skin below.   // lids, lips and teeth; eyeballs
struct Piece {
    int atlas = 0, group = 1, shade = kShadeMaps; float dens = 1, W = 1, H = 1; bool rot = false;
    std::vector<Vtx> v; std::vector<uint32_t> ix; Paint paint; Disp disp;
    std::vector<uint32_t> ghost;                            // painted at level 0 but neither drawn nor traced: what only the coarser levels show
    int px = 0, py = 0, pw = 0, ph = 0;                     // rectangle in the atlas, texels
    int inst = -1;                                          // an instance: the piece whose rectangle and paint it shares
    float ax(const Vtx& q) const { return rot ? q.b : q.a; }
    float ay(const Vtx& q) const { return rot ? q.a : q.b; }
    float AW() const { return rot ? H : W; }
    float AH() const { return rot ? W : H; }
};
struct Ctx { int atlas = 0, group = 1, shade = kShadeMaps; float dens = 1; Paint paint; Wfn w; Warp warp; float gstep = 0.016f; };

// --------------------------------------------------------------- context ---
extern Ctx G;                        // the current context
extern std::vector<Piece> PCS;       // the pieces built so far
extern int LOD;                      // level being built: 0 full, 1 mid, 2 shadow
extern std::vector<uint8_t> ROT0;    // unwrap orientation chosen at level 0
inline int lodDiv(int n, int lo) { return std::max(lo, LOD == 0 ? n : LOD == 1 ? (int)(n/1.75f) : (int)(n/3.6f)); }
struct With { Ctx save; With() : save(G) {} ~With() { G = save; } };
void resetBuild();                   // empties PCS and the context (keeps LOD and ROT0)
// Bounds of the built pieces' rest positions (all atlases, or just one).
void piecesBounds(Vec3& lo, Vec3& hi, int atlas = -1);

// ------------------------------------------------------------------ warps ---
// A warp maps the primitive's local space into the model: frames, rotations,
// and wraps onto surfaces (Loft::wrap). Normals follow the warp.
inline Warp frame(const Vec3& o, const Vec3& x, const Vec3& y, const Vec3& z) {
    return [=](const Vec3& p) { return o + x * p.x + y * p.y + z * p.z; };
}
inline Warp at(const Vec3& o) { return frame(o, Vec3(1,0,0), Vec3(0,1,0), Vec3(0,0,1)); }
inline Warp atRot(const Vec3& o, float rx, float ry, float rz) {
    Quat q = Quat::rotY(ry) * Quat::rotX(rx) * Quat::rotZ(rz);
    return frame(o, rotate(q, Vec3(1,0,0)), rotate(q, Vec3(0,1,0)), rotate(q, Vec3(0,0,1)));
}
inline Warp comp(const Warp& outer, const Warp& inner) { return [=](const Vec3& p) { return outer(inner(p)); }; }

// Applies the warp, computes tangents and the unwrap stretch, assigns weights
// and appends the piece to PCS. Every primitive ends with it.
void finalizePiece(Piece& P);
// Turns a finished piece inside out: normals, handedness and winding.
void flipPiece(Piece& P);
void windByNormals(Piece& P);                             // each triangle turned to face the normals of its corners
// Copies pieces [first, first+count) through the warp w (which may mirror):
// the copies keep the unwrap, share the atlas rectangle of their original and
// are painted once, by it. For parts a thing repeats: four wheels, bolts.
// The paint must not depend on where the original sits (use its own frame).
void instancePieces(int first, int count, const Warp& w);
// Flips the last piece if its middle vertex faces against `out`. Returns true if it did.
bool faceOutward(const Vec3& out);
bool faceAwayFrom(const Vec3& centre);    // out = middle vertex - centre
bool faceToward(const Vec3& centre);      // out = centre - middle vertex

// ------------------------------------------------------------- primitives ---
// Grid surface from base(u,v), u and v in 0..1, optionally displaced along its
// normal by disp(u,v). W x H is the unwrap size in metres.
void addGrid(int nu, int nv, float W, float H, bool closedU, const Surf& base, const Disp& disp, float sgn = 1.0f, float edgeBand = 0.0f);

// Loft: a tube through cross-section nodes (centre, half widths rx/rz, superellipse
// power, forward tilt), interpolated with Catmull-Rom. u runs round the section
// (0 back, .25 +x, .5 front, .75 -x), t along the tube.
struct LN { Vec3 c; float rx, rz, pw, tilt; };
struct Loft {
    std::vector<LN> n; std::vector<float> s; float len = 0;
    Disp shape;
    Loft() {}
    Loft(std::vector<LN> k);
    static float cr(float a, float b, float c, float d, float t) {
        float m1 = (c-a)*.5f, m2 = (d-b)*.5f, t2 = t*t, t3 = t2*t;
        return (2*t3-3*t2+1)*b + (t3-2*t2+t)*m1 + (-2*t3+3*t2)*c + (t3-t2)*m2;
    }
    LN node(float t) const;
    Vec3 P(float u, float t) const;
    Vec3 N(float u, float t) const;
    float tOfY(float y) const;
    float circ() const;
    // local x along the circumference, y up, z out of the surface
    Warp wrap(float uc, float yc, float off = 0) const;
};
void addLoft(const Loft& L, float t0, float t1, float step, const Disp& disp, float off = 0);

// Rounded box of half extents h, corner radius r. faces: bit0 +x, 1 -x, 2 +y,
// 3 -y, 4 +z, 5 -z. puff bulges each face outward like a stuffed pouch.
void addBox(const Vec3& h, float r, int faces = 63, float puff = 0);

// Closed outline in local XY with a fillet radius per corner, extruded along Z
// by +-half with a bevel. caps: bit0 +z, bit1 -z.
struct P2 { float x, y, r; };
struct PN { float x, y, nx, ny; };
std::vector<PN> fillet(const std::vector<P2>& in);
std::vector<uint32_t> earclip(const std::vector<PN>& p);
void addExtrude(std::vector<P2> prof, float half, float bev, int caps = 3);

// Profile of (z, r) revolved round local Z.
void addLathe(const std::vector<std::pair<float,float>>& pr, int segs = 20);

// Rounded rectangle 2hw x 2ht swept along a Catmull-Rom path; `out` gives the
// outer side at each point. rnd < 0: corner radius from the smaller half size.
void addSweep(const std::vector<Vec3>& pts, const std::vector<Vec3>& out, float hw, float ht, bool closed, float step = .01f, float rnd = -1);
// Round cable of radius r through points.
void addCable(const std::vector<Vec3>& pts, float r, float step = .008f);
