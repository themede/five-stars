// The Ashgrove Museum of Art from inside. Ground floor: great hall under three domes,
// a stair up its axis, a court of sculpture lit from the roof, arms to the south of
// it and the river kingdom to the north, a shop, a room of pots. Upstairs six rooms of
// pictures in a ring round the court. Behind, and four metres lower, the glass hall.
#include "NyHallsB.h"
#include "NyHallsBParts.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyb {
using namespace nymesh;
using namespace gallery;

namespace {
const Vec3 kStone(.60f, .56f, .47f), kStoneDim(.50f, .46f, .38f), kPale(.66f, .63f, .55f), kSlabA(.56f, .52f, .44f), kSlabB(.36f, .33f, .29f), kRedStone(.34f, .14f, .10f);
constexpr float kRoofUnder = 17.0f, kGroundTop = 10.65f, kRoomTop = 15.4f, kWing0 = 11.9f;
const Vec3 kPartCol[4] = { { .55f, .50f, .40f }, { .24f, .32f, .34f }, { .28f, .10f, .08f }, { .52f, .42f, .27f } };      // shop, pots, arms, river
const Vec3 kWallCol[6] = { { .30f, .07f, .07f }, { .10f, .20f, .17f }, { .56f, .53f, .46f }, { .10f, .14f, .27f }, { .40f, .30f, .13f }, { .24f, .12f, .20f } };

struct Halls {
    Inner& s;
    NySkin S = NySkin::Stone;

