// NyCivicSchool.cpp - where the ward learns its sums, and where it washes behind the ears.
#include "NyCivicThings.h"
#include <cmath>

namespace pm { namespace nyciv {
using namespace nymesh;
namespace {
const Vec3 kSun(.70f, .54f, .16f), kSky(.20f, .38f, .52f), kPine(.40f, .27f, .13f), kAqua(.10f, .40f, .44f);
const Vec3 kCrayon[6] = { { .66f, .12f, .10f }, { .12f, .32f, .64f }, { .74f, .56f, .10f }, { .12f, .44f, .22f }, { .50f, .20f, .52f },
    { .74f, .38f, .10f } };

// What six-year-olds have drawn, pinned up in a row: houses, suns, a mother with arms.
void drawings(Works& w, const Face& f, float x0, int n, float y, uint32_t seed) {
    nyshop::Dice g(seed);
    for (int i = 0; i < n; ++i) {
        const float x = x0 + .62f * (float)i, up = y + g.in(-.03f, .03f);
        Mesh& p = w.h.things.at(f.at(x, y, 0)).of(K::Plaster);
        const Vec3 a = kCrayon[g.n(6)], b = kCrayon[g.n(6)];
        panel(p, f, x - .24f, x + .24f, up, up + .34f, .034f, kPaper);
        auto patch = [&](float u0, float u1, float v0, float v1, const Vec3& c) { panel(p, f, x + u0, x + u1, up + v0, up + v1, .040f, c); };
        auto line = [&](float u0, float v0, float u1, float v1, const Vec3& c) {
            beam(p, f.at(x + u0, up + v0, .042f), f.at(x + u1, up + v1, .042f), .006f, c);
        };
        patch(-.22f, .22f, .02f, .06f, Vec3(.12f, .44f, .16f));
        if (i % 3 == 0) {
            patch(-.12f, .06f, .065f, .18f, a);
            line(-.14f, .18f, -.03f, .27f, b);
            line(-.03f, .27f, .08f, .18f, b);
        } else if (i % 3 == 1) {
            line(0, .07f, 0, .17f, a);
            line(-.08f, .15f, .08f, .15f, a);
            line(0, .07f, 0, .20f, a);
            rod(p, f.at(x, up + .22f, .036f), f.at(x, up + .22f, .046f), .035f, .035f, b, 9);
        } else {
            for (int k = 0; k < 3; ++k) {
                const float u = -.13f + .13f * (float)k;
                line(u, .06f, u, .15f, Vec3(.12f, .40f, .14f));
                rod(p, f.at(x + u, up + .17f, .036f), f.at(x + u, up + .17f, .046f), .03f, .03f, kCrayon[(i + k) % 6], 7);
            }
        }
        rod(p, f.at(x + .16f, up + .27f, .036f), f.at(x + .16f, up + .27f, .046f), .030f, .030f, kCrayon[2], 9);
    }
}
// Hooks with coats and satchels on them, a bench below for boots.
void pegs(Works& w, const Face& f, float x0, float x1, uint32_t seed) {
    if (x0 > x1) std::swap(x0, x1);
    nyshop::Dice g(seed);
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0));
    bar(q.of(K::Softwood), f, x0, x1, 1.36f, 1.46f, .03f, .06f, kPine, 0);
    crate(q.of(K::Softwood), f, x0, x1, .30f, .34f, .02f, .34f, kPine, 0);
    for (float x : { x0 + .06f, x1 - .06f, .5f * (x0 + x1) }) crate(q.of(K::Softwood), f, x - .02f, x + .02f, 0, .30f, .04f, .32f, kPine, kNoFoot);
    const int n = (int)((x1 - x0) / .24f);
    for (int i = 0; i < n; ++i) {
        const float x = x0 + .12f + .24f * (float)i;
        const Vec3 c = kCrayon[g.n(6)] * g.in(.6f, 1);
        rod(q.of(K::Bronze), f.at(x, 1.41f, .06f), f.at(x, 1.43f, .13f), .008f, .008f, kBrass, 5);
        if (g.chance(.7f)) {
            const float l = g.in(.5f, .72f);
            block(q.of(K::Plaster), f.at(x, 1.40f - .5f * l, .10f), f.r * .095f, kUp * (.5f * l), f.n * .04f, c);
            block(q.of(K::Plaster), f.at(x, 1.41f, .105f), f.r * .05f, kUp * .03f, f.n * .03f, c * .8f);
        }
        if (g.chance(.45f))
            for (float e : { -.05f, .05f }) blob(q.of(K::Plaster), f.at(x + e, .37f, .2f), f.r * .04f, kUp * .04f, f.n * .11f, c * .5f, 4, 6);
    }
    solidOn(w.s, f, x0, x1, 0, .40f, 0, .34f, Surface::Wood);
}
void classroom(Works& w, int room, int front, uint32_t seed, int lesson, const char* seat) {
    // `front` is the wall with the blackboard; the class looks at it.
    const Box3 b = w.at(room).b;
    const Face f = w.wallOf(room, front);
    const float mid = front == 0 || front == 2 ? w.x(room, front, .5f * (b.u0 + b.u1)) : w.x(room, front, .5f * (b.v0 + b.v1));
    blackboard(w, f, mid, 4.2f, lesson);
    clockOn(w, f, mid + 2.7f, 2.45f, .22f);
    {
        const Face d = shifted(f, mid - 1.2f, 1.7f);
        desk(w, d, 1.5f, Desk::Clerk, false);
        deskChair(w, shifted(turnedBack(shifted(d, 0, -.95f)), 0, 0), kPine);
        NyPart& q = w.thing(d);
        ball(q.of(K::Moulded), d.at(.5f, .80f, -.2f), Vec3(.04f, .04f, .04f), kRed, 5, 8);
        look(w, d, 0, .8f, "An apple for the teacher");
    }
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 5; ++c) {
            const Face p = turnedBack(shifted(f, mid - 2.9f + 1.45f * (float)c, 3.75f + 1.18f * (float)r));
            pupilDesk(w, p, seed + (uint32_t)(5 * r + c));
            if (seat && r == 2 && c == 2) sit(w, shifted(p, 0, -.25f), 0, 0, seat);
        }
    // The letters over the board, every one with its tail.
    Mesh& p = w.h.things.at(f.at(mid, 2.4f, 0)).of(K::Plaster);
    for (int i = 0; i < 13; ++i) {
        const float x = mid - 2.05f + .342f * (float)i;
        panel(p, f, x - .15f, x + .15f, 2.58f, 2.94f, .012f, i & 1 ? kPaper : Vec3(.72f, .70f, .52f));
        std::string t;
        t += (char)('A' + (lesson * 13 + i) % 26);
        written(p, f, x, 2.64f, .22f, .2f, t, .02f, kCrayon[(size_t)i % 6]);
    }
    for (float s : { .27f, .73f })
        for (float t : { .3f, .72f })
            dish(w, lerpf(b.u0, b.u1, s), b.y1, lerpf(b.v0, b.v1, t), (s < .5f) == (t < .5f) ? 100.0f : 0.0f, kSage * .5f, .8f);
}
}

