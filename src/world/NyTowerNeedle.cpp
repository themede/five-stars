// NyTowerNeedle.cpp - see NyTowerLofts.h. From the bolt to the catwalk: every room of the
// trade with its own tools, and the people at them from half past seven till five.
#include "NyTowerLofts.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm { namespace nytower { namespace homes {
using namespace nymesh;

namespace {
constexpr float kOn = 7.5f, kOff = 17.0f;
void shift(TowerSpot& s) { hoursOf(s, kOn, kOff); }
NyRect around(float u, float v, float hu, float hv) { return { u - hu, v - hv, u + hu, v + hv }; }

// A wall of bolts, their ends to the room.
void boltRack(Storey& k, const Face& f, float wide, int rows) {
    NyPart& q = k.part(f);
    const float h = .5f * wide;
    for (float x : { -h, h - .05f }) crate(q.of(K::Wood), f, x, x + .05f, 0, .42f * (float)rows + .12f, 0, .80f, kOak, kNoFoot);
    for (int r = 0; r <= rows; ++r) crate(q.of(K::Wood), f, -h, h, .08f + .42f * (float)r, .12f + .42f * (float)r, 0, .80f, kOak * .9f, 0);
    const int n = std::max(1, (int)((wide - .15f) / .21f));
    for (int r = 0; r < rows; ++r) for (int i = 0; i < n; ++i) for (int s = 0; s < 2; ++s) {
        if (k.g.chance(.22f)) continue;
        const float x = -h + .15f + .21f * (float)i + .02f * (float)s, y = .21f + .42f * (float)r + .17f * (float)s;
        boltOf(q, f.at(x, y, .04f), f.at(x, y, .74f + k.g.in(-.04f, .12f)), .082f, clothTone((i / 2 + r * 3 + k.n) % 10));
    }
    k.solid(f, -h, h, 0, .42f * (float)rows + .12f, 0, .80f);
}
// Rows of blocks over the whole floor, each hu by hv and `aisle` from the next.
template <class Draw> int fillWith(Fit& f, float hu, float hv, float aisleU, float aisleV, float edge, int most, Draw draw) {
    const float du = 2 * hu + aisleU, dv = 2 * hv + aisleV, w = f.b.u1 - f.b.u0 - 2 * edge, d = f.b.v1 - f.b.v0 - 2 * edge;
    const int nu = std::max(1, (int)((w + aisleU) / du)), nv = std::max(1, (int)((d + aisleV) / dv));
    int n = 0;
    for (int j = 0; j < nv; ++j) for (int i = 0; i < nu; ++i) {
        const float u = f.u(.5f) + du * ((float)i - .5f * (float)(nu - 1)), v = f.v(.5f) + dv * ((float)j - .5f * (float)(nv - 1));
        if (n >= most || !f.put(around(u, v, hu, hv))) continue;
        draw(u, v, n++);
    }
    return n;
}
// Panelling stands out of the wall; glass and shelves stand before it.
constexpr float kProud = .045f;
void pipesOver(Fit& f, float along, const Vec3& col) {
    const float y = f.b.y1 - .28f;
    if (f.longU()) pipeRun(f.k.w, { f.k.w.h.at(f.b.u0 + .1f, y, f.v(along)), f.k.w.h.at(f.b.u1 - .1f, y, f.v(along)) }, .05f, col);
    else pipeRun(f.k.w, { f.k.w.h.at(f.u(along), y, f.b.v0 + .1f), f.k.w.h.at(f.u(along), y, f.b.v1 - .1f) }, .05f, col);
}
void scraps(Fit& f, int n) {
    for (int i = 0; i < n; ++i) {
        const Face o = f.k.at(f.k.g.in(f.b.u0 + .3f, f.b.u1 - .3f), f.k.g.in(f.b.v0 + .3f, f.b.v1 - .3f), f.k.g.in(0, TWO_PI));
        block(f.k.part(o).of(K::Plaster), o.at(0, .006f + .0004f * (float)i, 0), o.r * f.k.g.in(.05f, .16f), kUp * .003f, o.n * f.k.g.in(.02f, .07f), clothTone(i / 3 + f.k.n));
    }
}
// A table of planks, legs under it.
void table(Storey& k, const Face& f, float hx, float hz, float high, const Vec3& top) {
    NyPart& q = k.part(f);
    crate(q.of(K::Wood), f, -hx, hx, high - .05f, high, -hz, hz, top, 0);
    for (float x : { -hx + .08f, hx - .08f }) for (float d : { -hz + .08f, hz - .08f }) crate(q.of(K::Wood), f, x - .035f, x + .035f, 0, high - .05f, d - .035f, d + .035f, kOak * .8f, kNoFoot);
    crate(q.of(K::Wood), f, -hx + .1f, hx - .1f, .20f, .23f, -hz + .1f, hz - .1f, kOak * .7f, 0);
    k.solid(f, -hx, hx, 0, high, -hz, hz);
}
void steam(Storey& k, const Vec3& at, uint32_t seed) {
    Dice g(seed);
    Mesh& p = k.w.h.thing(at).of(K::Plaster);
    for (int i = 0; i < 4; ++i) blob(p, at + Vec3(g.in(-.12f, .12f), .12f * (float)i, g.in(-.10f, .10f)), Vec3(.09f + .02f * (float)i, 0, 0), kUp * .07f, Vec3(0, 0, .09f + .02f * (float)i), Vec3(.72f, .74f, .76f), 4, 7);
}
}

// ------------------------------------------------------------------- cutting ---
void cuttingRoom(Fit& f) {
    Storey& k = f.k;
    const bool along = f.longU();
    const float room = along ? f.b.u1 - f.b.u0 : f.b.v1 - f.b.v0, half = clampf(.5f * (room - 2.6f), 1.2f, room > 14 ? .5f * (room - 4.2f) * .5f : 4.6f);
    const int n = fillWith(f, along ? half : .80f, along ? .80f : half, 1.15f, 1.15f, 1.0f, 8, [&](float u, float v, int i) {
        const Face s = k.at(u, v, along ? kToFront : kToRight);
        NyPart& q = k.part(s);
        table(k, s, half, .80f, .92f, kOak * 1.3f);
        const Vec3 cloth = clothTone(k.n * 3 + i * 2);
        // Forty thicknesses of the same cloth, the shapes chalked on the top one.
        const float a = -.85f * half, e = .62f * half, y = .92f + .05f + .02f * (float)(i % 3);
        crate(q.of(K::Plaster), s, a, e, .921f, y, -.62f, .62f, cloth, 0);
        for (int l = 1; l < 4; ++l) crate(q.of(K::Plaster), s, a - .004f, e + .004f, .921f + (y - .921f) * (float)l / 4.0f, .925f + (y - .921f) * (float)l / 4.0f, -.624f, .624f, cloth * 1.35f, 0);
        for (int p = 0; p < 7; ++p) {
            const float x = lerpf(a + .25f, e - .25f, ((float)p + .5f) / 7.0f), z = p & 1 ? .28f : -.26f, w = .14f + .05f * (float)(p % 3), h = .20f + .04f * (float)(p % 2);
            const Vec3 o[5] = { s.at(x - w, y + .002f, z - h), s.at(x + w, y + .002f, z - h * .8f), s.at(x + w * .7f, y + .002f, z), s.at(x + w, y + .002f, z + h), s.at(x - w * .8f, y + .002f, z + h * .9f) };
            for (int c = 0; c < 5; ++c) beam(q.of(K::Paper), o[c], o[(c + 1) % 5], .004f, kPaper);
        }
        // The rest of the bolt waits on its spindle at the end, the knife stands where he left it.
        const float r = .11f + .02f * (float)(i % 3);
        boltOf(q, s.at(.80f * half, .93f + r, -.66f), s.at(.80f * half, .93f + r, .66f), r, cloth);
        const Vec3 knife = s.at(-.35f * half, y, .30f);
        crate(q.of(K::Brushed), shifted(s, -.35f * half, .30f, y), -.06f, .06f, 0, .02f, -.10f, .10f, kSteel, 0);
        beam(q.of(K::Chrome), knife, knife + kUp * .24f, .009f, kChrome);
        rod(q.of(K::Ironwork), knife + kUp * .24f - s.r * .08f, knife + kUp * .24f + s.r * .08f, .055f, .055f, kIron * 2, 10);
        for (int m = 0; m < 2; ++m) {
            TowerSpot& w = k.spot(shifted(m ? turnedBack(s) : s, m ? -.3f * half : -.35f * half), 0, 1.10f, m ? FolkAct::Counter : FolkAct::Barber, TowerUse::Work, "cutter", true);
            w.table = y; shift(w);
        }
        if (i % 2 == 0) k.act(s, .25f * half, 1.15f, TowerAct::Sew, "Cut along the chalk line", 2, 1.0f);
        // The lead of the knife from the rail over the table.
        beam(q.of(K::Enamel), knife + kUp * .26f, s.at(-.2f * half, f.b.y1 - k.y - .05f, 0), .005f, kBlack);
    });
    if (!n) return;
    for (int i = 0; i < 3; ++i) if (const Fit::Put q = f.any(f.door() + 1 + i, 1.1f, .5f, .5f, .9f, 1.8f)) coatRail(k, shifted(q.f, 0, .25f), .5f, (uint32_t)(k.n + i));
    scraps(f, 40);
    k.troughs(f.room, 2.8f, 80, along);
}
void clothStore(Fit& f) {
    Storey& k = f.k;
    const int away = across(f.door());
    for (int i = 0; i < 4; ++i) if (const Fit::Put q = f.any(away + 1 + i, 2.3f, .82f, .75f, i < 2 ? .3f : .8f, 2.2f)) boltRack(k, q.f, 2.25f, 5);
    fillWith(f, 1.15f, .85f, 1.1f, 1.1f, 1.5f, 3, [&](float u, float v, int i) {
        const Face s = k.at(u, v, kToFront);
        boltRack(k, shifted(s, 0, .02f), 2.25f, 4);
        boltRack(k, turnedBack(shifted(s, 0, -.02f)), 2.25f, 4);
        if (i == 0) { TowerSpot& w = k.spot(s, .4f, 1.35f, FolkAct::Shelf, TowerUse::Work, "stockman", true); shift(w); }
    });
    if (const Fit::Put q = f.any(f.door(), 1.2f, .7f, .6f, .9f, .9f)) trolley(k.w, shifted(q.f, 0, .35f), kSteel, 2);
    if (const Fit::Put q = f.floor(.5f, .2f)) k.act(q.f, 0, 0, TowerAct::Sort, "Put the bolts back by their colour", 4, 1.0f);
    k.troughs(f.room, 3.2f, 65);
}

