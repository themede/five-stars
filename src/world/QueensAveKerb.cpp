// QueensAveKerb.cpp - between the walkers and the iron columns: whoever sells from a
// box, a cart or a blanket, and where one waits for the bus.
#include "QueensAve.h"
#include "NyShapes.h"
#include "QueensEl.h"

namespace pm { namespace queenspart { namespace ave { namespace {
// Every maker stands on a pen whose z looks at the shops; x along the kerb. The strip is 1.2 m deep, z -.6 to .6.

// Green iron, a roof that sticks out, papers in front, a man in the hole with sweets all round him.
void newsstand(Pen& p, Dice& g) {
    const Vec3 paint = g.chance(.5f) ? Vec3(.05f, .15f, .10f) : Vec3(.12f, .13f, .15f);
    SimpleMeshData& m = p.of(S::Plaster);
    p.slab(S::Metal, -1.5f, 1.5f, 0, 2.35f, -.60f, -.52f, paint, Whole);
    for (float x : { -1.5f, 1.42f }) p.slab(S::Metal, x, x + .08f, 0, 2.35f, -.52f, .42f, paint, Whole);
    p.slab(S::Metal, -1.7f, 1.7f, 2.35f, 2.47f, -.66f, .60f, paint * 1.3f, Whole);
    p.slab(S::Metal, -1.42f, 1.42f, 0, .92f, .02f, .10f, paint * .8f, OnWall);
    p.slab(S::Wood, -1.42f, 1.42f, .92f, .97f, -.12f, .30f, ink::oak, Whole);
    p.face(p.glow(), -1.42f, 1.42f, .97f, 2.35f, -.515f, ink::warm * .22f);
    for (int r = 0; r < 2; ++r) nyshop::goods(p, g, r ? Stock::Crates : Stock::Packs, -1.38f, 1.38f, 1.62f + .34f * (float)r, -.30f, .16f, .30f);
    for (float x : { -1.38f, .52f }) nyshop::goods(p, g, Stock::Packs, x, x + .84f, .97f, .20f, .22f, .16f);
    p.slab(p.glow(), -1.2f, 1.2f, 2.28f, 2.33f, .20f, .26f, ink::cool, Whole);
    { Pen q = p.in(0, 0, -.60f, 2); for (int i = 0; i < 4; ++i) { const float x = -1.08f + .72f * (float)i;
        q.face(m, x - .32f, x + .32f, .95f, 1.85f, .012f, g.of(kLoud)); q.disc(m, Vec3(x, 1.48f, .020f), Vec3(0, 0, 1), .19f, g.of(kLoud), 9);
        line(q, m, i & 1 ? "TONIGHT" : "CALL 2C", x, 1.10f, .020f, .13f, .56f, ink::white); } }
    for (int s : { 1, 3 }) { Pen q = p.in(s == 1 ? 1.5f : -1.5f, 0, -.05f, s); q.face(m, -.38f, .38f, .62f, 1.82f, .012f, g.of(kLoud));
        q.disc(m, Vec3(0, 1.36f, .020f), Vec3(0, 0, 1), .27f, g.of(kLoud), 10); line(q, m, "LOTTO", 0, .82f, .020f, .17f, .66f, ink::white); }
    // Papers on the shelf below, magazines clipped along the edge.
    for (int i = 0; i < 6; ++i) { const float x = -1.15f + .46f * (float)i, h = g.in(.06f, .20f); p.slab(m, x - .18f, x + .18f, .34f, .34f + h, .12f,
        .52f, ink::paper * .9f, OnWall); p.face(m, x - .14f, x + .02f, .345f, .33f + h, .525f, ink::black * 2);
        p.floor(S::Plaster, x - .14f, x + .02f, .20f, .44f, .344f + h, ink::steel); }
    p.slab(S::Wood, -1.42f, 1.42f, .28f, .34f, .10f, .55f, ink::oak * .7f, Whole);
    for (int i = 0; i < 9; ++i) { const float x = -1.28f + .32f * (float)i; p.face(m, x - .12f, x + .12f, 1.96f, 2.27f, .425f, g.of(kLoud));
        p.face(m, x - .09f, x + .09f, 2.18f, 2.24f, .430f, ink::white); }
    line(p, p.of(S::Moulded), g.chance(.5f) ? "NEWS - CANDY - PHONE CARDS" : "PERIODICOS - DESHI PATRIKA", 0, 2.415f, .607f, .10f, 3.1f, ink::cream);
    p.solid(-1.5f, 1.5f, 0, 2.4f, -.60f, .52f, Surface::ThinMetal);
}
// Two wheels, two legs, an umbrella: mangoes on sticks, or peanuts, or halal over rice.
void cart(Pen& p, Dice& g, int what) {
    const Vec3 body = what == 2 ? ink::chrome : kLoud[g.n(7)];
    p.slab(S::Metal, -.95f, .95f, .38f, .92f, -.42f, .40f, body, Whole);
    for (float x : { -.95f, .95f }) p.slab(S::Chrome, x - .02f, x + .02f, .92f, .97f, -.44f, .42f, ink::chrome, Whole);
    for (float z : { -.44f, .42f }) { p.pipe(p.of(S::Moulded), Vec3(-.45f, .28f, z - .03f), Vec3(-.45f, .28f, z + .03f), .28f, .28f, ink::black, 10);
        for (float s : { -1.0f, 1.0f }) p.disc(p.of(S::Brushed), Vec3(-.45f, .28f, z + s * .032f), Vec3(0, 0, s), .28f, ink::steel * .7f, 10); }
    p.pipe(S::Ironwork, Vec3(.75f, 0, .3f), Vec3(.75f, .4f, .3f), .03f, ink::iron, 4);
    p.pipe(S::Chrome, Vec3(1.22f, .86f, -.34f), Vec3(1.22f, .86f, .32f), .018f, ink::chrome, 4);
    for (float z : { -.34f, .32f }) p.pipe(S::Chrome, Vec3(.95f, .80f, z), Vec3(1.22f, .86f, z), .014f, ink::chrome, 4);
    if (what == 0) {
        for (int i = 0; i < 3; ++i) heap(p, g, -.62f + .62f * (float)i, .92f, .10f, .28f, .26f, kFruit[(i * 3 + g.n(3)) % 8], .12f);
        for (int i = 0; i < 7; ++i) { const float x = -.8f + .26f * (float)i; p.turnedOn(S::Plaster, x, 1.02f, -.30f, { { .05f, 0 }, { .065f, .16f },
            { 0, .15f } }, ink::white, 6); p.ball(S::Moulded, x, 1.20f, -.30f, .055f, .08f, .05f, kFruit[(i * 2) % 8], 3, 5); }
    } else if (what == 1) {
        for (float x : { -.5f, .1f }) pot(p, x, .92f, 0, .20f, .34f, ink::chrome);
        for (int i = 0; i < 6; ++i) p.pipe(S::Plaster, Vec3(.42f + .08f * (float)i, .92f, .2f), Vec3(.42f + .08f * (float)i, 1.10f, .2f), .03f,
            ink::cream, 5);
    } else {
        p.slab(S::Enamel, -.90f, .90f, .92f, .97f, -.20f, .36f, ink::black, OnWall);
        for (int i = 0; i < 9; ++i) p.ball(S::Plaster, -.75f + .18f * (float)i, .99f, g.in(-.1f, .25f), .09f, .035f, .07f, i % 3 ? Vec3(.46f, .26f,
            .10f) : Vec3(.68f, .52f, .12f), 2, 5);
        for (float x : { -.93f, .89f }) for (float z : { -.40f, .34f }) p.pipe(S::Chrome, Vec3(x, .92f, z), Vec3(x, 1.95f, z), .015f, ink::chrome, 4);
        p.slab(S::Metal, -1.05f, 1.05f, 1.95f, 2.28f, -.52f, .52f, kLoud[1], Whole);
        for (int s : { 0, 2 }) { Pen q = p.in(0, 2.11f, 0, s); line(q, q.of(S::Moulded), "HALAL OVER RICE 6", 0, 0, .528f, .20f, 1.9f, kLoud[0]); }
        nymesh::ball(p.glow(), p.f.at(0, 1.90f, .2f), Vec3(.06f, .06f, .06f), ink::warm, 2, 5);
    }
    if (what < 2) parasol(p, -.80f, .46f, 1.05f, 2.45f, kLoud[g.n(4)], ink::cream);
    p.face(p.of(S::Moulded), -.7f, .7f, .50f, .80f, .406f, ink::cream);
    if (what < 2) line(p, p.of(S::Moulded), what ? "TAMALES CALIENTES" : "MANGO CON CHILE", 0, .65f, .411f, .15f, 1.3f, kLoud[3]);
    p.solid(-.97f, 1.0f, 0, 1.0f, -.45f, .45f, Surface::Metal);
}
// Two telephones back to back in a frame, more stickers than telephone; cards for calling home.
void phoneKiosk(Pen& p, Dice& g) {
    p.slab(S::Brushed, -.05f, .05f, 0, 2.35f, -.40f, .40f, ink::steel * .8f, Whole);
    p.slab(S::Metal, -.62f, .62f, 2.20f, 2.42f, -.46f, .46f, ink::blue * 1.3f, Whole);
    for (int s : { 0, 2 }) { Pen q = p.in(0, 0, 0, s); line(q, q.of(S::Moulded), "LLAME - CALL HOME", 0, 2.31f, .467f, .11f, 1.1f, ink::yellow); }
    for (int s : { 1, 3 }) {
        Pen q = p.in(0, 0, 0, s);
        q.slab(S::Enamel, -.20f, .20f, .98f, 1.62f, .05f, .22f, ink::black * 1.6f, OnWall | nyshop::Under);
        q.slab(S::Plaster, -.17f, -.10f, 1.18f, 1.52f, .22f, .30f, ink::black, OnWall | nyshop::Under);
        for (int k = 0; k < 9; ++k) q.face(q.of(S::Metal), -.02f + .055f * (float)(k % 3), .02f + .055f * (float)(k % 3),
            1.20f + .06f * (float)(k / 3), 1.24f + .06f * (float)(k / 3), .225f, ink::chrome);
        for (int k = 0; k < 5; ++k) { const float x = g.in(-.30f, .22f), y = g.in(.55f, .90f); q.face(q.of(S::Plaster), x, x + .11f, y, y + .07f,
            .056f + .002f * (float)k, g.of(kLoud)); }
        for (float e : { -.39f, .36f }) q.slab(S::Metal, e, e + .03f, .85f, 2.2f, .05f, .50f, Vec3(.30f, .38f, .40f), Whole);
        q.slab(q.glow(), -.2f, .2f, 2.12f, 2.16f, .16f, .22f, ink::cool, Whole);
    }
    p.solid(-.30f, .30f, 0, 2.4f, -.42f, .42f, Surface::Metal);
}
// Glass on three sides, a bench, a map, a poster lit from behind. It turns its back to the wind and its face to the kerb.
void shelter(Pen p, Dice& g) {
    p = p.in(0, 0, 0, 2);
    for (float x : { -1.9f, 0.0f, 1.9f }) p.slab(S::Ironwork, x - .035f, x + .035f, 0, 2.42f, -.56f, -.49f, ink::iron, Standing);
    for (float x : { -1.9f, 1.9f }) p.slab(S::Ironwork, x - .035f, x + .035f, 0, 2.42f, .38f, .45f, ink::iron, Standing);
    p.slab(S::Ironwork, -2.08f, 2.08f, 2.42f, 2.52f, -.62f, .62f, ink::iron * 1.5f, Whole);
    for (float y : { .30f, 1.2f, 2.10f }) p.slab(S::Ironwork, -1.87f, 1.87f, y, y + .035f, -.54f, -.51f, ink::iron, Whole);
    p.slab(S::Wood, -1.6f, .3f, .43f, .47f, -.44f, -.08f, ink::oak, Whole);
    for (float x : { -1.45f, .15f }) p.slab(S::Ironwork, x - .02f, x + .02f, 0, .43f, -.40f, -.12f, ink::iron, Standing);
    p.slab(S::Ironwork, 1.86f, 1.94f, .45f, 2.2f, -.46f, .36f, ink::iron, Whole);
    for (int s : { 1, 3 }) { Pen q = p.in(1.9f, 0, -.05f, s); q.face(q.glow(), -.36f, .36f, .52f, 2.12f, .045f, kNeon[g.n(5)] * .35f + Vec3(.12f,
        .12f, .12f)); q.disc(q.of(S::Moulded), Vec3(0, 1.45f, .055f), Vec3(0, 0, 1), .27f, g.of(kLoud), 12);
        line(q, q.of(S::Moulded), g.chance(.5f) ? "KULFI" : "FLY HOME", 0, .78f, .055f, .16f, .6f, ink::white); }
    p.face(p.of(S::Moulded), -1.75f, -1.15f, 1.3f, 2.0f, -.505f, ink::cream);
    for (int i = 0; i < 3; ++i) p.sheet(p.of(S::Plaster), Vec3(0, 0, 1), Vec3(-1.7f, 1.42f + .2f * (float)i, -.50f),
        Vec3(-1.2f, 1.36f + .24f * (float)i, -.50f), Vec3(-1.2f, 1.39f + .24f * (float)i, -.50f), Vec3(-1.7f, 1.45f + .2f * (float)i, -.50f),
        kLoud[(i * 3) % 12]);
    line(p, p.of(S::Moulded), "M41  MERIDIAN AV", 0, 2.47f, .626f, .075f, 2.0f, ink::white);
    p.slab(p.glow(), -1.2f, 1.2f, 2.38f, 2.415f, -.1f, .02f, ink::cool, Whole);
    p.solid(-1.95f, 1.95f, 0, 2.45f, -.57f, -.48f, Surface::Glass);
    p.solid(1.84f, 1.96f, 0, 2.45f, -.48f, .45f, Surface::Glass);
    p.solid(-1.6f, .3f, 0, .47f, -.44f, -.08f, Surface::Wood);
}
void newsBoxes(Pen& p, Dice& g) {
    const int n = 3 + g.n(3);
    for (int i = 0; i < n; ++i) {
        const float x = .52f * ((float)i - .5f * (float)(n - 1));
        const Vec3 c = kLoud[(i * 5 + n) % 12];
        // A steel box with folded edges on a post with a foot; a door that drops, a handle, the coin works on top.
        const Vec3 X = p.f.at(1, 0, 0) - p.f.at(0, 0, 0), Z = p.f.at(0, 0, 1) - p.f.at(0, 0, 0);
        auto shaped = [&](S skin, float cx, float cy, float cz, float hx, float hy, float hz, float cut, const Vec3& col) {
            nymesh::dressed(p.of(skin), p.f.at(cx, cy, cz), X * hx, kUp * hy, Z * hz, cut, col, true); };
        shaped(S::Metal, x, .73f, 0, .21f, .39f, .20f, .022f, c);
        shaped(S::Metal, x + .13f, 1.165f, -.05f, .055f, .05f, .07f, .012f, c * .8f);
        p.pipe(S::Ironwork, Vec3(x, .03f, 0), Vec3(x, .36f, 0), .038f, ink::iron, 7);
        shaped(S::Ironwork, x, .018f, 0, .15f, .018f, .15f, .010f, ink::iron);
        p.slab(S::Chrome, x - .07f, x + .07f, .60f, .625f, .20f, .222f, ink::chrome, Whole);
        for (float e : { -.172f, .172f }) p.slab(S::Metal, x + e - .012f, x + e + .012f, .64f, 1.04f, .20f, .212f, c * .7f, Whole);
        p.face(p.of(S::Paper), x - .16f, x + .16f, .66f, 1.02f, .204f, ink::paper);
        p.face(p.of(S::Moulded), x - .13f, x + .13f, .92f, .98f, .208f, ink::black);
        p.face(p.of(S::Plaster), x - .13f, x + .02f, .72f, .88f, .208f, ink::steel);
    }
    p.solid(-.26f * (float)n, .26f * (float)n, 0, 1.12f, -.2f, .2f, Surface::ThinMetal);
}
void bicycles(Pen& p, Dice& g) {
    for (int i = 0; i < 3; ++i) {                      // hoops, and what is chained to them
        const float x = -1.1f + 1.1f * (float)i;
        for (float z : { -.35f, .35f }) p.pipe(S::Brushed, Vec3(x, 0, z), Vec3(x, .85f, z), .025f, ink::steel, 5);
        p.pipe(S::Brushed, Vec3(x, .85f, -.35f), Vec3(x, .85f, .35f), .025f, ink::steel, 5);
    }
    nyshop::bicycle(p.turned(-.72f, 0, 0, HALF_PI + .1f), g.of(kLoud));
    if (g.chance(.6f)) nyshop::bicycle(p.turned(.55f, 0, 0, -HALF_PI + .14f), g.of(kLoud));
    p.solid(-1.15f, 1.15f, 0, .88f, -.36f, .36f, Surface::Metal);
}
// Everything on one blanket: hats, belts, watches, umbrellas the moment it rains.
void blanket(Pen& p, Dice& g) {
    p.floor(S::Plaster, -1.3f, 1.3f, -.55f, .55f, .015f, kLoud[g.n(6)] * .8f);
    for (int i = 0; i < 6; ++i) for (int k = 0; k < 3; ++k) {
        const float x = -1.08f + .43f * (float)i, z = -.36f + .36f * (float)k;
        if ((i + k) % 3 == 0) p.turnedOn(S::Moulded, x, .02f, z, { { .16f, 0 }, { .10f, .02f }, { .09f, .12f }, { 0, .13f } }, g.of(kLoud), 7);
        else if ((i + k) % 3 == 1) p.slab(S::Plaster, x - .13f, x + .13f, .02f, .07f + .05f * g.f(), z - .10f, z + .10f, g.of(kLoud), OnWall);
        else for (int j = 0; j < 3; ++j) p.pipe(S::Plaster, Vec3(x - .12f + .1f * (float)j, .045f, z - .13f), Vec3(x - .10f + .1f * (float)j, .045f,
            z + .13f), .025f, g.of(kLoud), 4);
    }
    lowStool(p, 1.55f, -.2f, kLoud[1]);
}
void flowers(Pen& p, Dice& g) {
    static const Vec3 bloom[6] = { ink::red, ink::pink, ink::yellow, { .56f, .54f, .50f }, { .40f, .16f, .46f }, ink::orange };
    for (int r = 0; r < 2; ++r) {
        const float y = .30f * (float)(1 - r), z = r ? .30f : -.18f;
        if (!r) p.slab(S::Softwood, -1.25f, 1.25f, 0, y, z - .20f, z + .20f, ink::pine * .6f, Standing);
        for (int i = 0; i < 6; ++i) { const float x = -1.04f + .416f * (float)i; nyshop::bucket(p, x, y, z, .15f, .30f,
            i & 1 ? ink::steel : Vec3(.05f, .20f, .12f)); nyshop::bunch(p, g, x, y + .10f, z, .78f, bloom[(i * 2 + r * 3 + g.n(2)) % 6]); }
    }
    p.solid(-1.25f, 1.25f, 0, .7f, -.40f, .46f, Surface::Wood);
}
} // namespace

void kerbside(const Here& h, NyDetail& out) {
    Sheets fine(20.0f, 42.0f);
    struct Kind { float half; int weight; };
    static const Kind kinds[10] = { { 1.75f, 5 }, { 1.35f, 4 }, { 1.35f, 3 }, { 1.2f, 4 }, { .7f, 5 }, { 2.1f, 0 }, { 1.4f, 4 }, { 1.4f, 4 },
        { 1.7f, 4 }, { 1.4f, 3 } };
    for (const NyBlock& b : h.town.blocks)
        for (float side : { -1.0f, 1.0f }) {
            // The kerbs of the avenue; along the market and the park it is only where one waits for the bus.
            const float kerb = side < 0 ? b.pz1 : b.pz0;
            if (std::fabs(kerb - (kElZ + side * kerbZ(kMeridian))) > .5f || b.px1 - b.px0 < 40.0f || (side < 0 && b.px0 > 2990.0f)) continue;
            const Vec3 look(0, 0, side);
            const bool shops_ = b.zone == NyZone::Shops;
            const float len = b.px1 - b.px0;
            uint32_t rng = seedAt(b.px0, kerb, 5);
            int waits = 0;
            for (float d = 17.0f; d < len - 13.0f; ) {
                int pickOne = dice(rng, 36), k = 0;
                for (; k < 9 && pickOne >= kinds[k].weight; ++k) pickOne -= kinds[k].weight;
                if (d > .42f * len && !waits) { k = 5; }       // one stop to a block, near its middle
                else if (!shops_) k = dice(rng, 2) ? 6 : 9;
                const float half = kinds[k].half;
                const Vec3 at(b.px0 + d, 0, kerb + side * .85f);
                const bool lamp = std::fabs(std::remainder(d - 11.0f, 30.0f)) < half + .35f;
                if (lamp || queensel::covers(h.town, at.x, at.z, half + .3f)) { d += .8f; continue; }
                Pen p = penAt(fine.at(at), out, at, look);
                Dice g(seedAt(at.x, at.z, 9));
                g.grain = 2.4f;
                switch (k) {
                case 0: newsstand(p, g); break;
                case 1: cart(p, g, 0); break;
                case 2: cart(p, g, 1); break;
                case 3: cart(p, g, 2); break;
                case 4: phoneKiosk(p, g); break;
                case 5: shelter(p, g); waits = 1; spot(p, out, NyUse::Seat, .65f, -.15f, 0, -1, "Bus shelter, Meridian Avenue");
                out.lamps.push_back({ at + kUp * 2.3f, ink::cool, 70, 7, 76, 20 }); break;
                case 6: newsBoxes(p, g); break;
                case 7: bicycles(p, g); break;
                case 8: blanket(p, g); break;
                default: if (g.chance(.5f) || !shops_) bench(out, fine.at(at), at, side > 0 ? 0 : PI, ink::oak, ink::iron); else flowers(p, g); break;
                }
                d += 2 * half + pick(rng, 5.0f, 11.0f);
            }
        }
    fine.into(out);
}
} } } // namespace pm::queenspart::ave
