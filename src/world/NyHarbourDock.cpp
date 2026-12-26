// The two working piers: the ferry house with its slips, and the cargo dock.
#include "NyHarbourPiers.h"
#include "NyHarbourBoats.h"

namespace pm {
namespace nyharbour {
namespace {
const Vec3 kGreen(.06f, .19f, .15f), kCream(.62f, .56f, .43f), kGilt(.56f, .43f, .15f), kCopper(.20f, .38f, .32f),
           kYellow(.56f, .38f, .05f), kConcrete(.50f, .49f, .46f);

void clockFace(NyPart& p, const Vec3& c, const Vec3& out, float r) {
    const Vec3 a = cross(kUp, -out);
    rod(p.of(NySkin::Moulded), c - out * .1f, c, r, r, kWhite, 24);
    rod(p.of(NySkin::GoldLeaf), c - out * .12f, c - out * .04f, r * 1.12f, r * 1.12f, kGilt, 24);
    for (int i = 0; i < 12; ++i) {
        const float t = TWO_PI * (float)i / 12;
        const Vec3 d = a * std::sin(t) + kUp * std::cos(t), s = a * std::cos(t) - kUp * std::sin(t);
        block(p.of(NySkin::Enamel), c + d * (r * .82f) + out * .02f, d * (r * (i % 3 ? .06f : .11f)), s * (r * .025f), out * .015f, kBlack);
    }
    for (int i = 0; i < 2; ++i) {                                     // ten past ten
        const float t = i ? TWO_PI * .1667f : TWO_PI * .847f, l = i ? .72f : .48f;
        const Vec3 d = a * std::sin(t) + kUp * std::cos(t), s = a * std::cos(t) - kUp * std::sin(t);
        block(p.of(NySkin::Enamel), c + d * (r * l * .45f) + out * (.05f + .02f * (float)i), d * (r * l * .55f), s * (r * .035f), out * .01f, kBlack);
    }
}

// A slip: racks of piles that guide the bow in, a bridge on hinges between two gallows.
void slip(Quay& q, float z, float inner, float outer) {
    const float x0 = 813, x1 = 868;
    for (float s : { inner, outer }) {
        const float away = s < z ? -1.0f : 1.0f;
        q.piles(Vec3(x0, 0, s), Vec3(x1, 0, s), 2.4f, 2.9f, .26f);
        q.piles(Vec3(x0 + 1.2f, 0, s + away * 1.1f), Vec3(x1, 0, s + away * 1.1f), 4.8f, 2.5f, .26f);
        for (float y : { .1f, 1.1f, 2.1f }) {
            const Vec3 c(.5f * (x0 + x1), y, s - away * .30f);
            box(q.of(c, NySkin::Planks), c, Vec3(.5f * (x1 - x0), .20f, .10f), kTimber * (y > 1.5f ? 1.3f : .8f));
        }
        for (float x = x0 + 3; x < x1; x += 9.6f) beam(q.of(Vec3(x, 0, s), NySkin::PierTimber), Vec3(x, 2.4f, s), Vec3(x, -1.5f, s + away * 1.1f), .12f, kPile);
        q.d.solid(Vec3(.5f * (x0 + x1), .5f * (kBed + 2.8f), s + away * .5f), Vec3(.5f * (x1 - x0) + .3f, .5f * (2.8f - kBed), .85f), Surface::Wood);
        for (int i = 0; i < 9; ++i) {                                  // the dolphin at the end, wired into one
            const float a = TWO_PI * (float)i / 8, r = i == 8 ? 0.0f : .8f;
            const Vec3 b(x1 + 1.6f + r * std::sin(a), 0, s + away * .9f + r * std::cos(a));
            rod(q.of(b, NySkin::PierTimber), Vec3(x1 + 1.6f + 2 * (b.x - x1 - 1.6f), kBed, b.z + (b.z - s - away * .9f)), Vec3(b.x, 3.9f, b.z), .24f, .22f, kPile * 1.2f, 7);
        }
        const Vec3 t(x1 + 1.6f, 0, s + away * .9f);
        for (float y : { 1.4f, 3.1f }) lathe(q.of(t, NySkin::Enamel), t, { { 1.12f, y }, { 1.10f, y + .16f } }, kBlack, 12);
        lathe(q.big.at(t).glow, t + kUp * 3.95f, { { .14f, 0 }, { .16f, .26f }, { 0, .34f } }, s < z ? Vec3(.05f, .7f, .2f) : Vec3(.85f, .05f, .03f), 8);
        q.d.solid(t + kUp * -3.7f, Vec3(1.0f, 7.6f, 1.0f), Surface::Wood);
    }
    // The transfer bridge, its toe a little up to meet the boat.
    const Vec3 a(811.6f, kDeck + .02f, z), b(816.4f, 1.95f, z);
    const Vec3 mid = (a + b) * .5f, along = (b - a) * .5f, n = normalize(cross(along, Vec3(0, 0, 1)));
    SimpleMeshData& m = q.of(mid, NySkin::Metal);
    block(m, mid - kUp * .14f, along, n * .12f, Vec3(0, 0, 3.6f), kConcrete * .55f);
    for (float s : { -3.6f, 3.6f }) {
        railing(m, a + Vec3(0, 0, s), b + Vec3(0, 0, s), 1.1f, 1.2f, kYellow, 3);
        const Vec3 g(813.2f, 0, z + s * 1.30f);
        box(m, g + kUp * 5.4f, Vec3(.22f, 5.9f, .22f), kGreen);
        beam(m, g + kUp * 10.9f, b + Vec3(-.6f, .2f, s), .03f, kBlack);
        box(m, g + Vec3(-.8f, 6.0f, 0), Vec3(.35f, 1.4f, .5f), kConcrete * .6f);               // counterweight
        beam(m, g + Vec3(-.8f, 7.4f, 0), g + Vec3(-.8f, 11.2f, 0), .03f, kBlack);
        rod(m, g + Vec3(-.4f, 11.2f, -.12f), g + Vec3(-.4f, 11.2f, .12f), .5f, .5f, kBlack, 14);
    }
    box(m, Vec3(813.2f, 11.4f, z), Vec3(.28f, .32f, 5.2f), kGreen);
    text(m, Vec3(812.85f, 11.15f, z), Vec3(-1, 0, 0), .5f, z < 0 ? "SLIP 1" : "SLIP 2", kCream);
}
}

void buildFerryTerminal(Quay& q) {
    const float D = kDeck, x0 = 772, x1 = 801, hz = 31, high = 8.4f;
    for (float z : { -16.0f, 0.0f, 16.0f }) q.entry(z, 5, z == 0 ? "KINGS FERRY" : z < 0 ? "TO SLIP 1" : "TO SLIP 2", kGreen);
    q.deck(kPierX, 811.5f, -36, 36, false, kConcrete);
    for (float s : { -35.7f, 35.7f }) q.railRun(Vec3(kPierX + .3f, D, s), Vec3(811.2f, D, s), {});
    for (float s : { -1.0f, 1.0f }) {
        q.railRun(Vec3(kPierX + .2f, D, s * 21.9f), Vec3(kPierX + .2f, D, s * 35.7f), {});
        q.railRun(Vec3(811.2f, D, s * 19.0f), Vec3(811.2f, D, s * 35.7f), {});
    }
    q.railRun(Vec3(811.2f, D, -9), Vec3(811.2f, D, 9), {});
    for (float s : { -1.0f, 1.0f }) q.railRun(Vec3(kPierX + .2f, D, s * 5.6f), Vec3(kPierX + .2f, D, s * 10.4f), {});
    // The gates at the bridges stay shut: a boat has no floor to give a passenger.
    for (float z : { -kSlipZ, kSlipZ }) {
        const Vec3 g(811.2f, D, z);
        for (int i = 0; i < 28; ++i) beam(q.small(g, NySkin::Metal), g + Vec3(0, .1f, -4.7f + .35f * (float)i), g + Vec3(0, 1.5f, -4.7f + .35f * (float)i), .022f, kYellow);
        for (float y : { .1f, .8f, 1.5f }) beam(q.small(g, NySkin::Metal), g + Vec3(0, y, -4.9f), g + Vec3(0, y, 4.9f), .035f, kYellow);
        q.d.solid(g + kUp * .8f, Vec3(.08f, .8f, 5.0f), Surface::Metal);
        slip(q, z, z < 0 ? z + 9.8f : z - 9.8f, z < 0 ? z - 9.8f : z + 9.8f);
    }
    // The hall. Three great arches to the street, doors in each; the same to the boats.
    const Vec3 mid(.5f * (x0 + x1), D, 0);
    NyPart& p = q.big.at(mid);
    SimpleMeshData& st = p.of(NySkin::Stone);
    SimpleMeshData& m = p.of(NySkin::Metal);
    const std::vector<Hole> west = { { 3, 7, 1, 6.6f }, { 11, 19, 0, 6.6f }, { 27, 35, 0, 6.6f }, { 43, 51, 0, 6.6f }, { 55, 59, 1, 6.6f } };
    const std::vector<Hole> east = { { 3, 8, 1, 6.6f }, { 13, 21, 0, 6.6f }, { 26, 36, 1, 6.6f }, { 41, 49, 0, 6.6f }, { 54, 59, 1, 6.6f } };
    wall(q.d, st, Vec3(x0, D, -hz), Vec3(0, 0, 1), 2 * hz, high, .5f, west, kCream, Surface::Stone);
    wall(q.d, st, Vec3(x1, D, -hz), Vec3(0, 0, 1), 2 * hz, high, .5f, east, kCream, Surface::Stone);
    for (float s : { -1.0f, 1.0f })
        wall(q.d, st, Vec3(x0 + .25f, D, s * hz), Vec3(1, 0, 0), x1 - x0 - .5f, high, .5f, { { 3, 8, 1, 6.6f }, { 11.5f, 17, 1, 6.6f }, { 20.5f, 25.5f, 1, 6.6f } }, kCream, Surface::Stone);
    // Iron and glass in the arches: panes over a transom, doors standing open under it.
    auto glaze = [&](const Vec3& foot, const Vec3& r, const Hole& h) {
        const Vec3 o = cross(kUp, r);
        const float y0 = h.y0 > 0 ? h.y0 : 3.0f, w = h.x1 - h.x0;
        const int n = std::max(2, (int)std::lround(w / 1.3f));
        for (int i = 0; i <= n; ++i) {
            const Vec3 a = foot + r * (h.x0 + w * (float)i / (float)n);
            beam(m, a + kUp * y0, a + kUp * h.y1, .05f, kGreen);
        }
        for (float y : { y0 + .06f, y0 + 1.6f, h.y1 - .06f }) beam(m, foot + r * h.x0 + kUp * y, foot + r * h.x1 + kUp * y, .06f, kGreen);
        for (float s : { -1.0f, 1.0f }) {
            const Vec3 off = o * (.012f * s);
            facing(m, o * s, foot + r * h.x0 + kUp * y0 + off, foot + r * h.x1 + kUp * y0 + off, foot + r * h.x1 + kUp * h.y1 + off, foot + r * h.x0 + kUp * h.y1 + off, kPane);
        }
        if (h.y0 == 0)
            for (float x : { h.x0 + .06f, h.x0 + w * .5f, h.x1 - .06f }) box(m, foot + r * x + kUp * 1.5f, Vec3(.07f, 1.5f, .07f), kGreen);
    };
    for (const Hole& h : west) glaze(Vec3(x0, D, -hz), Vec3(0, 0, 1), h);
    for (const Hole& h : east) glaze(Vec3(x1, D, -hz), Vec3(0, 0, 1), h);
    for (float s : { -1.0f, 1.0f }) for (float x : { 3.0f, 11.5f, 20.5f }) glaze(Vec3(x0 + .25f, D, s * hz), Vec3(1, 0, 0), { x, x + (x == 11.5f ? 5.5f : 5.0f), 1, 6.6f });
    // Pilasters, a cornice, the roof and a lit monitor along it.
    for (float z : { -30.5f, -21.5f, -10.5f, -5.5f, 5.5f, 10.5f, 21.5f, 30.5f }) {
        box(st, Vec3(x0 - .4f, D + 4.2f, z), Vec3(.2f, 4.2f, .55f), kCream * 1.1f);
        box(st, Vec3(x0 - .4f, D + .5f, z), Vec3(.3f, .5f, .7f), kCream * .85f);
        box(st, Vec3(x0 - .4f, D + 7.7f, z), Vec3(.3f, .2f, .7f), kCream * 1.2f);
    }
    box(st, mid + kUp * (high + .3f), Vec3(.5f * (x1 - x0) + .9f, .3f, hz + .9f), kCream * 1.15f);
    q.d.solid(mid + kUp * (high + .3f), Vec3(.5f * (x1 - x0) + .9f, .3f, hz + .9f));
    box(m, mid + kUp * (high + .8f), Vec3(.5f * (x1 - x0) + .4f, .2f, hz + .4f), kCopper, &kBlack);
    box(m, mid + Vec3(3, high + 2.0f, 0), Vec3(5, 1.1f, 24), kGreen);
    for (float s : { -1.0f, 1.0f })
        for (int i = 0; i < 24; ++i) {
            const Vec3 c = mid + Vec3(3 + s * 5.03f, high + 2.1f, -23 + 2.0f * (float)i);
            facing(i % 3 ? m : p.glow, Vec3(s, 0, 0), c + Vec3(0, -.65f, -.85f), c + Vec3(0, -.65f, .85f), c + Vec3(0, .65f, .85f), c + Vec3(0, .65f, -.85f), i % 3 ? kPane : Vec3(.62f, .50f, .32f));
        }
    box(m, mid + Vec3(3, high + 3.2f, 0), Vec3(5.4f, .12f, 24.4f), kCopper);
    // The name on the skyline, one to the town and one to the river.
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 c = mid + Vec3(s * 13.2f, high + 1.9f, 0);
        text(m, c + Vec3(0, 0, s < 0 ? 15.0f : -15.0f), Vec3(s, 0, 0), 2.4f, "KINGS", Vec3(.55f, .10f, .06f), .10f);
        text(m, c + Vec3(0, 0, s < 0 ? -15.0f : 15.0f), Vec3(s, 0, 0), 2.4f, "FERRY", Vec3(.55f, .10f, .06f), .10f);
        for (float g : { -15.0f, 15.0f }) {
            for (float y : { .1f, 1.25f }) beam(m, c + Vec3(-s * .2f, y, g - 6), c + Vec3(-s * .2f, y, g + 6), .06f, kBlack);
            for (float e : { -5.5f, -1.8f, 1.8f, 5.5f }) { beam(m, c + Vec3(-s * .2f, -.9f, g + e), c + Vec3(-s * .2f, 2.4f, g + e), .05f, kBlack); beam(m, c + Vec3(-s * 1.7f, -.9f, g + e), c + Vec3(-s * .2f, 1.8f, g + e), .04f, kBlack); }
        }
    }
    // The clock tower, in the middle of the front.
    const Vec3 t = mid + Vec3(-9.5f, high + .6f, 0);
    box(st, t + kUp * 4.2f, Vec3(3, 4.2f, 3), kCream);
    box(st, t + kUp * 8.6f, Vec3(3.4f, .25f, 3.4f), kCream * 1.2f);
    for (int i = 0; i < 4; ++i) {
        const Vec3 o = heading(HALF_PI * (float)i), r = cross(kUp, o);
        clockFace(p, t + o * 3.14f + kUp * 5.6f, o, 1.9f);
        block(m, t + o * 3.02f + kUp * 1.9f, r * .8f, kUp * 1.2f, o * .05f, kPane);
        for (float s : { -1.0f, 1.0f }) box(st, t + o * 2.4f + r * (2.4f * s) + kUp * 10.2f, Vec3(.35f, 1.4f, .35f), kCream);
        const Vec3 a = t + (o - r) * 3.1f + kUp * 11.8f, b = t + (o + r) * 3.1f + kUp * 11.8f;
        tri(m, o + kUp * .6f, a, b, t + kUp * 17.5f, kCopper);
        facing(st, o, a - kUp * .3f, b - kUp * .3f, b, a, kCream * 1.1f);
        tri(m, -kUp, a - kUp * .3f, b - kUp * .3f, t + kUp * 11.5f, kCream * .6f);
    }
    lathe(p.glow, t + kUp * 9.2f, { { .3f, 0 }, { .5f, .4f }, { .3f, 1.0f }, { 0, 1.1f } }, Vec3(.85f, .72f, .45f), 10);
    lathe(m, t + kUp * 17.3f, { { .25f, 0 }, { .3f, .4f }, { .05f, .8f }, { .04f, 4.0f }, { 0, 4.0f } }, kGilt, 8);
    q.d.solid(t + kUp * 7.0f, Vec3(3, 7.0f, 3));
    // Inside: iron columns, trusses, benches back to back, two ticket windows, lamps, the board.
    for (float x : { 780.0f, 793.0f })
        for (float z = -24; z < 25; z += 12) {
            const Vec3 c(x, D, z);
            lathe(m, c, { { .32f, 0 }, { .32f, .25f }, { .17f, .5f }, { .15f, 6.6f }, { .38f, 7.2f }, { .38f, 7.5f } }, kGreen, 12);
            q.d.solid(c + kUp * 3.7f, Vec3(.2f, 3.7f, .2f), Surface::Metal);
            for (float s : { -1.0f, 1.0f }) beam(m, c + kUp * 6.4f, c + Vec3(0, 8.1f, s * 2.0f), .07f, kGreen);
        }
    for (float x : { 780.0f, 793.0f }) box(m, Vec3(x, D + 7.9f, 0), Vec3(.16f, .4f, hz - .3f), kGreen);
    for (float z = -24; z < 25; z += 12) box(m, Vec3(mid.x, D + 7.9f, z), Vec3(.5f * (x1 - x0) - .3f, .4f, .12f), kGreen);
    for (float z = -26.0f; z <= 26; z += 13)
        for (float s : { -1.0f, 1.0f }) bench(q.d, q.fine.at(Vec3(786, 0, z)), Vec3(786.5f + s * .5f, D, z), s * HALF_PI, kTimber * 1.7f, kGreen);
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 c(775.6f, D, s * 28.0f);
        box(p.of(NySkin::SignBoard), c + kUp * 1.35f, Vec3(1.8f, 1.35f, 1.5f), kGreen);
        box(p.of(NySkin::SignBoard), c + kUp * 2.8f, Vec3(2.0f, .12f, 1.7f), kCream);
        for (float x : { -.8f, .8f }) {
            const Vec3 w = c + Vec3(x, 1.65f, -s * 1.52f);
            facing(p.glow, Vec3(0, 0, -s), w + Vec3(-.5f, -.4f, 0), w + Vec3(.5f, -.4f, 0), w + Vec3(.5f, .4f, 0), w + Vec3(-.5f, .4f, 0), Vec3(.60f, .48f, .28f));
            for (int k = 0; k < 6; ++k) beam(m, w + Vec3(-.5f + .2f * (float)k, -.4f, -s * .03f), w + Vec3(-.5f + .2f * (float)k, .4f, -s * .03f), .012f, kGilt);
        }
        text(m, c + Vec3(0, 2.25f, -s * 1.54f), Vec3(0, 0, -s), .28f, "TICKETS", kGilt);
        q.d.solid(c + kUp * 1.45f, Vec3(1.8f, 1.45f, 1.5f), Surface::Wood);
        for (float z : { 6.0f, 21.0f }) {
            const Vec3 l(786.5f, D + 5.6f, s * z);
            beam(m, l, l + kUp * 2.0f, .02f, kBlack);
            lathe(m, l, { { .75f, .0f }, { .62f, .25f }, { .1f, .5f }, { 0, .5f } }, kGreen, 14);
            lathe(p.glow, l - kUp * .16f, { { 0, 0 }, { .45f, .06f }, { .5f, .15f } }, Vec3(.85f, .70f, .44f), 14);
            q.d.lamps.push_back({ l - kUp * .2f, Vec3(1, .82f, .55f), 420, 18, 75, 22 });
        }
        // Where to go, over the gates.
        const Vec3 b(800.4f, D + 7.05f, s * kSlipZ);
        box(m, b, Vec3(.08f, .34f, 3.6f), kBlack);
        text(m, b + Vec3(-.10f, -.18f, 0), Vec3(-1, 0, 0), .38f, "TO THE BOATS", Vec3(.75f, .55f, .15f));
    }
    {
        const Vec3 b(796.6f, D + 5.4f, 0);
        box(m, b, Vec3(.14f, 1.3f, 3.4f), kBlack);
        for (float s : { -1.0f, 1.0f }) beam(m, b + Vec3(0, 1.3f, s * 3), b + Vec3(0, 2.6f, s * 3), .03f, kBlack);
        const char* const lines[4] = { "DEPARTURES", "SLIP 1 - EVERY 10 MIN", "SLIP 2 - EVERY 10 MIN", "MIND THE GAP" };
        for (int i = 0; i < 4; ++i) text(i ? p.glow : m, b + Vec3(-.16f, .75f - .56f * (float)i, 0), Vec3(-1, 0, 0), .30f, lines[i], i ? Vec3(.80f, .52f, .12f) : kCream);
    }
    q.d.labels.push_back({ "Kings Ferry", Vec3(790, 0, 0), 1 });
}

