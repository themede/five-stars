// NyTowerOrchard.cpp - Orchard Court: five to eight small flats a storey for those who
// work in the other towers. Every door has somebody else behind it, and on some storeys
// something is going on: a party, a burst pipe, a tape across a door.
#include "NyTowerFlat.h"
#include <cmath>
#include <cstdio>

namespace pm { namespace nytower { namespace homes {
using namespace nymesh;
using namespace towercore;

namespace {
enum Use { Commons = 1, Families, Small, Students, Party, Taped, Elders, Burst };
enum class Who { Family, Couple, Nurse, Student, Tailor, Elder, Musician, Bachelor, ToLet, Robbed, Crime, Party, Wet };

void plansOf(const TowerAt&, std::vector<TowerStoreyPlan>& all) {
    const int last = (int)all.size() - 2;
    static const int turn[6] = { Small, Families, Students, Families, Elders, Small };
    for (int i = 1; i <= last; ++i) {
        TowerStoreyPlan& p = all[(size_t)i];
        p.zone = TowerZone::Public;
        p.use = i == 1 ? Commons : i < 5 ? Families : i == 6 ? Taped : i == 10 ? Party : i == 14 ? Burst : turn[i % 6];
        if (p.use == Commons) std::snprintf(p.tenant, sizeof p.tenant, "TENANTS' HALL  NURSERY");
        else if (p.use == Burst) std::snprintf(p.tenant, sizeof p.tenant, "APARTMENTS %dA-%dH  NO WATER", i + 1, i + 1);
        else std::snprintf(p.tenant, sizeof p.tenant, "APARTMENTS %dA-%dH", i + 1, i + 1);
    }
}

struct Looks { RoomLook hall, lobby, stair, plain; };
Looks looks(const Storey& k) {
    static const Vec3 paint[4] = { { .50f, .53f, .42f }, { .56f, .47f, .36f }, { .44f, .50f, .52f }, { .56f, .51f, .38f } };
    const Vec3 wall = paint[(k.n / 3) & 3];
    Looks l;
    l.hall = look(wall, Ground::Checks, Vec3(.40f, .37f, .30f), Vec3(.24f, .10f, .07f), TowerZone::Public);
    l.hall.f.grain = .35f; l.hall.f.dress.dado = 1.2f; l.hall.f.dress.dadoSkin = K::Plaster; l.hall.f.dress.dadoCol = wall * .62f;
    l.lobby = l.hall;
    l.stair = look(kInstitute, Ground::Plain, kSlate, kSlate); l.stair.f.dress.dadoCol = wall * .55f;
    l.plain = look(kInstitute * .9f, Ground::Plain, kConcrete, kConcrete); l.plain.zone = TowerZone::Staff;
    return l;
}

// ---------------------------------------------------------------- households ---
Taste tasteOf(Storey& k, Who who) {
    static const Vec3 walls[6] = { { .58f, .52f, .40f }, { .46f, .52f, .48f }, { .60f, .46f, .38f }, { .50f, .50f, .56f }, { .62f, .58f, .48f }, { .52f, .56f, .40f } };
    static const Vec3 cloth[6] = { { .30f, .10f, .07f }, { .14f, .22f, .26f }, { .34f, .26f, .10f }, { .16f, .24f, .13f }, { .26f, .15f, .22f }, { .32f, .28f, .22f } };
    Taste t;
    const int a = k.g.n(6), c = k.g.n(6);
    t.room = look(walls[a], Ground::Boards, kOak * 1.05f, kOak * .75f, TowerZone::Private);
    t.room.f.grain = .10f; t.room.blind = k.g.chance(.6f) ? Blind::Net : Blind::Roller; t.room.cloth = t.room.blind == Blind::Net ? kLinen : walls[(a + 2) % 6] * .9f;
    t.room.frame = kWhitewash; t.room.muffle = .8f;
    t.hall = t.room; t.hall.f.dress.wall = walls[a] * .92f;
    t.wet = look(kCream * .95f, Ground::Checks, Vec3(.52f, .50f, .44f), k.g.chance(.5f) ? Vec3(.12f, .22f, .20f) : Vec3(.30f, .08f, .06f), TowerZone::Private);
    t.wet.f.grain = .3f; t.wet.blind = Blind::Roller; t.wet.cloth = kLinen; t.wet.frame = kWhitewash;
    t.bath = look(kTileWhite * .92f, Ground::Checks, kTileWhite * .85f, kSlate * 2.0f, TowerZone::Private);
    t.bath.f.grain = .2f; t.bath.f.dress.dado = 1.35f; t.bath.f.dress.dadoSkin = K::Stone; t.bath.f.dress.dadoCol = k.g.chance(.5f) ? kMint * .9f : kTileWhite;
    t.bath.blind = Blind::Paper; t.bath.frame = kWhitewash;
    t.wood = k.g.chance(.5f) ? kOak : kWalnut * 1.7f;
    t.cloth = cloth[c]; t.cloth2 = cloth[(c + 2) % 6] * 1.3f; t.field = cloth[(c + 4) % 6]; t.border = walls[(a + 3) % 6] * .7f; t.blanket = cloth[(c + 1) % 6] * 1.5f;
    t.doors = k.g.chance(.5f) ? kWhitewash : kMint * 1.1f;
    t.picture = (Picture)k.g.n(8);
    t.chairs = k.g.chance(.6f) ? Seat::Slat : Seat::Shell;
    t.books = who == Who::Student ? 2 : k.g.n(2);
    if (who == Who::Nurse) { t.room.blind = Blind::Drapes; t.room.cloth = kNavy * 1.3f; }
    if (who == Who::Elder) { t.room.f.ground = Ground::Carpet; t.room.f.fa = cloth[(c + 3) % 6]; t.room.blind = Blind::Net; }
    if (who == Who::ToLet) { t.room.f.dress.wall = kWhitewash * .9f; t.room.blind = Blind::None; }
    if (who == Who::Wet) { t.room.f.dress.wall = walls[a] * .7f; t.room.bare = true; t.room.blind = Blind::Paper; }
    return t;
}
People peopleOf(Storey& k, Who who, int beds) {
    People p;
    p.up = k.g.in(6.0f, 7.5f); p.away = p.up + 1.2f; p.home = k.g.in(17.2f, 18.6f); p.supper = std::max(p.home + .4f, k.g.in(18.2f, 19.4f)); p.bed = k.g.in(22.2f, 23.7f);
    switch (who) {
    case Who::Family:   p.a = "father"; p.b = "mother"; p.guest = "grandmother"; p.children = 1 + k.g.n(beds > 1 ? 3 : 1); p.stays = k.g.chance(.6f); break;
    case Who::Couple:   p.a = "clerk"; p.b = "shopgirl"; break;
    case Who::Nurse:    p.a = "night nurse"; p.up = 16.0f; p.bed = 8.5f; p.away = 17.6f; p.supper = 17.4f; p.home = 7.8f; break;
    case Who::Student:  p.a = "student"; p.b = beds ? "student" : nullptr; p.up = 8.5f; p.away = 9.6f; p.bed = 25.2f; p.supper = 20.0f; break;
    case Who::Tailor:   p.a = "tailor"; p.b = "tailor's wife"; p.stays = true; break;
    case Who::Elder:    p.a = "old lady"; p.b = k.g.chance(.4f) ? "old man" : nullptr; p.stays = true; p.up = 5.8f; p.supper = 17.3f; p.bed = 21.0f; break;
    case Who::Musician: p.a = "musician"; p.up = 11.0f; p.away = 12.5f; p.supper = 18.0f; p.bed = 27.5f; break;
    case Who::Bachelor: case Who::Robbed: p.a = k.g.chance(.5f) ? "salesman" : "typist"; break;
    case Who::Party:    p.a = "host"; p.b = "hostess"; p.bed = 26.5f; p.supper = 18.2f; p.up = 9.5f; p.away = 11.0f; break;
    default: break;
    }
    return p;
}

// ------------------------------------------------------- what is not ordinary ---
void toLet(Storey& k, const Flat& f, const Taste& t) {
    for (const Cell& c : f.cells) {
        Fit at(k, c);
        convector(k, c.room);
        if (c.part == Part::Bath) { bathOf(at, t); continue; }
        if (c.part == Part::Kitchen) { People none; none.a = "agent"; none.supper = 12; const size_t was = k.out.spots.size(); kitchenOf(at, t, none, false); k.out.spots.resize(was); continue; }
        globe(k.w, at.u(.5f), at.b.y1, at.v(.5f), .12f, 40, .10f);
        if (c.part != Part::Living) continue;
        if (const Fit::Put p = at.any(at.sun() + 1, .6f, .84f, .6f)) ladder(k, p.f);
        if (const Fit::Put p = at.any(at.sun() + 3, .9f, .5f, .5f)) pots(k, p.f, 3);
        TowerSpot& s = k.spot(k.at(at.u(.5f), at.v(.5f), kToFront), 0, 0, FolkAct::OnHips, TowerUse::Work, "house painter");
        hoursOf(s, 8, 16);
        k.act(k.at(at.u(.5f), at.v(.5f), kToFront), 0, 0, TowerAct::Read, "Read the lease on the floor", 700, 1.0f);
        papers(k.part(c.room).of(K::Plaster), k.at(at.u(.5f), at.v(.5f), kToFront), .3f, .004f, .3f, 3, 9);
    }
}
// Somebody was looking for something, and not carefully.
void turnedOver(Storey& k, const Flat& f) {
    for (const Cell& c : f.cells) {
        if (c.part != Part::Living && c.part != Part::Bedroom && c.part != Part::Study) continue;
        const Box3 b = k.box(c.room);
        for (int i = 0; i < 6; ++i) {
            const Face o = k.at(k.g.in(b.u0 + .5f, b.u1 - .5f), k.g.in(b.v0 + .5f, b.v1 - .5f), k.g.in(0, TWO_PI));
            if (i & 1) clothesOn(k, o, 0, 0, .0f, (uint32_t)(i * 7 + c.room)); else papers(k.part(o).of(K::Plaster), o, 0, .006f + .002f * (float)i, 0, 7, (uint32_t)(i * 5 + c.room));
        }
        // A drawer thrown down.
        const Face d = k.at(lerpf(b.u0, b.u1, .5f), lerpf(b.v0, b.v1, .45f), .6f);
        Mesh& w = k.part(d).of(K::Wood);
        crate(w, d, -.34f, .34f, 0, .02f, -.2f, .2f, kOak, 0);
        for (float x : { -.34f, .32f }) crate(w, d, x, x + .02f, 0, .17f, -.2f, .2f, kOak, 0);
        for (float z : { -.2f, .18f }) crate(w, d, -.34f, .34f, 0, .17f, z, z + .02f, kOak, 0);
    }
}
// Yellow across a doorway, on the corridor's side; high enough to duck under.
void tape(Storey& k, int hall, int wall, float at) {
    const Face f = k.wall(hall, wall);
    const float x = k.x(hall, wall, at);
    NyPart& q = k.part(shifted(f, x));
    for (int i = 0; i < 2; ++i) {
        const float a = i ? .16f : -.12f;
        const Vec3 c = f.at(x, 1.15f + .12f * (float)i, .035f + .01f * (float)i), r = normalize(f.r + kUp * a) * .62f;
        block(q.of(K::Plaster), c, r, kUp * .038f, f.n * .003f, Vec3(.70f, .54f, .05f));
        for (int s = -3; s <= 3; ++s) block(q.of(K::Moulded), c + r * (.28f * (float)s) + f.n * .004f, normalize(r) * .035f + kUp * .02f, kUp * .034f, f.n * .001f, kBlack);
    }
}
void crimeScene(Fit& f) {
    Storey& k = f.k;
    const float cu = f.u(.5f), cv = f.v(.5f);
    f.keep({ cu - .95f, cv - 1.0f, cu + .95f, cv + 1.0f });
    Mesh& p = k.part(f.room).of(K::Plaster);
    const float y = k.y + .036f;
    // Chalk round somebody who is not there any more.
    static const float o[13][2] = { { -.10f, .86f }, { .12f, .88f }, { .15f, .62f }, { .62f, .80f }, { .66f, .66f }, { .24f, .40f }, { .20f, -.10f }, { .36f, -.82f }, { .20f, -.86f }, { .02f, -.20f }, { -.22f, -.80f }, { -.36f, -.74f }, { -.20f, .36f } };
    for (int i = 0; i < 13; ++i) {
        const float *a = o[i], *e = o[(i + 1) % 13];
        const Vec3 A = k.w.h.at(cu + a[0], y, cv + a[1]), B = k.w.h.at(cu + e[0], y, cv + e[1]), n = normalize(cross(B - A, kUp)) * .018f;
        facing(p, kUp, A - n, B - n, B + n, A + n, kPaper);
    }
    for (int i = 0; i < 4; ++i) {                                // numbered cards by what was found
        const Face o_ = k.at(cu + (i & 1 ? .85f : -.8f), cv + .35f * (float)i - .5f, kToFront);
        block(p, o_.at(0, .09f, 0), o_.r * .05f, kUp * .08f - o_.n * .03f, o_.n * .004f, Vec3(.70f, .54f, .05f));
        char no[4]; std::snprintf(no, sizeof no, "%d", i + 1);
        written(p, o_, 0, .06f, .06f, .09f, no, .012f, kBlack);
    }
    if (const Fit::Put d = f.floor(.6f, .3f, kToBack)) hoursOf(k.spot(d.f, 0, 0, FolkAct::Kneel, TowerUse::Work, "detective"), 9, 17);
    if (const Fit::Put d = f.floor(.35f, .75f, kToFront)) hoursOf(k.spot(d.f, 0, 0, FolkAct::Photo, TowerUse::Work, "police photographer"), 9.5f, 12);
    if (const Fit::Put d = f.floor(.5f, .5f)) k.act(d.f, 0, 0, TowerAct::Read, "Look at what the police have marked", 710, 1.2f);
}
void partyIn(Storey& k, const Cell& c, const Taste& t) {
    Fit f(k, c);
    convector(k, c.room);
    if (const Fit::Put p = f.any(f.sun() + 2, 1.14f, .46f, .8f, .2f, .8f)) { gramophone(k, p.f, t.wood); hoursOf(k.spot(p.f, 0, .85f, FolkAct::Counter, TowerUse::Home, "choosing a record", true), 20.5f, 26); }
    if (const Fit::Put p = f.any(f.sun() + 1, 1.7f, .62f, .9f, .5f, .8f)) {           // bottles on a table pushed to the wall
        NyPart& q = k.part(p.f);
        crate(q.of(K::Paper), p.f, -.85f, .85f, .72f, .75f, .03f, .62f, kPaper, 0);
        curtain(q.of(K::Paper), p.f, -.85f, .85f, .10f, .73f, .63f, .03f, .16f, kPaper * .95f, true);
        for (int i = 0; i < 9; ++i) bottleAt(q.of(K::Metal), p.f.at(-.7f + .16f * (float)i, .75f, .18f + .1f * (float)(i % 3)), .27f, i % 3 ? kBottle : Vec3(.30f, .14f, .03f));
        for (int i = 0; i < 12; ++i) glassAt(q.of(K::Metal), p.f.at(-.66f + .115f * (float)i, .75f, .48f + .06f * (float)(i & 1)), .10f, Vec3(.50f, .30f, .08f));
        lathe(q.of(K::Chrome), p.f.at(.62f, .75f, .32f), { { .09f, 0 }, { .17f, .12f }, { .16f, .12f }, { 0, .05f } }, kChrome, 14);
        k.solid(p.f, -.85f, .85f, 0, .75f, .0f, .62f);
        k.act(p.f, .3f, .62f + .42f, TowerAct::Vend, "Help yourself to a drink", 11, .8f);
        for (float x : { -.6f, .1f }) hoursOf(k.spot(p.f, x, 1.05f, x < 0 ? FolkAct::Cup : FolkAct::Talk, TowerUse::Home, "guest"), 20, 26);
    }
    if (const Fit::Put p = f.any(f.sun(), 1.8f, .92f, .6f, .5f, .8f)) {
        const Face s = shifted(p.f, 0, .48f);
        sofa(k.w, s, 1.8f, t.cloth);
        for (int i = 0; i < 3; ++i) hoursOf(k.spot(s, -.55f + .55f * (float)i, .1f, i == 1 ? FolkAct::SitTalk : FolkAct::SitDrink, TowerUse::Home, "guest"), 20.2f + .2f * (float)i, 25.5f);
    }
    // Those who dance, and those who stand and shout over the music.
    static const FolkAct act[4] = { FolkAct::Dance, FolkAct::Talk, FolkAct::Cup, FolkAct::Dance };
    int n = 0;
    for (float v = f.b.v0 + .6f; v < f.b.v1 - .5f; v += .95f) for (float u = f.b.u0 + .6f; u < f.b.u1 - .5f; u += 1.0f) {
        if (n > 9 || !f.free({ u - .3f, v - .3f, u + .3f, v + .3f })) continue;
        TowerSpot& s = k.spot(k.at(u, v, k.g.in(0, TWO_PI)), 0, 0, act[n % 4], TowerUse::Home, "guest");
        hoursOf(s, 20.3f + .1f * (float)(n % 6), 24.5f + .25f * (float)(n % 5));
        ++n;
    }
    stringLights(k.w, k.w.h.at(f.b.u0 + .1f, f.b.y1 - .25f, f.b.v0 + .1f), k.w.h.at(f.b.u1 - .1f, f.b.y1 - .25f, f.b.v1 - .1f), .35f, 16, kNeonGold);
    stringLights(k.w, k.w.h.at(f.b.u1 - .1f, f.b.y1 - .25f, f.b.v0 + .1f), k.w.h.at(f.b.u0 + .1f, f.b.y1 - .25f, f.b.v1 - .1f), .35f, 16, kNeonPink);
    k.lamp(f.u(.5f), 2.3f, f.v(.5f), 60, 9, Vec3(1.0f, .62f, .38f));
}
// He cuts at the window and sews by the wall; whoever comes to be fitted stands on a box.
void tailorsRoom(Storey& k, const Cell& c, const Taste& t, const People& p) {
    Fit f(k, c);
    convector(k, c.room);
    const int sun = std::max(0, f.sun());
    if (const Fit::Put q = f.wall(sun, 1.9f, .80f, .80f, .5f, .8f)) {
        NyPart& o = k.part(q.f);
        crate(o.of(K::Wood), q.f, -.95f, .95f, .84f, .89f, .02f, .80f, kOak * 1.2f, 0);
        for (float x : { -.85f, .85f }) for (float d : { .1f, .72f }) crate(o.of(K::Wood), q.f, x - .04f, x + .04f, 0, .84f, d - .04f, d + .04f, kOak, kNoFoot);
        crate(o.of(K::Plaster), q.f, -.70f, .55f, .892f, .902f, .12f, .70f, clothTone(k.n + 6), 0);
        crate(o.of(K::Paper), q.f, -.40f, .15f, .904f, .908f, .22f, .60f, kPaper, 0);
        k.solid(q.f, -.95f, .95f, 0, .90f, 0, .80f);
        TowerSpot& s = k.spot(q.f, .3f, 1.2f, FolkAct::Counter, TowerUse::Home, "tailor", true);
        s.table = .89f; hoursOf(s, 8.5f, 12);
    }
    if (const Fit::Put q = f.any(sun + 1, 1.08f, .55f, .95f, .3f, .9f)) {
        sewingTable(k, q.f, clothTone(k.n + 6));
        const Face s = turnedBack(shifted(q.f, 0, .92f));
        chair(k.part(s), s, Seat::Slat, t.wood);
        TowerSpot& w = k.spot(s, 0, 0, FolkAct::SitType, TowerUse::Home, "tailor");
        w.table = .76f; hoursOf(w, 13, 18.2f);
        k.act(q.f, .62f, .95f, TowerAct::Sew, "Sew a seam for the tailor", 1, .8f);
    }
    if (const Fit::Put q = f.any(sun + 2, 1.5f, .5f, .6f, .2f, 1.7f)) rail(k.w, shifted(q.f, 0, .27f), -.7f, .7f, 9, (uint32_t)(k.n * 3 + 1));
    if (const Fit::Put q = f.any(sun + 3, .9f, .3f, .9f, .5f, 1.9f)) {
        mirrorOn(k.w, q.f, -.42f, .42f, .25f, 1.95f, t.wood);
        TowerSpot& s = k.spot(q.f, 0, .85f, FolkAct::Stand, TowerUse::Wait, "being fitted", true);
        hoursOf(s, 10, 17);
    }
    for (float x : { .25f, .5f }) if (const Fit::Put q = f.stand(.18f, .18f, .2f, kToFront, x, .3f)) dressForm(k, q.f.o, clothTone(k.n + (int)(x * 10)), 1);
    supper(f, t, p, .8f, .6f);
    roomLamp(f, 80, t);
}
void instrument(Fit& f, int kind) {
    Storey& k = f.k;
    const Fit::Put at = f.stand(.40f, .62f, .30f);               // he and his music stand
    if (!at) return;
    const Face s = shifted(at.f, 0, -.38f);
    static const FolkAct act[3] = { FolkAct::Sax, FolkAct::Violin, FolkAct::Guitar };
    hoursOf(k.spot(s, 0, 0, act[kind % 3], TowerUse::Home, "musician"), 14, 17);
    NyPart& q = k.part(s);
    rod(q.of(K::Ironwork), s.at(0, 0, .8f), s.at(0, 1.05f, .8f), .012f, .012f, kIron * 2, 6);
    block(q.of(K::Ironwork), s.at(0, 1.20f, .8f), s.r * .22f, kUp * .15f + s.n * .06f, s.n * .008f, kIron * 2);
    papers(q.of(K::Plaster), turnedBack(shifted(s, 0, .77f)), 0, 1.10f, 0, 2, 3);
}
void house(Storey& k, const Flat& f, Who who, const Taste& t, const People& p, int hall) {
    if (who == Who::ToLet) { toLet(k, f, t); return; }
    if (who == Who::Wet) {
        // The ceiling came down with the water: tubs under the drips, the furniture gone.
        for (const Cell& c : f.cells) {
            Fit at(k, c);
            convector(k, c.room);
            globe(k.w, at.u(.5f), at.b.y1 - .2f, at.v(.5f), .10f, 36, .05f);
            if (c.part == Part::Bath) { bathOf(at, t); continue; }
            Mesh& p_ = k.part(c.room).of(K::Plaster);
            for (int i = 0; i < 4; ++i) {
                const Face o = k.at(k.g.in(at.b.u0 + .5f, at.b.u1 - .5f), k.g.in(at.b.v0 + .5f, at.b.v1 - .5f), k.g.in(0, TWO_PI));
                block(p_, o.at(0, .03f, 0), o.r * k.g.in(.12f, .3f), kUp * .015f + o.r * .01f, o.n * k.g.in(.1f, .22f), kWhitewash * .75f);
            }
            if (c.part == Part::Hall) continue;
            if (const Fit::Put q = at.any(k.g.n(4), .6f, .84f, .6f)) ladder(k, q.f);
            if (const Fit::Put q = at.any(k.g.n(4), .9f, .5f, .5f)) pots(k, q.f, 3);
            if (c.part == Part::Living) if (const Fit::Put q = at.floor(.5f, .5f, kToLeft)) hoursOf(k.spot(q.f, 0, 0, FolkAct::Shelf, TowerUse::Work, "plasterer"), 7.5f, 16);
            if (c.part == Part::Kitchen) if (const Fit::Put q = at.floor(.5f, .5f, kToRight)) hoursOf(k.spot(q.f, 0, 0, FolkAct::Kneel, TowerUse::Work, "plumber"), 7.5f, 16);
        }
        return;
    }
    if (who == Who::Party || who == Who::Tailor) {
        // The living room is something else here; the rest as anybody's.
        Flat rest = f;
        const int at = f.find(Part::Living);
        const Cell living = f.cells[(size_t)at];
        rest.cells.erase(rest.cells.begin() + at);
        furnish(k, rest, t, p);
        if (who == Who::Party) partyIn(k, living, t); else tailorsRoom(k, living, t, p);
        return;
    }
    furnish(k, f, t, p, [&](Fit& r, const Cell& c) {              // before the furniture: it goes round this
        if (c.part != Part::Living) return;
        if (who == Who::Musician) instrument(r, k.n);
        if (who == Who::Crime) crimeScene(r);
        if (who == Who::Robbed) if (const Fit::Put s = r.floor(.6f, .5f, kToBack)) {
            hoursOf(k.spot(s.f, 0, 0, FolkAct::Kneel, TowerUse::Home, "burglar"), 2.0f, 3.5f);
            k.act(s.f, 0, 0, TowerAct::Safe, "Look for what the burglar missed", 2, 1.2f);
        }
    });
    if (who == Who::Robbed || who == Who::Crime) turnedOver(k, f);
    if (who == Who::Crime) {
        tape(k, hall, across(f.wall), f.at);
        const Face o = k.wall(hall, across(f.wall));
        const float x = k.x(hall, across(f.wall), f.at);
        TowerSpot& s = k.spot(o, x + (x + 1.3f < o.len ? .95f : -.95f) * (o.len > 3 ? 1.0f : .35f), o.len > 3 ? .5f : 1.5f, FolkAct::ArmsFolded, TowerUse::Post, "policeman");
        hoursOf(s, 0, 24);
    }
    if (who == Who::Nurse) {                                     // asleep by day; the uniform hangs ready
        const int bed = f.find(Part::Bedroom);
        const Cell& q = f.cells[(size_t)(bed < 0 ? std::max(0, f.find(Part::Living)) : bed)];
        const Face w = k.wall(q.room, q.ways[0].wall);
        const float x = k.x(q.room, q.ways[0].wall, q.ways[0].at);
        clothesOn(k, w, x > .5f * w.len ? .5f : w.len - .5f, .10f, 1.45f, 4);
    }
    if (who == Who::Elder && k.g.chance(.5f)) {
        const int bed = f.find(Part::Bedroom);
        if (bed >= 0) {
            // Not getting up today, and glad of anybody who looks in.
            const Box3 r = k.box(f.cells[(size_t)bed].room);
            const Cell::Way& w = f.cells[(size_t)bed].ways[0];
            const float u = w.wall & 1 ? (w.wall == 1 ? r.u1 - .5f : r.u0 + .5f) : w.at, v = w.wall & 1 ? w.at : (w.wall == 2 ? r.v1 - .5f : r.v0 + .5f);
            k.act(k.at(u, v, kToFront), 0, 0, TowerAct::Visit, "Sit with the old lady for a while", 1, .9f);
        }
    }
}

// -------------------------------------------------------------- the division ---
struct Row { int left, right, mid[2]; int beds; };              // windows of the two corners and of what lies between
Row rowOf(Storey& k, int windows, bool lower) {
    Row r{};
    if (lower) { static const Row a[3] = { { 5, 5, { 6, 0 }, 3 }, { 6, 6, { 4, 0 }, 3 }, { 5, 5, { 3, 3 }, 2 } }; r = a[k.g.n(3)]; }
    else if (k.plan.use == Families) { static const Row a[3] = { { 4, 4, { 5, 0 }, 2 }, { 5, 4, { 4, 0 }, 2 }, { 4, 5, { 4, 0 }, 2 } }; r = a[k.g.n(3)]; }
    else { static const Row a[4] = { { 3, 3, { 3, 4 }, 1 }, { 3, 3, { 4, 3 }, 1 }, { 4, 3, { 3, 3 }, 1 }, { 3, 4, { 6, 0 }, 1 } }; r = a[k.g.n(4)]; }
    // The house is as wide as the layout made it: what is over or missing falls to the middle.
    const int over = windows - r.left - r.right - r.mid[0] - r.mid[1];
    r.mid[0] += over;
    return r;
}
std::vector<Flat> divide(Storey& k, bool lower) {
    std::vector<Flat> all;
    const TowerBody& b = k.t.bodies[(size_t)std::max(0, k.plan.body)];
    // Where on the end walls the front flats stop and the back ones begin.
    float cut[2];
    for (int side = 0; side < 2; ++side) {
        const Frame f(k, side == 1, false);
        cut[side] = f.Z(lower ? 14.1f : k.g.chance(.5f) ? 9.4f : 11.8f);
    }
    for (int back = 0; back < 2; ++back) {
        const Row r = rowOf(k, b.panes[back ? 2 : 0], lower);
        const Frame l(k, false, back == 1), rr(k, true, back == 1);
        const float p = l.pitch();
        auto ze = [&](int side) { return back ? l.all() - cut[side] : cut[side]; };
        all.push_back(cornerFlat(l, l.X(p * (float)r.left), ze(0), r.beds));
        int at = r.left;
        for (int i = 0; i < 2; ++i) if (r.mid[i] > 0) {
            const int m = r.mid[i];
            all.push_back(stripFlat(l, l.X(p * (float)at), l.X(p * (float)(at + m)), m >= 6 ? 2 : m >= 4 ? 1 : 0, ((k.n + i + back) & 1) != 0));
            at += m;
        }
        all.push_back(cornerFlat(rr, rr.X(p * (float)r.right), ze(1), r.beds));
    }
    for (size_t i = 0; i < all.size(); ++i) {
        std::snprintf(all[i].no, sizeof all[i].no, "%d%c", k.n + 1, 'A' + (int)i);
        all[i].id = k.n * 10 + (int)i;
    }
    return all;
}
Who whoIn(Storey& k, int i, int beds) {
    if (k.plan.use == Burst) return i < 4 ? Who::Wet : i == 4 ? Who::ToLet : Who::Couple;
    if (k.plan.use == Taped && i == 1) return Who::Crime;
    if (k.plan.use == Party && i == 0) return Who::Party;
    if (k.plan.use == Party && i == 1) return Who::Elder;                    // who has been knocking on the wall
    if (k.plan.use == Families) return k.n % 4 == 3 && i == 2 ? Who::Tailor : beds > 1 || k.g.chance(.4f) ? Who::Family : Who::Couple;
    if (k.plan.use == Elders) return k.g.chance(.7f) ? Who::Elder : Who::Couple;
    if (k.plan.use == Students) return k.g.chance(.65f) ? Who::Student : Who::Musician;
    if (k.n % 7 == 5 && i == 3) return Who::ToLet;
    if (k.n % 5 == 2 && i == 2) return Who::Robbed;
    static const Who any[8] = { Who::Couple, Who::Nurse, Who::Bachelor, Who::Musician, Who::Tailor, Who::Bachelor, Who::Elder, Who::Couple };
    return any[(k.n * 3 + i) & 7];
}

void flatsFloor(Storey& k, int front) {
    std::vector<Flat> all = divide(k, k.V1 - k.V0 > 25);
    std::vector<Who> who;
    std::vector<Taste> taste;
    // Rooms first, all of them: a wall knows what is behind it only when that is there.
    for (size_t i = 0; i < all.size(); ++i) {
        Flat& f = all[i];
        int beds = 0;
        for (const Cell& c : f.cells) beds += c.part == Part::Bedroom || c.part == Part::Child;
        who.push_back(whoIn(k, (int)i, beds));
        taste.push_back(tasteOf(k, who.back()));
        const Taste& t = taste.back();
        const bool back = f.cells[0].v0 > k.cv;
        DoorSpec d, in;
        d.look = TowerDoorLook::Flat; d.casing = kWalnut * 1.3f;
        d.locked = who.back() != Who::Party && who.back() != Who::ToLet && who.back() != Who::Wet && who.back() != Who::Crime && who.back() != Who::Robbed;
        in.casing = kWhitewash;
        settle(k, f, back ? front + 1 : front, [&](const Cell& c) { return c.part == Part::Kitchen ? t.wet : c.part == Part::Bath ? t.bath : c.part == Part::Hall ? t.hall : t.room; }, d, in);
    }
    for (size_t i = 0; i < all.size(); ++i) {
        int beds = 0;
        for (const Cell& c : all[i].cells) beds += c.part == Part::Bedroom || c.part == Part::Child;
        house(k, all[i], who[i], taste[i], peopleOf(k, who[i], beds), all[i].cells[0].v0 > k.cv ? front + 1 : front);
    }
}

// ----------------------------------------------------------------- in common ---
void washer(Storey& k, const Face& f, bool dryer) {
    NyPart& q = k.part(f);
    Mesh& m = q.of(K::Metal);
    for (int i = 0; i < (dryer ? 2 : 1); ++i) {
        const float y = .90f * (float)i, c = y + (dryer ? .46f : .42f);
        bar(m, f, -.33f, .33f, y + .03f, y + .88f, .03f, .66f, kWhitewash * (dryer ? .85f : 1.0f), kNoFoot);
        bar(m, f, -.30f, .30f, y + .76f, y + .86f, .66f, .672f, kSteel * .7f, 0);
        const Face o{ f.at(0, 0, .665f), f.r, f.n, 0 };
        for (int s = 0; s < 14; ++s) {                           // the ring round its window
            const float a = TWO_PI * (float)s / 14.0f, b = TWO_PI * (float)(s + 1) / 14.0f;
            auto at = [&](float r, float t, float d) { return o.at(r * std::cos(t), c + r * std::sin(t), d); };
            facing(m, f.n, at(.17f, a, .02f), at(.17f, b, .02f), at(.22f, b, .01f), at(.22f, a, .01f), kChrome);
            tri(m, f.n, o.at(0, c, .008f), at(.17f, a, .012f), at(.17f, b, .012f), Vec3(.06f, .09f, .11f));
        }
        for (float x : { .14f, .23f }) rod(m, f.at(x, y + .81f, .67f), f.at(x, y + .81f, .69f), .02f, .018f, kBlack, 7);
    }
    k.solid(f, -.33f, .33f, 0, dryer ? 1.78f : .92f, 0, .67f, Surface::Metal);
}
void laundry(Storey& k, int room, int way, float at, float wide) {
    Fit f(k, room);
    f.way(way, at, wide, false);
    const int long_ = f.longU() ? 0 : 1;
    int n = 0;
    for (int side = 0; side < 2; ++side) for (int i = 0; i < 14; ++i) {
        const Fit::Put p = f.wall(long_ + 2 * side, .70f, .68f, .75f, .04f + .068f * (float)i, side ? 1.8f : .9f);
        if (!p || n >= 18) continue;
        washer(k, p.f, side == 1);
        if (n % 4 == 1) { k.act(p.f, 0, 1.1f, TowerAct::Vend, side ? "Dry a load" : "Put a wash on", 12 + side, .7f); hoursOf(k.spot(p.f, 0, 1.05f, FolkAct::Counter, TowerUse::Wait, "doing the wash", true), 8, 21); }
        ++n;
    }
    for (int i = 0; i < 2; ++i) if (const Fit::Put p = f.stand(f.longU() ? .9f : .38f, f.longU() ? .38f : .9f, .70f, kToFront, f.longU() ? .35f + .3f * (float)i : .5f, f.longU() ? .5f : .35f + .3f * (float)i)) {
        const float a = f.longU() ? .9f : .38f, c = f.longU() ? .38f : .9f;
        NyPart& q = k.part(p.f);
        crate(q.of(K::Paper), p.f, -a, a, .82f, .86f, -c, c, kPaper, 0);
        for (float x : { -a + .1f, a - .1f }) for (float z : { -c + .1f, c - .1f }) beam(q.of(K::Brushed), p.f.at(x, 0, z), p.f.at(x, .82f, z), .02f, kSteel);
        for (int s = 0; s < 4; ++s) crate(q.of(K::Linen), p.f, -.16f, .16f, .86f + .05f * (float)s, .905f + .05f * (float)s, -.14f, .14f, s & 1 ? kLinen : clothTone(s + i), 0);
        k.solid(p.f, -a, a, 0, .86f, -c, c);
    }
    if (const Fit::Put p = f.any(2, 2.2f, .5f, .6f, .5f, .6f)) {
        bench(k.w, p.f, -1.1f, 1.1f, kOak, true);
        for (float x : { -.6f, .5f }) hoursOf(k.spot(p.f, x, .28f, x < 0 ? FolkAct::SitPaper : FolkAct::SitDoze, TowerUse::Wait, "waiting for the wash"), 9, 21);
    }
    k.troughs(room, 3.2f, 70, f.longU());
}
void mailBoxes(Storey& k, const Face& f, float x0, float x1) {
    NyPart& q = k.part(shifted(f, .5f * (x0 + x1)));
    Mesh& m = q.of(K::Metal);
    const int cols = std::max(4, (int)((x1 - x0) / .16f)), rows = 6;
    bar(m, f, x0 - .05f, x1 + .05f, .70f, 1.86f, 0, .12f, kBrass * .6f, 0);
    for (int c = 0; c < cols; ++c) for (int r = 0; r < rows; ++r) {
        const float a = lerpf(x0, x1, (float)c / (float)cols), y = .74f + .18f * (float)r, w = (x1 - x0) / (float)cols;
        bar(m, f, a + .006f, a + w - .006f, y, y + .165f, .12f, .128f, kBrass * (.85f + .06f * (float)((c * 3 + r) % 4)), 0);
        panel(m, f, a + .03f, a + w - .03f, y + .11f, y + .135f, .130f, kBlack);
        if ((c * 7 + r * 5) % 11 == 0) bar(q.of(K::Paper), f, a + .04f, a + w - .04f, y + .10f, y + .16f, .12f, .15f, kPaper, 0);
    }
    k.act(f, .5f * (x0 + x1), .75f, TowerAct::Read, "Read the names on the boxes", 720, 1.0f);
    hoursOf(k.spot(f, x0 + .4f, .65f, FolkAct::Shelf, TowerUse::Work, "postman", true), 9, 10);
    k.spot(f, x1 - .4f, .65f, FolkAct::Shelf, TowerUse::Gaze, "fetching the mail", true);
}
// The two rooms beside the lifts: where the rubbish goes down, and the meters.
void refuse(Storey& k, int room) {
    const Face f = k.wall(room, 2);
    NyPart& q = k.part(shifted(f, 2.0f));
    bar(q.of(K::Brushed), f, 1.7f, 2.3f, .85f, 1.35f, 0, .06f, kSteel, 0);
    bar(q.of(K::Chrome), f, 1.9f, 2.1f, 1.24f, 1.27f, .06f, .10f, kChrome, 0);
    written(q.of(K::Enamel), f, 2.0f, 1.45f, .07f, .9f, "REFUSE", .012f, kRed);
    for (int i = 0; i < 3; ++i) {
        const Vec3 o = f.at(3.0f + .58f * (float)i, 0, .36f);
        lathe(q.of(K::Brushed), o, { { .22f, 0 }, { .26f, .66f }, { .28f, .67f }, { .28f, .70f }, { .06f, .78f }, { 0, .78f } }, kSteel * .7f, 12);
        k.w.s.out.solid(o + kUp * .37f, Vec3(.24f, .37f, .24f), Surface::Metal);
    }
    parcels(k.w, f, .15f, 1.4f, .5f, .8f, (uint32_t)k.n);
    hoursOf(k.spot(f, 2.0f, .75f, FolkAct::Bags, TowerUse::Clean, "superintendent", true), 6, 7);
    tubes(k.w, k.cu + 3.9f, k.box(room).y1, k.cv - 1.7f, 1.2f, true, 50);
}
void meters(Storey& k, int room) {
    const Face f = k.wall(room, 0);
    for (int i = 0; i < 8; ++i) {
        const float x = .5f + .5f * (float)i;
        NyPart& q = k.part(shifted(f, x));
        bar(q.of(K::Metal), f, x - .16f, x + .16f, 1.15f, 1.60f, 0, .16f, kSlate * 2, 0);
        gauge(q, shifted(f, 0, .17f), x, 1.44f, 0, .09f);
        rod(q.of(K::Brushed), f.at(x, 1.60f, .06f), f.at(x, 2.9f, .06f), .018f, .018f, kSteel, 5);
    }
    k.act(f, 2.0f, .75f, TowerAct::Breaker, "Pull somebody's fuse", 1, .8f);
    const Face s = k.wall(room, 1);
    if (k.n % 2) bicycle(k, shifted(s, 1.2f), clothTone(k.n)); else pram(k, shifted(s, 1.2f), kNavy * 1.6f);
    tubes(k.w, k.cu + 3.9f, k.box(room).y1, k.cv + 1.7f, 1.2f, true, 50);
}
Storey::Services services(Storey& k, const Looks& l) {
    Storey::Services s;
    s.look = l.plain; s.lobby = l.lobby; s.stair = l.stair; s.metal = kSteel * .8f;
    s.look.zone = k.plan.zone;
    s.a = "Refuse"; s.b = "Meters";
    s.first = [&k](int r) { refuse(k, r); };
    s.second = [&k](int r) { meters(k, r); };
    return s;
}

// The first storey belongs to everybody: a nursery for the day, a hall for the evening.
void commonsFloor(Storey& k) {
    RoomLook gay = look(Vec3(.62f, .54f, .34f), Ground::Checks, Vec3(.50f, .46f, .36f), Vec3(.16f, .34f, .36f), TowerZone::Visitors);
    gay.f.grain = .4f; gay.blind = Blind::Roller; gay.cloth = Vec3(.58f, .22f, .10f); gay.frame = kWhitewash;
    RoomLook club = look(Vec3(.50f, .44f, .32f), Ground::Boards, kOak, kOak * .8f, TowerZone::Public);
    club.f.grain = .12f; club.f.dress.dado = 1.1f; club.f.dress.dadoCol = kWalnut * 1.4f; club.blind = Blind::Venetian;
    const Frame a(k, false, false), b(k, false, true);
    const float all = k.U1 - k.U0, m = a.X(.62f * all), e = b.X(.5f * all), h = .5f * kPart;
    auto one = [&](const Frame& f, Part p, float x0, float x1, const RoomLook& q, const char* name, float at) {
        DoorSpec d; d.casing = kWhitewash; d.label = name; d.wide = 1.1f; d.look = TowerDoorLook::Glazed;
        return rowRoom(k, f, p, x0, x1, q, name, at, d);
    };
    const Cell hallRoom = one(a, Part::Work, 0, m - h, club, "Tenants' hall", .4f * all);
    const Cell nursery = one(a, Part::Child, m + h, all, gay, "Nursery", .68f * all);
    const Cell sleep = one(b, Part::Child, e + h, all, gay, "Nap room", .6f * all);
    const Cell reading = one(b, Part::Study, 0, e - h, club, "Reading room", .4f * all);
    {   // Chairs in rows before a table and a flag: on Thursdays they talk about the rent.
        Fit f(k, hallRoom);
        const Fit::Put t = f.wall(3, 2.4f, 1.9f, .8f, .5f, .8f);
        if (t) {
            const Face d = shifted(t.f, 0, 1.75f);
            desk(k.w, d, 2.2f, Desk::Clerk, false);
            for (float x : { -.6f, .6f }) {
                const Face c = shifted(d, x, -1.2f);
                chair(k.part(c), c, Seat::Slat, kOak);
                TowerSpot& s = k.spot(c, 0, 0, FolkAct::SitTalk, TowerUse::Meet, "of the tenants' committee");
                s.table = .76f; s.group = 7; hoursOf(s, 19, 21);
            }
            signOver(k.w, t.f, 0, 2.2f, .16f, "ORCHARD COURT TENANTS", kNavy * 1.5f, kPaper);
        }
        const Box3& b_ = f.b;
        for (float u = b_.u0 + 4.4f; u < b_.u1 - 2.2f; u += 1.15f) for (float v = b_.v0 + 1.4f; v < b_.v1 - 1.6f; v += .72f) {
            if (std::fabs(v - .5f * (b_.v0 + b_.v1)) < .55f || !f.free({ u - .3f, v - .3f, u + .3f, v + .3f })) continue;
            const Face c = k.at(u, v, kToLeft);
            chair(k.part(c), c, Seat::Slat, kOak);
            if (k.g.chance(.5f)) { TowerSpot& s = k.spot(c, 0, 0, k.g.chance(.5f) ? FolkAct::SitTalk : FolkAct::Sit, TowerUse::Meet, "tenant"); s.group = 7; hoursOf(s, 19, 21); }
        }
        if (const Fit::Put p = f.wall(1, 1.7f, 1.3f, .3f, .2f, 1.3f)) { piano(k.w, turnedBack(shifted(p.f, 0, .66f)), false); k.act(turnedBack(p.f), 0, -1.42f, TowerAct::Piano, "Sit down at the hall's piano", 1, .9f); }
        k.troughs(hallRoom.room, 3.4f, 75);
    }
    {
        Fit f(k, nursery);
        for (float u : { .3f, .7f }) for (float v : { .35f, .68f }) if (const Fit::Put p = f.stand(.95f, .95f, .30f, kToFront, u, v)) {        // low tables, lower chairs
            roundTable(k.part(p.f), p.f.o - kUp * .26f, .55f, clothTone((int)(u * 10) + (int)(v * 10)), false);
            k.solid(p.f, -.48f, .48f, 0, .48f, -.48f, .48f);
            for (int i = 0; i < 4; ++i) {
                const float w = HALF_PI * (float)i;
                const Vec3 n = p.f.r * std::sin(w) + p.f.n * std::cos(w);
                const Face c{ p.f.o + n * .78f, cross(n, kUp) * -1.0f, -n, 0 };
                chair(k.part(c), c, Seat::Stool, clothTone(i + 1));
                if (i < 3) { TowerSpot& s = k.spot(c, 0, 0, FolkAct::SitTable, TowerUse::Work, "child"); s.table = .48f; s.seat = .40f; hoursOf(s, 8.5f, 12.0f); }
            }
        }
        if (const Fit::Put p = f.any(f.door(), 2.0f, .1f, .9f, .9f, 1.9f)) { blackboard(k.w, p.f, 0, 1.9f, 1); hoursOf(k.spot(p.f, .5f, .7f, FolkAct::Talk, TowerUse::Work, "nursery teacher"), 8, 16); }
        for (int i = 0; i < 2; ++i) if (const Fit::Put p = f.any(1 + 2 * i, 1.6f, .37f, .5f, .4f, 1.2f)) bookcase(k, p.f, 1.6f, 2, clothTone(4 + i));
        k.act(k.at(f.u(.5f), f.v(.5f), kToFront), 0, 0, TowerAct::Read, "Look at the children's drawings", 730, 1.0f);
        k.troughs(nursery.room, 3.2f, 75);
    }
    {   // Cots in two rows, the blinds down after lunch.
        Fit f(k, sleep);
        int n = 0;
        for (int w : { 0, 2 }) for (int i = 0; i < 5; ++i) if (const Fit::Put p = f.wall(w, 1.26f, .68f, .55f, .1f + .2f * (float)i, w == f.sun() ? .8f : 1.1f)) {
            crib(k, p.f, kWhitewash);
            if (n++ < 7) hoursOf(k.spot(p.f, 0, .95f, FolkAct::Kneel, TowerUse::Work, "nursery maid", true), 12.3f + .2f * (float)n, 12.45f + .2f * (float)n);
        }
        for (int i = 0; i < 8; ++i) if (const Fit::Put p = f.stand(.34f, .68f, .5f, kToFront, .12f + .105f * (float)i, .48f)) {      // the big ones lie on mats
            NyPart& q = k.part(p.f);
            crate(q.of(K::Plaster), p.f, -.32f, .32f, 0, .09f, -.66f, .66f, clothTone(i + 1), kNoFoot);
            crate(q.of(K::Linen), p.f, -.30f, .30f, .09f, .115f, -.62f, .22f, kLinen, 0);
            blob(q.of(K::Paper), p.f.at(0, .13f, .48f), p.f.r * .20f, kUp * .045f, p.f.n * .12f, kPaper, 4, 9);
            k.solid(p.f, -.32f, .32f, 0, .12f, -.66f, .66f);
        }
        if (const Fit::Put p = f.any(1, .9f, .92f, .4f, .5f, .8f)) { const Face c = shifted(p.f, 0, .46f); chair(k.part(c), c, Seat::Club, kMint); hoursOf(k.spot(c, 0, .1f, FolkAct::SitBook, TowerUse::Work, "nursery maid"), 12.8f, 15); }
        k.spots(sleep.room, 2.8f, 45);
    }
    {
        Fit f(k, reading);
        for (int i = 0; i < 5; ++i) if (const Fit::Put p = f.any(1 + 2 * (i & 1), 1.6f, .37f, .7f, .15f + .35f * (float)(i / 2), 2.0f)) bookcase(k, p.f, 1.6f, 5, kWalnut * 1.4f);
        for (float z : { .30f, .74f }) for (float x : { .2f, .5f, .8f }) if (const Fit::Put p = f.stand(1.1f, .98f, .3f, kToFront, x, z)) {
            NyPart& q = k.part(p.f);
            crate(q.of(K::Wood), p.f, -1.0f, 1.0f, .71f, .75f, -.45f, .45f, kOak, 0);
            for (float o : { -.9f, .9f }) crate(q.of(K::Wood), p.f, o - .04f, o + .04f, 0, .71f, -.38f, .38f, kOak * .8f, kNoFoot);
            for (float o : { -.4f, .4f }) deskLamp(q, p.f.at(o, .75f, 0), p.f.r, kBottle * 1.6f);
            k.solid(p.f, -1.0f, 1.0f, 0, .75f, -.45f, .45f);
            spotsAround(k, p.f, 1.0f, .45f, 2, false, Seat::Slat, kOak, FolkAct::SitRead, TowerUse::Wait, "reading");
        }
        k.act(k.wall(reading.room, 3), .5f * k.wall(reading.room, 3).len, .9f, TowerAct::Read, "Take a book from the shelf", 731, 1.2f);
        k.spots(reading.room, 2.4f, 60);
    }
}

void floorOf(Storey& k) {
    const Looks l = looks(k);
    const int front = k.corridors(l.hall, "Corridor", -1);
    k.core(services(k, l));
    LandingLook d;
    d.metal = kBrass; d.carpet = false; d.litter = 1 + k.n % 3;
    for (int i = 0; i < 2; ++i) { d.litter = 1 + (k.n + i) % 3; landing(k, front + i, i == 1, d); }
    if (k.plan.use == Commons) commonsFloor(k); else flatsFloor(k, front);
}

// ---------------------------------------------------------------- downstairs ---
void superintendent(Storey& k, int room, float at) {
    Fit f(k, room);
    f.way(0, at, .95f);
    Taste t = tasteOf(k, Who::Bachelor);
    People p; p.a = "superintendent"; p.b = "his wife"; p.up = 5.5f; p.away = 6.5f; p.home = 17; p.supper = 17.5f; p.bed = 21.5f; p.stays = true;
    livingOf(f, t, p, true, true, true);
    if (const Fit::Put q = f.any(1, 1.1f, .60f, .6f, .8f, 2.1f)) wardrobe(k, q.f, 1.1f, t.wood);
    // Every key of the house on one board.
    if (const Fit::Put q = f.any(0, 1.0f, .12f, .7f, .6f, 1.9f)) {
        NyPart& o = k.part(q.f);
        bar(o.of(K::Varnished), q.f, -.5f, .5f, 1.10f, 1.90f, 0, .03f, kWalnut * 1.4f, 0);
        for (int r = 0; r < 5; ++r) for (int c = 0; c < 9; ++c) if ((r * 5 + c * 3) % 7) bar(o.of(K::Bronze), q.f, -.44f + .11f * (float)c, -.42f + .11f * (float)c, 1.16f + .15f * (float)r, 1.22f + .15f * (float)r, .03f, .038f, kBrass, 0);
        k.act(q.f, 0, .75f, TowerAct::Read, "Look over the board of keys", 721, .8f);
    }
}
void workshop(Storey& k, int room, float at) {
    Fit f(k, room);
    f.way(0, at, .95f);
    if (const Fit::Put p = f.any(2, 2.6f, .75f, .9f, .5f, 1.9f)) {
        NyPart& q = k.part(p.f);
        crate(q.of(K::Wood), p.f, -1.3f, 1.3f, .84f, .92f, .02f, .75f, kOak, 0);
        for (float x : { -1.2f, 0.0f, 1.2f }) crate(q.of(K::Wood), p.f, x - .05f, x + .05f, 0, .84f, .08f, .68f, kOak * .8f, kNoFoot);
        crate(q.of(K::Ironwork), p.f, .85f, 1.05f, .92f, 1.10f, .52f, .80f, kIron * 2, 0);                       // a vice
        bar(q.of(K::Wood), p.f, -1.25f, 1.25f, 1.15f, 2.0f, 0, .02f, kCard, 0);
        for (int i = 0; i < 14; ++i) {                             // tools, each in its painted outline
            const float x = -1.12f + .17f * (float)i, h = .16f + .05f * (float)((i * 5) % 4);
            bar(q.of(K::Brushed), p.f, x - .012f, x + .012f, 1.62f - h, 1.62f, .02f, .035f, kSteel, 0);
            bar(q.of(K::SignBoard), p.f, x - .02f, x + .02f, 1.62f, 1.78f, .02f, .045f, i & 1 ? kRed : kOak * 1.3f, 0);
        }
        k.solid(p.f, -1.3f, 1.3f, 0, .92f, 0, .75f);
        TowerSpot& s = k.spot(p.f, -.3f, 1.12f, FolkAct::Counter, TowerUse::Work, "superintendent", true);
        s.table = .92f; hoursOf(s, 8, 12);
        k.act(p.f, .4f, 1.18f, TowerAct::Read, "Read the list of repairs", 722, .8f);
    }
    if (const Fit::Put p = f.any(1, 2.4f, .5f, .6f, .5f, 2.0f)) rack(k, p.f, -1.2f, 1.2f, 2.0f, .45f, 3);
    if (const Fit::Put p = f.any(3, .6f, .84f, .5f, .3f, 1.8f)) ladder(k, p.f);
    if (const Fit::Put p = f.any(3, 1.0f, .5f, .5f, .8f, .8f)) pots(k, p.f, 3);
    if (const Fit::Put p = f.stand(1.05f, .42f, .85f, kToFront, .45f, .5f)) {     // somebody's door across two trestles, half planed
        NyPart& q = k.part(p.f);
        crate(q.of(K::SignBoard), p.f, -1.0f, 1.0f, .74f, .79f, -.40f, .40f, kWhitewash, 0);
        crate(q.of(K::Wood), p.f, -.2f, 1.0f, .791f, .794f, -.40f, .1f, kOak * 1.4f, 0);
        for (float x : { -.65f, .65f }) { for (float d : { -.32f, .32f }) beam(q.of(K::Wood), p.f.at(x, .74f, d * .4f), p.f.at(x, 0, d), .025f, kOak); crate(q.of(K::Wood), p.f, x - .03f, x + .03f, .68f, .74f, -.38f, .38f, kOak, 0); }
        crate(q.of(K::Wood), p.f, .15f, .42f, .79f, .87f, -.25f, -.18f, kOak * .7f, 0);
        for (int i = 0; i < 16; ++i) { const Vec3 c = p.f.at(k.g.in(-1.1f, 1.1f), .02f, k.g.in(-.8f, .8f)); rod(q.of(K::Wood), c, c + p.f.r * .06f, .018f, .018f, kOak * 1.6f, 6); }
        k.solid(p.f, -1.0f, 1.0f, 0, .79f, -.40f, .40f);
    }
    for (int i = 0; i < 4; ++i) if (const Fit::Put p = f.any(i & 1 ? 0 : 2, .55f, .55f, .4f, i < 2 ? .06f : .94f, 1.0f)) {      // and their chairs
        const Face c = shifted(p.f, 0, .27f);
        chair(k.part(c), c, i & 1 ? Seat::Slat : Seat::Shell, clothTone(i + 2));
        k.solid(c, -.22f, .22f, 0, .47f, -.22f, .22f);
    }
    k.troughs(room, 3.0f, 70);
}
void groundOf(Storey& k) {
    const Looks l = looks(k);
    GroundLook g;
    g.lobby = look(Vec3(.52f, .48f, .36f), Ground::Checks, Vec3(.46f, .43f, .36f), Vec3(.24f, .08f, .055f), TowerZone::Public);
    g.lobby.f.grain = .5f; g.lobby.f.dress.dado = 1.4f; g.lobby.f.dress.dadoSkin = K::Stone; g.lobby.f.dress.dadoCol = kBottle * 2.4f;
    g.hall = l.plain; g.back = l.plain;
    g.left = "Laundry"; g.right = "Bicycles and prams";
    g.leftLook = look(kTileWhite * .9f, Ground::Checks, kTileWhite * .8f, kSlate * 2.5f, TowerZone::Public); g.leftLook.f.grain = .3f;
    g.rightLook = l.plain; g.rightLook.zone = TowerZone::Public;
    g.metal = kSteel;
    const GroundPlan p = groundFloor(k, g, { "Superintendent", "Workshop", "Boilers", "Switchboard" });
    Storey::Services s = services(k, l);
    s.lobby = g.lobby;
    k.core(s);
    const Box3 b = k.box(p.lobby);
    const Face back = k.wall(p.lobby, 2);
    const float bx = k.x(p.lobby, 2, k.cu + 4.9f);
    mailBoxes(k, back, bx - 1.5f, bx + 1.5f);
    directory(k, back, k.x(p.lobby, 2, k.cu - 5.1f), kBrass);
    Fit f(k, p.lobby);
    f.way(0, .5f * k.t.plan.w, 2.4f, false);
    f.way(2, k.cu - 2.4f, 2.8f, false);
    f.way(2, k.cu + 2.4f, 1.0f); f.way(2, k.cu - 7.75f, 1.0f);
    f.keep({ k.cu + 3.2f, b.v1 - 1.4f, k.cu + 6.6f, b.v1 }); f.keep({ k.cu - 6.3f, b.v1 - 1.6f, k.cu - 4.0f, b.v1 });
    if (p.left >= 0) { f.way(3, k.V0 + 3.4f, 2.4f, false); f.way(1, k.V0 + 3.4f, 2.4f, false); }
    for (int w : { 1, 3 }) if (const Fit::Put q = f.wall(w, 2.0f, .5f, .7f, .9f, .8f)) {
        bench(k.w, q.f, -1.0f, 1.0f, kOak, true);
        hoursOf(k.spot(q.f, -.4f, .28f, w == 1 ? FolkAct::SitPaper : FolkAct::SitTalk, TowerUse::Wait, "tenant"), 9, 19);
        if (w == 3) hoursOf(k.spot(q.f, .4f, .28f, FolkAct::SitTalk, TowerUse::Wait, "tenant"), 9, 12);
    }
    if (const Fit::Put q = f.wall(3, 1.4f, .3f, .8f, .5f, 2.0f)) {
        board(k.w, q.f, 0, 1.0f, 1.3f, .9f, false);
        k.act(q.f, 0, .9f, TowerAct::Read, "Read the tenants' notices", 723, .9f);
    }
    // Where the house sits: old men over a board on one side, whoever has forgotten a key on the other.
    for (float t : { .22f, .78f }) if (const Fit::Put q = f.stand(1.25f, 1.05f, .8f, kToFront, t, .45f)) {
        const Vec3 m = k.t.inPlan(q.f.o);
        rug(k.w, m.x - 1.2f, m.x + 1.2f, m.z - 1.0f, m.z + 1.0f, k.y + .006f, t < .5f ? Vec3(.24f, .05f, .05f) : kBottle * 2.2f, kGold * .7f);
        lowTable(k, m.x, m.z, .34f, .34f, kOak);
        for (float e : { -1.0f, 1.0f }) {
            const Face c = k.at(m.x + e * .80f, m.z, e < 0 ? kToRight : kToLeft);
            chair(k.part(c), c, Seat::Club, t < .5f ? kBottle * 2.4f : Vec3(.30f, .07f, .06f));
            k.solid(c, -.34f, .34f, 0, .42f, -.34f, .30f);
            TowerSpot& who = k.spot(c, 0, 0, t < .5f ? FolkAct::SitTable : e < 0 ? FolkAct::SitPaper : FolkAct::SitPhone, TowerUse::Wait, t < .5f ? "chess player" : "tenant without a key");
            hoursOf(who, t < .5f ? 14.0f : 16.0f, t < .5f ? 21.0f : 23.0f);
        }
        if (t < .5f) chessBoard(k.part(q.f), q.f, .425f);
        if (t < .5f) k.act(shifted(q.f, 0, .75f), 0, 0, TowerAct::Read, "Look at the game of chess", 0, .8f);
        else floorLamp(k, q.f.at(1.0f, 0, -.85f), Vec3(.75f, .62f, .40f), 45);
    }
    for (float u : { -6.0f, 0.0f, 6.0f }) globe(k.w, k.cu + u, b.y1, b.v0 + .5f * (b.v1 - b.v0), .2f, 90, .4f);
    hoursOf(k.spot(k.at(k.cu + 3.2f, b.v0 + 4.0f, kToFront), 0, 0, FolkAct::Sweep, TowerUse::Work, "superintendent"), 6.6f, 7.8f);
    if (p.left >= 0) {
        laundry(k, p.left, 1, k.V0 + 3.4f, 2.4f);
        Fit r(k, p.right);
        r.way(3, k.V0 + 3.4f, 2.4f, false);
        for (int i = 0; i < 12; ++i) {
            const int w = i & 1 ? 3 : 1;
            const Fit::Put q = r.wall(w, i % 3 == 2 ? 1.1f : 1.75f, i % 3 == 2 ? .6f : .45f, .8f, .1f + .15f * (float)(i / 2), .9f);
            if (!q) continue;
            if (i % 3 == 2) pram(k, q.f, clothTone(i)); else bicycle(k, q.f, clothTone(i * 3 + 1));
            if (i == 2) hoursOf(k.spot(q.f, 0, .95f, FolkAct::Kneel, TowerUse::Gaze, "mending a tyre", true), 16, 19);
        }
        k.troughs(p.right, 3.6f, 60, false);
    }
    auto at = [&](int i) { return k.box(p.back[(size_t)i]).u0 + 1.0f; };
    superintendent(k, p.back[0], at(0));
    workshop(k, p.back[1], at(1));
    plantRoom(k, p.back[2], 0);
    switchRoom(k, p.back[3], 0);
}
}

} // namespace homes

const KindRule kPlainFlats = { homes::plansOf, homes::groundOf, homes::floorOf };

} } // namespace pm::nytower
