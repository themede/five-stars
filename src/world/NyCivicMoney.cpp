// NyCivicMoney.cpp - a savings bank with its vault, and a post office. Two halls with
// a counter across them: one all marble and brass, one of oak and enamel.
#include "NyCivicThings.h"
#include <cmath>

namespace pm { namespace nyciv {
using namespace nymesh;
namespace {
// A round door as thick as a man's arm is long, swung clear of the hole it shuts.
// f is the wall it hangs on, cx the middle of the hole, r its radius.
void vaultDoor(Works& w, const Face& f, float cx, float cy, float r) {
    NyPart& q = w.h.things.at(f.at(cx, 0, .3f));
    Mesh& m = q.of(K::Metal);
    // The ring the bolts go into.
    Vec3 last[3];
    for (int i = 0; i <= 28; ++i) {
        const float a = TWO_PI * (float)i / 28.0f;
        const Vec3 d = f.r * std::sin(a) + kUp * std::cos(a), c = f.at(cx, cy, 0);
        if (dot(d, kUp) * (r + .34f) + cy < .02f) {
            last[0] = last[1] = last[2] = Vec3();
            continue;
        }
        const Vec3 p[3] = { c + d * r + f.n * .16f, c + d * (r + .24f) + f.n * .16f, c + d * (r + .34f) };
        if (length(last[0]) > 0) {
            facing(m, f.n, last[0], last[1], p[1], p[0], kSteel * 1.15f);
            facing(m, d + f.n * .5f, last[1], last[2], p[2], p[1], kSteel * .8f);
            facing(m, -d, last[0], p[0], p[0] - f.n * .16f, last[0] - f.n * .16f, kChrome * .7f);
        }
        for (int k = 0; k < 3; ++k) last[k] = p[k];
        if (i % 2 == 0) rod(m, c + d * (r + .12f) + f.n * .16f, c + d * (r + .12f) + f.n * .175f, .035f, .035f, kSlate, 8);
    }
    // The door itself, standing open at a right angle on its crane hinge.
    const float hx = cx + r + .34f;
    const Vec3 c = f.at(hx + .28f, cy, r + .50f), ax = f.r;
    const Vec3 u = f.n;
    auto disc = [&](float x0, float x1, float r0, float r1, const Vec3& col) { rod(m, c + ax * x0, c + ax * x1, r0, r1, col, 28); };
    disc(-.16f, .0f, r - .10f, r - .02f, kChrome * .9f);
    disc(.0f, .20f, r + .03f, r + .06f, kSteel);
    disc(.20f, .24f, r - .12f, r - .14f, kSteel * 1.2f);
    for (int i = 0; i < 12; ++i) {
        const float a = TWO_PI * (float)i / 12.0f;
        const Vec3 d = u * std::sin(a) + kUp * std::cos(a);
        rod(m, c - ax * .08f + d * (r - .16f), c - ax * .08f + d * (r + .05f), .035f, .035f, kChrome * 1.1f, 7);
        beam(m, c - ax * .175f + d * .16f, c - ax * .175f + d * (r - .16f), .014f, kBrass);
    }
    disc(-.22f, -.16f, .16f, .20f, kBrass);
    for (int i = 0; i < 5; ++i) {
        const float a = TWO_PI * (float)i / 5.0f;
        const Vec3 d = u * std::sin(a) + kUp * std::cos(a);
        rod(m, c + ax * .30f, c + ax * .30f + d * .30f, .016f, .012f, kBrass, 6);
        ball(m, c + ax * .30f + d * .32f, Vec3(.032f, .032f, .032f), kBrass, 4, 7);
    }
    disc(.24f, .33f, .06f, .05f, kBrass);
    for (float y : { -.34f, .34f }) { rod(m, c + ax * .24f + kUp * y + u * .42f, c + ax * .28f + kUp * y + u * .42f, .075f, .07f, kBlack, 12); }
    for (float y : { cy - .55f, cy + .55f }) { block(m, f.at(hx + .10f, y, .30f), f.r * .22f, kUp * .10f, f.n * .30f, kSteel * .8f); }
    rod(m, f.at(hx, cy - .85f, .16f), f.at(hx, cy + .85f, .16f), .08f, .08f, kSteel, 10);
    solidOn(w.s, f, hx, hx + .62f, .05f, 2.2f, 0, 2 * r + .55f, Surface::Metal);
}
void depositBoxes(Works& w, const Face& f, float x0, float x1, float high) {
    if (x0 > x1) std::swap(x0, x1);
    Mesh& m = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0)).of(K::Metal);
    Mesh& p = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0)).of(K::Plaster);
    bar(m, f, x0, x1, .12f, high, 0, .30f, kSteel * .55f, kNoFoot);
    const int n = std::max(1, (int)std::lround((x1 - x0) / .30f));
    float y = .16f;
    for (int row = 0; y < high - .12f; ++row) {
        const float t = row < 2 ? .34f : row < 5 ? .22f : .14f;
        if (y + t > high - .02f) break;
        for (int i = 0; i < n; ++i) {
            const float a = lerpf(x0 + .02f, x1 - .02f, (float)i / (float)n), b = lerpf(x0 + .02f, x1 - .02f, (float)(i + 1) / (float)n);
            bar(m, f, a + .008f, b - .008f, y + .008f, y + t - .008f, .30f, .312f, kBrass * (.8f + .06f * (float)((i * 3 + row * 5) % 6)), kNoFoot);
            panel(p, f, .5f * (a + b) - .02f, .5f * (a + b) + .02f, y + .5f * t, y + .5f * t + .03f, .316f, kSlate);
        }
        y += t;
    }
    solidOn(w.s, f, x0, x1, 0, high, 0, .30f, Surface::Metal);
}
}