void school(const Plan& plan, NyDetail& out) {
    Works w(out, plan, 601);
    const float W = plan.w, C = .5f * W, R = W - .4f;
    const int house = w.volume({ 0, W, 0, 13.6f, .9f, 22.0f }, K::Brick, kBrick * 1.05f, 1.0f),
              gym_ = w.volume({ 0, W, 0, 8.8f, 22.0f, 43.4f }, K::Brick, kBrick * .95f, .8f);
    w.base(house, K::Stone, kLime, 1.0f);
    w.base(gym_, K::Stone, kLimeDark, .6f);
    Finish hall_ = finish(kCream, 1.4f, kSky, Ground::Tiles, Vec3(.50f, .34f, .20f), Vec3());
    hall_.dress.dadoSkin = K::Stone;
    hall_.grain = .5f;
    Finish cls = finish(kCream * 1.02f, 1.0f, kSage * 1.7f, Ground::Boards, kOak * 1.4f, kOak * 1.15f);
    cls.dress.crown = 0;
    cls.dress.dadoSkin = K::Plaster;
    Finish cls2 = cls;
    cls2.dress.wall = Vec3(.56f, .60f, .60f);
    cls2.dress.dadoCol = kSky * .9f;
    Finish food = finish(Vec3(.62f, .58f, .44f), 1.4f, kSun * .9f, Ground::Checks, kLinen, Vec3(.40f, .48f, .46f));
    food.dress.crown = 0;
    food.dress.dadoSkin = K::Stone;
    food.grain = .5f;
    Finish sport = finish(kWhitewash, 2.0f, kPine * 1.2f, Ground::Boards, Vec3(.56f, .38f, .18f), Vec3(.52f, .35f, .165f));
    sport.dress.crown = 0;
    sport.grain = .4f;
    const int hall = w.space({ 11.0f, 17.4f, kFoot, 4.4f, 1.3f, 21.6f }, hall_, "School hall", .32f, .45f);
    const int one = w.space({ .4f, 10.6f, kFoot, 3.9f, 1.3f, 11.0f }, cls, "Classroom 1", .33f, .65f),
              two = w.space({ .4f, 10.6f, kFoot, 3.9f, 11.4f, 21.6f }, cls2, "Classroom 2", .33f, .65f);
    const int three = w.space({ 17.8f, R, kFoot, 3.9f, 1.3f, 11.0f }, cls2, "Music room", .33f, .7f),
              eat = w.space({ 17.8f, R, kFoot, 3.9f, 11.4f, 21.6f }, food, "Lunch room", .33f, .5f);
    const int gym = w.space({ .4f, R, kFoot, 7.8f, 22.4f, 43.0f }, sport, "School gymnasium", .3f, .4f);
    w.door(hall, 0, 12.0f, 14.0f, 2.8f, kSky, .14f);
    w.door(hall, 0, 14.4f, 16.4f, 2.8f, kSky, .14f);
    w.door(hall, 2, 12.6f, 15.8f, 2.6f, kPine, .12f);
    w.leafed(one, 1, 8.8f, 10.0f, kPine * 1.2f, true);
    w.leafed(two, 1, 12.2f, 13.4f, kPine * 1.2f);
    w.leafed(three, 3, 8.8f, 10.0f, kPine * 1.2f, true);
    w.door(eat, 3, 15.2f, 17.4f, 2.4f, kSun, .10f);
    w.windows(house, 0, .9f, 10.4f, 3, 2.2f, 1.2f, 3.5f, 3, 3, kWhitewash, kLime);
    w.windows(house, 0, 18.0f, 27.5f, 3, 2.2f, 1.2f, 3.5f, 3, 3, kWhitewash, kLime);
    for (int i = 0; i < 2; ++i) {
        const float y = 5.7f + 3.9f * (float)i;
        w.windows(house, 0, .9f, W - .9f, 9, 2.1f, y, y + 2.3f, 3, 3, kWhitewash, kLime);
    }
    w.windows(house, 3, 2.2f, 10.0f, 3, 1.9f, 1.2f, 3.4f, 3, 2, kWhitewash, kLime);
    w.window(house, 1, 1.9f, 3.5f, 1.2f, 3.4f, 2, 2, kWhitewash, kLime);
    w.window(house, 1, 8.8f, 10.4f, 1.2f, 3.4f, 2, 2, kWhitewash, kLime);
    w.windows(house, 3, 12.4f, 20.6f, 3, 1.9f, 1.2f, 3.4f, 3, 2, kWhitewash, kLime);
    w.windows(house, 1, 12.4f, 20.6f, 3, 1.9f, 2.3f, 3.5f, 3, 1, kWhitewash, kLime);
    w.windows(gym_, 3, 23.4f, 42.0f, 5, 2.4f, 4.6f, 7.0f, 4, 3, kSteel, kLime);
    w.windows(gym_, 1, 23.4f, 42.0f, 5, 2.4f, 4.6f, 7.0f, 4, 3, kSteel, kLime);
    w.raise();

    const Face f = w.outer(house, 0);
    {
        NyPart& q = w.s.fine.at(f.at(14, 0, 0));
        Mesh& st = q.of(K::Stone);
        course(w, f, 0, W, 4.75f, .5f, .3f, kLime);
        course(w, f, 0, W, 12.7f, .6f, .5f, kLime);
        dentils(st, f, .1f, W - .1f, 12.5f, .2f, .22f, .22f, 0, .26f, kLime);
        quoins(w, f, 0, 1.1f, 12.4f, .7f, kLime, false);
        quoins(w, f, W, 1.1f, 12.4f, .7f, kLime, true);
        for (float x : { 11.5f, 16.9f }) {
            column(st, f.at(x, 0, .62f), 3.7f, .24f, Capital::Ionic, kLime, 12);
            w.s.out.solid(f.at(x, 1.85f, .62f), plan.half(.22f, 1.85f, .22f));
        }
        bar(st, f, 10.9f, 17.5f, 3.7f, 4.4f, 0, .98f, kLime, 0);
        tri(st, f.n, f.at(10.8f, 4.4f, .9f), f.at(17.6f, 4.4f, .9f), f.at(C, 5.5f, .9f), kLime * .95f);
        for (float e : { -1.0f, 1.0f })
            block(st, f.at(C + 1.72f * e, 4.98f, .5f), normalize(f.r * 3.4f - kUp * (1.1f * e)) * 1.83f,
                    normalize(kUp * 3.4f + f.r * (1.1f * e)) * .07f, f.n * .52f, kLime);
        written(q.of(K::Ironwork), shifted(f, 0, .98f), C, 3.92f, .28f, 6.2f, "PUBLIC SCHOOL 117", .01f, kIron);
        rod(q.of(K::Stone), f.at(C, 4.78f, .90f), f.at(C, 4.78f, .93f), .24f, .24f, kLimeDark, 14);
        w.s.lamp(f.at(C, 3.0f, 1.3f), 110, 12);
        ball(q.glow, f.at(C, 3.50f, .5f), Vec3(.14f, .16f, .14f), kWarm, 5, 9);
        rod(q.of(K::Ironwork), f.at(C, 3.62f, .5f), f.at(C, 3.7f, .5f), .03f, .03f, kIron, 6);
        const Vec3 p = f.at(4.0f, 14.6f, -1.2f);
        rod(q.of(K::Enamel), p - kUp * 1.05f, p + kUp * 5.2f, .06f, .035f, kWhitewash, 8);
        ball(q.of(K::GoldLeaf), p + kUp * 5.25f, Vec3(.09f, .09f, .09f), kGold, 5, 8);
        for (int i = 0; i < 6; ++i) {
            const float a = (float)i * .32f, b = a + .32f, da = .10f * std::sin(3.2f * a), db = .10f * std::sin(3.2f * b);
            for (float s : { -1.0f, 1.0f })
                facing(q.of(K::Plaster), f.n * s, p + f.r * a + kUp * 5.0f + f.n * (da + .01f * s), p + f.r * b + kUp * 5.0f + f.n * (db + .01f * s),
                        p + f.r * b + kUp * 3.9f + f.n * (db + .01f * s), p + f.r * a + kUp * 3.9f + f.n * (da + .01f * s),
                        i & 1 ? kSky : kSky * 1.1f);
        }
    }
    roofPlant(w.s, 3, W - 3, 5, 20, 13.6f, 2, false);

    {
        const Face l = w.wallOf(hall, 3), r = w.wallOf(hall, 1);
        lockers(w, l, w.x(hall, 3, 2.0f), 14, kSky * .9f, 1.85f);
        pegs(w, r, w.x(hall, 1, 2.0f), w.x(hall, 1, 8.2f), 4);
        lockers(w, l, w.x(hall, 3, 14.2f), 16, kSky * .9f, 1.85f);
        drawings(w, r, w.x(hall, 1, 14.8f), 5, 1.62f, 9);
        const Face c = shifted(r, w.x(hall, 1, 19.6f));
        NyPart& q = w.thing(c);
        crate(q.of(K::Softwood), c, -1.5f, 1.5f, 0, .85f, .02f, .42f, kPine);
        for (float x : { -1.48f, 0.0f, 1.48f }) crate(q.of(K::Softwood), c, x - .02f, x + .02f, .85f, 2.1f, .02f, .42f, kPine, 0);
        for (float y : { 1.45f, 2.08f }) crate(q.of(K::Softwood), c, -1.5f, 1.5f, y, y + .03f, .02f, .42f, kPine, 0);
        for (int i = 0; i < 9; ++i) {
            const float x = -1.2f + .3f * (float)i + (i > 4 ? .06f : 0), y = i & 1 ? .85f : 1.48f, s = i % 3 ? 1.0f : 1.4f;
            lathe(q.of(K::Metal), c.at(x, y, .22f),
                    { { .06f, 0 }, { .06f, .05f }, { .012f, .08f }, { .012f, .13f * s }, { .06f, .18f * s }, { .075f, .27f * s }, { .06f, .27f * s },
                            { 0, .2f * s } },
                    kGold * (i & 1 ? 1.0f : .8f), 11);
        }
        solidOn(w.s, c, -1.5f, 1.5f, 0, 2.1f, 0, .42f);
        look(w, c, 0, .95f, "Cups for running, spelling and chess");
        clockOn(w, w.wallOf(hall, 2), w.x(hall, 2, 14.2f), 3.1f, .32f);
        signOver(w, w.wallOf(hall, 2), w.x(hall, 2, 16.7f), 2.0f, .16f, "GYM", kSky, kPaper);
        extinguisher(w, r, w.x(hall, 1, 10.6f));
        for (float v : { 3.4f, 8.2f, 13.0f, 18.4f }) globe(w, C, 4.4f, v, .2f, 95, .6f);
        {
            NyPart& p = w.h.things.at(r.at(w.x(hall, 1, 12.6f), 1, 0));
            const float x = w.x(hall, 1, 12.6f);
            crate(p.of(K::Stone), r, x - .3f, x + .3f, .62f, .86f, .02f, .42f, kLinen, 0);
            rod(p.of(K::Chrome), r.at(x, .86f, .12f), r.at(x, .97f, .16f), .012f, .012f, kChrome, 6);
            lathe(p.of(K::Stone), r.at(x, .861f, .26f), { { .11f, 0 }, { .11f, .002f }, { 0, .003f } }, kSteel, 11);
            solidOn(w.s, r, x - .3f, x + .3f, 0, .86f, 0, .42f);
        }
    }
    classroom(w, one, 2, 3, 0, "Your old desk");
    classroom(w, two, 2, 40, 1, nullptr);
    {
        const Face b = w.wallOf(one, 1);
        drawings(w, b, w.x(one, 1, 8.2f), 11, 1.5f, 21);
        const Face c = shifted(w.wallOf(two, 0), w.x(two, 0, 7.0f));
        buffet(w, shifted(c, 0, .5f), -1.6f, 1.6f, .78f, .46f, K::Softwood, kPine, kPine * 1.3f, 4);
        terrestrial(w, w.stand(8.0f, kFoot + .78f, 11.7f, kToBack), 0, .2f);
        NyPart& q = w.thing(c);
        for (int i = 0; i < 3; ++i) {
            lathe(q.of(K::Plaster), c.at(-1.3f + .42f * (float)i, .78f, .26f), { { .07f, 0 }, { .10f, .13f }, { .11f, .13f }, { 0, .11f } },
                    Vec3(.50f, .22f, .12f), 9);
            for (int k = 0; k < 6; ++k) {
                const float a = 1.05f * (float)k;
                beam(q.of(K::Plaster), c.at(-1.3f + .42f * (float)i, .89f, .26f),
                        c.at(-1.3f + .42f * (float)i + .11f * std::sin(a), 1.12f + .03f * (float)(k % 3), .26f + .09f * std::cos(a)), .010f,
                        Vec3(.12f, .42f, .14f));
            }
        }
        look(w, c, 0, 1.0f, "Beans, on their third week");
        painting(w.h, w.wallOf(two, 1), w.x(two, 1, 17.4f), 1.3f, 2.6f, 1.6f, Picture::Harbour, kPine);
    }
    { // music: a piano, a half circle of chairs and stands, a big drum
        const Face b = w.wallOf(three, 1);
        blackboard(w, b, w.x(three, 1, 6.1f), 4.2f, 2);
        piano(w, shifted(w.wallOf(three, 2), w.x(three, 2, 24.8f), .02f), false);
        drums(w, w.stand(26.6f, kFoot, 2.9f, kToLeft + .5f), kCrayon[0]);
        doubleBass(w, w.stand(18.8f, kFoot, 2.4f, kToRight - .5f));
        for (int r = 0; r < 2; ++r)
            for (int i = 0; i < 5 + 2 * r; ++i) {
                const float a = -.95f + 1.9f * (float)i / (float)(4 + 2 * r), rad = 2.5f + 1.35f * (float)r;
                const Vec3 p(25.0f - rad * std::cos(a), kFoot, 6.1f + rad * std::sin(a));
                const Face c = w.stand(p.x, p.y, p.z, kToRight + a);
                NyPart& q = w.thing(c);
                chair(q, c, Seat::Slat, kPine * 1.3f);
                rod(q.of(K::Enamel), c.at(0, .02f, .62f), c.at(0, 1.0f, .62f), .012f, .012f, kBlack, 6);
                for (int k = 0; k < 3; ++k) {
                    const float g = TWO_PI * (float)k / 3.0f;
                    beam(q.of(K::Enamel), c.at(0, .2f, .62f), c.at(.2f * std::sin(g), .02f, .62f + .2f * std::cos(g)), .008f, kBlack);
                }
                block(q.of(K::Enamel), c.at(0, 1.12f, .62f), c.r * .22f, kUp * .14f + c.n * .05f, c.n * .006f - kUp * .002f, kBlack);
                block(q.of(K::Paper), c.at(0, 1.13f, .605f), c.r * .17f, kUp * .11f + c.n * .04f, c.n * .006f - kUp * .002f, kPaper);
                if (r == 0 && i == 2) sit(w, c, 0, 0, "Second violin");
            }
        drawings(w, w.wallOf(three, 2), w.x(three, 2, 22.6f), 5, 1.5f, 77);
        for (float u : { 20.6f, 25.2f })
            for (float v : { 3.8f, 8.2f }) dish(w, u, 3.9f, v, (u < 22) == (v < 6) ? 100.0f : 0.0f, kSky * .6f, .8f);
    }
    { // lunch: a hatch of steam and trays, tables that fold
        const Face k = shifted(w.wallOf(eat, 1), w.x(eat, 1, 16.5f), 1.35f);
        buffet(w, k, -3.6f, 3.6f, .92f, .7f, K::Metal, kSteel * .8f, kChrome, 6);
        NyPart& q = w.thing(k);
        for (int i = 0; i < 6; ++i) {
            const float x = -2.9f + 1.1f * (float)i;
            crate(q.of(K::Brushed), k, x - .42f, x + .42f, .92f, .99f, -.6f, -.12f, kSteel, 0);
            panel(q.of(K::Plaster), { k.at(x, .994f, -.36f), k.r, k.n, 0 }, -.36f, .36f, -.19f, .19f, 0,
                    i % 3 == 0   ? Vec3(.62f, .32f, .10f)
                    : i % 3 == 1 ? Vec3(.20f, .44f, .14f)
                                 : Vec3(.66f, .58f, .36f));
        }
        crate(q.of(K::Chrome), k, -3.6f, 3.6f, 1.36f, 1.39f, -.5f, .02f, kChrome, 0);
        for (float x : { -3.5f, 0.0f, 3.5f }) rod(q.of(K::Chrome), k.at(x, .92f, -.45f), k.at(x, 1.36f, -.45f), .016f, .016f, kChrome, 6);
        for (float d : { .10f, .20f, .30f }) rod(q.of(K::Chrome), k.at(-3.6f, .84f, d), k.at(3.6f, .84f, d), .014f, .014f, kChrome, 6);
        serve(w, k, 1.0f, .85f, NyUse::Look, 0, "The Thursday stew");
        stock(w.h, shifted(w.wallOf(eat, 1), 0, .035f), w.x(eat, 1, 19.6f), w.x(eat, 1, 13.4f), 1.5f, 1, .4f, .3f, Goods::Tins, kSteel);
        for (int r = 0; r < 3; ++r) {
            const Face t = w.stand(21.6f, kFoot, 13.2f + 2.9f * (float)r, kToFront);
            NyPart& p = w.thing(t);
            crate(p.of(K::Wood), t, -2.4f, 2.4f, .71f, .75f, -.38f, .38f, kSun * 1.0f, 0);
            for (float x : { -1.8f, 1.8f }) {
                beam(p.of(K::Brushed), t.at(x - .3f, .02f, -.3f), t.at(x + .3f, .71f, -.3f), .018f, kSteel);
                beam(p.of(K::Brushed), t.at(x + .3f, .02f, .3f), t.at(x - .3f, .71f, .3f), .018f, kSteel);
            }
            solidOn(w.s, t, -2.4f, 2.4f, 0, .75f, -.38f, .38f);
            for (float e : { -1.0f, 1.0f })
                for (int i = 0; i < 6; ++i) {
                    const float x = -2.0f + .8f * (float)i;
                    lathe(p.of(K::Plaster), t.at(x, .40f, .72f * e), { { .16f, -.03f }, { .17f, 0 }, { .16f, .03f }, { 0, .035f } },
                            kCrayon[(size_t)(i + r) % 6], 10);
                    rod(p.of(K::Brushed), t.at(x, 0, .72f * e), t.at(x, .37f, .72f * e), .03f, .03f, kSteel, 6);
                    if ((i * 3 + r) % 4 == 0) {
                        crate(p.of(K::Plaster), t, x - .17f, x + .17f, .75f, .765f, .10f * e + .1f * e - .11f, .10f * e + .1f * e + .11f,
                                kCrayon[(size_t)i % 6], 0);
                        lathe(p.of(K::Paper), t.at(x + .1f, .765f, .2f * e), { { .03f, 0 }, { .035f, .1f }, { 0, .1f } }, kPaper, 8);
                    }
                }
            if (r == 1) sit(w, shifted(turnedBack(t), 0, .72f), 0, 0, "A stool in the lunch room");
        }
        drawings(w, w.wallOf(eat, 2), w.x(eat, 2, 26.6f), 11, 1.7f, 55);
        for (float u : { 20.4f, 25.0f })
            for (float v : { 13.8f, 19.0f }) tubes(w, u, 3.9f, v, 1.5f, true, (u < 22) == (v < 16) ? 100.0f : 0.0f);
    }

    // ---- the gym: a court, bars, ropes, a horse nobody clears
    {
        Mesh& p = w.h.form(C, 32).of(K::Plaster);
        const float y = kFoot + .012f, u0 = 5.2f, u1 = 23.2f, v0 = 25.6f, v1 = 40.4f, vm = 33.0f;
        const Vec3 line(.66f, .66f, .62f);
        auto strip = [&](float a, float b, float c, float d, float up = 0) { flat(w.h, p, a, b, c, d, y + up, true, line); };
        strip(u0, u1, v0, v0 + .06f);
        strip(u0, u1, v1 - .06f, v1);
        strip(u0, u0 + .06f, v0 + .06f, v1 - .06f);
        strip(u1 - .06f, u1, v0 + .06f, v1 - .06f);
        strip(C - .03f, C + .03f, v0 + .06f, v1 - .06f);
        auto arc = [&](float cu, float cv, float r, float a0, float a1, int n) {
            for (int i = 0; i < n; ++i) {
                const float a = lerpf(a0, a1, (float)i / (float)n), b = lerpf(a0, a1, (float)(i + 1) / (float)n);
                facing(p, kUp, w.h.at(cu + r * std::cos(a), y + .006f, cv + r * std::sin(a)),
                        w.h.at(cu + r * std::cos(b), y + .006f, cv + r * std::sin(b)),
                        w.h.at(cu + (r - .06f) * std::cos(b), y + .006f, cv + (r - .06f) * std::sin(b)),
                        w.h.at(cu + (r - .06f) * std::cos(a), y + .006f, cv + (r - .06f) * std::sin(a)), line);
            }
        };
        arc(C, vm, 1.8f, 0, TWO_PI, 30);
        for (int s = 0; s < 2; ++s) {
            const float e = s ? -1.0f : 1.0f, g = s ? u1 : u0, k = g + 4.9f * e;
            flat(w.h, p, std::min(g + .06f * e, k), std::max(g + .06f * e, k), vm - 1.8f, vm + 1.8f, y - .004f, true, kSky * .8f);
            strip(std::min(k, k + .06f * e), std::max(k, k + .06f * e), vm - 1.8f, vm + 1.8f);
            arc(k, vm, 1.8f, s ? HALF_PI : -HALF_PI, s ? 3 * HALF_PI : HALF_PI, 16);
        }
        // The hoops hang from the wall on long arms: the court stops short of it.
        for (int side : { 3, 1 }) {
            const Face b = w.wallOf(gym, side), h = shifted(b, w.x(gym, side, vm), 4.6f);
            hoop(w, h, 0);
            Mesh& m = w.h.things.at(h.o).of(K::Metal);
            for (float x : { -.5f, .5f }) {
                beam(m, h.at(x, 3.7f, 0), h.at(x, 3.9f, -4.6f), .035f, kSteel);
                beam(m, h.at(x, 3.7f, 0), h.at(x, 5.8f, -4.6f), .025f, kSteel);
                beam(m, h.at(x, 2.72f, .0f), h.at(x, 3.72f, 0), .025f, kSteel);
            }
        }
        wallBars(w, w.wallOf(gym, 2), w.x(gym, 2, 2.0f), w.x(gym, 2, 11.4f));
        wallBars(w, w.wallOf(gym, 2), w.x(gym, 2, 17.0f), w.x(gym, 2, 26.4f));
        {
            const Face b = w.wallOf(gym, 2);
            clockOn(w, b, w.x(gym, 2, C), 5.4f, .45f);
            NyPart& q = w.h.things.at(b.at(w.x(gym, 2, C), 4, 0));
            const float x = w.x(gym, 2, C);
            bar(q.of(K::Enamel), b, x - 1.5f, x + 1.5f, 3.2f, 4.6f, 0, .12f, kBlack * 1.8f, 0);
            written(q.of(K::Paper), b, x - .75f, 4.25f, .18f, 1.2f, "HOME", .125f, kPaper);
            written(q.of(K::Paper), b, x + .75f, 4.25f, .18f, 1.2f, "GUESTS", .125f, kPaper);
            written(q.glow, b, x - .75f, 3.45f, .6f, 1.0f, "48", .125f, Vec3(1, .30f, .08f));
            written(q.glow, b, x + .75f, 3.45f, .6f, 1.0f, "47", .125f, Vec3(1, .30f, .08f));
            named(q.of(K::Plaster), b, x, 6.3f, .6f, 9, "ONE SEVENTEEN PIGEONS", .03f, kSky);
        }
        for (int i = 0; i < 4; ++i) {
            Mesh& m = w.h.thing(3.0f, 26.5f + 1.2f * (float)i).of(K::Plaster);
            const Vec3 a = w.h.at(2.6f, 7.7f, 26.4f + 1.2f * (float)i);
            rod(m, a - kUp * 6.9f, a, .022f, .022f, Vec3(.52f, .42f, .24f), 6);
            ball(m, a - kUp * 6.95f, Vec3(.05f, .08f, .05f), Vec3(.46f, .36f, .2f), 4, 7);
        }
        {
            const Face h = w.stand(3.0f, kFoot, 36.4f, kToRight);
            NyPart& q = w.thing(h);
            blob(q.of(K::Hide), h.at(0, 1.02f, 0), h.r * .82f, kUp * .20f, h.n * .19f, kLeather * 1.5f, 6, 12);
            for (float x : { -.5f, .5f })
                for (float d : { -.2f, .2f }) beam(q.of(K::Softwood), h.at(x, .92f, d * .5f), h.at(x * 1.25f, 0, d * 1.7f), .035f, kPine);
            solidOn(w.s, h, -.8f, .8f, 0, 1.2f, -.3f, .3f);
            look(w, h, 0, 1.0f, "The vaulting horse");
            for (int i = 0; i < 3; ++i)
                block(q.of(K::Plaster), h.at(-2.6f, .05f + .09f * (float)i, .1f * (float)i), h.r * .7f, kUp * .042f, h.n * 1.0f,
                        i & 1 ? kSky : kSky * .8f);
            solidOn(w.s, h, -3.3f, -1.9f, 0, .27f, -1.0f, 1.2f);
        }
        {
            const Face b = shifted(w.wallOf(gym, 1), w.x(gym, 1, 37.4f));
            NyPart& q = w.thing(b);
            for (float h : { .3f, .95f })
                for (float d : { .08f, .42f }) beam(q.of(K::Brushed), b.at(-1.0f, h, d), b.at(1.0f, h, d), .014f, kSteel);
            for (float x : { -1.0f, 1.0f })
                for (float d : { .08f, .42f }) beam(q.of(K::Brushed), b.at(x, 0, d), b.at(x, 1.2f, d), .018f, kSteel);
            for (int i = 0; i < 12; ++i)
                ball(q.of(K::Plaster), b.at(-.8f + .32f * (float)(i % 6), i < 6 ? .43f : 1.08f, .25f), Vec3(.125f, .125f, .125f),
                        i % 3 ? Vec3(.66f, .28f, .08f) : kLinen, 6, 10);
            solidOn(w.s, b, -1.02f, 1.02f, 0, 1.2f, 0, .44f);
        }
        for (int i = 0; i < 2; ++i) {
            const float x0 = i ? 17.6f : 2.0f;
            bench(w, w.wallOf(gym, 0), w.x(gym, 0, x0), w.x(gym, 0, x0 + 7.4f), kPine, false);
        }
        sit(w, w.wallOf(gym, 0), w.x(gym, 0, 6.0f), .70f, "The bench, where the substitutes live");
        for (float v : { 26.0f, 33.0f, 40.0f })
            for (float u : { 6.4f, C, 22.0f }) {
                NyPart& q = w.h.form(u, v);
                lathe(q.of(K::Brushed), w.h.at(u, 7.0f, v), { { .30f, 0 }, { .24f, .18f }, { .06f, .34f }, { .02f, .8f } }, kSteel, 11);
                lathe(q.glow, w.h.at(u, 7.0f, v), { { 0, .01f }, { .29f, .012f } }, kDay, 11);
                if (((int)u + (int)v) % 2 == 0 || u == C) w.h.lamp(w.h.at(u, 6.7f, v), 150, 15, kDay);
            }
    }
    w.label("Public School 117", C, 12);
}