    void greatHall() {
        const float a0 = kInHallA0, a1 = kInHallA1, w = kInHallW, top = 21.5f;
        s.tiles(NySkin::Terrazzo, a0 - 1.4f, a1, -w, w, kFloor + .014f, 1.85f, kSlabA, kSlabA * .82f);
        for (int i = 0; i < 3; ++i) {                        // a wheel of red and black under each dome
            const Vec3 c = s.at(35.0f + 1.0f + 11.5f * (float)i, 0, kFloor + .03f);
            if (i == 1) continue;
            annulus(s.midAt(c, S), c, 1.9f, 2.4f, kRedStone, kRedStone, 28);
            annulus(s.midAt(c, S), c, .6f, 1.9f, kSlabB, kPale, 28);
            annulus(s.midAt(c, S), c, 0, .6f, kGilt * .8f, kGilt * .8f, 16);
        }
        // Behind the facade: the same three arches from within.
        const Wall west = s.alongW(a0, kEast);
        std::vector<Open> front;
        for (int i = -1; i <= 1; ++i) front.push_back({ kArchStep * (float)i, kFloor, kArchSpring, kArchHalf, 0 });
        s.wall(S, west, -w, w, kFloor, top, front, .28f, kStone, 8);
        for (const Open& o : front) surround(s.midAt(west.on(o.u, 9), S), west.face(o.u), Open{ 0, kFloor, kArchSpring, kArchHalf, 0 }, .06f, .5f, 0, .16f, kPale, 8);
        // East: a wide arch to the stair, a lower one either side.
        const Wall east = s.alongW(a1, kWest);
        const std::vector<Open> ways{ { 0, kFloor, 13.0f, 4.5f, 0 }, { -8.0f, kFloor, 8.2f, 1.9f, 0 }, { 8.0f, kFloor, 8.2f, 1.9f, 0 } };
        s.partition(S, east, .6f, -w, w, kFloor, top, ways, kStone, kStoneDim, 8);
        for (const Open& o : ways) surround(s.midAt(east.on(o.u, 9), S), east.face(o.u), Open{ 0, o.y0, o.spring, o.w, 0 }, .06f, .42f, 0, .15f, kPale, 8);
        for (float q : { -1.0f, 1.0f }) {
            const Wall side = s.alongA(q * w, q > 0 ? kSouth : kNorth);
            const std::vector<Open> holes{ { 40.5f, kFloor, 7.6f, 1.7f, 0 }, { 53.9f, kFloor, 7.6f, 1.7f, 0 } };
            s.partition(S, side, .7f, a0, a1, kFloor, kGroundTop, holes, kStone, kPartCol[q > 0 ? 1 : 0]);
            s.wall(S, side, a0, a1, kGroundTop, top, {}, 0, kStone);
            s.solid(a0, a1, std::min(q * w, q * (w + .7f)), std::max(q * w, q * (w + .7f)), kGroundTop, kSideTop);
            for (const Open& o : holes) s.doorCase(S, side.face(o.u), Open{ 0, o.y0, o.spring, o.w, 0 }, .32f, .14f, kPale);
            for (int i = 0; i < 3; ++i) {                    // blind arches above, each with somebody in it
                const float a = 37.2f + 10.0f * (float)i;
                const Face f = side.face(a);
                const Open o{ 0, 11.6f, 15.2f, 2.1f, 0 };
                infill(s.fineAt(f.o, S), f, o, .02f, kStoneDim * .75f, 7);
                surround(s.midAt(f.o, S), f, o, 0, .35f, 0, .3f, kPale, 7);
                bit(s.midAt(f.o, S), f, 0, 11.5f, .3f, 2.4f, .16f, .32f, kPale);
                figure(s.midAt(f.o, S), f.at(0, 11.66f, .45f), f.n, 3.2f, kPale, (Pose)((i * 2 + (q > 0 ? 1 : 0)) % 5));
            }
            for (int i = 0; i < 4; ++i) {                    // half columns between them, from floor to cornice
                const float a = 32.95f + 9.55f * (float)i - (i == 3 ? .1f : 0);
                const Vec3 p = side.on(a, kFloor, .1f);
                lathe(s.fineAt(p, S), p, { { .56f, .7f }, { .5f, 14.6f }, { .72f, 15.4f }, { .75f, 15.6f } }, kStone, 10);
                lathe(s.midAt(p, S), p, { { .82f, 0 }, { .82f, .35f }, { .66f, .5f }, { .7f, .62f }, { .56f, .72f } }, kPale, 10);
                slab(s.midAt(p, S), side.face(a), -.85f, .85f, kFloor + 15.6f, kFloor + 16.1f, 0, .95f, kPale);
            }
        }
        s.cornice(S, a0, a1, -w, w, top - 1.4f, { { .1f, 0 }, { .16f, .3f }, { .55f, .7f }, { .6f, 1.0f }, { .85f, 1.4f } }, kPale);
        for (int i = 0; i < 3; ++i) {
            const float c = i == 0 ? 37.33f : i == 1 ? 47.2f : 57.07f, hw = 4.933f;
            s.domed(S, c - hw, c + hw, -w, w, top, 4.55f, 4.0f, 1.25f, kPale * .92f, kStone * 1.05f, 24);
            const Vec3 e = s.at(c, 0, top + 4.0f);
            annulus(s.fine.at(e).glow, e + kUpY * .02f, 0, 1.3f, Vec3(.62f, .72f, .80f), Vec3(.62f, .72f, .80f), 16, false);
            ring3(e - kUpY * 4.0f, 4.55f);
            for (int k = 0; k < 8; ++k) {                    // ribs, and rosettes between them
                const Vec3 d = turned(TWO_PI * (float)k / 8.0f);
                Vec3 last = e - kUpY * 3.6f + d * 4.5f;
                for (int j = 1; j <= 4; ++j) { const float t = 1.29f * (float)j / 4.0f; const Vec3 p = e - kUpY * 3.65f + d * (4.47f * std::cos(t)) + kUpY * (3.6f * std::sin(t)); beam(s.midAt(e, S), last, p, .09f, kPale); last = p; }
            }
            for (float q : { -1.0f, 1.0f }) {
                const Vec3 p = s.at(c, q * 9.0f, top);
                s.chandelier(p, 7.5f, 1.2f, 10, kBrass, false);
                s.lamp(p - kUpY * 9.0f, 190, 16);
            }
        }
        desk();
        for (float q : { -1.0f, 1.0f }) {
            s.bench(s.at(47.2f, q * 12.2f, kFloor), q > 0 ? kSouth : kNorth, 1.5f, kLeather);
            s.bench(s.at(47.2f, q * 13.1f, kFloor), q > 0 ? kNorth : kSouth, 1.5f, kLeather);
            s.palm(s.at(60.6f, q * 12.9f, kFloor), 4.2f, kStoneDim);
            s.palm(s.at(33.6f, q * 16.4f, kFloor), 4.2f, kStoneDim);
            const Vec3 p = s.at(58.6f, q * 6.1f, kFloor);
            s.plinth(p, .62f, 1.3f, kRedStone * 1.3f);
            urn(s.midAt(p, S), p + kUpY * 1.3f, 1.9f, kPale);
            s.out.solid(p + kUpY * 1.0f, Vec3(.68f, 1.0f, .68f));
        }
        s.seat(s.at(47.2f, 11.4f, kFloor), kSouth, "A bench in the great hall");
        s.room("Ashgrove Museum, great hall", a0, a1, -w, w, kFloor, top, .38f, .72f);
    }
    void ring3(const Vec3& c, float r) { lathe(s.midAt(c, S), c - kUpY * .16f, { { r, .16f }, { r + .05f, 0 }, { r + .4f, 0 }, { r + .45f, .15f } }, kPale, 24); }

