// NyTowerBelvoirHouse.cpp - what the people of the Belvoir have in common: a doorman and
// his desk, a lounge, their parcels, and on the first storey a club with a gymnasium,
// billiards, a cinema for thirty and a wine store with everybody's own bin.
#include "NyTowerBelvoir.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm { namespace nytower { namespace homes {
using namespace nymesh;
using namespace towercore;

RoomLook belvoirHall() {
    RoomLook l = look(Vec3(.62f, .56f, .44f), Ground::Checks, kMarble * .95f, Vec3(.24f, .20f, .16f), TowerZone::Private);
    l.f.grain = .6f; l.f.dress.dado = 1.0f; l.f.dress.dadoCol = kWalnut * 1.6f; l.f.dress.crown = .18f; l.f.dress.crownOut = .12f; l.muffle = .85f;
    return l;
}
namespace {
RoomLook clubLook(const Vec3& wall, Ground g, const Vec3& a, const Vec3& b) {
    RoomLook l = look(wall, g, a, b, TowerZone::Private);
    l.f.dress.dado = 1.1f; l.f.dress.dadoCol = kWalnut * 1.5f; l.f.dress.crown = .16f; l.f.dress.crownOut = .12f;
    l.blind = Blind::Drapes; l.cloth = kBottle * 1.6f; l.frame = kBronze * 1.4f; l.f.grain = g == Ground::Boards ? .12f : .5f;
    return l;
}
// Behind the lifts: the way up for maids, coal once, and pianos.
void serviceLanding(Storey& k, int room) {
    const Face f = k.wall(room, 0), s = k.wall(room, 1);
    NyPart& q = k.part(shifted(s, 1.4f));
    bar(q.of(K::Brushed), s, .8f, 2.0f, 0, 2.2f, 0, .04f, kSteel * .8f, kNoFoot);         // the goods lift's doors
    bar(q.of(K::Enamel), s, 1.385f, 1.415f, .02f, 2.18f, .04f, .05f, kBlack, 0);
    bar(q.of(K::Bronze), s, 2.2f, 2.32f, 1.1f, 1.34f, 0, .03f, kBrass, 0);
    written(q.of(K::Enamel), s, 1.4f, 2.32f, .10f, 1.2f, "GOODS LIFT", .012f, kBlack);
    for (int i = 0; i < 2; ++i) {
        const Vec3 o = f.at(.5f + .62f * (float)i, 0, .36f);
        lathe(k.part(f).of(K::Brushed), o, { { .22f, 0 }, { .26f, .66f }, { .28f, .70f }, { .06f, .78f }, { 0, .78f } }, kSteel * .7f, 12);
        k.w.s.out.solid(o + kUp * .37f, Vec3(.24f, .37f, .24f), Surface::Metal);
    }
    const Face t = shifted(f, 2.6f, .40f);
    trolley(k.w, t, kSteel, 1);
    k.act(t, 0, .9f, TowerAct::Vend, "Take something off the trolley", 15, .8f);
    hoursOf(k.spot(s, 1.4f, .9f, FolkAct::Bags, TowerUse::Work, "porter", true), 8, 10);
    tubes(k.w, k.cu + 3.9f, k.box(room).y1, k.cv + 1.7f, 1.2f, true, 50);
}
}
Storey::Services belvoirServices(Storey& k) {
    Storey::Services s;
    s.look = look(kInstitute, Ground::Plain, kConcrete, kConcrete, TowerZone::Staff);
    s.lobby = belvoirHall(); s.stair = look(kCream * .9f, Ground::Plain, kSlate * 1.5f, kSlate); s.metal = kBrass * .9f;
    s.a = "Linen"; s.b = "Service lift";
    s.first = [&k](int r) { storeRoom(k, r, 0, 1); };
    s.second = [&k](int r) { serviceLanding(k, r); };
    return s;
}

