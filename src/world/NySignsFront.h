// NySignsFront.h - one shop front, and what stands before it. NySigns.cpp says where.
#pragma once
#include "NySignsTrade.h"

namespace pm {
namespace nysign {

// Where the triangles of one place go, by how far off they are still worth drawing.
struct Inks {
    NyPart* fine;                     // goods, small lettering, things in windows
    NyPart* mid;                      // names over the doors
    NyPart* big;                      // what is read from across an avenue
    std::vector<NewYork::Solid>* solids = nullptr;
    std::vector<CityLamp>* lamps = nullptr;
};
SimpleMeshData& skin(NyPart* p, NySkin s);

// The window of a shop as CityRender builds it: glass from y .43 to 2.47 at .05
// from the wall, an awning out to 1.04, a free strip above it for the name.
struct Span {
    Wall  wall;                       // on the pavement, against the wall, in the middle of the glass
    float half;                       // half the glass
    int   panes;
    bool  tower;                      // a tower's base: a taller strip, with an old sign to cover
    float name0, name1, nameZ;        // the strip: bottom, top, and how far out it may start
    int   screenPane = -1;            // this one has a screen in it, and no lettering
    bool  rich = true;                // thick letters, shadows and lamps over the board
    bool  lit = false;                // a board that shines, whatever the trade would have
};
enum class FrontPart : unsigned { Name = 1, Valance = 2 };
void shopFront(const Inks& k, const Span& s, const Shop& shop, unsigned parts);
// What stands behind the glass and is lettered on it: panes of 2 x kPane, one mesh for
// every shop of the trade with as many of them, drawn to its measure by the mover.
constexpr float kPane = .60f;
void windowGlass(const Inks& k, const Wall& w, const Trade& t, int panes, bool screen, Dice& g);

// Goods on the pavement against the front: `half` along it, .8 deep at most.
void sidewalkGoods(const Inks& k, const Wall& w, Goods what, const Trade& t, float half, Dice& g);
void sandwichBoard(const Inks& k, const Wall& w, const Trade& t, const std::string& name, Dice& g);
void barberPole(const Inks& k, const Wall& w, float x, float y);          // the case; the stripes turn in the mover

// A fitting pair of colours for painted things.
Vec3 inkOn(const Vec3& board);
float bright(const Vec3& c);

} // namespace nysign
} // namespace pm
