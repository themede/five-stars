// QueensAveWindow.cpp - what twenty trades put behind the glass, and what they carry
// out in the morning and in again at night.
#include "QueensAve.h"

namespace pm { namespace queenspart { namespace ave { namespace {
const Vec3 kSkinTone[4] = { { .42f, .25f, .15f }, { .60f, .42f, .30f }, { .22f, .12f, .07f }, { .52f, .34f, .20f } };

// So many things side by side between x0 and x1, about `each` metres apart.
template <class Make> void along(float x0, float x1, float each, Make&& make) {
    const int n = std::max(1, (int)((x1 - x0) / each));
    for (int i = 0; i < n; ++i) make(lerpf(x0, x1, ((float)i + .5f) / (float)n), i);
}
void board(Pen& p, float x0, float x1, float y, float z0, float z1, const Vec3& col) { p.slab(S::Wood, x0, x1, y - .025f, y, z0, z1, col,
    OnWall | nyshop::Under); }

// A form without a head, wound in six yards of silk; the end of it over one shoulder.
void draped(Pen& p, float x, float y, const Vec3& silk, const Vec3& edge) {
    front(p, p.of(S::Plaster), x, y, .16f, { { .19f, 0 }, { .17f, .45f }, { .15f, .86f }, { .11f, 1.02f }, { .15f, 1.26f }, { .05f, 1.42f },
        { .05f, 1.52f }, { 0, 1.53f } }, silk, 4);
    p.sheet(p.of(S::Plaster), Vec3(0, .1f, 1), Vec3(x - .15f, y + 1.36f, .24f), Vec3(x - .04f, y + 1.40f, .24f), Vec3(x + .16f, y + .78f, .345f),
        Vec3(x + .02f, y + .66f, .345f), edge);
    p.sheet(p.of(S::Plaster), Vec3(0, 0, 1), Vec3(x - .155f, y + .02f, .362f), Vec3(x + .155f, y + .02f, .362f), Vec3(x + .145f, y + .12f, .352f),
        Vec3(x - .145f, y + .12f, .352f), edge);
}
void bust(Pen& p, float x, float y, float z, float h) {
    front(p, p.of(S::Plaster), x, y, z, { { .30f * h, 0 }, { .34f * h, .30f * h }, { .13f * h, .62f * h }, { .11f * h, .92f * h }, { 0, h } },
        ink::black * 1.8f, 3);
    for (int i = 0; i < 2; ++i) {                     // chains, each longer than the last
        const float r = (.18f + .12f * (float)i) * h, d = (.56f - .24f * (float)i) * h;
        for (float s : { -1.0f, 1.0f }) p.sheet(p.of(S::Metal), Vec3(0, .3f, 1), Vec3(x + s * r, y + .64f * h, z + .16f * h),
            Vec3(x + s * (r - .035f), y + .64f * h, z + .16f * h), Vec3(x, y + d, z + .37f * h), Vec3(x, y + d - .04f * h, z + .37f * h), kGoldPaint);
    }
}
void portrait(Pen& p, Dice& g, float x, float y, float w, float h, float z) {
    SimpleMeshData& m = p.of(S::Plaster);
    p.face(m, x - .5f * w, x + .5f * w, y, y + h, z, g.of(kLoud) * .8f + Vec3(.08f, .06f, .08f));
    const float r = .30f * std::min(w, h), cy = y + .52f * h;
    p.disc(m, Vec3(x, cy + .25f * r, z + .008f), Vec3(0, 0, 1), 1.28f * r, ink::black * g.in(.8f, 2.6f), 8);
    p.disc(m, Vec3(x, cy, z + .016f), Vec3(0, 0, 1), r, g.of(kSkinTone), 9);
    for (float s : { -1.0f, 1.0f }) {
        p.sheet(m, Vec3(0, 0, 1), Vec3(x + s * .70f * r, cy + .20f * r, z + .024f), Vec3(x + s * .14f * r, cy + .26f * r, z + .024f),
            Vec3(x + s * .20f * r, cy + .38f * r, z + .024f), Vec3(x + s * .72f * r, cy + .26f * r, z + .024f), ink::black);
        p.face(m, x + s * .42f * r - .13f * r, x + s * .42f * r + .13f * r, cy, cy + .07f * r, z + .024f, ink::black);
    }
    p.face(m, x - .22f * r, x + .22f * r, cy - .50f * r, cy - .40f * r, z + .024f, kLoud[0]);
}
void cake(Pen& p, float x, float y, float z, int tiers, const Vec3& icing, const Vec3& trim) {
    float r = .10f + .045f * (float)tiers;
    for (int i = 0; i < tiers; ++i, y += .155f, r -= .055f) {
        front(p, p.of(S::Plaster), x, y, z, { { r, 0 }, { r, .15f }, { 0, .15f } }, icing, 4);
        front(p, p.of(S::Plaster), x, y, z, { { 1.10f * r, 0 }, { r, .045f } }, trim, 4);
    }
    dome(p, p.of(S::Plaster), x, y + .04f, z, .035f, .05f, .035f, trim, 3, 3);
}
void teapot(Pen& p, float x, float y, float z, float r, const Vec3& col) {
    dome(p, p.of(S::Plaster), x, y + .8f * r, z, r, .8f * r, r, col, 4, 4);
    dome(p, p.of(S::Plaster), x, y + 1.65f * r, z, .2f * r, .2f * r, .2f * r, col * 1.3f, 2, 3);
    p.pipe(p.of(S::Plaster), Vec3(x + .8f * r, y + .6f * r, z), Vec3(x + 1.6f * r, y + 1.4f * r, z), .22f * r, .11f * r, col, 5);
}
void suitcase(Pen& p, float x, float y, float z, float w, float h, const Vec3& col) {
    p.slab(S::Plaster, x - .5f * w, x + .5f * w, y, y + h, z - .11f, z + .11f, col, OnWall);
    for (float s : { -.28f, .28f }) p.slab(S::Bronze, x + s * w - .02f, x + s * w + .02f, y, y + h + .008f, z + .11f, z + .118f, ink::brass,
        nyshop::Front);
    p.slab(S::Moulded, x - .07f, x + .07f, y + h, y + h + .05f, z - .02f, z + .02f, ink::black, Standing);
}
void drumOf(Pen& p, float x, float y, float z, float r, float h, const Vec3& shell) {
    front(p, p.of(S::Wood), x, y, z, { { .8f * r, 0 }, { r, .45f * h }, { .9f * r, h } }, shell, 4);
    front(p, p.of(S::Moulded), x, y + h, z, { { .92f * r, 0 }, { 0, .012f } }, ink::cream, 4);
}
void saint(Pen& p, float x, float y, float z, float h, const Vec3& robe, const Vec3& skin) {
    front(p, p.of(S::Plaster), x, y, z, { { .21f * h, 0 }, { .16f * h, .35f * h }, { .15f * h, .66f * h }, { .06f * h, .76f * h } }, robe, 3);
    dome(p, p.of(S::Plaster), x, y + .84f * h, z, .075f * h, .09f * h, .075f * h, skin, 3, 3);
    p.disc(p.of(S::Metal), Vec3(x, y + .86f * h, z - .05f * h), Vec3(0, 0, 1), .15f * h, kGoldPaint, 9);
}
void candle(Pen& p, float x, float y, float z, float h, const Vec3& wax) {
    p.pipe(S::Plaster, Vec3(x, y, z), Vec3(x, y + h, z), .032f, wax, 5);
    dome(p, p.of(S::Enamel), x, y + h, z, .030f, .01f, .030f, ink::cream, 2, 3);
    nymesh::ball(p.glow(), p.f.at(x, y + h + .04f, z), Vec3(.012f, .035f, .012f), ink::warm, 2, 4);
}
}

void display(Shop& s, float x0, float x1) {
    Pen& p = s.fine;
    Dice& g = s.g;
    SimpleMeshData& m = p.of(S::Plaster);
    const float y = s.sill + .05f, mid = .5f * (x0 + x1), w = x1 - x0;
    switch (s.goods) {
    case Goods::Saris:
        along(x0, x1, .62f, [&](float x, int i) {
            if (i % 3 != 2) draped(p, x, y, g.of(kLoud) * 1.05f, i & 1 ? kGoldPaint : g.of(kLoud));
            else for (int k = 0; k < 8; ++k) p.pipe(S::Plaster, Vec3(x - .27f + .07f * (float)(k & 1), y + .07f + .125f * (float)k, .16f),
                Vec3(x + .27f, y + .07f + .125f * (float)k, .16f), .062f, kLoud[(k * 5 + i) % 12], 6);
        });
        for (float x = x0 + .1f; x < x1 - .2f; x += .30f) p.sheet(m, Vec3(0, 0, 1), Vec3(x, 1.95f, .08f), Vec3(x + .26f, 1.95f, .08f),
            Vec3(x + .24f, 2.70f, .06f), Vec3(x + .02f, 2.70f, .06f), g.of(kLoud));
        break;
    case Goods::Phones:
        for (float yy : { .98f, 1.36f, 1.74f }) along(x0, x1, .25f, [&](float x, int i) {
            const Vec3 c = g.of(kLoud);
            p.slab(m, x - .055f, x + .055f, yy, yy + .24f, .08f, .10f, c, nyshop::Front | nyshop::Top);
            if ((i + (int)(yy * 10)) % 3 == 0) p.face(p.glow(), x - .045f, x + .045f, yy + .02f, yy + .22f, .104f,
                g.chance(.5f) ? ink::neonBlue * .5f : ink::cool * .55f);
        });
        for (float yy : { .95f, 1.33f, 1.71f }) board(p, x0, x1, yy, .05f, .20f, ink::white);
        neon(p, s.house.look & 1 ? "UNLOCK" : "REPAIR", mid, 2.32f, .12f, .26f, .8f * w, ink::neonBlue);
        nyshop::goods(p, g, Stock::Gadgets, x0, x1, y, .24f, .2f, .26f);
        break;
    case Goods::Gold:
        p.floor(S::Plaster, x0, x1, .05f, .29f, y + .004f, Vec3(.30f, .03f, .06f));
        board(p, x0, x1, 1.28f, .05f, .17f, ink::black * 2);
        along(x0, x1, .44f, [&](float x, int i) { bust(p, x, y + .005f, .18f, i & 1 ? .34f : .44f); });
        along(x0, x1, .46f, [&](float x, int i) { if (i & 1) bust(p, x, 1.28f, .11f, .30f); else for (int k = 0; k < 3; ++k) front(p, p.of(S::Metal),
            x, 1.30f + .07f * (float)k, .11f, { { .05f, 0 }, { .06f, .02f }, { .05f, .04f } }, kGoldPaint * 1.1f, 3); });
        neon(p, "22K", mid, 2.12f, .12f, .36f, .7f * w, kNeon[4]);
        break;
    case Goods::Travel: {
        along(x0, x1, .95f, [&](float x, int i) { if (i || w < 2) nyshop::poster(p.in(0, 0, .05f), g, x, 1.80f, .72f, 1.0f, ink::steel); });
        const float gx = x0 + .42f;                    // a globe with an aeroplane going round it
        p.pipe(S::Bronze, Vec3(gx, y, .18f), Vec3(gx, y + .16f, .18f), .03f, ink::brass, 5);
        dome(p, p.of(S::Moulded), gx, y + .34f, .18f, .20f, .20f, .11f, ink::blue * 1.4f, 4, 4);
        for (int i = 0; i < 4; ++i) dome(p, p.of(S::Plaster), gx - .1f + .07f * (float)i, y + .27f + .06f * (float)(i % 3), .245f, .055f, .04f, .05f,
            ink::leaf * 1.4f, 2, 3);
        p.pipe(p.of(S::Moulded), Vec3(gx + .26f, y + .62f, .18f), Vec3(gx + .70f, y + .74f, .18f), .045f, .045f, ink::white, 6);
        p.sheet(m, kUp, Vec3(gx + .44f, y + .67f, .02f), Vec3(gx + .54f, y + .70f, .02f), Vec3(gx + .54f, y + .70f, .32f), Vec3(gx + .44f, y + .67f,
            .32f), ink::white, true);
        p.sheet(m, Vec3(0, 0, 1), Vec3(gx + .28f, y + .64f, .18f), Vec3(gx + .38f, y + .67f, .18f), Vec3(gx + .28f, y + .86f, .18f),
            Vec3(gx + .24f, y + .86f, .18f), kLoud[0], true);
        p.face(p.of(S::Enamel), x1 - .72f, x1 - .04f, .78f, 1.22f, .15f, ink::black);     // the day's rates
        for (int i = 0; i < 4; ++i) { p.face(m, x1 - .30f, x1 - .10f, .84f + .09f * (float)i, .89f + .09f * (float)i, .154f, kLoud[(i * 3) % 12]);
            p.face(p.glow(), x1 - .62f, x1 - .38f, .84f + .09f * (float)i, .89f + .09f * (float)i, .154f, ink::neonRed); }
        break; }
    case Goods::Butcher:
        p.pipe(S::Chrome, Vec3(x0, 2.56f, .15f), Vec3(x1, 2.56f, .15f), .018f, ink::chrome, 5);
        along(x0, x1, .42f, [&](float x, int i) {
            const Vec3 meat = i & 1 ? Vec3(.52f, .17f, .13f) : Vec3(.60f, .40f, .32f);
            p.pipe(p.of(S::Plaster), Vec3(x, 2.50f, .15f), Vec3(x + .02f, 2.22f, .15f), .025f, .07f, meat, 6);
            dome(p, p.of(S::Plaster), x + .02f, 1.92f, .15f, .12f, .36f, .10f, meat, 4, 3);
            for (int k = 0; k < 3; ++k) p.slab(m, x - .055f, x + .09f, 1.76f + .13f * (float)k, 1.79f + .13f * (float)k, .235f, .252f, meat * 1.5f,
                nyshop::Front);
        });
        along(x0, x1, .52f, [&](float x, int i) {
            p.slab(S::Chrome, x - .19f, x + .19f, y, y + .03f, .05f, .29f, ink::chrome, nyshop::Front | nyshop::Top);
            for (int k = 0; k < 4; ++k) p.slab(m, x - .16f + .08f * (float)k, x - .09f + .08f * (float)k, y + .03f, y + .08f, .08f, .26f,
                (i % 3 == 1 ? Vec3(.62f, .42f, .34f) : Vec3(.50f, .08f, .06f)) * g.in(.8f, 1.2f), nyshop::Front | nyshop::Top);
        });
        break;
    case Goods::Fruit:
        for (int r = 0; r < 2; ++r) { board(p, x0, x1, .98f + .5f * (float)r, .05f, .24f, ink::pine * .7f);
            along(x0, x1, .66f, [&](float x, int i) { heap(p, g, x, .98f + .5f * (float)r, .15f, .31f, .09f, kFruit[(i + r * 3 + s.house.look) % 8],
            .06f); }); }
        along(x0, x1, .24f, [&](float x, int i) { if (i & 1) return; for (int k = 0; k < 2; ++k) p.pipe(p.of(S::Plaster), Vec3(x + .03f * (float)k,
            2.62f, .16f), Vec3(x + .05f * (float)k - .02f, 2.40f, .20f), .022f, .014f, Vec3(.68f, .52f, .07f), 4); });
        break;
    case Goods::Sweets:
        for (int r = 0; r < 3; ++r) {
            const float yy = y + .02f + .30f * (float)r, z1 = .29f - .055f * (float)r;
            board(p, x0, x1, yy, .04f, z1, ink::white);
            along(x0, x1, .36f, [&](float x, int i) {
                static const Vec3 hue[6] = { { .74f, .44f, .06f }, { .70f, .64f, .50f }, { .34f, .50f, .18f }, { .70f, .30f, .36f },
                    { .50f, .24f, .08f }, { .74f, .54f, .10f } };
                const Vec3 c = hue[(i * 2 + r + s.house.look) % 6];
                for (int k = 0; k < 3; ++k) { const float a = .125f - .038f * (float)k; p.slab(m, x - a, x + a, yy + .055f * (float)k,
                    yy + .05f + .055f * (float)k, z1 - .14f + .02f * (float)k, z1 - .01f - .02f * (float)k, c * (1.0f - .08f * (float)k),
                    nyshop::Front | nyshop::Top); }
            });
        }
        break;
    case Goods::Noodles: {
        p.slab(S::Brushed, x0, x1, y, y + .10f, .05f, .29f, ink::steel, OnWall);
        along(x0, x1, .62f, [&](float x, int i) { if (i & 1) steamers(p, x, y + .10f, .17f, .115f, 3, true); else pot(p, x, y + .10f, .17f, .115f,
            .28f, ink::steel, true); });
        ducks(p, x0 + .05f, lerpf(x0, x1, .55f), 2.60f, .15f, std::max(2, (int)(w / .42f)));
        for (float x = lerpf(x0, x1, .60f); x < x1 - .2f; x += .32f) p.sheet(m, Vec3(0, 0, 1), Vec3(x, 2.12f, .13f), Vec3(x + .29f, 2.12f, .13f),
            Vec3(x + .29f, 2.66f, .10f), Vec3(x, 2.66f, .10f), kLoud[3], true);
        break; }
    case Goods::Brows:
        along(x0, x1, .74f, [&](float x, int) { portrait(p, g, x, 1.22f, .64f, .84f, .06f); });
        neon(p, "WALK IN", mid, 2.36f, .12f, .24f, .8f * w, ink::neonPink);
        nyshop::goods(p, g, Stock::Bottles, x0, x1, y, .24f, .2f, .30f);
        break;
    case Goods::Bargains:
        for (int r = 0; r < 4; ++r) { const float yy = y + .05f + .48f * (float)r; board(p, x0, x1, yy, .04f, .26f, ink::white);
            nyshop::goods(p, g, r == 1 ? Stock::Jars : r == 3 ? Stock::Crates : Stock::Packs, x0, x1, yy, .25f, .2f, .42f); }
        break;
    case Goods::Pharmacy: {
        for (int r = 0; r < 3; ++r) { board(p, x0, x1, 1.02f + .36f * (float)r, .04f, .20f, ink::cool * .6f);
            nyshop::goods(p, g, r == 1 ? Stock::Bottles : Stock::Pills, x0, x1, 1.02f + .36f * (float)r, .19f, .14f, .30f); }
        const float c = 2.36f;
        for (float k : { .20f, .12f }) { const Vec3 col = k > .15f ? ink::neonGreen * .55f : ink::neonGreen; const float z = k > .15f ? .15f : .16f;
            p.face(p.glow(), mid - k, mid + k, c - .34f * k, c + .34f * k, z, col); p.face(p.glow(), mid - .34f * k, mid + .34f * k, c - k, c + k,
            z + .004f, col); }
        break; }
    case Goods::Botanica:
        along(x0, x1, .72f, [&](float x, int i) { saint(p, x, y, .17f, i & 1 ? .62f : .86f, g.of(kLoud), kSkinTone[(i + s.house.look) % 4]); });
        board(p, x0, x1, 1.62f, .04f, .22f, ink::walnut);
        along(x0, x1, .30f, [&](float x, int i) { candle(p, x, 1.62f, .13f, g.in(.16f, .26f), kLoud[(i * 5) % 12]); });
        for (float x = x0 + .2f; x < x1; x += .52f) front(p, p.of(S::Plaster), x, 2.30f, .14f, { { .02f, 0 }, { .09f, .20f }, { .03f, .36f },
            { 0, .38f } }, ink::leaf * g.in(.8f, 1.6f), 3);
        break;
    case Goods::Tea:
        for (int r = 0; r < 2; ++r) { board(p, x0, x1, 1.16f + .56f * (float)r, .04f, .22f, ink::walnut * 1.3f);
            nyshop::goods(p, g, r ? Stock::Packs : Stock::Jars, x0, x1, 1.16f + .56f * (float)r, .21f, .18f, .32f); }
        along(x0, x1, .58f, [&](float x, int i) { teapot(p, x - .04f, y, .18f, .085f + .02f * (float)(i % 3),
            i & 1 ? ink::wine : kLoud[(i * 3 + 2) % 12]); });
        break;
    case Goods::Fish:
        p.sheet(m, Vec3(0, 1, .5f), Vec3(x0, y + .42f, .05f), Vec3(x1, y + .42f, .05f), Vec3(x1, y + .04f, .29f), Vec3(x0, y + .04f, .29f),
            Vec3(.60f, .68f, .72f));
        p.slab(S::Metal, x0, x1, 1.42f, 2.05f, .04f, .29f, Vec3(.06f, .20f, .24f), OnWall);       // a tank, and who waits in it
        for (float x : { x0 + .02f, mid, x1 - .02f }) p.slab(S::Chrome, x - .02f, x + .02f, 1.40f, 2.08f, .29f, .30f, ink::chrome, nyshop::Front);
        along(x0, x1, .34f, [&](float x, int i) { dome(p, p.of(S::Plaster), x, 1.58f + .09f * (float)(i * 3 % 4), .295f, .11f, .035f, .012f,
            i & 1 ? kLoud[6] : Vec3(.30f, .34f, .30f), 3, 3); });
        break;
    case Goods::Barber:
        p.face(p.of(S::Metal), x0 + .1f, x1 - .1f, 1.35f, 2.45f, .05f, ink::mirror);
        along(x0, x1, .95f, [&](float x, int) {
            front(p, p.of(S::Chrome), x, y, .19f, { { .16f, 0 }, { .14f, .03f }, { .04f, .06f }, { .04f, .26f } }, ink::chrome, 4);
            p.slab(S::Plaster, x - .24f, x + .24f, y + .26f, y + .38f, .05f, .31f, ink::wine * 1.6f, Whole);
            p.slab(S::Plaster, x - .22f, x + .22f, y + .38f, y + .92f, .06f, .15f, ink::wine * 1.6f, Whole);
            p.slab(S::Plaster, x - .11f, x + .11f, y + .98f, y + 1.12f, .07f, .14f, ink::wine * 1.6f, Whole);
        });
        neon(p, "FADES", mid, 2.58f, .10f, .20f, .7f * w, ink::neonRed);
        break;
    case Goods::Cakes:
        board(p, x0, x1, 1.42f, .04f, .24f, ink::white);
        along(x0, x1, .74f, [&](float x, int i) { cake(p, x, y, .18f, 2 + (i + s.house.look) % 3, i % 3 == 1 ? ink::pink : i % 3 ? Vec3(.40f, .56f,
            .60f) : ink::white, g.of(kLoud)); });
        along(x0, x1, .66f, [&](float x, int i) { cake(p, x, 1.42f, .14f, 1, i & 1 ? Vec3(.24f, .12f, .06f) : ink::cream, kLoud[(i * 4) % 12]); });
        break;
    case Goods::Luggage:
        along(x0, x1, .62f, [&](float x, int i) { float yy = y; for (int k = 0; yy < 2.1f; ++k) { const float h = .62f - .12f * (float)((k + i) % 3);
            suitcase(p, x, yy, .16f, .54f - .05f * (float)k, h, g.of(kLoud)); yy += h + .055f; } });
        break;
    case Goods::Hair:
        board(p, x0, x1, 1.52f, .04f, .24f, ink::white);
        for (int r = 0; r < 2; ++r) along(x0, x1, .62f, [&](float x, int i) {
            const float yy = r ? 1.52f : y + .22f, big_ = g.in(.8f, 1.35f);
            static const Vec3 hue[5] = { { .03f, .02f, .02f }, { .16f, .07f, .03f }, { .50f, .32f, .10f }, { .42f, .06f, .04f },
                { .40f, .10f, .34f } };
            const Vec3 hair = hue[(i * 2 + r + s.house.look) % 5];
            front(p, p.of(S::Plaster), x, yy, .15f, { { .09f, 0 }, { .045f, .06f }, { .045f, .14f }, { .085f, .22f }, { .08f, .34f }, { 0, .38f } },
                g.of(kSkinTone), 3);
            dome(p, p.of(S::Plaster), x, yy + .31f, .13f, .115f * big_, .13f * big_, .09f * big_, hair, 4, 3);
            if (i & 1) for (float e : { -1.0f, 1.0f }) p.slab(m, x + e * .10f - .03f, x + e * .10f + .03f, yy + .02f, yy + .30f, .11f, .20f, hair,
                OnWall);
        });
        break;
    case Goods::Cantina:
        for (float x = x0; x < x1 - .1f; x += .22f) p.sheet(m, Vec3((int)((x - x0) / .22f) & 1 ? .4f : -.4f, 0, 1), Vec3(x, y, .16f),
            Vec3(x + .22f, y, .16f + ((int)((x - x0) / .22f) & 1 ? .05f : 0)), Vec3(x + .22f, y + .62f,
            .16f + ((int)((x - x0) / .22f) & 1 ? .05f : 0)), Vec3(x, y + .62f, .16f), kLoud[0] * .7f);
        neon(p, s.house.look & 1 ? "CERVEZA" : "COLD BEER", mid, 2.12f, .14f, .30f, .84f * w, s.house.look & 1 ? ink::neonGreen : kNeon[4]);
        neon(p, "LIVE MUSIC", mid, 1.78f, .14f, .16f, .6f * w, ink::neonPink);
        nyshop::goods(p, g, Stock::Bottles, x0, x1, y, .28f, .1f, .26f);
        break;
    case Goods::Music:
        along(x0, x1, .40f, [&](float x, int i) { p.slab(m, x - .17f, x + .17f, 2.02f, 2.36f, .05f, .07f, g.of(kLoud), OnWall);
            p.disc(m, Vec3(x, 2.19f, .076f), Vec3(0, 0, 1), .11f, i & 1 ? ink::black : g.of(kLoud), 9); });
        along(x0, x1, .55f, [&](float x, int i) { if (i % 3 == 0) nyshop::guitar(p, x, 1.92f, .06f, i & 1 ? ink::wine * 1.5f : ink::orange * .7f);
            else if (i % 3 == 1) drumOf(p, x, y, .17f, .13f, .30f, kLoud[(i * 3) % 12]); else { p.slab(S::Moulded, x - .18f, x + .18f, y, y + .56f,
            .06f, .26f, ink::black * 1.6f, OnWall); for (float e : { .16f, .40f }) p.disc(p.of(S::Enamel), Vec3(x, y + e, .264f), Vec3(0, 0, 1),
            e < .3f ? .13f : .07f, ink::steel * .6f, 10); } });
        break;
    default: break;
    }
}

// -------------------------------------------------------------- the pavement ---
void pavement(Shop& s) {
    Pen& p = s.fine;
    Dice& g = s.g;
    SimpleMeshData& m = p.of(S::Plaster);
    // The longer of the two stretches beside the door.
    const float a0 = -s.W + .15f, a1 = s.door - .75f, b0 = s.door + .75f, b1 = s.W - .15f;
    const bool left = a1 - a0 > b1 - b0;
    const float x0 = left ? a0 : b0, x1 = left ? a1 : b1, mid = .5f * (x0 + x1), w = x1 - x0;
    if (w < 1.1f) return;
    auto stand = [&](float z1, float high) { p.solid(x0, x1, 0, high, .38f, z1, Surface::Wood); };
    switch (s.goods) {
    case Goods::Fruit:                                 // out on both sides of the door, on steps, under the awning
        for (int k = 0; k < 2; ++k) {
            const float u0 = k ? b0 : a0, u1 = k ? b1 : a1;
            if (u1 - u0 < .9f) continue;
            for (int r = 0; r < 3; ++r) {
                const float y = .34f + .22f * (float)r, z = 1.10f - .28f * (float)r;
                p.slab(S::Wood, u0, u1, 0, y, z - .14f, z + .14f, kLoud[2] * 1.2f, OnWall);
                along(u0, u1, .74f, [&](float x, int i) { heap(p, g, x, y, z, .35f, .14f, kFruit[(i * 3 + r * 2 + k + s.house.look) % 8]); });
            }
            along(u0, u1, 1.1f, [&](float x, int i) { p.pipe(S::Softwood, Vec3(x, .5f, 1.0f), Vec3(x, .98f, 1.0f), .009f, ink::pine, 3);
                p.face(m, x - .13f, x + .13f, .84f, 1.02f, 1.012f, ink::white); const char* price[3] = { "2.99", "5/2", "99C" };
                p.text(m, price[i % 3], x, .93f, 1.017f, .10f, kLoud[0]); });
            p.solid(u0, u1, 0, .66f, .38f, 1.24f, Surface::Wood);
        }
        break;
    case Goods::Fish:
        for (float x : { x0 + .1f, x1 - .1f }) p.slab(S::Brushed, x - .03f, x + .03f, 0, .62f, .45f, 1.10f, ink::steel, Standing);
        p.slab(S::Chrome, x0, x1, .56f, .66f, .40f, 1.18f, ink::chrome, OnWall | nyshop::Under);
        p.sheet(m, Vec3(0, 1, .4f), Vec3(x0 + .02f, .90f, .42f), Vec3(x1 - .02f, .90f, .42f), Vec3(x1 - .02f, .68f, 1.16f),
            Vec3(x0 + .02f, .68f, 1.16f), Vec3(.62f, .69f, .73f));
        for (int r = 0; r < 3; ++r) along(x0 + .1f, x1 - .1f, r == 1 ? .30f : .46f, [&](float x, int i) {
            static const Vec3 hue[4] = { { .36f, .40f, .42f }, { .56f, .20f, .13f }, { .26f, .30f, .24f }, { .50f, .46f, .36f } };
            fish(p, x - .06f, .855f - .06f * (float)r - .01f, .55f + .23f * (float)r, r == 1 ? .24f : .38f, hue[(r + i / 3 + s.house.look) % 4]);
        });
        stand(1.18f, .8f);
        break;
    case Goods::Saris: case Goods::Hair: {             // a rail of scarves
        for (float x : { x0 + .15f, x1 - .15f }) { p.pipe(S::Chrome, Vec3(x, .05f, .80f), Vec3(x, 1.55f, .80f), .02f, ink::chrome, 5);
            p.slab(S::Chrome, x - .02f, x + .02f, 0, .05f, .52f, 1.08f, ink::chrome, Standing); }
        p.pipe(S::Chrome, Vec3(x0 + .1f, 1.55f, .80f), Vec3(x1 - .1f, 1.55f, .80f), .02f, ink::chrome, 5);
        along(x0 + .2f, x1 - .2f, .135f, [&](float x, int) { const Vec3 c = g.of(kLoud) * g.in(.8f, 1.15f); const float d = g.in(.62f, 1.0f);
            p.sheet(m, Vec3(1, 0, .5f), Vec3(x, 1.54f, .60f), Vec3(x + .06f, 1.54f, .99f), Vec3(x + .05f, 1.54f - d, 1.0f), Vec3(x + .01f, 1.54f - d,
            .62f), c, true); });
        p.solid(x0 + .1f, x1 - .1f, 0, 1.5f, .58f, 1.02f, Surface::ThinMetal);
        break; }
    case Goods::Bargains: {                            // tubs, brooms, a rocket for a coin
        along(x0, x1, .52f, [&](float x, int i) {
            const Vec3 c = kLoud[(i * 3 + s.house.look) % 12];
            for (int k = 0; k < 3; ++k) p.turnedOn(S::Plaster, x, .18f * (float)k, .72f, { { .17f, 0 }, { .23f, .26f }, { 0, .20f } },
                c * (1.0f - .09f * (float)k), 7);
        });
        for (int i = 0; i < 7; ++i) { const float x = x0 + .3f + .045f * (float)i, t = x + g.in(-.12f, .12f); p.pipe(S::Wood, Vec3(x, .72f, .74f),
            Vec3(t, 1.72f, .80f), .011f, i & 1 ? kLoud[(i * 2) % 12] : ink::pine, 4); p.slab(m, t - .10f, t + .10f, 1.70f, 1.86f, .76f, .83f,
            kLoud[(i * 7) % 12], Whole); }
        stand(1.0f, .7f);
        break; }
    case Goods::Luggage:
        along(x0, x1, .60f, [&](float x, int i) { suitcase(p, x, .03f, .74f, .46f, i & 1 ? .72f : .56f, g.of(kLoud));
            p.slab(S::Brushed, x - .13f, x - .11f, .5f, 1.02f, .73f, .75f, ink::steel, Standing); p.slab(S::Brushed, x + .11f, x + .13f, .5f, 1.02f,
            .73f, .75f, ink::steel, Standing); p.slab(m, x - .13f, x + .13f, 1.0f, 1.03f, .72f, .76f, ink::black, Whole); });
        stand(.88f, .8f);
        break;
    case Goods::Phones: case Goods::Travel: case Goods::Music: {   // a folding table and a cloth, somebody's cousin behind it
        p.slab(m, x0 + .1f, x1 - .1f, .30f, .74f, .60f, 1.18f, kLoud[(s.house.look / 9) % 12], OnWall);
        along(x0 + .2f, x1 - .2f, .32f, [&](float x, int i) { for (int r = 0; r < 2; ++r) p.slab(m, x - .12f, x + .12f, .74f, .765f + .03f * g.f(),
            .66f + .26f * (float)r, .84f + .26f * (float)r, kLoud[(i * 5 + r * 3) % 12], nyshop::Front | nyshop::Top); });
        p.pipe(S::Brushed, Vec3(x1 - .2f, .74f, .64f), Vec3(x1 - .2f, 1.32f, .64f), .012f, ink::steel, 4);
        p.face(m, x1 - .56f, x1 - .10f, 1.10f, 1.40f, .655f, ink::yellow);
        p.face(m, x1 - .56f, x1 - .10f, 1.10f, 1.40f, .645f, ink::yellow * .6f, -1.0f);
        line(p, m, s.goods == Goods::Music ? "3 FOR 10" : "SIM 5", x1 - .33f, 1.25f, .660f, .13f, .40f, kLoud[0]);
        p.solid(x0 + .1f, x1 - .1f, 0, .76f, .60f, 1.18f, Surface::Wood);
        break; }
    case Goods::Noodles: case Goods::Tea: case Goods::Cantina: case Goods::Sweets: {
        const float x = mid;                           // a small table by the wall
        nyshop::table(p.in(x, 0, .82f), .33f, .33f, .72f, s.house.look & 8 ? ink::cream : kLoud[(s.house.look / 6) % 12], true);
        for (float e : { -.62f, .62f }) if (x + e > x0 - .1f && x + e < x1 + .1f) lowStool(p, x + e, .82f, kLoud[(s.house.look / 4) % 7]);
        if (s.goods == Goods::Tea) teapot(p, x, .72f, .82f, .08f, ink::cream); else bowl(p, x, .72f, .82f, kLoud[0], ink::yellow);
        if (s.house.look % 4 == 0) spot(p, s.out, NyUse::Seat, x + .62f, .86f, -1, 0, "A stool on Meridian Avenue");
        break; }
    case Goods::Botanica: case Goods::Cakes: case Goods::Pharmacy:
        along(x0 + .1f, x1 - .1f, .66f, [&](float x, int i) { nyshop::plant(p, g, x, 0, .66f, i & 1 ? .8f : 1.15f, kLoud[(i * 5 + 1) % 12]); });
        break;
    case Goods::Barber: {                              // the pole: red, white and blue going round for ever
        const float x = s.door + (s.door > 0 ? -.78f : .78f);
        for (int i = 0; i < 12; ++i) {
            const float y = 1.42f + .085f * (float)i, r = .085f;
            for (int k = 0; k < 6; ++k) { const float t0 = TWO_PI * (float)k / 6, t1 = TWO_PI * (float)(k + 1) / 6;
                p.sheet(m, Vec3(std::sin(.5f * (t0 + t1)), 0, std::cos(.5f * (t0 + t1))), Vec3(x + r * std::sin(t0), y, .56f + r * std::cos(t0)),
                Vec3(x + r * std::sin(t1), y, .56f + r * std::cos(t1)), Vec3(x + r * std::sin(t1), y + .085f, .56f + r * std::cos(t1)),
                Vec3(x + r * std::sin(t0), y + .085f, .56f + r * std::cos(t0)),
                (i + k) % 6 < 2 ? ink::red : (i + k) % 6 < 4 ? ink::white : ink::blue); }
        }
        for (float y : { 1.34f, 2.44f }) p.turnedOn(S::Metal, x, y, .56f, { { .06f, 0 }, { .11f, .03f }, { .11f, .06f }, { .04f, .11f },
            { 0, .12f } }, ink::chrome, 8);
        for (float y : { 1.40f, 2.48f }) p.pipe(S::Chrome, Vec3(x, y, .36f), Vec3(x, y, .52f), .02f, ink::chrome, 4);
        break; }
    case Goods::Gold: case Goods::Brows: case Goods::Butcher: {   // a board on the pavement, a machine for sweets
        const float x = x0 + .45f;
        for (float e : { -1.0f, 1.0f }) p.sheet(m, Vec3(0, .25f, e), Vec3(x - .28f, 0, .76f + e * .22f), Vec3(x + .28f, 0, .76f + e * .22f),
            Vec3(x + .28f, .95f, .76f + e * .02f), Vec3(x - .28f, .95f, .76f + e * .02f), s.paint * 1.1f);
        p.textOn(m, s.goods == Goods::Gold ? "CASH" : s.goods == Goods::Brows ? "BROWS" : "GOAT", Vec3(x, .62f, .862f), Vec3(-1, 0, 0),
            Vec3(0, .98f, -.21f), .15f, inkOn(s.paint));
        p.textOn(m, s.goods == Goods::Gold ? "FOR GOLD" : s.goods == Goods::Brows ? "5" : "TODAY", Vec3(x, .38f, .912f), Vec3(-1, 0, 0),
            Vec3(0, .98f, -.21f), .09f, inkOn(s.paint));
        for (int i = 0; i < 2; ++i) {
            const float u = x1 - .25f - .36f * (float)i;
            p.pipe(S::Ironwork, Vec3(u, 0, .56f), Vec3(u, .72f, .56f), .035f, ink::iron, 5);
            p.slab(S::Enamel, u - .11f, u + .11f, .72f, .92f, .45f, .67f, i ? ink::red : ink::yellow, Whole);
            p.ball(S::Plaster, u, 1.06f, .56f, .13f, .15f, .13f, i ? Vec3(.60f, .30f, .40f) : Vec3(.30f, .50f, .56f), 4, 7);
        }
        break; }
    default: break;
    }
}
} } } // namespace pm::queenspart::ave
