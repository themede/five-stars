// QueensFaithTemple.cpp - a temple of the southern Indian kind among wooden houses: a
// stepped and painted gate tower crowded with figures, a striped wall round a court with
// a gilded flagstaff, a pillared hall, three shrines and the small tower over the middle one.
//
// The figures are abstract on purpose: a robe, a head, a halo, a garland.
#include "QueensRepairKit.h"

namespace pm { namespace queenspart {
using namespace works;
namespace {
const Vec3 kGold(.66f, .45f, .09f), kGranites(.33f, .32f, .30f), kCreamy(.66f, .59f, .44f), kSaffron(.72f, .32f, .04f), kKumkum(.48f, .05f, .05f),
    kTeal(.09f, .38f, .38f), kBasalt(.06f, .06f, .065f);
const Vec3 kSilk[7] = { { .62f, .10f, .08f }, { .10f, .34f, .50f }, { .68f, .46f, .08f }, { .12f, .40f, .20f }, { .60f, .26f, .38f }, {
        .30f, .16f, .46f }, { .68f, .30f, .07f } };
const float kUpHall = .60f, kRoofHall = 5.6f, kStaffZ = -12.4f, kStaffHigh = 11.5f, kHallFront = -19.0f, kHallBack = -44.0f;

Hand axis(Sheets& s) {
    const Lot l = site(Site::Temple);
    return Hand(s, Frame::facing(Vec3(l.at.x0, 0, .5f * (l.at.z0 + l.at.z1) - 6.0f), l.out));
}
// Somebody in a niche: a plinth, a silk robe, a body, a head and its crown, a halo.
void icon(Pen& p, float x, float y, float z, float h, const Vec3& robe, const Vec3& skin) {
    p.turnedOn(K::Plaster, x, y, z, { { .17f * h, 0 }, { .13f * h, .34f * h }, { .08f * h, .50f * h }, { .14f * h, .70f * h }, { .04f * h,
                .77f * h } }, robe, 6);
    p.ball(K::Plaster, x, y + .82f * h, z + .01f * h, .065f * h, .075f * h, .065f * h, skin, 3, 6);
    p.turnedOn(K::Plaster, x, y + .86f * h, z, { { .075f * h, 0 }, { .05f * h, .08f * h }, { 0, .17f * h } }, kGold, 5);
    for (float s : { -1.0f, 1.0f }) p.pipe(p.of(K::Plaster), Vec3(x + s * .12f * h, y + .66f * h, z),
        Vec3(x + s * .20f * h, y + .48f * h, z + .07f * h), .03f * h, .02f * h, skin, 3);
}
void garland(Pen& p, const Vec3& a, const Vec3& b, float sag, const Vec3& c0 = kSaffron, const Vec3& c1 = Vec3(.72f, .58f, .10f)) {
    const int n = std::max(6, (int)(length(b - a) / .32f));
    auto at = [&](int i) { const float t = (float)i / (float)n; return lerp(a, b, t) - Vec3(0, sag * 4 * t * (1 - t), 0); };
    for (int i = 0; i < n; ++i) p.pipe(p.of(K::Plaster), at(i), at(i + 1), .055f, .055f, i & 1 ? c0 : c1, 5);
}
// Rice flour on the ground: a closed line that goes in and out as many times as it has petals.
void kolam(Pen& p, float x, float z, float r, int petals, float deep, const Vec3& col, float y) {
    const int n = petals * 10;
    auto at = [&](int i, float w) { const float a = TWO_PI * (float)i / (float)n, q = r * (1 + deep * std::sin((float)petals * a)) + w;
        return Vec3(x + q * std::cos(a), y, z + q * std::sin(a)); };
    for (int i = 0; i < n; ++i) p.sheet(p.of(K::Plaster), Vec3(0, 1, 0), at(i, -.022f), at(i + 1, -.022f), at(i + 1, .022f), at(i, .022f), col);
}
void finial(Pen& p, float x, float y, float z, float h) {
    p.turnedOn(K::Metal, x, y, z, { { .16f * h, 0 }, { .10f * h, .10f * h }, { .26f * h, .30f * h }, { .24f * h, .46f * h }, { .08f * h,
                .56f * h }, { .12f * h, .64f * h }, { 0, h } }, kGold, 8);
}
// A deep eave whose lip curls down, as over every storey of such a tower.
void eave(Pen& p, float hx, float hz, float y, float out, const Vec3& col) {
    p.slab(K::Plaster, -hx - out, hx + out, y, y + .12f, -hz - out, hz + out, col, fAll);
    p.slab(K::Plaster, -hx - .5f * out, hx + .5f * out, y + .12f, y + .28f, -hz - .5f * out, hz + .5f * out, col * .85f);
}
// Storeys of a tower, each a step in from the last, with niches along its four sides.
float storeys(Pen& big, Pen& fine, float hx, float hz, float y, int n, float stepX, float stepZ, float high, uint32_t seed, bool gate) {
    static const Vec3 walls[5] = { { .58f, .50f, .36f }, { .14f, .40f, .42f }, { .60f, .36f, .26f }, { .20f, .36f, .50f }, { .60f, .50f, .28f } };
    for (int i = 0; i < n; ++i) {
        const float h = high * (1 - .08f * (float)i);
        big.slab(K::Plaster, -hx, hx, y, y + h, -hz, hz, walls[(size_t)((i + (int)(seed % 5)) % 5)], fSides);
        eave(big, hx, hz, y + h - .2f, .34f, i & 1 ? kCreamy : Vec3(.62f, .40f, .30f));
        for (int k = 0; k < 4; ++k) {
            Pen q = fine.in(0, 0, 0, k);
            const float w = k & 1 ? hz : hx, d = k & 1 ? hx : hz;
            const int m = std::max(2, (int)(2 * w / 1.15f));
            const bool door = gate && !(k & 1);
            if (door) {
                q.slab(K::Plaster, -.62f, .62f, y, y + .82f * h, d, d + .16f, kCreamy);
                q.face(q.of(K::Moulded), -.36f, .36f, y + .1f, y + .68f * h, d + .17f, ink::black);
                for (float s : { -1.0f, 1.0f }) icon(q, s * .82f, y + .05f, d + .24f, .78f * h, kSilk[(size_t)((i + (s > 0)) % 7)],
                    Vec3(.12f, .30f, .40f));
            }
            for (int j = 0; j < m; ++j) {
                const float x = w * (-1 + (2 * (float)j + 1) / (float)m);
                if (door && std::fabs(x) < 1.35f) continue;
                q.slab(K::Plaster, x - .40f, x + .40f, y, y + .10f, d, d + .32f, kCreamy);
                for (float s : { -.40f, .32f }) q.slab(K::Plaster, x + s, x + s + .08f, y + .1f, y + .70f * h, d, d + .12f,
                    kSilk[(size_t)dice(seed, 7)], fR | fL | fF);
                q.turnedOn(K::Plaster, x, y + .70f * h, d + .02f, { { .46f, 0 }, { .40f, .14f }, { 0, .34f } }, kSilk[(size_t)dice(seed, 7)], 6);
                static const Vec3 skins[4] = { { .10f, .34f, .44f }, { .52f, .34f, .20f }, { .58f, .44f, .30f }, { .14f, .40f, .24f } };
                icon(q, x, y + .10f, d + .17f, .62f * h, kSilk[(size_t)dice(seed, 7)], skins[(size_t)dice(seed, 4)]);
            }
            for (float s : { -1.0f, 1.0f }) if (!(k & 1)) finial(q, s * (hx + .1f), y + h + .05f, d + .05f, .55f);
        }
        y += h; hx -= stepX; hz -= stepZ;
    }
    return y;
}

void gate(Hand& h) {
    Hand t = h.in(0, 0, -5.2f);
    const float hx = 5.6f, hz = 3.4f, way = 1.7f, high = 6.0f;
    for (float s : { -1.0f, 1.0f }) {
        const float a = s > 0 ? way : -hx, b = s > 0 ? hx : -way;
        t.bulk.slab(K::Granite, a, b, 0, high, -hz, hz, kGranites, fSides); t.solid(a, b, 0, high, -hz, hz);
        for (float y : { .25f, .8f, 4.6f }) t.trim.slab(K::Granite, a - .08f, b + .08f, y, y + .22f, -hz - .08f, hz + .08f, kGranites * 1.15f, fAll);
        // Carved into the stone each side: pilasters, a doorkeeper, a niche with a lamp.
        for (float q : { 1.0f, -1.0f }) {
            Pen f = t.trim.in(0, 0, 0, q > 0 ? 0 : 2);
            for (float x : { 2.0f, 2.9f, 4.35f, 5.25f }) {
                f.slab(K::Granite, s * x - .12f, s * x + .12f, 1.02f, 4.6f, hz, hz + .14f, kGranites * 1.2f, fR | fL | fF);
                f.slab(K::Granite, s * x - .24f, s * x + .24f, 4.2f, 4.6f, hz, hz + .22f, kGranites * 1.25f, fAll & ~fB); }
            f.slab(K::Granite, s * 3.62f - .5f, s * 3.62f + .5f, 1.02f, 1.25f, hz, hz + .5f, kGranites * 1.2f);
            icon(f, s * 3.62f, 1.25f, hz + .26f, 2.7f, kGranites * 1.35f, kGranites * 1.5f);
        }
        t.trim.sheet(t.trim.of(K::Wood), Vec3(-s, 0, 0), Vec3(s * (way - .1f), .02f, -3.2f), Vec3(s * (way - .1f), .02f, -1.55f),
            Vec3(s * (way - .1f), 4.1f, -1.55f), Vec3(s * (way - .1f), 4.1f, -3.2f), Vec3(.30f, .17f, .08f));
        for (int i = 0; i < 24; ++i) { const float u = -3.0f + .41f * (float)(i % 4), v = .5f + .6f * (float)(i / 4);
            t.kit.ball(K::GoldLeaf, s * (way - .1f), v, u, .05f, .05f, .05f, kGold, 3, 5); }
        // Plantain stems tied to the door posts, as for a wedding or a feast.
        t.kit.pipe(K::Grass, Vec3(s * (way + .25f), 0, hz + .35f), Vec3(s * (way + .15f), 2.9f, hz + .30f), .09f, Vec3(.46f, .58f, .30f), 6);
        for (int i = 0; i < 6; ++i) {
            const float a0 = TWO_PI * (float)i / 6.0f;
            const Vec3 root(s * (way + .15f), 2.8f, hz + .3f), tip = root + Vec3(std::cos(a0) * .9f, .5f, std::sin(a0) * .55f + .2f),
                side(-std::sin(a0) * .17f, 0, std::cos(a0) * .17f);
            t.kit.sheet(t.kit.of(K::Grass), Vec3(0, 1, 0), root - side * .3f, root + side * .3f, tip + side, tip - side, Vec3(.40f, .62f, .26f),
                true);
        }
    }
    t.bulk.slab(K::Granite, -way, way, 4.2f, high, -hz, hz, kGranites, fF | fB | fU); t.solid(-way, way, 4.2f, high, -hz, hz);
    eave(t.bulk, hx, hz, high - .15f, .55f, kGranites * 1.2f);
    // Solid as far as a hand could reach from a neighbour's roof.
    for (int i = 0; i < 3; ++i) t.solid(-hx + 1.3f * (float)i, hx - 1.3f * (float)i, high + 4 * (float)i, high + 4 + 4 * (float)i,
        -hz + .7f * (float)i, hz - .7f * (float)i);
    const float top = storeys(t.bulk, t.bulk, 5.0f, 2.95f, high + .1f, 5, .72f, .42f, 2.75f, 0x7E31u, true);
    // A wagon roof with a sun face at either end and a row of gilded pots on its back.
    Pen& p = t.bulk;
    const float w = 2.0f, d = 1.15f;
    const int n = 10;
    for (int i = 0; i < n; ++i) {
        const float a = PI * (float)i / (float)n, e = PI * (float)(i + 1) / (float)n;
        p.sheet(p.of(K::Plaster), Vec3(0, std::sin(a) + std::sin(e), -std::cos(a) - std::cos(e)),
            Vec3(-w, top + 1.9f * std::sin(a), -d * std::cos(a)), Vec3(w, top + 1.9f * std::sin(a), -d * std::cos(a)),
                Vec3(w, top + 1.9f * std::sin(e), -d * std::cos(e)), Vec3(-w, top + 1.9f * std::sin(e), -d * std::cos(e)),
                    i & 1 ? kTeal : Vec3(.60f, .28f, .14f));
    }
    for (float s : { -1.0f, 1.0f }) {
        p.disc(p.of(K::Plaster), Vec3(s * (w + .02f), top + .75f, 0), Vec3(s, 0, 0), 1.45f, kSaffron, 16);
        p.disc(p.of(K::Plaster), Vec3(s * (w + .05f), top + .75f, 0), Vec3(s, 0, 0), 1.05f, kKumkum, 14);
        p.disc(p.of(K::GoldLeaf), Vec3(s * (w + .08f), top + .75f, 0), Vec3(s, 0, 0), .6f, kGold, 12);
    }
    for (int i = 0; i < 5; ++i) finial(p, -1.6f + .8f * (float)i, top + 1.82f, 0, 1.25f);
    // Mango leaves and marigolds over the way in, strings of bulbs down from the top.
    for (float z : { hz + .2f, -hz - .2f }) { garland(t.kit, Vec3(-way - .1f, 4.35f, z), Vec3(0, 4.35f, z), .5f);
        garland(t.kit, Vec3(0, 4.35f, z), Vec3(way + .1f, 4.35f, z), .5f); }
    for (float s : { -1.0f, 1.0f }) bulbs(t.trim, Vec3(s * 1.9f, top + .2f, 1.3f), Vec3(s * 6.0f, 6.4f, 3.9f), .5f,
        s > 0 ? Vec3(1, .55f, .12f) : Vec3(.25f, 1, .4f));
    t.trim.slab(K::Wood, -2.6f, 2.6f, 4.95f, 5.6f, hz + .1f, hz + .22f, kKumkum, fAll);
    letters(t.trim, "TEMPLE OF THE THOUSAND LAMPS", 0, 5.27f, hz + .24f, .34f, 4.9f, Vec3(.72f, .58f, .16f), .2f);
    h.street(0, 4.0f, -5.2f, kWarm, 150, 12);
}

void wallRound(Hand& h, float a, float b) {
    auto run = [](Hand q, float x0, float x1) {
        const int n = std::max(2, (int)std::lround((x1 - x0) / .62f));
        const float w = (x1 - x0) / (float)n, high = 2.7f;
        for (int i = 0; i < n; ++i) for (float s : { 1.0f, -1.0f }) q.trim.face(q.trim.of(K::Plaster), x0 + w * (float)i, x0 + w * (float)(i + 1),
            0, high, s * .16f, i & 1 ? Vec3(.50f, .10f, .07f) : Vec3(.66f, .64f, .58f), s);
        q.trim.slab(K::Plaster, x0, x1, high, high + .16f, -.26f, .26f, kCreamy, fAll);
        q.trim.slab(K::Plaster, x0, x1, high + .16f, high + .32f, -.12f, .12f, kCreamy * .85f);
        q.trim.slab(K::Plaster, x0, x0 + .03f, 0, high, -.16f, .16f, kCreamy, fL);
        q.trim.slab(K::Plaster, x1 - .03f, x1, 0, high, -.16f, .16f, kCreamy, fR);
        q.solid(x0, x1, 0, high + .3f, -.16f, .16f);
    };
    run(h.in(0, 0, -5.2f), a, -5.6f); run(h.in(0, 0, -5.2f), 5.6f, b);
    run(h.in(a + .3f, 0, 0, 1), 5.0f, 48.5f); run(h.in(b - .3f, 0, 0, 1), 5.0f, 48.5f);
    run(h.in(0, 0, -48.5f), a, b);
    // Small painted beasts lie along the top of the front wall.
    for (float x : { a + 2.5f, a + 8.5f, a + 14.5f, 10.0f, 17.0f, 24.0f, 31.0f, b - 2.5f }) {
        Pen q = h.trim.in(x, 3.02f, -5.2f);
        q.ball(K::Moulded, 0, .32f, 0, .62f, .30f, .24f, ink::white * .85f, 4, 8);
        q.ball(K::Moulded, .62f, .60f, 0, .22f, .24f, .19f, ink::white * .85f, 4, 7);
        for (float s : { -.12f, .12f }) q.pipe(q.of(K::Plaster), Vec3(.60f, .78f, s), Vec3(.68f, 1.02f, s * 1.5f), .035f, .01f, kGold, 4);
        q.turnedOn(K::Moulded, .02f, .5f, 0, { { .16f, 0 }, { .10f, .16f }, { 0, .2f } }, ink::white * .85f, 6);
        q.turnedOn(K::Plaster, .45f, .38f, 0, { { .20f, 0 }, { .24f, .06f }, { .19f, .14f } }, kKumkum, 7);
    }
}

void pillar(Hand& h, float x, float z, int look) {
    Pen q = h.kit.in(x, kUpHall, z);
    const Vec3 c = kGranites * 1.2f, bright = kSilk[(size_t)(look % 7)];
    q.slab(K::Stone, -.40f, .40f, 0, .9f, -.40f, .40f, c); q.slab(K::Plaster, -.42f, .42f, .9f, 1.0f, -.42f, .42f, bright, fAll);
    q.turnedOn(K::Stone, 0, 1.0f, 0, { { .30f, 0 }, { .27f, .7f }, { .33f, .8f }, { .27f, .9f }, { .27f, 1.9f }, { .36f, 2.05f }, { .44f, 2.3f } },
        c, 8);
    q.slab(K::Stone, -.46f, .46f, 3.3f, 3.6f, -.46f, .46f, c, fAll);
    q.slab(K::Plaster, -.95f, .95f, 3.6f, 3.9f, -.24f, .24f, bright, fAll);
    q.slab(K::Plaster, -.24f, .24f, 3.6f, 3.9f, -.95f, .95f, bright * .9f, fAll);
    q.solid(-.38f, .38f, 0, 4.4f, -.38f, .38f);
}

void shrine(Hand h, float half, const char* name, const Vec3& silk, bool great) {
    // Stands with its back to the hall's: a little house of black stone with somebody in it.
    Pen &t = h.trim, &k = h.kit;
    const float d = 4.6f, high = 3.9f, door = great ? .95f : .80f;
    const Coat stone{ K::Stone, kBasalt * 2.6f }, in{ K::Stone, kBasalt * 1.6f };
    wallAt(t, -half, half, 0, high, d - .4f, d, { { -door, door, 0, 2.55f } }, stone, in);
    for (float s : { -1.0f, 1.0f }) flank(t, s, s * half, -d + .4f, 0, 0, high, .35f, {}, stone, in);
    t.slab(K::Granite, -half - .2f, half + .2f, high, high + .3f, 0, d + .2f, kGranites * 1.2f, fAll);
    h.solid(-half, half, high, high + .3f, 0, d);
    for (float s : { -1.0f, 1.0f }) {
        t.slab(K::GoldLeaf, s * (door + .10f) - .12f, s * (door + .10f) + .12f, 0, 2.7f, d, d + .08f, kGold, fAll & ~fB);
        t.turnedOn(K::Stone, s * (half - .3f), 0, d + .22f, { { .26f, 0 }, { .16f, .3f }, { .15f, 2.7f }, { .30f, 3.1f }, { .30f, 3.8f } },
            kGranites * 1.3f, 8);
        icon(k, s * (door + .48f), .3f, d + .18f, 1.7f, kGold, kGold);
        k.slab(K::Granite, s * (door + .48f) - .25f, s * (door + .48f) + .25f, 0, .3f, d, d + .42f, kGranites);
        // Lamps on chains and one that stands, five wicks each.
        for (float a : { .55f, 1.0f }) {
            k.pipe(K::GoldLeaf, Vec3(s * a * door, 2.5f, d + .35f), Vec3(s * a * door, high + .1f, d + .35f), .008f, kGold, 3);
            k.turnedOn(K::GoldLeaf, s * a * door, 2.38f, d + .35f, { { 0, 0 }, { .09f, .05f }, { .11f, .12f } }, kGold, 7);
            nymesh::ball(k.glow(), k.at(Vec3(s * a * door, 2.53f, d + .35f)), Vec3(.025f, .05f, .025f), Vec3(1, .66f, .24f), 3, 4);
        }
        k.turnedOn(K::Metal, s * (half - .15f), 0, d + 1.0f, { { .20f, 0 }, { .05f, .08f }, { .035f, .6f }, { .07f, .66f }, { .035f, .72f },
                { .035f, 1.1f }, { .17f, 1.18f }, { .17f, 1.22f }, { .02f, 1.24f }, { .03f, 1.42f }, { 0, 1.5f } }, kGold, 9);
        for (int i = 0; i < 5; ++i) { const float a = TWO_PI * (float)i / 5.0f;
            nymesh::ball(k.glow(), k.at(Vec3(s * (half - .15f) + .14f * std::cos(a), 1.27f, d + 1.0f + .14f * std::sin(a))),
                Vec3(.018f, .04f, .018f), Vec3(1, .66f, .24f), 3, 4); }
    }
    t.slab(K::GoldLeaf, -door - .22f, door + .22f, 2.55f, 2.85f, d, d + .10f, kGold, fAll & ~fB);
    letters(k, name, 0, 3.22f, d + .02f, .22f, 2 * half - .5f, kGold, .2f);
    garland(k, Vec3(-door - .1f, 2.75f, d + .15f), Vec3(door + .1f, 2.75f, d + .15f), .42f);
    // The one who lives here: dark stone under silk, marigolds and gold, an arch of flame behind.
    const float big = great ? 1.9f : 1.45f;
    k.slab(K::Stone, -.8f, .8f, 0, .75f, .6f, 2.0f, kBasalt * 1.8f); k.slab(K::Plaster, -.82f, .82f, .45f, .62f, .6f, 2.02f, silk, fAll & ~fB);
    icon(k, 0, .75f, 1.25f, big, silk, kBasalt * 1.4f);
    for (float s : { -1.0f, 1.0f }) garland(k, Vec3(s * .13f * big, .75f + .74f * big, 1.42f), Vec3(0, .75f + .30f * big, 1.62f), -.05f, kSaffron,
        ink::white);
    for (int i = 0; i < 11; ++i) {
        const float a = PI * ((float)i / 10.0f), r = .52f * big; const Vec3 c(-r * std::cos(a), .75f + .45f * big + r * 1.1f * std::sin(a), .95f);
        k.ball(K::GoldLeaf, c.x, c.y, c.z, .06f * big, .09f * big, .03f, kGold, 3, 5);
    }
    h.solid(-.8f, .8f, 0, 2.6f, .6f, 2.0f);
    h.lamp(0, 3.4f, 2.7f, Vec3(1, .70f, .36f), great ? 90.0f : 55.0f, 7);
    nymesh::ball(k.glow(), k.at(Vec3(0, 3.7f, 2.7f)), Vec3(.07f, .08f, .07f), kWarm, 4, 6);
    // A rail to queue at, a tray, a box for alms.
    for (float s : { -1.0f, 1.0f }) {
        k.pipe(K::Chrome, Vec3(s * (door + .2f), .85f, d + 1.6f), Vec3(s * (door + .2f), .85f, d + 3.2f), .03f, ink::chrome, 6);
        for (float z : { d + 1.6f, d + 3.2f }) k.pipe(K::Chrome, Vec3(s * (door + .2f), 0, z), Vec3(s * (door + .2f), .85f, z), .03f, ink::chrome,
            6); }
    if (great) { k.slab(K::Chrome, 1.6f, 2.1f, 0, .95f, d + 1.7f, d + 2.2f, ink::chrome);
        h.solid(1.6f, 2.1f, 0, .95f, d + 1.7f, d + 2.2f, Surface::Metal); }
}

void hall(Hand& h) {
    const float hx = 11.0f, y = kUpHall;
    Pen &p = h.bulk, &t = h.trim, &k = h.kit;
    p.slab(K::Granite, -hx, hx, 0, y, kHallBack, kHallFront, kGranites * 1.1f, fSides); h.solid(-hx, hx, 0, y, kHallBack, kHallFront);
    chequer(t, K::Stone, -hx, hx, kHallBack, kHallFront, y, 1.25f, Vec3(.36f, .35f, .33f), Vec3(.27f, .26f, .25f));
    t.floor(K::Plaster, -.9f, .9f, -36.0f, -20.2f, y + .012f, kKumkum);
    stepsIn(h, t, -3.4f, 3.4f, kHallFront + 1.36f, 0, .15f, .34f, 4, K::Granite, kGranites * 1.3f);
    for (float s : { -1.0f, 1.0f }) {                             // a beast on each cheek of the stair
        t.slab(K::Granite, s * 3.75f - .33f, s * 3.75f + .33f, 0, .75f, kHallFront, kHallFront + 1.5f, kGranites * 1.2f);
        h.solid(s * 3.75f - .33f, s * 3.75f + .33f, 0, 1.4f, kHallFront, kHallFront + 1.5f);
        t.ball(K::Granite, s * 3.75f, 1.05f, kHallFront + .6f, .26f, .30f, .5f, kGranites * 1.4f, 5, 8);
        t.ball(K::Granite, s * 3.75f, 1.42f, kHallFront + 1.12f, .22f, .25f, .23f, kGranites * 1.5f, 5, 8);
        t.pipe(t.of(K::Granite), Vec3(s * 3.75f, 1.35f, kHallFront + 1.3f), Vec3(s * 3.75f, .85f, kHallFront + 1.5f), .10f, .05f, kGranites * 1.4f,
            6);
        const std::vector<Way> grille{ { 28.6f, 30.4f, 1.6f, 3.9f }, { 32.4f, 34.2f, 1.6f, 3.9f } };
        flank(p, s, s * hx, 27, 44, y, kRoofHall, .35f, grille, { K::Plaster, kCreamy }, { K::Plaster, Vec3(.58f, .42f, .20f) });
        Pen q = beside(t, s, s * hx);
        for (Way w : grille) { const float a = s > 0 ? w.a : -w.b;
            for (int i = 0; i < 6; ++i) {
                q.slab(K::Granite, a + .3f * (float)i + .1f, a + .3f * (float)i + .2f, w.y0, w.y1, -.22f, -.12f, kGranites * 1.3f, fSides);
                q.slab(K::Granite, a, a + 1.8f, w.y0 + .38f * (float)i + .15f, w.y0 + .38f * (float)i + .24f, -.21f, -.13f, kGranites * 1.3f, fAll);
            } }
        t.slab(K::Granite, s * 10.75f - .2f, s * 10.75f + .2f, y, y + .75f, -27, kHallFront, kGranites * 1.25f);
        h.solid(s * 10.75f - .2f, s * 10.75f + .2f, y, y + .75f, -27, kHallFront);
        for (float z : { -19.45f, -23.2f }) pillar(h, s * 10.55f, z, (int)(-z));
        t.slab(K::Granite, s > 0 ? 3.4f : -10.55f, s > 0 ? 10.55f : -3.4f, y, y + .75f, kHallFront - .4f, kHallFront, kGranites * 1.25f);
        h.solid(s > 0 ? 3.4f : -10.55f, s > 0 ? 10.55f : -3.4f, y, y + .75f, kHallFront - .4f, kHallFront);
    }
    wallAt(p, -hx, hx, y, kRoofHall, kHallBack, kHallBack + .35f, {}, { K::Plaster, Vec3(.58f, .42f, .20f) }, { K::Plaster, kCreamy });
    // Pillars in four rows; the middle way between them is the widest.
    int look = 0;
    for (int i = 0; i < 4; ++i) for (float x : { -6.6f, -2.5f, 2.5f, 6.6f }) pillar(h, x, -21.0f - 4.3f * (float)i, look++);
    for (int i = 0; i < 4; ++i) {
        const float z = -21.0f - 4.3f * (float)i;
        garland(k, Vec3(-2.3f, 4.2f, z), Vec3(2.3f, 4.2f, z), .55f, i & 1 ? ink::white : kSaffron);
        if (i < 3) for (float s : { -1.0f, 1.0f }) garland(k, Vec3(s * 2.5f, 4.2f, z - .4f), Vec3(s * 2.5f, 4.2f, z - 3.9f), .5f);
        t.slab(K::Plaster, -hx + .35f, hx - .35f, kRoofHall - .55f, kRoofHall - .06f, z - .24f, z + .24f, Vec3(.58f, .30f, .10f), fF | fB | fU);
    }
    // The ceiling: rings of colour, a lotus in the middle of each bay.
    p.floor(K::Plaster, -hx + .35f, hx - .35f, kHallBack + .35f, kHallFront - .1f, kRoofHall - .03f, Vec3(.10f, .22f, .34f), true);
    for (int i = 0; i < 4; ++i) for (int j = -1; j < 2; ++j) {
        const float z = -23.15f - 4.3f * (float)i, x = 4.55f * (float)j;
        for (int r = 0; r < 4; ++r) t.disc(t.of(K::Plaster), Vec3(x, kRoofHall - .05f - .012f * (float)r, z), Vec3(0, -1, 0),
            1.6f - .4f * (float)r, r == 0 ? kKumkum : r == 1 ? kGold : r == 2 ? ink::white : kSaffron, 14);
    }
    // The roof: a deep eave, a parapet of little shrines, the tower over the middle one.
    p.slab(K::Plaster, -hx - 1.1f, hx + 1.1f, kRoofHall, kRoofHall + .35f, kHallBack, kHallFront + 1.1f, kCreamy, fAll);
    h.solid(-hx - 1, hx + 1, kRoofHall, kRoofHall + .5f, kHallBack, kHallFront + 1);
    p.slab(K::Plaster, -hx, hx, kRoofHall + .35f, kRoofHall + .9f, kHallBack, kHallFront, Vec3(.58f, .36f, .26f));
    for (int k4 = 0; k4 < 4; ++k4) {
        Pen q = t.in(0, kRoofHall + .9f, .5f * (kHallBack + kHallFront), k4);
        const float w = k4 & 1 ? 12.5f : hx, d = (k4 & 1 ? hx : 12.5f) - .55f;
        for (int i = 0; i < 7; ++i) {
            const float x = (w - .6f) * (-1 + 2 * (float)i / 6.0f);
            q.slab(K::Plaster, x - .55f, x + .55f, 0, .75f, d - .45f, d + .45f, kSilk[(size_t)((i + k4) % 7)] * 1.05f);
            q.face(q.of(K::Plaster), x - .25f, x + .25f, .08f, .62f, d + .46f, kGold);
            q.turnedOn(K::Plaster, x, .75f, d, { { .72f, 0 }, { .60f, .25f }, { .2f, .55f }, { .1f, .7f }, { 0, .95f } }, kCreamy, 6);
        }
    }
    // Two of them and a board on the front: letters a metre high would be too much.
    letters(t, "MAY EVERY HOUSE HAVE A LIGHT IN IT", 0, kRoofHall + .62f, kHallFront + .03f, .30f, 12, kKumkum, .2f);
    Hand v = h.in(0, 0, -40.4f);
    v.bulk.slab(K::Plaster, -3.2f, 3.2f, kRoofHall + .9f, kRoofHall + 2.2f, -3.0f, 3.0f, Vec3(.58f, .50f, .36f), fSides);
    v.solid(-3.2f, 3.2f, kRoofHall, kRoofHall + 6.5f, -3.0f, 3.0f);
    const float top = storeys(v.bulk, v.bulk, 2.9f, 2.7f, kRoofHall + 2.2f, 3, .62f, .56f, 1.9f, 0x3A11u, false);
    v.bulk.turnedOn(K::GoldLeaf, 0, top, 0, { { 1.25f, 0 }, { 1.7f, .35f }, { 1.65f, .9f }, { 1.05f, 1.75f }, { .3f, 2.1f }, { 0, 2.15f } }, kGold,
        14);
    finial(v.bulk, 0, top + 2.05f, 0, 1.5f);
    shrine(h.in(0, y, kHallBack + .35f), 2.5f, "THE MOTHER OF LAMPS", kKumkum * 1.3f, true);
    shrine(h.in(-7.0f, y, kHallBack + .35f), 1.9f, "WHO OPENS THE WAY", kSaffron, false);
    shrine(h.in(7.0f, y, kHallBack + .35f), 1.9f, "WHO KEEPS THE RIVER", kTeal, false);
    h.room(-hx, hx, y, kRoofHall, kHallBack, kHallFront, "Pillared hall", .34f, .4f);
    for (const Vec3& l : { Vec3(0, 4.9f, -23.1f), Vec3(-5, 4.9f, -31.5f), Vec3(5, 4.9f, -31.5f) }) {
        k.turnedOn(K::GoldLeaf, l.x, l.y - .5f, l.z, { { .05f, 0 }, { .34f, .08f }, { .36f, .14f }, { .1f, .2f }, { .02f, .65f } }, kGold, 10);
        for (int i = 0; i < 7; ++i) { const float a = TWO_PI * (float)i / 7.0f;
            nymesh::ball(k.glow(), h.at(l.x + .33f * std::cos(a), l.y - .32f, l.z + .33f * std::sin(a)), Vec3(.03f, .06f, .03f), kWarm, 3, 5); }
        h.lamp(l.x, l.y - .7f, l.z, kWarm, 130, 14);
    }
    // Mats where people sit, a drum and a harmonium for the evening singing.
    for (int i = 0; i < 6; ++i) { const float x = (i % 3 - 1) * .9f + (i < 3 ? -4.6f : 4.6f), z = -24.6f - .5f * (float)(i % 2);
        h.bits.floor(K::Plaster, x - .38f, x + .38f, z - .55f, z + .55f, y + .02f, kSilk[i % 7] * .8f); }
    k.slab(K::Wood, 8.0f, 9.0f, y, y + .32f, -29.6f, -29.0f, Vec3(.30f, .13f, .06f));
    for (int i = 0; i < 8; ++i) h.bits.slab(K::Plaster, 8.06f + .11f * (float)i, 8.15f + .11f * (float)i, y + .32f, y + .345f, -29.2f, -29.02f,
        ink::white);
    k.pipe(K::Wood, Vec3(8.1f, y + .24f, -30.6f), Vec3(9.1f, y + .24f, -30.6f), .22f, Vec3(.30f, .14f, .06f), 9);
    for (float s : { 8.1f, 9.1f }) k.disc(k.of(K::Plaster), Vec3(s, y + .24f, -30.6f), Vec3(s > 8.5f ? 1.0f : -1.0f, 0, 0), .22f, kCreamy, 9);
    h.seat(4.6f, y, -24.6f, 0, -1, "Sit on a mat"); h.seat(-4.6f, y, -24.6f, 0, -1, "Sit on a mat");
    h.look(0, y, -35.0f, "The mother of lamps. One flame lights the next");
}

void court(Hand& h, float a, float b) {
    Pen &t = h.trim, &k = h.kit;
    chequer(t, K::Stone, a, b, -48.4f, -.05f, .035f, 2.9f, Vec3(.44f, .41f, .36f), Vec3(.40f, .37f, .33f));
    for (float z : { -.75f, -10.0f }) { kolam(h.kit, 0, z, z > -1 ? .40f : .85f, 8, .28f, ink::white, .055f);
        kolam(h.kit, 0, z, z > -1 ? .24f : .5f, 6, .3f, z > -1 ? ink::red : ink::yellow, .058f); }
    // The flagstaff, sheathed in brass, on an altar shaped like a lotus; the bull that faces the shrine.
    t.turnedOn(K::Stone, 0, 0, kStaffZ, { { 1.1f, 0 }, { 1.1f, .25f }, { .8f, .35f }, { .95f, .6f }, { .6f, .8f }, { .7f, 1.0f }, { 0, 1.0f } },
        kGranites * 1.2f, 10);
    std::vector<nymesh::Ring> staff;
    for (int i = 0; i < 12; ++i) { const float r = .19f - .008f * (float)i, y = 1.0f + .82f * (float)i; staff.push_back({ r, y });
        staff.push_back({ r, y + .66f }); staff.push_back({ r + .05f, y + .72f }); staff.push_back({ r + .05f, y + .78f }); }
    staff.push_back({ 0, kStaffHigh });
    h.bulk.turnedOn(K::GoldLeaf, 0, 0, kStaffZ, staff, kGold, 9);
    h.solid(-.8f, .8f, 0, .9f, kStaffZ - .8f, kStaffZ + .8f); h.solid(-.2f, .2f, .9f, kStaffHigh, kStaffZ - .2f, kStaffZ + .2f, Surface::Metal);
    Hand bull = h.in(-6.6f, 0, -14.2f);
    bull.trim.slab(K::Granite, -1.0f, 1.0f, 0, .7f, -1.5f, 1.5f, kGranites * 1.2f); bull.solid(-1.0f, 1.0f, 0, 1.9f, -1.5f, 1.5f);
    bull.trim.ball(K::Stone, 0, 1.12f, .15f, .55f, .48f, .95f, kBasalt * 2, 6, 10);
    bull.trim.ball(K::Stone, 0, 1.72f, -.85f, .30f, .32f, .36f, kBasalt * 2, 5, 9);
    bull.trim.ball(K::Stone, 0, 1.62f, .0f, .22f, .24f, .28f, kBasalt * 2, 4, 7);
    for (float s : { -1.0f, 1.0f }) {
        bull.trim.pipe(bull.trim.of(K::GoldLeaf), Vec3(s * .16f, 1.95f, -.8f), Vec3(s * .3f, 2.3f, -.85f), .05f, .012f, kGold, 5);
        bull.trim.ball(K::Stone, s * .42f, .82f, -.6f, .16f, .14f, .42f, kBasalt * 2, 4, 6);
        for (float z : { -1.35f, 1.35f }) bull.trim.turnedOn(K::Stone, s * 1.2f, 0, z, { { .16f, 0 }, { .11f, .2f }, { .10f, 2.4f }, { .24f,
                    2.75f } }, kGranites * 1.3f, 7); }
    garland(bull.kit, Vec3(-.36f, 1.75f, -.5f), Vec3(.36f, 1.75f, -.5f), .75f);
    eave(bull.trim, 1.35f, 1.5f, 2.75f, .3f, kCreamy);
    bull.trim.turnedOn(K::Plaster, 0, 3.0f, 0, { { 1.5f, 0 }, { 1.2f, .5f }, { .3f, 1.1f }, { 0, 1.2f } }, kTeal, 8);
    finial(bull.trim, 0, 4.1f, 0, .7f);
    // The bell's frame: rides.cpp hangs the bell in it.
    for (float s : { -1.0f, 1.0f }) {
        t.slab(K::Granite, 6.6f + s * 1.0f - .16f, 6.6f + s * 1.0f + .16f, 0, 3.3f, -14.36f, -14.04f, kGranites * 1.3f);
        h.solid(6.6f + s * 1.0f - .16f, 6.6f + s * 1.0f + .16f, 0, 3.3f, -14.36f, -14.04f); }
    t.slab(K::Granite, 5.2f, 8.0f, 3.3f, 3.6f, -14.4f, -14.0f, kGranites * 1.3f, fAll);
    t.turnedOn(K::Plaster, 6.6f, 3.6f, -14.2f, { { .8f, 0 }, { .5f, .35f }, { 0, .8f } }, kSaffron, 6);
    h.look(6.6f, 0, -12.9f, "The bell. Ring it once, and say why you came");
    // Shoes stay by the gate: racks each side, a bench, a tap.
    uint32_t seed = 0x51E5u;
    for (float s : { -1.0f, 1.0f }) {
        Hand r = h.in(s * 9.6f, 0, -6.0f, 2);
        r.kit.slab(K::Brushed, -1.9f, 1.9f, 0, 1.45f, -.36f, -.32f, ink::steel * .8f);
        for (int i = 0; i < 4; ++i) {
            r.kit.slab(K::Brushed, -1.9f, 1.9f, .12f + .4f * (float)i, .15f + .4f * (float)i, -.32f, .06f, ink::steel, fAll);
            for (int j = 0; j < 12; ++j) if (rnd(seed) < .7f) for (float q : { -.05f, .05f }) r.bits.ball(K::Plaster, -1.72f + .31f * (float)j + q,
                .19f + .4f * (float)i, -.13f, .04f, .045f, .12f, j % 4 == 0 ? ink::white : j % 3 ? ink::black * 2 : kSilk[j % 7], 3, 5);
        }
        for (float e : { -1.9f, 1.86f }) r.kit.slab(K::Brushed, e, e + .04f, 0, 1.45f, -.36f, .08f, ink::steel);
        r.solid(-1.9f, 1.9f, 0, 1.45f, -.36f, .08f, Surface::ThinMetal);
        board(r.kit, "SHOES HERE PLEASE", 0, 1.85f, -.34f, 2.4f, .34f, kKumkum, ink::cream);
    }
    h.look(9.6f, 0, -7.2f, "Shoes here please. Yours will still be here");
    t.slab(K::Granite, 13.0f, 15.6f, 0, .45f, -6.6f, -6.1f, kGranites * 1.3f); h.solid(13.0f, 15.6f, 0, .45f, -6.6f, -6.1f);
    h.seat(14.3f, 0, -7.0f, 0, -1, "Sit and undo your laces");
    // A tank with steps round it and lotuses in it.
    const float x0 = 17.5f, x1 = 31.5f, z0 = -25.0f, z1 = -12.0f;
    for (int i = 0; i < 3; ++i) {
        const float in = .5f * (float)i, y = .54f - .14f * (float)i;
        for (float s : { 0.0f, 1.0f }) {
            t.slab(K::Stone, x0 + in, x1 - in, 0, y, s > 0 ? z1 - in - .5f : z0 + in, s > 0 ? z1 - in : z0 + in + .5f,
                kGranites * (1.4f - .1f * (float)i));
            t.slab(K::Stone, s > 0 ? x1 - in - .5f : x0 + in, s > 0 ? x1 - in : x0 + in + .5f, 0, y, z0 + in + .5f, z1 - in - .5f,
                kGranites * (1.4f - .1f * (float)i), fR | fL | fT);
        }
    }
    h.solid(x0, x1, 0, .24f, z0, z1);
    for (float s : { 0.0f, 1.0f }) { h.solid(x0, x1, 0, .54f, s > 0 ? z1 - .5f : z0, s > 0 ? z1 : z0 + .5f);
        h.solid(s > 0 ? x1 - .5f : x0, s > 0 ? x1 : x0 + .5f, 0, .54f, z0, z1); }
    t.floor(K::Metal, x0 + 1.5f, x1 - 1.5f, z0 + 1.5f, z1 - 1.5f, .17f, Vec3(.06f, .15f, .14f));
    Dice g(733);
    for (int i = 0; i < 26; ++i) {
        const float x = g.in(x0 + 2, x1 - 2), z = g.in(z0 + 2, z1 - 2), r = g.in(.2f, .42f);
        if (std::fabs(x - 24.5f) < 1.3f && std::fabs(z + 18.5f) < 1.3f) continue;
        k.disc(k.of(K::Grass), Vec3(x, .19f + .002f * (float)(i % 9), z), Vec3(0, 1, 0), r, Vec3(.30f, .50f, .24f) * g.in(.8f, 1.2f), 9);
        if (g.chance(.5f)) k.turnedOn(K::Plaster, x, .21f, z, { { .05f, 0 }, { .17f, .12f }, { .10f, .15f }, { .10f, .22f }, { 0, .2f } },
            g.chance(.6f) ? ink::pink : ink::white, 7);
    }
    t.slab(K::Granite, 23.6f, 25.4f, 0, .8f, -19.4f, -17.6f, kGranites * 1.4f);
    for (float s : { -1.0f, 1.0f }) for (float q : { -1.0f, 1.0f }) t.turnedOn(K::Stone, 24.5f + .7f * s, .8f, -18.5f + .7f * q, { { .1f, 0 },
            { .08f, 1.5f }, { .16f, 1.7f } }, kGranites * 1.5f, 6);
    Pen isle = t.in(24.5f, 0, -18.5f); eave(isle, .8f, .8f, 2.5f, .25f, kCreamy);
    isle.turnedOn(K::Plaster, 0, 2.78f, 0, { { 1.0f, 0 }, { .7f, .5f }, { 0, 1.0f } }, kKumkum, 8); finial(isle, 0, 3.7f, 0, .6f);
    icon(isle, 0, .8f, 0, 1.3f, kGold, kGold); h.solid(23.6f, 25.4f, 0, 2.5f, -19.4f, -17.6f);
    h.look(24.5f, 0, -11.2f, "The lotus tank. Please do not feed the fish rice");
    // The canteen behind, with a hatch and tables: the best lunch on the avenue.
    Hand c = h.in(26.0f, 0, -34.5f);
    c.bulk.slab(K::Plaster, -9.5f, 9.5f, 0, 4.2f, -12.5f, 0, Vec3(.60f, .47f, .26f)); c.solid(-9.5f, 9.5f, 0, 4.2f, -12.5f, 0);
    c.bulk.slab(K::Plaster, -9.8f, 9.8f, 4.2f, 4.5f, -12.8f, .5f, kKumkum, fAll);
    c.trim.slab(K::Chrome, -4.2f, 1.8f, .95f, 1.05f, 0, .5f, ink::chrome, fAll); c.solid(-4.2f, 1.8f, 0, 1.05f, 0, .48f, Surface::Metal);
    c.trim.slab(K::Plaster, -4.2f, 1.8f, 0, .95f, 0, .3f, kTeal);
    c.trim.face(c.trim.glow(), -4.0f, 1.6f, 1.15f, 2.5f, .02f, Vec3(.72f, .54f, .30f));
    for (int i = 0; i < 6; ++i) c.kit.slab(K::Metal, -3.7f + .85f * (float)i, -3.2f + .85f * (float)i, 1.15f, 1.5f + .2f * (float)(i % 3), .025f,
        .06f, ink::steel, fAll & ~fB);
    c.trim.sheet(c.trim.of(K::Plaster), Vec3(0, 1, .4f), Vec3(-4.6f, 3.2f, .02f), Vec3(2.2f, 3.2f, .02f), Vec3(2.2f, 2.65f, 1.9f),
        Vec3(-4.6f, 2.65f, 1.9f), kSaffron, true);
    board(c.trim, "LOTUS CANTEEN", -1.2f, 3.65f, .02f, 5.2f, .62f, ink::cream, kKumkum);
    for (int i = 0; i < 4; ++i) {
        c.kit.slab(K::Moulded, 3.0f + .68f * (float)i, 3.6f + .68f * (float)i, 1.5f, 2.4f, .01f, .04f, ink::black * 2, fAll & ~fB);
        letters(c.kit, kingspart::word({ "DOSA", "IDLI", "VADA", "COFFEE" }, i), 3.3f + .68f * (float)i, 2.2f, .05f, .13f, .5f, ink::yellow);
        for (int q = 0; q < 5; ++q) c.kit.face(c.kit.of(K::Plaster), 3.07f + .68f * (float)i, 3.4f + .68f * (float)i, 1.58f + .09f * (float)q,
            1.6f + .09f * (float)q, .045f, ink::white); }
    place(h.s.out, NyUse::Shop, c.at(-1.2f, 0, 1.2f), "Lotus Canteen", c.yaw(0, -1), (int)ShopKind::Diner);
    c.street(-1.2f, 2.9f, 1.0f, kWarm, 90, 9);
    for (int i = 0; i < 3; ++i) { Hand q = c.in(-5.4f + 5.2f * (float)i, 0, 4.4f); nyshop::table(q.kit, .9f, .4f, .74f, ink::steel, false);
        for (float s : { -1.0f, 1.0f }) { q.kit.slab(K::Wood, -.9f, .9f, .42f, .46f, s * .8f - .14f, s * .8f + .14f, ink::oak, fAll);
            for (float e : { -.7f, .7f }) q.kit.slab(K::Wood, e - .04f, e + .04f, 0, .42f, s * .8f - .1f, s * .8f + .1f, ink::oak * .7f);
        } q.solid(-.9f, .9f, 0, .46f, .66f, .94f, Surface::Wood);
        for (float e : { -.5f, .4f }) q.bits.disc(q.bits.of(K::Grass), Vec3(e, .755f, .05f), Vec3(0, 1, 0), .16f, Vec3(.36f, .56f, .26f), 7); }
    c.seat(-5.4f, 0, 5.6f, 0, -1, "Sit down to lunch");
    // The great car that goes round the block one day a year, under its shed the rest.
    Hand r = h.in(-20.2f, 0, -30.0f);
    for (float s : { -1.0f, 1.0f }) for (float z : { -1.5f, 1.5f }) {
        r.trim.pipe(K::Wood, Vec3(s * 1.75f, 1.0f, z), Vec3(s * 2.15f, 1.0f, z), 1.0f, Vec3(.34f, .19f, .09f), 14);
        for (float q : { 1.75f, 2.15f }) r.trim.disc(r.trim.of(K::Wood), Vec3(s * q, 1.0f, z), Vec3(q > 2 ? s : -s, 0, 0), 1.0f,
            Vec3(.38f, .22f, .10f), 14); r.trim.disc(r.trim.of(K::GoldLeaf), Vec3(s * 2.17f, 1.0f, z), Vec3(s, 0, 0), .35f, kGold, 10); }
    for (int i = 0; i < 4; ++i) { const float w = 1.7f + .12f * (float)i;
        r.trim.slab(K::Wood, -w, w, 1.1f + .42f * (float)i, 1.44f + .42f * (float)i, -2.1f - .1f * (float)i, 2.1f + .1f * (float)i,
            i & 1 ? Vec3(.42f, .24f, .10f) : Vec3(.30f, .16f, .07f), fAll); }
    for (float s : { -1.0f, 1.0f }) for (float z : { -1.0f, 1.0f }) {
        r.trim.pipe(K::Wood, Vec3(s * 1.6f, 2.8f, z * 1.8f), Vec3(s * 1.6f, 5.0f, z * 1.8f), .08f, kKumkum, 6);
        icon(r.kit, s * 1.2f, 2.75f, z * 1.9f, 1.2f, kSilk[2], kGold); }
    r.trim.sheet(r.trim.of(K::Plaster), Vec3(0, .3f, 1), Vec3(-1.9f, 4.9f, 2.1f), Vec3(1.9f, 4.9f, 2.1f), Vec3(1.7f, 5.5f, 1.9f),
        Vec3(-1.7f, 5.5f, 1.9f), kSaffron, true);
    r.trim.turnedOn(K::Plaster, 0, 5.0f, 0, { { 2.6f, 0 }, { 2.1f, .7f }, { 1.9f, .8f }, { 1.4f, 1.7f }, { 1.2f, 1.8f }, { .5f, 2.8f }, { 0,
                3.0f } }, kKumkum * 1.2f, 8); finial(r.trim, 0, 7.9f, 0, 1.1f);
    r.solid(-2.15f, 2.15f, 0, 5.0f, -2.5f, 2.5f, Surface::Wood);
    for (float s : { -1.0f, 1.0f }) r.kit.pipe(K::Plaster, Vec3(s * .8f, 1.2f, 2.4f), Vec3(s * 1.2f, .08f, 6.4f), .05f, ink::card, 5);
    r.look(0, 0, 3.9f, "The temple car. Pulled by two hundred people every August");
    // Trees and flowers down the sides.
    Dice f(911);
    bed(k, f, a + 1.2f, a + 3.6f, -26, -9, ink::yellow); bed(k, f, -26.5f, -15.0f, -8.4f, -6.9f, ink::red);
    bed(k, f, 12.6f, 15.4f, -44, -32, ink::pink);
    for (const Vec3& q : { Vec3(-19.5f, 0, -16.5f), Vec3(-18.5f, 0, -42.5f), Vec3(14.2f, 0, -28), Vec3(35.6f, 0, -9),
            Vec3(37.5f, 0, -28) }) h.s.out.trees.push_back({ h.at(q.x, 0, q.z), 7.5f, 3.1f, (int)(q.x * 9 + 400) });
    t.slab(K::Plaster, 11.6f, 12.4f, 0, 1.1f, -16.4f, -15.6f, kKumkum);
    t.slab(K::Plaster, 11.45f, 12.55f, 1.1f, 1.25f, -16.55f, -15.45f, kCreamy, fAll); h.solid(11.5f, 12.5f, 0, 1.25f, -16.5f, -15.5f);
    for (int i = 0; i < 5; ++i) k.turnedOn(K::Grass, 12 + .2f * std::cos(1.3f * (float)i), 1.25f, -16 + .2f * std::sin(1.3f * (float)i), { { .10f,
                0 }, { .22f, .35f }, { 0, .7f } }, Vec3(.34f, .54f, .26f), 5);
    notice(h, -12.6f, -3.6f, "THIS WEEK", kKumkum); h.look(-12.6f, 0, -1.6f, "Singing at seven. Lunch for whoever comes at noon");
    for (float x : { -16.0f, 16.0f }) lampPost(h.s.out, h.s.at(Sheets::Trim, h.f.o), h.at(x, 0, -9.6f), 3.6f, kIron);
    for (float s : { -1.0f, 1.0f }) bulbs(k, Vec3(s * 5.0f, 6.2f, -8.6f), Vec3(s * 10.5f, 5.8f, -17.9f), .9f, kWarm);
}
} // namespace

void temple(NyDetail& out) {
    Sheets s(out, .72f);
    Hand h = axis(s);
    const float a = -28.7f, b = 40.7f;
    gate(h); wallRound(h, a, b); hall(h); court(h, a, b);
}
namespace works {
Vec3 templeBell() { NyDetail d; Sheets s(d); return axis(s).at(6.6f, 3.28f, -14.2f); }
Vec3 templeFlag() { NyDetail d; Sheets s(d); return axis(s).at(0, kStaffHigh - 1.0f, kStaffZ); }
}
}} // namespace pm::queenspart
