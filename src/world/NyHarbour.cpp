#include "NyHarbour.h"
#include "NyHarbourBoats.h"
#include "NyHarbourFar.h"
#include "NyHarbourPiers.h"

namespace pm {
namespace nyharbour {
// ============================ what a pier is made of ==========================
void Quay::piles(const Vec3& a, const Vec3& b, float every, float top, float r) {
    const int n = std::max(1, (int)std::lround(length(b - a) / every));
    for (int i = 0; i <= n; ++i) {
        const Vec3 p = lerp(a, b, (float)i / (float)n);
        rod(of(p, NySkin::PierTimber), Vec3(p.x, kBed, p.z), Vec3(p.x, top + pick(rng, -.05f, .05f), p.z), r * 1.1f, r, kPile * pick(rng, .8f, 1.3f), 7);
    }
}

void Quay::deck(float x0, float x1, float z0, float z1, bool boards, const Vec3& col, bool alongX) {
    const float t = .28f;
    d.solid(Vec3(.5f * (x0 + x1), .5f * (kDeck + kBed), .5f * (z0 + z1)), Vec3(.5f * (x1 - x0), .5f * (kDeck - kBed), .5f * (z1 - z0)), boards ? Surface::Wood : Surface::Concrete);
    const float u0 = alongX ? x0 : z0, u1 = alongX ? x1 : z1, v0 = alongX ? z0 : x0, v1 = alongX ? z1 : x1;
    auto at = [&](float u, float y, float v) { return alongX ? Vec3(u, y, v) : Vec3(v, y, u); };
    const int bays = std::max(1, (int)std::lround((u1 - u0) / 20.0f));
    for (int i = 0; i < bays; ++i) {
        const float a = lerpf(u0, u1, (float)i / (float)bays), b = lerpf(u0, u1, (float)(i + 1) / (float)bays);
        const Vec3 c = at(.5f * (a + b), kDeck - .04f - .5f * t, .5f * (v0 + v1)), h = at(.5f * (b - a), .5f * t, .5f * (v1 - v0));
        box(of(c, boards ? NySkin::Wood : NySkin::Pavement), c, Vec3(std::fabs(h.x), .5f * t, std::fabs(h.z)), boards ? col * .45f : col * .7f);
        // Boards, no two the same grey; or slabs with a joint between them.
        const int n = std::max(1, (int)std::lround((b - a) / (boards ? .8f : 5.0f)));
        const float step = (b - a) / (float)n;
        for (int k = 0; k < n; ++k) {
            const float p = a + step * (float)k + .02f, q = p + step - .04f;
            facing(of(c, boards ? NySkin::Wood : NySkin::Pavers), kUp, at(p, kDeck, v0), at(q, kDeck, v0), at(q, kDeck, v1), at(p, kDeck, v1), col * pick(rng, .82f, 1.14f));
        }
        for (float s : { v0 + .25f, v1 - .25f }) {                    // the sill the boards sit on
            const Vec3 e = at(.5f * (a + b), kDeck - .5f, s);
            box(of(c, NySkin::Wood), e, Vec3(alongX ? .5f * (b - a) : .24f, .24f, alongX ? .24f : .5f * (b - a)), kPile * 1.5f);
        }
    }
    const int rows = std::max(2, (int)std::lround((v1 - v0) / 7.0f) + 1);
    for (int i = 0; i < rows; ++i) {
        const float v = lerpf(v0 + .25f, v1 - .25f, (float)i / (float)(rows - 1));
        const bool edge = i == 0 || i == rows - 1;
        piles(at(u0 + .4f, 0, v), at(u1 - .4f, 0, v), edge ? 3.4f : 7.0f, kDeck - .3f);
    }
}

void Quay::entry(float z, float half, const char* name, const Vec3& paint) {
    const Vec3 at(763, 0, z);
    doors.push_back({ z - half - 1.2f, z + half + 1.2f });
    stairs(d, of(at, NySkin::Granite), Vec3(761.8f, 0, z), Vec3(1, 0, 0), 2 * half, kDeck, 2.4f, 6, kGranite, 0.0f);
    // The landing covers the railing and runs back to the first pile.
    box(of(at, NySkin::Granite), Vec3(765.1f, .5f * kDeck, z), Vec3(.9f, .5f * kDeck, half + .3f), kGranite);
    d.solid(Vec3(765.1f, .5f * kDeck, z), Vec3(.9f, .5f * kDeck, half + .3f));
    for (float s : { -1.0f, 1.0f }) {
        const float w = z + s * (half + .3f);
        box(of(at, NySkin::Granite), Vec3(763.0f, .72f, w), Vec3(1.35f, .72f, .28f), kGranite * .92f);
        box(of(at, NySkin::Granite), Vec3(763.0f, 1.49f, w), Vec3(1.45f, .05f, .34f), kGranite * 1.12f);
        d.solid(Vec3(763.0f, .77f, w), Vec3(1.4f, .77f, .31f));
        // A square gatepost with a lantern on it, and the board between the two.
        const Vec3 p(765.2f, kDeck, w);
        SimpleMeshData& m = of(p, NySkin::Metal);
        box(m, p + kUp * 2.3f, Vec3(.16f, 2.3f, .16f), paint);
        box(m, p + kUp * .3f, Vec3(.24f, .3f, .24f), paint);
        d.solid(p + kUp * 2.3f, Vec3(.2f, 2.3f, .2f), Surface::Metal);
        lathe(big.at(p).glow, p + kUp * 4.62f, { { .12f, 0 }, { .19f, .42f } }, Vec3(.8f, .62f, .38f), 6);
        lathe(m, p + kUp * 5.04f, { { .25f, 0 }, { .06f, .22f }, { 0, .3f } }, paint, 6);
        d.lamps.push_back({ p + kUp * 4.8f, Vec3(1, .78f, .50f), 200, 17, 66, 22 });
    }
    const Vec3 c(765.2f, kDeck + 3.75f, z);
    SimpleMeshData& m = of(c, NySkin::Metal);
    box(m, c, Vec3(.06f, .48f, half + .14f), paint);
    for (float y : { -.52f, .52f }) box(m, c + kUp * y, Vec3(.10f, .05f, half + .14f), Vec3(.50f, .38f, .14f));
    const float high = std::min(.58f, 1.85f * half / (.95f * (float)std::strlen(name)));
    for (float s : { -1.0f, 1.0f }) text(m, c + Vec3(s * .075f, -.5f * high, 0), Vec3(s, 0, 0), high, name, Vec3(.66f, .60f, .44f));
}

void Quay::railRun(const Vec3& a, const Vec3& b, const std::vector<std::pair<float, float>>& gaps) {
    const float len = length(b - a);
    const Vec3 u = normalizeSafe(b - a, Vec3(1, 0, 0));
    float from = 0;
    auto run = [&](float p, float q) {
        for (float s = p; q - s > .3f; ) {                             // in pieces, so a patch stays small
            const float e = q - s < 32 ? q : s + 24;
            rail(d, small(a + u * (.5f * (s + e)), NySkin::Metal), a + u * s, a + u * e, kRailing);
            s = e;
        }
    };
    for (const auto& g : gaps) { run(from, g.first); from = g.second; }
    run(from, len);
}

void Quay::bollard(const Vec3& at) {
    lathe(small(at, NySkin::Enamel), at, { { .26f, 0 }, { .24f, .06f }, { .15f, .14f }, { .14f, .42f }, { .25f, .52f }, { .23f, .62f }, { 0, .66f } }, kBlack, 10);
    d.solid(at + kUp * .33f, Vec3(.2f, .33f, .2f), Surface::Metal);
}
void Quay::rope(const Vec3& a, const Vec3& b, float sag) {
    const int n = 8;
    auto at = [&](int i) { const float t = (float)i / n; return lerp(a, b, t) - kUp * (4 * sag * t * (1 - t)); };
    for (int i = 0; i < n; ++i) beam(small((a + b) * .5f, NySkin::Wood), at(i), at(i + 1), .04f, Vec3(.42f, .35f, .23f));
}
void Quay::waterStairs(const Vec3& top, const Vec3& dir, float wide) {
    // Down past the lowest tide by a metre: a swimmer finds the bottom step under him.
    const int n = 14;
    const float rise = .19f, run = .34f;
    const Vec3 foot = top + dir * (run * n) - kUp * (rise * n);
    stairs(d, of(top, NySkin::Planks), foot, -dir, wide, rise * n, run * n, n, kTimber * .9f, foot.y - .6f, Surface::Wood);
    const Vec3 side = cross(kUp, dir) * (.5f * wide);
    for (float s : { -1.0f, 1.0f }) railing(small(top, NySkin::Metal), top + side * s, foot + side * s, 1.0f, 1.2f, kRailing, 2);
}

namespace {
// ================================ along the walk ==============================
void promenade(Quay& q) {
    for (int k = -59; k < 60; ++k) {
        const float z = 16.0f * (float)k;
        const Vec3 at(763.7f, 0, z + 4.6f);
        if (q.city.decks().ceiling(at.x, at.z, 0) < 100 || std::fabs(z - ny::kCrossZ) < 24) continue;
        bool taken = false;
        for (const auto& e : q.doors) taken = taken || (at.z > e.first && at.z < e.second);
        if (taken) continue;
        SimpleMeshData& m = q.small(at, NySkin::Metal);
        if (k % 3 == 0) {
            // A viewer: two barrels on a post, for a coin.
            lathe(m, at, { { .20f, 0 }, { .16f, .08f }, { .07f, .16f }, { .06f, 1.05f }, { .12f, 1.10f } }, Vec3(.14f, .24f, .22f), 10);
            ball(m, at + kUp * 1.32f, Vec3(.17f, .20f, .22f), Vec3(.42f, .44f, .44f), 6, 10);
            for (float s : { -.075f, .075f }) {
                rod(m, at + Vec3(.10f, 1.36f, s), at + Vec3(.34f, 1.34f, s), .06f, .075f, Vec3(.42f, .44f, .44f), 8);
                rod(m, at + Vec3(-.14f, 1.38f, s), at + Vec3(-.24f, 1.38f, s), .035f, .045f, kBlack, 8);
            }
            q.d.solid(at + kUp * .75f, Vec3(.17f, .75f, .17f), Surface::Metal);
        } else if (k % 3 == 1) {
            // A life ring in its frame.
            for (float s : { -.42f, .42f }) beam(m, at + Vec3(0, 0, s), at + Vec3(0, 1.85f, s), .035f, Vec3(.50f, .10f, .05f));
            box(m, at + kUp * 1.88f, Vec3(.14f, .03f, .50f), Vec3(.50f, .10f, .05f));
            for (int i = 0; i < 12; ++i) {
                auto p = [&](int j) { const float a = TWO_PI * (float)j / 12; return at + Vec3(-.06f, 1.30f + std::cos(a) * .30f, std::sin(a) * .30f); };
                beam(m, p(i), p(i + 1), .055f, i % 3 == 0 ? kWhite : Vec3(.60f, .16f, .05f));
            }
            q.d.solid(at + kUp * .95f, Vec3(.08f, .95f, .45f), Surface::Metal);
        } else q.bollard(at);
    }
}

// A flat roofed kiosk with an awning, its counter toward `yaw`.
void kiosk(Quay& q, const Vec3& at, float yaw, const char* sign, const Vec3& paint) {
    NyPart p;
    SimpleMeshData& w = p.of(NySkin::Wood);
    SimpleMeshData& m = p.of(NySkin::Metal);
    box(w, Vec3(0, .55f, 0), Vec3(1.7f, .55f, 1.1f), paint);
    for (float x : { -1.62f, 1.62f }) for (float z : { -1.02f, 1.02f }) box(w, Vec3(x, 1.75f, z), Vec3(.08f, .65f, .08f), paint);
    box(w, Vec3(0, 1.75f, -1.05f), Vec3(1.6f, .65f, .04f), paint * .8f);
    box(w, Vec3(0, 2.62f, 0), Vec3(1.95f, .22f, 1.35f), paint, &kBlack);
    box(w, Vec3(0, 1.13f, 1.12f), Vec3(1.75f, .035f, .28f), Vec3(.42f, .30f, .18f));
    for (int i = 0; i < 8; ++i)
        for (float s : { 1.0f, -1.0f })
            facing(p.of(NySkin::Plaster), Vec3(0, s, s * .4f), Vec3(-1.8f + .45f * (float)i, 2.42f, 1.36f), Vec3(-1.35f + .45f * (float)i, 2.42f, 1.36f),
                   Vec3(-1.35f + .45f * (float)i, 2.05f, 2.35f), Vec3(-1.8f + .45f * (float)i, 2.05f, 2.35f), i & 1 ? kWhite : paint * 1.6f);
    text(m, Vec3(0, 2.50f, 1.37f), Vec3(0, 0, 1), .26f, sign, Vec3(.66f, .60f, .42f));
    box(p.glow, Vec3(0, 2.36f, .2f), Vec3(1.2f, .02f, .05f), Vec3(.8f, .66f, .42f));
    // Behind the counter: an urn, bottles, a till.
    lathe(m, Vec3(-.9f, 1.1f, .3f), { { .16f, 0 }, { .18f, .42f }, { .08f, .52f }, { 0, .54f } }, Vec3(.45f, .40f, .30f), 10);
    for (int i = 0; i < 5; ++i) rod(m, Vec3(.1f + .16f * (float)i, 1.1f, -.6f), Vec3(.1f + .16f * (float)i, 1.38f, -.6f), .05f, .02f, i & 1 ? Vec3(.08f, .25f, .10f) : Vec3(.40f, .12f, .05f), 6);
    box(m, Vec3(.9f, 1.24f, .5f), Vec3(.20f, .14f, .18f), kBlack);
    append(q.fine.at(at), p, pose(at, yaw));
    const bool turned = std::fabs(std::sin(yaw)) > .5f;
    q.d.solid(at + kUp * 1.4f, turned ? Vec3(1.2f, 1.4f, 1.75f) : Vec3(1.75f, 1.4f, 1.2f), Surface::Wood);
    q.d.lamps.push_back({ at + Vec3(0, 2.3f, 0) + heading(yaw) * 1.6f, Vec3(1, .80f, .52f), 120, 10, 66, 22 });
}

void planter(Quay& q, const Vec3& at, float hx, float hz) {
    box(q.small(at, NySkin::Planks), at + kUp * .28f, Vec3(hx, .28f, hz), kTimber * 1.2f);
    q.d.solid(at + kUp * .3f, Vec3(hx, .3f, hz), Surface::Wood);
    for (float x = -hx + .35f; x < hx; x += .6f)
        for (float z = -hz + .35f; z < hz; z += .6f)
            ball(q.small(at, NySkin::Grass), at + Vec3(x + pick(q.rng, -.1f, .1f), .62f, z), Vec3(.38f, pick(q.rng, .28f, .55f), .38f), Vec3(.65f, .80f, .45f) * pick(q.rng, .7f, 1.0f), 4, 7);
}

// ================================ the finger pier =============================
void fingerPier(Quay& q) {
    const float z = -240, half = 12, end = 906;
    q.entry(z, 6, "PIER 17", Vec3(.05f, .13f, .12f));
    q.deck(kPierX, end, z - half, z + half, true, kTimber * 1.35f);
    const float D = kDeck;
    // The ship lies along the north side; her gangway needs a way through the rail.
    const Vec3 ship(843, kWater, z + half + 8.1f);
    q.railRun(Vec3(kPierX, D, z + half - .3f), Vec3(end, D, z + half - .3f), { { ship.x - 1.25f - kPierX, ship.x + 1.25f - kPierX } });
    q.railRun(Vec3(kPierX, D, z - half + .3f), Vec3(end, D, z - half + .3f), { { 72.0f, 75.0f } });
    q.railRun(Vec3(end - .3f, D, z - half + .3f), Vec3(end - .3f, D, z + half - .3f), {});
    q.railRun(Vec3(kPierX + .2f, D, z - half + .3f), Vec3(kPierX + .2f, D, z + half - .3f), { { half - 6.4f, half + 5.8f } });
    q.waterStairs(Vec3(kPierX + 73.5f, D, z - half), Vec3(0, 0, -1), 2.6f);
    // Up over her bulwark and down to the deck.
    {
        SimpleMeshData& w = q.of(ship, NySkin::Wood);
        const float side = ship.z - 5.8f, top = 2.86f;
        stairs(q.d, w, Vec3(ship.x, D, side - 4.9f), Vec3(0, 0, 1), 1.7f, top - D, 4.5f, 9, kTimber * 1.5f, D - .3f, Surface::Wood);
        const Vec3 land(ship.x, top - .06f, side + .25f);
        box(w, land, Vec3(.85f, .06f, .67f), kTimber * 1.5f);
        q.d.solid(land - kUp * .4f, Vec3(.85f, .46f, .67f), Surface::Wood);
        // The far flight comes back up out of the ship: laid from the deck toward the rail.
        stairs(q.d, w, Vec3(ship.x, 1.82f, side + 3.1f), Vec3(0, 0, -1), 1.7f, top - 1.82f, 2.2f, 6, kTimber * 1.5f, 1.6f, Surface::Wood);
        for (float s : { -.9f, .9f }) {
            railing(q.small(ship, NySkin::Enamel), Vec3(ship.x + s, D, side - 4.9f), Vec3(ship.x + s, top, side - .3f), 1.0f, 1.2f, kWhite, 2);
            q.d.solid(Vec3(ship.x + s, 2.6f, side - 1.6f), Vec3(.07f, 1.2f, 1.5f), Surface::Metal);
        }
    }
    buildMuseumShip(q, ship);
    for (float x : { 800.0f, 822.0f, 866.0f, 888.0f }) {
        const Vec3 b(x, D, z + half - 1.0f);
        q.bollard(b);
        q.rope(b + kUp * .4f, Vec3(x + (x < 843 ? 9.0f : -9.0f) * (std::fabs(x - 843) > 30 ? -.7f : 1.0f), kWater + 3.4f, ship.z - 5.0f), .5f);
    }
    kiosk(q, Vec3(778, D, z + 7.5f), PI, "TICKETS", Vec3(.07f, .15f, .22f));
    kiosk(q, Vec3(800, D, z - 7.5f), 0, "CLAMS", Vec3(.34f, .08f, .05f));
    kiosk(q, Vec3(852, D, z - 7.5f), 0, "COFFEE", Vec3(.08f, .20f, .14f));
    // A double line of benches back to back down the middle, planters between, lamps at the rails.
    for (int i = 0; i < 6; ++i) {
        const float x = 788.0f + 15.0f * (float)i;
        const Vec3 c(x, D, z);
        planter(q, c, 1.6f, .75f);
        for (float s : { -1.0f, 1.0f }) {
            bench(q.d, q.fine.at(c), c + Vec3(4.2f, 0, s * .55f), s < 0 ? PI : 0.0f, kTimber * 1.7f, kBlack);
            lampPost(q.d, q.big.at(c), Vec3(x + 7.0f, D, z + s * (half - 1.4f)), 4.2f, kRailing);
        }
        box(q.small(c, NySkin::Enamel), c + Vec3(8.2f, .48f, 0), Vec3(.28f, .48f, .28f), Vec3(.06f, .10f, .08f), &kBlack);       // a bin
        q.d.solid(c + Vec3(8.2f, .48f, 0), Vec3(.28f, .48f, .28f), Surface::Metal);
    }
    // The pavilion at the end: eight posts, a ring beam, a double roof and a lantern on top.
    const Vec3 c(891, D, z);
    NyPart& p = q.big.at(c);
    SimpleMeshData& w = p.of(NySkin::Wood);
    SimpleMeshData& m = p.of(NySkin::Metal);
    const float r = 8.2f;
    const Vec3 cream(.64f, .60f, .48f), copper(.22f, .40f, .34f);
    for (int i = 0; i < 8; ++i) {
        const float a = TWO_PI * ((float)i + .5f) / 8, b = a + TWO_PI / 8;
        const Vec3 o = c + heading(a) * r, n = c + heading(b) * r;
        lathe(w, o, { { .30f, 0 }, { .30f, .5f }, { .17f, .6f }, { .14f, 3.7f }, { .26f, 3.95f }, { .26f, 4.1f } }, cream, 10);
        q.d.solid(o + kUp * 2.05f, Vec3(.2f, 2.05f, .2f), Surface::Wood);
        beam(w, o + kUp * 4.2f, n + kUp * 4.2f, .17f, cream);
        for (int k = 0; k < 7; ++k) {                                  // a frieze of turned spindles
            const Vec3 s = lerp(o, n, ((float)k + 1) / 8);
            beam(p.of(NySkin::Wood), s + kUp * 3.55f, s + kUp * 4.05f, .035f, cream);
        }
        beam(w, lerp(o, n, .04f) + kUp * 3.55f, lerp(o, n, .96f) + kUp * 3.55f, .045f, cream);
        const Vec3 e0 = c + heading(a) * (r + 1.1f) + kUp * 4.25f, e1 = c + heading(b) * (r + 1.1f) + kUp * 4.25f;
        const Vec3 m0 = c + heading(a) * 3.0f + kUp * 6.7f, m1 = c + heading(b) * 3.0f + kUp * 6.7f;
        const Vec3 up = heading(.5f * (a + b)) * .5f + kUp;
        facing(m, up, e0, e1, m1, m0, copper);
        facing(m, -up, e0 - kUp * .08f, e1 - kUp * .08f, m1 - kUp * .08f, m0 - kUp * .08f, cream);
        facing(w, heading(.5f * (a + b)), m0, m1, m1 + kUp * .8f, m0 + kUp * .8f, cream);
        const Vec3 u0 = c + heading(a) * 3.5f + kUp * 7.4f, u1 = c + heading(b) * 3.5f + kUp * 7.4f;
        tri(m, up, u0, u1, c + kUp * 9.4f, copper);
        tri(m, -up, u0 - kUp * .06f, u1 - kUp * .06f, c + kUp * 9.2f, cream);
        beam(m, e0 + kUp * .05f, m0 + kUp * .05f, .08f, copper * .8f);
        if (i & 1) bench(q.d, q.fine.at(c), c + heading(HALF_PI * (float)(i / 2)) * 5.4f, HALF_PI * (float)(i / 2) + PI, kTimber * 1.7f, kBlack);
    }
    lathe(m, c + kUp * 9.3f, { { .35f, 0 }, { .2f, .5f }, { .3f, .8f }, { .05f, 1.2f }, { .03f, 3.0f }, { 0, 3.0f } }, Vec3(.55f, .42f, .15f), 10);
    lathe(p.glow, c + kUp * 5.3f, { { .1f, 0 }, { .35f, .2f }, { .35f, .5f }, { .1f, .7f } }, Vec3(.85f, .68f, .42f), 10);
    beam(m, c + kUp * 5.9f, c + kUp * 9.2f, .02f, kBlack);
    q.d.lamps.push_back({ c + kUp * 5.2f, Vec3(1, .80f, .52f), 420, 20, 75, 22 });
    q.d.labels.push_back({ "Pier 17", Vec3(836, 0, z), 2 });
    q.d.labels.push_back({ "Barque Meridian", Vec3(850, 0, z + 34), 2 });
}

// ============================= the old timber pier ============================
void timberPier(Quay& q) {
    const float z = -480, half = 10, end = 878, D = kDeck;
    const Vec3 board(.33f, .13f, .09f), grey = kTimber * 1.05f;
    q.entry(z, 5, "PIER 21", Vec3(.22f, .10f, .07f));
    q.deck(kPierX, end, z - half, z + half, true, grey);
    // Past the end only the piles are left, and not all of those stand straight.
    for (float x = end + 3; x < 908; x += 3.6f)
        for (float s = -half + 1; s <= half; s += 4.5f) {
            const float left = 1 - (x - end) / 32;
            if (rnd(q.rng) > left + .25f) continue;
            const Vec3 b(x, kBed, z + s), t(x + pick(q.rng, -.7f, .7f), kWater + pick(q.rng, -.1f, 1.7f) * left + .15f, z + s + pick(q.rng, -.6f, .6f));
            rod(q.of(b, NySkin::PierTimber), b, t, .24f, .17f, kPile * pick(q.rng, .8f, 1.4f), 7);
        }
    for (int i = 0; i < 5; ++i) {
        const Vec3 a(end - .2f, D - .1f, z - 8 + 4.0f * (float)i + pick(q.rng, -.5f, .5f));
        block(q.of(a, NySkin::Wood), a + Vec3(1.2f, -.25f, 0), Vec3(1.4f, -.28f, 0), Vec3(.01f, .05f, 0), Vec3(0, 0, .22f), grey * pick(q.rng, .6f, .9f));
    }
    // The shed: posts and trusses inside, boards outside with a few gone, big sliding doors ajar.
    const float x0 = 788, x1 = 852, hw = 6.6f, wallH = 6.2f, ridge = 9.6f;
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 c(.5f * (x0 + x1), 0, z + s * hw);
        const int n = 54;
        for (int i = 0; i < n; ++i) {
            const float a = lerpf(x0, x1, (float)i / n) + .02f, b = lerpf(x0, x1, (float)(i + 1) / n) - .02f;
            const bool window = i % 9 == 4;
            const float low = rnd(q.rng) < .08f ? pick(q.rng, .6f, 1.6f) : 0.0f;
            const Vec3 col = board * pick(q.rng, .72f, 1.2f);
            SimpleMeshData& m = q.of(Vec3(a, 0, c.z), NySkin::Wood);
            auto plank = [&](float y0, float y1) { block(m, Vec3(.5f * (a + b), D + .5f * (y0 + y1), c.z), Vec3(.5f * (b - a), 0, 0), kUp * (.5f * (y1 - y0)), Vec3(0, 0, .035f), col); };
            if (window) { plank(low, 2.2f); plank(3.9f, wallH); }
            else plank(low, wallH);
            if (window) for (float y : { 2.25f, 3.05f, 3.85f }) box(m, Vec3(.5f * (a + b), D + y, c.z), Vec3(.6f, .04f, .06f), kWhite * .7f);
        }
        q.d.solid(Vec3(c.x, D + .5f * wallH, c.z), Vec3(.5f * (x1 - x0), .5f * wallH, .08f), Surface::Wood);
    }
    for (float x : { x0, x1 })
        for (float s : { -1.0f, 1.0f }) {
            // The gable end: a leaf each side, slid back to leave four metres.
            const float a = 2.1f, b = hw;
            for (int i = 0; i < 6; ++i) {
                const float p = lerpf(a, b, (float)i / 6) + .02f, r = lerpf(a, b, (float)(i + 1) / 6) - .02f;
                block(q.of(Vec3(x, 0, z), NySkin::Wood), Vec3(x, D + .5f * wallH, z + s * .5f * (p + r)), Vec3(.035f, 0, 0), kUp * (.5f * wallH), Vec3(0, 0, .5f * (r - p)), board * pick(q.rng, .7f, 1.1f));
            }
            beam(q.of(Vec3(x, 0, z), NySkin::SignBoard), Vec3(x + (x < 820 ? -.08f : .08f), D + .3f, z + s * a), Vec3(x + (x < 820 ? -.08f : .08f), D + 5.6f, z + s * b), .07f, kWhite * .6f);
            q.d.solid(Vec3(x, D + .5f * wallH, z + s * .5f * (a + b)), Vec3(.08f, .5f * wallH, .5f * (b - a)), Surface::Wood);
            const float o = x < 820 ? -1.0f : 1.0f;
            for (float w : { o, -o }) {
                tri(q.of(Vec3(x, 0, z), NySkin::Wood), Vec3(w, 0, 0), Vec3(x + w * .03f, D + wallH, z), Vec3(x + w * .03f, D + wallH, z + s * hw), Vec3(x + w * .03f, D + ridge, z), board * .9f);
                facing(q.of(Vec3(x, 0, z), NySkin::Wood), Vec3(w, 0, 0), Vec3(x + w * .05f, D + 5.0f, z), Vec3(x + w * .05f, D + 5.0f, z + s * 2.1f), Vec3(x + w * .05f, D + wallH + .02f, z + s * 2.1f), Vec3(x + w * .05f, D + wallH + .02f, z), board * .8f);
            }
        }
    for (int i = 0; i < 8; ++i) {
        const float a = lerpf(x0 - .6f, x1 + .6f, (float)i / 8), b = lerpf(x0 - .6f, x1 + .6f, (float)(i + 1) / 8);
        for (float s : { -1.0f, 1.0f }) {
            const Vec3 up(0, 1, s * .5f), e(0, D + wallH - .35f, z + s * (hw + .7f)), t(0, D + ridge, z);
            auto at = [](const Vec3& v, float x) { return Vec3(x, v.y, v.z); };
            SimpleMeshData& m = q.of(Vec3(a, 0, z), NySkin::Metal);
            const Vec3 rust = Vec3(.27f, .17f, .12f) * pick(q.rng, .75f, 1.25f);
            facing(m, up, at(e, a), at(e, b), at(t, b), at(t, a), rust);
            facing(m, -up, at(e, a) - kUp * .06f, at(e, b) - kUp * .06f, at(t, b) - kUp * .06f, at(t, a) - kUp * .06f, rust * .6f);
            const float x = .5f * (a + b);
            SimpleMeshData& w = q.of(Vec3(a, 0, z), NySkin::Wood);
            box(w, Vec3(x, D + .5f * wallH, z + s * (hw - .3f)), Vec3(.13f, .5f * wallH, .13f), kTimber);
            beam(w, Vec3(x, D + wallH - .12f, z + s * (hw - .2f)), Vec3(x, D + ridge - .32f, z), .11f, kTimber);
            beam(w, Vec3(x, D + wallH, z + s * (hw - .2f)), Vec3(x, D + wallH, z), .11f, kTimber);
            beam(w, Vec3(x, D + wallH, z + s * 2.6f), Vec3(x, D + ridge - 1.4f, z + s * 2.6f), .07f, kTimber);
        }
        box(q.of(Vec3(a, 0, z), NySkin::Metal), Vec3(.5f * (a + b), D + ridge + .05f, z), Vec3(.5f * (b - a), .06f, .22f), Vec3(.16f, .10f, .08f));
    }
    text(q.of(Vec3(x0, 0, z), NySkin::SignBoard), Vec3(x0 - .11f, D + 6.6f, z), Vec3(-1, 0, 0), 1.1f, "PIER 21", kWhite * .85f);
    text(q.of(Vec3(820, 0, z), NySkin::SignBoard), Vec3(820, D + 4.4f, z - hw - .06f), Vec3(0, 0, -1), 1.3f, "HALLORAN AND SONS - ROPE", kWhite * .8f);
    // What was left inside: crates, barrels, a skiff on trestles, coils of rope.
    for (int i = 0; i < 16; ++i) {
        const float x = 792 + 3.6f * (float)i, s = i & 1 ? 1.0f : -1.0f;
        if (std::fabs(x - 820) < 4) continue;
        const Vec3 c(x, D, z + s * 4.6f);
        if (i % 3 == 0)
            for (int k = 0; k < 3; ++k) {
                const Vec3 b = c + Vec3(.72f * (float)(k - 1), 0, .3f * (float)(k & 1));
                lathe(q.small(b, NySkin::Wood), b, { { .25f, 0 }, { .32f, .3f }, { .32f, .55f }, { .25f, .86f }, { 0, .84f } }, Vec3(.34f, .21f, .11f), 10);
                for (float y : { .2f, .62f }) lathe(q.small(b, NySkin::Enamel), b, { { .325f, y }, { .325f, y + .06f } }, kBlack, 10);
            }
        else {
            const float h = pick(q.rng, .45f, .75f);
            box(q.small(c, NySkin::Wood), c + kUp * h, Vec3(.7f, h, .7f), Vec3(.40f, .28f, .16f) * pick(q.rng, .8f, 1.2f));
            for (float k : { -.6f, .6f }) box(q.small(c, NySkin::Wood), c + Vec3(k, h, -s * .73f), Vec3(.07f, h, .03f), Vec3(.30f, .20f, .11f));
            if (i % 4 == 1) box(q.small(c, NySkin::Wood), c + kUp * (2 * h + .35f), Vec3(.45f, .35f, .5f), Vec3(.36f, .26f, .15f));
        }
        q.d.solid(c + kUp * .55f, Vec3(i % 3 == 0 ? 1.0f : .7f, .55f, .7f), Surface::Wood);
    }
    append(q.fine.at(Vec3(820, 0, z)), skiff(Vec3(.10f, .22f, .20f)), pose(Vec3(820, D + .95f, z - 4.5f), HALF_PI, 0, .12f));
    for (float x : { 818.9f, 821.1f }) for (float s : { -.5f, .5f }) beam(q.small(Vec3(820, 0, z), NySkin::Planks), Vec3(x, D, z - 4.5f + s), Vec3(x, D + .9f, z - 4.5f), .04f, kTimber);
    q.d.solid(Vec3(820, D + .7f, z - 4.5f), Vec3(1.9f, .7f, .7f), Surface::Wood);
    for (float x : { 800.0f, 824.0f, 844.0f }) {
        const Vec3 l(x, D + 5.7f, z);
        lathe(q.fine.at(l).glow, l, { { .10f, 0 }, { .10f, .16f }, { 0, .2f } }, Vec3(.85f, .60f, .30f), 6);
        lathe(q.small(l, NySkin::Enamel), l + kUp * .16f, { { .34f, 0 }, { .08f, .22f }, { 0, .25f } }, kBlack, 10);
        q.d.lamps.push_back({ l, Vec3(1, .70f, .40f), 150, 13, 70, 22 });
    }
    // The landward end is open to walk; the edges have a log to stop a truck, the end a chain.
    for (float s : { -1.0f, 1.0f }) {
        rod(q.of(Vec3(776, 0, z), NySkin::PierTimber), Vec3(kPierX + .3f, D + .17f, z + s * (half - .3f)), Vec3(end - .5f, D + .17f, z + s * (half - .3f)), .17f, .17f, kPile * 1.6f, 7);
        q.d.solid(Vec3(.5f * (kPierX + end), D + .17f, z + s * (half - .3f)), Vec3(.5f * (end - kPierX), .17f, .17f), Surface::Wood);
        for (float x = 774; x < end; x += 17) q.bollard(Vec3(x, D, z + s * (half - 1.1f)));
    }
    q.waterStairs(Vec3(866, D, z + half), Vec3(0, 0, 1), 2.4f);
    // A cargo mast with its boom swung over the side.
    const Vec3 k(782, D, z + 7.2f);
    rod(q.of(k, NySkin::Planks), k, k + kUp * 13, .24f, .16f, kTimber * 1.2f, 10);
    rod(q.of(k, NySkin::Planks), k + kUp * 1.4f, k + Vec3(3, 9.5f, 7), .14f, .10f, kTimber * 1.2f, 8);
    beam(q.small(k, NySkin::SignBoard), k + kUp * 12.8f, k + Vec3(3, 9.5f, 7), .02f, kBlack);
    beam(q.small(k, NySkin::SignBoard), k + Vec3(3, 9.4f, 7), k + Vec3(3, 3.4f, 7), .02f, kBlack);
    box(q.small(k, NySkin::Metal), k + Vec3(3, 3.2f, 7), Vec3(.10f, .2f, .10f), Vec3(.5f, .36f, .05f));
    q.d.solid(k + kUp * 3, Vec3(.25f, 3, .25f), Surface::Wood);
    append(q.big.at(Vec3(850, 0, z - 14)), cargoBarge(34, 9, 2), pose(Vec3(830, kWater, z - half - 5.6f), HALF_PI));
    q.d.solid(Vec3(830, kWater - .1f, z - half - 5.6f), Vec3(17, 1.8f, 4.5f), Surface::Metal);
    q.d.labels.push_back({ "Pier 21", Vec3(822, 0, z), 2 });
}

// ================================== the marina ================================
void marina(Quay& q) {
    const float z = 448, D = kDeck, F = kWater + .5f;               // the floats lie half a metre out of the water
    q.entry(z, 5, "KINGS BASIN MARINA", Vec3(.06f, .12f, .20f));
    q.deck(kPierX, 782, z - 13, z + 13, true, kTimber * 1.35f, false);
    q.railRun(Vec3(781.7f, D, z - 12.7f), Vec3(781.7f, D, z + 12.7f), { { 11.3f, 14.1f } });
    for (float s : { -12.7f, 12.7f }) q.railRun(Vec3(kPierX + .3f, D, z + s), Vec3(781.7f, D, z + s), {});
    // The harbour master's hut, a flagstaff, a rack of oars.
    {
        const Vec3 c(774, D, z + 8);
        NyPart& p = q.big.at(c);
        SimpleMeshData& w = p.of(NySkin::Wood);
        box(w, c + kUp * 1.5f, Vec3(3, 1.5f, 2.6f), Vec3(.16f, .27f, .33f));
        for (float s : { -1.0f, 1.0f }) {
            facing(p.of(NySkin::Metal), Vec3(0, 1, s), c + Vec3(-3.4f, 2.85f, s * 3.1f), c + Vec3(3.4f, 2.85f, s * 3.1f), c + Vec3(3.4f, 4.7f, 0), c + Vec3(-3.4f, 4.7f, 0), Vec3(.17f, .17f, .18f));
            facing(p.of(NySkin::Enamel), Vec3(0, -1, -s), c + Vec3(-3.4f, 2.80f, s * 3.1f), c + Vec3(3.4f, 2.80f, s * 3.1f), c + Vec3(3.4f, 4.65f, 0), c + Vec3(-3.4f, 4.65f, 0), kWhite);
            tri(w, Vec3(s, 0, 0), c + Vec3(s * 3, 3, -2.6f), c + Vec3(s * 3, 3, 2.6f), c + Vec3(s * 3, 4.55f, 0), Vec3(.16f, .27f, .33f));
            for (float x : { -1.7f, 1.7f }) {
                box(w, c + Vec3(x, 1.75f, s * 2.63f), Vec3(.62f, .55f, .04f), kWhite);
                facing(p.of(NySkin::Metal), Vec3(0, 0, s), c + Vec3(x - .5f, 1.32f, s * 2.69f), c + Vec3(x + .5f, 1.32f, s * 2.69f), c + Vec3(x + .5f, 2.18f, s * 2.69f), c + Vec3(x - .5f, 2.18f, s * 2.69f), kPane);
            }
        }
        box(w, c + Vec3(0, 1.05f, -2.64f), Vec3(.48f, 1.04f, .04f), Vec3(.50f, .12f, .07f));
        q.d.solid(c + kUp * 1.6f, Vec3(3, 1.6f, 2.6f), Surface::Wood);
        const Vec3 f(770, D, z - 9);
        rod(p.of(NySkin::Enamel), f, f + kUp * 12, .10f, .05f, kWhite, 8);
        beam(p.of(NySkin::Enamel), f + Vec3(0, 9, -2.2f), f + Vec3(0, 9, 2.2f), .05f, kWhite);
        for (float s : { -1.0f, 1.0f }) facing(p.of(NySkin::Plaster), Vec3(s, 0, 0), f + Vec3(s * .01f, 10.6f, .08f), f + Vec3(s * .01f, 10.6f, 2.1f), f + Vec3(s * .01f, 11.8f, 2.1f), f + Vec3(s * .01f, 11.8f, .08f), Vec3(.05f, .16f, .34f));
        q.d.solid(f + kUp * 2, Vec3(.12f, 2, .12f), Surface::Metal);
        for (float x : { 770.0f, 778.0f }) bench(q.d, q.fine.at(c), Vec3(x, D, z - 11.4f), 0, kTimber * 1.7f, kBlack);
        lampPost(q.d, p, Vec3(780.5f, D, z - 4), 4.0f, kRailing);
    }
    // The brow down to the floats: six treads.
    auto floatDeck = [&](float x0, float x1, float z0, float z1) {
        const Vec3 c(.5f * (x0 + x1), F - .35f, .5f * (z0 + z1)), h(.5f * (x1 - x0), .35f, .5f * (z1 - z0));
        const Vec3 top = kTimber * 1.7f;
        box(q.of(c, NySkin::Pavement), c - kUp * .05f, h - kUp * .05f, Vec3(.36f, .37f, .36f));
        const bool longX = h.x > h.z;
        const int n = (int)std::lround((longX ? h.x : h.z) * 2 / 1.0f);
        for (int i = 0; i < n; ++i) {
            const float a = (longX ? x0 : z0) + (float)i + .02f, b = a + .96f;
            facing(q.of(Vec3(longX ? a : x0, 0, longX ? z0 : a), NySkin::Wood), kUp, longX ? Vec3(a, F, z0) : Vec3(x0, F, a), longX ? Vec3(b, F, z0) : Vec3(x0, F, b),
                   longX ? Vec3(b, F, z1) : Vec3(x1, F, b), longX ? Vec3(a, F, z1) : Vec3(x1, F, a), top * pick(q.rng, .85f, 1.1f));
        }
        q.d.solid(Vec3(c.x, F - .6f, c.z), Vec3(h.x, .6f, h.z), Surface::Wood);
    };
    stairs(q.d, q.of(Vec3(784, 0, z), NySkin::Planks), Vec3(786.0f, F, z), Vec3(-1, 0, 0), 2.2f, D - F, 4.0f, 6, kTimber * 1.6f, F - .5f, Surface::Wood);
    for (float s : { -1.1f, 1.1f }) railing(q.small(Vec3(784, 0, z), NySkin::Enamel), Vec3(782, D, z + s), Vec3(786, F, z + s), 1.0f, 1.0f, kWhite * .8f, 2);
    floatDeck(786, 874, z - 1.5f, z + 1.5f);
    NyPart* proto[9];
    NyPart store[9];
    SailPlan sail[3];
    for (int i = 0; i < 3; ++i) { store[i] = yachtHull(i, sail[i]); store[3 + i] = cruiser(i); store[6 + i] = runabout(i); }
    for (int i = 0; i < 9; ++i) proto[i] = &store[i];
    for (int bay = 0; bay < 7; ++bay) {
        const float x = 794.0f + 12.8f * (float)bay;
        for (float s : { -1.0f, 1.0f }) {
            const float z0 = z + s * 1.5f, z1 = z + s * 13.5f;
            floatDeck(x - .7f, x + .7f, std::min(z0, z1), std::max(z0, z1));
            for (float e : { 2.0f, 13.0f }) {
                rod(q.of(Vec3(x, 0, z), NySkin::Enamel), Vec3(x, kBed, z + s * e), Vec3(x, kWater + 3.2f, z + s * e), .17f, .17f, kBlack * 2, 8);
                lathe(q.of(Vec3(x, 0, z), NySkin::Enamel), Vec3(x, kWater + 3.2f, z + s * e), { { .2f, 0 }, { 0, .3f } }, kWhite, 8);
            }
            // Power and water at the head of the finger, a small light on it.
            const Vec3 post(x + .45f, F, z + s * 2.9f);
            box(q.small(post, NySkin::Enamel), post + kUp * .5f, Vec3(.09f, .5f, .12f), kWhite);
            box(q.fine.at(post).glow, post + kUp * 1.04f, Vec3(.08f, .04f, .11f), Vec3(.75f, .62f, .40f));
            for (float side : { -1.0f, 1.0f }) {
                if (rnd(q.rng) < .13f) continue;                       // out sailing
                const int kind = dice(q.rng, 10) < 6 ? dice(q.rng, 3) : 3 + dice(q.rng, 6);
                const float bx = x + side * (kind < 3 ? 2.75f : kind < 6 ? 2.95f : 2.1f), yaw = s > 0 ? PI : 0.0f;
                const float len = kind < 3 ? sail[kind].len : kind < 6 ? 11.0f : 6.2f;
                const Vec3 at(bx, kWater, z + s * (2.3f + .5f * len + .7f));
                NyPart& big = q.big.at(at);
                append(big, *proto[kind], pose(at, yaw));
                if (kind < 3) {                                        // the main under its cover, along the boom
                    const Vec3 f = heading(yaw), m = at + f * sail[kind].boom + kUp * 1.75f;
                    rod(big.of(NySkin::Plaster), m, m - f * (.38f * len), .17f, .10f, Vec3(.06f, .11f, .24f), 7);
                }
                const float hw = kind < 3 ? .14f * len : kind < 6 ? 1.6f : .9f;
                q.d.solid(at + kUp * .2f, Vec3(hw, kind < 6 ? .85f : .5f, .46f * len), Surface::Wood);
                for (float e : { -.36f, .36f }) q.rope(Vec3(x + side * .6f, F + .06f, at.z + e * len), Vec3(bx - side * hw * .9f, kWater + .9f, at.z + e * len * .9f), .06f);
            }
        }
        if (bay & 1) {
            const Vec3 l(x - 6.4f, F, z + 1.1f);
            rod(q.small(l, NySkin::Enamel), l, l + kUp * 1.0f, .06f, .06f, kWhite, 8);
            lathe(q.fine.at(l).glow, l + kUp * 1.0f, { { .09f, 0 }, { .09f, .16f }, { 0, .2f } }, Vec3(.85f, .66f, .38f), 8);
            q.d.lamps.push_back({ l + kUp * 1.3f, Vec3(1, .78f, .50f), 60, 8, 75, 22 });
        }
    }
    // A screen of piles against the wash, open to the south for boats.
    for (float zz = z - 6; zz < z + 26; zz += .62f) {
        const Vec3 p(884, 0, zz);
        rod(q.of(p, NySkin::PierTimber), Vec3(p.x, kBed, zz), Vec3(p.x, kWater + 1.9f + pick(q.rng, -.1f, .1f), zz), .27f, .25f, kPile * pick(q.rng, .9f, 1.5f), 6);
    }
    box(q.of(Vec3(884, 0, z), NySkin::Planks), Vec3(883.6f, kWater + 1.2f, z + 10), Vec3(.14f, .18f, 16.2f), kTimber);
    q.d.solid(Vec3(884, .5f * (kBed + 1.5f), z + 10), Vec3(.3f, .5f * (1.5f - kBed), 16.3f), Surface::Wood);
    for (float e : { z - 6.4f, z + 26.4f }) {
        const Vec3 p(884, kWater + 2.0f, e);
        rod(q.of(p, NySkin::Enamel), Vec3(884, kBed, e), p + kUp * 2, .25f, .2f, kBlack * 2, 8);
        lathe(q.big.at(p).glow, p + kUp * 2, { { .18f, 0 }, { .18f, .35f }, { 0, .45f } }, e < z ? Vec3(.05f, .7f, .2f) : Vec3(.85f, .05f, .03f), 8);
    }
    q.d.labels.push_back({ "Kings Basin Marina", Vec3(826, 0, z + 20), 2 });
}

// ============================ the swimming pool barge =========================
void poolBarge(Quay& q) {
    const float z = 672, D = kDeck, x0 = 774, x1 = 800, hz = 34;
    q.entry(z, 5, "THE FLOATING BATH", Vec3(.06f, .22f, .30f));
    const Vec3 c(.5f * (x0 + x1), 0, z), hull_(.10f, .20f, .28f), tile(.56f, .60f, .60f);
    q.deck(kPierX, x0, z - 6, z + 6, true, kTimber * 1.4f);
    for (float s : { -5.7f, 5.7f }) q.railRun(Vec3(kPierX + .2f, D, z + s), Vec3(x0 - .3f, D, z + s), {});
    // The hull round a tank: four sides of deck, a floor low in the middle.
    const float px0 = 779, px1 = 789, pz0 = z - 14, pz1 = z + 14, bottom = kWater - 1.6f, floorY = .35f, waterY = 1.02f;
    auto slab = [&](float a, float b, float e, float f, float top, const Vec3& col) {
        const Vec3 m(.5f * (a + b), .5f * (top + bottom), .5f * (e + f)), h(.5f * (b - a), .5f * (top - bottom), .5f * (f - e));
        box(q.of(m, NySkin::Stone), m, h, col);
        q.d.solid(m, h, Surface::Stone);
    };
    slab(x0, px0, z - hz, z + hz, D, tile);
    slab(px1, x1, z - hz, z + hz, D, tile);
    slab(px0, px1, z - hz, pz0, D, tile);
    slab(px0, px1, pz1, z + hz, D, tile);
    slab(px0, px1, pz0, pz1, floorY, Vec3(.20f, .45f, .52f));
    for (float s : { -1.0f, 1.0f }) {                                 // the hull's paint, over the slabs' sides
        box(q.of(c, NySkin::Metal), Vec3(s < 0 ? x0 - .06f : x1 + .06f, .5f * (D - .12f + bottom), z), Vec3(.06f, .5f * (D - .12f - bottom), hz + .1f), hull_);
        box(q.of(c, NySkin::Metal), Vec3(c.x, .5f * (D - .12f + bottom), z + s * (hz + .06f)), Vec3(.5f * (x1 - x0) + .1f, .5f * (D - .12f - bottom), .06f), hull_);
        box(q.of(c, NySkin::Enamel), Vec3(s < 0 ? x0 - .16f : x1 + .16f, D - .3f, z), Vec3(.09f, .14f, hz), kBlack);
    }
    // Steps into the water in one corner: .35 up to 1.2 in five.
    stairs(q.d, q.of(c, NySkin::Stone), Vec3(784, floorY, pz0 + 2.0f), Vec3(0, 0, -1), 9.96f, D - floorY, 2.0f, 5, tile * 1.1f, floorY - .1f);
    const Vec3 water(.10f, .42f, .50f);
    for (int i = 0; i < 5; ++i) for (int k = 0; k < 14; ++k) {
        const float a = px0 + 2.0f * (float)i, b = pz0 + 2.0f * (float)k;
        facing(q.of(c, NySkin::Metal), kUp, Vec3(a, waterY, b), Vec3(a + 2, waterY, b), Vec3(a + 2, waterY, b + 2), Vec3(a, waterY, b + 2), water * pick(q.rng, .9f, 1.12f));
    }
    for (int i = 1; i < 4; ++i)                                       // lanes: floats on a line, red and white by turns
        for (float t = pz0 + 2.6f; t < pz1 - .3f; t += .8f) {
            const Vec3 p(px0 + 2.5f * (float)i, waterY + .02f, t);
            ball(q.small(p, NySkin::Moulded), p, Vec3(.09f, .08f, .20f), (int)(t * 1.25f) % 2 ? kWhite : Vec3(.55f, .06f, .05f), 3, 6);
        }
    for (float s : { -1.0f, 1.0f }) {
        const float x = s < 0 ? px0 : px1;
        box(q.of(c, NySkin::Stone), Vec3(x + s * .18f, D + .03f, z), Vec3(.18f, .03f, 14.36f), Vec3(.08f, .24f, .34f));
        box(q.of(c, NySkin::Stone), Vec3(c.x - 3, D + .035f, z + s * 14.18f), Vec3(5.0f, .03f, .18f), Vec3(.08f, .24f, .34f));
    }
    // Rails round the outside.
    q.railRun(Vec3(x1 - .3f, D, z - hz + .3f), Vec3(x1 - .3f, D, z + hz - .3f), {});
    for (float s : { -1.0f, 1.0f }) q.railRun(Vec3(x0 + .3f, D, z + s * (hz - .3f)), Vec3(x1 - .3f, D, z + s * (hz - .3f)), {});
    q.railRun(Vec3(x0 + .3f, D, z - hz + .3f), Vec3(x0 + .3f, D, z + hz - .3f), { { hz - 6.0f, hz + 5.4f } });
    // Changing cabins in a striped row, and a cafe with a roof to sit on.
    for (int i = 0; i < 8; ++i) {
        const Vec3 b(776.4f + 2.6f * (float)i, D, z + hz - 2.2f);
        const Vec3 col = i & 1 ? kWhite : Vec3(.10f, .34f, .42f);
        SimpleMeshData& w = q.of(b, NySkin::Wood);
        box(w, b + kUp * 1.15f, Vec3(1.1f, 1.15f, 1.1f), col);
        for (float s : { -1.0f, 1.0f }) {
            facing(w, Vec3(s, 1, 0), b + Vec3(s * 1.25f, 2.22f, -1.25f), b + Vec3(s * 1.25f, 2.22f, 1.25f), b + Vec3(0, 3.0f, 1.25f), b + Vec3(0, 3.0f, -1.25f), Vec3(.30f, .30f, .30f));
            tri(w, Vec3(0, 0, s), b + Vec3(-1.1f, 2.3f, s * 1.1f), b + Vec3(1.1f, 2.3f, s * 1.1f), b + Vec3(0, 2.95f, s * 1.1f), col);
        }
        box(w, b + Vec3(0, .95f, -1.12f), Vec3(.42f, .93f, .03f), col * .55f);
    }
    q.d.solid(Vec3(785.5f, D + 1.4f, z + hz - 2.2f), Vec3(10.3f, 1.4f, 1.15f), Surface::Wood);
    {
        const Vec3 b(787, D, z - hz + 6.5f);
        NyPart& p = q.big.at(b);
        NyPart cafe;
        cabin(cafe, Vec3(), Vec3(9.5f, 1.55f, 3.6f), Vec3(.60f, .58f, .52f), Vec3(.10f, .20f, .28f), .5f, 2.5f, 1.3f, true);
        box(cafe.of(NySkin::Metal), Vec3(0, 3.0f, 5.0f), Vec3(9.5f, .06f, 1.6f), Vec3(.10f, .20f, .28f));
        for (float x : { -9.2f, -3.1f, 3.1f, 9.2f }) box(cafe.of(NySkin::Enamel), Vec3(x, 1.48f, 6.4f), Vec3(.05f, 1.48f, .05f), kWhite);
        text(cafe.of(NySkin::Metal), Vec3(0, 3.35f, 6.5f), Vec3(0, 0, 1), .75f, "BATH CAFE", Vec3(.10f, .34f, .42f), .04f);
        append(p, cafe, pose(b, 0));
        q.d.solid(b + kUp * 1.6f, Vec3(9.5f, 1.6f, 3.6f), Surface::Metal);
        q.d.lamps.push_back({ b + Vec3(0, 2.7f, 5.0f), Vec3(1, .82f, .55f), 220, 15, 75, 22 });
        for (int i = 0; i < 4; ++i) {                                  // tables outside
            const Vec3 t = b + Vec3(-7.0f + 4.6f * (float)i, 0, 5.0f);
            lathe(q.small(t, NySkin::Enamel), t, { { .25f, 0 }, { .04f, .06f }, { .04f, .70f }, { .45f, .72f }, { .45f, .75f }, { 0, .75f } }, kWhite, 12);
            for (float s : { -.8f, .8f }) {
                lathe(q.small(t, NySkin::Metal), t + Vec3(s, 0, 0), { { .18f, .40f }, { .20f, .45f }, { 0, .45f } }, Vec3(.10f, .34f, .42f), 8);
                for (float e : { -.12f, .12f }) beam(q.small(t, NySkin::Enamel), t + Vec3(s + e, 0, e), t + Vec3(s, .42f, 0), .012f, kBlack);
            }
            q.d.solid(t + kUp * .38f, Vec3(.4f, .38f, .4f), Surface::Metal);
        }
    }
    // Loungers under umbrellas on the river side, the guard's high chair by the water.
    for (int i = 0; i < 7; ++i) {
        const Vec3 b(794.2f, D, z - 13 + 4.3f * (float)i);
        for (float s : { -.8f, .8f }) {
            SimpleMeshData& w = q.small(b, NySkin::Wood);
            const Vec3 l = b + Vec3(0, .32f, s);
            block(w, l + Vec3(-.35f, 0, 0), Vec3(.62f, 0, 0), kUp * .025f, Vec3(0, 0, .32f), kWhite);
            block(w, l + Vec3(.52f, .20f, 0), Vec3(.28f, .20f, 0), Vec3(-.014f, .020f, 0), Vec3(0, 0, .32f), kWhite);
            for (float x : { -.85f, .35f }) box(w, l + Vec3(x, -.17f, 0), Vec3(.03f, .15f, .28f), kTimber);
        }
        rod(q.small(b, NySkin::Enamel), b, b + kUp * 2.3f, .03f, .025f, kWhite, 6);
        for (int k = 0; k < 8; ++k) {
            const Vec3 a = heading(TWO_PI * (float)k / 8) * 1.45f, e = heading(TWO_PI * (float)(k + 1) / 8) * 1.45f;
            tri(q.small(b, NySkin::Moulded), kUp, b + a + kUp * 2.05f, b + e + kUp * 2.05f, b + kUp * 2.45f, k & 1 ? kWhite : Vec3(.10f, .34f, .42f));
            tri(q.small(b, NySkin::Plaster), -kUp, b + a + kUp * 2.03f, b + e + kUp * 2.03f, b + kUp * 2.42f, Vec3(.35f, .40f, .42f));
        }
    }
    {
        const Vec3 b(777.6f, D, z + 9);
        SimpleMeshData& w = q.small(b, NySkin::Wood);
        for (float x : { -.4f, .4f }) for (float s : { -.4f, .4f }) beam(w, b + Vec3(x * 1.3f, 0, s * 1.3f), b + Vec3(x, 1.7f, s), .04f, kWhite);
        box(w, b + kUp * 1.72f, Vec3(.46f, .03f, .46f), kWhite);
        box(w, b + Vec3(-.42f, 2.1f, 0), Vec3(.03f, .36f, .44f), Vec3(.55f, .06f, .05f));
        for (float y : { .45f, .85f, 1.25f }) beam(w, b + Vec3(.46f, y, -.45f), b + Vec3(.46f, y, .45f), .025f, kWhite);
        q.d.solid(b + kUp * .9f, Vec3(.5f, .9f, .5f), Surface::Wood);
    }
    for (float x : { x0 + 1.4f, x1 - 1.4f }) for (float s : { -17.0f, 0.0f, 17.0f }) {
        if (x < 780 && s == 0) continue;
        lampPost(q.d, q.big.at(c), Vec3(x, D, z + s), 4.4f, kWhite * .8f, Vec3(.95f, .90f, .78f));
    }
    for (float s : { -1.0f, 1.0f }) for (int i = 0; i < 3; ++i) {      // held in place by piles
        const Vec3 p(x1 + .75f, 0, z + s * 26 * (float)i * .5f);
        if (i || s > 0) rod(q.of(c, NySkin::Enamel), Vec3(p.x, kBed, p.z), Vec3(p.x, 4.2f, p.z), .32f, .32f, kBlack * 2, 10);
    }
    q.d.labels.push_back({ "Floating Bath", Vec3(800, 0, z), 2 });
}

// ======================== lighthouse, lights on the bridge ====================
void lighthouse(Quay& q) {
    const Vec3 c(930, kWater, 800);
    const Vec3 schist(.27f, .27f, .28f), red(.50f, .06f, .04f);
    NyPart& p = q.big.at(c);
    SimpleMeshData& s = p.of(NySkin::Stone);
    // Ledges a step high out of the water on the west side, so that a swimmer can land.
    box(s, Vec3(c.x, .5f * (kBed + 1.0f), c.z), Vec3(7.5f, .5f * (1.0f - kBed), 7.5f), schist * .8f);
    q.d.solid(Vec3(c.x, .5f * (kBed + 1.05f), c.z), Vec3(8.0f, .5f * (1.05f - kBed), 8.0f));
    stairs(q.d, s, Vec3(c.x - 11.6f, 1.05f - .19f * 12, c.z), Vec3(1, 0, 0), 3.2f, .19f * 12, 3.7f, 12, schist * 1.4f, -3.0f);
    for (int i = 0; i < 9; ++i) {
        const float a = TWO_PI * ((float)i + .5f) / 9 - HALF_PI;
        crag(s, Vec3(c.x, -2.6f, c.z) + heading(a) * pick(q.rng, 7.6f, 8.6f), Vec3(pick(q.rng, 2.6f, 3.4f), pick(q.rng, 3.3f, 4.6f), pick(q.rng, 2.6f, 3.4f)), 91u + (uint32_t)i * 17u, schist);
    }
    const Vec3 b(c.x, 1.0f, c.z);
    prism(s, [&] { std::vector<Vec3> o; for (int i = 0; i < 12; ++i) o.push_back(b + heading(-TWO_PI * (float)i / 12) * 7.2f); return o; }(), .98f, 1.05f, Vec3(.42f, .41f, .39f));
    SimpleMeshData& m = p.of(NySkin::Metal);
    lathe(s, b, { { 3.0f, 0 }, { 2.8f, 1.1f } }, Vec3(.50f, .48f, .43f), 18);
    lathe(m, b, { { 2.35f, 1.1f }, { 1.75f, 9.4f }, { 2.1f, 9.7f }, { 2.6f, 9.8f }, { 2.6f, 10.0f }, { 1.2f, 10.0f } }, red, 20);
    for (float y : { 4.0f, 6.9f }) lathe(m, b, { { 2.42f - .072f * (y - 1.1f), y }, { 2.40f - .072f * (y - 1.1f), y + .16f } }, red * .7f, 20);
    for (int i = 0; i < 10; ++i) {
        const Vec3 a = heading(TWO_PI * (float)i / 10), e = heading(TWO_PI * (float)(i + 1) / 10);
        beam(m, b + a * 2.5f + kUp * 10, b + a * 2.5f + kUp * 11.05f, .03f, kBlack);
        for (float y : { 10.5f, 11.05f }) beam(m, b + a * 2.5f + kUp * y, b + e * 2.5f + kUp * y, .025f, kBlack);
        beam(m, b + a * 1.22f + kUp * 10, b + a * 1.22f + kUp * 12.1f, .04f, kWhite);
    }
    lathe(p.glow, b, { { .5f, 10.3f }, { .75f, 11.0f }, { .5f, 11.8f }, { 0, 11.9f } }, Vec3(.85f, .82f, .70f), 12);
    lathe(m, b, { { 1.5f, 12.1f }, { 1.35f, 12.3f }, { .4f, 13.2f }, { .28f, 13.6f }, { .05f, 13.8f }, { .03f, 15.2f }, { 0, 15.2f } }, red * .8f, 16);
    lathe(s, b, { { 1.05f, 10.0f }, { 1.05f, 10.25f }, { 0, 10.3f } }, kWhite, 12);
    box(m, b + Vec3(-2.62f, 2.15f, 0), Vec3(.35f, 1.05f, .5f), Vec3(.10f, .06f, .05f));
    for (float y : { 5.2f, 7.8f }) for (int i = 1; i < 4; ++i) {
        const Vec3 o = heading(HALF_PI * (float)i + (y > 6 ? .8f : 0));
        block(m, b + o * (2.38f - .072f * (y - 1.1f)) + kUp * y, cross(kUp, o) * .24f, kUp * .42f, o * .06f, kPane);
    }
    q.d.solid(b + kUp * 5.0f, Vec3(1.9f, 5.0f, 1.9f), Surface::Metal);
    q.d.lamps.push_back({ b + kUp * 11.0f, Vec3(1, .95f, .80f), 900, 60, 85, 30 });
    // The oil store and a boat drawn up.
    const Vec3 o(c.x + 3.6f, 1.05f, c.z + 4.2f);
    box(p.of(NySkin::Brick), o + kUp * 1.1f, Vec3(1.3f, 1.1f, 1.0f), Vec3(.42f, .24f, .18f));
    box(m, o + kUp * 2.28f, Vec3(1.5f, .08f, 1.2f), kBlack);
    q.d.solid(o + kUp * 1.15f, Vec3(1.3f, 1.15f, 1.0f));
    append(q.fine.at(c), skiff(Vec3(.55f, .55f, .50f)), pose(Vec3(c.x + 2.2f, 1.22f, c.z - 4.6f), 1.1f, 0, .06f));
    railing(q.small(c, NySkin::Metal), Vec3(c.x - 7.2f, 1.05f, c.z + 1.7f), Vec3(c.x - 11.2f, -.9f, c.z + 1.7f), 1.0f, 1.0f, kRailing, 2);
    q.d.labels.push_back({ "Kings Light", Vec3(930, 0, 800), 2 });
}

void bridgeLights(Quay& q) {
    // On brackets at the caissons' corners, under the deck: red marks a pier, green the way through.
    for (float x : { ny::kTowerX0, ny::kTowerX1 })
        for (float s : { -1.0f, 1.0f })
            for (float e : { -1.0f, 1.0f }) {
                const Vec3 p(x + e * 5.35f, 5.6f, ny::kCrossZ + s * 14.2f);
                NyPart& part = q.big.at(p);
                box(part.of(NySkin::Enamel), p - Vec3(e * .1f, .10f, 0), Vec3(.24f, .05f, .16f), kBlack);
                lathe(part.glow, p, { { .16f, -.04f }, { .20f, .20f }, { .16f, .42f } }, Vec3(.85f, .05f, .03f), 8);
                lathe(part.of(NySkin::Enamel), p + kUp * .42f, { { .24f, 0 }, { .05f, .16f }, { 0, .2f } }, kBlack, 8);
            }
}
}
} // namespace nyharbour

void buildNyHarbour(const NewYork& city, const RoadNet&, NyDetail& out) {
    using namespace nyharbour;
    Quay q{ city, out };
    buildCargoDock(q);
    timberPier(q);
    fingerPier(q);
    buildFerryTerminal(q);
    marina(q);
    poolBarge(q);
    lighthouse(q);
    bridgeLights(q);
    promenade(q);
    q.big.into(out);
    q.fine.into(out);
    buildFarShore(out);
}
} // namespace pm
