// NyTowerClinic.cpp - St Brannoc's, the storeys where something is done about it: the front
// door with its flowers and its pharmacy, clinics, pictures of bones, theatres, laboratories;
// and below and above them what keeps a hospital going - kitchens, linen, oxygen, records,
// a chapel, bunks for those who have been up all night. The wards are in NyTowerWard.cpp.
#include "NyTowerWard.h"
#include <cstdio>

namespace pm { namespace nytower { namespace wing {
using namespace nymesh;
using namespace towercore;

namespace {
enum Use { Clinics = 1, Pictures, Theatres, Laboratory, Kitchens, Intensive, Plant, Ward, Children, Maternity, Private, Physio, Quiet, Records };

void plansOf(const TowerAt&, std::vector<TowerStoreyPlan>& all) {
    struct Row { int use; const char* who; TowerZone zone; };
    static const Row rows[] = {
        { Clinics, "OUTPATIENT CLINICS", TowerZone::Public }, { Pictures, "X-RAY AND SCANNING", TowerZone::Public }, { Theatres, "OPERATING THEATRES", TowerZone::Staff },
        { Laboratory, "LABORATORIES", TowerZone::Staff }, { Kitchens, "CANTEEN AND KITCHENS", TowerZone::Public }, { Intensive, "INTENSIVE CARE", TowerZone::Staff },
        { Plant, "LINEN  STERILE STORES  PLANT", TowerZone::Staff }, { Ward, "MEDICAL WARD", TowerZone::Visitors }, { Children, "CHILDREN'S WARD", TowerZone::Visitors },
        { Ward, "SURGICAL WARD", TowerZone::Visitors }, { Maternity, "MATERNITY AND NURSERY", TowerZone::Visitors }, { Ward, "LONG STAY WARD", TowerZone::Visitors },
        { Physio, "PHYSIOTHERAPY", TowerZone::Visitors }, { Records, "RECORDS AND LECTURES", TowerZone::Staff }, { Quiet, "CHAPEL AND DOCTORS' MESS", TowerZone::Visitors }, { Private, "PRIVATE ROOMS", TowerZone::Private },
    };
    constexpr int kRows = (int)(sizeof rows / sizeof rows[0]);
    const int last = (int)all.size() - 2;
    for (int i = 1; i <= last; ++i) {
        const Row& q = i <= kRows ? rows[i - 1] : rows[7 + 2 * (i % 2)];
        TowerStoreyPlan& p = all[(size_t)i];
        p.use = q.use; p.zone = q.zone;
        std::snprintf(p.tenant, sizeof p.tenant, "%s", q.who);
    }
}

void lit(const Den& d, float power = 78, float step = 3.0f) { d.k.troughs(d.room, step, power, !(d.way & 1)); }
void shift(TowerSpot& s, float from, float to) { s.from = from; s.to = to; }
// The same cells without those a floor furnishes itself: kind < 0, handed to `mine`.
template <class Mine> void furnish(Storey& k, const Celled& all, const Care& c, Mine mine) {
    Celled rest;
    for (size_t i = 0; i < all.rooms.size(); ++i) {
        if (all.kinds[i] < 0) mine(all.rooms[i], all.kinds[i]);
        else { rest.rooms.push_back(all.rooms[i]); rest.kinds.push_back(all.kinds[i]); }
    }
    closets(k, rest, c);
}

// ----------------------------------------------------------------- clinics ---
void clinicsFloor(Storey& k, const Care& c, const Ring& r) {
    RoomLook in = c.room;
    in.zone = TowerZone::Visitors;
    // On either side of the core a long waiting hall, consulting rooms along its windows.
    static const char* const front[4] = { "Consulting", "Eyes", "Teeth", "Dressings" };
    static const int kinds[4] = { 0, 1, 3, 5 };
    for (int wall : { 0, 2 }) {
        const Ends e = endsOf(k, r, wall);
        const float D = depthOf(k, r, wall), sun = 4.9f, wait = std::min(5.0f, D - sun - 4.6f);
        const Den h(k, stretch(k, wall, e.a, e.b, sun + kPart, sun + kPart + wait, c.hall, wall ? "Fracture clinic" : "Waiting hall"), across(wall));
        const Celled inner_ = cells(k, wall, e.a, e.b, sun + 2 * kPart + wait, D, wall ? std::vector<Cell>{ { "Plaster room", 1.4f, -2 }, { "", 0, Way }, { "Drugs", .8f, Drugs }, { "Blood", 1.4f, -4 }, { "Notes", 1, Notes }, { "", 0, Way }, { "Plaster room", 1.4f, -2 } }
                                                                                       : std::vector<Cell>{ { "Almoner", 1.2f, Sister }, { "Dressings", 1.4f, -5 }, { "", 0, Way }, { "Notes", 1.1f, Notes }, { "Sluice", .8f, Sluice }, { "Pantry", .9f, Pantry }, { "", 0, Way }, { "Dressings", 1.4f, -5 } }, in, c.hall, wardDoor(c, ""));
        furnish(k, inner_, c, [&](const Den& d, int kind) { treatment(d, c, -kind); });
        int i = 0;
        for (const Bay& q : k.bays(wall, 4.5f, e.a, e.b)) {
            const int sort = wall ? (i % 3 == 1 ? 2 : 0) : (i / 2) % 4;
            const char* name = wall ? (sort ? "Splints" : "Surgeon") : front[sort];
            const Den d(k, k.roomOn(q, wall == 0 ? k.V0 + sun : k.V1 - sun, in, name), across(wall));
            d.door(.80f, wardDoor(c, name));
            treatment(d, c, wall ? sort : kinds[sort]);
            ++i;
        }
        // Rows of seats back to back with the way round them, a desk at either end.
        const float mid = .5f * h.wide;
        for (float s0 = 6.0f; s0 + 4.0f < h.wide - 5.0f; s0 += 5.4f) {
            if (std::fabs(s0 + 2.0f - mid) < 1.0f) continue;
            const Vec3 other = wall ? Vec3(.62f, .34f, .12f) : c.tone * .6f;
            const Face f = h.at(s0 + 2.0f, .5f * h.deep + .30f, Side::Back), g = h.at(s0 + 2.0f, .5f * h.deep - .30f, Side::Door);
            seatRow(k, f, -1.9f, 1.9f, c.tone, other, "outpatient", 8.5f, 16.5f);
            seatRow(k, g, -1.9f, 1.9f, c.tone, other, "outpatient", 8.5f, 16.5f);
        }
        station(k, h.at(3.2f, .5f * h.deep, Side::Hi), 2.4f, c, wall ? "Show where it hurts" : "Give your name and wait", "clinic nurse", wall ? 121 : 120);
        const Run n = h.run(Side::Hi, .8f, h.deep - .8f);
        board(k.w, n.f, n.mid(), 1.1f, std::min(2.2f, n.len()), 1.0f, false);
        k.act(n.f, n.mid(), .9f, TowerAct::Read, wall ? "Read how to use crutches" : "Read what to do about a cough", wall ? 701 : 700, 1.0f);
        signOver(k.w, h.wall(Side::Lo), h.on(Side::Lo, .5f * h.deep), 2.35f, .16f, wall ? "FRACTURES" : "OUTPATIENTS", c.tone, kPaper);
        for (float s : { .33f, .66f }) k.spot(h.at(s * h.wide, .75f, Side::Hi), 0, 0, FolkAct::Talk, TowerUse::Chat, "nurse");
        k.troughs(h.room, 3.4f, 85);
    }
    // The corners: a play corner nobody has tidied, a talk on feeding, an office that finds beds.
    dayRoom(corner(k, r, 0, true, c.soft, "Tea room", wardDoor(c, "TEA")), c, false);
    { const Den d = corner(k, r, 0, false, c.room, "Appointments", wardDoor(c, "APPOINTMENTS"));
      const Box3 b = k.box(d.room);
      DeskField q; q.what = "clerk"; q.chair = c.tone * .6f; q.most = 14; q.partitions = true; q.cloth = c.blanket;
      deskField(k, b.u0 + 1.0f, b.u1 - 1.0f, b.v0 + 1.0f, b.v1 - 2.0f, kToBack, q); lit(d); }
    waitingRoom(k, corner(k, r, 2, true, c.soft, "Results", wardDoor(c, "RESULTS")).room, 0, c.tone, "Ask for your results");
    { const Den d = corner(k, r, 2, false, in, "Hearing", wardDoor(c, "HEARING"));
      // A box one sits in and presses a button at every sound.
      for (int box_ = 0; box_ < (d.deep > 13 ? 2 : 1); ++box_) {
      const float at_ = box_ ? .60f * d.deep : .20f * d.deep + .8f;
      const Face f = d.at(.55f * d.wide, at_, Side::Door);
      Mesh& p = k.part(f).of(K::Plaster);
      crate(p, f, -1.1f, 1.1f, 0, .95f, -1.0f, -.9f, c.blanket, kNoFoot); crate(p, f, -1.1f, 1.1f, 2.05f, 2.15f, -1.0f, 1.0f, c.blanket, 0);
      for (float x : { -1.1f, 1.0f }) { crate(p, f, x, x + .1f, 0, 2.05f, -1.0f, 1.0f, c.blanket, kNoFoot); k.solid(f, x, x + .1f, 0, 2.1f, -1.0f, 1.0f); }
      crate(p, f, -1.1f, -.45f, 0, 2.05f, .9f, 1.0f, c.blanket, kNoFoot); crate(p, f, .45f, 1.1f, 0, 2.05f, .9f, 1.0f, c.blanket, kNoFoot);
      crate(p, f, -1.1f, 1.1f, 1.75f, 2.05f, -1.0f, -.9f, c.blanket, 0);
      k.solid(f, -1.1f, 1.1f, 0, 2.1f, -1.0f, -.9f); k.solid(f, -1.1f, -.45f, 0, 2.1f, .9f, 1.0f); k.solid(f, .45f, 1.1f, 0, 2.1f, .9f, 1.0f);
      const Face s = shifted(f, 0, -.35f);
      chair(k.part(s), s, Seat::Shell, c.tone);
      TowerSpot& t = k.spot(s, 0, 0, FolkAct::Sit, TowerUse::Wait, "outpatient"); shift(t, 9, 16);
      const Face o = d.at(.55f * d.wide, at_ + 2.35f, Side::Back);
      desk(k.w, o, 1.4f, Desk::Clerk, true); deskChair(k.w, shifted(o, 0, -1.22f), c.tone);
      TowerSpot& w = k.spot(shifted(o, 0, -1.22f), 0, 0, FolkAct::SitType, TowerUse::Work, "hearing tester"); w.table = .76f; w.seat = .48f; shift(w, 9, 16.5f);
      if (!box_) k.act(f, 0, .55f, TowerAct::Treat, "Press the button when you hear it", 7, .8f);
      }
      seatRow(k, d.at(d.off(d.shut(), .42f), .5f * d.deep, d.other()), -2.2f, 2.2f, c.tone, c.tone * .6f, "outpatient", 9, 16.5f);
      lit(d); }
    for (int wall : { 1, 3 }) treatment(sideRoom(k, r, wall, in, wall == 1 ? "Eye tests" : "Heart traces", wardDoor(c, wall == 1 ? "EYES" : "HEART")), c, wall == 1 ? 1 : 0);
}

// ---------------------------------------------------------------- pictures ---
// The operator's desk behind the glass, dials and all.
void controls(Storey& k, const Den& b, int pane_, int id, const char* act_, const Care& c) {
    const Face f = k.wall(b.room, pane_);
    NyPart& q = k.part(shifted(f, .5f * f.len));
    Mesh& m = q.of(K::Metal);
    const float x0 = .45f * f.len - 1.3f < .3f ? .3f : .45f * f.len - 1.3f, x1 = std::min(f.len - .3f, x0 + 2.6f);
    crate(m, f, x0, x1, .68f, .78f, .02f, .66f, c.blanket, 0);
    for (float x : { x0 + .1f, x1 - .1f }) crate(m, f, x - .04f, x + .04f, 0, .68f, .06f, .60f, kSteel, kNoFoot);
    k.solid(f, x0, x1, 0, .78f, 0, .66f, Surface::Metal);
    monitorOn(k.w, f, x0 + .45f, .80f, .50f, .22f, 2);
    monitorOn(k.w, f, x1 - .45f, .80f, .50f, .22f, 0);
    for (int i = 0; i < 10; ++i) rod(i % 4 ? m : q.glow, f.at(lerpf(x0 + .75f, x1 - .75f, (float)(i % 5) / 4.0f), .78f, .30f + .14f * (float)(i / 5)), f.at(lerpf(x0 + .75f, x1 - .75f, (float)(i % 5) / 4.0f), .80f, .30f + .14f * (float)(i / 5)), .030f, .030f, i % 4 ? kBlack : Vec3(.9f, .3f, .05f), 8);
    const Face s = sideways(f, .5f * (x0 + x1), 1.10f, 1);
    const Face sits{ s.o, f.r * -1.0f, f.n * -1.0f, 0 };
    deskChair(k.w, sits, c.tone);
    TowerSpot& p = k.spot(sits, 0, 0, FolkAct::SitType, TowerUse::Work, "radiographer"); p.table = .78f; p.seat = .48f; shift(p, 8, 20);
    k.act(f, x1 - .3f, 1.05f, TowerAct::Computer, act_, id, .8f);
    k.lamp(b.u(.5f * b.wide, .5f * b.deep), 2.4f, b.v(.5f * b.wide, .5f * b.deep), 45, 5, kCool);
}
void scanner(Storey& k, const Face& f, const Care& c, bool tunnel) {              // the couch slides in along n
    NyPart& q = k.part(f);
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    const float half = tunnel ? .85f : .38f, r1 = 1.02f, y = 1.06f;
    const Vec3 mid = f.at(0, y, -half);
    annulus(p, mid, f.n, .37f, r1, half, kWhitewash, 26);
    annulus(m, mid + f.n * half, f.n, .37f, .46f, .02f, c.tone, 26);
    annulus(q.glow, mid + f.n * (half + .015f), f.n, .47f, .485f, .006f, Vec3(.2f, .7f, .9f), 26);
    crate(p, f, -1.0f, 1.0f, 0, .32f, -2 * half, 0, kWhitewash * .9f, kNoFoot);
    monitorOn(k.w, f, .74f, 1.42f, .26f, .05f, 0);
    k.solid(f, -1.05f, 1.05f, 0, 2.08f, -2 * half, .03f, Surface::Metal);
    crate(m, f, -.26f, .26f, 0, .62f, .45f, 1.75f, c.blanket, kNoFoot);
    crate(p, f, -.27f, .27f, .74f, .80f, -.35f, 2.30f, kWhitewash, 0);
    crate(p, f, -.24f, .24f, .80f, .85f, -.30f, 2.25f, c.tone * .8f, 0);
    blob(p, f.at(0, .90f, 2.0f), f.r * .2f, kUp * .05f, f.n * .15f, kLinen, 5, 8);
    k.solid(f, -.30f, .30f, 0, .86f, 0, 2.32f, Surface::Metal);
    k.act(sideways(f, -.32f, 1.4f, -1), 0, .55f, TowerAct::Treat, tunnel ? "Lie still in the tunnel" : "Lie down for the scanner", tunnel ? 9 : 8, .9f);
}
void xray(Storey& k, const Face& f, const Care& c) {                             // f: at the middle of the table, looking across it
    NyPart& q = k.part(f);
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    crate(m, f, -.35f, .35f, 0, .72f, -.28f, .28f, kSteel * .8f, kNoFoot);
    crate(m, f, -1.05f, 1.05f, .72f, .83f, -.36f, .36f, kWhitewash, 0);
    crate(p, f, -1.0f, 1.0f, .83f, .87f, -.32f, .32f, kSlate, 0);
    k.solid(f, -1.05f, 1.05f, 0, .87f, -.36f, .36f, Surface::Metal);
    const float up = k.top - k.y;
    for (float d : { -.95f, -.65f }) beam(m, f.at(-1.9f, up - .12f, d), f.at(1.9f, up - .12f, d), .035f, kSteel);
    crate(m, f, -.25f, .25f, up - .32f, up - .15f, -1.0f, -.60f, kSlate * 1.4f, 0);
    rod(m, f.at(0, 1.75f, -.8f), f.at(0, up - .3f, -.8f), .06f, .08f, kChrome, 10);
    beam(m, f.at(0, 1.82f, -.8f), f.at(0, 1.82f, 0), .06f, kWhitewash);
    crate(m, f, -.16f, .16f, 1.72f, 1.94f, -.14f, .18f, kWhitewash, 0);
    lathe(m, f.at(0, 1.48f, .02f), { { .18f, 0 }, { .12f, .14f }, { .14f, .24f } }, c.tone * 1.3f, 12);
    k.act(f, .3f, .85f, TowerAct::Treat, "Have it photographed", 12, .9f);
}
void picturesFloor(Storey& k, const Care& c, const Ring& r) {
    RoomLook dark = c.clean;
    dark.zone = TowerZone::Staff; dark.f.dress.dadoCol = c.tone; dark.ambient = .22f; dark.f.dress.skin = K::Plaster; dark.f.dress.dadoSkin = K::Plaster;
    int n = 0;
    for (int wall : { 0, 2 }) {
        const Ends e = endsOf(k, r, wall);
        const float D = depthOf(k, r, wall), sun = 7.2f, hall = 2.9f;
        const Den h(k, stretch(k, wall, e.a, e.b, sun + kPart, sun + kPart + hall, c.hall, "Waiting"), across(wall));
        const Celled in = cells(k, wall, e.a, e.b, sun + 2 * kPart + hall, D, wall ? std::vector<Cell>{ { "Changing", 1.0f, -1 }, { "", 0, Way }, { "Reading room", 1.8f, -2 }, { "Films", 1.2f, Notes }, { "", 0, Way }, { "Changing", 1.0f, -1 } }
                                                                                       : std::vector<Cell>{ { "Sound pictures", 1.2f, -3 }, { "", 0, Way }, { "Darkroom", 1.0f, -4 }, { "Changing", 1.0f, -1 }, { "Office", 1.1f, Sister }, { "", 0, Way }, { "Sound pictures", 1.2f, -3 } }, dark, c.hall, wardDoor(c, ""));
        furnish(k, in, c, [&](const Den& d, int kind) {
            if (kind == -1) {                                  // booths with a curtain, gowns that do not close
                const Run b = d.run(Side::Back, .1f, d.wide - .1f);
                const int m = std::max(2, (int)(b.len() / 1.1f));
                for (int i = 0; i <= m; ++i) {
                    const float x = lerpf(b.a, b.b, (float)i / (float)m);
                    crate(k.part(shifted(b.f, x)).of(K::Wood), b.f, x - .02f, x + .02f, .1f, 2.05f, .02f, 1.3f, c.blanket, 0);
                    k.solid(b.f, x - .03f, x + .03f, 0, 2.05f, 0, 1.3f);
                    if (i == m) break;
                    const float x1 = lerpf(b.a, b.b, (float)(i + 1) / (float)m);
                    curtain(k.part(shifted(b.f, x)).of(K::Velvet), b.f, x + .04f, i % 2 ? x1 - .04f : x + .35f, .3f, 1.98f, 1.27f, .03f, .15f, c.tone, true);
                    if (i % 2 == 0) bench(k.w, shifted(b.f, 0), x + .08f, x1 - .08f, c.wood, false);
                }
                TowerSpot& s = k.spot(b.f, .5f * (b.a + lerpf(b.a, b.b, 1.0f / (float)m)), .30f, FolkAct::Sit, TowerUse::Wait, "outpatient"); shift(s, 9, 17);
                rail(k.w, d.at(d.wide - 1.0f, .55f, Side::Back), -.6f, .6f, 6, (uint32_t)d.room);
                lit(d, 60);
            } else if (kind == -2) {                           // twenty chests on a lit wall
                const Run b = d.run(Side::Back, .4f, d.wide - .4f);
                const int m = (int)(b.len() / .62f);
                for (int i = 0; i < 2 * m; ++i) lightBox(k, b.f, b.a + .31f + .62f * (float)(i % m), i < m ? .95f : 1.68f, i * 7 % 3 + i % 2);
                for (int i = 0; i < 2; ++i) {
                    const Face t = d.at(d.wide * (i ? .7f : .35f), d.deep - 1.35f, Side::Door);
                    crate(k.part(t).of(K::Wood), t, -.7f, .7f, .70f, .74f, -.32f, .32f, c.wood, 0);
                    crate(k.part(t).of(K::Wood), t, -.6f, .6f, 0, .70f, -.25f, .25f, c.wood * .7f, kNoFoot);
                    k.solid(t, -.7f, .7f, 0, .74f, -.32f, .32f);
                    papers(k.part(t).of(K::Plaster), t, .2f, .74f, 0, 3, (uint32_t)i + 9u);
                    const Face s{ t.at(0, 0, .72f), t.r * -1.0f, t.n * -1.0f, 0 };
                    deskChair(k.w, s, c.tone);
                    TowerSpot& p = k.spot(s, 0, 0, FolkAct::SitRead, TowerUse::Work, "radiologist"); p.table = .74f; p.seat = .48f; shift(p, 9, 18);
                }
                k.act(b.f, b.mid(), .80f, TowerAct::Read, "Hold a film up to the light", 710, 1.2f);
                k.lamp(d.u(.5f * d.wide, d.deep - 1.2f), 1.7f, d.v(.5f * d.wide, d.deep - 1.2f), 40, 6, kCool);
            } else if (kind == -3) {                           // a couch, a machine on wheels, the lights turned low
                const Face f = d.hang(Side::Hi, d.deep - 1.4f);
                couch(k, f, c.tone);
                const Face s = d.at(d.wide - 1.35f, d.deep - .55f, Side::Door);
                crate(k.part(s).of(K::Enamel), s, -.24f, .24f, .10f, .95f, -.28f, .28f, kWhitewash, 0);
                monitorOn(k.w, s, 0, 1.0f, .44f, .1f, 2);
                k.solid(s, -.24f, .24f, 0, 1.3f, -.28f, .28f, Surface::Metal);
                k.act(f, 0, 1.0f, TowerAct::Treat, "Lie down and look at the screen", 13, .8f);
                TowerSpot& p = k.spot(f, .55f * d.toward(f, Side::Door), 1.0f, FolkAct::Counter, TowerUse::Work, "sonographer", true); shift(p, 9, 17); p.table = .8f;
                k.lamp(d.u(1.2f, 1.6f), 2.3f, d.v(1.2f, 1.6f), 40, 6, kCool);
            } else {                                           // red light, three baths, wet films on a line
                const Run b = d.run(Side::Back, .2f, d.wide - .2f);
                buffet(k.w, shifted(b.f, 0, .64f), b.a, b.b, .88f, .62f, K::Stone, kSlate, kSlate * 1.4f, 3);
                NyPart& q = k.part(shifted(b.f, b.mid()));
                for (int i = 0; i < 3; ++i) { const float x = lerpf(b.a + .4f, b.b - .4f, .5f * (float)i); bar(q.of(K::Paper), b.f, x - .24f, x + .24f, .88f, .96f, .10f, .50f, i == 1 ? kRed * .8f : kPaper, 0); }
                beam(q.of(K::Moulded), b.f.at(b.a, 1.95f, .3f), b.f.at(b.b, 1.92f, .3f), .005f, kBlack);
                for (float x = b.a + .2f; x < b.b - .3f; x += .38f) panel(q.of(K::Plaster), b.f, x, x + .28f, 1.58f, 1.92f, .3f, kSlate * 1.3f);
                bar(q.glow, b.f, b.mid() - .10f, b.mid() + .10f, 2.2f, 2.36f, 0, .10f, kNeonRed, 0);
                k.lamp(d.u(.5f * d.wide, d.deep - 1.0f), 2.1f, d.v(.5f * d.wide, d.deep - 1.0f), 40, 6, Vec3(1.0f, .12f, .06f));
                TowerSpot& p = k.spot(b.f, b.mid(), 1.02f, FolkAct::Counter, TowerUse::Work, "darkroom man", true); p.table = .88f; shift(p, 8, 18);
            }
        });
        for (const Bay& q : k.bays(wall, 9.0f, e.a, e.b)) {
            // A narrow booth beside each machine, lead glass between.
            const float v0 = wall == 0 ? k.V0 : k.V1 - sun, v1 = v0 + sun, cut = k.pier(wall, q.a + 2.3f);
            const Den b(k, k.room(q.a, cut - .5f * kPart, v0, v1, dark, "Control booth"), across(wall));
            b.door(.75f, wardDoor(c, "STAFF ONLY"));
            const int sort = n % 4 == 1 ? 1 : n % 4 == 3 ? 2 : 0;
            const Den m(k, k.room(cut + .5f * kPart, q.b, v0, v1, dark, sort == 1 ? "Scanner" : sort == 2 ? "Magnet" : "X-ray room"), across(wall));
            DoorSpec s = wardDoor(c, "KEEP OUT WHEN LIT", false, 1.4f);
            s.casing = kRed; m.door(1.0f, s);
            const float p0 = wall == 0 ? v0 + 1.6f : v0 + 1.6f, p1 = wall == 0 ? v1 - 1.6f : v1 - 1.6f;
            k.pane(b.room, 1, p0, p1, 1.0f, 2.1f, kSteel, 3);
            controls(k, b, 1, 600 + n, sort ? "Work the scanner" : "Take the picture", c);
            const float cs = .5f * m.wide + .35f, cd = .56f * m.deep;
            if (sort) scanner(k, m.at(cs + .1f, m.deep - (sort == 2 ? 2.1f : 1.4f) + (sort == 2 ? 1.7f - .8f : .0f) - .3f, Side::Door), c, sort == 2);
            else {
                xray(k, m.at(cs, cd, Side::Door), c);
                // The stand one leans a chest against, and aprons of lead on their hooks.
                const Run w = m.run(Side::Back, m.wide - 1.5f, m.wide - .7f);
                bar(k.part(shifted(w.f, w.mid())).of(K::Brushed), w.f, w.mid() - .06f, w.mid() + .06f, 0, 2.1f, .02f, .12f, kSteel, kNoFoot);
                bar(k.part(shifted(w.f, w.mid())).of(K::Metal), w.f, w.mid() - .28f, w.mid() + .28f, 1.0f, 1.65f, .12f, .20f, kSlate, 0);
                const Run a = m.run(Side::Hi, .7f, 2.2f);
                for (int i = 0; i < 3; ++i) { const float x = lerpf(a.a + .2f, a.b - .2f, .5f * (float)i); const Vec3 lead = i & 1 ? c.tone * .7f : kNavy * 2.0f; Mesh& p = k.part(shifted(a.f, a.mid())).of(K::Plaster); crate(p, a.f, x - .20f, x + .20f, .62f, 1.42f, .05f, .09f, lead, 0); for (float z : { -.15f, .15f }) beam(p, a.f.at(x + z, 1.40f, .07f), a.f.at(x + .3f * z, 1.66f, .05f), .035f, lead); beam(k.part(shifted(a.f, a.mid())).of(K::Metal), a.f.at(x, 1.66f, 0), a.f.at(x, 1.68f, .10f), .012f, kChrome); }
                lightBox(k, m.wall(Side::Hi), m.on(Side::Hi, 3.0f), 1.3f, n); lightBox(k, m.wall(Side::Hi), m.on(Side::Hi, 3.7f), 1.3f, n + 1);
                basin(k.w, m.hang(Side::Hi, 5.0f), 0, true); trolley(k.w, m.at(m.wide - .45f, 6.2f, Side::Lo), kMint, 1);
            }
            const Face o = m.wall(Side::Door);
            (void)o;
            bar(k.part(h.wall(Side::Back)).glow, h.wall(Side::Back), h.on(Side::Back, m.along(1.0f) - k.box(h.room).u0) - .22f, h.on(Side::Back, m.along(1.0f) - k.box(h.room).u0) + .22f, 2.30f, 2.42f, 0, .05f, kNeonRed * .8f, 0);
            k.troughs(m.room, 3.2f, 62);
            ++n;
        }
        for (float s = 3.4f; s + 3.0f < h.wide - 2.0f; s += 6.2f) {      // seats against the wall, where no door is
            const Face f = h.at(s, .35f, Side::Back);
            bool clear = true;
            for (const TowerDoor& q : k.out.doors) { const Vec3 p = k.t.inPlan(q.middle()); clear = clear && !(std::fabs(p.x - h.u(s, 0)) < 2.2f && std::fabs(p.z - h.v(s, 0)) < .4f); }
            for (const Den& q : in.rooms) (void)q;
            if (clear && k.roomOf(h.u(s, -.8f), h.v(s, -.8f)) >= 0 && k.roomOf(h.u(s - 1.4f, -.8f), h.v(s, -.8f)) == k.roomOf(h.u(s + 1.4f, -.8f), h.v(s, -.8f))) seatRow(k, f, -1.3f, 1.3f, c.tone, c.tone * .6f, "outpatient", 8.5f, 18);
        }
        k.troughs(h.room, 3.2f, 70);
    }
    waitingRoom(k, corner(k, r, 0, true, c.soft, "Reception", wardDoor(c, "X-RAY RECEPTION")).room, 2, c.tone, "Hand in the doctor's note");
    { const Den d = corner(k, r, 0, false, c.room, "Conference", wardDoor(c, "CONFERENCE")); meetingRoom(k, d.room, d.way, c.wood, c.tone);
      const Run w = d.run(d.shut(), 2.0f, d.deep - 1.0f); for (int i = 0; i < 5; ++i) lightBox(k, w.f, w.a + .5f + .7f * (float)i, 1.2f, i); }
    { const Den d = corner(k, r, 2, true, c.plain, "Magnet plant", wardDoor(c, "PLANT", true)); plantRoom(k, d.room, d.way); }
    { const Den d = corner(k, r, 2, false, c.room, "Films", wardDoor(c, "FILMS")); storeRoom(k, d.room, d.way, 2); }
    treatment(sideRoom(k, r, 1, c.room, "Injections", wardDoor(c, "INJECTIONS")), c, 4);
    { const Den d = sideRoom(k, r, 3, c.room, "Staff room", wardDoor(c, "STAFF")); kitchenette(k, d.room, d.way, c.tone); }
}

// ---------------------------------------------------------------- theatres ---
void theatreOn(const Den& d, const Care& c, int which) {
    Storey& k = d.k;
    const float s = .5f * d.wide, at_ = .52f * d.deep;
    const Face t = d.at(s, at_, Side::Door);
    operatingTable(k.w, t);
    theatreLamp(k.w, t.at(0, k.top - k.y, .15f), 1.05f);
    vitals(k.w, d.at(s + 1.0f, at_ + 1.35f, Side::Lo), 0, 0);
    drip(k.w, d.at(s - .75f, at_ + 1.2f, Side::Door), 0, 0);
    trolley(k.w, d.at(s + 1.5f, at_ - .5f, Side::Lo), kMint, 2);
    trolley(k.w, d.at(s - 1.6f, at_ + .3f, Side::Hi), kMint, 2);
    // The machine that puts one to sleep, at the head.
    const Face a = d.at(s, at_ + 1.72f, Side::Door);
    NyPart& q = k.part(a);
    Mesh& m = q.of(K::Metal);
    crate(m, a, -.38f, .38f, .10f, .98f, -.24f, .24f, c.tone * 1.3f, 0);
    crate(m, a, -.38f, .38f, .98f, 1.48f, -.24f, .02f, kWhitewash, 0);
    for (int i = 0; i < 3; ++i) rod(m, a.at(-.24f + .24f * (float)i, 1.30f, .02f), a.at(-.24f + .24f * (float)i, 1.30f, .04f), .075f, .075f, kPaper, 11);
    lathe(q.of(K::Moulded), a.at(.2f, .98f, .13f), { { .08f, 0 }, { .09f, .04f }, { .07f, .07f }, { .09f, .11f }, { .07f, .14f }, { .09f, .18f }, { .05f, .22f } }, kBlack * 1.6f, 9);
    k.solid(a, -.38f, .38f, 0, 1.48f, -.24f, .24f, Surface::Metal);
    if (which & 1) {                                           // the one for hearts has a pump the size of a piano
        const Face p = d.at(s + 1.9f, at_ + .9f, Side::Lo);
        NyPart& o = k.part(p);
        crate(o.of(K::Brushed), p, -.7f, .7f, .10f, .85f, -.3f, .3f, kSteel, 0);
        for (int i = 0; i < 4; ++i) { annulus(o.of(K::Metal), p.at(-.51f + .34f * (float)i, .96f, 0), kUp, .03f, .14f, .09f, i & 1 ? kWhitewash : c.tone, 14); rod(o.of(K::Plaster), p.at(-.51f + .34f * (float)i, 1.05f, 0), p.at(-.42f + .34f * (float)i, 1.05f, .2f), .016f, .016f, kRed, 6); }
        k.solid(p, -.7f, .7f, 0, 1.0f, -.3f, .3f, Surface::Metal);
    }
    const Run b = d.run(Side::Lo, 2.2f, d.deep - .8f);
    cupboard(k, b.f, b.a, b.b, kSteel * 1.1f, (uint32_t)which * 3u + 1u);
    for (int i = 0; i < 2; ++i) lightBox(k, d.wall(Side::Door), d.on(Side::Door, .44f * d.wide + .7f * (float)i), 1.35f, which + i);
    clockOn(k.w, d.wall(Side::Door), d.on(Side::Door, .72f * d.wide), 2.35f, .22f);
    static const char* const who[4] = { "surgeon", "theatre nurse", "second surgeon", "anaesthetist" };
    const float px[4] = { -.62f, .64f, .62f, -.5f }, pd[4] = { .1f, .1f, -.55f, -1.45f };
    for (int i = 0; i < 4; ++i) {
        const Face p = i == 3 ? d.at(s - .72f, at_ + 1.55f, Side::Hi) : sideways(t, px[i], pd[i], px[i] < 0 ? 1.0f : -1.0f);
        TowerSpot& o = k.spot(p, 0, 0, i == 3 ? FolkAct::Stand : FolkAct::Counter, TowerUse::Work, who[i]);
        shift(o, 8.0f + .25f * (float)which, which == 3 ? 23.0f : 15.5f + (float)which); if (i < 3) o.table = .92f;
    }
    if (which == 0) k.act(sideways(t, -.62f, .75f, -1), 0, 0, TowerAct::Treat, "Hand the surgeon what he asks for", 14, .8f);
    k.troughs(d.room, 3.4f, 70);
}
void scrubRoom(const Den& d, int pane_, const Care& c) {        // a trough under taps one works with the elbow, a window on the table
    Storey& k = d.k;
    const Run w = d.run(Side::Back, .2f, d.wide - .2f);
    NyPart& q = k.part(shifted(w.f, w.mid()));
    Mesh& m = q.of(K::Metal);
    bar(m, w.f, w.a, w.b, .70f, .98f, 0, .55f, kSteel, kNoTop);
    bar(m, w.f, w.a + .04f, w.b - .04f, .80f, .81f, .04f, .51f, kSteel * .6f, 0);
    const int n = std::max(2, (int)(w.len() / .8f));
    for (int i = 0; i < n; ++i) {
        const float x = lerpf(w.a, w.b, ((float)i + .5f) / (float)n);
        rod(m, w.f.at(x, 1.20f, 0), w.f.at(x, 1.20f, .16f), .016f, .016f, kChrome, 6); rod(m, w.f.at(x, 1.20f, .16f), w.f.at(x, 1.10f, .24f), .016f, .014f, kChrome, 6);
        beam(m, w.f.at(x + .1f, 1.24f, .02f), w.f.at(x + .12f, 1.22f, .32f), .010f, kChrome);
        bar(q.of(K::Plaster), w.f, x - .22f, x - .12f, 1.18f, 1.36f, 0, .09f, kMint, 0);
    }
    k.solid(w.f, w.a, w.b, 0, .98f, 0, .56f, Surface::Metal);
    k.act(w.f, w.mid(), .95f, TowerAct::Wash, "Scrub to the elbows", 3, .7f);
    TowerSpot& s = k.spot(w.f, w.a + .4f, .92f, FolkAct::Counter, TowerUse::Work, "surgeon", true); s.table = .95f; shift(s, 7.5f, 9);
    const Face g = k.wall(d.room, across(pane_));
    rail(k.w, shifted(g, .5f * g.len, .42f), -.7f, .7f, 5, (uint32_t)d.room + 3u);
    (void)c;
    lit(d, 55);
}
void theatresFloor(Storey& k, const Care& c, const Ring& r) {
    RoomLook th = c.clean;
    th.f.dress.dado = 2.2f;
    const Ends e = endsOf(k, r, 0);
    const float D = depthOf(k, r, 0), sun = 7.3f, hall = 2.7f;
    const Den h(k, stretch(k, 0, e.a, e.b, sun + kPart, sun + kPart + hall, c.clean, "Clean corridor"), 2);
    furnish(k, cells(k, 0, e.a, e.b, sun + 2 * kPart + hall, D, { { "Instruments", 1.3f, -1 }, { "", 0, Way }, { "Gowns", 1, Linen }, { "Anaesthetics", 1.1f, Drugs }, { "Sister", 1.1f, Sister }, { "Blood", .9f, -2 }, { "", 0, Way }, { "Instruments", 1.3f, -1 } }, c.clean, c.hall, wardDoor(c, "")), c, [&](const Den& d, int kind) {
        if (kind == -2) { const Run b = d.run(Side::Back, .2f, d.wide - .2f); for (float x = b.a + .45f; x < b.b - .3f; x += .85f) fridge(k, b.f, x, kRed * .8f); k.spot(b.f, b.mid(), 1.1f, FolkAct::Shelf, TowerUse::Work, "theatre porter", true); lit(d, 60); return; }
        const Box3 b = k.box(d.room);
        racks(k, b.u0 + .1f, b.u1 - .1f, b.v0 + 1.3f, b.v1 - .1f, false, 0);
        const Face t = d.at(d.wide - .55f, .60f, Side::Back);
        trolley(k.w, t, kMint, 2);
        lit(d, 60);
    });
    int n = 0;
    for (const Bay& q : k.bays(0, 10.2f, e.a, e.b)) {
        const float cut = k.pier(0, q.b - 2.7f);
        const Den d(k, k.room(q.a, cut - .5f * kPart, k.V0, k.V0 + sun, th, "Operating theatre"), 2), s(k, k.room(cut + .5f * kPart, q.b, k.V0, k.V0 + sun, c.clean, "Scrub room"), 2);
        char name[24];
        std::snprintf(name, sizeof name, "THEATRE %d", n + 1);
        d.door(1.1f, wardDoor(c, name, false, 1.5f));
        s.door(.75f, wardDoor(c, "SCRUB"));
        k.door(d.room, 1, k.V0 + sun - 1.2f, wardDoor(c, "", false, 1.0f));
        k.pane(s.room, 3, k.V0 + 1.8f, k.V0 + 4.4f, 1.1f, 2.1f, kSteel, 2);
        theatreOn(d, c, n);
        scrubRoom(s, 3, c);
        ++n;
    }
    k.troughs(h.room, 3.2f, 70);
    trolley(k.w, h.at(.5f * h.wide, .45f, Side::Back), kMint, 2);
    // The back: where one wakes, and where one lies counting tiles before.
    const Ends g = endsOf(k, r, 2);
    const float B = depthOf(k, r, 2), half = k.pier(2, g.a + .62f * (g.b - g.a));
    {
        const Den o(k, stretch(k, 2, g.a, half, 0, B, c.ward, "Recovery"), 0);
        o.door(.15f * o.wide, wardDoor(c, "RECOVERY", false, 1.5f)); o.door(.85f * o.wide, wardDoor(c, "RECOVERY", false, 1.5f));
        BedLook b; b.who = "patient, still asleep"; b.wired = true; b.perSide = 2; b.open = .75f; b.full = .7f;
        bedBays(o, c, 2, k.bays(2, 6.7f, g.a, half), b);
        station(k, o.at(.5f * o.wide, 7.4f, Side::Back), 4.6f, c, "Ask whether it went well", "recovery nurse", 130);
        // Beds with their sides up, waiting for whoever is next.
        for (int i = 0; i < 3; ++i) { const Face f = o.hang(Side::Door, (.32f + .17f * (float)i) * o.wide); Patient p; p.empty = true; p.blanket = kLinen; p.side = 1; sickBed(k, f, p); }
        lit(o, 85);
    }
    {
        const Den o(k, stretch(k, 2, half, g.b, 0, B, c.ward, "Before the operation"), 0);
        o.door(.9f, wardDoor(c, "ADMISSION", false, 1.5f));
        BedLook b; b.who = "patient before an operation"; b.perSide = 2;
        bedBays(o, c, 2, k.bays(2, 6.7f, half, g.b), b);
        seatRow(k, o.at(.62f * o.wide, 4.6f, Side::Door), -2.2f, 2.2f, c.tone, c.tone * .6f, "relative", 8, 20);
        reception(k, o.at(.62f * o.wide, 2.7f, Side::Back), 2.6f, c.tone, kWhitewash, "Ask when it will be your turn", "ward clerk");
        lit(o, 80);
    }
    { const Den d = corner(k, r, 0, true, c.soft, "Surgeons' room", wardDoor(c, "SURGEONS")); dayRoom(d, c, false); }
    { const Den d = corner(k, r, 0, false, c.tiled, "Changing", wardDoor(c, "CHANGING")); lockerRoom(k, d.room, d.way, kMint * .9f); }
    { const Den d = corner(k, r, 2, true, c.plain, "Theatre stores", wardDoor(c, "STORES")); storeRoom(k, d.room, d.way, 0); }
    waitingRoom(k, corner(k, r, 2, false, c.soft, "Relatives", wardDoor(c, "RELATIVES")).room, 0, c.tone);
    treatment(sideRoom(k, r, 1, c.clean, "Small operations", wardDoor(c, "SMALL OPERATIONS")), c, 5);
    { const Den d = sideRoom(k, r, 3, c.clean, "Frozen sections", wardDoor(c, "SECTIONS"));
      const Run b = d.run(Side::Back, .6f, d.wide - .6f);
      buffet(k.w, shifted(b.f, 0, .7f), b.a, b.b, .92f, .68f, K::Metal, kSteel, kWhitewash, 6);
      TowerSpot& s = k.spot(b.f, b.mid(), 1.1f, FolkAct::Counter, TowerUse::Work, "pathologist", true); s.table = .92f; shift(s, 8, 18);
      cupboard(k, d.wall(Side::Hi), d.run(Side::Hi, 1.2f, 4.0f).a, d.run(Side::Hi, 1.2f, 4.0f).b, kSteel, 3); lit(d); }
}

// -------------------------------------------------------------- laboratory ---
void microscope(Mesh& m, const Vec3& o, const Face& f) {
    const Face g{ o, f.r, f.n, 0 };
    crate(m, g, -.08f, .08f, 0, .03f, -.11f, .11f, kBlack, 0);
    beam(m, g.at(0, .03f, -.08f), g.at(0, .28f, -.09f), .022f, kWhitewash);
    crate(m, g, -.07f, .07f, .12f, .135f, -.06f, .08f, kBlack, 0);
    rod(m, g.at(0, .16f, .01f), g.at(0, .28f, 0), .022f, .028f, kSteel, 7);
    rod(m, g.at(0, .28f, 0), g.at(0, .38f, .10f), .026f, .020f, kBlack, 7);
}
void labBench(Storey& k, const Face& f, float half, const Care& c, int sort) {   // worked at from both sides, a shelf down the middle
    NyPart& q = k.part(f);
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster), &o = q.of(K::Wood);
    crate(o, f, -half + .05f, half - .05f, .08f, .88f, -.62f, .62f, lerp(c.tone, kWhitewash, .5f), kNoFoot);
    crate(q.of(K::Stone), f, -half, half, .88f, .92f, -.70f, .70f, kSlate, 0);
    k.solid(f, -half, half, 0, .92f, -.68f, .68f);
    for (float y : { 1.28f, 1.62f }) crate(m, f, -half + .2f, half - .5f, y, y + .02f, -.16f, .16f, kSteel, 0);
    for (float x : { -half + .22f, 0.0f, half - .52f }) beam(m, f.at(x, .92f, 0), f.at(x, 1.75f, 0), .016f, kSteel);
    k.solid(f, -half + .2f, half - .5f, .92f, 1.7f, -.10f, .10f, Surface::ThinMetal);
    for (int i = 0; i < (int)(half * 9); ++i) {
        const float x = k.g.in(-half + .3f, half - .6f), y = i & 1 ? 1.30f : 1.64f;
        bottleAt(p, f.at(x, y, k.g.in(-.08f, .08f)), k.g.in(.12f, .24f), k.g.chance(.4f) ? Vec3(.26f, .12f, .04f) : k.g.chance(.5f) ? Vec3(.10f, .30f, .46f) : kPaper);
    }
    crate(m, f, half - .42f, half - .06f, .921f, .926f, -.20f, .20f, kSteel * .5f, 0);         // a sink at the end
    rod(m, f.at(half - .24f, .92f, 0), f.at(half - .24f, 1.24f, 0), .014f, .014f, kChrome, 6);
    const int per = std::max(1, (int)(2 * half / 1.6f));
    for (float s : { -1.0f, 1.0f }) for (int i = 0; i < per; ++i) {
        const float x = lerpf(-half + .4f, half - .6f, ((float)i + .5f) / (float)per);
        switch ((i + sort + (s > 0)) % 4) {
        case 0: microscope(m, f.at(x, .92f, s * .42f), Face{ f.o, f.r * s, f.n * s, 0 }); break;
        case 1:                                                // a rack of tubes
            crate(o, f, x - .16f, x + .16f, .92f, .96f, s * .42f - .05f, s * .42f + .05f, kOak, 0);
            for (int t = 0; t < 6; ++t) rod(p, f.at(x - .13f + .052f * (float)t, .93f, s * .42f), f.at(x - .13f + .052f * (float)t, 1.09f, s * .42f), .012f, .012f, t % 3 ? kRed : Vec3(.60f, .46f, .12f), 6);
            break;
        case 2:                                                // what spins them
            rod(m, f.at(x, .92f, s * .42f), f.at(x, 1.16f, s * .42f), .18f, .18f, kWhitewash, 14); rod(m, f.at(x, 1.16f, s * .42f), f.at(x, 1.20f, s * .42f), .15f, .13f, c.tone, 14);
            break;
        default:                                               // dishes in piles
            for (int t = 0; t < 3; ++t) for (int u = 0; u < 2 + (t + i) % 3; ++u) rod(p, f.at(x - .15f + .14f * (float)t, .925f + .02f * (float)u, s * .44f), f.at(x - .15f + .14f * (float)t, .94f + .02f * (float)u, s * .44f), .055f, .055f, lerp(kPaper, Vec3(.5f, .2f, .12f), .3f * (float)(u % 3)), 9);
        }
        const Face h{ f.at(x, 0, s * 1.0f), f.r * -s, f.n * -s, 0 };
        if ((i + (s > 0)) % 2 == 0) {
            chair(k.part(h), h, Seat::Stool, c.tone);
            TowerSpot& w = k.spot(h, 0, 0, FolkAct::SitStool, TowerUse::Work, "technician"); w.seat = .74f; w.table = .92f; w.tableAt = .32f; shift(w, 8, 17.5f);
        } else { TowerSpot& w = k.spot(h, 0, 0, FolkAct::Counter, TowerUse::Work, "chemist"); w.table = .92f; shift(w, 9, 18); }
    }
}
void sterilisers(const Den& d, const Care& c) {                 // round doors like a submarine's; what goes in dirty comes out wrapped
    Storey& k = d.k;
    const Side g = d.shut();
    const Run w = d.run(g, 2.0f, d.deep - .5f);
    const int n = std::max(1, (int)(w.len() / 1.7f));
    for (int i = 0; i < n; ++i) {
        const float x = lerpf(w.a, w.b, ((float)i + .5f) / (float)n);
        NyPart& q = k.part(shifted(w.f, x));
        Mesh& m = q.of(K::Metal);
        bar(m, w.f, x - .72f, x + .72f, 0, 2.2f, .02f, .80f, kSteel, kNoFoot);
        annulus(m, w.f.at(x, 1.12f, .86f), w.f.n, .0f, .52f, .06f, kSteel * 1.2f, 20);
        annulus(m, w.f.at(x, 1.12f, .94f), w.f.n, .24f, .28f, .02f, c.tone, 16);
        for (int s = 0; s < 3; ++s) { const float a = PI * (float)s / 3.0f; beam(m, w.f.at(x + .26f * std::cos(a), 1.12f + .26f * std::sin(a), .94f), w.f.at(x - .26f * std::cos(a), 1.12f - .26f * std::sin(a), .94f), .014f, c.tone); }
        gauge(q, shifted(w.f, 0, .80f), x - .35f, 1.88f, 0, .10f); gauge(q, shifted(w.f, 0, .80f), x + .05f, 1.88f, 0, .10f);
        bar(q.glow, w.f, x + .35f, x + .42f, 1.85f, 1.92f, .80f, .82f, i & 1 ? kNeonGreen * .5f : kNeonGold * .6f, 0);
        k.solid(w.f, x - .72f, x + .72f, 0, 2.2f, 0, .98f, Surface::Metal);
    }
    for (int i = 0; i < 3; ++i) {
        const float at_ = 3.6f + 3.2f * (float)i;
        if (at_ > d.deep - 1.4f) break;
        const Face t = d.at(d.off(d.other(), .5f * (d.wide - 1.6f)), at_, Side::Door);
        crate(k.part(t).of(K::Brushed), t, -1.2f, 1.2f, .88f, .92f, -.5f, .5f, kSteel, 0);
        for (float x : { -1.1f, 1.1f }) for (float z : { -.42f, .42f }) rod(k.part(t).of(K::Brushed), t.at(x, 0, z), t.at(x, .88f, z), .025f, .025f, kSteel, 6);
        for (int j = 0; j < 7; ++j) crate(k.part(t).of(K::Linen), t, -1.05f + .30f * (float)j, -.82f + .30f * (float)j, .92f, 1.0f + .05f * (float)(j % 3), -.22f, .16f, j % 3 ? kMint : kLinen, kNoFoot);
        k.solid(t, -1.2f, 1.2f, 0, .92f, -.5f, .5f, Surface::Metal);
        for (float x : { -.5f, .6f }) { if (i == 1 && x < 0) continue; TowerSpot& s = k.spot(t, x, .76f, FolkAct::Counter, TowerUse::Work, "packer", true); s.table = .92f; shift(s, 6, 15); }
    }
    k.act(w.f, w.mid(), 1.35f, TowerAct::Read, "Read the pressure", 730, 1.0f);
    lit(d, 75);
}
void laboratoryFloor(Storey& k, const Care& c, const Ring& r) {
    RoomLook l = c.clean;
    l.f.dress.dado = 0; l.f.dress.skin = K::Plaster; l.f.dress.wall = kWhitewash; l.f.ground = Ground::Tiles; l.f.fa = Vec3(.50f, .52f, .52f); l.f.grain = .8f; l.blind = Blind::Venetian;
    const Ends e = endsOf(k, r, 0);
    const float D = depthOf(k, r, 0);
    // Three laboratories, one behind glass from the other.
    const std::vector<Bay> labs = k.bays(0, 14.0f, e.a, e.b);
    static const char* const names[4] = { "Blood", "Chemistry", "Germs", "Tissue" };
    std::vector<Den> rooms;
    for (size_t i = 0; i < labs.size(); ++i) {
        const Den d(k, k.roomOn(labs[i], k.V0 + D, l, names[i % 4]), 2);
        DoorSpec s = wardDoor(c, names[i % 4], false, 1.2f);
        d.door(1.0f, s);
        k.pane(d.room, 2, k.box(d.room).u0 + 2.4f, k.box(d.room).u1 - .8f, 1.0f, 2.3f, kSteel, 6);
        if (i) k.pane(d.room, 3, k.V0 + 1.5f, k.V0 + D - 3.4f, 1.0f, 2.3f, kSteel, 6);
        const int rows = std::max(1, (int)((d.deep - 3.6f) / 3.1f));
        for (int j = 0; j < rows; ++j) labBench(k, d.at(.5f * d.wide - .2f, 3.0f + 3.1f * (float)j, Side::Door), .5f * d.wide - 1.6f, c, (int)i + j);
        const Run w = d.run(Side::Hi, .5f, 2.6f);
        if (i + 1 == labs.size()) { cupboard(k, w.f, w.a, w.b, c.blanket, 11); }
        const Face f = d.at(.5f * d.wide + .6f, d.deep - .85f, Side::Door);
        if (i == 2) {                                          // the hood with the draught
            crate(k.part(f).of(K::Metal), f, -1.1f, 1.1f, 0, .90f, -.40f, .40f, c.blanket, kNoFoot);
            crate(k.part(f).of(K::Enamel), f, -1.1f, 1.1f, 1.75f, 2.35f, -.40f, .40f, kWhitewash, 0);
            for (float x : { -1.1f, 1.04f }) crate(k.part(f).of(K::Enamel), f, x, x + .06f, .90f, 1.75f, -.40f, .40f, kWhitewash, 0);
            panel(k.part(f).glow, f, -1.0f, 1.0f, 1.65f, 1.70f, -.30f, kCool);
            duct(k.w, f.at(0, 2.35f, 0), f.at(0, k.top - k.y, 0), .16f, kSteel);
            k.solid(f, -1.1f, 1.1f, 0, 2.35f, -.4f, .4f, Surface::Metal);
            TowerSpot& p = k.spot(f, 0, .75f, FolkAct::Counter, TowerUse::Work, "bacteriologist", true); p.table = .9f; shift(p, 9, 18);
        }
        k.act(d.at(.5f * d.wide - .2f, 3.0f, Side::Door), 0, 1.02f, i == 1 ? TowerAct::Coffee : TowerAct::Read, i == 0 ? "Look down the microscope" : i == 1 ? "Drink the coffee kept in a beaker" : "Read the label on the dish", i == 1 ? 1 : 731 + (int)i, .8f);
        lit(d, 85, 3.2f);
        rooms.push_back(d);
    }
    // The back: the clean half of the house's laundry of steel, blood in glass, the hospital's own chemist.
    const Ends g = endsOf(k, r, 2);
    const float B = depthOf(k, r, 2);
    const std::vector<Bay> back = k.bays(2, 10.5f, g.a, g.b);
    static const char* const what[4] = { "Sterile supply", "Blood bank", "Dispensary", "Cold room" };
    for (size_t i = 0; i < back.size(); ++i) {
        const int sort = (int)i % 4;
        const Den d(k, k.roomOn(back[i], k.V1 - B, l, what[sort]), 0);
        d.door(1.0f, wardDoor(c, what[sort], sort == 3, 1.2f));
        if (sort == 0) sterilisers(d, c);
        else if (sort == 1) {
            for (Side s : { Side::Lo, Side::Hi }) { const Run w = d.run(s, 2.0f, d.deep - 1.4f); for (float x = w.a + .5f; x < w.b - .3f; x += .95f) fridge(k, w.f, x, kRed * (s == Side::Lo ? .8f : .6f)); }
            for (int j = 0; j < 3 && 4.4f + 3.8f * (float)j < d.deep - 1.6f; ++j) labBench(k, d.at(.5f * d.wide, 4.4f + 3.8f * (float)j, Side::Door), 2.0f, c, j);
            k.act(d.hang(Side::Hi, 3.0f), 0, 1.3f, TowerAct::Read, "Read whose blood it is", 735, 1.0f);
            lit(d, 80);
        } else if (sort == 2) {                                // pills counted by hand, shelves to the ceiling
            for (Side s : { Side::Lo, Side::Hi }) { const Run w = d.run(s, 2.0f, d.deep - 1.0f); stock(k.w.h, w.f, w.a, w.b, .3f, 5, .36f, .30f, s == Side::Lo ? Goods::Bottles : Goods::Boxes, c.wood); k.solid(w.f, w.a, w.b, 0, 2.2f, 0, .32f); }
            for (int j = 0; j < 3 && 4.4f + 3.8f * (float)j < d.deep - 1.6f; ++j) labBench(k, d.at(.5f * d.wide, 4.4f + 3.8f * (float)j, Side::Door), 2.3f, c, j + 1);
            lit(d, 80);
        } else {                                               // drawers with a name on each; nobody stays long
            const Run w = d.run(d.shut(), 1.9f, d.deep - .8f);
            const int n = std::max(2, (int)(w.len() / .85f));
            NyPart& q = k.part(shifted(w.f, w.mid()));
            for (int j = 0; j < 3 * n; ++j) {
                const float x = lerpf(w.a, w.b, (float)(j % n) / (float)n), y = .10f + .68f * (float)(j / n);
                bar(q.of(K::Brushed), w.f, x + .02f, x + w.len() / (float)n - .02f, y, y + .64f, .02f, .60f, kSteel * (.95f + .05f * (float)(j % 3)), 0);
                bar(q.of(K::Chrome), w.f, x + .30f, x + .52f, y + .34f, y + .38f, .60f, .65f, kChrome, 0);
                panel(q.of(K::Paper), w.f, x + .34f, x + .50f, y + .46f, y + .54f, .605f, kPaper);
            }
            k.solid(w.f, w.a, w.b, 0, 2.15f, 0, .62f, Surface::Metal);
            for (int j = 0; j < 3; ++j) {
            const Face t = d.at(.42f * d.wide, 3.0f + (d.deep - 5.0f) * .5f * (float)j, Side::Hi);
            crate(k.part(t).of(K::Brushed), t, -.42f, .42f, .82f, .90f, -1.05f, 1.05f, kSteel, 0); crate(k.part(t).of(K::Brushed), t, -.12f, .12f, 0, .82f, -.4f, .4f, kSteel * .8f, kNoFoot);
            if (j != 1) blob(k.part(t).of(K::Linen), t.at(0, .98f, 0), t.r * .30f, kUp * .15f, t.n * .92f, kLinen, 7, 12);
            k.solid(t, -.42f, .42f, 0, 1.0f, -1.05f, 1.05f, Surface::Metal);
            }
            k.act(w.f, w.mid(), .95f, TowerAct::Read, "Read the names on the drawers", 736, 1.0f);
            k.lamp(d.u(.5f * d.wide, .5f * d.deep), 2.6f, d.v(.5f * d.wide, .5f * d.deep), 90, 9, kCool);
            tubes(k.w, d.u(.5f * d.wide, .5f * d.deep), k.box(d.room).y1, d.v(.5f * d.wide, .5f * d.deep), 1.3f, true, 0);
        }
    }
    { const Den d = corner(k, r, 0, true, c.room, "Samples in", wardDoor(c, "SAMPLES")); mailRoom(k, d.room, d.way); }
    { const Den d = corner(k, r, 0, false, c.soft, "Professor", wardDoor(c, "PROFESSOR")); OfficeLook o; o.desk = Desk::Boss; o.books = o.rug = o.sofa = true; o.what = "professor"; o.from = 10; o.to = 19; privateOffice(k, d.room, 0, d.way, o); skeleton(k, d.at(d.wide - .5f, d.deep - .6f, Side::Door)); }
    { const Den d = corner(k, r, 2, true, l, "Animal house", wardDoor(c, "ANIMALS", true));
      for (Side s : { Side::Door, d.shut() }) {                // mice, in racks, on wheels some of them
          const Run w = d.run(s, 2.2f, (s == Side::Door ? d.wide : d.deep) - 1.2f);
          const int n = std::max(2, (int)(w.len() / .5f));
          NyPart& q = k.part(shifted(w.f, w.mid()));
          for (int j = 0; j < 4 * n; ++j) {
              const float x = lerpf(w.a, w.b, (float)(j % n) / (float)n), y = .30f + .44f * (float)(j / n);
              crate(q.of(K::Metal), w.f, x + .02f, x + .44f, y, y + .02f, .05f, .48f, kSteel, 0); crate(q.of(K::Plaster), w.f, x + .03f, x + .43f, y + .02f, y + .09f, .06f, .47f, Vec3(.48f, .34f, .18f), 0);
              for (int b = 0; b < 6; ++b) beam(q.of(K::Chrome), w.f.at(x + .04f + .075f * (float)b, y + .02f, .48f), w.f.at(x + .04f + .075f * (float)b, y + .32f, .48f), .004f, kChrome);
              if (j % 3) blob(q.of(K::Paper), w.f.at(x + k.g.in(.12f, .32f), y + .12f, k.g.in(.2f, .4f)), w.f.r * .045f, kUp * .025f, w.f.n * .025f, j % 2 ? kPaper : kWalnut, 4, 6);
          }
          k.solid(w.f, w.a, w.b, 0, 2.05f, 0, .5f, Surface::ThinMetal);
      }
      for (int j = 0; j < 2; ++j) labBench(k, d.at(.5f * d.wide, 4.6f + 3.8f * (float)j, Side::Door), 2.3f, c, 2 * j);      // where they are weighed
      TowerSpot& p = k.spot(d.hang(Side::Door, .5f * d.wide), 0, .95f, FolkAct::Shelf, TowerUse::Work, "keeper of the mice", true); shift(p, 7, 14);
      lit(d, 70); }
    { const Den d = corner(k, r, 2, false, c.plain, "Gas and glass", wardDoor(c, "STORES")); storeRoom(k, d.room, d.way, 3); }
    { const Den d = sideRoom(k, r, 1, c.room, "Results", wardDoor(c, "RESULTS")); const Box3 b = k.box(d.room); DeskField q; q.what = "typist"; q.chair = c.tone; q.most = 8; deskField(k, b.u0 + 1.9f, b.u1 - .8f, b.v0 + 1.0f, b.v1 - 1.0f, kToLeft, q); lit(d); }
    treatment(sideRoom(k, r, 3, c.room, "Blood taking", wardDoor(c, "BLOOD TAKING")), c, 4);
}

// ---------------------------------------------------------------- kitchens ---
void rangeRow(Storey& k, const Face& f, float half) {            // stoves back to back under a hood
    NyPart& q = k.part(f);
    Mesh& m = q.of(K::Metal);
    crate(m, f, -half, half, .10f, .90f, -.75f, .75f, kSteel, kNoFoot);
    crate(m, f, -half, half, .90f, .93f, -.75f, .75f, kIron * 2, 0);
    const int n = std::max(2, (int)(2 * half / .8f));
    for (float s : { -1.0f, 1.0f }) for (int i = 0; i < n; ++i) {
        const float x = lerpf(-half, half, ((float)i + .5f) / (float)n);
        annulus(q.glow, f.at(x, .94f, s * .38f), kUp, .07f, .13f, .006f, i % 3 ? Vec3(.10f, .25f, .9f) : Vec3(.02f, .02f, .02f), 10);
        if (i % 4 != 3) lathe(m, f.at(x, .95f, s * .38f), { { .16f, 0 }, { .17f, .22f }, { .15f, .22f }, { .14f, .14f }, { 0, .14f } }, (i + (s > 0)) % 2 ? kSteel * 1.1f : kCopper, 12);
        for (int b = 0; b < 2; ++b) rod(m, f.at(x - .1f + .2f * (float)b, .82f, s * .75f), f.at(x - .1f + .2f * (float)b, .82f, s * .79f), .025f, .025f, kBlack, 7);
        crate(m, f, x - .32f, x + .32f, .25f, .72f, s > 0 ? .75f : -.77f, s > 0 ? .77f : -.75f, kSteel * .8f, 0);
    }
    const float up = k.top - k.y;
    crate(m, f, -half - .15f, half + .15f, 2.1f, 2.3f, -.95f, .95f, kSteel * 1.1f, 0);
    crate(m, f, -half + .3f, half - .3f, 2.3f, up, -.4f, .4f, kSteel, 0);
    k.solid(f, -half, half, 0, .93f, -.75f, .75f, Surface::Metal);
}
void kitchensFloor(Storey& k, const Care& c, const Ring& r) {
    RoomLook eat = c.ward;
    eat.zone = TowerZone::Public; eat.f.ground = Ground::Checks; eat.f.fa = Vec3(.58f, .56f, .50f); eat.f.fb = Vec3(.58f, .34f, .16f); eat.f.grain = .6f; eat.blind = Blind::Net; eat.cloth = kLinen;
    RoomLook cook_ = c.tiled;
    cook_.zone = TowerZone::Staff; cook_.f.fb = kTileWhite * .7f;
    const Ends e = endsOf(k, r, 0);
    const Den h(k, stretch(k, 0, e.a, e.b, 0, depthOf(k, r, 0), eat, "Canteen"), 2);
    // The line stands across from the doors, so whoever comes in sees what there is.
    k.opening(h.room, 2, k.box(h.room).u0 + 1.2f, k.box(h.room).u0 + 3.6f, 2.5f, kSteel);
    k.opening(h.room, 2, k.box(h.room).u1 - 3.6f, k.box(h.room).u1 - 1.2f, 2.5f, kSteel);
    canteen(k, h.room, 2, true);
    { const Run w = h.run(Side::Door, .42f * h.wide, .58f * h.wide); signOver(k.w, w.f, w.mid(), 2.2f, .16f, "SOUP  FISH PIE  STEWED PEARS", c.tone, kPaper); }
    // The back is where it is made: ranges, a bench for the bread, and a belt the trays ride on.
    const Ends g = endsOf(k, r, 2);
    const float B = depthOf(k, r, 2), cut = k.pier(2, g.a + .55f * (g.b - g.a));
    {
        const Den d(k, stretch(k, 2, g.a, cut, 0, B, cook_, "Kitchen"), 0);
        d.door(1.1f, wardDoor(c, "KITCHEN", false, 1.4f));
        rangeRow(k, d.at(.5f * d.wide + .4f, .62f * d.deep, Side::Door), .5f * d.wide - 2.2f);
        const Face f = d.at(.5f * d.wide + .4f, .62f * d.deep, Side::Door);
        for (float x : { -2.6f, -.4f, 2.2f }) for (float s : { -1.0f, 1.0f }) if (x > -.5f * d.wide + 2.6f && (x < 0 || s > 0)) { TowerSpot& p = k.spot({ f.at(x, 0, s * 1.05f), f.r * -s, f.n * -s, 0 }, 0, 0, FolkAct::Cook, TowerUse::Work, "cook"); p.table = .93f; shift(p, 5, 14); }
        k.act(f, 1.0f, 1.12f, TowerAct::Cook, "Stir the porridge for four hundred", 2, .8f);
        const Run b = d.run(Side::Back, .5f, d.wide - .5f), hi = d.run(Side::Hi, 1.8f, d.deep - 1.6f);
        buffet(k.w, shifted(b.f, 0, .68f), b.a, b.b, .90f, .66f, K::Brushed, kSteel, kSteel * 1.1f, 8);
        for (int i = 0; i < 9; ++i) { const float x = lerpf(b.a + .5f, b.b - .5f, (float)i / 8.0f); blob(k.part(shifted(b.f, x)).of(K::Plaster), b.f.at(x, .96f, .36f), b.f.r * .20f, kUp * .09f, b.f.n * .10f, Vec3(.46f, .27f, .10f) * k.g.in(.8f, 1.2f), 5, 8); }
        TowerSpot& p = k.spot(b.f, b.mid(), 1.08f, FolkAct::Counter, TowerUse::Work, "baker", true); p.table = .9f; shift(p, 4, 12);
        rack(k, hi.f, hi.a, hi.b, 2.0f, .5f, 3);
        lit(d, 85);
    }
    {
        const Den d(k, stretch(k, 2, cut, g.b, 0, B, cook_, "Tray line"), 0);
        d.door(1.1f, wardDoor(c, "TRAYS", false, 1.4f));
        const Face f = d.at(.5f * d.wide + .2f, .58f * d.deep, Side::Door);
        const float a = .5f * d.wide - 1.5f;
        NyPart& q = k.part(f);
        crate(q.of(K::Metal), f, -a, a, .72f, .84f, -.32f, .32f, kSteel, 0); crate(q.of(K::Plaster), f, -a + .1f, a - .1f, .84f, .85f, -.26f, .26f, kBlack, 0);
        for (float x = -a + .2f; x <= a; x += 1.5f) crate(q.of(K::Brushed), f, x - .05f, x + .05f, 0, .72f, -.25f, .25f, kSteel * .8f, kNoFoot);
        for (float x = -a + .5f; x < a - .3f; x += .62f) {
            crate(q.of(K::Plaster), f, x - .24f, x + .24f, .85f, .87f, -.17f, .17f, c.tone, 0);
            lathe(q.of(K::Brushed), f.at(x - .06f, .87f, 0), { { .12f, 0 }, { .11f, .05f }, { .03f, .08f }, { 0, .10f } }, kSteel * 1.1f, 10);
            mugAt(q.of(K::Paper), f.at(x + .15f, .87f, .07f), kPaper);
        }
        k.solid(f, -a, a, 0, .85f, -.34f, .34f, Surface::Metal);
        for (int i = 0; i < 4; ++i) for (float s : { -1.0f, 1.0f }) { if ((i + (s > 0)) % 2) continue; TowerSpot& p = k.spot({ f.at(lerpf(-a + .6f, a - .6f, (float)i / 3.0f), 0, s * .68f), f.r * -s, f.n * -s, 0 }, 0, 0, FolkAct::Counter, TowerUse::Work, "tray girl"); p.table = .85f; p.from = i & 1 ? 10.5f : 6.0f; p.to = i & 1 ? 19.0f : 14.0f; }
        k.act(f, .2f, .75f, TowerAct::Cook, "Lay the patients' trays", 3, .9f);
        for (int i = 0; i < 3; ++i) {                          // tall wagons that take them up
            const Face t = d.at(d.wide - 1.0f - 1.35f * (float)i, d.deep - .75f, Side::Door);
            crate(k.part(t).of(K::Brushed), t, -.5f, .5f, .12f, 1.6f, -.38f, .38f, kSteel, 0);
            for (int j = 0; j < 7; ++j) crate(k.part(t).of(K::Brushed), t, -.45f, .45f, .25f + .18f * (float)j, .27f + .18f * (float)j, .38f, .40f, kSteel * .5f, 0);
            k.solid(t, -.5f, .5f, 0, 1.6f, -.38f, .40f, Surface::Metal);
        }
        lit(d, 85);
    }
    { const Den d = corner(k, r, 0, true, c.soft, "Doctors' table", wardDoor(c, "DOCTORS' TABLE")); canteen(k, d.room, d.way, false); }
    { const Den d = corner(k, r, 0, false, eat, "Coffee bar", wardDoor(c, "COFFEE")); 
      const Side inner = d.shut();
      const Run w = d.run(inner, 2.2f, std::min(d.deep - 1.2f, 8.0f));
      BarLook b; b.stools = 7; b.taps = 0; b.body = c.tone; b.top = kWhitewash; b.seat = kRed * .8f;
      barCounter(k.w, shifted(w.f, 0, 2.0f), w.a, w.b, b, "at the counter");
      TowerSpot& p = k.spot(w.f, w.mid(), .95f, FolkAct::Counter, TowerUse::Work, "counter girl"); p.table = 1.08f; shift(p, 7, 20);
      k.act(w.f, w.mid(), 2.95f, TowerAct::Vend, "Order coffee and a bun", 5, 1.4f);
      const Run v = d.run(Side::Door, d.wide - 3.0f, d.wide - 1.0f); vending(k, v.f, v.mid(), 1);
      for (int i = 0; i < 9; ++i) { const float in_ = 1.6f + 2.3f * (float)(i % 3), at_ = d.deep - 1.8f - 2.9f * (float)(i / 3); if (in_ > d.wide - 4.6f || at_ < 3.4f) continue; const Face t = d.at(d.off(d.other(), in_), at_, Side::Door); roundTable(k.part(t), t.o, .42f, kPaper, false); k.solid(t, -.36f, .36f, 0, .75f, -.36f, .36f); spotsAround(k, t, .42f, .42f, 1, i % 2 == 0, Seat::Shell, i % 3 ? c.tone : kRed * .8f, FolkAct::SitDrink, TowerUse::Coffee, "on a break"); }
      k.spots(d.room, 2.4f, 80); }
    { const Den d = corner(k, r, 2, true, cook_, "Cold store", wardDoor(c, "COLD STORE")); storeRoom(k, d.room, d.way, 3); }
    { const Den d = corner(k, r, 2, false, cook_, "Washing up", wardDoor(c, "WASHING UP"));
      const Run b = d.run(Side::Back, .5f, d.wide - .5f);
      buffet(k.w, shifted(b.f, 0, .72f), b.a, b.b, .90f, .70f, K::Brushed, kSteel, kSteel * 1.1f, 7);
      NyPart& q = k.part(shifted(b.f, b.mid()));
      for (int i = 0; i < 12; ++i) for (int j = 0; j < 2 + i % 5; ++j) rod(q.of(K::Paper), b.f.at(lerpf(b.a + .3f, b.b - .3f, (float)i / 11.0f), .905f + .02f * (float)j, .36f), b.f.at(lerpf(b.a + .3f, b.b - .3f, (float)i / 11.0f), .915f + .02f * (float)j, .36f), .12f, .12f, kPaper, 11);
      for (float t : { .3f, .7f }) { TowerSpot& p = k.spot(b.f, lerpf(b.a, b.b, t), 1.12f, FolkAct::Wipe, TowerUse::Work, "dishwasher", true); p.table = .9f; shift(p, 8, 20); }
      k.act(b.f, b.mid(), 1.15f, TowerAct::Wash, "Do the washing up", 4, .8f);
      lit(d, 75); }
    for (int wall : { 1, 3 }) { const Den d = sideRoom(k, r, wall, wall == 1 ? c.room : cook_, wall == 1 ? "Dietitian" : "Dry goods", wardDoor(c, wall == 1 ? "DIETITIAN" : "DRY GOODS")); if (wall == 1) { OfficeLook o; o.books = o.sofa = true; o.what = "dietitian"; privateOffice(k, d.room, wall, d.way, o); } else storeRoom(k, d.room, d.way, 0); }
}

// ------------------------------------------------------------------- plant ---
void laundry(const Den& d, const Care& c) {
    Storey& k = d.k;
    const Run w = d.run(d.shut(), 2.0f, d.deep - .5f);
    const int n = std::max(2, (int)(w.len() / 1.35f));
    for (int i = 0; i < n; ++i) {
        const float x = lerpf(w.a, w.b, ((float)i + .5f) / (float)n);
        NyPart& q = k.part(shifted(w.f, x));
        bar(q.of(K::Metal), w.f, x - .60f, x + .60f, 0, 1.7f, .02f, .95f, i % 3 == 2 ? kSteel : kWhitewash, kNoFoot);
        annulus(q.of(K::Chrome), w.f.at(x, .92f, .98f), w.f.n, .30f, .40f, .04f, kChrome, 18);
        annulus(q.of(K::Linen), w.f.at(x, .92f, .955f), w.f.n, 0, .30f, .006f, i & 1 ? kLinen * .8f : kSlate, 14);
        bar(q.glow, w.f, x + .30f, x + .42f, 1.50f, 1.56f, .95f, .96f, i % 3 ? kNeonGreen * .5f : kNeonRed * .6f, 0);
        k.solid(w.f, x - .6f, x + .6f, 0, 1.7f, 0, 1.02f, Surface::Metal);
    }
    // The long table sheets are folded on, and baskets on wheels.
    const float a = std::min(2.6f, .5f * d.wide - 1.7f), s0 = d.off(d.other(), .5f * d.wide - .55f);
    for (int row_ = 0; row_ < 2; ++row_) {
    const Face t = d.at(s0, 3.6f + 3.0f * (float)row_, Side::Door);
    crate(k.part(t).of(K::Wood), t, -a, a, .84f, .90f, -.55f, .55f, kOak, 0);
    for (float x : { -a + .1f, a - .1f }) crate(k.part(t).of(K::Wood), t, x - .05f, x + .05f, 0, .84f, -.45f, .45f, kOak * .8f, kNoFoot);
    for (int i = 0; i < 6; ++i) crate(k.part(t).of(K::Linen), t, lerpf(-a + .1f, a - .5f, (float)i / 5.0f), lerpf(-a + .1f, a - .5f, (float)i / 5.0f) + .38f, .90f, .96f + .05f * (float)(i * 2 % 5), -.28f, .28f, i % 4 == 1 ? c.blanket : kLinen, kNoFoot);
    k.solid(t, -a, a, 0, .90f, -.55f, .55f);
    for (float s : { -1.0f, 1.0f }) for (float x : { -.55f * a, .5f * a }) { TowerSpot& p = k.spot({ t.at(x, 0, s * .82f), t.r * -s, t.n * -s, 0 }, 0, 0, FolkAct::Counter, TowerUse::Work, "laundress"); p.table = .9f; shift(p, 6, 15); }
    }
    // Sheets on lines before the windows, where the sun gets at them.
    for (int i = 0; i < 2; ++i) {
        const float at_ = d.deep - .7f - .9f * (float)i;
        if (at_ < 8.2f) break;
        const Face l = d.at(s0, at_, Side::Door);
        Mesh& p = k.part(l).of(K::Plaster);
        beam(p, l.at(-a - .3f, 2.18f, 0), l.at(a + .3f, 2.18f, 0), .006f, kPaper);
        for (float x : { -a - .3f, a + .3f }) beam(k.part(l).of(K::Brushed), l.at(x, 0, 0), l.at(x, 2.25f, 0), .022f, kSteel);
        for (float x = -a; x < a - .6f; x += 1.3f) for (float e : { -1.0f, 1.0f }) { const Face side{ l.o, l.r * e, l.n * e, 0 }; curtain(p, side, e > 0 ? x : -x - 1.15f, e > 0 ? x + 1.15f : -x, .85f, 2.17f, .012f, .010f, .38f, (int)(x * 3) % 2 ? kLinen : c.blanket, false); }
        k.solid(l, -a - .3f, a + .3f, 0, 2.1f, -.04f, .04f, Surface::Default);
    }
    for (int i = 0; i < 3; ++i) {
        const Face b = d.at(2.6f + 1.2f * (float)i, 1.1f, Side::Door);
        if (2.6f + 1.2f * (float)i > d.wide - .7f) break;
        crate(k.part(b).of(K::Plaster), b, -.42f, .42f, .18f, .80f, -.30f, .30f, Vec3(.50f, .46f, .36f), 0);
        blob(k.part(b).of(K::Linen), b.at(0, .82f, 0), b.r * .38f, kUp * .16f, b.n * .27f, kLinen * (.85f + .1f * (float)i), 5, 9);
        k.solid(b, -.42f, .42f, 0, .9f, -.3f, .3f);
    }
    lit(d, 80);
}
void oxygen(const Den& d, const Care& c) {                      // forty bottles chained to the wall, two rows that change over by themselves
    Storey& k = d.k;
    for (Side s : { Side::Door, Side::Hi, Side::Lo }) {
        if (d.window(s)) continue;
        const Run w = d.run(s, s == Side::Door ? 2.2f : 2.0f, (s == Side::Door ? d.wide : d.deep) - .8f);
        NyPart& q = k.part(shifted(w.f, w.mid()));
        Mesh& m = q.of(K::Metal);
        for (float x = w.a + .16f; x < w.b; x += .30f) {
            rod(m, w.f.at(x, .02f, .20f), w.f.at(x, 1.38f, .20f), .115f, .115f, s == Side::Door ? kWhitewash : s == Side::Hi ? kBlack * 2.0f : c.tone, 9);
            lathe(m, w.f.at(x, 1.38f, .20f), { { .115f, 0 }, { .05f, .10f }, { .035f, .15f }, { .035f, .20f }, { 0, .21f } }, s == Side::Door ? kBlack : kWhitewash, 8);
            rod(m, w.f.at(x, 1.57f, .20f), w.f.at(x, 1.78f, .07f), .008f, .008f, kCopper, 4);
        }
        beam(m, w.f.at(w.a, .95f, .32f), w.f.at(w.b, .95f, .32f), .012f, kChrome);
        pipeRun(k.w, { w.f.at(w.a, 1.80f, .07f), w.f.at(w.b, 1.80f, .07f) }, .03f, kCopper);
        k.solid(w.f, w.a, w.b, 0, 1.6f, 0, .34f, Surface::Metal);
    }
    const Face f = d.at(.5f * d.wide, .55f * d.deep, Side::Door);
    NyPart& q = k.part(f);
    crate(q.of(K::Metal), f, -.7f, .7f, 0, 1.6f, -.25f, .25f, c.tone, kNoFoot);
    for (int i = 0; i < 4; ++i) gauge(q, shifted(f, 0, .25f), -.45f + .30f * (float)i, 1.25f, 0, .11f);
    k.solid(f, -.7f, .7f, 0, 1.6f, -.25f, .25f, Surface::Metal);
    k.act(f, 0, .85f, TowerAct::Breaker, "Change over the oxygen", 10, .9f);
    TowerSpot& p = k.spot(f, .5f, .75f, FolkAct::Paper, TowerUse::Work, "gas man", true); shift(p, 7, 16);
    lit(d, 70);
}
void plantFloor(Storey& k, const Care& c, const Ring& r) {
    RoomLook bare = c.plain;
    bare.bare = true; bare.zone = TowerZone::Staff;
    static const char* const names[8] = { "Boilers", "Laundry", "Oxygen", "Sterile stores", "Switchboard", "Bed workshop", "Air", "Linen store" };
    int n = 0;
    auto one = [&](const Den& d, int kind) {
        switch (kind) {
        case 1: laundry(d, c); break;
        case 2: oxygen(d, c); break;
        case 3: sterilisers(d, c); break;
        case 4: switchRoom(k, d.room, d.way); break;
        case 5: {                                              // beds on their backs
            for (int i = 0; i < 3; ++i) { const Face f = d.hang(Side::Back, 1.2f + 1.8f * (float)i); if (1.2f + 1.8f * (float)i > d.wide - .8f) break; Patient p; p.empty = true; p.blanket = kLinen * .6f; bed(k.w, f, Bed::Ward, p.blanket); }
            const Run w = d.run(d.shut(), 2.0f, d.deep - 3.0f);
            buffet(k.w, shifted(w.f, 0, .75f), w.a, w.b, .88f, .72f, K::Wood, kOak, kOak * 1.2f, 4);
            for (int i = 0; i < 6; ++i) { const float x = lerpf(w.a + .3f, w.b - .3f, (float)i / 5.0f); annulus(k.part(shifted(w.f, w.mid())).of(K::Enamel), w.f.at(x, 1.6f, .05f), w.f.n, .20f, .24f, .02f, kBlack, 14); }
            for (int i = 0; i < 2; ++i) wheelchair(k.w, d.at(2.4f + 1.2f * (float)i, 1.2f, Side::Back));
            TowerSpot& p = k.spot(w.f, w.mid(), 1.1f, FolkAct::Counter, TowerUse::Work, "fitter", true); p.table = .88f; shift(p, 7, 16);
            lit(d, 80); break; }
        case 7: storeRoom(k, d.room, d.way, 1); break;
        default: plantRoom(k, d.room, d.way);
        }
    };
    for (int wall : { 0, 2 }) {
        const Ends e = endsOf(k, r, wall);
        const float D = depthOf(k, r, wall);
        one(corner(k, r, wall, true, bare, names[n % 8], wardDoor(c, names[n % 8])), n % 8); ++n;
        for (const Bay& q : k.bays(wall, 9.4f, e.a, e.b)) {
            const Den d(k, k.roomOn(q, wall == 0 ? k.V0 + D : k.V1 - D, bare, names[n % 8]), across(wall));
            d.door(1.0f, wardDoor(c, names[n % 8], false, 1.4f));
            one(d, n % 8); ++n;
        }
        one(corner(k, r, wall, false, bare, names[n % 8], wardDoor(c, names[n % 8])), n % 8); ++n;
    }
    { const Den d = sideRoom(k, r, 1, bare, "Porters", wardDoor(c, "PORTERS")); lockerRoom(k, d.room, d.way, c.tone); }
    { const Den d = sideRoom(k, r, 3, bare, "Engineers", wardDoor(c, "ENGINEERS")); canteen(k, d.room, d.way, false); }
}

// ------------------------------------------------------- chapel, mess, bunks ---
void stained(Storey& k, const Face& f, float cx, float y, float half, float high, int hue) {
    NyPart& q = k.part(shifted(f, cx));
    static const Vec3 pane_[6] = { { .08f, .16f, .62f }, { .66f, .10f, .08f }, { .78f, .56f, .12f }, { .10f, .44f, .26f }, { .40f, .14f, .50f }, { .52f, .68f, .78f } };
    const float spring = y + high - 1.25f * half;
    auto edge = [&](float at_) { const float t = clampf((at_ - spring) / (1.25f * half), 0.0f, 1.0f); return half * (1 - t * t); };
    panel(q.of(K::Stone), f, cx - half, cx + half, y, spring, .008f, kBlack);
    const int rows = 11;
    for (int i = 0; i < rows; ++i) {
        const float a = y + high * (float)i / (float)rows, b = y + high * (float)(i + 1) / (float)rows - .02f, ea = edge(a), eb = edge(b);
        for (int j = 0; j < 4 && std::min(ea, eb) > .08f; ++j) {
            const float s = -1 + .5f * (float)j, t = s + .5f, m = std::hypot((s + t) * .5f * half, .5f * (a + b) - (y + .60f * high));
            const Vec3 col = m < .45f * half ? pane_[2] : m < .95f * half ? pane_[(hue + 1) % 6] : k.g.chance(.3f) ? pane_[5] : pane_[(hue * 3 + i % 2 * 4) % 6];
            facing(q.glow, f.n, f.at(cx + s * ea + .012f, a, .02f), f.at(cx + t * ea - .012f, a, .02f), f.at(cx + t * eb - .012f, b, .02f), f.at(cx + s * eb + .012f, b, .02f), col * k.g.in(.6f, 1.0f));
        }
        for (float e : { -1.0f, 1.0f }) beam(q.of(K::Stone), f.at(cx + e * (ea + .06f), a - .01f, .04f), f.at(cx + e * (eb + .06f), b + .03f, .04f), .055f, kLime);
    }
    bar(q.of(K::Stone), f, cx - half - .15f, cx + half + .15f, y - .13f, y - .01f, 0, .18f, kLime, 0);
    k.lamp(k.t.inPlan(f.at(cx, 0, .8f)).x, 1.7f, k.t.inPlan(f.at(cx, 0, .8f)).z, 22, 5, pane_[(hue + 1) % 6] * 1.4f + Vec3(.2f, .2f, .2f));
}
void chapelOn(const Den& d) {                                   // the altar stands at the far end from the door along s
    Storey& k = d.k;
    const float mid = .5f * d.deep;
    for (float s = d.wide - 4.4f; s > 2.6f; s -= 1.15f)
        for (int side = 0; side < 2; ++side) {
            const float half = .5f * (mid - .60f - .95f), at_ = side ? mid + .60f + half : mid - .60f - half;
            const Face f = d.at(s, at_, Side::Hi);
            pewRow(k.w, f, -half, half, kWalnut * 1.6f);
            if (((int)(s * 3) + side) % 2 == 0) { TowerSpot& p = k.spot(f, k.g.in(-.6f, .6f) * half, .02f, k.g.chance(.5f) ? FolkAct::Sit : FolkAct::SitBook, TowerUse::Wait, "somebody praying"); p.from = 8 + 3 * k.g.f(); p.to = 20; }
        }
    const Face a = d.at(d.wide - 1.5f, mid, Side::Lo);
    NyPart& q = k.part(a);
    crate(q.of(K::Marble), a, -2.2f, 2.2f, 0, .14f, -1.4f, .95f, kMarble * .8f, kNoFoot);
    k.solid(a, -2.2f, 2.2f, 0, .14f, -1.4f, .95f);
    crate(q.of(K::Marble), a, -1.0f, 1.0f, .14f, 1.02f, -.38f, .32f, kMarble, kNoFoot);
    crate(q.of(K::Linen), a, -1.08f, 1.08f, 1.02f, 1.05f, -.42f, .38f, kLinen, 0);
    crate(q.of(K::Plaster), a, -.35f, .35f, .55f, 1.03f, .32f, .39f, Vec3(.30f, .10f, .34f), 0);
    k.solid(a, -1.08f, 1.08f, 0, 1.05f, -.42f, .38f);
    for (float x : { -.8f, .8f }) { lathe(q.of(K::Bronze), a.at(x, 1.05f, 0), { { .08f, 0 }, { .02f, .05f }, { .02f, .28f }, { .05f, .32f }, { 0, .32f } }, kBrass, 9); rod(q.of(K::Plaster), a.at(x, 1.37f, 0), a.at(x, 1.62f, 0), .018f, .018f, kLinen, 7); ball(q.glow, a.at(x, 1.66f, 0), Vec3(.014f, .035f, .014f), kNeonGold, 3, 6); }
    k.lamp(k.t.inPlan(a.o).x, 2.0f, k.t.inPlan(a.o).z, 60, 7);
    // Little lights for those upstairs.
    const Face c = d.at(d.wide - 2.6f, .75f, Side::Back);
    NyPart& z = k.part(c);
    for (int i = 0; i < 3; ++i) { crate(z.of(K::Metal), c, -.6f, .6f, .70f + .12f * (float)i, .72f + .12f * (float)i, .10f - .16f * (float)i, .24f - .16f * (float)i, kIron * 2, 0); for (int j = 0; j < 8; ++j) { const Vec3 o = c.at(-.52f + .15f * (float)j, .72f + .12f * (float)i, .17f - .16f * (float)i); rod(z.of(K::Plaster), o, o + kUp * .06f, .025f, .025f, kRed, 6); if ((i * 3 + j * 5) % 4) ball(z.glow, o + kUp * .08f, Vec3(.012f, .022f, .012f), kNeonGold, 3, 5); } }
    for (float x : { -.55f, .55f }) beam(z.of(K::Ironwork), c.at(x, 0, 0), c.at(x, 1.0f, -.15f), .02f, kIron * 2);
    k.solid(c, -.6f, .6f, 0, 1.0f, -.24f, .26f, Surface::Metal);
    k.act(c, 0, .80f, TowerAct::Read, "Light a candle for somebody upstairs", 770, .9f);
    const Face w = d.wall(Side::Hi), dw = d.wall(Side::Door);
    stained(k, w, d.on(Side::Hi, mid), 1.0f, .85f, 1.95f, 0);
    for (int i = 0; i < 3; ++i) { const float s = d.wide * (.38f + .20f * (float)i); stained(k, dw, d.on(Side::Door, s), .95f, .42f, 1.6f, i + 1); }
    // A small organ by the door, its pipes up the wall.
    const Face o = d.at(1.0f, d.deep - 2.2f, Side::Hi);
    piano(k.w, o, false);
    k.act(o, 0, -.62f, TowerAct::Piano, "Play something quiet", 5, .8f);
    TowerSpot& p = k.spot(a, 1.5f, .1f, FolkAct::Stand, TowerUse::Post, "chaplain"); p.from = 9; p.to = 21;
    for (float s : { .30f, .62f }) pendant(k.w.h, k.w.h.at(d.u(s * d.wide, mid), k.box(d.room).y1 - .02f, d.v(s * d.wide, mid)), .55f, .30f, Light::Lantern, 90);
}
void quietFloor(Storey& k, const Care& c, const Ring& r) {
    RoomLook pray = look(Vec3(.44f, .41f, .38f), Ground::Tiles, Vec3(.32f, .26f, .22f), Vec3(), TowerZone::Public);
    pray.f.dress.skin = K::Stone; pray.f.dress.dado = 1.0f; pray.f.dress.dadoCol = kWalnut * 1.4f; pray.f.grain = .7f; pray.f.ceiling = Vec3(.12f, .16f, .30f); pray.ambient = .20f; pray.muffle = .85f; pray.blind = Blind::Drapes; pray.cloth = Vec3(.28f, .10f, .10f);
    RoomLook club = look(Vec3(.30f, .22f, .15f), Ground::Boards, kOak * 1.1f, kOak * .85f);
    club.f.dress.skin = K::Wood; club.blind = Blind::Drapes; club.cloth = Vec3(.16f, .24f, .18f); club.f.grain = .13f;
    const Ends e = endsOf(k, r, 0);
    const float D = depthOf(k, r, 0), cut = k.pier(0, e.a + .58f * (e.b - e.a));
    {
        const Den d(k, stretch(k, 0, e.a, cut, 0, D, pray, "Chapel"), 2);
        DoorSpec s = wardDoor(c, "CHAPEL", false, 1.6f);
        s.look = TowerDoorLook::Timber; s.casing = kWalnut * 1.4f;
        d.door(1.2f, s);
        chapelOn(d);
    }
    {   // The mess: deep chairs, a green table, cups from a match against St Oswin's.
        const Den d(k, stretch(k, 0, cut, e.b, 0, D, club, "Doctors' mess"), 2);
        d.door(1.0f, wardDoor(c, "DOCTORS' MESS"));
        const Face t = d.at(.52f * d.wide, .66f * d.deep, Side::Door);
        NyPart& q = k.part(t);
        crate(q.of(K::Varnished), t, -1.45f, 1.45f, .62f, .86f, -.80f, .80f, kWalnut * 1.4f, 0);
        crate(q.of(K::Plaster), t, -1.32f, 1.32f, .861f, .868f, -.67f, .67f, Vec3(.03f, .26f, .11f), 0);
        for (float x : { -1.3f, 1.3f }) for (float z : { -.66f, .66f }) lathe(q.of(K::Varnished), t.at(x, 0, z), { { .07f, 0 }, { .05f, .2f }, { .09f, .5f }, { .09f, .62f } }, kWalnut * 1.4f, 9);
        for (int i = 0; i < 9; ++i) ball(q.of(K::Paper), t.at(k.g.in(-1.2f, 1.2f), .894f, k.g.in(-.6f, .6f)), Vec3(.027f, .027f, .027f), i % 4 == 0 ? kPaper : i & 1 ? kRed : Vec3(.6f, .5f, .1f), 4, 8);
        k.solid(t, -1.45f, 1.45f, 0, .87f, -.8f, .8f);
        dish(k.w, k.t.inPlan(t.o).x, k.box(d.room).y1, k.t.inPlan(t.o).z, 130, kBottle * 1.6f, .85f);
        for (float x : { -.6f, 1.0f }) { TowerSpot& p = k.spot(t, x, x < 0 ? 1.15f : -1.15f, x < 0 ? FolkAct::OnHips : FolkAct::Lean, TowerUse::Chat, "doctor", x < 0); shift(p, 17, 24); }
        k.act(t, 0, 1.15f, TowerAct::Exercise, "Knock the balls about", 25, .9f);
        const Run hi = d.run(Side::Hi, .8f, 2.8f), lo = d.run(Side::Lo, 2.6f, d.deep - 1.0f);
        sofa(k.w, shifted(hi.f, hi.mid(), .48f), 1.9f, kLeather * 1.5f); k.spot(shifted(hi.f, hi.mid(), .48f), .4f, .1f, FolkAct::SitDoze, TowerUse::Chat, "doctor");
        books(k.w.h, lo.f, lo.a, lo.b, 0, 5, .36f, .035f, kWalnut * 1.4f);
        const Run dr = d.run(Side::Door, 2.2f, d.wide - 2.4f);
        const float x1 = std::min(dr.b, dr.a + 3.2f);
        BarLook b; b.stools = 0; b.taps = 2; b.back = false;
        barCounter(k.w, shifted(dr.f, 0, 1.75f), dr.a, x1, b, "at the bar");
        TowerSpot& p = k.spot(dr.f, .5f * (dr.a + x1), .75f, FolkAct::Counter, TowerUse::Work, "steward"); p.table = 1.08f; shift(p, 11, 23);
        k.act(dr.f, .5f * (dr.a + x1), 2.55f, TowerAct::Coffee, "Help yourself to the doctors' coffee", 2, 1.0f);
        k.spots(d.room, 2.8f, 60);
    }
    // Bunks at the back: eight doors with a card on each, turned to say who is in.
    const Ends g = endsOf(k, r, 2);
    RoomLook sleep = c.room;
    sleep.blind = Blind::Drapes; sleep.cloth = kNavy * 2.0f; sleep.zone = TowerZone::Private; sleep.ambient = .2f;
    const Track t = track(k, r, c, 2, g.a, g.b, 5.0f, 1.95f, 4.5f, sleep, "On call",
                          { { "Showers", 1.2f, -1 }, { "Linen", 1, Linen }, { "", 0, Way }, { "Pantry", 1.2f, Pantry }, { "Letters", 1.2f, -2 }, { "", 0, Way }, { "Bathroom", .7f, BathRoom } });
    int n = 0;
    for (const Den& d : t.sun) {
        for (int i = 0; i < 2; ++i) {
            const Face f = i ? d.at(d.wide - .02f, d.deep - .75f, Side::Lo) : d.at(d.wide - .02f, d.deep - 3.1f, Side::Lo);
            bed(k.w, f, Bed::Bunk, i ? c.blanket : kNavy * 2.6f);
            TowerSpot& p = k.spot(f, 0, .6f, FolkAct::SitDoze, TowerUse::Bed, "doctor"); p.seat = .62f; p.from = (n + i) % 2 ? 23.0f : 9.0f; p.to = (n + i) % 2 ? 6.0f : 16.0f;
        }
        const Face s = d.hang(Side::Lo, d.deep - 1.1f);
        desk(k.w, sideways(s, 0, 0, 1).len > 0 ? s : d.at(.95f, d.deep - 1.95f, Side::Door), 1.1f, Desk::Steel, false);
        deskChair(k.w, d.at(.95f, d.deep - .72f, Side::Door), c.tone);
        TowerSpot& w = k.spot(d.at(.95f, d.deep - .72f, Side::Door), 0, 0, FolkAct::SitRead, TowerUse::Home, "student doctor"); w.table = .76f; w.seat = .48f; w.from = 18; w.to = 23;
        lockers(k.w, d.wall(Side::Door), d.run(Side::Door, 1.8f, 1.8f + .72f).a, 2, c.blanket);
        if (n % 3 == 1) k.act(d.at(d.wide - .02f, d.deep - 3.1f, Side::Lo), .86f, 1.2f, TowerAct::Bed, "Lie down until somebody knocks", 50 + n, .8f);
        k.spots(d.room, 2.4f, 45);
        ++n;
    }
    furnish(k, t.inner, c, [&](const Den& d, int kind) {
        if (kind == -2) { mailRoom(k, d.room, d.way); return; }
        const Run b = d.run(Side::Back, .3f, d.wide - .3f);
        const int m = std::max(1, (int)(b.len() / 1.0f));
        for (int i = 0; i <= m; ++i) {
            const float x = lerpf(b.a, b.b, (float)i / (float)m);
            crate(k.part(shifted(b.f, x)).of(K::Stone), b.f, x - .04f, x + .04f, 0, 2.0f, 0, 1.1f, kTileWhite, kNoFoot); k.solid(b.f, x - .04f, x + .04f, 0, 2.0f, 0, 1.1f);
            if (i < m) shower(k.w, b.f, lerpf(b.a, b.b, ((float)i + .5f) / (float)m));
        }
        k.act(b.f, lerpf(b.a, b.b, .5f / (float)m), .60f, TowerAct::Bath, "Take a shower", 11, .6f);
        lit(d, 60);
    });
    waitingRoom(k, corner(k, r, 0, true, c.soft, "Quiet room", wardDoor(c, "QUIET ROOM")).room, 2, c.tone);
    { const Den d = corner(k, r, 0, false, club, "Library", wardDoor(c, "LIBRARY"));
      const Run hi = d.run(d.shut(), 2.0f, d.deep - .6f), b = d.run(Side::Door, 2.2f, d.wide - .5f);
      books(k.w.h, hi.f, hi.a, hi.b, 0, 6, .36f, .04f, kWalnut * 1.4f); books(k.w.h, b.f, b.a, b.b, 0, 6, .36f, .04f, kWalnut * 1.4f);
      for (int i = 0; i < 2; ++i) { const Face t2 = d.at(.5f * d.wide - .4f, 3.8f + 4.0f * (float)i, Side::Door); if (3.8f + 4.0f * (float)i > d.deep - 1.4f) break;
          crate(k.part(t2).of(K::Varnished), t2, -1.2f, 1.2f, .71f, .755f, -.55f, .55f, kWalnut * 1.6f, 0); for (float x : { -1.0f, 1.0f }) crate(k.part(t2).of(K::Varnished), t2, x - .06f, x + .06f, 0, .71f, -.4f, .4f, kWalnut, kNoFoot);
          k.solid(t2, -1.2f, 1.2f, 0, .755f, -.55f, .55f); deskLamp(k.part(t2), t2.at(0, .755f, 0), t2.r, kBottle * 1.6f); k.lamp(k.t.inPlan(t2.o).x, 1.5f, k.t.inPlan(t2.o).z, 35, 5);
          spotsAround(k, t2, 1.2f, .55f, 2, false, Seat::Slat, kWalnut * 1.4f, FolkAct::SitRead, TowerUse::Meet, "student doctor"); }
      k.act(hi.f, hi.mid(), .85f, TowerAct::Read, "Look up what you think you have", 771, 1.0f);
      k.spots(d.room, 2.6f, 60); }
    { const Den d = corner(k, r, 2, true, c.soft, "Matron", wardDoor(c, "MATRON")); OfficeLook o; o.desk = Desk::Boss; o.rug = o.sofa = o.books = true; o.screen = false; o.what = "matron"; o.from = 8; o.to = 18; privateOffice(k, d.room, 2, d.way, o); }
    { const Den d = corner(k, r, 2, false, c.soft, "Nurses' sitting room", wardDoor(c, "NURSES")); dayRoom(d, c, false); }
    { const Den d = sideRoom(k, r, 3, pray, "Vestry", wardDoor(c, "CHAPLAIN")); OfficeLook o; o.books = o.rug = true; o.screen = false; o.what = "chaplain"; privateOffice(k, d.room, 3, d.way, o); }
    { const Den d = sideRoom(k, r, 1, c.tiled, "Lockers", wardDoor(c, "LOCKERS")); lockerRoom(k, d.room, d.way, kNavy * 2.2f); }
}

// ----------------------------------------------------------------- records ---
void recordsFloor(Storey& k, const Care& c, const Ring& r) {
    const Ends e = endsOf(k, r, 0);
    const float D = depthOf(k, r, 0), cut = k.pier(0, e.a + .52f * (e.b - e.a));
    {   // Everybody who was ever ill: shelves to the ceiling, and a counter where one asks.
        const Den d(k, stretch(k, 0, e.a, cut, 0, D, c.plain, "Records"), 2);
        d.door(1.0f, wardDoor(c, "RECORDS"));
        const Box3 b = k.box(d.room);
        const Face f = d.at(.56f * d.wide, 2.6f, Side::Door);
        reception(k, f, 3.4f, c.wood, kSlate, "Ask for your own file", "records clerk");
        racks(k, b.u0 + 1.0f, b.u1 - .1f, b.v0 + 1.0f, b.v1 - 5.6f, false, 2);
        k.act(d.at(.56f * d.wide, 5.1f, Side::Door), 0, 0, TowerAct::Sort, "Put the files back in order", 2, 1.0f);
        TowerSpot& p = k.spot(d.at(.3f * d.wide, 5.1f, Side::Back), 0, 0, FolkAct::Shelf, TowerUse::Work, "records clerk"); shift(p, 8, 17);
        const Run lo = d.run(Side::Lo, 2.0f, 4.6f);
        cabinets(k.w, lo.f, lo.a, std::max(1, (int)(lo.len() / .47f)), kSage * 1.3f);
        lit(d, 80);
    }
    {   // The lecture room: rows, a board, a table with something under a cloth, and a skeleton that takes the notes.
        RoomLook l = c.ward;
        l.zone = TowerZone::Staff; l.blind = Blind::Roller; l.f.ground = Ground::Boards; l.f.fa = kOak * 1.2f; l.f.fb = kOak; l.f.grain = .14f;
        const Den d(k, stretch(k, 0, cut, e.b, 0, D, l, "Lecture room"), 2);
        d.door(1.0f, wardDoor(c, "LECTURES", false, 1.4f));
        const Run hi = d.run(Side::Hi, .6f, d.deep - .6f);
        blackboard(k.w, hi.f, hi.mid(), 4.2f, 2);
        skeleton(k, d.at(d.wide - .7f, .5f * d.deep + 3.0f, Side::Lo));
        const Face t = d.at(d.wide - 2.3f, .5f * d.deep, Side::Lo);
        crate(k.part(t).of(K::Wood), t, -1.2f, 1.2f, 0, .92f, -.38f, .38f, c.wood, kNoFoot);
        blob(k.part(t).of(K::Linen), t.at(.1f, .96f, 0), t.r * .85f, kUp * .14f, t.n * .26f, kLinen, 6, 12);
        k.solid(t, -1.2f, 1.2f, 0, .95f, -.38f, .38f);
        TowerSpot& p = k.spot(t, -.6f, -.85f, FolkAct::Talk, TowerUse::Work, "professor"); p.from = 10; p.to = 12;
        for (float s = d.wide - 4.6f; s > 2.2f; s -= 1.05f) {
            const float half = .5f * d.deep - 1.35f;
            for (int side = 0; side < 2; ++side) {
                const Face f = d.at(s, .5f * d.deep + (side ? 1 : -1) * (.5f * half + .45f), Side::Hi);
                tipSeats(k.w, f, -.5f * half, .5f * half, c.tone * .8f, c.wood, false);
                for (int i = 0; i < 3; ++i) if (k.g.chance(.6f)) { TowerSpot& q = k.spot(f, half * (-.32f + .32f * (float)i), .02f, i % 2 ? FolkAct::SitRead : FolkAct::SitCrossed, TowerUse::Meet, "student doctor"); q.from = 10; q.to = 12; }
            }
        }
        k.act(t, .2f, .70f, TowerAct::Read, "Look under the cloth", 780, .9f);
        lit(d, 80);
    }
    // The back: those who write it all down, and those who send the bills.
    const Ends g = endsOf(k, r, 2);
    const float B = depthOf(k, r, 2);
    int n = 0;
    for (const Bay& q : k.bays(2, 9.0f, g.a, g.b)) {
        static const char* const names[3] = { "Typists", "Accounts", "Coding" };
        const Den d(k, k.roomOn(q, k.V1 - B, c.room, names[n % 3]), 0);
        d.door(1.0f, wardDoor(c, names[n % 3]));
        const Box3 b = k.box(d.room);
        DeskField f; f.what = n % 3 == 0 ? "typist" : "clerk"; f.chair = c.tone * .6f; f.partitions = n % 3 == 1; f.cloth = c.blanket; f.screen = n % 3 != 0; f.desk = n % 3 == 1 ? Desk::Clerk : Desk::Steel;
        deskField(k, b.u0 + 1.0f, b.u1 - 1.5f, b.v0 + 1.9f, b.v1 - .6f, kToFront, f);
        const Run w = d.run(Side::Hi, .5f, d.deep - .8f);
        cabinets(k.w, w.f, w.a, std::max(1, (int)(w.len() / .47f)), c.blanket);
        clockOn(k.w, d.wall(Side::Door), d.on(Side::Door, .6f * d.wide), 2.3f, .20f);
        lit(d, 80);
        ++n;
    }
    { const Den d = corner(k, r, 0, true, c.soft, "Museum", wardDoor(c, "MUSEUM"));   // things in jars
      for (int row_ = 0; row_ < 2; ++row_) for (int i = 0; i < 2; ++i) {
          const Face f = d.at(3.0f + 3.0f * (float)i, 3.6f + 3.6f * (float)row_, Side::Door);
          if (3.0f + 3.0f * (float)i > d.wide - 1.4f || 3.6f + 3.6f * (float)row_ > d.deep - 1.4f) continue;
          NyPart& q = k.part(f);
          crate(q.of(K::Varnished), f, -.9f, .9f, 0, .80f, -.36f, .36f, kWalnut * 1.5f, kNoFoot);
          for (int j = 0; j < 5; ++j) { const Vec3 o = f.at(-.7f + .35f * (float)j, .80f, .05f * (float)(j % 3 - 1)); const float h = k.g.in(.22f, .42f); rod(q.of(K::Metal), o, o + kUp * h, .09f, .09f, Vec3(.46f, .50f, .34f), 11); rod(q.of(K::Metal), o + kUp * h, o + kUp * (h + .03f), .095f, .095f, kBlack, 11); blob(q.of(K::Plaster), o + kUp * (.45f * h) + f.n * .062f, f.r * .05f, kUp * (.28f * h), f.n * .035f, k.g.chance(.5f) ? Vec3(.60f, .40f, .32f) : Vec3(.56f, .50f, .40f), 5, 7); }
          k.solid(f, -.9f, .9f, 0, 1.2f, -.36f, .36f);
          k.act(f, 0, .8f, TowerAct::Read, i ? "Read the label on the jar" : "Read what the founder died of", 781 + row_ * 2 + i, .8f);
      }
      skeleton(k, d.at(d.wide - .6f, d.deep - .7f, Side::Door)); painting(k.w.h, d.wall(d.shut()), d.on(d.shut(), .45f * d.deep), 1.1f, 1.1f, 1.3f, Picture::Portrait, kGold);
      k.spots(d.room, 2.4f, 65); }
    { const Den d = corner(k, r, 0, false, c.soft, "Seminar", wardDoor(c, "SEMINAR")); meetingRoom(k, d.room, d.way, c.wood, c.tone); }
    { const Den d = corner(k, r, 2, true, c.plain, "Old records", wardDoor(c, "BEFORE 1950", true)); storeRoom(k, d.room, d.way, 2); }
    { const Den d = corner(k, r, 2, false, c.room, "Copies", wardDoor(c, "COPIES")); copyRoom(k, d.room, d.way); }
    { const Den d = sideRoom(k, r, 1, c.soft, "Director", wardDoor(c, "DIRECTOR", true)); OfficeLook o; o.desk = Desk::Boss; o.rug = o.sofa = o.books = true; o.what = "director"; o.from = 9; o.to = 18; privateOffice(k, d.room, 1, d.way, o); }
    { const Den d = sideRoom(k, r, 3, c.room, "Photographs", wardDoor(c, "PHOTOGRAPHER")); storeRoom(k, d.room, d.way, 2); }
}

// -------------------------------------------------------------- every floor ---
void floorOf(Storey& k) {
    const Care c = care(k);
    const Ring r = ringed(k, c.hall, "Corridor");
    Storey::Services s = washrooms(k, c.tiled, c.lobby, c.stair);
    s.metal = kSteel; s.doors = TowerDoorLook::Ward;
    k.core(s);
    switch (k.plan.use) {
    case Clinics:    clinicsFloor(k, c, r); break;
    case Pictures:   picturesFloor(k, c, r); break;
    case Theatres:   theatresFloor(k, c, r); break;
    case Laboratory: laboratoryFloor(k, c, r); break;
    case Kitchens:   kitchensFloor(k, c, r); break;
    case Intensive:  intensiveFloor(k, c, r); break;
    case Plant:      plantFloor(k, c, r); break;
    case Children:   childrenFloor(k, c, r); break;
    case Maternity:  maternityFloor(k, c, r); break;
    case Private:    privateFloor(k, c, r); break;
    case Physio:     physioFloor(k, c, r); break;
    case Quiet:      quietFloor(k, c, r); break;
    case Records:    recordsFloor(k, c, r); break;
    default:         wardFloor(k, c, r); break;
    }
    // Between the core and the corridors at its ends: linen on one side, what the cleaners need on the other.
    const Inner in = innerRooms(k, r, c.plain, "Linen store", k.n % 2 ? "Cleaners" : "Equipment");
    if (in.left >= 0) { k.door(in.left, 3, k.cv, wardDoor(c, "LINEN")); storeRoom(k, in.left, 3, k.n % 3 == 2 ? 0 : 1); }
    if (in.right >= 0) { k.door(in.right, 1, k.cv, wardDoor(c, k.n % 2 ? "CLEANERS" : "EQUIPMENT")); storeRoom(k, in.right, 1, k.n % 2 ? 3 : 0); }
    HallLook h;
    h.metal = kSteel; h.pictures = k.plan.use == Private || k.plan.use == Quiet;
    dressHalls(k, r, h);
}

// ------------------------------------------------------------- ground floor ---
void flowerShop(Storey& k, const Den& d, const Care& c) {
    static const Vec3 bloom[7] = { { .70f, .08f, .10f }, { .74f, .50f, .08f }, { .70f, .34f, .44f }, { .68f, .66f, .60f }, { .36f, .16f, .52f }, { .74f, .30f, .06f }, { .20f, .28f, .62f } };
    // Buckets on three steps along the wall, ribbons, bears, sweets, cards that say get well.
    const Run w = d.run(Side::Lo, 1.0f, std::min(d.deep - 8.0f, 8.6f));
    NyPart& q = k.part(shifted(w.f, w.mid()));
    for (int i = 0; i < 3; ++i) { bar(q.of(K::Wood), w.f, w.a, w.b, 0, .22f + .24f * (float)i, .90f - .40f * (float)i - .40f, .90f - .40f * (float)i, c.wood, kNoFoot); }
    k.solid(w.f, w.a, w.b, 0, .9f, 0, .90f);
    for (int i = 0; i < 3; ++i) for (float x = w.a + .22f; x < w.b - .1f; x += .42f) {
        const Vec3 o = w.f.at(x, .22f + .24f * (float)i, .70f - .40f * (float)i), col = k.g.of(bloom);
        NyPart& p = k.part(shifted(w.f, x));
        lathe(p.of(K::Brushed), o, { { .10f, 0 }, { .13f, .22f }, { .11f, .22f }, { 0, .18f } }, kSteel, 8);
        for (int s = 0; s < 7; ++s) {
            const float a = .9f * (float)s, l = .10f + .03f * (float)(s % 3), h = k.g.in(.36f, .50f);
            const Vec3 t = o + Vec3(std::sin(a) * l, h, std::cos(a) * l);
            beam(p.of(K::Plaster), o + kUp * .18f, t, .005f, kSage);
            ball(p.of(K::Plaster), t, Vec3(.045f, .035f, .045f), col * k.g.in(.8f, 1.15f), 3, 6);
        }
    }
    signOver(k.w, w.f, w.mid(), 2.35f, .24f, "FLOWERS AND GIFTS", Vec3(.62f, .28f, .36f), kPaper, true);
    const Face t = d.at(.42f * d.wide, 3.6f, Side::Hi);
    counter(k.w.h, t, -1.5f, 1.5f, .98f, .55f, K::Wood, c.wood, kPaper, 4);
    till(k.part(t), t, 1.0f, .98f, -.25f);
    stock(k.w.h, d.at(.42f * d.wide - 2.1f, 3.6f, Side::Hi), -1.5f, 1.5f, .1f, 5, .40f, .32f, Goods::Sweets, c.wood);
    k.solid(d.at(.42f * d.wide - 2.1f, 3.6f, Side::Hi), -1.5f, 1.5f, 0, 2.1f, 0, .32f);
    TowerSpot& p = k.spot(t, 0, -.95f, FolkAct::Counter, TowerUse::Work, "florist"); p.table = .98f; shift(p, 8, 20);
    k.act(t, 0, .75f, TowerAct::Vend, "Buy flowers for the third floor", 20, 1.1f);
    k.spot(w.f, w.a + 1.6f, 1.45f, FolkAct::Gaze, TowerUse::Gaze, "visitor", true);
}
void pharmacy(Storey& k, const Den& d, const Care& c) {
    // The counter stands across the back of the shop; behind it the white shelves one is not let near.
    const float at_ = d.deep - 5.4f;
    const Face f = d.at(.5f * d.wide, at_, Side::Door);
    const float a = .5f * d.wide - 1.6f;
    buffet(k.w, f, -a, a, 1.05f, .60f, K::SignBoard, c.tone, kWhitewash, 9);
    NyPart& q = k.part(f);
    for (float x = -a + 1.5f; x < a - .5f; x += 2.6f) monitorOn(k.w, turnedBack(shifted(f, x, -.35f, 1.05f)), 0, .05f, .40f, .04f, 0);
    for (int i = 0; i < 3; ++i) { TowerSpot& p = k.spot(f, a * (-.6f + .6f * (float)i), -.95f, FolkAct::Counter, TowerUse::Work, i == 1 ? "pharmacist" : "dispenser"); p.table = 1.05f; shift(p, i == 2 ? 14.0f : 7.0f, i == 2 ? 23.0f : 18.0f); }
    k.act(f, 0, .75f, TowerAct::Vend, "Buy a bandage and something for the pain", 21, 1.3f);
    k.spot(f, .5f * a, .7f, FolkAct::Wait, TowerUse::Wait, "outpatient", true);
    const Run b = d.run(Side::Back, .5f, d.wide - .5f);
    stock(k.w.h, b.f, b.a, b.b, .2f, 6, .36f, .32f, Goods::Boxes, kWhitewash);
    k.solid(b.f, b.a, b.b, 0, 2.4f, 0, .34f);
    for (int i = 0; i < 3; ++i) {
        const Face s = d.at(d.wide * (.25f + .25f * (float)i), d.deep - 2.2f, Side::Hi);
        for (float t : { 1.0f, -1.0f }) stock(k.w.h, { s.o, s.r * t, s.n * t, 0 }, -.9f, .9f, .2f, 5, .38f, .28f, i & 1 ? Goods::Boxes : Goods::Bottles, kWhitewash);
        k.solid(s, -.9f, .9f, 0, 2.1f, -.28f, .28f);
    }
    crate(q.of(K::Metal), f, -1.4f, 1.4f, 2.45f, 2.85f, -.10f, .10f, c.tone, 0);
    letters(q.glow, f, 0, 2.54f, .22f, "PHARMACY", .11f, kNeonGreen * .7f);
    // Shelves one may walk among, and seats for those whose number is not up.
    for (int i = 0; i < 9; ++i) {
        const float row_ = at_ - 5.4f - 4.6f * (float)(i / 3);
        if (row_ < 5.6f) break;
        const Face s = d.at(d.wide * (.30f + .23f * (float)(i % 3)), row_, Side::Hi);
        for (float t : { 1.0f, -1.0f }) stock(k.w.h, { s.o, s.r * t, s.n * t, 0 }, -1.9f, 1.9f, .1f, 4, .38f, .36f, (i + (t > 0)) % 3 == 0 ? Goods::Bottles : (i + (t > 0)) % 3 == 1 ? Goods::Tins : Goods::Boxes, c.blanket);
        k.solid(s, -1.9f, 1.9f, 0, 1.65f, -.36f, .36f);
    }
    seatRow(k, d.at(.5f * d.wide, at_ - 2.3f, Side::Back), -3.0f, 3.0f, c.tone, kRed * .8f, "outpatient", 8, 20);
}

void groundOf(Storey& k) {
    const Care c = care(k);
    GroundLook g;
    g.lobby = look(kWhitewash, Ground::Tiles, Vec3(.54f, .56f, .54f), Vec3(), TowerZone::Public);
    g.lobby.f.dress.dado = 1.2f; g.lobby.f.dress.dadoCol = c.tone; g.lobby.f.dress.dadoSkin = K::Stone; g.lobby.f.grain = 1.0f; g.lobby.ambient = .40f; g.lobby.muffle = .5f;
    g.hall = c.plain; g.hall.zone = TowerZone::Staff; g.back = c.plain;
    g.left = "Flowers and gifts"; g.right = "Pharmacy";
    g.leftLook = look(lerp(kCream, kPaper, .5f), Ground::Boards, kOak * 1.3f, kOak * 1.05f, TowerZone::Public); g.leftLook.f.grain = .16f;
    g.rightLook = look(kWhitewash, Ground::Tiles, Vec3(.60f, .62f, .60f), Vec3(), TowerZone::Public); g.rightLook.f.grain = .8f;
    g.metal = kSteel;
    const GroundPlan p = groundFloor(k, g, { "Guards", "Admitting beds", "Linen in", "Main switch" });
    Storey::Services s = washrooms(k, c.tiled, g.lobby, c.stair);
    s.look.zone = TowerZone::Public; s.doors = TowerDoorLook::Ward;
    k.core(s);
    const Box3 b = k.box(p.lobby);
    {   // Straight in from the street: a long desk, three people behind it, and a line on the floor to follow.
        const Face f = k.at(k.cu + 5.6f, k.core0 - 4.6f, kToFront);
        guardDesk(k, f, 5.2f, c.tone, kWhitewash, "admissions clerk");
        crate(k.part(f).of(K::Metal), f, -1.9f, 1.9f, 2.55f, 2.95f, -.30f, -.10f, c.tone, 0);
        written(k.part(f).of(K::Paper), f, 0, 2.66f, .20f, 3.6f, "ADMISSIONS", -.09f, kPaper);
        for (float x : { -1.8f, 1.8f }) beam(k.part(f).of(K::Brushed), f.at(x, 2.95f, -.2f), f.at(x, k.top - k.y, -.2f), .015f, kSteel);
        directory(k, k.wall(p.lobby, 2), k.x(p.lobby, 2, k.cu - 4.95f), kSteel);
        Mesh& m = k.part(p.lobby).of(K::Plaster);
        static const Vec3 line[3] = { { .60f, .10f, .06f }, { .08f, .26f, .56f }, { .62f, .50f, .08f } };
        for (int i = 0; i < 3; ++i) flat(k.w.h, m, k.cu - 2.60f + .16f * (float)i, k.cu - 2.50f + .16f * (float)i, b.v0 + 1.0f, b.v1 - .3f, k.y + .006f, true, line[i]);
        for (int side = 0; side < 2; ++side) for (int i = 0; i < 3; ++i) {
            const float u = side ? k.cu + 8.6f : k.cu - 8.6f;
            if (side && i > 1) continue;
            seatRow(k, k.at(u, b.v0 + 4.4f + 1.9f * (float)i, i & 1 ? kToFront : kToBack), -2.4f, 2.4f, c.tone, Vec3(.62f, .34f, .12f), "somebody waiting", 7, 22);
        }
        wheelchair(k.w, k.at(k.cu - 4.9f, b.v0 + .9f, kToBack));
        wheelchair(k.w, k.at(k.cu - 5.8f, b.v0 + .9f, kToBack));
        // A tank with fish in it, because it makes people breathe slower.
        const Face t = k.wall(p.lobby, 3);
        aquarium(k.w, t, { k.x(p.lobby, 3, b.v0 + 12.6f), k.x(p.lobby, 3, b.v0 + 12.6f) + 2.4f, .8f, 1.7f, .5f }, 9, Vec3(.05f, .28f, .36f), true);
        k.act(t, k.x(p.lobby, 3, b.v0 + 12.6f) + 1.2f, 1.1f, TowerAct::Read, "Count the fish", 702, 1.0f);
        for (float v : { 3.2f, 8.4f, 13.6f }) for (float u : { -9.0f, -3.0f, 3.0f, 9.0f }) tubes(k.w, k.cu + u, b.y1, b.v0 + v, 1.4f, true, (int)(v + u) % 2 ? 150.0f : 0.0f);
        { const Face r = k.wall(p.lobby, 1); const float x = k.x(p.lobby, 1, b.v0 + 7.2f), y = k.x(p.lobby, 1, b.v0 + 10.4f); newsstand(k, r, std::min(x, y), std::max(x, y)); }
        TowerSpot& q = k.spot(k.at(k.cu + 1.2f, b.v0 + 4.0f, kToFront), 0, 0, FolkAct::Stand, TowerUse::Post, "porter"); shift(q, 0, 24);
        for (float u : { -1.0f, 1.0f }) palm(k.w.h, k.cu + u * 3.4f, k.y, b.v0 + .9f, 2.0f, kWhitewash);
    }
    if (p.left >= 0) {
        const Den d(k, p.left, 0);
        flowerShop(k, d, c);
        // Behind the flowers, tea.
        const Box3 e = k.box(p.left);
        for (int i = 0; i < 4; ++i) for (int j = 0; j < 3; ++j) {
            const Face t = k.at(e.u0 + 2.6f + 3.6f * (float)i, e.v0 + 12.4f + 3.1f * (float)j, kToFront);
            if (e.u0 + 2.6f + 3.6f * (float)i > e.u1 - 1.4f || e.v0 + 12.4f + 3.1f * (float)j > e.v1 - 3.0f) continue;
            roundTable(k.part(t), t.o, .45f, kPaper, true);
            k.solid(t, -.38f, .38f, 0, .75f, -.38f, .38f);
            spotsAround(k, t, .45f, .45f, 1, (i + j) % 2 == 0, Seat::Slat, c.wood, j % 2 ? FolkAct::SitDrink : FolkAct::SitTalk, TowerUse::Coffee, "visitor");
        }
        const Run w = d.run(Side::Back, 1.5f, d.wide - 1.5f);
        buffet(k.w, shifted(w.f, 0, 1.9f), w.a, w.b, 1.0f, .6f, K::SignBoard, c.tone, kWhitewash, 10);
        stock(k.w.h, w.f, w.a, w.b, .9f, 3, .38f, .30f, Goods::Tins, c.wood);
        till(k.part(shifted(w.f, w.b, 1.9f)), shifted(w.f, 0, 1.9f), w.b - .5f, 1.0f, -.3f);
        coffeePot(k, shifted(w.f, 0, 1.55f), w.mid(), 1.0f, 0);
        TowerSpot& q = k.spot(w.f, w.mid() - .8f, .85f, FolkAct::Counter, TowerUse::Work, "tea lady"); q.table = 1.0f; shift(q, 7, 20);
        k.act(w.f, w.mid(), 2.65f, TowerAct::Coffee, "Have a cup of tea", 0, 1.1f);
        k.spots(p.left, 3.0f, 105);
    }
    if (p.right >= 0) { pharmacy(k, Den(k, p.right, 0), c); k.troughs(p.right, 3.6f, 90); }
    guardRoom(k, p.back[0], 0);
    {   // Beds that go up to the wards in the morning; the ambulances' way in is by the dock.
        const Den d(k, p.back[1], 0);
        for (int i = 0; i < 4; ++i) { const Face f = d.hang(Side::Hi, 3.2f + 2.6f * (float)i); if (3.2f + 2.6f * (float)i > d.deep - 1.2f) break; Patient q; q.who = "patient, just brought in"; q.side = d.toward(f, Side::Back); q.empty = i > 1; q.drip = i == 0; q.id = 60 + i; sickBed(k, f, q); bedCurtain(k, f, 1.25f, 2.3f, i ? .85f : .3f, -q.side, c.blanket); }
        const Face t = d.at(3.3f, .55f * d.deep, Side::Hi);
        station(k, t, 3.0f, c, "Ask where they took him", "nurse", 140);
        trolley(k.w, d.at(3.4f, d.deep - .8f, Side::Door), c.blanket, 2);
        lit(d, 85);
    }
    storeRoom(k, p.back[2], 0, 1);
    switchRoom(k, p.back[3], 0);
    if (p.dock >= 0) loadingDock(k, p.dock);
}
}

}

const KindRule kHospital = { wing::plansOf, wing::groundOf, wing::floorOf };

} } // namespace pm::nytower
