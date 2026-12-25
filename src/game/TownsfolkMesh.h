// =============================================================================
//  TownsfolkMesh.h - the needle and thread of the townsfolk's wardrobe.
//
//  Everything somebody wears or is made of is a TfSheet: a grid of points, each
//  held by up to four bones, open or closed round. Whoever makes one walks along
//  u and up v so that u x v looks outwards; nothing has to be turned later.
//
//  A TfShape is a surface one can ask about: where is it at (u, v), and who holds
//  it there. Cloth is cut from the shape of the body plus some ease; a pocket, a
//  tie or an eyebrow is cut from the shape of what it lies on, so it bends with it
//  and cannot come through.
//
//  No graphics card in here: TownsfolkDraw.cpp uploads what comes out.
// =============================================================================
#pragma once
#include <functional>
#include <string>
#include <vector>
#include "../anim/Skeleton.h"
#include "../render/Renderer.h"

namespace pm {
namespace tfolk {

// ---- who holds a point -----------------------------------------------------------------
struct TfHold {
    int   bone[4] = { 0, 0, 0, 0 };
    float w[4] = { 0, 0, 0, 0 };
    static TfHold on(int b) { TfHold h; h.bone[0] = b; h.w[0] = 1.0f; return h; }
    TfHold& add(int b, float weight);            // the four strongest stay
    TfHold& even();                              // they come to one
    float of(int b) const { float s = 0; for (int i = 0; i < 4; ++i) if (bone[i] == b) s += w[i]; return s; }
};
TfHold mixHold(const TfHold& a, const TfHold& b, float t);

// ---- what it is made of ----------------------------------------------------------------
enum class TfStuff : uint8_t { Skin = 0, Eye, Cloth, Wool, Shiny, Leather, Hair, Metal, Plastic, Glass, Count };
struct TfPaint {
    Vec3    col = Vec3(0.5f, 0.5f, 0.5f);
    TfStuff stuff = TfStuff::Cloth;
    bool    dye = false;                         // goes into the part that is tinted when it is drawn
    TfPaint() = default;
    TfPaint(const Vec3& c, TfStuff s = TfStuff::Cloth, bool d = false) : col(c), stuff(s), dye(d) {}
    TfPaint times(float k) const { TfPaint p = *this; p.col = p.col * k; return p; }
};

// ---- a smooth line through a few points, which never swings past them --------------------
class TfCurve {
public:
    TfCurve() = default;
    TfCurve(std::initializer_list<std::pair<float, float>> points);
    float operator()(float x) const;
private:
    std::vector<std::pair<float, float>> m_p;
    std::vector<float> m_slope;
};

struct TfUV { float u = 0, v = 0; };

struct TfShape {
    std::function<Vec3(float, float)>   pos;
    std::function<TfHold(float, float)> hold;
    Vec3 normal(float u, float v) const;
    Vec3 off(float u, float v, float lift) const { return pos(u, v) + normal(u, v) * lift; }
};

struct TfSheet {
    int  cols = 0, rows = 0;
    bool wrap = true;                            // the last column is sewn to the first
    bool low = false, high = false;              // closed below the first row, above the last
    bool flat = false;                           // closed by a seam, not by a middle: for what is thin
    std::vector<Vec3>   p;
    std::vector<TfHold> h;
    std::vector<float>  ao;                      // 1 open to the sky .. 0 in a fold
    std::vector<Vec3>   tone;                    // times the paint: blush, stubble, a worn knee
    std::vector<uint8_t> crease;                 // by row: an edge there, not a bend

    TfSheet() = default;
    TfSheet(int rows_, int cols_, bool wrap_) { size(rows_, cols_, wrap_); }
    void  size(int rows_, int cols_, bool wrap_);
    int   id(int r, int c) const { return r * cols + (wrap ? (c + cols) % cols : c); }
    Vec3& at(int r, int c) { return p[(size_t)id(r, c)]; }
    const Vec3& at(int r, int c) const { return p[(size_t)id(r, c)]; }
    int   cells() const { return wrap ? cols : cols - 1; }
    void  shade(int r, float k) { for (int c = 0; c < cols; ++c) ao[(size_t)id(r, c)] = k; }
};

// ---- ways to get one -------------------------------------------------------------------
std::vector<float> spread(float a, float b, int n);                     // n values, both ends in
std::vector<float> spread(float a, float b, int n, std::initializer_list<float> must);   // and these, whatever n is
std::vector<float> onceRound(int n, float from = 0.0f);                 // without the end

// us x vs of a shape; `wrap` when the us go once round.
TfSheet loft(const TfShape& s, const std::vector<float>& us, const std::vector<float>& vs, bool wrap);
// Lies on a shape: (s, t) in 0..1 x 0..1 say where. `rim` turns its edge down to the shape.
TfSheet patch(const TfShape& on, int nu, int nv, const std::function<TfUV(float, float)>& where, float lift, bool rim = false);
// A band once round, with thickness: belts, cuffs, bands on hats.
TfSheet band(const TfShape& on, const std::vector<float>& us, float v0, float v1, float lift);
// A piece of a shape with a back to it: hair that hangs, a shawl, a cape.
TfSheet slab(const TfShape& s, const std::vector<float>& us, const std::vector<float>& vs, float thick);
// Along a line. Radii are across `side` and across the other way.
struct TfBead { Vec3 p; float rx = 0.01f, rz = 0.01f; TfHold h; };
TfSheet tube(const std::vector<TfBead>& line, int cols, const Vec3& side, bool lowCap = true, bool highCap = true);
TfSheet ball(const Vec3& mid, const Vec3& radii, const TfHold& h, int cols, int rows);
// A box with soft edges, x across, y up, z ahead, before `turn`.
TfSheet block(const Vec3& mid, const Vec3& half, const Quat& turn, const TfHold& h, float soft = 4.0f, int cols = 8);

// ---- the finished thing ----------------------------------------------------------------
struct TfPiece {
    std::string name;
    int      layer = 0;                          // what lies over what: a test asks whether it still does
    uint32_t from[2] = { 0, 0 }, to[2] = { 0, 0 };        // its indices in both parts
    bool     closed = false;
};
struct TfMesh {
    struct Part { std::vector<SkinVertex> v; std::vector<uint32_t> idx; };
    Part part[2];                                // as they are; tinted
    std::vector<TfPiece> pieces;
    int  triangles() const { return (int)((part[0].idx.size() + part[1].idx.size()) / 3); }
};

// Row -1 is what closes the sheet below, row rows - 1 what closes it above. Null: nothing there.
using TfPainter = std::function<const TfPaint*(int row, int col)>;

class TfNeedle {
public:
    TfNeedle(TfMesh& out, int detail_) : detail(detail_), m_out(out) {}
    const int detail;                            // 0 near .. 2 far
    int  n(int near_, int mid, int far_) const { return detail == 0 ? near_ : detail == 1 ? mid : far_; }
    void sew(const char* name, int layer, const TfSheet& s, const TfPainter& paint);
    void sew(const char* name, int layer, const TfSheet& s, const TfPaint& paint);
    // Points are moved to where they belong once, at the end: a bigger head, a bent back.
    void finish(const std::function<void(Vec3&, const TfHold&)>& move);
private:
    TfMesh& m_out;
    std::vector<TfHold> m_held[2];
    void put(int part, const Vec3& p, const Vec3& n, const Vec3& t, float u, float v, const Vec3& tone, float ao, const TfHold& h, const TfPaint& paint);
};

} // namespace tfolk
} // namespace pm
