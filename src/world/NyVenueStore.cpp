// NyVenueStore.cpp - Lindquist & Dahl, a department store of three floors: scent and gloves
// round a well of light, clothes above, toys, beds and tea at the top; escalators between.
#include "NyVenueKit.h"

namespace pm { namespace nyven {
namespace {
const float kF[3] = { kFoot, 4.75f, 9.35f }, kHigh = 4.2f, kBackV = 31.0f;         // the floors, a storey's room, where the hall ends
const Escalator kRun{ 1.0f, 4.6f, .32f, 25 };
const float kUpU = 14.7f, kDownU = 16.4f, kFootV[2] = { 9.8f, 21.0f };              // one pair to the first floor, one on from there
const Vec3 kIvoryWall(.68f, .64f, .55f), kRose(.58f, .36f, .33f), kTeal(.06f, .22f, .22f), kGilt(.60f, .43f, .17f);
const Vec3 kTrainTable(6.2f, 9.35f, 6.6f);                                          // middle of the toy railway, its top at +.72

// Scent and powder: a ring of glass cases one walks round, a keeper in the middle.
void island(VenueHouse& w, float u, float v, float hu, float hv, float y, const char* brand, const Vec3& wood, uint32_t seed) {
    Dice g(seed);
    const float deep = .55f, len[2] = { 2 * hu, 2 * (hv - deep) };
    for (int i = 0; i < 4; ++i) {
        if (i == 3) {                                              // a flap on one side to get in by
            const Face f = w.stand(u - hu + deep, y, v - .5f * hv + .1f, kToLeft);
            shop::counter(w.pen(f), g, hv - deep - .2f, deep, 1.0f, shop::Counter::Glass, wood, kMarble);
            continue;
        }
        const float turn = i == 0 ? kToFront : i == 1 ? kToRight : kToBack;
        const Face f = i == 0 ? w.stand(u, y, v - hv + deep, turn) : i == 1 ? w.stand(u + hu - deep, y, v, turn) : w.stand(u, y, v + hv - deep, turn);
        shop::counter(w.pen(f), g, len[i & 1], deep, 1.0f, shop::Counter::Glass, wood, kMarble);
        Pen p = w.pen(f);
        shop::goods(p, g, shop::Stock::Jars, -.42f * len[i & 1], .42f * len[i & 1], .30f, deep - .06f, .40f, .22f);
        for (int k = 0; k < (int)(len[i & 1] / .34f); ++k) {       // testers and little pyramids of boxes along the marble
            const float x = -.5f * len[i & 1] + .2f + .34f * (float)k;
            const Vec3 o = p.at(Vec3(x, 1.0f, .22f + .10f * (float)(k % 3)));
            Mesh &m = w.h.things.at(o).of(K::Metal), &c = w.h.things.at(o).of(K::Plaster);
            static const Vec3 juice[5] = {
                { .70f, .42f, .10f }, { .62f, .24f, .34f }, { .22f, .44f, .50f }, { .50f, .54f, .18f }, { .34f, .16f, .42f }
            };
            if (k % 4 == 3) {
                for (int r = 0; r < 3; ++r)
                    crate(c, { o, f.r, f.n, 0 }, -.07f + .025f * (float)r, .07f - .025f * (float)r, .07f * (float)r, .07f * (float)(r + 1), -.05f,
                          .05f, juice[(k + r) % 5]);
                continue;
            }
            lathe(m, o, { { .035f, 0 }, { .04f, .07f }, { .012f, .08f }, { .012f, .10f }, { .022f, .10f }, { .022f, .13f }, { 0, .13f } },
                  juice[(k + i) % 5], 6);
        }
    }
    // A canopy on four thin posts, the name round it, light under it.
    NyPart& q = w.h.form(u, v);
    const Face f = w.stand(u, y, v, kToFront);
    crate(q.of(K::Wood), f, -hu + .1f, hu - .1f, 2.62f, 2.95f, -hv + .1f, hv - .1f, wood * 1.3f, 0);
    for (float a : { -1.0f, 1.0f })
        for (float b : { -1.0f, 1.0f })
            rod(q.of(K::GoldLeaf), f.at(a * (hu - .25f), 1.0f, b * (hv - .25f)), f.at(a * (hu - .25f), 2.62f, b * (hv - .25f)), .022f, .022f, kGilt, 7);
    for (int i = 0; i < 4; ++i) {
        const Face s = w.s.plan.wall(i, u - hu + .1f, u + hu - .1f, v - hv + .1f, v + hv - .1f);
        written(q.of(K::Plaster), shifted(s, 0, 0, y), .5f * s.len, 2.71f, .15f, s.len - .3f, brand, .008f, kGilt);
    }
    facing(q.glow, -kUp, f.at(-hu + .4f, 2.612f, -hv + .4f), f.at(hu - .4f, 2.612f, -hv + .4f), f.at(hu - .4f, 2.612f, hv - .4f),
           f.at(-hu + .4f, 2.612f, hv - .4f), kWarm * .7f);
    w.person(f, 0, 0, Act::Work, "selling scent");
    w.person(f, .3f * hu, hv + .45f, Act::Look, "trying a scent", true);
    w.person(w.stand(u, y, v, kToRight), .2f, hu + .45f, Act::Look, "choosing a powder", true);
}
// What stands in a window to the street.
void display(VenueHouse& w, float u, int theme) {
    const float y = kF[0];
    Dice g(700u + (uint32_t)theme);
    const Face f = w.stand(u, y, 1.45f, kToFront);
    NyPart& q = w.thing(f);
    crate(q.of(K::Varnished), f, -2.25f, 2.25f, 0, .34f, -.75f, .85f, kWalnut * 1.4f, kNoFoot);
    crate(q.of(K::Plaster), f, -2.25f, 2.25f, .34f, 2.9f, -.75f, -.68f, theme & 1 ? kTeal * 1.3f : kRose * .8f, 0);
    solidOn(w.s, f, -2.25f, 2.25f, 0, 2.9f, -.75f, .85f);
    static const Vec3 cloth[6] = { { .48f, .05f, .07f }, { .06f, .10f, .24f }, { .60f, .54f, .42f },
                                   { .08f, .26f, .18f }, { .55f, .36f, .10f }, { .10f, .10f, .11f } };
    Pen p = w.pen(f);
    for (int i = 0; i < 3; ++i)
        shop::mannequin(p, g, -1.45f + 1.45f * (float)i, .34f, .05f + .2f * (float)(i & 1), cloth[(theme + i) % 6], cloth[(theme * 2 + i + 3) % 6],
                        (theme + i) % 3 != 0);
    if (theme % 2) for (int i = 0; i < 5; ++i) {                   // leaves blown across the back
        const Vec3 c = f.at(-1.9f + .95f * (float)i, 1.1f + .5f * (float)(i % 3), -.655f);
        blob(q.of(K::Plaster), c, f.r * .20f + kUp * .12f, kUp * .08f - f.r * .10f, f.n * .012f, i & 1 ? kGilt : Vec3(.60f, .24f, .05f), 4, 7);
    } else for (int i = 0; i < 4; ++i) {                           // presents
        const float x = -1.9f + 1.27f * (float)i, s = g.in(.13f, .2f);
        crate(q.of(K::Plaster), f, x - s, x + s, .34f, .34f + 1.7f * s, .42f, .42f + 1.6f * s, cloth[(i + theme) % 6]);
        crate(q.of(K::Plaster), f, x - .02f, x + .02f, .34f, .345f + 1.7f * s, .415f, .425f + 1.6f * s, kGilt);
    }
    for (float x : { -1.5f, 0.0f, 1.5f }) downlight(w, u + x, y + kHigh, 1.3f, x == 0 ? 70.0f : 0.0f);
    w.person(w.stand(u, 0, -1.5f, kToBack), .7f, 0, Act::Look, "looking in at the window");
}
void rackRow(VenueHouse& w, float u, float y, float v, float turn, float half, int n, uint32_t seed) {
    const Face f = w.stand(u, y, v, turn);
    rail(w, f, -half, half, n, seed);
    w.person(f, .3f * half, .62f, Act::Look, "going through the rail", true);
}
// One square table of folded things with a card on it.
void foldTable(VenueHouse& w, float u, float y, float v, const Vec3& wood, uint32_t seed) {
    const Face f = w.stand(u, y, v, kToFront);
    NyPart& q = w.thing(f);
    Dice g(seed);
    crate(q.of(K::Wood), f, -.75f, .75f, .72f, .78f, -.5f, .5f, wood, 0);
    crate(q.of(K::Wood), f, -.65f, .65f, .22f, .26f, -.42f, .42f, wood * .9f, 0);
    for (float x : { -.68f, .68f }) for (float d : { -.43f, .43f }) beam(q.of(K::Wood), f.at(x, 0, d), f.at(x, .72f, d), .03f, wood * .8f);
    solidOn(w.s, f, -.72f, .72f, 0, .78f, -.48f, .48f);
    static const Vec3 wool[7] = { { .50f, .09f, .06f }, { .08f, .14f, .30f }, { .62f, .56f, .44f }, { .14f, .30f, .20f },
                                  { .56f, .38f, .10f }, { .34f, .34f, .36f }, { .40f, .16f, .28f } };
    for (int i = 0; i < 4; ++i) for (int k = 0; k < 2; ++k) {
        const int high = 2 + g.n(4);
        const float x = -.56f + .37f * (float)i, d = -.24f + .46f * (float)k;
        const Vec3 c = wool[g.n(7)];
        for (int j = 0; j < high; ++j)
            crate(q.of(K::Plaster), f, x - .15f + g.in(-.01f, .01f), x + .15f, .78f + .045f * (float)j, .82f + .045f * (float)j, d - .19f, d + .19f,
                  c * (j & 1 ? 1.12f : .95f));
    }
    priceCard(q.of(K::Paper), f, 0, .80f, .49f, .16f, kPaper);
    w.person(f, .2f, .95f, Act::Look, "feeling the wool", true);
}
void toyShelf(VenueHouse& w, const Face& f, float x0, float x1, uint32_t seed) {
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0));
    Dice g(seed);
    static const Vec3 loud[6] = { { .70f, .08f, .05f }, { .08f, .26f, .62f }, { .74f, .52f, .06f },
                                  { .10f, .42f, .16f }, { .70f, .34f, .44f }, { .40f, .20f, .10f } };
    for (int k = 0; k < 4; ++k) {
        const float y = .25f + .52f * (float)k;
        bar(q.of(K::Wood), f, x0, x1, y - .04f, y, .02f, .42f, kPaper, 0);
        for (float x = x0 + .2f; x < x1 - .15f; x += .56f) {
            const Vec3 c = loud[g.n(6)], o = f.at(x, y, .22f);
            Mesh& p = q.of(K::Plaster);
            switch (g.n(5)) {
            case 0: {                                              // a bear
                const Vec3 fur = g.chance(.5f) ? Vec3(.38f, .22f, .10f) : Vec3(.60f, .46f, .26f);
                ball(p, o + kUp * .10f, Vec3(.085f, .10f, .075f), fur, 4, 7); ball(p, o + kUp * .245f, Vec3(.07f, .065f, .065f), fur * 1.1f, 4, 7);
                for (float e : { -1.0f, 1.0f }) {
                    ball(p, o + kUp * .30f + f.r * (.055f * e), Vec3(.025f, .025f, .02f), fur, 2, 5);
                    ball(p, o + kUp * .04f + f.r * (.075f * e) + f.n * .07f, Vec3(.035f, .035f, .05f), fur, 3, 5);
                }
                break; }
            case 1:
                crate(p, f, x - .11f, x + .11f, y + .04f, y + .13f, .12f, .32f, c);
                crate(p, f, x - .06f, x + .06f, y + .13f, y + .21f, .16f, .28f, c * 1.2f);
                for (float e : { -.08f, .08f }) rod(p, f.at(x + e, y + .035f, .12f), f.at(x + e, y + .035f, .33f), .035f, .035f, kRubber, 7);
                break;
            case 2:
                for (int j = 0; j < 3; ++j)
                    crate(p, f, x - .05f + .02f * (float)j, x + .05f + .02f * (float)j, y + .10f * (float)j, y + .10f * (float)(j + 1), .16f, .26f,
                          loud[(k + j + g.n(3)) % 6]);
                break;
            case 3:
                ball(p, o + kUp * .11f, Vec3(.11f, .11f, .11f), c, 5, 9);
                lathe(p, o + kUp * .11f, { { .112f, -.02f }, { .112f, .02f } }, kPaper, 10);
                break;
            default: crate(p, f, x - .13f, x + .13f, y, y + .34f, .10f, .24f, c); panel(p, f, x - .09f, x + .09f, y + .08f, y + .24f, .245f, kPaper);
            }
        }
    }
    for (float x : { x0 - .04f, x1 }) bar(q.of(K::Wood), f, x, x + .04f, 0, 2.2f, .02f, .44f, kPaper * .9f, kNoFoot);
    panel(q.of(K::Wood), f, x0, x1, .05f, 2.2f, .022f, Vec3(.30f, .46f, .52f));
    solidOn(w.s, f, x0, x1, 0, 2.2f, 0, .44f);
}
// What keeps so wide a floor from looking bare: a runner to walk on, islands of carpet
// for each department, banners down the well of light and garlands from pillar to pillar.
void carpets(VenueHouse& w) {
    const Vec3 edge = kGilt * .75f;
    rug(w, 12.9f, 18.2f, 1.2f, 4.0f, kF[0], kTeal * 1.5f, edge);
    for (float u : { 1.0f, 21.0f }) {
        rug(w, u + 1.0f, u + 9.0f, 18.9f, 27.0f, kF[0], kRose * .75f, edge);
        rug(w, u + 1.0f, u + 9.0f, 2.4f, 10.2f, kF[1], Vec3(.30f, .20f, .22f), edge);
        rug(w, u + 1.4f, u + 8.6f, 12.2f, 20.6f, kF[1], kTeal * 1.3f, edge);
    }
    rug(w, 1.0f, 11.0f, 14.6f, 26.8f, kF[2], Vec3(.44f, .36f, .22f), edge);
    rug(w, 1.0f, 9.8f, 3.6f, 13.4f, kF[2], Vec3(.50f, .16f, .10f), Vec3(.62f, .50f, .16f));
    for (int i = 0; i < 4; ++i) {
        const float u = 11.4f + 2.75f * (float)i;
        Mesh& m = w.h.form(u, 6).of(K::Plaster);
        for (float s : { 0.0f, 1.0f }) {
            const Face f = w.stand(u, 0, s > 0 ? 8.7f : 3.7f, s > 0 ? kToFront : kToBack);
            for (float e : { 1.0f, -1.0f }) {
                facing(m, f.n * e, f.at(-.38f, 7.2f, 0), f.at(.38f, 7.2f, 0), f.at(.38f, 12.6f, 0), f.at(-.38f, 12.6f, 0),
                       i & 1 ? kTeal * 1.8f : kRose);
                tri(m, f.n * e, f.at(-.38f, 7.2f, 0), f.at(.38f, 7.2f, 0), f.at(0, 6.7f, 0), i & 1 ? kTeal * 1.8f : kRose);
                Face g = f;
                if (e < 0) { g.r = f.r * -1.0f; g.n = f.n * -1.0f; }
                for (int k = 0; k < 2; ++k) print(m, g, -.2f, 11.2f - 1.8f * (float)k, .62f, k == 0 ? "L" : "D", .012f, kGilt * 1.2f);
            }
            rod(w.h.form(u, 6).of(K::GoldLeaf), f.at(-.45f, 12.62f, 0), f.at(.45f, 12.62f, 0), .02f, .02f, kGilt, 6);
        }
    }
    for (int i = 0; i < 3; ++i)
        for (float v : { 11.4f, 19.6f })
            for (float u : { 3.2f, 27.9f })
                stringLights(w, w.h.at(u, kF[i] + 3.75f, v), w.h.at(u, kF[i] + 3.75f, v + 8.1f), .55f, 9, i == 2 ? kNeonGold : kWarm);
}
void furnishTop(VenueHouse& w, int hall, float W) {
    const float y = kF[2];
    // ---- toys: shelves down the left, a railway on a table, a giraffe one can stand under
    toyShelf(w, w.wallOf(hall, 3), w.x(hall, 3, 2.4f), w.x(hall, 3, 12.6f), 61);
    signOver(w, w.wallOf(hall, 3), w.x(hall, 3, 7.5f), 2.75f, .34f, "TOYS", kRed, kPaper, true);
    const Face t = w.stand(kTrainTable.x, y, kTrainTable.z, kToFront);
    {
        NyPart& q = w.thing(t);
        crate(q.of(K::Wood), t, -1.5f, 1.5f, .62f, .70f, -.95f, .95f, kOak * 1.3f, 0);
        panel(q.of(K::SignBoard), { t.o, t.r, t.n, 0 }, -1.45f, 1.45f, 0, .62f, .88f, kRed * .8f);
        crate(q.of(K::SignBoard), t, -1.45f, 1.45f, 0, .62f, -.88f, .88f, kRed * .8f, kNoFoot | kNoTop | kNoFront);
        flat(w.h, q.of(K::Grass), kTrainTable.x - 1.46f, kTrainTable.x + 1.46f, kTrainTable.z - .91f, kTrainTable.z + .91f, y + .706f, true,
             Vec3(.6f, .8f, .5f));
        for (int i = 0; i < 40; ++i) {                             // sleepers round the oval, two rails over them
            const float a = TWO_PI * (float)i / 40.0f, b = TWO_PI * (float)(i + 1) / 40.0f;
            auto at = [&](float g, float r) { return t.at((1.15f + r) * std::cos(g), .725f, (.62f + r) * std::sin(g)); };
            beam(q.of(K::Varnished), at(a, -.06f) - kUp * .012f, at(a, .06f) - kUp * .012f, .012f, kWalnut);
            for (float r : { -.035f, .035f }) beam(q.of(K::Chrome), at(a, r), at(b, r), .005f, kChrome);
        }
        for (int i = 0; i < 9; ++i) {                              // a village and its wood inside the line
            const float x = -.7f + .175f * (float)i, d = i & 1 ? .22f : -.2f;
            if (i % 3) {
                rod(q.of(K::Varnished), t.at(x, .70f, d), t.at(x, .76f, d), .008f, .008f, kWalnut, 4);
                lathe(q.of(K::Grass), t.at(x, .75f, d), { { .05f, 0 }, { 0, .13f } }, kLeafCol * .8f, 6);
                continue;
            }
            crate(q.of(K::Paper), t, x - .06f, x + .06f, .70f, .79f, d - .05f, d + .05f, kPaper);
            for (float e : { 1.0f, -1.0f })
                facing(q.of(K::Plaster), t.n * e + kUp, t.at(x - .07f, .79f, d + .06f * e), t.at(x + .07f, .79f, d + .06f * e),
                       t.at(x + .07f, .85f, d), t.at(x - .07f, .85f, d), kRed);
        }
        solidOn(w.s, t, -1.5f, 1.5f, 0, .72f, -.95f, .95f);
        look(w, t, 0, 1.45f, "The railway that never stops");
        for (int i = 0; i < 4; ++i) w.person(t, -1.1f + .72f * (float)i, i & 1 ? -1.4f : 1.4f, Act::Look, "watching the toy train", !(i & 1));
    }
    {   // The giraffe: neck to the ceiling
        const Face g = w.stand(9.4f, y, 3.0f, kToRight);
        Mesh& m = w.thing(g).of(K::Plaster);
        const Vec3 hide(.62f, .42f, .16f), spot(.32f, .17f, .06f);
        const size_t from = m.verts.size();
        blob(m, g.at(0, 1.45f, 0), g.r * .30f, kUp * .32f, g.n * .62f, hide, 7, 10);
        rod(m, g.at(0, 1.6f, .45f), g.at(0, 3.25f, .85f), .17f, .10f, hide, 9);
        blob(m, g.at(0, 3.36f, 1.0f), g.r * .10f, kUp * .11f, g.n * .25f, hide, 5, 8);
        smooth(m, from, .4f);
        for (float x : { -.18f, .18f }) for (float d : { -.42f, .42f }) rod(m, g.at(x, 0, d), g.at(x, 1.3f, d), .05f, .08f, hide * .95f, 7);
        for (float x : { -.05f, .05f }) rod(m, g.at(x, 3.44f, .88f), g.at(x, 3.60f, .86f), .014f, .022f, spot, 5);
        for (int i = 0; i < 12; ++i) {
            const float a = 1.1f * (float)i, d = -.5f + .09f * (float)i;
            ball(m, g.at(.27f * std::sin(a) * std::sqrt(1 - d * d * 2), 1.45f + .28f * std::cos(a) * std::sqrt(1 - d * d * 2), d),
                 Vec3(.07f, .06f, .08f), spot, 3, 6);
        }
        for (int i = 0; i < 5; ++i)
            ball(m, g.at(i & 1 ? .12f : -.12f, 1.9f + .28f * (float)i, .55f + .065f * (float)i), Vec3(.05f, .07f, .05f), spot, 3, 6);
        solidOn(w.s, g, -.3f, .3f, 0, 2.0f, -.6f, .7f);
    }
    // ---- the rooms nobody lives in: beds, a parlour, lamps
    const Face r = w.wallOf(hall, 1);
    for (int i = 0; i < 3; ++i) {
        const float v = 4.2f + 3.6f * (float)i;
        bed(w, shifted(r, w.x(hall, 1, v)), Bed::Hotel, i == 1 ? kTeal * 1.8f : i ? kRose : kNavy * 2.2f);
        const Vec3 o = r.at(w.x(hall, 1, v + 1.35f), 0, .35f);
        NyPart& q = w.h.things.at(o);
        crate(q.of(K::Varnished), { o, r.r, r.n, 0 }, -.24f, .24f, 0, .52f, -.2f, .2f, kWalnut * 1.5f, kNoFoot);
        lathe(q.of(K::Stone), o + kUp * .52f, { { .07f, 0 }, { .09f, .12f }, { .02f, .26f }, { .02f, .30f } }, kTeal * 2, 9);
        lathe(q.glow, o + kUp * .80f, { { .16f, 0 }, { .10f, .20f } }, kWarm * .6f, 12);
        if (i < 2) {
            crate(q.of(K::Plaster), shifted(r, w.x(hall, 1, v + 1.8f)), -.04f, .04f, 0, 2.6f, .02f, 2.6f, kIvoryWall * .9f, kNoFoot);
            solidOn(w.s, shifted(r, w.x(hall, 1, v + 1.8f)), -.04f, .04f, 0, 2.6f, 0, 2.6f);
        }
        w.person(r, w.x(hall, 1, v - .8f), 2.7f, Act::Look, "thinking about a bed", true);
    }
    rug(w, 22.2f, 28.6f, 15.6f, 20.4f, y, kTeal * 1.4f, kGilt * .7f);
    sofa(w, w.stand(25.4f, y, 20.0f, kToFront), 2.3f, kRose * 1.1f);
    sofa(w, w.stand(28.4f, y, 17.6f, kToLeft), 1.5f, kTeal * 2.0f);
    chair(w.thing(w.stand(22.7f, y, 17.6f, kToRight)), w.stand(22.7f, y, 17.6f, kToRight), Seat::Club, kLeather);
    roundTable(w.h.thing(25.4f, 17.7f), w.h.at(25.4f, y, 17.7f), .5f, kWalnut * 1.6f, false);
    sit(w, w.stand(22.7f, y, 17.6f, kToRight), 0, .1f, "A chair with the price still on");
    w.person(w.stand(25.4f, y, 20.0f, kToFront), .4f, .1f, Act::Sit, "sitting on a sofa he will not buy");
    pendant(w.h, w.h.at(25.4f, y + kHigh, 17.8f), 1.3f, .5f, nya::Light::Sputnik, 120);
    for (int i = 0; i < 6; ++i) {                                  // standard lamps in a row, every one lit
        const Vec3 o = w.h.at(22.3f + 1.2f * (float)i, y, 24.4f);
        NyPart& q = w.h.things.at(o);
        lathe(q.of(K::Metal), o, { { .15f, 0 }, { .15f, .03f }, { .015f, .05f }, { .015f, 1.5f } }, i & 1 ? kBrass : kSteelDark, 9);
        lathe(q.glow, o + kUp * 1.42f, { { i % 3 ? .22f : .15f, 0 }, { i % 3 ? .12f : .15f, .27f } }, i % 2 ? kWarm * .55f : Vec3(.50f, .26f, .20f),
              12);
    }
    w.s.solid(22.1f, 28.5f, y, y + 1.7f, 24.25f, 24.55f, Surface::ThinMetal);
    w.h.lamp(w.h.at(25.2f, y + 1.9f, 25.2f), 90, 9);
    {   // wireless sets and televisions, all on the same programme
        const Face b = w.wallOf(hall, 2);
        const float x0 = w.x(hall, 2, 20.0f), x1 = w.x(hall, 2, 27.0f);
        buffet(w, shifted(b, 0, .62f), x0, x1, .55f, .55f, K::Varnished, kWalnut * 1.5f, kWalnut * 2, 8);
        for (int k = 0; k < 2; ++k)
            for (int i = 0; i < 5; ++i)
                monitorOn(w, b, lerpf(x0, x1, ((float)i + .5f) / 5.0f), .62f + .92f * (float)k, 1.15f, .42f - .3f * (float)k, 3);
        serve(w, shifted(b, .5f * (x0 + x1), .62f), 0, .7f, NyUse::Shop, (int)ShopKind::Electronics, "Lindquist & Dahl Electric");
        w.person(b, x0 + 1.5f, 1.6f, Act::Look, "watching ten televisions", true);
        w.person(b, x0 + 4.0f, 1.5f, Act::Look, "watching ten televisions", true);
    }
    signOver(w, w.wallOf(hall, 1), w.x(hall, 1, 8.0f), 3.1f, .30f, "THE BEDROOM", kTeal, kGilt);
    (void)W;
}
void tea(VenueHouse& w, int room) {
    const float y = kF[2];
    for (int i = 0; i < 6; ++i) {
        const Face f = w.stand(9.0f + 3.4f * (float)(i % 3) + (i > 2 ? 1.0f : 0), y, 33.0f + 2.7f * (float)(i / 3), kToFront);
        cloche(w, f, .55f, i & 1 ? kLinen : kRose * 1.3f, 3, kGilt, false);
        lathe(w.thing(f).of(K::Plaster), f.at(.24f, .755f, .18f), { { .05f, 0 }, { .085f, .06f }, { .05f, .11f }, { 0, .13f } }, kTeal * 3, 9);
        for (int k = 0; k < 3; ++k) {
            const float a = TWO_PI * (float)k / 3.0f + .3f;
            const Vec3 d = f.r * std::sin(a) + f.n * std::cos(a);
            w.person({ f.o + d * .83f, cross(d * -1.0f, kUp), d * -1.0f, 0 }, 0, 0, Act::Sit, "having tea and cake");
        }
        if (i == 0) {
            const Vec3 d = f.r * std::sin(.3f) + f.n * std::cos(.3f);
            sit(w, { f.o + d * .83f, cross(d * -1.0f, kUp), d * -1.0f, 0 }, 0, 0, "Tea at the top of the house");
        }
    }
    const Face c = w.stand(22.4f, y, 34.6f, kToLeft);
    buffet(w, c, -2.0f, 2.0f, 1.0f, .6f, K::Wood, kIvoryWall * .8f, kMarble, 5);
    NyPart& q = w.thing(c);
    till(q, turnedBack(c), 1.5f, 1.0f, .3f);
    for (int i = 0; i < 4; ++i) {                                  // cakes under glass bells
        const Vec3 o = c.at(-1.5f + .7f * (float)i, 1.0f, -.28f);
        lathe(q.of(K::Plaster), o, { { .06f, 0 }, { .03f, .08f }, { .17f, .11f }, { .17f, .13f }, { 0, .13f } }, kTileWhite, 12);
        static const Vec3 cake[4] = { { .30f, .13f, .05f }, { .66f, .28f, .32f }, { .66f, .56f, .30f }, { .46f, .24f, .08f } };
        lathe(q.of(K::Plaster), o + kUp * .13f, { { .13f, 0 }, { .13f, .10f }, { .11f, .115f }, { 0, .115f } }, cake[i], 12);
        for (int k = 0; k < 5; ++k)
            ball(q.of(K::Plaster), o + Vec3(.08f * std::sin(1.26f * (float)k), .255f, .08f * std::cos(1.26f * (float)k)), Vec3(.018f, .018f, .018f),
                 kRed, 2, 5);
    }
    serve(w, c, 0, .8f, NyUse::Shop, (int)ShopKind::Coffee, "The Top Floor Tea Room");
    w.person(c, 0, -.9f, Act::Work, "cutting cake");
    stock(w.h, shifted(w.wallOf(room, 1), 0, .05f), w.x(room, 1, 36.6f), w.x(room, 1, 32.6f), 1.0f, 3, .45f, .3f, Goods::Tins, kIvoryWall);
    for (float u : { 10.0f, 15.4f }) painting(w.h, w.wallOf(room, 2), w.x(room, 2, u), 1.5f, 2.2f, 1.2f, Picture::Harbour, kGilt);
    palm(w.h, 7.0f, y, 36.8f, 1.5f, kTeal * 2);
    palm(w.h, 19.6f, y, 37.0f, 1.5f, kTeal * 2);
    for (float u : { 9.6f, 13.8f, 18.4f }) pendant(w.h, w.h.at(u, y + 3.6f, 34.3f), .9f, .34f, nya::Light::Dish, u < 12 || u > 16 ? 90.0f : 0.0f);
}
}