    void desk() {
        const Vec3 c = s.at(47.2f, 0, kFloor);
        lathe(s.midAt(c, NySkin::Varnished), c, { { 2.4f, 0 }, { 2.4f, .1f }, { 2.3f, .12f }, { 2.3f, 1.0f } }, kWalnut * 1.4f, 8);
        hollow(s.midAt(c, NySkin::Varnished), c, { { 1.6f, 0 }, { 1.6f, 1.0f } }, kWalnut, 8);
        annulus(s.midAt(c, S), c + kUpY * 1.03f, 1.55f, 2.42f, kPale, kPale, 8);
        lathe(s.midAt(c, S), c, { { 2.42f, .98f }, { 2.42f, 1.03f } }, kPale, 8);
        for (float q : { -1.0f, 1.0f }) for (float e : { -1.0f, 1.0f }) s.out.solid(c + Vec3(q * 1.35f, .5f, e * 1.35f), Vec3(.95f, .5f, .95f), Surface::Wood);
        lathe(s.midAt(c, S), c, { { .5f, 0 }, { .4f, .15f }, { .3f, .9f }, { .75f, 1.5f }, { .8f, 1.62f }, { .6f, 1.62f } }, kPale, 10);
        const Vec3 petals[3] = { { .70f, .66f, .58f }, { .62f, .20f, .28f }, { .72f, .48f, .12f } };
        for (int i = 0; i < 46; ++i) {                       // flowers as tall as a man, changed every Monday
            const float t = 2.4f * (float)i, r = .12f + .9f * std::sqrt((float)i / 46.0f), y = 2.75f - .7f * r * r;
            const Vec3 p = c + turned(t) * r + kUpY * y;
            if (i % 3 == 0) rod(s.tinyAt(c, NySkin::Grass), c + kUpY * 1.6f, p, .015f, .012f, Vec3(.08f, .2f, .06f), 3);
            ball(s.midAt(c, i % 4 == 3 ? NySkin::Grass : NySkin::Plaster), p, Vec3(.17f, .13f, .17f), i % 4 == 3 ? Vec3(.10f, .26f, .08f) : petals[(i / 5) % 3], 3, 6);
        }
        for (int i = 0; i < 4; ++i) { const Vec3 d = turned(TWO_PI * ((float)i + .5f) / 4.0f); s.papers(c + d * 1.95f + kUpY * 1.04f, (float)i, 3); }
        s.look(s.at(43.9f, 0, kFloor), kEast, "Plan of the museum. Galleries upstairs.");
    }

