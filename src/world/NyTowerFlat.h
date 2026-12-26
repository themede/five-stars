// =============================================================================
//  NyTowerFlat.h - homes in a tower: how a stretch of a storey becomes a flat, how
//  its rooms are joined, and what people put in them. For Belvoir, Orchard, Lofts.
//
//      Frame at(k, false, true);                     // the corner on the left at the back
//      Flat f = cornerFlat(at, at.X(6.7f), at.Z(11.7f), 1);
//      settle(k, f, hallRoom, looks, front, inside);  // rooms, doors, the bell
//      for (const Cell& c : f.cells) furnish(k, c, taste, people);
//
//  A flat is first only a list of cells. settle() joins them outward from its hall the
//  way an architect would (a bedroom off the hall rather than through the kitchen), so
//  there is no layout with a room nobody gets into. Fit then finds room for furniture
//  and refuses whatever would shut a door off.
//
//  All of it lies in nytower::homes: hotels and wards have wardrobes and ladders of their own.
// =============================================================================
#pragma once
#include "NyTowerRooms.h"

namespace pm { namespace nytower { namespace homes {

enum class Part { Hall, Living, Dining, Kitchen, Bath, Bedroom, Child, Study, Store, Work, Count };

struct Cell {
    Part  part = Part::Hall;
    float u0 = 0, u1 = 0, v0 = 0, v1 = 0;
    const char* name = nullptr;                        // else what its part is called
    struct Way { int wall; float at, wide; bool leaf; };
    std::vector<Way> ways;                             // the first is how one comes in
    int   room = -1;
};
struct Flat {
    std::vector<Cell> cells;                           // the hall first
    int   wall = 2;                                    // of the hall: where the front door is
    float at = 0;                                      // ... along it
    std::vector<std::pair<int, int>> open;             // cells joined by a wide opening instead of a door
    char  no[8] = "";                                  // "7C"
    int   id = 0;                                      // of its bell: storey * 10 + letter
    int   find(Part p) const { for (size_t i = 0; i < cells.size(); ++i) if (cells[i].part == p) return (int)i; return -1; }
};

// A corner of the storey seen as if it were the left one at the front: x along the front
// from the end wall, z from the front wall inward. Four corners, one way of writing.
struct Frame {
    const Storey& k;
    bool mu, mv;                                       // the right end; the back
    Frame(const Storey& s, bool right, bool back) : k(s), mu(right), mv(back) {}
    float u(float x) const { return mu ? k.U1 - x : k.U0 + x; }
    float v(float z) const { return mv ? k.V1 - z : k.V0 + z; }
    float X(float x) const { const float p = k.pier(mv ? 2 : 0, u(x)); return mu ? k.U1 - p : p - k.U0; }      // the nearest pier
    float Z(float z) const { const float p = k.pier(mu ? 1 : 3, v(z)); return mv ? k.V1 - p : p - k.V0; }
    float pitch() const;                               // from pier to pier along the front
    int   wall(int w) const { return w & 1 ? (mu ? across(w) : w) : (mv ? across(w) : w); }
    Cell  cell(Part p, float x0, float x1, float z0, float z1, const char* name = nullptr) const;
    float deep() const { return k.frontV() - k.V0; }   // of the rooms before the corridor
    float end() const { return mu ? k.U1 - k.cu - towercore::kHalfU : k.cu - towercore::kHalfU - k.U0; }        // from the end wall to the core
    float all() const { return k.V1 - k.V0; }
    float hall0() const { return deep() + kPart; }     // the corridor, along z
    float hall1() const { return deep() + kPart + kHall; }
};
// On a row between two piers, the corridor behind it; `flip`: the bedrooms on the other side.
Flat stripFlat(const Frame& f, float x0, float x1, int beds, bool flip);
// Round a corner, its door at the end of the corridor: to the pier xf along the front and
// ze along the end wall.
Flat cornerFlat(const Frame& f, float xf, float ze, int beds);

using LookOf = std::function<RoomLook(const Cell&)>;
void settle(Storey& k, Flat& f, int hall, const LookOf& look, const DoorSpec& front, const DoorSpec& inside);
// Joins cells that are no flat (a workroom and its stores): the same rule, no bell.
void joinCells(Storey& k, Flat& f, const LookOf& look, const DoorSpec& inside);
// One room of a row, windows to corridor, its door at `at` along the row.
Cell rowRoom(Storey& k, const Frame& f, Part p, float x0, float x1, const RoomLook& look, const char* name, float at, const DoorSpec& d);

// ---- where things can stand ----
class Fit {
public:
    Storey& k;
    int     room;
    Box3    b;
    Fit(Storey& s, int r);
    Fit(Storey& s, const Cell& c);
    void way(int wall, float at, float wide, bool leaf = true);
    struct Put { Face f; int wall = -1; bool ok = false; explicit operator bool() const { return ok; } };
    // A piece against a wall: the Face stands at its middle. `front`: floor kept clear before
    // it; `prefer` 0..1 along the wall; higher than a window sill it keeps to blind walls.
    // `sides`: as much floor on both sides of it; below 0: half a metre on one, for a bed (f.len says which: +1, -1).
    Put  wall(int w, float wide, float deep, float front = .75f, float prefer = .5f, float high = 1.5f, float sides = 0);
    // The same on any wall, beginning with `first` and going round.
    Put  any(int first, float wide, float deep, float front = .75f, float prefer = .5f, float high = 1.5f, float sides = 0);
    // Free-standing, as near to (tu, tv) of the room (0..1) as can be; `round`: floor kept about it.
    Put  stand(float hu, float hv, float round, float turn = kToFront, float tu = .5f, float tv = .5f);
    // Bare floor for somebody to stand on, near (tu, tv); it stays bare.
    Put  floor(float tu = .5f, float tv = .5f, float turn = kToFront);
    // Whether one can get to a point of the world, now and with all that comes later.
    bool reach(const Vec3& at, float within = .8f);
    // A piece whose place is given: false when it would stand in the way.
    bool put(const NyRect& body) { return take(body, nullptr, {}); }
    void keep(const NyRect& r) { m_kept.push_back(r); }
    bool free(const NyRect& r) const;
    float len(int w) const { return w & 1 ? b.v1 - b.v0 : b.u1 - b.u0; }
    float u(float t) const { return lerpf(b.u0, b.u1, t); }
    float v(float t) const { return lerpf(b.v0, b.v1, t); }
    int   sun() const { return m_sun; }                 // the wall with most windows, -1: none
    int   door() const { return m_ways.empty() ? 0 : m_ways[0].wall; }
    bool  longU() const { return b.u1 - b.u0 > b.v1 - b.v0; }
    float area() const { return (b.u1 - b.u0) * (b.v1 - b.v0); }
private:
    struct Pane { int wall; float a, b; };
    bool take(const NyRect& body, const NyRect* front, const std::vector<Vec3>& goals);
    bool reached(const NyRect* body, const std::vector<Vec3>& more) const;      // y of a goal: how close is close enough
    void look();
    std::vector<Cell::Way> m_ways;
    std::vector<Pane>      m_panes;
    std::vector<NyRect>    m_solid, m_kept;
    std::vector<Vec3>      m_goals;
    mutable std::vector<uint8_t> m_floor, m_walk;
    mutable std::vector<int>     m_open;
    mutable size_t               m_drawn = 0;
    int m_sun = -1;
};

// ---- who lives there and what they like ----
struct Taste {
    RoomLook room, hall, wet, bath;
    Vec3     wood = kOak, cloth = kSage, cloth2 = kLeather, field = kNavy, border = kGold, blanket = kNavy, doors = kWhitewash;
    Picture  picture = Picture::Hills;
    Seat     chairs = Seat::Slat;
    bool     fine = false;                             // money: bigger pieces, more of them
    int      books = 1;                                // cases in the living room
};
struct People {
    const char *a = "tenant", *b = nullptr;            // b: a second one
    const char *guest = nullptr, *cook = nullptr;      // in the second bedroom; at the stove, when it is none of them
    int   children = 0;
    float up = 7.0f, away = 8.25f, home = 18.0f, supper = 18.75f, bed = 23.0f;       // a's and b's day
    bool  stays = false;                               // b, or whoever is alone, is at home by day
};
using Before = std::function<void(Fit& at, const Cell& c)>;                         // what comes first in a room, before its furniture
void furnish(Storey& k, const Flat& f, const Taste& t, const People& p, const Before& before = Before());      // every cell by its part
void hallOf(Fit& f, const Taste& t);
void livingOf(Fit& f, const Taste& t, const People& p, bool eats, bool cooks, bool sleeps);
void kitchenOf(Fit& f, const Taste& t, const People& p, bool eats);
void diningOf(Fit& f, const Taste& t, const People& p);
void bedroomOf(Fit& f, const Taste& t, const People& p, bool second);
void childOf(Fit& f, const Taste& t, int first, int count);
void studyOf(Fit& f, const Taste& t, const People& p);
void bathOf(Fit& f, const Taste& t);
void storeOf(Fit& f, const Taste& t);
// A table and who eats at it. One place after another is a's, b's, the children's.
void supper(Fit& f, const Taste& t, const People& p, float tu, float tv);

// ---- pieces; each brings its solid ----
void kitchenRun(Storey& k, const Face& f, float wide, const Vec3& doors, const Vec3& top, bool act);     // stove, sink, refrigerator; .64 deep
void wardrobe(Storey& k, const Face& f, float wide, const Vec3& wood);                                  // .60
void chest(Storey& k, const Face& f, float wide, const Vec3& wood, bool mirror);                         // .48
void bookcase(Storey& k, const Face& f, float wide, int shelves, const Vec3& wood);                      // .37
void nightTable(Storey& k, const Face& f, float x, const Vec3& wood, bool lamp);
void television(Storey& k, const Face& f, const Vec3& wood);                                             // .50, 1.0 wide
void gramophone(Storey& k, const Face& f, const Vec3& wood);                                             // .45, 1.1 wide
void floorLamp(Storey& k, const Vec3& foot, const Vec3& shade, float power);
void convector(Storey& k, int room);                                                                    // under every window of a room
void fireplace(Storey& k, const Face& f, const Vec3& stone);                                             // .40, 1.7 wide
void pram(Storey& k, const Face& f, const Vec3& col);
void bicycle(Storey& k, const Face& f, const Vec3& col);                                                 // its length along the wall
void crib(Storey& k, const Face& f, const Vec3& wood);                                                   // .66, 1.2 wide
void clothesOn(Storey& k, const Face& f, float x, float d, float y, uint32_t seed);                      // a heap
void roomLamp(Fit& f, float power, const Taste& t);
void hang(Fit& f, const Taste& t, int count);                                                            // pictures, last of all
void ladder(Storey& k, const Face& f);                                                                   // .80
void pots(Storey& k, const Face& f, int n);                                                              // of paint
Fit::Put doubleBed(Fit& f, const Taste& t, bool two, const People& p, int first);                       // .. or a single one where it has to be
Fit::Put singleBed(Fit& f, const Vec3& blanket, int first, const char* who, float from, float to, float prefer = .1f);

// The needle trade, in a workroom or at home.
void sewingTable(Storey& k, const Face& f, const Vec3& cloth);                                          // 1.05 wide, .55; who sews sits before it, looking at f
void dressForm(Storey& k, const Vec3& foot, const Vec3& cloth, int dressed);                            // 0 bare, 1 a jacket half made, 2 a gown
void boltOf(NyPart& q, const Vec3& a, const Vec3& b, float r, const Vec3& cloth);                       // a roll of cloth from a to b
Vec3 clothTone(int i);
// Somebody's own hours; past midnight either way.
void hoursOf(TowerSpot& s, float from, float to);

// ---- corridors of a house of flats ----
struct LandingLook { Vec3 metal = kBrass, runner = kRed * .5f; bool carpet = true; float power = 60; int litter = 0; };       // litter: prams, bicycles, papers
void landing(Storey& k, int room, bool back, const LandingLook& l);

} } } // namespace pm::nytower::homes