static void storeHouse(const Plan& plan, NyDetail& out) {
    VenueHouse w(NyVenue::Store, out, plan, 601, 19, 42);
    const float W = plan.w, D = plan.deep, R = W - .4f;
    const int house = w.volume({ 0, W, 0, 14.6f, .4f, D }, K::Stone, kLime, 1.2f);
    w.base(house, K::Granite, kGranite * 1.3f, .9f);
    Finish hall = finish(kIvoryWall, 0, kWalnut, Ground::Checks, Vec3(.64f, .61f, .54f), Vec3(.52f, .47f, .38f));
    hall.grain = 1.2f; hall.ceiling = Vec3(.66f, .65f, .60f); hall.dress.crown = .35f; hall.dress.trim = kGilt;
    Finish dress = hall;
    dress.ground = Ground::Boards; dress.fa = kOak * 1.7f; dress.fb = kOak * 1.4f; dress.grain = .35f; dress.dress.wall = kRose * 1.15f;
    Finish toys = hall;
    toys.ground = Ground::Carpet; toys.fa = Vec3(.24f, .32f, .36f); toys.dress.wall = Vec3(.52f, .58f, .56f);
    const Finish plain = finish(kInstitute, 1.2f, kSlate * 2, Ground::Tiles, kConcrete, kConcrete * .9f),
                 tearoom = finish(Vec3(.54f, .40f, .36f), 1.1f, kIvoryWall, Ground::Boards, kOak * 1.5f, kWalnut * 2);
    int f[3];
    const char* const names[3] = { "Lindquist & Dahl", "Clothes and shoes", "Toys and furniture" };
    const Finish* const fin[3] = { &hall, &dress, &toys };
    for (int i = 0; i < 3; ++i) f[i] = w.space({ .4f, R, kF[i], kF[i] + kHigh, .8f, kBackV }, *fin[i], names[i], .30f, .4f);
    w.space({ .4f, 3.5f, kFoot, 13.0f, kBackV + .35f, D - .4f }, plain, "Store stairs", .18f, .55f);
    const int stockRoom = w.space({ 3.9f, R, kFoot, 4.2f, kBackV + .35f, D - .4f }, plain, "Goods in", .16f, .6f);
    const int fitting = w.space({ 3.9f, 19.0f, kF[1], kF[1] + 3.2f, kBackV + .35f, D - .4f }, dress, "Fitting rooms", .2f, .7f);
    const int top = w.space({ 3.9f, 24.6f, kF[2], kF[2] + 3.6f, kBackV + .35f, D - .4f }, tearoom, "Tea room", .32f, .6f);
    // The well of light over the scent, and the holes the escalators come up by.
    const Box3 light[2] = { { 10.6f, 20.5f, kF[0] + kHigh, kF[1], 3.4f, 9.0f }, { 10.6f, 20.5f, kF[1] + kHigh, kF[2], 3.4f, 9.0f } };
    const Box3 hole[2] = { { 13.9f, 17.2f, kF[0] + kHigh, kF[1], kFootV[0] + 3.4f, kFootV[0] + kRun.run() },
                           { 13.9f, 17.2f, kF[1] + kHigh, kF[2], kFootV[1] + 3.4f, kFootV[1] + kRun.run() } };
    for (int i = 0; i < 2; ++i) for (const Box3* h : { &light[i], &hole[i] }) {
        w.at(f[i]).above.push_back(*h);
        w.at(f[i + 1]).holes.push_back(*h);
        w.carve(*h);
        guard(w, *h, kF[i + 1], nya::Rail::Deco, h == &hole[i] ? 2 : -1);
    }
    w.entrance(house, f[0], 0, 13.6f, 15.4f, 3.0f, kBrass);
    w.entrance(house, f[0], 0, 15.7f, 17.5f, 3.0f, kBrass);
    for (int i = 0; i < 3; ++i) w.door(f[i], 2, 1.2f, 2.6f, 2.3f, kWalnut);
    w.leafed(f[0], 2, 26.0f, 27.4f, kWalnut);
    w.door(f[1], 2, 6.0f, 8.0f, 2.4f, kGilt);
    w.door(f[2], 2, 9.0f, 12.6f, 2.7f, kGilt);
    const float bay[4] = { 4.0f, 9.6f, 21.5f, 27.1f };
    for (float u : bay) w.glass(f[0], 0, u - 2.3f, u + 2.3f, .55f, 3.4f, 3, 1, kBrass);
    for (int i = 1; i < 3; ++i)
        for (float u : { 4.0f, 9.6f, 15.55f, 21.5f, 27.1f })
            w.window(house, 0, u - 1.9f, u + 1.9f, kF[i] + .7f, kF[i] + 3.5f, 4, 3, kIron * 1.4f, kLime);
    w.windows(house, 1, 3, 30, 5, 2.2f, kF[1] + 1.0f, kF[1] + 3.3f, 3, 3);
    w.windows(house, 3, 3, 30, 5, 2.2f, kF[2] + 1.0f, kF[2] + 3.3f, 3, 3);
    w.raise();

    // ---- the front: giant pilasters, a clock over the door, flags
    const Face o = w.outer(house, 0);
    Mesh& st = w.s.fine.at(o.at(15, 0, 0)).of(K::Stone);
    for (float x : { .75f, 6.8f, 12.55f, 18.55f, 24.3f, W - .75f }) pilasterOn(w, o, x, .42f, 4.7f, 13.3f, .28f, kLime * 1.05f);
    for (float x : { .75f, 6.8f, 12.55f, 18.55f, 24.3f, W - .75f }) bar(st, o, x - .5f, x + .5f, 0, 4.2f, 0, .30f, kGranite * 1.5f);
    course(w, o, 0, W, 4.2f, .5f, .42f, kLime);
    dentils(st, o, .1f, W - .1f, 13.35f, .20f, .20f, .20f, 0, .3f, kLime);
    course(w, o, 0, W, 13.6f, .9f, .85f, kLime);
    named(w.s.fine.at(o.at(15, 0, 0)).of(K::GoldLeaf), o, .5f * W, 3.62f, .42f, 5.3f, "LINDQUIST AND DAHL", .10f, kGilt * 1.2f);
    canopy(w.s, o, 12.9f, 18.2f, 3.28f, 2.2f, kGilt * .8f);
    for (float u : bay) awning(w, o, u - 2.35f, u + 2.35f, 4.1f, 1.35f, .75f, Vec3(.06f, .20f, .19f), kIvoryWall, 9);
    {
        const Vec3 c = o.at(.5f * W, 8.9f, .55f);                 // the clock people meet under
        dial(w.s.fine.at(c).of(K::GoldLeaf), w.s.fine.at(c).glow, c, o.r, o.n, .8f, kGilt);
        for (float e : { -.7f, .7f }) beam(w.s.fine.at(c).of(K::Ironwork), o.at(.5f * W + e, 9.7f, 0), o.at(.5f * W + e * .6f, 9.6f, .5f), .05f, kIron);
        for (float x : { 6.8f, 24.3f }) {
            const Vec3 a = o.at(x, 12.6f, .3f), b = o.at(x, 14.4f, 2.3f);
            rod(w.s.fine.at(a).of(K::GoldLeaf), a, b, .05f, .03f, kGilt, 7);
            Mesh& m = w.s.fine.at(a).of(K::Plaster);
            for (int i = 0; i < 5; ++i) for (float e : { 1.0f, -1.0f }) {
                auto at = [&](int k, float y) { return lerp(a, b, .45f + .11f * (float)k) - kUp * y + o.r * (.10f * std::sin(1.7f * (float)k)); };
                facing(m, o.r * e, at(i, 0), at(i + 1, 0), at(i + 1, 1.8f), at(i, 1.8f), i % 2 ? kTeal * 1.6f : kIvoryWall);
            }
        }
    }
    for (int k = 0; k < 2; ++k) blade(w, o, k ? W - .75f : .75f, 5.4f, 11.6f, 1.3f, "DAHLS", kTeal * .7f, kNeonGold);

    // ---- the ground floor
    for (int i = 0; i < 4; ++i) display(w, bay[i], i);
    island(w, 15.55f, 6.2f, 2.3f, 1.6f, kF[0], "ODELINE", kWalnut * 1.6f, 11);
    island(w, 5.8f, 7.6f, 2.0f, 1.5f, kF[0], "MAISON VIREL", kTeal * 1.6f, 12);
    island(w, 25.2f, 7.6f, 2.0f, 1.5f, kF[0], "SAINT ORME", kRose * .9f, 13);
    island(w, 7.0f, 14.2f, 2.0f, 1.5f, kF[0], "WATCHES", kWalnut * 1.4f, 14);
    island(w, 24.2f, 14.2f, 2.0f, 1.5f, kF[0], "GLOVES AND TIES", kOak * 1.2f, 15);
    carpets(w);
    pendant(w.h, w.h.at(15.55f, kF[2] + kHigh, 6.2f), 5.6f, 1.5f, nya::Light::Rings, 230);
    for (float u : { 6.4f, 24.7f })
        for (float v : { 5.0f, 12.0f, 19.0f, 26.0f })
            pendant(w.h, w.h.at(u, kF[0] + kHigh, v), .7f, .42f, nya::Light::Dish, v == 5.0f || v == 19.0f ? 150.0f : 90.0f);
    for (float u : { 3.2f, 11.2f, 19.9f, 27.9f })
        for (float v : { 11.4f, 19.6f, 27.6f })
            for (int i = 0; i < 3; ++i)
                post(w, u, kF[i], kF[i] + kHigh, v, .20f, Post::Iron, i == 0 ? kIvoryWall * 1.05f : i == 1 ? kGilt * .9f : kTeal * 2.2f);
    {
        const Face l = w.wallOf(f[0], 3), r = w.wallOf(f[0], 1);
        Dice g(41);
        shop::ShelfLook look_;
        look_.high = 2.3f; look_.rows = 4; look_.col = kWalnut * 1.8f; look_.skin = K::Varnished; look_.header = true;
        shop::shelves(w.pen(shifted(l, w.x(f[0], 3, 12.0f))), g, 6.0f, look_, shop::Stock::Hats, shop::Stock::Hats);
        signOver(w, l, w.x(f[0], 3, 12.0f), 2.6f, .26f, "HATS", kTeal, kGilt);
        shop::shelves(w.pen(shifted(r, w.x(f[0], 1, 12.0f))), g, 6.0f, look_, shop::Stock::Folded, shop::Stock::Folded);
        signOver(w, r, w.x(f[0], 1, 12.0f), 2.6f, .26f, "SCARVES", kTeal, kGilt);
        shop::shelves(w.pen(shifted(l, w.x(f[0], 3, 22.4f))), g, 7.0f, look_, shop::Stock::Packs, shop::Stock::Jars);
        signOver(w, l, w.x(f[0], 3, 22.4f), 2.6f, .26f, "SOAP", kTeal, kGilt);
        for (int i = 0; i < 3; ++i) {
            mirrorOn(w, r, w.x(f[0], 1, 21.6f + 2.4f * (float)i), w.x(f[0], 1, 20.0f + 2.4f * (float)i), .5f, 2.3f, kGilt);
            w.person(r, w.x(f[0], 1, 20.8f + 2.4f * (float)i), .8f, Act::Look, "trying on a hat", true);
        }
        for (int i = 0; i < 4; ++i) foldTable(w, i & 1 ? 24.6f : 6.4f, kF[0], 20.6f + 4.2f * (float)(i / 2), kOak * 1.3f, 80u + (uint32_t)i);
    }
    for (int i = 0; i < 5; ++i)
        w.person(w.stand(12.6f + 1.5f * (float)i, kF[0], 2.4f + .35f * (float)(i % 3), kToBack), 0, 0, Act::Stand, "coming in out of the street");
    {   // what the back wall of the ground floor is for: wrapping, and the way up written large
        const Face b = w.wallOf(f[0], 2);
        const float x = w.x(f[0], 2, 21.0f);
        buffet(w, shifted(b, x, 1.5f), -2.2f, 2.2f, 1.0f, .6f, K::Varnished, kWalnut * 1.6f, kMarble, 6);
        NyPart& q = w.thing(shifted(b, x));
        till(q, turnedBack(shifted(b, x, 1.5f)), -1.6f, 1.0f, .3f);
        for (int i = 0; i < 6; ++i)
            rod(q.of(K::Plaster), b.at(x - 1.6f + .4f * (float)i, 1.9f, .15f), b.at(x - 1.28f + .4f * (float)i, 1.9f, .15f), .09f, .09f,
                i % 3 == 0   ? kTeal * 2
                : i % 3 == 1 ? kRose
                             : kGilt,
                10);
        signOver(w, b, x, 2.6f, .26f, "PARCELS WRAPPED", kTeal, kGilt);
        serve(w, shifted(b, x, 1.5f), 0, .8f, NyUse::Shop, (int)ShopKind::Clothes, "Lindquist & Dahl");
        w.person(shifted(b, x, 1.5f), .4f, -.95f, Act::Work, "tying a bow");
        for (int i = 0; i < 3; ++i) w.person(shifted(b, x, 1.5f), .3f, .8f + .7f * (float)i, Act::Stand, "queueing with parcels", true);
        board(w, b, w.x(f[0], 2, 15.55f), 1.2f, 2.6f, 1.8f, false);
        written(w.h.things.at(b.at(w.x(f[0], 2, 15.55f), 0, 0)).of(K::Plaster), b, w.x(f[0], 2, 15.55f), 3.2f, .24f, 3, "STORE GUIDE", .02f, kTeal);
    }

    // ---- escalators
    for (int i = 0; i < 2; ++i)
        for (float u : { kUpU, kDownU }) escalator(w, w.stand(u, kF[i], kFootV[i], kToBack), kRun, kGilt * .8f, Vec3(.40f, .52f, .50f));
    for (int i = 0; i < 2; ++i) for (int k = 0; k < 2; ++k) {
        const Face s = w.stand(k ? kDownU : kUpU, kF[i], kFootV[i], kToFront);
        written(w.thing(s).of(K::Plaster), s, 0, .03f, .12f, .8f, k ? "DOWN" : "UP", 1.12f, kGilt);
    }

    // ---- clothes: rails, tables, a wall of shoes
    {
        for (int k = 0; k < 2; ++k) for (int i = 0; i < 3; ++i) {
            rackRow(w, k ? 24.6f : 6.2f, kF[1], 4.0f + 2.7f * (float)i, i & 1 ? kToBack : kToFront, 1.9f, 17, 300u + (uint32_t)(i + 5 * k));
            foldTable(w, k ? 24.2f : 7.0f, kF[1], 13.6f + 2.8f * (float)i, kWalnut * 1.8f, 320u + (uint32_t)(i + 7 * k));
        }
        Dice g(52);
        for (int i = 0; i < 6; ++i) {
            const float u = i < 3 ? 9.6f : 21.7f, v = 11.8f + 5.0f * (float)(i % 3);
            Pen p = w.pen(w.stand(u, kF[1], v, i < 3 ? kToRight : kToLeft));
            shop::mannequin(p, g, 0, .0f, 0, i % 2 ? kNavy * 2.5f : kRed * .8f, i % 3 ? kSlate * 1.4f : kRose, i % 2 == 0);
            w.s.solid(u - .2f, u + .2f, kF[1], kF[1] + 1.7f, v - .2f, v + .2f, Surface::Default);
        }
        const Face r = w.wallOf(f[1], 1), l = w.wallOf(f[1], 3), b = w.wallOf(f[1], 2);
        shop::ShelfLook s;
        s.high = 2.1f; s.rows = 4; s.col = kPaper; s.skin = K::Wood; s.deep = .34f;
        shop::shelves(w.pen(shifted(r, w.x(f[1], 1, 25.6f))), g, 8.0f, s, shop::Stock::Shoes, shop::Stock::Shoes);
        signOver(w, r, w.x(f[1], 1, 25.6f), 2.5f, .3f, "SHOES", kRose * .5f, kGilt, true);
        bench(w, w.stand(27.6f, kF[1], 25.6f, kToRight), -2.2f, 2.2f, kRose * 1.2f, false);
        for (int i = 0; i < 3; ++i) w.person(w.stand(27.6f, kF[1], 25.6f, kToRight), -1.5f + 1.5f * (float)i, .25f, Act::Sit, "trying shoes");
        sit(w, w.stand(27.6f, kF[1], 25.6f, kToRight), .7f, .85f, "A bench among the shoes");
        serve(w, r, w.x(f[1], 1, 28.8f), .95f, NyUse::Shop, (int)ShopKind::Shoes, "Shoes at Lindquist & Dahl");
        w.person(r, w.x(f[1], 1, 23.0f), .75f, Act::Work, "fetching the other size");
        for (int i = 0; i < 4; ++i) mirrorOn(w, l, w.x(f[1], 3, 13.0f + 4.2f * (float)i), w.x(f[1], 3, 14.4f + 4.2f * (float)i), .2f, 2.2f, kGilt);
        for (int i = 0; i < 3; ++i) { rail(w, shifted(l, w.x(f[1], 3, 15.8f + 4.2f * (float)i), .45f), -.95f, .95f, 12, 350u + (uint32_t)i); }
        buffet(w, shifted(b, w.x(f[1], 2, 22.0f), 1.5f), -1.6f, 1.6f, 1.0f, .6f, K::Varnished, kWalnut * 1.6f, kMarble, 4);
        till(w.thing(shifted(b, w.x(f[1], 2, 22.0f))), turnedBack(shifted(b, w.x(f[1], 2, 22.0f), 1.5f)), 1.0f, 1.0f, .3f);
        serve(w, shifted(b, w.x(f[1], 2, 22.0f), 1.5f), 0, .8f, NyUse::Shop, (int)ShopKind::Clothes, "Clothes at Lindquist & Dahl");
        w.person(shifted(b, w.x(f[1], 2, 22.0f), 1.5f), 0, -.95f, Act::Work, "folding");
        signOver(w, b, w.x(f[1], 2, 7.0f), 2.75f, .2f, "FITTING ROOMS", kRose * .5f, kGilt);
        for (float u : { 6.0f, 25.0f })
            for (float v : { 5.5f, 14.0f, 22.5f })
                pendant(w.h, w.h.at(u, kF[1] + kHigh, v), .8f, .4f, nya::Light::Tiers, v == 14.0f ? 90.0f : 130.0f);
    }
    // ---- fitting rooms: curtains on a rail, a stool and a glass in each
    for (int i = 0; i < 5; ++i) {
        const Face b = shifted(w.wallOf(fitting, 2), w.x(fitting, 2, 5.4f + 2.6f * (float)i));
        NyPart& q = w.thing(b);
        for (float x : { -1.0f, 1.0f }) {
            crate(q.of(K::Wood), b, x - .03f, x + .03f, .1f, 2.2f, 0, 1.7f, kIvoryWall, 0);
            solidOn(w.s, b, x - .04f, x + .04f, 0, 2.2f, 0, 1.7f);
        }
        rod(q.of(K::GoldLeaf), b.at(-1.0f, 2.15f, 1.68f), b.at(1.0f, 2.15f, 1.68f), .016f, .016f, kGilt, 6);
        curtain(q.of(K::Velvet), b, -.95f, i % 2 ? -.35f : .55f, .15f, 2.13f, 1.68f, .05f, .16f, i & 1 ? kTeal * 1.8f : kRose, true);
        mirrorOn(w, b, -.45f, .45f, .3f, 2.0f, kGilt);
        chair(q, shifted(b, .7f, .4f), Seat::Stool, kRose);
        if (i % 2) w.person(b, 0, .9f, Act::Look, "looking at himself in it", true);
    }
    for (float u : { 6.5f, 11.5f, 16.5f }) globe(w, u, kF[1] + 3.2f, 33.4f, .17f, 70, .4f);
    furnishTop(w, f[2], W);
    for (float u : { 6.2f, 15.55f })
        for (float v : { 13.0f, 24.0f })
            if (u < 10 || v > 14) pendant(w.h, w.h.at(u, kF[2] + kHigh, v), .8f, .5f, nya::Light::Dish, 140);
    pendant(w.h, w.h.at(6.2f, kF[2] + kHigh, 5.6f), .9f, .5f, nya::Light::Sputnik, 130);
    for (float v : { 5.0f, 11.0f }) pendant(w.h, w.h.at(26.0f, kF[2] + kHigh, v), .8f, .4f, nya::Light::Dish, 110);
    for (int i = 0; i < 5; ++i) foldTable(w, 4.2f + 2.6f * (float)(i % 3), kF[2], 18.0f + 5.5f * (float)(i / 3), kOak * 1.3f, 400u + (uint32_t)i);
    {   // china and pots along the left, behind the toys
        const Face l = w.wallOf(f[2], 3);
        stock(w.h, l, w.x(f[2], 3, 15.0f), w.x(f[2], 3, 27.0f), .3f, 4, .52f, .36f, Goods::Tins, kOak * 1.2f);
        solidOn(w.s, l, w.x(f[2], 3, 15.0f), w.x(f[2], 3, 27.0f), 0, 2.4f, 0, .4f);
        signOver(w, l, w.x(f[2], 3, 21.0f), 2.75f, .28f, "KITCHEN AND CHINA", kTeal, kGilt);
        for (int i = 0; i < 2; ++i) w.person(l, w.x(f[2], 3, 18.0f + 5.0f * (float)i), 1.0f, Act::Look, "turning a plate over for the price", true);
    }
    tea(w, top);

    // ---- the stairs, and goods in
    w.dogleg({ .4f, 3.5f, kF[0], 9, kBackV + .35f, D - .4f }, kF[0], kF[1], kGranite * 1.6f, kWhitewash, nya::Rail::Iron);
    w.dogleg({ .4f, 3.5f, kF[1], 13, kBackV + .35f, D - .4f }, kF[1], kF[2], kGranite * 1.6f, kWhitewash, nya::Rail::Iron);
    for (float y : { 3.9f, 8.6f, 13.0f }) globe(w, 2.0f, y == 13.0f ? 13.0f : y, 36.8f, .14f, 70, .3f);
    {
        const Face b = w.wallOf(stockRoom, 2);
        parcels(w, b, w.x(stockRoom, 2, 5.0f), w.x(stockRoom, 2, 13.0f), 1.3f, 2.2f, 71);
        parcels(w, b, w.x(stockRoom, 2, 15.0f), w.x(stockRoom, 2, 22.0f), 1.2f, 1.8f, 72);
        trolley(w, w.stand(17.0f, kF[0], 33.4f, kToFront), kSteel, 1);
        desk(w, w.stand(26.6f, kF[0], 34.6f, kToFront), 1.4f, Desk::Clerk, false);
        deskChair(w, w.stand(26.6f, kF[0], 36.0f, kToFront), kLeather);
        w.person(w.stand(26.6f, kF[0], 36.0f, kToFront), 0, 0, Act::Sit, "checking dockets");
        serve(w, w.stand(26.6f, kF[0], 34.6f, kToFront), 0, .8f, NyUse::Work, kParcels, "Parcels for Lindquist & Dahl");
        for (float u : { 8.0f, 17.0f, 26.0f }) tubes(w, u, 4.2f, 34.0f, 1.6f, true, 100);
        w.person(w.stand(10.0f, kF[0], 34.4f, kToBack), 0, 0, Act::Work, "stacking parcels");
    }
    w.label("Lindquist & Dahl", .5f * W, 14);
}

