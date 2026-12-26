// Inside the Halloran Building: a lobby of green marble with two caged lifts, the
// city room of the Evening Lantern on the fifth floor, and under the water tank a bar
// that opens onto the roof. Every room narrows towards the prow, like the house.
#include "NyHallsB.h"
#include "NyHallsBKit.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyb {
using namespace nymesh;
using namespace flatiron;

namespace {
const Vec3 kGreenMarble(.09f, .20f, .15f), kCream(.62f, .58f, .48f), kFloorTile(.58f, .55f, .47f), kFloorDark(.10f, .12f, .11f), kPlasterWall(.58f, .54f, .44f), kPaintGreen(.20f, .29f, .23f);
constexpr float kCarA = 102.5f, kCarW[2] = { -23.7f, -20.6f }, kCarHalf = 1.05f;

struct Floor {
    Inner& s;
    float y, inset;                                  // the wall's inner face from the building line
    Floor(Inner& site, float floorY, float in) : s(site), y(floorY), inset(in) {}

    float lane(float a) const { return laneW(a, inset); }
    // The slanting wall from inside. Along it one counts in the plan's a, as elsewhere.
    Wall laneWall() const { return Wall(s.at(kApexA, lane(kApexA)), Vec3(std::sin(kLaneTurn), 0, -std::cos(kLaneTurn)), 1.0f / std::cos(kLaneTurn)); }
    static float u(float a) { return a - kApexA; }   // as t of that wall

    // A floor or ceiling between the south side and the lane, in squares cut off by it.
    void sheet(NySkin skin, float a0, float a1, float south, float h, float pa, float pw, const Vec3& c0, const Vec3& c1, bool up) {
        const int na = std::max(1, (int)std::lround((a1 - a0) / pa));
        for (int i = 0; i < na; ++i) {
            const float x0 = lerpf(a0, a1, (float)i / (float)na), x1 = lerpf(a0, a1, (float)(i + 1) / (float)na), l0 = lane(x0), l1 = lane(x1);
            for (int k = 0;; ++k) {
                const float w0 = south + pw * (float)k, w1 = w0 + pw;
                if (w0 >= l1) break;
                const Vec3 col = ((i + k) & 1 ? c1 : c0) * (.94f + .12f * (float)((i * 7 + k * 13) % 8) / 8.0f);
                Mesh& m = s.fineAt(s.at(.5f * (x0 + x1), .5f * (w0 + w1)), skin);
                const Vec3 n = kUpY * (up ? 1.0f : -1.0f);
                const float cut = x0 + (w0 - l0) / (l1 - l0) * (x1 - x0);       // where the lane crosses the near edge
                if (w1 <= l0) facing(m, n, s.at(x0, w0, h), s.at(x1, w0, h), s.at(x1, w1, h), s.at(x0, w1, h), col);
                else if (w0 >= l0) { if (w1 >= l1) tri(m, n, s.at(cut, w0, h), s.at(x1, w0, h), s.at(x1, l1, h), col); else { const float c2 = x0 + (w1 - l0) / (l1 - l0) * (x1 - x0); facing(m, n, s.at(cut, w0, h), s.at(x1, w0, h), s.at(x1, w1, h), s.at(c2, w1, h), col); } }
                else if (w1 >= l1) facing(m, n, s.at(x0, w0, h), s.at(x1, w0, h), s.at(x1, l1, h), s.at(x0, l0, h), col);
                else {                                        // a corner off: five sides
                    const float c2 = x0 + (w1 - l0) / (l1 - l0) * (x1 - x0);
                    facing(m, n, s.at(x0, w0, h), s.at(x1, w0, h), s.at(x1, w1, h), s.at(c2, w1, h), col);
                    tri(m, n, s.at(x0, w0, h), s.at(c2, w1, h), s.at(x0, l0, h), col);
                }
            }
        }
    }
    // Ceiling beams from the south wall to the lane.
    void beams(float a0, float a1, float south, float h, float pitch, float deep, float half, const Vec3& col, NySkin skin) {
        const int n = std::max(1, (int)std::lround((a1 - a0) / pitch));
        for (int i = 0; i <= n; ++i) {
            const float a = lerpf(a0, a1, (float)i / (float)n), w1 = lane(a);
            if (w1 - south < 1) continue;
            const Vec3 c = s.at(a, .5f * (south + w1), h - .5f * deep);
            block(s.fineAt(c, skin), c, Vec3(half, 0, 0), kUpY * (.5f * deep), Vec3(0, 0, .5f * (w1 - south)), col);
        }
    }

