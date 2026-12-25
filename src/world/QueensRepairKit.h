// =============================================================================
//  QueensRepairKit.h - what the workshops, the stores, the studios and the three
//  houses of worship of the third borough are put together from.
//
//  Everything is drawn with nyshop::Pen: x along a thing, y up, +z the way its front
//  looks. A Hand is one such frame with four pens in it, one for each distance a
//  thing is worth seeing from; the pieces of a wall with doors and windows in it, a
//  roof, a lorry, a stack of tyres are said once here.
// =============================================================================
#pragma once
#include <deque>
#include "NyShopsKit.h"
#include "NyStreetKit.h"
#include "QueensKit.h"
#include "../game/Jobs.h"

namespace pm { namespace queenspart {
void church(NyDetail& out);
void temple(NyDetail& out);
void mosque(NyDetail& out);

namespace works {
using nyshop::Pen; using nyshop::Frame; using nyshop::Dice;
namespace ink = nyshop::ink;
using K = NySkin;
enum : int { fR = 1, fL = 2, fT = 4, fU = 8, fF = 16, fB = 32, fStand = 55, fAll = 63, fSides = 51 };

// Parts by the ground they stand on, one set for each range. A part stays where it is
// when another is begun (NyPatches moves them), so several pens can be held at once.
class Sheets {
public:
    // `reach`: a share of those ranges, where a great deal stands close together.
    // `patch`: a share of the size of the patches: smaller ones, and fewer triangles are near at once.
    explicit Sheets(NyDetail& o, float reach = 1.0f, float patch = 1.0f) : out(o), m_reach(reach), m_patch(patch) {}
    ~Sheets();
    Sheets(const Sheets&) = delete;
    Sheets& operator=(const Sheets&) = delete;
    enum Level { Bulk = 0, Trim, Things, Bits, Levels };          // always; 150 m; 80 m; 40 m
    NyPart& at(Level l, const Vec3& p);
    NyDetail& out;
private:
    struct Cell { int x, z; NyPart part; };
    std::deque<Cell> m_cells[Levels];
    float m_reach, m_patch;
};

struct Hand {
    Sheets& s;
    Frame f;
    Pen bulk, trim, kit, bits;
    Hand(Sheets& s_, const Frame& f_) : s(s_), f(f_), bulk(s_.at(Sheets::Bulk, f_.o), s_.out, f_), trim(s_.at(Sheets::Trim, f_.o), s_.out, f_),
        kit(s_.at(Sheets::Things, f_.o), s_.out, f_), bits(s_.at(Sheets::Bits, f_.o), s_.out, f_) {}
    // Standing in this one, turned by quarters; its patches are those of where it stands.
    Hand in(float x, float y, float z, int quarters = 0) const { return Hand(s, bulk.in(x, y, z, quarters).f); }
    Vec3 at(float x, float y, float z) const { return f.at(x, y, z); }
    float yaw(float x, float z) const { const Vec3 d = f.dir(x, 0, z); return std::atan2(d.x, d.z); }
    void solid(float x0, float x1, float y0, float y1, float z0, float z1, Surface k = Surface::Stone) { bulk.solid(x0, x1, y0, y1, z0, z1, k); }
    void look(float x, float y, float z, const char* name) const { place(s.out, NyUse::Look, at(x, y, z), name); }
    void seat(float x, float y, float z, float fx, float fz, const char* name) const {
        place(s.out, NyUse::Seat, at(x, y, z), name, yaw(fx, fz), 0, .9f); }
    // burns by day
    void lamp(float x, float y, float z, const Vec3& col, float power, float range) const { roomLamp(s.out, at(x, y, z), col, power, range); }
    void street(float x, float y, float z, const Vec3& col, float power, float range) const {
        s.out.lamps.push_back({ at(x, y, z), col, power, range, 70, 24 }); }
    void room(float x0, float x1, float y0, float y1, float z0, float z1, const char* name, float ambient, float muffle) const;
};

// ---- walls and roofs ---------------------------------------------------------
struct Coat { K skin; Vec3 col; };
// An opening. The upper `arch` metres of it close in a curve: 1 round, 2 pointed, 3 keel shaped.
// `open`: to walk through though it starts higher up, as the door of a gallery does.
struct Way { float a, b, y0, y1, arch = 0; int cut = 2; bool open = false; };
float archAt(int cut, float t);                                   // -1..1 across: 0..1 of the arch's height
// A wall along x whose front is at z1 and whose back is at z0. Openings that reach down to a
// foot's step are open to walk through; windows are solid. In order, and apart.
void wallAt(Pen& p, float x0, float x1, float y0, float y1, float z0, float z1, const std::vector<Way>& ways, const Coat& front, const Coat& back,
            Surface k = Surface::Stone, bool solid = true, int ends = fR | fL | fT);
// The same along z, its outer face at x looking to `side`. Openings and ends by depth, -z.
void flank(const Pen& p, float side, float x, float d0, float d1, float y0, float y1, float thick, std::vector<Way> ways, const Coat& outer,
    const Coat& inner,
           Surface k = Surface::Stone, bool solid = true, int ends = fR | fL | fT);
Pen beside(const Pen& p, float side, float x);                    // the pen flank() draws with: x' is depth for side +1, -depth for -1
void gableEnd(Pen& p, float x0, float x1, float y, float rise, float z0, float z1, const Coat& front, const Coat& back);
// Two slopes, the ridge along z over the middle of x0..x1. Solid in steps, so nothing falls through.
void pitched(Pen& p, float x0, float x1, float z0, float z1, float y, float rise, float over, const Coat& tiles, const Coat& under,
    bool solid = true);
// one slope
void slope(Pen& p, float x0, float y0, float x1, float y1, float z0, float z1, float thick, const Coat& tiles, const Coat& under);
// ends closed
void barrel(Pen& p, float x0, float x1, float z0, float z1, float y, float rise, const Coat& tiles, const Coat& under, int parts = 12);
// A flat floor in two tints, tiles of `size`.
void chequer(Pen& p, K skin, float x0, float x1, float z0, float z1, float y, float size, const Vec3& a, const Vec3& b);
// Steps up along -z from z = z1, `n` of them, each solid down to `base`.
void stepsIn(Hand& h, Pen& p, float x0, float x1, float z1, float y0, float rise, float going, int n, K skin, const Vec3& col, float base = 0);

void corrugated(Pen& p, float x0, float x1, float y0, float y1, float z, const Vec3& col, uint32_t seed, float side = 1.0f, float rust = .15f,
    float pitch = .42f);
void roller(Pen& p, float x0, float x1, float y0, float y1, float z, const Vec3& col);      // a roller shutter, as far down as y0
// A line of letters no wider than `wide`, centred.
void letters(Pen& p, const char* t, float x, float y, float z, float high, float wide, const Vec3& col, float weight = .17f, float side = 1.0f);
void board(Pen& p, const char* t, float x, float y, float z, float w, float h, const Vec3& ground, const Vec3& paint, const char* under = nullptr);
void notice(Hand& h, float x, float z, const char* title, const Vec3& col);                 // on two posts, glazed, with papers in it

// Coloured glass in an opening: panes that glow into the room, dark and leaded from the street.
// `room` is the side the room is on, as seen in the pen's own frame.
void stained(Pen& p, const Way& w, float z, float room, uint32_t seed);

// ---- things ------------------------------------------------------------------
void tyre(Pen& p, const Vec3& c, const Vec3& axle, float r, float wide, bool rim);
void tyreStack(Pen& p, float x, float z, int n, float r = .33f, float y = 0);
void tyreWall(Pen& p, float x0, float x1, float y0, int rows, float z, float r = .33f);     // on edge, showing their faces
void barrelDrum(Pen& p, float x, float y, float z, const Vec3& col);                        // 200 litres
void pallets(Pen& p, float x, float z, int n, float turn = 0);
void cartons(Pen& p, Dice& g, float x, float y, float z, float hx, float hy, float hz);     // a pallet's load, shrink wrapped
void parked(Hand& h, float x, float z, float yaw, nystreet::Car c, const Vec3& paint, float y = 0, bool solid = true);
void wreck(Hand& h, float x, float y, float z, float yaw, float squash, const Vec3& paint, uint32_t seed);
enum class Load { Box, Tank, Flat, Mixer };
void lorry(Hand h, Load l, const Vec3& cab, const Vec3& body, const char* name);            // 7.6 m, facing +z
void forklift(Hand h, const Vec3& paint, float lift);
void ladder(Pen& p, float x, float z, float y0, float y1, const Vec3& col, float side = 1.0f, bool cage = false);
void mesh(Hand& h, float x0, float x1, float z, float high, const Vec3& col, bool wire = false);       // wire netting on posts, along x; solid
void railings(Hand& h, float x0, float x1, float z, float high, const Vec3& col, float gap = .16f);    // iron bars, along x; solid
void bunting(Pen& p, const Vec3& a, const Vec3& b, float sag, uint32_t seed);
void bulbs(Pen& p, const Vec3& a, const Vec3& b, float sag, const Vec3& light);
void workLamp(Hand& h, float x, float y, float z, float power = 0);                          // a tin shade on a chain, burning by day
void hangingTube(Hand& h, float x, float y, float z, float len, bool alongX, float power = 0);
void puddle(Pen& p, float x, float z, float r, uint32_t seed, float y = .05f);
void flower(Pen& p, float x, float y, float z, float r, const Vec3& col);
void bed(Pen& p, Dice& g, float x0, float x1, float z0, float z1, const Vec3& bloom);        // a planted border
void cypress(Hand& h, float x, float z, float high);

// ---- the pieces of the repair quarter ----------------------------------------
// Each in a frame at the middle of its lot's front, looking at its street.
void garage(Hand h);                                              // 22 x 18 m: lifts, a drive-over pit, an office
void bodyShop(Hand h);                                            // 22 x 18 m: a spray booth, panels, colours
void carWash(Hand h);                                             // its frame is washSpot()'s
void scrapYard(Hand h);                                           // 52 x 32 m
constexpr float kForecourt = 4.5f, kShopDeep = 17.0f;

// ---- where the moving half stands --------------------------------------------
struct Spot { Vec3 at; float yaw; };
Vec3 churchBell();
Vec3 churchVane();
Vec3 templeBell();
Vec3 templeFlag();
Spot liftSpot();                                                  // the garage's second lift: the floor under its middle
Spot craneSpot();                                                 // the scrap yard's crane, its foot
Spot washSpot();                                                  // the wash: the middle of its mouth, looking out of it
Spot filmCrane();
Spot searchlight();
constexpr float kCraneHigh = 9.0f, kCraneReach = 12.0f, kWashLong = 25.0f;
constexpr float kCraneHeap = -1.318f, kCraneLorry = 2.0f;         // the headings it swings between
} // namespace works
}} // namespace pm::queenspart
