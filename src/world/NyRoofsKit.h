// =============================================================================
//  NyRoofsKit.h - what the roofs and the facades of New York are both made with.
//
//  The layout keeps a building as loose boxes and facades. Town puts them back
//  together: which boxes are one house, what kind of house it is, which of its
//  walls look on a street and which are blind party walls, how much of a blind
//  wall shows over the neighbour. Every item asks it before standing anywhere.
//
//  Only NyRoofs*.cpp, NyFacades*.cpp and their test include this.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "NyDetail.h"

namespace pm {
namespace nyhouse {

const Vec3 kUp(0, 1, 0);

struct Dice {
    uint32_t s;
    explicit Dice(uint32_t seed) : s(seed ? seed : 1u) { for (int i = 0; i < 3; ++i) f(); }
    float f() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s >> 8) * (1.0f / 16777216.0f); }
    float in(float a, float b) { return a + (b - a) * f(); }
    int   n(int k) { const int v = (int)(f() * (float)k); return v < k ? v : k - 1; }
    bool  chance(float p) { return f() < p; }
};

// ------------------------------- geometry ------------------------------------
// A place to build at: `n` is the way it looks, `r` = cross(up, n). Somebody who
// looks at it sees +r on the left, so lettering runs along -r.
struct Frame {
    Vec3 o, n, r;
    Frame(const Vec3& origin, const Vec3& out) : o(origin), n(out), r(cross(kUp, out)) {}
    Vec3 at(float x, float y, float z) const { return o + r * x + kUp * y + n * z; }
    Vec3 half(float w, float h, float d) const;             // as an axis aligned box
};

enum Faces : unsigned { Top = 1, Bottom = 2, Front = 4, Back = 8, Left = 16, Right = 32,
                        Stand = Top | Front | Back | Left | Right,        // on a roof
                        Hung = Top | Bottom | Front | Left | Right,       // on a wall
                        Cheeks = Front | Left | Right, All = 63 };
// A box in a frame: centre, half sizes, and only the faces somebody can see.
void crate(SimpleMeshData& m, const Frame& f, float x, float y, float z, float w, float h, float d,
           const Vec3& col, unsigned faces = Stand, const Vec3* top = nullptr);
// One face, seen from the front; and one lying flat, seen from above.
void sheet(SimpleMeshData& m, const Frame& f, float x, float y, float z, float w, float h, const Vec3& col);
void mat(SimpleMeshData& m, const Frame& f, float x, float y, float z, float w, float d, const Vec3& col);
// A sheet seen from both sides, `a..b` along the top, hanging by `drop`.
void cloth(SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& drop, const Vec3& col);
// A tube with open ends, and a flat disc.
void pipe(SimpleMeshData& m, const Vec3& a, const Vec3& b, float ra, float rb, const Vec3& col, int sides = 5);
void disc(SimpleMeshData& m, const Vec3& c, const Vec3& axis, float r, const Vec3& col, int sides = 8);
// Two rails and rungs from a to b, `out` is the side climbed and the side seen.
void ladder(SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& out, const Vec3& col, float rung = 0.45f);

// ------------------------------- lettering -----------------------------------
// Strokes, 2 triangles each. `Both` can be read from the front and has a back.
enum class Letters { Flat, Both };
float lettersWidth(const char* text, float height);
void  letters(SimpleMeshData& m, const Frame& f, float x, float y, float z, float height,
              const char* text, const Vec3& col, Letters look = Letters::Flat, float weight = 0.15f);
// The largest height, up to `most`, at which the text is no wider than `width`.
float lettersFit(const char* text, float width, float most);

// ------------------------------- the houses ----------------------------------
enum class Kind : int { Brownstone = 0, Tenement, Strip, Warehouse, Midrise, Tower, Count };

struct Tier {
    Vec3 lo, hi, tint;
    NySkin skin;
    CityFacade facade;
    Vec3 mid() const { return Vec3(0.5f * (lo.x + hi.x), hi.y, 0.5f * (lo.z + hi.z)); }
};

// A wall of a tier; its frame stands at the wall's foot, in the middle.
struct Side {
    Frame f;
    float half, high;             // half its width, its height
    bool  street = false;         // looks on a road
    bool  blind = false;          // no windows
};

struct House {
    int   block = 0;
    Kind  kind = Kind::Tenement;
    NyZone zone = NyZone::Tenement;
    Vec3  out;
    std::vector<Tier> tiers;      // bottom to top
    uint32_t seed = 1;
    bool  glass = false;
    bool  shop = false;           // its ground floor is a shop, made by NyShops
    float above = 0.0f;           // how far the layout's own things rise over the top roof
    const Tier& top() const { return tiers.back(); }
};

// Where CityRender puts the windows of a wall. The same arithmetic as facade() there.
struct Bays {
    int cols = 0, floors = 0;
    float dx = 0, w = 0, h = 0, base = 0, step = 0, edge = 0, across = 0;
    float balcony = 1e9f;         // centre of the iron balconies on it, 1e9 when none
    float x(int i) const { return dx * ((float)i - 0.5f * (float)(cols - 1)); }
    float pier(int i) const { return dx * ((float)i - 0.5f * (float)cols); }      // left of window i
    float y(int row) const { return base + step * ((float)row + 0.5f); }
    // The pier nearest to x that stays off the balconies.
    float pierBy(float x) const;
};
Bays baysOf(const Tier& t, int side);

class Town {
public:
    explicit Town(const NewYork& city);
    const std::vector<House>& houses() const { return m_houses; }
    Side side(const House& h, size_t tier, int i) const;   // front, rear, right, left
    // Does any box of the layout reach into this space?
    bool clear(const Vec3& lo, const Vec3& hi) const;
    // The highest building against a wall between s0 and s1 along it.
    float beside(const Side& s, float s0, float s1) const;
    struct Box { Vec3 lo, hi; bool body, round; };
    void boxesIn(const Vec3& lo, const Vec3& hi, std::vector<Box>& out) const;
    static bool roadway(float x, float z);

private:
    std::vector<House> m_houses;
    std::vector<Box> m_boxes;
    std::vector<std::vector<int>> m_grid;
    template <class F> void each(const Vec3& lo, const Vec3& hi, F&& f) const;
};

// The free floor of a roof. Things take rectangles of it and never share one.
class Plan {
public:
    Plan(float x0, float z0, float x1, float z1, float y) : x0(x0), z0(z0), x1(x1), z1(z1), y(y) {}
    float x0, z0, x1, z1, y;
    bool open(float ax, float az, float bx, float bz) const;
    void take(float ax, float az, float bx, float bz) { m_used.push_back({ ax, az, bx, bz }); }
    // Somewhere for 2hx by 2hz, taken when found.
    bool find(Dice& g, float hx, float hz, Vec3& at);
    // Against the edge that looks along n: `half` along it, `deep` the full depth.
    bool edge(Dice& g, const Vec3& n, float half, float deep, Vec3& at);
    float area() const { return (x1 - x0) * (z1 - z0); }
private:
    struct Rect { float x0, z0, x1, z1; };
    std::vector<Rect> m_used;
};
// The top roof inside its parapet, less what the layout has put there.
Plan roofPlan(const Town& town, const House& h);

} // namespace nyhouse
} // namespace pm
