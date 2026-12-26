// =============================================================================
//  NyDetail.h - how a part of New York is handed to the game.
//
//  The district is made by many hands: one file lays the elevated railway, one
//  the piers, one the clutter on the pavements. Each fills an NyDetail and knows
//  nothing about the renderer, the physics or the map; those three read it.
//
//  Pure data and plain geometry. No device, so a test can build a part and look
//  at every triangle of it.
// =============================================================================
#pragma once
#include <deque>
#include <vector>
#include "City.h"
#include "NewYork.h"
#include "StreetKinds.h"
#include "NyGreenPlan.h"
#include "TreeKinds.h"
#include "../render/MeshBuilder.h"
#include "../render/Renderer.h"

namespace pm {

// Leaves that lie about: cut out of the trees' own picture and drawn by CityTrees.
struct NyLeaves {
    std::vector<FallenVert> verts;
    std::vector<uint32_t>   idx;
};

// Geometry over one patch of ground, sorted by what it is made of. Vertex colour
// is a tint over the material's texture, about 0.05 (dark) to 0.7 (white paint).
struct NyPart {
    SimpleMeshData skin[(int)NySkin::Count];
    SimpleMeshData glass;          // window panes, made by CityRender::bakeFacade only
    SimpleMeshData paint;          // markings on a road: colour + (200,200,200)
    SimpleMeshData glow;           // lamp glass: lit at night, colour is the light's
    NyLeaves leaves;               // fallen leaves: only what NySeasonsRender draws may have them
    // Drawn only when the eye is nearer than this. 0: always (buildings, bridges).
    // Small things: 60 to 160 m. Keep a patch under about 90 m across when it has one.
    float range = 0.0f;
    bool  lit = false;             // the glow burns by day too: a train, a room (found by itself)
    bool  clean = false;           // mostly in a room: no soot from the street on it (found by itself)
    // Which triangles are a thing that can be knocked off its foot, by its foot.
    // Sheet: a skin, or kPaint, kGlow.
    struct Own { Vec3 foot; int sheet; uint32_t first, count; };
    std::vector<Own> owned;
    static constexpr int kPaint = (int)NySkin::Count, kGlow = kPaint + 1, kSheets = kPaint + 2;
    SimpleMeshData& sheet(int i) { return i == kPaint ? paint : i == kGlow ? glow : skin[i]; }
    template <class F> void own(const Vec3& foot, F make) {
        uint32_t was[kSheets];
        for (int i = 0; i < kSheets; ++i) was[i] = (uint32_t)sheet(i).idx.size();
        make();
        for (int i = 0; i < kSheets; ++i) if (const uint32_t now = (uint32_t)sheet(i).idx.size(); now > was[i]) owned.push_back({ foot, i, was[i], now - was[i] });
    }

    SimpleMeshData& of(NySkin s) { return skin[(int)s]; }
    bool   empty() const;
    size_t tris() const;
    void   bounds(Vec3& lo, Vec3& hi) const;
};

// A room, by its inside: what the player hears, how dark it is, whether it rains.
struct NyRoom {
    Vec3  lo, hi;
    float ambient = 0.45f;         // sky light left, against the street's 1
    float muffle = 0.5f;           // 0 the street, 1 a sealed cellar
    char  name[32] = "";
    bool  home = false;            // somebody's, or for sale: no strangers in it
};
// A place where F does something. What it does is the game's business (src/game);
// a part only says that a counter, a bench or a lift is here.
enum class NyUse : int {
    Shop = 0,                      // id: ShopKind (src/game/Shops.h). Stand at the counter
    Seat,                          // sit down facing yaw
    Lift,                          // to `to`
    Look,                          // read `name`
    Work,                          // id: JobKind (src/game/Jobs.h). Where a job is given
    Count
};
struct NyPlace {
    NyUse use = NyUse::Look;
    Vec3  pos;                     // where the player stands, feet
    float radius = 1.2f, yaw = 0.0f;
    int   id = 0;
    Vec3  to;
    char  name[48] = "";
};

// A shrub: an egg of leaves about `c`, over the ground at height `foot`. Most of them are
// found by themselves where somebody drew a green ball: see NyGreenery.h.
struct NyShrub {
    Vec3  c, half;
    float foot = 0.0f, turn = 0.0f;        // the first of `half` points along (cos turn, 0, sin turn)
    Vec3  tint = Vec3(1, 1, 1);            // of its leaves
    float loose = -1.0f;                   // 0 clipped to a ball, 1 left to grow; below 0 as it falls out
};

struct NyDetail {
    std::vector<NyPart>         parts;
    // Ground taken away: no pavement is drawn there and nobody stands on it. Only
    // inside a block's kerbs, never on a roadway. And where rooms are under the
    // ground, so that whoever is down there stands on their floors.
    std::vector<NyRect>         cuts, vaults;
    std::vector<NyRoom>         rooms;
    std::vector<NyPlace>        places;
    std::vector<NewYork::Solid> solids;    // to walk into, drive into, shoot at
    std::vector<CityLamp>       lamps;     // light sources, on after dark
    std::vector<NyLabel>        labels;    // names for the map
    std::vector<NyTree>         trees;     // drawn by the vegetation system
    std::vector<Vec3>           doors;     // the thresholds of shops, for the level a house stands at (NyRelief)
    std::vector<StreetThing>    things;    // what a car knocks down, besides the blocks' own lamps and fixtures
    std::vector<NyGreenPlan>    greens;    // lawns that are grown rather than painted (NyGreen)
    std::vector<NyGreenPlan::Hedge> hedges; // and hedges that stand by themselves
    std::vector<NyShrub>        shrubs;    // and shrubs

