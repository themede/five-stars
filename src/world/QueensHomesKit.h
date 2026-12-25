// =============================================================================
//  QueensHomesKit.h - shared by QueensHomes*.cpp only: a plot of the third borough,
//  and the things its people put on one.
//
//  A Plot is a house of the plan with what its maker has to know: where the panes
//  of its walls are, how deep its yard is and what lies behind it, which builder's
//  group it belongs to. It hands out Kits (NyStreetKit.h) that draw in the house's
//  own frame: x to its right as it looks at the street, z = 0 at the front wall and
//  out from there, so the drive of a detached house is at negative x.
// =============================================================================
#pragma once
#include <vector>
#include "QueensKit.h"
#include "NyHallsAKit.h"
#include "NyRoofsKit.h"
#include "NyStreetKit.h"

namespace pm { namespace queenspart { namespace qhomes {
using S = NySkin;
using Mesh = SimpleMeshData;
using nystreet::Kit; using nystreet::Frame;
using nystreet::Right; using nystreet::Left; using nystreet::Top; using nystreet::Under; using nystreet::Front; using nystreet::Back;
using nystreet::Sides; using nystreet::Standing; using nystreet::Whole;
namespace ink = nystreet::ink;
constexpr int kOnWall = Right | Left | Top | Under | Front, kFace3 = Right | Left | Front, kSides3 = Front | Back | Top;

// How far each layer is seen. What makes the outline of a street never goes away.
struct Layers {
    nya::Patches roof{ 160, 0 }, body{ 48, 74 }, fine{ 36, 40 }, yard{ 48, 56 }, cars{ 48, 92 };
    void into(NyDetail& out) { roof.into(out); body.into(out); fine.into(out); yard.into(out); cars.into(out); }
};
// Fences are walls to a body. Lengths that meet on one line become one solid.
class Runs {
public:
    void add(const Vec3& a, const Vec3& b, float high, float thick);
    void into(NyDetail& out);
private:
    struct Run { bool ew; float line, lo, hi, high, thick; };
    std::vector<Run> m_all;
};

enum class Behind { Yard, Lane, Strip };                  // another yard; a lane between garages; open ground
struct Plot {
    const House& h;
    NyDetail&    out;
    Layers&      L;
    Runs&        runs;
    Frame    f;                                           // front wall, middle, looking at the street
    float    half = 0, deep = 0, front = 0, room = 0;     // room: from the back wall to what is behind
    Behind   behind = Behind::Yard;
    int      nth = 0, count = 1;                          // in its row, counted from one end
    float    next = 1;                                    // the next house stands at +x or at -x
    uint32_t group = 1;                                   // the same for all that one builder put up together
    nyhouse::Bays pane[4];                                // front, back, right, left
    S        wall = S::Brick;                              // what its walls are of
    bool     open = true;                                 // no tree or lamp between its door and the kerb
    bool     real = false;                                // one can go in: its doors are nobody's to paint on
    mutable uint32_t rng = 1;

