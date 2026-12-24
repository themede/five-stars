// =============================================================================
//  NyLandmarksAKit.h - what the five landmarks are put together from.
//
//  A Plan is a building site seen from its front: u runs along the front to the
//  right, v goes back into the block, y is up. A Face is one wall seen from
//  outside: x to the right, y up, d out of the wall. Buildings are written in
//  those, so which way a building faces the street is one line of its file.
// =============================================================================
#pragma once
#include "NyDetail.h"
#include <cmath>
#include <string>

namespace pm { namespace nya {

// Tints, linear, over the skin's own texture.
const Vec3 kLime(.62f, .57f, .48f), kLimeDark(.47f, .43f, .36f), kMarble(.70f, .68f, .63f), kGranite(.30f, .29f, .28f);
const Vec3 kBlack(.045f, .045f, .05f), kGlassTint(.05f, .07f, .09f), kSteel(.50f, .52f, .54f), kBronze(.17f, .11f, .055f);
const Vec3 kIron(.05f, .07f, .06f), kCopper(.20f, .36f, .29f), kRoof(.115f, .115f, .12f), kPave(.36f, .35f, .33f);
const Vec3 kGold(.55f, .38f, .12f), kWarm(1.0f, .78f, .50f);
// Glow at a twentieth of a lamp: dark glass by day, a lit room after dark.
const Vec3 kRoom(.056f, .043f, .027f), kRoomCool(.044f, .046f, .043f);

struct Face {
    Vec3 o, r, n;                 // corner on the ground, along to the right, out
    float len = 0;
    Vec3 at(float x, float y, float d) const { return o + r * x + n * d + Vec3(0, y, 0); }
    Face moved(float x, float d) const { Face f = *this; f.o = at(x, 0, d); return f; }
};

struct Plan {
    Vec3 o, r, in;
    float w = 0, deep = 0;        // the site: u 0..w, v 0..deep
    enum Side { West, East };     // which way the front looks
    Plan(const NyBlock& b, Side front);
    Vec3 at(float u, float y, float v) const { return o + r * u + in * v + Vec3(0, y, 0); }
    Vec3 dir(float u, float y, float v) const { return r * u + in * v + Vec3(0, y, 0); }
    Vec3 half(float u, float y, float v) const { return Vec3(std::fabs(r.x * u + in.x * v), y, std::fabs(r.z * u + in.z * v)); }
    // Walls of a rectangle, seen from outside.
    Face front(float u0, float u1, float v) const { return { at(u0, 0, v), r, -in, u1 - u0 }; }
    Face back (float u0, float u1, float v) const { return { at(u1, 0, v), -r, in, u1 - u0 }; }
    Face left (float u, float v0, float v1) const { return { at(u, 0, v1), -in, -r, v1 - v0 }; }
    Face right(float u, float v0, float v1) const { return { at(u, 0, v0), in, r, v1 - v0 }; }
    Face wall(int i, float u0, float u1, float v0, float v1) const {
        return i == 0 ? front(u0, u1, v0) : i == 1 ? right(u1, v0, v1) : i == 2 ? back(u0, u1, v1) : left(u0, v0, v1);
    }
};

// One building being made: the body is always drawn, fine relief to 250 m, small
// things to 120 m.
struct Site {
    NyDetail& out;
    Plan plan;
    NyPart body;
    NyPatches fine{ 80.0f, 250.0f }, small{ 60.0f, 120.0f };
    uint32_t rng;
    Site(NyDetail& d, const Plan& p, uint32_t seed) : out(d), plan(p), rng(seed) {}
    ~Site();
    Site(const Site&) = delete;
    Site& operator=(const Site&) = delete;
    float rnd();
    SimpleMeshData& of(NySkin s) { return body.of(s); }
    // A box in plan coordinates, and one a body stops at.
    void box(SimpleMeshData& m, float u0, float u1, float y0, float y1, float v0, float v1, const Vec3& col, const Vec3* roof = nullptr);
    void solid(float u0, float u1, float y0, float y1, float v0, float v1, Surface s = Surface::Stone);
    void lamp(const Vec3& p, float intensity = 230.0f, float range = 20.0f);
};

// ------------------------------------------------------------- flat pieces ---
enum : unsigned { kNoTop = 1, kNoFoot = 2, kNoEnds = 4, kNoLeft = 8, kNoRight = 16, kNoFront = 32 };
// Like nymesh::facing, but two neighbouring corners may be the same point.
void sheet(SimpleMeshData& m, const Vec3& out, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col);
void panel(SimpleMeshData& m, const Face& f, float x0, float x1, float y0, float y1, float d, const Vec3& col);
// A box on a wall, from depth d0 out to d1; its back is never seen.
void bar(SimpleMeshData& m, const Face& f, float x0, float x1, float y0, float y1, float d0, float d1, const Vec3& col, unsigned skip = 0);
struct Pt { float d, y; };        // a moulding's section, bottom to top
// End 1: mitred round an outside corner, -1: into an inside one, 0: cut square.
void moulding(SimpleMeshData& m, const Face& f, float x0, float x1, float y, const std::vector<Pt>& p, const Vec3& col, int end0 = 0, int end1 = 0);
// The same moulding round all four sides.
void band(SimpleMeshData& m, const Plan& p, float u0, float u1, float v0, float v1, float y, const std::vector<Pt>& s, const Vec3& col);
std::vector<Pt> cornice(float high, float out);          // classical: bed mould, corona, cyma
// Blocks under a cornice, evenly.
void dentils(SimpleMeshData& m, const Face& f, float x0, float x1, float y, float high, float wide, float gap, float d0, float d1, const Vec3& col);

// ------------------------------------------------------------------ arches ---
struct Arch { float cx, half, foot, spring, rise; };     // rise above the springing at the crown
Vec3 archPoint(const Face& f, const Arch& a, float t, float grow, float d);   // t 0..1 left to right
// A wall x0..x1, foot..y1 with the arch cut out of it, and the reveal `deep` behind it.
void archWall(SimpleMeshData& m, const Face& f, float x0, float x1, float y1, const Arch& a, float d, float deep, const Vec3& col, int seg = 16);
void archSheet(SimpleMeshData& m, const Face& f, const Arch& a, float d, const Vec3& col, int seg = 16);
void archRing(SimpleMeshData& m, const Face& f, const Arch& a, float wide, float d0, float d1, const Vec3& col, int seg = 16);
void archBars(SimpleMeshData& m, const Face& f, const Arch& a, int across, float rows, float half, float d0, float d1, const Vec3& col);

// ------------------------------------------------------------ window walls ---
// Piers from bottom to top, spandrels between them, glass behind both.
struct Grid {
    float bay = 5.0f, pier = 1.5f, pierOut = 0.35f;
    float sill = 0.9f, head = 0.35f, spanOut = 0.0f, glassIn = 0.4f;
    int   panes = 2;
    float mullion = 0.25f, mullionOut = 0.12f;
    NySkin pierSkin = NySkin::Stone, spanSkin = NySkin::Metal;
    Vec3  pierCol = kLime, spanCol = Vec3(.17f, .17f, .175f), mullionCol = kSteel;
    float lit = 0.3f;             // share of windows with someone in
    int   sash = 0;               // floors from the bottom that get window bars
    int   ribs = 0;               // upright ribs on each of those floors' spandrels
    bool  sills = false;          // stone sills on them
};
// Ends as in moulding. Returns the number of bays.
int windowWall(Site& s, const Face& f, float x0, float x1, float y0, float y1, int floors, const Grid& g, int end0 = 1, int end1 = 1);
void windowBox(Site& s, float u0, float u1, float v0, float v1, float y0, float y1, int floors, const Grid& g);
void roof(Site& s, float u0, float u1, float v0, float v1, float y, float parapet, const Vec3& col, NySkin skin = NySkin::Stone);
// Machines, vents, a stair head and perhaps a tank on a roof.
void roofPlant(Site& s, float u0, float u1, float v0, float v1, float y, int units, bool tank);

// ------------------------------------------------------------------- round ---
// Averages normals of touching faces that differ by less than about 50 degrees,
// for all that was added since `from`.
void smooth(SimpleMeshData& m, size_t from, float cosLimit = 0.62f);
void blob(SimpleMeshData& m, const Vec3& c, const Vec3& x, const Vec3& y, const Vec3& z, const Vec3& col, int rings = 7, int sides = 10);
enum class Capital { Plain, Ionic, Leaves };
void column(SimpleMeshData& m, const Vec3& foot, float high, float radius, Capital cap, const Vec3& col, int flutes = 14);
void balustrade(Site& s, const Vec3& a, const Vec3& b, float high, const Vec3& col, bool solid = true);
void urn(SimpleMeshData& m, const Vec3& foot, float high, const Vec3& col);
// A robed figure, `ahead` the way it looks. wings: spread behind it.
void figure(SimpleMeshData& m, const Vec3& foot, float high, const Vec3& ahead, const Vec3& col, float armUp, bool wings = false);

// ----------------------------------------------------------- street things ---
void stairs(Site& s, float u0, float u1, float y0, float y1, float vFoot, float vHead, int steps, const Vec3& col);
void doors(Site& s, const Face& f, float x0, float x1, float y0, float y1, int leaves, float d, const Vec3& frame);
void canopy(Site& s, const Face& f, float x0, float x1, float y, float out, const Vec3& col);
void lampPost(Site& s, const Vec3& foot, float high, int globes, const Vec3& col);
void lantern(Site& s, const Face& f, float x, float y, float size, const Vec3& col, bool light = true);
void flagpole(Site& s, const Vec3& foot, float high, const Vec3& cloth, const Vec3& stripe);
void bench(Site& s, const Vec3& c, const Vec3& along, const Vec3& seat, const Vec3& leg, bool back);
void planter(Site& s, float u0, float u1, float v0, float v1, float high, const Vec3& col, int shrubs);
void tree(Site& s, const Vec3& foot, float high, float radius, bool grate);
void bollards(Site& s, const Vec3& a, const Vec3& b, int n);
// Shop windows along a ground floor: one name per shop.
void shops(Site& s, const Face& f, float x0, float x1, float y1, const std::vector<const char*>& names, const Vec3& frame);
void rollDoor(Site& s, const Face& f, float x0, float x1, float y1);
float textWidth(const std::string& t, float size);
void letters(SimpleMeshData& m, const Face& f, float cx, float y, float size, const std::string& t, float d, const Vec3& col, float weight = 0.13f);
// letters() without thickness, from x on, for boards with much on them.
void print(SimpleMeshData& m, const Face& f, float x, float y, float size, const std::string& t, float d, const Vec3& col, float weight = .15f);

} } // namespace pm::nya
