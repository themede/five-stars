// =============================================================================
//  NyLandmarksBKit.h - the mason's yard behind NyLandmarksB*.cpp.
//
//  Everything is drawn on a Face: an upright plane with its own right, up and
//  out. A window, a cornice or a letter is written once in those terms and then
//  stands on any wall, square to the street or not.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "NyDetail.h"

namespace pm {
namespace nyb {

using Mesh = SimpleMeshData;

// ------------------------------- colours -------------------------------------
const Vec3 kGlass(.05f, .07f, .09f);
const Vec3 kRoofDark(.115f, .115f, .12f);
const Vec3 kIron(.05f, .06f, .055f);
const Vec3 kBronze(.16f, .12f, .07f);
const Vec3 kVerdigris(.20f, .36f, .30f);
const Vec3 kGranite(.40f, .39f, .38f);
const Vec3 kOak(.20f, .11f, .055f);
const Vec3 kWaterTint(.06f, .13f, .15f);
const Vec3 kLampWarm(1.0f, .80f, .54f);
const Vec3 kLitRoom(.11f, .078f, .040f);    // in the glow mesh: dark glass by day, a lit room by night

// ------------------------------- a wall --------------------------------------
struct Face {
    Vec3 o, u, n;                            // origin, right as seen from outside, outwards
    Face(const Vec3& origin, const Vec3& out) : o(origin), u(-out.z, 0, out.x), n(out) {}
    // The wall from a to b, met with the outside on the right of the walk.
    static Face between(const Vec3& a, const Vec3& b);
    Vec3 at(float x, float y, float d = 0.0f) const { return o + u * x + Vec3(0, y, 0) + n * d; }
    Face by(float x, float y, float d = 0.0f) const { Face f = *this; f.o = at(x, y, d); return f; }
};
const Vec3 kWest(-1, 0, 0), kEast(1, 0, 0), kNorth(0, 0, 1), kSouth(0, 0, -1);

// An opening: `w` is half its width, `spring` where its head begins. point < 0 is a
// flat lintel, 0 a round arch, 1 an equilateral pointed one, more a lancet.
struct Open {
    float u, y0, spring, w, point;
    float rise(float e = 0.0f) const;        // of the head, over the springing
    float apex() const { return spring + rise(); }
};
struct P2 { float x, y; };
// Its outline grown by e, from the left foot over the head to the right foot.
std::vector<P2> outline(const Open& o, float e, int perHalf);

void panel(Mesh& m, const Face& f, float u0, float u1, float y0, float y1, float d, const Vec3& col);
// A box on the wall from depth d0 out to d1: front, sides, top, underside; no back.
void slab(Mesh& m, const Face& f, float u0, float u1, float y0, float y1, float d0, float d1, const Vec3& col);
// Wall round an opening, and the reveal behind it.
void pierced(Mesh& m, const Face& f, float u0, float u1, float y0, float y1, const Open& o, float reveal, const Vec3& col, int perHalf = 5);
// What closes it: glass, a door, a tympanum.
void infill(Mesh& m, const Face& f, const Open& o, float d, const Vec3& col, int perHalf = 5);
// A moulding that follows the opening between offsets e0 and e1, standing from d0 to d1.
void surround(Mesh& m, const Face& f, const Open& o, float e0, float e1, float d0, float d1, const Vec3& col, int perHalf = 5, bool jambs = true);
void ring(Mesh& m, const Face& f, float u, float y, float r0, float r1, float d0, float d1, const Vec3& col, int sides = 16, bool rim = true);
void disc(Mesh& m, const Face& f, float u, float y, float r, float d, const Vec3& col, int sides = 16);
void bar(Mesh& m, const Face& f, float u0, float y0, float u1, float y1, float half, float d0, float d1, const Vec3& col);
// Stone bars of a gothic window: lights with pointed heads, and wheels over them.
void tracery(Mesh& m, const Face& f, const Open& o, int lights, float d0, float d1, const Vec3& col);
// A row of blocks: dentils, modillions, merlons.
void blocks(Mesh& m, const Face& f, float u0, float u1, float y0, float y1, float d0, float d1, float wide, float pitch, const Vec3& col);
// A triangle of wall standing on y, and its two raking mouldings.
void gable(Mesh& m, const Face& f, float u0, float u1, float y, float peak, float d, const Vec3& col);
void raking(Mesh& m, const Face& f, float u0, float u1, float y, float peak, float thick, float d0, float d1, const Vec3& col);
// Letters of height h centred on u, built of strokes. Capitals, digits, . ' and -
float textWidth(const char* s, float h);
void text(Mesh& m, const Face& f, float u, float y, float h, const char* s, const Vec3& col, float d0 = 0.0f, float d1 = 0.05f);
void clockFace(Mesh& stone, Mesh& dark, Mesh& glow, const Face& f, float u, float y, float r, float d, float hour);

// ---------------------------- along a wall -----------------------------------
// A moulding swept along a path in plan with the outside on the right of the walk,
// mitred at the corners. The profile is (out, up), walked upwards.
void sweep(Mesh& m, const std::vector<Vec3>& path, bool closed, float y, const std::vector<P2>& profile, const Vec3& col);
// The same path moved outwards by d.
std::vector<Vec3> offset(const std::vector<Vec3>& path, bool closed, float d);
std::vector<P2> corniceProfile(float high, float out);     // a classical one
// A flat outline facing up; convex, or seen whole from its middle.
void lid(Mesh& m, const std::vector<Vec3>& outline, float y, const Vec3& col);
std::vector<Vec3> rect(const Vec3& lo, const Vec3& hi);    // walked for sweep()

// --------------------------- things of stone ---------------------------------
enum class Order { Plain, Doric, Corinthian };
void column(Mesh& m, const Vec3& base, float r, float h, Order order, const Vec3& col, int flutes = 16);
void pilaster(Mesh& m, const Face& f, float u, float y0, float y1, float half, float d, const Vec3& col, bool leafy);
void balustrade(Mesh& m, const Face& f, float u0, float u1, float y, float d, const Vec3& col, float h = 1.05f);
void pinnacle(Mesh& m, const Vec3& base, float half, float shaft, float spire, const Vec3& col);
// A crocketed spire on `sides` sides.
void spire(Mesh& m, const Vec3& base, float r, float h, int sides, const Vec3& col, int crockets);
void stoneCross(Mesh& m, const Vec3& base, const Vec3& across, float h, const Vec3& col);
void urn(Mesh& m, const Vec3& base, float h, const Vec3& col);
enum class Pose { Still, Blessing, Scales, Reading, Reaching };
// A robed figure h tall that looks along `dir`. `fine` 0 for one far up a wall.
void figure(Mesh& m, const Vec3& base, const Vec3& dir, float h, const Vec3& col, Pose pose, int fine = 1);
void lion(Mesh& m, const Vec3& base, const Vec3& dir, float h, const Vec3& col);

// ------------------------------- a site --------------------------------------
// One block being built on. a: metres east of its west building line; w: metres
// north of its middle.
struct Site {
    const NyBlock& b;
    NyDetail& out;
    NyPart body;                             // seen from anywhere
    NyPatches fine{ 60, 250 }, mid{ 60, 160 }, tiny{ 60, 90 };
    float zc, len, half;                     // middle, length, half depth
    uint32_t seed;

