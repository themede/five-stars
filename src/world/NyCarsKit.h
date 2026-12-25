// =============================================================================
//  NyCarsKit.h - what the bodies in NyCars*.cpp are made with. For those files only.
//
//  A car is two loops. A Loop is an outline seen from above: a front that bows, two
//  round corners, sides that taper, a rear. The lower body is a wall round one loop,
//  its height and its lean given by a Shape; the cabin is a wall between a loop at
//  the belt and a smaller one at the roof. Lids - bonnet, roof, boot - close them.
//  Both surfaces can be asked where they are, and everything else is laid on them:
//  glass, lamps, grilles, seams, handles. So nothing floats and nothing sinks.
// =============================================================================
#pragma once
#include <vector>
#include "NyCars.h"

namespace pm {
namespace nycars {

namespace ink {
const Vec3 body(1, 1, 1), rubber(.030f, .030f, .032f), plastic(.055f, .056f, .060f), dark(.018f, .018f, .020f), gap(.022f, .022f, .024f);
const Vec3 chrome(.70f, .71f, .73f), alloy(.52f, .53f, .55f), iron(.20f, .205f, .21f), window(.13f, .15f, .17f), lamp(.80f, .82f, .84f);
const Vec3 red(.42f, .018f, .014f), amber(.62f, .22f, .02f), white(.66f, .66f, .64f), cream(.58f, .52f, .38f), primer(.23f, .22f, .21f);
const Vec3 rust(.20f, .075f, .03f), wood(.24f, .125f, .055f), canvas(.045f, .043f, .042f), tan(.36f, .24f, .14f), grey(.16f, .165f, .175f);
}

struct P2 { float z, y; };
using Line = std::vector<P2>;                    // front to back
float along(const Line& l, float z);             // smooth, never past its own points

struct Loop {
    float front = 2, rear = -2, half = .9f;
    float cfz = .3f, cfx = .25f, crz = .25f, crx = .2f;       // the corners' reach along and across
    float bowF = .1f, bowR = .05f;               // how far the middle stands out in front of them
    float taperF = .06f, taperR = .05f;          // of the half width, lost from the middle to the corner
    float hipF = 0, hipR = 0, axleF = 1.3f, axleR = -1.3f;    // swelling over the wheels
    const Loop* host = nullptr;                  // sides that keep `in` from this one's instead
    float in = 0;

    float side(float z) const;                   // half width
    float zF() const { return front - bowF - cfz; }
    float zR() const { return rear + bowR + crz; }
    // u: 0..1 the front from its middle, 1..2 the corner, 2..3 the side, 3..4 the rear corner, 4..5 the rear.
    Vec3  at(float u) const;
    Vec3  normal(float u) const;
    float uz(float z) const;                     // on the side
    float ux(float x, bool rear_) const;         // on the front or the rear, round the corner if need be
};

enum class Head  { Round, Twin, Square, SquareTwin, Swept, Slim, Popup, Bug };
enum class Tail  { Round, Twin, Block, Tall, Swept, Bar, Fin, Small };
enum class Grille { None, Bars, Rods, Egg, Mesh, Slot, Split, Crest };
enum class Bumper { Body, Blade, Big, Plastic, Pipe };
enum class Rim   { Steel, Cap, Star5, Multi, Wire, Mag, Turbine, Dish, Van };
enum class Hat   { Steel, Cloth, Folded };       // a roof, a soft top up, a soft top down

struct Edge { float base, roof; };               // z of a window's edge at the belt and at the roof

struct Shape {
    NyCarInfo info;
    Loop  tub;
    Line  top, low;                              // the shoulder and the sill
    // The section of a side: narrower at the sill by `tuck`, widest at `crease` of its height, leaning in by `lean`
    // to the shoulder, whose edge is rounded by `round`. `bone` sharpens the crease.
    float tuck = .07f, crease = .58f, lean = .045f, round = .055f, bone = .005f;
    float nose = .07f, under = .07f, tail = .04f, tailUnder = .06f;     // the same for the two ends
    float crownF = .05f, crownR = .035f, bulge = 0, valley = 0;         // of bonnet and boot lid
    float gapR = .055f, flare = .012f;           // room round the tyre, lip of the arch
    float tread = .19f;
    Rim   rim = Rim::Steel;
    Vec3  rimCol = ink::alloy;
    bool  whitewall = false;
    // The cabin: foot and head of the windscreen, head and foot of the rear window, on the centre line.
    float z0 = .9f, z1 = .2f, z2 = -.9f, z3 = -1.5f;
    float shoulder = .03f;                       // from the edge of the body to the foot of the cabin
    float roofHalf = .58f, roofRound = .05f, roofCrown = .035f, dropF = .03f, dropR = .04f, taperT = .06f;
    float bow0 = .16f, bow1 = .08f, bow2 = .05f, bow3 = .08f, pillarF = .09f, pillarR = .12f, belly = .025f;
    float glass0 = .05f, glass1 = .93f, post = .035f;
    std::vector<Edge> win;                       // window edges, front to back
    bool  rearGlass = true, splitScreen = false;
    float rearLow = 0;                           // the rear pane starts this far up (0: like the others)
    Vec3  roofCol = Vec3(-1, 0, 0);              // when not the body's
    Hat   hat = Hat::Steel;
    // Fittings.
    std::vector<float> doors;                    // z of the shut lines on the flank
    float handle = .80f;                         // height
    bool  flushHandles = false, sliding = false;
    Head  head = Head::Swept;
    float headY = .64f, headX = .62f, headW = .16f, headH = .07f;
    Tail  tailLamp = Tail::Swept;
    float tailY = .74f, tailX = .62f, tailW = .16f, tailH = .08f;
    Grille grille = Grille::Mesh;
    float grilleY = .55f, grilleH = .10f, grilleX = .40f;
    Bumper bumper = Bumper::Body;
    float bumpY = .43f, bumpH = .055f;
    Vec3  trimCol = ink::plastic;                // of mirrors and mouldings
    bool  chromed = false;                       // window surrounds, handles and mirrors in chrome
    float rubStrip = -1;                         // height of a moulding along the flank
    bool  woody = false, skirt = false, spoiler = false, exhausts = false, aerial = true;
    float mirrorZ = 0;                           // 0: at the foot of the windscreen
    // Inside.
    std::vector<float> rows{ .05f, -.80f };      // z of the seats' cushions
    int   frontBench = 0;
    Vec3  seatCol = ink::grey;
    float floorY = .26f, dashY = 0;              // 0: just under the glass
    // Behind the cabin of a pickup.
    float bed0 = 0, bed1 = 0, bedY = .62f;
    float chassis = 0, cabHigh = 0;              // a lorry: the body ends behind the cab, this is the tail; the roof of the cab
    // Whatever only this one has.
    void (*extra)(struct Build&) = nullptr;
};
Shape nyCarShape(NyCarId id);

// How finely: one of these for each level.
struct Fine { int nose, corner, arch, round; bool inside; };

struct Build {
    const Shape& s;
    NyCarModel&  m;
    Fine  n;
    Loop  base, roof;
    float roofY = 1.4f;
    int   lod;
    bool  both = true;                           // everything drawn on the right is drawn on the left too