    Kit kit(nya::Patches& l, float z) const { return Kit(l.at(f.at(0, 0, z)), out, f); }
    Kit roof() const { return kit(L.roof, -.5f * deep); }
    Kit body() const { return kit(L.body, 0); }
    Kit fine() const { return kit(L.fine, 1.5f); }
    Kit cars() const { return kit(L.cars, 0); }
    // Behind the house: z = 0 at the back wall and away from it, x to the house's left.
    Kit yard() const { return kit(L.yard, -deep - .5f * room).in(0, 0, -deep, PI); }
    float f01() const { return rnd(rng); }
    float in(float a, float b) const { return pick(rng, a, b); }
    int   n(int k) const { return dice(rng, k); }
    bool  chance(float p) const { return rnd(rng) < p; }
    void  fenceSolid(float x0, float z0, float x1, float z1, float high, float thick = .06f) const { runs.add(f.at(x0, 0, z0), f.at(x1, 0, z1), high,
        thick); }
};

void terrace(const Plot& p);
void terraceYard(const Plot& p);
void detached(const Plot& p);
void flats(const Plot& p);
// The pieces of a detached plot, for the house with its door open as well.
void frontYard(const Plot& p, float pathX, float pathZ);
void driveway(const Plot& p, bool van);
void backGarden(const Plot& p);
void roofOver(const Plot& p, Kit& r, Kit& b, const Vec3& tiles, int kind);
void porchFloor(const Plot& p, Kit& b, float x0, float x1, float deep, float stepX, const Vec3& boards);
void porchLid(Kit& r, float x0, float x1, float deep, const Vec3& tiles);
void porchPost(Kit& b, float x, float z, float y0, float y1, int look, const Vec3& col);
void porchRail(const Plot& p, Kit& b, Kit& k, float x0, float x1, float z, const Vec3& col);
void openHouse(const Here& here, Layers& L, Runs& runs, NyDetail& out);       // QueensHomesInside: Site::Home
void beyond(NyDetail& out);                                                // QueensHomesFlats: what lies past the last row
void kerbLife(const Here& h, Layers& L, NyDetail& out);                    // QueensHomesKerb

// ---- colours ----------------------------------------------------------------
// a wooden house's porch: its floor, its roof's edge, where that meets the wall
constexpr float kPorch = .36f, kEave = 2.86f, kLean = 3.30f;
const Vec3 kDoors[9] = { { .30f, .05f, .04f }, { .05f, .16f, .10f }, { .05f, .10f, .22f }, { .20f, .11f, .06f }, { .60f, .59f, .55f },
    { .035f, .035f, .04f }, { .42f, .24f, .06f }, { .10f, .26f, .27f }, { .34f, .20f, .10f } };
const Vec3 kCloth[8] = { { .05f, .22f, .12f }, { .42f, .06f, .05f }, { .07f, .14f, .34f }, { .44f, .26f, .08f }, { .26f, .28f, .29f },
    { .36f, .10f, .16f }, { .12f, .34f, .36f }, { .52f, .42f, .12f } };
const Vec3 kBloom[7] = { { .66f, .07f, .10f }, { .70f, .30f, .40f }, { .72f, .56f, .08f }, { .70f, .68f, .62f }, { .40f, .16f, .48f },
    { .72f, .28f, .06f }, { .22f, .26f, .60f } };
const Vec3 kShingle[6] = { { .16f, .145f, .14f }, { .23f, .13f, .10f }, { .13f, .17f, .16f }, { .20f, .18f, .155f }, { .11f, .115f, .13f },
    { .26f, .20f, .15f } };
const Vec3 kVinyl(.68f, .67f, .64f), kLeafy(.42f, .60f, .30f), kTurf(.66f, .76f, .51f), kEarth(.16f, .11f, .07f), kFlag(.40f, .39f, .37f),
    kDrive(.47f, .46f, .44f),
           kZinc(.46f, .48f, .49f), kGilt(.60f, .44f, .12f), kPine(.46f, .34f, .20f), kPink(.72f, .26f, .34f), kPoolBlue(.10f, .42f, .52f),
               kPlaster(.62f, .60f, .55f);

// ---- shapes -----------------------------------------------------------------
void slab(Kit& k, Mesh& m, float x0, float x1, float y0, float y1, float z0, float z1, const Vec3& col, int faces = Standing);
// A sheet looking along +z (or -z).
void face(Kit& k, Mesh& m, float x0, float x1, float y0, float y1, float z, const Vec3& col, bool back = false);
void slat(Kit& k, Mesh& m, float x, float y0, float y1, float z, float hx, const Vec3& col);
struct Fold { float d, y; };                              // a roof's section, from one eave over to the other
// A roof along x (or along z) with a section like a tent, a barn or a saltbox; wall in its gables.
void folded(Kit& k, bool alongX, float cx, float y, float cz, float run, const std::vector<Fold>& p, float over, const Vec3& tiles, S wall,
    const Vec3& tint, const Vec3& trim);
void dormer(Kit& k, float x, float y, float z, float half, float high, float back, const Vec3& tiles, S wall, const Vec3& tint);
void chimney(Kit& k, float x, float z, float y0, float y1, const Vec3& brick, int pots);
void sash(Kit& k, float x, float y, float z, float hw, float hh, const Vec3& frame, int cols = 2);
void awning(Kit& k, float x0, float x1, float y, float z, float out, float drop, const Vec3& a, const Vec3& b, int stripes);
// Floor at y; its frame stands out over any pane of the wall behind it.
void doorway(Kit& far_, Kit& fine, float x, float y, float z, float out, const Vec3& leaf, const Vec3& trim, int look, float head = 2.02f,
    float cap = .50f);
void number(Kit& k, float x, float y, float z, float high, int street, int house, const Vec3& col);

enum class Fence { Iron, Steel, Wall, Links, Pickets, Hedge, Balusters, Count };
// in front, along x; posts: 1 at x0, 2 at x1
void fence(Kit& body, Kit& fine, float x0, float x1, float z, Fence kind, const Vec3& col, int posts = 3);
// between two plots, along z: 0 boards, 1 links, 2 vinyl, 3 low hedge
void sideFence(Kit& k, float x, float z0, float z1, int kind, const Vec3& col, float high);

// ---- things -----------------------------------------------------------------
void bush(Kit& k, float x, float y, float z, float r, const Vec3& col, int sides = 5);
void rose(Kit& k, float x, float z, float high, const Vec3& bloom, uint32_t& rng);
void bed(Kit& k, float x0, float x1, float z0, float z1, const Vec3& soil, const Vec3& edge);
void flowers(Kit& k, float x0, float x1, float z0, float z1, int n, uint32_t& rng);
void saint(Kit& k, float x, float z);
void lion(Kit& k, float x, float y, float z, const Vec3& stone);
void flamingo(Kit& k, float x, float z, float yaw);
void gnome(Kit& k, float x, float z, const Vec3& hat);
void figWrapped(Kit& k, float x, float z, float high, const Vec3& wrap);
void canes(Kit& k, float x0, float x1, float z0, float z1, int rows, uint32_t& rng);
void bin(Kit& k, float x, float z, const Vec3& col);
void trashCan(Kit& k, float x, float z);
void gardenChair(Kit& k, float x, float z, float yaw, const Vec3& col);
void lawnChair(Kit& k, float x, float z, float yaw, const Vec3& web);        // folding, aluminium tube and webbing
void table(Kit& k, float x, float z, float hx, float hz, float y, const Vec3& col);
void washing(Kit& k, const Vec3& a, const Vec3& b, uint32_t& rng);
void shed(Kit& k, float x, float z, float hx, float hz, const Vec3& col);
void arbour(Kit& k, float x0, float x1, float z0, float z1, uint32_t& rng);
void pool(Kit& k, float x, float z, float r);
void barbecue(Kit& k, float x, float z, int look);
void swing(Kit& k, float x, float z);
void trampoline(Kit& k, float x, float z, float r);
void treeHouse(Kit& k, float x, float z, float y, const Vec3& col);
void dogHouse(Kit& k, float x, float z, float yaw, const Vec3& col);
void slide(Kit& k, float x, float z);
void hoop(Kit& k, float x, float z, float y, bool pole);                     // the board looks along +z
void garage(Kit& k, float x0, float x1, float z0, float z1, const Vec3& wall, const Vec3& door, int look);   // its door at z1
void dish(Kit& k, float x, float y, float z, float yaw);
void letterBox(Kit& k, float x, float z, const Vec3& col);
void library(Kit& k, float x, float z, const Vec3& col, uint32_t& rng);
void pram(Kit& k, float x, float z, const Vec3& col);
void flagOn(Kit& k, float x, float y, float z, const Vec3& a, const Vec3& b);
}}} // namespace pm::queenspart::qhomes
