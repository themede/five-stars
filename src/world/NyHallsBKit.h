// =============================================================================
//  NyHallsBKit.h - the joiner's shop behind NyHallsB*.cpp.
//
//  An Inner is a Site seen from within: the same block and the same patches, only
//  that these are gone at 110, 20 and 13 metres: walls and what is seen down the length of a
//  hall, then relief, then small things. Walls are Faces that look into
//  the room; a Wall also knows which way the block's own metres run along it, so
//  a door is given where it is in the plan and not where it is on the wall.
// =============================================================================
#pragma once
#include "NyLandmarksBKit.h"
#include "NyLandmarksBPlan.h"
#ifdef _MSC_VER
#pragma warning(disable : 4458)     // a corner called b, a middle called mid: the site's own are not meant
#endif

namespace pm {
namespace nyb {

// ------------------------------- colours -------------------------------------
const Vec3 kUpY(0, 1, 0);
const Vec3 kBrass(.55f, .40f, .14f), kGilt(.62f, .45f, .13f), kCreamPaint(.66f, .61f, .50f), kBlack(.022f, .022f, .025f);
const Vec3 kWalnut(.17f, .085f, .042f), kMahogany(.22f, .075f, .038f), kPine(.42f, .28f, .15f), kLeather(.16f, .045f, .03f), kLeatherGreen(.035f, .10f, .06f);
const Vec3 kPaper(.72f, .69f, .60f), kWhite(.74f, .73f, .69f), kSteelGrey(.36f, .37f, .38f);
const Vec3 kFlame(1.0f, .62f, .22f), kMilkGlass(1.0f, .88f, .68f);

struct Wall : Face {
    float k;                                  // u = k * t, where t is a or w in the plan
    Wall(const Vec3& origin, const Vec3& out, float sign) : Face(origin, out), k(sign) {}
    Vec3 on(float t, float y, float d = 0.0f) const { return at(k * t, y, d); }
    Face face(float t, float y = 0.0f, float d = 0.0f) const { return by(k * t, y, d); }
};

struct Inner : Site {
    Inner(const NewYork& city, NySite which, NyDetail& to, float far_ = 110.0f, float mid_ = 20.0f, float near_ = 13.0f);

    // ---- walls. North and south ones run along a, east and west ones along w.
    Wall alongA(float w, const Vec3& dir) const { return Wall(at(0, w), dir, dir.z > 0 ? -1.0f : 1.0f); }
    Wall alongW(float a, const Vec3& dir) const { return Wall(at(a, 0), dir, dir.x > 0 ? 1.0f : -1.0f); }
    // A stretch of wall with openings in it, both given in plan metres.
    void wall(NySkin skin, const Wall& f, float t0, float t1, float y0, float y1, std::vector<Open> holes, float reveal, const Vec3& col, int perHalf = 5);
    // The same with its other side `thick` behind it.
    void through(NySkin skin, const Wall& f, float thick, float t0, float t1, float y0, float y1, const std::vector<Open>& holes, const Vec3& col, int perHalf = 5);
    // A wall between two rooms, a colour to each side, and the boxes that make it one.
    void partition(NySkin skin, const Wall& f, float thick, float t0, float t1, float y0, float y1, const std::vector<Open>& holes, const Vec3& front, const Vec3& back, int perHalf = 5);
    // A flat band along it, broken where the holes are: skirtings, rails, friezes.
    void strip(NySkin skin, const Wall& f, float t0, float t1, float y0, float y1, float d, const Vec3& col, const std::vector<Open>& holes = {}, float margin = 0.0f);
    // Panelling: a skirting, raised panels `wide` apart and a rail on top.
    void dado(NySkin skin, const Wall& f, float t0, float t1, float y0, float y1, float wide, const Vec3& col, const std::vector<Open>& holes = {});
    // A moulding round a room; it stands out into the room.
    void cornice(NySkin skin, float a0, float a1, float w0, float w1, float y, const std::vector<P2>& profile, const Vec3& col);
    void doorCase(NySkin skin, const Face& f, const Open& o, float wide, float deep, const Vec3& col);

