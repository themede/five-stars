// =============================================================================
//  NySeasonsKit.h - shared by the NySeasons*.cpp files that make things, and by nothing else.
//
//  Decorations are made of a few stuffs: bulbs on a wire, a rope of fir, ribbon, a flag, a
//  lump of snow, a pumpkin. Each is one function here; the builders put them together in
//  the frame of a place (x along the wall or the street, y up, z the way it faces) with
//  the street's own Kit.
// =============================================================================
#pragma once
#include "NySeasons.h"
#include "NyStreetKit.h"

namespace pm {
namespace nyseason {
using nystreet::Frame;
// The street's kit with a second hand: what is fifty metres off is made of a quarter of the
// triangles. Whatever is finer than a finger is left out, pipes have three sides, print is gone.
class Kit : public nystreet::Kit {
public:
    Kit(NyPart& part, NyDetail& out, const Frame& frame, bool rough_) : nystreet::Kit(part, out, frame), rough(rough_) {}
    Kit in(float x, float y, float z, float yaw = 0.0f) const {
        Kit k = *this;
        static_cast<nystreet::Kit&>(k) = nystreet::Kit::in(x, y, z, yaw);
        return k;
    }
    void box(SimpleMeshData& m, float x, float y, float z, float hx, float hy, float hz, const Vec3& col, int faces = nystreet::Standing) {
        if (!rough || hx + hy + hz > .07f) nystreet::Kit::box(m, x, y, z, hx, hy, hz, col, faces);
    }
    void sheet(SimpleMeshData& m, const Vec3& o, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col, bool both = false) {
        if (!rough || lengthSq(c - a) > .03f || lengthSq(d - b) > .03f) nystreet::Kit::sheet(m, o, a, b, c, d, col, both);
    }
    void pipe(SimpleMeshData& m, const Vec3& a, const Vec3& b, float r, const Vec3& col, int sides = 4) {
        if (!rough) nystreet::Kit::pipe(m, a, b, r, col, sides);
        else if (r > .018f || lengthSq(b - a) > .30f) nystreet::Kit::pipe(m, a, b, r, col, r > .09f ? std::min(sides, 5) : 3);
    }
    void lathe(SimpleMeshData& m, float x, float y, float z, const std::vector<nymesh::Ring>& r, const Vec3& col, int sides) {
        nystreet::Kit::lathe(m, x, y, z, r, col, rough ? std::min(sides, 6) : sides);
    }
    void ball(SimpleMeshData& m, float x, float y, float z, float hx, float hy, float hz, const Vec3& col, int rings = 3, int sides = 6) {
        if (!rough) nystreet::Kit::ball(m, x, y, z, hx, hy, hz, col, rings, sides);
        else if (hx + hy + hz > .11f) nystreet::Kit::ball(m, x, y, z, hx, hy, hz, col, hx > .3f ? 4 : 2, hx > .3f ? 7 : 5);
    }
    float text(SimpleMeshData& m, const char* s, const Vec3& c, const Vec3& r, const Vec3& u, float high, const Vec3& col, float weight = .17f,
               bool measure = false) {
        return rough && !measure && high < .22f ? 0.0f : nystreet::Kit::text(m, s, c, r, u, high, col, weight, measure);
    }
    bool rough = false;
};
using nystreet::rnd;
using nystreet::pick;
using nystreet::dice;
using S = NySkin;

// Paint. Tints over plaster unless a name says otherwise.
const Vec3 kFir(.035f, .115f, .045f), kFirTip(.07f, .19f, .07f), kRibbon(.52f, .03f, .03f), kGold(.68f, .45f, .09f), kSilver(.58f, .60f, .63f),
    kSnow(.80f, .82f, .85f), kIceBlue(.55f, .68f, .76f), kBark(.14f, .095f, .06f), kWood(.40f, .27f, .15f), kDark(.05f, .045f, .045f),
    kWhite(.70f, .69f, .66f), kCream(.62f, .55f, .40f), kIron(.05f, .06f, .06f), kSteel(.36f, .38f, .40f), kStraw(.62f, .47f, .18f),
    kPumpkin(.66f, .22f, .025f), kStem(.16f, .18f, .06f), kCard(.45f, .32f, .19f), kLantern(.60f, .035f, .025f), kSlush(.30f, .29f, .27f),
    kPink(.72f, .42f, .50f), kPaleBloom(.76f, .66f, .68f);
// Light, for NyPart::glow.
const Vec3 kWarm(1.0f, .62f, .24f), kCool(.72f, .85f, 1.0f), kRedLight(1.0f, .10f, .06f), kGreenLight(.12f, .95f, .22f), kBlueLight(.12f, .32f, 1.0f),
    kGoldLight(1.0f, .52f, .10f), kFlame(1.0f, .48f, .12f);
const Vec3 kSix[6] = { { .60f, .05f, .05f }, { .70f, .25f, .03f }, { .72f, .56f, .06f },
                       { .07f, .38f, .12f }, { .05f, .16f, .48f }, { .32f, .07f, .38f } }; // the week of colours
const Vec3 kThree[3] = { { .54f, .055f, .06f }, { .70f, .69f, .66f }, { .05f, .12f, .36f } }; // Founding Day
const Vec3 kLeafy[6] = { { .58f, .30f, .04f }, { .55f, .15f, .03f }, { .42f, .06f, .03f },
                         { .60f, .44f, .08f }, { .32f, .17f, .06f }, { .46f, .24f, .05f } };
const Vec3 kTeam[2] = { { .04f, .10f, .27f }, { .72f, .47f, .06f } }; // the Lanterns: night blue and lamp gold
Vec3 partyBulb(int i);                                                    // red, gold, green, blue, by turns

inline Vec3 mid(const Vec3& a, const Vec3& b) { return (a + b) * .5f; }
inline Vec3 circle(float a, float r) { return Vec3(r * std::sin(a), 0, r * std::cos(a)); }

// A lamp a hand can hold: six faces of light. Costs 6 triangles.
void bulb(Kit& k, const Vec3& c, float r, const Vec3& light);
// n+1 points of a line that hangs from a to b, `sag` below the straight.
std::vector<Vec3> hanging(const Vec3& a, const Vec3& b, float sag, int n);
// A wire along them, and bulbs `every` metres below it. `colour` 0 warm, 1 cool, 2 party.
void wire(Kit& k, const std::vector<Vec3>& line, float r, const Vec3& col, int sides = 3);
void bulbs(Kit& k, const std::vector<Vec3>& line, float every, float r, int colour, float below = .05f);
// A rope of fir twigs, `r` thick, along the line; berries, and lights when `lit` >= 0 (a colour as above).
void garland(Kit& k, const std::vector<Vec3>& line, float r, uint32_t& rng, int lit = 0, float berries = .5f);
// A tied ribbon facing +z of the frame: two loops, a knot, two tails.
void bow(Kit& k, const Vec3& c, float s, const Vec3& col);
// A closed or open tube of light through points.
void neon(Kit& k, const std::vector<Vec3>& line, float r, const Vec3& light, bool closed = false);
// Flat stars, seen from both sides; `points` of them, inner radius a share of the outer.
void star(Kit& k, SimpleMeshData& m, const Vec3& c, float r, float inner, int points, float thick, const Vec3& col, float turn = 0.0f);
// A fir: tiers of drooping boughs round a stem. lights: bulbs in all; `snow` 0..1 lies on the boughs.
struct Fir {
    float high = 2.0f, wide = .8f;
    int tiers = 6, sides = 9, lights = 0, colour = 0;
    float balls = 0.0f, snow = 0.0f, stem = .18f;
    Vec3 green = kFir;
};
void fir(Kit& k, const Vec3& foot, const Fir& f, uint32_t& rng);
// Snow lying along x from x0 to x1 between z0 and z1, highest at `peak` (0..1 across), lumpy.
struct Lie {
    float x0, x1, z0, z1, y = 0.0f, high = .3f, peak = .5f;
    float step = .55f, rough = .35f;
    int across = 4;
    Vec3 col = kSnow;
    float ends = 1.0f;
};
void lie(Kit& k, SimpleMeshData& m, const Lie& l, uint32_t& rng);
// A round heap, uneven.
void heap(Kit& k, SimpleMeshData& m, const Vec3& c, float rx, float rz, float high, const Vec3& col, uint32_t& rng, int sides = 9, int rings = 3,
          float rough = .25f);
// A ribbed pumpkin on y. face 0 none, 1..5 cut and lit from inside, looking along +z.
void pumpkin(Kit& k, const Vec3& c, float r, int face, uint32_t& rng, float turn = 0.0f);
// A leaf-sized tile lying, leaning or in the air, both sides seen when `both`.
void fleck(Kit& k, SimpleMeshData& m, const Vec3& c, const Vec3& n, float s, float spin, const Vec3& col, bool both = false);
// Tufts through the crown of a tree standing at the origin of k, `high` tall and `r` wide:
// n flecks in clusters. Colours by turns from `cols`.
void tufts(Kit& k, SimpleMeshData& m, float high, float r, int clusters, int each, float s, const Vec3* cols, int ncol, uint32_t& rng,
           float inner = .45f);
// A cloth between four points, both sides seen, with n folds along a-b.
void cloth(Kit& k, SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col, int folds = 1, float deep = 0.0f,
           const Vec3* second = nullptr);
// Pennants along a line: triangles (or squares) `s` wide, `drop` long, colours by turns.
void flags(Kit& k, const std::vector<Vec3>& line, float s, float drop, const Vec3* cols, int ncol, bool square = false, float gap = .25f);
// Half a rosette against a wall, the fan of a holiday: rings of cloth in `cols`, outside in.
void fan(Kit& k, const Vec3& c, float r, const Vec3* cols, int ncol, int pleats = 9);
// A paper lantern hanging from c: ribs, a gilt ring at each end, a tassel; it glows.
void lantern(Kit& k, const Vec3& c, float r, float high, const Vec3& col, const Vec3& light, bool tassel = true);
// Words no wider than `wide`, centred at c, on a board that faces +z (or -z).
void words(Kit& k, SimpleMeshData& m, const char* s, const Vec3& c, float high, const Vec3& col, float wide = 1e9f, bool back = false,
           float weight = .17f);
// A folding table along x, its top at y; a cloth to the ground on it when `col` is given.
void table(Kit& k, float x, float z, float hx, float hz, float y, const Vec3* col);
// A person who is a doll or a figure: s tall. For shop windows, yards and scarecrows.
struct Doll {
    float high = .3f;
    Vec3 coat = kRibbon, legs = kDark, skin = Vec3(.50f, .34f, .24f), hat = kRibbon;
    float arm[2] = { .3f, .3f };
    int hatKind = 1;
    float skirt = 0.0f;
};
void doll(Kit& k, const Vec3& foot, const Doll& d, float yaw = 0.0f);
// A four-legged thing that stands: a deer, a horse on rockers, a sheep. Facing +z of its yaw.
struct Beast { float high = 1.0f; Vec3 coat = kWood; bool antlers = true; float neck = 1.0f; bool lit = false; };
void beast(Kit& k, const Vec3& foot, const Beast& b, float yaw = 0.0f);
void giftBox(Kit& k, const Vec3& foot, float hx, float hy, float hz, const Vec3& paper, const Vec3& ribbon, float yaw = 0.0f);

// The day the thing on the bench is built for. Set by seasonBuild, one a thread.
int buildDay();
using Make = void (*)(Kit& k, const SeasonPlace& p, uint32_t& rng);
// One table a file: which items it makes.
struct Maker { SeasonItem item; const char* name; SeasonLayer layer; bool stands, onRoad; SeasonRoom (*room)(const Vec3&); Make make; };
struct Makers { const Maker* first; size_t count; };
Makers winterMakers();
Makers windowMakers();
Makers squareMakers();
Makers snowMakers();
Makers springMakers();
Makers summerMakers();
Makers autumnMakers();
Makers frightMakers(); Makers feastMakers(); Makers voteMakers();
template <size_t N> Makers makersOf(const Maker (&t)[N]) { return { t, N }; }
// The usual rooms.
#define PM_ROOM(X0, X1, Y0, Y1, Z0, Z1) [](const Vec3& s) -> SeasonRoom { (void)s; return SeasonRoom{ X0, X1, Y0, Y1, Z0, Z1 }; }

} // namespace nyseason
} // namespace pm
