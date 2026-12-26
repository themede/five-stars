// =============================================================================
//  NyCivicKit.h - a building written down as what is empty in it.
//
//  Works holds volumes (what the street sees), spaces (the rooms, boxes of air) and
//  the openings between them. raise() then does everything that follows from those:
//  the solids that remain, the outer walls with their holes, the inner walls with
//  the same holes, jambs, floors, ceilings, the NyRooms. So a door cannot be open to
//  the eye and shut to the foot.
//
//  All of it in a Plan's coordinates: u along the front to the right, v into the
//  block, y up. Walls count as in Plan::wall: 0 front, 1 right, 2 back, 3 left.
//  Joinery, lamps and most small things come from NyHallsAKit.h.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "NyCivicParts.h"
#include "NyHallsAKit.h"
#include "NyShopsKit.h"

namespace pm { namespace nyciv {
using namespace nya;
using Mesh = SimpleMeshData;
using K = NySkin;

const float kFoot = .15f;                    // ground floors: one step up from the pavement
const Vec3 kUp(0, 1, 0);
const Vec3 kBrick(.42f, .17f, .12f), kBrickDark(.27f, .13f, .10f), kBrickBuff(.50f, .40f, .27f), kWhitewash(.66f, .65f, .61f), kTileWhite(.70f, .71f, .69f);
const Vec3 kMint(.38f, .52f, .44f), kSage(.30f, .38f, .30f), kInstitute(.52f, .55f, .47f), kSlate(.13f, .14f, .16f), kConcrete(.40f, .39f, .37f);
const Vec3 kRed(.52f, .045f, .03f), kNavy(.035f, .055f, .13f), kChrome(.60f, .62f, .64f), kPaper(.72f, .69f, .61f), kRubber(.03f, .03f, .033f);
const Vec3 kCool(.80f, .92f, 1.0f), kDay(.95f, .97f, 1.0f);

enum class Ground { Tiles, Checks, Boards, Plain, Carpet, Figured };     // Figured: a carpet with a pattern
inline bool carpeted(Ground g) { return g == Ground::Carpet || g == Ground::Figured; }
struct Finish {
    Dress  dress;
    Ground ground = Ground::Tiles;
    Vec3   fa = Vec3(.42f, .40f, .36f), fb = Vec3(.36f, .34f, .31f);
    float  grain = .6f;                      // the size of a tile, the width of a board
    Vec3   ceiling = kWhitewash;
};
// What the floor is laid with. Large checks are stone, small ones linoleum; a plain
// floor of a colour of its own is sheet linoleum, a grey one poured concrete.
inline K floorSkin(const Finish& f) {
    const Vec3& c = f.fa;
    const float hi = std::max(c.x, std::max(c.y, c.z)), lo = std::min(c.x, std::min(c.y, c.z));
    switch (f.ground) {
    case Ground::Carpet: return K::Carpet;
    case Ground::Figured: return K::FigureCarpet;
    case Ground::Checks: return f.grain < .75f ? K::Lino : K::Terrazzo;
    case Ground::Plain:  return hi - lo > .20f * hi ? K::SheetLino : K::Pavement;
    default:             return K::Terrazzo;
    }
}
// Wall colour, panelling (0: none) and its colour; the rest can be set after.
Finish finish(const Vec3& wall, float dado, const Vec3& dadoCol, Ground g, const Vec3& fa, const Vec3& fb);

struct Space { Box3 b; Finish f; std::string name; float ambient, muffle; bool top, foot; std::vector<Way> more; std::vector<Box3> holes, above; };    // parts of the floor and of the ceiling left open
struct Volume { Box3 b; K skin; Vec3 col; float parapet; K baseSkin; Vec3 baseCol; float base; bool lid; };
struct Opening { Box3 b; bool alongU; Vec3 casing; float wide; };    // alongU: its width lies along u
struct Pane { int volume, wall; float a, b, y0, y1; int cols, rows; Vec3 frame, stone; };

class Works {
public:
    Site   s;
    Inside h;
    Works(NyDetail& out, const Plan& plan, uint32_t seed, float thing = 45.0f, float form = 60.0f) : s(out, plan, seed), h(s, thing, form) {}