    // ---- floors and ceilings
    void floor(NySkin skin, float a0, float a1, float w0, float w1, float y, const Vec3& col);
    void ceiling(NySkin skin, float a0, float a1, float w0, float w1, float y, const Vec3& col);
    void tiles(NySkin skin, float a0, float a1, float w0, float w1, float y, float pitch, const Vec3& c0, const Vec3& c1);
    void boards(float a0, float a1, float w0, float w1, float y, float wide, const Vec3& col, bool alongAxisA = true);
    // Floor or ceiling of a room with a round hole of radius r in its middle.
    void roundHole(NySkin skin, float a0, float a1, float w0, float w1, float y, float r, const Vec3& col, int sides, bool up);
    // A ceiling with a round hole of radius r in its middle, and the dome over that,
    // `rise` high with an eye of radius `eye`.
    void domed(NySkin skin, float a0, float a1, float w0, float w1, float y, float r, float rise, float eye, const Vec3& flat, const Vec3& dome, int sides = 24);
    // A grid of beams under a ceiling.
    void coffers(NySkin skin, float a0, float a1, float w0, float w1, float y, int na, int nw, float deep, float half, const Vec3& beams, const Vec3& field);
    void carpet(float a0, float a1, float w0, float w1, float y, const Vec3& col, const Vec3& border);

    // ---- stone overhead. Pointed vaults: rise and profile as in Open.
    // A vault is four webs; an apse is made of single ones. A web leans from the crown
    // over `mid` down to the wall between a and b, and is widest there.
    void web(NySkin skin, const Vec3& mid, const Vec3& a, const Vec3& b, float spring, float rise, float point, const Vec3& col, const Vec3& rib, float ribHalf, int parts = 6);
    void vault(NySkin skin, const Vec3 corners[4], float spring, float rise, float point, const Vec3& col, const Vec3& rib, float ribHalf, int parts = 6);

    // ---- ways up. `foot` is the middle of the front of the first step, `dir` goes up.
    // under > 0: the steps are that thick and one can walk below; 0: solid to the foot.
    void flight(const Vec3& foot, const Vec3& dir, float hw, int steps, float rise, float tread, const Vec3& col, NySkin skin, float under = 0.0f);
    enum class Rail { Iron, Brass, Wood };
    void rail(const Vec3& p, const Vec3& q, float h, Rail kind, bool solidToo = true);

    // ---- bookkeeping
    void room(const char* name, float a0, float a1, float w0, float w1, float y0, float y1, float ambient, float muffle);
    void place(NyUse use, const Vec3& p, const Vec3& looks, const char* name, float radius = 1.2f, int id = 0);
    void lift(const Vec3& p, const Vec3& looks, const Vec3& to, const char* name);
    void look(const Vec3& p, const Vec3& looks, const char* name) { place(NyUse::Look, p, looks, name, 1.4f); }
    void seat(const Vec3& p, const Vec3& looks, const char* name) { place(NyUse::Seat, p, looks, name, 1.0f); }