void store(const Plan& plan, NyDetail& out) {
    const size_t from = out.parts.size();
    storeHouse(plan, out);
    byStorey(out, from, { 4.6f, 9.2f });
}

void storeMoves(VenueMoves& m) {
    int stair, engine, wagon, box;
    { NyPart q; escalatorSteps(q, kRun); stair = m.add(std::move(q), 60); }
    {   // an engine and a wagon, two hands long, nose at +z
        NyPart q;
        const Plan p = ownPlan();
        const Face f{ Vec3(), Vec3(1, 0, 0), Vec3(0, 0, 1), 0 };
        crate(q.of(K::Enamel), f, -.045f, .045f, .03f, .05f, -.13f, .13f, kBlack * 1.5f, 0);
        rod(q.of(K::Enamel), Vec3(0, .085f, -.03f), Vec3(0, .085f, .13f), .038f, .038f, kRed, 10);
        crate(q.of(K::Enamel), f, -.045f, .045f, .05f, .15f, -.13f, -.03f, kRed * 1.2f, 0);
        rod(q.of(K::Bronze), Vec3(0, .12f, .09f), Vec3(0, .165f, .09f), .012f, .018f, kBrass, 7);
        for (float z : { -.08f, 0.0f, .08f }) rod(q.of(K::Bronze), Vec3(-.05f, .028f, z), Vec3(.05f, .028f, z), .025f, .025f, kBrass, 8);
        engine = m.add(std::move(q), 14);
        NyPart r;
        crate(r.of(K::Plaster), f, -.045f, .045f, .035f, .13f, -.12f, .12f, kTeal * 2.4f, 0);
        for (float x : { -.0455f, .0455f })
            for (int i = 0; i < 4; ++i)
                facing(r.of(K::Plaster), Vec3(x, 0, 0), Vec3(x * 1.02f, .08f, -.1f + .05f * (float)i), Vec3(x * 1.02f, .08f, -.07f + .05f * (float)i),
                       Vec3(x * 1.02f, .115f, -.07f + .05f * (float)i), Vec3(x * 1.02f, .115f, -.1f + .05f * (float)i), kPaper);
        crate(r.of(K::Enamel), f, -.05f, .05f, .13f, .142f, -.125f, .125f, kBlack * 2, 0);
        for (float z : { -.08f, .08f }) rod(r.of(K::Enamel), Vec3(-.05f, .022f, z), Vec3(.05f, .022f, z), .02f, .02f, kBlack * 2, 7);
        wagon = m.add(std::move(r), 14);
        (void)p;
    }
    {   // a present that turns on its stand over the middle of the scent
        NyPart q;
        const Face f{ Vec3(), Vec3(1, 0, 0), Vec3(0, 0, 1), 0 };
        crate(q.of(K::Plaster), f, -.42f, .42f, 0, .62f, -.42f, .42f, kRose * 1.2f, 0);
        for (int i = 0; i < 4; ++i) {
            const float a = HALF_PI * (float)i;
            const Face s{ Vec3(), Vec3(std::cos(a), 0, std::sin(a)), Vec3(-std::sin(a), 0, std::cos(a)), 0 };
            panel(q.of(K::Plaster), s, -.06f, .06f, 0, .62f, .43f, kGilt * 1.2f);
        }
        for (float e : { -1.0f, 1.0f })
            blob(q.of(K::Plaster), Vec3(.16f * e, .74f, 0), Vec3(.17f, .06f * e, 0), Vec3(0, .09f, 0), Vec3(0, 0, .08f), kGilt * 1.2f, 5, 8);
        box = m.add(std::move(q), 40);
    }
    m.each([=, &m](VenueNow& n) {
        for (int i = 0; i < 2; ++i) {
            if (std::fabs(n.eye.y - kF[i] - 2.3f) > 7.5f) continue;
            escalate(n, stair, kRun, kUpU, kF[i], kFootV[i], kToBack, true);
            escalate(n, stair, kRun, kDownU, kF[i], kFootV[i], kToBack, false);
        }
        n.at(box, 15.55f, kF[0] + 2.96f, 6.2f, .5f * n.t);
        if (n.eye.y > 8) for (int i = 0; i < 5; ++i) {             // round the oval at a walking doll's pace
            const float a = .45f * n.t - .235f * (float)i - .06f * std::sin(2 * (.45f * n.t - .235f * (float)i));
            const float dx = -1.15f * std::sin(a), dz = -.62f * std::cos(a);
            n.at(i ? wagon : engine, kTrainTable.x + 1.15f * std::cos(a), kF[2] + .725f, kTrainTable.z - .62f * std::sin(a), std::atan2(dx, dz));
        }
        fanAt(m, n, 11.6f, kF[2] + 3.6f, 32.2f, 2.4f);
        fanAt(m, n, 21.0f, kF[2] + 3.6f, 36.0f, 2.4f);
    });
}

} } // namespace pm::nyven
