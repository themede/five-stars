// QueensStores.cpp - what makes a warehouse of the plan a warehouse: the firm's name
// painted across its bricks and half washed off again, a door a lorry fits through, a
// beam with a hoist over hatches one above another, and behind it a dock with rubber
// to back against, a yard of pallets, and on the last row a railway spur.
//
// The walls belong to the plan (QueensBlocks). Everything here stands on them or before
// them; the way the plan's own roof hut stands is not known here, so what goes on the
// roof keeps to the back and front of it.
#include "QueensRepairKit.h"

namespace pm { namespace queenspart {
using namespace works;
namespace works {
void tankFarm(Sheets& s);                                         // QueensStoresTanks.cpp
void cementWorks(Sheets& s);
void abutment(Sheets& s);
}
namespace {
struct Firm { const char *name, *goods; Vec3 paint; };
const Firm kFirms[] = {
    { "HARGREAVE & DUNN", "ROPE - TWINE - CORDAGE", { .62f, .58f, .48f } }, { "MERIDIAN COLD STORAGE", "BUTTER EGGS & CHEESE", { .40f, .56f, .62f }
    }, { "PALOMAR PICKLE CO.", "IN THE BARREL SINCE 1911", { .34f, .52f, .24f } },
    { "OSTROW PIANOS", "UPRIGHTS & GRANDS - EASY TERMS", { .66f, .54f, .30f }
    }, { "KETTLEWELL TEA", "THE CUP THAT WAITS FOR YOU", { .62f, .30f, .16f }
    }, { "ANVIL STOVE WORKS", "RANGES - BOILERS - GRATES", { .58f, .56f, .52f } },
    { "BRISTOW BUTTONS", "TEN THOUSAND PATTERNS", { .60f, .44f, .50f } }, { "NORTHSTAR CRACKERS", "CRISP IN ANY WEATHER", { .66f, .52f, .18f }
    }, { "VANDERLOO LINENS", "HOTELS & STEAMSHIPS SUPPLIED", { .60f, .60f, .58f } },
    { "CASTELLAN MACARONI", "FORTY SHAPES", { .30f, .44f, .30f } }, { "FENWICK LAMP & GLASS", "GLOBES - WICKS - MANTLES", { .64f, .60f, .36f }
    }, { "DOLAN MOVING", "WE HAVE DROPPED ONLY ONE", { .62f, .22f, .16f } },
    { "TRITON TINNED FISH", "SARDINES THAT LIE STRAIGHT", { .28f, .44f, .58f }
    }, { "GOODMAN PAPER BAGS", "FLAT - SQUARE - SATCHEL", { .60f, .48f, .32f } }, { "LARK UMBRELLAS", "WHOLESALE ONLY", { .30f, .30f, .36f } },
    { "SILVA CORK", "STOPPERS - TILES - FLOATS", { .56f, .40f, .24f } }, { "BEACON SPICE MILLS", "YOU SMELLED IT FIRST", { .66f, .38f, .12f }
    }, { "CROWN & ANCHOR PAINT", "COVERS THE BOROUGH", { .20f, .36f, .56f } },
    { "WEXLER TRUNKS", "BUILT FOR BAGGAGE MEN", { .46f, .28f, .16f } }, { "PEARL STREET SOAP", "KIND TO HANDS, HARD ON TAR", { .66f, .62f, .60f }
    }, { "ROTH & BAUM TOYS", "DOLLS - DRUMS - TIN TRAINS", { .64f, .24f, .22f } } };
constexpr int kFirmCount = (int)(sizeof kFirms / sizeof kFirms[0]);
const Vec3 kDoors[] = { { .10f, .20f, .16f }, { .30f, .09f, .06f }, { .12f, .18f, .28f }, { .32f, .33f, .33f }, { .38f, .28f, .10f } };

// A name painted on bricks long ago. The paint has gone where the rain runs: what is left
// is laid as strips of uneven length, the letters over them in a colour not far from it.
void ghost(Pen& p, const Firm& f, float x, float y, float w, float h, float z, const Vec3& wall, uint32_t seed) {
    const Vec3 ground = lerp(wall, f.paint * .5f, .55f), paint = lerp(wall, Vec3(.68f, .65f, .56f), .72f);
    const int n = 9;
    for (int i = 0; i < n; ++i) {
        const float a = y + h * (.5f - (float)(i + 1) / (float)n), b = a + h / (float)n, l = pick(seed, 0, .06f) * w, r = pick(seed, 0, .06f) * w;
        p.face(p.of(K::Brick), x - .5f * w + l, x + .5f * w - r, a, b, z, lerp(ground, wall, pick(seed, 0, .30f)));
    }
    letters(p, f.name, x, y + .16f * h, z + .015f, .46f * h, .90f * w, paint, .2f);
    letters(p, f.goods, x, y - .27f * h, z + .015f, .17f * h, .80f * w, paint * .92f, .16f);
    p.face(p.of(K::Plaster), x - .42f * w, x + .42f * w, y - .10f * h, y - .08f * h, z + .012f, paint * .9f);
}

// One door for lorries at street level, a small one beside it, a lamp, a number.
void streetSide(Hand& h, const House& q, float half, uint32_t& seed) {
    Pen &t = h.trim, &k = h.kit;
    const float side = rnd(seed) < .5f ? 1.0f : -1.0f, x = side * (half - 4.2f);
    const Vec3 paint = kDoors[dice(seed, 5)];
    // The bricks round the doors cover the plan's windows there.
    t.slab(K::Brick, x - 3.6f, x + 3.6f, 0, 4.7f, 0, .10f, q.tint * .92f, fSides | fT);
    t.slab(K::BoardConcrete, x - 2.35f, x + 2.35f, 3.95f, 4.3f, .10f, .16f, kConcrete, fAll & ~fB);
    roller(t, x - 2.0f, x + 2.0f, .02f, 3.6f, .12f, paint); letters(k, "NO PARKING", x, 1.75f, .165f, .28f, 2.6f, ink::cream * .8f);
    for (float s : { -1.0f, 1.0f }) { t.slab(K::Enamel, x + s * 2.3f - .13f, x + s * 2.3f + .13f, 0, 1.0f, .1f, .42f, ink::yellow * .8f, fStand);
        h.solid(x + s * 2.3f - .13f, x + s * 2.3f + .13f, 0, 1.0f, .1f, .42f, Surface::Metal); }
    const float d = x - side * 3.0f;
    k.slab(K::Wood, d - .46f, d + .46f, .02f, 2.15f, .10f, .15f, paint * .8f, fAll & ~fB);
    k.slab(K::Stone, d - .6f, d + .6f, 2.15f, 2.4f, .1f, .17f, kLime, fAll & ~fB);
    k.ball(K::Bronze, d + .34f, 1.05f, .18f, .035f, .035f, .035f, ink::brass, 4, 6);
    // Overhead: a tin canopy hung on rods, or a line of lamps on necks.
    if (rnd(seed) < .6f) {
        t.sheet(t.of(K::Metal), Vec3(0, 1, .2f), Vec3(x - 3.4f, 4.9f, .1f), Vec3(x + 3.4f, 4.9f, .1f), Vec3(x + 3.4f, 4.6f, 1.7f),
            Vec3(x - 3.4f, 4.6f, 1.7f), kSteel * .9f, true); t.slab(K::Brushed, x - 3.42f, x + 3.42f, 4.45f, 4.68f, 1.66f, 1.74f, paint * .8f, fAll);
        for (float s : { -3.1f, 0.0f, 3.1f }) k.pipe(K::Ironwork, Vec3(x + s, 4.65f, 1.6f), Vec3(x + s, 5.9f, .05f), .02f, ink::iron, 3);
        h.street(x, 4.3f, .9f, kWarm, 90, 9);
    } else for (float s : { -1.6f, 1.6f }) { k.pipe(K::Ironwork, Vec3(x + s, 4.9f, .05f), Vec3(x + s, 5.1f, .8f), .025f, ink::iron, 4);
    k.turnedOn(K::Metal, x + s, 4.75f, .85f, { { .26f, 0 }, { .08f, .22f }, { 0, .3f } }, ink::mint, 8);
    if (s > 0) h.street(x + s, 4.7f, .85f, kWarm, 90, 10); }
    // Hatches up the wall under a beam: goods went in through the air.
    const float hx = -side * (half - 2.6f);
    if (q.high > 8) {
        for (float y = 3.9f; y + 2.2f < q.high; y += 3.6f) { t.slab(K::Wood, hx - .95f, hx + .95f, y, y + 2.1f, 0, .10f, paint, fAll & ~fB);
            t.slab(K::BoardConcrete, hx - 1.15f, hx + 1.15f, y - .16f, y, 0, .32f, kConcrete, fAll & ~fB);
            for (float s : { -1.0f, 1.0f }) k.face(k.of(K::Ironwork), hx + s * .5f - .4f, hx + s * .5f + .4f, y + .95f, y + 1.05f, .105f, ink::iron); }
        t.slab(K::Ironwork, hx - .11f, hx + .11f, q.high - .55f, q.high - .27f, 0, 1.8f, ink::iron, fAll & ~fB);
        t.pipe(K::Enamel, Vec3(hx - .14f, q.high - .65f, 1.5f), Vec3(hx + .14f, q.high - .65f, 1.5f), .14f, ink::red * .7f, 8);
        k.pipe(K::Ironwork, Vec3(hx, q.high - 2.6f, 1.5f), Vec3(hx, q.high - .7f, 1.5f), .015f, ink::iron, 3);
        k.slab(K::Enamel, hx - .07f, hx + .07f, q.high - 2.85f, q.high - 2.6f, 1.45f, 1.55f, ink::yellow, fAll);
    }
    // The name, where the wall is widest.
    const float w = std::min(2 * half - (q.high > 8 ? 6.5f : 2.0f), 19.0f), sx = q.high > 8 ? side * 1.6f : 0;
    ghost(t, kFirms[q.look % kFirmCount], sx, q.high - (q.high > 8 ? 2.0f : 1.35f), w, q.high > 8 ? 2.9f : 1.9f, .045f, q.tint, seed);
}

// The yard's side: a platform the height of a lorry's floor.
void dock(Hand& r, const House& q, float half, float depth, uint32_t& seed) {
    Pen &t = r.trim, &k = r.kit;
    const float x1 = half - 1.2f, x0 = -half + 3.4f, top = 1.12f;
    const Vec3 paint = kDoors[dice(seed, 5)];
    t.slab(K::Pavement, x0, x1, 0, top, .02f, depth, kConcrete * .9f); r.solid(x0, x1, 0, top, 0, depth, Surface::Concrete);
    t.slab(K::Enamel, x0, x1, top - .12f, top + .01f, depth, depth + .05f, ink::yellow * .8f, fAll & ~fB);
    // Steps up at the near end, three of them, solid.
    for (int i = 0; i < 5; ++i) { const float a = x0 - .30f * (float)(5 - i), y = top * (float)(i + 1) / 6.0f;
        k.slab(K::Pavement, a, a + .30f, 0, y, .3f, 1.5f, kConcrete); r.solid(a, a + .30f, 0, y, .3f, 1.5f, Surface::Concrete); }
    k.pipe(K::Enamel, Vec3(x0 - 1.4f, 1.0f, 1.5f), Vec3(x0, 2.05f, 1.5f), .03f, ink::yellow, 5);
    for (float s : { 1.35f, .05f }) k.pipe(K::Enamel, Vec3(x0 - s, 0, 1.5f), Vec3(x0 - s, 2.05f - .75f * s, 1.5f), .03f, ink::yellow, 5);
    const int doors = std::max(1, (int)((x1 - x0) / 6.0f));
    for (int i = 0; i < doors; ++i) {
        const float x = lerpf(x0, x1, ((float)i + .5f) / (float)doors), open = rnd(seed) < .35f ? pick(seed, 1.0f, 2.4f) : 0;
        t.slab(K::Brick, x - 1.75f, x + 1.75f, top, top + 3.3f, 0, .08f, q.tint * .85f, fSides | fT);
        if (open > 0) { t.face(t.of(K::Plaster), x - 1.4f, x + 1.4f, top + .02f, top + open, .085f, Vec3(.045f, .042f, .04f));
            t.slab(t.glow(), x - .5f, x + .5f, top + .8f * open, top + .8f * open + .05f, .085f, .09f, kCool * .5f, fF); }
        roller(t, x - 1.4f, x + 1.4f, top + .02f + open, top + 2.9f, .09f, paint);
        for (float s : { -1.0f, 1.0f }) {
            k.slab(K::Moulded, x + s * .95f - .14f, x + s * .95f + .14f, .45f, 1.0f, depth, depth + .14f, ink::black, fAll & ~fB);
            k.slab(K::Moulded, x + s * 1.6f - .13f, x + s * 1.6f + .13f, top + .1f, top + 2.9f, .08f, .30f, ink::black * 1.5f, fAll & ~fB); }
        char n[4]; std::snprintf(n, sizeof n, "%d", i + 1); letters(k, n, x + 1.95f, top + 2.5f, .03f, .5f, .5f, ink::cream);
        // What was brought out and not taken away.
        Dice g(seed + (uint32_t)i);
        const float gx = x + pick(seed, -.6f, .6f);
        if (rnd(seed) < .6f) { Pen u = k.in(gx, top, .82f); pallets(u, 0, 0, 1);
            if (rnd(seed) < .7f) cartons(u, g, 0, .145f, 0, .5f, pick(seed, .3f, .65f), .42f);
            r.solid(gx - .6f, gx + .6f, top, top + .9f, .35f, 1.30f, Surface::Wood); }
    }
    t.sheet(t.of(K::Metal), Vec3(0, 1, .15f), Vec3(x0, 4.95f, .02f), Vec3(x1, 4.95f, .02f), Vec3(x1, 4.6f, depth + .5f),
        Vec3(x0, 4.6f, depth + .5f), kSteel * .8f, true); t.slab(K::Brushed, x0, x1, 4.42f, 4.66f, depth + .46f, depth + .54f, paint * .8f, fAll);
    r.street(.5f * (x0 + x1), 4.3f, depth, kCool, 150, 13);
    if (rnd(seed) < .55f) ghost(t, kFirms[(q.look + 7) % kFirmCount], 0, q.high - 1.2f, std::min(1.5f * half, 14.0f), q.high > 8 ? 2.0f : 1.3f,
        .04f, q.tint, seed);
}

void roofs(Hand& h, const House& q, float half, float deep) {
    Pen &t = h.trim, &k = h.kit;
    const float y = q.high;
    // Skylights like tents of glass in a row at the back; they glow a little at night.
    const int n = std::min(4, (int)(half / 3.4f));
    for (int i = 0; i < n; ++i) {
        const float x = lerpf(-half + 3, half - 3, n > 1 ? (float)i / (float)(n - 1) : .5f), z0 = -deep + 1.8f, z1 = -deep + 6.4f;
        for (float s : { -1.0f, 1.0f }) {
            t.sheet(t.of(K::Metal), Vec3(s, .8f, 0), Vec3(x + s * 1.1f, y, z0), Vec3(x + s * 1.1f, y, z1), Vec3(x, y + .85f, z1),
                Vec3(x, y + .85f, z0), kPane * 1.6f);
            nymesh::tri(t.of(K::Metal), t.f.z * s, t.at(Vec3(x - 1.1f, y, s > 0 ? z1 : z0)), t.at(Vec3(x + 1.1f, y, s > 0 ? z1 : z0)),
                t.at(Vec3(x, y + .85f, s > 0 ? z1 : z0)), kSteel); }
        for (float z : { z0 + 1.5f, z0 + 3.0f }) for (float s : { -1.0f, 1.0f }) k.pipe(K::Metal, Vec3(x + s * 1.1f, y + .02f, z),
            Vec3(x, y + .87f, z), .03f, kSteel, 3);
    }
    // At the front a wooden tank on legs, or a chimney, or vents that turn when there is wind.
    const float x = (q.look & 1 ? 1.0f : -1.0f) * (half - 3.2f);
    if (q.look % 3 == 0) {
        for (float a : { -1.2f, 1.2f }) for (float b : { -1.2f, 1.2f }) t.pipe(K::Metal, Vec3(x + a, y, -4.2f + b),
            Vec3(x + a * .8f, y + 3.2f, -4.2f + b * .8f), .07f, ink::iron, 4);
        for (float a : { -1.1f, 1.1f }) { k.pipe(K::Ironwork, Vec3(x + a, y + .3f, -5.3f), Vec3(x + a * .85f, y + 3.0f, -3.2f), .03f, ink::iron, 3);
            k.pipe(K::Ironwork, Vec3(x - 1.1f, y + .3f, -4.2f + a), Vec3(x + .95f, y + 3.0f, -4.2f + a), .03f, ink::iron, 3); }
        t.slab(K::Planks, x - 1.5f, x + 1.5f, y + 3.2f, y + 3.4f, -5.7f, -2.7f, kPlank * .7f, fAll);
        t.turnedOn(K::Planks, x, y + 3.4f, -4.2f, { { 1.5f, 0 }, { 1.4f, 3.0f }, { 1.62f, 3.0f }, { 0, 4.2f } }, kPlank * .62f, 14);
        for (float v : { .5f, 1.3f, 2.1f, 2.7f }) k.turnedOn(K::Metal, x, y + 3.4f + v, -4.2f, { { 1.52f - .033f * v, 0 }, { 1.52f - .033f * v,
                    .07f } }, ink::iron, 14);
        ladder(k, x, -2.55f, y, y + 6.4f, ink::iron);
    } else if (q.look % 3 == 1) { t.slab(K::Brick, x - .7f, x + .7f, y, y + 5.5f, -4.9f, -3.5f, q.tint * .8f);
    t.slab(K::BoardConcrete, x - .85f, x + .85f, y + 5.5f, y + 5.75f, -5.05f, -3.35f, kConcrete, fAll);
    for (float a : { -.3f, .3f }) k.pipe(K::Plaster, Vec3(x + a, y + 5.7f, -4.2f), Vec3(x + a, y + 6.4f, -4.2f), .16f, Vec3(.46f, .22f, .13f), 7); }
    else for (int i = 0; i < 3; ++i) { const float v = x - (x > 0 ? 1.0f : -1.0f) * 2.0f * (float)i;
        t.pipe(K::Brushed, Vec3(v, y, -4), Vec3(v, y + .8f, -4), .22f, ink::steel, 8);
        t.ball(K::Brushed, v, y + 1.05f, -4, .36f, .32f, .36f, ink::steel * 1.2f, 5, 9); }
    k.slab(K::Brushed, -1.0f, 1.0f, y + .15f, y + 1.35f, -3.6f, -2.4f, kSteel * 1.2f, fAll);
    k.disc(k.of(K::Ironwork), Vec3(0, y + 1.36f, -3.0f), Vec3(0, 1, 0), .45f, ink::iron, 9);
}

// The spur behind the last row: two rails, sleepers, vans standing at the doors.
void spur(Sheets& s, float x0, float x1, float z) {
    for (float x = x0; x < x1; x += 24) {
        Hand h(s, Frame::facing(Vec3(x + 12, 0, z), Vec3(0, 0, 1)));
        h.trim.floor(K::Pavement, -12, 12, -1.5f, 1.5f, .03f, Vec3(.25f, .23f, .21f));
        for (float q : { -.72f, .72f }) h.trim.slab(K::Metal, -12, 12, .06f, .18f, q - .04f, q + .04f, kRust, fT | fF | fB);
        for (int i = 0; i < 32; ++i) h.kit.slab(K::Wood, -11.8f + .75f * (float)i, -11.55f + .75f * (float)i, .03f, .08f, -1.25f, 1.25f,
            kPlank * .45f, fStand);
    }
}
void goodsVan(Hand h, const Vec3& col, const char* line, int number) {
    Pen &p = h.trim, &k = h.kit;
    const float l = 6.2f, w = 1.38f, y0 = 1.05f, y1 = 3.75f;
    p.slab(K::Metal, -l, l, y0, y1, -w, w, col, fSides | fU);
    for (float s : { -1.0f, 1.0f }) {
        p.sheet(p.of(K::Metal), Vec3(0, 1, s * .2f), Vec3(-l - .1f, y1 - .02f, s * (w + .08f)), Vec3(l + .1f, y1 - .02f, s * (w + .08f)),
            Vec3(l + .1f, y1 + .32f, 0), Vec3(-l - .1f, y1 + .32f, 0), kSteel);
        nymesh::tri(p.of(K::Metal), p.f.x * s, p.at(Vec3(s * l, y1, -w)), p.at(Vec3(s * l, y1, w)), p.at(Vec3(s * l, y1 + .3f, 0)), col); }
    for (int q : { 0, 2 }) {
        Pen f = k.in(0, 0, 0, q);
        for (int i = 0; i <= 14; ++i) { const float x = lerpf(-l, l, (float)i / 14.0f);
            if (std::fabs(x) > 1.5f) f.slab(K::Metal, x - .05f, x + .05f, y0, y1, w, w + .06f, col * .85f, fR | fL | fF); }
        f.slab(K::Metal, -1.25f, 1.25f, y0 + .1f, y1 - .15f, w, w + .10f, col * 1.12f, fAll & ~fB);
        f.slab(K::Ironwork, -1.3f, 3.9f, y1 - .15f, y1 - .06f, w, w + .14f, ink::iron, fAll & ~fB);
        f.slab(K::Ironwork, .9f, 1.0f, y0 + .9f, y0 + 1.6f, w + .1f, w + .16f, ink::iron, fAll & ~fB);
        letters(f, line, -3.7f, 3.05f, w + .065f, .52f, 3.8f, ink::cream * .85f); char n[12]; std::snprintf(n, sizeof n, "%d", number);
        letters(f, n, 3.8f, 2.6f, w + .065f, .36f, 2.0f, ink::cream * .85f);
    }
    for (float x : { -4.2f, 4.2f }) { k.slab(K::Ironwork, x - 1.2f, x + 1.2f, .55f, .85f, -.95f, .95f, ink::iron, fAll);
        for (float d : { -.85f, .85f }) for (float s : { -1.0f, 1.0f }) {
            k.pipe(K::Metal, Vec3(x + d, .62f, s * .66f), Vec3(x + d, .62f, s * .80f), .44f, kRust * .8f, 11);
            k.disc(k.of(K::Ironwork), Vec3(x + d, .62f, s * .80f), Vec3(0, 0, s), .44f, ink::iron, 11); } }
    k.slab(K::Ironwork, -l - .5f, l + .5f, .85f, 1.05f, -.2f, .2f, ink::iron, fAll); ladder(k, l - .5f, w + .1f, .8f, y1, ink::iron);
    h.solid(-l, l, 0, y1 + .2f, -w, w, Surface::Metal);
}

// Between two rows of docks: lorries backed up, fork lifts, pallets, one light on a pole.
void innerYard(Sheets& s, float x0, float x1, float z0, float z1, uint32_t seed) {
    const float mid = .5f * (z0 + z1); const bool wide = z1 - z0 > 14;
    for (float x = x0 + 9; x < x1 - 4; x += 21) {
        Hand h(s, Frame::facing(Vec3(x, 0, mid), Vec3(0, 0, rnd(seed) < .5f ? 1.0f : -1.0f)));
        const Vec3 cab = nystreet::carPaint(seed), body = rnd(seed) < .5f ? ink::white : ink::cream * .8f;
        const Firm& f = kFirms[dice(seed, kFirmCount)];
        // Nose out, tail an arm's length from the rubber; in the narrow yard they stand along it.
        if (wide) lorry(h.in(0, 0, .5f * (z1 - z0) - 6.9f, 2), rnd(seed) < .75f ? Load::Box : Load::Flat, cab, body, f.name);
        else if (rnd(seed) < .6f) lorry(h.in(0, 0, -.2f, 1), Load::Box, cab, body, f.name);
        if (rnd(seed) < .8f) forklift(h.in(6.2f, 0, wide ? pick(seed, -4, 3) : .8f, dice(seed, 4)), rnd(seed) < .5f ? ink::orange : ink::yellow,
            rnd(seed) < .5f ? .1f : 1.3f);
        const float px = -6.0f, pz = wide ? 2.5f : 0;
        pallets(h.kit, px, pz, 4 + dice(seed, 9), .1f); if (wide) { pallets(h.kit, px + 1.5f, pz + .3f, 2 + dice(seed, 7), -.15f);
            barrelDrum(h.kit, px - 1.2f, 0, pz, ink::blue);
        } h.solid(px - .7f, px + (wide ? 2.2f : .7f), 0, .9f, pz - .6f, pz + .7f, Surface::Wood);
        puddle(h.bits, pick(seed, -3, 3), pick(seed, -2, 2), pick(seed, .5f, 1.3f), seed, .06f);
    }
}
} // namespace

void stores(const Here& c, NyDetail& out) {
    Sheets s(out, .65f, .45f);
    for (const House& q : c.town.houses) {
        if (q.kind != Home::Shed) continue;
        const Front f(q);
        const Vec3 mid(.5f * (q.at.x0 + q.at.x1), 0, q.out.z > 0 ? q.at.z1 : q.at.z0);
        Hand h(s, Frame::facing(mid, q.out));
        uint32_t seed = seedAt(mid.x, mid.z, 31);
        streetSide(h, q, f.half, seed);
        roofs(h, q, f.half, f.deep);
        Hand r = h.in(0, 0, -f.deep, 2);
        const bool narrow = q.at.z0 > 1090 && q.at.z0 < 1160;
        dock(r, q, f.half, narrow ? 1.75f : 2.3f, seed);
    }
    innerYard(s, 1994, 2141, 1034, 1051, 71); innerYard(s, 2159, 2308.6f, 1034, 1051, 72); innerYard(s, 1994, 2141, 1119, 1128.6f, 73);
    innerYard(s, 2159, 2308.6f, 1119, 1128.6f, 74);
    spur(s, 1990, 2470, 1790.9f);
    static const struct { float x; Vec3 col; const char* line; int n; } vans[] = {
        { 2040, { .30f, .11f, .07f }, "MERIDIAN & SOUND", 40117 }, { 2053.8f, { .30f, .11f, .07f }, "MERIDIAN & SOUND", 40126 }, { 2136, {
                .38f, .30f, .10f }, "HARBOR BELT", 2208 }, { 2210, { .12f, .24f, .20f }, "GREAT INLAND", 77301 }, { 2223.8f, {
                .30f, .11f, .07f }, "MERIDIAN & SOUND", 40291 }, { 2340, { .16f, .22f, .30f }, "COLD LINE", 5150 }, { 2425, {
                .38f, .30f, .10f }, "HARBOR BELT", 2231 } };
    for (const auto& v : vans) goodsVan(Hand(s, Frame::facing(Vec3(v.x, 0, 1790.9f), Vec3(0, 0, 1))), v.col, v.line, v.n);
    place(out, NyUse::Work, Vec3(2084, 0, 1006.2f), "Dolan Moving: a load to deliver", PI, (int)JobKind::Parcels);
    place(out, NyUse::Look, Vec3(2210, 0, 1796), "Great Inland 77301. It has not moved since you were born");
    tankFarm(s);
    cementWorks(s);
    abutment(s);
}
}} // namespace pm::queenspart