    int volume(const Box3& b, K skin, const Vec3& col, float parapet = .9f, bool lid = true);
    void base(int volume, K skin, const Vec3& col, float high) { Volume& v = m_volumes[(size_t)volume]; v.baseSkin = skin; v.baseCol = col; v.base = high; }
    int space(const Box3& b, const Finish& f, const char* name, float ambient = .25f, float muffle = .55f);
    Space& at(int space) { return m_spaces[(size_t)space]; }
    // Two spaces with nothing between: no wall drawn on that side of either.
    void bare(int space, int wall) { at(space).f.dress.wallsDrawn &= ~(1 << wall); }
    // An opening out of a space through its wall, from a to b along it, to whatever is
    // behind: the next space or the open air.
    Box3 door(int space, int wall, float a, float b, float high = 2.3f, const Vec3& casing = kWalnut, float wide = .10f);
    // An opening that starts above the floor: a counter window, a pane between two rooms.
    Box3 hatch(int space, int wall, float a, float b, float y0, float y1, const Vec3& casing = kWalnut, float wide = .08f);
    // The same with a leaf standing open into the space, hinged at a (or at b).
    Box3 leafed(int space, int wall, float a, float b, const Vec3& leaf, bool atB = false, float high = 2.2f);
    void window(int volume, int wall, float a, float b, float y0, float y1, int cols = 2, int rows = 3, const Vec3& frame = kIron, const Vec3& stone = kLime);
    // A row of n windows, `wide` each, evenly between a and b.
    void windows(int volume, int wall, float a, float b, int n, float wide, float y0, float y1, int cols = 2, int rows = 3, const Vec3& frame = kIron, const Vec3& stone = kLime);
    void carve(const Box3& b) { m_carved.push_back(b); }
    // Lift doors on a wall of a space: x0, step and the open one as lifts() has them.
    // Returns the car, in plan coordinates.
    Box3 liftBank(int space, int wall, float from, float step, int count, int open, LiftArt art);
    // A stair in two flights in the space it is given (y0 to y1 its floor and its ceiling
    // less a storey): up along +v on the left, back on the right.
    void dogleg(const Box3& well, float y0, float y1, const Vec3& tread, const Vec3& riser, Rail rail);
    void raise();

    // The outer wall of a volume, and where on it a plan coordinate lies.
    Face outer(int volume, int wall) const;
    float on(int volume, int wall, float planCoord) const;
    // The inside of a wall, its heights counted from the floor of the space; and where on it a plan coordinate lies.
    Face wallOf(int space, int wall) const { const Box3& b = m_spaces[(size_t)space].b; Face f = inner(s.plan, b, wall); f.o.y = b.y0; return f; }
    float x(int space, int wall, float planCoord) const { return along(m_spaces[(size_t)space].b, wall, planCoord); }
    Face stand(float u, float y, float v, float turn) const { return h.stand(u, y, v, turn); }
    NyPart& thing(const Face& f) { return h.things.at(f.o); }
    nyshop::Pen pen(const Face& f) { return nyshop::Pen(h.things.at(f.o), s.out, { f.o, f.r * -1.0f, f.n }); }
    void label(const char* text, float u, float v) { s.out.labels.push_back({ text, s.plan.at(u, 0, v), 2 }); }

private:
    void outside(int volume);
    void inside(Space& r);
    void jambs(const Opening& o);
    void pane(const Pane& p);
    std::vector<Volume>  m_volumes;
    std::vector<Space>   m_spaces;
    std::vector<Opening> m_openings;
    std::vector<Pane>    m_panes;
    std::vector<Box3>    m_carved;
};

// ---------------------------------------------------------------- lights ---
// Fixtures on a ceiling at y; the lamp hangs under them clear of everything.
void tubes(Works& w, float u, float y, float v, float len, bool alongU, float power = 0);        // a trough of two tubes
void globe(Works& w, float u, float y, float v, float r, float power = 0, float drop = .5f);
void dish(Works& w, float u, float y, float v, float power = 0, const Vec3& shade = kSage * .4f, float drop = .7f);
void downlight(Works& w, float u, float y, float v, float power = 0, const Vec3& light = kWarm);

// A band of stone round a front, a cornice over it, and a name.
void course(Works& w, const Face& f, float x0, float x1, float y, float high, float out, const Vec3& col);
void quoins(Works& w, const Face& f, float x, float y0, float y1, float wide, const Vec3& col, bool right);
void pilasterOn(Works& w, const Face& f, float x, float half, float y0, float y1, float out, const Vec3& col);
// Letters whose width is held to `most`.
float named(Mesh& m, const Face& f, float cx, float y, float size, float most, const std::string& t, float d, const Vec3& col);
void written(Mesh& m, const Face& f, float cx, float y, float size, float most, const std::string& t, float d, const Vec3& col);

} } // namespace pm::nyciv
