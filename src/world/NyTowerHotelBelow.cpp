// NyTowerHotelBelow.cpp - storeys of the Aldergate that are not for sleeping: the club on
// the fourth floor, the laundry, the staff's own floor, the baths, and far above them the
// Cloud Room, where the band is. See NyTowerHotel.h.
#include "NyTowerHotel.h"
#include <cmath>

namespace pm { namespace nytower {
using namespace nymesh;
using namespace towercore;
namespace grand {
namespace {
struct Range2 { float a, b; };
// The stretch of a side wall of a unit's room between two depths, in the wall's own x.
Range2 stretch(const Unit& u, int room, int wall, float d0, float d1) {
    const float p = u.along(room, wall, d0), q = u.along(room, wall, d1);
    return { std::min(p, q), std::max(p, q) };
}
void pupils(Storey& k, const Unit& u, float x, float d) {
    for (int i = 0; i < 6; ++i) {
        const Face c = u.at(x + .75f * ((float)(i % 3) - 1.0f), d - .95f * (float)(i / 3), u.sun);
        chair(k.part(c), c, Seat::Slat, kOak);
        if (i % 2 == 0) k.spot(c, 0, 0, FolkAct::Sit, TowerUse::Meet, "new maid");
    }
}
TowerSpot& shift(TowerSpot& s, float from, float to) { s.from = from; s.to = to; return s; }
}

// ------------------------------------------------------------------ the club ---
void clubFloor(Storey& k, const Looks& l, const Ring& r) {
    RoomLook oak = l.rich; oak.zone = TowerZone::Visitors;
    oak.f.fa = kBottle * .8f; oak.cloth = kBottle * 1.6f;
    RoomLook quiet = l.room; quiet.zone = TowerZone::Visitors;
    const Three f = three(k, r, 0, oak, oak, "Smoking room", "Billiard hall", "Card room");
    k.opening(f.big, 2, k.cu - 3.7f, k.cu - 1.1f, 2.5f, kWalnut * 1.4f);
    const Box3 b = k.box(f.big);
    for (int i = 0; i < 6; ++i) for (int j = 0; j < 2; ++j) {
        if (i == 2 && j == 1) continue;                      // the marker's desk stands there
        const float u = lerpf(b.u0 + 1.2f, b.u1 - 1.2f, ((float)i + .5f) / 6.0f);
        billiards(k, k.at(u, b.v0 + 4.0f + 6.0f * (float)j, kToRight), b.y1 - k.y);
    }
    const Face desk_ = k.at(lerpf(b.u0 + 1.2f, b.u1 - 1.2f, 2.5f / 6.0f), b.v0 + 9.6f, kToBack);
    counter(k.w.h, desk_, -1.1f, 1.1f, 1.0f, .5f, K::Wood, kWalnut * 1.5f, kBlack, 3);
    shift(k.spot(desk_, 0, -.95f, FolkAct::Counter, TowerUse::Work, "marker"), 11, 24).table = 1.0f;
    k.act(desk_, 0, .75f, TowerAct::Desk, "Put your name down for a table", 14, .9f);
    const Face w = k.wall(f.big, 2);
    for (int s = 0; s < 2; ++s) {                            // cues, and high benches to watch from
        const float x0 = k.x(f.big, 2, s ? b.u0 + 6 : b.u1 - 6), a = std::min(x0, x0 + (s ? -5.0f : 5.0f)), c = a + 5.0f;
        bankette(k.w, w, a, c, kLeather * 1.6f, 1.15f);
        for (float x : { a + 1.2f, c - 1.2f }) k.spot(shifted(w, x, .36f), 0, 0, FolkAct::SitDrink, TowerUse::Chat, "club member");
        const float m = s ? a - 1.5f : c + 1.5f;
        NyPart& q = k.part(shifted(w, m));
        for (float y : { .75f, 1.65f }) bar(q.of(K::Varnished), w, m - .6f, m + .6f, y, y + .06f, 0, .10f, kWalnut * 1.6f, 0);
        for (int i = 0; i < 9; ++i) rod(q.of(K::Varnished), w.at(m - .5f + .125f * (float)i, .45f, .07f), w.at(m - .5f + .125f * (float)i, 1.92f, .07f), .014f, .006f, i & 1 ? kOak * 1.7f : kWalnut * 1.8f, 5);
    }
    {
        const Box3 o = k.box(f.left);                        // deep chairs in fours, and nobody says anything
        for (int i = 0; i < 2; ++i) {
            const float v = o.v0 + 3.4f + 6.2f * (float)i, u = .5f * (o.u0 + o.u1);
            const Face c = k.at(u, v, kToRight);
            teaTable(k, c, .34f, kWalnut * 1.6f, false);
            for (int j = 0; j < 4; ++j) {
                const Face s = turnedBack(shifted(k.at(u, v, HALF_PI * (float)j), 0, 1.25f));
                armchair(k, s, kLeather * 1.5f);
                shift(k.spot(s, 0, 0, j % 2 ? FolkAct::SitPaper : FolkAct::SitDoze, TowerUse::Chat, "old member"), 11, 23);
            }
        }
        const Face p = k.wall(f.left, 1);
        books(k.w.h, p, .8f, 4.8f, 0, 6, .36f, .035f, kWalnut * 1.4f);
        books(k.w.h, p, p.len - 4.8f, p.len - .8f, 0, 6, .36f, .035f, kWalnut * 1.4f);
        clockOn(k.w, p, .5f * p.len, 1.8f, .3f);
        k.spots(f.left, 3.2f, 70);
    }
    {
        const Box3 o = k.box(f.right);
        for (int i = 0; i < 4; ++i) for (int j = 0; j < 2; ++j) {
            const Face c = k.at(lerpf(o.u0, o.u1, j ? .74f : .28f), o.v0 + 1.8f + 3.3f * (float)i, kToFront);
            NyPart& q = k.part(c);
            crate(q.of(K::Varnished), c, -.45f, .45f, .70f, .74f, -.45f, .45f, kWalnut * 1.7f, 0);
            crate(q.of(K::Plaster), c, -.38f, .38f, .74f, .745f, -.38f, .38f, kBottle * 1.6f, 0);
            for (float x : { -.4f, .4f }) for (float d : { -.4f, .4f }) beam(q.of(K::Varnished), c.at(x, 0, d), c.at(x, .7f, d), .022f, kWalnut * 1.4f);
            for (int z = 0; z < 7; ++z) lathe(q.of(K::Linen), c.at(-.25f + .11f * (float)(z % 4), .745f, z / 4 ? .1f : -.12f), { { .02f, 0 }, { .02f, .008f * (float)(1 + (z * 5) % 6) }, { 0, .008f * (float)(1 + (z * 5) % 6) } }, z % 3 == 0 ? kRed : z % 3 == 1 ? kLinen : kNavy * 3, 8);
            k.solid(c, -.45f, .45f, 0, .74f, -.45f, .45f);
            for (int s = 0; s < 4; ++s) {
                const Face h = turnedBack(shifted(k.at(lerpf(o.u0, o.u1, j ? .74f : .28f), o.v0 + 1.8f + 3.3f * (float)i, HALF_PI * (float)s), 0, .74f));
                chair(k.part(h), h, Seat::Slat, kWalnut * 1.6f);
                TowerSpot& p = shift(k.spot(h, 0, 0, FolkAct::SitTable, TowerUse::Meet, "card player"), 14, 23); p.table = .74f; p.tableAt = .3f; p.group = 800 + i * 2 + j;
            }
        }
        k.act(k.wall(f.right, 1), 4.2f, .8f, TowerAct::Read, "Read who owes whom", 613, .9f);
        board(k.w, k.wall(f.right, 1), 4.2f, 1.1f, 1.2f, .8f, false);
        k.spots(f.right, 3.2f, 85);
    }
    int i = 0;
    for (const Bay& e : row(k, r, 2, 9.0f)) {
        static const char* const names[] = { "Library", "Writing room", "Committee", "Chess room", "Private dining", "Map room" };
        const Unit u = unitOf(k, r, e, (i & 1) != 0);
        const int kind = i++ % 6, o = u.room(0, u.wide(), 0, u.deep, kind & 1 ? quiet : oak, names[kind]);
        k.door(o, u.way, u.A(u.gate + .2f), titled(names[kind], TowerDoorLook::Timber, 1.2f));
        const float W = u.wide(), D = u.deep;
        const Face y = k.wall(o, u.yonder), h = k.wall(o, u.hither);
        if (kind == 0) {                                     // cases out from the walls, a table to each bay
            for (int j = 0; j < 4; ++j) {
                const float d = 3.2f + (D - 5.4f) * (float)j / 3.0f;
                for (int s : { u.way, u.sun }) { const Face c = u.at(W - 2.0f, d, s); books(k.w.h, shifted(c, 0, -.02f), -1.6f, 1.6f, 0, 6, .36f, .035f, kWalnut * 1.5f); }
                k.solid(u.at(W - 2.0f, d, u.way), -1.6f, 1.6f, 0, 2.28f, -.36f, .36f);
            }
            for (int j = 0; j < 3; ++j) {
                const float d = 3.2f + (D - 5.4f) * ((float)j + .5f) / 3.0f;
                const Face c = u.at(1.6f, d, u.yonder);
                armchair(k, c, kLeather * 1.5f);
                standLamp(k, c, .75f, .1f, Vec3(.95f, .74f, .46f), j == 1 ? 45.0f : 0.0f);
                shift(k.spot(c, 0, 0, FolkAct::SitBook, TowerUse::Chat, "reader"), 10, 22);
            }
            k.act(u.at(W - 2.0f, 3.2f, u.way), 0, .95f, TowerAct::Read, "Take down a book", 614, .9f);
        } else if (kind == 1) {
            for (int j = 0; j < 5; ++j) for (int s = 0; s < 2; ++s) writingDesk(k, s ? y : h, u.along(o, s ? u.yonder : u.hither, 3.0f + 2.5f * (float)j), kWalnut * 1.6f, "letter writer", 9.0f + (float)j, 13.0f + 2 * (float)s + (float)j);
            for (TowerSpot& s : k.out.spots) if (s.what[0] == 'l' && s.what[1] == 'e' && s.what[2] == 't') s.use = TowerUse::Chat;
            k.act(y, u.along(o, u.yonder, 1.6f), .8f, TowerAct::Read, "Read the blotting paper", 615, .8f);
        } else if (kind == 2) meetingRoom(k, o, u.way, kWalnut * 1.7f, kLeather * 1.4f, false);
        else if (kind == 3) {
            for (int j = 0; j < 6; ++j) {
                const float x = j % 2 ? W - 1.7f : 1.7f, d = 3.6f + (D - 5.4f) * (float)(j / 2) / 2.0f;
                const Face c = u.at(x, d, u.sun);
                teaTable(k, c, .36f, kWalnut * 1.6f, false);
                NyPart& q = k.part(c);
                for (int a = 0; a < 8; ++a) for (int z = 0; z < 8; ++z) bar(q.of(K::Wood), Face{ c.o, c.r, c.n, 0 }, -.2f + .05f * (float)a, -.15f + .05f * (float)a, .742f, .750f, -.2f + .05f * (float)z, -.15f + .05f * (float)z, (a + z) & 1 ? kCream : kWalnut, 2 | 4 | 8 | 16);
                for (int a = 0; a < 10; ++a) lathe(q.of(K::SignBoard), c.at(-.175f + .05f * (float)((a * 5 + j) % 8), .75f, -.175f + .05f * (float)((a * 3 + j) % 8)), { { .016f, 0 }, { .007f, .02f }, { .013f, .045f }, { 0, .06f } }, a & 1 ? kBlack * 1.5f : kLinen, 6);
                for (int s : { u.sun, u.way }) { const Face v = turnedBack(shifted(u.at(x, d, s), 0, .70f)); chair(k.part(v), v, Seat::Slat, kWalnut * 1.6f); TowerSpot& p = shift(k.spot(v, 0, 0, FolkAct::SitTable, TowerUse::Meet, "chess player"), 13, 22); p.table = .74f; p.tableAt = .3f; p.group = 820 + j; }
            }
            k.act(u.at(1.7f, 3.6f, u.yonder), .0f, .85f, TowerAct::Visit, "Look over his shoulder at the game", 616, .8f);
        } else if (kind == 4) {
            for (int j = 0; j < 4; ++j) { Table t; t.r = .66f; t.chairs = 5; t.wood = kWalnut * 1.7f; t.who = "club member"; t.from = 12.5f; t.to = 22; laidTable(k, u.at(j % 2 ? W - 2.0f : 2.2f, 4.4f + (D - 7.2f) * (float)(j / 2), u.sun), t); }
        } else {
            const Range2 a = stretch(u, o, u.hither, 2.2f, D - 1.0f);
            painting(k.w.h, h, .5f * (a.a + a.b), .85f, std::min(4.0f, a.b - a.a), 1.7f, Picture::Chart, kWalnut * 1.4f);
            const Face t = u.at(.5f * W, .5f * D, u.sun);
            desk(k.w, t, 2.2f, Desk::Boss, false);
            terrestrial(k.w, u.at(W - 1.3f, D - 1.6f, u.way), 0, .5f);
            shift(k.spot(shifted(t, 0, -1.35f), 0, 0, FolkAct::Gaze, TowerUse::Chat, "traveller"), 11, 20);
            k.act(h, .5f * (a.a + a.b), .9f, TowerAct::Read, "Find where you are on the map", 617, 1.0f);
        }
        k.spots(o, 3.3f, 85);
    }
    const int bar_ = endRoom(k, r, 1, oak, "Members' bar"), memb = endRoom(k, r, 3, quiet, "Secretary");
    {
        const Face s = k.wall(bar_, 1);
        BarLook q; q.stools = 5; q.taps = 3; q.body = kWalnut * 1.4f; q.seat = kLeather * 1.6f;
        barCounter(k.w, shifted(s, 0, 2.1f), 1.2f, s.len - 1.8f, q, "barman");
        shift(k.spot(s, .5f * s.len, 1.0f, FolkAct::Counter, TowerUse::Work, "barman"), 12, 24).table = 1.08f;
        k.act(s, .5f * s.len, 3.0f, TowerAct::Vend, "Put a drink on somebody's bill", 10, 1.2f);
        k.spots(bar_, 3, 80);
    }
    { OfficeLook q; q.desk = Desk::Boss; q.rug = q.books = q.sofa = true; q.what = "club secretary"; q.from = 10; q.to = 18; privateOffice(k, memb, 3, 1, q); }
    const Inner in = innerRooms(k, r, oak, "Humidor", "Steward");
    innerDoors(k, in, "CIGARS", "STEWARD");
    if (in.left >= 0) {
        const Face s = k.wall(in.left, 1), a = k.wall(in.left, 0);
        stock(k.w.h, s, .4f, s.len - .4f, .2f, 5, .36f, .34f, Goods::Boxes, kOak * 1.3f);
        stock(k.w.h, a, 1.0f, a.len - 1.6f, .2f, 5, .36f, .34f, Goods::Boxes, kOak * 1.3f);
        k.solid(s, .4f, s.len - .4f, 0, 2.0f, 0, .36f); k.solid(a, 1.0f, a.len - 1.6f, 0, 2.0f, 0, .36f);
        const Box3 o = k.box(in.left);
        for (int j = 0; j < 4; ++j) { const Face c = turnedBack(shifted(k.at(.5f * (o.u0 + o.u1), k.cv + .3f, HALF_PI * (float)j), 0, 1.3f)); armchair(k, c, kLeather * 1.5f); if (j % 2) shift(k.spot(c, 0, 0, FolkAct::SitCrossed, TowerUse::Smoke, "club member"), 12, 23); }
        lowTable(k, .5f * (o.u0 + o.u1), k.cv + .3f, .4f, .4f, kWalnut * 1.6f);
        k.act(s, .5f * s.len, .9f, TowerAct::Vend, "Choose a cigar", 4, .9f);
        k.spots(in.left, 2.8f, 60);
    }
    if (in.right >= 0) kitchenette(k, in.right, 1, kWalnut * 1.5f);
    publicHalls(k, r);
}

// --------------------------------------------------------------- the laundry ---
namespace {
void washer(Storey& k, const Face& f, int i) {               // a drum taller than the man who loads it
    NyPart& q = k.part(f);
    Mesh& m = q.of(K::Metal);
    crate(m, f, -.80f, .80f, 0, 1.75f, -1.35f, 0, i % 3 == 1 ? kSage * 1.5f : kSteel * .85f, kNoFoot);
    crate(m, f, -.80f, .80f, 1.75f, 1.95f, -1.30f, -.05f, kSteel * .6f, 0);
    const Vec3 c = f.at(0, .95f, 0);
    rod(m, c, c + f.n * .09f, .52f, .48f, kChrome, 20);
    rod(q.of(K::Plaster), c + f.n * .09f, c + f.n * .095f, .38f, .38f, Vec3(.16f, .22f, .25f), 18);
    const size_t from = q.of(K::Plaster).verts.size();
    blob(q.of(K::Linen), c + f.n * .06f - kUp * .12f, f.r * .30f, kUp * .20f, f.n * .06f, kLinen, 5, 9);
    smooth(q.of(K::Plaster), from, .1f);
    beam(m, c + f.r * .48f + f.n * .12f - kUp * .1f, c + f.r * .48f + f.n * .12f + kUp * .1f, .02f, kBlack);
    gauge(q, f, -.5f, 1.62f, .0f, .08f);
    bar(q.glow, f, .40f, .60f, 1.58f, 1.66f, 0, .012f, i % 2 ? kNeonGreen * .6f : kNeonGold * .6f, 0);
    rod(m, f.at(-.6f, 1.95f, -.9f), f.at(-.6f, k.top - k.y, -.9f), .05f, .05f, kRed * .8f, 7);
    rod(m, f.at(-.4f, 1.95f, -.9f), f.at(-.4f, k.top - k.y, -.9f), .05f, .05f, kNavy * 3, 7);
    k.solid(f, -.8f, .8f, 0, 1.95f, -1.35f, .05f, Surface::Metal);
}
void mangle(Storey& k, const Face& f) {                      // sheets go in wet on this side and come out flat on the other
    NyPart& q = k.part(f);
    Mesh& m = q.of(K::Metal);
    for (float e : { -1.75f, 1.55f }) crate(m, f, e, e + .20f, 0, 1.45f, -.95f, .15f, kSage * 1.5f, kNoFoot);
    for (int i = 0; i < 3; ++i) rod(m, f.at(-1.55f, .95f + .16f * (float)(i % 2), -.12f - .28f * (float)i), f.at(1.55f, .95f + .16f * (float)(i % 2), -.12f - .28f * (float)i), .15f, .15f, i % 2 ? kChrome : kLinen * .9f, 14);
    block(q.of(K::Linen), f.at(0, .83f, .16f), f.r * 1.3f, kUp * .012f + f.n * .004f, f.n * .22f - kUp * .06f, kLinen * 1.05f);
    block(q.of(K::Linen), f.at(0, .62f, -.98f), f.r * 1.3f, kUp * .30f, f.n * .012f, kLinen * 1.05f);
    crate(m, f, -1.55f, 1.55f, .30f, .42f, -.90f, .12f, kSteel * .6f, 0);
    k.solid(f, -1.75f, 1.75f, 0, 1.3f, -.98f, .3f, Surface::Metal);
}
void press(Storey& k, const Face& f, bool down) {            // a table with a lid that bites
    NyPart& q = k.part(f);
    Mesh& m = q.of(K::Metal);
    crate(m, f, -.30f, .30f, 0, .82f, -.55f, -.10f, kSage * 1.4f, kNoFoot);
    crate(q.of(K::Linen), f, -.62f, .62f, .84f, .92f, -.42f, .02f, kLinen * .9f, 0);
    const Vec3 hinge = f.at(0, down ? .97f : 1.18f, down ? -.20f : -.36f);
    block(m, hinge, f.r * .60f, down ? kUp * .045f : f.n * .045f + kUp * .02f, down ? f.n * .21f : kUp * .21f - f.n * .08f, kChrome);
    beam(m, f.at(0, .80f, -.60f), hinge, .035f, kSteel);
    k.solid(f, -.62f, .62f, 0, .95f, -.6f, .02f, Surface::Metal);
}
}
void laundryFloor(Storey& k, const Looks& l, const Ring& r) {
    RoomLook wet = l.plain; wet.bare = true; wet.f.dress.dado = 1.4f; wet.f.dress.dadoCol = kSage * 1.3f; wet.f.dress.wall = kWhitewash * .95f; wet.muffle = .3f;
    const Three a = three(k, r, 0, wet, wet, "Sorting", "Wash house", "Soap store"), b = three(k, r, 2, wet, l.plain, "Sewing room", "Ironing", "Valet service");
    for (int o : { a.big, b.big }) for (float u : { -9.0f, 10.0f }) k.door(o, across(o == a.big ? 0 : 2), k.cu + u, titled(o == a.big ? "WASH HOUSE" : "IRONING", TowerDoorLook::Ward, 1.4f));
    {
        const Box3 o = k.box(a.big);
        const int n = (int)((o.u1 - o.u0 - 2) / 2.05f);
        for (int i = 0; i < n; ++i) washer(k, k.at(lerpf(o.u0 + 1, o.u1 - 1, ((float)i + .5f) / (float)n), o.v0 + 2.2f, kToBack), i);
        for (int i = 0; i < 6; ++i) {                        // spinners, round and low, in the middle of the floor
            const Face f = k.at(lerpf(o.u0 + 3, o.u1 - 3, ((float)i + .5f) / 6.0f), o.v0 + 7.6f, kToBack);
            lathe(k.part(f).of(K::Brushed), f.o, { { .72f, 0 }, { .72f, .82f }, { .66f, .90f }, { .52f, .90f }, { .50f, .55f }, { 0, .52f } }, i % 2 ? kSteel * .8f : kSage * 1.4f, 20);
            const size_t from = k.part(f).of(K::Plaster).verts.size();
            blob(k.part(f).of(K::Linen), f.at(0, .66f, 0), f.r * .44f, kUp * .16f, f.n * .44f, kLinen, 5, 10);
            smooth(k.part(f).of(K::Plaster), from, .1f);
            k.solid(f, -.62f, .62f, 0, .9f, -.62f, .62f, Surface::Metal);
            basket(k, f, 1.4f, .3f, kLinen);
            if (i % 2 == 0) shift(k.spot(f, .1f, 1.05f, FolkAct::Bags, TowerUse::Work, "laundry hand", true), 5, 14);
        }
        for (int i = 1; i < n; i += 3) shift(k.spot(k.at(lerpf(o.u0 + 1, o.u1 - 1, ((float)i + .5f) / (float)n), o.v0 + 3.0f, kToFront), 0, 0, FolkAct::Shelf, TowerUse::Work, "laundry hand"), 5, 14);
        for (int i = 0; i < 3; ++i) {                        // lines of sheets nobody has had time to take down
            const Face f = k.at(lerpf(o.u0 + 6, o.u1 - 6, (float)i / 2.0f), o.v0 + 11.2f, kToFront);
            NyPart& q = k.part(f);
            for (float x : { -2.2f, 2.2f }) { rod(q.of(K::Brushed), f.at(x, 0, 0), f.at(x, 2.3f, 0), .022f, .022f, kSteel, 6); k.solid(f, x - .05f, x + .05f, 0, 2.2f, -.05f, .05f, Surface::ThinMetal); }
            rod(q.of(K::Brushed), f.at(-2.2f, 2.28f, 0), f.at(2.2f, 2.28f, 0), .010f, .010f, kSteel, 5);
            for (int j = 0; j < 2; ++j) curtain(q.of(K::Linen), f, -2.05f + 2.1f * (float)j, -.15f + 2.1f * (float)j, .65f, 2.27f, 0, .05f, .5f, j ? kLinen * 1.04f : kLinen, true);
        }
        k.act(k.at(lerpf(o.u0 + 1, o.u1 - 1, 1.5f / (float)n), o.v0 + 3.1f, kToFront), 0, 0, TowerAct::Wash, "Feed the big washer", 10, .8f);
        k.troughs(a.big, 4.0f, 85);
    }
    {
        const Box3 o = k.box(b.big);
        for (int i = 0; i < 4; ++i) {
            const Face f = k.at(lerpf(o.u0 + 1.4f, o.u1 - 1.4f, ((float)i + .5f) / 4.0f), o.v0 + 5.2f, kToBack);
            mangle(k, f);
            for (float x : { -.7f, .7f }) shift(k.spot(f, x, .85f, FolkAct::Counter, TowerUse::Work, "ironer", true), 6, 15).table = .85f;
            if (i == 1) k.act(f, 0, .85f, TowerAct::Wash, "Feed sheets to the mangle", 11, .8f);
            const Face t = k.at(lerpf(o.u0 + 1.4f, o.u1 - 1.4f, ((float)i + .5f) / 4.0f), o.v0 + 9.4f, kToBack);
            buffet(k.w, shifted(t, 0, .5f), -2.6f, 2.6f, .88f, 1.0f, K::SignBoard, kWhitewash, kPaper, 5);
            for (int j = 0; j < 8; ++j) { const int h = 2 + k.g.n(6); for (int z = 0; z < h; ++z) crate(k.part(t).of(K::Linen), t, -2.4f + .62f * (float)j, -1.9f + .62f * (float)j, .88f + .05f * (float)z, .925f + .05f * (float)z, -.24f, .24f, j % 3 == 1 ? kMint * 1.2f : kLinen, kNoFoot); }
            shift(k.spot(t, .4f, .95f, FolkAct::Counter, TowerUse::Work, "folder", true), 6, 15).table = .9f;
            press(k, k.at(lerpf(o.u0 + 1.4f, o.u1 - 1.4f, ((float)i + .3f) / 4.0f), o.v1 - 2.2f, kToFront), i % 2 == 0);
            press(k, k.at(lerpf(o.u0 + 1.4f, o.u1 - 1.4f, ((float)i + .7f) / 4.0f), o.v1 - 2.2f, kToFront), i % 2 == 1);
            shift(k.spot(k.at(lerpf(o.u0 + 1.4f, o.u1 - 1.4f, ((float)i + .3f) / 4.0f), o.v1 - 2.2f, kToFront), 0, .5f, FolkAct::Wipe, TowerUse::Work, "presser", true), 6, 15);
        }
        k.troughs(b.big, 4.0f, 85);
    }
    {                                                        // where the chute lets go of it
        const Face f = k.wall(a.left, 3);
        for (int i = 0; i < 3; ++i) {
            const float x = 3.0f + 3.6f * (float)i;
            crate(k.part(shifted(f, x)).of(K::Brushed), f, x - .5f, x + .5f, 1.5f, k.top - k.y, .02f, .75f, kSteel * .8f, 0);
            const size_t from = k.part(shifted(f, x)).of(K::Plaster).verts.size();
            blob(k.part(shifted(f, x)).of(K::Linen), f.at(x, .10f, .75f), f.r * 1.05f, kUp * (.56f + .06f * (float)i), f.n * .70f, kLinen * .95f, 7, 14);
            blob(k.part(shifted(f, x)).of(K::Linen), f.at(x + .5f, .45f, 1.0f), f.r * .5f, kUp * .30f, f.n * .4f, i % 2 ? kMint * 1.2f : kLinen, 5, 10);
            smooth(k.part(shifted(f, x)).of(K::Plaster), from, .1f);
            k.solid(f, x - .85f, x + .85f, 0, .6f, 0, 1.3f);
            shift(k.spot(f, x, 1.85f, FolkAct::Bags, TowerUse::Work, "sorter", true), 5, 14);
        }
        for (int i = 0; i < 4; ++i) basket(k, k.wall(a.left, 1), 4.0f + 1.2f * (float)i, .5f, i % 2 ? kLinen : kMint);
        k.act(f, 4.8f, 1.7f, TowerAct::Sort, "Sort sheets from towels", 11, .9f);
        k.troughs(a.left, 3.6f, 80);
    }
    storeRoom(k, a.right, 2, 3);
    {
        const Box3 o = k.box(b.left);                        // eight machines under the windows
        for (int i = 0; i < 4; ++i) for (int j = 0; j < 2; ++j) {
            const Face f = k.at(lerpf(o.u0, o.u1, j ? .72f : .24f), o.v0 + 4.0f + 2.9f * (float)i, kToBack);
            NyPart& q = k.part(f);
            crate(q.of(K::Wood), f, -.55f, .55f, .72f, .76f, -.52f, .02f, kOak * 1.3f, 0);
            for (float x : { -.45f, .45f }) for (float d : { -.45f, -.05f }) beam(q.of(K::Ironwork), f.at(x, 0, d), f.at(.8f * x, .72f, d), .014f, kIron * 2);
            crate(q.of(K::Enamel), f, -.05f, .32f, .76f, .80f, -.34f, -.18f, kBlack * 1.4f, 0);
            crate(q.of(K::Enamel), f, .24f, .32f, .80f, 1.02f, -.32f, -.20f, kBlack * 1.4f, 0);
            crate(q.of(K::Enamel), f, -.06f, .32f, 1.0f, 1.07f, -.31f, -.21f, kBlack * 1.4f, 0);
            rod(q.of(K::Chrome), f.at(.33f, .98f, -.26f), f.at(.36f, .98f, -.26f), .07f, .07f, kChrome, 12);
            block(q.of(K::Linen), f.at(-.22f, .775f, -.22f), f.r * .22f, kUp * .015f, f.n * .16f, j ? kLinen : themeOf(k.n + i).cloth);
            k.solid(f, -.55f, .55f, 0, .8f, -.52f, .02f);
            const Face c = shifted(f, 0, -.86f);
            chair(k.part(c), c, Seat::Slat, kOak);
            TowerSpot& p = shift(k.spot(c, 0, 0, FolkAct::SitTable, TowerUse::Work, "seamstress"), 7, 16); p.table = .76f; p.tableAt = .3f;
        }
        k.act(k.at(lerpf(o.u0, o.u1, .24f), o.v0 + 4.0f, kToFront), .85f, .70f, TowerAct::Sew, "Hem a pair of sheets", 1, .9f);
        rack(k, k.wall(b.left, 3), 1.0f, 8.0f, 2.0f, .45f, 1);
        k.troughs(b.left, 3.4f, 80);
    }
    {
        const Box3 o = k.box(b.right);
        for (int i = 0; i < 3; ++i) rail(k.w, k.at(.5f * (o.u0 + o.u1) + .6f, o.v0 + 4.6f + 2.8f * (float)i, kToFront), -2.0f, 2.0f, 18, (uint32_t)(60 + i));
        press(k, k.at(o.u0 + 1.6f, o.v1 - 1.4f, kToFront), true);
        shift(k.spot(k.at(.5f * (o.u0 + o.u1), o.v0 + 3.2f, kToBack), 0, 0, FolkAct::Shelf, TowerUse::Work, "valet"), 7, 19);
        k.act(k.at(.5f * (o.u0 + o.u1), o.v0 + 4.6f, kToFront), .8f, .75f, TowerAct::Read, "Go through the pockets", 618, .9f);
        k.troughs(b.right, 3.4f, 75);
    }
    plantRoom(k, endRoom(k, r, 1, wet, "Boiler and mangles' steam"), 3);
    const int off = endRoom(k, r, 3, l.plain, "Laundry office");
    { OfficeLook q; q.desk = Desk::Steel; q.what = "laundry manager"; q.from = 6; q.to = 15; privateOffice(k, off, 3, 1, q); }
    const Inner in = innerRooms(k, r, l.plain, "Clean linen", "Tablecloths");
    innerDoors(k, in, "CLEAN LINEN", "TABLECLOTHS", TowerDoorLook::Steel);
    if (in.left >= 0) storeRoom(k, in.left, 3, 1);
    if (in.right >= 0) storeRoom(k, in.right, 1, 1);
    dressHalls(k, r);
}

// ----------------------------------------------------------------- the staff ---
void staffFloor(Storey& k, const Looks& l, const Ring& r) {
    RoomLook warm = l.plain; warm.f.dress.wall = Vec3(.56f, .50f, .36f); warm.f.dress.dado = 1.1f; warm.f.dress.dadoCol = kSage;
    int i = 0;
    for (int w = 0; w < 4; w += 2) for (const Bay& b : row(k, r, w, w ? 9.0f : 12.0f)) {
        static const char* const names[] = { "Men's lockers", "Canteen", "Canteen annexe", "School", "Women's lockers", "Uniforms", "Night staff beds", "Wages", "Repairs", "Barber", "Smokers", "Porters' bunks", "Notices" };
        const Unit u = unitOf(k, r, b, (i & 1) != 0);
        const int kind = i++ % 13, o = u.room(0, u.wide(), 0, u.deep, kind == 3 ? l.room : warm, names[kind]);
        k.door(o, u.way, u.A(u.gate + .15f), titled(names[kind], TowerDoorLook::Steel));
        const float W = u.wide(), D = u.deep;
        const Face y = k.wall(o, u.yonder), h = k.wall(o, u.hither), sunny = k.wall(o, u.sun);
        const Vec3 m = planAt(u, .5f * W, .5f * D);
        switch (kind) {
        case 0: case 4: {                                    // rows of lockers with benches between
            const int n = std::max(1, (int)((W - 1.0f) / 3.3f));
            for (int j = 0; j < n; ++j) {
                const float x = 1.6f + (W - 2.4f) * ((float)j + .5f) / (float)n;
                const int c = (int)((D - 4.0f) / .36f);
                for (int s : { u.hither, u.yonder }) lockers(k.w, u.at(x, .5f * D + .3f, s), -.18f * (float)c, c, kind ? Vec3(.46f, .30f, .30f) : kSage * 1.5f);
                const Face e = u.at(x + .5f * (W - 2.4f) / (float)n, .5f * D, u.yonder);
                if (j + 1 < n) { bench(k.w, shifted(e, 0, -.25f), -1.6f, 1.6f, kOak, false); k.spot(e, .5f, .05f, FolkAct::Sit, TowerUse::Chat, kind ? "maid" : "waiter"); }
            }
            k.troughs(o, 3.4f, 75);
            break;
        }
        case 1: canteen(k, o, u.way, true); break;
        case 2: canteen(k, o, u.way, false); break;
        case 3: {                                            // a bedroom with no fourth wall, to learn beds in
            bed(k.w, shifted(sunny, u.along(o, u.sun, .35f * W)), Bed::Hotel, kBottle * 1.6f);
            bed(k.w, shifted(sunny, u.along(o, u.sun, .75f * W)), Bed::Hotel, kLinen);
            nightTable(k, sunny, u.along(o, u.sun, .55f * W), kWalnut * 1.5f, kLinen, true);
            pupils(k, u, .5f * W, D - 5.2f);
            k.spot(u.at(.55f * W, D - 3.3f, u.way), 0, 0, FolkAct::Talk, TowerUse::Meet, "housekeeper");
            blackboard(k.w, y, u.along(o, u.yonder, D - 5.0f), 1.8f, 2);
            k.act(sunny, u.along(o, u.sun, .35f * W) + 1.15f, 1.4f, TowerAct::Exercise, "Make the bed in two minutes", 10, .8f);
            k.spots(o, 3.2f, 85);
            break;
        }
        case 5: {
            for (int j = 0; j < 3; ++j) rail(k.w, u.at(.5f * W + .5f, 3.8f + 2.6f * (float)j, u.sun), -.5f * W + 1.6f, .5f * W - 1.6f, 20, (uint32_t)(80 + j));
            shift(k.spot(u.at(.5f * W, 2.4f, u.way), 0, 0, FolkAct::Counter, TowerUse::Work, "wardrobe keeper"), 6, 16);
            mirrorOn(k.w, y, u.along(o, u.yonder, D - 2.4f) - .5f, u.along(o, u.yonder, D - 2.4f) + .5f, .3f, 2.0f, kWalnut);
            k.act(y, u.along(o, u.yonder, D - 2.4f), .9f, TowerAct::Read, "Look at yourself in the glass", 619, .8f);
            k.troughs(o, 3.4f, 75);
            break;
        }
        case 6: case 11: {
            const Range2 a = stretch(u, o, u.yonder, 1.6f, D - 1.0f), c = stretch(u, o, u.hither, 2.6f, D - 1.0f);
            for (int s = 0; s < 2; ++s) {
                const Range2 z = s ? c : a;
                const Face& f = s ? h : y;
                const int n = (int)((z.b - z.a) / 1.75f);
                for (int j = 0; j < n; ++j) {
                    const float x = lerpf(z.a, z.b, ((float)j + .5f) / (float)n);
                    bed(k.w, shifted(f, x), Bed::Bunk, j % 2 ? kNavy * 3 : kSage * 1.2f);
                    if ((j + s) % 2 == 0) sleeper(k, f, x, 1.0f, .43f, .58f, kind == 6 ? "night porter" : "bellboy", kind == 6 ? 8.0f : 22.0f, kind == 6 ? 16.0f : 6.0f);
                }
            }
            k.act(y, a.a + .55f * (a.b - a.a), 2.5f, TowerAct::Bed, "Borrow somebody's bunk", (k.n + 1) * 100 + 90, .9f);
            const Face t = u.at(.5f * W, D - 1.3f, u.way);
            if (W > 7) { teaTable(k, t, .4f, kPaper, false); for (float s : { -1.0f, 1.0f }) { const Face v{ t.at(s * .72f, 0, 0), t.n * s, t.r * -s, 0 }; chair(k.part(v), v, Seat::Slat, kOak); k.spot(v, 0, 0, FolkAct::SitTable, TowerUse::Chat, "off duty").table = .74f; } }
            dish(k.w, m.x, k.box(o).y1, m.z, 90, kSage, .5f);
            break;
        }
        case 7: {                                            // a window with bars, and Friday's envelopes
            const Face c = u.at(.5f * W, 3.6f, u.way);
            guichet(k.w, c, -.5f * W + .05f, .5f * W - 1.35f, std::max(2, (int)((W - 1.4f) / 1.6f)), kWalnut * 1.4f, kBrass, kMarble * .6f, 2.3f);
            shift(k.spot(c, -.6f, -1.1f, FolkAct::Till, TowerUse::Work, "cashier"), 9, 17).table = 1.08f;
            DeskField f; f.what = "wages clerk"; f.most = 4;
            const Vec3 p = planAt(u, .6f, 5.9f), q = planAt(u, W - .6f, D - .6f);
            deskField(k, std::min(p.x, q.x), std::max(p.x, q.x), std::min(p.z, q.z), std::max(p.z, q.z), w ? kToFront : kToBack, f);
            k.act(c, -.6f, .75f, TowerAct::Desk, "Ask for casual work", 15, .9f);
            k.troughs(o, 3.4f, 80);
            break;
        }
        case 8: {                                            // everything a guest has ever broken
            const Range2 a = stretch(u, o, u.yonder, 1.6f, D - 1.2f);
            buffet(k.w, shifted(y, 0, .8f), a.a, a.b, .90f, .75f, K::Wood, kOak, kOak * 1.5f, 6);
            NyPart& q = k.part(shifted(y, .5f * (a.a + a.b)));
            for (int j = 0; j < 5; ++j) lathe(q.of(K::Bronze), y.at(lerpf(a.a + .5f, a.b - .5f, (float)j / 4.0f), .90f, .35f), { { .10f, 0 }, { .03f, .05f }, { .05f + .02f * (float)(j % 3), .22f }, { .02f, .40f } }, j % 2 ? kBrass : kTileWhite, 10);
            for (int j = 0; j < 6; ++j) { const Face c = u.at(1.2f + 1.0f * (float)(j % 2), D - 1.4f - 1.0f * (float)(j / 2), j % 4); chair(k.part(c), c, Seat::Slat, kGold * (.7f + .1f * (float)(j % 3))); }
            shift(k.spot(y, lerpf(a.a, a.b, .4f), 1.2f, FolkAct::Counter, TowerUse::Work, "upholsterer", true), 7, 16).table = .9f;
            k.act(y, lerpf(a.a, a.b, .7f), 1.25f, TowerAct::Sew, "Mend a torn curtain", 4, .8f);
            k.troughs(o, 3.4f, 80);
            break;
        }
        case 9: barberChairs(k, y, std::max(2, (int)(y.len / 4.5f)), kNavy * 3, "barber", "Splash your face", 0); k.spots(o, 3.4f, 80); break;
        default: {
            const Range2 a = stretch(u, o, u.yonder, 1.6f, D - 2.4f);
            bankette(k.w, y, a.a, a.b, kLeather * 1.4f);
            for (int j = 0; j < 4; ++j) { const float x = lerpf(a.a, a.b, ((float)j + .5f) / 4.0f); k.spot(shifted(y, x, .36f), 0, 0, j % 2 ? FolkAct::SitPhone : FolkAct::SitDrink, TowerUse::Smoke, "off duty"); }
            vending(k, h, u.along(o, u.hither, D - 1.6f), 1);
            board(k.w, h, u.along(o, u.hither, .5f * D), 1.0f, 2.0f, 1.1f, false);
            k.act(h, u.along(o, u.hither, .5f * D), .9f, TowerAct::Read, "Read the rules for staff", 625, .9f);
            lowTable(k, m.x, m.z, .5f, .35f, kOak);
            k.troughs(o, 3.4f, 75);
        }
        }
    }
    { OfficeLook q; q.desk = Desk::Boss; q.books = q.sofa = true; q.what = "head housekeeper"; q.from = 7; q.to = 17; privateOffice(k, endRoom(k, r, 1, warm, "Head housekeeper"), 1, 3, q); }
    {
        const int o = endRoom(k, r, 3, warm, "Sick room");
        const Face f = k.wall(o, 0), g = k.wall(o, 2);
        for (float x : { 1.6f, 3.8f }) bed(k.w, shifted(f, x), Bed::Ward, kMint);
        drip(k.w, f, 2.7f, .6f);
        shift(k.spot(f, 2.7f, 1.5f, FolkAct::Stand, TowerUse::Post, "house nurse", true), 0, 24);
        TowerSpot& s = sleeper(k, f, 3.8f, 1, .48f, .74f, "a waiter with a scalded hand", 0, 24); s.what = "patient";
        cabinets(k.w, g, 1.0f, 5, kWhitewash);
        k.act(f, 2.7f, 1.9f, TowerAct::Treat, "Have it bandaged", 1, .8f);
        k.troughs(o, 3, 80);
    }
    const Inner in = innerRooms(k, r, l.plain, "Lost property", "Mops and polish");
    innerDoors(k, in, "LOST PROPERTY", "STORES", TowerDoorLook::Steel);
    if (in.left >= 0) {
        storeRoom(k, in.left, 3, 0);
        k.act(k.wall(in.left, 3), 1.2f, .8f, TowerAct::Read, "Look through what was lost", 624, .8f);
    }
    if (in.right >= 0) storeRoom(k, in.right, 1, 3);
    dressHalls(k, r);
}
// ----------------------------------------------------------------- the baths ---
namespace {
void pool(Storey& k, float u0, float u1, float v0, float v1) {
    // The slab is not thick enough to swim in: the basin stands on it, a wall to sit on all round.
    const float high = .52f, rim = .42f;
    NyPart& q = k.w.h.form(.5f * (u0 + u1), .5f * (v0 + v1));
    Mesh& m = q.of(K::Stone);
    const Box3 parts[4] = { { u0, u1, 0, 0, v0, v0 + rim }, { u0, u1, 0, 0, v1 - rim, v1 }, { u0, u0 + rim, 0, 0, v0 + rim, v1 - rim }, { u1 - rim, u1, 0, 0, v0 + rim, v1 - rim } };
    for (const Box3& p : parts) {
        const Face f = k.at(.5f * (p.u0 + p.u1), .5f * (p.v0 + p.v1), kToFront);
        const float a = .5f * (p.u1 - p.u0), b = .5f * (p.v1 - p.v0);
        crate(m, f, -a, a, 0, high, -b, b, kTileWhite, kNoFoot);
        crate(m, f, -a, a, high - .10f, high - .04f, -b - .004f, b + .004f, Vec3(.05f, .20f, .32f), 0);
    }
    const float y = k.y + high - .09f;
    const int nu = 26, nv = 8;
    auto wave = [&](int i, int j) { return k.w.h.at(lerpf(u0 + rim, u1 - rim, (float)i / (float)nu), y + .018f * std::sin(1.9f * (float)i + .8f * (float)j) * std::cos(1.3f * (float)j - .5f * (float)i), lerpf(v0 + rim, v1 - rim, (float)j / (float)nv)); };
    for (int i = 0; i < nu; ++i) for (int j = 0; j < nv; ++j) facing(q.of(K::Metal), kUp, wave(i, j), wave(i + 1, j), wave(i + 1, j + 1), wave(i, j + 1), lerp(Vec3(.05f, .30f, .36f), Vec3(.10f, .42f, .46f), .5f + .5f * std::sin(2.3f * (float)i + 1.1f * (float)j)));
    for (int j = 1; j < 3; ++j) for (int i = 0; i < 40; ++i) ball(q.of(K::Linen), k.w.h.at(lerpf(u0 + rim, u1 - rim, ((float)i + .5f) / 40.0f), y + .02f, lerpf(v0, v1, (float)j / 3.0f)), Vec3(.05f, .05f, .05f), i % 5 ? kLinen : kRed, 3, 6);
    k.w.s.solid(u0, u1, k.y, k.y + high, v0, v1, Surface::Stone);
    for (int i = 0; i < 3; ++i) k.lamp(lerpf(u0, u1, ((float)i + .5f) / 3.0f), .95f, .5f * (v0 + v1), 75, 8, Vec3(.35f, .85f, 1.0f));
}
void lounger(Storey& k, const Face& f, const Vec3& cloth) {
    NyPart& q = k.part(f);
    crate(q.of(K::Wood), f, -.32f, .32f, .28f, .33f, -.35f, 1.15f, kOak * 1.5f, 0);
    crate(q.of(K::Plaster), f, -.30f, .30f, .33f, .40f, -.33f, 1.13f, cloth, kNoFoot);
    block(q.of(K::Plaster), f.at(0, .60f, -.55f), f.r * .30f, kUp * .27f - f.n * .16f, f.n * .035f + kUp * .02f, cloth);
    for (float x : { -.28f, .28f }) for (float d : { -.3f, 1.05f }) beam(q.of(K::Wood), f.at(x, 0, d), f.at(x, .28f, d), .022f, kOak * 1.3f);
    k.solid(f, -.32f, .32f, 0, .4f, -.7f, 1.15f);
}
void bicycle(Storey& k, const Face& f) {                     // it goes nowhere
    Mesh& m = k.part(f).of(K::Metal);
    rod(m, f.at(-.03f, .32f, .42f), f.at(.03f, .32f, .42f), .28f, .28f, kSteel * .8f, 18);
    beam(m, f.at(0, .32f, .42f), f.at(0, 1.05f, .30f), .025f, kRed);
    beam(m, f.at(0, .40f, .36f), f.at(0, .55f, -.28f), .025f, kRed);
    beam(m, f.at(0, .06f, -.28f), f.at(0, .92f, -.30f), .022f, kSteel);
    beam(m, f.at(-.24f, 1.07f, .30f), f.at(.24f, 1.07f, .30f), .016f, kChrome);
    for (float d : { -.45f, .62f }) beam(m, f.at(-.28f, .03f, d), f.at(.28f, .03f, d), .028f, kBlack * 1.5f);
    beam(m, f.at(0, .04f, -.45f), f.at(0, .04f, .62f), .025f, kRed);
    ball(m, f.at(0, .96f, -.30f), Vec3(.11f, .045f, .14f), kLeather, 4, 9);
    k.solid(f, -.24f, .24f, 0, 1.0f, -.45f, .65f, Surface::ThinMetal);
}
}
void bathsFloor(Storey& k, const Looks& l, const Ring& r) {
    RoomLook tile = look(Vec3(.46f, .62f, .62f), Ground::Checks, kTileWhite * .95f, Vec3(.20f, .40f, .44f), TowerZone::Visitors);
    tile.f.dress.dado = 1.5f; tile.f.dress.dadoSkin = K::Stone; tile.f.dress.dadoCol = Vec3(.24f, .46f, .50f); tile.f.grain = .5f; tile.blind = Blind::None; tile.muffle = .35f; tile.ambient = .36f;
    RoomLook pine = tile; pine.f.dress.wall = kOak * 1.7f; pine.f.dress.skin = K::Wood; pine.f.dress.dado = 0; pine.f.ground = Ground::Boards; pine.f.fa = kOak * 1.6f; pine.f.fb = kOak * 1.3f; pine.f.grain = .12f;
    RoomLook gym = l.room; gym.zone = TowerZone::Visitors; gym.f.ground = Ground::Boards; gym.f.fa = kOak * 1.5f; gym.f.fb = kOak * 1.3f; gym.f.grain = .12f; gym.f.dress.wall = kCream; gym.blind = Blind::Net; gym.cloth = kLinen;
    const Three a = three(k, r, 0, tile, pine, "Hot rooms", "Swimming bath", "Solarium"), b = three(k, r, 2, gym, tile, "Beauty parlour", "Gymnasium", "Barber shop");
    k.door(a.big, 2, k.cu - 6.4f, titled("SWIMMING BATH", TowerDoorLook::Glass, 1.4f));
    k.door(a.big, 2, k.cu + 9.8f, titled("SWIMMING BATH", TowerDoorLook::Glass, 1.4f));
    k.door(b.big, 0, k.cu - 2.4f, titled("GYMNASIUM", TowerDoorLook::Timber, 1.4f));
    {
        const Box3 o = k.box(a.big);
        const float u0 = o.u0 + 5.5f, u1 = o.u1 - 5.5f, v0 = o.v0 + 3.4f, v1 = o.v1 - 3.6f;
        pool(k, u0, u1, v0, v1);
        k.act(k.at(.5f * (u0 + u1) + 3, v1, kToBack), 0, .55f, TowerAct::Bath, "Swim a length", 2, 1.0f);
        const Face w = k.wall(a.big, 2);
        for (int i = 0; i < 7; ++i) {
            const Face f = k.at(lerpf(u0 + .8f, u1 - .8f, (float)i / 6.0f), o.v0 + .95f, kToBack);
            lounger(k, f, i % 2 ? kNavy * 4 : kLinen);
            if (i % 2) shift(k.spot(f, 0, -.10f, i % 4 == 1 ? FolkAct::SitBook : FolkAct::SitDoze, TowerUse::Wait, "bather"), 10, 20).seat = .40f;
        }
        for (float s : { -1.0f, 1.0f }) for (float v : { v0 + 1.0f, v1 - 1.0f }) { const float u = s < 0 ? o.u0 + 1.2f : o.u1 - 1.2f; palm(k.w.h, u, k.y, v, 1.8f, kTileWhite); k.w.s.out.solid(k.w.h.at(u, k.y + .26f, v), Vec3(.26f, .26f, .26f)); }
        const Face g = k.at(u0 - 1.6f, .5f * (v0 + v1), kToRight);                 // the attendant sits higher than everybody
        for (float x : { -.32f, .32f }) for (float d : { -.35f, .35f }) beam(k.part(g).of(K::Wood), g.at(x, 0, d), g.at(.7f * x, 1.1f, .6f * d), .028f, kLinen);
        crate(k.part(g).of(K::Wood), g, -.28f, .28f, 1.08f, 1.13f, -.26f, .26f, kLinen, 0);
        crate(k.part(g).of(K::Wood), g, -.28f, .28f, 1.13f, 1.65f, -.28f, -.24f, kLinen, 0);
        k.solid(g, -.35f, .35f, 0, 1.1f, -.38f, .38f);
        shift(k.spot(shifted(g, 1.0f), 0, .1f, FolkAct::ArmsFolded, TowerUse::Post, "swimming attendant"), 6, 23);
        for (float x : { .22f, .5f, .78f }) mirrorOn(k.w, w, x * w.len - 1.2f, x * w.len + 1.2f, 1.55f, 2.6f, kChrome);
        k.spots(a.big, 4.2f, 110, kDay);
    }
    {                                                        // steps of pine, a stove full of stones
        const Face f = k.wall(a.left, 3);
        const Box3 o = k.box(a.left);
        for (int i = 0; i < 3; ++i) {
            Mesh& m = k.part(shifted(f, 6)).of(K::Wood);
            for (int j = 0; j < 4; ++j) crate(m, f, 2.0f, f.len - 3.0f, .42f * (float)(i + 1) - .05f, .42f * (float)(i + 1), 1.62f - .62f * (float)i - .14f * (float)j - .02f, 1.62f - .62f * (float)i - .14f * (float)j + .10f, kOak * (1.9f - .1f * (float)(j % 2)), 0);
            k.solid(f, 2.0f, f.len - 3.0f, 0, .42f * (float)(i + 1), std::max(0.0f, 1.10f - .62f * (float)i), 1.72f - .62f * (float)i);
        }
        for (int i = 0; i < 4; ++i) shift(k.spot(f, 3.2f + 2.4f * (float)i, 1.45f, i % 2 ? FolkAct::Sit : FolkAct::SitTalk, TowerUse::Wait, "in a towel"), 9, 21).seat = .42f;
        const Face s = k.at(o.u1 - 1.5f, o.v0 + 5.4f, kToLeft);
        crate(k.part(s).of(K::Ironwork), s, -.45f, .45f, 0, .75f, -.4f, .4f, kIron * 2, kNoFoot);
        for (int i = 0; i < 16; ++i) ball(k.part(s).of(K::Granite), s.at(k.g.in(-.34f, .34f), .78f + k.g.in(0, .1f), k.g.in(-.3f, .3f)), Vec3(.10f, .07f, .09f), kGranite * k.g.in(.8f, 1.4f), 4, 6);
        bar(k.part(s).glow, s, -.36f, .36f, .15f, .40f, .40f, .41f, Vec3(1.0f, .28f, .05f), 0);
        k.solid(s, -.45f, .45f, 0, .85f, -.4f, .4f, Surface::Metal);
        k.lamp(o.u1 - 2.2f, .8f, o.v0 + 5.4f, 40, 6, Vec3(1.0f, .4f, .12f));
        k.act(s, 0, 1.0f, TowerAct::Bath, "Pour water on the stones", 3, .8f);
        const Vec3 tub = k.w.h.at(.5f * (o.u0 + o.u1) + .9f, k.y, o.v0 + 9.4f);      // and a barrel of ice water for afterwards
        NyPart& q = k.w.h.things.at(tub);
        lathe(q.of(K::Wood), tub, { { 1.0f, 0 }, { 1.06f, .5f }, { 1.0f, 1.0f }, { .92f, 1.0f }, { .90f, .84f } }, kOak * 1.4f, 20);
        lathe(q.of(K::Metal), tub, { { .92f, .84f }, { 0, .85f } }, Vec3(.16f, .40f, .46f), 20);
        for (float y : { .18f, .74f }) lathe(q.of(K::Bronze), tub, { { 1.05f, y }, { 1.075f, y + .02f }, { 1.075f, y + .07f }, { 1.05f, y + .09f } }, kBrass, 20);
        k.w.s.out.solid(tub + kUp * .5f, Vec3(.80f, .5f, .80f));
        k.act(k.at(.5f * (o.u0 + o.u1) + .9f, o.v0 + 9.4f, kToFront), 0, 1.45f, TowerAct::Bath, "Get into the ice water", 4, .8f);
        bench(k.w, k.wall(a.left, 1), 2.0f, 5.0f, kOak * 1.4f, true);
        k.spots(a.left, 3.6f, 45);
    }
    {                                                        // summer by the hour
        const Box3 o = k.box(a.right);
        for (int i = 0; i < 4; ++i) {
            const Face f = k.at(o.u0 + 2.0f, o.v0 + 1.8f + 3.1f * (float)i, kToRight);
            lounger(k, f, i % 2 ? Vec3(.62f, .46f, .14f) : kLinen);
            NyPart& q = k.part(f);
            crate(q.of(K::Brushed), f, -.45f, .45f, 2.05f, 2.15f, -.55f, 1.05f, kSteel, 0);
            for (int j = 0; j < 5; ++j) bar(q.glow, f, -.38f + .17f * (float)j, -.30f + .17f * (float)j, 2.03f, 2.05f, -.5f, 1.0f, Vec3(1.0f, .80f, .52f), 0);
            rod(q.of(K::Brushed), f.at(0, 2.15f, .2f), f.at(0, k.top - k.y, .2f), .02f, .02f, kSteel, 6);
            if (i % 2 == 0) shift(k.spot(f, 0, -.10f, FolkAct::SitDoze, TowerUse::Wait, "bather"), 10, 19).seat = .4f;
            k.lamp(o.u0 + 2.2f, 1.9f, o.v0 + 1.8f + 3.1f * (float)i, 60, 5, Vec3(1.0f, .82f, .55f));
        }
        for (int i = 0; i < 3; ++i) { const float v = o.v0 + 2.6f + 4.0f * (float)i; palm(k.w.h, o.u1 - .7f, k.y, v, 1.8f, kGold); k.w.s.out.solid(k.w.h.at(o.u1 - .7f, k.y + .26f, v), Vec3(.26f, .26f, .26f)); }
        k.act(k.wall(a.right, 1), 8.5f, 1.1f, TowerAct::Water, "Water the palms", 2, 1.0f);
        k.spots(a.right, 4, 50);
    }
    {
        const Box3 o = k.box(b.big);
        const Face s = k.wall(b.big, 1), z = k.wall(b.big, 3);
        wallBars(k.w, s, 2.0f, s.len - 2.0f);
        for (int i = 0; i < 5; ++i) bicycle(k, k.at(o.u0 + 6.0f + 1.5f * (float)i, o.v1 - 2.2f, kToBack));
        for (int i = 0; i < 3; ++i) {                        // bags on chains
            const Vec3 p = k.w.h.at(o.u0 + 3.0f, k.y, o.v0 + 4.0f + 3.6f * (float)i);
            NyPart& q = k.w.h.things.at(p);
            lathe(q.of(K::Hide), p, { { 0, .55f }, { .17f, .58f }, { .19f, 1.1f }, { .17f, 1.62f }, { 0, 1.66f } }, kLeather * 1.6f, 12);
            for (int j = 0; j < 3; ++j) beam(q.of(K::Brushed), p + Vec3(.12f * std::sin(2.1f * (float)j), 1.62f, .12f * std::cos(2.1f * (float)j)), p + kUp * 2.1f, .008f, kSteel);
            rod(q.of(K::Brushed), p + kUp * 2.1f, Vec3(p.x, k.box(b.big).y1, p.z), .012f, .012f, kSteel, 5);
            k.w.s.out.solid(p + kUp * 1.1f, Vec3(.15f, .55f, .15f), Surface::Flesh);
            shift(k.spot(k.at(o.u0 + 3.8f, o.v0 + 4.0f + 3.6f * (float)i, kToLeft), 0, 0, FolkAct::Box, TowerUse::Chat, "boxer"), 7, 21);
        }
        k.act(k.at(o.u0 + 3.0f, o.v0 + 4.0f, kToFront), 0, .8f, TowerAct::Exercise, "Hit the bag", 1, .8f);
        const Face mat = k.at(.5f * (o.u0 + o.u1) - 1, o.v0 + 7.0f, kToFront);
        crate(k.part(mat).of(K::Moulded), mat, -4.0f, 4.0f, .003f, .05f, -2.4f, 2.4f, kNavy * 3, kNoFoot);
        for (int i = 0; i < 4; ++i) shift(k.spot(mat, -3.0f + 2.0f * (float)i, i % 2 ? 1.0f : -.6f, FolkAct::Stretch, TowerUse::Meet, "morning class"), 8, 12);
        k.act(mat, 3.4f, 1.9f, TowerAct::Exercise, "Do your exercises", 2, .8f);
        for (int i = 0; i < 2; ++i) {                        // iron, in order of size
            const Face d = k.at(o.u1 - 5.2f - 5.2f * (float)i, o.v1 - 1.3f, kToFront);
            NyPart& q = k.part(d);
            crate(q.of(K::Ironwork), d, -1.3f, 1.3f, .50f, .54f, -.35f, .05f, kIron * 2, 0);
            for (float x : { -1.2f, 1.2f }) beam(q.of(K::Ironwork), d.at(x, 0, -.15f), d.at(x, .5f, -.15f), .03f, kIron * 2);
            for (int j = 0; j < 7; ++j) { const float rr = .05f + .011f * (float)j; for (float e : { -.12f, .12f }) rod(q.of(K::Metal), d.at(-1.1f + .36f * (float)j, .54f + rr, e - .18f), d.at(-1.1f + .36f * (float)j, .54f + rr, e - .10f), rr, rr, kBlack * 1.6f, 9); rod(q.of(K::Metal), d.at(-1.1f + .36f * (float)j, .54f + rr, -.30f), d.at(-1.1f + .36f * (float)j, .54f + rr, .02f), .014f, .014f, kChrome, 5); }
            k.solid(d, -1.3f, 1.3f, 0, .7f, -.35f, .05f, Surface::Metal);
            k.act(d, 0, .8f, TowerAct::Exercise, "Lift the heavy ones", 3, .8f);
        }
        const Face ring = k.at(o.u1 - 9.5f, o.v0 + 6.4f, kToFront);           // somebody is always about to be somebody
        {
            const float edge = 2.7f;
            crate(k.part(ring).of(K::SignBoard), ring, -edge - .3f, edge + .3f, 0, .55f, -edge - .3f, edge + .3f, kNavy * 2, kNoFoot);
            crate(k.part(ring).of(K::Linen), ring, -edge - .28f, edge + .28f, .55f, .58f, -edge - .28f, edge + .28f, kLinen * .85f, 0);
            for (int i = 0; i < 4; ++i) {
                const float x = i == 0 || i == 3 ? -edge : edge, d = i < 2 ? -edge : edge, nx = i == 0 || i == 1 ? edge : -edge, nd = i == 1 || i == 2 ? edge : -edge;
                rod(k.part(ring).of(K::Metal), ring.at(x, .5f, d), ring.at(x, 1.95f, d), .05f, .05f, i % 2 ? kSteel : i ? kNavy * 4 : kRed, 9);
                for (int j = 0; j < 3; ++j) rod(k.part(ring).of(K::Linen), ring.at(x, 1.05f + .32f * (float)j, d), ring.at(nx, 1.05f + .32f * (float)j, nd), .018f, .018f, j == 1 ? kLinen : j ? kNavy * 4 : kRed, 6);
            }
            k.solid(ring, -edge - .3f, edge + .3f, 0, 1.7f, -edge - .3f, edge + .3f);
            for (float x : { -1.4f, .2f, 1.6f }) shift(k.spot(ring, x, edge + .85f, x > 1 ? FolkAct::ArmsFolded : FolkAct::Box, TowerUse::Chat, x > 1 ? "trainer" : "boxer", true), 7, 21);
            dish(k.w, o.u1 - 9.5f, o.y1, o.v0 + 6.4f, 120, kBlack * 1.5f, .6f);
        }
        mirrorOn(k.w, z, 3.0f, z.len - 3.0f, .4f, 2.4f, kWalnut);
        shift(k.spot(mat, 0, 3.1f, FolkAct::OnHips, TowerUse::Work, "instructor", true), 7, 20);
        k.spots(b.big, 4.2f, 105);
    }
    barberChairs(k, k.wall(b.left, 1), 4, Vec3(.60f, .36f, .38f), "hairdresser", "Have your hair washed", 12);
    barberChairs(k, k.wall(b.right, 3), 4, kLeather * 1.5f, "barber", "Have a hot towel", 13);
    for (int o : { b.left, b.right }) {
        const Face w = k.wall(o, o == b.left ? 3 : 1);
        bench(k.w, w, 5.0f, w.len - 3.4f, kWalnut, true);
        k.spot(shifted(w, 6.2f, .3f), 0, 0, FolkAct::SitPaper, TowerUse::Wait, "waiting"); k.spot(shifted(w, 7.4f, .3f), 0, 0, FolkAct::Sit, TowerUse::Wait, "waiting");
        k.spots(o, 3.6f, 90);
    }
    const int rub = endRoom(k, r, 1, tile, "Massage"), lock = endRoom(k, r, 3, tile, "Bathers' lockers");
    {
        const Face f = k.wall(rub, 1);
        const int n = 4;
        for (int i = 0; i < n; ++i) {                        // tables with a curtain between
            const float x = f.len * ((float)i + .5f) / (float)n;
            NyPart& q = k.part(shifted(f, x));
            crate(q.of(K::Linen), f, x - .36f, x + .36f, .66f, .78f, .5f, 2.4f, kLinen, 0);
            for (float e : { -.3f, .3f }) for (float d : { .6f, 2.3f }) beam(q.of(K::Varnished), f.at(x + e, 0, d), f.at(x + e, .66f, d), .03f, kWalnut);
            k.solid(f, x - .36f, x + .36f, 0, .78f, .5f, 2.4f);
            if (i) { const Face c{ f.at(f.len * (float)i / (float)n, 0, .1f), f.n, f.r * -1.0f, 0 }; curtain(q.of(K::Velvet), c, 0, 2.6f, .15f, 2.2f, 0, .04f, .2f, Vec3(.30f, .52f, .54f), true); }
            if (i % 2) shift(k.spot(f, x + .62f, 1.3f, FolkAct::Counter, TowerUse::Work, "masseur"), 9, 20);
        }
        k.act(f, f.len * .125f, 2.85f, TowerAct::Treat, "Have your shoulders seen to", 2, .9f);
        k.spots(rub, 3, 70);
    }
    lockerRoom(k, lock, 1, Vec3(.24f, .46f, .50f));
    const Inner in = innerRooms(k, r, tile, "Showers", "Towels");
    innerDoors(k, in, "SHOWERS", "TOWELS");
    if (in.left >= 0) {
        for (int w : { 0, 2 }) { const Face f = k.wall(in.left, w); for (int i = 0; i < 5; ++i) shower(k.w, f, f.len * ((float)i + .5f) / 5.0f); }
        k.act(k.wall(in.left, 0), .5f * k.wall(in.left, 0).len, .8f, TowerAct::Bath, "Take a shower", 0, .8f);
        bench(k.w, k.at(.5f * (k.box(in.left).u0 + k.box(in.left).u1), k.cv, kToFront), -1.8f, 1.8f, kOak, false);
        k.spots(in.left, 3, 70, kDay);
    }
    if (in.right >= 0) storeRoom(k, in.right, 1, 1);
    publicHalls(k, r);
}

// ------------------------------------------------------------ the Cloud Room ---
void cloudFloor(Storey& k, const Looks& l, const Ring& r) {
    RoomLook night = look(Vec3(.07f, .10f, .22f), Ground::Carpet, Vec3(.05f, .06f, .12f), kGold, TowerZone::Public);
    night.f.dress.crown = .12f; night.f.dress.crownOut = .1f; night.f.dress.trim = kChrome * .8f; night.f.ceiling = Vec3(.05f, .07f, .15f); night.blind = Blind::Drapes; night.cloth = Vec3(.16f, .10f, .34f); night.frame = kChrome; night.ambient = .2f; night.muffle = .8f;
    RoomLook back = l.plain;
    const Three f = three(k, r, 0, night, night, "Stargazers' bar", "The Cloud Room", "Moon lounge");
    k.opening(f.big, 2, k.cu - 3.7f, k.cu - 1.1f, 2.5f, kChrome);
    const Box3 b = k.box(f.big);
    bandstand(k, k.at(b.u1 - 3.6f, .5f * (b.v0 + b.v1), kToLeft), 4.6f, 3.4f, Vec3(.20f, .12f, .36f), true);
    danceFloor(k, b.u1 - 12.6f, b.u1 - 4.4f, b.v0 + 2.6f, b.v1 - 2.6f);
    for (int i = 0; i < 6; ++i) for (int j = 0; j < 3; ++j) {
        const float u = b.u0 + 1.7f + 3.1f * (float)i, v = b.v0 + 1.7f + 3.0f * (float)j;
        if (u > b.u1 - 14.4f) continue;
        Table t; t.r = .46f; t.chairs = (i + j) % 2 ? 2 : 4; t.cloth = Vec3(.44f, .40f, .58f); t.wood = kChrome * .7f; t.who = "at the Cloud Room"; t.from = 20; t.to = 2;
        laidTable(k, k.at(u, v, kToRight), t);
    }
    // Stars in the ceiling and one cloud on the wall, lit from behind.
    NyPart& q = k.part(f.big);
    for (int i = 0; i < 110; ++i) { const float s = k.g.in(.012f, .035f), u = k.g.in(b.u0 + .3f, b.u1 - .3f), v = k.g.in(b.v0 + .3f, b.v1 - .3f); flat(k.w.h, q.glow, u - s, u + s, v - s, v + s, b.y1 - .006f, false, i % 5 ? kDay : kWarm); }
    const Face w = k.wall(f.big, 2);
    neon(k.part(w), w, k.x(f.big, 2, k.cu + 3.4f), 2.05f, .40f, "THE CLOUD ROOM", .06f, kNeonPink);
    const float x0 = k.x(f.big, 2, k.cu + 9.6f), x1 = k.x(f.big, 2, k.cu + .4f);
    BarLook c; c.stools = 7; c.taps = 2; c.body = Vec3(.14f, .10f, .30f); c.top = kChrome * .6f; c.seat = kNeonPink * .4f;
    barCounter(k.w, shifted(w, 0, 2.0f), std::min(x0, x1), std::max(x0, x1), c, "barman");
    shift(k.spot(w, .5f * (x0 + x1), 1.0f, FolkAct::Counter, TowerUse::Work, "barman"), 18, 3).table = 1.08f;
    k.act(w, .5f * (x0 + x1), 2.95f, TowerAct::Vend, "Order a Thunderhead", 15, 1.3f);
    shift(k.spot(k.at(k.cu - .7f, b.v1 - .8f, kToBack), 0, 0, FolkAct::Stand, TowerUse::Work, "head waiter"), 19, 2);
    shift(k.spot(k.at(b.u0 + 3.2f, b.v0 + 3.2f, kToRight), 0, 0, FolkAct::Tray, TowerUse::Work, "waitress"), 19, 2);
    for (int i = 0; i < 3; ++i) pendant(k.w.h, k.w.h.at(lerpf(b.u0 + 3, b.u1 - 8, (float)i / 2.0f), b.y1, .42f * (b.v0 + b.v1) + .5f), .5f, .42f, Light::Sputnik, 105);
    for (int s = 0; s < 2; ++s) {                            // the corners have the city on two sides
        const int o = s ? f.right : f.left;
        const Box3 e = k.box(o);
        const Face n = k.wall(o, 0);
        for (int i = 0; i < 4; ++i) {
            const Face a = k.at(lerpf(e.u0 + 1.6f, e.u1 - 1.6f, (float)(i % 2)), e.v0 + 4.6f + 3.2f * (float)(i / 2), i % 2 ? kToLeft : kToRight);
            armchair(k, a, s ? Vec3(.40f, .20f, .44f) : kNavy * 4);
            shift(k.spot(a, 0, 0, i % 2 ? FolkAct::SitDrink : FolkAct::SitTalk, TowerUse::Meet, "couple"), 20, 2).group = 840 + s * 2 + i / 2;
        }
        for (int i = 0; i < 2; ++i) teaTable(k, k.at(.5f * (e.u0 + e.u1), e.v0 + 4.6f + 3.2f * (float)i, kToFront), .34f, kChrome * .5f, false);
        const float x = .5f * n.len;
        rod(k.part(n).of(K::Chrome), n.at(x, 0, 1.1f), n.at(x, 1.15f, 1.1f), .07f, .04f, kChrome, 10);
        rod(k.part(n).of(K::Chrome), n.at(x, 1.16f, 1.45f), n.at(x, 1.42f, .68f), .045f, .075f, kChrome, 12);
        k.solid(n, x - .15f, x + .15f, 0, 1.3f, .85f, 1.3f, Surface::Metal);
        k.act(n, x, 1.75f, TowerAct::Telescope, s ? "Look for your own street" : "Look at the moon", 2 + s, .8f);
        downlight(k.w, .5f * (e.u0 + e.u1), e.y1, e.v0 + 3.0f, 55, Vec3(.6f, .7f, 1.0f));
        downlight(k.w, .5f * (e.u0 + e.u1), e.y1, e.v0 + 8.6f, 55, Vec3(1.0f, .6f, .8f));
    }

    // ---- behind the curtain ----
    int i = 0;
    for (const Bay& e : row(k, r, 2, 7.2f)) {
        static const char* const names[] = { "Star's dressing room", "Chorus", "Kitchen", "Private party", "Wardrobe", "Bottle store", "Office" };
        const Unit u = unitOf(k, r, e, (i & 1) != 0);
        const int kind = i++ % 7, o = u.room(0, u.wide(), 0, u.deep, kind == 3 || kind == 0 ? night : back, names[kind]);
        DoorSpec d = titled(names[kind], kind == 2 ? TowerDoorLook::Ward : TowerDoorLook::Timber);
        d.locked = kind == 5;
        k.door(o, u.way, u.A(u.gate + .15f), d);
        const float W = u.wide(), D = u.deep;
        const Face y = k.wall(o, u.yonder), h = k.wall(o, u.hither);
        const Range2 a = stretch(u, o, u.yonder, 1.4f, D - 1.2f), g = stretch(u, o, u.hither, 2.4f, D - 1.2f);
        if (kind <= 1) {                                     // a glass with bulbs for everyone who sings
            const int n = kind ? 5 : 1;
            for (int j = 0; j < n; ++j) {
                const float x = lerpf(a.a, a.b, ((float)j + .5f) / (float)n);
                dresser(k, y, x, kind ? 1.2f : 1.9f, kCream, true);
                for (float s : { -1.0f, 1.0f }) for (int z = 0; z < 4; ++z) ball(k.part(shifted(y, x)).glow, y.at(x + s * (kind ? .56f : .86f), 1.05f + .24f * (float)z, .04f), Vec3(.035f, .035f, .035f), kWarm, 3, 6);
                const Face seat_ = turnedBack(shifted(y, x, .90f));
                chair(k.part(seat_), seat_, Seat::Slat, kGold);
                shift(k.spot(seat_, 0, 0, FolkAct::Sit, TowerUse::Work, kind ? "dancer" : "singer"), 17, 20);
            }
            rail(k.w, shifted(h, 0, .36f), g.a, g.b - .6f, kind ? 24 : 12, (uint32_t)(kind * 9 + 3));
            if (!kind) { for (int j = 0; j < 3; ++j) shrub(k.w, u.at(W - .6f, 2.0f + .9f * (float)j, u.sun).o, 1.0f, .24f, kRed, Vec3(.80f, .30f, .36f)); k.act(y, .5f * (a.a + a.b) + 1.3f, .9f, TowerAct::Visit, "Tell her she was wonderful", 5, .8f); }
            k.spots(o, 3.2f, 70);
        } else if (kind == 2) {
            range(k, shifted(y, 0, .82f), a.a, std::min(a.b, a.a + 5.0f), true);
            shift(k.spot(y, a.a + 2.2f, 1.4f, FolkAct::Cook, TowerUse::Work, "cook", true), 18, 2).table = .9f;
            k.act(y, a.a + 3.6f, 1.45f, TowerAct::Cook, "Shake the pan", 13, .8f);
            buffet(k.w, shifted(h, 0, .66f), g.a, g.b, .90f, .62f, K::Brushed, kSteel, kSteel, 5);
            k.troughs(o, 3, 85);
        } else if (kind == 3) {
            const Face seat_ = u.at(.5f * W, .5f * D + .3f, u.yonder);
            Table t; t.r = .95f; t.chairs = 8; t.cloth = kLinen; t.who = "party guest"; t.from = 20; t.to = 1;
            laidTable(k, seat_, t);
            const Vec3 m = planAt(u, .5f * W, .5f * D + .3f);
            pendant(k.w.h, k.w.h.at(m.x, k.box(o).y1, m.z), .5f, .4f, Light::Rings, 120);
            k.act(h, .5f * (g.a + g.b), .8f, TowerAct::Safe, "Look behind the painting", 197, .8f);
            painting(k.w.h, h, .5f * (g.a + g.b), 1.2f, 1.2f, .8f, Picture::Discs, kChrome);
        } else if (kind == 4) {
            for (int j = 0; j < 3; ++j) rail(k.w, u.at(.5f * W, 3.4f + 2.6f * (float)j, u.sun), -.5f * W + 1.2f, .5f * W - 1.2f, 18, (uint32_t)(30 + j));
            shift(k.spot(u.at(.5f * W, 2.2f, u.sun), 0, 0, FolkAct::Shelf, TowerUse::Work, "dresser"), 17, 1);
            k.act(u.at(.5f * W, 3.4f, u.way), 0, .8f, TowerAct::Sew, "Sew the feathers back on", 5, .8f);
            k.troughs(o, 3, 70);
        } else if (kind == 5) {
            stock(k.w.h, y, a.a, a.b, .15f, 5, .38f, .34f, Goods::Bottles, kWalnut * 1.3f);
            k.solid(y, a.a, a.b, 0, 2.05f, 0, .34f);
            crates(k.w, h, g.a, .5f, 5, 4, kOak * 1.2f, 9);
            k.troughs(o, 3, 60);
        } else { OfficeLook p; p.desk = Desk::Boss; p.sofa = true; p.what = "night manager"; p.from = 17; p.to = 3; privateOffice(k, o, u.sun, u.way, p); }
    }
    for (int e_ : { 1, 3 }) {
        const int o = endRoom(k, r, e_, night, e_ == 1 ? "Quiet booths" : "Cloakroom");
        const Box3 e = k.box(o);
        if (e_ == 1) {
            for (int j = 0; j < 3; ++j) for (int s = 0; s < 2; ++s) { Table t; t.r = .40f; t.chairs = 2; t.cloth = kNavy * 4; t.wood = kChrome * .7f; t.who = "couple"; t.from = 20; t.to = 2; laidTable(k, k.at(lerpf(e.u0, e.u1, s ? .74f : .38f), e.v0 + 1.7f + 3.7f * (float)j, kToRight), t); }
        } else {
            const Face c_ = k.at(e.u1 - 2.4f, k.cv, kToRight);
            counter(k.w.h, c_, -3.4f, 3.4f, 1.0f, .5f, K::Wood, Vec3(.14f, .10f, .30f), kChrome * .6f, 6);
            for (float v : { -3.0f, 0.0f, 3.0f }) rail(k.w, k.at(e.u0 + 1.9f, k.cv + v, kToFront), -1.6f, 1.6f, 12, (uint32_t)(v + 20));
            shift(k.spot(c_, 0, -1.0f, FolkAct::Counter, TowerUse::Work, "hat check girl"), 19, 3).table = 1.0f;
            k.act(c_, 0, .75f, TowerAct::Desk, "Leave your hat", 13, .9f);
        }
        k.spots(o, 3.2f, 60);
    }
    const Inner in = innerRooms(k, r, back, "Ice and glasses", "Band's corner");
    innerDoors(k, in, "GLASSES", "BAND");
    if (in.left >= 0) pantry(k, in.left, 3, true);
    if (in.right >= 0) waitingRoom(k, in.right, 1, kLeather * 1.4f);
    publicHalls(k, r);
}
} // namespace grand
} } // namespace pm::nytower