// -------------------------------------------------------------------- sewing ---
void sewingRoom(Fit& f) {
    Storey& k = f.k;
    const bool along = f.longU();
    int seat = 0;
    // Machines in pairs across a trough into which the work slides.
    const int n = fillWith(f, along ? .54f : 1.36f, along ? 1.36f : .54f, along ? .18f : .90f, along ? .90f : .18f, .92f, 26, [&](float u, float v, int i) {
        const Face mid = k.at(u, v, along ? kToFront : kToRight);
        for (int e = 0; e < 2; ++e) {
            const Face s = shifted(e ? turnedBack(mid) : mid, 0, .10f);
            const Vec3 cloth = clothTone(k.n * 5 + (i / 5) + e);
            sewingTable(k, s, cloth);
            const Face c = turnedBack(shifted(s, 0, .95f));
            chair(k.part(c), c, i % 7 == 3 ? Seat::Stool : Seat::Slat, kOak);
            if ((++seat * 7) % 10 < 8) { TowerSpot& w = k.spot(c, 0, 0, FolkAct::SitType, TowerUse::Work, "seamstress"); w.table = .76f; shift(w); }
            else if (seat % 3 == 0) k.act(s, .1f, .95f, TowerAct::Sew, "Sit down at the machine and sew", 3, .8f);
        }
        crate(k.part(mid).of(K::Wood), mid, -.52f, .52f, .50f, .72f, -.09f, .09f, kOak, 0);
        crate(k.part(mid).of(K::Plaster), mid, -.45f, .40f, .72f, .80f, -.10f, .10f, clothTone(k.n * 5 + i / 5), 0);
        const Vec3 up = mid.at(0, 1.05f, 0);                          // each pair has its cone of thread and its lamp
        beam(k.part(mid).of(K::Brushed), mid.at(0, .8f, 0), mid.at(0, 1.45f, 0), .010f, kSteel);
        beam(k.part(mid).of(K::Brushed), mid.at(-.25f, 1.45f, 0), mid.at(.25f, 1.45f, 0), .010f, kSteel);
        for (float x : { -.2f, .2f }) lathe(k.part(mid).of(K::Plaster), up + mid.r * x + kUp * .41f, { { .045f, 0 }, { .02f, .14f }, { 0, .14f } }, clothTone(i + (x > 0 ? 3 : 0)) * 1.4f, 8);
    });
    if (n) if (const Fit::Put q = f.floor(.5f, .1f, kToBack)) hoursOf(k.spot(q.f, 0, 0, FolkAct::OnHips, TowerUse::Work, "forewoman"), kOn, kOff);
    for (int i = 0; i < 3; ++i) if (const Fit::Put q = f.any(f.door() + i, 1.3f, .50f, .5f, .95f, 1.8f)) coatRail(k, shifted(q.f, 0, .25f), .6f, (uint32_t)(k.n * 3 + i));
    if (const Fit::Put q = f.any(f.door(), .8f, .08f, .4f, .8f, 2.0f)) { clockOn(k.w, q.f, 0, 2.2f, .20f); board(k.w, q.f, 0, 1.2f, .7f, .55f, false); }
    pipesOver(f, .25f, kSteel); pipesOver(f, .75f, kSteel);
    scraps(f, 30);
    k.troughs(f.room, 2.6f, 80, along);
}
void threadStore(Fit& f) {
    Storey& k = f.k;
    for (int i = 0; i < 5; ++i) if (const Fit::Put q = f.any(across(f.door()) + i, 1.6f, .32f, .7f, i < 3 ? .3f : .8f, 2.2f)) {
        NyPart& o = k.part(q.f);
        for (int r = 0; r < 7; ++r) {                                // cones by colour, shelf over shelf
            const float y = .15f + .29f * (float)r;
            bar(o.of(K::Wood), q.f, -.8f, .8f, y, y + .02f, 0, .30f, kOak, 0);
            for (int c = 0; c < 12; ++c) if ((c * 5 + r * 3 + i) % 9) lathe(o.of(K::Plaster), q.f.at(-.72f + .13f * (float)c, y + .02f, .15f), { { .05f, 0 }, { .025f, .17f }, { 0, .17f } }, clothTone(r + c / 4 + i) * 1.4f, 7);
        }
        for (float x : { -.8f, .77f }) bar(o.of(K::Wood), q.f, x, x + .03f, 0, 2.1f, 0, .30f, kOak, kNoFoot);
        k.solid(q.f, -.8f, .8f, 0, 2.1f, 0, .32f);
        if (i == 0) shift(k.spot(q.f, .3f, .75f, FolkAct::Shelf, TowerUse::Work, "stock girl", true));
        if (i == 1) k.act(q.f, 0, .75f, TowerAct::Read, "Look for the right red", 760, .8f);
    }
    if (const Fit::Put q = f.stand(.75f, .42f, .6f)) { table(k, q.f, .75f, .42f, .85f, kOak); for (int i = 0; i < 3; ++i) crate(k.part(q.f).of(K::Paper), q.f, -.65f + .45f * (float)i, -.28f + .45f * (float)i, .85f, 1.02f + .04f * (float)i, -.25f, .15f, kCard, 0); }
    if (f.area() > 40) fillWith(f, .95f, .32f, 1.2f, 1.25f, 1.3f, 8, [&](float u, float v, int i) {      // ribbon on reels, a frame of rods
        const Face s = k.at(u, v, kToFront);
        NyPart& o = k.part(s);
        for (float x : { -.92f, .92f }) { beam(o.of(K::Wood), s.at(x, 0, -.28f), s.at(x, 1.55f, 0), .022f, kOak); beam(o.of(K::Wood), s.at(x, 0, .28f), s.at(x, 1.55f, 0), .022f, kOak); }
        for (int r = 0; r < 4; ++r) {
            const float y = .45f + .34f * (float)r;
            rod(o.of(K::Brushed), s.at(-.92f, y, 0), s.at(.92f, y, 0), .010f, .010f, kSteel, 6);
            for (int c = 0; c < 13; ++c) if ((c * 3 + r + i) % 8) rod(o.of(K::Plaster), s.at(-.84f + .135f * (float)c, y, 0), s.at(-.79f + .135f * (float)c, y, 0), .11f, .11f, clothTone(c + r * 2 + i) * 1.4f, 11);
        }
        k.solid(s, -.95f, .95f, 0, 1.6f, -.28f, .28f);
    });
    k.troughs(f.room, 3.0f, 60);
}
void foreman(Fit& f) {
    Storey& k = f.k;
    if (const Fit::Put q = f.any(across(f.door()), 1.4f, 1.0f, 1.0f, .5f, .9f)) {     // his desk against the wall, his back to whoever comes in
        const Face d = turnedBack(shifted(q.f, 0, .05f));
        desk(k.w, turnedBack(d), 1.35f, Desk::Clerk, false);
        (void)d;
    }
    if (const Fit::Put q = f.any(f.door() + 1, 1.0f, .5f, .7f, .5f, 1.5f)) cabinets(k.w, q.f, -.45f, 2, kSage);
    if (const Fit::Put q = f.any(f.door() + 3, 1.2f, .06f, .6f, .5f, 2.0f)) { board(k.w, q.f, 0, 1.0f, 1.1f, .85f, true); k.act(q.f, 0, .8f, TowerAct::Read, "Read who is late with what", 761, .8f); }
    if (const Fit::Put q = f.floor(.5f, .5f, kToFront)) shift(k.spot(q.f, 0, 0, FolkAct::Call, TowerUse::Work, "foreman"));
    if (f.area() > 30) {                                             // room for the pay table, and for those who wait before it
        if (const Fit::Put q = f.stand(1.2f, .48f, 1.1f, kToFront, .5f, .75f)) {
            table(k, q.f, 1.2f, .48f, .78f, kOak);
            NyPart& o = k.part(q.f);
            for (int i = 0; i < 18; ++i) crate(o.of(K::Paper), q.f, -1.0f + .11f * (float)(i % 9), -.91f + .11f * (float)(i % 9), .78f, .79f + .012f * (float)((i * 5) % 4), i < 9 ? -.25f : .02f, i < 9 ? -.06f : .21f, kCard * 1.3f, 0);
            crate(o.of(K::Metal), q.f, .45f, .85f, .78f, .92f, -.20f, .12f, kSage, 0);
            const size_t from = k.out.spots.size();
            spotsAround(k, q.f, 1.2f, .48f, 2, false, Seat::Slat, kOak, FolkAct::SitTable, TowerUse::Work, "bookkeeper");
            for (size_t p = from; p < k.out.spots.size(); ++p) shift(k.out.spots[p]);
        }
        for (int i = 0; i < 2; ++i) if (const Fit::Put q = f.any(f.door() + 1 + 2 * i, 1.9f, .5f, .7f, .3f, .9f)) { bench(k.w, q.f, -.9f, .9f, kOak, true); hoursOf(k.spot(q.f, .3f, .28f, i ? FolkAct::Sit : FolkAct::SitPaper, TowerUse::Wait, "come about the work"), 8, 11); }
        if (const Fit::Put q = f.any(across(f.door()), 1.9f, .55f, .6f, .9f, 1.8f)) coatRail(k, shifted(q.f, 0, .27f), .85f, (uint32_t)(k.n * 5));
        if (const Fit::Put q = f.any(f.door() + 3, 1.0f, .8f, .8f, .8f, 1.3f)) crates(k.w, q.f, 0, .1f, 1, 2, kOak, (uint32_t)k.n);
        for (float t : { .2f, .85f }) if (const Fit::Put q = f.stand(.18f, .18f, .4f, kToFront, .7f, t)) dressForm(k, q.f.o, clothTone(k.n + (int)(t * 10)), 1);
        rug(k.w, f.u(.2f), f.u(.8f), f.v(.10f), f.v(.42f), k.y + .004f, kSage * .8f, kOak);
    }
    k.troughs(f.room, 2.6f, 60, f.longU());
}

