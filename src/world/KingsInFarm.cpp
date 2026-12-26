// KingsInFarm.cpp - on the roof of the studios: soil in long beds, two houses of hoops,
// hens, a stand that sells what came up, and the best evening on Ropewalk Avenue.
// Its plan has the roof for its ground, so all of KingsInOut.cpp works up here too.
#include "KingsInYards.h"
#include <cmath>

namespace pm { namespace kingsin {
namespace {
void hoops(House& w, float u0, float u1, float v0, float v1, Crop crop) {    // bent pipe and cloudy sheet, open at the ends
    const float c = .5f * (u0 + u1), r = .5f * (u1 - u0);
    const int n = 6, k = 10;
    Mesh& m = w.h.form(c, .5f * (v0 + v1)).of(K::Metal);
    Mesh& s = w.h.form(c, .5f * (v0 + v1)).of(K::Plaster);
    auto at = [&](int j, float v, float e) {
        const float a = PI * (float)j / (float)k;
        return w.h.at(c - (r + e) * std::cos(a), .55f + (1.75f + e) * std::sin(a), v);
    };
    for (int i = 0; i <= n; ++i) {
        const float v = lerpf(v0, v1, (float)i / (float)n);
        for (int j = 0; j < k; ++j) rod(m, at(j, v, 0), at(j + 1, v, 0), .022f, .022f, kSteel, 5);
        for (float u : { u0, u1 }) rod(m, w.h.at(u, 0, v), w.h.at(u, .55f, v), .022f, .022f, kSteel, 5);
    }
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < k; ++j) {
            if ((j == 4 || j == 5) && i % 3 == 1) continue;
            const float a = lerpf(v0, v1, (float)i / (float)n), b = lerpf(v0, v1, (float)(i + 1) / (float)n), t = PI * ((float)j + .5f) / (float)k;
            const Vec3 o = w.s.plan.r * (-std::cos(t)) + kUp * std::sin(t);
            facing(s, o, at(j, a, .03f), at(j + 1, a, .03f), at(j + 1, b, .03f), at(j, b, .03f), kFoam * (j & 1 ? .97f : .90f));
            facing(s, o * -1.0f, at(j, a, .024f), at(j + 1, a, .024f), at(j + 1, b, .024f), at(j, b, .024f), kFoam * .86f);
        }
    for (float u : { u0, u1 }) {
        w.s.box(w.h.form(u, v0).of(K::Planks), u - .05f, u + .05f, 0, .5f, v0, v1, kOldWood * 1.5f);
        w.s.solid(u - .06f, u + .06f, 0, 1.6f, v0, v1, Surface::Wood);
    }
    bedOf(w, u0 + .14f, c - .60f, v0 + .3f, v1 - .3f, .3f, crop);
    bedOf(w, c + .60f, u1 - .14f, v0 + .3f, v1 - .3f, .3f, crop == Crop::Lettuce ? Crop::Herbs : Crop::Lettuce);
}
}

void rooftopFarm(const nya::Plan& plan, NyDetail& out) {
    House w(out, plan, Place::Studios, 30.0f, 45.0f);
    const float W = plan.w, a = 3.6f, b = W - .3f, z0 = .3f, z1 = 26.7f;
    // A wall all round, with a gap where the iron stairs arrive.
    const Vec3 brick(.33f, .15f, .10f);
    auto wall = [&](float u0, float u1, float v0, float v1) {
        w.s.box(w.h.shell(.5f * (u0 + u1), .5f * (v0 + v1)).of(K::Brick), u0, u1, 0, 1.0f, v0, v1, brick);
        w.s.box(w.h.shell(.5f * (u0 + u1), .5f * (v0 + v1)).of(K::Granite), u0 - .04f, u1 + .04f, 1.0f, 1.08f, v0 - .04f, v1 + .04f, kGranite * 1.3f);
        w.s.solid(u0, u1, 0, 1.08f, v0, v1, Surface::Stone);
    };
    wall(a, b, z0, z0 + .35f);
    wall(a, b, z1 - .36f, z1);
    wall(b - .35f, b, z0 + .35f, z1 - .35f);
    wall(a, a + .35f, z0 + .35f, 15.45f);
    wall(a, a + .35f, 16.6f, z1 - .35f);
    w.ground(K::Pavement, a + .35f, b - .35f, z0 + .35f, z1 - .35f, kPave * .9f, .012f);
    for (int i = 0; i < 15; ++i)
        w.ground(K::Planks, a + .5f + 2.1f * (float)i, a + 2.54f + 2.1f * (float)i, 15.5f, 16.7f, kOldWood * w.g.in(1.4f, 1.8f), .030f);
    // Beds in the sun half; the crops the roof likes: things that do not mind wind.
    static const Crop c[8] = { Crop::Tomatoes, Crop::Cabbage, Crop::Beans, Crop::Sunflowers, Crop::Carrots, Crop::Corn, Crop::Pumpkins, Crop::Herbs };
    for (int i = 0; i < 4; ++i)
        for (int s = 0; s < 2; ++s)
            bedOf(w, 11.0f + 2.7f * (float)i, 12.6f + 2.7f * (float)i, s ? 8.6f : 1.7f, s ? 14.6f : 7.4f, .36f, c[i * 2 + s], kOldWood * 1.4f);
    hoops(w, 23.0f, 26.6f, 2.0f, 13.6f, Crop::Lettuce);
    hoops(w, 28.4f, 32.0f, 2.0f, 13.6f, Crop::Tomatoes);
    {
        struct G {
            float u, v, t;
            Act a;
            const char* s;
        };
        static const G g[7] = { { 13.2f, 5.0f, kToLeft, Act::Work, "ties tomatoes with old button thread" },
            { 15.9f, 10.6f, kToRight, Act::Work, "picks into an apron, eats every third" },
            { 18.6f, 8.0f, kToBack, Act::Stand, "explains soil to somebody in good shoes" },
            { 18.6f, 9.4f, kToFront, Act::Stand, "is the somebody in good shoes" },
            { 24.8f, 6.0f, kToLeft, Act::Work, "cuts lettuce for the diner on Larkin" },
            { 30.2f, 9.4f, kToRight, Act::Work, "shakes the flowers, playing bee" },
            { 9.6f, 2.2f, kToFront, Act::Look, "watches the light go off the towers" } };
        for (const G& p : g) w.person(w.free(p.u, p.v, p.t, .012f), 0, 0, p.a, p.s, true);
    }
    serve(w, w.free(21.8f, 8.0f, kToLeft, .012f), 0, 0, NyUse::Work, kFinds, "Pick slugs off a roof");
    look(w, w.free(6.4f, 1.9f, kToBack, .012f), 0, 0, "The river, the bridge, the whole bill");
    // The stand by the stairs, tables, a string of bulbs, the hens behind wire.
    {
        const Face k = w.free(7.4f, 10.4f, kToBack, .012f);
        counterTop(w, k, -1.6f, 1.6f, .92f, .7f, K::Softwood, kLeaf * .55f, kPine);
        NyPart& p = w.thing(k);
        for (int i = 0; i < 4; ++i) {
            const float x = -1.4f + .42f * (float)i;
            crate(p.of(K::Softwood), k, x, x + .38f, .94f, 1.06f, -.5f, -.08f, kPine * .8f, 0);
            for (int j = 0; j < 9; ++j)
                ball(p.of(K::Plaster), k.at(x + .08f + .11f * (float)(j % 3), 1.09f, -.42f + .13f * (float)(j / 3)), Vec3(.05f, .045f, .05f),
                    i == 0   ? kRed
                    : i == 1 ? kLeaf * .8f
                    : i == 2 ? kYellow
                             : Vec3(.30f, .07f, .26f),
                    4, 7);
        }
        for (float x : { -1.55f, 1.55f }) beam(p.of(K::Softwood), k.at(x, 0, -.6f), k.at(x, 2.4f, -.6f), .03f, kPine);
        awning(w, shifted(k, 0, -.62f), -1.7f, 1.7f, 2.55f, 1.3f, kLeaf * .7f, kFoam, 9);
        menu(w, shifted(k, 0, -.60f), 0, 1.6f, 1.7f, .75f, "TODAY", kBottle, kFoam);
        w.person(k, .5f, -1.15f, Act::Work, "sells an egg like a jewel", true);
        serve(w, k, .4f, .55f, NyUse::Shop, 14, "Roof flowers and one warm egg");
    }
    for (int i = 0; i < 2; ++i) {
        const float u = 12.8f + 5.0f * (float)i;
        picnic(w, u, 20.4f, kToFront, i ? kPine : kFoam);
        for (int k = 0; k < 4; ++k)
            if ((k + i) % 3) {
                static const char* const t[4] = { "toasts the landlord, ironically", "has mud to the elbow and wine",
                    "sketches the water tower again", "says they should do this every night" };
                w.person(w.free(u + (k & 2 ? .5f : -.5f), 20.4f + (k & 1 ? .68f : -.68f), k & 1 ? kToFront : kToBack), 0, 0, Act::Sit, t[k], true);
            }
    }
    sit(w, w.free(12.3f, 19.72f, kToBack), 0, 0, "The long table on the roof");
    stringLights(w, { 5.0f, 3.1f, 17.4f }, { 21.4f, 3.1f, 23.6f }, .6f, 18);
    stringLights(w, { 5.0f, 3.1f, 23.6f }, { 21.4f, 3.1f, 17.4f }, .6f, 18);
    for (float u : { 5.0f, 21.4f })
        for (float v : { 17.4f, 23.6f }) { washPole(w, u, v, 3.2f); }
    w.s.out.lamps.push_back({ w.h.at(13.4f, 2.7f, 20.4f), kWarm, 110, 13, 76, 30 });
    grill(w, w.free(9.2f, 22.6f, kToFront), true);
    w.person(w.free(9.2f, 21.6f, kToBack, .012f), 0, 0, Act::Work, "burns the peppers on purpose", true);
    lounger(w, w.free(20.0f, 25.0f, kToFront), kYellow);
    waterTank(w, 32.4f, 0, 22.8f, 1.6f, 3.4f);
    {
        const float u0 = 23.4f, u1 = 29.6f, v0 = 18.6f, v1 = 25.8f;
        fence(w, u0, v0, u1, v0, 1.5f, Fence::Link, kSteel, .4f, 1.8f);
        fence(w, u0, v0, u0, v1, 1.5f, Fence::Link, kSteel);
        fence(w, u1, v0, u1, v1, 1.5f, Fence::Link, kSteel);
        w.ground(K::Grass, u0, u1, v0, v1, Vec3(.88f, .60f, .42f), .034f);
        shed(w, w.free(27.4f, 23.8f, kToFront), 2.4f, 1.7f, kSkyBlue * .8f, kSlate * 2.0f);
        w.moves(Mv::Hen, w.free(26.0f, 21.2f, kToFront, .034f), 1.25f, 6, 1.7f);
        w.person(w.free(24.6f, 20.4f, kToRight, .034f), 0, 0, Act::Work, "argues with a hen about property", true);
    }
    {
        const Face k = w.free(6.2f, 25.6f, kToFront);
        pigeonLoft(w, shifted(k, .4f, 0), 2.6f);
        w.moves(Mv::Flock, w.free(9.0f, 20.0f, kToFront, 14.0f), 13.0f, 14, .24f);
    }
    compost(w, w.free(33.4f, 14.8f, kToLeft));
    barrow(w, w.free(21.2f, 13.8f, kToFront), kRed);
    shrub(w, 34.4f, 3.0f, .5f, 1.1f, kHedge);
    shrub(w, 34.4f, 5.0f, .5f, 1.3f, kHedge);
    barrel(w, w.free(34.6f, 17.6f, kToFront), .36f, 1.0f, kSkyBlue);
    {
        const Face m = w.free(20.4f, .72f, kToBack);
        bench(w, m, -1.2f, 1.2f, kPine, true);
        w.person(m, .3f, .22f, Act::Sit, "came for the kale, stayed for the kale", true);
    }
    // Letters along the front, for whoever looks up.
    {
        const Face f = w.free(19.6f, .28f, kToFront);
        NyPart& p = w.h.shell(19.6f, 0);
        for (int i = 0; i < 6; ++i)
            beam(p.of(K::Ironwork), f.at(-5.0f + 2.0f * (float)i, 0, -.1f), f.at(-5.0f + 2.0f * (float)i, 2.5f, -.1f), .05f, kIron);
        beam(p.of(K::Ironwork), f.at(-5.4f, 1.32f, -.1f), f.at(5.4f, 1.32f, -.1f), .04f, kIron);
        beam(p.of(K::Ironwork), f.at(-5.4f, 2.42f, -.1f), f.at(5.4f, 2.42f, -.1f), .04f, kIron);
        named(p.of(K::Plaster), f, 0, 1.4f, .95f, 10.4f, "ROPEWALK ROOF FARM", .0f, kLeaf * 1.0f);
    }
}
}}    // namespace pm::kingsin
