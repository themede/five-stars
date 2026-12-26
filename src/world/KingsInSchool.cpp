// KingsInSchool.cpp - School No. 9 on Elder Street: a corridor of paper suns and lost
// mittens, five rooms off it, a lunch counter, and behind it the yard: painted games, a
// court, iron things to climb, a handball wall, beds the second form weeds.
#include "KingsInYards.h"
#include <cmath>

namespace pm { namespace kingsin {
namespace {
const Vec3 kCrayons[6] = { { .60f, .08f, .06f }, { .08f, .24f, .56f }, { .62f, .44f, .05f }, { .08f, .38f, .16f }, { .52f, .20f, .42f },
    { .60f, .26f, .05f } };

void drawings(House& w, const Face& f, float x0, float x1, float y, int rows, uint32_t seed) {
    // What was made this term: a house, a sun, a person with long arms, a boat, a dog.
    Dice g(seed);
    Mesh& m = w.small.at(f.at(.5f * (x0 + x1), 0, 0)).of(K::Plaster);
    const int n = (int)((x1 - x0) / .46f);
    for (int r = 0; r < rows; ++r)
        for (int i = 0; i < n; ++i) {
            const float cx = x0 + (x1 - x0) * ((float)i + .5f) / (float)n + g.in(-.03f, .03f), cy = y + .40f * (float)r + g.in(-.03f, .03f);
            const Vec3 c = kCrayons[g.n(6)], e = kCrayons[g.n(6)];
            const float d = .016f;
            panel(m, f, cx - .17f, cx + .17f, cy - .13f, cy + .13f, .010f, kPaper * g.in(.92f, 1.05f));
            auto dot_ = [&](float x, float yy, float rr, const Vec3& col) {
                for (int k = 0; k < 8; ++k)
                    tri(m, f.n, f.at(cx + x, cy + yy, d),
                        f.at(cx + x + rr * std::cos(TWO_PI * (float)k / 8), cy + yy + rr * std::sin(TWO_PI * (float)k / 8), d),
                        f.at(cx + x + rr * std::cos(TWO_PI * (float)(k + 1) / 8), cy + yy + rr * std::sin(TWO_PI * (float)(k + 1) / 8), d), col);
            };
            switch (g.n(5)) {
            case 0:
                panel(m, f, cx - .08f, cx + .06f, cy - .10f, cy + .01f, d, c);
                tri(m, f.n, f.at(cx - .11f, cy + .01f, d + .003f), f.at(cx + .09f, cy + .01f, d + .003f), f.at(cx - .01f, cy + .09f, d + .003f), e);
                panel(m, f, cx - .03f, cx + .01f, cy - .10f, cy - .04f, d + .004f, kPaper);
                break;
            case 1:
                dot_(0, 0, .055f, kYellow);
                for (int k = 0; k < 8; ++k) {
                    const float a = TWO_PI * (float)k / 8;
                    beam(m, f.at(cx + .07f * std::cos(a), cy + .07f * std::sin(a), d), f.at(cx + .11f * std::cos(a), cy + .11f * std::sin(a), d),
                        .005f, kYellow);
                }
                break;
            case 2:
                dot_(0, .06f, .035f, e);
                beam(m, f.at(cx, cy + .02f, d), f.at(cx, cy - .05f, d), .006f, c);
                for (float s : { -1.0f, 1.0f }) {
                    beam(m, f.at(cx, cy, d), f.at(cx + .13f * s, cy + .03f, d), .005f, c);
                    beam(m, f.at(cx, cy - .05f, d), f.at(cx + .04f * s, cy - .11f, d), .005f, c);
                }
                break;
            case 3:
                facing(m, f.n, f.at(cx - .11f, cy - .03f, d), f.at(cx - .07f, cy - .08f, d), f.at(cx + .07f, cy - .08f, d),
                    f.at(cx + .11f, cy - .03f, d), c);
                tri(m, f.n, f.at(cx, cy - .02f, d), f.at(cx + .09f, cy - .02f, d), f.at(cx, cy + .10f, d), e);
                break;
            default:
                panel(m, f, cx - .08f, cx + .05f, cy - .05f, cy + .01f, d, c);
                dot_(.07f, .03f, .035f, c);
                for (float s : { -.07f, -.03f, .01f, .04f }) beam(m, f.at(cx + s, cy - .05f, d), f.at(cx + s, cy - .10f, d), .006f, c);
                break;
            }
        }
}
void lunchTable(House& w, float u, float v, int seed) {    // a long table with its benches in one piece, trays
    const Face t = w.free(u, v, kToRight, kFoot);
    NyPart& q = w.thing(t);
    crate(q.of(K::Plaster), t, -1.5f, 1.5f, .70f, .74f, -.38f, .38f, seed & 1 ? kMint : kSkyBlue * 1.3f, 0);
    solidOn(w.s, t, -1.5f, 1.5f, .3f, .74f, -.38f, .38f);
    for (float s : { -1.0f, 1.0f }) {
        crate(q.of(K::Plaster), t, -1.5f, 1.5f, .42f, .45f, s * .72f - .14f, s * .72f + .14f, kSlate * 2.4f, 0);
        for (float x : { -1.1f, 1.1f }) {
            beam(q.of(K::Brushed), t.at(x, 0, s * .72f), t.at(x, .43f, s * .72f), .018f, kSteel);
            beam(q.of(K::Brushed), t.at(x, .10f, 0), t.at(x, .10f, s * .72f), .018f, kSteel);
            beam(q.of(K::Brushed), t.at(x, 0, s * .2f), t.at(x, .70f, s * .2f), .018f, kSteel);
        }
        for (int i = 0; i < 4; ++i)
            if ((i * 3 + seed + (s > 0)) % 4) {
                const float x = -1.15f + .76f * (float)i;
                crate(q.of(K::Plaster), t, x - .18f, x + .18f, .744f, .758f, s * .21f - .12f, s * .21f + .12f, kCrayons[(i + seed) % 6] * .8f, 0);
                ball(q.of(K::Plaster), t.at(x - .07f, .775f, s * .2f), Vec3(.05f, .02f, .05f), kFoam, 3, 7);
                crate(q.of(K::Paper), t, x + .05f, x + .11f, .758f, .86f, s * .2f - .03f, s * .2f + .03f, i & 1 ? kPaper : kRed, 0);
                ball(q.of(K::Moulded), t.at(x + .02f, .78f, s * .27f), Vec3(.03f, .03f, .03f), i & 1 ? kRed : kYellow, 4, 6);
                static const char* const say[6] = { "trades a pickle for a biscuit", "will not touch the peas", "tells it with sound effects",
                    "makes milk come out of a friend", "saves the crust for the pigeons", "counts who likes whom" };
                const Face sitter = s > 0 ? turnedBack(shifted(t, x, .72f)) : shifted(t, x, -.72f);
                w.person(sitter, 0, 0, Act::Sit, say[(i * 2 + seed + (s > 0)) % 6], true);
            }
    }
}
void globeFrame(House& w, float u, float v, float r) {    // half a ball of bars, holes a child goes through
    Mesh& m = w.h.form(u, v).of(K::Metal);
    auto at = [&](int k, int j) {
        const float a = TWO_PI * (float)k / 10.0f, b = .5f * PI * (float)j / 4.0f;
        return w.h.at(u + r * std::cos(b) * std::cos(a), .06f + .92f * r * std::sin(b), v + r * std::cos(b) * std::sin(a));
    };
    for (int k = 0; k < 10; ++k)
        for (int j = 0; j < 4; ++j) {
            rod(m, at(k, j), at(k, j + 1), .022f, .022f, kCrayons[j], 6);
            if (j) rod(m, at(k, j), at(k + 1, j), .022f, .022f, kCrayons[(j + 2) % 6], 6);
        }
    for (int k = 0; k < 10; ++k) {
        const float a = TWO_PI * (float)k / 10.0f;
        const float x = u + r * .92f * std::cos(a), z = v + r * .92f * std::sin(a);
        w.s.solid(x - .07f, x + .07f, 0, .95f, z - .07f, z + .07f, Surface::Metal);
    }
}
void slide(House& w, const Face& f, const Vec3& col) {    // ladder at d = 0, down along +d
    NyPart& q = w.thing(f);
    Mesh& m = q.of(K::Metal);
    for (float s : { -.27f, .27f }) {
        rod(m, f.at(s, 0, 0), f.at(s, 2.75f, .65f), .022f, .022f, col, 6);
        rod(m, f.at(s, 0, 1.5f), f.at(s, 1.9f, 1.25f), .022f, .022f, col, 6);
        beam(m, f.at(s, 2.72f, .65f), f.at(s, 2.72f, 1.3f), .02f, col);
        beam(m, f.at(s, 2.72f, 1.3f), f.at(s, 1.92f, 1.3f), .02f, col);
    }
    for (int i = 1; i < 8; ++i) beam(m, f.at(-.27f, .25f * (float)i, .06f * (float)i), f.at(.27f, .25f * (float)i, .06f * (float)i), .016f, kSteel);
    crate(m, f, -.28f, .28f, 1.86f, 1.90f, .50f, 1.30f, kSteel, 0);
    Vec3 p = f.at(0, 1.90f, 1.30f);
    for (int i = 1; i <= 8; ++i) {
        const float t = (float)i / 8.0f;
        const Vec3 n = f.at(0, lerpf(1.90f, .34f, t) - .16f * std::sin(PI * t), 1.30f + 3.0f * t),
                   up = normalize(cross(n - p, f.r)) * (dot(cross(n - p, f.r), kUp) > 0 ? 1.0f : -1.0f);
        facing(m, up, p - f.r * .25f, p + f.r * .25f, n + f.r * .25f, n - f.r * .25f, kChrome);
        facing(m, up * -1.0f, p - f.r * .25f - up * .02f, p + f.r * .25f - up * .02f, n + f.r * .25f - up * .02f, n - f.r * .25f - up * .02f, kSteel);
        for (float s : { -.26f, .26f }) beam(m, p + f.r * s + up * .06f, n + f.r * s + up * .06f, .025f, col);
        p = n;
    }
    solidOn(w.s, f, -.3f, .3f, 0, 1.9f, 0, 1.4f, Surface::Metal);
    solidOn(w.s, f, -.28f, .28f, 0, .9f, 1.4f, 3.6f, Surface::Metal);
    solidOn(w.s, f, -.28f, .28f, 0, .36f, 3.6f, 4.3f, Surface::Metal);
}
}

void school(const nya::Plan& plan, NyDetail& out) {
    House w(out, plan, Place::School);
    const float W = plan.w, h = 4.1f, L = 4.9f, R = W - .7f, b0 = 13.3f, b1 = 23.4f;
    const Vec3 brick(.47f, .21f, .13f), stone = kLime, green = kBottle * 1.9f;
    const int v = w.volume({ 4.5f, W - .3f, 0, 12.6f, 2.0f, 23.8f }, K::Brick, brick, 1.0f);
    w.base(v, K::Stone, stone * .9f, .9f);
    Finish hallF = finish(kCream, 1.35f, kMint * .75f, Ground::Checks, Vec3(.54f, .50f, .40f), Vec3(.12f, .24f, .20f));
    hallF.grain = .6f;
    hallF.dress.crown = .08f;
    hallF.dress.crownOut = .05f;
    Finish room = finish(Vec3(.62f, .55f, .36f), 1.0f, kOak * 1.3f, Ground::Boards, kOak * 1.35f, kOak * 1.1f);
    room.dress.crown = .08f;
    room.dress.crownOut = .05f;
    Finish tiled = finish(kFoam, 1.5f, kSkyBlue * 1.2f, Ground::Tiles, Vec3(.44f, .30f, .22f), Vec3(.40f, .27f, .20f));
    tiled.grain = .4f;
    tiled.dress.dadoSkin = K::Stone;
    tiled.dress.crown = 0;
    const int entry = w.space({ 19.6f, 25.4f, kFoot, h, 2.35f, 9.5f }, hallF, "School No. 9", .22f, .5f);
    const int walk = w.space({ L, R, kFoot, h, 9.8f, b0 - .3f }, hallF, "The long corridor", .22f, .5f);
    const int one = w.space({ L, 11.9f, kFoot, h, 2.35f, 9.5f }, room, "Room 1: letters", .2f, .6f);
    const int two = w.space({ 12.2f, 19.3f, kFoot, h, 2.35f, 9.5f }, room, "Room 2: rivers and capitals", .2f, .6f);
    const int song = w.space({ 25.7f, 34.2f, kFoot, h, 2.35f, 9.5f }, room, "Room 3: music, or nearly", .2f, .7f);
    const int nurse = w.space({ 34.5f, R, kFoot, h, 2.35f, 9.5f }, tiled, "The nurse and the headmistress", .2f, .6f);
    const int lunch = w.space({ L, 18.6f, kFoot, h, b0, b1 }, tiled, "The lunch room", .24f, .45f);
    const int cook = w.space({ 18.9f, 23.2f, kFoot, h, b0, b1 }, tiled, "The school kitchen", .2f, .5f);
    const int art = w.space({ 23.5f, 32.6f, kFoot, h, b0, b1 }, room, "The art room", .22f, .6f);
    const int life = w.space({ 32.9f, R, kFoot, h, b0, b1 }, room, "The nature room", .2f, .65f);
    const Vec3 leaf = kOak * 1.5f;
    w.door(entry, 0, 21.2f, 23.8f, 2.7f, stone, .18f);
    w.door(entry, 2, 20.6f, 24.4f, 3.0f, leaf, .14f);
    w.door(walk, 0, 9.6f, 10.9f, 2.3f, leaf);
    w.door(walk, 0, 16.6f, 17.9f, 2.3f, leaf);
    w.door(walk, 0, 27.0f, 28.3f, 2.3f, leaf);
    w.door(walk, 0, 36.0f, 37.3f, 2.3f, leaf);
    w.door(walk, 2, 8.0f, 9.8f, 2.4f, leaf);
    w.door(walk, 2, 24.4f, 25.7f, 2.3f, leaf);
    w.door(walk, 2, 36.0f, 37.3f, 2.3f, leaf);
    w.door(lunch, 2, 9.0f, 11.2f, 2.5f, green);
    w.door(art, 2, 30.6f, 32.0f, 2.4f, green);
    w.door(cook, 3, 20.8f, 22.0f, 2.2f, leaf);
    w.hatch(cook, 3, 14.6f, 19.6f, 1.15f, 2.6f, kSteel, .08f);
    for (int i = 0; i < 2; ++i) {
        w.glass(one, 0, 5.6f + 3.1f * (float)i, 8.2f + 3.1f * (float)i, 1.1f, 3.6f, 3, 3, kFoam);
        w.glass(two, 0, 12.9f + 3.1f * (float)i, 15.5f + 3.1f * (float)i, 1.1f, 3.6f, 3, 3, kFoam);
        w.glass(song, 0, 26.6f + 3.7f * (float)i, 29.6f + 3.7f * (float)i, 1.1f, 3.6f, 3, 3, kFoam);
        w.glass(nurse, 0, 35.3f + 3.6f * (float)i, 38.1f + 3.6f * (float)i, 1.1f, 3.6f, 3, 3, kFoam);
        w.glass(life, 2, 33.8f + 4.1f * (float)i, 37.0f + 4.1f * (float)i, 1.1f, 3.6f, 3, 3, kFoam);
    }
    w.glass(lunch, 2, 12.4f, 17.4f, 1.1f, 3.6f, 5, 3, kFoam);
    w.glass(art, 2, 24.6f, 29.6f, 1.1f, 3.6f, 5, 3, kFoam);
    for (int k = 0; k < 2; ++k)
        for (int s = 0; s < 3; s += 2) w.windows(v, s, 5.2f, W - 1.0f, 9, 2.5f, 5.4f + 3.6f * (float)k, 7.9f + 3.6f * (float)k, 3, 3, kFoam, stone);
    w.raise();
    const Face f = w.outer(v, 0);
    NyPart& q = w.h.shells.at(f.at(w.on(v, 0, 22.5f), 0, 0));
    const float dx = w.on(v, 0, 22.5f);
    course(w, f, 0, f.len, 4.55f, .30f, .16f, stone);
    course(w, f, 0, f.len, 12.0f, .45f, .28f, stone);
    for (float s : { -1.0f, 1.0f }) pilasterOn(w, f, dx + 2.6f * s, .42f, 0, 4.5f, .30f, stone);
    crate(q.of(K::Stone), f, dx - 3.2f, dx + 3.2f, 4.56f, 5.30f, .165f, .46f, stone * 1.05f, 0);
    named(q.of(K::Enamel), f, dx, 4.74f, .40f, 5.8f, "SCHOOL NINE", .47f, kNavy);
    lantern(w.s, f, dx - 1.75f, 2.8f, .5f, kIron);
    lantern(w.s, f, dx + 1.75f, 2.8f, .5f, kIron);
    flagpole(w.s, f.at(dx, 12.6f, -1.2f), 4.2f, kNavy * 2.0f, kFoam);
    // ---- entrance: cups, a bell, a lost property box that has grown a personality
    {
        const Face k = w.wallAt(entry, 3, 6.0f);
        showcase(w, shifted(k, 0, .055f), -1.3f, 1.3f, 1.9f, .45f, leaf, Stock::Jars);
        NyPart& p = w.thing(k);
        for (int i = 0; i < 6; ++i)
            lathe(p.of(K::Metal), k.at(-1.1f + .44f * (float)i, 1.96f, .28f),
                { { .07f, 0 }, { .05f, .04f }, { .02f, .08f }, { .02f, .13f }, { .09f, .24f + .03f * (float)(i % 3) }, { .10f, .32f }, { .08f, .32f },
                    { 0, .18f } },
                i % 3 ? kGold : kChrome, 9);
        look(w, k, 0, 1.05f, "Cups: spelling, spelling, tug of war");
    }
    {
        const Face k = w.wallAt(entry, 1, 4.4f);
        parcels(w, shifted(k, 0, .05f), -.6f, .6f, .6f, .6f, 961);
        NyPart& p = w.thing(k);
        for (int i = 0; i < 9; ++i)
            blob(p.of(K::Plaster), k.at(-.45f + .11f * (float)i, .68f + .05f * (float)(i % 3), .2f + .05f * (float)(i * 7 % 5)), k.r * .10f,
                kUp * .05f, k.n * .08f, kCrayons[i % 6], 4, 7);
        written(p.of(K::Moulded), k, 0, 1.5f, .14f, 1.6f, "LOST THINGS", .012f, kNavy);
        look(w, k, 0, 1.0f, "Eleven left gloves");
        drawings(w, w.wallAt(entry, 1, 7.6f), -1.3f, 1.3f, 1.7f, 3, 71);
    }
    pendant(w.h, w.h.at(22.5f, h, 5.8f), .8f, .3f, Light::Globe, 95);
    w.person(w.free(23.9f, 4.0f, kToLeft, kFoot), 0, 0, Act::Stand, "says walk, for the ninth time today", true);
    // ---- corridor
    lockers(w, w.wallAt(walk, 0, 14.3f), -1.9f, 11, kSkyBlue, 1.5f);
    lockers(w, w.wallAt(walk, 0, 31.6f), -2.9f, 16, kRed * .8f, 1.5f);
    for (float c : { 13.6f, 20.8f, 30.6f }) drawings(w, w.wallAt(walk, 2, c), -2.4f, 2.4f, 1.62f, 3, (uint32_t)(80 + (int)c));
    {
        const Face k = shifted(w.wallAt(walk, 1, 11.4f), 0, .03f);
        board(w, k, 0, 1.0f, 2.0f, 1.2f, false);
        drawings(w, shifted(k, 0, .085f), -.9f, .9f, 1.34f, 2, 88);
        const Face b = w.wallAt(walk, 2, 28.0f);
        bench(w, b, -.9f, .9f, leaf, false);
        w.person(b, .3f, .24f, Act::Sit, "has been sent out to think about it", true);
        hangCoats(w, w.wallAt(walk, 0, 7.4f), -1.9f, 1.9f, 11);
        hangCoats(w, w.wallAt(walk, 2, 40.0f), -1.8f, 1.8f, 10);
    }
    {
        const Face k = w.wallAt(walk, 2, 34.2f);
        for (int i = 0; i < 2; ++i) basin(w, k, -.5f + .9f * (float)i, false);
        clockOn(w, w.wallAt(walk, 2, 24.0f), 1.0f, 3.1f, .24f);
        extinguisher(w, w.wallAt(walk, 2, 22.8f), 0);
    }
    for (int i = 0; i < 6; ++i) globe(w, 7.6f + 6.4f * (float)i, h, 11.4f, .19f, i % 2 ? 0.0f : 78.0f, .7f);
    {
        const Face k = w.free(20.6f, 12.0f, kToRight, kFoot);
        w.person(k, 0, 0, Act::Stand, "carries a message, by the longest way");
        NyPart& p = w.thing(w.free(6.0f, 11.6f, kToFront, kFoot));
        lathe(p.of(K::Brushed), w.h.at(6.0f, kFoot, 11.6f), { { .15f, 0 }, { .19f, .30f }, { .17f, .30f }, { 0, .05f } }, kSteel, 11);
        rod(p.of(K::Softwood), w.h.at(6.05f, kFoot + .04f, 11.6f), w.h.at(6.4f, 1.55f, 12.7f), .015f, .015f, kPine, 6);
    }
    // ---- two rooms of desks, one with the alphabet in cloth, one with a map on every wall
    static const char* const pupil[6] = { "has the hand up before the question", "looks at a fly", "writes with the tongue out", "passes a note",
        "is building something in the desk", "knows, will not say" };
    for (int r = 0; r < 2; ++r) {
        const int rm = r ? two : one;
        const float cu = r ? 15.75f : 8.4f;
        const Face B = w.wallAt(rm, 3, 5.9f);
        blackboard(w, B, 0, 3.6f, r);
        const Face D = shifted(B, -1.3f, 1.55f);
        desk(w, D, 1.4f, Desk::Clerk, false);
        w.person(B, 1.1f, .75f, Act::Stand, r ? "asks where the river goes then" : "draws a very good A", true);
        if (r) terrestrial(w, shifted(D, .4f, -.35f, 0), .78f, .18f);
        else ball(w.thing(D).of(K::Moulded), D.at(.4f, .82f, -.3f), Vec3(.045f, .045f, .045f), kRed, 5, 8);
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 4; ++j) {
                const Face p = turnedBack(shifted(B, -2.2f + 1.47f * (float)j, 3.15f + 1.25f * (float)i));
                pupilDesk(w, p, 300u + (uint32_t)(r * 12 + i * 4 + j));
                if (r == 0 && i == 1 && j == 1) sit(w, shifted(p, 0, -.25f), 0, 0, "A desk with ANTONIA 1931 cut in it");
                else if ((i * 5 + j * 3 + r) % 3) w.person(p, 0, -.25f, Act::Sit, pupil[(i * 4 + j + r) % 6], true);
            }
        const Face back = w.wallAt(rm, 1, 4.2f);
        if (r) {
            painting(w.h, w.wallAt(rm, 1, 5.4f), 0, 1.25f, 2.6f, 1.7f, Picture::Chart, kOak);
            shelving(w, w.wallAt(rm, 1, 8.4f), -.85f, .85f, 1.3f, .32f, 3, Stock::Books, Stock::Books, kPine);
        } else {
            shelving(w, back, -1.6f, 1.6f, 1.24f, .32f, 3, Stock::Books, Stock::Jars, kPine);
            drawings(w, w.wallAt(rm, 1, 5.6f), -2.6f, 2.6f, 1.75f, 3, 90);
        }
        for (int i = 0; i < 13; ++i) {
            const float x = -2.0f + .33f * (float)i;
            std::string t(1, (char)('A' + i + 13 * r));
            panel(w.thing(B).of(K::Paper), B, x - .14f, x + .14f, 2.55f, 2.90f, .012f, i & 1 ? kPaper : kYellow * 1.1f);
            written(w.thing(B).of(K::Plaster), B, x, 2.61f, .22f, .2f, t, .018f, kCrayons[i % 6]);
        }
        dish(w, cu, h, 4.4f, 80, kSage * .6f, .7f);
        dish(w, cu, h, 7.6f, 0, kSage * .6f, .7f);
        radiator(w, w.wallAt(rm, 0, cu), -.55f, .55f);
    }
    // ---- music
    piano(w, turnedBack(shifted(w.wallAt(song, 3, 5.0f), 0, .72f)), false);
    w.person(w.wallAt(song, 3, 5.0f), 0, 1.22f, Act::Sit, "plays it slower for the back row");
    drums(w, w.free(27.4f, 8.2f, kToRight, kFoot), kRed);
    for (int r = 0; r < 3; ++r)
        for (int i = 0; i < 5; ++i) {
            const Face p = w.free(30.0f + 1.15f * (float)r, 3.5f + 1.1f * (float)i, kToLeft, kFoot);
            chair(w.thing(p), p, Seat::Shell, kCrayons[(r * 2 + i) % 6]);
            if ((r * 5 + i * 3) % 4) {
                static const char* const g[5] = { "blows the recorder, all of it", "hits the triangle, late", "has a cold and a trumpet",
                    "sings, only the vowels", "is the conductor's own child" };
                w.person(p, 0, 0, Act::Sit, g[(r + i * 2) % 5], true);
            } else if (!r && !i) sit(w, p, 0, 0, "First triangle");
        }
    {
        const Face k = w.wallAt(song, 1, 5.6f);
        NyPart& p = w.thing(k);
        for (int s = 0; s < 3; ++s)
            for (int l = 0; l < 5; ++l)
                crate(p.of(K::Plaster), k, -2.6f, 2.6f, 1.35f + .55f * (float)s + .06f * (float)l, 1.358f + .55f * (float)s + .06f * (float)l, .0f,
                    .006f, kNavy, 0);
        for (int i = 0; i < 18; ++i) {
            const float x = -2.3f + .27f * (float)i, y = 1.36f + .55f * (float)(i % 3) + .03f * (float)(i * 5 % 8);
            ball(p.of(K::Plaster), k.at(x, y, .02f), Vec3(.045f, .032f, .045f), kCrayons[i % 6], 4, 7);
            beam(p.of(K::Plaster), k.at(x + .04f, y, .02f), k.at(x + .04f, y + .20f, .02f), .006f, kCrayons[i % 6]);
        }
        saxophone(w, w.free(33.4f, 8.9f, kToLeft, kFoot));
        doubleBass(w, w.free(26.4f, 9.0f, kToRight, kFoot));
    }
    dish(w, 28.0f, h, 5.9f, 90, kSage * .6f, .7f);
    dish(w, 32.0f, h, 5.9f, 70, kSage * .6f, .7f);
    // ---- the nurse on one side of a curtain, on the other the desk one does not want to stand at
    bed(w, w.wallAt(nurse, 3, 4.2f), Bed::Ward, kSkyBlue);
    w.person(w.wallAt(nurse, 3, 4.2f), 0, 2.4f, Act::Stand, "says it will not sting");
    curtain(w.h.thing(37.4f, 4.0f).of(K::Velvet), w.free(37.6f, 4.1f, kToLeft, kFoot), -1.2f, 1.2f, .3f, 2.2f, 0, .04f, .2f, kMint, true);
    cabinets(w, w.wallAt(nurse, 0, 41.8f), -.3f, 1, kFoam);
    basin(w, w.wallAt(nurse, 3, 6.3f), 0, true);
    {
        const Face k = w.free(40.1f, 5.8f, kToLeft, kFoot);
        desk(w, k, 1.8f, Desk::Boss, false);
        w.person(k, 0, -1.18f, Act::Work, "signs without looking, sees everything", true);
        for (float s : { -.5f, .5f }) {
            const Face c = turnedBack(shifted(k, s, .9f));
            chair(w.thing(c), c, Seat::Slat, kOak * 1.4f);
            if (s < 0) w.person(c, 0, 0, Act::Sit, "can explain about the frog", true);
            else sit(w, c, 0, 0, "The chair in front of that desk");
        }
        books(w.h, w.wallAt(nurse, 1, 5.8f), -1.3f, 1.3f, .1f, 6, .36f, .045f, kWalnut * 1.6f);
        solidOn(w.s, w.wallAt(nurse, 1, 5.8f), -1.35f, 1.35f, 0, 2.4f, 0, .36f);
    }
    dish(w, 36.2f, h, 5.6f, 60, kFoam, .7f);
    dish(w, 40.2f, h, 5.8f, 70, kSage * .6f, .7f);
    // ---- lunch: six tables, the hatch, a paper dragon under the ceiling
    for (int r = 0; r < 2; ++r)
        for (int i = 0; i < 3; ++i) lunchTable(w, 7.2f + 3.8f * (float)i, 15.9f + 4.0f * (float)r, r * 3 + i);
    {
        const Face k = w.wallAt(cook, 3, 17.1f);
        counterTop(w, shifted(k, 0, .60f), -2.7f, 2.7f, 1.0f, .55f, K::Metal, kSteel, kChrome);
        NyPart& p = w.thing(k);
        for (int i = 0; i < 5; ++i) {
            crate(p.of(K::Brushed), k, -2.2f + .82f * (float)i, -1.5f + .82f * (float)i, 1.02f, 1.10f, .08f, .5f, kSteel * 1.15f, 0);
            blob(p.of(K::Plaster), k.at(-1.85f + .82f * (float)i, 1.11f, .29f), k.r * .29f, kUp * .045f, k.n * .16f,
                i == 0   ? Vec3(.55f, .40f, .14f)
                : i == 1 ? kLeaf * .8f
                : i == 2 ? kFoam
                : i == 3 ? Vec3(.40f, .16f, .06f)
                         : kYellow,
                4, 9);
        }
        w.person(k, -.8f, 1.15f, Act::Work, "one scoop, no exceptions, two for you");
        w.person(k, 1.2f, 1.15f, Act::Work, "calls everybody darling");
        w.moves(Mv::Steam, shifted(k, -1.8f, .3f, 1.12f), .15f, .7f);
    }
    serve(w, turnedBack(shifted(w.wallAt(cook, 3, 17.1f), 0, -.35f)), 0, .85f, NyUse::Shop, 0, "The Thursday stew");
    {
        Vec3 p;
        for (int i = 0; i <= 26; ++i) {
            const float t = (float)i / 26.0f;
            const Vec3 o = w.h.at(6.0f + 11.6f * t, 3.45f + .18f * std::sin(9.0f * t), 18.0f + 1.5f * std::sin(7.0f * t));
            Mesh& m = w.h.thing(12, 18).of(K::Plaster);
            if (i) {
                const Vec3 a = normalize(o - p);
                for (int k = 0; k < 8; ++k) {
                    const float x = TWO_PI * (float)k / 8.0f, y = TWO_PI * (float)(k + 1) / 8.0f;
                    const Vec3 s = normalize(cross(a, kUp)), u = cross(s, a);
                    const Vec3 n0 = s * std::cos(x) + u * std::sin(x), n1 = s * std::cos(y) + u * std::sin(y);
                    facing(m, n0 + n1, p + n0 * .17f, p + n1 * .17f, o + n1 * .17f, o + n0 * .17f, i & 1 ? kRed : kYellow);
                }
                tri(m, cross(a, kUp), o + kUp * .16f, p + kUp * .16f, (o + p) * .5f + kUp * .36f, kLeaf * .9f);
                tri(m, cross(a, kUp) * -1.0f, o + kUp * .16f, p + kUp * .16f, (o + p) * .5f + kUp * .36f, kLeaf * .9f);
            }
            p = o;
        }
        ball(w.h.thing(12, 18).of(K::Moulded), p + plan.r * .12f, Vec3(.34f, .26f, .28f), kRed * 1.1f, 7, 11);
        for (float s : { -1.0f, 1.0f })
            ball(w.h.thing(12, 18).of(K::Plaster), p + plan.r * .36f + plan.in * (.14f * s) + kUp * .12f, Vec3(.07f, .08f, .07f), kFoam, 5, 8);
    }
    for (float u : { 8.4f, 15.0f })
        for (float z : { 15.6f, 21.0f }) tubes(w, u, h, z, 1.6f, true, z < 18 ? 74.0f : 0.0f);
    drawings(w, w.wallAt(lunch, 3, 18.0f), -4.4f, 4.4f, 1.85f, 3, 97);
    bin(w, w.wallAt(lunch, 2, 6.2f), kYellow);
    w.person(w.free(12.9f, 17.9f, kToFront, kFoot), 0, 0, Act::Stand, "can hear chewing gum", true);
    kitchenRange(w, shifted(w.wallAt(cook, 1, 16.0f), 0, .02f), 0, kFoam);
    kitchenRange(w, shifted(w.wallAt(cook, 1, 16.0f), 0, .02f), .8f, kFoam);
    hoodOver(w, w.wallAt(cook, 1, 16.0f), -.07f, 1.63f, h - kFoot);
    sinkUnit(w, w.wallAt(cook, 1, 19.6f), -1.0f, 1.0f, kSteel);
    fridge(w, w.wallAt(cook, 2, 21.8f), 0, kFoam);
    shelving(w, w.wallAt(cook, 0, 21.4f), -1.4f, 1.4f, 2.0f, .36f, 5, Stock::Cans, Stock::Jars, kSteel * .55f, K::Brushed);
    tubes(w, 21.0f, h, 18.4f, 1.6f, false, 70);
    // ---- art: easels round a still life, a kiln, clay animals drying
    squareTable(w, w.free(28.0f, 18.2f, kToFront, kFoot), 1.1f, 1.1f, kPine, 0);
    {
        NyPart& p = w.h.thing(28, 18.2f);
        const Vec3 o = w.h.at(28.0f, kFoot + .755f, 18.2f);
        lathe(p.of(K::Stone), o, { { .08f, 0 }, { .14f, .10f }, { .13f, .22f }, { .05f, .32f }, { .07f, .38f }, { 0, .36f } }, kSkyBlue, 11);
        for (int i = 0; i < 4; ++i)
            ball(p.of(K::Plaster), o + Vec3(.25f * std::cos(1.3f * (float)i), .055f, .25f * std::sin(1.3f * (float)i)), Vec3(.055f, .055f, .055f),
                kCrayons[i], 5, 8);
    }
    for (int i = 0; i < 7; ++i) {
        const float a = TWO_PI * ((float)i + .4f) / 7.0f, x = 28.0f + 2.75f * std::sin(a), z = 18.2f - 2.55f * std::cos(a);
        const Vec3 to = normalize(w.h.at(28.0f, kFoot, 18.2f) - w.h.at(x, kFoot, z));
        const Face e = facingTo(w.h.at(x, kFoot, z), to * -1.0f);
        NyPart& p = w.thing(e);
        for (float s : { -.28f, .28f }) beam(p.of(K::Softwood), e.at(s, 0, .10f), e.at(s * .2f, 1.55f, -.06f), .016f, kPine);
        beam(p.of(K::Softwood), e.at(0, 0, -.42f), e.at(0, 1.5f, -.08f), .016f, kPine);
        crate(p.of(K::Softwood), e, -.32f, .32f, .66f, .69f, .02f, .12f, kPine, 0);
        const Face c = { e.at(0, .69f, .05f), e.r, normalize(e.n + kUp * .10f), 0 };
        const Vec3 cu = normalize(cross(c.n, c.r)) * (cross(c.n, c.r).y > 0 ? 1.0f : -1.0f);
        auto on = [&](float X, float Y, float D) { return c.o + c.r * X + cu * Y + c.n * D; };
        facing(p.of(K::Paper), c.n, on(-.27f, 0, .0f), on(.27f, 0, 0), on(.27f, .68f, 0), on(-.27f, .68f, 0), kPaper);
        facing(
            p.of(K::Paper), c.n * -1.0f, on(-.27f, 0, -.008f), on(.27f, 0, -.008f), on(.27f, .68f, -.008f), on(-.27f, .68f, -.008f), kPaper * .8f);
        if (i != 3) {
            facing(p.of(K::Plaster), c.n, on(-.1f, .18f, .006f), on(.1f, .18f, .006f), on(.07f, .44f, .006f), on(-.07f, .44f, .006f),
                i & 1 ? kSkyBlue : kCrayons[i % 6]);
            for (int k = 0; k < 3; ++k)
                tri(p.of(K::Plaster), c.n, on(-.2f + .16f * (float)k, .10f, .010f), on(-.10f + .16f * (float)k, .10f, .010f),
                    on(-.15f + .16f * (float)k, .20f, .010f), kCrayons[(i + k) % 6]);
        }
        solidOn(w.s, e, -.26f, .26f, 0, 1.4f, -.3f, .12f);
        static const char* const g[7] = { "paints the vase purple on purpose", "is mostly painting the arm", "asks if it may be a horse", "",
            "stands back like a master", "has run out of blue", "adds a dinosaur" };
        if (i != 3) w.person(e, 0, i == 4 ? .95f : .55f, Act::Work, g[i]);
        else serve(w, e, 0, .6f, NyUse::Work, kPhoto, "An empty easel and a wet brush");
    }
    {
        const Face k = w.wallAt(art, 3, 18.0f);
        shelving(w, k, -2.6f, 2.6f, 1.9f, .4f, 4, Stock::Paint, Stock::Jars, kPine);
        const Face s = w.wallAt(art, 1, 16.4f);
        counterTop(w, shifted(s, 0, .68f), -2.2f, 2.2f, .9f, .66f, K::Softwood, kPine, kOak);
        NyPart& p = w.thing(s);
        for (int i = 0; i < 7; ++i) {
            const Vec3 o = s.at(-1.8f + .6f * (float)i, .90f, .36f);
            const Vec3 c = Vec3(.44f, .24f, .15f) * w.g.in(.9f, 1.3f);
            blob(p.of(K::Plaster), o + kUp * .12f, s.r * .12f, kUp * .07f, s.n * .06f, c, 5, 8);
            ball(p.of(K::Plaster), o + kUp * (.17f + .02f * (float)(i % 3)) + s.r * .13f, Vec3(.05f, .05f, .05f), c, 4, 7);
            for (float a : { -.08f, .08f })
                for (float b : { -.035f, .035f }) beam(p.of(K::Plaster), o + s.r * a + s.n * b, o + s.r * a + s.n * b + kUp * .08f, .014f, c);
            if (i % 3 == 0) beam(p.of(K::Plaster), o + s.r * .16f + kUp * .2f, o + s.r * .2f + kUp * .42f, .02f, c);
        }
        look(w, s, 0, 1.0f, "Clay: four dogs, a giraffe, a regret");
        lathe(p.of(K::Brushed), w.h.at(31.9f, kFoot, 20.8f), { { .42f, 0 }, { .42f, .95f }, { .36f, 1.05f }, { 0, 1.08f } }, kSteel, 12);
        w.s.solid(31.5f, 32.3f, kFoot, 1.25f, 20.4f, 21.2f, Surface::Metal);
    }
    drawings(w, w.wallAt(art, 0, 29.6f), -2.6f, 2.6f, 1.6f, 4, 103);
    dish(w, 26.4f, h, 18.2f, 84, kSage * .6f, .7f);
    dish(w, 30.2f, h, 18.2f, 70, kSage * .6f, .7f);
    // ---- nature: a tank, a skeleton with a hat, beans in jars on the sill, a hamster in charge of it all
    {
        const Face k = w.wallAt(life, 3, 19.0f);
        NyPart& p = w.thing(k);
        crate(p.of(K::Softwood), k, -1.2f, 1.2f, 0, .75f, 0, .6f, kPine, kNoFoot);
        solidOn(w.s, k, -1.2f, 1.2f, 0, 1.35f, 0, .6f);
        for (float x : { -1.0f, .98f })
            for (float d : { .06f, .52f }) crate(p.of(K::Brushed), k, x, x + .02f, .75f, 1.33f, d, d + .02f, kSteel, 0);
        crate(p.of(K::Brushed), k, -1.0f, 1.0f, 1.30f, 1.35f, .06f, .54f, kSteel, 0);
        crate(p.of(K::Plaster), k, -.98f, .98f, .75f, .80f, .08f, .52f, kMustard, 0);
        panel(p.glow, k, -.98f, .98f, .80f, 1.30f, .075f, Vec3(.10f, .34f, .40f));
        for (int i = 0; i < 6; ++i)
            for (int j = 0; j < 3; ++j)
                leafAt(p.of(K::Grass), k.at(-.8f + .3f * (float)i, .88f + .10f * (float)j, .2f), k.n, .07f, .7f * (float)j, kLeaf);
        w.moves(Mv::Fish, shifted(k, 0, .3f, .82f), 1.6f, 7, .4f);
        look(w, k, 0, 1.15f, "Seven fish, all called Gerald");
        w.person(k, .8f, 1.1f, Act::Look, "taps the glass, very gently");
    }
    {
        const Face k = w.free(41.4f, 14.2f, kToLeft, kFoot);
        NyPart& p = w.thing(k);
        Mesh& m = p.of(K::Plaster);
        const Vec3 bone = kLinen;
        rod(p.of(K::Brushed), k.at(0, 0, -.10f), k.at(0, 1.75f, -.10f), .015f, .015f, kSteel, 6);
        ball(m, k.at(0, 1.62f, 0), Vec3(.09f, .11f, .10f), bone, 6, 9);
        crate(m, k, -.05f, .05f, 1.48f, 1.54f, .02f, .09f, bone, 0);
        for (float s : { -.035f, .035f }) ball(m, k.at(s, 1.63f, .085f), Vec3(.022f, .025f, .022f), kBlack, 4, 6);
        beam(m, k.at(0, .95f, -.03f), k.at(0, 1.5f, -.03f), .02f, bone);
        for (int r = 0; r < 6; ++r)
            for (float s : { -1.0f, 1.0f }) {
                const float y = 1.38f - .055f * (float)r, e = .15f - .008f * (float)(r * r) * .3f;
                beam(m, k.at(0, y, -.03f), k.at(s * e, y - .02f, .02f), .008f, bone);
                beam(m, k.at(s * e, y - .02f, .02f), k.at(s * .03f, y - .05f, .10f), .008f, bone);
            }
        blob(m, k.at(0, .93f, 0), k.r * .14f, kUp * .07f, k.n * .06f, bone, 4, 8);
        for (float s : { -1.0f, 1.0f }) {
            beam(m, k.at(s * .17f, 1.42f, 0), k.at(s * .22f, 1.12f, 0), .014f, bone);
            beam(m, k.at(s * .22f, 1.10f, 0), k.at(s * .23f, .82f, .06f), .012f, bone);
            beam(m, k.at(s * .09f, .90f, 0), k.at(s * .10f, .50f, .02f), .018f, bone);
            beam(m, k.at(s * .10f, .48f, .02f), k.at(s * .10f, .08f, 0), .015f, bone);
            beam(m, k.at(s * .10f, .07f, 0), k.at(s * .11f, .05f, .14f), .018f, bone);
        }
        lathe(p.of(K::Moulded), k.at(0, 1.70f, 0), { { .17f, 0 }, { .10f, .015f }, { .09f, .10f }, { 0, .11f } }, kRed, 11);
        solidOn(w.s, k, -.2f, .2f, 0, 1.8f, -.15f, .15f);
        look(w, k, 0, .9f, "Mister Bones, deputy headmaster");
    }
    for (int i = 0; i < 2; ++i)
        for (int s = 0; s < 2; ++s) {
            const Face t = w.free(36.4f + 3.6f * (float)i, 16.6f + 3.2f * (float)s, kToFront, kFoot);
            squareTable(w, t, 2.0f, .9f, kOak * 1.3f, 0);
            NyPart& p = w.thing(t);
            lathe(
                p.of(K::Enamel), t.at(.6f, .755f, 0), { { .07f, 0 }, { .07f, .03f }, { .02f, .05f }, { .02f, .20f }, { 0, .20f } }, kBlack * 2.0f, 8);
            rod(p.of(K::Bronze), t.at(.6f, .92f, .02f), t.at(.6f, 1.12f, -.06f), .022f, .022f, kBrass, 7);
            for (int j = 0; j < 4; ++j) {
                rod(p.of(K::Stone), t.at(-.7f + .2f * (float)j, .755f, .15f), t.at(-.7f + .2f * (float)j, .86f, .15f), .04f, .04f, kFoam, 8);
                for (int k = 0; k < 2; ++k)
                    leafAt(p.of(K::Grass), t.at(-.7f + .2f * (float)j, .93f + .05f * (float)k, .15f), kUp, .045f, 1.6f * (float)(j + k), kLeaf);
            }
            for (int j = 0; j < 2; ++j) {
                const Face c = w.free(35.9f + 3.6f * (float)i + 1.0f * (float)j, 17.35f + 3.2f * (float)s, kToFront, kFoot);
                chair(w.thing(c), c, Seat::Stool, kCrayons[(i * 2 + j + s) % 6]);
                if ((i + j + s) % 3)
                    w.person(c, 0, 0, Act::Sit, (i + s) & 1 ? "waits for a bean to do something" : "looks at an eyelash, magnified", true);
            }
        }
    {
        const Face k = w.wallAt(life, 1, 19.33f);
        books(w.h, k, -1.8f, 1.8f, .1f, 4, .36f, .045f, kPine);
        solidOn(w.s, k, -1.85f, 1.85f, 0, 1.65f, 0, .36f);
        NyPart& p = w.thing(k);
        blob(p.of(K::Plaster), k.at(-1.0f, 1.86f, .2f), k.r * .22f, kUp * .15f, k.n * .11f, Vec3(.30f, .20f, .12f), 6, 10);
        ball(p.of(K::Plaster), k.at(-.76f, 2.04f, .2f), Vec3(.09f, .09f, .08f), Vec3(.34f, .23f, .14f), 5, 8);
        beam(p.of(K::Plaster), k.at(-.7f, 2.03f, .2f), k.at(-.58f, 2.0f, .2f), .02f, kMustard);
        crate(p.of(K::Brushed), k, .4f, 1.2f, 1.62f, 1.66f, .04f, .34f, kSteel, 0);
        for (int i = 0; i < 9; ++i)
            for (float d : { .04f, .33f })
                beam(p.of(K::Chrome), k.at(.42f + .095f * (float)i, 1.66f, d), k.at(.42f + .095f * (float)i, 2.02f, d), .005f, kChrome);
        w.moves(Mv::Wheel, shifted(k, .8f, .19f, 1.84f), .13f, 5.0f);
        look(w, k, .8f, 1.0f, "The hamster runs the school");
        dish(w, 36.4f, h, 18.2f, 74, kSage * .6f, .7f);
        dish(w, 40.2f, h, 18.2f, 60, kSage * .6f, .7f);
        painting(w.h, w.wallAt(life, 0, 40.0f), 0, 1.4f, 2.0f, 1.4f, Picture::Hills, kOak);
    }

