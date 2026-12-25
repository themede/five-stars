// =============================================================================
//  KingsInKit.h - what the insides and yards of the second borough share.
//
//  A House is a Works (NyCivicKit.h) that also keeps a book: who would be there and
//  doing what (it becomes KingsInSpots.h), and what in it moves by itself (read by
//  KingsInMove.cpp). So a fan is hung where its blades turn, and a barman stands
//  behind the counter that was built, not where one stood in an earlier draft.
//
//  Then the shop front, and all that stands in the open: fences with gates, beds,
//  washing, garden chairs. Those are placed by u and v like everything else.
// =============================================================================
#pragma once
#include "KingsInParts.h"
#include "KingsInSpots.h"
#include "NyCivicThings.h"

namespace pm { namespace kingsin {
using namespace nyciv;
using namespace nymesh;
using Act = KingsInAct;
using nyciv::Ground;
using nyshop::Dice;
using nyshop::Stock;

const Vec3 kPine(.50f, .35f, .19f), kOldWood(.24f, .20f, .16f), kPlaster(.60f, .57f, .50f), kTeal(.05f, .22f, .22f), kMustard(.56f, .36f, .06f);
const Vec3 kYellow(.66f, .46f, .06f), kOxblood(.26f, .05f, .045f);
const Vec3 kCloths[6] = { { .52f, .045f, .03f }, { .07f, .10f, .24f }, { .06f, .20f, .13f }, { .26f, .05f, .045f }, { .56f, .36f, .06f },
    { .10f, .28f, .30f } };
const Vec3 kSkyBlue(.24f, .42f, .56f), kHedge(.42f, .60f, .34f), kLeaf(.50f, .78f, .38f), kSoil(.13f, .085f, .055f), kRust(.30f, .12f, .05f),
    kFoam(.74f, .74f, .72f);

struct Person {
    Place where;
    Vec3 at;
    float yaw;
    Act act;
    const char* what;
};
// What KingsInMove.cpp keeps going. a, b, c: sizes, each kind has its own use for them.
enum class Mv : int {
    Fan,
    Pole,
    Record,
    Roaster,
    Cloth,
    Swing,
    Flock,
    Water,
    Sparks,
    Wheel,
    Neon,
    Steam,
    Drip,
    Ball,
    Hen,
    Fish,
    Metronome,
    Sprinkler,
    Lantern,
    Trolley,
    Pendulum,
    Count
};
struct Moving {
    Mv kind;
    Place where;
    Face f;
    float a, b, c;
};
struct Book {
    std::vector<Person> people;
    std::vector<Moving> moving;
};
Book& book();

inline Face facingTo(const Vec3& o, const Vec3& n) { return { o, cross(n, kUp), n, 0 }; }

class House : public Works {
public:
    const Place place;
    Dice g;
    nya::Patches small{ 11.0f, 26.0f };    // leaves, crops, crumbs: nobody misses them farther off
    House(NyDetail& out, const Plan& plan, Place where, float thing = 38.0f, float form = 55.0f)
        : Works(out, plan, 9001u + 131u * (uint32_t)where, thing, form), place(where), g(77u + 977u * (uint32_t)where) {}
    ~House() { small.into(s.out); }
    House(const House&) = delete;
    House& operator=(const House&) = delete;
    // Somebody at x, d of a face. facing true: looks the way the face looks (sits in it), else at it.
    void person(const Face& f, float x, float d, Act act, const char* what, bool facing = false);
    void moves(Mv kind, const Face& f, float a = 0, float b = 0, float c = 0) { book().moving.push_back({ kind, place, f, a, b, c }); }
    // A pane one sees through both ways, with bars; a body and a bullet stop at it.
    void glass(int space, int wall, float a, float b, float y0, float y1, int cols, int rows, const Vec3& frame);
    // A doorway with a glazed leaf standing open inside it, hinged at b when `atB`.
    void entrance(int space, int wall, float a, float b, const Vec3& frame, bool atB = false, float high = 2.35f);
    // The inside of a wall, x counted from where plan coordinate c meets it.
    Face wallAt(int space, int wall, float c, float up = 0) const { return shifted(wallOf(space, wall), x(space, wall, c), 0, up); }
    Face free(float u, float v, float turn, float y = 0) const { return stand(u, y, v, turn); }
    // Flat on the ground: grass, flags, boards. Laid a finger's breadth over each other by `lift`.
    void ground(K skin, float u0, float u1, float v0, float v1, const Vec3& col, float y = .02f) {
        flat(h, h.form(.5f * (u0 + u1), .5f * (v0 + v1)).of(skin), u0, u1, v0, v1, y, true, col);
    }
};

// ------------------------------------------------------------- shop fronts ---
struct Front {
    const char* name;
    Vec3 frame, board, ink;
    float door0, door1;    // where one goes in, along u
    float sill = .55f, head = 2.65f;
    int awning = 0;    // 1 plain, 2 striped
    Vec3 clothA = kRed, clothB = kPaper;
    bool lit = false;    // letters that shine
    const char* pane = nullptr;    // painted on the glass
    int cols = 3;
    K skin = K::Wood;
};
// The ground floor of a volume whose wall 0 is the front of `space`: glass, a door, a name.
void shopFront(House& w, int volume, int space, const Front& f);
// The floors over it: n windows in a row on each, a cornice at the top.
enum class Head { Flat, Brow, Arch };
void upstairs(House& w, int volume, float y0, float storey, int floors, int n, float wide, Head head, const Vec3& stone, const Vec3& frame);
void awning(House& w, const Face& f, float x0, float x1, float y, float out, const Vec3& a, const Vec3& b, int stripes);
// A sign hung square to the wall, read from both sides.
void blade(House& w, const Face& f, float x, float y, float wide, float high, const char* t, const Vec3& board, const Vec3& ink, bool lit = false);
void neon(House& w, const Face& f, float cx, float y, float size, const char* t, float d, const Vec3& light);
void aBoard(House& w, const Face& f, const char* top, const char* line, const Vec3& col);

// ------------------------------------------------------------------ inside ---
void tableFor(House& w, float u, float y, float v, float r, const Vec3& top, int chairs, float turn, Seat seat, const Vec3& col, bool cloth = false);
void squareTable(House& w, const Face& f, float wide, float deep, const Vec3& top, int laid);    // solid; laid: plates on it
void booth(House& w, const Face& f, float x0, float x1, const Vec3& seat, const Vec3& top);    // against a wall: bench, table, bench
void barFront(House& w, const Face& f, float x0, float x1, const Vec3& wood, const Vec3& top, int stools, const Vec3& leather);
void backBar(House& w, const Face& f, float x0, float x1, const Vec3& wood);    // mirror, shelves, bottles
void shelving(House& w, const Face& f, float x0, float x1, float high, float deep, int rows, Stock lower, Stock upper, const Vec3& col,
    K skin = K::Wood, bool header = false);
void gondola(House& w, float u0, float u1, float y, float v, float high, int rows, Stock a, Stock b, const Vec3& col);    // two back to back along u
void showcase(House& w, const Face& f, float x0, float x1, float high, float deep, const Vec3& body, Stock goods);
void mirrorOn(House& w, const Face& f, float x0, float x1, float y0, float y1, const Vec3& frame);
void ceilingFan(House& w, float u, float y, float v, float r);
void radiator(House& w, const Face& f, float x0, float x1);
void crates(House& w, const Face& f, int n, const Vec3& col, uint32_t seed);
void barrel(House& w, const Face& f, float r, float high, const Vec3& wood);
void plantIn(House& w, const Face& f, float size, const Vec3& pot);
void lampOn(House& w, const Face& f, float power, const Vec3& shade);    // a standard lamp
void upright(House& w, const Face& f, float x0, float x1, float y0, float y1, const Vec3& col, K skin);    // a flat board on a wall with an edge
void hangCoats(House& w, const Face& f, float x0, float x1, int n);
void stoolRow(House& w, const Face& f, float x0, float x1, int n, float d, const Vec3& col);
void kitchenRange(House& w, const Face& f, float x0, const Vec3& enamel);
void sinkUnit(House& w, const Face& f, float x0, float x1, const Vec3& body);
void fridge(House& w, const Face& f, float x, const Vec3& enamel);
void hoodOver(House& w, const Face& f, float x0, float x1, float ceiling);    // over a range, its duct to the ceiling
void panRack(House& w, const Face& f, float x0, float x1);
void counterTop(
    House& w, const Face& f, float x0, float x1, float high, float deep, K skin, const Vec3& body, const Vec3& top);    // panels, till, tip jar
void menu(House& w, const Face& f, float cx, float y, float wide, float high, const char* title, const Vec3& board_, const Vec3& chalk);
void pictures(House& w, const Face& f, float x0, float x1, float y, int n, uint32_t seed);    // small framed photographs
void mantel(House& w, const Face& f, float cx, const Vec3& stone, bool fire);

// ---------------------------------------------------------------- outdoors ---
enum class Fence { Boards, Link, Iron, Brick, Pickets, Hedge };
// Along u or along v, between two points; a gate from g0 to g1 (metres from the start) when g1 > g0.
void fence(House& w, float u0, float v0, float u1, float v1, float high, Fence kind, const Vec3& col, float g0 = 0, float g1 = 0);
enum class Crop { Tomatoes, Cabbage, Corn, Beans, Lettuce, Pumpkins, Flowers, Sunflowers, Herbs, Carrots };
// A bed between timbers `high` high (0: flat in the ground), its rows along the longer side.
void bedOf(House& w, float u0, float u1, float v0, float v1, float high, Crop crop, const Vec3& timber = kOldWood);
void leafAt(Mesh& m, const Vec3& c, const Vec3& n, float r, float turn, const Vec3& col);    // one leaf, seen from the side n looks to
void shrub(House& w, float u, float v, float r, float high, const Vec3& col, bool solid = false);
void vines(House& w, const Face& f, float x0, float x1, float y0, float y1, const Vec3& leaf, const Vec3& bloom, int n);
void tree(House& w, float u, float v, float high, float radius);
void washing(House& w, const Vec3& a, const Vec3& b, int n);    // both ends given in the plan: u, y, v
void washPole(House& w, float u, float v, float high);
void stringLights(House& w, const Vec3& a, const Vec3& b, float sag, int n, const Vec3& light = kWarm);
void bulkhead(House& w, const Face& f, float x, float y, float power, const Vec3& light = kWarm);    // a lamp in a cage on a wall
void picnic(House& w, float u, float v, float turn, const Vec3& wood);
void gardenChair(House& w, const Face& f, const Vec3& col);
void lounger(House& w, const Face& f, const Vec3& cloth);
void parasol(House& w, float u, float y, float v, float r, const Vec3& a, const Vec3& b);
void grill(House& w, const Face& f, bool lit);
void shed(House& w, const Face& f, float wide, float deep, const Vec3& wall, const Vec3& roof_);    // its door in the front at d = 0
void compost(House& w, const Face& f);
void barrow(House& w, const Face& f, const Vec3& col);
void tools(House& w, const Face& f, float x0, int n);    // rakes and spades leaning on a wall
void steppingStones(House& w, float u0, float v0, float u1, float v1);
void dustbins(House& w, const Face& f, int n);
void hoopPost(House& w, const Face& f, bool post);    // a basketball ring, 3.05 up; the face is the board
void courtLines(House& w, float u0, float u1, float v0, float v1, const Vec3& col, bool half);
void line(House& w, float u0, float v0, float u1, float v1, float wide, const Vec3& col, float y = .035f);
// A stoop: n steps up to a landing `high` over the pavement, before a door whose middle is at x.
void stoop(House& w, const Face& f, float x, float wide, float high, const Vec3& stone);
// Stairs on a wall that a body can climb, floor after floor, from the ground at x0 toward x1 and
// back. `floors` are the heights of the landings. Two lanes deep: 2.1 m out of the wall.
void fireStairs(House& w, const Face& f, float x0, float x1, const std::vector<float>& floors, const Vec3& iron);
void pigeonLoft(House& w, const Face& f, float wide);
void waterTank(House& w, float u, float y, float v, float r, float high);
void doorOn(House& w, const Face& f, float x, float y, const Vec3& leaf);    // one that stays shut
void bikeAt(House& w, const Face& f, const Vec3& paint);

}}    // namespace pm::kingsin