// ------------------------------------------------------------------ pressing ---
void pressingRoom(Fit& f) {
    Storey& k = f.k;
    const bool along = f.longU();
    fillWith(f, along ? .70f : .48f, along ? .48f : .70f, along ? .55f : 1.35f, along ? 1.35f : .55f, 1.15f, 14, [&](float u, float v, int i) {
        const Face s = k.at(u, v, along ? kToFront : kToRight);
        NyPart& q = k.part(s);
        Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
        crate(m, s, -.28f, .28f, 0, .70f, -.30f, .22f, kSage * .9f, kNoFoot);
        const size_t from = p.verts.size();
        blob(p, s.at(0, .88f, .05f), s.r * .66f, kUp * .10f, s.n * .24f, kLinen * .9f, 6, 14);            // the buck, padded
        smooth(p, from, .3f);
        const float open = i % 3 == 0 ? .10f : .42f;                                                    // ... and the head that comes down on it
        const Vec3 h = s.at(0, 1.10f + open, .02f - .35f * open);
        const size_t top = m.verts.size();
        blob(m, h, s.r * .64f, kUp * .09f + s.n * (.12f * open), s.n * .22f - kUp * (.25f * open), kChrome * .8f, 6, 14);
        smooth(m, top, .3f);
        beam(m, s.at(0, .70f, -.38f), s.at(0, 1.35f, -.40f), .04f, kSage);
        beam(m, s.at(0, 1.35f, -.40f), h, .032f, kSage);
        rod(m, h + s.n * .22f - s.r * .2f, h + s.n * .22f + s.r * .2f, .016f, .016f, kBlack, 6);
        for (float x : { -.14f, .14f }) crate(m, s, x - .07f, x + .07f, .03f, .06f, .24f, .42f, kIron * 1.6f, 0);
        beam(m, s.at(.2f, .7f, -.38f), s.at(.2f, f.b.y1 - k.y - .25f, -.38f), .018f, kBrass);                // its steam from the ceiling
        k.solid(s, -.66f, .66f, 0, 1.0f, -.44f, .30f);
        TowerSpot& w = k.spot(s, 0, .78f, FolkAct::Counter, TowerUse::Work, "presser", true);
        w.table = .95f; shift(w);
        if (i % 3 == 0) steam(k, s.at(.1f, 1.25f, .15f), (uint32_t)(k.n + i));
        if (i == 1 || i == 5) k.act(s, .55f, .85f, TowerAct::Sew, "Press a pair of trousers", 4, .8f);
    });
    for (int i = 0; i < 4; ++i) if (const Fit::Put q = f.any(f.door() + 1 + i, 1.9f, .50f, .6f, i < 2 ? .3f : .8f, 1.8f)) coatRail(k, shifted(q.f, 0, .25f), .9f, (uint32_t)(k.n * 7 + i));
    pipesOver(f, .3f, kBrass); pipesOver(f, .7f, kBrass);
    k.troughs(f.room, 3.0f, 75, along);
}
void finishing(Fit& f) {
    Storey& k = f.k;
    // Hand work: hems and buttonholes round long tables under low lamps.
    fillWith(f, f.longU() ? 1.3f : .48f, f.longU() ? .48f : 1.3f, 1.75f, 1.75f, 1.2f, 6, [&](float u, float v, int i) {
        const Face s = k.at(u, v, f.longU() ? kToFront : kToRight);
        table(k, s, 1.3f, .48f, .75f, kOak * 1.2f);
        NyPart& q = k.part(s);
        for (int c = 0; c < 4; ++c) clothesOn(k, s, -.95f + .63f * (float)c, c & 1 ? .2f : -.2f, .76f, (uint32_t)(i * 5 + c));
        for (float x : { -.65f, .65f }) {
            beam(q.of(K::Enamel), s.at(x, 1.65f, 0), s.at(x, f.b.y1 - k.y, 0), .005f, kBlack);
            lathe(q.of(K::Metal), s.at(x, 1.50f, 0), { { .20f, 0 }, { .15f, .08f }, { .03f, .15f }, { 0, .15f } }, kBottle * 2, 12);
            globe(k.w, u + (f.longU() ? x : 0), k.y + 1.62f, v + (f.longU() ? 0 : x), .05f, x > 0 ? 45.0f : 0.0f, .02f);
        }
        const size_t from = k.out.spots.size();
        spotsAround(k, s, 1.3f, .48f, 3, false, Seat::Slat, kOak, FolkAct::SitTable, TowerUse::Work, "finisher");
        for (size_t p = from; p < k.out.spots.size(); ++p) shift(k.out.spots[p]);
        if (i == 0) k.act(s, 1.55f, .3f, TowerAct::Sew, "Sew on a button by hand", 5, 1.0f);
    });
    for (int i = 0; i < 3; ++i) if (const Fit::Put q = f.any(f.door() + 1 + i, 1.5f, .50f, .5f, .8f, 1.8f)) coatRail(k, shifted(q.f, 0, .25f), .7f, (uint32_t)(k.n + 11 * i));
}
void packing(Fit& f) {
    Storey& k = f.k;
    if (const Fit::Put q = f.stand(1.5f, .6f, .85f, f.longU() ? kToFront : kToRight)) {
        table(k, q.f, 1.5f, .6f, .90f, kOak);
        NyPart& o = k.part(q.f);
        rod(o.of(K::Paper), q.f.at(-1.35f, 1.08f, -.5f), q.f.at(-1.35f, 1.08f, .5f), .13f, .13f, kCard * 1.3f, 12);        // brown paper by the mile
        crate(o.of(K::Paper), q.f, -1.3f, -.3f, .901f, .904f, -.5f, .5f, kCard * 1.3f, 0);
        for (int i = 0; i < 3; ++i) crate(o.of(K::Plaster), q.f, -.1f + .5f * (float)i, .33f + .5f * (float)i, .90f, 1.02f, -.35f, .25f, i & 1 ? kPaper : kLinen, 0);
        for (int i = 0; i < 2; ++i) { TowerSpot& s = k.spot(i ? turnedBack(q.f) : q.f, .3f, .98f, FolkAct::Counter, TowerUse::Work, "packer", true); s.table = .9f; shift(s); }
        k.act(q.f, -.7f, 1.0f, TowerAct::Sort, "Pack the dresses for the shops", 5, .9f);
    }
    for (int i = 0; i < 4; ++i) if (const Fit::Put q = f.any(f.door() + 1 + i, 2.0f, .85f, .7f, .3f, 1.8f)) parcels(k.w, q.f, -.95f, .95f, .75f, 1.6f, (uint32_t)(k.n * 3 + i));
    if (f.area() > 60) for (int i = 0; i < 6; ++i) if (const Fit::Put q = f.stand(.62f, .52f, .85f, kToFront, .15f + .35f * (float)(i % 3), i < 3 ? .22f : .80f)) {      // on pallets, roped, for the evening van
        NyPart& o = k.part(q.f);
        for (float d : { -.42f, 0.0f, .42f }) crate(o.of(K::Wood), q.f, -.60f, .60f, 0, .10f, d - .05f, d + .05f, kOak * .8f, kNoFoot);
        const int high = 2 + (i * 5 + k.n) % 3;
        for (int y = 0; y < high; ++y) for (int c = 0; c < 2; ++c) { const float t = .03f * (float)((y + c + i) % 2); crate(o.of(K::Paper), q.f, -.56f + .57f * (float)c + t, -.03f + .57f * (float)c + t, .10f + .36f * (float)y, .45f + .36f * (float)y, -.46f, .44f, kCard * (1.0f + .12f * (float)((y * 2 + c + i) % 3)), 0); }
        k.solid(q.f, -.60f, .60f, 0, .10f + .36f * (float)high, -.48f, .48f);
        if (i == 1) shift(k.spot(q.f, 0, .92f, FolkAct::Bags, TowerUse::Work, "packer", true));
    }
    k.troughs(f.room, 3.0f, 65);
}

// ----------------------------------------------------------------- trimmings ---
namespace {
// Little drawers to the ceiling, on each a sample of what is in it.
void drawersWall(Storey& k, const Face& f, float wide) {
    NyPart& q = k.part(f);
    const float h = .5f * wide;
    const int n = std::max(2, (int)(wide / .20f)), rows = 13;
    crate(q.of(K::Varnished), f, -h, h, 0, 2.30f, 0, .34f, kWalnut * 1.4f, kNoFoot);
    for (int r = 0; r < rows; ++r) for (int i = 0; i < n; ++i) {
        const float a = -h + wide * (float)i / (float)n, w = wide / (float)n, y = .12f + .163f * (float)r;
        bar(q.of(K::Wood), f, a + .008f, a + w - .008f, y, y + .150f, .34f, .352f, kOak * (1.0f + .1f * (float)((i * 3 + r) % 4)), 0);
        block(q.of(K::Bronze), f.at(a + .5f * w, y + .075f, .357f), f.r * .018f, kUp * .018f, f.n * .006f, (r * 7 + i * 3) % 5 ? clothTone(r + i) * 1.4f : kBrass);
    }
    k.solid(f, -h, h, 0, 2.3f, 0, .36f);
}
}
void trimmingsShop(Fit& f) {
    Storey& k = f.k;
    const int away = across(f.door());
    // Counters with glass over ribbons, drawers behind: one asks, a clerk climbs.
    for (int i = 0; i < 2; ++i) if (const Fit::Put q = f.any(away + 1 + 2 * i, 3.2f, 1.75f, 1.1f, .4f, 2.3f)) {
        drawersWall(k, q.f, 3.1f);
        counter(k.w.h, shifted(q.f, 0, 1.70f), -1.55f, 1.55f, .98f, .55f, K::Varnished, kWalnut * 1.6f, kMarble, 4);
        NyPart& o = k.part(q.f);
        for (int r = 0; r < 14; ++r) rod(o.of(K::Plaster), q.f.at(-1.3f + .12f * (float)r, 1.04f, 1.32f), q.f.at(-1.25f + .12f * (float)r, 1.04f, 1.32f), .055f, .055f, clothTone(r) * 1.4f, 10);
        till(o, shifted(q.f, 1.2f, 1.42f), 0, .98f, 0);
        for (float x : { -.8f, .6f }) { TowerSpot& s = k.spot(q.f, x, .78f, FolkAct::Till, TowerUse::Work, "trimmings clerk"); s.table = .98f; hoursOf(s, 8.5f, 17.5f); }
        k.spot(q.f, -.4f, 2.20f, FolkAct::Counter, TowerUse::Wait, "dressmaker", true).table = .98f;
        k.act(q.f, .4f, 2.25f, TowerAct::Vend, i ? "Buy a yard of ribbon" : "Buy a card of buttons", 17 + i, 1.0f);
    }
    for (int i = 0; i < 4; ++i) if (const Fit::Put q = f.any(f.door() + i, 1.8f, .38f, .8f, i & 1 ? .15f : .85f, 2.3f)) drawersWall(k, q.f, 1.75f);
    for (float x : { .3f, .7f }) if (const Fit::Put q = f.stand(.60f, .42f, .80f, kToFront, x, .5f)) {        // feathers, flowers, fringes on a stand
        table(k, q.f, .60f, .42f, .88f, kWalnut * 1.6f);
        NyPart& o = k.part(q.f);
        for (int i = 0; i < 9; ++i) { const float a = 2.1f * (float)i; const Vec3 c = q.f.at(-.35f + .35f * (float)(i % 3), .88f, -.22f + .22f * (float)(i / 3)); lathe(o.of(K::Metal), c, { { .04f, 0 }, { .05f, .12f }, { 0, .11f } }, kSteel, 7); for (int j = 0; j < 3; ++j) blob(o.of(K::Plaster), c + Vec3(.05f * std::sin(a + 2 * (float)j), .28f + .03f * (float)j, .05f * std::cos(a + 2 * (float)j)), Vec3(.028f, 0, 0), kUp * .13f, Vec3(0, 0, .028f), clothTone(i + j) * 1.4f, 4, 5); }
        k.spot(q.f, 0, .85f, FolkAct::Gaze, TowerUse::Gaze, "milliner", true);
    }
    for (int i = 0; i < 4; ++i) if (const Fit::Put q = f.stand(1.0f, .50f, .80f, kToFront, i & 1 ? .80f : .16f, i < 2 ? .25f : .78f)) {      // lace and braid, wound on cards, to be pulled about
        table(k, q.f, 1.0f, .50f, .82f, kWalnut * 1.6f);
        NyPart& o = k.part(q.f);
        for (int r = 0; r < 10; ++r) {
            const float x = -.80f + .40f * (float)(r % 5), d = r < 5 ? -.22f : .22f;
            block(o.of(K::Paper), q.f.at(x, .93f, d), q.f.r * .13f, kUp * .10f + q.f.n * .03f, q.f.n * .012f, kPaper);
            block(o.of(K::Plaster), q.f.at(x, .93f, d), q.f.r * .09f, kUp * .075f + q.f.n * .022f, q.f.n * .022f, clothTone(r + i) * 1.4f);
        }
        if (i & 1) k.spot(q.f, .3f, .92f, FolkAct::Gaze, TowerUse::Gaze, "dressmaker", true);
    }
    k.spots(f.room, 2.8f, 60);
}
void buttonStore(Fit& f) {
    Storey& k = f.k;
    fillWith(f, f.longU() ? .42f : 1.4f, f.longU() ? 1.4f : .42f, 1.05f, 1.05f, 1.1f, 8, [&](float u, float v, int i) {
        const Face s = k.at(u, v, f.longU() ? kToRight : kToFront);
        drawersWall(k, shifted(s, 0, .01f), 2.75f);
        drawersWall(k, turnedBack(shifted(s, 0, -.01f)), 2.75f);
        if (i % 2 == 0) shift(k.spot(s, .5f * (float)(i % 3), .85f, FolkAct::Shelf, TowerUse::Work, "order picker", true));
        if (i == 1) k.act(s, -.5f, .85f, TowerAct::Sort, "Fill an order: twelve gross, horn, brown", 6, .9f);
    });
    if (const Fit::Put q = f.any(f.door() + 1, 1.5f, .7f, .8f, .5f, .9f)) { const Face s = shifted(q.f, 0, .37f); table(k, s, .75f, .34f, .85f, kOak); gauge(k.part(s), shifted(s, .4f, -.1f, 1.0f), 0, .10f, .12f, .12f); }
    k.troughs(f.room, 3.0f, 65);
}