    // ======== the yard ========
    const float y0 = 24.2f, y1 = 71.5f;
    w.ground(K::Asphalt, .3f, W - .3f, y0, y1, kSlate * 2.6f, .030f);
    w.ground(K::Pavement, .3f, 4.4f, .3f, y0, kPave * 1.2f, .030f);
    fence(w, .35f, .35f, 4.45f, .35f, 2.2f, Fence::Iron, kIron, 1.0f, 2.8f);
    fence(w, .35f, y0, .35f, y1, 2.4f, Fence::Link, kSteel);
    fence(w, W - .35f, y0, W - .35f, y1, 2.4f, Fence::Link, kSteel);
    fence(w, .35f, y1, W - .35f, y1, 3.2f, Fence::Brick, kBrick);
    // The court takes the right of it; the paint is worn at the key.
    const float cu0 = 24.0f, cu1 = 41.0f;
    courtLines(w, cu0, cu1, 31.0f, 46.0f, kPaper, true);
    hoopPost(w, w.free(.5f * (cu0 + cu1), 30.2f, kToBack), true);
    {
        static const char* const g[6] = { "calls for it, open since Tuesday", "guards with both arms", "ties a shoe under the basket",
            "shoots from much too far", "keeps the score, and it is wrong", "argues about a foot on the line" };
        const float at_[6][3] = { { 27.4f, 38.0f, kToFront }, { 31.0f, 34.6f, kToBack }, { 34.6f, 33.4f, kToBack }, { 32.8f, 41.5f, kToFront },
            { 40.0f, 47.4f, kToFront }, { 28.6f, 35.0f, kToRight } };
        for (int i = 0; i < 6; ++i) w.person(w.free(at_[i][0], at_[i][1], at_[i][2], .03f), 0, 0, i == 2 ? Act::Stand : Act::Dance, g[i], true);
        w.moves(Mv::Ball, w.free(31.0f, 37.4f, kToFront, .15f), 4.4f, .12f, 1.3f);
    }
    // Hopscotch, a snail to hop round, a ladder of numbers, a compass, all of it in yellow and white.
    for (int i = 0; i < 9; ++i) {
        const float z = 27.0f + .62f * (float)i;
        const bool two_ = i % 3 == 2;
        for (int s = 0; s < (two_ ? 2 : 1); ++s) {
            const float u = 8.0f + (two_ ? (s ? .31f : -.31f) : 0);
            line(w, u - .30f, z, u + .30f, z, .05f, kPaper, .036f);
            line(w, u - .30f, z, u - .30f, z + .62f, .05f, kPaper, .036f);
            line(w, u + .30f, z, u + .30f, z + .62f, .05f, kPaper, .036f);
            flat(w.h, w.small.at(w.h.at(u, 0, z)).of(K::Pavement), u - .25f, u + .25f, z + .05f, z + .57f, .034f, true, kCrayons[(i + s) % 6] * .8f);
        }
    }
    w.person(w.free(8.0f, 29.8f, kToFront, .03f), 0, 0, Act::Dance, "is on seven, one foot, no wobbling", true);
    w.person(w.free(9.4f, 27.4f, kToLeft, .03f), 0, 0, Act::Look, "watches the line like a judge", true);
    {
        Mesh& m = w.h.form(15.5f, 33).of(K::Pavement);
        const float cu = 15.5f, cv = 33.0f;
        for (int i = 0; i < 60; ++i) {
            const float a = .30f * (float)i, b = .30f * (float)(i + 1), r0 = .5f + .125f * a, r1 = .5f + .125f * b;
            facing(m, kUp, w.h.at(cu + r0 * std::cos(a), .037f, cv + r0 * std::sin(a)),
                w.h.at(cu + (r0 + .09f) * std::cos(a), .037f, cv + (r0 + .09f) * std::sin(a)),
                w.h.at(cu + (r1 + .09f) * std::cos(b), .037f, cv + (r1 + .09f) * std::sin(b)),
                w.h.at(cu + r1 * std::cos(b), .037f, cv + r1 * std::sin(b)), kYellow * 1.2f);
            if (i % 3 == 0 && a + TWO_PI < 18.0f) {
                const float o = r0 + .125f * TWO_PI;
                line(w, cu + (r0 + .11f) * std::cos(a), cv + (r0 + .11f) * std::sin(a), cu + o * std::cos(a), cv + o * std::sin(a), .05f,
                    kYellow * 1.2f, .042f);
            }
        }
        w.person(w.free(cu + .4f, cv, kToLeft, .03f), 0, 0, Act::Dance, "got to the middle, cannot get out", true);
    }
    // The iron things, on wood chips: a globe, a slide, swings, a roundabout.
    w.ground(K::Grass, 1.4f, 20.4f, 42.6f, 60.0f, Vec3(1.0f, .62f, .40f) * .9f, .036f);
    for (float z : { 42.5f, 60.1f }) w.s.box(w.h.form(11, z).of(K::Planks), 1.3f, 20.5f, 0, .14f, z - .08f, z + .08f, kOldWood);
    globeFrame(w, 5.6f, 47.4f, 2.1f);
    slide(w, w.free(12.0f, 44.0f, kToBack, .03f), kRed);
    w.person(w.free(5.6f, 47.4f, kToRight, .036f), 0, 0, Act::Stand, "is the king of inside", true);
    w.person(w.free(10.6f, 47.8f, kToRight, .036f), 0, 0, Act::Stand, "waits at the bottom, arms out", true);
    for (int b = 0; b < 2; ++b) {
        const float u = 4.6f + 4.6f * (float)b, z = 55.4f;
        Mesh& m = w.h.form(u, z).of(K::Metal);
        for (float s : { -2.0f, 2.0f })
            for (float e : { -1.0f, 1.0f }) {
                rod(m, w.h.at(u + s, 0, z + e * .95f), w.h.at(u + s, 2.72f, z), .035f, .035f, kSkyBlue, 6);
                w.s.solid(u + s - .06f, u + s + .06f, 0, 1.6f, z + e * .7f - .12f, z + e * .7f + .12f, Surface::Metal);
            }
        rod(m, w.h.at(u - 2.05f, 2.72f, z), w.h.at(u + 2.05f, 2.72f, z), .035f, .035f, kSkyBlue, 6);
        for (int i = 0; i < 2; ++i)
            w.moves(Mv::Swing, w.free(u - .8f + 1.6f * (float)i, z, kToFront, 2.70f), 2.15f, i ^ b ? .52f : .10f, 1.7f * (float)(i + 2 * b));
    }
    w.person(w.free(3.8f, 57.4f, kToFront, .036f), 0, 0, Act::Work, "pushes, higher, not that high", true);
    {
        const Vec3 o = w.h.at(16.6f, 0, 54.6f);
        NyPart& p = w.h.forms.at(o);
        lathe(p.of(K::Metal), o, { { .12f, 0 }, { .12f, .22f }, { 1.45f, .24f }, { 1.45f, .30f }, { .06f, .31f }, { .06f, .95f }, { 0, .96f } },
            kYellow, 16);
        for (int i = 0; i < 6; ++i) {
            const float a = TWO_PI * (float)i / 6.0f;
            const Vec3 r(std::cos(a), 0, std::sin(a));
            rod(p.of(K::Enamel), o + kUp * .9f, o + kUp * .9f + r * 1.3f, .02f, .02f, kRed, 6);
            rod(p.of(K::Enamel), o + kUp * .9f + r * 1.3f, o + kUp * .3f + r * 1.38f, .02f, .02f, kRed, 6);
        }
        w.s.solid(15.6f, 17.6f, 0, .9f, 53.6f, 55.6f, Surface::Metal);
    }
    tree(w, 1.9f, 39.0f, 7.5f, 3.2f);
    tree(w, 21.8f, 61.8f, 8.0f, 3.4f);
    for (float z : { 36.0f, 38.6f }) {
        const Face k = w.free(1.0f, z, kToRight, .03f);
        bench(w, k, -1.0f, 1.0f, green, true);
        if (z < 37) w.person(k, .2f, .22f, Act::Sit, "reads through the whole of playtime", true);
        else sit(w, k, 0, .22f, "The bench for grown-ups");
    }
    // The handball wall with its mural; the beds; bicycles; a tap that everybody drinks from.
    {
        const Face k = w.free(32.0f, 70.9f, kToFront, .0f);
        NyPart& p = w.h.forms.at(k.o);
        crate(p.of(K::Plaster), k, -9.6f, 9.6f, .035f, 4.2f, .04f, .28f, kSkyBlue * 1.1f, kNoFoot);
        solidOn(w.s, k, -9.6f, 9.6f, 0, 4.2f, 0, .28f, Surface::Stone);
        Mesh& m = p.of(K::Plaster);
        for (int i = 0; i < 7; ++i)
            panel(m, k, -9.6f + 2.75f * (float)i, -7.2f + 2.75f * (float)i, .04f, .7f + .5f * (float)(i * 3 % 4), .286f, kLeaf * w.g.in(.5f, .8f));
        for (int c = 0; c < 9; ++c) {
            const float x = -8.2f + 2.05f * (float)c;
            const Vec3 col = kCrayons[c % 6];
            ball(m, k.at(x, 2.45f, .30f), Vec3(.34f, .38f, .05f), Vec3(.50f, .30f, .18f) * (c & 1 ? 1.2f : .7f), 5, 11);
            facing(m, k.n, k.at(x - .30f, 2.1f, .30f), k.at(x + .30f, 2.1f, .30f), k.at(x + .42f, 1.05f, .30f), k.at(x - .42f, 1.05f, .30f), col);
            for (float s : { -1.0f, 1.0f }) {
                beam(m, k.at(x + .28f * s, 1.95f, .31f), k.at(x + 1.0f * s, 1.62f, .31f), .07f, Vec3(.50f, .30f, .18f) * (c & 1 ? 1.2f : .7f));
                beam(m, k.at(x + .18f * s, 1.05f, .31f), k.at(x + .20f * s, .35f, .31f), .09f, kNavy * 1.5f);
                ball(m, k.at(x + .12f * s, 2.5f, .352f), Vec3(.04f, .05f, .02f), kBlack, 3, 6);
            }
            beam(m, k.at(x - .12f, 2.30f, .352f), k.at(x + .12f, 2.30f, .352f), .02f, kRed);
        }
        written(m, k, 0, 3.35f, .5f, 17.0f, "NINE IS FINE", .29f, kFoam);
        for (int i = 0; i < 2; ++i) line(w, 24.6f + 7.4f * (float)i, 62.6f, 24.6f + 7.4f * (float)i, 70.5f, .06f, kPaper, .037f);
        line(w, 24.6f, 66.0f, 39.4f, 66.0f, .06f, kPaper, .041f);
        w.person(k, -3.4f, 4.6f, Act::Dance, "slaps it low, into the corner");
        w.person(k, -5.2f, 5.6f, Act::Dance, "was ready for that, was not");
        look(w, k, 3.6f, 2.2f, "The mural: everybody in form four");
    }
    for (int i = 0; i < 4; ++i) {
        static const Crop c[4] = { Crop::Tomatoes, Crop::Carrots, Crop::Sunflowers, Crop::Lettuce };
        const float u = 24.4f + 4.3f * (float)i;
        bedOf(w, u, u + 3.2f, 50.6f, 52.4f, .34f, c[i]);
        bedOf(w, u, u + 3.2f, 54.2f, 56.0f, .34f, c[(i + 2) % 4]);
    }
    w.person(w.free(29.9f, 53.3f, kToFront, .03f), 0, 0, Act::Work, "waters the boots, then the beans", true);
    serve(w, w.free(34.2f, 53.3f, kToBack, .03f), 0, 0, NyUse::Work, kFinds, "Pick caterpillars into a jar");
    shed(w, w.free(41.0f, 57.6f, kToLeft), 2.2f, 1.7f, kLeaf * .55f, kSlate * 2.0f);
    compost(w, w.free(23.0f, 58.6f, kToFront));
    barrow(w, w.free(38.6f, 59.4f, kToLeft), kRed);
    for (int i = 0; i < 5; ++i) bikeAt(w, w.free(14.2f + .85f * (float)i, 26.2f, kToRight), kCrayons[i % 6]);
    {
        const Face k = w.free(20.6f, 27.4f, kToFront, .03f);
        NyPart& p = w.thing(k);
        lathe(p.of(K::Stone), k.o, { { .22f, 0 }, { .16f, .10f }, { .16f, .68f }, { .30f, .80f }, { .30f, .88f }, { .24f, .88f }, { 0, .80f } },
            stone, 12);
        rod(p.of(K::Chrome), k.at(0, .80f, 0), k.at(0, .98f, 0), .014f, .014f, kChrome, 6);
        solidOn(w.s, k, -.26f, .26f, 0, .88f, -.26f, .26f);
        w.moves(Mv::Drip, shifted(k, .06f, 0, .97f), .10f);
        w.person(k, 0, .65f, Act::Look, "drinks as if there were no more");
    }
    for (int i = 0; i < 3; ++i) { bulkhead(w, w.outer(v, 2), 4.0f + 14.6f * (float)i, 3.95f, 44); }
    lampPost(w, w.free(22.4f, 48.8f, kToFront));
    w.person(w.free(19.0f, 39.0f, kToFront, .03f), 0, 0, Act::Stand, "holds the bell, enjoys the power", true);
    w.person(w.free(13.0f, 39.6f, kToRight, .03f), 0, 0, Act::Dance, "is a horse", true);
    w.label("School No. 9", 22.5f, 12);
}
}}    // namespace pm::kingsin
