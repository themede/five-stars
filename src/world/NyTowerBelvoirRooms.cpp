// NyTowerBelvoirRooms.cpp - rooms that only the Belvoir has: a gallery, a painter's studio,
// a colonel's maps, a garden on the thirtieth storey; and the flats nobody is using.
#include "NyTowerBelvoir.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace pm { namespace nytower { namespace homes {
using namespace nymesh;

namespace {
// A deep chair with its solid; somebody in it if `who`.
void armchair(Fit& f, int wall, float at, const Vec3& cloth, const char* who, FolkAct act, float from, float to) {
    Storey& k = f.k;
    const Fit::Put q = f.any(wall, .9f, .95f, .45f, at, .8f);
    if (!q) return;
    const Face c = shifted(q.f, 0, .48f);
    chair(k.part(c), c, Seat::Club, cloth);
    k.solid(c, -.40f, .40f, 0, .45f, -.38f, .38f);
    if (who) hoursOf(k.spot(c, 0, .08f, act, TowerUse::Home, who), from, to);
}
void carpet(Fit& f, const Taste& t, float share) {
    const float du = .5f * share * (f.b.u1 - f.b.u0), dv = .5f * share * (f.b.v1 - f.b.v0);
    rug(f.k.w, f.u(.5f) - du, f.u(.5f) + du, f.v(.5f) - dv, f.v(.5f) + dv, f.k.y + .004f, t.field, t.border);
}

void musicRoom(Fit& f, const Taste& t, const People& p) {
    Storey& k = f.k;
    const bool plays = !std::strcmp(p.a, "pianist");
    // The keys so that the light falls on them; the lid opens to the room.
    Fit::Put g = f.stand(1.36f, .82f, .30f, kToRight, .5f, .5f);
    if (!g) g = f.stand(.82f, 1.36f, .30f, kToFront, .5f, .5f);
    if (g) {
        const Face s = shifted(g.f, 0, -.50f);
        piano(k.w, s, true);
        TowerSpot& h = k.spot(s, 0, -.46f, FolkAct::SitType, TowerUse::Home, plays ? "pianist" : "piano teacher");
        h.seat = .52f; h.table = .74f; hoursOf(h, plays ? 11.0f : 15.0f, plays ? 13.5f : 16.0f);
        TowerSpot& e = k.spot(s, 0, -.46f, FolkAct::SitType, TowerUse::Home, p.a);
        e.seat = .52f; e.table = .74f; hoursOf(e, 21.2f, 22.6f);
        k.act(s, 0, -1.0f, TowerAct::Piano, "Sit down at the grand piano", 2, 1.0f);
    }
    const int sun = std::max(0, f.sun());
    for (int i = 0; i < 4; ++i) armchair(f, sun + 1 + 2 * (i & 1), i < 2 ? .15f : .85f, t.cloth2, i < 2 && !plays ? p.b : i == 3 ? "guest" : nullptr, i & 1 ? FolkAct::SitCrossed : FolkAct::Sit, 21.0f, 22.5f);
    if (const Fit::Put q = f.any(sun + 2, 1.2f, .37f, .6f, .1f, 1.9f)) {        // scores, laid flat
        NyPart& o = k.part(q.f);
        for (int r = 0; r < 5; ++r) {
            bar(o.of(K::Wood), q.f, -.6f, .6f, .10f + .34f * (float)r, .13f + .34f * (float)r, 0, .36f, t.wood, 0);
            for (int c = 0; c < 3; ++c) papers(o.of(K::Plaster), q.f, -.38f + .38f * (float)c, .14f + .34f * (float)r, .19f, 4 + (r * 3 + c) % 5, (uint32_t)(r * 7 + c));
        }
        for (float x : { -.6f, .57f }) bar(o.of(K::Wood), q.f, x, x + .03f, 0, 1.52f, 0, .36f, t.wood, kNoFoot);
        k.solid(q.f, -.6f, .6f, 0, 1.52f, 0, .36f);
    }
    if (plays) if (const Fit::Put q = f.floor(.5f, .15f)) {
        microphone(k.w, shifted(q.f, .0f, .30f), 1.5f);
        k.act(q.f, 0, 0, TowerAct::Read, "Read the notes in the margin of the score", 740, .8f);
    }
    carpet(f, t, .62f);
    hang(f, t, 3);
    pendant(k.w.h, k.w.h.at(f.u(.5f), f.b.y1, f.v(.5f)), .6f, .45f, Light::Tiers, 100);
}
void library(Fit& f, const Taste& t, const People& p) {
    Storey& k = f.k;
    const int sun = std::max(0, f.sun());
    for (int i = 0; i < 6; ++i) if (const Fit::Put q = f.any(sun + 1 + i % 3, 1.75f, .37f, .65f, i < 3 ? .3f : .8f, 2.4f)) bookcase(k, q.f, 1.75f, 7, t.wood);
    if (const Fit::Put q = f.stand(.78f, .50f, .55f, kToFront)) {
        NyPart& o = k.part(q.f);
        crate(o.of(K::Wood), q.f, -.76f, .76f, .72f, .77f, -.48f, .48f, t.wood * 1.2f, 0);
        for (float x : { -.56f, .56f }) crate(o.of(K::Wood), q.f, x - .06f, x + .06f, 0, .72f, -.36f, .36f, t.wood, kNoFoot);
        deskLamp(o, q.f.at(-.45f, .77f, 0), q.f.r, kBottle * 1.6f);
        terrestrial(k.w, shifted(q.f, .45f, 0), .77f, .15f);
        papers(o.of(K::Plaster), q.f, .05f, .772f, .1f, 4, 11);
        k.solid(q.f, -.76f, .76f, 0, .78f, -.48f, .48f);
        k.act(q.f, 0, .95f, TowerAct::Read, "Turn over the papers on the table", 741, .9f);
    }
    armchair(f, sun, .15f, t.cloth, p.a, FolkAct::SitRead, p.home + .3f, p.supper - .2f);
    armchair(f, sun, .85f, t.cloth, p.b, FolkAct::SitBook, 15.0f, 17.0f);
    if (const Fit::Put q = f.any(sun, .4f, .4f, .2f, .32f, .8f)) floorLamp(k, q.f.at(0, 0, .2f), t.cloth2 * 1.6f, 40);
    carpet(f, t, .6f);
    roomLamp(f, 80, t);
}

// A case of glass on legs with one thing in it that is worth more than the storey below.
void vitrine(Storey& k, const Face& f, int kind) {
    NyPart& q = k.part(f);
    Mesh &w = q.of(K::Wood), &m = q.of(K::Metal);
    crate(w, f, -.42f, .42f, 0, .86f, -.30f, .30f, kWalnut * 1.4f, kNoFoot);
    crate(q.of(K::Moulded), f, -.38f, .38f, .86f, .885f, -.26f, .26f, kNavy * 1.4f, 0);
    for (float x : { -.41f, .41f }) for (float d : { -.29f, .29f }) beam(m, f.at(x, .86f, d), f.at(x, 1.62f, d), .010f, kGold);
    for (float d : { -.29f, .29f }) beam(m, f.at(-.41f, 1.62f, d), f.at(.41f, 1.62f, d), .010f, kGold);
    for (float x : { -.41f, .41f }) beam(m, f.at(x, 1.62f, -.29f), f.at(x, 1.62f, .29f), .010f, kGold);
    const Vec3 o = f.at(0, .89f, 0);
    switch (kind % 5) {
    case 0: lathe(m, o, { { .06f, 0 }, { .13f, .12f }, { .15f, .24f }, { .06f, .36f }, { .08f, .42f }, { .05f, .42f } }, Vec3(.10f, .20f, .36f), 12); break;      // a vase
    case 1:                                                                                                 // a mask on a stand
        rod(m, o, o + kUp * .22f, .012f, .012f, kBrass, 6);
        blob(m, o + kUp * .36f, f.r * .11f, kUp * .16f, f.n * .07f, kGold, 6, 10);
        for (float x : { -.04f, .04f }) block(m, o + kUp * .39f + f.r * x + f.n * .068f, f.r * .022f, kUp * .009f, f.n * .01f, kBlack);
        break;
    case 2:                                                                                                 // a dagger, a crown
        block(m, o + kUp * .03f - f.r * .06f, f.r * .20f, f.n * .018f, kUp * .004f, kChrome);
        block(m, o + kUp * .03f + f.r * .16f, f.r * .06f, f.n * .02f, kUp * .015f, kGold);
        lathe(m, o + f.r * .22f + kUp * .02f, { { .07f, 0 }, { .075f, .07f }, { .065f, .07f }, { .06f, 0 } }, kGold, 12);
        break;
    case 3: for (int i = 0; i < 3; ++i) lathe(m, o + f.r * (-.22f + .22f * (float)i), { { .05f, 0 }, { .02f, .05f }, { .025f, .12f + .05f * (float)i }, { .06f, .20f + .05f * (float)i }, { .05f, .20f + .05f * (float)i } }, i & 1 ? kGold : kSteel, 9); break;
    default:                                                                                                // a ship
        block(q.of(K::Wood), o + kUp * .07f, f.r * .24f, kUp * .035f, f.n * .045f, kOak);
        for (float x : { -.12f, .02f, .14f }) { rod(w, o + f.r * x + kUp * .08f, o + f.r * x + kUp * .46f, .005f, .004f, kOak, 5); block(q.of(K::Linen), o + f.r * x + kUp * .29f, f.r * .055f, kUp * .10f, f.n * .003f, kLinen); }
    }
    k.solid(f, -.42f, .42f, 0, 1.62f, -.30f, .30f);
}
// A head in marble on a post.
void bust(Storey& k, const Face& f) {
    NyPart& q = k.part(f);
    Mesh& s = q.of(K::Stone);
    crate(s, f, -.20f, .20f, 0, 1.12f, -.20f, .20f, kMarble * .7f, kNoFoot);
    crate(s, f, -.24f, .24f, 1.12f, 1.17f, -.24f, .24f, kMarble, 0);
    const size_t from = s.verts.size();
    lathe(s, f.at(0, 1.17f, 0), { { .10f, 0 }, { .08f, .06f }, { .19f, .17f }, { .17f, .24f }, { .065f, .30f }, { .06f, .36f } }, kMarble * 1.1f, 12);
    blob(s, f.at(0, 1.64f, .01f), f.r * .085f, kUp * .13f, f.n * .105f, kMarble * 1.1f, 7, 11);
    blob(s, f.at(0, 1.63f, .115f), f.r * .018f, kUp * .035f, f.n * .022f, kMarble * 1.1f, 4, 6);
    smooth(s, from, .3f);
    k.solid(f, -.24f, .24f, 0, 1.7f, -.24f, .24f);
}
void gallery(Fit& f, const Taste& t, const People& p) {
    Storey& k = f.k;
    const int sun = std::max(0, f.sun());
    if (const Fit::Put q = f.any(sun + 2, 1.0f, .12f, .8f, .1f, 2.0f)) {
        Mesh& m = k.part(q.f).of(K::Metal);
        bar(m, q.f, -.34f, .34f, .70f, 1.50f, 0, .10f, kSlate * 1.5f, 0);
        rod(m, q.f.at(.12f, 1.12f, .10f), q.f.at(.12f, 1.12f, .15f), .08f, .07f, kChrome, 14);
        rod(m, q.f.at(-.14f, 1.12f, .10f), q.f.at(-.14f, 1.12f, .14f), .03f, .03f, kBrass, 8);
        for (int i = 0; i < 3; ++i) beam(m, q.f.at(-.14f, 1.12f, .14f), q.f.at(-.14f + .11f * std::cos(2.09f * (float)i), 1.12f + .11f * std::sin(2.09f * (float)i), .14f), .010f, kBrass);
        k.act(q.f, 0, .8f, TowerAct::Safe, "Listen at the collector's safe", 1, .8f);
    }
    int n = 0;
    for (float tv : { .3f, .7f }) for (float tu : { .2f, .5f, .8f }) if (n < 5) if (const Fit::Put q = f.stand(.42f, .30f, .75f, kToFront, tu, tv)) vitrine(k, q.f, k.n + n++);
    if (n) k.act(k.at(f.u(.5f), f.v(.5f), kToFront), 0, 0, TowerAct::Read, "Read the little cards in the cases", 742, 1.3f);
    for (int i = 0; i < 2; ++i) if (const Fit::Put q = f.any(sun + 1 + 2 * i, .5f, .5f, .5f, .95f, 1.8f)) bust(k, shifted(q.f, 0, .25f));
    if (const Fit::Put q = f.floor(.5f, .5f, k.g.in(0, TWO_PI))) hoursOf(k.spot(q.f, 0, 0, FolkAct::Gaze, TowerUse::Home, p.a), 14, 16);
    hang(f, t, 6);
    k.spots(f.room, 2.2f, 50);
}

// Canvas on an easel; `state` 0 blank, 1 begun, 2 done.
void easel(Storey& k, const Face& f, int state, Picture what) {
    NyPart& q = k.part(f);
    Mesh& w = q.of(K::Wood);
    for (float x : { -.32f, .32f }) beam(w, f.at(x, 0, .20f), f.at(x * .25f, 1.95f, -.12f), .020f, kOak);
    beam(w, f.at(0, 0, -.55f), f.at(0, 1.85f, -.12f), .020f, kOak);
    crate(w, f, -.42f, .42f, .80f, .84f, .02f, .16f, kOak, 0);
    const Face c{ f.at(0, .84f, .09f), f.r, normalize(f.n + kUp * .16f), 0 };
    if (state == 2) painting(k.w.h, { f.at(0, 0, .02f), f.r, f.n, 0 }, 0, .84f, .82f, 1.02f, what, kOak);
    else {
        const Vec3 up = normalize(kUp - f.n * .16f);
        block(q.of(K::Paper), c.o + up * .5f, f.r * .40f, up * .5f, c.n * .012f, kPaper);
        if (state == 1) for (int i = 0; i < 9; ++i) {
            const float a = 2.4f * (float)i;
            block(q.of(K::Plaster), c.o + up * (.5f + .3f * std::cos(a)) + f.r * (.24f * std::sin(a)) + c.n * (.014f + .001f * (float)i), f.r * (.10f + .02f * (float)(i % 3)), up * .05f, c.n * .001f, clothTone(i) * 1.2f);
        }
    }
    k.solid(f, -.35f, .35f, 0, 1.8f, -.45f, .18f);
}
void studio(Fit& f, const Taste& t, const People& p) {
    Storey& k = f.k;
    const int sun = std::max(0, f.sun());
    NyPart& floor_ = k.part(f.room);
    for (int i = 0; i < 40; ++i) {                                 // years of paint on the boards
        const float u = k.g.in(f.b.u0 + .3f, f.b.u1 - .3f), v = k.g.in(f.b.v0 + .3f, f.b.v1 - .3f), r = k.g.in(.02f, .07f);
        flat(k.w.h, floor_.of(K::Plaster), u - r, u + r, v - .7f * r, v + .7f * r, k.y + .004f + .0002f * (float)i, true, clothTone(i) * 1.3f);
    }
    if (const Fit::Put q = f.any(sun + 2, 2.0f, 1.3f, .8f, .5f, 1.2f)) {       // who sits for her, on a step with a cloth behind
        NyPart& o = k.part(q.f);
        crate(o.of(K::Wood), q.f, -1.0f, 1.0f, 0, .22f, 0, 1.3f, kOak, kNoFoot);
        curtain(o.of(K::Velvet), q.f, -.95f, .95f, .22f, 2.3f, .06f, .06f, .22f, t.cloth * 1.3f, false);
        const Face c = shifted(q.f, 0, .80f, .22f);
        chair(o, c, Seat::Slat, kOak);
        k.solid(q.f, -1.0f, 1.0f, 0, .22f, 0, 1.3f);
        TowerSpot& s = k.spot(shifted(q.f, .0f, .80f), 0, 0, FolkAct::Sit, TowerUse::Wait, "model");
        s.pos.y += .22f; hoursOf(s, 10.5f, 13);
    }
    if (const Fit::Put q = f.stand(.45f, .55f, .55f, kToFront, .5f, .5f)) {
        const Face e = turnedBack(q.f);
        easel(k, e, 1, t.picture);
        TowerSpot& s = k.spot(e, .1f, .85f, FolkAct::Barber, TowerUse::Home, p.a, true);
        hoursOf(s, 10, 13); f.reach(s.pos);
        k.act(e, -.2f, .95f, TowerAct::Read, "Look at the picture on the easel", 743, .9f);
    }
    if (const Fit::Put q = f.stand(.45f, .55f, .40f, .6f, .85f, .7f)) easel(k, q.f, 2, Picture::Portrait);
    if (const Fit::Put q = f.any(sun + 1, 1.6f, .60f, .7f, .3f, .9f)) {         // tubes, jars, brushes
        NyPart& o = k.part(q.f);
        crate(o.of(K::Wood), q.f, -.8f, .8f, .80f, .84f, 0, .60f, kOak, 0);
        for (float x : { -.74f, .74f }) for (float d : { .06f, .54f }) beam(o.of(K::Wood), q.f.at(x, 0, d), q.f.at(x, .8f, d), .03f, kOak * .8f);
        for (int i = 0; i < 12; ++i) rod(o.of(K::Metal), q.f.at(-.7f + .12f * (float)i, .855f, .12f + .04f * (float)(i % 3)), q.f.at(-.64f + .12f * (float)i, .855f, .28f), .014f, .010f, clothTone(i) * 1.3f, 6);
        for (int j = 0; j < 3; ++j) {
            const Vec3 c = q.f.at(-.5f + .45f * (float)j, .84f, .46f);
            lathe(o.of(K::Brushed), c, { { .05f, 0 }, { .055f, .13f }, { .05f, .13f }, { 0, .10f } }, kSteel, 9);
            for (int i = 0; i < 6; ++i) { const float a = 1.05f * (float)i; rod(o.of(K::SignBoard), c + kUp * .08f, c + kUp * .30f + Vec3(std::sin(a), 0, std::cos(a)) * .05f, .004f, .007f, i & 1 ? kOak : kRed, 5); }
        }
        k.solid(q.f, -.8f, .8f, 0, .84f, 0, .6f);
    }
    for (int i = 0; i < 3; ++i) if (const Fit::Put q = f.any(sun + 1 + i, 1.3f, .30f, .45f, .9f, 1.3f)) {           // canvases, their backs to the room
        for (int s = 0; s < 4; ++s) {
            const float d = .26f - .05f * (float)s, h = .7f + .12f * (float)((s + i) % 4), w = .40f + .06f * (float)((s * 3 + i) % 3);
            const Vec3 up = normalize(kUp - q.f.n * .16f), c = q.f.at(-.06f * (float)s, .5f * h, d - .04f);
            block(k.part(q.f).of(K::Paper), c, q.f.r * w, up * (.5f * h), q.f.n * .010f, s ? kPaper : clothTone(k.n + i));
            for (float e : { -1.0f, 1.0f }) block(k.part(q.f).of(K::Wood), c + q.f.r * (e * (w - .02f)) + q.f.n * .013f, q.f.r * .02f, up * (.5f * h), q.f.n * .005f, kOak);
        }
        k.solid(q.f, -.6f, .6f, 0, 1.0f, 0, .30f);
    }
    armchair(f, sun, .5f, t.cloth, p.b, FolkAct::SitPaper, 11, 12.5f);
    k.spots(f.room, 2.4f, 60);
}

void mapRoom(Fit& f, const Taste& t, const People& p) {
    Storey& k = f.k;
    const int sun = std::max(0, f.sun());
    if (const Fit::Put q = f.stand(1.0f, .68f, .75f)) {                         // drawers of maps, and the one spread out on top
        NyPart& o = k.part(q.f);
        crate(o.of(K::Varnished), q.f, -1.0f, 1.0f, .05f, .88f, -.66f, .66f, kWalnut * 1.5f, kNoFoot);
        for (int e = 0; e < 2; ++e) {
            const Face s = e ? q.f : turnedBack(q.f);
            for (int r = 0; r < 7; ++r) { bar(o.of(K::Wood), s, -.94f, .94f, .10f + .11f * (float)r, .195f + .11f * (float)r, .66f, .675f, kWalnut * 1.8f, 0); for (float x : { -.5f, .5f }) bar(o.of(K::Bronze), s, x - .06f, x + .06f, .135f + .11f * (float)r, .155f + .11f * (float)r, .675f, .695f, kBrass, 0); }
        }
        Mesh& m = o.of(K::Plaster);
        crate(m, q.f, -.80f, .72f, .882f, .886f, -.5f, .5f, Vec3(.60f, .52f, .34f), 0);
        for (int i = 0; i < 9; ++i) {                              // land on it, and a red line across
            const float a = 2.1f * (float)i;
            block(m, q.f.at(-.04f + .5f * std::sin(a) * (.4f + .06f * (float)i), .888f, .3f * std::cos(a)), q.f.r * (.07f + .02f * (float)(i % 4)), q.f.n * (.05f + .015f * (float)(i % 3)), kUp * .001f, i & 1 ? Vec3(.34f, .40f, .20f) : Vec3(.46f, .34f, .18f));
        }
        Vec3 last = q.f.at(-.65f, .891f, -.3f);
        for (int i = 1; i < 7; ++i) { const Vec3 e = q.f.at(-.65f + .2f * (float)i, .891f, -.3f + .09f * (float)i + .07f * std::sin(3.0f * (float)i)); beam(m, last, e, .004f, kRed); last = e; }
        k.solid(q.f, -1.0f, 1.0f, 0, .9f, -.66f, .66f);
        TowerSpot& s = k.spot(q.f, .3f, 1.0f, FolkAct::Counter, TowerUse::Home, p.a, true);
        s.table = .88f; hoursOf(s, 9, 11.5f);
        k.act(q.f, -.4f, 1.0f, TowerAct::Read, "Follow the red line across the map", 744, .9f);
    }
    if (const Fit::Put q = f.any(sun, .8f, .8f, .5f, .1f, .8f)) terrestrial(k.w, shifted(q.f, 0, .40f), .28f, .34f), k.solid(q.f, -.36f, .36f, 0, 1.1f, .04f, .76f);
    if (const Fit::Put q = f.any(sun, .8f, .9f, .4f, .9f, .8f)) {                // a brass telescope on three legs
        NyPart& o = k.part(q.f);
        const Vec3 c = q.f.at(0, 1.25f, .45f);
        for (int i = 0; i < 3; ++i) { const float a = TWO_PI * (float)i / 3.0f; beam(o.of(K::Wood), c, q.f.at(.34f * std::sin(a), 0, .45f + .34f * std::cos(a)), .016f, kOak); }
        const Vec3 d = normalize(kUp * .22f - q.f.n);
        rod(o.of(K::Bronze), c - d * .45f, c + d * .50f, .035f, .050f, kBrass, 10);
        rod(o.of(K::Enamel), c - d * .60f, c - d * .45f, .020f, .020f, kBlack, 8);
        k.solid(q.f, -.25f, .25f, 0, 1.3f, .15f, .75f);
        k.act(q.f, 0, 1.15f, TowerAct::Telescope, "Look through the colonel's telescope", 1, .8f);
    }
    for (int i = 0; i < 2; ++i) if (const Fit::Put q = f.any(sun + 1 + i, 1.6f, .37f, .6f, .2f, 2.0f)) bookcase(k, q.f, 1.6f, 6, t.wood);
    if (const Fit::Put q = f.any(sun + 3, 1.8f, .10f, .5f, .5f, 2.2f)) {        // what he brought back: spears, a shield
        NyPart& o = k.part(q.f);
        for (float e : { -1.0f, 1.0f }) {
            beam(o.of(K::Wood), q.f.at(-.8f * e, .7f, .03f), q.f.at(.8f * e, 2.1f, .05f), .012f, kOak);
            block(o.of(K::Brushed), q.f.at(.86f * e, 2.15f, .05f), normalize(q.f.r * (.8f * e) + kUp * .7f) * .10f, normalize(kUp * .8f - q.f.r * (.7f * e)) * .03f, q.f.n * .006f, kSteel);
        }
        blob(o.of(K::Wood), q.f.at(0, 1.4f, .06f), q.f.r * .26f, kUp * .44f, q.f.n * .05f, kLeather * 1.6f, 7, 12);
        for (int i = 0; i < 5; ++i) blob(o.of(K::Bronze), q.f.at(.13f * std::sin(1.26f * (float)i), 1.4f + .24f * std::cos(1.26f * (float)i), .10f), q.f.r * .02f, kUp * .02f, q.f.n * .02f, kBrass, 4, 6);
    }
    armchair(f, sun + 1, .9f, t.cloth, p.a, FolkAct::SitDoze, 14, 15.5f);
    carpet(f, t, .7f);
    roomLamp(f, 80, t);
}
void cardRoom(Fit& f, const Taste& t, const People& p) {
    Storey& k = f.k;
    int n = 0;
    const int most = f.area() > 80 ? 5 : 2;                          // the club has a tournament on Thursdays
    for (float x : { .5f, .2f, .8f, .35f, .65f }) if (n < most) if (const Fit::Put q = f.stand(.95f, .95f, .30f, kToFront, x, most == 2 ? .5f : n < 3 ? .32f : .74f)) {

        NyPart& o = k.part(q.f);
        crate(o.of(K::Wood), q.f, -.45f, .45f, .70f, .74f, -.45f, .45f, t.wood, 0);
        crate(o.of(K::Plaster), q.f, -.41f, .41f, .741f, .744f, -.41f, .41f, kBottle * 2.2f, 0);
        for (float a : { -.4f, .4f }) for (float b : { -.4f, .4f }) beam(o.of(K::Wood), q.f.at(a, 0, b), q.f.at(a, .7f, b), .02f, t.wood);
        k.solid(q.f, -.45f, .45f, 0, .74f, -.45f, .45f);
        for (int i = 0; i < 4; ++i) {
            const float a = HALF_PI * (float)i;
            const Vec3 d = q.f.n * std::cos(a) + q.f.r * std::sin(a);
            const Face c{ q.f.o + d * .72f, cross(d, kUp) * -1.0f, -d, 0 };
            chair(k.part(c), c, Seat::Slat, t.wood);
            for (int h = 0; h < 4; ++h) block(o.of(K::Paper), q.f.o + d * .30f + kUp * (.746f + .001f * (float)h) + c.r * (.03f * (float)h - .05f), c.r * .028f, c.n * .042f, kUp * .0005f, h & 1 ? kPaper : kRed);
            static const char* const who[4] = { nullptr, "guest", "canon", "guest" };
            TowerSpot& s = k.spot(c, 0, .02f, i & 1 ? FolkAct::SitTable : FolkAct::SitTalk, TowerUse::Home, who[i] ? who[i] : p.a);
            s.table = .74f; s.group = 80 + n; hoursOf(s, 15.0f + .5f * (float)n, 17.8f);
        }
        ++n;
    }
    const int sun = std::max(0, f.sun());
    if (const Fit::Put q = f.any(sun, .5f, .5f, .5f, .9f, .8f)) {               // a canary
        Mesh& m = k.part(q.f).of(K::Metal);
        lathe(m, q.f.at(0, 0, .25f), { { .16f, 0 }, { .15f, .03f }, { .015f, .05f }, { .012f, 1.05f }, { .18f, 1.06f }, { .18f, 1.09f } }, kBrass, 12);
        for (int i = 0; i < 14; ++i) {
            const float a = TWO_PI * (float)i / 14.0f;
            const Vec3 d = q.f.r * std::cos(a) + q.f.n * std::sin(a), o = q.f.at(0, 0, .25f);
            beam(m, o + d * .175f + kUp * 1.08f, o + d * .175f + kUp * 1.45f, .003f, kBrass);
            beam(m, o + d * .175f + kUp * 1.45f, o + d * .02f + kUp * 1.62f, .003f, kBrass);
        }
        blob(k.part(q.f).of(K::Plaster), q.f.at(.02f, 1.27f, .25f), q.f.r * .055f, kUp * .035f, q.f.n * .03f, Vec3(.72f, .56f, .06f), 5, 7);
        blob(k.part(q.f).of(K::Plaster), q.f.at(.07f, 1.31f, .25f), q.f.r * .022f, kUp * .022f, q.f.n * .02f, Vec3(.72f, .56f, .06f), 4, 6);
        k.solid(q.f, -.17f, .17f, 0, 1.6f, .08f, .42f);
        k.act(q.f, 0, .85f, TowerAct::Visit, "Talk to the canary", 2, .7f);
    }
    if (const Fit::Put q = f.any(sun + 1, 1.7f, .40f, .7f, .5f, 1.3f)) { fireplace(k, q.f, kMarble); mirrorOn(k.w, q.f, -.6f, .6f, 1.3f, 2.3f, kGold); }
    if (const Fit::Put q = f.any(sun + 3, 1.0f, .40f, .7f, .5f, 1.5f)) chest(k, q.f, 1.0f, t.wood, false);
    carpet(f, t, .7f);
    hang(f, t, 5);
    roomLamp(f, 90, t);
}

// Palms, a basin that runs over, and the city below on two sides.
void winterGarden(Fit& f, const Taste& t, const People& p) {
    Storey& k = f.k;
    const int sun = std::max(0, f.sun());
    if (const Fit::Put q = f.stand(.75f, .75f, .85f)) {
        NyPart& o = k.part(q.f);
        lathe(o.of(K::Marble), q.f.o, { { .75f, 0 }, { .75f, .36f }, { .68f, .40f }, { .62f, .36f }, { .60f, .20f }, { 0, .20f } }, kMarble, 20);
        lathe(o.of(K::Metal), q.f.o, { { .61f, .30f }, { 0, .30f } }, Vec3(.05f, .16f, .17f), 20);
        lathe(o.of(K::Marble), q.f.o, { { .10f, .20f }, { .07f, .70f }, { .32f, .84f }, { .30f, .86f }, { 0, .80f } }, kMarble * 1.05f, 16);
        for (int i = 0; i < 10; ++i) { const float a = TWO_PI * (float)i / 10.0f; const Vec3 d(std::sin(a), 0, std::cos(a)); beam(o.of(K::Metal), q.f.o + d * .32f + kUp * .83f, q.f.o + d * .40f + kUp * .31f, .005f, Vec3(.55f, .66f, .70f)); }
        k.solid(q.f, -.72f, .72f, 0, .42f, -.72f, .72f, Surface::Stone);
    }
    for (int i = 0; i < 9; ++i) if (const Fit::Put q = f.any(sun + i % 3, .62f, .62f, .20f, .1f + .11f * (float)i, i % 3 ? 1.2f : .8f)) {
        const Vec3 at = k.t.inPlan(q.f.at(0, 0, .31f));
        if (i % 3 == 0) palm(k.w.h, at.x, k.y, at.z, 1.9f + .3f * (float)(i % 4), kNavy * 1.8f);
        else shrub(k.w, q.f.at(0, 0, .31f), .8f + .16f * (float)(i % 4), .26f, i & 1 ? kBrick : kMint, i % 4 == 1 ? Vec3(.72f, .30f, .36f) : kLeafCol);
        k.solid(q.f, -.24f, .24f, 0, .5f, .07f, .55f);
    }
    if (const Fit::Put q = f.any(sun, .5f, .5f, .6f, .5f, .8f)) k.act(q.f, 0, .7f, TowerAct::Water, "Water the garden under glass", 950, 1.2f);
    for (int i = 0; i < 2; ++i) {
        const Fit::Put q = f.stand(.40f, .40f, .30f, i ? kToRight : kToLeft, i ? .2f : .8f, .7f);
        if (!q) continue;
        chair(k.part(q.f), q.f, Seat::Club, kLinen);
        k.solid(q.f, -.38f, .38f, 0, .45f, -.36f, .36f);
        TowerSpot& s = k.spot(q.f, 0, .06f, i ? FolkAct::SitDrink : FolkAct::SitPaper, TowerUse::Home, i ? "guest" : p.a);
        hoursOf(s, i ? 16.0f : 10.0f, i ? 18.0f : 11.0f); f.reach(s.pos);
    }
    if (const Fit::Put q = f.any(sun + 1, .7f, .8f, .5f, .9f, .8f)) {
        const Face s = shifted(q.f, 0, .4f);
        NyPart& o = k.part(s);
        rod(o.of(K::Enamel), s.at(0, 0, 0), s.at(0, 1.2f, 0), .05f, .035f, kWhitewash, 9);
        rod(o.of(K::Enamel), s.at(0, 1.35f, .28f), s.at(0, 1.25f, -.30f), .06f, .08f, kWhitewash, 10);
        k.solid(s, -.12f, .12f, 0, 1.4f, -.2f, .2f);
        k.act(q.f, 0, 1.05f, TowerAct::Telescope, "Look down at the avenue", 2, .8f);
    }
    (void)t;
    stringLights(k.w, k.w.h.at(f.b.u0 + .1f, f.b.y1 - .2f, f.b.v0 + .1f), k.w.h.at(f.b.u1 - .1f, f.b.y1 - .2f, f.b.v1 - .1f), .4f, 22, kNeonGold);
    pendant(k.w.h, k.w.h.at(f.u(.5f), f.b.y1, f.v(.5f)), .4f, .3f, Light::Lantern, 90);
}

void wineStore(Fit& f, const People& p) {
    Storey& k = f.k;
    for (int i = 0; i < 4; ++i) if (const Fit::Put q = f.any(across(f.door()) + i, 1.3f, .36f, .65f, i < 3 ? .3f : .8f, 2.0f)) { stock(k.w.h, q.f, -.65f, .65f, .12f, 6, .32f, .34f, Goods::Bottles, kWalnut); k.solid(q.f, -.65f, .65f, 0, 2.1f, 0, .36f); }
    if (const Fit::Put q = f.stand(.30f, .30f, .25f)) {
        barrel(k.part(q.f), q.f.o, .28f, .82f, kOak, kIron * 2);
        k.solid(q.f, -.27f, .27f, 0, .82f, -.27f, .27f);
        glassAt(k.part(q.f).of(K::Metal), q.f.at(.05f, .83f, .06f), .14f, Vec3(.30f, .02f, .04f));
    }
    char text[56];
    std::snprintf(text, sizeof text, "Taste what the %s is keeping", p.a);
    k.act(k.at(f.u(.5f), f.v(.5f), kToFront), 0, 0, TowerAct::Vend, text, 14, 1.2f);
    globe(k.w, f.u(.5f), f.b.y1, f.v(.5f), .12f, 40, .3f);
}
void dressing(Fit& f, const Taste& t, const People& p) {
    Storey& k = f.k;
    for (int i = 0; i < 2; ++i) if (const Fit::Put q = f.any(f.door() + 1 + i, 1.5f, .56f, .65f, .5f, 2.0f)) { rail(k.w, shifted(q.f, 0, .30f), -.72f, .72f, 11, (uint32_t)(k.n * 5 + i)); k.solid(q.f, -.75f, .75f, 0, 1.6f, .05f, .55f); }
    if (const Fit::Put q = f.any(f.sun() < 0 ? 0 : f.sun(), 1.0f, .85f, .5f, .5f, .8f)) {        // a table with a round glass; the stool under it
        NyPart& o = k.part(q.f);
        crate(o.of(K::Wood), q.f, -.5f, .5f, .70f, .74f, 0, .42f, t.wood, 0);
        for (float x : { -.45f, .45f }) for (float d : { .05f, .37f }) beam(o.of(K::Wood), q.f.at(x, 0, d), q.f.at(x, .7f, d), .02f, t.wood);
        rod(o.of(K::GoldLeaf), q.f.at(0, 1.12f, .06f), q.f.at(0, 1.12f, .08f), .30f, .30f, kGold, 18);
        rod(o.of(K::Metal), q.f.at(0, 1.12f, .08f), q.f.at(0, 1.12f, .084f), .27f, .27f, Vec3(.34f, .40f, .44f), 18);
        for (int i = 0; i < 5; ++i) bottleAt(o.of(K::Metal), q.f.at(-.42f + .07f * (float)i, .74f, .2f), .10f, clothTone(i) * 1.4f);
        const Face c = turnedBack(shifted(q.f, 0, .66f));
        chair(k.part(c), c, Seat::Stool, t.cloth2);
        k.solid(q.f, -.5f, .5f, 0, .75f, 0, .42f);
        if (p.b || p.stays) { TowerSpot& s = k.spot(c, 0, 0, FolkAct::SitTable, TowerUse::Home, p.b ? p.b : p.a); s.table = .74f; if (f.reach(s.pos)) hoursOf(s, p.supper - 1.0f, p.supper - .1f); else k.out.spots.pop_back(); }
    }
    if (const Fit::Put q = f.any(f.door() + 3, .8f, .2f, .6f, .5f, 1.9f)) mirrorOn(k.w, q.f, -.36f, .36f, .2f, 1.95f, kGold);
    globe(k.w, f.u(.5f), f.b.y1, f.v(.5f), .12f, 45, .15f);
}
void pantry(Fit& f, const Taste& t) {
    Storey& k = f.k;
    for (int i = 0; i < 3; ++i) if (const Fit::Put q = f.any(across(f.door()) + i, 1.4f, .40f, .65f, .3f, 2.0f)) {
        bar(k.part(q.f).of(K::Wood), q.f, -.7f, .7f, 0, .86f, 0, .40f, t.doors, kNoFoot);
        stock(k.w.h, q.f, -.7f, .7f, 1.15f, 3, .32f, .28f, i ? Goods::Tins : Goods::Boxes, t.doors);
        k.solid(q.f, -.7f, .7f, 0, 2.1f, 0, .40f);
    }
    if (const Fit::Put q = f.any(f.door() + 1, 1.0f, .6f, .6f, .9f, .8f)) trolley(k.w, shifted(q.f, 0, .3f), kSteel, 1);
    globe(k.w, f.u(.5f), f.b.y1, f.v(.5f), .12f, 45, .15f);
}
void laundry(Fit& f) {
    Storey& k = f.k;
    if (const Fit::Put q = f.any(f.door() + 1, 1.5f, .62f, .8f, .5f, .9f)) {     // two tubs and a wringer
        NyPart& o = k.part(q.f);
        for (float x : { -.75f, .03f }) { crate(o.of(K::Stone), q.f, x, x + .72f, .30f, .88f, .02f, .60f, kTileWhite, 0); crate(o.of(K::Ironwork), q.f, x + .06f, x + .66f, .881f, .884f, .08f, .54f, Vec3(.30f, .42f, .46f), 0); for (float e : { .06f, .60f }) beam(o.of(K::Ironwork), q.f.at(x + e, 0, .3f), q.f.at(x + e, .3f, .3f), .03f, kIron * 2); }
        for (int i = 0; i < 2; ++i) rod(o.of(K::Linen), q.f.at(-.30f, 1.02f + .09f * (float)i, .56f), q.f.at(.30f, 1.02f + .09f * (float)i, .56f), .042f, .042f, kLinen, 9);
        k.solid(q.f, -.75f, .75f, 0, .9f, 0, .62f);
        TowerSpot& s = k.spot(q.f, 0, 1.0f, FolkAct::Counter, TowerUse::Home, "housekeeper", true);
        s.table = .9f; hoursOf(s, 9, 11);
    }
    if (const Fit::Put q = f.any(f.door() + 3, 1.2f, .5f, .7f, .5f, .9f)) {      // the iron
        NyPart& o = k.part(q.f);
        crate(o.of(K::Linen), q.f, -.6f, .6f, .84f, .88f, .1f, .44f, kLinen, 0);
        for (float e : { -1.0f, 1.0f }) beam(o.of(K::Wood), q.f.at(.45f * e, 0, .27f), q.f.at(-.45f * e, .84f, .27f), .02f, kOak);
        block(o.of(K::Brushed), q.f.at(.35f, .92f, .27f), q.f.r * .10f, kUp * .035f, q.f.n * .055f, kSteel);
        rod(o.of(K::Enamel), q.f.at(.28f, .99f, .27f), q.f.at(.42f, .99f, .27f), .015f, .015f, kBlack, 6);
        k.solid(q.f, -.6f, .6f, 0, .88f, .08f, .46f);
    }
    beam(k.part(f.room).of(K::Brushed), k.w.h.at(f.b.u0, k.y + 2.3f, f.v(.7f)), k.w.h.at(f.b.u1, k.y + 2.3f, f.v(.7f)), .004f, kSteel);
    const Face line = k.at(f.u(.5f), f.v(.7f), kToFront);
    for (int i = 0; i < 3; ++i) curtain(k.part(line).of(K::Velvet), line, -1.2f + .75f * (float)i, -.6f + .75f * (float)i, 1.55f, 2.3f, 0, .02f, .2f, i & 1 ? kPaper : kLinen, true);
    globe(k.w, f.u(.5f), f.b.y1, f.v(.5f), .12f, 45, .15f);
}

// A cloth thrown over something `high`, its folds reaching the floor.
void sheet(Storey& k, const Face& f, float hx, float d0, float d1, float high) {
    Mesh& p = k.part(f).of(K::Plaster);
    const Vec3 white = kLinen * 1.02f;
    crate(p, f, -hx, hx, high - .03f, high, d0, d1, white, 0);
    curtain(p, f, -hx - .02f, hx + .02f, .01f, high, d1 + .02f, .035f, .17f, white, true);
    curtain(p, turnedBack(f), -hx - .02f, hx + .02f, .01f, high, -d0 + .02f, .035f, .17f, white, true);
    for (float e : { -1.0f, 1.0f }) {
        const Face s{ f.at(0, 0, .5f * (d0 + d1)), f.n * -e, f.r * e, 0 };
        curtain(p, s, -.5f * (d1 - d0), .5f * (d1 - d0), .01f, high, hx + .02f, .035f, .17f, white * .97f, true);
    }
    k.solid(f, -hx, hx, 0, high, d0, d1);
}
}