// --------------------------------------------------------------------- furs ---
namespace {
// Pelts made up: thick, brown, and too warm to look at.
void furRail(Storey& k, const Face& f, float half, int n, int tone) {
    NyPart& q = k.part(f);
    Mesh& p = q.of(K::Plaster);
    rod(q.of(K::Chrome), f.at(-half, 1.78f, 0), f.at(half, 1.78f, 0), .018f, .018f, kChrome, 7);
    for (float x : { -half, half }) { rod(q.of(K::Chrome), f.at(x, 0, 0), f.at(x, 1.78f, 0), .018f, .018f, kChrome, 7); beam(q.of(K::Chrome), f.at(x, .03f, -.25f), f.at(x, .03f, .25f), .02f, kChrome); }
    static const Vec3 fur[6] = { { .16f, .09f, .05f }, { .30f, .20f, .12f }, { .42f, .40f, .38f }, { .07f, .06f, .06f }, { .40f, .22f, .09f }, { .58f, .54f, .48f } };
    for (int i = 0; i < n; ++i) {
        const float x = lerpf(-half + .14f, half - .14f, n > 1 ? (float)i / (float)(n - 1) : .5f), len = .78f + .12f * (float)((i * 3 + tone) % 4);
        const Vec3 c = fur[(i / 2 + tone) % 6];
        const size_t from = p.verts.size();
        const Vec3 cut[5] = { { .090f, 1.68f - len, .27f }, { .082f, 1.68f - .5f * len, .235f }, { .080f, 1.42f, .22f }, { .075f, 1.58f, .20f }, { .03f, 1.67f, .07f } };       // half thick, how high, half wide
        for (int a = 0; a < 4; ++a) for (int j = 0; j < 10; ++j) {
            const auto at = [&](int s, int e) { const float t = TWO_PI * (float)e / 10.0f; return f.at(x + cut[s].x * std::cos(t), cut[s].y, cut[s].z * std::sin(t)); };
            const float m = TWO_PI * ((float)j + .5f) / 10.0f;
            facing(p, f.r * std::cos(m) + f.n * std::sin(m), at(a, j), at(a, j + 1), at(a + 1, j + 1), at(a + 1, j), c);
        }
        for (float e : { -1.0f, 1.0f }) rod(p, f.at(x, 1.55f, .18f * e), f.at(x, 1.02f, .31f * e), .070f, .062f, c * 1.1f, 7);
        blob(p, f.at(x, 1.58f, .04f), f.r * .10f, kUp * .09f, f.n * .20f, c * 1.35f, 4, 8);
        smooth(p, from, .3f);
        beam(q.of(K::Chrome), f.at(x, 1.78f, 0), f.at(x, 1.62f, 0), .006f, kChrome);
    }
    k.solid(f, -half, half, 0, 1.7f, -.25f, .25f);
}
}
void furSalon(Fit& f) {
    Storey& k = f.k;
    const int away = across(f.door());
    for (int i = 0; i < 3; ++i) if (const Fit::Put q = f.any(away + 1 + i, 2.0f, .60f, .9f, i < 2 ? .4f : .8f, 1.9f)) furRail(k, shifted(q.f, 0, .32f), .95f, 9, k.n + i);
    if (const Fit::Put q = f.any(away + 1, 2.0f, .20f, 1.2f, .8f, 2.2f)) {
        for (float x : { -.62f, 0.0f, .62f }) mirrorOn(k.w, shifted(q.f, x, kProud), -.29f, .29f, .15f, 2.10f, kGold);
        crate(k.part(q.f).of(K::Moulded), q.f, -.6f, .6f, 0, .14f, .6f, 1.3f, kNavy * 1.6f, kNoFoot);
        k.act(q.f, .0f, 1.5f, TowerAct::Read, "See yourself in sable", 762, .9f);
        hoursOf(k.spot(q.f, .8f, 1.45f, FolkAct::Stand, TowerUse::Wait, "customer", true), 11, 16);
    }
    for (int i = 0; i < 2; ++i) if (const Fit::Put q = f.any(f.door() + i, 2.0f, .95f, .6f, .3f, .9f)) { const Face s = shifted(q.f, 0, .48f); sofa(k.w, s, 1.9f, i ? kLeather : Vec3(.40f, .30f, .20f)); hoursOf(k.spot(s, i ? .4f : -.4f, .10f, i ? FolkAct::SitPaper : FolkAct::SitCrossed, TowerUse::Wait, i ? "customer's husband" : "customer"), 11, 16); }
    for (float x : { .35f, .7f, .15f, .88f }) if (const Fit::Put q = f.stand(.34f, .34f, .6f, kToFront, x, x > .3f && x < .8f ? .4f : .75f)) mannequin(k, q.f.o, kToFront + x, x < .5f ? Vec3(.16f, .09f, .05f) : Vec3(.42f, .40f, .38f), 0);
    if (const Fit::Put q = f.floor(.5f, .5f)) hoursOf(k.spot(q.f, 0, 0, FolkAct::Pockets, TowerUse::Work, "furrier"), 9, 18);
    rug(k.w, f.u(.25f), f.u(.75f), f.v(.25f), f.v(.75f), k.y + .004f, kLeather * 1.2f, kGold * .8f);
    pendant(k.w.h, k.w.h.at(f.u(.5f), f.b.y1, f.v(.5f)), .6f, .45f, Light::Tiers, 90);
    k.spots(f.room, 3.0f, 45);
}
void furWorkshop(Fit& f) {
    Storey& k = f.k;
    fillWith(f, f.longU() ? 1.2f : .55f, f.longU() ? .55f : 1.2f, 1.2f, 1.2f, 1.15f, 5, [&](float u, float v, int i) {
        const Face s = k.at(u, v, f.longU() ? kToFront : kToRight);
        table(k, s, 1.2f, .55f, .88f, kOak);
        Mesh& p = k.part(s).of(K::Plaster);
        for (int c = 0; c < 6; ++c) {                                 // skins nailed out flat, tails and all
            const Vec3 o = s.at(-.95f + .38f * (float)c, .895f, c & 1 ? .08f : -.04f);
            blob(p, o, s.r * .12f, kUp * .02f, s.n * .30f, Vec3(.26f, .16f, .09f) * (1.0f + .25f * (float)((c + i) % 3)), 4, 9);
            blob(p, o + s.n * .36f, s.r * .03f, kUp * .02f, s.n * .10f, Vec3(.12f, .08f, .05f), 4, 6);
        }
        for (int m = 0; m < 2; ++m) { TowerSpot& w = k.spot(m ? turnedBack(s) : s, -.3f, .93f, FolkAct::Counter, TowerUse::Work, "furrier's hand", true); w.table = .88f; shift(w); }
        if (i == 0) k.act(s, .6f, .98f, TowerAct::Sew, "Stitch two skins together", 6, .9f);
    });
    for (int i = 0; i < 2; ++i) if (const Fit::Put q = f.any(f.door() + 1 + i, 1.08f, .56f, .95f, .8f, .9f)) { sewingTable(k, q.f, Vec3(.22f, .14f, .08f)); const Face c = turnedBack(shifted(q.f, 0, .92f)); chair(k.part(c), c, Seat::Stool, kOak); TowerSpot& s = k.spot(c, 0, 0, FolkAct::SitType, TowerUse::Work, "seamstress"); s.table = .76f; shift(s); }
    for (int i = 0; i < 2; ++i) if (const Fit::Put q = f.any(f.door() + 2 + i, 1.5f, .1f, .5f, .2f, 2.2f)) for (int s = 0; s < 5; ++s) {
        const float x = -.6f + .3f * (float)s;
        blob(k.part(q.f).of(K::Plaster), q.f.at(x, 1.45f, .05f), q.f.r * .09f, kUp * .40f, q.f.n * .035f, Vec3(.34f, .22f, .12f) * (1.0f + .3f * (float)((s + i) % 3 - 1)), 6, 8);
    }
    k.troughs(f.room, 2.8f, 70, f.longU());
}
// Four degrees, summer and winter. Other people's coats, and worth the storey.
void coldVault(Fit& f) {
    Storey& k = f.k;
    fillWith(f, f.longU() ? 1.3f : .28f, f.longU() ? .28f : 1.3f, .95f, .95f, 1.05f, 9, [&](float u, float v, int i) { furRail(k, k.at(u, v, f.longU() ? kToFront : kToRight), 1.25f, 12, k.n + i); });
    if (const Fit::Put q = f.any(across(f.door()), 1.6f, .45f, .7f, .5f, 2.4f)) {
        Mesh& m = k.part(q.f).of(K::Metal);
        crate(m, q.f, -.8f, .8f, 1.85f, 2.55f, 0, .42f, kSteel, 0);
        for (int i = 0; i < 12; ++i) crate(m, q.f, -.74f + .125f * (float)i, -.71f + .125f * (float)i, 1.92f, 2.48f, .42f, .44f, kSteel * .5f, 0);
        gauge(k.part(q.f), shifted(q.f, 1.0f), 0, 1.6f, .02f, .10f);
        k.act(q.f, 0, .8f, TowerAct::Safe, "Open the drawer with the claim tickets", 3, .9f);
    }
    // Its door, a hand thick, stands with a wheel on it beside the way in.
    const Face d = k.wall(f.room, f.door());
    const float x = d.len > 3.0f ? .75f * d.len : .5f * d.len;
    if (d.len > 3.0f) { Mesh& m = k.part(shifted(d, x)).of(K::Metal); bar(m, d, x - .55f, x + .55f, .05f, 2.2f, 0, .12f, kSteel * .9f, 0); for (int i = 0; i < 5; ++i) { const float a = TWO_PI * (float)i / 5.0f; beam(m, d.at(x, 1.15f, .20f), d.at(x + .22f * std::sin(a), 1.15f + .22f * std::cos(a), .20f), .014f, kBrass); } rod(m, d.at(x, 1.15f, .12f), d.at(x, 1.15f, .22f), .04f, .04f, kBrass, 9); }
    for (float t : { .25f, .75f }) globe(k.w, f.longU() ? f.u(t) : f.u(.5f), f.b.y1, f.longU() ? f.v(.5f) : f.v(t), .12f, 0, .12f), k.lamp(f.longU() ? f.u(t) : f.u(.5f), 2.5f, f.longU() ? f.v(.5f) : f.v(t), 55, 7, Vec3(.62f, .80f, 1.0f));
}