// ================================ the cargo dock ==============================
void buildCargoDock(Quay& q) {
    const float D = kDeck, z0 = -872, z1 = -664, x1 = 846;
    q.entry(-768, 6, "STEVENS DOCK", Vec3(.05f, .10f, .18f));
    q.deck(kPierX, x1, z0, z1, false, kConcrete * .85f, false);
    // Fenders along the berth, a kerb round the edge, bollards.
    for (float z = z0 + 4; z < z1; z += 6) {
        const Vec3 f(x1 + .18f, 0, z);
        box(q.of(f, NySkin::Wood), f + kUp * .1f, Vec3(.18f, 1.0f, .35f), kPile * .7f);
    }
    for (float s : { z0 + .2f, z1 - .2f }) {
        box(q.of(Vec3(806, 0, s), NySkin::Pavement), Vec3(.5f * (kPierX + x1), D + .15f, s), Vec3(.5f * (x1 - kPierX), .15f, .2f), kYellow);
        q.d.solid(Vec3(.5f * (kPierX + x1), D + .15f, s), Vec3(.5f * (x1 - kPierX), .15f, .2f));
    }
    box(q.of(Vec3(x1, 0, -768), NySkin::Pavement), Vec3(x1 - .2f, D + .15f, .5f * (z0 + z1)), Vec3(.2f, .15f, .5f * (z1 - z0) - .4f), kYellow);
    q.d.solid(Vec3(x1 - .2f, D + .15f, .5f * (z0 + z1)), Vec3(.2f, .15f, .5f * (z1 - z0) - .4f));
    for (float z = z0 + 10; z < z1; z += 22) q.bollard(Vec3(x1 - 1.2f, D, z));
    for (float s : { -1.0f, 1.0f }) q.railRun(Vec3(kPierX + .2f, D, s < 0 ? z0 : -761.6f), Vec3(kPierX + .2f, D, s < 0 ? -774.4f : z1), {});
    // Rails for the crane, set in the slab.
    const float ra = 819, rb = 842;
    for (float x : { ra, rb }) {
        box(q.of(Vec3(x, 0, -768), NySkin::Metal), Vec3(x, D + .02f, .5f * (z0 + z1)), Vec3(.05f, .03f, .5f * (z1 - z0) - 4), Vec3(.24f, .22f, .20f));
        box(q.of(Vec3(x, 0, -768), NySkin::Metal), Vec3(x, D + .008f, .5f * (z0 + z1)), Vec3(.35f, .006f, .5f * (z1 - z0) - 4), kConcrete * .4f);
    }
    // The gantry: four legs, a portal, the boom out over the ship and the crab on it.
    const Vec3 c(0, D, -782);
    NyPart& p = q.big.at(Vec3(ra, 0, c.z));
    SimpleMeshData& m = p.of(NySkin::Metal);
    const Vec3 blue(.07f, .20f, .36f);
    const float hw = 8.5f, portal = 13, top = 34, tip = 884, tail = 800;
    for (float x : { ra, rb })
        for (float s : { -1.0f, 1.0f }) {
            const Vec3 f(x, D, c.z + s * hw);
            block(m, f + kUp * (.5f * top + .8f), Vec3(.55f, 0, 0), kUp * (.5f * top - .8f), Vec3(0, 0, .55f), blue);
            box(m, f + kUp * 1.0f, Vec3(.6f, .5f, 2.4f), blue * .7f);
            for (float k : { -1.6f, -.6f, .6f, 1.6f }) rod(m, f + Vec3(-.2f, .38f, k), f + Vec3(.2f, .38f, k), .36f, .36f, kBlack, 12);
            q.d.solid(f + kUp * 3, Vec3(.65f, 3, 2.4f), Surface::Metal);
        }
    for (float s : { -1.0f, 1.0f }) {
        const float z = c.z + s * hw;
        box(m, Vec3(.5f * (ra + rb), D + portal, z), Vec3(.5f * (rb - ra), .8f, .5f), blue);
        beam(m, Vec3(ra, D + portal, z), Vec3(rb, D + top, z), .35f, blue);
        box(m, Vec3(.5f * (ra + rb), D + top, z), Vec3(.5f * (rb - ra) + .5f, .8f, .5f), blue);
        // The boom's two girders, the A-frame over the water legs and the stays from its head.
        const float g = c.z + s * 3.0f;
        box(m, Vec3(.5f * (tail + tip), D + top + 1.9f, g), Vec3(.5f * (tip - tail), .9f, .35f), blue);
        beam(m, Vec3(rb, D + top, z), Vec3(rb - 2, D + 52, g), .45f, blue);
        beam(m, Vec3(ra, D + top, z), Vec3(rb - 2, D + 52, g), .30f, blue);
        for (float x : { tip - 3, .5f * (tip + rb), tail + 2 }) beam(m, Vec3(rb - 2, D + 51.6f, g), Vec3(x, D + top + 2.8f, g), .13f, blue);
        railing(m, Vec3(tail, D + top + 2.8f, g + s * .3f), Vec3(tip, D + top + 2.8f, g + s * .3f), 1.1f, 4.0f, kYellow, 2, .035f);
    }
    for (float x : { ra, rb }) { box(m, Vec3(x, D + portal, c.z), Vec3(.5f, .8f, hw), blue); box(m, Vec3(x, D + top, c.z), Vec3(.5f, .8f, hw), blue); }
    for (float x = tail; x <= tip; x += 12) box(m, Vec3(x, D + top + 1.9f, c.z), Vec3(.3f, .5f, 2.7f), blue);
    box(m, Vec3(rb - 2, D + 52, c.z), Vec3(.5f, .5f, 3.4f), blue);
    for (float x : { rb - 2, tip }) lathe(p.glow, Vec3(x, D + (x < 850 ? 52.6f : top + 2.9f), c.z), { { .25f, 0 }, { .25f, .5f }, { 0, .7f } }, Vec3(.85f, .05f, .03f), 6);
    box(m, Vec3(808, D + top + 5.0f, c.z), Vec3(6, 2.1f, 3.4f), kWhite * .8f);
    text(m, Vec3(808, D + top + 4.4f, c.z + 3.43f), Vec3(0, 0, 1), 1.2f, "STEVENS", blue);
    text(m, Vec3(808, D + top + 4.4f, c.z - 3.43f), Vec3(0, 0, -1), 1.2f, "STEVENS", blue);
    const float crab = 857;
    box(m, Vec3(crab, D + top + 3.2f, c.z), Vec3(2.2f, .5f, 3.5f), kYellow);
    NyPart cab;
    cabin(cab, Vec3(), Vec3(1.1f, 1.2f, 1.2f), kWhite, kBlack, .7f, 2.2f, .8f, true);
    append(p, cab, pose(Vec3(crab - 3.4f, D + top - 1.8f, c.z + 1.2f), 0));
    for (float x : { -1.0f, 1.0f }) for (float s : { -3.5f, 3.5f }) beam(m, Vec3(crab + x, D + 15.6f, c.z + s), Vec3(crab + x, D + top + 2.8f, c.z + s * .8f), .035f, kBlack);
    box(m, Vec3(crab, D + 15.4f, c.z), Vec3(1.2f, .22f, 6.0f), kYellow);
    append(p, containerStack(1, 1, 1, 5), pose(Vec3(crab, D + 12.5f, c.z), 0));
    // A stair up one leg.
    for (int i = 0; i < 6; ++i) {
        const float a = c.z - hw - 1.2f, y = D + 2.1f * (float)i;
        beam(m, Vec3(ra - 1.6f + (i & 1 ? 3.2f : 0), y, a), Vec3(ra - 1.6f + (i & 1 ? 0 : 3.2f), y + 2.1f, a), .12f, kYellow);
    }
    // Stacks of boxes with a lane through the middle.
    uint32_t seed = 0x3311u;
    for (float x : { 775.0f, 787.5f, 800.0f })
        for (float z : { -850.0f, -821.0f, -793.0f, -743.0f }) {
            const int high = 2 + dice(seed, 3);
            const bool half = z == -743.0f && x > 790;
            const Vec3 at(x, D, half ? z + 6.3f : z);
            append(q.big.at(at), containerStack(3, high, half ? 1 : 2, seed), pose(at, 0));
            q.d.solid(at + kUp * (1.3f * (float)high), Vec3(3.8f, 1.3f * (float)high, half ? 6.1f : 12.5f), Surface::Metal);
        }
    // The gravel yard: bays of concrete block, heaps, a belt up to a hopper.
    SimpleMeshData& pv = q.of(Vec3(790, 0, -694), NySkin::Pavement);
    for (int i = 0; i < 4; ++i) {
        const float z = -722.0f + 17.0f * (float)i;
        for (int k = 0; k < 8; ++k) for (int j = 0; j < 2; ++j) box(pv, Vec3(771.0f + 1.8f * (float)k + (j ? .5f : 0), D + .45f + .9f * (float)j, z), Vec3(.88f, .44f, .45f), kConcrete * pick(q.rng, .7f, 1.05f));
        q.d.solid(Vec3(777.4f, D + .9f, z), Vec3(7.3f, .9f, .45f));
        if (i == 3) break;
        const Vec3 h(777.5f, D, z + 8.5f), grit = i == 0 ? Vec3(.36f, .32f, .27f) : i == 1 ? Vec3(.46f, .38f, .25f) : Vec3(.26f, .26f, .27f);
        lathe(q.of(h, NySkin::Gravel), h, { { 7.4f, 0 }, { 5.0f, 1.7f }, { 2.0f, 3.9f }, { .7f, 4.6f }, { 0, 4.75f } }, grit, 17);
        q.d.solid(h + kUp * .75f, Vec3(5.0f, .75f, 5.0f), Surface::Dirt);
        q.d.solid(h + kUp * 2.2f, Vec3(2.4f, .75f, 2.4f), Surface::Dirt);
    }
    {
        const Vec3 a(787, D + 1.0f, -696), b(812, D + 12.4f, -696);
        SimpleMeshData& k = q.of(b, NySkin::Metal);
        for (float s : { -.8f, .8f }) {
            beam(k, a + Vec3(0, 0, s), b + Vec3(0, 0, s), .12f, kYellow);
            beam(k, a + Vec3(0, 1.0f, s), b + Vec3(0, 1.0f, s), .09f, kYellow);
            for (int i = 0; i < 12; ++i) beam(k, lerp(a, b, (float)i / 12) + Vec3(0, i & 1 ? 1.0f : 0, s), lerp(a, b, (float)(i + 1) / 12) + Vec3(0, i & 1 ? 0 : 1.0f, s), .06f, kYellow);
        }
        const Vec3 along = (b - a) * .5f;
        block(k, (a + b) * .5f + kUp * .55f, along, normalize(cross(along, Vec3(0, 0, 1))) * .05f, Vec3(0, 0, .65f), kBlack);
        for (float t : { .35f, .75f }) { const Vec3 f = lerp(a, b, t); for (float s : { -1.4f, 1.4f }) beam(k, Vec3(f.x, D, f.z + s), f + Vec3(0, 0, s * .55f), .12f, kYellow); }
        // The hopper and two silos the belt feeds.
        const Vec3 h(813, D, -696);
        for (float x : { -1.8f, 1.8f }) for (float s : { -1.8f, 1.8f }) box(k, h + Vec3(x, 4.5f, s), Vec3(.14f, 4.5f, .14f), kGreen);
        lathe(k, h, { { .6f, 4.2f }, { 2.6f, 7.4f }, { 2.6f, 11.4f }, { 2.4f, 11.4f }, { 2.4f, 10.4f }, { 0, 10.4f } }, kConcrete * .8f, 16);
        q.d.solid(h + kUp * 4.5f, Vec3(2.0f, 4.5f, 2.0f), Surface::Metal);
        for (float z : { -684.0f, -677.0f }) {
            const Vec3 s(808, D, z);
            lathe(k, s, { { 2.7f, 2.0f }, { 2.7f, 13 }, { 1.6f, 14.2f }, { .5f, 14.6f }, { 0, 14.6f } }, kWhite * .85f, 20);
            lathe(k, s, { { .5f, .8f }, { 2.7f, 2.0f } }, kWhite * .6f, 20);
            for (int i = 0; i < 4; ++i) { const Vec3 e = heading(HALF_PI * (float)i + .785f) * 2.3f; box(k, s + e + kUp * 1.2f, Vec3(.14f, 1.2f, .14f), kBlack * 2); }
            for (float x : { -.22f, .22f }) beam(k, s + Vec3(x - 2.0f, .3f, -2.0f), s + Vec3(x - 2.0f, 14, -2.0f), .03f, kYellow);
            q.d.solid(s + kUp * 7, Vec3(2.2f, 7, 2.2f), Surface::Metal);
        }
    }
    // The checker's office: a cabin on a cabin, and a yard crane between the lanes.
    {
        const Vec3 o(772.5f, D, -757.0f);
        NyPart hut;
        cabin(hut, Vec3(), Vec3(3.0f, 1.3f, 1.25f), kWhite * .85f, kGreen, .9f, 2.0f, 1.4f, true);
        cabin(hut, Vec3(0, 2.75f, 0), Vec3(3.0f, 1.3f, 1.25f), kWhite * .75f, kGreen, .9f, 2.0f, 1.4f, true);
        for (int i = 0; i < 9; ++i) box(hut.of(NySkin::Metal), Vec3(-3.3f + .62f * (float)i, .28f + .29f * (float)i, -1.75f), Vec3(.32f, .03f, .42f), kYellow);
        append(q.big.at(o), hut, pose(o, 0));
        q.d.solid(o + kUp * 2.7f, Vec3(3.0f, 2.7f, 1.25f), Surface::Metal);
        const Vec3 v(811.5f, D, -757.0f);
        NyPart r;
        SimpleMeshData& w = r.of(NySkin::Metal);
        block(w, Vec3(0, 1.35f, -.6f), Vec3(1.3f, 0, 0), kUp * .55f, Vec3(0, 0, 3.0f), kYellow);
        block(w, Vec3(0, 2.1f, -3.0f), Vec3(1.35f, 0, 0), kUp * .6f, Vec3(0, 0, .7f), kYellow * .8f);
        for (float x : { -1.35f, 1.35f }) for (float z : { -2.6f, 2.0f }) rod(w, Vec3(x - .3f, .82f, z), Vec3(x + .3f, .82f, z), .82f, .82f, kBlack, 14);
        NyPart cb;
        cabin(cb, Vec3(), Vec3(.75f, .9f, .85f), kYellow, kBlack, .4f, 1.6f, .7f);
        append(r, cb, pose(Vec3(0, 1.9f, -.6f), 0));
        beam(w, Vec3(0, 2.9f, -3.0f), Vec3(0, 6.4f, 4.6f), .32f, kYellow);
        for (float x : { -.6f, .6f }) rod(w, Vec3(x, 2.0f, 1.6f), Vec3(x * .4f, 4.6f, 1.2f), .12f, .10f, kWhite * .7f, 8);
        beam(w, Vec3(0, 6.3f, 4.6f), Vec3(0, 5.2f, 4.6f), .2f, kBlack);
        box(w, Vec3(0, 5.1f, 4.6f), Vec3(3.0f, .14f, .5f), kYellow);
        append(q.big.at(v), r, pose(v, -HALF_PI));
        q.d.solid(v + kUp * 1.6f, Vec3(3.6f, 1.6f, 1.6f), Surface::Metal);
    }
    for (float x : { 769.5f, 815.0f })
        for (float z : { -866.0f, -770.0f, -670.0f }) {
            const Vec3 l(x, D, z);
            SimpleMeshData& k = q.of(l, NySkin::Metal);
            rod(k, l, l + kUp * 17, .22f, .12f, kWhite * .5f, 8);
            box(k, l + kUp * 17.1f, Vec3(.2f, .1f, 1.3f), kBlack);
            for (float s : { -.9f, 0.0f, .9f }) box(q.big.at(l).glow, l + Vec3(0, 16.95f, s), Vec3(.16f, .05f, .3f), Vec3(.80f, .82f, .78f));
            q.d.solid(l + kUp * 8, Vec3(.22f, 8, .22f), Surface::Metal);
            q.d.lamps.push_back({ l + kUp * 16.8f, Vec3(.95f, .97f, 1.0f), 900, 40, 74, 26 });
        }
    // What is alongside: boxes under the crane, gravel at the yard.
    append(q.big.at(Vec3(857, 0, -782)), cargoBarge(72, 17, 1), pose(Vec3(856.4f, kWater, -782), 0));
    q.d.solid(Vec3(856.4f, kWater + 2.0f, -782), Vec3(8.5f, 4.0f, 35), Surface::Metal);
    append(q.big.at(Vec3(857, 0, -698)), cargoBarge(46, 14, 0), pose(Vec3(854.9f, kWater, -698), 0));
    q.d.solid(Vec3(854.9f, kWater, -698), Vec3(7.0f, 1.9f, 22.5f), Surface::Metal);
    for (float z : { -812.0f, -752.0f, -716.0f, -680.0f }) q.rope(Vec3(x1 - 1.2f, D + .4f, z), Vec3(z < -730 ? 849.0f : 849.5f, kWater + 2.0f, z + (z < -780 || (z > -730 && z < -700) ? 3.5f : -3.5f)), .3f);
    q.d.labels.push_back({ "Stevens Dock", Vec3(806, 0, -768), 2 });
}
}
} // namespace pm