    void solid(const Vec3& c, const Vec3& half, Surface s = Surface::Stone) { solids.push_back({ c, half, s, false, false }); }
};

// Parts by the square of ground they stand on, so distance and view can drop them.
class NyPatches {
public:
    explicit NyPatches(float size = 80.0f, float range = 0.0f) : m_size(size), m_range(range) {}
    NyPart& at(const Vec3& p);
    void into(NyDetail& d);
private:
    struct Cell { int x, z; NyPart part; };
    float m_size, m_range;
    std::deque<Cell> m_cells;                  // not a vector: whoever has a part from at() keeps it while others are added
    size_t m_last = 0;
};

// A thing that moves: one mesh in its own space (x right, y up, +z forward, metres,
// origin on the ground at its middle), drawn at each transform given that frame.
struct NyModel {
    NyPart part;
    std::vector<Mat4> at;
};

// Something in the district that moves by itself: trains, boats, a carousel.
// Built with the rest; update() writes each model's transforms and nothing else.
struct NyMover {
    std::vector<NyModel> models;
    virtual ~NyMover() = default;
    // `seconds` since the start, `hour` of the day 0..24, `eye` the camera. The
    // same arguments must give the same picture: position is a function of time.
    virtual void update(double seconds, float hour, const Vec3& eye) = 0;
};

// In one of the rooms, or anywhere under the pavement.
inline bool nyIndoors(const std::vector<NyRoom>& rooms, const Vec3& p) {
    if (p.y < -0.6f) return true;
    for (const NyRoom& r : rooms)
        if (p.x > r.lo.x - 0.2f && p.x < r.hi.x + 0.2f && p.y > r.lo.y - 0.2f && p.y < r.hi.y + 0.4f && p.z > r.lo.z - 0.2f && p.z < r.hi.z + 0.2f) return true;
    return false;
}
// What is left of a rectangle when others are taken out of it.
std::vector<NyRect> nyWithout(const NyRect& r, const std::vector<NyRect>& holes);

// Triangles. Every face is given by the way it looks, so none can be inside out.
namespace nymesh {
// Corners in order round the face, either way round; `out` says which side is seen.
void facing(SimpleMeshData& m, const Vec3& out, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col);
// A sheet of `count` boards of the tile Planks. They run from a to d; a-b and d-c are their ends.
void boards(SimpleMeshData& m, const Vec3& out, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col, int count = 4);
// Corners anticlockwise seen from outside.
void quad(SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col);
void tri(SimpleMeshData& m, const Vec3& out, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& col);
// Axis aligned. No underside when it stands on the ground.
void box(SimpleMeshData& m, const Vec3& c, const Vec3& h, const Vec3& col, const Vec3* roof = nullptr, SimpleMeshData* lid = nullptr);   // `lid`: where the top goes
// Any orientation: three half extents, at right angles.
void block(SimpleMeshData& m, const Vec3& c, const Vec3& x, const Vec3& y, const Vec3& z, const Vec3& col);
// A square bar from a to b, open ended.
void beam(SimpleMeshData& m, const Vec3& a, const Vec3& b, float half, const Vec3& col);
// A round bar from a to b, `ra` thick at a and `rb` at b, with caps.
void rod(SimpleMeshData& m, const Vec3& a, const Vec3& b, float ra, float rb, const Vec3& col, int sides = 8);
// Upright: a cylinder with a cone of `cone` metres on it.
void drum(SimpleMeshData& m, const Vec3& c, float radius, float halfHigh, float cone, const Vec3& col, int sides = 14);
// A ball, squashed by the half extents.
void ball(SimpleMeshData& m, const Vec3& c, const Vec3& half, const Vec3& col, int rings = 6, int sides = 10);
struct Ring { float r, y; };
// A profile (radius, height), bottom to top, turned about the upright axis at c: urns, domes, posts.
void lathe(SimpleMeshData& m, const Vec3& c, const std::vector<Ring>& profile, const Vec3& col, int sides = 16);
// A flat outline in the xz plane, anticlockwise from above, raised from y0 to y1
// with a top. Convex.
void prism(SimpleMeshData& m, const std::vector<Vec3>& outline, float y0, float y1, const Vec3& col, const Vec3* roof = nullptr);
}

} // namespace pm
