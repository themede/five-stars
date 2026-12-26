// =============================================================================
//  NyTowerLot.h - the twelve towers of Manhattan one can go into: which houses of the
//  layout they are, and how their storeys lie.
//
//  The layout (NewYork.cpp) makes every tower as two boxes, one set back on the other,
//  with rows of panes at a storey's height. Nothing of that is changed for the twelve
//  but the ground floor, which is taken out of the walls so that a front with doors can
//  stand there. Everything inside is measured from the same boxes and the same rows, so
//  a window seen from the street is a window in some room.
//
//  Plan coordinates as everywhere: u along the front to the right, v into the block, y up.
//  Walls: 0 front, 1 right, 2 back, 3 left.
// =============================================================================
#pragma once
#include <vector>
#include "NyLandmarksAKit.h"

namespace pm {

enum class TowerKind : int {
    Offices = 0,       // before the war: corridors of glazed doors, small firms
    Trading,           // glass: a bank's trading floors, open plan, a sky lobby
    GrandHotel,
    CheapHotel,
    Newspaper,
    LawFirm,
    Studio,            // television and records
    Hospital,          // a wing of one
    GrandFlats,        // apartments, up to a penthouse
    PlainFlats,        // apartments for those who work in the others
    Lofts,             // the garment trade: cutting rooms, showrooms
    Site,              // still being built
    Count
};
constexpr int kTowers = (int)TowerKind::Count;

// One of the boxes a tower is made of, in the tower's plan.
struct TowerBody {
    float u0, u1, v0, v1, y0, y1;
    int   floors = 1;
    bool  open = false;                // no walls yet: columns, slabs and the wind
    float step = 3.4f;                 // from floor to floor
    int   panes[4] = { 0, 0, 0, 0 };   // windows in a row, by wall
    float pitch[4] = { 0, 0, 0, 0 };   // ... from middle to middle
    float half[4] = { 0, 0, 0, 0 };    // ... half a window's width
    // The middle of window i of a wall, along u or v.
    float pane(int wall, int i) const {
        const float mid = wall & 1 ? .5f * (v0 + v1) : .5f * (u0 + u1);
        return mid + pitch[wall] * ((float)i - .5f * (float)(panes[wall] - 1));
    }
};

struct TowerAt {
    TowerKind   kind = TowerKind::Offices;
    const char* name = "";
    const char* street = "";
    bool        found = false;         // the layout has it: every other seed than the game's may not
    nya::Plan   plan{ NyBlock(), nya::Plan::West };
    NyRect      at{ 0, 0, 0, 0 };      // the ground floor's outline in the world
    Vec3        tint;
    NySkin      skin = NySkin::Stone;
    bool        glass = false;         // a curtain wall: long windows, metal between
    int         variant = 0;
    std::vector<TowerBody> bodies;     // from the first floor up; the ground floor is under the first
    struct Own { Vec3 center, half; };
    std::vector<Own> own;              // its solids in the layout: what gives way to real storeys when the player is near
    bool        owns(const Vec3& center, const Vec3& half) const {
        for (const Own& o : own) if (lengthSq(o.center - center) < 1e-4f && lengthSq(o.half - half) < 1e-4f) return true;
        return false;
    }
    int         storeys() const;       // with the ground floor, without the roof
    float       top() const { return bodies.empty() ? 0.0f : bodies.back().y1; }
    bool        inside(const Vec3& p, float margin = 0.0f) const {
        return found && p.x > at.x0 - margin && p.x < at.x1 + margin && p.z > at.z0 - margin && p.z < at.z1 + margin;
    }
    // Where a point of the world stands in the plan: u, y, v.
    Vec3        inPlan(const Vec3& q) const { const Vec3 d = q - plan.o; return Vec3(dot(d, plan.r), d.y, dot(d, plan.in)); }
};

// Filled by towerOpen as the district is built.
const std::vector<TowerAt>& towers();
const TowerAt& towerOf(TowerKind k);

// NewYork::build calls this for every block it has filled: whichever of the twelve stands
// in it loses its ground floor and its walls (drawn again in NyTowerShell, with holes),
// keeps its solids, and is measured.
void towerOpen(NyBlock& b);

constexpr float kTowerGround = 4.1f;   // the ground floor's height: CityRender's rows begin there
constexpr int   kSiteOpen = 6;          // storeys of the building site that are still a frame
constexpr float kTowerSkin = 0.30f;    // from the face of the front to the inside of a room
constexpr float kTowerSlab = 0.35f;    // a floor and the ceiling hung under it

// The ground floor's front, from left to right: what of it is a door, what is glass. For
// the wall in the street, the pane that closes it from afar and the room behind it alike.
struct TowerFront { float a, b, y0, y1; bool door; };
std::vector<TowerFront> towerFront(const TowerAt& t);
// Goods and staff come in on the side street, through the wall on the right. false: a house in a row has none.
bool towerSideDoor(const TowerAt& t, float& v0, float& v1);
constexpr float kSideDoorHigh = 2.6f;

} // namespace pm