    // ---- furniture. Each stands on p and looks along dir; solids only where said.
    void chair(const Vec3& p, const Vec3& dir, const Vec3& frame, const Vec3& pad, bool arms = false);
    void stool(const Vec3& p, float h, const Vec3& pad);
    void table(const Vec3& p, const Vec3& dir, float hw, float hd, float h, const Vec3& col, bool solidToo = true);
    void roundTable(const Vec3& p, float r, const Vec3& top, bool solidToo = true);
    void desk(const Vec3& p, const Vec3& dir, float hw, const Vec3& col, bool solidToo = true);
    void pew(const Vec3& p, const Vec3& dir, float hw, const Vec3& col);
    void bench(const Vec3& p, const Vec3& dir, float hw, const Vec3& pad, bool solidToo = true);
    void sofa(const Vec3& p, const Vec3& dir, float hw, const Vec3& pad);
    void bookcase(const Face& f, float u0, float u1, float y0, float y1, const Vec3& col, float deep = .34f);
    void books(const Vec3& p, const Vec3& dir, int n);                     // a pile
    void papers(const Vec3& p, float turn, int n);                         // sheets on a desk
    void typewriter(const Vec3& p, const Vec3& dir);
    void telephone(const Vec3& p, const Vec3& dir);
    void cabinet(const Face& f, float u, int drawers, const Vec3& col);    // for files
    void vitrine(const Vec3& p, const Vec3& dir, float hw, float hd, float base, float h, const Vec3& wood);
    void plinth(const Vec3& p, float half, float h, const Vec3& col);
    void bust(const Vec3& p, const Vec3& dir, float h, const Vec3& col, int who);
    void ropes(const std::vector<Vec3>& posts, const Vec3& rope, bool solidToo = true);
    void palm(const Vec3& p, float h, const Vec3& pot);
    void radiator(const Face& f, float u, float y, float hw);
    void wallClock(const Face& f, float u, float y, float r, float hour, const Vec3& rim);
    void sign(const Face& f, float u, float y, float h, const char* words, const Vec3& board, const Vec3& letters, float d = .06f);
    void till(const Vec3& p, const Vec3& dir);
    void counter(const Face& f, float u0, float u1, float h, float deep, const Vec3& front, const Vec3& top);

    // ---- lights: the glass only. lamp() is the light itself.
    void lamp(const Vec3& p, float power = 120.0f, float range = 12.0f, const Vec3& col = kLampWarm) { light(p, power, range, col); }
    void pendant(const Vec3& ceilingAt, float drop, float r, const Vec3& metal, const Vec3& glass = kMilkGlass);
    void chandelier(const Vec3& ceilingAt, float drop, float r, int arms, const Vec3& metal, bool candles = true);
    void sconce(const Face& f, float u, float y, const Vec3& metal, bool two = false);
    void deskLamp(const Vec3& p, const Vec3& dir, const Vec3& shade);
    void candle(const Vec3& p, float h, float r = .018f);
    void votives(const Vec3& p, const Vec3& dir, int rows, int across);     // a stand of small lights

    // ---- pictures
    void framed(const Face& f, float u, float y, float hw, float hh, int subject, const Vec3& frame = kGilt);
    void stained(const Face& f, const Open& o, int lights, int theme, const Vec3& stone, bool rich);
};

// ------------------------------- free shapes ---------------------------------
// A block standing on a face: middle (u, y, d) and half sizes.
void bit(Mesh& m, const Face& f, float u, float y, float d, float hu, float hy, float hd, const Vec3& col);
void ellipse(Mesh& m, const Face& f, float u, float y, float ru, float ry, float d, const Vec3& col, int sides = 12);
// A flat shape on a face, seen whole from its first corner.
void patch(Mesh& m, const Face& f, float d, const std::vector<P2>& corners, const Vec3& col);
// A turned profile seen from its axis: domes, niches, the inside of a drum. From
// angle s0 to s1, measured from +z towards +x.
void hollow(Mesh& m, const Vec3& c, const std::vector<nymesh::Ring>& profile, const Vec3& col, int sides, float s0 = 0.0f, float s1 = TWO_PI);
void annulus(Mesh& m, const Vec3& c, float r0, float r1, const Vec3& c0, const Vec3& c1, int sides, bool up = true);
// A bar bent along points.
void bent(Mesh& m, const std::vector<Vec3>& points, float r, const Vec3& col, int sides = 5);
std::vector<P2> skirting(float h, float d);
inline Vec3 turned(float a) { return Vec3(std::sin(a), 0, std::cos(a)); }
inline Vec3 rightOfDir(const Vec3& d) { return Vec3(d.z, 0, -d.x); }

} // namespace nyb
} // namespace pm
