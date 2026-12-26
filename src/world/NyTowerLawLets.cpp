// NyTowerLawLets.cpp - the floors of Quarrier House where no law is practised: the refectory, and
// what the firm lets to others - doctors by the hour, and a country too small for a house of its own.
#include "NyTowerLaw.h"

namespace pm { namespace nytower { namespace quarrier {
// ------------------------------------------------------------------ the refectory ---
void billiards(Storey& k, const Face& f) {
    NyPart& q = k.part(f);
    Mesh& m = q.of(K::Wood);
    crate(m, f, -1.45f, 1.45f, .62f, .86f, -.82f, .82f, kWalnut * 1.7f, 0);
    crate(q.of(K::Plaster), f, -1.30f, 1.30f, .86f, .863f, -.67f, .67f, kBaize * 2.2f, 0);
    for (float d : { -.82f, .68f }) crate(m, f, -1.45f, 1.45f, .86f, .90f, d, d + .14f, kWalnut * 2, 0);
    for (float x : { -1.45f, 1.31f }) crate(m, f, x, x + .14f, .86f, .90f, -.82f, .82f, kWalnut * 2, 0);
    for (float x : { -1.2f, 1.2f }) for (float d : { -.6f, .6f }) lathe(m, f.at(x, 0, d), { { .07f, 0 }, { .10f, .08f }, { .05f, .2f }, { .09f, .5f }, { .09f, .62f } }, kWalnut * 1.6f, 9);
    static const Vec3 colour[5] = { { .60f, .05f, .04f }, { .62f, .60f, .54f }, { .64f, .46f, .05f }, { .05f, .10f, .36f }, { .03f, .03f, .03f } };
    for (int i = 0; i < 9; ++i) ball(q.of(K::Plaster), f.at(k.g.in(-1.1f, 1.1f), .892f, k.g.in(-.5f, .5f)), Vec3(.029f, .029f, .029f), colour[i % 5], 5, 8);
    rod(m, f.at(-.6f, .90f, .3f), f.at(.75f, .93f, .1f), .012f, .006f, kOak * 1.6f, 6);
    k.solid(f, -1.45f, 1.45f, 0, .9f, -.82f, .82f);
    k.act(f, .3f, 1.2f, TowerAct::Exercise, "Play a frame against the tax department", 10, 1.1f);
    k.spot(f, -.8f, 1.15f, FolkAct::OnHips, TowerUse::Chat, "at billiards", true);
    k.spot(f, .8f, -1.15f, FolkAct::OnHips, TowerUse::Chat, "at billiards");
    for (float e : { -.6f, .6f }) { const Vec3 p = k.t.inPlan(f.at(e, 0, 0)); dish(k.w, p.x, k.top, p.z, e < 0 ? 95.0f : 0.0f, kBaize * 1.5f, 1.0f); }
}
void chess(Storey& k, const Face& t, int group) {
    NyPart& q = k.part(t);
    table(k, t, .45f, .38f, kWalnut * 1.8f);
    for (int i = 0; i < 8; ++i) for (int j = 0; j < 8; ++j) { const float x = -.24f + .06f * (float)i, d = -.24f + .06f * (float)j; crate(q.of(K::Paper), t, x, x + .06f, .75f, .756f, d, d + .06f, (i + j) & 1 ? kPaper : kWalnut, kNoFoot | kNoEnds); }
    for (int s = 0; s < 18; ++s) lathe(q.of(K::SignBoard), t.at(-.21f + .06f * (float)k.g.n(8), .756f, -.21f + .06f * (float)k.g.n(8)), { { .018f, 0 }, { .008f, .02f }, { .013f, .045f }, { 0, .055f } }, s & 1 ? kPaper : kBlack * 1.4f, 6);
    for (float s : { -1.0f, 1.0f }) {
        const Face w{ t.at(0, 0, s * .66f), t.r * -s, t.n * -s, 0 };
        chair(q, w, Seat::Slat, kWalnut * 1.9f);
        TowerSpot& m = k.spot(w, 0, 0, FolkAct::SitTable, TowerUse::Chat, "at chess"); m.table = .75f; m.group = group;
    }
}
void servery(Storey& k, int room, bool cold) {                  // trays at one end, the till at the other
    const Box3 e = k.box(room);
    const Face w = k.wall(room, cold ? 3 : 1), c = shifted(w, 0, 2.05f);
    buffet(k.w, c, .9f, w.len - .9f, .92f, .70f, K::Brushed, kSteel, kSteel * 1.1f, 6);
    buffet(k.w, shifted(w, 0, .60f), .3f, w.len - .3f, .90f, .58f, K::Brushed, kSteel * .9f, kSteel, 5);
    NyPart& q = k.part(shifted(c, .5f * w.len));
    for (float x = 1.2f; x < w.len - 2.0f; x += .55f) crate(q.of(K::Plaster), c, x, x + .42f, .925f, .96f, -.56f, -.16f, lerp(Vec3(.52f, .22f, .05f), Vec3(.22f, .34f, .07f), k.g.f()), 0);
    pipeRun(k.w, { c.at(.9f, .82f, .20f), c.at(w.len - .9f, .82f, .20f) }, .018f, kChrome);
    till(q, c, w.len - 1.4f, .92f, -.3f);
    for (float x : { .3f, .65f }) { TowerSpot& s = k.spot(c, x * w.len, -1.02f, FolkAct::Cook, TowerUse::Work, "cook"); s.from = 7; s.to = 15.5f; s.table = .92f; }
    k.act(c, .5f * w.len, .65f, TowerAct::Vend, cold ? "Take a tray of the cold table" : "Take a tray", 3, 1.3f);
    if (!cold) k.act(turnedBack(c), -.48f * w.len, 1.02f, TowerAct::Cook, "Ladle out the soup", 3, .8f);
    signOver(k.w, w, .5f * w.len, 2.2f, .16f, cold ? "COLD TABLE" : "SOUP  ROAST  PLUMS", kBlack, kPaper);
    if (cold) corliss::coffeeBar(k, k.at(e.u1 - 3.0f, k.cv, kToLeft), 3.4f, kOak * 1.5f); else billiards(k, k.at(e.u0 + 3.6f, k.cv, kToRight));
    k.troughs(room, 3.4f, 80);
}
void scullery(Storey& k, int room, bool dishes) {
    const Box3 e = k.box(room);
    const Face f = k.wall(room, 2), a = k.wall(room, 1);
    buffet(k.w, shifted(f, 0, .85f), .3f, f.len - .3f, .90f, .80f, K::Brushed, kSteel, dishes ? kSteel * .8f : kIron * 2, 6);
    bar(k.part(f).of(K::Brushed), f, .3f, f.len - .3f, 2.05f, 2.5f, 0, 1.0f, kSteel * .9f, 0);
    for (float x = .8f; x < f.len - .6f; x += .8f) {
        NyPart& q = k.part(shifted(f, x));
        if (dishes) crate(q.of(K::Plaster), f, x - .14f, x + .14f, .90f, 1.12f, .25f, .53f, kTileWhite, 0);
        else lathe(q.of(K::Brushed), f.at(x, .90f, .4f), { { .19f, 0 }, { .19f, .26f }, { .17f, .26f }, { .16f, .1f }, { 0, .1f } }, kSteel, 11);
    }
    for (float x : { .3f, .7f }) { TowerSpot& s = k.spot(f, x * f.len, 1.3f, dishes ? FolkAct::Wipe : FolkAct::Cook, TowerUse::Work, dishes ? "dish washer" : "cook", true); s.table = .9f; s.from = 6.5f; s.to = 16; }
    k.act(f, .5f * f.len, 1.35f, dishes ? TowerAct::Wash : TowerAct::Cook, dishes ? "Wash two hundred plates" : "Stir the soup", dishes ? 5 : 4, .9f);
    for (int j = 0; j < 2; ++j) {
        const float v = e.v1 - 3.8f - 2.6f * (float)j;
        if (v < e.v0 + 2.2f) break;
        const Face t = k.at(midU(e), v, kToFront);
        table(k, t, std::min(1.9f, .5f * (e.u1 - e.u0) - 1.4f), .45f, kSteel, .92f);
        k.spot(t, .4f, .8f, FolkAct::Counter, TowerUse::Work, "kitchen hand", true).table = .92f;
    }
    rack(k, a, 1.6f, a.len - 3.0f, 2.0f, .45f, 3);
    k.troughs(room, 3.0f, 90);
}
void refectoryFloor(Storey& k, const Looks& l) {
    RoomLook room = look(Vec3(.58f, .52f, .40f), Ground::Checks, Vec3(.42f, .40f, .34f), Vec3(.10f, .16f, .12f), TowerZone::Visitors);
    room.f.grain = .6f; room.f.dress.dado = 1.05f; room.f.dress.dadoCol = kOak * 1.6f; room.blind = Blind::Net; room.cloth = kLinen; room.frame = kBronze; room.muffle = .4f;
    const Open o = corliss::openStorey(k, room, l.hall, "Refectory");
    beginRing(k, l, false);
    const Box3 h = k.box(o.front);
    // Long tables as in a college: a partner sits down between two clerks and says so afterwards.
    const float lo = h.v0 + 1.0f, hi = h.v1 - 5.0f, half = .5f * (hi - lo);
    const int n = (int)((h.u1 - h.u0 - 1.6f) / 2.6f), per = (int)(half * 2 / .70f);
    for (int i = 0; i < n; ++i) {
        const Face t = k.at(h.u0 + .8f + (h.u1 - h.u0 - 1.6f) * ((float)i + .5f) / (float)n, lo + half, kToRight);
        table(k, t, half, .42f, kOak * 1.7f);
        for (float s : { -1.0f, 1.0f }) {
            const Face b = shifted(t, 0, s * .72f);
            crate(k.part(b).of(K::Wood), b, -half + .1f, half - .1f, .42f, .46f, -.15f, .15f, kOak * 1.4f, 0);
            for (float x : { -.8f, 0.0f, .8f }) crate(k.part(b).of(K::Wood), b, x * half - .03f, x * half + .03f, 0, .42f, -.12f, .12f, kOak * 1.2f, kNoFoot);
            for (int p = 0; p < per; ++p) {
                const float x = half * (2 * ((float)p + .5f) / (float)per - 1);
                if (k.g.chance(.35f)) { crate(k.part(t).of(K::Hide), t, x - .20f, x + .20f, .752f, .762f, s * .24f - .14f, s * .24f + .14f, kOxblood * 1.7f, 0); plateAt(k.part(t).of(K::Hide), t.at(x - .03f, .764f, s * .24f), .11f, Vec3(.46f, .28f, .10f)); }
                if (p % 2 != (s > 0 ? 1 : 0)) continue;
                const Face c{ b.at(x, 0, 0), t.r * -s, t.n * -s, 0 };
                TowerSpot& q = k.spot(c, 0, 0, FolkAct::SitEat, TowerUse::Lunch, "at lunch"); q.table = .75f; q.tableAt = .30f; q.group = 1800 + i;
            }
        }
    }
    servery(k, o.left, false);
    servery(k, o.right, true);
    lightLines(k, o.front, 4.4f, 130, kWarm);
    int nth = 0;
    for (const Bay& b : k.bays(2, 9.5f)) {
        const int kind = nth++ % 5;
        static const char* const name[] = { "Kitchen", "Partners' table", "Games room", "Nap room", "Scullery" };
        const int p = slot(k, o.r, b, kind == 0 || kind == 4 ? l.tiled : kind == 1 ? l.dark : kind == 2 ? l.room : l.plain, name[kind]);
        k.door(p, 0, doorAt(k, o.r, b), kind == 0 || kind == 4 ? steelDoor(name[kind]) : woodDoor(name[kind], kind == 1));
        const Box3 e = k.box(p);
        const Face a = k.wall(p, 1), c = k.wall(p, 3);
        if (kind == 0 || kind == 4) scullery(k, p, kind == 4);
        else if (kind == 1) meetingRoom(k, p, 0, kWalnut * 2, l.cloth * 1.7f, false);
        else if (kind == 2) {
            for (float d = 3.0f; e.v1 - e.v0 - d > 6; d += 4.0f) billiards(k, k.at(midU(e), e.v1 - d, kToFront));
            for (float x : { .28f, .72f }) chess(k, k.at(lerpf(e.u0, e.u1, x), e.v0 + 3.6f, kToRight), x > .5f ? 1851 : 1850);
            k.spots(p, 2.6f, 55);
        } else {
            for (int j = 0; j < 5; ++j) if (3.4f + 2.6f * (float)j < c.len - 1.0f) cot(k, shifted(c, 3.4f + 2.6f * (float)j), "Close your eyes for ten minutes", 30 + j);
            corliss::hang(k, p, 1, 1.2f, 1.6f, 1.0f, Picture::Fields, kOak);
            k.spots(p, 3.4f, 35);
        }
    }
    corliss::dressOpen(k, o);
}

// ------------------------------------------------------------- the floors it lets ---
void couch(Storey& k, const Face& f, const Vec3& cloth) {
    NyPart& q = k.part(f);
    Mesh& c = q.of(K::Plaster);
    const size_t from = c.verts.size();
    crate(c, f, -.95f, .95f, .20f, .44f, -.36f, .36f, cloth, 0);
    block(c, f.at(-.68f, .52f, 0), f.r * .28f + kUp * -.10f, kUp * .06f + f.r * .02f, f.n * .34f, cloth * 1.15f);
    smooth(c, from, .9f);
    crate(c, f, .15f, .97f, .44f, .455f, -.37f, .37f, Vec3(.34f, .10f, .06f), 0);
    for (float x : { -.85f, .85f }) for (float d : { -.3f, .3f }) lathe(q.of(K::Varnished), f.at(x, 0, d), { { .025f, 0 }, { .04f, .1f }, { .04f, .20f } }, kWalnut * 1.5f, 8);
    k.solid(f, -.95f, .95f, 0, .44f, -.36f, .36f);
}
void dentistChair(Storey& k, const Face& f) {
    NyPart& q = k.part(f);
    Mesh &m = q.of(K::Metal), &c = q.of(K::Plaster);
    const Vec3 col(.20f, .40f, .42f);
    lathe(m, f.o, { { .32f, 0 }, { .32f, .05f }, { .12f, .10f }, { .12f, .42f } }, kSteel, 14);
    block(c, f.at(.10f, .50f, 0), f.r * .32f, kUp * .06f, f.n * .26f, col);
    block(c, f.at(.72f, .42f, 0), f.r * .36f - kUp * .06f, kUp * .045f, f.n * .22f, col);
    block(c, f.at(-.52f, .70f, 0), f.r * -.36f + kUp * .20f, kUp * .05f + f.r * .028f, f.n * .26f, col);
    block(c, f.at(-.92f, .93f, 0), f.r * -.12f + kUp * .06f, kUp * .045f, f.n * .13f, col * 1.2f);
    for (float d : { -.32f, .32f }) crate(m, f, -.25f, .25f, .68f, .72f, d - .035f, d + .035f, kSlate, 0);
    rod(m, f.at(.2f, 0, -.72f), f.at(.2f, 1.95f, -.72f), .03f, .03f, kSteel, 8);           // lamp and tray on one post
    beam(m, f.at(.2f, 1.93f, -.72f), f.at(-.55f, 1.98f, -.10f), .02f, kSteel);
    rod(m, f.at(-.55f, 1.86f, -.08f), f.at(-.55f, 1.96f, -.08f), .17f, .10f, kPaper, 14);
    crate(q.glow, f, -.65f, -.45f, 1.845f, 1.857f, -.18f, .02f, kWarm, 0);
    crate(m, f, -.10f, .32f, .98f, 1.0f, -.60f, -.22f, kSteel, 0); beam(m, f.at(.2f, .97f, -.72f), f.at(.12f, .97f, -.45f), .02f, kSteel);
    lathe(c, f.at(.62f, 0, -.66f), { { .10f, 0 }, { .08f, .8f }, { .16f, .88f }, { .15f, .90f }, { .05f, .84f }, { 0, .84f } }, kTileWhite, 12);
    k.solid(f, -1.0f, 1.0f, 0, .9f, -.80f, .30f);
}
enum Trade_ { Couch, Teeth, Eyes, Marriages, Sleep };
struct Tenant { const char* name; Trade_ trade; };
const Tenant kTenants[] = { { "DR SELMA VOSS", Couch }, { "R. PINTER  DENTIST", Teeth }, { "DR AMOS KEEL", Couch }, { "OSTREA  SPECTACLES", Eyes }, { "MRS LAUGHTON  MARRIAGES", Marriages }, { "DR I. FALK", Couch }, { "BRIGHT AND SON  TEETH", Teeth }, { "PROF. MESMIN  SLEEP", Sleep }, { "DR ORLA QUIN", Couch }, { "ADLER  SPECTACLES", Eyes } };

void consulting(Storey& k, int o, int w, Trade_ trade, int nth) {
    const int way = across(w);
    const Box3 e = k.box(o);
    const Face f = k.wall(o, w), a = k.wall(o, (way + 1) & 3), c = k.wall(o, (way + 3) & 3);
    const float mu = midU(e), mv = midV(e);
    const Face m = k.at(mu, mv, way == 0 ? kToFront : way == 2 ? kToBack : way == 1 ? kToRight : kToLeft);        // looks at the door
    if (trade == Couch || trade == Sleep) {
        const bool sleep = trade == Sleep;
        const Face t = shifted(m, .15f, -.35f);
        couch(k, t, sleep ? kNavy * 2.5f : kLeather * 1.9f);
        const Face p = shifted(m, -.9f, -1.45f);
        chair(k.part(p), p, Seat::Club, kLeather * 1.3f);
        TowerSpot& q = k.spot(p, 0, 0, FolkAct::SitRead, TowerUse::Work, "analyst"); q.from = 10; q.to = 19;
        k.spot(t, .55f, 0, FolkAct::SitTalk, TowerUse::Wait, "patient").seat = .44f;
        k.act(t, .1f, .85f, TowerAct::Treat, sleep ? "Let yourself be put to sleep" : "Lie down and begin with your mother", sleep ? 11 : 10, .9f);
        if (!onGlass(k, o, way + 1)) books(k.w.h, a, 1.4f, std::max(2.0f, a.len - .3f), 0, 6, .36f, .045f, kWalnut * 1.6f);
        corliss::hang(k, o, way + 3, 1.35f, .8f, .6f, sleep ? Picture::Discs : Picture::Strokes, kSlate);
        rug(k.w, mu - 1.3f, mu + 1.3f, mv - 1.3f, mv + 1.2f, k.y + .004f, Vec3(.26f, .07f, .05f), kGold * .6f);
        globe(k.w, mu, e.y1, mv, .15f, 85, .4f);
    } else if (trade == Teeth) {
        dentistChair(k, m);
        TowerSpot& q = k.spot(m, -.55f, .72f, FolkAct::Counter, TowerUse::Work, "dentist", true); q.table = .9f; q.from = 9; q.to = 18;
        k.act(m, .35f, .75f, TowerAct::Treat, "Sit down and open wide", 12 + nth % 2, .9f);
        buffet(k.w, shifted(f, 0, .5f), .3f, f.len - .3f, .88f, .48f, K::Brushed, kPaper * .9f, kSteel, 5);
        for (float x = .7f; x < f.len - .5f; x += .6f) lathe(k.part(f).of(K::Chrome), f.at(x, .88f, .25f), { { .05f, 0 }, { .05f, .12f }, { .02f, .14f }, { 0, .15f } }, k.g.chance(.5f) ? Vec3(.20f, .42f, .46f) : kChrome, 8);
        k.troughs(o, 2.6f, 100);
    } else if (trade == Eyes) {
        const float x = .5f * c.len;
        bar(k.part(c).of(K::Paper), c, x - .3f, x + .3f, 1.1f, 2.05f, 0, .03f, kPaper, 0);
        static const char* const line[5] = { "E", "F P", "T O Z", "L P E D", "P E C F D" };
        for (int s = 0; s < 5; ++s) written(k.part(c).of(K::Enamel), c, x, 1.84f - .175f * (float)s, .16f - .026f * (float)s, .54f, line[s], .034f, kBlack);
        const Face p = turnedBack(shifted(c, x, std::min(2.6f, wideOf(k, o, w) - 1.0f)));
        chair(k.part(p), p, Seat::Club, Vec3(.22f, .34f, .36f));
        TowerSpot& z = k.spot(p, 0, 0, FolkAct::Sit, TowerUse::Wait, "patient"); z.from = 9; z.to = 17;
        k.spot(c, x + .7f, .7f, FolkAct::Talk, TowerUse::Work, "optician");
        k.act(c, x, 1.4f, TowerAct::Treat, "Read the bottom line", 14, .9f);
        stock(k.w.h, a, 1.4f, std::max(2.2f, a.len - .4f), .8f, 3, .38f, .25f, Goods::Tins, kOak * 1.5f);
        k.troughs(o, 2.6f, 80);
    } else {
        const Face t = k.at(mu, mv, way & 1 ? kToFront : kToRight);
        corliss::sofas(k, t, Vec3(.44f, .22f, .24f), kOak * 1.4f);
        TowerSpot& q = k.spot(f, .5f * f.len, .6f, FolkAct::Talk, TowerUse::Work, "counsellor"); q.from = 10; q.to = 18;
        k.act(f, .5f * f.len + .5f, .6f, TowerAct::Treat, "Hear both sides of a marriage", 15, 1.0f);
        k.spots(o, 2.2f, 60);
    }
}
void doctorsFloor(Storey& k, const Looks& l) {
    const Ring r = ringed(k, l.hall, "Corridor");
    beginRing(k, l, false);
    int nth = k.n * 3;
    for (int w = 0; w < 4; ++w) for (const Bay& b : row(k, r, w, w & 1 ? 11.0f : 9.0f)) {
        const Tenant& d = kTenants[nth++ % 10];
        const int way = across(w);
        const bool clean = d.trade == Teeth || d.trade == Eyes;
        RoomLook wait = l.hall; wait.f.dress.dado = 0; wait.f.dress.wall = clean ? Vec3(.46f, .56f, .54f) : Vec3(.46f, .40f, .32f); wait.blind = Blind::Venetian; wait.cloth = kLinen; wait.frame = kBronze; wait.zone = TowerZone::Visitors;
        RoomLook in = clean ? wait : l.dark; in.zone = TowerZone::Private;
        if (clean) { in.f.ground = Ground::Tiles; in.f.fa = kTileWhite * .8f; in.f.grain = .4f; }
        const Suite s = suite(k, r, b, wait, in, d.name, 5.6f, d.trade == Teeth ? 3.8f : 4.4f, glazed(d.name), woodDoor("CONSULTING"));
        if (s.inner.empty()) { consulting(k, s.outer, w, d.trade, 0); continue; }
        waitingRoom(k, s.outer, way, d.trade == Teeth ? Vec3(.40f, .20f, .10f) : l.cloth * 1.9f, "Say you have an appointment", true);
        int one = 0;
        for (int o : s.inner) consulting(k, o, w, d.trade, one++);
    }
    const Inner in = innerRooms(k, r, l.plain, "Case histories", "Pantry");
    if (in.left >= 0) { k.door(in.left, 3, k.cv, glazed("RECORDS")); storeRoom(k, in.left, 3, 2); }
    if (in.right >= 0) { k.door(in.right, 1, k.cv, glazed("PANTRY")); kitchenette(k, in.right, 1, kSage * 1.5f); }
    endRing(k, r, true);
}

// A country too small for a house of its own.
const Vec3 kFlagBlue(.05f, .17f, .34f), kFlagYellow(.60f, .42f, .08f);
void visaHall(Storey& k, int room) {
    const Box3 h = k.box(room);
    {   // the windows, of which two are open
        const Face w = k.wall(room, 3), g = shifted(w, 0, 2.7f);
        guichet(k.w, g, 1.1f, w.len - .1f, 5, kFlagBlue * 1.3f, kBrass, kMarble * .7f, 2.3f);
        for (int i = 0; i < 5; ++i) {
            const float x = 1.1f + (w.len - 1.2f) * ((float)i + .5f) / 5.0f;
            if (i < 3) { TowerSpot& s = k.spot(g, x, -1.0f, FolkAct::Till, TowerUse::Work, "consular clerk"); s.table = 1.08f; s.from = 9; s.to = 13; }
            if (i < 2) k.spot(g, x, .75f, FolkAct::Wait, TowerUse::Wait, "applicant", true);
            const char no[2] = { (char)('1' + i), 0 };
            signOver(k.w, g, x, 2.42f, .14f, no, kFlagBlue, kPaper);
        }
        k.act(g, .5f * (w.len + 1.0f), .8f, TowerAct::Desk, "Apply for a visa", 12, 1.0f);
        rack(k, w, 1.3f, w.len - .3f, 2.0f, .45f, 2);
    }
    for (int j = 0; j < 4; ++j) for (int i = 0; i < 8; ++i) {
        const Face f = k.at(h.u0 + 6.8f + 1.5f * (float)j, midV(h) - 3.1f + .66f * (float)i, kToLeft);
        chair(k.part(f), f, Seat::Shell, i % 2 ? kFlagBlue * 1.6f : kFlagYellow);
        if ((i * 3 + j) % 4 != 1) k.spot(f, 0, 0, i % 3 == 0 ? FolkAct::SitDoze : i % 3 == 1 ? FolkAct::SitPaper : FolkAct::Sit, TowerUse::Wait, "applicant");
    }
    const Face w = k.wall(room, 1);
    const float x = .5f * w.len;
    painting(k.w.h, w, x, 1.2f, 1.1f, 1.4f, Picture::Portrait, kGold);                      // the president, one of several
    flag(k, w.at(x - 1.3f, 0, .4f), kFlagBlue * 1.5f, kFlagYellow); flag(k, w.at(x + 1.3f, 0, .4f), kFlagBlue * 1.5f, kFlagYellow);
    k.act(w, x, 1.0f, TowerAct::Read, "Read who is president this week", 306, 1.0f);
    // The booth for photographs, with its stool and its curtain.
    const Face p = k.at(h.u1 - 1.2f, h.v0 + 1.6f, kToLeft);
    NyPart& q = k.part(p);
    Mesh& m = q.of(K::Metal);
    crate(m, p, -.95f, .95f, 0, 2.05f, -.80f, -.72f, kFlagBlue * 1.5f, kNoFoot);
    crate(m, p, .20f, .95f, 0, 2.05f, -.72f, .10f, kFlagYellow, kNoFoot);
    crate(m, p, -.95f, -.88f, 0, 2.05f, -.72f, .10f, kFlagYellow, kNoFoot);
    crate(m, p, -.95f, .95f, 2.05f, 2.15f, -.80f, .10f, kFlagBlue * 1.5f, 0);
    curtain(q.of(K::Velvet), p, -.85f, -.35f, .65f, 2.0f, .06f, .04f, .09f, kOxblood * 1.8f, true);
    lathe(m, p.at(-.35f, 0, -.35f), { { .16f, 0 }, { .03f, .05f }, { .03f, .5f }, { .17f, .52f }, { 0, .56f } }, kSteel, 10);
    k.solid(p, -.95f, .95f, 0, 2.05f, -.80f, .10f, Surface::Metal);
    k.act(p, .3f, .8f, TowerAct::Vend, "Have four photographs taken", 9, .9f);
    for (float u : { .3f, .7f }) for (float v : { .28f, .72f }) globe(k.w, lerpf(h.u0, h.u1, u), h.y1, lerpf(h.v0, h.v1, v), .22f, 125, .45f);
}
void nationalDay(Storey& k, int o, int w) {                     // small glasses, and a piano nobody has tuned
    const Box3 e = k.box(o);
    for (float s : { .28f, .72f }) for (float t : { .30f, .58f }) {
        const Face m = k.at(lerpf(e.u0, e.u1, s), lerpf(e.v0, e.v1, w == 0 ? 1 - t : t), kToFront);
        roundTable(k.part(m), m.o, .40f, kLinen, true);
        k.solid(m, -.33f, .33f, 0, .75f, -.33f, .33f);
        for (int g = 0; g < 5; ++g) glassAt(k.part(m).of(K::Metal), m.at(-.2f + .1f * (float)g, .752f, .1f * (float)(g % 2)), .10f, Vec3(.60f, .40f, .06f));
        k.spot(m, 0, .8f, FolkAct::Cup, TowerUse::Chat, "guest of the consul", true); k.spot(turnedBack(m), .2f, .8f, FolkAct::Talk, TowerUse::Chat, "guest of the consul", true);
    }
    const Face f = shifted(k.wall(o, w), .5f * k.wall(o, w).len, .8f);
    piano(k.w, f, false);
    k.act(f, 0, 1.2f, TowerAct::Piano, "Play the anthem, slowly", 3, 1.1f);
    pendant(k.w.h, k.w.h.at(midU(e), k.top - .03f, midV(e)), .45f, .55f, Light::Tiers, 180);
}
void cipherRoom(Storey& k, int o, int w) {
    const Face f = k.wall(o, w), x = k.wall(o, (across(w) + 1) & 3);
    buffet(k.w, shifted(f, 0, .7f), .3f, f.len - .3f, .76f, .66f, K::Metal, kSage, kSlate * 1.6f, 4);
    for (float p = .8f; p < f.len - .5f; p += .9f) {
        NyPart& q = k.part(shifted(f, p));
        bar(q.of(K::Metal), f, p - .36f, p + .36f, .76f, 1.35f, .05f, .45f, kSage * 1.4f, 0);
        gauge(q, shifted(f, 0, .455f), p - .15f, 1.18f, 0, .07f);
        for (int s = 0; s < 4; ++s) { const float e = p - .24f + .16f * (float)s; rod(q.of(K::Enamel), f.at(e, .92f, .45f), f.at(e, .92f, .49f), .03f, .03f, kBlack, 8); }
    }
    const Face s = turnedBack(shifted(f, .5f * f.len, 1.25f));
    deskChair(k.w, s, kSlate);
    TowerSpot& p = k.spot(s, 0, 0, FolkAct::SitTable, TowerUse::Work, "cipher clerk"); p.table = .76f; p.from = 0; p.to = 24;
    k.act(f, .5f * f.len + .9f, 1.1f, TowerAct::Computer, "Listen to what the capital wants", 932, .8f);
    const float bag = std::max(1.6f, .5f * x.len);
    k.act(x, bag, .9f, TowerAct::Safe, "Open the diplomatic bag", 32, .8f);
    sack(k.w, x, bag, .3f, .26f, kBrief, "BAG");
    k.spots(o, 2.6f, 45);
}
void consulateFloor(Storey& k, const Looks& l) {
    RoomLook hall = look(Vec3(.60f, .57f, .48f), Ground::Checks, Vec3(.46f, .40f, .30f), Vec3(.34f, .13f, .07f), TowerZone::Visitors);
    hall.f.grain = .45f; hall.f.dress.dado = .9f; hall.f.dress.dadoCol = kFlagBlue * 1.4f; hall.f.dress.dadoSkin = K::Plaster; hall.blind = Blind::Drapes; hall.cloth = kFlagYellow; hall.frame = kWalnut;
    RoomLook corridor = hall; corridor.blind = Blind::None;
    const Ring r = ringed(k, corridor, "Corridor");
    beginRing(k, l, false);
    const float a = k.pier(0, k.cu - 12.0f), b = k.pier(0, k.cu + 9.0f);
    const int room = k.room(a + .5f * kPart, b - .5f * kPart, k.V0, r.v0 - kPart, hall, "Visa hall");
    k.opening(room, 2, k.cu - 4.4f, k.cu - .4f, 2.6f, kFlagBlue);
    visaHall(k, room);
    int nth = 0;
    for (int w = 0; w < 4; ++w) for (const Bay& c : corliss::beside(k, r, w, w & 1 ? 5.4f : 8.4f, a, b)) {
        const int kind = nth++ % 8, way = across(w);
        static const char* const name[] = { "The consul", "Trade and oranges", "Interviews", "Passports", "Reception room", "Cipher room", "Interviews", "Reading room" };
        const bool fine = kind == 0 || kind == 4;
        RoomLook q = fine ? l.dark : hall; q.zone = kind == 4 || kind == 7 ? TowerZone::Visitors : kind == 5 ? TowerZone::Shut : TowerZone::Staff;
        if (fine) { q.cloth = kFlagYellow; q.f.fa = kOxblood * 1.3f; }
        const int o = slot(k, r, c, q, name[kind]);
        k.door(o, way, doorAt(k, r, c), kind == 5 ? steelDoor("NO ENTRY", true) : woodDoor(name[kind], false, kind == 4 ? 1.3f : .95f));
        const Box3 e = k.box(o);
        const Face x = k.wall(o, (way + 1) & 3);
        OfficeLook p; p.what = kind ? "vice consul" : "consul"; p.screen = false;
        if (kind == 0) { p.desk = Desk::Boss; p.rug = p.sofa = p.books = true; p.from = 11; p.to = 15; p.cloth = kFlagBlue; privateOffice(k, o, w, way, p); if (e.v1 - e.v0 > 10 && !(w & 1)) corliss::sofas(k, k.at(midU(e) + .5f, w ? e.v0 + 3.4f : e.v1 - 3.4f, kToRight), kFlagBlue * 1.4f, kWalnut * 1.6f); flag(k, k.wall(o, w).at(.5f, 0, .45f), kFlagBlue * 1.5f, kFlagYellow); }
        else if (kind == 1) {
            for (int s = 0; s < 3; ++s) crates(k.w, x, 2.0f + 1.1f * (float)s, .5f, 1, 3 - s, kOak * 1.5f, (uint32_t)(s + 5));
            k.act(x, 2.6f, 1.2f, TowerAct::Vend, "Accept an orange", 10, .9f);
            if (!(way & 1) && e.u1 - e.u0 < 6) {                // too narrow for desks: a table where the samples are tried
                const Face t = k.at(midU(e) + (way == 2 ? .3f : -.3f), midV(e) - (way == 2 ? 1.5f : -1.5f), kToRight);
                table(k, t, 1.9f, .42f, kOak * 1.6f);
                spotsAround(k, t, 1.8f, .42f, 3, false, Seat::Slat, kOak * 1.4f, FolkAct::SitTalk, TowerUse::Work, "attache");
                for (int s = 0; s < 14; ++s) ball(k.part(t).of(K::Plaster), t.at(-1.5f + .22f * (float)s, .79f, .10f * (float)(s % 3 - 1)), Vec3(.04f, .04f, .04f), Vec3(.75f, .30f, .04f), 6, 9);
                k.troughs(o, 3.2f, 75);
                continue;
            }
            DeskField d; d.what = "attache"; d.from = 10; d.to = 16; d.most = 4;
            deskField(k, e.u0 + 1.6f, e.u1 - 1.6f, e.v0 + (way == 0 ? 3.2f : 1.0f), e.v1 - (way == 2 ? 3.2f : 1.0f), way & 1 ? kToRight : kToFront, d);
            k.troughs(o, 3.2f, 75);
        } else if (kind == 2 || kind == 6) privateOffice(k, o, w, way, p);
        else if (kind == 3) mailRoom(k, o, way);
        else if (kind == 4) nationalDay(k, o, w);
        else if (kind == 5) cipherRoom(k, o, w);
        else {
            books(k.w.h, x, 1.5f, std::max(2.4f, x.len - .3f), 0, 6, .36f, .05f, kOak * 1.5f);
            readingTable(k, k.at(midU(e), midV(e), longU(e) ? kToFront : kToRight), clampf(halfLong(e) - 2.0f, .9f, 2.2f), "reading the home papers");
            k.spots(o, 2.6f, 55);
        }
    }
    const Inner in = innerRooms(k, r, l.plain, "Files", "Pantry");
    if (in.left >= 0) { k.door(in.left, 3, k.cv, woodDoor("FILES")); storeRoom(k, in.left, 3, 2); }
    if (in.right >= 0) { k.door(in.right, 1, k.cv, woodDoor("PANTRY")); kitchenette(k, in.right, 1, kFlagYellow); }
    endRing(k, r, true);
}

} } } // namespace pm::nytower::quarrier