    void stairHall() {
        const float a0 = kInHallA1 + .6f, a1 = kLandA1, w = kInCourt;
        s.tiles(NySkin::Terrazzo, a0 - .6f, a1, -w, w, kFloor + .013f, 1.6f, kSlabA, kSlabA * .82f);
        const float rise = (kUpper - kFloor) / 42.0f, tread = (kLandA0 - a0) / 42.0f;
        s.flight(s.at(a0, 0, kFloor), kEast, 4.3f, 42, rise, tread, kPale, S, 0);
        for (float q : { -1.0f, 1.0f }) {
            s.rail(s.at(a0 + .1f, q * 4.15f, kFloor + rise), s.at(kLandA0, q * 4.15f, kUpper), 1.0f, Inner::Rail::Brass, false);
            s.solid(a0 + 6.0f, kLandA0, std::min(q * 4.1f, q * 4.3f), std::max(q * 4.1f, q * 4.3f), 9.0f, kUpper + .9f, Surface::Metal);
            const Wall side = s.alongA(q * w, q > 0 ? kSouth : kNorth);
            const Open low{ 69.5f, kFloor, 7.2f, 1.6f, 0 }, high{ 80.0f, kUpper, 13.4f, 1.25f, -1 };
            s.partition(S, side, .6f, a0, a1, kFloor, kUpper, { low }, kStone, kPartCol[q > 0 ? 3 : 2]);
            s.partition(S, side, .6f, a0, a1, kUpper, kRoofUnder, { high }, kStone, kWallCol[q > 0 ? 3 : 0]);
            s.doorCase(S, side.face(low.u), Open{ 0, low.y0, low.spring, low.w, 0 }, .3f, .14f, kPale);
            s.doorCase(S, side.face(high.u), Open{ 0, high.y0, high.spring, high.w, -1 }, .22f, .12f, kPale);
            s.strip(S, side, a0, a1, kUpper - .5f, kUpper - .05f, .12f, kPale);
            s.sign(side.face(low.u), 0, 9.6f, .3f, q > 0 ? "RIVER KINGDOM" : "ARMS AND ARMOUR", kStoneDim, kBlack * 2, .04f);
            s.framed(side.face(71.0f), 0, 13.9f, 2.3f, 1.5f, q > 0 ? 9 : 0);
            s.sconce(side.face(66.0f), 0, 6.6f, kBrass, true);
            // The landing goes across, over the lower corridor.
            rail2(s.at(kLandA0 + .1f, q * 4.3f, kUpper), s.at(kLandA0 + .1f, q * (w - .05f), kUpper));
        }
        slabFloor(kLandA0, a1 + .6f, -w, w, .45f);
        s.ceiling(S, a0, a1, -w, w, kRoofUnder, kPale * .9f);
        for (int i = 0; i <= 4; ++i) { const float a = lerpf(a0 + .3f, a1 - .3f, (float)i / 4.0f); beam(s.fineAt(s.at(a, 0), S), s.at(a, -w, kRoofUnder - .2f), s.at(a, w, kRoofUnder - .2f), .22f, kPale); }
        // From the landing one looks down into the court.
        const Wall east = s.alongW(a1, kWest);
        const std::vector<Open> under{ { -7.8f, kFloor, 7.6f, 1.9f, 0 }, { 7.8f, kFloor, 7.6f, 1.9f, 0 } };
        s.partition(S, east, .6f, -w, w, kFloor, kUpper - .45f, under, kStone, kStoneDim);
        s.partition(S, east, .6f, -w, w, kUpper, kRoofUnder, { { 0, kUpper, 14.2f, 2.0f, 0 }, { -6.2f, kUpper, 14.2f, 2.0f, 0 }, { 6.2f, kUpper, 14.2f, 2.0f, 0 } }, kStone, kStoneDim, 6);
        const Wall under2 = s.alongW(kLandA0, kEast);
        s.wall(S, under2, -4.3f, 4.3f, kFloor, kUpper, {}, 0, kStoneDim);
        for (float w2 : { -6.2f, 0.0f, 6.2f }) rail2(s.at(a1 + .3f, w2 - 2.0f, kUpper), s.at(a1 + .3f, w2 + 2.0f, kUpper));
        for (float q : { -1.0f, 1.0f }) s.lamp(s.at(80.0f, q * 7.6f, kFloor + 4.6f), 110, 11);
        s.lamp(s.at(80.0f, 0, kUpper + 4.2f), 130, 12);
        s.lamp(s.at(68.5f, 0, 15.0f), 150, 15);
        for (float a : { 68.5f, 80.0f }) s.chandelier(s.at(a, 0, kRoofUnder), a < 70 ? 2.6f : 1.9f, 1.1f, 8, kBrass, false);
        const Vec3 p = s.at(81.4f, 0, kFloor);
        s.plinth(p, .8f, .9f, kRedStone * 1.3f);
        s.bust(p + kUpY * .9f, kEast, 1.4f, kPale, 1);
        s.out.solid(p + kUpY * .9f, Vec3(.85f, .9f, .85f));
        s.look(s.at(80.0f, -2.6f, kUpper), kEast, "The court, from the head of the stair");
        s.room("Ashgrove Museum, stair", a0, a1, -w, w, kFloor, kRoofUnder, .32f, .75f);
    }
    // A floor one can walk under: its slab, both faces, and a moulded edge.
    void slabFloor(float a0, float a1, float w0, float w1, float thick) {
        s.tiles(NySkin::Terrazzo, a0, a1, w0, w1, kUpper + .013f, 1.6f, kSlabA, kSlabB);
        s.ceiling(S, a0, a1, w0, w1, kUpper - thick, kPale * .85f);
        for (float a : { a0, a1 }) { const Face f(s.at(a, .5f * (w0 + w1), 0), a == a0 ? kWest : kEast); panel(s.fineAt(f.o, S), f, -.5f * (w1 - w0), .5f * (w1 - w0), kUpper - thick, kUpper + .013f, 0, kPale); }
        s.solid(a0, a1, w0, w1, kUpper - thick, kUpper);
    }
    void rail2(const Vec3& p, const Vec3& q) {
        const Vec3 run = q - p;
        const Face f = Face::between(p, q);
        balustrade(s.midAt((p + q) * .5f, S), f, 0, length(run), 0, 0, kPale, 1.05f);
        const Vec3 lo = minV(p, q), hi = maxV(p, q);
        s.out.solid((lo + hi) * .5f + kUpY * .52f, Vec3(std::max(.5f * (hi.x - lo.x), .12f), .52f, std::max(.5f * (hi.z - lo.z), .12f)));
    }

