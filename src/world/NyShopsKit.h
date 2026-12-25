// =============================================================================
//  NyShopsKit.h - what the shops of New York are put together from.
//
//  Shared by the NyShops*.cpp files and by nothing else. Three ideas:
//
//  A Pen draws in the frame of the thing being drawn: x along it, y up, +z the way
//  its front looks. So a counter is written once and stands along any wall.
//  A Shop is one lot: how wide, how deep, which side the counter is on, and three
//  sheets to draw on - the shell that is always there, the front that shows down
//  the avenue, the room that shows from its own pavement.
//  Fittings (shelves, counters, chairs) bring their own solid, so what is seen
//  and what is walked into cannot drift apart.
// =============================================================================
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include "NyDetail.h"
#include "../game/Shops.h"

namespace pm {
namespace nyshop {

using S = NySkin;

struct Dice {
    uint32_t s;
    float grain = 1.0f;                                      // how broad the goods are drawn: a big floor has as many things as a small one
    explicit Dice(uint32_t seed) : s(seed ? seed : 1u) { for (int i = 0; i < 4; ++i) f(); }
    float f() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s >> 8) * (1.0f / 16777216.0f); }
    float in(float a, float b) { return a + (b - a) * f(); }
    int   n(int k) { const int v = (int)(f() * (float)k); return v < k ? v : k - 1; }
    bool  chance(float p) { return f() < p; }
    template <class T, int N> const T& of(const T (&a)[N]) { return a[n(N)]; }
};

namespace ink {
const Vec3 white(.72f, .72f, .70f), cream(.68f, .61f, .46f), black(.03f, .03f, .033f), iron(.06f, .065f, .07f), steel(.42f, .44f, .46f);
const Vec3 chrome(.62f, .64f, .66f), red(.55f, .05f, .035f), wine(.27f, .035f, .045f), orange(.72f, .25f, .03f), yellow(.78f, .56f, .06f);
const Vec3 green(.04f, .22f, .10f), mint(.36f, .58f, .46f), leaf(.09f, .27f, .06f), blue(.04f, .13f, .40f), sky(.20f, .42f, .60f), pink(.72f, .34f, .40f);
const Vec3 violet(.22f, .10f, .34f), brass(.52f, .36f, .11f), oak(.44f, .28f, .14f), walnut(.20f, .115f, .06f), pine(.60f, .43f, .24f), card(.47f, .33f, .19f);
const Vec3 mirror(.42f, .48f, .52f), pane(.06f, .085f, .105f), stone(.52f, .49f, .44f), slate(.13f, .14f, .16f), paper(.74f, .71f, .62f);
const Vec3 warm(1.0f, .74f, .44f), cool(.82f, .92f, 1.0f), neonRed(1.0f, .10f, .07f), neonBlue(.12f, .45f, 1.0f), neonGreen(.12f, 1.0f, .35f), neonPink(1.0f, .22f, .62f);
}

enum Face : int { Right = 1, Left = 2, Top = 4, Under = 8, Front = 16, Back = 32,
                  Standing = 55, OnWall = 31, Shelved = Right | Left | Top | Front, Whole = 63 };

struct Frame {
    Vec3 o, x{ 1, 0, 0 }, z{ 0, 0, 1 };
    static Frame facing(const Vec3& o, const Vec3& z) { return { o, cross(Vec3(0, 1, 0), z), z }; }
    Vec3 dir(float a, float b, float c) const { return x * a + Vec3(0, b, 0) + z * c; }
    Vec3 at(float a, float b, float c) const { return o + dir(a, b, c); }
};

// How a sign is lettered.
struct Type { float weight = 0.17f, slant = 0.0f, wide = 1.0f, gap = 0.30f; };
float textWidth(const char* s, float high, const Type& t = Type());

class Pen {
public:
    Pen(NyPart& part, NyDetail& out, const Frame& frame) : f(frame), m_part(&part), m_out(&out) {}
    SimpleMeshData& of(NySkin s) { return m_part->of(s); }
    SimpleMeshData& glow() { return m_part->glow; }
    // A frame standing in this one, turned by quarters (solids stay square to the world).
    Pen in(float x, float y, float z, int quarters = 0) const;
    // By any angle: only for things without a solid.
    Pen turned(float x, float y, float z, float yaw) const;

