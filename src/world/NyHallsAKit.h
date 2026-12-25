// =============================================================================
//  NyHallsAKit.h - rooms, and what they are furnished with.
//
//  A building is a mass, and its rooms are boxes taken out of it: mass() leaves
//  the solids that remain, so walls, floors and ceilings need not be counted one
//  by one. What shows of a room is drawn apart: walls with ways through them,
//  floors, coffers, stairs. Everything stands in plan coordinates (u, y, v).
//
//  Windows are one way glass. The pane of a facade faces the street and is not
//  there from behind, so an opening in the inner wall behind it looks out over
//  the real city.
//
//  Furniture is made in a Face: x to its right as one looks at it, d out toward
//  whoever looks, y up from its own foot.
// =============================================================================
#pragma once
#include "NyLandmarksAKit.h"
#include "../game/Shops.h"
#include <algorithm>
#include <deque>

namespace pm { namespace nya {

struct Box3 { float u0, u1, y0, y1, v0, v1; };

const Vec3 kBrass(.52f, .36f, .13f), kOak(.27f, .165f, .085f), kWalnut(.15f, .085f, .045f), kCream(.66f, .61f, .50f);
const Vec3 kLeather(.16f, .045f, .03f), kBottle(.05f, .16f, .10f), kLinen(.70f, .68f, .62f);

// Like NyPatches, but a part stays where it is when another is begun: a room holds
// on to several at once.
class Patches {
public:
    Patches(float size, float range) : m_size(size), m_range(range) {}
    NyPart& at(const Vec3& p);
    void into(NyDetail& d);
private:
    struct Cell { int x, z; NyPart part; };
    float m_size, m_range;
    std::deque<Cell> m_cells;
};

struct Inside {
    Site& s;
    const Plan& p;
    // Furniture, and the shape of the rooms, each to its own distance: a small room
    // behind walls need not be drawn from the far end of the building.
    Patches things, forms, shells{ 80.0f, 250.0f };
    explicit Inside(Site& site, float thing_ = 70.0f, float form_ = 110.0f)
        : s(site), p(site.plan), things(std::min(20.0f, .5f * thing_), thing_), forms(std::min(30.0f, .5f * form_), form_) {}
    ~Inside() { things.into(s.out); forms.into(s.out); shells.into(s.out); }
    Inside(const Inside&) = delete;
    Inside& operator=(const Inside&) = delete;

    Vec3 at(float u, float y, float v) const { return p.at(u, y, v); }
    NyPart& thing(const Vec3& q) { return things.at(q); }
    NyPart& thing(float u, float v) { return things.at(p.at(u, 0, v)); }
    NyPart& form(float u, float v) { return forms.at(p.at(u, 0, v)); }
    // What can be seen through a door from across the street.
    NyPart& shell(float u, float v) { return shells.at(p.at(u, 0, v)); }
    float rnd(float a, float b) { return a + (b - a) * s.rnd(); }