void bath(const Plan& plan, NyDetail& out) {
    Works w(out, plan, 701);
    const float W = plan.w, C = .5f * W, R = W - .35f, D = 1.35f; // D: the deck; a pool here is raised, not dug, for the subway has the ground
    const Sheet& p0 = kPool;
    const int front = w.volume({ 0, W, 0, 11.0f, .9f, 19.2f }, K::Stone, kLime, 1.0f),
              back = w.volume({ 0, W, 0, 8.6f, 19.2f, 51.6f }, K::Brick, kBrickBuff, .8f);
    (void)back;
    w.base(front, K::Granite, kGranite, .9f);
    Finish tile = finish(kTileWhite, 1.7f, kAqua, Ground::Checks, kTileWhite, kAqua);
    tile.dress.skin = K::Stone;
    tile.dress.dadoSkin = K::Stone;
    tile.grain = .28f;
    tile.dress.crown = .2f;
    Finish wet = tile;
    wet.dress.dadoCol = kAqua * 1.3f;
    wet.grain = .24f;
    wet.dress.crown = 0;
    wet.fa = Vec3(.42f, .52f, .52f);
    wet.fb = kTileWhite;
    Finish hall_ = finish(kTileWhite, 1.4f, kAqua * .9f, Ground::Checks, kTileWhite, Vec3(.36f, .52f, .54f));
    hall_.dress.skin = K::Stone;
    hall_.dress.dadoSkin = K::Stone;
    hall_.grain = .3f;
    hall_.dress.crown = 0;
    hall_.ceiling = kCream;
    const int lobby = w.space({ .35f, R, kFoot, 4.4f, 1.3f, 8.5f }, tile, "Bath house hall", .32f, .4f),
              men = w.space({ .35f, 6.1f, kFoot, 3.7f, 8.85f, 18.9f }, wet, "Men's changing room", .28f, .4f),
              women = w.space({ 6.55f, R, kFoot, 3.7f, 8.85f, 18.9f }, wet, "Women's changing room", .28f, .4f);
    const int pool = w.space({ .35f, R, D, 7.6f, 19.5f, 51.0f }, hall_, "Swimming bath", .3f, .25f);
    const Box3 basin_{ p0.u0, p0.u1, kFoot, D, kPoolV0, kPoolV1 };
    w.at(pool).holes.push_back(basin_);
    w.carve(basin_);
    w.door(lobby, 0, C - 1.1f, C + 1.1f, 2.9f, kGranite, .16f);
    w.door(lobby, 2, 2.6f, 4.0f, 2.3f, kAqua, .10f);
    w.door(lobby, 2, 8.7f, 10.1f, 2.3f, kAqua, .10f);
    w.door(pool, 0, 4.4f, 5.8f, 2.2f, kAqua, .10f);
    w.door(pool, 0, 6.9f, 8.3f, 2.2f, kAqua, .10f);
    for (float u : { 2.4f, C, W - 2.4f }) w.window(front, 0, u - .8f, u + .8f, 6.0f, 8.8f, 3, 4, kIron, kGranite);
    for (float u : { 2.3f, W - 2.3f }) w.window(front, 0, u - .7f, u + .7f, 1.6f, 3.6f, 2, 3, kIron, kGranite);
    w.windows(back, 2, 1.0f, W - 1.0f, 3, 2.2f, 3.6f, 6.8f, 3, 4, kIron, kLime);
    w.raise();

    const Face f = w.outer(front, 0);
    {
        NyPart& q = w.s.fine.at(f.at(6, 0, 0));
        Mesh& st = q.of(K::Stone);
        course(w, f, 0, W, 4.6f, .5f, .35f, kLime);
        course(w, f, 0, W, 9.9f, .9f, .8f, kLime);
        dentils(st, f, .1f, W - .1f, 9.66f, .2f, .2f, .2f, 0, .28f, kLime);
        for (float u : { .55f, 4.3f, W - 4.3f, W - .55f }) pilasterOn(w, f, u, .30f, 5.1f, 9.6f, .14f, kLime * 1.04f);
        const float x = W - C;
        for (float e : { -1.55f, 1.55f }) { crate(st, f, x + e - .3f, x + e + .3f, 0, 3.4f, 0, .4f, kLime * 1.05f); }
        bar(st, f, x - 2.0f, x + 2.0f, 3.4f, 4.3f, 0, .5f, kLime * 1.05f, 0);
        written(q.of(K::Ironwork), shifted(f, 0, .5f), x, 3.66f, .40f, 3.6f, "PUBLIC BATHS", .012f, kIron);
        for (float u : { 2.4f, x, W - 2.4f })
            for (int i = 0; i < 9; ++i) {
                const float a = PI * (float)i / 8.0f, r = .8f;
                ball(st, f.at(u + r * std::cos(a), 9.05f + .35f * std::sin(a), .08f), Vec3(.09f, .09f, .09f), kLimeDark, 4, 7);
            }
        // Two fish in relief, for those who cannot read.
        for (float e : { -1.0f, 1.0f }) {
            const Vec3 c = f.at(x + 3.95f * e, 4.08f, .06f);
            blob(q.of(K::Metal), c, f.r * .38f, kUp * .16f, f.n * .08f, kAqua * 1.3f, 5, 12);
            tri(q.of(K::Metal), f.n, c + f.r * (.30f * e) + f.n * .02f, c + f.r * (.62f * e) + kUp * .20f + f.n * .02f,
                    c + f.r * (.62f * e) - kUp * .20f + f.n * .02f, kAqua * 1.3f);
            ball(q.of(K::GoldLeaf), c - f.r * (.24f * e) + kUp * .05f + f.n * .06f, Vec3(.025f, .025f, .02f), kGold, 4, 6);
            nya::lantern(w.s, f, x + 2.2f * e, 2.7f, .6f, kIron);
        }
    }
    // Skylights over the water: they stand on the roof and shine down as panels in the ceiling.
    for (int i = 0; i < 5; ++i) {
        const float v = 25.4f + 4.8f * (float)i;
        NyPart& q = w.h.form(C, v);
        Mesh& m = q.of(K::Metal);
        const Box3 b{ C - 2.4f, C + 2.4f, 7.44f, 7.6f, v - 1.3f, v + 1.3f };
        for (int k = 0; k < 6; ++k)
            for (int s = 0; s < 3; ++s)
                flat(w.h, q.glow, b.u0 + .8f * (float)k + .03f, b.u0 + .8f * (float)(k + 1) - .03f, b.v0 + .867f * (float)s + .03f,
                        b.v0 + .867f * (float)(s + 1) - .03f, 7.585f, false, Vec3(.56f, .68f, .72f));
        for (int k = 0; k <= 6; ++k) beam(m, w.h.at(b.u0 + .8f * (float)k, 7.57f, b.v0), w.h.at(b.u0 + .8f * (float)k, 7.57f, b.v1), .03f, kIron);
        for (int s = 0; s <= 3; ++s)
            beam(m, w.h.at(b.u0, 7.56f, b.v0 + .867f * (float)s), w.h.at(b.u1, 7.56f, b.v0 + .867f * (float)s), .025f, kIron);
        w.h.lamp(w.h.at(C, 7.0f, v), 85, 13, kDay);
    }

    {
        const Face d = w.stand(C, kFoot, 6.1f, kToFront);
        buffet(w, d, -1.6f, 1.6f, 1.08f, .7f, K::Marble, kAqua * 1.2f, kMarble, 4);
        NyPart& q = w.thing(d);
        till(q, turnedBack(d), .9f, 1.08f, -.25f);
        for (int i = 0; i < 5; ++i)
            crate(q.of(K::Linen), d, -1.4f, -1.0f, 1.08f + .06f * (float)i, 1.135f + .06f * (float)i, -.55f, -.2f, i & 1 ? kLinen : kAqua * 1.8f,
                    0);
        serve(w, d, 0, .8f, NyUse::Look, 0, "A towel and a key, ten cents");
        signOver(w, w.wallOf(lobby, 2), w.x(lobby, 2, 3.3f), 2.65f, .2f, "MEN", kAqua * .7f, kPaper);
        signOver(w, w.wallOf(lobby, 2), w.x(lobby, 2, 9.4f), 2.65f, .2f, "WOMEN", kAqua * .7f, kPaper);
        painting(w.h, w.wallOf(lobby, 2), w.x(lobby, 2, C), 1.9f, 2.6f, 1.6f, Picture::Harbour, kBrass);
        bench(w, w.wallOf(lobby, 1), w.x(lobby, 1, 6.6f), w.x(lobby, 1, 3.0f), kOak, true);
        bench(w, w.wallOf(lobby, 3), w.x(lobby, 3, 3.0f), w.x(lobby, 3, 6.6f), kOak, true);
        sit(w, w.wallOf(lobby, 3), w.x(lobby, 3, 4.8f), .75f, "Bench in the bath house");
        clockOn(w, w.wallOf(lobby, 0), w.x(lobby, 0, C), 3.7f, .3f);
        for (float u : { 3.4f, W - 3.4f }) globe(w, u, 4.4f, 4.4f, .22f, 100, .7f);
    }
    for (int k = 0; k < 2; ++k) {
        const int room = k ? women : men;
        const Box3 b = w.at(room).b;
        const int outer_ = k ? 1 : 3, inner_ = k ? 3 : 1;
        const Vec3 col = k ? Vec3(.56f, .26f, .20f) : Vec3(.12f, .30f, .36f);
        // Cubicles down one side, half a door on each; lockers and a bench on the other; showers by the stair.
        const Face c = w.wallOf(room, outer_);
        for (int i = 0; i <= 4; ++i) {
            const float x = w.x(room, outer_, 10.4f + 1.15f * (float)i);
            NyPart& q = w.h.things.at(c.at(x, 0, .5f));
            crate(q.of(K::Wood), c, x - .025f, x + .025f, .15f, 2.0f, .035f, 1.15f, col, 0);
            solidOn(w.s, c, x - .031f, x + .031f, 0, 2.0f, 0, 1.15f, Surface::Wood);
            if (i < 4) {
                const float m = w.x(room, outer_, 10.4f + 1.15f * ((float)i + .5f));
                if (i % 2) {
                    crate(q.of(K::Wood), c, m - .5f, m + .5f, .45f, 1.7f, 1.11f, 1.15f, col * 1.4f, 0);
                    solidOn(w.s, c, m - .5f, m + .5f, 0, 1.7f, 1.08f, 1.15f, Surface::Wood);
                }
                crate(q.of(K::Softwood), c, m - .5f, m + .5f, .42f, .46f, .04f, .40f, kPine, 0);
                rod(q.of(K::Bronze), c.at(m, 1.6f, .03f), c.at(m, 1.6f, .12f), .012f, .012f, kBrass, 6);
                if (i % 3 == 0) block(q.of(K::Linen), c.at(m, 1.3f, .09f), c.r * .14f, kUp * .32f, c.n * .035f, i ? kLinen : kSky);
            }
        }
        const Face l = w.wallOf(room, inner_);
        const float a0 = w.x(room, inner_, 9.3f), a1 = w.x(room, inner_, 14.1f);
        lockers(w, l, std::min(a0, a1), 12, col * 1.3f, 1.85f);
        {
            const float u = k ? b.u0 + 1.55f : b.u1 - 1.55f;
            const Face s = w.stand(u, kFoot, 11.6f, k ? kToRight : kToLeft);
            NyPart& q = w.thing(s);
            crate(q.of(K::Softwood), s, -1.4f, 1.4f, .42f, .46f, -.16f, .16f, kPine, 0);
            for (float x : { -1.2f, 1.2f }) crate(q.of(K::Brushed), s, x - .03f, x + .03f, 0, .42f, -.13f, .13f, kSteel, kNoFoot);
            solidOn(w.s, s, -1.4f, 1.4f, 0, .46f, -.14f, .14f, Surface::Wood);
            if (!k) sit(w, s, 0, .62f, "Bench between the lockers");
        }
        // Up to the deck: seven risers in the corner that has the door.
        const float s0 = k ? 6.6f : 4.1f, s1 = k ? 8.6f : 6.06f;
        Mesh& st = w.h.form(.5f * (s0 + s1), 18).of(K::Stone);
        for (int i = 0; i < 7; ++i) {
            const float y1 = kFoot + (D - kFoot) * (float)(i + 1) / 7.0f, v0 = 16.8f + .3f * (float)i, v1 = i == 6 ? 18.9f : v0 + .3f;
            w.s.solid(s0, s1, kFoot, y1, v0, v1);
            w.s.box(st, s0, s1, kFoot, y1, v0, v1 - .001f, i & 1 ? kTileWhite * .92f : kTileWhite);
        }
        const float open = k ? s1 : s0;
        Mesh& m = w.h.thing(open, 17.6f).of(K::Metal);
        beam(m, w.h.at(open, kFoot + .95f, 16.8f), w.h.at(open, D + .95f, 18.6f), .025f, kBrass);
        for (int i = 0; i < 4; ++i) {
            const float v = 16.85f + .55f * (float)i;
            beam(m, w.h.at(open, kFoot + .1f, v), w.h.at(open, kFoot + .95f + (D - kFoot) * (v - 16.8f) / 1.8f, v), .016f, kBrass);
        }
        {
            const Face o = w.wallOf(room, 2);
            for (int i = 0; i < 2; ++i) {
                const float u = k ? 9.7f + 1.5f * (float)i : 1.2f + 1.5f * (float)i;
                shower(w, o, w.x(room, 2, u));
                const float x = w.x(room, 2, u + .75f);
                if (i == 0) {
                    crate(w.h.things.at(o.at(x, 0, 0)).of(K::Marble), o, x - .04f, x + .04f, 0, 1.9f, .035f, 1.1f, kMarble);
                    solidOn(w.s, o, x - .04f, x + .04f, 0, 1.9f, 0, 1.1f);
                }
                lathe(w.h.things.at(o.at(w.x(room, 2, u), 0, .6f)).of(K::Metal), o.at(w.x(room, 2, u), .012f, .6f),
                        { { .09f, 0 }, { .085f, .004f }, { 0, .004f } }, kSteel, 11);
            }
        }
        basin(w, c, w.x(room, outer_, 16.3f), true);
        for (float v : { 11.2f, 16.0f }) globe(w, .5f * (b.u0 + b.u1), 3.7f, v, .17f, 75, .35f);
    }

    // ---- the pool
    {
        const Box3 b = basin_;
        NyPart& q = w.h.form(C, 35);
        Mesh& t = q.of(K::Stone);
        const Vec3 pale(.40f, .62f, .64f);
        for (int i = 0; i < 12; ++i) {
            const float a = b.v0 + 2.0f * (float)i;
            NyPart& r = w.h.form(C, a);
            Mesh& m = r.of(K::Stone);
            flat(w.h, m, b.u0, b.u1, a, a + 2, kFoot + .004f, true, i & 1 ? pale : pale * .95f);
            for (int s : { 0, 1 }) {
                const Face g = s ? w.stand(b.u1, 0, a, kToLeft) : w.stand(b.u0, 0, a + 2, kToRight);
                const float x0 = dot(w.h.at(0, 0, a) - g.o, g.r), x1 = dot(w.h.at(0, 0, a + 2) - g.o, g.r);
                panel(m, g, std::min(x0, x1), std::max(x0, x1), kFoot, D - .22f, .0f, pale);
                panel(m, g, std::min(x0, x1), std::max(x0, x1), D - .22f, D, .0f, kAqua * .8f);
            }
        }
        {
            const Face g = w.stand(b.u0, 0, b.v0, kToBack), e = w.stand(b.u1, 0, b.v1, kToFront);
            for (const Face& s : { g, e }) {
                const float x0 = dot(w.h.at(b.u0, 0, 0) - s.o, s.r), x1 = dot(w.h.at(b.u1, 0, 0) - s.o, s.r);
                panel(t, s, std::min(x0, x1), std::max(x0, x1), kFoot, D, 0, pale);
            }
        }
        for (int i = 0; i < 3; ++i) {
            const float u = b.u0 + (b.u1 - b.u0) * (.2f + .3f * (float)i);
            flat(w.h, t, u - .11f, u + .11f, b.v0 + 3.0f, b.v1 - 1.6f, kFoot + .012f, true, kNavy * 2);
            flat(w.h, t, u - .4f, u + .4f, b.v1 - 1.6f, b.v1 - 1.38f, kFoot + .012f, true, kNavy * 2);
        }
        // Steps the whole width of the shallow end; the coping round it all.
        for (int i = 0; i < 6; ++i) {
            const float y1 = D - .2f * (float)(i + 1), v = b.v0 + .32f * (float)i;
            if (y1 < kFoot + .05f) break;
            w.s.solid(b.u0, b.u1, kFoot, y1, v, v + .32f);
            w.s.box(t, b.u0 + .001f, b.u1 - .001f, kFoot, y1, v + .001f, v + .32f, i & 1 ? pale : kTileWhite);
        }
        Mesh& st = w.h.form(C, 24).of(K::Stone);
        for (float u : { b.u0 - .32f, b.u1 })
            for (int i = 0; i < 8; ++i)
                w.s.box(st, u, u + .32f, D, D + .035f, b.v0 + 3.0f * (float)i + .008f, b.v0 + 3.0f * (float)(i + 1) - .008f, kMarble);
        for (float v : { b.v0 - .32f, b.v1 }) w.s.box(st, b.u0 - .32f, b.u1 + .32f, D, D + .035f, v, v + .32f, kMarble);
        for (float e : { b.u0, b.u1 }) {
            Mesh& m = w.h.thing(e, b.v1 - 2.5f).of(K::Metal);
            const float s = e < C ? 1.0f : -1.0f;
            for (float v : { b.v1 - 2.7f, b.v1 - 2.2f }) {
                rod(m, w.h.at(e + .09f * s, .3f, v), w.h.at(e + .09f * s, D + .75f, v), .02f, .02f, kChrome, 7);
                rod(m, w.h.at(e + .09f * s, D + .75f, v), w.h.at(e - .35f * s, D + .75f, v), .02f, .02f, kChrome, 7);
                rod(m, w.h.at(e - .35f * s, D + .75f, v), w.h.at(e - .35f * s, D + .03f, v), .02f, .02f, kChrome, 7);
            }
            for (int i = 0; i < 4; ++i)
                rod(m, w.h.at(e + .09f * s, .4f + .25f * (float)i, b.v1 - 2.7f), w.h.at(e + .09f * s, .4f + .25f * (float)i, b.v1 - 2.2f), .016f,
                        .016f, kChrome, 6);
        }
        { // the board over the deep end that children dare each other off
            const float v = b.v1 + .5f;
            NyPart& p = w.h.thing(C, v);
            Mesh& m = p.of(K::Metal);
            for (float e : { -.32f, .32f }) {
                beam(m, w.h.at(C + e, D + .03f, v + 1.4f), w.h.at(C + e, D + 1.0f, v + 1.4f), .035f, kChrome);
                beam(m, w.h.at(C + e, D + .03f, v), w.h.at(C + e, D + .98f, v), .035f, kChrome);
            }
            for (int i = 0; i < 3; ++i)
                rod(m, w.h.at(C - .32f, D + .28f + .25f * (float)i, v + 1.4f), w.h.at(C + .32f, D + .28f + .25f * (float)i, v + 1.4f), .02f, .02f,
                        kChrome, 6);
            block(p.of(K::Softwood), w.h.at(C, D + 1.03f, v - .55f), plan.r * .26f, kUp * .03f, plan.in * 2.0f, kPine * 1.4f);
            flat(w.h, p.of(K::Plaster), C - .22f, C + .22f, v - 2.5f, v + 1.3f, D + 1.068f, true, kSky);
            w.s.solid(C - .34f, C + .34f, D, D + 1.06f, v - .04f, v + 1.45f);
            look(w, w.stand(C, D, 50.5f, kToBack), 0, .0f, "The board");
            w.s.out.places.back().yaw = std::atan2(-plan.in.x, -plan.in.z);
        }
        for (int side : { 1, 3 }) {
            const Face g = w.wallOf(pool, side);
            bench(w, g, w.x(pool, side, 24.9f), w.x(pool, side, 27.6f), kPine, false);
            bench(w, g, w.x(pool, side, 38.9f), w.x(pool, side, 41.6f), kPine, false);
            for (int i = 0; i < 3; ++i) {
                const float x = w.x(pool, side, 22.75f + 10.5f * (float)i);
                NyPart& r = w.h.things.at(g.at(x, 1.6f, 0));
                for (int k = 0; k < 16; ++k) {
                    const float a = TWO_PI * (float)k / 16.0f, c = TWO_PI * (float)(k + 1) / 16.0f;
                    rod(r.of(K::Plaster), g.at(x + .30f * std::cos(a), 1.75f + .30f * std::sin(a), .09f),
                            g.at(x + .30f * std::cos(c), 1.75f + .30f * std::sin(c), .09f), .055f, .055f, k % 4 ? kLinen : kRed, 7);
                }
            }
            for (int i = 0; i < 9; ++i) pilasterOn(w, g, w.x(pool, side, 21.0f + 3.5f * (float)i), .24f, 0, 6.2f, .12f, kTileWhite * .96f);
        }
        sit(w, w.wallOf(pool, 3), w.x(pool, 3, 26.2f), .70f, "Bench by the water");
        look(w, w.stand(1.4f, D, 36.0f, kToLeft), 0, .0f, "The water, warm as promised");
        signOver(w, w.wallOf(pool, 0), w.x(pool, 0, C), 3.4f, .28f, "NO RUNNING", kAqua * .7f, kPaper);
        clockOn(w, w.wallOf(pool, 2), w.x(pool, 2, C), 6.15f - 1.35f - 2.4f, .3f);
        {
            const Face g = w.wallOf(pool, 0);
            for (float u : { 2.0f, W - 2.0f }) {
                const float x = w.x(pool, 0, u);
                written(w.h.things.at(g.at(x, 1, 0)).of(K::Plaster), g, x, 1.9f, .3f, 1.6f, u < C ? "SHALLOW" : "3 FEET", .01f, kAqua * .7f);
            }
        }
    }
    w.label("Public Baths", C, 10);
}

}} // namespace pm::nyciv
