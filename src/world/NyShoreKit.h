// =============================================================================
//  NyShoreKit.h - shared by NyShore*.cpp only: seaside paint, a frame to draw in,
//  sheets by how far they are seen, bulbs that run, boards, fences, roofs, tents.
// =============================================================================
#pragma once
#include <functional>
#include <string>
#include "NyHarbourKit.h"
#include "NyShore.h"
#include "NyShorePlan.h"
#include "NyShoreWays.h"

namespace pm {
class NewYork;
namespace nyshore {
using namespace nykit;
using S = NySkin;

namespace hue {
const Vec3 white(.70f, .69f, .65f), cream(.68f, .61f, .46f), red(.58f, .07f, .05f), rust(.34f, .15f, .08f), orange(.72f, .27f, .05f),
    yellow(.72f, .52f, .08f), mint(.36f, .60f, .48f), green(.07f, .33f, .18f), teal(.08f, .40f, .42f), sky(.26f, .48f, .62f), blue(.06f, .19f, .46f),
    navy(.035f, .07f, .17f), pink(.68f, .32f, .38f), plum(.32f, .08f, .22f), black(.03f, .03f, .034f), iron(.055f, .06f, .065f),
    steel(.36f, .38f, .39f), gold(.62f, .44f, .12f), plank(.40f, .32f, .24f), timber(.24f, .18f, .13f), sand(.66f, .56f, .40f),
    stone(.46f, .44f, .40f), tile(.62f, .64f, .60f), pitch(.11f, .11f, .115f), pane(.055f, .068f, .085f), water(.08f, .24f, .28f),
    skin(.52f, .36f, .27f), brick(.44f, .21f, .14f), leaf(.36f, .62f, .26f);
const Vec3 warm(1.0f, .78f, .48f), cool(.62f, .80f, 1.0f), rose(1.0f, .42f, .36f);
}
// The park's paint box, and the bulbs that go with it.
inline const Vec3& paintOf(int i) {
    static const Vec3 c[10] = { hue::red, hue::cream, hue::teal, hue::yellow, hue::blue, hue::pink, hue::mint, hue::orange, hue::plum, hue::sky };
    return c[((i % 10) + 10) % 10];
}
inline const Vec3& bulbOf(int i) {
    static const Vec3 c[6] = { { .92f, .66f, .30f }, { .90f, .16f, .09f }, { .20f, .62f, .85f }, { .28f, .82f, .36f }, { .90f, .84f, .66f },
        { .88f, .30f, .62f } };
    return c[((i % 6) + 6) % 6];
}

// A place and the way it looks: x to its left hand as one stands before it, y up, z toward the one who looks.
struct Frame {
    Vec3 o, r{ 1, 0, 0 }, f{ 0, 0, 1 };
    Frame() = default;
    Frame(const Vec3& at, float yaw) : o(at), r(cross(kUp, heading(yaw))), f(heading(yaw)) {
        for (Vec3* v : { &r, &f })
            for (float* c : { &v->x, &v->z })
                if (std::fabs(*c) < 1e-5f) *c = 0;    // walls square to the map stay so
    }
    Vec3 p(float x, float y, float z) const { return o + r * x + kUp * y + f * z; }
    Vec3 d(float x, float y, float z) const { return r * x + kUp * y + f * z; }
    Vec3 half(float x, float y, float z) const { return Vec3(std::fabs(r.x) * x + std::fabs(f.x) * z, y, std::fabs(r.z) * x + std::fabs(f.z) * z); }
    float yaw() const { return std::atan2(f.x, f.z); }
    Frame to(float x, float y, float z, float turn = 0) const { return Frame(p(x, y, z), yaw() + turn); }
};

struct Bulb {
    Vec3 at;
    uint8_t phase, tint;
};    // on while (step + phase) % 4 is not 0

// The sheets one builder fills, by how far each is seen, and what goes with them.
class Sheets {
public:
    explicit Sheets(NyDetail& d) : out(d) {}
    ~Sheets() {
        for (NyPatches* p : { &wide, &mid, &fine, &tiny }) p->into(out);
    }
    Sheets(const Sheets&) = delete;
    Sheets& operator=(const Sheets&) = delete;
    NyDetail& out;
    NyPatches wide{ 88.0f, 0.0f }, mid{ 72.0f, 330.0f }, fine{ 48.0f, 130.0f }, tiny{ 26.0f, 46.0f };
};
// A ball of any flatness.
void pebble(SimpleMeshData& m, const Vec3& c, const Vec3& half, const Vec3& col, int rings = 5, int sides = 8);
// The bulbs of everything built since the last call; makeNyShore() lights them.
std::vector<Bulb>& bulbs();

// Draws in a frame on one sheet. Skins by a letter to keep a line readable.
class Hand {
public:
    Hand(Sheets& s, NyPatches& on, const Frame& at) : f(at), m_s(&s), m_on(&on), m_home(at.o) {}
    Frame f;
    // Asked for each time: the sheets move when another square of ground is begun.
    NyPart& part() { return m_on->at(m_home); }
    SimpleMeshData& of(S s) { return part().of(s); }
    SimpleMeshData& glow() { return part().glow; }
    Sheets& sheets() { return *m_s; }
    // The same sheet, seen from another frame.
    Hand in(float x, float y, float z, float turn = 0) const { return Hand(*m_s, *m_on, f.to(x, y, z, turn)); }

