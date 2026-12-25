// QueensParkKit.h - shared by QueensPark*, QueensGraves* and QueensGantry* only: the
// ground a park is laid on, what stands along any path, and the few numbers that the
// still half and the moving half must agree on.
#pragma once
#include "NyFinishUse.h"
#include "NyParkPlan.h"
#include "QueensKit.h"

namespace pm { namespace queenspart { namespace qpark {
using S = NySkin;
using Mesh = SimpleMeshData;

// The lawns of the plan are laid with a tint of one, over the texture; what joins them must match.
const Vec3 kTurf(1, 1, 1), kLeaf(.50f, .70f, .36f), kReed(.62f, .66f, .34f), kPath(.46f, .43f, .37f), kFlag(.50f, .48f, .43f),
    kOak(.42f, .29f, .17f), kSand(.66f, .57f, .42f),
           kGilt(.58f, .44f, .15f), kStainless(.50f, .53f, .56f), kRed(.60f, .07f, .05f), kBlue(.07f, .20f, .42f), kYellow(.64f, .46f, .07f),
               kParkGreen(.05f, .14f, .09f);

// ---- where the great things are ---------------------------------------------
constexpr float kGlobeX = 3085.0f, kGlobeZ = 1140.0f, kGlobeR = 18.0f, kGlobeY = 22.6f, kBasinR = 25.0f, kBasinY = .42f;   // the basin's water
constexpr float kAxisZ0 = 1174.0f, kAxisZ1 = 1313.0f, kAxisHalf = 13.0f;        // the avenue from the gate to the globe
constexpr int   kPools = 4;
constexpr float poolZ(int i) { return 1198.0f + 27.0f * (float)i; }
constexpr float kPoolX = 3.6f, kPoolZ = 9.5f, kPoolY = .30f;                    // half a pool, and its water
constexpr float kLakeX = 3375.0f, kLakeZ = 1080.0f, kLakeY = .15f;
constexpr float kIsleX = 3412.0f, kIsleZ = 1081.0f, kIsleRx = 11.0f, kIsleRz = 10.0f;      // the one with bridges
constexpr float kHeronX = 3335.0f, kHeronZ = 1078.0f, kHeronR = 6.5f;                      // the one without
constexpr float kBoatX = 3345.0f, kBoatZ = 1123.0f;                             // the boathouse
constexpr float kRideX = 3262.0f, kRideZ = 1165.0f, kRideR = 6.6f, kRideY = .32f;          // the carousel
constexpr float kSwingX = 3388.0f, kSwingZ = 1297.0f, kSwingY = 2.5f;
constexpr float kKiteX = 3190.0f, kKiteZ = 1122.0f;                             // the meadow for kites
constexpr float kField0X = 3068.0f, kField1X = 3184.0f, kFieldZ = 1045.0f, kFieldHx = 42.0f, kFieldHz = 26.0f;
// A half pipe that lies along x: its height by the distance from the middle.
constexpr float kPipeX = 3462.0f, kPipeZ = 1291.0f, kPipeFlat = 5.5f, kPipeR = 2.4f, kPipeTop = 1.62f;
inline float pipeY(float x) { const float d = std::fabs(x) - kPipeFlat;
    return d <= 0 ? 0.0f : kPipeR - std::sqrt(std::max(0.0f, sq(kPipeR) - sq(d))); }
constexpr float kPierZ[4] = { 1366.0f, 1462.0f, 1612.0f, 1862.0f };             // the four piers of the riverside
constexpr float kTugZ = 1196.0f;

// The lake's edge from its middle, by heading.
inline float shoreR(float a) {
    return (1 + .05f * std::sin(3 * a + 1) + .035f * std::sin(5 * a + 2.2f)) / std::sqrt(sq(std::sin(a) / 78.0f) + sq(std::cos(a) / 38.0f));
}
inline float toShore(const Vec3& p) {                                           // metres of dry land, less than nothing on the water
    const Vec3 o(p.x - kLakeX, 0, p.z - kLakeZ);
    return lengthXZ(o) - shoreR(std::atan2(o.x, o.z));
}
inline Vec3 onRing(const Vec3& c, float r, float i, float n, float y = 0) { return c + heading(TWO_PI * i / n) * r + kUp * y; }

// The path round the water: a stride back from the bank, and behind the boathouse.
inline float pathR(float a) {
    const float at = std::atan2(kBoatX - kLakeX, kBoatZ - kLakeZ), d = std::fabs(std::remainder(a - at, TWO_PI));
    return shoreR(a) + 4.6f + 13.5f * smootherstep01((.52f - d) / .26f);
}
constexpr float kDogX = 1938.0f, kDogZ = 1290.0f;                               // the dogs' own lawn by the river

// ---- ground -------------------------------------------------------------------
struct Grounds {
    NyDetail& d;
    NyPatches big{ 80.0f, 0.0f }, mid{ 60.0f, 150.0f }, small{ 32.0f, 64.0f }, posts{ 60.0f, 130.0f }, stones{ 14.0f, 32.0f };
    struct Walk { std::vector<Vec3> line; float half; };
    std::vector<Walk>   walks;
    std::vector<NyRect> keep;                                                   // spoken for
    size_t m_first, m_most;                                                     // the trees here are d.trees from m_first on, no more than m_most
    explicit Grounds(NyDetail& out, size_t cap = 420) : d(out), m_first(out.trees.size()), m_most(cap) {}
    ~Grounds() { big.into(d); mid.into(d); small.into(d); posts.into(d); stones.into(d); }