    void court() {
        const float a0 = kLandA1 + .6f, a1 = kCourtA1, w = kInCourt, sky = 4.2f;
        s.tiles(NySkin::Terrazzo, a0 - .6f, a1, -w, w, kFloor + .013f, 1.32f, kPale, kPale * .86f);
        for (float q : { -1.0f, 1.0f }) {
            const Wall side = s.alongA(q * w, q > 0 ? kSouth : kNorth);
            const std::vector<Open> doors = q > 0 ? std::vector<Open>{ { 103.0f, kFloor, 7.6f, 1.6f, 0 } } : std::vector<Open>{ { 96.0f, kFloor, 7.6f, 1.6f, 0 } };
            s.partition(S, side, .6f, a0, a1, kFloor, kUpper, doors, kStone, kPartCol[q > 0 ? 3 : 2]);
            s.partition(S, side, .6f, a0, a1, kUpper, kRoofUnder, { { 121.0f, kUpper, 13.4f, 1.25f, -1 } }, kStone, kWallCol[q > 0 ? 5 : 2]);
            s.doorCase(S, side.face(doors[0].u), Open{ 0, kFloor, 7.6f, 1.6f, 0 }, .3f, .14f, kPale);
            s.doorCase(S, side.face(121.0f), Open{ 0, kUpper, 13.4f, 1.25f, -1 }, .22f, .12f, kPale);
            for (int i = 0; i < 6; ++i) {                    // a tall order of pilasters; blind windows upstairs
                const float a = a0 + 1.3f + 6.4f * (float)i;
                pilaster(s.midAt(side.on(a, 9), S), side.face(a), 0, kFloor, 15.6f, .42f, .22f, kPale, true);
                if (i == 5) break;
                const Face f = side.face(a + 3.2f);
                const Open o{ 0, 12.0f, 14.2f, 1.1f, 0 };
                infill(s.fineAt(f.o, S), f, o, .015f, kStoneDim * .7f, 5);
                surround(s.midAt(f.o, S), f, o, 0, .22f, 0, .16f, kPale, 5);
                bit(s.midAt(f.o, S), f, 0, 11.9f, .2f, 1.4f, .1f, .24f, kPale);
                s.bust(f.at(0, 12.0f, .24f), f.n, 1.2f, kPale, i + (q > 0 ? 3 : 0));
            }
            s.strip(S, side, a0, 119.4f, kUpper - .5f, kUpper - .05f, .24f, kPale);
            // Ceiling either side of the light, coved up to it.
            s.ceiling(S, a0, a1, std::min(q * sky, q * w), std::max(q * sky, q * w), kRoofUnder, kPale * .9f);
            const Face curb(s.at(0, q * sky, 0), q > 0 ? kSouth : kNorth);
            for (int i = 0; i < 4; ++i) { const float x0 = lerpf(a0, a1, (float)i / 4.0f), x1 = lerpf(a0, a1, (float)(i + 1) / 4.0f), k = curb.u.x; panel(s.fineAt(s.at(.5f * (x0 + x1), 0), S), curb, std::min(k * x0, k * x1), std::max(k * x0, k * x1), kRoofUnder, 18.4f, 0, kPale); }
            for (float a = a0; a < a1; a += 2.4f) beam(s.midAt(s.at(a, 0), NySkin::Metal), s.at(a, q * sky, 18.42f), s.at(a, 0, 20.7f), .045f, kSteelGrey);
        }
        for (float a : { a0, a1 }) { const Face g(s.at(a, 0), a == a0 ? kEast : kWest); panel(s.fineAt(g.o, S), g, -sky, sky, kRoofUnder, 18.4f, 0, kPale); tri(s.fineAt(g.o, S), g.n, g.at(-sky, 18.4f), g.at(sky, 18.4f), g.at(0, 20.7f), kPale); }
        // East end: the way down, with a gallery across above it.
        const Wall east = s.alongW(a1, kWest);
        s.partition(S, east, .6f, -w, w, kFloor, kUpper, { { 0, kFloor, 6.9f, 2.4f, 0 } }, kStone, kStoneDim, 6);
        s.partition(S, east, .6f, -w, w, kUpper, kRoofUnder, {}, kStone, kStoneDim);
        slabFloor(119.0f, a1, -w, w, .45f);
        rail2(s.at(119.12f, -w, kUpper), s.at(119.12f, w, kUpper));
        for (float w2 : { -8.2f, -3.6f, 3.6f, 8.2f }) { const Vec3 p = s.at(119.4f, w2, kFloor); column(s.midAt(p, S), p, .3f, kUpper - .45f - kFloor, Order::Doric, kPale, 12); s.out.solid(p + kUpY * 3.2f, Vec3(.34f, 3.2f, .34f)); }
        s.framed(east.face(0), 0, 13.4f, 3.4f, 1.7f, 4);
        s.lamp(s.at(121.6f, 0, 13.4f), 120, 11);
        for (float q : { -1.0f, 1.0f }) { s.lamp(s.at(121.6f, q * 6.5f, 8.6f), 90, 9); s.lamp(s.at(92.5f, q * 6.0f, 13.6f), 170, 15); s.lamp(s.at(108.0f, q * 6.0f, 13.6f), 170, 15); }
        s.look(s.at(120.6f, 5.5f, kUpper), kWest, "The court from the bridge");
        s.room("Ashgrove Museum, sculpture court", a0, a1, -w, w, kFloor, kRoofUnder, .48f, .7f);
    }