    // A car in its shaft of wrought iron, open to the west. The bars go on upwards to
    // `top`, where the next floor hides them.
    void cage(int which, float top, bool here) {
        const Vec3 c = s.at(kCarA, kCarW[which], y);
        const float h = kCarHalf;
        const Face sides[4] = { Face(c + kWest * h, kWest), Face(c + kNorth * h, kNorth), Face(c + kSouth * h, kSouth), Face(c + kEast * h, kEast) };
        for (int i = 0; i < 4; ++i) {
            const Face& f = sides[i];
            Mesh& m = s.midAt(f.o, NySkin::Metal);
            Mesh& t = s.tinyAt(f.o, NySkin::Metal);
            for (float q : { -h, h }) slab(m, f, q - .05f, q + .05f, 0, top - y, -.05f, .05f, kIron * 1.6f);
            for (float v : { 2.35f, 2.75f, top - y - .1f }) slab(m, f, -h, h, v - .04f, v + .04f, -.03f, .03f, kBrass);
            for (int k = 1; k < 7; ++k) {
                const float x = -h + 2 * h * (float)k / 7.0f;
                rod(t, f.at(x, i ? .0f : 2.75f), f.at(x, top - y - .1f), .013f, .013f, kIron * 1.8f, 4);
            }
            for (int k = 0; k < 4; ++k) ring(t, f, -h + 2 * h * ((float)k + .5f) / 4.0f, 2.55f, .1f, .14f, -.012f, .012f, kBrass, 8);
            if (i) { ring(t, f, 0, 1.25f, .42f, .48f, -.015f, .015f, kBrass, 14); ring(t, f, 0, 1.25f, .2f, .24f, -.015f, .015f, kBrass, 10); slab(m, f, -h, h, 0, .22f, -.02f, .02f, kIron * 1.6f); }
        }
        s.solid(kCarA - h, kCarA + h, kCarW[which] + h - .05f, kCarW[which] + h + .05f, y, y + 2.8f, Surface::Metal);
        s.solid(kCarA - h, kCarA + h, kCarW[which] - h - .05f, kCarW[which] - h + .05f, y, y + 2.8f, Surface::Metal);
        s.solid(kCarA + h - .05f, kCarA + h + .05f, kCarW[which] - h, kCarW[which] + h, y, y + 2.8f, Surface::Metal);
        const Face f = sides[0];
        // The gate, folded against one side; the dial over it.
        for (int k = 0; k < 5; ++k) beam(s.tinyAt(f.o, NySkin::Bronze), f.at(h - .08f - .05f * (float)k, .02f, -.08f), f.at(h - .08f - .05f * (float)k, 2.25f, -.08f), .014f, kBrass);
        disc(s.tinyAt(f.o, NySkin::Paper), f, 0, 3.05f, .24f, .05f, kPaper, 14);
        ring(s.tinyAt(f.o, NySkin::Bronze), f, 0, 3.05f, .24f, .30f, 0, .07f, kBrass, 14);
        bar(s.tinyAt(f.o, NySkin::Enamel), f, 0, 3.05f, which ? .15f : -.13f, 3.18f, .014f, .055f, .07f, kBlack);
        if (!here) return;
        // The car: a wooden box with a mirror, a lamp and a seat for the boy.
        const Vec3 wood = kMahogany;
        Mesh& w = s.midAt(c, NySkin::Wood);
        facing(w, kUpY, c + Vec3(-h, .02f, -h), c + Vec3(h, .02f, -h), c + Vec3(h, .02f, h), c + Vec3(-h, .02f, h), wood * .8f);
        for (int i = 1; i < 4; ++i) { const Face in(sides[i].at(0, 0, -.09f), -sides[i].n); slab(w, in, -h + .08f, h - .08f, .05f, .95f, 0, .03f, wood); slab(w, in, -h + .08f, h - .08f, .95f, 1.02f, 0, .07f, kBrass); }
        const Face back(sides[3].at(0, 0, -.09f), kWest);
        slab(s.midAt(c, NySkin::Metal), back, -.55f, .55f, 1.05f, 2.05f, 0, .02f, Vec3(.40f, .45f, .47f));
        facing(w, -kUpY, c + Vec3(-h, 2.3f, -h), c + Vec3(h, 2.3f, -h), c + Vec3(h, 2.3f, h), c + Vec3(-h, 2.3f, h), kCream);
        facing(w, kUpY, c + Vec3(-h, 2.34f, -h), c + Vec3(h, 2.34f, -h), c + Vec3(h, 2.34f, h), c + Vec3(-h, 2.34f, h), wood * .6f);
        lathe(s.mid.at(c).glow, c + kUpY * 2.3f, { { 0, -.12f }, { .14f, -.07f }, { .18f, 0 } }, kMilkGlass, 10);
        bit(s.tinyAt(c, NySkin::Bronze), Face(c + Vec3(.7f, 1.0f, -h + .16f), kNorth), 0, .1f, 0, .07f, .1f, .05f, kBrass);
        rod(s.tinyAt(c, NySkin::Bronze), c + Vec3(.7f, 1.1f, -h + .2f), c + Vec3(.78f, 1.28f, -h + .32f), .015f, .025f, kBrass, 6);
    }
    Vec3 car(int which, float at) const { return s.at(kCarA - .1f, kCarW[which], at); }
};

// ================================== the lobby =================================
void lobby(Inner& s) {
    Floor f(s, 0, .75f);
    const float a0 = 70.0f, a1 = kLobbyA1, w0 = kSouthW + .5f, top = kLobbyTop, h = .04f;
    f.sheet(NySkin::Terrazzo, a0, a1, w0, h, 1.25f, 1.25f, kFloorTile, kFloorDark, true);
    f.sheet(NySkin::Plaster, a0, a1, w0, top, 7.4f, 7.0f, kCream * .9f, kCream * .9f, false);
    f.beams(a0, a1, w0, top, 3.7f, .42f, .2f, kCream * .75f, NySkin::Plaster);
    const Wall south = s.alongA(w0, kNorth), east = s.alongW(a1, kWest), lane = f.laneWall();
    const Open door{ kSouthDoorA, 0, kDoorTop, kDoorHalf, -1 }, laneDoor{ f.u(kLaneDoorA), 0, kDoorTop, kDoorHalf, -1 };
    s.wall(NySkin::Stone, south, a0, a1, 0, top, { door }, 0, kCream);
    s.wall(NySkin::Stone, lane, f.u(a0), f.u(a1), 0, top, { laneDoor }, .28f, kCream);
    s.wall(NySkin::Stone, east, w0, f.lane(a1), 0, top, {}, 0, kCream);
    s.wall(NySkin::Stone, s.alongW(a0, kEast), w0, f.lane(a0), 0, top, {}, 0, kGreenMarble);
    s.dado(NySkin::Stone, south, a0, a1, 0, 1.55f, 1.85f, kGreenMarble, { door });
    s.dado(NySkin::Stone, lane, f.u(a0), f.u(a1), 0, 1.55f, 2.0f, kGreenMarble, { laneDoor });
    s.dado(NySkin::Stone, east, w0, f.lane(a1), 0, 1.55f, 1.85f, kGreenMarble);
    for (int i = 0; i <= 9; ++i) {                             // pilasters under the beams, gilt on their heads
        const float a = lerpf(a0, a1, (float)i / 9.0f);
        for (int k = 0; k < 2; ++k) {
            const Face g = k ? lane.face(f.u(a)) : south.face(a);
            if (std::fabs(a - (k ? kLaneDoorA : kSouthDoorA)) < 1.9f || a > a1 - .3f || a < a0 + .3f) continue;
            slab(s.midAt(g.o, NySkin::Stone), g, -.24f, .24f, 1.55f, top - .75f, 0, .10f, kGreenMarble * 1.15f);
            slab(s.midAt(g.o, NySkin::GoldLeaf), g, -.32f, .32f, top - .75f, top - .42f, 0, .18f, kGilt);
            for (float q : { -.16f, 0.0f, .16f }) slab(s.tinyAt(g.o, NySkin::GoldLeaf), g, q - .03f, q + .03f, top - 1.1f, top - .75f, .1f, .14f, kGilt);
            if (i % 2) s.sconce(g, 0, 2.5f, kBrass, true);
        }
    }
    for (const Wall& w : { south, lane }) s.strip(NySkin::GoldLeaf, w, w.k == south.k ? a0 : f.u(a0), w.k == south.k ? a1 : f.u(a1), top - .3f, top - .12f, .08f, kGilt);
    s.doorCase(NySkin::Bronze, south.face(kSouthDoorA), Open{ 0, 0, kDoorTop, kDoorHalf, -1 }, .16f, .10f, kBrass);
    s.doorCase(NySkin::Bronze, lane.face(f.u(kLaneDoorA)), Open{ 0, 0, kDoorTop, kDoorHalf, -1 }, .16f, .10f, kBrass);

    // A ship's prow and a sun in the floor between the two doors.
    const Vec3 c = s.at(95.0f, -20.0f, h + .012f);
    Mesh& m = s.midAt(c, NySkin::Stone);
    annulus(m, c, 0, 2.9f, kGreenMarble, kGreenMarble, 32);
    annulus(m, c + kUpY * .012f, 2.55f, 2.7f, kGilt, kGilt, 32);
    for (int i = 0; i < 12; ++i) { const float t = -.5f * PI + PI * ((float)i + .5f) / 12.0f; for (float q : { -1.0f, 1.0f }) tri(m, kUpY, c + turned(t) * 1.05f + kUpY * .024f, c + turned(t) * 2.45f + kUpY * .024f, c + turned(t + q * .09f) * 1.05f + kUpY * .024f, q > 0 ? kGilt : kCream); }
    tri(m, kUpY, c + Vec3(-1.0f, .036f, -1.9f), c + Vec3(1.0f, .036f, -1.9f), c + Vec3(0, .036f, .9f), kCream);
    tri(m, kUpY, c + Vec3(-.45f, .048f, -1.9f), c + Vec3(.45f, .048f, -1.9f), c + Vec3(0, .048f, .5f), kGilt * .8f);

    // The lifts, a wall of bronze with the name between and over them.
    for (int i = 0; i < 2; ++i) f.cage(i, top, true);
    s.lift(f.car(0, 0), kWest, f.car(0, kOffice), "Lift to the Evening Lantern, fifth floor");
    s.lift(f.car(1, 0), kWest, f.car(1, kRoof), "Lift to the roof");
    const Face over(s.at(kCarA - kCarHalf, .5f * (kCarW[0] + kCarW[1]), 0), kWest);
    s.sign(over, 0, 3.75f, .3f, "HALLORAN 1903", kGreenMarble, kGilt);
    // Letters fall down a glass chute from every floor into this box.
    const Face mail = south.face(98.6f);
    slab(s.midAt(mail.o, NySkin::Bronze), mail, -.42f, .42f, .55f, 1.7f, 0, .42f, kBrass);
    slab(s.midAt(mail.o, NySkin::Metal), mail, -.13f, .13f, 1.7f, top, .02f, .16f, Vec3(.34f, .40f, .38f));
    text(s.tinyAt(mail.o, NySkin::Enamel), mail, 0, 1.38f, .13f, "LETTERS", kBlack, .42f, .432f);
    slab(s.tinyAt(mail.o, NySkin::Enamel), mail, -.2f, .2f, 1.18f, 1.24f, .42f, .44f, kBlack);
    s.solid(mail, -.42f, .42f, 0, 1.7f, 0, .42f, Surface::Metal);

    // Porter's desk opposite the lifts, the board with everybody's name.
    const Face d(s.at(89.2f, -23.9f, 0), kEast);
    s.counter(d, -1.7f, 1.7f, 1.1f, .7f, kMahogany, kGreenMarble);
    s.telephone(d.at(-1.2f, 1.12f, -.3f), kWest);
    s.books(d.at(.2f, 1.12f, -.35f), kWest, 3);
    s.deskLamp(d.at(1.1f, 1.12f, -.35f), kEast, kLeatherGreen * 2);
    s.stool(d.at(0, 0, -1.25f), .7f, kLeather);
    const Face board = south.face(86.0f);
    slab(s.midAt(board.o, NySkin::Varnished), board, -1.6f, 1.6f, 1.7f, 4.2f, 0, .08f, kMahogany);
    slab(s.tinyAt(board.o, NySkin::Moulded), board, -1.5f, 1.5f, 1.8f, 4.1f, .08f, .09f, kBlack * 1.5f);
    text(s.tinyAt(board.o, NySkin::Plaster), board, 0, 3.85f, .16f, "TENANTS", kGilt * 1.3f, .09f, .10f);
    const char* const who[10] = { "2 DUNN AND PIKE LAW", "3 ATLAS BUTTON CO.", "4 DR. S. WEBB TEETH", "5 EVENING LANTERN", "7 ORBIT PATENTS", "9 MARLOW TEA", "12 SCHOOL OF VOICE", "15 NORTHERN CABLE", "18 A. REYES MAPS", "21 THE CROW'S NEST" };
    for (int i = 0; i < 10; ++i) text(s.tinyAt(board.o, NySkin::Paper), board, 0, 3.6f - .19f * (float)i, .10f, who[i], kPaper, .09f, .10f);
    s.look(board.at(0, 0, 1.2f), kSouth, "Who sits on which floor");

    // Cigars, sweets and the paper itself.
    const Face shop(s.at(80.0f, -25.2f, 0), kNorth);
    s.counter(shop, -2.0f, 2.0f, 1.0f, .6f, kMahogany, kCream);
    s.till(shop.at(1.5f, 1.03f, -.3f), kSouth);
    for (int i = 0; i < 6; ++i) { const float u = -1.7f + .5f * (float)i; slab(s.tinyAt(shop.o, NySkin::Wood), shop, u, u + .42f, 1.03f, 1.12f, -.5f, -.1f, i & 1 ? kPine : kWalnut * 1.6f); s.papers(shop.at(u + .2f, 1.12f, -.3f), .2f * (float)i, 3); }
    const Face rack = south.face(80.0f);
    slab(s.midAt(rack.o, NySkin::Varnished), rack, -2.0f, 2.0f, .9f, 3.0f, 0, .05f, kMahogany * .8f);
    for (int r = 0; r < 4; ++r) {
        slab(s.tinyAt(rack.o, NySkin::Varnished), rack, -2.0f, 2.0f, .95f + .5f * (float)r, .98f + .5f * (float)r, .05f, .3f, kMahogany);
        for (int i = 0; i < 9; ++i) { const float u = -1.8f + .44f * (float)i, tall = .2f + .16f * s.rnd(); const Vec3 col(.12f + .5f * s.rnd(), .10f + .35f * s.rnd(), .08f + .3f * s.rnd()); slab(s.tinyAt(rack.o, NySkin::Plaster), rack, u - .13f, u + .13f, .99f + .5f * (float)r, .99f + tall + .5f * (float)r, .08f, .2f, col); }
    }
    s.sign(rack, 0, 3.25f, .26f, "CIGARS AND PAPERS", kGreenMarble, kGilt);
    s.place(NyUse::Shop, shop.at(0, 0, .6f), kSouth, "Cigars and papers");
    s.solid(77.4f, 77.9f, w0, -25.2f, 0, 1.0f, Surface::Wood);
    bit(s.midAt(s.at(77.7f, -26.8f), NySkin::Varnished), Face(s.at(77.65f, -26.85f), kWest), 0, .5f, 0, 1.6f, .5f, .22f, kMahogany);

    // Two telephone boxes and the shoeshine, on the lane's side.
    for (int i = 0; i < 2; ++i) {
        const Face b = lane.face(f.u(84.0f + 1.35f * (float)i), 0, .05f);
        Mesh& w = s.midAt(b.o, NySkin::Wood);
        for (float q : { -.62f, .62f }) slab(w, b, q - .04f, q + .04f, 0, 2.4f, 0, 1.0f, kMahogany);
        slab(w, b, -.68f, .68f, 2.4f, 2.62f, 0, 1.08f, kMahogany * 1.2f);
        slab(w, b, -.58f, .58f, 0, 2.4f, 0, .03f, kWalnut);
        text(s.tinyAt(b.o, NySkin::GoldLeaf), b, 0, 2.45f, .12f, "TELEPHONE", kGilt, 1.08f, 1.09f);
        bit(s.tinyAt(b.o, NySkin::Enamel), b, 0, 1.45f, .10f, .13f, .2f, .07f, kBlack * 2);
        rod(s.tinyAt(b.o, NySkin::Enamel), b.at(0, 1.4f, .17f), b.at(0, 1.38f, .30f), .02f, .045f, kBlack * 2, 7);
        rod(s.tinyAt(b.o, NySkin::Enamel), b.at(-.19f, 1.36f, .12f), b.at(-.19f, 1.56f, .12f), .045f, .02f, kBlack * 2, 7);
        ball(s.mid.at(b.o).glow, b.at(0, 2.36f, .5f), Vec3(.09f, .05f, .09f), kMilkGlass, 3, 7);
        bit(w, b, 0, .5f, .25f, .5f, .03f, .2f, kWalnut);
    }
    s.solid(83.2f, 86.1f, f.lane(84.6f) - .9f, f.lane(84.6f) + .3f, 0, 2.5f, Surface::Wood);
    const Face shine = lane.face(f.u(89.3f));
    slab(s.midAt(shine.o, NySkin::Varnished), shine, -1.5f, 1.5f, 0, .3f, 0, 1.3f, kWalnut);
    for (float q : { -.7f, .7f }) {
        s.chair(shine.at(q, .3f, .45f), shine.n, kMahogany, kLeather, true);
        for (float e : { -.12f, .12f }) { rod(s.tinyAt(shine.o, NySkin::Bronze), shine.at(q + e, .3f, 1.1f), shine.at(q + e, .52f, 1.1f), .02f, .02f, kBrass, 5); bit(s.tinyAt(shine.o, NySkin::Bronze), shine, q + e, .54f, 1.1f, .05f, .015f, .13f, kBrass); }
    }
    s.sign(shine, 0, 2.15f, .16f, "SHINE", kWalnut, kGilt);
    s.solid(88.0f, 90.6f, f.lane(89.3f) - 1.1f, f.lane(89.3f) + .4f, 0, .8f, Surface::Wood);

    // The narrow end: the founder in bronze under a clock.
    s.plinth(s.at(72.3f, -25.2f, 0), .42f, 1.2f, kGreenMarble);
    s.bust(s.at(72.3f, -25.2f, 1.2f), kEast, .85f, kBronze * 2, 3);
    s.solid(71.8f, 72.8f, -25.7f, -24.7f, 0, 2.0f);
    s.wallClock(s.alongW(a0, kEast).face(-25.2f), 0, 3.6f, .5f, 10.15f, kGilt);
    s.look(s.at(74.0f, -25.2f, 0), kWest, "M. Halloran, who bought a corner nobody wanted");
    s.sofa(s.at(76.0f, w0 + .5f, h), kNorth, .9f, kLeather);
    for (float a : { 74.4f, 99.6f }) s.palm(s.at(a, a < 80 ? w0 + .55f : f.lane(a) - .75f, h), 2.4f, kGreenMarble);
    s.radiator(east, east.k * -13.0f, .02f, .9f);
    s.bench(s.at(105.9f, -13.0f, h), kWest, 1.4f, kLeather);
    s.seat(s.at(105.2f, -13.0f, 0), kWest, "The lobby bench");
    s.framed(east, east.k * -13.0f, 2.9f, 1.3f, .85f, 5);
    for (float a : { 75.6f, 83.0f, 90.4f, 97.8f }) {
        const Vec3 p = s.at(a, .5f * (w0 + f.lane(a)), top);
        s.chandelier(p, 1.35f, .62f, 6, kBrass, false);
        s.lamp(p - kUpY * 1.9f, 130, 12);
    }
    s.lamp(s.at(105.2f, -14.5f, 4.2f), 90, 10);
    s.room("Halloran Building, lobby", a0, a1, w0, f.lane(a1), 0, top, .26f, .7f);
}

// ================================ the newspaper ================================
struct Paper {
    Inner& s;
    Floor f;
    float w0 = kSouthW + .5f;
    explicit Paper(Inner& site) : s(site), f(site, kOffice, .55f) {}