// --------------------------------------------------------------------- hats ---
namespace {
Vec3 feltTone(int i) { static const Vec3 c[6] = { { .16f, .15f, .14f }, { .30f, .22f, .13f }, { .42f, .38f, .30f }, { .10f, .14f, .20f }, { .34f, .08f, .07f }, { .20f, .26f, .20f } }; return c[((i % 6) + 6) % 6]; }
void hatAt(Mesh& p, const Vec3& foot, int kind, const Vec3& c) {
    if (kind % 3 == 0) lathe(p, foot, { { .17f, .02f }, { .175f, .03f }, { .10f, .02f }, { .098f, .035f }, { .085f, .13f }, { .06f, .14f }, { 0, .115f } }, c, 14);
    else if (kind % 3 == 1) lathe(p, foot, { { .20f, 0 }, { .205f, .012f }, { .10f, .03f }, { .10f, .09f }, { .06f, .13f }, { 0, .14f } }, c, 14);
    else lathe(p, foot, { { .12f, 0 }, { .125f, .05f }, { .09f, .10f }, { 0, .115f } }, c, 14);
}
}
void hatBlocking(Fit& f) {
    Storey& k = f.k;
    fillWith(f, f.longU() ? 1.3f : .50f, f.longU() ? .50f : 1.3f, 1.2f, 1.2f, 1.2f, 6, [&](float u, float v, int i) {
        const Face s = k.at(u, v, f.longU() ? kToFront : kToRight);
        table(k, s, 1.3f, .50f, .85f, kOak);
        NyPart& q = k.part(s);
        for (int c = 0; c < 5; ++c) {                                  // wooden heads, felt pulled over every other one
            const Vec3 o = s.at(-1.05f + .52f * (float)c, .85f, c & 1 ? .18f : -.15f);
            lathe(q.of(K::Wood), o, { { .09f, 0 }, { .05f, .03f }, { .05f, .09f }, { .095f, .10f }, { .098f, .17f }, { .07f, .23f }, { 0, .245f } }, kOak * 1.3f, 14);
            if ((c + i) & 1) hatAt(q.of(K::Plaster), o + kUp * .125f, i, feltTone(i + c));
        }
        lathe(q.of(K::Bronze), s.at(.1f, .85f, .30f), { { .11f, 0 }, { .12f, .12f }, { .07f, .18f }, { .02f, .20f }, { 0, .20f } }, kBrass, 12);      // the kettle
        beam(q.of(K::Bronze), s.at(.2f, .97f, .30f), s.at(.34f, 1.08f, .30f), .014f, kBrass);
        steam(k, s.at(.40f, 1.12f, .30f), (uint32_t)(k.n * 3 + i));
        for (int m = 0; m < 2; ++m) { TowerSpot& w = k.spot(m ? turnedBack(s) : s, m ? .5f : -.5f, .9f, FolkAct::Counter, TowerUse::Work, "hatter", true); w.table = .85f; shift(w); }
        if (i == 0) k.act(s, .3f, .95f, TowerAct::Sew, "Pull the felt over the block", 7, .9f);
    });
    for (int i = 0; i < 4; ++i) if (const Fit::Put q = f.any(f.door() + 1 + i, 1.9f, .36f, .6f, i < 2 ? .3f : .8f, 2.2f)) {
        NyPart& o = k.part(q.f);
        for (int r = 0; r < 6; ++r) {                                  // the blocks: every head there is
            const float y = .20f + .34f * (float)r;
            bar(o.of(K::Wood), q.f, -.95f, .95f, y, y + .025f, 0, .34f, kOak * .8f, 0);
            for (int c = 0; c < 7; ++c) if ((r + c * 3 + i) % 6) lathe(o.of(K::Wood), q.f.at(-.80f + .265f * (float)c, y + .025f, .17f), { { .08f, 0 }, { .098f, .08f }, { .075f, .16f + .01f * (float)(c % 3) }, { 0, .185f + .01f * (float)(c % 3) } }, kOak * (1.0f + .12f * (float)((r * 2 + c) % 4)), 10);
        }
        for (float x : { -.95f, .92f }) bar(o.of(K::Wood), q.f, x, x + .03f, 0, 2.2f, 0, .34f, kOak * .8f, kNoFoot);
        k.solid(q.f, -.95f, .95f, 0, 2.2f, 0, .36f);
    }
    pipesOver(f, .5f, kBrass);
    k.troughs(f.room, 2.8f, 75, f.longU());
}
void hatTrimming(Fit& f) {
    Storey& k = f.k;
    for (int i = 0; i < 3; ++i) if (const Fit::Put q = f.stand(.95f, .95f, .55f, kToFront, .2f + .3f * (float)i, .5f)) {
        roundTable(k.part(q.f), q.f.o, .60f, kOak * 1.3f, false);
        k.solid(q.f, -.5f, .5f, 0, .76f, -.5f, .5f);
        for (int c = 0; c < 4; ++c) {
            const float a = HALF_PI * (float)c + .4f;
            const Vec3 d = q.f.r * std::sin(a) + q.f.n * std::cos(a);
            const Face s{ q.f.o + d * .86f, cross(d, kUp) * -1.0f, -d, 0 };
            chair(k.part(s), s, Seat::Slat, kOak);
            TowerSpot& w = k.spot(s, 0, 0, FolkAct::SitTable, TowerUse::Work, "milliner"); w.table = .76f; shift(w);
            hatAt(k.part(q.f).of(K::Plaster), q.f.o + d * .36f + kUp * .765f, c + i, clothTone(c + i * 2) * 1.2f);
            blob(k.part(q.f).of(K::Plaster), q.f.o + d * .36f + kUp * .84f + s.r * .12f, s.r * .03f, kUp * .07f, s.n * .03f, clothTone(c + 5) * 1.5f, 4, 6);
        }
        if (i == 0) k.act(q.f, .75f, .75f, TowerAct::Sew, "Sew a feather to a hat", 8, .9f);
    }
    for (int i = 0; i < 3; ++i) if (const Fit::Put q = f.any(f.door() + 1 + i, 1.7f, .42f, .6f, .3f, 2.0f)) { stock(k.w.h, shifted(q.f, 0, kProud), -.85f, .85f, .3f, 5, .34f, .38f, Goods::Hats, kOak); k.solid(q.f, -.85f, .85f, 0, 2.0f, 0, .40f); }
    k.spots(f.room, 2.4f, 60);
}
void hatShop(Fit& f) {
    Storey& k = f.k;
    const int away = across(f.door());
    if (const Fit::Put q = f.any(away, 3.0f, 1.7f, 1.0f, .5f, 1.9f)) {
        stock(k.w.h, shifted(q.f, 0, kProud), -1.45f, 1.45f, .3f, 5, .36f, .40f, Goods::Hats, kWalnut * 1.5f);
        counter(k.w.h, shifted(q.f, 0, 1.66f), -1.45f, 1.45f, .96f, .55f, K::Varnished, kWalnut * 1.6f, kMarble, 4);
        for (int i = 0; i < 4; ++i) { const Vec3 o = q.f.at(-1.0f + .5f * (float)i, .96f, 1.38f); lathe(k.part(q.f).of(K::Bronze), o, { { .07f, 0 }, { .012f, .02f }, { .012f, .26f }, { .06f, .28f }, { 0, .33f } }, kBrass, 9); hatAt(k.part(q.f).of(K::Plaster), o + kUp * .25f, i, feltTone(i)); }
        k.solid(q.f, -1.45f, 1.45f, 0, 2.1f, 0, .42f);
        TowerSpot& s = k.spot(q.f, .3f, .80f, FolkAct::Till, TowerUse::Work, "hat salesman"); s.table = .96f; hoursOf(s, 9, 18);
        k.act(q.f, -.4f, 2.2f, TowerAct::Vend, "Try on a hat, and buy it", 19, 1.0f);
        k.spot(q.f, .7f, 2.15f, FolkAct::Counter, TowerUse::Wait, "customer", true).table = .96f;
    }
    if (const Fit::Put q = f.any(f.door() + 1, .9f, .1f, .8f, .4f, 2.0f)) mirrorOn(k.w, shifted(q.f, 0, kProud), -.4f, .4f, .3f, 1.95f, kGold);
    for (int i = 0; i < 4; ++i) if (const Fit::Put q = f.any(f.door() + 1 + i, 1.7f, .42f, .7f, .8f, 2.0f)) { stock(k.w.h, shifted(q.f, 0, kProud), -.85f, .85f, .3f, 5, .36f, .38f, Goods::Hats, kWalnut * 1.5f); k.solid(q.f, -.85f, .85f, 0, 2.1f, 0, .40f); }
    if (const Fit::Put q = f.stand(.45f, .45f, .6f)) { const Face s = q.f; chair(k.part(s), s, Seat::Club, kLeather * 1.3f); k.solid(s, -.38f, .38f, 0, .45f, -.36f, .36f); TowerSpot& w = k.spot(s, 0, .08f, FolkAct::Sit, TowerUse::Wait, "customer"); f.reach(w.pos); }
    k.spots(f.room, 2.6f, 60);
}