    void slab(SimpleMeshData& m, float x0, float x1, float y0, float y1, float z0, float z1, const Vec3& col, int faces = Standing);
    void slab(NySkin s, float x0, float x1, float y0, float y1, float z0, float z1, const Vec3& col, int faces = Standing) { slab(of(s), x0, x1, y0, y1, z0, z1, col, faces); }
    // Corners in the frame, seen from `out`, or from both sides.
    void sheet(SimpleMeshData& m, const Vec3& out, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col, bool both = false);
    void floor(NySkin s, float x0, float x1, float z0, float z1, float y, const Vec3& col, bool down = false);
    // Upright, at z, seen from +z (side 1) or -z (side -1).
    void face(SimpleMeshData& m, float x0, float x1, float y0, float y1, float z, const Vec3& col, float side = 1.0f);
    void pipe(NySkin s, const Vec3& a, const Vec3& b, float r, const Vec3& col, int sides = 5) { pipe(of(s), a, b, r, r, col, sides); }
    void pipe(SimpleMeshData& m, const Vec3& a, const Vec3& b, float ra, float rb, const Vec3& col, int sides);
    void disc(SimpleMeshData& m, const Vec3& c, const Vec3& axis, float r, const Vec3& col, int sides = 10);
    void turnedOn(NySkin s, float x, float y, float z, const std::vector<nymesh::Ring>& r, const Vec3& col, int sides = 8);
    void ball(NySkin s, float x, float y, float z, float hx, float hy, float hz, const Vec3& col, int rings = 4, int sides = 7);
    // Lettering centred on (x, y), `high` tall, at z; read from +z (side 1) or -z.
    void text(SimpleMeshData& m, const char* s, float x, float y, float z, float high, const Vec3& col, const Type& t = Type(), float side = 1.0f);
    // Lying on a sloped or flat board: `right` and `up` as the reader has them.
    void textOn(SimpleMeshData& m, const char* s, const Vec3& c, const Vec3& right, const Vec3& up, float high, const Vec3& col, const Type& t = Type());

    void solid(float x0, float x1, float y0, float y1, float z0, float z1, Surface s = Surface::Wood);
    void lamp(float x, float y, float z, const Vec3& col, float power, float range);
    void seat(float x, float z, float faceX, float faceZ, const char* name);
    Vec3 at(const Vec3& p) const { return f.at(p.x, p.y, p.z); }

    Frame f;
private:
    NyPart* m_part;
    NyDetail* m_out;
};

// ------------------------------- one shop ------------------------------------
constexpr float kWall = 0.24f, kDoorHalf = 0.68f, kDoorHigh = 2.35f, kThickFront = 0.12f;

enum class FloorKind { Boards, Checks, Tiles, Lino, Concrete };
enum class Lights { Tubes, Pendants, Globes, Spots };
enum class SignKind { Board, Boxed, Neon, Raised, Script };
enum class Awning { None, Slope, Striped, Round, Flat };
enum class Glazing { Plate, Paned, Half, Wide };             // Half: painted dark to the chest, as bars are

struct Look {
    Vec3 wall = ink::cream, dado = ink::oak, floorA = ink::oak, floorB = ink::walnut, ceiling = ink::white;
    Vec3 frame = ink::iron, board = ink::green, letters = ink::cream, awnA = ink::green, awnB = ink::cream, light = ink::warm;
    FloorKind floor = FloorKind::Boards;
    Lights lights = Lights::Pendants;
    SignKind sign = SignKind::Board;
    Awning awning = Awning::None;
    Glazing glazing = Glazing::Plate;
    float sill = 0.55f, recess = 0.12f, power = 110.0f, dadoHigh = 0.0f, ambient = 0.24f;
    const char* pane = nullptr;                              // a line painted on the glass
    bool tin = false;                                        // a ceiling of pressed tin
};

struct Shop {
    ShopKind kind = ShopKind::Deli;
    int   index = 0, nth = 0;                                // of all, of its kind
    const char* name = "";
    Dice  g{ 1 };
    NyShopLot lot;
    Frame f;                                                 // x to the right of who looks in, z inwards, on the lot's edge
    float W = 0, D = 0;                                      // the lot
    float half = 0;                                          // inside, from the middle to a wall
    float zf = 0, z0 = 0, z1 = 0, z2 = 0;                    // the front's plane; the room's front and back; the back room's end
    float ceil = 3.45f;
    float a = 1.0f;                                          // +1: the counter is on the right as one comes in
    float door = 0.0f, backDoor = 0.0f;                      // the middles of the two ways through
    Vec3  house;  NySkin houseSkin = NySkin::Brick;          // what stands on top of it
    Look  look;
    NyPart shell, front, room;
    NyDetail* out = nullptr;

    Pen shellPen() { return Pen(shell, *out, f); }
    Pen frontPen() { return Pen(front, *out, f); }
    Pen pen()      { return Pen(room, *out, f); }
    float len() const { return z1 - z0; }
    // Standing with its back to a wall, in the middle of za..zb. side: +1 the counter's wall, -1 the other.
    // Along it, side * a points to the back of the shop, -side * a to the street.
    Pen wall(float side, float za, float zb, float off = 0.0f);
    Pen back(float xa, float xb, float off = 0.0f);          // on the partition, looking at the street
    Pen street(float xa, float xb, float z);                 // anywhere, its back to the street
    // The part of the partition beside the way to the back room, and of the room beside the entrance.
    float backLo() const { return backDoor > 0 ? -half : backDoor + 0.85f; }
    float backHi() const { return backDoor > 0 ? backDoor - 0.85f : half; }
    // Free floor between what stands on the two walls, `da` and `db` deep: calls make(pen, length)
    // for as many rows down the room as leave aisles of 1.45 m. Returns how many.
    template <class F> int rows(float da, float db, float wide, float za, float zb, F&& make) {
        const float lo = -half + db, hi = half - da, gap = 1.45f;
        const int n = std::min(4, (int)((hi - lo - gap) / (wide + gap)));   // a big floor gets wider aisles, not more rows
        if (n < 1 || zb - za < 1.0f) return 0;
        const float space = (hi - lo - wide * (float)n) / (float)(n + 1);
        for (int i = 0; i < n; ++i) make(pen().in(a * (lo + space * (float)(i + 1) + wide * ((float)i + .5f)), 0, .5f * (za + zb), 1), zb - za);
        return n;
    }
    // Where one buys: feet at (x, z), looking along (fx, fz), all in the shop's frame.
    void  counterAt(float x, float z, float fx, float fz);
};