    Site(const NewYork& city, NySite which, NyDetail& to);
    Vec3 at(float a, float w, float y = 0.0f) const { return Vec3(b.x0 + a, y, zc + w); }
    Mesh& big(NySkin s) { return body.of(s); }
    Mesh& fineAt(const Vec3& p, NySkin s) { return fine.at(p).of(s); }
    Mesh& midAt(const Vec3& p, NySkin s) { return mid.at(p).of(s); }
    Mesh& tinyAt(const Vec3& p, NySkin s) { return tiny.at(p).of(s); }
    float rnd();                             // 0..1

    void solid(float a0, float a1, float w0, float w1, float y0, float y1, Surface s = Surface::Stone);
    // Over a piece of a wall that is square to the axes.
    void solid(const Face& f, float u0, float u1, float y0, float y1, float d0, float d1, Surface s = Surface::Stone);
    void light(const Vec3& p, float intensity = 200.0f, float range = 18.0f, const Vec3& col = kLampWarm);
    void tree(const Vec3& p, float height, float radius);
    void name(const char* text, const Vec3& p);
    void done();                             // hands everything over

    // Ground: a sheet over the block's paving, a lawn in a kerb.
    void paving(float a0, float a1, float w0, float w1, const Vec3& col, float y = 0.035f, NySkin skin = NySkin::Pavement);
    void joints(float a0, float a1, float w0, float w1, float pitch, const Vec3& col);
    // The dark floor and far walls of a building with open doors, for eyes too far off to see
    // its rooms. They lie just behind the real ones; none may cross a room or stand in a door.
    void backing(float a0, float a1, float w0, float w1, float y0, float y1, const std::vector<Vec3>& walls = {});
    void lawn(float a0, float a1, float w0, float w1);
    // Steps down from f (its origin on the ground under the top edge) towards f.n.
    void stairs(const Face& f, float u0, float u1, int steps, float rise, float tread, const Vec3& col, NySkin skin = NySkin::Stone, float base = 0.0f);
    void fence(const Vec3& p, const Vec3& q, float h, bool spears = true);
    void hedge(float a0, float a1, float w0, float w1, float h);
    void bench(const Vec3& p, const Vec3& dir);
    void planter(const Vec3& p, float half, float h, const Vec3& col, bool shrub = true);
    void treePit(const Vec3& p, float height, float radius);
    void cafeTable(const Vec3& p, const Vec3& cloth, bool parasol = true);
    void lampPost(const Vec3& p, float h, int globes = 1);
    void wallLantern(const Face& f, float u, float y, float d, float size = 1.0f, bool lit = true);
    void bollards(const Vec3& p, const Vec3& q, float pitch);
    void flag(const Vec3& base, float h, const Vec3& a, const Vec3& b);
    void kiosk(const Vec3& p, const Vec3& dir, const char* sign, const Vec3& col);
    void statue(const Vec3& p, const Vec3& dir, float plinth, float h, Pose pose, const Vec3& metal, const char* words = nullptr);
    void basin(const Vec3& p, float r, int tiers, const Vec3& col);
    void cycleRack(const Vec3& p, const Vec3& dir, int hoops);
    void awning(const Face& f, float u0, float u1, float y, float drop, float reach, const Vec3& a, const Vec3& b);
};

} // namespace nyb
} // namespace pm