// ----------------------------------------------------------------- patterns ---
void patternRoom(Fit& f) {
    Storey& k = f.k;
    for (int i = 0; i < 4; ++i) if (const Fit::Put q = f.any(f.door() + 1 + i, 2.2f, .60f, .7f, i < 2 ? .3f : .8f, 2.0f)) {
        const Face s = shifted(q.f, 0, .30f);
        NyPart& o = k.part(s);
        rod(o.of(K::Brushed), s.at(-1.05f, 1.85f, 0), s.at(1.05f, 1.85f, 0), .018f, .018f, kSteel, 7);
        for (float x : { -1.05f, 1.05f }) { beam(o.of(K::Brushed), s.at(x, 0, -.25f), s.at(x, 1.85f, 0), .018f, kSteel); beam(o.of(K::Brushed), s.at(x, 0, .25f), s.at(x, 1.85f, 0), .018f, kSteel); }
        for (int c = 0; c < 22; ++c) {                                 // cards by the hundred, a hole in each, on hooks
            const float x = -.95f + .09f * (float)c, h = .30f + .10f * (float)((c * 7) % 4), w = .16f + .03f * (float)((c * 5) % 3);
            block(o.of(K::Paper), s.at(x, 1.72f - h, .02f), s.r * .004f, kUp * h, s.n * w, c % 5 ? kCard * 1.3f : kPaper);
            beam(o.of(K::Brushed), s.at(x, 1.86f, .02f), s.at(x, 1.72f, .02f), .004f, kSteel);
        }
        k.solid(s, -1.05f, 1.05f, 0, 1.8f, -.25f, .25f);
        if (i == 0) shift(k.spot(q.f, .2f, .95f, FolkAct::Shelf, TowerUse::Work, "pattern maker", true));
    }
    fillWith(f, f.longU() ? 1.3f : .60f, f.longU() ? .60f : 1.3f, 1.15f, 1.15f, 1.2f, 5, [&](float u, float v, int i) {
        const Face s = k.at(u, v, f.longU() ? kToFront : kToRight);
        table(k, s, 1.3f, .60f, .92f, kOak * 1.3f);
        Mesh& p = k.part(s).of(K::Plaster);
        crate(p, s, -1.2f, .9f, .921f, .924f, -.5f, .5f, kPaper, 0);
        for (int c = 0; c < 4; ++c) {                                  // a sleeve, half a back, a collar
            const Vec3 o = s.at(-.85f + .5f * (float)c, .927f, c & 1 ? .15f : -.12f);
            block(p, o, s.r * (.10f + .03f * (float)(c % 3)), s.n * (.26f - .05f * (float)(c % 2)), kUp * .001f, kCard * 1.4f);
            blob(p, o + s.n * .22f, s.r * .11f, kUp * .002f, s.n * .10f, kCard * 1.4f, 4, 10);
        }
        beam(k.part(s).of(K::Wood), s.at(.2f, .93f, -.45f), s.at(1.1f, .93f, .1f), .012f, kOak * 1.4f);
        TowerSpot& w = k.spot(s, -.3f, .98f, FolkAct::Counter, TowerUse::Work, "pattern maker", true); w.table = .92f; shift(w);
        if (i == 0) k.act(s, .6f, 1.0f, TowerAct::Sew, "Trace a sleeve onto card", 9, .9f);
    });
    for (float x : { .15f, .5f, .85f }) if (const Fit::Put q = f.stand(.18f, .18f, .35f, kToFront, x, .15f)) dressForm(k, q.f.o, clothTone(k.n + (int)(x * 10)), x > .4f ? 1 : 0);
    k.troughs(f.room, 2.8f, 75, f.longU());
}
void draughting(Fit& f) {
    Storey& k = f.k;
    fillWith(f, .70f, .85f, .75f, .75f, 1.1f, 8, [&](float u, float v, int i) {
        const Face s = k.at(u, v + .28f, kToFront);
        NyPart& q = k.part(s);
        const Vec3 up = normalize(kUp * .55f - s.n * .84f);
        block(q.of(K::Wood), s.at(0, 1.02f, -.05f), s.r * .62f, up * .42f, normalize(cross(s.r, up)) * .015f, kOak * 1.3f);
        block(q.of(K::Paper), s.at(0, 1.02f, -.05f) + normalize(cross(s.r, up)) * (cross(s.r, up).y > 0 ? .018f : -.018f), s.r * .50f, up * .33f, normalize(cross(s.r, up)) * .001f, kPaper);
        for (float x : { -.5f, .5f }) { beam(q.of(K::Wood), s.at(x, 0, -.35f), s.at(x, .92f, .05f), .022f, kOak); beam(q.of(K::Wood), s.at(x, 0, .22f), s.at(x, 1.15f, -.25f), .022f, kOak); }
        k.solid(s, -.6f, .6f, 0, 1.1f, -.40f, .28f);
        const Face c = turnedBack(shifted(s, 0, -.80f));
        (void)c;
        TowerSpot& w = k.spot(s, .0f, .52f, FolkAct::Counter, TowerUse::Work, "dress designer", true); w.table = 1.0f; f.reach(w.pos); shift(w);
        deskLamp(q, s.at(.48f, 1.22f, -.30f), s.r * -1.0f, clothTone(i));
    });
    if (const Fit::Put q = f.any(across(f.door()), 2.0f, .06f, .5f, .5f, 2.1f)) {
        board(k.w, q.f, 0, .95f, 1.9f, 1.1f, false);
        k.act(q.f, 0, .85f, TowerAct::Read, "Look over next winter's drawings", 763, 1.0f);
    }
    k.troughs(f.room, 2.8f, 75, f.longU());
}

// ------------------------------------------------------------------ showing ---
void showroom(Fit& f) {
    Storey& k = f.k;
    const Box3& b = f.b;
    const bool along = f.longU();
    const float mid = along ? f.v(.5f) : f.u(.5f), len = along ? b.u1 - b.u0 : b.v1 - b.v0, half = .5f * len - 2.2f;
    const Face s = along ? k.at(f.u(.5f), mid, kToFront) : k.at(mid, f.v(.5f), kToRight);
    // The walk: a hand high, white, lamps along its edges.
    if (half > 1.5f && f.put(along ? around(f.u(.5f), mid, half, .62f) : around(mid, f.v(.5f), .62f, half))) {
        NyPart& q = k.part(s);
        crate(q.of(K::Wood), s, -half, half, 0, .20f, -.62f, .62f, kLinen, kNoFoot);
        crate(q.of(K::GoldLeaf), s, -half - .01f, half + .01f, .16f, .205f, -.63f, .63f, kGold, 0);
        crate(q.of(K::Paper), s, -half + .05f, half - .05f, .205f, .212f, -.52f, .52f, kPaper, 0);
        for (float e : { -1.0f, 1.0f }) for (float x = -half + .3f; x < half; x += .75f) ball(q.glow, s.at(x, .235f, .58f * e), Vec3(.028f, .028f, .028f), Vec3(1.0f, .82f, .55f), 4, 7);
        k.solid(s, -half, half, 0, .20f, -.62f, .62f);
        static const FolkAct pose[3] = { FolkAct::OnHips, FolkAct::Stand, FolkAct::Gaze };
        for (int i = 0; i < 3; ++i) { TowerSpot& w = k.spot(shifted(s, half * (-.6f + .6f * (float)i)), 0, 0, pose[i], TowerUse::Work, "model"); w.pos.y += .21f; hoursOf(w, 14, 16); }
        k.act(shifted(s, half + .6f), 0, 0, TowerAct::Exercise, "Walk the length of the catwalk", 9, 1.0f);
        // Little gold chairs on both sides, a card on every one that is empty.
        int n = 0;
        for (float e : { -1.0f, 1.0f }) for (float row_ : { 1.15f, 1.95f }) for (float x = -half + .4f; x < half - .2f; x += .62f) {
            const Vec3 p = k.t.inPlan(s.at(x, 0, row_ * e));
            if (!f.free(around(p.x, p.z, .24f, .24f)) || !f.put(around(p.x, p.z, .01f, .01f))) continue;
            const Face c{ s.at(x, 0, row_ * e), s.r * e, s.n * -e, 0 };
            chair(k.part(c), c, Seat::Slat, kGold);
            if ((++n * 5) % 7 < 4) { TowerSpot& w = k.spot(c, 0, 0, n % 3 ? FolkAct::SitCrossed : FolkAct::SitBook, TowerUse::Meet, n % 4 ? "buyer" : "fashion editor"); w.group = 91; hoursOf(w, 14, 16); }
            else crate(k.part(c).of(K::Paper), c, -.08f, .08f, .475f, .480f, -.05f, .07f, kPaper, 0);
        }
    }
    const int end = along ? 1 : 2;
    const Face d = k.wall(f.room, end);
    curtain(k.part(shifted(d, .5f * d.len)).of(K::Velvet), d, .5f * d.len - 1.3f, .5f * d.len + 1.3f, .02f, 2.75f, .10f, .07f, .20f, kRed * .8f, true);
    signOver(k.w, d, .5f * d.len, 2.78f, .16f, k.n % 2 ? "SPRING" : "EVENING", kNavy, kGold * 1.5f);
    for (int i = 0; i < 5; ++i) if (const Fit::Put q = f.any(i, .7f, .7f, .3f, i & 1 ? .06f : .94f, .8f)) mannequin(k, q.f.at(0, 0, .35f), std::atan2(q.f.n.x, q.f.n.z), clothTone(k.n + i * 3), i % 3);
    for (int i = 0; i < 6; ++i) {
        const float t = ((float)i + .5f) / 6.0f;
        spotlight(k.w, along ? k.w.h.at(f.u(t), b.y1 - .15f, f.v(.12f)) : k.w.h.at(f.u(.12f), b.y1 - .15f, f.v(t)), s.at((t - .5f) * len, .2f, 0), Vec3(1.0f, .92f, .78f), .8f);
    }
    k.lamp(f.u(.3f), 2.7f, f.v(.5f), 110, 9, Vec3(1.0f, .90f, .74f)); k.lamp(f.u(.7f), 2.7f, f.v(.5f), 110, 9, Vec3(1.0f, .90f, .74f));
    k.spots(f.room, 4.2f, 35);
}
void fittingRoom(Fit& f) {
    Storey& k = f.k;
    const int away = across(f.door());
    if (const Fit::Put q = f.any(away, 2.0f, 1.5f, .9f, .5f, 2.2f)) {             // three glasses, a step, a dress full of pins
        for (float x : { -.65f, 0.0f, .65f }) mirrorOn(k.w, shifted(q.f, x, kProud), -.31f, .31f, .1f, 2.15f, kGold);
        const Vec3 o = q.f.at(0, 0, 1.0f);
        rod(k.part(q.f).of(K::Moulded), o, o + kUp * .03f, .50f, .50f, kNavy * 1.8f, 20);
        TowerSpot& m = k.spot(shifted(q.f, 0, 1.0f), 0, 0, FolkAct::Stand, TowerUse::Work, "model", true); f.reach(m.pos); hoursOf(m, 10, 13);
        TowerSpot& s = k.spot(q.f, .55f, 1.72f, FolkAct::Kneel, TowerUse::Work, "dress fitter", true); hoursOf(s, 10, 13);
        k.act(q.f, -.5f, 1.8f, TowerAct::Sew, "Pin up the hem", 10, .9f);
    }
    for (int i = 0; i < 4; ++i) if (const Fit::Put q = f.any(f.door() + 1 + i, 1.6f, .55f, .7f, i < 2 ? .25f : .8f, 1.8f)) coatRail(k, shifted(q.f, 0, .27f), .75f, (uint32_t)(k.n * 9 + i));
    if (const Fit::Put q = f.any(f.door() + 3, 2.0f, .5f, 1.0f, .6f, .9f)) {      // powder and lamps round the glass
        NyPart& o = k.part(q.f);
        crate(o.of(K::SignBoard), q.f, -1.0f, 1.0f, .72f, .76f, 0, .45f, kWhitewash, 0);
        for (float x : { -.95f, .95f }) crate(o.of(K::SignBoard), q.f, x - .03f, x + .03f, 0, .72f, .03f, .42f, kWhitewash, kNoFoot);
        for (float x : { -.5f, .5f }) {
            mirrorOn(k.w, shifted(q.f, x, kProud), -.32f, .32f, .95f, 1.65f, kWhitewash);
            bulbs(o.glow, q.f.at(x - .32f, 1.72f, .05f), q.f.at(x + .32f, 1.72f, .05f), 5, .028f, Vec3(1.0f, .85f, .6f));
            const Face c = turnedBack(shifted(q.f, x, .80f));
            chair(k.part(c), c, Seat::Stool, kRed);
            TowerSpot& s = k.spot(c, 0, 0, FolkAct::SitTable, TowerUse::Wait, "model"); s.table = .76f; hoursOf(s, 9.5f, 14);
        }
        k.solid(q.f, -1.0f, 1.0f, 0, .76f, 0, .45f);
    }
    if (const Fit::Put q = f.stand(.18f, .18f, .4f, kToFront, .3f, .5f)) dressForm(k, q.f.o, clothTone(k.n), 2);
    k.spots(f.room, 2.2f, 60);
}
void sampleRoom(Fit& f) {
    Storey& k = f.k;
    fillWith(f, f.longU() ? .30f : 1.25f, f.longU() ? 1.25f : .30f, 1.0f, 1.0f, 1.15f, 8, [&](float u, float v, int i) {
        const Face s = k.at(u, v, f.longU() ? kToRight : kToFront);
        coatRail(k, s, 1.2f, (uint32_t)(k.n * 13 + i));
        if (i == 0) shift(k.spot(s, .3f, .75f, FolkAct::Shelf, TowerUse::Work, "stock girl", true));
        if (i == 1) hoursOf(k.spot(s, -.3f, .8f, FolkAct::Gaze, TowerUse::Wait, "buyer", true), 10, 16);
    });
    if (const Fit::Put q = f.any(f.door() + 1, 1.5f, 1.95f, .9f, .8f, .9f, .6f)) reception(k, shifted(q.f, 0, 1.90f), 1.4f, kWalnut * 1.5f, kMarble, "Ask for the price list", "saleswoman");
    k.spots(f.room, 2.8f, 60);
}