// ------------------------------- fittings ------------------------------------
enum class Stock { Cans, Packs, Bottles, Jars, Books, Shoes, Paint, Bread, Folded, Gadgets, Plants, Pills, Crates, Hats };
// A row of goods on a shelf between x0 and x1, fronts at z, `high` at the most.
void goods(Pen& p, Dice& g, Stock k, float x0, float x1, float y, float z, float deep, float high);
struct ShelfLook { float high = 2.0f, deep = 0.40f; int rows = 5; Vec3 col = ink::white; NySkin skin = NySkin::Metal; float foot = 0.12f; bool backed = true, header = false; };
void shelves(Pen p, Dice& g, float len, const ShelfLook& l, Stock lower, Stock upper);
void island(Pen p, Dice& g, float len, const ShelfLook& l, Stock a, Stock b);     // two back to back
enum class Counter { Panel, Tiles, Glass, Boards, Steel };
// Behind z = 0 the shopkeeper, in front (+z) the customer; its back at z = 0.
void counter(Pen p, Dice& g, float len, float deep, float high, Counter k, const Vec3& col, const Vec3& top);
void till(Pen p, float x, float y, float z, const Vec3& col);
void coolers(Pen p, Dice& g, float len, const Vec3& frame);
void stool(Pen p, float x, float z, float high, const Vec3& seat);
void chair(Pen p, const Vec3& col, bool round);                                    // looks along +z
void table(Pen p, float hx, float hz, float high, const Vec3& top, bool round);
void booth(Pen p, Dice& g, float len, const Vec3& seat, const Vec3& top);          // two benches and a table, wall at z = 0
void pendant(Pen p, float x, float y, float z, float drop, const Vec3& shade, const Vec3& light, int look);
void tube(Pen p, float x0, float x1, float z0, float z1, float y, const Vec3& light);
void poster(Pen p, Dice& g, float x, float y, float w, float h, const Vec3& frame);
void menuBoard(Pen p, Dice& g, float x, float y, float w, float h, const char* title, const Vec3& board, const Vec3& chalk);
void plant(Pen p, Dice& g, float x, float y, float z, float size, const Vec3& pot);
void bunch(Pen p, Dice& g, float x, float y, float z, float size, const Vec3& bloom);
void bucket(Pen p, float x, float y, float z, float r, float h, const Vec3& col);
void crate(Pen p, Dice& g, float x, float y, float z, float hx, float hz, float h, const Vec3& fruit);
void carton(Pen p, Dice& g, float x, float y, float z, float hx, float hy, float hz);
void cup(Pen p, float x, float y, float z, const Vec3& col);
void screen(Pen p, Dice& g, float x, float y, float z, float w, float h, const Vec3& body);    // a television
void clock(Pen p, float x, float y, float z, float r);
void fan(Pen p, float x, float y, float z, float r);
void shirt(Pen p, float x, float y, float z, float w, float h, const Vec3& col, bool coat);  // hanging, seen from +z and -z
void mannequin(Pen p, Dice& g, float x, float y, float z, const Vec3& top, const Vec3& legs, bool dress);
void guitar(Pen p, float x, float y, float z, const Vec3& body);
void shoe(Pen p, float x, float y, float z, float len, const Vec3& col, bool boot);
void bicycle(Pen p, const Vec3& paint);

// ------------------------------- the shops -----------------------------------
void  lookOf(Shop& s);                                       // NyShopsLook.cpp: name, palette and front of a kind
float leastWidth(ShopKind k);                                // the narrowest house a trade fits in
void buildFront(Shop& s);                                    // NyShopsFront.cpp
void buildShell(Shop& s);
void buildBackRoom(Shop& s);                                 // NyShopsBack.cpp
void window(Shop& s, Pen p, float len, float deep);          // what stands in the window: p on the sill board, street at +z
void deli(Shop& s);     void diner(Shop& s);    void pizza(Shop& s);    void coffee(Shop& s);   void bakery(Shop& s);
void bar(Shop& s);      void barber(Shop& s);   void laundry(Shop& s);  void gym(Shop& s);      void betting(Shop& s);
void books(Shop& s);    void records(Shop& s);  void clothes(Shop& s);  void shoes(Shop& s);    void flowers(Shop& s);
void hardware(Shop& s); void pawn(Shop& s);     void pharmacy(Shop& s); void electronics(Shop& s); void surplus(Shop& s);

} // namespace nyshop
} // namespace pm
