// =============================================================================
//  NyRoofsItems.h - the things that stand on the roofs of New York.
//
//  Each is built in a Frame whose origin is on the roof (or on the wall it hangs
//  from) and looks along +n. None of them knows what house it is on: NyRoofs.cpp
//  chooses, finds the room for it, and says how far away it is drawn.
// =============================================================================
#pragma once
#include "NyRoofsKit.h"

namespace pm {
namespace nyroof {
using namespace nyhouse;

const Vec3 kIron(.05f, .07f, .06f), kZinc(.33f, .35f, .36f), kPale(.56f, .56f, .53f), kTar(.055f, .055f, .06f);
const Vec3 kGlass(.05f, .07f, .09f), kTimber(.34f, .24f, .15f), kGreen(.62f, .80f, .50f), kLouvre(.10f, .11f, .12f);
const Vec3 kWarm(1.0f, .72f, .38f), kRed(1.0f, .06f, .04f);

// Where an item puts its triangles, and its boxes to walk into.
struct Pen {
    NyPart& p;
    NyDetail& d;
    SimpleMeshData& of(NySkin s) { return p.of(s); }
    SimpleMeshData& metal() { return p.of(NySkin::Spangled); }        // ducts, fans, tanks: all dipped in zinc
    void solid(const Frame& f, float x, float y, float z, float w, float h, float dd, Surface s = Surface::Metal) {
        d.solid(f.at(x, y, z), f.half(w, h, dd), s);
    }
};

// ---- the roof itself (NyRoofsPlant.cpp) -------------------------------------
// Along the four walls of a roof, front, rear, right and left: how far it overhangs each,
// nothing where a neighbour's parapet stands against it.
struct Copes { Vec3 n[4]; float over[4]; bool none[4] = {}; };
void coping(Pen& p, const Tier& t, const Copes& sides, float thick, const Vec3& col, uint32_t seed);
void coat(Pen& p, const Plan& r, const Vec3& col);
void seams(Pen& p, const Plan& r, Dice& g, bool alongX);
// What is done to the layout's plain cube: a door, a roof, and by `look` a sloping
// stair hood on its back, a lift machine room on top, or a skylight.
void bulkhead(Pen& p, Plan& r, const Town::Box& cube, int look, Dice& g);
void tank(Pen& p, const Town::Box& drum, float roofY, Dice& g, bool hoops);
void chimney(Pen& p, const Frame& f, float w, float d, float high, int pots, const Vec3& brick);
void plainChimney(Pen& p, const Frame& f, float w, float high, int pots, const Vec3& brick);
void skylight(Pen& p, const Frame& f, float w, float d);
void vent(Pen& p, const Frame& f, int look, float size);           // looks 0..4
void parapetLadder(Pen& p, const Frame& f, float down);            // f on the wall's top outer edge
// ---- plant ------------------------------------------------------------------
void condenser(Pen& p, const Frame& f, Dice& g);                    // 0.55 x 0.5 half
void airHandler(Pen& p, const Frame& f, float half, Dice& g);       // half long, 1.3 half deep
void coolingTower(Pen& p, const Frame& f, int cells);              // 1.5 half per cell, 1.6 deep
void duct(Pen& p, const Frame& f, float length);                   // along +n from the origin
// ---- people's things --------------------------------------------------------
void aerial(Pen& p, const Frame& f, float high, Dice& g);
void dish(Pen& p, const Frame& f, float radius);
void solar(Pen& p, const Frame& f, float w, int rows);             // rows 1.5 apart
void garden(Pen& p, const Frame& f, float w, float d, Dice& g);
void washing(Pen& p, const Frame& f, float w, Dice& g);
void loft(Pen& p, const Frame& f, Dice& g);                         // 1.5 x 1.1 half
void planter(Pen& p, const Frame& f, float w, Dice& g, bool tall);  // 0.35 half deep
void shrub(Pen& p, const Vec3& c, float r, float high, Dice& g);
void flag(SimpleMeshData& cloth, const Vec3& hoist, const Vec3& fly, float drop, int look);
// ---- signs (NyRoofsSigns.cpp) -----------------------------------------------
// A hoarding `w` half wide on legs, facing +n; 1.7 deep behind the origin.
void billboard(Pen& p, const Frame& f, float w, float legs, float high, int ad);
// Letters on an open frame, lit at night.
void letterSign(Pen& p, const Frame& f, float w, float legs, Dice& g, int ad);
const char* brand(int ad);
const char* brandLine(int ad);
int  brandCount();
// ---- towers (NyRoofsTowers.cpp) ---------------------------------------------
// `need` is what the crown has to be tall enough to hide.
struct CrownSite { Vec3 lo, hi; float need; Vec3 tint; NySkin skin; Vec3 out; float above; };
enum class Crown : int { Ziggurat = 0, Pyramid, Dome, Lantern, Needle, Mansard, Screen, Wedge, Masts, Helipad, Drum, Count };
void crown(Pen& p, const CrownSite& s, Crown look, Dice& g);
void windowRig(Pen& p, const Frame& f, Dice& g);                    // f on the roof at the parapet, n outwards
void redLight(Pen& p, const Vec3& at, float size = 0.16f);

} // namespace nyroof
} // namespace pm
