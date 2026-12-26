// =============================================================================
//  NyHomesKit.h - what NyHomes*.cpp are put together from, and nobody else.
//
//  The Pen is the shops' (NyShopsKit.h): x along a thing, y up, +z the way it looks.
//  Things are drawn in their own frame, with their back at z = 0 when they belong to
//  a wall and round their middle when they do not; a Builder draws a home in the
//  home's own metres and is told walls once, for the eye and the foot alike.
// =============================================================================
#pragma once
#include "NyHomes.h"
#include "NyShopsKit.h"

namespace pm {
namespace nyhome {
using namespace nyshop;

// ------------------------------- things ---------------------------------------
struct Coat { Vec3 a, b; };
// By sort, `n` the place within the sort. NyHomesBeds, ...Tables, ...Lights, ...Pictures, ...Pleasures.
void drawBed(Pen p, int n, const Coat& c);
void drawSeat(Pen p, int n, const Coat& c);
void drawTable(Pen p, int n, const Coat& c);
void drawStorage(Pen p, int n, const Coat& c);
void drawLamp(Pen p, int n, const Coat& c);
void drawRug(Pen p, int n, const Coat& c);
void drawPlant(Pen p, int n, const Coat& c);
void drawPicture(Pen p, int n, const Coat& c);
void drawKitchen(Pen p, int n, const Coat& c);
void drawMusic(Pen p, int n, const Coat& c);
void drawCurio(Pen p, int n, const Coat& c);
void drawTrophy(Pen p, int n, const Coat& c);

// Stuffed: a block with its upper edges taken off by `r`.
void pad(Pen& p, float x0, float x1, float y0, float y1, float z0, float z1, float r, const Vec3& col, NySkin s = NySkin::Plaster);
// The same standing up, soft towards +z: backs and headboards.
void padUp(Pen& p, float x0, float x1, float y0, float y1, float z0, float z1, float r, const Vec3& col, NySkin s = NySkin::Plaster);
void legs(Pen& p, float x0, float x1, float z0, float z1, float high, float r, const Vec3& col, NySkin s = NySkin::Wood, int sides = 5);
void bar(Pen& p, const Vec3& a, const Vec3& b, float r, const Vec3& col, NySkin s = NySkin::Metal, int sides = 5);
// A ring lying in the plane of x and y at z, of thin bars.
void hoop(Pen p, float x, float y, float z, float r, float thick, const Vec3& col, NySkin s, int parts, float from = 0.0f, float to = TWO_PI);
void rowOfBooks(Pen& p, Dice& g, float x0, float x1, float y, float z0, float deep, float high);
void frameOf(Pen& p, float w, float h, float y0, float wide, float deep, const Coat& c);

// ------------------------------- homes ----------------------------------------
struct Face_ { NySkin skin = NySkin::Plaster, lowSkin = NySkin::Count; Vec3 col{ .6f, .58f, .52f }; Vec3 low{ 0, 0, 0 }; float lowTo = 0; Vec3 skirt{ 0, 0, 0 }; };   // skirt black: none, it is outdoors
enum class Hole { Door, Leaf, Arch, Sash, Steel, Glazed, Port };
struct Gap { float a, b, y0, y1; Hole kind; };
inline Gap door(float a, float b, float high = 2.2f) { return { a, b, 0, high, Hole::Door }; }
inline Gap arch(float a, float b, float high = 2.25f) { return { a, b, 0, high, Hole::Arch }; }
inline Gap leaf(float a, float b, float high = 2.2f) { return { a, b, 0, high, Hole::Leaf }; }       // a door open inwards
inline Gap glazed(float a, float b, float high = 2.25f) { return { a, b, 0, high, Hole::Glazed }; }  // open glazed doors
inline Gap sash(float a, float b, float y0 = .8f, float y1 = 2.25f) { return { a, b, y0, y1, Hole::Sash }; }
inline Gap steel(float a, float b, float y0, float y1) { return { a, b, y0, y1, Hole::Steel }; }
inline Gap port(float a, float b, float y0, float y1) { return { a, b, y0, y1, Hole::Port }; }

enum class Boards { Along, Across, Checks, Tiles, Herring, Deck };
enum class Ceil { Globe, Bulb, Shade, Tube, Lantern, Factory };

class Builder {
public:
    Builder(HomeKind k, NyDetail& to);
    const HomePlan& plan;
    NyDetail& out;
    NyPart shell, fit, fine;                   // always there; from 60 m; from 26 m
    Dice g;
    Vec3 trim{ .64f, .62f, .56f };             // woodwork: casings, sashes, skirtings
    Vec3 curtain{ 0, 0, 0 };                   // black: none
    float high = 2.75f;
    float base = 0.0f;                         // the storey one is working on