bool grandRoom(Fit& f, const char* name, Owner who, const Taste& t, const People& p) {
    const auto is = [&](const char* s) { return name && !std::strcmp(name, s); };
    (void)who;
    if (is("Music room")) musicRoom(f, t, p);
    else if (is("Library")) library(f, t, p);
    else if (is("Gallery")) gallery(f, t, p);
    else if (is("Studio")) studio(f, t, p);
    else if (is("Map room")) mapRoom(f, t, p);
    else if (is("Card room")) cardRoom(f, t, p);
    else if (is("Winter garden")) winterGarden(f, t, p);
    else if (is("Wine store")) wineStore(f, p);
    else if (is("Dressing room")) dressing(f, t, p);
    else if (is("Pantry")) pantry(f, t);
    else if (is("Laundry")) laundry(f);
    else return false;
    return true;
}

void sheeted(Storey& k, const Flat& flat_, const Taste& t) {
    for (const Cell& c : flat_.cells) {
        Fit f(k, c);
        convector(k, c.room);
        if (c.part == Part::Bath) { bathOf(f, t); continue; }
        if (c.part == Part::Kitchen) {
            if (const Fit::Put q = f.any(across(f.door()), 2.4f, .66f, .8f, .5f, 1.9f)) kitchenRun(k, q.f, 2.4f, t.doors, kMarble, true);
            tubes(k.w, f.u(.5f), f.b.y1, f.v(.5f), 1.2f, f.longU(), 0);
            continue;
        }
        const int sun = f.sun() < 0 ? 0 : f.sun();
        const bool small = f.area() < 9;
        if (c.name && !std::strcmp(c.name, "Music room")) if (const Fit::Put q = f.stand(1.0f, .8f, .5f)) sheet(k, q.f, 1.0f, -.8f, .8f, 1.02f);
        if (c.part == Part::Bedroom) if (const Fit::Put q = f.any(sun + 1, 1.8f, 2.05f, .6f, .5f, 1.0f)) sheet(k, q.f, .85f, .05f, 2.0f, .62f);
        if (c.part == Part::Living) { if (const Fit::Put q = f.any(sun + 1, 2.2f, 1.0f, .7f, .5f, 1.0f)) sheet(k, q.f, 1.05f, .05f, .95f, .86f); if (const Fit::Put q = f.stand(.55f, .55f, .5f, .4f)) sheet(k, q.f, .5f, -.5f, .5f, .95f); }
        if (c.part == Part::Dining) if (const Fit::Put q = f.stand(1.25f, .8f, .7f)) sheet(k, q.f, 1.2f, -.7f, .7f, .92f);
        if (!small) for (int i = 0; i < 3; ++i) if (const Fit::Put q = f.any(sun + 1 + i, 1.0f, .55f, .5f, .15f + .35f * (float)i, i == 1 ? 1.9f : .9f)) sheet(k, q.f, .46f, .03f, .52f, i == 1 ? 1.85f : .85f);
        if (!small) for (int i = 0; i < 2; ++i) if (const Fit::Put q = f.any(sun + 1 + i, .9f, .12f, .3f, .85f, 1.0f)) {      // pictures taken down, their faces to the wall
            block(k.part(q.f).of(K::Wood), q.f.at(0, .36f, .07f), q.f.r * .40f, kUp * .35f - q.f.n * .03f, q.f.n * .012f, kCard);
            for (float x : { -.38f, .38f }) block(k.part(q.f).of(K::Wood), q.f.at(x, .36f, .085f), q.f.r * .025f, kUp * .35f - q.f.n * .03f, q.f.n * .012f, kGold * .8f);
        }
        if (c.part == Part::Hall && !small) {
            if (const Fit::Put q = f.any(sun + 1, .8f, .5f, .6f, .3f, 1.0f)) papers(k.part(q.f).of(K::Plaster), q.f, 0, .004f, .25f, 9, 3);      // the letters of half a year
            k.act(k.at(f.u(.5f), f.v(.5f), kToFront), 0, 0, TowerAct::Read, "Go through half a year's letters", 745, 1.2f);
        }
        if (c.part == Part::Living) if (const Fit::Put q = f.floor(.6f, .6f, kToFront)) hoursOf(k.spot(q.f, 0, 0, FolkAct::Sweep, TowerUse::Work, "caretaker"), 10, 11.5f);
        globe(k.w, f.u(.5f), f.b.y1, f.v(.5f), .12f, c.part == Part::Hall ? 40.0f : 0.0f, .2f);
    }
}