// ------------------------------------------------------------- the first storey ---
namespace {
void gymnasium(Fit& f) {
    Storey& k = f.k;
    const int in = f.door();
    const float half = .5f * f.len(across(in));
    // Mats, a horse, bars on the wall, and a ring too small to run away in.
    if (const Fit::Put r = f.stand(1.9f, 1.9f, .8f, kToFront, .35f, .5f)) {
        NyPart& q = k.part(r.f);
        crate(q.of(K::SignBoard), r.f, -1.9f, 1.9f, 0, .30f, -1.9f, 1.9f, kNavy * 1.6f, kNoFoot);
        crate(q.of(K::Linen), r.f, -1.85f, 1.85f, .30f, .32f, -1.85f, 1.85f, kLinen * .85f, 0);
        for (float a : { -1.75f, 1.75f }) for (float b : { -1.75f, 1.75f }) { rod(q.of(K::Metal), r.f.at(a, .3f, b), r.f.at(a, 1.62f, b), .05f, .05f, kSteel, 9); crate(q.of(K::Plaster), r.f, a - .09f, a + .09f, .7f, 1.6f, b - .09f, b + .09f, a * b > 0 ? kRed : kNavy * 2, 0); }
        for (int h = 0; h < 3; ++h) for (int s = 0; s < 4; ++s) {
            const float y = .75f + .37f * (float)h, a = HALF_PI * (float)s;
            const Vec3 d = r.f.r * std::sin(a) + r.f.n * std::cos(a), e = r.f.r * std::cos(a) - r.f.n * std::sin(a), o = r.f.at(0, y, 0) + d * 1.75f;
            beam(q.of(K::Linen), o - e * 1.75f, o + e * 1.75f, .018f, h == 1 ? kLinen : kRed);
        }
        k.solid(r.f, -1.9f, 1.9f, 0, .32f, -1.9f, 1.9f);
        for (int i = 0; i < 4; ++i) { const float a = HALF_PI * (float)i; const Vec3 d = r.f.r * std::sin(a) + r.f.n * std::cos(a), e = r.f.r * std::cos(a) - r.f.n * std::sin(a); k.w.s.out.solid(r.f.o + d * 1.75f + kUp * 1.1f, Vec3(std::fabs(e.x) * 1.75f + .03f, .4f, std::fabs(e.z) * 1.75f + .03f), Surface::Default); }
    }
    if (const Fit::Put q = f.any(across(in), 2.85f, .20f, .9f, .85f, 2.6f)) { wallBars(k.w, q.f, -1.42f, 1.42f); k.act(q.f, 0, .75f, TowerAct::Exercise, "Pull yourself up on the wall bars", 1, 1.0f); hoursOf(k.spot(q.f, -.7f, .9f, FolkAct::Stretch, TowerUse::Home, "resident", true), 7, 9); }
    if (const Fit::Put q = f.any(in + 1, 2.0f, .6f, .9f, .5f, 1.0f)) {
        Mesh& m = k.part(q.f).of(K::Metal);
        for (int r = 0; r < 2; ++r) {                                // dumb-bells by weight
            bar(m, q.f, -1.0f, 1.0f, .34f + .38f * (float)r, .37f + .38f * (float)r, .06f, .46f, kIron * 1.8f, 0);
            for (int i = 0; i < 6; ++i) {
                const float x = -.8f + .32f * (float)i, z = .045f + .006f * (float)(5 - i) + .012f * (float)(1 - r), y = .37f + .38f * (float)r + z;
                rod(m, q.f.at(x, y, .14f), q.f.at(x, y, .38f), .014f, .014f, kChrome, 6);
                for (float d : { .10f, .34f }) rod(m, q.f.at(x, y, d), q.f.at(x, y, d + .08f), z, z, kBlack * 1.5f, 9);
            }
        }
        for (float x : { -1.0f, .96f }) bar(m, q.f, x, x + .04f, 0, .80f, .06f, .46f, kIron * 1.8f, kNoFoot);
        k.solid(q.f, -1.0f, 1.0f, 0, .85f, .04f, .48f);
        k.act(q.f, .3f, .95f, TowerAct::Exercise, "Lift something heavy", 2, .9f);
        hoursOf(k.spot(q.f, -.5f, 1.0f, FolkAct::Stretch, TowerUse::Home, "resident", true), 18, 20);
    }
    if (const Fit::Put q = f.stand(.35f, .35f, .85f, kToFront, .8f, .8f)) {      // a sack on a chain
        const Vec3 o = q.f.o;
        const float top = f.b.y1 - k.y;
        rod(k.part(q.f).of(K::Brushed), o + kUp * 1.75f, o + kUp * top, .008f, .008f, kSteel, 5);
        lathe(k.part(q.f).of(K::Hide), o, { { .0f, .62f }, { .16f, .64f }, { .18f, .70f }, { .18f, 1.70f }, { .15f, 1.76f }, { 0, 1.76f } }, kLeather * 1.6f, 14);
        k.w.s.out.solid(o + kUp * 1.18f, Vec3(.17f, .56f, .17f), Surface::Default);
        k.act(q.f, 0, .80f, TowerAct::Exercise, "Hit the sack", 3, .8f);
        hoursOf(k.spot(q.f, 0, .85f, FolkAct::Box, TowerUse::Home, "resident", true), 17, 18.5f);
    }
    if (const Fit::Put q = f.stand(1.1f, .40f, .6f, kToFront, .8f, .3f)) {       // to row and get nowhere
        Mesh& m = k.part(q.f).of(K::Metal);
        crate(m, q.f, -1.05f, .55f, .16f, .22f, -.05f, .05f, kSteel, 0);
        crate(m, q.f, .5f, 1.0f, 0, .55f, -.22f, .22f, kSteel * .8f, kNoFoot);
        crate(k.part(q.f).of(K::Hide), q.f, -.65f, -.30f, .24f, .31f, -.17f, .17f, kLeather, 0);
        rod(m, q.f.at(.30f, .62f, -.24f), q.f.at(.30f, .62f, .24f), .015f, .015f, kOak, 6);
        k.solid(q.f, -1.05f, 1.0f, 0, .3f, -.22f, .22f);
        k.act(q.f, -.4f, .65f, TowerAct::Exercise, "Row five hundred strokes", 4, .8f);
    }
    if (const Fit::Put q = f.any(in, 1.8f, .45f, .5f, .9f, .9f)) { bench(k.w, q.f, -.85f, .85f, kOak, false); hoursOf(k.spot(q.f, 0, .26f, FolkAct::Sit, TowerUse::Work, "trainer"), 7, 20); }
    if (const Fit::Put q = f.any(in, 1.6f, .05f, .5f, .1f, 2.1f)) mirrorOn(k.w, q.f, -.75f, .75f, .15f, 2.05f, kChrome);
    clockOn(k.w, k.wall(f.room, across(in)), half, 2.55f, .20f);
    k.troughs(f.room, 3.2f, 75);
}
void billiards(Fit& f) {
    Storey& k = f.k;
    int n = 0;
    for (float t : { .28f, .74f }) if (const Fit::Put r = f.longU() ? f.stand(.78f, 1.42f, .95f, kToFront, t, .5f) : f.stand(1.42f, .78f, .95f, kToFront, .5f, t)) {
        const Face s = f.longU() ? k.at(k.t.inPlan(r.f.o).x, k.t.inPlan(r.f.o).z, kToRight) : r.f;
        NyPart& q = k.part(s);
        Mesh& w = q.of(K::Wood);
        crate(w, s, -1.40f, 1.40f, .62f, .84f, -.76f, .76f, kWalnut * 1.6f, 0);
        crate(q.of(K::Plaster), s, -1.28f, 1.28f, .835f, .845f, -.64f, .64f, kBottle * 3.0f, 0);
        for (float a : { -1.0f, 1.0f }) { crate(w, s, -1.40f, 1.40f, .84f, .89f, a > 0 ? .66f : -.76f, a > 0 ? .76f : -.66f, kWalnut * 1.9f, 0); crate(w, s, a > 0 ? 1.30f : -1.40f, a > 0 ? 1.40f : -1.30f, .84f, .89f, -.76f, .76f, kWalnut * 1.9f, 0); }
        for (float x : { -1.2f, 0.0f, 1.2f }) for (float d : { -.6f, .6f }) lathe(w, s.at(x, 0, d), { { .06f, 0 }, { .09f, .10f }, { .055f, .22f }, { .08f, .62f } }, kWalnut * 1.4f, 9);
        for (float x : { -1.27f, 0.0f, 1.27f }) for (float d : { -.65f, .65f }) rod(q.of(K::Moulded), s.at(x, .846f, d), s.at(x, .848f, d), .055f, .055f, kBlack, 9);
        for (int i = 0; i < 11; ++i) { const float a = 2.39f * (float)i, d = .12f * std::sqrt((float)i) + .02f; ball(q.of(K::Paper), s.at(.35f + d * std::cos(a) * 1.8f, .873f, d * std::sin(a)), Vec3(.028f, .028f, .028f), i ? clothTone(i) * 1.3f : kPaper, 5, 8); }
        beam(w, s.at(-1.1f, .90f, .2f), s.at(.1f, .875f, .05f), .010f, kOak * 1.3f);
        k.solid(s, -1.40f, 1.40f, 0, .89f, -.76f, .76f);
        for (float x : { -.7f, 0.0f, .7f }) {                        // three green shades in a row over it
            rod(q.of(K::Bronze), s.at(x, 1.95f, 0), s.at(x, f.b.y1 - k.y, 0), .008f, .008f, kBrass, 5);
            lathe(q.of(K::Metal), s.at(x, 1.72f, 0), { { .24f, 0 }, { .20f, .10f }, { .05f, .22f }, { 0, .23f } }, kBottle * 2.0f, 14);
        }
        const Vec3 at = k.t.inPlan(s.o);
        k.lamp(at.x, 1.68f, at.z, 90, 6);
        hoursOf(k.spot(s, .5f, 1.12f, FolkAct::Counter, TowerUse::Home, "resident", true), 20.0f + (float)n, 23);
        hoursOf(k.spot(s, -.8f, 1.15f, FolkAct::ArmsFolded, TowerUse::Home, "resident", true), 20.0f + (float)n, 23);
        k.act(s, -.3f, 1.2f, TowerAct::Exercise, "Play a frame of billiards", 5 + n, 1.0f);
        ++n;
    }
    if (const Fit::Put q = f.any(f.door() + 1, 1.3f, .10f, .6f, .5f, 1.9f)) {   // cues, the slate
        Mesh& w = k.part(q.f).of(K::Wood);
        for (float y : { .35f, 1.35f }) bar(w, q.f, -.6f, .6f, y, y + .06f, 0, .08f, kWalnut * 1.5f, 0);
        for (int i = 0; i < 8; ++i) rod(w, q.f.at(-.5f + .14f * (float)i, .38f, .06f), q.f.at(-.5f + .14f * (float)i, 1.80f, .04f), .014f, .006f, kOak * 1.3f, 6);
    }
    for (int i = 0; i < 3; ++i) if (const Fit::Put q = f.any(f.door() + 1 + i, 1.9f, .95f, .5f, .8f, .9f)) { const Face s = shifted(q.f, 0, .48f); sofa(k.w, s, 1.8f, kLeather * 1.4f); if (i < 2) hoursOf(k.spot(s, .3f, .10f, i ? FolkAct::SitPaper : FolkAct::SitDrink, TowerUse::Home, "resident"), 19, 22.5f); }
    k.spots(f.room, 3.0f, 35);
}
void screening(Fit& f) {
    Storey& k = f.k;
    const Box3& b = f.b;
    // The picture at one end, a rake of seats before it, the beam from a hole in the other wall.
    const Face s = k.wall(f.room, 1);
    NyPart& q = k.part(shifted(s, .5f * s.len, .3f));
    const float mid = .5f * s.len;
    panel(q.of(K::Paper), s, mid - 1.9f, mid + 1.9f, .75f, 2.60f, .10f, kPaper * 1.05f);
    crate(q.of(K::Moulded), s, mid - 2.0f, mid + 2.0f, .65f, .75f, .03f, .12f, kBlack, 0);
    crate(q.of(K::Moulded), s, mid - 2.0f, mid + 2.0f, 2.60f, 2.70f, .03f, .12f, kBlack, 0);
    for (float e : { -1.0f, 1.0f }) curtain(q.of(K::Velvet), s, mid + (e < 0 ? -2.75f : 1.95f), mid + (e < 0 ? -1.95f : 2.75f), .02f, 2.85f, .16f, .07f, .18f, kRed * .8f, true);
    monitorOn(k.w, s, mid, 1.0f, 2.6f, .11f, 1);
    f.keep({ b.u1 - 2.6f, b.v0, b.u1, b.v1 });
    for (float u = b.u1 - 3.4f; u > b.u0 + 1.6f; u -= 1.10f) for (int side = 0; side < 2; ++side) {
        const float v0 = side ? .5f * (b.v0 + b.v1) + .55f : b.v0 + 1.0f, v1 = side ? b.v1 - 1.25f : .5f * (b.v0 + b.v1) - .55f;
        if (v1 - v0 < 1.1f || !f.free({ u - .35f, v0, u + .25f, v1 })) continue;
        const Face r = k.at(u, .5f * (v0 + v1), kToRight);
        const float h = .5f * (v1 - v0);
        tipSeats(k.w, r, -h, h, kRed * .7f, kWalnut, false);
        k.solid(r, -h, h, 0, .62f, -.22f, .12f);
        for (int i = 0; i < (int)(2 * h / .56f); ++i) if (k.g.chance(.35f)) hoursOf(k.spot(r, -h + .56f * ((float)i + .5f), .02f, k.g.chance(.8f) ? FolkAct::Sit : FolkAct::SitDoze, TowerUse::Home, "resident"), 20.5f, 22.3f);
    }
    k.act(k.at(b.u1 - 1.8f, .5f * (b.v0 + b.v1), kToRight), 0, 0, TowerAct::Read, "See what is on tonight", 750, 1.0f);
    for (int i = 0; i < 4; ++i) sconce(k.w.h, k.wall(f.room, i & 1 ? 2 : 3), (i < 2 ? .25f : .8f) * k.wall(f.room, i & 1 ? 2 : 3).len, 1.9f, .16f, Light::Lantern);
    k.spots(f.room, 4.0f, 40);
}
void wineCellar(Fit& f) {
    Storey& k = f.k;
    const Box3& b = f.b;
    int bin_ = 0;
    // Rows of bins with a number to each, a table with a candle between them.
    for (float u = b.u0 + .9f; u < b.u1 - .8f; u += 1.75f) for (float v : { b.v0 + 2.1f, b.v1 - 2.6f }) {
        if (!f.free({ u - .42f, v - 1.1f, u + .42f, v + 1.1f })) continue;
        for (int e = 0; e < 2; ++e) {
            const Face s = shifted(k.at(u, v, e ? kToRight : kToLeft), 0, .02f);
            stock(k.w.h, s, -1.05f, 1.05f, .10f, 6, .31f, .36f, Goods::Bottles, kWalnut);
            char no[8]; std::snprintf(no, sizeof no, "%d", ++bin_);
            written(k.part(s).of(K::GoldLeaf), s, 0, 2.02f, .12f, .4f, no, .37f, kGold);
        }
        k.solid(k.at(u, v, kToRight), -1.05f, 1.05f, 0, 2.05f, -.40f, .40f);
        f.keep({ u - .42f, v - 1.1f, u + .42f, v + 1.1f });
    }
    const float cv = .5f * (b.v0 + b.v1) - .25f;
    for (float t : { .3f, .7f }) {
        const Face s = k.at(lerpf(b.u0, b.u1, t), cv, kToFront);
        if (!f.free({ lerpf(b.u0, b.u1, t) - .3f, cv - .3f, lerpf(b.u0, b.u1, t) + .3f, cv + .3f })) continue;
        barrel(k.part(s), s.o, .28f, .92f, kOak, kIron * 2);
        for (int i = 0; i < 3; ++i) glassAt(k.part(s).of(K::Metal), s.at(-.12f + .11f * (float)i, .93f, .05f * (float)(i & 1)), .15f, Vec3(.30f, .02f, .04f));
        k.solid(s, -.27f, .27f, 0, .92f, -.27f, .27f);
        k.act(s, 0, .70f, TowerAct::Vend, "Taste a glass from the barrel", 16, .8f);
        hoursOf(k.spot(s, .72f, .0f, FolkAct::Cup, TowerUse::Work, "cellarman"), 14, 20);
    }
    k.spots(f.room, 2.8f, 45, Vec3(1.0f, .66f, .36f));
}
void playroom(Fit& f) {
    Storey& k = f.k;
    if (const Fit::Put q = f.stand(1.5f, .55f, .8f, kToRight, .3f, .5f)) {       // a slide
        NyPart& o = k.part(q.f);
        const Vec3 a = q.f.at(-.95f, 1.15f, 0), c = q.f.at(1.35f, .12f, 0);
        const Vec3 d = normalize(c - a), up = normalize(cross(q.f.n, d)) * (cross(q.f.n, d).y > 0 ? 1.0f : -1.0f);
        block(o.of(K::Enamel), (a + c) * .5f, d * (.5f * length(c - a)), q.f.n * .24f, up * .015f, kRed);
        for (float e : { -.26f, .26f }) block(o.of(K::Metal), (a + c) * .5f + q.f.n * e + up * .06f, d * (.5f * length(c - a)), q.f.n * .015f, up * .07f, Vec3(.60f, .44f, .06f));
        for (float e : { -.24f, .24f }) { beam(o.of(K::Enamel), q.f.at(-1.35f, 0, e), q.f.at(-.95f, 1.55f, e), .022f, kNavy * 2.5f); beam(o.of(K::Enamel), q.f.at(-.95f, 0, e), q.f.at(-.95f, 1.15f, e), .022f, kNavy * 2.5f); }
        for (int i = 1; i < 5; ++i) crate(o.of(K::Wood), q.f, -1.36f + .085f * (float)i, -1.26f + .085f * (float)i, .24f * (float)i, .24f * (float)i + .03f, -.24f, .24f, kOak, 0);
        k.solid(q.f, -1.3f, 1.3f, 0, .7f, -.27f, .27f);
        k.act(q.f, 0, .75f, TowerAct::Exercise, "Go down the slide", 8, .9f);
    }
    for (float x : { .65f, .88f }) if (const Fit::Put q = f.stand(.8f, .8f, .3f, kToFront, x, .6f)) {
        roundTable(k.part(q.f), q.f.o - kUp * .26f, .45f, clothTone((int)(x * 10)), false);
        k.solid(q.f, -.4f, .4f, 0, .48f, -.4f, .4f);
        for (int i = 0; i < 3; ++i) {
            const float a = TWO_PI * (float)i / 3.0f;
            const Vec3 d = q.f.r * std::sin(a) + q.f.n * std::cos(a);
            const Face c{ q.f.o + d * .66f, cross(d, kUp) * -1.0f, -d, 0 };
            chair(k.part(c), c, Seat::Stool, clothTone(i));
            if (i) { TowerSpot& s = k.spot(c, 0, 0, FolkAct::SitTable, TowerUse::Home, "child"); s.table = .48f; s.seat = .42f; hoursOf(s, 15, 17.5f); }
        }
    }
    if (const Fit::Put q = f.stand(1.3f, 1.3f, .4f, kToFront, .12f, .55f)) {      // the sand box
        NyPart& o = k.part(q.f);
        for (int s = 0; s < 4; ++s) { const Vec3 d = s & 1 ? q.f.r : q.f.n, e = s & 1 ? q.f.n : q.f.r; block(o.of(K::SignBoard), q.f.o + d * (s < 2 ? 1.2f : -1.2f) + kUp * .15f, e * 1.25f, kUp * .15f, d * .06f, kRed); }
        crate(o.of(K::Plaster), q.f, -1.15f, 1.15f, 0, .18f, -1.15f, 1.15f, Vec3(.62f, .52f, .34f), 0);
        for (int i = 0; i < 3; ++i) lathe(o.of(K::Plaster), q.f.at(-.5f + .45f * (float)i, .18f, .3f - .4f * (float)(i & 1)), { { .15f, 0 }, { .11f, .16f }, { 0, .16f } }, Vec3(.56f, .46f, .29f), 9);
        lathe(o.of(K::Enamel), q.f.at(.6f, .18f, -.6f), { { .07f, 0 }, { .10f, .16f }, { .085f, .15f }, { 0, .03f } }, kNavy * 2.5f, 10);
        k.solid(q.f, -1.25f, 1.25f, 0, .3f, -1.25f, 1.25f);
        hoursOf(k.spot(q.f, .3f, 1.65f, FolkAct::Kneel, TowerUse::Home, "child", true), 14.5f, 17);
    }
    if (const Fit::Put q = f.stand(.55f, .30f, .5f, kToRight, .48f, .6f)) {       // the horse
        NyPart& o = k.part(q.f);
        Mesh& w = o.of(K::Wood);
        for (float z : { -.18f, .18f }) for (int i = 0; i < 6; ++i) { const auto at = [&](int j) { const float a = -.75f + .25f * (float)j; return q.f.at(.75f * std::sin(a), .85f - .82f * std::cos(a), z); }; beam(w, at(i), at(i + 1), .022f, kRed); }
        blob(w, q.f.at(0, .62f, 0), q.f.r * .34f, kUp * .15f, q.f.n * .13f, kLinen, 6, 10);
        rod(w, q.f.at(.26f, .68f, 0), q.f.at(.42f, .95f, 0), .09f, .065f, kLinen, 8);
        blob(w, q.f.at(.50f, .98f, 0), q.f.r * .15f - kUp * .05f, kUp * .075f, q.f.n * .06f, kLinen, 5, 8);
        for (float x : { -.25f, .25f }) for (float z : { -.14f, .14f }) beam(w, q.f.at(x, .55f, z * .7f), q.f.at(x * 1.7f, .10f, z), .026f, kLinen);
        crate(o.of(K::Moulded), q.f, -.12f, .12f, .74f, .79f, -.13f, .13f, kRed, 0);
        k.solid(q.f, -.5f, .55f, 0, .8f, -.2f, .2f);
    }
    rug(k.w, f.u(.55f), f.u(.95f), f.v(.35f), f.v(.85f), k.y + .004f, Vec3(.30f, .42f, .58f), Vec3(.66f, .50f, .10f));
    for (int i = 0; i < 30; ++i) {                                   // bricks, all over
        const Face c = k.at(k.g.in(f.b.u0 + .5f, f.b.u1 - .5f), k.g.in(f.b.v0 + .5f, f.b.v1 - 1.2f), k.g.in(0, 3));
        block(k.part(c).of(K::Wood), c.at(0, .06f, 0), c.r * .06f, kUp * .06f, c.n * .06f, clothTone(i) * 1.4f);
    }
    for (int i = 0; i < 2; ++i) if (const Fit::Put q = f.any(f.door() + 1 + 2 * i, 1.6f, .37f, .5f, .5f, 1.2f)) bookcase(k, q.f, 1.6f, 2, clothTone(3 + i));
    if (const Fit::Put q = f.any(f.door(), .9f, .95f, .4f, .85f, .8f)) { const Face c = shifted(q.f, 0, .48f); chair(k.part(c), c, Seat::Club, kMint); hoursOf(k.spot(c, 0, .08f, FolkAct::SitBook, TowerUse::Work, "governess"), 14.5f, 18); }
    k.spots(f.room, 2.6f, 60);
}
}
void belvoirClub(Storey& k) {
    const int front = k.corridors(belvoirHall(), "Corridor", -1);
    k.core(belvoirServices(k));
    LandingLook d; d.metal = kGold; d.runner = kNavy * 1.5f; d.power = 70;
    landing(k, front, false, d);
    landing(k, front + 1, true, d);
    const Frame a(k, false, false), b(k, false, true), r(k, true, false);
    const float all = k.U1 - k.U0, h = .5f * kPart;
    DoorSpec in; in.look = TowerDoorLook::Glazed; in.wide = 1.10f; in.casing = kWalnut * 1.4f;
    const auto named = [&](const char* s) { DoorSpec e = in; e.label = s; return e; };
    // The two ends of the house, each a room of a hundred square metres.
    const auto end = [&](const Frame& f, const RoomLook& l, const char* name) {
        const float z0 = f.Z(f.hall0()) + h, z1 = f.Z(f.all() - f.hall0()) - h;
        const Cell c = f.cell(Part::Work, 0, f.end() - kPart, z0, z1, name);
        const int room = k.room(c.u0, c.u1, c.v0, c.v1, l, name);
        Fit at(k, room);
        for (int i = 0; i < 2; ++i) {
            const float v = i ? k.V1 - .5f * (a.hall0() + a.hall1()) : k.V0 + .5f * (a.hall0() + a.hall1());
            k.door(room, f.wall(1), v, named(name));
            at.way(f.wall(1), v, 1.10f);
        }
        return at;
    };
    RoomLook hard = clubLook(kCream, Ground::Boards, kOak * 1.2f, kOak); hard.blind = Blind::Venetian;
    RoomLook dark = clubLook(Vec3(.20f, .05f, .04f), Ground::Carpet, kBlack * 2, kBlack * 1.7f); dark.blind = Blind::Paper; dark.f.ceiling = kSlate; dark.f.dress.dado = 0; dark.muffle = .95f;
    RoomLook cellar = clubLook(kBrick, Ground::Tiles, kSlate * 2, kSlate * 1.5f); cellar.blind = Blind::Paper; cellar.f.dress.dado = 0; cellar.f.dress.crown = 0;
    RoomLook gay = clubLook(Vec3(.46f, .58f, .60f), Ground::Checks, Vec3(.56f, .50f, .36f), Vec3(.20f, .38f, .40f)); gay.f.dress.dadoCol = kWhitewash; gay.cloth = Vec3(.56f, .20f, .10f);
    const float m = a.X(.55f * all), e = b.X(.42f * all);
    Fit gym = end(a, hard, "Gymnasium"), table = end(r, clubLook(kBottle * 2.0f, Ground::Boards, kWalnut * 2, kWalnut * 1.7f), "Billiard room");
    const Cell film = rowRoom(k, a, Part::Work, 0, m - h, dark, "Screening room", .30f * all, named("SCREENING ROOM"));
    const Cell cards = rowRoom(k, a, Part::Work, m + h, all, clubLook(Vec3(.50f, .40f, .24f), Ground::Carpet, Vec3(.24f, .07f, .05f), Vec3(.22f, .06f, .045f)), "Card room", .66f * all, named("CARD ROOM"));
    const Cell wine = rowRoom(k, b, Part::Work, 0, e - h, cellar, "Wine store", .36f * all, named("WINE STORE"));
    const Cell play = rowRoom(k, b, Part::Work, e + h, all, gay, "Playroom", .60f * all, named("PLAYROOM"));
    gymnasium(gym);
    billiards(table);
    { Fit f(k, film); screening(f); }
    { Fit f(k, cards); Taste t; t.fine = true; t.wood = kWalnut * 1.5f; t.cloth = kLeather * 1.4f; t.field = kNavy * 1.4f; People p; p.a = "resident"; convector(k, cards.room); grandRoom(f, "Card room", Owner::Widow, t, p); }
    { Fit f(k, wine); wineCellar(f); }
    { Fit f(k, play); convector(k, play.room); playroom(f); }
}