    void lamp(const Vec3& q, float power = 150.0f, float range = 14.0f, const Vec3& colour = Vec3(1.0f, .80f, .56f));
    // One that lights the ceiling as well: a great hall has a few.
    void glowLamp(const Vec3& q, float power, float range);
    void room(const Box3& b, float ambient, float muffle, const char* name);
    // `turn`: which way the player faces there; see stand().
    void place(NyUse use, float u, float y, float v, float turn, const char* name, int id = 0, float radius = 1.2f);
    void lift(float u, float y, float v, float turn, float u1, float y1, float v1, const char* name);
    // A Face standing free. turn 0 looks at the front street, a quarter turn along
    // +u, half a turn into the block.
    Face stand(float u, float y, float v, float turn) const;
};
// JobKind (src/game/Jobs.h) of the work given out at these buildings.
const int kParcels = 2, kGuide = 6, kPhoto = 7, kFinds = 11;
const float kToFront = 0, kToRight = 0.5f * PI, kToBack = PI, kToLeft = 1.5f * PI;

// ---------------------------------------------------------------- the mass ---
void mass(Site& s, const Box3& whole, const std::vector<Box3>& voids, Surface k = Surface::Stone);
void solidOn(Site& s, const Face& f, float x0, float x1, float y0, float y1, float d0, float d1, Surface k = Surface::Wood);
Box3 boxOf(const Plan& p, const Face& f, float x0, float x1, float y0, float y1, float d0, float d1);

// Pavement taken away, and rooms below it, in plan coordinates.
void cutGround(Site& s, float u0, float u1, float v0, float v1);
void vaultGround(Site& s, float u0, float u1, float v0, float v1);

// ------------------------------------------------------------------- walls ---
// bar() with its back: a thing that stands free.
void crate(SimpleMeshData& m, const Face& f, float x0, float x1, float y0, float y1, float d0, float d1, const Vec3& col, unsigned skip = kNoFoot);
struct Gap { float x0, x1, y0, y1; };
void holed(SimpleMeshData& m, const Face& f, float x0, float x1, float y0, float y1, const std::vector<Gap>& gaps, float d, const Vec3& col);
// The sides and head of an opening, going back `deep` from the wall.
void reveal(SimpleMeshData& m, const Face& f, const Gap& g, float deep, const Vec3& col, bool sill = false);
void casing(SimpleMeshData& m, const Face& f, const Gap& g, float wide, float out, const Vec3& col);
// Walls 0..3 as Plan::wall counts them, seen from inside the box. Heights stay the plan's.
Face inner(const Plan& p, const Box3& b, int wall);
float along(const Box3& b, int wall, float planCoord);
struct Way { int wall; float a, b, y0, y1; };              // an opening: wall, from a to b in u or v
struct Dress {
    NySkin skin = NySkin::Plaster, dadoSkin = NySkin::Wood;
    Vec3 wall = kCream, dadoCol = kOak, trim = kCream;
    float dado = 0, skirt = .22f, crown = .5f, crownOut = .35f;
    int wallsDrawn = 15;                                      // a bit for each wall
};
void walls(Inside& h, NyPart& q, const Box3& b, const std::vector<Way>& ways, const Dress& d);
// Lengths of a wall that no gap interrupts at height y.
std::vector<Gap> spans(float x0, float x1, float y, const std::vector<Gap>& gaps);
// The inner side of a windowWall(): same bays, same floors.
void lining(SimpleMeshData& m, SimpleMeshData& frames, const Face& f, float x0, float x1, float y0, float y1, int floors, const Grid& g, float deep, const Vec3& col, const Vec3& frame);

// ------------------------------------------------------ floors and ceilings ---
template <class Colour>
void tiles(Inside& h, SimpleMeshData& m, const Box3& b, float y, float size, const std::vector<Box3>& holes, Colour colour) {
    const int nu = std::max(1, (int)std::lround((b.u1 - b.u0) / size)), nv = std::max(1, (int)std::lround((b.v1 - b.v0) / size));
    std::vector<NyRect> cut;
    for (const Box3& q : holes) cut.push_back({ q.u0, q.v0, q.u1, q.v1 });
    const float su = (b.u1 - b.u0) / (float)nu, sv = (b.v1 - b.v0) / (float)nv;
    for (int i = 0; i < nu; ++i) for (int k = 0; k < nv; ++k)
        for (const NyRect& r : nyWithout({ b.u0 + su * (float)i, b.v0 + sv * (float)k, b.u0 + su * (float)(i + 1), b.v0 + sv * (float)(k + 1) }, cut))
            nymesh::facing(m, Vec3(0, 1, 0), h.at(r.x0, y, r.z0), h.at(r.x1, y, r.z0), h.at(r.x1, y, r.z1), h.at(r.x0, y, r.z1), colour(i, k, nu, nv));
}
// A flat piece looking up or down.
void flat(Inside& h, SimpleMeshData& m, float u0, float u1, float v0, float v1, float y, bool up, const Vec3& col);
void coffers(Inside& h, NyPart& q, const Box3& b, float y, int nu, int nv, float rib, float deep, const Vec3& col, const Vec3& pan, bool rosette);

// A ceiling that climbs to its middle in `steps`, light lying behind every edge.
void cove(Inside& h, NyPart& q, const Box3& b, float y, int steps, float in, float up, const Vec3& col, const Vec3& pan, const Vec3& edge);
// Where a point of the world stands in the plan: u, y, v.
Vec3 inPlan(const Plan& p, const Vec3& q);

// ------------------------------------------------------------------ stairs ---
// f stands at the middle of the foot, its d the way up. Sides go down to `base`,
// measured from the foot.
void flight(Inside& h, SimpleMeshData& m, const Face& f, float wide, float high, int steps, float tread, float base, const Vec3& col, const Vec3& riser);
enum class Rail { Iron, Deco, Cable, Marble };
void railing(Inside& h, const Vec3& a, const Vec3& b, float high, Rail kind, bool solid = true);

// ------------------------------------------------------------------- doors ---
// A doorway to the street, its leaves standing open inward; glass over its head.
void openDoors(Site& s, const Face& f, float x0, float x1, float y0, float y1, float d, const Vec3& frame);
// A row of lift doors along a wall: the one numbered `open` is a car one can step
// into, and its box is given back to be taken out of the mass.
enum class LiftArt { Sunrise, Fan, Bronze };
Box3 lifts(Inside& h, const Face& f, float x0, float step, int count, int open, float y, LiftArt art);
void shopfront(Inside& h, const Face& f, float x0, float x1, float high, const char* name, const Vec3& frame, const Vec3& board, bool doorLeft);

// ------------------------------------------------------------------ lights ---
// Glass rings, `r` wide, hung by `drop` from the point given; its lamp is added.
enum class Light { Rings, Lantern, Tiers, Sputnik, Dish, Globe };
void pendant(Inside& h, const Vec3& from, float drop, float r, Light kind, float power);
void sconce(Inside& h, const Face& f, float x, float y, float size, Light kind);
void deskLamp(NyPart& q, const Vec3& foot, const Vec3& along, const Vec3& shade);

// --------------------------------------------------------------- furniture ---
enum class Seat { Slat, Shell, Stool, Club };
void chair(NyPart& q, const Face& f, Seat kind, const Vec3& col);
void roundTable(NyPart& q, const Vec3& foot, float r, const Vec3& top, bool cloth);
// Two pews back to back, high in the middle; solid.
void pew(Inside& h, float u, float y, float v, float turn, float len, const Vec3& wood);
// A counter `len` long whose front is at d = 0, going back; solid.
void counter(Inside& h, const Face& f, float x0, float x1, float high, float deep, NySkin skin, const Vec3& body, const Vec3& top, int panels);
void till(NyPart& q, const Face& f, float x, float y, float d);
void palm(Inside& h, float u, float y, float v, float high, const Vec3& pot);
void books(Inside& h, const Face& f, float x0, float x1, float y0, int shelves, float shelf, float bookWidth, const Vec3& wood);
enum class Goods { Bottles, Boxes, Tins, Hats, Flowers, Papers, Sweets };
// Shelves against a wall, `rows` of them, filled.
void stock(Inside& h, const Face& f, float x0, float x1, float y0, int rows, float row, float deep, Goods kind, const Vec3& wood);
void dial(SimpleMeshData& metal, SimpleMeshData& glow, const Vec3& c, const Vec3& r, const Vec3& n, float radius, const Vec3& rim);
void stanchions(Inside& h, const std::vector<Vec3>& posts, const Vec3& rope);
enum class Picture { Fields, Bars, Discs, Strokes, Harbour, Portrait, Hills, Chart };
void painting(Inside& h, const Face& f, float cx, float y0, float w, float high, Picture kind, const Vec3& frame);

void sign(Inside& h, const Face& f, float cx, float y, float size, const std::string& t, const Vec3& board, const Vec3& ink, bool lit);

} } // namespace pm::nya