    // Openings on the inside of a storey: the same steps the facade takes.
    std::vector<Open> windows(const Vec3& q0, const Vec3& q1, bool onLane) const {
        std::vector<Open> o;
        const float run = length(q1 - q0);
        const int n = windowsIn(run);
        const float half = std::min(.74f, .31f * run / (float)n);
        for (int k = 0; k < n; ++k) {
            const Vec3 p = lerp(q0, q1, ((float)k + .5f) / (float)n);
            if (p.x < 68.0f) continue;
            o.push_back({ onLane ? Floor::u(p.x) : p.x, kOffice + .85f, kOffice + 3.0f, half, -1 });
        }
        return o;
    }
    void shell() {
        const float a0 = 67.5f, a1 = kEastA - .5f, y = kOffice, top = kOfficeTop - .1f;
        f.sheet(NySkin::Softwood, a0, a1, w0, y + .014f, 3.4f, .42f, kPine * .8f, kPine * .68f, true);
        f.sheet(NySkin::Plaster, a0, a1, w0, top, 6.7f, 7.0f, kPlasterWall, kPlasterWall, false);
        f.beams(a0, a1, w0, top, 6.7f, .38f, .16f, kPaintGreen * 1.2f, NySkin::Metal);
        const std::vector<Vec3> p = outlineOf(0);
        const std::vector<Open> southHoles = windows(p.back(), p[0], false), laneHoles = windows(p[7], p[8], true);
        const Wall south = s.alongA(w0, kNorth), lane = f.laneWall(), east = s.alongW(a1, kWest);
        s.wall(NySkin::Plaster, south, a0, a1, y, top, southHoles, .2f, kPlasterWall);
        s.wall(NySkin::Plaster, lane, f.u(a0), f.u(a1), y, top, laneHoles, .25f, kPlasterWall);
        s.wall(NySkin::Plaster, east, w0, f.lane(a1), y, top, {}, 0, kPlasterWall);
        s.wall(NySkin::Plaster, s.alongW(a0, kEast), w0, f.lane(a0), y, top, {}, 0, kPlasterWall);
        s.strip(NySkin::Wood, south, a0, a1, y, y + .82f, .03f, kPaintGreen, {});
        s.strip(NySkin::Wood, lane, f.u(a0), f.u(a1), y, y + .82f, .03f, kPaintGreen, {});
        for (const Open& o : southHoles) sash(south.face(o.u), o.w);
        for (const Open& o : laneHoles) sash(lane.face(o.u), o.w);
        // Columns of the steel frame down the middle, in green paint with a bolted foot.
        for (float a : { 80.9f, 94.3f, 107.7f }) {
            const float w = .5f * (w0 + f.lane(a));
            const Vec3 c = s.at(a, w, y);
            rod(s.fineAt(c, NySkin::Metal), c, c + kUpY * (top - y), .16f, .16f, kPaintGreen * 1.3f, 8);
            lathe(s.midAt(c, NySkin::Metal), c, { { .27f, 0 }, { .27f, .06f }, { .19f, .1f }, { .17f, .3f } }, kPaintGreen, 8);
            s.solid(a - .17f, a + .17f, w - .17f, w + .17f, y, top, Surface::Metal);
        }
    }
    void sash(const Face& g, float w) {                        // frame, blind drawn down to a different height
        Mesh& m = s.midAt(g.o, NySkin::Wood);
        const float y0 = kOffice + .85f, y1 = kOffice + 3.0f;
        surround(m, g, Open{ 0, y0 - g.o.y, y1 - g.o.y, w, -1 }, 0, .09f, 0, .05f, kPaintGreen * 1.3f);
        slab(m, g, -w - .12f, w + .12f, y0 - .06f - g.o.y, y0 - g.o.y, 0, .16f, kPaintGreen * 1.3f);
        slab(m, g, -w, w, .5f * (y0 + y1) - .025f - g.o.y, .5f * (y0 + y1) + .025f - g.o.y, -.16f, -.1f, kPaintGreen * 1.3f);
        const float drop = .2f + .9f * s.rnd();
        slab(s.tinyAt(g.o, NySkin::Plaster), g, -w, w, y1 - drop - g.o.y, y1 - g.o.y, -.08f, -.06f, Vec3(.42f, .36f, .22f));
    }

