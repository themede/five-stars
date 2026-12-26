// =============================================================================
//  NyStreetKit.h - shared by the NyStreet*.cpp files and by nothing else.
//
//  Two ideas. A Kit draws in the frame of the thing being drawn (x to its right,
//  y up, z the way it faces), so a stall is written once and stands on any side of
//  any street. A Plan is the ground seen from above: every rectangle already taken,
//  by the district or by us, so nothing is ever put down on top of something else
//  and nobody loses the two metres they walk in.
// =============================================================================
#pragma once
#include <cstdint>
#include <cmath>
#include <unordered_map>
#include <vector>
#include "NyDetail.h"
#include "Roads.h"

namespace pm {
namespace nystreet {

using S = NySkin;

inline float rnd(uint32_t& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s >> 8) * (1.0f / 16777216.0f); }
inline float pick(uint32_t& s, float a, float b) { return a + (b - a) * rnd(s); }
inline int   dice(uint32_t& s, int n) { const int i = (int)(rnd(s) * (float)n); return i < n ? i : n - 1; }

namespace ink {
const Vec3 iron(.05f, .06f, .06f), steel(.34f, .36f, .37f), zinc(.48f, .50f, .51f), black(.025f, .025f, .028f);
const Vec3 white(.72f, .72f, .70f), cream(.66f, .60f, .46f), red(.52f, .045f, .035f), orange(.74f, .22f, .025f);
const Vec3 yellow(.76f, .52f, .035f), green(.03f, .17f, .09f), blue(.03f, .11f, .36f), sky(.12f, .34f, .55f);
const Vec3 wood(.42f, .28f, .16f), ply(.55f, .40f, .23f), card(.46f, .32f, .19f), stone(.50f, .48f, .44f);
const Vec3 concrete(.44f, .43f, .41f), pane(.05f, .07f, .09f), leaf(.08f, .22f, .05f), soil(.085f, .055f, .035f);
}

// Which way the faces of a box look, for the ones nobody will ever see.
enum Face : int { Right = 1, Left = 2, Top = 4, Under = 8, Front = 16, Back = 32, Sides = 51, Standing = 55, Whole = 63 };

struct Frame {
    Vec3 o, x{ 1, 0, 0 }, z{ 0, 0, 1 };
    static Frame facing(const Vec3& o, const Vec3& z) { return { o, cross(Vec3(0, 1, 0), z), z }; }
    static Frame turned(const Vec3& o, float yaw) { return facing(o, Vec3(std::sin(yaw), 0, std::cos(yaw))); }
    Vec3 dir(float a, float b, float c) const { return x * a + Vec3(0, b, 0) + z * c; }
    Vec3 at(float a, float b, float c) const { return o + dir(a, b, c); }
};

class Kit {
public:
    Kit(NyPart& part, NyDetail& out, const Frame& frame) : f(frame), m_part(&part), m_out(&out) {}
    SimpleMeshData& operator[](NySkin s) { return m_part->of(s); }
    SimpleMeshData& glow()  { return m_part->glow; }
    SimpleMeshData& paint() { return m_part->paint; }
    NyLeaves&       leaves() { return m_part->leaves; }
    // The same things, seen from a frame of its own standing in this one.
    Kit in(float x, float y, float z, float yaw = 0.0f) const;

    void box(SimpleMeshData& m, float x, float y, float z, float hx, float hy, float hz, const Vec3& col, int faces = Standing);
    // Four corners in the item's frame, seen from `out` (also in it), or from both sides.
    void sheet(SimpleMeshData& m, const Vec3& out, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col, bool both = false);
    void tri(SimpleMeshData& m, const Vec3& out, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& col);
    void flat(SimpleMeshData& m, float x0, float z0, float x1, float z1, float y, const Vec3& col);
    // A tube without ends: they are always inside or against something.
    void pipe(SimpleMeshData& m, const Vec3& a, const Vec3& b, float r, const Vec3& col, int sides = 4);
    void disc(SimpleMeshData& m, const Vec3& c, const Vec3& axis, float r, const Vec3& col, int sides);
    // A flat hoop seen from both sides: a bicycle's wheel, a basket's rim.
    void hoop(SimpleMeshData& m, const Vec3& c, const Vec3& axis, float r0, float r1, const Vec3& col, int sides);
    // The same three with a form to them (NyShapes.h): an edge that catches the light, a tyre, a tied sack.
    void dressed(SimpleMeshData& m, float x, float y, float z, float hx, float hy, float hz, float cut, const Vec3& col, bool under = false);
    void tyre(SimpleMeshData& m, const Vec3& c, const Vec3& axis, float r0, float r1, float thick, const Vec3& col, int sides);
    void hung(SimpleMeshData& m, const Vec3& out, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, float slack, const Vec3& col);
    void sack(SimpleMeshData& m, float x, float y, float z, float r, float h, const Vec3& col);
    void lathe(SimpleMeshData& m, float x, float y, float z, const std::vector<nymesh::Ring>& r, const Vec3& col, int sides);
    void ball(SimpleMeshData& m, float x, float y, float z, float hx, float hy, float hz, const Vec3& col, int rings = 3, int sides = 6);
    // Capitals and figures, `high` tall, centred on c. `right` and `up` as the reader
    // has them. Returns the width; draws nothing when `measure`.
    float text(SimpleMeshData& m, const char* s, const Vec3& c, const Vec3& right, const Vec3& up, float high, const Vec3& col,
               float weight = 0.17f, bool measure = false);
    // On a panel at z facing +z (or -z when `back`).
    float sign(const char* s, float x, float y, float z, float high, const Vec3& col, bool back = false);