    Pen s(float x = 0, float y = 0, float z = 0, int q = 0) { return Pen(shell, out, home()).in(x, base + y, z, q); }
    Pen f(float x = 0, float y = 0, float z = 0, int q = 0) { return Pen(fit, out, home()).in(x, base + y, z, q); }
    Pen t(float x = 0, float y = 0, float z = 0, int q = 0) { return Pen(fine, out, home()).in(x, base + y, z, q); }
    Frame home() const { return Frame{ plan.origin, Vec3(1, 0, 0), Vec3(0, 0, 1) }; }

    // Along x at z = `at`, or along z at x = `at`; its middle there, `plus` looks to the
    // positive side. Gaps in the same metres. inside: which side is a room, for joinery
    // (+1, -1; 0 both).
    void wallX(float at, float x0, float x1, float thick, const Face_& plus, const Face_& minus, std::vector<Gap> gaps = {}, int inside = 0, bool solid = true) { wall(true, at, x0, x1, thick, plus, minus, std::move(gaps), inside, solid); }
    void wallZ(float at, float z0, float z1, float thick, const Face_& plus, const Face_& minus, std::vector<Gap> gaps = {}, int inside = 0, bool solid = true) { wall(false, at, z0, z1, thick, plus, minus, std::move(gaps), inside, solid); }
    // Solid and drawn from below and above; `deep` under the floor.
    void slab(float x0, float x1, float z0, float z1, float y0, float y1, const Vec3& under, const Vec3& over, const Vec3& edge, NySkin skin = NySkin::Plaster, bool solid = true);
    void floor(float x0, float x1, float z0, float z1, Boards k, const Vec3& a, const Vec3& b);
    void ceilingLamp(float x, float z, float y, Ceil k, float power = 70.0f, float range = 9.0f, const Vec3& col = Vec3(1.0f, .80f, .54f));
    void rooms(float ambient, float muffle);   // every indoor room of the plan
    void street(const Vec3& door, const char* number, bool awning, const Vec3& awn);
    void lifts(const char* up, const char* down);
    void finish();

private:
    void wall(bool alongX, float at, float a, float b, float thick, const Face_& plus, const Face_& minus, std::vector<Gap> gaps, int inside, bool solid);
    void joinery(Pen sh, Pen fi, const Gap& g, float half, int inside);
};

// Fittings: the pen stands on the floor at the wall, +z into the room.
void radiator(Pen p, float w);
void kitchen(Pen p, Pen fine, float len, const Vec3& doors, const Vec3& top, float sink, float stove, int above, bool fridge);      // above: 0 a shelf, 1 cupboards, 2 a window
void tub(Pen p, float len, bool curtain, const Vec3& cloth);
void basin(Pen p, Pen fine);
void toilet(Pen p);
void shower(Pen p, float w, float d, const Vec3& tile);
void closet(Pen p, Pen fine, float w, const Vec3& wood, bool built);
void telephone(Pen p, Pen fine);                                   // the desk: a shelf, a telephone, bills on a nail
void entryDoor(Pen p, Pen fine, const Vec3& col, bool lift, const char* say = nullptr);   // shut: the way down to the street
void looseBrick(Pen p, bool brick);                                // the stash
void ledge(Pen p, float w, float d, const Vec3& col);
void fireplace(Pen p, Pen fine, float w, const Vec3& stone, bool lit);
void stove(Pen p, float ceiling);                                  // an iron one, with its pipe
void ceilingFan(Pen p, float y);
void flight(Pen p, float w, int steps, float rise, float tread, const Vec3& wood, const Vec3& riser, bool solidUnder = true);   // up along +z from z = 0
void railing(Pen p, float x0, float x1, float high, const Vec3& col, NySkin s, bool solid = true, float every = .14f);   // along x at z = 0
void letterBoxes(Pen p, int n);
void streetDoor(Pen p, const Vec3& paint, const char* number, bool awning, const Vec3& awn);
void aerial(Pen p, float high);
void chimney(Pen p, float w, float d, float high, const Vec3& brick);
void doormat(Pen p, const Vec3& col);
void furnitureLedges(Builder& b, const Vec3& wood);

// Of two faces in one plane the smaller is lifted off the other (NyHomesLayers.cpp).
void layered(std::vector<SimpleMeshData*> meshes, const std::vector<int>& skins);
void layered(NyPart& p);

// ------------------------------- the eight -------------------------------------
void buildWalkup(Builder& b);     void buildRailroad(Builder& b);
void buildBrownstone(Builder& b); void buildLoft(Builder& b);
void buildHouseboat(Builder& b);  void buildOverShop(Builder& b);
void buildPorch(Builder& b);      void buildPenthouse(Builder& b);

} // namespace nyhome
} // namespace pm