void stripped(Storey& k, const Flat& flat_, const Taste& t) {
    static const char* const trade[6] = { "plasterer", "carpenter", "electrician", "plumber", "house painter", "bricklayer" };
    static const FolkAct does[6] = { FolkAct::Shelf, FolkAct::Counter, FolkAct::Shelf, FolkAct::Kneel, FolkAct::Shelf, FolkAct::Kneel };
    int n = 0;
    for (const Cell& c : flat_.cells) {
        Fit f(k, c);
        const int sun = f.sun() < 0 ? 0 : f.sun();
        convector(k, c.room);
        if (c.part == Part::Bath) { bathOf(f, t); continue; }
        if (f.area() < 6) { if (f.area() > 3) globe(k.w, f.u(.5f), f.b.y1 - .3f, f.v(.5f), .09f, 30, .1f); continue; }
        switch (n % 6) {
        case 0: if (const Fit::Put q = f.any(sun + 1, 2.0f, .9f, .6f, .5f, 1.0f)) for (int s = 0; s < 9; ++s) {      // sacks of plaster
                    block(k.part(q.f).of(K::Paper), q.f.at(-.65f + .62f * (float)(s % 3), .10f + .18f * (float)(s / 3), .45f + .04f * (float)(s % 2)), q.f.r * .29f, kUp * .085f, q.f.n * .38f, kPaper * (.9f + .04f * (float)(s % 3)));
                    if (s == 0) k.solid(q.f, -1.0f, 1.0f, 0, .56f, .05f, .85f);
                } break;
        case 1: if (const Fit::Put q = f.stand(1.2f, .45f, .7f)) {                                               // a saw bench of planks on trestles
                    Mesh& w = k.part(q.f).of(K::Wood);
                    for (float e : { -.85f, .85f }) for (float s : { -1.0f, 1.0f }) beam(w, q.f.at(e, 0, .36f * s), q.f.at(e, .76f, .08f * s), .03f, kOak);
                    for (int i = 0; i < 4; ++i) crate(w, q.f, -1.2f, 1.2f - .1f * (float)(i % 2), .76f, .80f, -.40f + .20f * (float)i, -.215f + .20f * (float)i, kOak * (1.1f + .1f * (float)(i & 1)), 0);
                    block(k.part(q.f).of(K::Brushed), q.f.at(.2f, .81f, .05f), q.f.r * .30f, q.f.n * .07f, kUp * .003f, kSteel);
                    k.solid(q.f, -1.2f, 1.2f, 0, .80f, -.42f, .42f);
                } break;
        case 2: if (const Fit::Put q = f.any(sun + 2, 1.2f, .7f, .7f, .5f, 1.0f)) {                              // a drum of cable
                    for (float x : { -.28f, .28f }) rod(k.part(q.f).of(K::Wood), q.f.at(x, .36f, .38f), q.f.at(x + .04f, .36f, .38f), .36f, .36f, kOak, 16);
                    rod(k.part(q.f).of(K::Enamel), q.f.at(-.24f, .36f, .38f), q.f.at(.28f, .36f, .38f), .22f, .22f, kBlack * 2, 14);
                    k.solid(q.f, -.3f, .34f, 0, .72f, .02f, .74f);
                } break;
        case 3: if (const Fit::Put q = f.any(sun + 1, 1.7f, .85f, .6f, .5f, .8f)) { bathtub(k.w, q.f, -.83f, .83f); sheet(k, shifted(q.f, .55f), .25f, .02f, .80f, .66f); } break;     // delivered to the wrong room
        case 4: if (const Fit::Put q = f.any(sun + 1, 2.4f, .5f, .6f, .5f, 1.9f)) for (int i = 0; i < 5; ++i) block(k.part(q.f).of(K::Wood), q.f.at(-.8f + .4f * (float)i, 1.04f, .20f + .02f * (float)i), q.f.r * .38f, kUp * 1.02f - q.f.n * .12f, q.f.n * .02f, i & 1 ? kWhitewash : kOak), k.solid(q.f, -1.1f, 1.1f, 0, 2.0f, 0, .4f); break;       // doors waiting to be hung
        default: crates(k.w, k.wall(f.room, across(f.door())), .5f * f.len(f.door()), .1f, 2, 2, kOak, 7); break;
        }
        if (const Fit::Put q = f.any(sun + 1 + n % 3, .6f, .84f, .6f, .8f, 1.8f)) ladder(k, q.f);
        if (const Fit::Put q = f.any(sun + n % 4, .9f, .5f, .5f, .2f, .5f)) pots(k, q.f, 3);
        if (const Fit::Put q = f.floor(.5f, .4f, k.g.in(0, TWO_PI))) hoursOf(k.spot(q.f, 0, 0, does[n % 6], TowerUse::Work, trade[n % 6]), 7.5f, 16.5f);
        if (n == 1) k.act(k.at(f.u(.5f), f.v(.5f), kToFront), 0, .9f, TowerAct::Read, "Unroll the architect's drawings", 746, 1.4f);
        // Bare bulbs from the ceiling on their own cable.
        const Vec3 up = k.w.h.at(f.u(.5f), f.b.y1, f.v(.5f));
        beam(k.part(f.room).of(K::Enamel), up, up - kUp * .7f, .006f, kBlack);
        globe(k.w, f.u(.5f), f.b.y1 - .7f, f.v(.5f), .05f, n % 2 ? 0.0f : 60.0f, .02f);
        ++n;
    }
}

} } } // namespace pm::nytower::homes