    void station(const Vec3& p, const Vec3& dir, int i) {      // somebody's desk; they have gone for coffee
        s.desk(p, dir, .72f, i % 3 ? kWalnut * 1.6f : kPine * .8f, false);
        const Face g(p, dir);
        s.typewriter(g.at(-.05f, .78f, -.05f), -dir);
        s.papers(g.at(.45f, .78f, -.05f), .4f * (float)i, 2 + i % 3);
        if (i % 2) s.telephone(g.at(-.52f, .78f, .15f), -dir); else s.books(g.at(-.52f, .78f, .1f), dir, 2 + i % 2);
        if (i % 4 == 1) s.deskLamp(g.at(.55f, .78f, .22f), -dir, kLeatherGreen * 2);
        s.chair(g.at(.1f * (float)(i % 3 - 1), 0, -.75f), normalize(dir + rightOfDir(dir) * (.25f * (float)(i % 3 - 1))), kWalnut * 1.4f, kLeather, i % 3 == 0);
        if (i % 3 == 0) { lathe(s.tinyAt(p, NySkin::Metal), g.at(.95f, 0, -.35f), { { .11f, 0 }, { .15f, .34f }, { .13f, .34f }, { 0, .2f } }, kSteelGrey * .8f, 8); }
    }
    void cityRoom() {
        // Pairs of desks nose to nose, in three rows that get longer with the room.
        int i = 0;
        const float y = kOffice;
        struct Row { float w, a0, a1; };
        for (const Row& r : { Row{ -25.8f, 77.0f, 99.0f }, Row{ -20.9f, 84.4f, 98.0f }, Row{ -16.2f, 95.6f, 98.6f } }) {
            for (float a = r.a0; a < r.a1; a += 3.35f) {
                if (std::fabs(a - 80.9f) < .9f && std::fabs(r.w + 23.0f) < 1.2f) continue;
                station(s.at(a, r.w - .39f, y), kNorth, i++);
                station(s.at(a, r.w + .39f, y), kSouth, i++);
                s.solid(a - .74f, a + .74f, r.w - .76f, r.w + .76f, y, y + .78f, Surface::Wood);
            }
        }
        for (float a = 77.0f; a < 100; a += 6.7f) { s.pendant(s.at(a, -25.8f, kOfficeTop - .1f), 1.1f, .17f, kPaintGreen); s.lamp(s.at(a, -25.8f, kOffice + 2.3f), 90, 10); }
        for (float a : { 87.0f, 95.6f }) { s.pendant(s.at(a, -20.9f, kOfficeTop - .1f), 1.1f, .17f, kPaintGreen); s.lamp(s.at(a, -20.9f, kOffice + 2.3f), 90, 10); }
        s.seat(s.at(82.0f, -23.6f, y), kEast, "A reporter's chair");
        // The copy desk: a horseshoe with one chair inside it, for the man with the pencil.
        const Vec3 c = s.at(91.5f, -16.6f, y);
        for (int k = 0; k < 7; ++k) {
            const float t = PI * (-.5f + ((float)k + .5f) / 7.0f) - .3f * PI;
            const Vec3 d = turned(t);
            const Face g(c + d * 1.55f, d);
            bit(s.midAt(c, NySkin::Varnished), g, 0, .74f, 0, .38f, .03f, .34f, kWalnut * 1.7f);
            bit(s.midAt(c, NySkin::Varnished), g, 0, .36f, -.1f, .30f, .36f, .03f, kWalnut);
            s.papers(g.at(.05f, .77f, 0), t, 3);
            if (k % 2 == 0) s.chair(g.at(0, 0, .75f), -d, kWalnut * 1.4f, kLeather);
        }
        s.chair(c, turned(-.3f * PI), kMahogany, kLeather, true);
        s.out.solid(c + kUpY * .39f, Vec3(1.6f, .39f, 1.5f), Surface::Wood);
        s.pendant(c + kUpY * 3.8f, 1.0f, .22f, kPaintGreen);
    }
    void editor() {                                            // a glass box in the south-east corner
        const float a0 = 111.6f, w1 = -21.2f, y = kOffice, top = kOfficeTop - .1f, d0 = -24.6f, d1 = -23.2f;
        auto glassWall = [&](const Face& g, float u0, float u1) {
            Mesh& m = s.midAt(g.at(.5f * (u0 + u1), 0), NySkin::Wood);
            slab(m, g, u0, u1, 0, 1.0f, -.05f, .05f, kMahogany);
            slab(m, Face(g.o, -g.n), -u1, -u0, 0, 1.0f, .0f, .05f, kMahogany);
            for (float v : { 1.0f, 2.35f, top - y - .1f }) block(m, g.at(.5f * (u0 + u1), v), g.u * (.5f * (u1 - u0)), kUpY * .05f, g.n * .06f, kMahogany * 1.2f);
            const int n = std::max(1, (int)std::lround((u1 - u0) / .9f));
            for (int i = 0; i <= n; ++i) block(m, g.at(lerpf(u0, u1, (float)i / (float)n), .5f * (top - y)), g.u * .035f, kUpY * (.5f * (top - y)), g.n * .045f, kMahogany * 1.2f);
        };
        const Face west(s.at(a0, 0, y), kWest), north(s.at(0, w1, y), kNorth);     // u: west -w, north -a
        glassWall(west, -w1, -d1);
        glassWall(west, -d0, -w0);
        block(s.midAt(west.at(-d0, 2.4f), NySkin::Varnished), west.at(-.5f * (d0 + d1), 2.9f), Vec3(0, 0, .5f * (d1 - d0)), kUpY * .6f, kEast * .04f, kMahogany);
        glassWall(north, -(kEastA - .5f), -a0);
        text(s.tinyAt(west.o, NySkin::GoldLeaf), west, -.5f * (d0 + d1), 2.75f, .26f, "EDITOR", kGilt * 1.2f, .05f, .06f);
        s.solid(a0 - .06f, a0 + .06f, d1, w1, y, top, Surface::Glass);
        s.solid(a0 - .06f, a0 + .06f, w0, d0, y, top, Surface::Glass);
        s.solid(a0, kEastA - .5f, w1 - .06f, w1 + .06f, y, top, Surface::Glass);
        s.carpet(113.0f, 120.6f, -27.6f, -22.2f, y + .02f, Vec3(.20f, .07f, .05f), Vec3(.42f, .32f, .14f));
        const Vec3 d = s.at(117.4f, -25.0f, y);
        s.desk(d, kWest, 1.05f, kMahogany * 1.2f);
        const Face g(d, kWest);
        s.telephone(g.at(-.8f, .78f, -.1f), kEast); s.telephone(g.at(-.6f, .78f, .1f), kEast);
        s.papers(g.at(.1f, .78f, 0), .2f, 5); s.deskLamp(g.at(.75f, .78f, .1f), kEast, kLeatherGreen * 2);
        s.chair(g.at(0, 0, -.95f), kWest, kMahogany, kLeather, true);
        for (float q : { -.7f, .7f }) s.chair(g.at(q, 0, 1.3f), kEast, kMahogany, kLeather, true);
        const Wall east = s.alongW(kEastA - .5f, kWest);
        s.framed(east.face(-25.0f, y), 0, 2.2f, .7f, .9f, 2);
        s.bookcase(east.face(-22.5f, y), -.9f, .9f, 0, 2.7f, kMahogany);
        s.solid(east.face(-22.5f, y), -.9f, .9f, 0, 2.7f, 0, .34f, Surface::Wood);
        s.sofa(s.at(114.5f, w0 + .5f, y), kNorth, .95f, kLeather);
        s.pendant(s.at(116.5f, -24.8f, top), .9f, .2f, kBrass);
        s.lamp(s.at(115.6f, -24.8f, y + 2.6f), 110, 9);
        s.look(s.at(115.0f, -24.9f, y), kEast, "Tomorrow's front page, with a hole in it");
    }
    void morgue() {                                            // clippings: forty years of the city in drawers
        const Wall east = s.alongW(kEastA - .5f, kWest);
        const float y = kOffice;
        for (int i = 0; i < 13; ++i) s.cabinet(east.face(-20.4f + .5f * (float)i, y), 0, 5, kPaintGreen * (1.0f + .12f * (float)(i % 3)));
        s.solid(kEastA - 1.1f, kEastA - .5f, -20.7f, -14.1f, y, y + 1.7f, Surface::Metal);
        for (int r = 0; r < 2; ++r) {
            const Face g(s.at(116.6f, -17.6f + 3.4f * (float)r, y), r ? kNorth : kSouth), back(g.at(0, 0), -g.n);
            for (int i = 0; i < 7; ++i) { s.cabinet(g, -1.5f + .5f * (float)i, 4, kPaintGreen * 1.1f); s.cabinet(back, -1.5f + .5f * (float)i, 4, kPaintGreen * .95f); }
            s.solid(g, -1.75f, 1.75f, 0, 1.4f, -.58f, .58f, Surface::Metal);
        }
        for (int i = 0; i < 5; ++i) s.books(s.at(115.4f + .55f * (float)i, -17.5f + (float)(i % 2) * 3.4f, y + 1.38f), kNorth, 3 + i % 3);
        s.sign(Face(s.at(116.6f, -10.0f, y), kSouth), 0, 2.5f, .22f, "CLIPPINGS", kPaintGreen, kPaper);
        s.table(s.at(112.6f, -12.6f, y), kEast, .9f, .5f, .78f, kPine);
        s.papers(s.at(112.6f, -12.8f, y + .78f), .4f, 5);
        s.stool(s.at(111.6f, -12.6f, y), .5f, kLeather);
        s.pendant(s.at(114.0f, -14.8f, kOfficeTop - .1f), 1.0f, .18f, kPaintGreen);
        s.lamp(s.at(113.6f, -14.8f, y + 2.5f), 110, 11);
        s.look(s.at(118.9f, -15.9f, y), kEast, "Fires, 1901 to 1919");
    }
    void wire() {                                              // teleprinters and the tubes that carry copy downstairs
        const float y = kOffice;
        const Wall lane = f.laneWall();
        for (int i = 0; i < 4; ++i) {
            const Face g = lane.face(f.u(103.0f + 1.25f * (float)i), y, .45f);
            Mesh& m = s.midAt(g.o, NySkin::Metal);
            bit(m, g, 0, .45f, 0, .34f, .45f, .28f, kSteelGrey * .7f);
            bit(m, g, 0, 1.0f, -.04f, .30f, .12f, .22f, kBlack * 2.5f);
            rod(s.tinyAt(g.o, NySkin::Paper), g.at(-.2f, 1.2f, -.12f), g.at(.2f, 1.2f, -.12f), .07f, .07f, kPaper, 8);
            const Vec3 a = g.at(-.17f, 1.12f, .1f), b = g.at(.17f, 1.12f, .1f), dn = kUpY * -.55f + g.n * .22f;
            quad(s.tinyAt(g.o, NySkin::Paper), b, a, a + dn, b + dn, kPaper); quad(s.tinyAt(g.o, NySkin::Paper), a, b, b + dn, a + dn, kPaper);
        }
        s.solid(102.5f, 107.3f, f.lane(104.9f) - 1.35f, f.lane(104.9f) + .3f, y, y + 1.1f, Surface::Metal);
        const float top = kOfficeTop - .55f;
        for (int i = 0; i < 3; ++i) {
            const float a = 88.2f + .22f * (float)i;
            bent(s.midAt(s.at(a, -15.2f), NySkin::Bronze), { s.at(a, -15.2f, y + 1.0f), s.at(a, -15.2f, top - .3f - .1f * (float)i), s.at(a + .25f, -15.2f, top - .1f * (float)i), s.at(kCarA + 2.0f, -15.2f, top - .1f * (float)i) }, .045f, kBrass, 6);
            lathe(s.tinyAt(s.at(a, -15.2f), NySkin::Bronze), s.at(a, -15.2f, y + .85f), { { .05f, 0 }, { .08f, .05f }, { .08f, .15f }, { .045f, .2f } }, kBrass, 8);
        }
        const char* const city[4] = { "HERE", "LONDON", "TOKYO", "CAIRO" };
        const float hour[4] = { 10.15f, 3.15f, 12.15f, 5.15f };
        const Wall end = s.alongW(kCarA + 1.6f, kWest);
        slab(s.midAt(end.on(-22.15f, y), NySkin::Wood), end.face(-22.15f, y), -3.2f, 3.2f, 0, 3.9f, -.05f, 0, kPlasterWall * .9f);
        slab(s.midAt(end.on(-22.15f, y), NySkin::Wood), Face(end.on(-22.15f, y, -.1f), kEast), -3.2f, 3.2f, 0, 3.9f, -.05f, 0, kPlasterWall * .9f);
        s.solid(kCarA + 1.55f, kCarA + 1.7f, -25.35f, -18.95f, y, y + 3.8f);
        const Face late(end.on(-22.15f, y, -.1f), kEast);
        for (int i = 0; i < 4; ++i) { const float u = -2.3f + 1.53f * (float)i; s.wallClock(late, u, 2.7f, .34f, hour[i], kBlack * 2); s.sign(late, u, 2.1f, .13f, city[i], kPaintGreen, kPaper, .02f); }
        for (int i = 0; i < 6; ++i) {                          // old front pages under them
            const float u = -2.4f + .96f * (float)i;
            slab(s.tinyAt(late.o, NySkin::Paper), late, u - .36f, u + .36f, .85f, 1.85f, 0, .012f, kPaper);
            text(s.tinyAt(late.o, NySkin::Enamel), late, u, 1.70f, .09f, "LANTERN", kBlack, .012f, .016f);
            panel(s.tinyAt(late.o, NySkin::Metal), late, u - .3f, u + (i % 2 ? .3f : 0.0f), 1.25f, 1.6f, .016f, Vec3(.24f, .23f, .21f));
            for (int k = 0; k < 6; ++k) panel(s.tinyAt(late.o, NySkin::Metal), late, u - .3f, u + .3f - .08f * (float)(k % 3), .92f + .05f * (float)k, .94f + .05f * (float)k, .016f, Vec3(.24f, .23f, .21f));
        }
        s.look(late.at(0, 0, 1.3f), kWest, "Front pages: BRIDGE OPENS. HARBOUR FROZEN.");
    }
    void prow() {                                              // where the walls nearly meet: the best view in the house
        const float y = kOffice;
        s.sofa(s.at(69.2f, w0 + 2.0f, y), kEast, .8f, kLeatherGreen * 1.6f);
        s.roundTable(s.at(71.3f, -27.0f, y), .42f, kCream);
        s.books(s.at(71.3f, -27.0f, y + .76f), kEast, 3);
        s.palm(s.at(74.2f, w0 + .45f, y), 1.9f, kPaintGreen);
        const Wall w = s.alongW(67.5f, kEast);
        s.sign(w.face(-26.3f, y), 0, 2.6f, .2f, "EVENING LANTERN", kPaintGreen, kGilt);
        s.framed(w.face(-26.3f, y), 0, 1.75f, .7f, .5f, 0);
        s.lamp(s.at(72.0f, -26.0f, y + 2.6f), 80, 8);
        s.pendant(s.at(72.6f, -26.0f, kOfficeTop - .1f), .9f, .16f, kBrass);
    }
};
void newspaper(Inner& s) {
    Paper p(s);
    p.shell(); p.cityRoom(); p.editor(); p.morgue(); p.wire(); p.prow();
    for (int i = 0; i < 2; ++i) p.f.cage(i, kOfficeTop - .1f, true);
    s.lift(p.f.car(0, kOffice), kWest, p.f.car(0, 0), "Lift down to the lobby");
    s.lift(p.f.car(1, kOffice), kWest, p.f.car(0, kRoof), "Lift up to the roof");
    s.lamp(s.at(100.4f, -22.2f, kOffice + 2.9f), 80, 9);
    s.room("The Evening Lantern", 67.5f, kEastA - .5f, kSouthW + .5f, p.f.lane(kEastA - .5f), kOffice, kOfficeTop, .40f, .8f);
}

// =================================== the roof ==================================
void roof(Inner& s) {
    const float y = kRoof, in = kAtticIn + .32f, w0 = kSouthW + in, top = kRoof + 3.35f, a0 = kBarA0 + .02f, a1 = kBarA1 - .02f;
    Floor f(s, y, in);
    const std::vector<Vec3> p = outlineOf(kAtticIn, 1.2f, 4);
    const float ds = atticDoor(true), dl = atticDoor(false);
    auto holes = [&](const Vec3& q0, const Vec3& q1, float door, bool onLane) {
        std::vector<Open> o;
        const float run = length(q1 - q0);
        const int n = windowsIn(run);
        const float half = std::min(.8f, .31f * run / (float)n);
        for (int k = 0; k < n; ++k) {
            const float a = lerpf(q0.x, q1.x, ((float)k + .5f) / (float)n);
            if (a < a0 + 1 || a > a1 - 1) continue;
            o.push_back({ onLane ? Floor::u(a) : a, y + (std::fabs(a - door) < .3f ? 0 : .7f), y + 2.4f, half, -1 });
        }
        return o;
    };
    const std::vector<Open> hs = holes(p.back(), p[0], ds, false), hl = holes(p[7], p[8], dl, true);
    const Wall south = s.alongA(w0, kNorth), lane = f.laneWall(), east = s.alongW(a1, kWest), west = s.alongW(a0, kEast);
    const Vec3 dusk(.10f, .13f, .20f), ivory(.60f, .56f, .47f);
    f.sheet(NySkin::Varnished, a0, a1, w0, y + .02f, 2.9f, .8f, kWalnut * 1.5f, kWalnut * 2.0f, true);
    f.sheet(NySkin::Plaster, a0, a1, w0, top, 7.2f, 6.0f, dusk, dusk, false);
    f.beams(a0, a1, w0, top, 4.85f, .26f, .11f, kGilt * .6f, NySkin::Wood);
    s.wall(NySkin::Plaster, south, a0, a1, y, top, hs, .12f, ivory);
    s.wall(NySkin::Plaster, lane, f.u(a0), f.u(a1), y, top, hl, .12f, ivory);
    s.wall(NySkin::Varnished, east, w0, f.lane(a1), y, top, {}, 0, kMahogany);
    s.wall(NySkin::Varnished, west, w0, f.lane(a0), y, top, {}, 0, kMahogany);
    std::vector<Open> gapS, gapL;
    for (const Open& o : hs) if (o.y0 < y + .1f) gapS.push_back(o);
    for (const Open& o : hl) if (o.y0 < y + .1f) gapL.push_back(o);
    s.dado(NySkin::Varnished, south, a0, a1, y, y + .68f, 1.45f, kMahogany, gapS);
    s.dado(NySkin::Varnished, lane, f.u(a0), f.u(a1), y, y + .68f, 1.45f, kMahogany, gapL);
    for (const Open& o : hs) surround(s.midAt(south.on(o.u, y), NySkin::Varnished), south, Open{ south.k * o.u, o.y0, o.spring, o.w, -1 }, 0, .1f, 0, .06f, kMahogany * 1.4f);
    for (const Open& o : hl) surround(s.midAt(lane.on(o.u, y), NySkin::Varnished), lane, Open{ lane.k * o.u, o.y0, o.spring, o.w, -1 }, 0, .1f, 0, .06f, kMahogany * 1.4f);

    // The bar along the east wall, bottles before a mirror.
    const Face b(s.at(105.0f, -17.2f, y), kWest);
    s.counter(b, -.6f, 4.8f, 1.08f, .6f, kMahogany, kBlack * 3);
    rod(s.tinyAt(b.o, NySkin::Bronze), b.at(-.6f, .2f, .16f), b.at(4.8f, .2f, .16f), .022f, .022f, kBrass, 6);
    for (int i = 0; i < 6; ++i) s.stool(b.at(-.2f + .92f * (float)i, 0, .5f), .74f, kLeather);
    const Face shelf = east.face(-19.3f, y);
    slab(s.midAt(shelf.o, NySkin::Metal), shelf, -2.6f, 2.6f, 1.1f, 2.7f, 0, .03f, Vec3(.34f, .39f, .42f));
    surround(s.midAt(shelf.o, NySkin::Varnished), shelf, Open{ 0, 1.1f, 2.7f, 2.6f, -1 }, 0, .16f, 0, .12f, kMahogany * 1.5f);
    const Vec3 glass[5] = { { .30f, .14f, .03f }, { .05f, .20f, .09f }, { .42f, .30f, .08f }, { .34f, .05f, .05f }, { .32f, .38f, .38f } };
    for (int r = 0; r < 3; ++r) {
        slab(s.midAt(shelf.o, NySkin::Varnished), shelf, -2.6f, 2.6f, 1.1f + .5f * (float)r, 1.13f + .5f * (float)r, .03f, .26f, kMahogany);
        for (int i = 0; i < 24; ++i) {
            const float u = -2.45f + .21f * (float)i + .04f * s.rnd(), tall = .20f + .12f * s.rnd();
            lathe(s.tinyAt(shelf.o, NySkin::Metal), shelf.at(u, 1.13f + .5f * (float)r, .15f), { { .04f, 0 }, { .042f, .62f * tall }, { .015f, .75f * tall }, { .015f, tall } }, glass[(i * 3 + r) % 5], 5);
        }
    }
    s.solid(shelf, -2.6f, 2.6f, 0, 1.1f, 0, .28f, Surface::Wood);
    slab(s.midAt(shelf.o, NySkin::Varnished), shelf, -2.6f, 2.6f, 0, 1.1f, 0, .28f, kMahogany * .8f);
    s.till(b.at(3.9f, 1.09f, -.3f), kEast);
    s.sign(shelf, 0, 2.92f, .2f, "THE CROW'S NEST", kMahogany, kGilt);
    s.place(NyUse::Shop, b.at(2.0f, 0, 1.0f), kEast, "The Crow's Nest bar");

    // A piano for whoever can play, a floor to dance on, tables by the windows.
    const Face piano(s.at(80.6f, -22.6f, y), kEast);
    Mesh& w = s.midAt(piano.o, NySkin::Wood);
    bit(w, piano, 0, .62f, -.25f, .74f, .62f, .24f, kBlack * 2);
    bit(w, piano, 0, .70f, .12f, .74f, .06f, .18f, kBlack * 2);
    bit(s.tinyAt(piano.o, NySkin::Paper), piano, 0, .775f, .16f, .66f, .012f, .1f, kPaper);
    for (int i = 0; i < 30; ++i) if (i % 7 != 2 && i % 7 != 6) bit(s.tinyAt(piano.o, NySkin::Moulded), piano, -.64f + .043f * (float)i, .80f, .11f, .009f, .012f, .055f, kBlack);
    for (float q : { -.68f, .68f }) beam(w, piano.at(q, 0, .24f), piano.at(q, .66f, .24f), .035f, kBlack * 2);
    s.papers(piano.at(0, 1.25f, -.2f), 1.57f, 2); s.candle(piano.at(.5f, 1.24f, -.2f), .2f);
    s.stool(piano.at(0, 0, .85f), .5f, kLeather);
    s.solid(piano, -.75f, .75f, 0, 1.24f, -.5f, .3f, Surface::Wood);
    s.seat(piano.at(0, 0, 1.35f), kWest, "The piano stool");
    s.carpet(88.5f, 96.0f, -22.6f, -18.6f, y + .02f, Vec3(.10f, .13f, .24f), kGilt * .8f);
    int n = 0;
    for (const P2& t : { P2{ 83.6f, -23.6f }, P2{ 90.4f, -24.0f }, P2{ 94.6f, -24.0f }, P2{ 98.4f, -24.0f }, P2{ 87.2f, -20.4f }, P2{ 97.2f, -16.8f }, P2{ 101.0f, -14.6f } }) {
        const Vec3 c = s.at(t.x, t.y, y);
        s.roundTable(c, .42f, ivory);
        s.candle(c + kUpY * .755f, .10f, .025f);
        for (int k = 0; k < 2 + n % 2; ++k) { const Vec3 d = turned(.7f * (float)n + TWO_PI * (float)k / (float)(2 + n % 2)); s.chair(c + d * .72f, -d, kBlack * 3, kLeatherGreen * 1.8f); }
        ++n;
    }
    for (int i = 0; i < 2; ++i) f.cage(i, top, true);
    s.lift(f.car(0, y), kWest, f.car(1, kOffice), "Lift down to the fifth floor");
    s.lift(f.car(1, y), kWest, f.car(1, 0), "Lift down to the lobby");
    s.framed(west.face(-23.2f, y), 0, 1.9f, .8f, .55f, 9);
    for (float a : { 82.0f, 89.5f, 97.0f }) { const Vec3 c = s.at(a, .5f * (w0 + f.lane(a)), top); s.chandelier(c, .9f, .42f, 5, kBrass, false); s.lamp(c - kUpY * 1.4f, 85, 9); }
    s.lamp(b.at(2.0f, 2.6f, .6f), 70, 8);
    s.room("The Crow's Nest, roof bar", a0, a1, w0, f.lane(a1), y, top + .1f, .38f, .7f);
}

void terrace(Inner& s) {
    const float y = kRoof;
    // Inner side of the balustrade, which the facade draws for the street only.
    std::vector<Vec3> p = outlineOf(.12f);
    for (Vec3& q : p) q = s.at(q.x, q.z);
    const std::vector<Vec3> back = outlineOf(kAtticIn, 1.2f, 4);
    const Vec3 terra(.60f, .51f, .38f);
    for (size_t i = 0; i < p.size(); ++i) {
        const Vec3 a = p[i], b = p[(i + 1) % p.size()];
        const float run = length(b - a);
        const Face f = Face::between(b, a);
        const int n = std::max(1, (int)std::lround(run / 11.0f));
        for (int k = 0; k < n; ++k) {
            const float u0 = run * (float)k / (float)n, u1 = run * (float)(k + 1) / (float)n;
            Mesh& m = s.fineAt(f.at(.5f * (u0 + u1), 0), NySkin::Stone);
            slab(m, f, u0, u1, y, y + .28f, 0, .06f, terra * .85f);
            slab(m, f, u0, u1, y + 1.05f, y + 1.24f, -.1f, .08f, terra);
            blocks(m, f, u0, u1, y + .28f, y + 1.05f, -.06f, .03f, .24f, .6f, terra * .95f);
        }
    }
    // Duckboards along the walk on both sides; the lane's follow the wall.
    auto mats = [&](const Vec3& q0, const Vec3& q1, float from, float to) {
        const Face f = Face::between(q0, q1);
        const float run = length(q1 - q0);
        for (float u = from; u < std::min(to, run); u += .5f) facing(s.midAt(f.at(u, 0), NySkin::Softwood), kUpY, f.at(u, y + .03f, .9f), f.at(u + .42f, y + .03f, .9f), f.at(u + .42f, y + .03f, 2.3f), f.at(u, y + .03f, 2.3f), kPine * (.8f + .1f * (float)((int)(u * 2) % 3)));
    };
    auto in = [&](const Vec3& q) { return s.at(q.x, q.z); };
    mats(in(back.back()), in(back[0]), 2, 60);
    mats(in(back[7]), in(back[8]), 2, 60);
    const float w = kSouthW + 1.0f;
    for (float a : { 78.0f, 99.0f, 111.0f }) { s.bench(s.at(a, kSouthW + 2.95f, y), kSouth, .9f, kPine, true); s.seat(s.at(a, kSouthW + 2.2f, y), kSouth, "A bench over the avenue"); }
    for (float a : { 74.0f, 83.0f, 91.5f, 95.0f, 104.5f, 115.0f }) {
        const Vec3 c = s.at(a, w - .1f, y);
        sweep(s.midAt(c, NySkin::Softwood), rect(c - Vec3(.6f, 0, .3f), c + Vec3(.6f, 0, .3f)), true, y, { { 0, 0 }, { .06f, .5f }, { -.06f, .5f }, { -.06f, .42f } }, kPine * .7f);
        for (int i = 0; i < 5; ++i) ball(s.midAt(c, NySkin::Grass), c + Vec3(-.45f + .22f * (float)i, .55f + .1f * (float)(i % 2), 0), Vec3(.2f, .24f, .24f), Vec3(.16f, .30f, .11f) * (.8f + .4f * s.rnd()), 3, 6);
        s.solid(a - .66f, a + .66f, w - .46f, w + .26f, y, y + .6f, Surface::Wood);
    }
    // A coin telescope at the prow and one over the lane.
    const auto scope = [&](const Vec3& c, const Vec3& d) {
        Mesh& m = s.midAt(c, NySkin::Metal);
        lathe(m, c, { { .22f, 0 }, { .2f, .06f }, { .07f, .12f }, { .06f, 1.0f }, { .1f, 1.1f } }, kSteelGrey, 8);
        ball(m, c + kUpY * 1.3f, Vec3(.2f, .2f, .2f), kSteelGrey * 1.2f, 6, 9);
        rod(m, c + kUpY * 1.3f - d * .1f, c + kUpY * 1.24f + d * .42f, .1f, .13f, kSteelGrey, 9);
        s.out.solid(c + kUpY * .75f, Vec3(.2f, .75f, .2f), Surface::Metal);
    };
    scope(s.at(69.3f, -26.6f, y), kWest);
    s.look(s.at(70.3f, -26.6f, y), kWest, "The telescope: up the avenue, a dime a look");
    const float la = 110.0f;
    scope(s.at(la, laneW(la, 1.0f), y), kNorth);
    s.look(s.at(la + .4f, laneW(la, 2.0f), y), kNorth, "The telescope: the park and the river");
    // Lamps on strings from the attic to the balustrade.
    for (float a = 80.0f; a < 118; a += 6.0f) {
        const Vec3 c0 = s.at(a, kSouthW + kAtticIn, y + 3.2f), c1 = s.at(a + 3.0f, kSouthW + .1f, y + 2.6f), c2 = s.at(a + 6.0f, kSouthW + kAtticIn, y + 3.2f);
        rod(s.midAt(c1, NySkin::Ironwork), s.at(a + 3.0f, kSouthW + .1f, y + 1.1f), c1, .02f, .02f, kIron, 5);
        for (const Vec3& e : { c0, c2 }) for (int k = 0; k < 6; ++k) {
            const float t = (float)k / 6.0f, t1 = (float)(k + 1) / 6.0f;
            const Vec3 q0 = lerp(e, c1, t) - kUpY * (1.2f * t * (1 - t)), q1 = lerp(e, c1, t1) - kUpY * (1.2f * t1 * (1 - t1));
            beam(s.tinyAt(q0, NySkin::Enamel), q0, q1, .008f, kBlack);
            if (k) ball(s.mid.at(c1).glow, q0 - kUpY * .06f, Vec3(.045f, .06f, .045f), kFlame, 3, 5);
        }
    }
    s.lamp(s.at(86.5f, kSouthW + 1.9f, y + 2.7f), 90, 12);
    s.lamp(s.at(104.0f, kSouthW + 1.9f, y + 2.7f), 90, 12);
    s.lamp(s.at(100.0f, laneW(100.0f, 1.9f), y + 2.7f), 90, 12);
}
} // namespace

void wedgeRooms(const NewYork& city, NyDetail& out) {
    // Each storey keeps patches of its own: from the lobby nobody sees the roof.
    { Inner s(city, NySite::Wedge, out, 70, 45, 28); lobby(s); s.done(); }
    { Inner s(city, NySite::Wedge, out, 75, 45, 26); newspaper(s); s.done(); }
    { Inner s(city, NySite::Wedge, out, 75, 45, 28); roof(s); terrace(s); s.done(); }
}

} // namespace nyb
} // namespace pm