void bank(const Plan& plan, NyDetail& out) {
    Works w(out, plan, 711);
    const float W = plan.w, C = .5f * W;
    const int front = w.volume({ 0, W, 0, 11.6f, .9f, 23.2f }, K::Stone, kLime, 1.2f),
              rear = w.volume({ 0, W, 0, 5.4f, 23.2f, 38.2f }, K::Brick, kBrickBuff, .7f);
    w.base(front, K::Granite, kGranite, 1.1f);
    (void)rear;
    Finish marble = finish(kCream, 1.5f, kMarble * .75f, Ground::Checks, kMarble * .95f, Vec3(.16f, .22f, .18f));
    marble.dress.dadoSkin = K::Stone;
    marble.dress.crown = .7f;
    marble.dress.crownOut = .4f;
    marble.grain = .72f;
    Finish quiet = finish(kSage * 1.7f, 1.0f, kWalnut * 1.4f, Ground::Carpet, Vec3(.20f, .06f, .05f), Vec3());
    Finish steel = finish(kSteel * .9f, 0, kSteel, Ground::Tiles, kSteel * .75f, Vec3());
    steel.dress.skin = K::Metal;
    steel.dress.crown = .0f;
    steel.ceiling = kSteel;
    const int hall = w.space({ .4f, W - .4f, kFoot, 8.6f, 3.3f, 22.8f }, marble, "Savings bank", .34f, .5f);
    const int porch = w.space({ C - 1.9f, C + 1.9f, kFoot, 3.9f, 1.35f, 3.0f }, marble, "Bank vestibule", .3f, .4f);
    const int lobby = w.space({ .4f, W - .4f, kFoot, 3.7f, 23.2f, 28.4f }, quiet, "Vault lobby", .22f, .75f);
    const int vault = w.space({ .9f, 7.1f, kFoot, 2.95f, 29.3f, 36.9f }, steel, "Vault", .24f, .85f);
    const int coupons = w.space({ 8.2f, W - .4f, kFoot, 3.0f, 28.8f, 37.4f }, quiet, "Coupon room", .2f, .8f);
    w.door(porch, 0, C - 1.1f, C + 1.1f, 3.1f, kBronze, .16f);
    w.door(hall, 0, C - 1.1f, C + 1.1f, 2.9f, kBronze, .16f);
    w.door(hall, 2, 9.4f, 10.9f, 2.5f, kWalnut, .14f);
    w.door(vault, 0, 1.75f, 3.65f, 2.05f, kSteel, 0);
    w.leafed(coupons, 0, 9.6f, 10.8f, kWalnut * 1.6f);
    for (float u : { 1.75f, W - 1.75f }) { w.window(front, 0, u - .85f, u + .85f, 1.9f, 6.9f, 2, 6, kBronze, kLime); }
    w.window(front, 0, C - 1.1f, C + 1.1f, 4.4f, 6.9f, 3, 3, kBronze, kLime);
    w.windows(front, 0, .8f, W - .8f, 5, 1.2f, 9.15f, 10.7f, 2, 2, kBronze, kLime);
    w.raise();

    // ---- the front: four pilasters, a pediment, a name cut in the frieze
    const Face f = w.outer(front, 0);
    for (float u : { .55f, 3.35f, W - 3.35f, W - .55f }) pilasterOn(w, f, u, .42f, 1.1f, 7.7f, .22f, kLime * 1.05f);
    Mesh& st = w.s.fine.at(f.at(C, 0, 0)).of(K::Stone);
    bar(st, f, 0, W, 7.7f, 8.6f, 0, .24f, kLime);
    named(w.s.fine.at(f.at(C, 0, 0)).of(K::Bronze), f, C, 7.92f, .46f, W - 1.6f, "SEAWARD SAVINGS BANK", .26f, kBronze);
    course(w, f, 0, W, 8.6f, .42f, .52f, kLime * 1.05f);
    dentils(st, f, .1f, W - .1f, 8.46f, .13f, .12f, .12f, .24f, .36f, kLime * 1.05f);
    course(w, f, 0, W, 11.2f, .40f, .30f, kLime);
    bar(st, f, C - 1.5f, C - 1.16f, .15f, 3.3f, 0, .16f, kGranite * 1.2f);
    bar(st, f, C + 1.16f, C + 1.5f, .15f, 3.3f, 0, .16f, kGranite * 1.2f);
    course(w, f, C - 1.65f, C + 1.65f, 3.3f, .34f, .34f, kGranite * 1.2f);
    nya::lantern(w.s, f, C - 2.1f, 2.6f, .62f, kBronze);
    nya::lantern(w.s, f, C + 2.1f, 2.6f, .62f, kBronze);
    signOver(w, f, 1.75f, 1.32f, .13f, "FOUNDED 1868", kBronze, kGold);

    // ---- the hall: tellers behind brass on the left, the officers' desks on the right
    NyPart& ceil = w.h.form(C, 13);
    coffers(w.h, ceil, { .8f, W - .8f, 0, 0, 3.8f, 22.4f }, 8.58f, 4, 6, .22f, .3f, kCream * 1.05f, Vec3(.30f, .36f, .32f), true);
    const Face tell = w.stand(3.9f, kFoot, 12.8f, kToRight);
    guichet(w, tell, -6.4f, 5.2f, 5, kMarble * .8f, kBrass, kBlack, 2.3f);
    for (int i = 0; i < 5; ++i) {
        const float x = -6.4f + 11.6f * ((float)i + .5f) / 5.0f;
        NyPart& q = w.h.things.at(tell.at(x, 0, -.5f));
        till(q, turnedBack(shifted(tell, x + .55f, -.55f)), 0, 1.10f, -.25f);
        papers(q.of(K::Plaster), tell, x - .35f, 1.10f, -.44f, 3, 40u + (uint32_t)i);
        static const char* const over[5] = { "DEPOSITS", "SAVINGS", "PAYMENTS", "EXCHANGE", "BONDS" };
        written(q.of(K::GoldLeaf), tell, x, 2.13f, .13f, 1.7f, over[i], -.074f, kGold);
        chair(q, w.stand(2.3f, kFoot, inPlan(plan, tell.at(x, 0, 0)).z, kToRight), Seat::Stool, kLeather);
    }
    serve(w, tell, -4.06f, .75f, NyUse::Look, 0, "The teller's window");
    serve(w, tell, 2.9f, .75f, NyUse::Work, kParcels, "Carry the bank's papers");
    cabinets(w, w.wallOf(hall, 3), w.x(hall, 3, 17.0f), 6, Vec3(.20f, .26f, .20f));
    clockOn(w, w.wallOf(hall, 3), w.x(hall, 3, 12.6f), 5.0f, .55f);
    for (int i = 0; i < 3; ++i) {
        const float v = 8.4f + 3.9f * (float)i;
        const Face d = w.stand(10.0f, kFoot, v, kToLeft);
        rug(w, 8.3f, 12.0f, v - 1.5f, v + 1.5f, kFoot, Vec3(.10f, .17f, .13f), kGold * .5f);
        desk(w, d, 1.7f, Desk::Boss, false);
        deskChair(w, w.stand(11.45f, kFoot, v, kToLeft), kLeather);
        const Face c = w.stand(9.15f, kFoot, v + .45f, kToRight);
        chair(w.thing(c), c, Seat::Club, kLeather);
        sit(w, c, 0, 0, "Across from the loan officer");
        painting(w.h, w.wallOf(hall, 1), w.x(hall, 1, v), 1.95f, 1.5f, 1.05f,
                i == 0   ? Picture::Portrait
                : i == 1 ? Picture::Harbour
                         : Picture::Portrait,
                kGold);
    }
    // The writing table down the middle, with its slips and pens on chains.
    const Face t = w.stand(6.4f, kFoot, 10.4f, kToFront);
    buffet(w, shifted(t, 0, .35f), -.55f, .55f, 1.02f, .7f, K::Stone, kMarble * .7f, kBlack, 1);
    papers(w.thing(t).of(K::Plaster), t, 0, 1.03f, 0, 5, 77);
    deskLamp(w.thing(t), t.at(.35f, 1.03f, 0), t.r, kBottle * 1.6f);
    ropeLine(w, { w.h.at(5.2f, kFoot, 14.2f), w.h.at(5.2f, kFoot, 15.8f), w.h.at(5.2f, kFoot, 17.4f) }, kRed * .8f);
    for (float v : { 6.6f, 12.8f, 19.0f }) pendant(w.h, w.h.at(6.5f, 8.3f, v), 3.2f, .62f, Light::Lantern, 210);
    for (float v : { 7.5f, 14.0f, 20.6f })
        for (int side : { 1, 3 }) sconce(w.h, w.wallOf(hall, side), w.x(hall, side, v), 3.4f, .5f, Light::Globe);
    globe(w, C, 3.9f, 2.1f, .2f, 70, .5f);
    palm(w.h, 11.7f, kFoot, 4.0f, 2.1f, kBrass);
    palm(w.h, 11.7f, kFoot, 20.4f, 2.1f, kBrass);
    bench(w, w.wallOf(hall, 2), w.x(hall, 2, 8.4f), w.x(hall, 2, 5.6f), kWalnut * 1.5f, true);
    sit(w, w.wallOf(hall, 2), w.x(hall, 2, 7.0f), .72f, "Bench of the savings bank");
    signOver(w, w.wallOf(hall, 2), w.x(hall, 2, 10.15f), 2.85f, .16f, "SAFE DEPOSIT", kBronze, kGold);

    // ---- down to the money
    const Face vf = w.wallOf(lobby, 2);
    vaultDoor(w, vf, w.x(lobby, 2, 2.7f), 1.05f, 1.02f);
    look(w, vf, w.x(lobby, 2, 5.4f), 3.6f, "The round door of the vault");
    desk(w, w.stand(9.2f, kFoot, 25.0f, kToLeft), 1.4f, Desk::Boss, true);
    deskChair(w, w.stand(10.6f, kFoot, 25.0f, kToLeft), kLeather);
    globe(w, 3.6f, 3.7f, 25.6f, .2f, 110, .5f);
    globe(w, 9.4f, 3.7f, 26.4f, .2f, 90, .5f);
    bench(w, w.wallOf(lobby, 0), w.x(lobby, 0, 6.6f), w.x(lobby, 0, 4.2f), kWalnut * 1.5f, true);
    sit(w, w.wallOf(lobby, 0), w.x(lobby, 0, 5.4f), .72f, "Waiting for the vault");
    ropeLine(w, { w.h.at(5.4f, kFoot, 28.0f), w.h.at(5.4f, kFoot, 26.6f), w.h.at(4.2f, kFoot, 26.6f) }, kRed * .8f);
    palm(w.h, 11.6f, kFoot, 27.7f, 1.7f, kBrass);
    painting(w.h, w.wallOf(lobby, 3), w.x(lobby, 3, 25.6f), 1.3f, 1.7f, 1.2f, Picture::Fields, kGold);
    depositBoxes(w, w.wallOf(vault, 3), w.x(vault, 3, 36.6f), w.x(vault, 3, 30.6f), 2.7f);
    depositBoxes(w, w.wallOf(vault, 1), w.x(vault, 1, 30.0f), w.x(vault, 1, 36.6f), 2.7f);
    depositBoxes(w, w.wallOf(vault, 2), w.x(vault, 2, 6.7f), w.x(vault, 2, 1.3f), 2.7f);
    const Face vt = w.stand(4.0f, kFoot, 33.6f, kToFront);
    buffet(w, shifted(vt, 0, .45f), -.85f, .85f, .92f, .9f, K::Metal, kSteel * .7f, kBlack, 2);
    for (int i = 0; i < 9; ++i) {
        const float x = -.6f + .24f * (float)(i % 6), y = .93f + (i > 5 ? .08f : 0), d = .1f - .24f * (float)(i % 2);
        crate(w.thing(vt).of(K::GoldLeaf), vt, x, x + .19f, y, y + .075f, d, d + .11f, kGold * 1.2f, 0);
    }
    for (int i = 0; i < 10; ++i)
        crate(w.thing(vt).of(K::Plaster), vt, .25f + .11f * (float)(i % 5), .34f + .11f * (float)(i % 5), .93f + .05f * (float)(i / 5),
                .975f + .05f * (float)(i / 5), -.34f, -.14f, i & 1 ? Vec3(.18f, .30f, .20f) : kPaper, 0);
    look(w, vt, 0, .85f, "Gold on the vault table");
    tubes(w, 4.0f, 2.95f, 31.2f, 1.6f, true, 90);
    tubes(w, 4.0f, 2.95f, 35.2f, 1.6f, true, 90);
    for (int i = 0; i < 3; ++i) { // booths to be alone with one's box in
        const Face b = shifted(w.wallOf(coupons, 1), w.x(coupons, 1, 31.1f + 2.3f * (float)i));
        Mesh& m = w.h.things.at(b.at(0, 0, .4f)).of(K::Wood);
        for (float x : { -1.05f, 1.05f }) {
            crate(m, b, x - .03f, x + .03f, 0, 1.75f, .02f, 1.25f, kWalnut * 1.6f);
            solidOn(w.s, b, x - .04f, x + .04f, 0, 1.75f, 0, 1.25f);
        }
        crate(m, b, -1.02f, 1.02f, .74f, .78f, .02f, .60f, kWalnut * 1.9f, 0);
        solidOn(w.s, b, -1.02f, 1.02f, 0, .78f, 0, .60f);
        deskLamp(w.h.things.at(b.at(0, 0, .4f)), b.at(-.6f, .78f, .25f), b.r, kBottle * 1.6f);
        const Face c = turnedBack(shifted(b, 0, 1.0f));
        chair(w.thing(c), c, Seat::Slat, kWalnut * 1.6f);
        if (i < 2) sit(w, c, 0, 0, "A booth for one's own papers");
    }
    globe(w, 9.4f, 3.0f, 30.6f, .16f, 80, .35f);
    globe(w, 9.4f, 3.0f, 35.4f, .16f, 80, .35f);
    w.label("Seaward Savings", C, 12);
}