    Build(const Shape& shape, NyCarModel& model);

    // ---- triangles. `out` is roughly the way the face looks.
    void quad(SimpleMeshData& to, const Vec3& out, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col);
    void tri(SimpleMeshData& to, const Vec3& out, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& col);
    void box(SimpleMeshData& to, const Vec3& c, const Vec3& h, const Vec3& col, float tilt = 0);     // tilt: leans back, radians
    void rod(SimpleMeshData& to, const Vec3& a, const Vec3& b, float r, const Vec3& col, int sides = 6);
    void disc(SimpleMeshData& to, const Vec3& c, const Vec3& axis, float r, float dome, const Vec3& col, int sides);
    void ringOf(SimpleMeshData& to, const Vec3& c, const Vec3& axis, float r0, float r1, float deep, const Vec3& col, int sides);
    void letters(const char* text, const Vec3& at, const Vec3& right, const Vec3& up, float high, const Vec3& col);

    // ---- the surfaces
    float topY(float x, float z) const;                       // bonnet, boot
    float edgeY(float u) const;                               // the shoulder over the loop
    float lowY(float u) const { return along(s.low, tub().at(u).z); }
    Vec3  skin(float u, float y, float lift = 0) const;       // the lower body
    Vec3  house(float ub, float ur, float f, float lift = 0) const;
    Vec3  lid(float x, float z, float lift = 0) const { return Vec3(x, topY(x, z) + lift, z); }
    Vec3  wall(float u, float y, float lift = 0) const;       // the lower body as it was built, on its facets
    Vec3  flank(float z, float y, float lift = 0) const { return wall(tub().uz(z), y, lift); }
    Vec3  hull(float z, float y) const;                       // the same by z alone, on past the side into the corners, on the facets
    Vec3  face(float x, float y, bool rear, float lift = 0) const { return wall(tub().ux(x, rear), y, lift); }
    const Loop& tub() const { return s.tub; }

    // ---- laid on the lower body, by (u, y)
    struct Q { float u, y; };
    void patch(SimpleMeshData& to, Q a, Q b, Q c, Q d, float lift, const Vec3& col);
    void seam(const std::vector<Q>& line, float wide = .008f, const Vec3& col = ink::gap);
    void lidSeam(const std::vector<Q>& line, float wide = .008f);                              // the same on top, by (x, z)
    // A moulding round part of the loop: from u0 to u1, its middle at y, standing `out` proud.
    void band(SimpleMeshData& to, float u0, float u1, float y, float half, float out, const Vec3& col, int steps, float rise = 0);

    // ---- the parts, in the order they are made
    void body();                                 // NyCarsBody.cpp
    void cabin();
    void bed();
    void wheels();                               // NyCarsWheel.cpp
    void inside();                               // NyCarsInside.cpp
    void lamps();                                // NyCarsTrim.cpp
    void front();
    void seams();
    void fittings();
    void plates();
    void wear();                                 // the second look
    void finish();

private:
    struct Station { float u, cutA, cutB, z = 0; bool chord = false; };     // the arch above it, for the cells before and behind
    std::vector<Station> m_ring;
    // The metal as it was cut, for whatever is laid on it: a lamp is clipped to the facets under it, so it
    // lies on them exactly and need not stand off. By (u, y) on the wall, by (x, z) on the lids.
    struct Facet { Q q[4]; Vec3 p[3]; int n; };          // four corners when they lie in one plane
    std::vector<Facet> m_wall, m_lids;
    std::vector<size_t> m_from;                  // the first facet of the wall behind each station
    void metal(std::vector<Facet>& on, const Vec3& out, const Vec3 (&p)[4], const Q (&q)[4]);
    void lay(const std::vector<Facet>& on, size_t from, size_t to, SimpleMeshData& mesh, const Q (&q)[4], float lift, const Vec3& col, bool top);
    size_t cell(float u) const;
    bool within(const Facet& f, const Q& c) const;
    Vec3 at(const Station& q, float y) const { return q.chord ? hull(q.z, y) : skin(q.u, y); }
    void arches();
    void lids();
    float inset(const Vec3& n, float f) const;
};

void smooth(SimpleMeshData& m, float crease);    // shares corners and rounds the shading over shallow edges
void append(SimpleMeshData& to, const SimpleMeshData& from);

} // namespace nycars
} // namespace pm
