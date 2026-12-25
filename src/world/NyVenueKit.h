// =============================================================================
//  NyVenueKit.h - what the twenty venues have in common.
//
//  VenueHouse is a Works (NyCivicKit.h) that also remembers who belongs where in it,
//  and has fronts of glass one looks through. Below it: escalators, tanks of fish,
//  tables, bars, awnings, neon - and the frame of time in which everything moves.
//
//  A model that moves is made in a plan of its own (ownPlan): u is x, v is z, so it
//  is written with the same faces and boxes as the building it goes into.
// =============================================================================
#pragma once
#include <functional>
#include "NyCivicThings.h"
#include "NyVenueParts.h"

namespace pm { namespace nyven {
using namespace nyciv;
using namespace nymesh;
using nyshop::Dice;
using nyshop::Pen;
using nyciv::Ground;                                  // not the one the feet ask
using Act = NyVenueAct;
namespace shop = nyshop;

const Vec3 kNeonRed(1.0f, .10f, .07f), kNeonBlue(.12f, .45f, 1.0f), kNeonPink(1.0f, .22f, .62f), kNeonGreen(.12f, 1.0f, .35f),
    kNeonGold(1.0f, .62f, .12f), kNeonCyan(.10f, .85f, .95f);
const Vec3 kLeafCol(.45f, .75f, .40f), kSteelDark(.16f, .17f, .18f), kCard(.47f, .33f, .19f), kSkinTone(.62f, .40f, .28f);

class VenueHouse : public Works {
public:
    NyVenue id;
    VenueHouse(NyVenue v, NyDetail& out, const Plan& plan, uint32_t seed, float thing = 45.0f, float form = 60.0f)
        : Works(out, plan, seed, thing, form), id(v) {}
    // Somebody belongs here: at x, d of a face, looking the way it looks (or back at it).
    void person(const Face& f, float x, float d, Act act, const char* what, bool back = false);
    void person(float u, float y, float v, float turn, Act act, const char* what) { person(stand(u, y, v, turn), 0, 0, act, what); }
    // A front of glass: an opening from y0 to y1 with bars in it, and nothing to walk through.
    void glass(int space, int wall, float a, float b, float y0, float y1, int cols, int rows, const Vec3& frame, bool shut = true);
    // A way in from the street, its leaves standing open into the room.
    void entrance(int volume, int space, int wall, float a, float b, float high, const Vec3& frame);
    Mesh& of3(const Vec3& at, K skin) { return h.things.at(at).of(skin); }
};
// Patches are cut by u and v only. This cuts those made since `from` by storey too, so
// that what stands two floors up is out of range from the street door.
void byStorey(NyDetail& out, size_t from, const std::vector<float>& floors);

// -------------------------------------------------------------- structure ---
// f stands at the middle of the foot and looks the way up. The steps that move are
// escalatorSteps(), drawn by the mover; what is walked on is still.
struct Escalator { float wide, high, tread; int steps; float run() const { return tread * (float)steps; } };
void escalator(VenueHouse& w, const Face& f, const Escalator& e, const Vec3& side, const Vec3& pane);
void escalatorSteps(NyPart& q, const Escalator& e);
// A straight stair with a rail on the sides named (1 left, 2 right of who goes up).
void steps(VenueHouse& w, const Face& f, float wide, float high, float tread, const Vec3& col, const Vec3& riser, int rails,
           nya::Rail kind = nya::Rail::Iron);
enum class Post { Iron, Steel, Concrete, Timber };
void post(VenueHouse& w, float u, float y0, float y1, float v, float r, Post kind, const Vec3& col);
// Along u or v at the ceiling: a bar joist of angles, or a plain beam.
void joist(VenueHouse& w, float u0, float v0, float u1, float v1, float y, float deep, const Vec3& col);
void beamAlong(VenueHouse& w, float u0, float v0, float u1, float v1, float y, float wide, float deep, K skin, const Vec3& col);
void duct(VenueHouse& w, const Vec3& a, const Vec3& b, float r, const Vec3& col);        // in the world, with bands and vents
void parapetWall(VenueHouse& w, float u0, float u1, float v0, float v1, float y, float high, K skin, const Vec3& col);
// Guard rails round a hole in a floor; `open` leaves out one side (Plan::wall's count).
void guard(VenueHouse& w, const Box3& hole, float y, nya::Rail kind, int open = -1);

// ------------------------------------------------------------------ fronts ---
void awning(VenueHouse& w, const Face& f, float x0, float x1, float y, float out, float drop, const Vec3& a, const Vec3& b, int stripes);
void neon(NyPart& q, const Face& f, float cx, float y, float size, const char* t, float d, const Vec3& col, float weight = .10f);
void neonBox(NyPart& q, const Face& f, float x0, float x1, float y0, float y1, float d, const Vec3& col, float r = .018f);
// A blade across the pavement, read from both sides, one letter over the other.
void blade(VenueHouse& w, const Face& f, float x, float y0, float y1, float out, const char* t, const Vec3& body, const Vec3& ink);
void bulbs(Mesh& glow, const Vec3& a, const Vec3& b, int n, float r, const Vec3& col);
void stringLights(VenueHouse& w, const Vec3& a, const Vec3& b, float sag, int n, const Vec3& col);

// --------------------------------------------------------------- furniture ---
// A table with n chairs on each long side (at d = +-), people sitting on them.
struct TableLook {
    float hx = .6f, hz = .4f;
    int perSide = 2;
    Vec3 top = kOak, chair = kOak;
    Seat seat = Seat::Slat;
    bool laid = false;
    const char* who = "eating";
};
void dinnerTable(VenueHouse& w, const Face& f, const TableLook& l);
// Counter with stools before it and bottles behind. d = 0 is the drinkers' side.
struct BarLook {
    float high = 1.08f, deep = .6f;
    Vec3 body = kWalnut, top = kBlack, seat = kLeather;
    int stools = 5, taps = 3;
    float shelves = 1.0f;
    bool back = true;
};
void barCounter(VenueHouse& w, const Face& f, float x0, float x1, const BarLook& l, const char* keeper);
void stoolAt(VenueHouse& w, const Face& f, float x, float d, const Vec3& seat);
void bankette(VenueHouse& w, const Face& f, float x0, float x1, const Vec3& cloth, float high = 1.05f);   // an upholstered bench on a wall
void crates(VenueHouse& w, const Face& f, float x, float d, int wide, int high, const Vec3& col, uint32_t seed);     // slatted boxes, piled
void barrel(NyPart& q, const Vec3& foot, float r, float high, const Vec3& wood, const Vec3& hoop);
void bottleAt(Mesh& m, const Vec3& foot, float high, const Vec3& glass);
void glassAt(Mesh& m, const Vec3& foot, float high, const Vec3& drink);
void plateAt(Mesh& m, const Vec3& foot, float r, const Vec3& food);
void mugAt(Mesh& m, const Vec3& foot, const Vec3& col);
void shrub(VenueHouse& w, const Vec3& foot, float high, float r, const Vec3& pot, const Vec3& leaf);
void pipeRun(VenueHouse& w, const std::vector<Vec3>& way, float r, const Vec3& col);        // round pipe, balls at its corners
void gauge(NyPart& q, const Face& f, float x, float y, float d, float r);
void mirrorOn(VenueHouse& w, const Face& f, float x0, float x1, float y0, float y1, const Vec3& frame);
void speaker(VenueHouse& w, const Face& f, float x, float y, float wide, float high, float deep, int cones);
void priceCard(Mesh& m, const Face& f, float x, float y, float d, float wide, const Vec3& card);
void parkedCar(VenueHouse& w, const Vec3& foot, const Vec3& ahead, int kind, const Vec3& paint, bool solid);         // kind: nystreet::Car
void carInto(NyPart& q, int kind, const Vec3& paint);                                        // at the origin, facing +z
void tyre(NyPart& q, const Vec3& c, const Vec3& axis, float r, float wide);

// -------------------------------------------------------------------- fish ---
// On a wall face, front glass at d = deep: a lit back, gravel, weed and stones.
struct Tank { float x0, x1, y0, y1, deep; };
void aquarium(VenueHouse& w, const Face& f, const Tank& t, uint32_t seed, const Vec3& water, bool stand);

// ------------------------------------------------------------------ moving ---
Plan ownPlan();                                      // u = x, v = z, at the origin
Mat4 axesAt(const Vec3& x, const Vec3& y, const Vec3& z, const Vec3& o);
inline float whole(float x) { return std::floor(x); }
inline float frac(float x) { return x - std::floor(x); }
inline float ease(float x) { x = clampf(x, 0.0f, 1.0f); return x * x * (3 - 2 * x); }
inline float span(float t, float a, float b) { return clampf((t - a) / (b - a), 0.0f, 1.0f); }
float spread(uint32_t i);                            // 0..1, the same for the same i

struct VenueNow {                                    // one venue in one frame
    std::vector<NyModel>& models;
    const Plan& p;
    float t;                                         // seconds, within the hour
    float hour;
    Vec3  eye;                                       // in the plan: u, y, v
    void put(int model, const Mat4& m) { models[(size_t)model].at.push_back(m); }
    // At a point of the plan, turned about the upright by yaw (0: as it was made), scaled.
    void at(int model, float u, float y, float v, float yaw = 0, float size = 1);
    // Turned about one of its own axes first (0 x, 1 y, 2 z), then about the upright.
    void spun(int model, float u, float y, float v, int axis, float angle, float yaw = 0, float size = 1);
    void frame(int model, const Vec3& x, const Vec3& y, const Vec3& z, const Vec3& o);      // axes and origin in the plan
};
struct VenueMoves {
    std::vector<NyModel>& models;
    NyVenue venue = NyVenue::Count;
    struct Job { NyVenue venue; std::function<void(VenueNow&)> run; };
    std::vector<Job> jobs;
    explicit VenueMoves(std::vector<NyModel>& m) : models(m) {}
    int add(NyPart&& q, float range = 45, bool lit = false);
    void each(std::function<void(VenueNow&)> f) { jobs.push_back({ venue, std::move(f) }); }
    int fanStem = 0, fanBlades = 0;                  // a ceiling fan, for whoever has one
    int fishes[5] = {};                              // five colours of one fish, nose at +z
};
void fanAt(const VenueMoves& m, VenueNow& n, float u, float ceiling, float v, float speed);
// Fish going to and fro in a tank on a face of the plan (as Works::stand has it).
struct TankAt { float u, y, v, turn; Tank t; };
void swim(const VenueMoves& m, VenueNow& n, const TankAt& at, int count, float size, uint32_t seed);
void escalate(VenueNow& n, int model, const Escalator& e, float u, float y, float v, float turn, bool up);
Vec3 lookDir(float turn);                            // the way Works::stand looks, in the plan (u, 0, v)

} } // namespace pm::nyven