void postOffice(const Plan& plan, NyDetail& out) {
    Works w(out, plan, 733);
    const float W = plan.w, C = .5f * W;
    const int front = w.volume({ 0, W, 0, 9.4f, .9f, 14.2f }, K::Brick, kBrickBuff, 1.0f),
              rear = w.volume({ 0, W, 0, 6.2f, 14.2f, 41.2f }, K::Brick, kBrickDark, .7f);
    w.base(front, K::Granite, kGranite, 1.2f);
    Finish pub = finish(kCream, 1.45f, Vec3(.17f, .24f, .19f), Ground::Tiles, Vec3(.46f, .36f, .28f), Vec3());
    pub.dress.dadoSkin = K::Stone;
    pub.dress.crown = .4f;
    pub.grain = .5f;
    Finish work = finish(kInstitute, 1.3f, kSage, Ground::Boards, kOak * 1.3f, kOak * 1.0f);
    work.dress.dadoSkin = K::Plaster;
    Finish dock = finish(kWhitewash * .85f, 0, kSage, Ground::Plain, kConcrete, Vec3());
    dock.dress.skin = K::Brick;
    const int hall = w.space({ .4f, W - .4f, kFoot, 5.8f, 1.3f, 10.6f }, pub, "Post office", .32f, .5f);
    const int sort = w.space({ .4f, W - .4f, kFoot, 5.2f, 11.0f, 28.0f }, work, "Sorting room", .28f, .6f);
    const int yard = w.space({ .4f, W - .4f, kFoot, 4.8f, 28.4f, 40.8f }, dock, "Mail platform", .22f, .5f);
    w.door(hall, 0, C - 1.2f, C + 1.2f, 2.9f, kIron, .12f);
    w.leafed(hall, 2, 10.0f, 11.2f, kSage * 1.2f);
    w.door(sort, 2, C - 1.1f, C + 1.1f, 2.9f, kIron, .10f);
    w.door(yard, 3, 34.0f, 37.0f, 3.2f, kIron, .10f);
    for (float u : { 1.9f, W - 1.9f }) w.window(front, 0, u - 1.0f, u + 1.0f, 1.55f, 5.2f, 3, 5, kIron, kLime);
    w.window(front, 0, C - 1.2f, C + 1.2f, 3.55f, 5.2f, 4, 2, kIron, kLime);
    w.windows(front, 0, .6f, W - .6f, 5, 1.25f, 7.0f, 8.5f, 2, 2, kIron, kLime);
    w.windows(rear, 1, 24.6f, 28.0f, 1, 1.7f, 2.6f, 4.8f, 4, 3);
    w.windows(rear, 3, 24.6f, 28.0f, 1, 1.7f, 2.6f, 4.8f, 4, 3);
    w.raise();

    const Face f = w.outer(front, 0);
    Mesh& st = w.s.fine.at(f.at(C, 0, 0)).of(K::Stone);
    quoins(w, f, 0, 1.2f, 9.0f, .75f, kLime, false);
    quoins(w, f, W, 1.2f, 9.0f, .75f, kLime, true);
    bar(st, f, 0, W, 5.65f, 6.55f, 0, .10f, kLime);
    named(w.s.fine.at(f.at(C, 0, 0)).of(K::Bronze), f, C, 5.84f, .52f, W - 2.0f, "CITY POST OFFICE", .12f, kBronze);
    course(w, f, 0, W, 6.55f, .24f, .24f, kLime);
    course(w, f, 0, W, 9.0f, .40f, .45f, kLime);
    dentils(st, f, .1f, W - .1f, 8.88f, .12f, .12f, .12f, 0, .14f, kLime);
    for (float e : { -1.0f, 1.0f }) {
        bar(st, f, C + e * 1.45f - .22f, C + e * 1.45f + .22f, .15f, 3.25f, 0, .16f, kGranite * 1.2f);
        nya::lantern(w.s, f, C + e * 3.35f, 2.65f, .6f, kSage * .5f);
    }
    bar(st, f, C - 1.8f, C + 1.8f, 3.05f, 3.35f, 0, .3f, kGranite * 1.2f);
    // A flag over the door, and two letter boxes against the wall.
    {
        const Vec3 a = f.at(C, 6.6f, .12f), b = f.at(C, 8.3f, 1.7f);
        NyPart& q = w.s.fine.at(a);
        rod(q.of(K::Bronze), a, b, .035f, .025f, kBrass, 7);
        ball(q.of(K::GoldLeaf), b, Vec3(.07f, .07f, .07f), kGold, 5, 8);
        const Vec3 dn = normalize(Vec3(0, -1, 0));
        for (int i = 0; i < 6; ++i) {
            const float t0 = .30f + .11f * (float)i, t1 = t0 + .11f;
            const Vec3 p = lerp(a, b, t0), r = lerp(a, b, t1), s0 = f.r * (.05f * std::sin(1.7f * (float)i)),
                       s1 = f.r * (.05f * std::sin(1.7f * (float)(i + 1)));
            for (float e : { -1.0f, 1.0f })
                facing(q.of(K::Plaster), f.r * e, p + s0 * .2f, r + s1 * .2f, r + dn * 1.15f + s1, p + dn * 1.15f + s0,
                        i & 1 ? kNavy * 3.0f : kNavy * 2.6f);
        }
    }
    for (float u : { 2.75f, W - 2.75f }) {
        const Face b = shifted(f, u);
        NyPart& q = w.s.fine.at(b.o);
        Mesh& m = q.of(K::Metal);
        crate(m, b, -.27f, .27f, .18f, 1.15f, .02f, .50f, kNavy * 2.6f);
        const size_t from = m.verts.size();
        for (int i = 0; i < 6; ++i) {
            const float a0 = PI * (float)i / 6.0f, a1 = PI * (float)(i + 1) / 6.0f;
            auto r = [&](float x, float a) { return b.at(x, 1.15f + .24f * std::sin(a), .26f - .24f * std::cos(a)); };
            facing(m, kUp * std::sin(.5f * (a0 + a1)) - b.n * std::cos(.5f * (a0 + a1)), r(-.27f, a0), r(.27f, a0), r(.27f, a1), r(-.27f, a1),
                    kNavy * 2.6f);
            for (float e : { -.27f, .27f }) tri(m, b.r * e, b.at(e, 1.15f, .26f), r(e, a0), r(e, a1), kNavy * 2.6f);
        }
        smooth(m, from, .8f);
        bar(m, b, -.2f, .2f, 1.0f, 1.04f, .5f, .53f, kChrome, 0);
        for (float x : { -.22f, .22f }) crate(m, b, x - .03f, x + .03f, 0, .18f, .08f, .44f, kSlate);
        written(q.of(K::Paper), b, 0, .72f, .13f, .42f, "LETTERS", .505f, kPaper);
        panel(q.of(K::Paper), b, -.14f, .14f, .38f, .62f, .505f, kPaper);
        solidOn(w.s, b, -.27f, .27f, 0, 1.35f, 0, .5f, Surface::Metal);
    }

    // ---- the public side
    const Face g = w.stand(5.0f, kFoot, 8.2f, kToFront);
    guichet(w, g, -4.5f, 4.55f, 5, kOak * 1.2f, kBrass, kWalnut * 1.6f, 2.35f);
    static const char* const over[5] = { "STAMPS", "PARCELS", "SAVINGS", "ABROAD", "ENQUIRE" };
    for (int i = 0; i < 5; ++i) {
        const float x = -4.5f + 9.05f * ((float)i + .5f) / 5.0f;
        written(w.h.things.at(g.at(x, 0, 0)).of(K::GoldLeaf), g, x, 2.18f, .13f, 1.4f, over[i], -.074f, kGold);
        NyPart& q = w.h.things.at(g.at(x, 0, -.4f));
        papers(q.of(K::Plaster), g, x + .3f, 1.10f, -.44f, 3, 90u + (uint32_t)i);
        lathe(q.of(K::Metal), g.at(x - .4f, 1.09f, -.45f),
                { { .14f, 0 }, { .15f, .02f }, { .03f, .05f }, { .03f, .16f }, { .13f, .19f }, { .12f, .20f }, { 0, .18f } }, kBrass, 10);
    }
    serve(w, g, -2.7f, .75f, NyUse::Work, kParcels, "Parcels to deliver");
    serve(w, g, 2.7f, .75f, NyUse::Look, 0, "The enquiry window");
    // Four hundred small doors, each with its number plate and its key.
    for (int side : { 1, 3 }) {
        const Face b = w.wallOf(hall, side);
        const float x0 = std::min(w.x(hall, side, 2.2f), w.x(hall, side, 6.4f)), x1 = x0 + 4.2f;
        NyPart& q = w.h.things.at(b.at(x0 + 2, 0, 0));
        Mesh& m = q.of(K::Metal);
        bar(q.of(K::Wood), b, x0 - .12f, x1 + .12f, .55f, 2.32f, 0, .10f, kOak * 1.2f, 0);
        for (int i = 0; i < 20; ++i)
            for (int k = 0; k < 9; ++k) {
                const float a = x0 + .21f * (float)i, y = .62f + .18f * (float)k;
                bar(m, b, a + .008f, a + .202f, y, y + .165f, .10f, .112f, kBrass * (.75f + .05f * (float)((i * 7 + k * 3) % 7)), kNoFoot);
                panel(m, b, a + .07f, a + .14f, y + .10f, y + .135f, .116f, kSlate);
            }
        solidOn(w.s, b, x0 - .12f, x1 + .12f, 0, 2.3f, 0, .11f);
    }
    look(w, w.wallOf(hall, 3), w.x(hall, 3, 4.3f), .8f, "Four hundred letter boxes");
    const Face t = w.stand(C, kFoot, 4.9f, kToFront);
    buffet(w, shifted(t, 0, .32f), -.95f, .95f, 1.0f, .64f, K::Varnished, kOak * 1.2f, kWalnut * 1.8f, 2);
    papers(w.thing(t).of(K::Plaster), t, -.4f, 1.01f, 0, 4, 5);
    papers(w.thing(t).of(K::Plaster), t, .45f, 1.01f, .02f, 3, 6);
    board(w, w.wallOf(hall, 1), w.x(hall, 1, 8.1f), 1.0f, 1.1f, 1.2f, false);
    painting(w.h, w.wallOf(hall, 2), w.x(hall, 2, 5.0f), 3.35f, 7.2f, 1.6f, Picture::Harbour, kOak);
    clockOn(w, w.wallOf(hall, 2), w.x(hall, 2, 10.6f), 3.6f, .42f);
    for (float u : { 3.2f, W - 3.2f }) globe(w, u, 5.8f, 4.6f, .26f, 170, 1.7f);
    globe(w, 6.0f, 5.8f, 9.4f, .2f, 80, 1.9f);

    // ---- behind it: cases of pigeonholes, tables, sacks on their frames, a belt
    for (int i = 0; i < 2; ++i) {
        const Face b = w.wallOf(sort, i ? 1 : 3);
        const float lo = std::min(w.x(sort, i ? 1 : 3, 12.6f), w.x(sort, i ? 1 : 3, 22.6f));
        for (int k = 0; k < 4; ++k) {
            const float x0 = lo + 2.5f * (float)k, x1 = x0 + 2.35f;
            NyPart& q = w.h.things.at(b.at(x0 + 1, 0, 0));
            Mesh &o = q.of(K::Wood), &p = q.of(K::Plaster);
            bar(o, b, x0, x1, .95f, 2.25f, 0, .06f, kOak * .7f, 0);
            crate(o, b, x0, x1, .80f, .86f, 0, .62f, kOak * 1.3f, 0);
            for (int c = 0; c <= 10; ++c) {
                const float x = lerpf(x0, x1, (float)c / 10.0f);
                bar(o, b, x - .008f, x + .008f, .95f, 2.25f, .06f, .30f, kOak * 1.2f, 0);
            }
            for (int r = 0; r <= 6; ++r) {
                const float y = .95f + 1.3f * (float)r / 6.0f;
                bar(o, b, x0, x1, y - .008f, y + .008f, .06f, .295f, kOak * 1.2f, kNoEnds);
            }
            for (int c = 0; c < 10; ++c)
                for (int r = 0; r < 6; ++r) {
                    const int n = (c * 7 + r * 11 + k * 5) % 7;
                    if (n < 2) continue;
                    const float x = x0 + .235f * (float)c + .02f, y = .96f + 1.3f * (float)r / 6.0f;
                    bar(p, b, x, x + .195f, y, y + .02f * (float)n, .07f, .24f, n & 1 ? kPaper : kPaper * .85f, kNoFoot);
                }
            for (float x : { x0 + .05f, x1 - .05f }) crate(o, b, x - .03f, x + .03f, 0, .80f, .5f, .58f, kOak * .8f);
            papers(p, b, .5f * (x0 + x1), .86f, .42f, 3, 200u + (uint32_t)(i * 9 + k));
        }
        solidOn(w.s, b, lo, lo + 9.85f, 0, .9f, 0, .62f);
        solidOn(w.s, b, lo, lo + 9.85f, .9f, 2.25f, 0, .30f);
    }
    serve(w, w.wallOf(sort, 3), w.x(sort, 3, 16.0f), .95f, NyUse::Work, kParcels, "Sort a round and walk it");
    // The belt down the middle, parcels riding on it.
    {
        const Face b = w.stand(C, kFoot, 18.0f, kToRight);
        NyPart& q = w.h.things.at(b.o);
        Mesh& m = q.of(K::Metal);
        crate(m, b, -5.0f, 5.0f, .62f, .78f, -.42f, .42f, kSage * .8f, 0);
        crate(q.of(K::Moulded), b, -4.98f, 4.98f, .78f, .80f, -.36f, .36f, kRubber * 1.6f, 0);
        for (int i = 0; i <= 5; ++i)
            for (float d : { -.36f, .36f })
                crate(m, b, -4.9f + 1.96f * (float)i - .03f, -4.9f + 1.96f * (float)i + .03f, 0, .62f, d - .03f, d + .03f, kSlate);
        for (int i = 0; i < 9; ++i) {
            const float x = -4.5f + 1.05f * (float)i, s = .14f + .05f * (float)((i * 5) % 4);
            crate(q.of(K::Wood), b, x - s, x + s, .80f, .80f + 1.3f * s, -.8f * s, .9f * s, Vec3(.44f, .31f, .18f) * (.8f + .08f * (float)(i % 5)),
                    0);
            panel(q.of(K::Paper), b, x - .5f * s, x + .4f * s, .80f + .5f * s, .80f + .9f * s, .9f * s + .004f, kPaper);
        }
        solidOn(w.s, b, -5.0f, 5.0f, 0, 1.0f, -.42f, .42f, Surface::Metal);
    }
    for (int i = 0; i < 4; ++i)
        sack(w, w.wallOf(sort, 2), w.x(sort, 2, 1.0f + .85f * (float)i), .45f, .34f, Vec3(.46f, .42f, .32f), i == 1 ? "MAIL" : nullptr);
    for (int i = 0; i < 4; ++i) w.s.solid(.65f + .85f * (float)i, 1.35f + .85f * (float)i, kFoot, .95f, 27.2f, 27.95f, Surface::Sand);
    for (float v : { 13.4f, 18.4f, 23.6f }) {
        dish(w, 3.2f, 5.2f, v, 120, kSage * .5f, 1.6f);
        dish(w, W - 3.2f, 5.2f, v, 0, kSage * .5f, 1.6f);
    }
    cabinets(w, w.wallOf(sort, 0), w.x(sort, 0, 4.2f), 4, kSage);
    extinguisher(w, w.wallOf(sort, 2), w.x(sort, 2, 8.8f));

    parcels(w, w.wallOf(yard, 1), w.x(yard, 1, 29.4f), w.x(yard, 1, 34.4f), .8f, 1.9f, 81);
    parcels(w, w.wallOf(yard, 2), w.x(yard, 2, 10.6f), w.x(yard, 2, 5.4f), .7f, 1.6f, 82);
    trolley(w, w.stand(3.0f, kFoot, 31.0f, kToRight), kSage, 2);
    trolley(w, w.stand(8.6f, kFoot, 37.2f, kToFront), kSage, 2);
    for (int i = 0; i < 3; ++i)
        sack(w, w.wallOf(yard, 3), w.x(yard, 3, 29.6f + .8f * (float)i), .42f, .32f, Vec3(.46f, .42f, .32f), i == 1 ? "MAIL" : nullptr);
    solidOn(w.s, w.wallOf(yard, 3), w.x(yard, 3, 29.3f), w.x(yard, 3, 31.5f), 0, .85f, .1f, .75f, Surface::Sand);
    for (float v : { 31.4f, 37.6f }) dish(w, C, 4.8f, v, 130, kSlate, 1.0f);
    signOver(w, w.wallOf(yard, 2), w.x(yard, 2, 8), 2.5f, .24f, "NO MAIL LEFT BEHIND", kNavy * 1.5f, kPaper);
    w.label("Post Office", C, 10);
}

}} // namespace pm::nyciv