    void box(S s, float x, float y, float z, float hx, float hy, float hz, const Vec3& c) {
        block(of(s), f.p(x, y, z), f.r * hx, kUp * hy, f.f * hz, c);
    }
    // ... that one walks into.
    void wall(S s, float x, float y, float z, float hx, float hy, float hz, const Vec3& c, Surface k = Surface::Wood) {
        box(s, x, y, z, hx, hy, hz, c);
        solid(x, y, z, hx, hy, hz, k);
    }
    void solid(float x, float y, float z, float hx, float hy, float hz, Surface k = Surface::Wood) {
        m_s->out.solid(f.p(x, y, z), f.half(std::max(hx, .035f), std::max(hy, .075f), std::max(hz, .035f)), k);
    }
    void bar(S s, const Vec3& a, const Vec3& b, float half, const Vec3& c) { beam(of(s), f.p(a.x, a.y, a.z), f.p(b.x, b.y, b.z), half, c); }
    void pole(S s, const Vec3& a, const Vec3& b, float r, const Vec3& c, int n = 8) {
        rod(of(s), f.p(a.x, a.y, a.z), f.p(b.x, b.y, b.z), r, r, c, n);
    }
    void turned(S s, float x, float y, float z, const std::vector<Ring>& r, const Vec3& c, int n = 12) { lathe(of(s), f.p(x, y, z), r, c, n); }
    void orb(S s, float x, float y, float z, float hx, float hy, float hz, const Vec3& c, int rings = 5, int sides = 8);
    // A sheet looking at the one who looks (z), from x0,y0 to x1,y1.
    void sheet(S s, float x0, float y0, float x1, float y1, float z, const Vec3& c) {
        facing(of(s), f.f, f.p(x0, y0, z), f.p(x1, y0, z), f.p(x1, y1, z), f.p(x0, y1, z), c);
    }
    void floor(S s, float x0, float z0, float x1, float z1, float y, const Vec3& c) {
        facing(of(s), kUp, f.p(x0, y, z0), f.p(x1, y, z0), f.p(x1, y, z1), f.p(x0, y, z1), c);
    }
    void ceiling(S s, float x0, float z0, float x1, float z1, float y, const Vec3& c) {
        facing(of(s), -kUp, f.p(x0, y, z0), f.p(x1, y, z0), f.p(x1, y, z1), f.p(x0, y, z1), c);
    }
    // Seen from both sides; corners in the frame.
    void cloth(S s, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col);
    void words(const char* s, float x, float y, float z, float high, const Vec3& c, float deep = 0) {
        text(of(S::Metal), f.p(x, y, z), f.f, high, s, c, deep);
    }
    void neon(const char* s, float x, float y, float z, float high, const Vec3& c, float deep = .03f) {
        text(glow(), f.p(x, y, z), f.f, high, s, c, deep);
    }
    void bulb(float x, float y, float z, int phase, int tint) { bulbs().push_back({ f.p(x, y, z), (uint8_t)(phase & 3), (uint8_t)tint }); }
    // A line of running bulbs.
    void string(const Vec3& a, const Vec3& b, float every, int tint, int from = 0);
    void lamp(float x, float y, float z, const Vec3& c, float power, float range, bool always = false, float outer = 68.0f);
    // A glass globe with a light in it.
    void globe(float x, float y, float z, float r, const Vec3& c, float power, float range, bool always = false);
    void place(NyUse use, float x, float y, float z, float radius, float turn, const char* name, int id = 0);