// ----------------------------------------------------------------- the union ---
void unionHall(Fit& f) {
    Storey& k = f.k;
    const Box3& b = f.b;
    const int end = f.longU() ? 3 : 0;
    const Face w = k.wall(f.room, end);
    const float mid = .5f * w.len;
    // A platform, a table with a pitcher, a banner; rows of chairs that have heard it before.
    const float half = std::min(2.4f, mid - 1.0f);
    const Vec3 o = k.t.inPlan(w.at(mid, 0, .9f));
    if (f.put(f.longU() ? around(o.x, o.z, .9f, half) : around(o.x, o.z, half, .9f))) {
        const Face p = shifted(w, mid);
        crate(k.part(shifted(p, 0, .9f)).of(K::Wood), p, -half, half, 0, .20f, 0, 1.8f, kOak, kNoFoot);
        k.solid(p, -half, half, 0, .20f, 0, 1.8f);
        const Face t = shifted(p, 0, 1.15f, .20f);
        desk(k.w, turnedBack(shifted(t, 0, .0f)), 1.8f, Desk::Clerk, false);
        signOver(k.w, w, mid, 2.35f, .20f, "NEEDLE WORKERS TOGETHER", kRed * .8f, kPaper);
        for (float e : { -1.0f, 1.0f }) { rod(k.part(p).of(K::Wood), p.at(e * (half - .25f), .2f, .25f), p.at(e * (half - .25f), 2.5f, .25f), .018f, .018f, kOak, 7); curtain(k.part(p).of(K::Plaster), p, e * (half - .25f) + .02f, e * (half - .25f) + .5f, 1.5f, 2.4f, .25f, .05f, .22f, e < 0 ? kRed : kNavy * 2, true); }
        TowerSpot& s = k.spot(shifted(w, mid + half - .5f, 1.35f), 0, 0, FolkAct::Talk, TowerUse::Work, "union speaker"); s.pos.y += .20f; hoursOf(s, 17.5f, 19.5f);
        k.act(w, mid, 2.35f, TowerAct::Read, "Read the strike resolution", 764, 1.0f);
    }
    const Face hall = f.longU() ? k.at(b.u0, f.v(.5f), kToRight) : k.at(f.u(.5f), b.v0, kToBack);
    const float deep = f.longU() ? b.u1 - b.u0 : b.v1 - b.v0, wide = f.longU() ? b.v1 - b.v0 : b.u1 - b.u0;
    int n = 0;
    for (float d = 3.6f; d < deep - 1.1f; d += 1.0f) for (float x = -.5f * wide + 1.1f; x < .5f * wide - 1.0f; x += .60f) {
        if (std::fabs(x) < .50f) continue;
        const Vec3 p = k.t.inPlan(hall.at(x, 0, d));
        if (!f.free(around(p.x, p.z, .24f, .24f)) || !f.put(around(p.x, p.z, .01f, .01f))) continue;
        const Face c = turnedBack(shifted(hall, x, d));
        chair(k.part(c), c, Seat::Slat, kOak * .9f);
        if ((++n * 7) % 10 < 5) { TowerSpot& s = k.spot(c, 0, 0, n % 5 ? FolkAct::Sit : FolkAct::SitTalk, TowerUse::Meet, n % 2 ? "seamstress" : "cutter"); s.group = 92; hoursOf(s, 17.5f, 19.5f); }
    }
    for (int i = 0; i < 4; ++i) if (const Fit::Put q = f.any(f.door() + i, .8f, .06f, .3f, i & 1 ? .2f : .8f, 2.0f)) bill(k.w, q.f, 0, 1.1f, .6f, .85f, (uint32_t)(k.n + i * 3));
    k.troughs(f.room, 3.4f, 75, f.longU());
}
void unionOffice(Fit& f) {
    Storey& k = f.k;
    fillWith(f, .75f, .95f, .9f, .7f, 1.0f, 4, [&](float u, float v, int i) {
        const Face d = k.at(u, v - .70f, kToFront);
        desk(k.w, d, 1.4f, Desk::Clerk, false);
        const Face c = shifted(d, 0, -1.32f);
        deskChair(k.w, c, kLeather);
        TowerSpot& s = k.spot(c, 0, 0, i & 1 ? FolkAct::SitType : FolkAct::SitPhone, TowerUse::Work, i ? "union clerk" : "union organizer");
        s.table = .76f; s.seat = .48f;
        if (!f.reach(s.pos)) k.out.spots.pop_back(); else hoursOf(s, 9, 18);
    });
    for (int i = 0; i < 2; ++i) if (const Fit::Put q = f.any(across(f.door()) + i, 1.4f, .5f, .7f, .9f, 1.5f)) cabinets(k.w, q.f, -.65f, 3, kSage * .9f);
    if (const Fit::Put q = f.any(f.door() + 3, 1.0f, .5f, .8f, .5f, 1.4f)) { crates(k.w, q.f, 0, .25f, 1, 1, kOak, 5); k.act(q.f, 0, .85f, TowerAct::Write, "Write a leaflet for the shops", 2, .8f); }
    k.troughs(f.room, 3.0f, 70);
}
void duesWindow(Fit& f) {
    Storey& k = f.k;
    if (const Fit::Put q = f.any(across(f.door()), 3.0f, 1.9f, 1.2f, .5f, 2.4f)) {
        guichet(k.w, shifted(q.f, 0, 1.85f), -1.45f, 1.45f, 2, kWalnut * 1.5f, kBrass, kMarble);
        for (float x : { -.72f, .72f }) { TowerSpot& s = k.spot(q.f, x, .85f, FolkAct::Till, TowerUse::Work, "dues clerk"); hoursOf(s, 9, 18); }
        for (int i = 0; i < 3; ++i) hoursOf(k.spot(q.f, -.72f, 2.35f + .62f * (float)i, i ? FolkAct::Wait : FolkAct::Counter, TowerUse::Wait, i & 1 ? "cutter" : "seamstress", true), 12, 13);
        k.act(q.f, .72f, 2.35f, TowerAct::Desk, "Ask what the union pays a cutter", 1, 1.0f);
    }
    for (int i = 0; i < 2; ++i) if (const Fit::Put q = f.any(f.door() + 1 + 2 * i, 2.0f, .5f, .7f, .4f, .9f)) { bench(k.w, q.f, -.95f, .95f, kOak, true); hoursOf(k.spot(q.f, .3f, .28f, i ? FolkAct::SitPaper : FolkAct::SitDoze, TowerUse::Wait, "out of work"), 9, 16); }
    k.troughs(f.room, 3.0f, 70);
}