    Mesh& far_(const Vec3& p, S s) { return big.at(p).of(s); }
    Mesh& of(const Vec3& p, S s) { return mid.at(p).of(s); }
    Mesh& fine(const Vec3& p, S s) { return small.at(p).of(s); }
    void  hold(float x, float z, float hx, float hz) { keep.push_back({ x - hx, z - hz, x + hx, z + hz }); }
    bool  taken(const Vec3& p, float m) const {
        for (const NyRect& k : keep) if (p.x > k.x0 - m && p.x < k.x1 + m && p.z > k.z0 - m && p.z < k.z1 + m) return true; return false; }
    // To the edge of the nearest path; less than nothing on it.
    float toWalk(const Vec3& p) const;
    float toTree(const Vec3& p) const;
    // A path through these points, rounded. Drawn at once; every path has one height
    // and one colour, so where two cross nothing shows.
    void  walk(const std::vector<Vec3>& through, float half, const Vec3& col = kPath, bool loop = false);
    // Lamps, benches and bins along all of them, turn about.
    void  furnish(float every, const Vec3& iron);
    bool  tree(const Vec3& p, float high, float radius, float gap = 5.2f);
    // Trees over a rectangle: dense in groves, none in the clearings between.
    void  grove(const NyRect& r, float every, float thick, int most, uint32_t salt);
    void  slab(float x0, float z0, float x1, float z1, float y, const Vec3& col, bool flags = true);
    void  disc(const Vec3& c, float r0, float r1, float y, const Vec3& col, S skin, NyFinish finish, int n = 48);
};

// ---- things -------------------------------------------------------------------
// Lettering on any plane: along `r`, up the page along `u`, read from the side of n.
void letters(Mesh& m, const Vec3& at, const Vec3& r, const Vec3& u, const Vec3& n, float high, const char* s, const Vec3& col, float weight = .075f,
    float deep = 0.0f);
// Somebody, about 1.72 m; feet on y = 0 looking along +z (a sitter's seat is at y = 0).
enum class Pose { Stand, Sit, Reach, Hold, Lie };
NyPart figure(Pose pose, const Vec3& top, const Vec3& legs, const Vec3& skin, const Vec3& hair);
NyPart anybody(Pose pose, uint32_t seed);                                       // ... dressed by the seed
void   sitter(Grounds& g, const Vec3& seat, float yaw, uint32_t seed);
void   cart(Grounds& g, const Vec3& at, float yaw, const char* name, const Vec3& col);
void   parasol(Mesh& m, const Vec3& at, float r, float high, const Vec3& a, const Vec3& b);
void   table(Grounds& g, const Vec3& at, bool alongX, uint32_t seed);           // a picnic table; some have people at them
void   blanket(Grounds& g, const Vec3& at, uint32_t seed);                      // a checked cloth, a basket, two people
void   tuft(Mesh& m, const Vec3& at, float high, float spread, const Vec3& col, uint32_t seed, int blades = 5);
void   chain(Mesh& m, const Vec3& a, const Vec3& b, float high, const Vec3& col, float cell = .5f);      // link fencing, no solid
void   fenceSolid(NyDetail& d, const Vec3& a, const Vec3& b, float high, float half = .07f);
// A round kerb as boxes square to the world.
void   ringSolid(NyDetail& d, const Vec3& c, float r, float half, float high, int n);
void   poster(Grounds& g, const Vec3& at, const Vec3& out, const char* a, const char* b);                // a board on two legs
// A round thing seen from both sides: a net, a dome's bars.
inline void hoop(Mesh& m, const Vec3& c, const Vec3& x, const Vec3& y, float half, const Vec3& col, int n) {
    for (int i = 0; i < n; ++i) {
        const float a = TWO_PI * (float)i / (float)n, b = TWO_PI * (float)(i + 1) / (float)n;
        beam(m, c + x * std::cos(a) + y * std::sin(a), c + x * std::cos(b) + y * std::sin(b), half, col);
    }
}

// ---- pieces of the fairground ---------------------------------------------------
void globe(Grounds& g);
void avenueOfPools(Grounds& g);
void pavilion(Grounds& g);
void museum(Grounds& g, const Here& h);
void lake(Grounds& g);
void carouselHouse(Grounds& g);
void aviary(Grounds& g);
void sportsFields(Grounds& g);
void skateBowl(Grounds& g);
void playground(Grounds& g);
void rocket(Grounds& g);
// ---- ... and of the riverside ---------------------------------------------------
void scriptSign(Grounds& g);
void tugPlay(Grounds& g);
void beach(Grounds& g);
void kayaks(Grounds& g);
void dogRun(Grounds& g);
void allotments(Grounds& g);
void lawns(Grounds& g);
void lounger(Grounds& g, const Vec3& at, uint32_t seed);                       // a wave of slats that looks west
}}} // namespace pm::queenspart::qpark