    // ---- pieces ----
    // A board with a name in neon, a frame and bulbs running round it.
    void board(const char* s, float x, float y, float z, float hx, float hy, const Vec3& ground, const Vec3& letters, int tint = 0, float high = 0);
    // An awning of stripes from y0 on the wall at z down to y1 at z + deep, with a scalloped edge.
    void awning(float x0, float x1, float y0, float y1, float z, float deep, const Vec3& a, const Vec3& b);
    // Pickets between two points on the ground of the frame, along one axis; solid.
    void fence(float x0, float z0, float x1, float z1, float high, const Vec3& c, int kind = 0);
    void counter(float x, float z, float half, float deep, const Vec3& c, const Vec3& top);
    // A roof of two slopes, ridge along x; of four slopes; a round tent.
    void gable(S s, float x, float y, float z, float hx, float hz, float rise, float over, const Vec3& c, S wall, const Vec3& w);
    void hip(S s, float x, float y, float z, float hx, float hz, float rise, float over, const Vec3& c);
    void tent(float x, float y, float z, float r, float skirt, float rise, int sides, const Vec3& a, const Vec3& b);
    void flag(float x, float y, float z, float high, const Vec3& c, int kind = 0);
    void stool(float x, float z, const Vec3& c, float y = 0);
    void table(float x, float z, const Vec3& c, bool shade, const Vec3& cloth1, float y = 0);
    void bin(float x, float z, const Vec3& c, float y = 0);
    void tree(float x, float z, float high);

private:
    Sheets* m_s;
    NyPatches* m_on;
    Vec3 m_home;
};

// A house's shell: four walls with holes, a floor, a flat roof with a parapet, a lit inside.
// Frame at the middle of the front wall's foot, looking out; the room lies behind, z < 0.
struct Shell {
    float half, deep, high, thick = .25f;
    S skin = S::Plaster;
    Vec3 out, in, floor, roof = hue::pitch;
    std::vector<Hole> front, back, left, right;    // left: at -half; holes run from the front backwards
    const char* name = "";
    float ambient = .5f, muffle = .5f;
    bool lid = true;    // with a roof and a ceiling
};
void shell(Hand& h, const Shell& s);

// A person of wax, wood or plaster: for puppets, banners and riders of the far rides.
void doll(NyPart& p, const Mat4& at, const Vec3& shirt, const Vec3& legs, const Vec3& skin, const Vec3& hair, bool sits, float armsUp = 0.0f);

// ---- what each file builds, and what moves in it ---------------------------------
struct Moves;    // NyShoreMove.h
#define SHORE_PLACE(name) void name(Sheets& s)
SHORE_PLACE(ground);
SHORE_PLACE(boardwalk);
SHORE_PLACE(beachThings);
SHORE_PLACE(bandShell);
SHORE_PLACE(playground);
SHORE_PLACE(cups);
SHORE_PLACE(dodgems);
SHORE_PLACE(ghostHotel);
SHORE_PLACE(flume);
SHORE_PLACE(littleRailway);
SHORE_PLACE(funhouse);
SHORE_PLACE(midway);
SHORE_PLACE(arcade);
SHORE_PLACE(palace);
SHORE_PLACE(clamBar);
SHORE_PLACE(kiosks);
SHORE_PLACE(sideshow);
SHORE_PLACE(aquarium);
SHORE_PLACE(surfRow);
SHORE_PLACE(terminus);
SHORE_PLACE(gateway);
SHORE_PLACE(backdrop);
#undef SHORE_PLACE
#define SHORE_MOVES(name) void name(Moves& m)
SHORE_MOVES(cupMoves);
SHORE_MOVES(dodgemMoves);
SHORE_MOVES(ghostMoves);
SHORE_MOVES(flumeMoves);
SHORE_MOVES(littleMoves);
SHORE_MOVES(funMoves);
SHORE_MOVES(stallMoves);
SHORE_MOVES(foodMoves);
SHORE_MOVES(showMoves);
SHORE_MOVES(playgroundMoves);
SHORE_MOVES(aquariumMoves);
SHORE_MOVES(streetMoves);
SHORE_MOVES(beachMoves);
SHORE_MOVES(lightMoves);
#undef SHORE_MOVES
}    // namespace nyshore
}    // namespace pm
