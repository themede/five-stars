// =============================================================================
//  NySignsKit.h - what every sign on a wall is made with: lettering as geometry,
//  neon tube, bulbs, boards, shapes cut from sheet.
//
//  A Wall is a place to build at as its reader sees it: x to his right, y up,
//  z towards him. Lettering comes from CityScreensType, the same twelve faces
//  the screens are set in, so a brand looks itself on a wall and on a screen.
//
//  Only NySigns*.cpp and their test include this.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "../render/CityScreensType.h"
#include "NyRoofsKit.h"

namespace pm {
namespace nysign {
using nyhouse::Dice;
using signtype::Look;
using signtype::Pt;
const Vec3 kUpward(0, 1, 0);

struct Wall {
    Vec3 o, u, n;
    Wall(const Vec3& origin, const Vec3& out) : o(origin), u(cross(out, kUpward)), n(out) {}
    explicit Wall(const nyhouse::Frame& f) : Wall(f.o, f.n) {}
    Vec3 at(float x, float y, float z) const { return o + u * x + kUpward * y + n * z; }
    Wall to(float x, float y, float z) const { return Wall(at(x, y, z), n); }
    Wall back() const { return Wall(o, -n); }                       // the same board from behind
    Wall side(float s) const { return Wall(o, u * s); }             // looks along the wall: a sign that sticks out
    Wall turned(float a) const { return Wall(o, n * std::cos(a) + u * std::sin(a)); }
    Vec3 half(float x, float y, float z) const { return Vec3(std::fabs(u.x) * x + std::fabs(n.x) * z, y, std::fabs(u.z) * x + std::fabs(n.z) * z); }
};

// Colours. Paint is a tint (0.03..0.7); light is what a lamp gives.
namespace hue {
const Vec3 black(.030f, .030f, .034f), iron(.055f, .060f, .065f), white(.66f, .65f, .61f), cream(.60f, .53f, .38f), gold(.62f, .43f, .13f),
    brass(.48f, .34f, .13f), steel(.36f, .38f, .40f),
           red(.46f, .045f, .04f), wine(.22f, .03f, .05f), green(.04f, .20f, .10f), bottle(.02f, .10f, .06f), blue(.04f, .12f, .34f),
               navy(.02f, .04f, .13f), sky(.22f, .42f, .58f), orange(.62f, .24f, .04f),
           yellow(.66f, .47f, .06f), pink(.62f, .26f, .33f), violet(.20f, .07f, .30f), teal(.03f, .27f, .28f), timber(.26f, .15f, .08f),
               pine(.42f, .29f, .16f), paper(.56f, .53f, .45f), brick(.34f, .14f, .09f), lime(.36f, .50f, .08f);
}
namespace tube {                                                    // gas and glass, as the tube glows
const Vec3 red(1.0f, .10f, .05f), pink(1.0f, .22f, .55f), orange(1.0f, .38f, .06f), yellow(1.0f, .78f, .22f), green(.18f, 1.0f, .35f),
    teal(.12f, .95f, .90f), blue(.16f, .38f, 1.0f), violet(.62f, .22f, 1.0f), white(.95f, .92f, .82f);
const Vec3& of(int i);                                              // in this order, any number
}

enum Side6 : unsigned { FaceTop = 1, FaceBottom = 2, FaceFront = 4, FaceBack = 8, FaceLeft = 16, FaceRight = 32, OnWall = 55, Free = 63,
    Standing = 61 };
void box(SimpleMeshData& m, const Wall& w, float x, float y, float z, float hx, float hy, float hz, const Vec3& col, unsigned faces = OnWall);
void sheet(SimpleMeshData& m, const Wall& w, float x, float y, float z, float hx, float hy, const Vec3& col);
void bar(SimpleMeshData& m, const Wall& w, Pt a, float za, Pt b, float zb, float half, const Vec3& col);      // a square rod, open ended
void round(SimpleMeshData& m, const Wall& w, float x, float y, float z, float rx, float ry, const Vec3& col, int sides = 12);
// Any outline without crossings, cut from sheet; `size` metres to one unit of it.
void cut(SimpleMeshData& m, const Wall& w, const std::vector<Pt>& p, float x, float y, float z, float size, const Vec3& col);
// A painted or enamelled line of even thickness.
void stroke(SimpleMeshData& m, const Wall& w, const std::vector<Pt>& p, float x, float y, float z, float size, float thick, const Vec3& col,
    bool closed = false);
// a rectangle drawn as a line
void frame(SimpleMeshData& m, const Wall& w, float x, float y, float z, float hx, float hy, float thick, const Vec3& col);
std::vector<Pt> smooth(const std::vector<Pt>& p, bool closed, int each = 4);
std::vector<Pt> arc(float x, float y, float rx, float ry, float from, float to, int n);

// ---- lettering --------------------------------------------------------------
enum class Lie { Middle, Left, Right };
struct Letters {
    Look  look = Look::Grotesk;
    float high = .2f;                 // of the capitals
    float room = 1e9f;                // never wider than this
    float deep = 0;                   // stands off the board by this, with edges
    float bend = 0;                   // radius of the arc it is set on, 0 straight; + arches up
    int   fine = 5;                   // chords to a curve
    Lie   lie = Lie::Middle;
};
// `y` is the baseline. Returns the width.
float text(SimpleMeshData& m, const Wall& w, const std::string& s, float x, float y, float z, const Letters& l, const Vec3& col);
float widthOf(const std::string& s, Look look, float high);
// One letter under another, `y` the top. Returns the height used.
float column(SimpleMeshData& m, const Wall& w, const std::string& s, float x, float y, float z, const Letters& l, const Vec3& col,
    float lead = 1.32f);

// ---- light ------------------------------------------------------------------
// Bent glass: two bright faces that meet in a ridge, on a dim back.
void neon(SimpleMeshData& glow, const Wall& w, const std::vector<Pt>& p, float x, float y, float z, float size, float r, const Vec3& col,
    bool closed = false);
float neonText(SimpleMeshData& glow, const Wall& w, const std::string& s, float x, float y, float z, const Letters& l, float r, const Vec3& col);
void bulb(SimpleMeshData& glow, const Wall& w, float x, float y, float z, float r, const Vec3& col);
// Bulbs along a rectangle, `phase` of `every` of them: three calls make a running chain.
void chain(SimpleMeshData& glow, const Wall& w, float x, float y, float z, float hx, float hy, float step, float r, const Vec3& col, int phase = 0,
    int every = 1);

// ---- pictures in tube (NySignsNeon.cpp) -------------------------------------
enum class Tube : int { None = -1, Cocktail, Shoe, Guitar, Pizza, Dragon, Fish, Cup, Scissors, Crown, Pin, Star, Arrow, Lips, Sax, Glasses, Tooth,
    Key, Crab, Palm, Moon, Cone, Eye, Mug, Boot, Umbrella, Bicycle, Rooster, Note, Flower, Hat,
                        Book, Noodles, Heart, Horse, Camera, Watch, Pig, Taxi, Count };
struct TubeLine { std::vector<Pt> p; int col; bool closed; };
const std::vector<TubeLine>& tubeOf(Tube t);                        // about -5..5 each way
void tubePicture(SimpleMeshData& glow, const Wall& w, Tube t, float x, float y, float z, float high, float r, int shift = 0);
// The same drawing in flat paint, for a glass pane or a board.
void paintedPicture(SimpleMeshData& m, const Wall& w, Tube t, float x, float y, float z, float high, float thick, const Vec3& col);

} // namespace nysign
} // namespace pm