    void solid(float x, float y, float z, float hx, float hy, float hz, Surface s = Surface::Metal);
    void lamp(float x, float y, float z, const Vec3& col, float power, float range);
    // What `make` draws stands on a foot at x, z and can be knocked off it. A box to
    // walk into is the caller's business: thingSolid, with the foot under its middle.
    template <class F> void thing(StreetKind kind, float x, float z, F make) {
        const Vec3 foot = f.at(x, 0, z);
        m_part->own(foot, make);
        m_out->things.push_back({ kind, foot, std::atan2(f.z.x, f.z.z), 1.0f });
    }
    void thingSolid(float x, float y, float z, float hx, float hy, float hz, Surface s) { solid(x, y, z, hx, hy, hz, s); m_out->solids.back().thing = true; }
    Vec3 at(const Vec3& p) const { return f.at(p.x, p.y, p.z); }

    Frame f;
private:
    NyPart* m_part;
    NyDetail* m_out;
};

struct Rect {
    float x0, z0, x1, z1;
    static Rect of(const Vec3& a, const Vec3& b) {
        return { std::fmin(a.x, b.x), std::fmin(a.z, b.z), std::fmax(a.x, b.x), std::fmax(a.z, b.z) };
    }
    Rect grown(float g) const { return { x0 - g, z0 - g, x1 + g, z1 + g }; }
    bool meets(const Rect& r) const { return x0 < r.x1 && r.x0 < x1 && z0 < r.z1 && r.z0 < z1; }
};

// One side of a block: a strip of pavement `wide` across, kerb at 0.
struct Side {
    const NyBlock* block = nullptr;
    Vec3 from, along, in;
    float len = 0, wide = 0;
    bool avenue = false;
    int  road = -1;               // which avenue or street it runs along
    bool railway = false;         // the elevated line's columns stand behind this kerb
    Vec3 spot(float d, float i) const { return from + along * d + in * i; }
    Rect rect(float d0, float d1, float i0, float i1) const { return Rect::of(spot(d0, i0), spot(d1, i1)); }
};

class Plan {
public:
    enum Kind : int { Old = 1, Own = 2, Keep = 4, Flat = 8 };
    void build(const NewYork& city, const RoadNet& net);
    void add(const Rect& r, float y0, float y1, Kind k);
    bool clear(const Rect& r, float y0, float y1, int kinds, float gap = 0.0f) const;
    // Is there still a way two metres wide past d0..d1 of a pavement?
    bool passable(const Side& s, float d0, float d1) const;
    void undo() { m_things.back().kind = 0; }           // the last one added
    // The underside of whatever deck is over a rectangle; 1e9 when none.
    float ceiling(const Rect& r) const;
    const NewYork& city() const { return *m_city; }
private:
    struct Thing { Rect r; float y0, y1; int kind; };
    template <class F> void near_(const Rect& r, F&& f) const;
    std::vector<Thing> m_things;
    std::unordered_map<int, std::vector<int>> m_cells;
    const NewYork* m_city = nullptr;
};

// Small things vanish at 65 m, stalls at 110, sheds and yards at 150, a crane at 900.
struct Sheets {
    NyPatches small{ 80.0f, 65.0f }, middle{ 80.0f, 110.0f }, large{ 80.0f, 150.0f }, tall{ 80.0f, 900.0f }, road{ 80.0f, 120.0f };
};

// Something to stand on a pavement: how much it takes and who makes it. `high` is
// what the plan is told, `front` is true for what stands with its back to a wall.
struct Item {
    void (*make)(Kit&, uint32_t&, float len);
    float len, deep, high;
    int   size;                   // 0 small, 1 middle, 2 large
};
enum class Kerb : int { Meter = 0, PayBox, Papers, Bikes, Phone, Screen, Alarm, Relay, Planter, Bollards, Bags, Cans, Steam, Clock, Drum,
                        Boxes, Shelter, Pallets, Cart, Cones, Count };
enum class Wall : int { Fruit = 0, Cafe, Docks, Hatch, Bins, Skip, Crates, Board, Siamese, Flag, Dig, Flowers, Count };
const Item& kerbItem(Kerb k);
const Item& wallItem(Wall w);
// A shed over the pavement: x along it, z = 0 at the kerb posts, `deep` to the wall.
void shed(Kit& k, uint32_t& rng, float len, float deep, float net);

enum class Car : int { Saloon = 0, Estate, Van, Pickup, BoxTruck, Taxi, Count };
struct CarSize { float len, wide, high; };
CarSize carSize(Car c);
void car(Kit& k, Car c, const Vec3& paint, int model = 1);                 // centre on the ground, facing +z; model 2 is the coarse one, for a wreck
void carSolid(Kit& k, Car c);                               // only when square to the axes
Vec3 carPaint(uint32_t& rng);
void foodTruck(Kit& k, uint32_t& rng);                      // hatch on its right hand side
void bicycle(Kit& k, const Vec3& paint);
void skip(Kit& k, uint32_t& rng, float len);
void parasol(Kit& k, float x, float z, float r, float y, const Vec3& a, const Vec3& b);

void buildYards(const NewYork& city, Plan& plan, Sheets& sheets, NyDetail& out);
// The highways from below: bracing, drains, lights, painted columns, bays on the ground.
void buildUnderpass(const NewYork& city, Plan& plan, Sheets& sheets, NyDetail& out);
void buildMarks(const NewYork& city, const RoadNet& net, Plan& plan, Sheets& sheets, NyDetail& out);

} // namespace nystreet
} // namespace pm