// -------------------------------------------------------------------- dance ---
void danceStudio(Fit& f) {
    Storey& k = f.k;
    const int in = f.door();
    // Glass the length of the inner wall, a barre before it; the floor stays empty.
    const Face m = k.wall(f.room, in);
    for (float x = .35f; x < m.len - 1.2f; x += 1.2f) {
        const Vec3 a = k.t.inPlan(m.at(x + .1f, 0, .05f)), c = k.t.inPlan(m.at(x + 1.1f, 0, .3f));
        if (!f.free({ std::min(a.x, c.x), std::min(a.z, c.z), std::max(a.x, c.x), std::max(a.z, c.z) })) continue;
        mirrorOn(k.w, shifted(m, 0, kProud), x, x + 1.18f, .12f, 2.30f, kChrome);
        rod(k.part(shifted(m, x + .6f)).of(K::Wood), m.at(x, 1.02f, .22f), m.at(x + 1.2f, 1.02f, .22f), .022f, .022f, kOak * 1.3f, 8);
        beam(k.part(shifted(m, x + .6f)).of(K::Bronze), m.at(x + .6f, 1.02f, 0), m.at(x + .6f, 1.02f, .22f), .012f, kBrass);
        f.keep({ std::min(a.x, c.x), std::min(a.z, c.z), std::max(a.x, c.x), std::max(a.z, c.z) });
    }
    k.act(m, .5f * m.len + .9f, .85f, TowerAct::Exercise, "Stretch at the barre", 10, 1.2f);
    if (const Fit::Put q = f.any(in + 1, 1.7f, 1.45f, .3f, .9f, 1.3f)) {
        const Face s = turnedBack(shifted(q.f, 0, .66f));
        piano(k.w, s, false);
        TowerSpot& p = k.spot(s, 0, -.46f, FolkAct::SitType, TowerUse::Work, "accompanist"); p.seat = .52f; p.table = .74f; f.reach(p.pos); hoursOf(p, 10, 19);
        k.act(s, .0f, -1.05f, TowerAct::Piano, "Play for the class", 4, .9f);
    }
    int n = 0;
    for (float v = f.b.v0 + 1.6f; v < f.b.v1 - 1.2f; v += 1.7f) for (float u = f.b.u0 + 1.5f; u < f.b.u1 - 1.2f; u += 1.8f) {
        if (n >= 12 || !f.free(around(u, v, .3f, .3f))) continue;
        hoursOf(k.spot(k.at(u, v, in == 2 ? kToBack : kToFront), 0, 0, n % 4 == 3 ? FolkAct::Stretch : FolkAct::Dance, TowerUse::Work, "dancer"), n & 1 ? 10.0f : 16.0f, n & 1 ? 13.0f : 19.0f);
        ++n;
    }
    if (const Fit::Put q = f.floor(.5f, in == 2 ? .85f : .15f, in == 2 ? kToFront : kToBack)) hoursOf(k.spot(q.f, 0, 0, FolkAct::Clap, TowerUse::Work, "dancing master"), 10, 19);
    if (const Fit::Put q = f.any(in + 3, 2.2f, .45f, .5f, .5f, .9f)) { bench(k.w, q.f, -1.05f, 1.05f, kOak, false); clothesOn(k, q.f, .7f, .22f, .46f, 3); hoursOf(k.spot(q.f, -.4f, .26f, FolkAct::Sit, TowerUse::Wait, "dancer"), 13, 16); }
    k.troughs(f.room, 3.4f, 80, f.longU());
}
void smallStudio(Fit& f) {
    Storey& k = f.k;
    if (const Fit::Put q = f.any(f.door() + 1, 1.14f, .46f, .6f, .5f, .8f)) { gramophone(k, q.f, kOak); k.act(q.f, 0, .8f, TowerAct::Exercise, "Learn the steps from the record", 11, .9f); }
    for (int i = 0; i < 6; ++i) {                                     // footprints on the floor: one, two, three
        const Face s = k.at(f.u(.5f) - .8f + .32f * (float)i, f.v(.5f) + .25f * std::sin(1.4f * (float)i), .4f * (float)i);
        for (float e : { -.12f, .12f }) block(k.part(s).of(K::Moulded), s.at(e, .005f, 0), s.r * .045f, kUp * .002f, s.n * .13f, e < 0 ? kBlack : kRed);
    }
    for (int i = 0; i < 3; ++i) if (const Fit::Put q = f.floor(.25f + .25f * (float)i, .5f, HALF_PI * (float)i)) { hoursOf(k.spot(shifted(q.f, 0, -.2f), 0, 0, FolkAct::Dance, TowerUse::Work, i & 1 ? "clerk learning to dance" : "dancing partner"), 18, 21); }
    for (int i = 0; i < 6; ++i) if (const Fit::Put q = f.any(f.door() + i, .5f, .52f, .3f, .15f * (float)i, .9f)) { const Face c = shifted(q.f, 0, .26f); chair(k.part(c), c, Seat::Slat, kGold); if (i & 1) hoursOf(k.spot(c, 0, 0, FolkAct::SitCrossed, TowerUse::Wait, "waiting to be asked"), 18, 21); }
    stringLights(k.w, k.w.h.at(f.b.u0 + .1f, f.b.y1 - .25f, f.b.v0 + .1f), k.w.h.at(f.b.u1 - .1f, f.b.y1 - .25f, f.b.v1 - .1f), .3f, 18, kNeonGold);
    k.spots(f.room, 2.8f, 50);
}
void changingRoom(Fit& f) {
    Storey& k = f.k;
    if (const Fit::Put q = f.any(across(f.door()), 2.1f, .5f, .8f, .4f, 1.9f)) lockers(k.w, q.f, -.95f, 5, kMint);
    if (const Fit::Put q = f.any(f.door() + 1, 2.0f, .45f, .6f, .5f, .9f)) { bench(k.w, q.f, -.95f, .95f, kOak, false); clothesOn(k, q.f, -.6f, .22f, .46f, 7); hoursOf(k.spot(q.f, .4f, .26f, FolkAct::Sit, TowerUse::Work, "dancer"), 9.5f, 10); }
    if (const Fit::Put q = f.any(f.door() + 3, .56f, .47f, .7f, .5f, 1.8f)) { basin(k.w, q.f, 0, true); k.act(q.f, 0, .84f, TowerAct::Wash, "Wash your face", 0, .6f); }
    if (const Fit::Put q = f.any(f.door() + 3, .5f, .66f, .5f, .9f, .9f)) toilet(k.w, q.f, 0);
    k.troughs(f.room, 2.8f, 60, f.longU());
}

// ------------------------------------------------------------- nobody at all ---
void vacant(Fit& f) {
    Storey& k = f.k;
    NyPart& q = k.part(f.room);
    // Where the machines were: bolt holes, pale squares, one belt nobody took.
    for (float v = f.b.v0 + 1.4f; v < f.b.v1 - 1.0f; v += 1.9f) for (float u = f.b.u0 + 1.2f; u < f.b.u1 - 1.0f; u += 1.7f) {
        if (k.g.chance(.35f)) continue;
        flat(k.w.h, q.of(K::Plaster), u - .5f, u + .5f, v - .28f, v + .28f, k.y + .003f, true, kOak * 1.25f);
        for (float a : { -.44f, .44f }) for (float b : { -.22f, .22f }) flat(k.w.h, q.of(K::Moulded), u + a - .02f, u + a + .02f, v + b - .02f, v + b + .02f, k.y + .005f, true, kBlack);
    }
    for (int i = 0; i < 26; ++i) {
        const Face o = k.at(k.g.in(f.b.u0 + .3f, f.b.u1 - .3f), k.g.in(f.b.v0 + .3f, f.b.v1 - .3f), k.g.in(0, TWO_PI));
        if (i % 4) block(k.part(o).of(K::Plaster), o.at(0, .008f + .0003f * (float)i, 0), o.r * .12f, kUp * .002f, o.n * .16f, i % 3 ? kPaper * .8f : kCard); else rod(k.part(o).of(K::Wood), o.at(-.03f, .025f, 0), o.at(.03f, .025f, 0), .025f, .025f, kOak, 7);
    }
    if (const Fit::Put p = f.any(f.door() + 1, 1.1f, .56f, .9f, .8f, .9f)) { sewingTable(k, p.f, kCard * .7f); k.act(p.f, .3f, .95f, TowerAct::Sew, "Try the machine they left behind", 11, .8f); }
    if (const Fit::Put p = f.any(across(f.door()), 1.7f, .10f, .4f, .5f, 1.9f)) { board(k.w, p.f, 0, 1.2f, 1.5f, .9f, false); written(k.part(p.f).of(K::Enamel), p.f, 0, 1.55f, .22f, 1.4f, "TO LET", .06f, kRed); k.act(p.f, 0, .85f, TowerAct::Read, "Read the notice to let", 765, 1.0f); }
    if (const Fit::Put p = f.any(f.door() + 3, 1.0f, .8f, .5f, .9f, .9f)) crates(k.w, p.f, 0, .1f, 1, 2, kOak, (uint32_t)k.n);
    if (const Fit::Put p = f.any(f.door() + 2, 1.9f, .8f, .5f, .06f, .5f)) {      // somebody sleeps here
        block(k.part(p.f).of(K::Paper), p.f.at(0, .06f, .4f), p.f.r * .85f, kUp * .05f, p.f.n * .34f, kCard * .8f);
        block(k.part(p.f).of(K::Plaster), p.f.at(.2f, .13f, .4f), p.f.r * .60f, kUp * .03f, p.f.n * .33f, kSage * .8f);
        bottleAt(k.part(p.f).of(K::Metal), p.f.at(-.95f, 0, .3f), .27f, kBottle);
        if (const Fit::Put s = f.floor(.8f, .5f)) hoursOf(k.spot(s.f, 0, 0, FolkAct::Lean, TowerUse::Gaze, "somebody with nowhere to go"), 22, 6);
    }
    for (float t : { .2f, .5f, .8f }) globe(k.w, f.longU() ? f.u(t) : f.u(.5f), f.b.y1 - .4f, f.longU() ? f.v(.5f) : f.v(t), .07f, t == .5f ? 0.0f : 45.0f, .03f);
}

// ------------------------------------------------------------------- pieces ---
void coatRail(Storey& k, const Face& f, float half, uint32_t seed) { rail(k.w, f, -half, half, std::max(4, (int)(2 * half / .13f)), seed); }

void mannequin(Storey& k, const Vec3& foot, float turn, const Vec3& cloth, int kind) {
    const Vec3 n(std::sin(turn), 0, std::cos(turn)), r = cross(kUp, n);
    NyPart& q = k.w.h.thing(foot);
    Mesh &p = q.of(K::Plaster), &m = q.of(K::Metal);
    const Vec3 skin(.60f, .50f, .42f);
    lathe(m, foot, { { .20f, 0 }, { .19f, .02f }, { 0, .025f } }, kSteel, 16);
    const size_t from = p.verts.size();
    auto ring = [&](float y, float a, float b, float lean) { return Vec3(a, y, b + lean * 0.0f); };
    // Skirt or trousers, trunk, shoulders: sections joined from the hem up.
    const Vec3 gown[7] = { ring(.06f, .30f, .26f, 0), ring(.45f, .24f, .20f, 0), ring(.86f, .175f, .13f, 0), ring(1.02f, .125f, .095f, 0), ring(1.24f, .165f, .115f, 0), ring(1.38f, .19f, .095f, 0), ring(1.46f, .06f, .055f, 0) };
    const Vec3 coat[7] = { ring(.42f, .235f, .18f, 0), ring(.70f, .215f, .165f, 0), ring(.92f, .195f, .15f, 0), ring(1.06f, .175f, .13f, 0), ring(1.24f, .195f, .135f, 0), ring(1.40f, .215f, .11f, 0), ring(1.48f, .075f, .07f, 0) };
    const Vec3* s = kind == 1 ? gown : coat;
    constexpr int seg = 16;
    for (int i = 0; i < 6; ++i) for (int j = 0; j < seg; ++j) {
        auto at = [&](int a, int b) { const float t = TWO_PI * (float)b / (float)seg, fold = kind == 1 && a < 3 ? 1.0f + .07f * (b & 1 ? 1.0f : -1.0f) * (1 - .4f * (float)a) : 1.0f; return foot + r * (s[a].x * fold * std::cos(t)) + n * (s[a].z * fold * std::sin(t)) + kUp * s[a].y; };
        const float mid = TWO_PI * ((float)j + .5f) / (float)seg;
        facing(p, r * std::cos(mid) + n * std::sin(mid), at(i, j), at(i, j + 1), at(i + 1, j + 1), at(i + 1, j), cloth);
    }
    for (float e : { -1.0f, 1.0f }) {                                 // arms a little away from the sides, one bent
        const Vec3 a = foot + kUp * 1.37f + r * (.19f * e), b = a + r * (.09f * e) - kUp * .27f + n * .02f, c = b + n * (e > 0 ? .16f : .04f) - kUp * (e > 0 ? .10f : .24f);
        rod(p, a, b, .052f, .043f, kind == 1 ? skin : cloth, 8); rod(p, b, c, .043f, .030f, kind == 1 ? skin : cloth, 8);
        ball(p, c + (c - b) * .16f, Vec3(.034f, .05f, .034f), skin, 5, 7);
        if (kind != 1) rod(p, foot + kUp * .03f + r * (.085f * e), foot + kUp * .60f + r * (.09f * e), .048f, .075f, kind == 2 ? cloth * .9f : skin, 9);
    }
    rod(p, foot + kUp * 1.42f, foot + kUp * 1.56f, .05f, .045f, skin, 9);
    blob(p, foot + kUp * 1.67f, r * .075f, kUp * .115f, n * .095f, skin, 7, 11);
    smooth(p, from, .35f);
    if (kind != 1) for (int i = 0; i < 3; ++i) ball(m, foot + kUp * (1.02f + .13f * (float)i) + n * (.137f - .004f * (float)i), Vec3(.012f, .012f, .012f), kGold, 4, 6);
    if (kind == 0) lathe(p, foot + kUp * 1.74f, { { .13f, 0 }, { .135f, .01f }, { .08f, .02f }, { .07f, .09f }, { 0, .10f } }, cloth * .7f, 12);
    k.w.s.out.solid(foot + kUp * .85f, Vec3(.20f, .85f, .20f), Surface::Default);
}

} } } // namespace pm::nytower::homes