// ---------------------------------------------------------------- downstairs ---
namespace {
void lounge(Storey& k, int room, int way, float at) {
    Fit f(k, room);
    f.way(way, at, 2.4f, false);
    const int far_ = across(way);
    if (const Fit::Put q = f.any(far_, 1.76f, .40f, 1.0f, .5f, 1.4f)) { fireplace(k, q.f, kMarble * .8f); painting(k.w.h, q.f, 0, 1.4f, 1.3f, .9f, Picture::Hills, kGold); }
    for (int i = 0; i < 3; ++i) if (const Fit::Put q = f.any(way + 1 + 2 * (i & 1), 2.1f, .95f, .7f, .25f + .3f * (float)i, .9f)) {
        const Face s = shifted(q.f, 0, .48f);
        sofa(k.w, s, 2.0f, i & 1 ? kBottle * 2.4f : kLeather * 1.5f);
        hoursOf(k.spot(s, -.5f, .10f, i ? FolkAct::SitPaper : FolkAct::SitTalk, TowerUse::Wait, "resident"), 9.5f + (float)i, 18);
        if (!i) hoursOf(k.spot(s, .5f, .10f, FolkAct::SitTalk, TowerUse::Wait, "resident"), 10, 12);
    }
    for (float x : { .12f, .42f, .60f, .85f }) if (const Fit::Put q = f.any(far_, 1.5f, .95f, .6f, x, .9f)) {     // chairs in twos, a lamp between
        for (float e : { -.42f, .42f }) { const Face s = shifted(q.f, e, .48f); chair(k.part(s), s, Seat::Club, x < .5f ? kBottle * 2.2f : kLeather * 1.5f); if (e * (x - .5f) > 0) hoursOf(k.spot(s, 0, .08f, FolkAct::SitBook, TowerUse::Wait, "resident"), 15, 21.5f); }
        k.solid(q.f, -.75f, .75f, 0, .45f, .08f, .85f);
        floorLamp(k, q.f.at(0, 0, .16f), kLinen, x < .5f ? 45.0f : 0.0f);
    }
    for (float x : { .3f, .7f }) if (const Fit::Put q = f.stand(.45f, .45f, .5f, kToFront, .5f, x)) { const Vec3 o = k.t.inPlan(q.f.o); lowTable(k, o.x, o.z, .4f, .4f, kWalnut * 1.5f); }
    if (const Fit::Put q = f.any(far_, 1.7f, 1.4f, .4f, .95f, 1.3f)) { piano(k.w, turnedBack(shifted(q.f, 0, .66f)), false); k.act(turnedBack(q.f), 0, -1.45f, TowerAct::Piano, "Play something for the lounge", 3, .9f); }
    if (const Fit::Put q = f.any(way + 1, 1.2f, .5f, .7f, .9f, 1.2f)) { chest(k, q.f, 1.2f, kWalnut * 1.5f, false); papers(k.part(q.f).of(K::Plaster), shifted(q.f, 0, .24f), 0, .86f, 0, 8, 5); k.act(q.f, 0, .9f, TowerAct::Read, "Read yesterday's paper", 752, .8f); }
    for (int i = 0; i < 2; ++i) if (const Fit::Put q = f.any(way, .7f, .7f, .3f, i ? .95f : .05f, .8f)) { const Vec3 o = k.t.inPlan(q.f.at(0, 0, .35f)); palm(k.w.h, o.x, k.y, o.z, 2.2f, kBrass); k.solid(q.f, -.2f, .2f, 0, .5f, .15f, .55f); }
    rug(k.w, f.u(.2f), f.u(.8f), f.v(.25f), f.v(.75f), k.y + .004f, kNavy * 1.6f, kGold * .8f);
    pendant(k.w.h, k.w.h.at(f.u(.5f), f.b.y1, f.v(.3f)), .8f, .5f, Light::Tiers, 120);
    pendant(k.w.h, k.w.h.at(f.u(.5f), f.b.y1, f.v(.75f)), .8f, .5f, Light::Tiers, 120);
}
// What came today, and the book in which it stands.
void parcelRoom(Storey& k, int room, float at) {
    Fit f(k, room);
    f.way(0, at, .95f);
    for (int i = 0; i < 4; ++i) if (const Fit::Put q = f.any(1 + i % 3, 2.0f, .5f, .7f, i < 3 ? .4f : .9f, 2.0f)) rack(k, q.f, -1.0f, 1.0f, 2.0f, .45f, 0);
    if (const Fit::Put q = f.stand(.9f, .45f, .7f)) {
        NyPart& o = k.part(q.f);
        crate(o.of(K::Wood), q.f, -.9f, .9f, .84f, .90f, -.42f, .42f, kOak, 0);
        for (float x : { -.8f, .8f }) for (float d : { -.34f, .34f }) beam(o.of(K::Wood), q.f.at(x, 0, d), q.f.at(x, .84f, d), .04f, kOak * .8f);
        for (int i = 0; i < 3; ++i) crate(o.of(K::Paper), q.f, -.75f + .42f * (float)i, -.45f + .42f * (float)i, .90f, 1.05f + .06f * (float)i, -.2f, .16f, i == 1 ? kPaper : kCard, 0);
        papers(o.of(K::Plaster), q.f, .62f, .902f, .1f, 2, 5);
        k.solid(q.f, -.9f, .9f, 0, .9f, -.42f, .42f);
        TowerSpot& s = k.spot(q.f, -.2f, .82f, FolkAct::Counter, TowerUse::Work, "porter", true);
        s.table = .9f; hoursOf(s, 8, 18);
        k.act(q.f, .5f, .85f, TowerAct::Sort, "Sort the parcels by storey", 2, .9f);
    }
    k.troughs(room, 3.0f, 70);
}
}
void belvoirGround(Storey& k) {
    GroundLook g;
    g.lobby = belvoirHall();
    g.lobby.zone = TowerZone::Public;
    g.lobby.f.dress.dado = 2.2f; g.lobby.f.dress.dadoSkin = K::Stone; g.lobby.f.dress.dadoCol = Vec3(.30f, .16f, .12f);
    g.hall = look(kInstitute, Ground::Plain, kConcrete, kConcrete); g.back = g.hall;
    g.left = "Residents' lounge"; g.right = "House office";
    g.leftLook = clubLook(Vec3(.46f, .38f, .24f), Ground::Boards, kOak, kWalnut * 2); g.leftLook.zone = TowerZone::Visitors;
    g.rightLook = clubLook(Vec3(.40f, .44f, .38f), Ground::Carpet, kBottle * 1.6f, kBottle * 1.5f); g.rightLook.zone = TowerZone::Visitors;
    g.metal = kGold; g.art = true;
    const GroundPlan p = groundFloor(k, g, { "Parcels", "Porters", "Boilers", "Switchboard" });
    Storey::Services s = belvoirServices(k);
    s.lobby = g.lobby;
    k.core(s);
    const Box3 b = k.box(p.lobby);
    const float cv = .5f * (b.v0 + b.v1);
    // The doorman sees the door and the lifts at once.
    guardDesk(k, k.at(k.cu + 5.4f, b.v1 - 2.3f, kToFront), 2.6f, kWalnut * 1.5f, kMarble, "doorman");
    k.spot(k.at(.5f * k.t.plan.w + 1.5f, b.v0 + 1.1f, kToFront), 0, 0, FolkAct::Pockets, TowerUse::Post, "doorman");
    directory(k, k.wall(p.lobby, 2), k.x(p.lobby, 2, k.cu - 5.1f), kGold);
    Fit f(k, p.lobby);
    f.way(0, .5f * k.t.plan.w, 2.6f, false);
    f.way(2, k.cu - 2.4f, 2.8f, false); f.way(2, k.cu + 2.4f, 1.0f); f.way(2, k.cu - 7.75f, 1.0f);
    f.keep({ k.cu + 3.7f, b.v1 - 4.0f, k.cu + 7.2f, b.v1 }); f.keep({ k.cu - 6.4f, b.v1 - 1.6f, k.cu - 3.9f, b.v1 });
    if (p.left >= 0) { f.way(3, k.V0 + 3.4f, 2.4f, false); f.way(1, k.V0 + 3.4f, 2.4f, false); }
    for (int side = 0; side < 2; ++side) if (const Fit::Put q = f.wall(side ? 1 : 3, 2.1f, .95f, .7f, .85f, .9f)) {
        const Face c = shifted(q.f, 0, .48f);
        sofa(k.w, c, 2.0f, kRed * .5f);
        hoursOf(k.spot(c, -.4f, .10f, side ? FolkAct::SitPaper : FolkAct::SitCrossed, TowerUse::Wait, side ? "chauffeur" : "visitor"), 10, 18);
        painting(k.w.h, q.f, 0, 1.4f, 1.5f, 1.0f, side ? Picture::Harbour : Picture::Hills, kGold);
    }
    for (float e : { -1.0f, 1.0f }) { palm(k.w.h, .5f * k.t.plan.w + 2.6f * e, k.y, b.v0 + .7f, 2.4f, kBrass); k.w.s.out.solid(k.w.h.at(.5f * k.t.plan.w + 2.6f * e, k.y + .25f, b.v0 + .7f), Vec3(.22f, .25f, .22f), Surface::Default); }
    rug(k.w, k.cu - 3.6f, k.cu + 3.6f, cv - 1.2f, cv + 1.2f, k.y + .004f, kBottle * 1.6f, kGold * .8f);
    for (float u : { -5.6f, 0.0f, 5.6f }) pendant(k.w.h, k.w.h.at(k.cu + u, b.y1, cv), .9f, .55f, Light::Tiers, 140);
    hoursOf(k.spot(k.at(k.cu + 2.4f, b.v1 - 3.4f, kToLeft), 0, 0, FolkAct::Bags, TowerUse::Work, "porter"), 8, 20);
    if (p.left >= 0) {
        lounge(k, p.left, 1, k.V0 + 3.4f);
        Fit r(k, p.right);
        r.way(3, k.V0 + 3.4f, 2.4f, false);
        if (const Fit::Put q = r.any(1, 1.9f, 1.98f, 1.0f, .5f, .9f, .5f)) {
            const Face d = shifted(q.f, 0, 1.95f), c = shifted(q.f, 0, .55f);
            desk(k.w, d, 1.8f, Desk::Boss, true);
            deskChair(k.w, c, kLeather);
            TowerSpot& w = k.spot(c, 0, 0, FolkAct::SitType, TowerUse::Work, "house manager");
            w.table = .76f; w.seat = .48f;
            k.act(turnedBack(d), .3f, -.7f, TowerAct::Desk, "Ask about a flat in the house", 0, .9f);
        }
        for (int i = 0; i < 2; ++i) if (const Fit::Put q = r.any(2 - 2 * i, 1.9f, .95f, .6f, .6f, .9f)) { const Face c = shifted(q.f, 0, .48f); sofa(k.w, c, 1.8f, kLeather * 1.5f); hoursOf(k.spot(c, 0, .10f, FolkAct::SitPaper, TowerUse::Wait, "visitor"), 10 + 3 * (float)i, 13 + 3 * (float)i); }
        for (int i = 0; i < 2; ++i) if (const Fit::Put q = r.any(2 + i, 1.6f, .5f, .7f, .2f, 1.5f)) cabinets(k.w, q.f, -.7f, 3, kWalnut * 1.6f);
        if (const Fit::Put q = r.any(2, 1.4f, .06f, .3f, .9f, 2.0f)) { board(k.w, q.f, 0, 1.0f, 1.3f, .9f, false); k.act(q.f, 0, .9f, TowerAct::Read, "Read the rules of the house", 751, .9f); }
        rug(k.w, r.u(.2f), r.u(.8f), r.v(.3f), r.v(.7f), k.y + .004f, kRed * .6f, kGold * .7f);
        k.spots(p.right, 3.2f, 60);
    }
    parcelRoom(k, p.back[0], k.box(p.back[0]).u0 + 1.0f);
    lockerRoom(k, p.back[1], 0, kBottle * 2);
    plantRoom(k, p.back[2], 0);
    switchRoom(k, p.back[3], 0);
}

} } } // namespace pm::nytower::homes
