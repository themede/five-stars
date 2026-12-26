// Inside the Vandermeer Building: a tall lobby with the tower itself in steel on
// its end wall, the lift hall behind, an arcade from street to street with a lunch
// counter; and at 254 m, one ride up, the lounge under the mast and the open deck.
#include "NyHallsA.h"
#include "NyHallsAKit.h"
#include <algorithm>

namespace pm { namespace nya {
using namespace nymesh;
namespace {
const Vec3 kUp(0, 1, 0), kRose(.36f, .19f, .14f), kRoseDark(.20f, .095f, .07f), kVein(.50f, .40f, .30f);
const Box3 kLobby{ 24.9f, 38.1f, 0, 15.6f, 2.1f, 34.0f };
const Box3 kLifts{ 14, 49, 0, 5.2f, 36.0f, 62.0f };
const Box3 kPass{ 28, 35, 0, 4.2f, 62.0f, 90.4f };
const Box3 kArcade{ .5f, 62.5f, 0, 4.6f, 90.0f, 97.8f };
const Box3 kLunch{ 35.4f, 49.0f, 0, 3.9f, 67.0f, 80.0f };
const float kDeckY = 254.0f;
const Box3 kLounge{ 23.5f, 39.5f, kDeckY, 261.7f, 56.0f, 72.0f }, kCore{ 28.0f, 35.0f, kDeckY, 257.6f, 61.0f, 66.4f };

// ------------------------------------------------------------ the big relief ---
void relief(Inside& h) {
    const Face f = inner(h.p, kLobby, 2);
    NyPart& q = h.shell(31.5f, 33);
    SimpleMeshData& m = q.of(NySkin::Metal);
    const float c = .5f * f.len, w = 4.0f, y0 = 3.5f, y1 = 14.3f;
    // A frame stepped like the front door's, the field dark steel.
    for (int i = 0; i < 3; ++i) casing(q.of(NySkin::Stone), f, { c - w - .3f * (float)i, c + w + .3f * (float)i, y0 - .3f * (float)i, y1 + .3f * (float)i }, .3f, .40f - .12f * (float)i, i & 1 ? kBlack * 2.5f : kVein);
    bar(m, f, c - w, c + w, y0, y1, 0, .05f, Vec3(.15f, .14f, .125f), 0);
    auto in = [&](float x, float y) { return f.at(clampf(x, c - w, c + w), clampf(y, y0, y1), 0); };
    // Light goes out from the tip of the mast.
    const float hx = c, hy = 12.6f;
    for (int i = 0; i < 34; ++i) {
        const float a = PI * (-.42f + 1.84f * ((float)i + .5f) / 34.0f), half = .020f + .018f * (float)(i % 3), l0 = .7f, l1 = i % 3 == 0 ? 12.0f : i % 3 == 1 ? 7.5f : 5.0f;
        auto pt = [&](float l, float t) {                          // cut off where the field ends
            const float dx = std::cos(t), dy = std::sin(t);
            float r = l;
            if (dx > 1e-4f) r = std::min(r, (c + w - hx) / dx); else if (dx < -1e-4f) r = std::min(r, (c - w - hx) / dx);
            if (dy > 1e-4f) r = std::min(r, (y1 - hy) / dy); else if (dy < -1e-4f) r = std::min(r, (y0 + 1.6f - hy) / dy);
            return f.at(hx + dx * r, hy + dy * r, .055f + .010f * (float)(i % 3));
        };
        facing(m, f.n, pt(l0, a - half), pt(l0, a + half), pt(l1, a + half), pt(l1, a - half), i % 3 == 0 ? kGold : i % 3 == 1 ? kSteel * .8f : kBronze * 2.2f);
    }
    // The city at its feet, three rows deep, then water.
    for (int r = 0; r < 3; ++r) {
        float x = c - w;
        while (x < c + w - .05f) {
            const float b = std::min(c + w - x, .28f + .34f * h.s.rnd()), top = y0 + 1.35f + (float)(2 - r) * .62f + 1.15f * h.s.rnd() * std::exp(-.16f * sq(x - c));
            bar(m, f, x, x + b, y0 + .9f, top, .05f, .10f + .06f * (float)r, kSteel * (.40f + .22f * (float)r + .10f * h.s.rnd()));
            for (int k = 0; k < 3 && r; ++k) panel(m, f, x + b * (.2f + .24f * (float)k), x + b * (.28f + .24f * (float)k), y0 + 1.1f, top - .12f, .102f + .06f * (float)r, kBronze);
            x += b;
        }
    }
    for (int r = 0; r < 4; ++r) for (int i = 0; i < 20; ++i) {
        const float x0 = c - w + .4f * (float)i, y = y0 + .82f - .22f * (float)r, t0 = (float)(i + r) * 1.05f;
        const Vec3 a = in(x0, y + .07f * std::sin(t0)) + f.n * (.24f + .03f * (float)r), b = in(x0 + .4f, y + .07f * std::sin(t0 + 1.05f)) + f.n * (.24f + .03f * (float)r);
        facing(m, f.n + kUp * .3f, a, b, in(x0 + .4f, y - .20f) + f.n * (.30f + .03f * (float)r), in(x0, y - .20f) + f.n * (.30f + .03f * (float)r), r & 1 ? kSteel * .8f : kBronze * 2.4f);
    }
    // The building: seven slabs, one in front of the other.
    const float half[7] = { 1.75f, 1.5f, 1.28f, 1.05f, .82f, .55f, .32f }, top[7] = { 5.0f, 6.0f, 7.0f, 9.6f, 10.5f, 11.2f, 11.7f };
    for (int i = 0; i < 7; ++i) {
        const float d = .30f - .012f * (float)i;
        bar(m, f, c - half[i], c + half[i], i ? top[i - 1] : y0 + .7f, top[i], .05f, d, kSteel * (i & 1 ? 1.05f : .92f));
        const int n = 2 * (int)(half[i] / .24f) + 1;
        for (int k = 0; k < n; ++k) { const float x = c - half[i] + 2 * half[i] * ((float)k + .5f) / (float)n; bar(m, f, x - .035f, x + .035f, (i ? top[i - 1] : y0 + .8f) + .06f, top[i] - .10f, d, d + .03f, k & 1 ? kGold : kSteel * .55f, 0); }
    }
    lathe(m, f.at(c, 11.7f, .17f), { { .20f, 0 }, { .13f, .55f }, { .15f, .62f }, { .02f, 1.3f } }, kGold, 10);
    // An airship makes for it out of the evening.
    const Vec3 a = f.at(c - 2.5f, 11.1f, .22f);
    const size_t from = m.verts.size();
    blob(m, a, f.r * .95f + kUp * .10f, kUp * .27f, f.n * .16f, kSteel * 1.2f, 8, 12);
    smooth(m, from);
    block(m, a - kUp * .33f + f.n * .02f, f.r * .20f, kUp * .05f, f.n * .06f, kBronze * 2);
    for (float e : { -1.0f, 1.0f }) block(m, a - f.r * .84f + kUp * (.17f * e - .08f), f.r * .13f, kUp * .10f, f.n * .02f, kGold);
    for (int i = 0; i < 3; ++i) for (int k = 0; k < 5; ++k) rod(m, f.at(c + 1.3f + .42f * (float)k + .3f * (float)i, 7.6f + .55f * (float)i + .10f * (float)(k % 2), .06f), f.at(c + 1.3f + .42f * (float)k + .3f * (float)i, 7.6f + .55f * (float)i + .10f * (float)(k % 2), .13f), .34f - .05f * (float)(k & 1), .30f, kSteel * (.62f + .07f * (float)i), 10);      // clouds
}

void lobby(Inside& h) {
    const Box3& b = kLobby;
    const float mid = .5f * (b.u0 + b.u1);
    NyPart& q = h.shell(mid, 18);
    SimpleMeshData &stone = q.of(NySkin::Stone), &m = q.of(NySkin::Metal);
    // The inner side of the front: three doorways, then glass to the top.
    const Face f = inner(h.p, b, 0);
    const float c = .5f * f.len;
    std::vector<Gap> gaps{ { c - 6.6f, c - 3.9f, 0, 3.9f }, { c - 2.9f, c + 2.9f, 0, 3.9f }, { c + 3.9f, c + 6.6f, 0, 3.9f } };
    holed(stone, f, 0, f.len, 0, 5.2f, gaps, 0, kRose);
    for (const Gap& g : gaps) reveal(stone, f, g, .5f, kRoseDark);
    flat(h, stone, b.u0, b.u1, 1.6f, b.v0, .03f, true, kGranite);
    for (int i = 0; i <= 8; ++i) { const float x = f.len * (float)i / 8.0f, w = i % 4 == 0 ? .20f : .07f; bar(m, f, std::max(0.0f, x - w), std::min(f.len, x + w), 5.2f, b.y1, -.3f, i % 4 == 0 ? .12f : -.1f, i % 4 == 0 ? kSteel : kBronze * 1.6f, kNoFoot | kNoTop); }
    for (int k = 0; k < 4; ++k) bar(m, f, 0, f.len, 5.2f + 3.2f * (float)k, 5.42f + 3.2f * (float)k, -.3f, -.05f, kBronze * 1.6f, kNoEnds);
    letters(m, f, c, 4.35f, .42f, "GOOD EVENING", .03f, kGold);
    // Long walls: rose marble in book-matched sheets between fluted steel, dark at the foot.
    for (int w : { 1, 3 }) {
        const Face g = inner(h.p, b, w);
        const int n = 8;
        const float step = g.len / (float)n;
        for (int i = 0; i < n; ++i) {
            const float x0 = step * (float)i, x1 = x0 + step;
            for (int k = 0; k < 6; ++k) {
                const float y = 1.2f + 2.6f * (float)k, e = std::min(y + 2.6f, 14.42f);
                panel(stone, g, x0, x1, y, e, 0, kRose * ((i + k) & 1 ? 1.0f : .88f));
                const float cx = .5f * (x0 + x1);                  // the vein runs up both halves alike
                for (float s : { -1.0f, 1.0f }) if (k < 5) beam(h.form(mid, 18).of(NySkin::Stone), g.at(cx + s * (k & 1 ? 1.2f : .3f), y, .004f), g.at(cx + s * (k & 1 ? .3f : 1.2f), e, .004f), .010f, kRose * 1.45f);
            }
            panel(stone, g, x0, x1, 0, 1.2f, .03f, kBlack * 2.2f);
            bar(m, g, x0, x1, 1.16f, 1.26f, 0, .06f, kSteel, kNoEnds);
            if (!i) continue;
            for (int j = 0; j < 3; ++j) bar(m, g, x0 - .28f + .2f * (float)j, x0 - .12f + .2f * (float)j, 1.26f, 13.2f, 0, j == 1 ? .20f : .13f, j == 1 ? kSteel : kSteel * .75f, kNoFoot);
            for (int j = 0; j < 4; ++j) bar(m, g, x0 - .30f + .04f * (float)j, x0 + .30f - .04f * (float)j, 13.2f + .3f * (float)j, 13.5f + .3f * (float)j, 0, .24f + .12f * (float)j, j & 1 ? kGold : kSteel);
            if (i & 1) sconce(h, g.moved(0, .20f), x0, 4.2f, 1.7f, Light::Tiers);
        }
        // Medallions of the trades between the pilasters, one to a bay.
        for (int i = 0; i < n; ++i) {
            const Vec3 o = g.at(step * ((float)i + .5f), 7.8f, 0);
            SimpleMeshData& d = h.thing(o).of(NySkin::Metal);
            rod(d, o, o + g.n * .06f, .85f, .82f, kBronze * 1.5f, 20); rod(d, o + g.n * .06f, o + g.n * .09f, .70f, .70f, Vec3(.13f, .12f, .11f), 20);
            const int t = (i + (w == 1 ? 0 : 4)) % 4, teeth = 10;
            if (t == 0) { rod(d, o + g.n * .09f, o + g.n * .14f, .36f, .36f, kGold, 16); for (int k = 0; k < teeth; ++k) { const float a = TWO_PI * (float)k / (float)teeth; const Vec3 v = g.r * std::cos(a) + kUp * std::sin(a); block(d, o + v * .43f + g.n * .115f, v * .09f, cross(v, g.n) * .06f, g.n * .025f, kGold); } }
            else if (t == 1) { for (float s : { -1.0f, 1.0f }) block(d, o + g.n * .12f + kUp * .02f, g.r * .05f + kUp * 0.0f, (kUp + g.r * s) * .32f, g.n * .025f, s < 0 ? kSteel : kGold); block(d, o + g.n * .14f + (kUp + g.r) * .32f, (g.r - kUp) * .15f, (kUp + g.r) * .06f, g.n * .04f, kGold); }
            else if (t == 2) { for (int k = 0; k < 4; ++k) block(d, o + g.n * .12f + g.r * (.17f * ((float)k - 1.5f)) + kUp * (.06f * (float)k - .18f), g.r * .07f, kUp * (.16f + .07f * (float)k), g.n * .025f, k & 1 ? kSteel : kGold); }
            else { for (int k = 0; k < 9; ++k) { const float a = PI * ((float)k + .5f) / 9.0f; const Vec3 v = g.r * std::cos(a) + kUp * std::sin(a); block(d, o - kUp * .22f + v * .42f + g.n * .115f, v * .20f, cross(v, g.n) * .02f, g.n * .02f, k & 1 ? kGold : kSteel); } rod(d, o - kUp * .22f + g.n * .09f, o - kUp * .22f + g.n * .15f, .17f, .17f, kGold, 14); }
        }
    }
    // The end wall with a way through either side of the desk.
    const Face e = inner(h.p, b, 2);
    std::vector<Gap> ways{ { .3f, 2.7f, 0, 3.0f }, { e.len - 2.7f, e.len - .3f, 0, 3.0f } };
    holed(stone, e, 0, e.len, 0, b.y1, ways, 0, kRoseDark * 1.3f);
    for (const Gap& g : ways) { reveal(stone, e, g, 2.0f, kRoseDark); casing(m, e, g, .16f, .08f, kSteel); flat(h, stone, b.u0 + g.x0, b.u0 + g.x1, b.v1, 36, .03f, true, kGranite); }
    for (const Gap& g : ways) sign(h, e.moved(0, .03f), .5f * (g.x0 + g.x1), 3.22f, .26f, "ELEVATORS", kBlack * 2, kGold, true);
    relief(h);
    cove(h, q, b, 14.4f, 3, 1.15f, .40f, kBronze * 2.6f, Vec3(.30f, .22f, .10f), kGold);
    // Gears and stars picked out in the middle of the ceiling.
    SimpleMeshData& g = h.form(mid, 18).of(NySkin::Metal);
    for (int i = 0; i < 5; ++i) {
        const Vec3 o = h.at(mid, 15.55f, 7.6f + 5.2f * (float)i);
        const float r = i & 1 ? 1.0f : 1.7f;
        for (int k = 0; k < 16; ++k) { const float a = TWO_PI * (float)k / 16.0f; const Vec3 v(std::sin(a), 0, std::cos(a)); block(g, o + v * (r * (k & 1 ? .62f : .72f)), v * (r * (k & 1 ? .22f : .30f)), cross(kUp, v) * (.035f * r), kUp * .02f, k & 1 ? kSteel : kGold); }
        rod(g, o, o - kUp * .06f, .26f * r, .22f * r, kGold, 16);
    }
    // Black, buff and rose, laid as rays that point at the desk.
    tiles(h, q.of(NySkin::Terrazzo), b, .03f, 1.2f, {}, [](int i, int k, int nu, int) { const int d = std::min(i, nu - 1 - i); return d == 0 ? kBlack * 2.4f : (d + k) % 4 == 0 ? kRose * 1.1f : (d + k) % 4 == 2 ? kVein * 1.1f : kGranite * 1.35f; });
    const Face desk = h.stand(mid, 0, 30.2f, kToFront);
    counter(h, desk, -2.6f, 2.6f, 1.1f, .75f, NySkin::Stone, kBlack * 2.6f, kVein, 0);
    for (int i = 0; i < 11; ++i) bar(h.thing(desk.o).of(NySkin::Metal), desk, -2.45f + .47f * (float)i, -2.36f + .47f * (float)i, .14f, 1.0f, 0, .03f, i & 1 ? kGold : kSteel, 0);
    till(h.thing(desk.o), desk, 1.8f, 1.1f, -.4f);
    for (float x : { -1.9f, .9f }) palm(h, mid + (x < 0 ? -5.7f : 5.7f), .03f, 29.0f, 1.9f, kBlack * 3);
    h.place(NyUse::Work, mid, 0, 29.0f, kToBack, "Information", kGuide);
    h.place(NyUse::Look, mid, 0, 25.5f, kToBack, "The tower in steel");
    for (float u : { b.u0 + .75f, b.u1 - .75f }) for (float v : { 9.0f, 19.0f }) {
        const Face k = h.stand(u, 0, v, u < mid ? kToRight : kToLeft);
        NyPart& t = h.thing(k.o);
        crate(t.of(NySkin::Stone), k, -1.2f, 1.2f, 0, .38f, -.32f, .32f, kBlack * 2.4f); crate(t.of(NySkin::Plaster), k, -1.22f, 1.22f, .38f, .48f, -.34f, .34f, Vec3(.30f, .05f, .04f), 0);
        solidOn(h.s, k, -1.2f, 1.2f, 0, .46f, -.32f, .32f);
        h.place(NyUse::Seat, u + (u < mid ? .75f : -.75f), 0, v, u < mid ? kToRight : kToLeft, "Lobby bench");
    }
    for (int i = 0; i < 3; ++i) pendant(h, h.at(mid, 15.5f, 7.6f + 10.4f * (float)i), 4.4f, .95f, Light::Tiers, 260);
    h.room({ b.u0, b.u1, 0, b.y1, 1.0f, 35.0f }, .30f, .35f, "Vandermeer lobby");
}

// ---------------------------------------------------------------- lift hall ---
void liftHall(Inside& h, std::vector<Box3>& voids) {
    const Box3& b = kLifts;
    const float mid = .5f * (b.u0 + b.u1);
    NyPart& q = h.form(mid, 49);
    const Face l = inner(h.p, b, 3), r = inner(h.p, b, 1);
    // Six doors to a side; the third on the left stands open: the express to the top.
    const Box3 car = lifts(h, l, 2.4f, 3.9f, 6, 3, 0, LiftArt::Sunrise);
    lifts(h, r, 2.4f, 3.9f, 6, -1, 0, LiftArt::Sunrise);
    voids.push_back(car);
    std::vector<Way> ways{ { 0, kLobby.u0 + .3f, kLobby.u0 + 2.7f, 0, 3.0f }, { 0, kLobby.u1 - 2.7f, kLobby.u1 - .3f, 0, 3.0f }, { 2, kPass.u0 + 1.6f, kPass.u1 - 1.6f, 0, 3.4f }, { 3, car.v0, car.v1, 0, 2.45f } };
    for (int e = 0; e < 2; ++e) for (int i = 0; i < 6; ++i) { if (!e && i == 3) continue; const Vec3 p = inPlan(h.p, (e ? r : l).at(2.4f + 3.9f * (float)i + .75f, 0, 0)); ways.push_back({ e ? 1 : 3, p.z - .75f, p.z + .75f, 0, 2.45f }); }
    Dress d; d.skin = NySkin::Stone; d.dadoSkin = NySkin::Stone; d.wall = kRose; d.dadoCol = kBlack * 2.2f; d.dado = .9f; d.trim = kGold * .8f; d.crown = .35f;
    walls(h, q, b, ways, d);
    cove(h, q, b, 4.6f, 2, 1.3f, .28f, kBronze * 2.6f, Vec3(.34f, .26f, .14f), kGold);
    tiles(h, q.of(NySkin::Terrazzo), b, .03f, 1.09f, {}, [](int i, int k, int nu, int nv) { const int e = std::min(std::min(i, nu - 1 - i), std::min(k, nv - 1 - k)); return e == 1 ? kBlack * 2.4f : e > 1 && (i + k) % 6 == 0 ? kRose * 1.1f : (i + k) & 1 ? kGranite * 1.35f : kVein; });
    for (const Face* f : { &l, &r }) for (int i = 0; i < 5; ++i) sconce(h, *f, 2.4f + 3.9f * (float)i + 2.75f, 2.35f, .85f, Light::Tiers);
    print(q.of(NySkin::GoldLeaf), l, 2.4f + 3.9f * 3 + .75f - .5f * textWidth("OBSERVATORY EXPRESS", .22f), 3.55f, .22f, "OBSERVATORY EXPRESS", .04f, kGold);
    static const char* bank[2] = { "FLOORS 2 TO 31", "FLOORS 32 TO 71" };
    // Two piers in the middle carry the names of the tenants, lit from behind.
    for (int i = 0; i < 2; ++i) {
        const float v = 43.0f + 12.0f * (float)i;
        h.s.solid(mid - 2.2f, mid + 2.2f, 0, 4.6f, v - .45f, v + .45f);
        h.s.box(q.of(NySkin::Stone), mid - 2.2f, mid + 2.2f, 0, 4.7f, v - .45f, v + .45f, kRoseDark);
        for (float t : { kToFront, kToBack }) {
            const Face f = h.stand(mid, 0, v, t).moved(0, .45f);
            NyPart& c = h.thing(f.o);
            bar(c.of(NySkin::Brushed), f, -1.9f, 1.9f, .85f, 3.35f, 0, .06f, kSteel, 0);
            panel(c.of(NySkin::Enamel), f, -1.8f, 1.8f, .95f, 3.25f, .065f, kBlack * 1.8f);
            print(c.of(NySkin::GoldLeaf), f, -.5f * textWidth(bank[i], .24f), 2.88f, .24f, bank[i], .08f, kGold);
            for (int k = 0; k < 22; ++k) { const float x = k % 2 ? .1f : -1.65f, y = 2.62f - .145f * (float)(k / 2); panel(c.glow, f, x, x + .5f + .75f * h.s.rnd(), y, y + .06f, .08f, Vec3(.60f, .52f, .34f)); panel(c.glow, f, x + 1.38f, x + 1.52f, y, y + .06f, .08f, Vec3(.60f, .52f, .34f)); }
        }
        h.place(NyUse::Look, mid, 0, v - 1.4f, kToBack, "Directory");
    }
    for (int i = 0; i < 6; ++i) pendant(h, h.at(mid + (i % 2 ? 9.4f : -9.4f), 5.12f, 40.5f + 8.4f * (float)(i / 2)), .75f, .42f, Light::Dish, 150);
    // Mind the way up: ropes in front of the express, a card on a stand.
    const Vec3 at_ = inPlan(h.p, l.at(2.4f + 3.9f * 3 + .75f, 0, -1.0f));
    stanchions(h, { h.at(b.u0 + 1.0f, 0, at_.z - 1.3f), h.at(b.u0 + 3.4f, 0, at_.z - 1.3f) }, Vec3(.32f, .04f, .04f));
    stanchions(h, { h.at(b.u0 + 1.0f, 0, at_.z + 1.3f), h.at(b.u0 + 3.4f, 0, at_.z + 1.3f) }, Vec3(.32f, .04f, .04f));
    h.lift(at_.x, 0, at_.z, kToRight, .5f * (kCore.u0 + kCore.u1), kDeckY, kCore.v0 + 1.0f, "Observatory, 254 m");
    h.room({ b.u0 - 2, b.u1, 0, b.y1, 34.5f, b.v1 }, .20f, .5f, "Lift hall");
}

// ------------------------------------------------------------------- arcade ---
void arcade(Inside& h) {
    const Box3 &b = kArcade, &p = kPass;
    NyPart &q = h.form(20, 94), &t = h.form(31, 76);
    Dress d; d.skin = NySkin::Stone; d.dadoSkin = NySkin::Stone; d.wall = kVein * 1.05f; d.dadoCol = kBlack * 2.2f; d.dado = .5f; d.trim = kGold * .8f; d.crown = .25f; d.crownOut = .2f; d.skirt = 0;
    Dress ends = d; ends.wallsDrawn = 1 | 4;
    walls(h, q, b, { { 0, p.u0, p.u1, 0, p.y1 } }, ends);
    // The street ends: three pairs of doors each, as outside.
    for (int w : { 1, 3 }) {
        const Face f = inner(h.p, b, w);
        std::vector<Gap> g;
        for (int i = 0; i < 3; ++i) { const float x = along(b, w, 93.9f + 2.8f * (float)(i - 1)); g.push_back({ x - 1.36f, x + 1.36f, 0, 4.4f }); }
        holed(q.of(NySkin::Bronze), f, 0, f.len, 0, b.y1, g, 0, kBronze * 1.8f);
    }
    for (int i = 0; i < 5; ++i) coffers(h, q, { b.u0 + 12.4f * (float)i, b.u0 + 12.4f * (float)(i + 1), 0, 0, b.v0, b.v1 }, b.y1 - .02f, 3, 2, .5f, .2f, kBronze * 2.6f, kCream, false);
    auto floor_ = [](int i, int k, int, int) { return (i + k) % 3 == 0 ? kBlack * 2.4f : (i - k + 60) % 3 == 0 ? kRose * 1.1f : kGranite * 1.4f; };
    tiles(h, q.of(NySkin::Terrazzo), b, .03f, 1.1f, {}, floor_);
    tiles(h, t.of(NySkin::Terrazzo), { p.u0, p.u1, 0, 0, p.v0, b.v0 }, .03f, 1.1f, {}, floor_);
    flat(h, q.of(NySkin::Stone), 0, b.u0, b.v0, b.v1, .03f, true, kGranite); flat(h, q.of(NySkin::Stone), b.u1, 63, b.v0, b.v1, .03f, true, kGranite);
    walls(h, t, { p.u0, p.u1, 0, p.y1, p.v0, b.v0 }, { { 0, p.u0 + 1.6f, p.u1 - 1.6f, 0, 3.4f }, { 1, 72.0f, 73.8f, 0, 2.7f } }, [&] { Dress e = d; e.wallsDrawn = 1 | 2 | 8; return e; }());
    coffers(h, t, { p.u0, p.u1, 0, 0, p.v0, b.v0 }, p.y1 - .02f, 2, 8, .5f, .2f, kBronze * 2.6f, kCream, false);
    // Windows let into both long walls: shoes, hats, papers, scent.
    const Face n = inner(h.p, b, 0), s = inner(h.p, b, 2), pl = inner(h.p, { p.u0, p.u1, 0, p.y1, p.v0, b.v0 }, 3);
    static const char* name[7] = { "SHOE REPAIR", "NOVELTIES", "HATS", "PERFUME", "SHIRTS", "CANDY", "CAMERAS" };
    static const Goods kind[7] = { Goods::Boxes, Goods::Tins, Goods::Hats, Goods::Bottles, Goods::Boxes, Goods::Sweets, Goods::Tins };
    static const Vec3 paint[4] = { { .22f, .045f, .035f }, { .045f, .10f, .08f }, { .06f, .06f, .14f }, { .16f, .11f, .04f } };
    for (int i = 0; i < 10; ++i) {
        const bool far_ = i >= 5;
        const Face& f = i < 5 ? s : i < 9 ? n : pl;
        const float w = 6.0f, x = i < 5 ? 3.4f + 11.8f * (float)i : i < 7 ? 5.0f + 11.0f * (float)(i - 5) : i < 9 ? 38.6f + 11.0f * (float)(i - 7) : 16.0f;
        NyPart& c = h.thing(f.at(x + 3, 0, .3f));
        const Vec3 col = paint[(i * 3 + (far_ ? 1 : 0)) % 4];
        stock(h, f, x + .1f, x + w - .1f, .85f, 3, .58f, .32f, kind[i % 7], kWalnut * 1.6f);
        for (const Gap& g : { Gap{ x - .1f, x + w + .1f, .0f, .80f }, Gap{ x - .1f, x + w + .1f, 2.75f, 3.5f } }) bar(c.of(NySkin::Wood), f, g.x0, g.x1, g.y0, g.y1, 0, .52f, col, 0);
        for (int k = 0; k <= 3; ++k) bar(c.of(NySkin::Bronze), f, x + w * (float)k / 3.0f - .05f, x + w * (float)k / 3.0f + .05f, .80f, 2.75f, k % 3 ? .44f : 0, .52f, kBrass, kNoTop | kNoFoot);
        print(c.of(NySkin::GoldLeaf), f, x + .5f * (w - textWidth(name[i % 7], .34f)), 2.96f, .34f, name[i % 7], .53f, kGold);
        panel(c.glow, f, x + .2f, x + w - .2f, 2.66f, 2.74f, .43f, kWarm * .7f);
        solidOn(h.s, f, x - .1f, x + w + .1f, 0, 3.5f, 0, .52f);
        if (i == 1 || i == 6) { const Vec3 at_ = inPlan(h.p, f.at(x + 3, 0, 1.5f)); h.place(NyUse::Shop, at_.x, 0, at_.z, i < 5 ? kToBack : kToFront, name[i % 7], (int)(i == 1 ? ShopKind::Hardware : ShopKind::Electronics)); }
    }
    // Bills for what is on in town, on the wall across from the hats.
    const Face pr = inner(h.p, { p.u0, p.u1, 0, p.y1, p.v0, b.v0 }, 1);
    for (int i = 0; i < 3; ++i) painting(h, pr, 2.4f + 3.6f * (float)i, 1.0f, 1.7f, 2.4f, i == 0 ? Picture::Discs : i == 1 ? Picture::Hills : Picture::Bars, kGold);
    for (int i = 0; i < 2; ++i) painting(h, pr, 20.5f + 3.6f * (float)i, 1.0f, 1.7f, 2.4f, i ? Picture::Harbour : Picture::Discs, kGold);
    painting(h, pl, 4.6f, 1.0f, 1.7f, 2.4f, Picture::Strokes, kGold); painting(h, pl, 9.4f, 1.0f, 1.7f, 2.4f, Picture::Portrait, kGold);
    for (int i = 0; i < 5; ++i) pendant(h, h.at(6.7f + 12.4f * (float)i, b.y1, 93.9f), .7f, .40f, Light::Dish, 150);
    for (float v : { 68.0f, 82.0f }) pendant(h, h.at(31.5f, p.y1, v), .6f, .36f, Light::Dish, 140);
    h.room({ 0, 63, 0, b.y1, b.v0, b.v1 }, .22f, .45f, "Vandermeer arcade");
    h.room({ p.u0, p.u1, 0, p.y1, p.v0, p.v1 - .4f }, .20f, .5f, "Vandermeer arcade");
}

void lunchRoom(Inside& h) {
    const Box3& b = kLunch;
    NyPart& q = h.thing(42, 73);
    Dress d; d.wall = Vec3(.52f, .46f, .33f); d.dadoSkin = NySkin::Stone; d.dadoCol = Vec3(.10f, .24f, .20f); d.dado = 1.25f; d.trim = kSteel; d.crown = .2f; d.crownOut = .15f;
    walls(h, q, b, { { 3, 72.0f, 73.8f, 0, 2.7f } }, d);
    const Face jamb = h.p.left(kPass.u1, 0, 100);                  // the doorway, seen from the passage
    reveal(q.of(NySkin::Brushed), jamb, { 100 - 73.8f, 100 - 72.0f, 0, 2.7f }, b.u0 - kPass.u1, kSteel);
    casing(q.of(NySkin::Brushed), jamb, { 100 - 73.8f, 100 - 72.0f, 0, 2.7f }, .14f, .08f, kSteel);
    sign(h, jamb, 100 - 72.9f, 3.05f, .36f, "LUNCH ROOM", Vec3(.05f, .14f, .12f), Vec3(.80f, .50f, .14f), true);
    flat(h, q.of(NySkin::Plaster), b.u0, b.u1, b.v0, b.v1, b.y1 - .02f, false, kCream);
    tiles(h, q.of(NySkin::Lino), { kPass.u1, b.u1, 0, 0, b.v0, b.v1 }, .035f, .5f, { { kPass.u1, b.u0, 0, 0, b.v0, 72.0f }, { kPass.u1, b.u0, 0, 0, 73.8f, b.v1 } }, [](int i, int k, int, int) { return (i + k) & 1 ? kMarble * .8f : Vec3(.10f, .24f, .20f); });
    // A counter the length of the room, stools bolted down in front of it.
    const Face c = h.p.left(b.u1 - 2.6f, 0, b.v1);
    counter(h, c, .6f, 11.2f, 1.02f, .65f, NySkin::Brushed, kSteel * .8f, Vec3(.36f, .06f, .045f), 0);
    for (int i = 0; i < 24; ++i) bar(q.of(NySkin::Brushed), c, .75f + .43f * (float)i, .87f + .43f * (float)i, .14f, .9f, 0, .03f, kSteel * 1.15f, 0);
    for (int i = 0; i < 9; ++i) chair(q, { c.at(1.2f + 1.17f * (float)i, .035f, .55f), c.r, -c.n, 0 }, Seat::Stool, Vec3(.10f, .24f, .20f));
    const Face back = inner(h.p, b, 1);
    crate(q.of(NySkin::Brushed), back, .6f, 12.4f, 0, .95f, .02f, .55f, kSteel * .9f);
    solidOn(h.s, back, .6f, 12.4f, 0, .95f, 0, .55f, Surface::Metal);
    for (int i = 0; i < 2; ++i) lathe(q.of(NySkin::Brushed), back.at(2.0f + 1.0f * (float)i, .95f, .3f), { { .20f, 0 }, { .22f, .08f }, { .22f, .55f }, { .10f, .70f }, { .03f, .74f }, { .04f, .84f }, { 0, .86f } }, kSteel * 1.15f, 14);
    for (int i = 0; i < 4; ++i) { const Vec3 o = back.at(7.6f + .6f * (float)i, 1.12f, .3f); lathe(q.of(NySkin::Metal), o - kUp * .17f, { { .10f, 0 }, { .02f, .03f }, { .02f, .15f }, { .20f, .17f }, { .20f, .19f }, { 0, .19f } }, kSteel, 12); lathe(q.of(NySkin::Plaster), o + kUp * .02f, { { .16f, 0 }, { .17f, .08f }, { .12f, .13f }, { 0, .15f } }, i % 3 == 0 ? Vec3(.55f, .34f, .12f) : i % 3 == 1 ? Vec3(.40f, .07f, .07f) : kLinen, 12); }
    stock(h, back, 4.4f, 7.0f, 1.45f, 2, .42f, .26f, Goods::Tins, kSteel * .7f);
    // The card on the wall.
    panel(q.of(NySkin::Metal), back, 8.0f, 12.0f, 1.9f, 3.3f, .03f, kBlack * 1.6f); casing(q.of(NySkin::Metal), back, { 8.0f, 12.0f, 1.9f, 3.3f }, .07f, .05f, kSteel);
    static const char* line[8] = { "COFFEE", "2", "EGG ON RYE", "6", "SOUP", "4", "CHERRY PIE", "5" };
    for (int i = 0; i < 4; ++i) { print(q.of(NySkin::Linen), back, 8.2f, 2.96f - .31f * (float)i, .19f, line[2 * i], .035f, kLinen); print(q.of(NySkin::Linen), back, 11.5f, 2.96f - .31f * (float)i, .19f, line[2 * i + 1], .035f, Vec3(.75f, .55f, .15f)); }
    till(q, { c.at(10.6f, 0, 0), c.r, c.n, 0 }, 0, 1.02f, -.3f);
    for (int i = 0; i < 7; ++i) { const Vec3 o = c.at(1.5f + 1.17f * (float)i, 1.02f, -.22f); lathe(q.of(NySkin::Plaster), o, { { .03f, 0 }, { .05f, .08f }, { .045f, .08f }, { .02f, .02f } }, kLinen, 8); if (i % 2) crate(q.of(NySkin::Metal), { o, c.r, c.n, 0 }, .25f, .37f, 0, .14f, -.05f, .05f, kSteel, 0); }
    for (int i = 0; i < 3; ++i) {
        const Vec3 o = h.at(41.5f, .035f, 70.2f + 3.3f * (float)i);
        roundTable(h.thing(o), o, .48f, Vec3(.36f, .06f, .045f), false);
        h.s.out.solid(o + kUp * .37f, Vec3(.4f, .37f, .4f), Surface::Metal);
        for (int k = 0; k < 4; ++k) { Face s = h.stand(41.5f, .035f, 70.2f + 3.3f * (float)i, .785f + .5f * PI * (float)k); s.o = s.at(0, 0, -.8f); chair(h.thing(o), s, Seat::Shell, k & 1 ? Vec3(.10f, .24f, .20f) : kLinen); }
        lathe(h.thing(o).of(NySkin::Brushed), o + kUp * .74f, { { .04f, 0 }, { .045f, .10f }, { 0, .14f } }, kSteel, 7);
    }
    // Booths along the near wall.
    const Face w = inner(h.p, b, 0), z = inner(h.p, b, 2);
    for (int i = 0; i < 6; ++i) {
        const Face& f = i < 3 ? w : z;
        const float x = i < 3 ? 1.6f + 2.35f * (float)i : f.len - 1.6f - 2.35f * (float)(i - 3);
        NyPart& t = h.thing(f.at(x, 0, .8f));
        for (float e : { -1.0f, 1.0f }) { crate(t.of(NySkin::Plaster), f, e < 0 ? x - 1.05f : x + .55f, e < 0 ? x - .55f : x + 1.05f, 0, .46f, .05f, 1.35f, Vec3(.34f, .06f, .045f)); crate(t.of(NySkin::Plaster), f, e < 0 ? x - 1.15f : x + 1.03f, e < 0 ? x - 1.03f : x + 1.15f, 0, 1.15f, .05f, 1.35f, Vec3(.28f, .05f, .04f)); }
        crate(t.of(NySkin::Brushed), f, x - .36f, x + .36f, .72f, .76f, .05f, 1.25f, kSteel, 0); rod(t.of(NySkin::Brushed), f.at(x, 0, .75f), f.at(x, .72f, .75f), .05f, .05f, kSteel, 8);
        solidOn(h.s, f, x - 1.15f, x + 1.15f, 0, .95f, 0, 1.35f);
        sconce(h, f, x, 2.0f, .7f, Light::Tiers);
    }
    for (float v : { 70.0f, 77.0f }) pendant(h, h.at(43.5f, b.y1, v), .8f, .30f, Light::Globe, 140);
    h.place(NyUse::Shop, b.u1 - 3.7f, 0, 73.4f, kToRight, "Lunch room", (int)ShopKind::Diner);
    h.place(NyUse::Seat, b.u1 - 3.5f, 0, 76.0f, kToRight, "Counter stool");
    h.room({ kPass.u1 + .05f, b.u1, 0, b.y1, b.v0, b.v1 }, .20f, .55f, "Lunch room");
}

// -------------------------------------------------------------- 254 m up ---
void telescope(Inside& h, const Face& f) {                          // looks along the face's normal
    SimpleMeshData& m = h.thing(f.o).of(NySkin::Metal);
    lathe(m, f.o, { { .22f, 0 }, { .20f, .05f }, { .07f, .12f }, { .06f, 1.10f }, { .10f, 1.16f } }, kIron * 2, 10);
    const Vec3 c = f.at(0, 1.42f, 0), d = normalize(f.n - kUp * .10f), up = cross(d, f.r);
    block(m, c - d * .02f, f.r * .17f, up * .15f, d * .20f, kSteel * 1.1f);
    for (float e : { -.09f, .09f }) { rod(m, c + f.r * e + d * .16f, c + f.r * e + d * .42f, .065f, .085f, kSteel, 10); rod(m, c + f.r * e - d * .20f, c + f.r * e - d * .30f, .035f, .045f, kBlack, 8); }
    block(m, c - kUp * .20f, f.r * .06f, kUp * .07f, f.n * .06f, kBrass);
    h.s.out.solid(f.at(0, .8f, 0), Vec3(.18f, .8f, .18f), Surface::Metal);
}
void deck(Inside& h, float bay, float pier) {
    const float cu = 31.5f, cv = 64;
    const Box3 all{ cu - 14, cu + 14, 0, 0, cv - 18, cv + 18 };
    tiles(h, h.form(cu, cv).of(NySkin::Pavement), { all.u0 + .4f, all.u1 - .4f, 0, 0, all.v0 + .4f, all.v1 - .4f }, kDeckY + .05f, 1.5f, { { kLounge.u0 - .5f, kLounge.u1 + .5f, 0, 0, kLounge.v0 - .5f, kLounge.v1 + .5f } }, [](int i, int k, int, int) { return Vec3(.44f, .40f, .35f) * ((i + k) & 1 ? 1.0f : .86f); });
    static const char* way[4] = { "THE HUDSON", "DOWNTOWN", "THE SOUND", "UPTOWN" };
    for (int i = 0; i < 4; ++i) {
        const Face o = h.p.wall(i, all.u0, all.u1, all.v0, all.v1);
        const Face f{ o.at(o.len, 0, -.40f), -o.r, -o.n, o.len };    // the parapet's inner side
        SimpleMeshData &m = h.form(cu, cv).of(NySkin::Stone), &t = h.thing(f.at(.5f * f.len, 0, 0)).of(NySkin::Metal);
        panel(m, f, .4f, f.len - .4f, kDeckY, kDeckY + 1.36f, 0, kLime * .9f);
        crate(m, f, .4f, f.len - .4f, kDeckY + 1.30f, kDeckY + 1.42f, -.30f, .10f, kLime, 0);
        const int n = std::max(1, (int)std::lround((o.len - pier) / bay));
        for (int k = 0; k <= n; ++k) { const float x = (o.len - pier) * (float)k / (float)n; if (k && k < n) bar(m, f, x, x + pier, kDeckY + 1.42f, kDeckY + 1.9f, 0, .02f, kLime, kNoFoot); }
        solidOn(h.s, f, -.4f, f.len + .4f, kDeckY - .5f, kDeckY + 1.42f, -.4f, .55f, Surface::Stone);
        solidOn(h.s, f, -.4f, f.len + .4f, kDeckY + 1.42f, kDeckY + 4.5f, .35f, .55f, Surface::Metal);
        // A sloping plate names what one is looking at.
        for (float x : { .30f * f.len, .70f * f.len }) { block(t, f.at(x, kDeckY + 1.12f, .30f), f.r * .75f, kUp * .02f - f.n * .0f, f.n * .20f - kUp * .06f, kBronze * 1.6f); }
        print(t, { f.o, f.r, f.n, 0 }, .5f * f.len - .5f * textWidth(way[i], .26f), kDeckY + .85f, .26f, way[i], .03f, kBronze);
        for (float x : { .18f, .5f, .82f }) {
            const Face g{ f.at(x * f.len, kDeckY + .05f, .95f), -f.r, -f.n, 0 };
            telescope(h, g);
            const Vec3 at_ = inPlan(h.p, g.at(0, 0, -.75f));
            if (x == .5f || (i & 1)) h.place(NyUse::Look, at_.x, kDeckY, at_.z, i == 0 ? kToFront : i == 1 ? kToRight : i == 2 ? kToBack : kToLeft, "Telescope");
        }
    }
    for (float u : { all.u0 + 3.2f, all.u1 - 3.2f }) for (float v : { all.v0 + 3.6f, all.v1 - 3.6f }) {
        rod(h.thing(u, v).of(NySkin::Brushed), h.at(u, kDeckY, v), h.at(u, kDeckY + 3.2f, v), .06f, .05f, kSteel, 8);
        pendant(h, h.at(u, kDeckY + 3.45f, v), .15f, .30f, Light::Globe, 130);
        h.s.solid(u - .1f, u + .1f, kDeckY, kDeckY + 2.6f, v - .1f, v + .1f, Surface::Metal);
    }
}
void lounge(Inside& h) {
    const Box3 &b = kLounge, &c = kCore;
    const float mid = .5f * (b.u0 + b.u1), y = b.y0;
    NyPart& q = h.form(mid, 64);
    SimpleMeshData &m = q.of(NySkin::Metal), &stone = q.of(NySkin::Stone);
    // The windows as they are outside; a door in the middle of front and back.
    Grid g;
    g.bay = 3.4f; g.pier = .8f; g.panes = 1;
    for (int w = 0; w < 4; ++w) {
        const Face f = inner(h.p, b, w);
        lining(stone, m, f, -.5f, f.len + .5f, y + 4, y + 8, 1, g, .1f, kVein, kSteel);
        if (w & 1) { lining(stone, m, f, -.5f, f.len + .5f, y, y + 4, 1, g, .1f, kVein, kSteel); }
        else {
            lining(stone, m, f, -.5f, 6.78f, y, y + 4, 1, g, .1f, kVein, kSteel);
            lining(stone, m, f, 9.22f, f.len + .5f, y, y + 4, 1, g, .1f, kVein, kSteel);
            panel(stone, f, 6.78f, 9.22f, y + 2.7f, y + 4, 0, kVein);
            reveal(m, f, { 6.78f, 9.22f, y, y + 2.7f }, .5f, kSteel);
            facing(stone, kUp, f.at(6.78f, y + .055f, -.6f), f.at(9.22f, y + .055f, -.6f), f.at(9.22f, y + .055f, 0), f.at(6.78f, y + .055f, 0), kBlack * 2.4f);
            sign(h, f, 8.0f, y + 2.95f, .26f, "OPEN DECK", kBlack * 1.6f, kGold, true);
        }
        bar(m, f, 0, f.len, y + 4.02f, y + 4.20f, 0, .10f, kGold * .9f, kNoEnds);
    }
    tiles(h, q.of(NySkin::Terrazzo), { b.u0 - .05f, b.u1 + .05f, 0, 0, b.v0 - .05f, b.v1 + .05f }, y + .055f, 1.0f, { { c.u0, c.u1, 0, 0, c.v0, c.v1 } }, [](int i, int k, int nu, int nv) { const int e = std::min(std::min(i, nu - 1 - i), std::min(k, nv - 1 - k)); return e == 2 ? kBlack * 2.4f : (i + k) & 1 ? kRose : kVein; });
    cove(h, q, b, b.y1 - 1.1f, 3, .9f, .34f, kCream, Vec3(.10f, .15f, .20f), kSteel);
    for (int i = 0; i < 16; ++i) { const float a = TWO_PI * (float)i / 16.0f; const Vec3 d(std::sin(a), 0, std::cos(a)); block(m, h.at(mid, b.y1 - .14f, 64) + d * (i & 1 ? 2.2f : 3.0f), d * (i & 1 ? 1.4f : 2.2f), cross(kUp, d) * .05f, kUp * .02f, i & 1 ? kSteel : kGold); }
    // The lifts stand in the middle, in a case of black glass and steel.
    const Face f = h.p.front(c.u0, c.u1, c.v0);
    const Box3 car = lifts(h, f, .55f, 2.2f, 3, 1, y, LiftArt::Sunrise);
    mass(h.s, c, { car });
    std::vector<Gap> gaps;
    for (int i = 0; i < 3; ++i) gaps.push_back({ .55f + 2.2f * (float)i, 2.05f + 2.2f * (float)i, y, y + 2.45f });
    holed(stone, f, 0, f.len, y, c.y1, gaps, 0, kBlack * 2.4f);
    for (int w = 1; w < 4; ++w) { const Face s = h.p.wall(w, c.u0, c.u1, c.v0, c.v1); panel(stone, s, 0, s.len, y, c.y1, 0, kBlack * 2.4f); for (float x = 0; x < s.len; x += .9f) bar(m, s, x, x + .06f, y, c.y1, 0, .05f, kSteel, kNoFoot | kNoTop); }
    h.s.box(stone, c.u0, c.u1, c.y1 - .01f, c.y1, c.v0, c.v1, kBlack * 2.4f);
    band(m, h.p, c.u0, c.u1, c.v0, c.v1, c.y1 - .5f, { { 0, 0 }, { .12f, .1f }, { .12f, .2f }, { .24f, .25f }, { .24f, .4f }, { .1f, .5f }, { -.3f, .5f } }, kSteel);
    const Vec3 in = inPlan(h.p, f.at(3.5f, 0, -1.0f)), hall = inPlan(h.p, inner(h.p, kLifts, 3).at(2.4f + 3.9f * 3 + .75f, 0, -1.0f));
    h.lift(in.x, y, in.z, kToFront, hall.x, 0, hall.z, "Down to the lobby");
    // Behind them the counter: views on cards, towers in tin.
    const Face wall = h.p.back(c.u0, c.u1, c.v1);
    {
        Face up = wall; up.o.y = y;
        for (int i = 0; i < 3; ++i) stock(h, up, .1f + 2.28f * (float)i, 2.33f + 2.28f * (float)i, .55f, 4, .46f, .32f, i == 1 ? Goods::Papers : i ? Goods::Tins : Goods::Boxes, kWalnut * 1.6f);
        sign(h, up, 3.5f, 2.75f, .34f, "SOUVENIRS", kBlack * 1.6f, kGold, true);
        const Face t{ up.at(3.5f, 0, 1.9f), up.r, up.n, 0 };
        counter(h, t, -2.4f, 2.4f, 1.02f, .6f, NySkin::Stone, kRoseDark, kVein, 5);
        till(h.thing(t.o), t, 1.7f, 1.02f, -.3f);
        for (int i = 0; i < 9; ++i) { const Vec3 o = t.at(-2.0f + .36f * (float)i, 1.02f, -.2f); SimpleMeshData& tin = h.thing(o).of(NySkin::Metal); block(tin, o + kUp * .05f, h.p.r * .035f, kUp * .05f, h.p.in * .035f, kSteel); block(tin, o + kUp * .17f, h.p.r * .022f, kUp * .07f, h.p.in * .022f, kSteel * 1.1f); lathe(tin, o + kUp * .24f, { { .010f, 0 }, { 0, .10f } }, kGold, 5); }
    }
    h.place(NyUse::Shop, mid, y, c.v1 + 2.9f, kToFront, "Souvenirs", (int)ShopKind::Books);
    // Armchairs at the corners, facing the glass.
    for (float e : { -1.0f, 1.0f }) for (float d : { -1.0f, 1.0f }) {
        const float u = mid + e * 5.9f, v = 64 + d * 5.6f;
        const Vec3 o = h.at(u, y + .035f, v);
        roundTable(h.thing(o), o, .38f, kBlack * 3, false);
        h.s.out.solid(o + kUp * .37f, Vec3(.3f, .37f, .3f), Surface::Stone);
        for (float t : { -.5f, .5f }) { const float a = (e > 0 ? kToRight : kToLeft) + t * d * 1.6f; Face s = h.stand(u, y + .035f, v, a); s.o = s.at(0, 0, -1.05f); chair(h.thing(o), s, Seat::Club, Vec3(.10f, .17f, .20f)); h.s.out.solid(s.at(0, .22f, 0), Vec3(.40f, .22f, .40f), Surface::Wood); }
    }
    for (float v : { 58.6f, 69.4f }) pendant(h, h.at(mid, b.y1 - .2f, v), 2.4f, .8f, Light::Tiers, 210);
    h.room({ b.u0 - .5f, b.u1 + .5f, y, b.y1, b.v0 - .5f, b.v1 + .5f }, .34f, .5f, "Observatory lounge");
}
}

void spireHalls(Site& s) {
    Inside h(s, 45, 70), hall(s, 30, 40), side(s, 26, 40), lunch(s, 12, 16), top(s, 30, 40);
    std::vector<Box3> voids{ kLobby, kLifts, kPass, kArcade, kLunch };
    const float mid = 31.5f;
    for (const Gap& g : { Gap{ mid - 6.6f, mid - 3.9f, 0, 3.9f }, Gap{ mid - 2.9f, mid + 2.9f, 0, 3.9f }, Gap{ mid + 3.9f, mid + 6.6f, 0, 3.9f } }) voids.push_back({ g.x0, g.x1, 0, 3.9f, 1.0f, 2.5f });
    for (float u : { kLobby.u0 + .3f, kLobby.u1 - 2.7f }) voids.push_back({ u, u + 2.4f, 0, 3.0f, 33.5f, 36.5f });
    voids.push_back({ kPass.u1 - .2f, kLunch.u0 + .2f, 0, 2.7f, 72.0f, 73.8f });
    for (int i = 0; i < 3; ++i) for (float u : { -1.0f, 62.0f }) voids.push_back({ u, u + 2, 0, 4.4f, 93.9f + 2.8f * (float)(i - 1) - 1.36f, 93.9f + 2.8f * (float)(i - 1) + 1.36f });
    lobby(h);
    liftHall(hall, voids);
    arcade(side);
    lunchRoom(lunch);
    // The lift hall's wall to the passage is thicker than the passage's own mouth.
    voids[2] = { kPass.u0, kPass.u1, 0, kPass.y1, kPass.v0 + .5f, kPass.v1 };
    voids.push_back({ kPass.u0 + 1.6f, kPass.u1 - 1.6f, 0, 3.4f, 61.5f, 63.0f });
    mass(s, { 0, 63, 0, 25, 1.6f, 126 }, voids);
    for (float u : { 0.0f, 39.5f }) s.solid(u, u + 23.5f, 0, 25, 0, 1.6f);
    // At the top: walls round the lounge with a door each way, a lid over it.
    std::vector<Box3> up{ { kLounge.u0, kLounge.u1, kDeckY, kLounge.y1, kLounge.v0, kLounge.v1 } };
    for (float v : { 55.0f, 71.8f }) up.push_back({ 30.28f, 32.72f, kDeckY, kDeckY + 2.7f, v, v + 1.2f });
    mass(s, { 23, 40, kDeckY, kDeckY + 9, 55.5f, 72.5f }, up);
    lounge(top);
    deck(top, 5.2f, 1.5f);
}

} } // namespace pm::nya