    // Rooms under the picture galleries, on both sides.
    void wings() {
        struct Part { float a0, a1, in; float q; const char* what; Vec3 col, floorA, floorB; };
        const Part parts[4] = {
            { kInHallA0 + 1.0f, kInHallA1, kInHallW + .7f, -1, "Ashgrove Museum, shop", { .55f, .50f, .40f }, kPine * .95f, kPine * .8f },
            { kInHallA0 + 1.0f, kInHallA1, kInHallW + .7f, 1, "Ashgrove Museum, pots", { .24f, .32f, .34f }, kPine * .7f, kPine * .6f },
            { kInHallA1 + .6f, 112.0f, kWing0, -1, "Ashgrove Museum, arms", { .28f, .10f, .08f }, kSlabB, kSlabB * .8f },
            { kInHallA1 + .6f, 118.0f, kWing0, 1, "Ashgrove Museum, river kingdom", { .52f, .42f, .27f }, { .48f, .41f, .29f }, { .42f, .35f, .24f } } };
        for (const Part& p : parts) {
            const float w0 = std::min(p.q * p.in, p.q * kInSide), w1 = std::max(p.q * p.in, p.q * kInSide);
            s.tiles(p.in > 15 ? NySkin::Wood : NySkin::Terrazzo, p.a0, p.a1, w0, w1, kFloor + .014f, 1.2f, p.floorA, p.floorB);
            s.coffers(NySkin::Plaster, p.a0, p.a1, w0, w1, kGroundTop, (int)std::lround((p.a1 - p.a0) / 5.0f), p.in > 15 ? 1 : 3, .3f, .16f, kPale * .9f, kPale * .75f);
            const Wall outer = s.alongA(p.q * kInSide, p.q > 0 ? kSouth : kNorth);
            std::vector<Open> windows;
            for (int i = 0; i < kFlankBays; ++i) {
                const float a = kWallA + 1.0f + kFlankBay * ((float)i + .5f);
                if (a > p.a0 + 1.3f && a < p.a1 - 1.3f) windows.push_back({ a, 6.0f, i % 2 ? 9.0f : 10.2f, 1.15f, i % 2 ? 0.0f : -1.0f });
            }
            s.wall(NySkin::Plaster, outer, p.a0, p.a1, kFloor, kGroundTop, windows, .5f, p.col);
            for (const Open& o : windows) { Open c = o; c.u = 0; surround(s.midAt(outer.on(o.u, 8), S), outer.face(o.u), c, 0, .2f, 0, .08f, kPale); bit(s.midAt(outer.on(o.u, 8), S), outer.face(o.u), 0, 5.94f, .1f, 1.4f, .06f, .16f, kPale); }
            for (float a : { p.a0, p.a1 }) {
                const Wall end = s.alongW(a == p.a0 ? a + .012f : a, a == p.a0 ? kEast : kWest);       // clear of the hall's own wall
                s.wall(NySkin::Plaster, end, w0, w1, kFloor, kGroundTop, {}, 0, p.col);
                if (a > 40) s.solid(a == p.a0 ? a - .6f : a, a == p.a0 ? a : a + .6f, w0, w1, kFloor, kUpper);
            }
            s.strip(NySkin::Varnished, outer, p.a0, p.a1, kFloor, kFloor + .3f, .05f, kWalnut);
            s.room(p.what, p.a0, p.a1, w0, w1, kFloor, kGroundTop, p.in > 15 ? .3f : .2f, .8f);
        }
        // The floor of the picture rooms lies on all of it; so does solid ground behind the wings.
        for (float q : { -1.0f, 1.0f }) {
            const float in = q * kInCourt, out = q * kInSide;
            s.solid(kInHallA1, kCourtA1 + .6f, std::min(in, out), std::max(in, out), kGroundTop, kUpper);
            s.solid(q > 0 ? 118.6f : 112.6f, kCourtA1 + .6f, std::min(q * kWing0, out), std::max(q * kWing0, out), kFloor, kGroundTop);
            s.solid(kCourtA1 + .6f, kStairA0, std::min(q * kPassW, out), std::max(q * kPassW, out), kFloor, kSideTop - .3f);
        }
        s.solid(kCourtA1 + .6f, kStairA0, -kPassW, kPassW, kPassTop, kUpper);
    }
};
} // namespace

void museumRooms(const NewYork& city, NyDetail& out) {
    {
        Inner s(city, NySite::Museum, out, 100, 18, 13);
        s.mid = NyPatches(12, 18);
        Halls h{ s };
        h.greatHall();
        h.stairHall();
        h.court();
        h.wings();
        s.done();
    }
    {
        Inner s(city, NySite::Museum, out, 60, 15, 12);
        s.tiny = NyPatches(11, 12);
        museumGround(s);
        s.done();
    }
    {
        Inner s(city, NySite::Museum, out, 60, 40, 28);       // glass all round: seen from further off
        museumGarden(s);
        s.done();
    }
    {
        Inner s(city, NySite::Museum, out, 40, 17, 14);
        museumPictures(s);
        s.done();
    }
}

} // namespace nyb
} // namespace pm
