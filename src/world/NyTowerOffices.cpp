// NyTowerOffices.cpp - the Harbinger Building, finished in 1928 and never quite let since:
// corridors of glazed doors, one or two rooms behind each, a clerks' floor with a clock
// everybody looks at, a canteen, a floor nobody rents, the board room under the roof.
#include "NyTowerRooms.h"
#include <cmath>
#include <cstdio>

namespace pm { namespace nytower {
using namespace nymesh;
using namespace towercore;

namespace {
enum Use { Suites = 1, Clerks, Canteen, Plant, Vacant, Board };
// Who has a room in the Harbinger. Each door says so in gold leaf.
const char* const kFirms[] = {
    "ABEL & SONS BUTTONS", "P. ORLO  DENTIST", "GRAYLING IMPORTS", "THE STAMP EXCHANGE", "MOTT  INQUIRIES", "HALLORAN PAPER CO", "VESTA LAMPS", "D. QUILL  TAX", "LOWE & LOWE  PATENTS",
    "ATLAS CORRESPONDENCE", "FERRIS WIGS", "OCEANIC FREIGHT", "SABLE MUSIC AGENCY", "THE PIGEON SOCIETY", "KRANTZ OPTICAL", "BRASS RAIL SUPPLY", "TWELVE OAKS LAND", "MISS IDA FENN  SPEECH",
    "HUDSON TEA", "RELIABLE MAPS", "J. TERZI  TAILOR", "NORTHERN WOOL", "BELL & CANDLE BOOKS", "THE CHESS MONTHLY", "UMBER PAINTS", "GOLDFINCH TRAVEL", "OSTRANDER CORSETS", "PLUMB LINE SURVEYS",
};
constexpr int kFirmCount = (int)(sizeof kFirms / sizeof kFirms[0]);
int firstFirm(int storey) { return storey * 5 % kFirmCount; }

void plansOf(const TowerAt&, std::vector<TowerStoreyPlan>& all) {
    const int last = (int)all.size() - 2;
    static const char* const whole[] = { "COMMONWEAL INSURANCE", "COMMONWEAL CLAIMS", "BUREAU OF WEIGHTS", "THE LEDGER BANK  BACK OFFICE" };
    int w = 0;
    for (int i = 1; i <= last; ++i) {
        TowerStoreyPlan& p = all[(size_t)i];
        p.use = Suites; p.zone = TowerZone::Visitors;
        char many[40];                                          // whoever has the first door, as suitesFloor hands them out
        std::snprintf(many, sizeof many, "%s  AND OTHERS", kFirms[firstFirm(i)]);
        const char* t = many;
        if (i == 2) { p.use = Canteen; t = "THE HARBINGER LUNCH ROOM"; p.zone = TowerZone::Public; }
        else if (i == 7) { p.use = Plant; t = "PLANT  NO ENTRY"; p.zone = TowerZone::Staff; }
        else if (i == 13) { p.use = Vacant; t = "TO LET"; }
        else if (i == last) { p.use = Board; t = "HARBINGER ESTATES"; p.zone = TowerZone::Private; }
        else if (i % 7 == 3) { p.use = Clerks; t = whole[w++ % 4]; p.zone = TowerZone::Visitors; }
        std::snprintf(p.tenant, sizeof p.tenant, "%s", t);
    }
}

struct Looks { RoomLook hall, lobby, stair, tiled, outer, inner, plain; };
Looks looks(const Storey& k) {
    // The marble gives out above the tenth floor, and the paint is older above the twentieth.
    const float age = clampf((float)k.n / 30.0f, 0.0f, 1.0f);
    const Vec3 paint = lerp(Vec3(.60f, .55f, .43f), Vec3(.42f, .48f, .38f), age);
    Looks l;
    l.hall = look(paint, k.n < 10 ? Ground::Checks : Ground::Tiles, Vec3(.42f, .40f, .35f), Vec3(.10f, .10f, .10f), k.plan.zone);
    l.hall.f.dress.dado = 1.15f; l.hall.f.dress.dadoCol = k.n < 10 ? kMarble * .8f : kWalnut * 1.4f;
    if (k.n < 10) l.hall.f.dress.dadoSkin = K::Stone;
    l.hall.f.grain = .4f;
    l.lobby = l.hall; l.lobby.f.dress.dado = 0; l.lobby.f.dress.wall = kMarble * .85f; l.lobby.f.dress.skin = K::Marble;
    l.stair = look(kInstitute, Ground::Plain, kSlate, kSlate); l.stair.f.dress.dadoCol = kSage * .9f;
    l.tiled = look(kTileWhite * .92f, Ground::Checks, kTileWhite * .8f, kBlack * 2.0f); l.tiled.f.grain = .2f; l.tiled.f.dress.dadoCol = kSlate * 2.0f;
    l.outer = look(paint * 1.05f, Ground::Boards, kOak * 1.1f, kOak * .8f); l.outer.f.grain = .11f; l.outer.blind = Blind::Venetian; l.outer.cloth = Vec3(.50f, .46f, .36f); l.outer.frame = kSage * .7f;
    l.inner = l.outer; l.inner.f.fa = kOak * .95f;
    l.plain = look(kInstitute * .9f, Ground::Plain, kConcrete, kConcrete); l.plain.blind = Blind::Paper; l.plain.frame = kSage * .7f;
    return l;
}
DoorSpec glazedDoor(const char* firm, bool locked) {
    DoorSpec d;
    d.look = TowerDoorLook::Glazed; d.casing = kWalnut * 1.2f; d.label = firm; d.locked = locked;
    return d;
}

// Three sorts of business in a suite, and what the outer room looks like in each.
void business(Storey& k, const Suite& s, const Bay& b, int kind) {
    const int way = across(b.wall), room = s.outer;
    const Face f = k.wall(room, across(way));
    const Face side = k.wall(room, (way + 1) & 3), other = k.wall(room, (way + 3) & 3);
    if (s.inner.empty()) {
        OfficeLook o;
        o.screen = k.g.chance(.5f); o.books = k.g.chance(.5f);
        privateOffice(k, room, b.wall, way, o);
        return;
    }
    const float deep = side.len, wide = f.len;
    // A secretary where the door can be watched from, files behind her, a place to wait.
    const Face d = turnedBack(shifted(k.wall(room, way), .62f * wide, std::min(deep - .5f, 3.1f)));
    const Face desk_ = turnedBack(d);
    if (deep > 4.9f) desk(k.w, d, 1.4f, Desk::Clerk, true);
    const Face seat = shifted(turnedBack(desk_), 0, -1.22f);
    if (deep > 4.9f) {
        deskChair(k.w, seat, kLeather);
        TowerSpot& p = k.spot(seat, 0, 0, FolkAct::SitType, TowerUse::Work, "secretary");
        p.table = .76f; p.tableAt = .4f; p.seat = .48f;
    }
    if (kind == 0) {                                            // goods: samples on shelves
        rack(k, side, 1.4f, std::max(2.0f, deep - 1.3f), 2.0f, .40f, 0, kIron * 2);
        parcels(k.w, other, 1.5f, std::min(3.4f, deep - 1.2f), .6f, 1.0f, (uint32_t)(k.n * 13 + room));
    } else if (kind == 1) {                                     // figures: files along both walls
        cabinets(k.w, side, 1.4f, std::max(1, (int)((deep - 2.7f) / .47f)), kSage * 1.3f);
        books(k.w.h, other, 1.4f, std::max(2.6f, deep - 1.3f), 0, 5, .36f, .035f, kOak);
    } else {                                                    // callers: a sofa and something on the wall
        if (deep > 3.6f) {
            const Face p = shifted(side, .5f * deep, .48f);
            sofa(k.w, p, std::min(2.0f, deep - 2.6f), kLeather * 1.4f);
            k.spot(p, -.4f, .1f, FolkAct::SitPaper, TowerUse::Wait, "client");
            k.spot(p, .4f, .1f, FolkAct::SitCrossed, TowerUse::Wait, "client");
            painting(k.w.h, side, .5f * deep, 1.35f, 1.0f, .65f, Picture::Harbour, kGold);
        }
        cabinets(k.w, other, 1.5f, 2, kWalnut * 1.5f);
    }
    if (deep > 4.9f) k.act(d, 0, .75f, TowerAct::Knock, "Ask for the boss", room, .9f);
    k.troughs(room, 3.0f, 75);
    for (size_t i = 0; i < s.inner.size(); ++i) {
        OfficeLook o;
        o.desk = i == 0 ? Desk::Boss : Desk::Clerk;
        o.screen = i != 0; o.rug = i == 0; o.books = kind == 1; o.sofa = i == 0 && kind == 2;
        o.what = i == 0 ? "manager" : "clerk";
        o.from = i == 0 ? 9.5f : 8.75f;
        privateOffice(k, s.inner[i], b.wall, way, o);
    }
}

void suitesFloor(Storey& k, const Looks& l, const Ring& r) {
    int firm = firstFirm(k.n);
    for (int w = 0; w < 4; ++w)
        for (const Bay& b : row(k, r, w, w & 1 ? 6.6f : 8.6f)) {
            const char* name = kFirms[firm++ % kFirmCount];
            const int kind = k.g.n(3);
            const Suite s = suite(k, r, b, l.outer, l.inner, name, 5.2f, 3.6f, glazedDoor(name, k.g.chance(.18f)), glazedDoor("PRIVATE", false));
            business(k, s, b, kind);
        }
    const Inner in = innerRooms(k, r, l.plain, "Copies", "Post and stores");
    DoorSpec d;
    if (in.left >= 0) { d.label = "COPIES"; k.door(in.left, 3, k.cv, d); copyRoom(k, in.left, 3); }
    if (in.right >= 0) { d.label = "STORES"; k.door(in.right, 1, k.cv, d); storeRoom(k, in.right, 1, k.n % 3 == 0 ? 3 : 2); }
}

// One firm on the whole floor: the front is a hall of desks under one clock.
void clerksFloor(Storey& k, const Looks& l, const Ring& r) {
    RoomLook hall = l.outer;
    hall.f.ground = Ground::Tiles; hall.f.fa = Vec3(.26f, .20f, .15f); hall.f.grain = .3f;
    const float a = k.pier(0, r.u0 - 1.0f), b = k.pier(0, r.u1 + 1.0f);
    const int big = k.room(a + .5f * kPart, b - .5f * kPart, k.V0, r.v0 - kPart, hall, "Clerks' hall");
    DoorSpec g = glazedDoor("CLERKS", false);
    g.wide = 1.5f;
    k.door(big, 2, k.cu - 2.4f, g);
    k.door(big, 2, k.cu + 7.0f, g);
    const Box3 h = k.box(big);
    DeskField f;
    f.what = "clerk"; f.from = 8.5f; f.to = 17.0f; f.screen = k.n > 9;
    deskField(k, h.u0 + 1.2f, h.u1 - 1.2f, h.v0 + .9f, h.v1 - 2.6f, kToBack, f);
    // The supervisor on a step, facing them all.
    const Face s = k.wall(big, 2);
    const Face desk_ = shifted(s, .5f * s.len, 1.75f);
    desk(k.w, desk_, 1.7f, Desk::Boss, false);
    const Face seat = shifted(desk_, 0, -1.40f);
    deskChair(k.w, seat, kLeather);
    k.spot(seat, 0, 0, FolkAct::SitRead, TowerUse::Work, "supervisor").table = .76f;
    clockOn(k.w, s, .5f * s.len, 2.35f, .30f);
    k.troughs(big, 3.0f, 85);
    for (int w = 0; w < 1; ++w) {
        const Bay ca{ k.U0, a - .5f * kPart, 0, 0, 0 }, cb{ b + .5f * kPart, k.U1, 0, 0, 0 };
        for (const Bay& c : { ca, cb }) {
            if (c.b - c.a < 2.4f) continue;
            const int o = k.room(c.a, c.b, k.V0, h.v1, l.inner, "Section head");
            const int side = c.a < k.cu ? 1 : 3;
            k.door(o, side, h.v1 - 3.0f, glazedDoor("SECTION HEAD", false));
            OfficeLook q; q.desk = Desk::Boss; q.rug = true; q.books = true; q.what = "section head";
            privateOffice(k, o, 0, side, q);
        }
    }
    for (int w = 1; w < 4; ++w)
        for (const Bay& c : row(k, r, w, w == 2 ? 7.0f : 6.0f)) {
            const int o = slot(k, r, c, l.outer, w == 2 ? "Claims" : "Files");
            k.door(o, across(w), doorAt(k, r, c), glazedDoor(w == 2 ? "CLAIMS" : "FILES", false));
            const Box3 e = k.box(o);
            if (w == 2) {
                DeskField q; q.what = "clerk"; q.screen = true; q.partitions = false;
                deskField(k, e.u0 + 1.0f, e.u1 - 1.0f, e.v0 + 1.7f, e.v1 - .5f, kToFront, q);
                cabinets(k.w, k.wall(o, 1), 1.0f, std::min(8, (int)((e.v1 - e.v0 - 2.6f) / .47f)), kSage * 1.3f);
                k.troughs(o, 3.0f, 80);
            } else storeRoom(k, o, across(w), 2);
        }
    const Inner in = innerRooms(k, r, l.plain, "Copies", "Coffee");
    DoorSpec d;
    if (in.left >= 0) { d.label = "COPIES"; k.door(in.left, 3, k.cv, d); copyRoom(k, in.left, 3); }
    if (in.right >= 0) { d.label = "COFFEE"; k.door(in.right, 1, k.cv, d); kitchenette(k, in.right, 1, kSage); }
}

void canteenFloor(Storey& k, const Looks& l, const Ring& r) {
    RoomLook room = look(Vec3(.58f, .50f, .34f), Ground::Checks, Vec3(.46f, .44f, .38f), Vec3(.30f, .10f, .06f), TowerZone::Public);
    room.f.dress.dado = 1.0f; room.f.dress.dadoCol = kSage; room.blind = Blind::Net; room.cloth = kLinen; room.f.grain = .5f;
    const float a = k.pier(0, r.u0 - .5f), b = k.pier(0, r.u1 + .5f);
    const int big = k.room(a + .5f * kPart, b - .5f * kPart, k.V0, r.v0 - kPart, room, "Lunch room");
    k.opening(big, 2, k.cu - 3.6f, k.cu - 1.2f, 2.5f);
    k.opening(big, 2, k.cu + 6.2f, k.cu + 8.0f, 2.5f);
    // Served along the left end, eaten over the rest.
    const Box3 h = k.box(big);
    const Face line = k.wall(big, 3);
    {
        const Face c = shifted(line, 0, 2.05f);
        buffet(k.w, c, 1.4f, line.len - 2.7f, .92f, .70f, K::Brushed, kSteel, kSteel * 1.1f, 6);
        buffet(k.w, shifted(line, 0, .62f), 1.4f, line.len - 2.7f, .90f, .60f, K::Brushed, kSteel * .9f, kSteel, 5);
        NyPart& q = k.part(shifted(c, .5f * line.len));
        for (float x = 1.8f; x < line.len - 3.4f; x += .55f) crate(q.of(K::Plaster), c, x, x + .42f, .925f, .96f, -.56f, -.16f, lerp(Vec3(.52f, .22f, .05f), Vec3(.22f, .34f, .07f), k.g.f()), 0);
        till(q, c, line.len - 3.0f, .92f, -.3f);
        for (float x : { .3f, .6f }) { TowerSpot& s = k.spot(c, x * line.len, -1.02f, FolkAct::Cook, TowerUse::Work, "cook"); s.from = 6.5f; s.to = 15.5f; s.table = .92f; }
        k.act(c, .5f * line.len, .65f, TowerAct::Vend, "Take a tray", 3, 1.3f);
        k.act(turnedBack(c), -.45f * line.len, 1.02f, TowerAct::Cook, "Work the hot plates", 0, .8f);
        signOver(k.w, line, .5f * line.len, 2.2f, .18f, "TODAY  SOUP  PIE  HASH", kBlack, kPaper);
    }
    const float t0 = h.u0 + 4.0f, t1 = h.u1 - .8f;
    const int nu = (int)((t1 - t0) / 2.5f), nv = (int)((h.v1 - 2.4f - h.v0 - .5f) / 2.2f);
    for (int i = 0; i < nu; ++i) for (int j = 0; j < nv; ++j) {
        const Face t = k.at(lerpf(t0, t1, ((float)i + .5f) / (float)nu), lerpf(h.v0 + .5f, h.v1 - 2.4f, ((float)j + .5f) / (float)nv), kToFront);
        NyPart& q = k.part(t);
        crate(q.of(K::Paper), t, -.60f, .60f, .71f, .745f, -.38f, .38f, kPaper, 0);
        rod(q.of(K::Brushed), t.at(0, 0, 0), t.at(0, .71f, 0), .04f, .04f, kSteel, 8);
        rod(q.of(K::Chrome), t.at(-.05f, .745f, 0), t.at(-.05f, .86f, 0), .024f, .018f, kChrome, 6);
        k.solid(t, -.56f, .56f, 0, .745f, -.34f, .34f);
        spotsAround(k, t, .60f, .38f, 2, false, Seat::Slat, kOak, FolkAct::SitEat, TowerUse::Lunch, "at lunch");
    }
    k.troughs(big, 3.0f, 85);
    for (int side = 0; side < 2; ++side) {
        const float c0 = side ? b + .5f * kPart : k.U0, c1 = side ? k.U1 : a - .5f * kPart;
        if (c1 - c0 < 2.4f) continue;
        const int o = k.room(c0, c1, k.V0, h.v1, side ? l.outer : l.plain, side ? "Barber" : "Kitchen");
        const int way = side ? 3 : 1;
        k.door(o, way, h.v1 - 1.4f, glazedDoor(side ? "BARBER" : "KITCHEN", false));
        if (!side) {
            const Face f = k.wall(o, 3), s = k.wall(o, 0);
            buffet(k.w, shifted(f, 0, .72f), .3f, f.len - .3f, .90f, .70f, K::Brushed, kSteel, kIron * 2, 6);
            for (float x : { .3f, .7f }) { TowerSpot& p = k.spot(f, x * f.len, 1.12f, FolkAct::Cook, TowerUse::Work, "cook", true); p.from = 6; p.to = 15; p.table = .9f; }
            duct(k.w, f.at(.4f, 2.6f, .5f), f.at(f.len - .4f, 2.6f, .5f), .24f, kSteel);
            rack(k, s, .2f, s.len - .9f, 1.9f, .45f, 3);
            k.act(f, .5f * f.len, 1.2f, TowerAct::Cook, "Stir what is on the stove", 1, .8f);
            k.troughs(o, 3.0f, 75);
        } else {
            const Face f = k.wall(o, 1);
            for (int i = 0; i < 3; ++i) {
                const float x = f.len * ((float)i + .5f) / 3.0f;
                mirrorOn(k.w, f, x - .55f, x + .55f, 1.0f, 2.1f, kWalnut);
                const Face c = turnedBack(shifted(f, x, 1.35f));
                const Face seat{ c.o, c.r * -1.0f, c.n * -1.0f, 0 };
                chair(k.part(c), turnedBack(seat), Seat::Club, kRed * .8f);
                TowerSpot& p = k.spot(turnedBack(seat), 0, 0, FolkAct::Sit, TowerUse::Wait, "in the barber's chair");
                p.from = 10; p.to = 17;
                if (i < 2) k.spot(f, x + .1f, 2.0f, FolkAct::Barber, TowerUse::Work, "barber", true);
            }
            bench(k.w, k.wall(o, 3), 2.8f, k.wall(o, 3).len - 2.8f, kOak, true);
            k.spots(o, 2.2f, 80);
        }
    }
    for (int w = 1; w < 4; ++w)
        for (const Bay& c : row(k, r, w, 8.0f)) {
            const Suite s = suite(k, r, c, l.outer, l.inner, "Office", 5.2f, 3.6f, glazedDoor(kFirms[(w * 9 + (int)c.a) % kFirmCount], false), glazedDoor("PRIVATE", false));
            business(k, s, c, w % 3);
        }
    const Inner in = innerRooms(k, r, l.plain, "Cold store", "Staff");
    DoorSpec d;
    if (in.left >= 0) { d.label = "COLD STORE"; k.door(in.left, 3, k.cv, d); storeRoom(k, in.left, 3, 3); }
    if (in.right >= 0) { d.label = "STAFF"; k.door(in.right, 1, k.cv, d); lockerRoom(k, in.right, 1, kSage * 1.4f); }
}

void plantFloor(Storey& k, const Looks& l, const Ring& r) {
    RoomLook room = l.plain;
    room.bare = true; room.zone = TowerZone::Staff;
    static const char* const names[] = { "Boilers", "Pumps", "Air handling", "Switchboard", "Engineers", "Water tanks", "Workshop", "Lift relays" };
    int i = 0;
    for (int w = 0; w < 4; ++w)
        for (const Bay& b : row(k, r, w, w & 1 ? 11.0f : 13.0f)) {
            const int kind = i++ % 8;
            const int o = slot(k, r, b, room, names[kind]);
            DoorSpec d;
            d.look = TowerDoorLook::Steel; d.casing = kIron * 2; d.label = names[kind];
            k.door(o, across(w), doorAt(k, r, b), d);
            if (kind == 3 || kind == 7) switchRoom(k, o, across(w));
            else if (kind == 4) canteen(k, o, across(w), false);
            else if (kind == 6) storeRoom(k, o, across(w), 0);
            else plantRoom(k, o, across(w));
        }
}

void vacantFloor(Storey& k, const Looks& l, const Ring& r) {
    for (int w = 0; w < 4; ++w)
        for (const Bay& b : row(k, r, w, 12.0f)) {
            RoomLook e = l.plain;
            e.f.dress.wall = kInstitute * .7f; e.f.ground = Ground::Boards; e.f.fa = kOak * .55f; e.f.fb = kOak * .42f;
            const int o = slot(k, r, b, e, "Empty rooms");
            k.door(o, across(w), doorAt(k, r, b), glazedDoor("TO LET", false));
            // What the last firm left: a desk under a sheet, a chair on its side, wires.
            const Box3 x = k.box(o);
            const Face f = k.at(.5f * (x.u0 + x.u1), .5f * (x.v0 + x.v1), kToFront);
            NyPart& q = k.part(f);
            const size_t from = q.of(K::Plaster).verts.size();
            crate(q.of(K::Linen), f, -.8f, .8f, .02f, .80f, -.45f, .45f, kLinen * .7f);
            smooth(q.of(K::Plaster), from, .1f);
            k.solid(f, -.8f, .8f, 0, .8f, -.45f, .45f);
            crates(k.w, k.wall(o, w), 1.0f, .5f, 2, 3, Vec3(.42f, .31f, .18f), (uint32_t)(k.n + w * 3));
            k.act(f, 0, 1.0f, TowerAct::Read, "Look under the sheet", 400 + w, 1.0f);
            dish(k.w, .5f * (x.u0 + x.u1), x.y1, .5f * (x.v0 + x.v1), 70, kIron, .6f);
        }
}

void boardFloor(Storey& k, const Looks& l, const Ring& r) {
    RoomLook rich = look(kWalnut * 1.5f, Ground::Carpet, Vec3(.13f, .05f, .04f), kGold, TowerZone::Private);
    rich.f.dress.skin = K::Wood; rich.f.dress.crown = .22f; rich.f.dress.crownOut = .16f; rich.blind = Blind::Drapes; rich.cloth = Vec3(.24f, .05f, .04f); rich.frame = kBronze;
    const float a = k.pier(0, k.cu - 7.0f), b = k.pier(0, k.cu + 7.0f);
    const int big = k.room(a + .5f * kPart, b - .5f * kPart, k.V0, r.v0 - kPart, rich, "Board room");
    DoorSpec d;
    d.casing = kWalnut * 1.4f; d.wide = 1.4f; d.label = "BOARD ROOM"; d.locked = true;
    k.door(big, 2, k.cu - 5.0f, d);
    meetingRoom(k, big, 2, kWalnut * 1.6f, kLeather, false);
    const Face s = k.wall(big, 1);
    painting(k.w.h, s, .5f * s.len, 1.1f, 1.1f, 1.4f, Picture::Portrait, kGold);
    k.act(s, .5f * s.len, .9f, TowerAct::Safe, "Look behind the portrait", 1, .8f);
    d.wide = .95f; d.locked = false;
    for (int w = 0; w < 4; ++w)
        for (const Bay& c : row(k, r, w, 9.0f)) {
            if (w == 0 && c.b > a - .5f && c.a < b + .5f) continue;
            d.label = "DIRECTOR";
            const Suite q = suite(k, r, c, rich, rich, "Director", 6.0f, 6.0f, d, d);
            if (q.inner.empty()) { OfficeLook o; o.desk = Desk::Boss; o.rug = o.books = o.sofa = true; o.screen = false; o.what = "director"; privateOffice(k, q.outer, w, across(w), o); continue; }
            waitingRoom(k, q.outer, across(w), kLeather * 1.5f, nullptr, true);
            for (int o : q.inner) { OfficeLook e; e.desk = Desk::Boss; e.rug = e.books = e.sofa = true; e.screen = false; e.what = "director"; e.from = 10; e.to = 16; privateOffice(k, o, w, across(w), e); }
        }
    // Where the row of rooms was cut for the board room there may be a strip left on either side.
    const Inner in = innerRooms(k, r, l.outer, "Pantry", "Archive");
    if (in.left >= 0) { d.label = "PANTRY"; k.door(in.left, 3, k.cv, d); kitchenette(k, in.left, 3, kWalnut * 1.5f); }
    if (in.right >= 0) { d.label = "ARCHIVE"; k.door(in.right, 1, k.cv, d); storeRoom(k, in.right, 1, 2); }
}

void floorOf(Storey& k) {
    const Looks l = looks(k);
    const Ring r = ringed(k, l.hall, "Corridor");
    Storey::Services s = washrooms(k, l.tiled, l.lobby, l.stair);
    s.metal = kBronze * 1.6f; s.art = true;
    k.core(s);
    switch (k.plan.use) {
    case Clerks:  clerksFloor(k, l, r); break;
    case Canteen: canteenFloor(k, l, r); break;
    case Plant:   plantFloor(k, l, r); break;
    case Vacant:  vacantFloor(k, l, r); break;
    case Board:   boardFloor(k, l, r); break;
    default:      suitesFloor(k, l, r); break;
    }
    HallLook h;
    h.pictures = k.plan.use == Board; h.notice = k.plan.use != Board;
    dressHalls(k, r, h);
}

void groundOf(Storey& k) {
    const Looks l = looks(k);
    GroundLook g;
    g.lobby = look(kMarble * .92f, Ground::Checks, kMarble * .8f, Vec3(.10f, .055f, .045f), TowerZone::Public);
    g.lobby.f.dress.skin = K::Stone; g.lobby.f.grain = .75f; g.lobby.f.dress.crown = .3f; g.lobby.f.dress.crownOut = .22f; g.lobby.ambient = .36f; g.lobby.muffle = .5f;
    g.hall = l.plain; g.hall.zone = TowerZone::Staff;
    g.back = l.plain;
    g.left = "Cigar store"; g.right = "Coffee counter";
    g.leftLook = l.outer; g.leftLook.zone = TowerZone::Public;
    g.rightLook = look(Vec3(.56f, .48f, .32f), Ground::Checks, Vec3(.50f, .48f, .42f), Vec3(.28f, .05f, .04f), TowerZone::Public); g.rightLook.f.grain = .4f;
    g.metal = kBronze * 1.5f; g.art = true;
    const GroundPlan p = groundFloor(k, g, { "Guards", "Mail room", "Porters", "Switchboard" });
    Storey::Services s = washrooms(k, l.tiled, g.lobby, l.stair);
    s.look.zone = TowerZone::Public; s.metal = kBronze * 1.6f; s.art = true;
    k.core(s);
    // The lobby: a desk on the right of the doors, the board opposite, news and shoes at the ends.
    const Box3 b = k.box(p.lobby);
    const Face back = k.wall(p.lobby, 2);
    guardDesk(k, k.at(k.cu + 6.0f, k.core0 - 3.2f, kToFront), 3.0f, kWalnut * 1.4f, kMarble * .5f);
    directory(k, back, k.x(p.lobby, 2, k.cu - 4.95f), kBronze * 1.6f);
    newsstand(k, k.wall(p.lobby, 3), k.x(p.lobby, 3, b.v0 + 6.4f), k.x(p.lobby, 3, b.v0 + 6.4f) + 3.0f);
    shoeStand(k, k.wall(p.lobby, 1), k.x(p.lobby, 1, b.v0 + 8.0f));
    turnstiles(k, k.cu - 4.6f, k.cu - .2f, k.core0 - 1.6f, kBronze * 1.4f);
    coffers(k.w.h, k.w.h.form(.5f * (b.u0 + b.u1), .5f * (b.v0 + b.v1)), b, b.y1 - .24f, 6, 3, .26f, .16f, kCream * .95f, kGold * .55f + kCream * .35f, false);
    // Marble shafts down both sides, palms between them, a runner from the doors to the lifts.
    const float wide = b.u1 - b.u0, deep = b.v1 - b.v0;
    for (float side : { -1.0f, 1.0f }) for (int i = 0; i < 2; ++i) {
        const float u = k.cu + side * std::min(.5f * wide - 2.6f, 9.4f), v = b.v0 + deep * (i ? .72f : .30f);
        const Vec3 foot = k.w.h.at(u, b.y0, v);
        Mesh& m = k.w.h.form(u, v).of(K::Stone);
        lathe(m, foot, { { .52f, 0 }, { .52f, .16f }, { .44f, .24f }, { .38f, .34f }, { .355f, b.y1 - b.y0 - .95f }, { .40f, b.y1 - b.y0 - .88f }, { .36f, b.y1 - b.y0 - .80f }, { .58f, b.y1 - b.y0 - .34f }, { .58f, b.y1 - b.y0 - .24f } }, Vec3(.20f, .30f, .25f), 20);
        k.w.h.s.solid(u - .42f, u + .42f, b.y0, b.y1, v - .42f, v + .42f);
        nya::palm(k.w.h, u + side * 1.35f, b.y0, v, 2.3f, kBronze);
    }
    nyciv::rug(k.w, k.cu - 1.5f, k.cu + 1.5f, b.v0 + 1.2f, k.core0 - 2.6f, b.y0 + .012f, Vec3(.30f, .05f, .05f), kGold * .7f);
    for (float u : { -8.0f, 0.0f, 8.0f }) pendant(k.w.h, k.w.h.at(k.cu + u, b.y1 - .05f, b.v0 + .45f * (b.v1 - b.v0)), .55f, .42f, Light::Lantern, 210);
    for (float u : { -5.0f, 5.0f }) {
        const Face c = k.at(k.cu + u, b.v0 + 5.0f, kToFront);
        bench(k.w, shifted(c, 0, -.25f), -.9f, .9f, kWalnut, false);
        k.spot(c, .3f, .05f, FolkAct::SitPaper, TowerUse::Wait, "visitor");
    }
    if (p.left >= 0) {
        const Face f = k.wall(p.left, 3);
        const float len = std::min(f.len - 1.0f, 7.0f);
        counter(k.w.h, shifted(f, 0, 1.8f), .8f, len, 1.0f, .55f, K::Wood, kWalnut * 1.4f, kBlack, 6);
        stock(k.w.h, f, .8f, len, .4f, 5, .38f, .32f, Goods::Boxes, kWalnut);
        TowerSpot& q = k.spot(f, .5f * len, .8f, FolkAct::Counter, TowerUse::Work, "tobacconist"); q.from = 8; q.to = 18.5f; q.table = 1.0f;
        k.act(f, .5f * len, 2.55f, TowerAct::Vend, "Buy matches and a cigar", 4, 1.2f);
        const Box3 e = k.box(p.left);
        if (e.v1 - e.v0 > 12) racks(k, e.u0 + 3.4f, e.u1 - 1.3f, e.v0 + 6.5f, e.v1 - 1.2f, false, 0);
        k.spots(p.left, 2.6f, 90);
    }
    if (p.right >= 0) {
        const Face f = k.wall(p.right, 1);
        BarLook bar_;
        bar_.stools = 6; bar_.taps = 0; bar_.body = kRed * .7f; bar_.top = kMarble * .6f; bar_.seat = kRed;
        barCounter(k.w, shifted(f, 0, 2.0f), 1.2f, std::min(f.len - 1.2f, 8.5f), bar_, "at the counter");
        TowerSpot& q = k.spot(f, 4.5f, .95f, FolkAct::Counter, TowerUse::Work, "counterman"); q.from = 6.5f; q.to = 17; q.table = 1.08f;
        k.act(f, 3.0f, 2.95f, TowerAct::Vend, "Order coffee and a roll", 5, 1.4f);
        k.spots(p.right, 2.6f, 95);
        // Tables between the counter and the street, for those who have ten minutes.
        const Box3 e = k.box(p.right);
        for (float u = e.u0 + 2.0f; u < e.u1 - 5.0f; u += 2.9f) for (float v = e.v0 + 3.0f; v < e.v1 - 2.4f; v += 3.0f) {
            const float turn = k.g.f() * TWO_PI;
            nya::roundTable(k.w.h.thing(u, v), k.w.h.at(u, e.y0, v), .40f, kMarble * .8f, false);
            k.w.h.s.solid(u - .3f, u + .3f, e.y0, e.y0 + .75f, v - .3f, v + .3f);
            for (int i = 0; i < 2; ++i) {
                const float a = turn + PI * (float)i;
                const Face c = k.at(u + .78f * std::sin(a), v + .78f * std::cos(a), std::atan2(-std::sin(a), std::cos(a)));
                nya::chair(k.w.h.thing(u, v), c, nya::Seat::Slat, kRed * .8f);
                k.spot(c, 0, 0, FolkAct::SitEat, TowerUse::Lunch, "guest").table = .75f;
            }
        }
    }
    guardRoom(k, p.back[0], 0);
    mailRoom(k, p.back[1], 0);
    lockerRoom(k, p.back[2], 0, kSage * 1.4f);
    switchRoom(k, p.back[3], 0);
    if (p.dock >= 0) loadingDock(k, p.dock);
}
}

const KindRule kOffices = { plansOf, groundOf, floorOf };

} } // namespace pm::nytower
