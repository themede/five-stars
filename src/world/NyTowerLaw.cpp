// NyTowerLaw.cpp - Quarrier House, one law firm from the lobby to the roof but for the floors it
// lets. Walnut and brass in a glass box: who has a corner, who has a window, who has a desk in
// the passage can be read from the doors. By night the typists come and the lamps stay on.
#include "NyTowerLaw.h"

namespace pm { namespace nytower {
namespace quarrier {
Looks looks(const Storey& k) {
    // Each group of the firm has its own carpet; the panelling gets darker the higher one goes.
    static const Vec3 carpet[5] = { { .10f, .16f, .12f }, { .20f, .07f, .06f }, { .09f, .11f, .20f }, { .22f, .16f, .09f }, { .15f, .10f, .17f } };
    const float up = clampf((float)k.n / 25.0f, 0.0f, 1.0f);
    const Vec3 wood = lerp(kOak * 1.5f, kWalnut * 1.5f, up);
    Looks l;
    l.cloth = carpet[k.n % 5];
    l.hall = look(Vec3(.56f, .51f, .42f), Ground::Carpet, l.cloth, kGold, k.plan.zone);
    l.hall.f.dress.dado = 1.05f; l.hall.f.dress.dadoCol = wood; l.hall.muffle = .85f; l.hall.f.dress.crown = .10f; l.hall.f.dress.crownOut = .07f;
    l.lobby = l.hall; l.lobby.f.dress.dado = 0; l.lobby.f.dress.wall = wood; l.lobby.f.dress.skin = K::Wood;
    l.stair = look(kWhitewash * .85f, Ground::Plain, kConcrete, kConcrete); l.stair.f.dress.dadoCol = kOxblood * 1.5f;
    l.tiled = look(kCream * .95f, Ground::Checks, kMarble * .8f, Vec3(.12f, .09f, .07f)); l.tiled.f.grain = .3f; l.tiled.f.dress.dadoCol = wood;
    l.room = l.hall; l.room.zone = TowerZone::Staff; l.room.blind = Blind::Venetian; l.room.cloth = Vec3(.44f, .33f, .20f); l.room.frame = kBronze; l.room.f.fa = l.cloth * 1.15f;
    l.dark = look(wood, Ground::Carpet, l.cloth, kGold); l.dark.f.dress.skin = K::Wood; l.dark.f.dress.crown = .14f; l.dark.f.dress.crownOut = .09f; l.dark.blind = Blind::Drapes; l.dark.cloth = l.cloth * 1.7f; l.dark.frame = kBronze; l.dark.muffle = .88f;
    l.plain = look(Vec3(.52f, .50f, .44f), Ground::Plain, Vec3(.28f, .26f, .22f), kConcrete); l.plain.blind = Blind::Roller; l.plain.cloth = Vec3(.48f, .44f, .34f); l.plain.frame = kBronze;
    return l;
}
DoorSpec glazed(const char* label, bool locked) {
    DoorSpec d;
    d.look = TowerDoorLook::Glazed; d.casing = kWalnut * 1.6f; d.label = label; d.locked = locked;
    return d;
}
void beginRing(Storey& k, const Looks& l, bool rich) {
    Storey::Services s = washrooms(k, l.tiled, l.lobby, l.stair);
    s.metal = kBrass * 1.2f; s.art = rich;
    k.core(s);
}
void endRing(Storey& k, const Ring& r, bool pictures) {
    HallLook h; h.metal = kGold; h.pictures = pictures; h.notice = !pictures;
    dressHalls(k, r, h);
}

// ---------------------------------------------------------------- pieces ---
void table(Storey& k, const Face& f, float hx, float hz, const Vec3& top, float high) {
    NyPart& q = k.part(f);
    crate(q.of(K::Wood), f, -hx, hx, high - .05f, high, -hz, hz, top, 0);
    const int legs = std::max(2, (int)(hx / 1.2f) + 1);
    for (int i = 0; i < legs; ++i) { const float x = lerpf(-hx + .25f, hx - .25f, (float)i / (float)(legs - 1)); crate(q.of(K::Wood), f, x - .05f, x + .05f, 0, high - .05f, -.7f * hz, .7f * hz, top * .7f, kNoFoot); }
    k.solid(f, -hx, hx, 0, high, -hz, hz);
}
// Cartons of one case: a number on each, the stacks never of one height.
void cartons(Storey& k, const Face& f, float x0, float x1, int deep, int high) {
    const float w = .40f, h = .27f, d = .33f;
    const int n = std::max(1, (int)((x1 - x0) / (w + .02f)));
    for (int i = 0; i < n; ++i) for (int j = 0; j < deep; ++j) {
        const int top = std::max(1, high - k.g.n(3) - (j == deep - 1 ? 1 : 0));
        for (int s = 0; s < top; ++s) {
            const float x = x0 + (w + .02f) * (float)i + k.g.in(0, .015f), y = h * (float)s, e = (d + .02f) * (float)j;
            NyPart& q = k.part(shifted(f, x));
            crate(q.of(K::Paper), f, x, x + w, y, y + h - .035f, e, e + d, kPaper * k.g.in(.80f, .92f), kNoFoot);
            crate(q.of(K::Paper), f, x - .008f, x + w + .008f, y + h - .06f, y + h - .004f, e - .008f, e + d + .008f, kPaper * .95f, 0);
            if (j == deep - 1) {
                char no[12];
                std::snprintf(no, sizeof no, "%d", 1 + k.g.n(480));
                print(q.of(K::Metal), f, x + .10f, y + .08f, .075f, no, e + d + .004f, kSlate);
                bar(q.of(K::Metal), f, x + .14f, x + .26f, y + .165f, y + .19f, e + d, e + d + .004f, kSlate * 1.5f, 0);
            }
        }
    }
    k.solid(f, x0, x0 + (w + .02f) * (float)n, 0, h * (float)high, 0, (d + .02f) * (float)deep, Surface::Wood);
}
// The bay before the partners' doors: secretaries face whoever comes in, the partner behind them.
void secretaries(Storey& k, int room, int way, int most) {
    const Face f = k.wall(room, way), side = k.wall(room, (way + 1) & 3), other = k.wall(room, (way + 3) & 3);
    const float wide = f.len, deep = side.len;
    const int n = std::min(most, std::max(1, (int)((wide - 2.2f) / 2.5f)));
    if (deep > 5.0f) for (int i = 0; i < n; ++i) {
        const Face d = turnedBack(shifted(f, wide * ((float)i + .5f) / (float)n + (n == 1 ? .4f : 0), 2.0f + (float)(i % 2) * .3f));
        desk(k.w, d, 1.5f, Desk::Clerk, true);
        const Face seat = shifted(d, 0, -1.22f);
        deskChair(k.w, seat, kOxblood);
        TowerSpot& s = k.spot(seat, 0, 0, i & 1 ? FolkAct::SitPhone : FolkAct::SitType, TowerUse::Work, "secretary");
        s.table = .76f; s.tableAt = .4f; s.seat = .48f; s.from = 8.5f; s.to = 18;
        if (!i) k.act(d, 0, .72f, TowerAct::Knock, "Ask whether the partner has a minute", 30 + room, .9f);
    }
    cabinets(k.w, side, 1.5f, std::max(1, std::min(9, (int)((deep - 1.8f) / .47f))), kWalnut * 1.9f);
    if (deep > 7.5f) {                                          // the deep storeys: reports and a table for them
        books(k.w.h, other, 1.5f, deep - 1.3f, 0, 5, .36f, .045f, kWalnut * 1.6f);
        const Face t = shifted(f, .5f * wide, deep - 3.4f);
        if (wide > 5.5f) {
            table(k, t, std::min(1.5f, .5f * wide - 1.9f), .5f, kWalnut * 1.9f);
            spotsAround(k, t, std::min(1.2f, .5f * wide - 2.0f), .5f, 2, false, Seat::Slat, kWalnut * 1.8f, FolkAct::SitRead, TowerUse::Meet, "clerk");
            for (int i = 0; i < 4; ++i) papers(k.part(t).of(K::Plaster), t, -.9f + .6f * (float)i, .752f, i & 1 ? .2f : -.2f, 4, (uint32_t)(room * 5 + i));
        }
    } else corliss::hang(k, room, way + 3, 1.35f, .9f, .6f, (Picture)k.g.n(8), kGold);
    k.spots(room, 2.4f, 65);
}
void partnerOffice(Storey& k, int room, int sun, int way, const Looks& l, const char* what) {
    OfficeLook q;
    q.desk = Desk::Boss; q.rug = q.sofa = q.books = true; q.screen = k.g.chance(.35f); q.what = what; q.wood = kWalnut * 1.6f; q.chair = kOxblood * 1.2f; q.cloth = l.cloth * .8f; q.from = 9; q.to = 19;
    privateOffice(k, room, sun, way, q);
}
void associateOffice(Storey& k, int room, int sun, int way) {
    OfficeLook q;
    q.books = k.g.chance(.6f); q.what = "associate"; q.from = 9.0f; q.to = 22.5f; q.wood = kOak * 1.3f; q.chair = kSlate * 1.5f;
    privateOffice(k, room, sun, way, q);
}
void deposition(Storey& k, int room, const Looks& l) {
    const Box3 b = k.box(room);
    const Face t = k.at(midU(b), midV(b), longU(b) ? kToFront : kToRight);
    const float hx = clampf(halfLong(b) - 2.3f, .9f, 2.4f);
    table(k, t, hx, .60f, kWalnut * 1.8f);
    spotsAround(k, t, hx, .60f, std::max(1, (int)(hx * 1.3f)), false, Seat::Club, l.cloth * 1.5f, FolkAct::SitTalk, TowerUse::Meet, "at the deposition");
    // The witness at the end before a grey cloth, a camera at the other.
    const Face w{ t.at(-hx - .45f, 0, 0), t.n * -1.0f, t.r, 0 };
    chair(k.part(w), w, Seat::Slat, kWalnut * 2);
    k.spot(w, 0, 0, FolkAct::SitTalk, TowerUse::Meet, "witness").table = .75f;
    NyPart& q = k.part(t);
    crate(q.of(K::Moulded), shifted(w, 0, -.60f), -.85f, .85f, .35f, 2.3f, -.02f, .02f, kNavy * 2.5f, 0);
    for (float e : { -.85f, .85f }) beam(q.of(K::Metal), t.at(-hx - 1.05f, 0, e), t.at(-hx - 1.05f, 2.35f, e), .02f, kSlate);
    const Vec3 c = t.at(hx + .85f, 1.28f, .12f);
    for (int i = 0; i < 3; ++i) { const float a = TWO_PI * (float)i / 3.0f + .4f; beam(q.of(K::Enamel), c - kUp * .08f, Vec3(c.x + .36f * std::sin(a), t.o.y, c.z + .36f * std::cos(a)), .014f, kBlack); }
    block(q.of(K::Enamel), c, t.r * .19f, kUp * .10f, t.n * .08f, kBlack * 1.4f);
    rod(q.of(K::Metal), c - t.r * .19f, c - t.r * .29f, .05f, .06f, kSlate, 10);
    block(q.glow, c - t.r * .195f + kUp * .07f, t.r * .006f, kUp * .010f, t.n * .010f, kNeonRed);
    k.solid(t, hx + .62f, hx + 1.08f, 0, 1.4f, -.12f, .36f, Surface::Metal);
    lathe(q.of(K::Plaster), t.at(.2f, .752f, 0), { { .07f, 0 }, { .085f, .10f }, { .05f, .17f }, { .055f, .20f }, { 0, .20f } }, Vec3(.40f, .46f, .48f), 10);
    microphone(k.w, shifted(t, -hx + .3f, 0, .75f), .16f);
    k.act(t, 0, 1.45f, TowerAct::Brief, "Take the witness through it once more", 40 + room, 1.0f);
    k.spots(room, 2.2f, 70);
}
// Two bookcases back to back, u and v the middle of them.
void shelfPair(Storey& k, float u, float v, float half, int shelves) {
    const float high = .36f * (float)shelves + .12f;
    for (float turn : { kToRight, kToLeft }) {
        const Face f = k.at(u, v, turn);
        books(k.w.h, f, -half, half, 0, shelves, .36f, .072f, kWalnut * 1.6f);
        k.solid(f, -half, half, 0, high, 0, .36f);
    }
    const Face f = k.at(u, v, kToRight);
    NyPart& q = k.part(f);
    crate(q.of(K::Varnished), f, -half - .03f, half + .03f, high, high + .05f, -.39f, .39f, kWalnut * 1.8f, 0);
    for (float e : { -half - .03f, half }) crate(q.of(K::Varnished), f, e, e + .03f, 0, high, -.37f, .37f, kWalnut * 1.7f, kNoFoot);
}
// A long table with a row of green lamps down its middle.
void readingTable(Storey& k, const Face& f, float hx, const char* who) {
    table(k, f, hx, .62f, kWalnut * 2.0f);
    NyPart& q = k.part(f);
    const int n = std::max(1, (int)(hx / .8f));
    for (int i = 0; i < n; ++i) {
        const float x = hx * (2 * ((float)i + .5f) / (float)n - 1);
        rod(q.of(K::Bronze), f.at(x, .75f, 0), f.at(x, 1.08f, 0), .012f, .012f, kBrass, 6);
        rod(q.of(K::Plaster), f.at(x - .22f, 1.10f, 0), f.at(x + .22f, 1.10f, 0), .06f, .06f, kBaize * 2.2f, 9);
        crate(q.glow, f, x - .18f, x + .18f, 1.03f, 1.045f, -.03f, .03f, kWarm * .8f, 0);
        for (float s : { -1.0f, 1.0f }) if (k.g.chance(.6f)) {
            const Vec3 c = f.at(x + k.g.in(-.2f, .2f), .775f, s * .36f);
            block(q.of(K::Paper), c, f.r * .15f, kUp * .012f, f.n * .11f, kPaper);
            block(q.of(K::Hide), c - kUp * .010f, f.r * .16f, kUp * .010f, f.n * .12f, k.g.chance(.5f) ? kOxblood * 1.4f : kNavy * 2);
        }
    }
    spotsAround(k, f, hx, .62f, n + 1, false, Seat::Slat, kWalnut * 1.9f, FolkAct::SitRead, TowerUse::Meet, who);
}
void flag(Storey& k, const Vec3& foot, const Vec3& a, const Vec3& b) {
    NyPart& q = k.w.h.things.at(foot);
    lathe(q.of(K::Bronze), foot, { { .16f, 0 }, { .14f, .05f }, { .02f, .08f } }, kBrass, 10);
    rod(q.of(K::Wood), foot, foot + kUp * 2.2f, .016f, .013f, kOak, 7);
    ball(q.of(K::GoldLeaf), foot + kUp * 2.24f, Vec3(.035f, .045f, .035f), kGold, 5, 8);
    const Face f{ foot, Vec3(1, 0, 0), Vec3(0, 0, 1), 0 };
    curtain(q.of(K::Velvet), f, 0, .24f, .85f, 2.14f, 0, .05f, .10f, a, true);
    curtain(q.of(K::Velvet), f, .24f, .40f, .75f, 2.14f, 0, .05f, .10f, b, true);
}
void cot(Storey& k, const Face& f, const char* name, int id) {
    bed(k.w, f, Bed::Cot, kSage * 1.3f);
    k.act(shifted(f, .85f), 0, 1.0f, TowerAct::Bed, name, id, .8f);
}
void cloakroom(Storey& k, int room, int from, int id, const char* order, const char* who) {
    const Face f = k.wall(room, from);
    rail(k.w, shifted(f, 0, .5f), .5f, f.len - .5f, 18, 9);
    rail(k.w, shifted(f, 0, 1.8f), .5f, f.len - 1.9f, 14, 10);
    counter(k.w.h, shifted(f, 0, 3.4f), .1f, f.len - 1.2f, 1.0f, .5f, K::Varnished, kWalnut * 1.8f, kMarble * .5f, 4);
    TowerSpot& p = k.spot(f, .4f * f.len, 2.6f, FolkAct::Counter, TowerUse::Work, who); p.table = 1.0f; p.from = 8.5f; p.to = 19;
    k.act(f, .4f * f.len, 4.15f, TowerAct::Desk, order, id, 1.0f);
    k.spots(room, 2.4f, 60);
}

// ------------------------------------------------------------- the practice ---
// Seniority by the metre: corners, then the avenue, then the court side, then no window at all.
void practiceFloor(Storey& k, const Looks& l) {
    const Ring r = ringed(k, l.hall, "Corridor");
    beginRing(k, l, false);
    int who = (k.n * 7) % kPartnerCount;
    const int turn = k.n % 3;
    const std::vector<Bay> front = row(k, r, 0, 8.6f), back = row(k, r, 2, turn == 1 ? 10.5f : 8.0f);
    DoorSpec bay; bay.leaf = false; bay.wide = 2.2f; bay.high = 2.45f; bay.casing = kWalnut * 1.6f;
    for (size_t i = 0; i < front.size(); ++i) {
        const Bay& b = front[i];
        const bool corner = i == 0 || i + 1 == front.size();
        const char* name = kPartners[who++ % kPartnerCount];
        if (!corner && (int)i == 2 + turn % 2) {                // one bay is where the group meets
            const int o = slot(k, r, b, l.dark, "Conference room");
            k.door(o, 2, doorAt(k, r, b), glazed("CONFERENCE"));
            meetingRoom(k, o, 2, kWalnut * 1.8f, l.cloth * 1.5f, turn != 0);
            continue;
        }
        const Suite s = suite(k, r, b, l.room, corner ? l.dark : l.room, "Secretaries", corner ? 6.4f : 5.4f, corner ? 20.0f : 4.3f, bay, woodDoor(name));
        if (s.inner.empty()) { partnerOffice(k, s.outer, 0, 2, l, "partner"); continue; }
        secretaries(k, s.outer, 2, 2);
        for (int o : s.inner) partnerOffice(k, o, 0, 2, l, corner ? "senior partner" : "partner");
    }
    for (size_t i = 0; i < back.size(); ++i) {
        const Bay& b = back[i];
        if (turn == 2 && i == back.size() / 2) {                // a room for one case in the middle of the young ones
            const int o = slot(k, r, b, l.plain, "Case room");
            k.door(o, 0, doorAt(k, r, b), glazed("CASE ROOM"));
            const Box3 e = k.box(o);
            for (int side : { 1, 3 }) { const Face f = k.wall(o, side); cartons(k, f, side == 1 ? .3f : 1.4f, f.len - (side == 1 ? 1.4f : .3f), 1, 5); }
            const Face t = k.at(midU(e), midV(e) + .4f, kToRight);
            const float hx = std::min(2.6f, .5f * (e.v1 - e.v0) - 2.0f);
            table(k, t, hx, .55f, kOak * 1.4f);
            spotsAround(k, t, hx, .55f, 3, false, Seat::Shell, kNavy * 2, FolkAct::SitRead, TowerUse::Work, "associate");
            k.act(t, 0, 1.4f, TowerAct::Brief, "Find the letter nobody has read", 60 + k.n, 1.0f);
            k.troughs(o, 3.0f, 80);
            continue;
        }
        const Suite s = suite(k, r, b, l.room, l.room, "Paralegals", 4.4f, 3.3f, bay, glazed("ASSOCIATE"));
        if (s.inner.empty()) { associateOffice(k, s.outer, 2, 0); continue; }
        const Box3 e = k.box(s.outer);
        DeskField f; f.what = "paralegal"; f.partitions = i & 1; f.cloth = l.cloth * 2.0f; f.from = 9; f.to = 19; f.wide = 1.35f; f.most = 8;
        deskField(k, e.u0 + 1.0f, e.u1 - 1.0f, e.v0 + 2.2f, e.v1 - 1.2f, kToFront, f);
        k.troughs(s.outer, 3.0f, 70);
        for (int o : s.inner) associateOffice(k, o, 2, 0);
    }
    for (int w : { 1, 3 }) for (const Bay& b : row(k, r, w, 3.7f)) {
        const int o = slot(k, r, b, l.room, "Counsel");
        k.door(o, across(w), doorAt(k, r, b), glazed("COUNSEL"));
        associateOffice(k, o, w, across(w));
    }
    const Inner in = innerRooms(k, r, l.plain, turn ? "Copies" : "Forms", "Pantry");
    if (in.left >= 0) { k.door(in.left, 3, k.cv, glazed(turn ? "COPIES" : "FORMS")); if (turn) copyRoom(k, in.left, 3); else storeRoom(k, in.left, 3, 2); }
    if (in.right >= 0) { k.door(in.right, 1, k.cv, glazed("PANTRY")); kitchenette(k, in.right, 1, kWalnut * 1.8f); }
    endRing(k, r, turn == 0);
}

// ------------------------------------------------------------ reception floor ---
// Two flights, one from each side, to a gallery along the glass. Three steps are enough:
// everybody goes up them slower than they came in.
void receptionFloor(Storey& k, const Looks& l) {
    RoomLook hall = l.hall; hall.zone = TowerZone::Visitors;
    const Ring r = ringed(k, hall, "Gallery");
    beginRing(k, l, true);
    RoomLook grand = look(kMarble * .95f, Ground::Checks, kMarble * .9f, Vec3(.09f, .12f, .10f), TowerZone::Visitors);
    grand.f.dress.skin = K::Stone; grand.f.grain = .75f; grand.frame = kBronze; grand.ambient = .36f; grand.muffle = .5f; grand.f.dress.crown = .14f; grand.f.dress.crownOut = .1f;
    const float a = k.pier(0, k.cu - 13.0f), b = k.pier(0, k.cu + 13.0f);
    const int big = k.room(a + .5f * kPart, b - .5f * kPart, k.V0, r.v0 - kPart, grand, "Reception hall");
    k.opening(big, 2, k.cu - 4.6f, k.cu - .2f, 2.7f, kBronze * 1.6f);
    k.opening(big, 2, k.cu + 7.0f, k.cu + 9.0f, 2.5f, kBronze * 1.6f);
    const Box3 h = k.box(big);
    const float half = 7.6f, deep = 4.6f, up = .54f;
    {
        const Face f = k.at(k.cu, k.V0, kToBack);               // looks at whoever comes from the lifts
        NyPart& q = k.part(f);
        crate(q.of(K::Marble), f, -half, half, 0, up, .02f, deep, kMarble * .85f, kNoFoot);
        crate(q.of(K::Plaster), f, -half + .3f, half - .3f, up, up + .008f, .3f, deep - .3f, l.cloth * 1.3f, 0);
        k.solid(f, -half, half, 0, up, 0, deep, Surface::Stone);
        for (float s : { -1.0f, 1.0f }) for (int i = 0; i < 2; ++i) {
            const float x0 = half + .40f * (float)i, x1 = x0 + .40f, y = up - .18f * (float)(i + 1), w = 2.6f + .5f * (float)i;
            const float p0 = s > 0 ? x0 : -x1, p1 = s > 0 ? x1 : -x0, nose = s > 0 ? x1 - .03f : -x1 - .003f;
            crate(q.of(K::Marble), f, p0, p1, 0, y, deep - w, deep, kMarble * (.95f - .06f * (float)i), kNoFoot);
            crate(q.of(K::Bronze), f, nose, nose + .033f, y - .01f, y + .003f, deep - w, deep, kBrass, 0);
            k.solid(f, p0, p1, 0, y, deep - w, deep, Surface::Stone);
        }
        railing(k.w.h, f.at(-half + .05f, up, deep - .08f), f.at(half - .05f, up, deep - .08f), .92f, nya::Rail::Deco);
        const Face g = shifted(f, 0, 0, up);
        for (float x : { -4.4f, 4.4f }) corliss::sofas(k, shifted(g, x, 2.2f), l.cloth * 1.9f, kWalnut * 1.7f);
        for (float x : { -half + .5f, half - .5f }) shrub(k.w, g.at(x, 0, .5f), 1.5f, .30f, kBronze, kLeafCol);
        terrestrial(k.w, shifted(g, 0, .9f), 0, .42f);
        k.act(g, 1.2f, 1.7f, TowerAct::Read, "Read who else is waiting", 300, .9f);
        letters(q.of(K::Bronze), f, 0, .17f, .22f, "QUARRIER  PELL  AND  STURGESS", deep + .012f, kBronze * .35f);
    }
    reception(k, k.at(k.cu + 4.6f, h.v1 - 3.0f, kToLeft), 3.6f, kWalnut * 1.8f, kMarble * .5f, "Say whom you have come to see", "receptionist");
    for (int side : { 1, 3 }) {
        const Face w = k.wall(big, side);
        painting(k.w.h, w, .58f * w.len, .9f, 1.3f, 1.7f, Picture::Portrait, kGold);
        const Face c = shifted(w, side == 1 ? w.len - 2.0f : 2.0f);        // the founder's father, or somebody like him
        NyPart& q = k.part(c);
        crate(q.of(K::Marble), c, -.18f, .18f, 0, 1.0f, .17f, .53f, kMarble * .8f, kNoFoot);
        block(q.of(K::Marble), c.at(0, 1.08f, .35f), c.r * .19f, kUp * .08f, c.n * .10f, kMarble * 1.1f);
        rod(q.of(K::Marble), c.at(0, 1.14f, .35f), c.at(0, 1.26f, .35f), .055f, .05f, kMarble * 1.1f, 9);
        ball(q.of(K::Marble), c.at(0, 1.35f, .35f), Vec3(.10f, .14f, .11f), kMarble * 1.1f, 8, 12);
        k.solid(c, -.2f, .2f, 0, 1.45f, .15f, .55f, Surface::Stone);
    }
    for (float u : { -8.0f, 0.0f, 8.0f }) pendant(k.w.h, k.w.h.at(k.cu + u, k.top - .03f, .5f * (h.v0 + deep + h.v1)), .45f, .55f, Light::Tiers, 190);
    for (float u : { -5.0f, 5.0f }) k.lamp(k.cu + u, 2.7f, h.v0 + 2.2f, 110, 10);
    k.spot(k.at(k.cu - 6.0f, h.v1 - 3.0f, kToBack), 0, 0, FolkAct::Gaze, TowerUse::Gaze, "client");
    static const char* const label[] = { "ROOM ONE", "ROOM TWO", "ROOM THREE", "ROOM FOUR", "ROOM FIVE", "ROOM SIX", "ROOM SEVEN", "ROOM EIGHT", "ROOM NINE" };
    int n = 0, nth = 0;
    for (int w = 0; w < 4; ++w) for (const Bay& c : corliss::beside(k, r, w, w & 1 ? 5.5f : 7.4f, a, b)) {
        const int kind = nth++ % 5, way = across(w);
        RoomLook q = l.dark; q.zone = TowerZone::Visitors;
        if (kind == 3) {
            const int o = slot(k, r, c, q, "Clients' library");
            k.door(o, way, doorAt(k, r, c), woodDoor("CLIENTS"));
            const Box3 e = k.box(o);
            const Face x = k.wall(o, w);
            books(k.w.h, x, .2f, x.len - .2f, 0, 3, .36f, .05f, kWalnut * 1.6f);
            corliss::sofas(k, k.at(midU(e), midV(e), longU(e) ? kToFront : kToRight), l.cloth * 1.8f, kWalnut * 1.6f);
            k.spots(o, 2.4f, 65);
            continue;
        }
        const int o = slot(k, r, c, q, "Conference room");
        k.door(o, way, doorAt(k, r, c), woodDoor(label[n++ % 9]));
        meetingRoom(k, o, way, kWalnut * (1.5f + .15f * (float)(n % 4)), l.cloth * 1.6f, kind == 1);
    }
    const Inner in = innerRooms(k, r, l.plain, "Cloaks", "Pantry");
    if (in.left >= 0) { k.door(in.left, 3, k.cv, woodDoor("CLOAKS")); cloakroom(k, in.left, 1, 9, "Leave your coat and your umbrella", "cloakroom man"); }
    if (in.right >= 0) { k.door(in.right, 1, k.cv, glazed("PANTRY")); kitchenette(k, in.right, 1, kWalnut * 1.8f); }
    endRing(k, r, true);
}

// ----------------------------------------------------------- conference centre ---
// A wall that folds like paper: drawn out from v0 as far as v1.
void foldingWall(Storey& k, float u, float v0, float v1, const Vec3& col) {
    const int n = std::max(2, (int)((v1 - v0) / .42f));
    const float step = (v1 - v0) / (float)n, high = k.top - k.y, half = .5f * (v1 - v0);
    const Face f = k.at(u, .5f * (v0 + v1), kToRight);
    NyPart& q = k.part(f);
    for (int i = 0; i < n; ++i) {
        const float s = i & 1 ? -1.0f : 1.0f;
        const Vec3 run = normalize(f.r * step + f.n * (s * .20f)), out = cross(run, kUp);
        block(q.of(K::Plaster), f.at(-half + step * ((float)i + .5f), .5f * high, 0), run * (.5f * std::sqrt(step * step + .04f)), kUp * (.5f * high - .03f), out * .018f, col * (i & 1 ? 1.0f : .9f));
    }
    crate(q.of(K::Brushed), f, -half, half, 0, .03f, -.03f, .03f, kSteel * .6f, 0);
    k.solid(f, -half, half, 0, high, -.12f, .12f, Surface::Wood);
}
void lectureHall(Storey& k, int room, const Looks& l, float a, float b) {
    const Box3 h = k.box(room);
    const Face w = k.wall(room, 3);
    const float mid = .5f * w.len;
    corliss::lectern(k, shifted(w, mid, 1.6f), kWalnut * 1.9f);
    bar(k.part(w).of(K::Paper), w, mid - 1.8f, mid + 1.8f, .9f, 2.6f, .02f, .04f, kPaper, 0);
    k.spot(w, mid, .95f, FolkAct::Talk, TowerUse::Meet, "speaker");
    k.act(w, mid + 1.3f, 1.2f, TowerAct::Read, "Read what the lecture is about", 301, 1.0f);
    const int rows = (int)((b - a - 4.4f) / 1.05f), seats = (int)((h.v1 - h.v0 - 3.6f) / .62f);
    for (int p = 0; p < rows; ++p) for (int s = 0; s < seats; ++s) {
        if (s == seats / 2 || s == seats / 2 + 1) continue;
        const Face f = k.at(a + 3.6f + 1.05f * (float)p, h.v0 + .9f + .62f * (float)s, kToLeft);
        chair(k.part(f), f, Seat::Shell, l.cloth * 2.2f);
        if ((p + s) % 2 == 0) k.spot(f, 0, 0, FolkAct::SitTalk, TowerUse::Meet, "at the lecture").group = 1500;
    }
}
void luncheon(Storey& k, int room, float a, float b) {
    const Box3 h = k.box(room);
    const int deep = h.v1 - h.v0 < 13 ? 2 : 3;
    for (int p = 0; p < 2; ++p) for (int s = 0; s < deep; ++s) {
        const Face f = k.at(a + (b - a) * (.27f + .46f * (float)p), lerpf(h.v0 + 2.1f, h.v1 - 3.4f, (float)s / (float)(deep - 1)), kToFront);
        roundTable(k.part(f), f.o, .85f, kLinen, true);
        k.solid(f, -.66f, .66f, 0, .75f, -.66f, .66f);
        for (int e = 0; e < 6; ++e) {
            const float t = TWO_PI * (float)e / 6.0f;
            const Vec3 in = (f.r * std::sin(t) + f.n * std::cos(t)) * -1.0f;
            const Face c{ f.o - in * 1.22f, cross(in, kUp), in, 0 };
            chair(k.part(c), c, Seat::Slat, kWalnut * 1.9f);
            TowerSpot& q = k.spot(c, 0, 0, FolkAct::SitEat, TowerUse::Lunch, "at the firm's lunch"); q.table = .75f; q.group = 1510 + p * 3 + s;
        }
        shrub(k.w, f.at(0, .75f, 0), .34f, .11f, kBrass, Vec3(.60f, .22f, .20f));
    }
}
void horseshoe(Storey& k, int room, float a, float b) {
    const Box3 h = k.box(room);
    const float c = .5f * (a + b), v = midV(h) - .9f, hx = .5f * (b - a) - 1.7f, hz = std::min(3.2f, .5f * (h.v1 - h.v0) - 2.4f);
    auto arm = [&](const Face& f, float half) {                 // people sit on the outside, their backs to the walls
        table(k, f, half, .42f, kBaize * 1.6f);
        const int n = std::max(1, (int)(half * 2 / .85f));
        for (int e = 0; e < n; ++e) {
            const Face s = shifted(f, half * (2 * ((float)e + .5f) / (float)n - 1), -.82f);
            chair(k.part(s), s, Seat::Slat, kWalnut * 1.9f);
            TowerSpot& q = k.spot(s, 0, 0, e % 3 ? FolkAct::SitTalk : FolkAct::SitRead, TowerUse::Meet, "delegate"); q.table = .75f; q.group = 1520;
        }
    };
    const Face head = k.at(c, v - hz, kToBack);
    arm(head, hx - .5f);
    arm(k.at(c - hx, v + .5f, kToRight), hz - .5f);
    arm(k.at(c + hx, v + .5f, kToLeft), hz - .5f);
    k.act(head, 0, .9f, TowerAct::Brief, "Mediate between the two sides", 21, 1.0f);
}
void seminar(Storey& k, int room, float a, float b) {
    const Box3 h = k.box(room);
    const Face w = shifted(k.wall(room, 1), 0, .45f);           // the board stands on legs: behind it is only glass
    blackboard(k.w, w, .55f * w.len, 4.0f, 3);
    for (float x : { -1.8f, 1.8f }) for (float d : { -.30f, .30f }) beam(k.part(w).of(K::Wood), w.at(.55f * w.len + x, 0, d), w.at(.55f * w.len + x, 1.1f, 0), .03f, kOak * 1.3f);
    k.spot(w, .55f * w.len, .85f, FolkAct::Talk, TowerUse::Meet, "lecturer");
    const int rows = std::max(1, (int)((b - a - 3.8f) / 1.75f));
    const float half = .25f * (h.v1 - h.v0 - 5.0f);
    for (int p = 0; p < rows; ++p) for (int s = 0; s < 2; ++s) {
        const Face f = k.at(b - 3.0f - 1.75f * (float)p, h.v0 + .9f + half + (2 * half + 1.1f) * (float)s, kToRight);
        table(k, f, half, .28f, kOak * 1.5f, .74f);
        for (float e : { -.5f, .5f }) {
            const Face c = shifted(f, e * half, -.62f);
            chair(k.part(c), c, Seat::Shell, kNavy * 2.4f);
            TowerSpot& q = k.spot(c, 0, 0, FolkAct::SitTable, TowerUse::Meet, "at the seminar"); q.table = .74f; q.group = 1530;
        }
    }
}
void conferenceFloor(Storey& k, const Looks& l) {
    RoomLook hall = l.hall; hall.zone = TowerZone::Visitors;
    const Ring r = ringed(k, hall, "Foyer");
    beginRing(k, l, true);
    RoomLook big = l.dark; big.zone = TowerZone::Visitors; big.f.dress.wall = Vec3(.50f, .42f, .31f); big.f.dress.skin = K::Plaster; big.blind = Blind::Roller; big.cloth = Vec3(.46f, .42f, .34f);
    const int room = k.room(k.U0, k.U1, k.V0, r.v0 - kPart, big, "Conference hall");
    const Box3 h = k.box(room);
    // Four rooms today, one tomorrow.
    const float cut[5] = { h.u0, k.pier(0, lerpf(h.u0, h.u1, .27f)), k.pier(0, k.cu), k.pier(0, lerpf(h.u0, h.u1, .75f)), h.u1 };
    for (int i = 1; i < 4; ++i) foldingWall(k, cut[i], h.v0 + .05f, i == 2 ? h.v0 + 2.6f : h.v1 - 2.6f, Vec3(.40f, .33f, .23f));
    static const char* const label[4] = { "HALL A", "HALL B", "HALL C", "HALL D" };
    static const float aside[4] = { 2.5f, -2.5f, 3.4f, -2.5f };
    for (int i = 0; i < 4; ++i)
        k.door(room, 2, clampf(.5f * (cut[i] + cut[i + 1]) + aside[i], r.u0 + 1, r.u1 - 1), woodDoor(label[i], false, 1.4f));
    lectureHall(k, room, l, cut[0] + .3f, cut[1] - .3f);
    luncheon(k, room, cut[1] + .3f, cut[2] - .3f);
    horseshoe(k, room, cut[2] + .3f, cut[3] - .3f);
    seminar(k, room, cut[3] + .3f, cut[4] - .3f);
    lightLines(k, room, 3.6f, 120, kWarm);
    int nth = 0;
    for (int w = 1; w < 4; ++w) for (const Bay& c : row(k, r, w, w == 2 ? 6.6f : 5.4f)) {
        const int kind = nth++ % 6, way = across(w);
        static const char* const name[] = { "Breakout room", "Negotiation", "Breakout room", "Catering", "Far voices", "Breakout room" };
        RoomLook q = kind == 3 ? l.plain : l.dark; q.zone = kind == 3 ? TowerZone::Staff : TowerZone::Visitors;
        const int o = slot(k, r, c, q, name[kind]);
        const Box3 e = k.box(o);
        k.door(o, way, doorAt(k, r, c), kind == 3 ? steelDoor("CATERING") : woodDoor(name[kind]));
        if (kind == 3) kitchenette(k, o, way, kSteel * .8f);
        else if (kind == 1) {                                   // two tables as far apart as the walls allow
            const bool u = longU(e);
            const float gap = halfLong(e) - 2.3f, half = std::min(1.3f, .5f * (u ? e.v1 - e.v0 : e.u1 - e.u0) - 1.0f);
            for (float s : { -1.0f, 1.0f }) {
                const Face f = u ? k.at(midU(e) + s * gap, midV(e), s > 0 ? kToLeft : kToRight) : k.at(midU(e), midV(e) + s * gap, s > 0 ? kToFront : kToBack);
                table(k, f, half, .42f, kWalnut * 1.8f);
                for (float x : { -.55f, .55f }) { const Face p = shifted(f, x, -.80f); chair(k.part(p), p, Seat::Club, l.cloth * 1.7f); TowerSpot& t = k.spot(p, 0, 0, FolkAct::SitTalk, TowerUse::Meet, "negotiator"); t.table = .75f; t.group = 1540 + o; }
            }
            const Face x = k.wall(o, w == 2 ? 1 : 0);
            clockOn(k.w, x, .5f * x.len, 2.0f, .2f);
            k.spots(o, 2.4f, 65);
        } else if (kind == 4) {
            meetingRoom(k, o, way, kWalnut * 1.7f, l.cloth * 1.6f, false);
            const Face f = k.wall(o, (way + 3) & 3);
            for (float x : { -.75f, .75f }) monitorOn(k.w, f, .5f * f.len + x, 1.1f, 1.35f, .10f, 3);
        } else meetingRoom(k, o, way, kWalnut * (1.5f + .2f * (float)(nth % 3)), l.cloth * 1.6f, kind == 0);
    }
    const Inner in = innerRooms(k, r, l.plain, "Chairs", "Projection");
    if (in.left >= 0) {                                         // stacks of what is not needed today
        k.door(in.left, 3, k.cv, steelDoor("CHAIRS"));
        const Face f = k.wall(in.left, 1);
        for (int p = 0; p < 9; ++p) for (int d = 0; d < 3; ++d) {
            const float x = .5f + .68f * (float)p;
            if (x > f.len - .4f) continue;
            const Face c = shifted(f, x, .45f + .75f * (float)d);
            NyPart& q = k.part(c);
            for (int s = 0; s < 6; ++s) crate(q.of(K::Plaster), c, -.23f, .23f, .42f + .11f * (float)s, .46f + .11f * (float)s, -.2f, .22f, l.cloth * 2.2f, 0);
            for (float e : { -.2f, .2f }) for (float g : { -.18f, .2f }) beam(q.of(K::Brushed), c.at(e, 0, g), c.at(e, .97f, g), .012f, kSteel);
            k.solid(c, -.24f, .24f, 0, 1.0f, -.22f, .24f, Surface::Metal);
        }
        k.troughs(in.left, 3.2f, 60);
    }
    if (in.right >= 0) { k.door(in.right, 1, k.cv, steelDoor("PROJECTION")); storeRoom(k, in.right, 1, 0); }
    endRing(k, r, true);
}

// --------------------------------------------------------------- the library ---
void catalogue(Storey& k, const Face& f) {                      // eighty-four small drawers, two of them pulled out
    NyPart& q = k.part(f);
    crate(q.of(K::Wood), f, -1.6f, 1.6f, .45f, 1.35f, -.5f, 0, kOak * 1.5f, 0);
    for (float x : { -1.5f, 0.0f, 1.5f }) crate(q.of(K::Wood), f, x - .05f, x + .05f, 0, .45f, -.45f, -.05f, kOak * 1.2f, kNoFoot);
    for (int i = 0; i < 14; ++i) for (int j = 0; j < 6; ++j) {
        const float x = -1.54f + .22f * (float)i, y = .49f + .14f * (float)j, out = (i * 5 + j * 3) % 37 == 0 ? .20f : .012f;
        bar(q.of(K::Wood), f, x, x + .205f, y, y + .125f, 0, out, kOak * 1.7f, 0);
        panel(q.of(K::Bronze), f, x + .07f, x + .13f, y + .04f, y + .07f, out + .004f, kBrass);
    }
    k.solid(f, -1.6f, 1.6f, 0, 1.35f, -.5f, .02f);
    k.act(f, .3f, .75f, TowerAct::Read, "Look a case up in the drawers", 302, .9f);
    k.spot(f, -.8f, .65f, FolkAct::Shelf, TowerUse::Copy, "looking a case up", true).table = 1.0f;
}
void libraryFloor(Storey& k, const Looks& l) {
    const Ring r = ringed(k, l.hall, "Corridor");
    beginRing(k, l, true);
    RoomLook big = l.dark; big.f.dress.skin = K::Plaster; big.f.dress.wall = Vec3(.42f, .46f, .36f); big.f.dress.dado = 1.1f; big.f.dress.dadoCol = kWalnut * 1.7f; big.muffle = .93f; big.f.fa = Vec3(.07f, .12f, .085f); big.ambient = .24f; big.blind = Blind::None;
    const int room = k.room(k.U0, k.U1, k.V0, r.v0 - kPart, big, "Library");
    const Box3 h = k.box(room);
    k.door(room, 2, k.cu - 2.4f, glazed("LIBRARY"));
    k.door(room, 2, r.u0 + 1.2f, glazed("LIBRARY"));
    k.door(room, 2, r.u1 - 1.2f, glazed("LIBRARY"));
    // Stacks at both ends, tables under the lamps between, the librarian where she sees both.
    const float half = .5f * (h.v1 - h.v0) - 1.45f, reach = 11.5f;
    for (int side = 0; side < 2; ++side) {
        const float from = side ? k.cu + reach : h.u0 + 1.75f, to = side ? h.u1 - 1.75f : k.cu - reach;
        const int n = 1 + (int)((to - from) / 1.95f);
        for (int i = 0; i < n; ++i) shelfPair(k, lerpf(from, to, n > 1 ? (float)i / (float)(n - 1) : .5f), midV(h) - .2f, half, 6);
        const Face w = k.wall(room, side ? 1 : 3);
        const float x0 = side ? 1.6f : .4f, x1 = w.len - (side ? .4f : 1.6f);
        books(k.w.h, w, x0, x1, 0, 6, .36f, .055f, kWalnut * 1.6f);
        k.solid(w, x0, x1, 0, 2.28f, 0, .36f);
        for (int i = 0; i < 3; ++i) k.lamp(lerpf(from, to, .17f + .33f * (float)i), 2.75f, midV(h), 80, 10);
    }
    for (int i = 0; i < 3; ++i) readingTable(k, k.at(k.cu - 6.4f + 6.4f * (float)i, h.v0 + .40f * (h.v1 - h.v0), kToRight), std::min(3.6f, .40f * (h.v1 - h.v0) - .9f), "reading law");
    {
        const Face d = k.at(k.cu + 4.6f, h.v1 - 2.0f, kToFront);
        buffet(k.w, d, -2.0f, 2.0f, 1.02f, .55f, K::Varnished, kWalnut * 1.8f, kWalnut * 2.2f, 6);
        TowerSpot& s = k.spot(d, 0, -1.0f, FolkAct::Counter, TowerUse::Work, "librarian"); s.table = 1.02f; s.from = 8; s.to = 21;
        k.act(d, 0, .75f, TowerAct::Desk, "Ask the librarian for a precedent", 10, 1.0f);
        papers(k.part(d).of(K::Plaster), d, .9f, 1.02f, -.25f, 5, 17);
    }
    catalogue(k, k.at(k.cu - 6.9f, h.v1 - 1.75f, kToFront));
    for (float u : { -6.4f, 0.0f, 6.4f }) for (float v : { .25f, .6f }) pendant(k.w.h, k.w.h.at(k.cu + u, k.top - .03f, lerpf(h.v0, h.v1, v)), .40f, .36f, Light::Globe, 95);
    int nth = 0;
    for (int w = 1; w < 4; ++w) for (const Bay& c : row(k, r, w, w == 2 ? 7.6f : 5.4f)) {
        const int kind = nth++ % 6, way = across(w);
        static const char* const name[] = { "Foreign law", "Silent room", "Rare books", "Carrels", "Librarians", "Old papers" };
        const int o = slot(k, r, c, kind == 4 ? l.room : l.dark, name[kind]);
        k.door(o, way, doorAt(k, r, c), kind == 2 ? woodDoor("RARE BOOKS", true) : glazed(name[kind]));
        const Box3 e = k.box(o);
        const Face a = k.wall(o, (way + 1) & 3), b = k.wall(o, (way + 3) & 3), f = k.wall(o, w);
        if (kind == 4) {
            DeskField q; q.what = "librarian"; q.wide = 1.5f; q.most = 8;
            deskField(k, e.u0 + 1.4f, e.u1 - 1.4f, e.v0 + (way == 0 ? 1.8f : 1.0f), e.v1 - (way == 2 ? 1.8f : 1.0f), way & 1 ? kToRight : kToFront, q);
            k.troughs(o, 3.0f, 75);
            continue;
        }
        if (!onGlass(k, o, way + 1) || kind == 2) books(k.w.h, a, 1.35f, a.len - .15f, 0, 6, .36f, .062f, kWalnut * 1.6f);
        if (!onGlass(k, o, way + 3)) books(k.w.h, b, .15f, b.len - 1.35f, 0, 6, .36f, .062f, kWalnut * 1.6f);
        if (kind == 3) {                                        // a desk in a box for those who want to be forgotten
            const float x0 = .5f, x1 = f.len - .5f;
            const int n = std::max(1, (int)((x1 - x0) / 1.25f));
            for (int j = 0; j < n; ++j) {
                const float x = lerpf(x0, x1, ((float)j + .5f) / (float)n);
                NyPart& q = k.part(shifted(f, x));
                bar(q.of(K::Varnished), f, x - .5f, x + .5f, .71f, .75f, 0, .62f, kWalnut * 2, 0);
                for (float s : { -.54f, .54f }) crate(q.of(K::Varnished), f, x + s - .02f, x + s + .02f, 0, 1.45f, 0, .95f, kWalnut * 1.7f, kNoFoot);
                k.solid(f, x - .56f, x + .56f, 0, .75f, 0, .62f);
                const Face s = turnedBack(shifted(f, x, 1.0f));
                chair(q, s, Seat::Slat, kWalnut * 1.9f);
                k.spot(s, 0, 0, FolkAct::SitRead, TowerUse::Meet, "reading law").table = .75f;
            }
            if (deepOf(k, o, w) > 9) readingTable(k, k.at(midU(e), midV(e) - (w ? 1.0f : -1.0f), kToRight), 2.4f, "reading law");
            k.spots(o, 2.6f, 60);
        } else if (kind == 1) {
            const bool deep = e.v1 - e.v0 > 9;
            for (float v : deep ? std::vector<float>{ .28f, .72f } : std::vector<float>{ .5f }) corliss::sofas(k, k.at(midU(e), lerpf(e.v0, e.v1, v), longU(e) ? kToFront : kToRight), kOxblood * 1.6f, kWalnut * 1.6f);
            k.spots(o, 2.4f, 55); }
        else {
            const Face t = k.at(midU(e), midV(e), longU(e) ? kToFront : kToRight);
            readingTable(k, t, clampf(halfLong(e) - 2.0f, .9f, 2.4f), "reading law");
            if (kind == 2) { k.act(a, .5f * a.len, .95f, TowerAct::Safe, "Open the glass case of the first edition", 30, .9f); k.act(t, 0, 1.35f, TowerAct::Read, "Turn a page with the white glove", 303, .9f); }
            k.spots(o, 2.6f, 60);
        }
    }
    const Inner in = innerRooms(k, r, l.plain, "Copies", "Bindery");
    if (in.left >= 0) { k.door(in.left, 3, k.cv, glazed("COPIES")); copyRoom(k, in.left, 3); }
    if (in.right >= 0) { k.door(in.right, 1, k.cv, glazed("BINDERY")); storeRoom(k, in.right, 1, 2); }
    endRing(k, r, true);
}

// ------------------------------------------------------------------ the court ---
void theBench(Storey& k, const Face& d) {                       // on its two steps, scales over it, a flag at each hand
    NyPart& q = k.part(d);
    crate(q.of(K::Wood), d, -3.4f, 3.4f, 0, .36f, 0, 2.6f, kBench * 1.1f, kNoFoot);
    k.solid(d, -3.4f, 3.4f, 0, .36f, 0, 2.6f);
    for (float s : { -1.0f, 1.0f }) { const float x0 = s > 0 ? 3.4f : -3.8f; crate(q.of(K::Wood), d, x0, x0 + .4f, 0, .18f, .2f, 1.7f, kBench, kNoFoot); k.solid(d, x0, x0 + .4f, 0, .18f, .2f, 1.7f); }
    const Face up = shifted(d, 0, 0, .36f);
    buffet(k.w, shifted(up, 0, 2.5f), -2.5f, 2.5f, 1.08f, .62f, K::Varnished, kBench * 1.5f, kWalnut * 2.2f, 5);
    for (int i = -1; i <= 1; ++i) {
        const Face s = shifted(up, 1.6f * (float)i, 1.30f);
        chair(k.part(s), s, Seat::Club, kOxblood * 1.4f);
        TowerSpot& p = k.spot(s, 0, 0, FolkAct::SitRead, TowerUse::Meet, i ? "assessor" : "judge"); p.table = 1.08f; p.group = 1600;
    }
    block(q.of(K::Varnished), up.at(.35f, 1.12f, 2.2f), up.r * .07f, kUp * .03f, up.n * .03f, kWalnut * 2);
    rod(q.of(K::Varnished), up.at(.35f, 1.12f, 2.2f), up.at(.62f, 1.10f, 2.28f), .012f, .012f, kWalnut * 2, 6);
    k.act(up, .8f, 1.25f, TowerAct::Brief, "Sit as the judge and rule on it", 22, .8f);
    Mesh& m = q.of(K::Metal);
    rod(m, d.at(0, 2.35f, .02f), d.at(0, 2.35f, .07f), .46f, .46f, kGold, 28);
    rod(m, d.at(0, 2.35f, .07f), d.at(0, 2.35f, .08f), .38f, .38f, kNavy * 2, 28);
    beam(m, d.at(-.24f, 2.46f, .10f), d.at(.24f, 2.46f, .10f), .012f, kGold); beam(m, d.at(0, 2.10f, .10f), d.at(0, 2.58f, .10f), .012f, kGold);
    for (float s : { -.24f, .24f }) tri(m, d.n, d.at(s - .10f, 2.26f, .10f), d.at(s + .10f, 2.26f, .10f), d.at(s, 2.46f, .10f), kGold * .8f);
    flag(k, up.at(-3.0f, 0, .45f), kNavy * 3, kPaper); flag(k, up.at(2.8f, 0, .45f), kOxblood * 2, kGold);
}
void theJury(Storey& k, float u, float v) {                     // two tiers along the windows, a rail before them
    const float seat = .78f, half = 3 * seat + .1f;
    for (int t = 0; t < 2; ++t) {
        const float y = t ? .18f : .36f, back = t ? -.50f : -.72f;
        const Face f = k.at(u, v + (t ? 1.75f : .75f), kToBack);
        crate(k.part(f).of(K::Wood), f, -half, half, 0, y, back, .50f, kBench * 1.1f, kNoFoot);
        k.solid(f, -half, half, 0, y, back, .50f);
        for (int i = 0; i < 6; ++i) {
            const Face s = shifted(f, seat * ((float)i - 2.5f), -.05f, y);
            chair(k.part(s), s, Seat::Slat, kWalnut * 2);
            k.spot(s, 0, 0, i % 3 == 1 ? FolkAct::SitCrossed : FolkAct::Sit, TowerUse::Meet, "juror").group = 1600;
        }
    }
    const Face f = k.at(u, v + 2.65f, kToBack);
    crate(k.part(f).of(K::Wood), f, -half, half - 1.0f, 0, .90f, -.05f, .05f, kBench * 1.4f, kNoFoot);
    k.solid(f, -half, half - 1.0f, 0, .9f, -.05f, .05f);
}
void courtFloor(Storey& k, const Looks& l) {
    const Ring r = ringed(k, l.hall, "Corridor");
    beginRing(k, l, true);
    RoomLook court = l.dark; court.f.dress.wall = kBench * 1.2f; court.f.ground = Ground::Boards; court.f.fa = kOak * 1.1f; court.f.fb = kOak * .9f; court.f.grain = .16f; court.muffle = .55f; court.zone = TowerZone::Visitors; court.cloth = kBaize * 1.6f;
    const float a = k.pier(0, k.cu - 12.5f), b = k.pier(0, k.cu + 12.5f);
    const int room = k.room(a + .5f * kPart, b - .5f * kPart, k.V0, r.v0 - kPart, court, "Practice court");
    const Box3 h = k.box(room);
    k.door(room, 2, h.u1 - 2.0f, woodDoor("COURT", false, 1.4f));
    k.door(room, 2, k.cu - 5.4f, woodDoor("COUNSEL"));
    const float mid = midV(h) + .5f;
    theBench(k, shifted(k.wall(room, 3), k.x(room, 3, mid)));
    {
        const Face w = k.at(h.u0 + 4.6f, h.v0 + 1.5f, kToRight);           // the witness, turned to counsel and to the public
        NyPart& q = k.part(w);
        crate(q.of(K::Wood), w, -.75f, .75f, 0, .18f, -.75f, .75f, kBench, kNoFoot);
        k.solid(w, -.75f, .75f, 0, .18f, -.75f, .75f);
        crate(q.of(K::Wood), w, -.75f, .75f, .18f, 1.0f, .68f, .75f, kBench * 1.4f, 0);
        k.solid(w, -.75f, .75f, .18f, 1.0f, .68f, .75f);
        const Face s = shifted(w, 0, 0, .18f);
        chair(q, s, Seat::Slat, kWalnut * 2);
        k.spot(s, 0, 0, FolkAct::SitTalk, TowerUse::Meet, "witness").group = 1600;
        microphone(k.w, shifted(w, 0, .70f, 1.0f), .22f);
        k.act(w, .3f, 1.30f, TowerAct::Brief, "Cross-examine the witness", 23, .9f);
    }
    theJury(k, h.u0 + 9.0f, h.v0);
    for (float s : { -1.0f, 1.0f }) {                           // counsel, one table each
        const Face t = k.at(h.u0 + 9.0f, mid + 1.0f + s * 1.85f, kToLeft);
        table(k, t, 1.25f, .48f, kWalnut * 2);
        for (float x : { -.62f, .62f }) { const Face c = shifted(t, x, -.85f); deskChair(k.w, c, kOxblood * 1.3f); TowerSpot& p = k.spot(c, 0, 0, x < 0 ? FolkAct::SitRead : FolkAct::SitTalk, TowerUse::Meet, "counsel"); p.table = .75f; p.group = 1600; }
        papers(k.part(t).of(K::Plaster), t, .2f, .752f, 0, 6, s > 0 ? 5u : 6u); papers(k.part(t).of(K::Plaster), t, -.7f, .752f, .1f, 4, 9);
    }
    {
        const Face p = k.at(h.u0 + 6.9f, mid + 1.0f, kToLeft);
        corliss::lectern(k, p, kWalnut * 2);
        k.spot(p, 0, -.6f, FolkAct::Talk, TowerUse::Meet, "counsel");
        k.act(p, .5f, -.75f, TowerAct::Brief, "Plead the case", 24, .9f);
    }
    // The bar of the court with a gap to go through, the public behind it.
    const float line = h.u0 + 11.8f;
    for (float s : { -1.0f, 1.0f }) {
        const float from = s < 0 ? h.v0 + .9f : mid + .6f, to = s < 0 ? mid - .6f : h.v1 - 1.2f;
        railing(k.w.h, k.w.h.at(line, k.y, from), k.w.h.at(line, k.y, to), .90f, nya::Rail::Marble);
        const int rows = std::max(1, (int)((h.u1 - line - 3.6f) / 1.15f));
        for (int i = 0; i < rows; ++i) {
            const Face f = k.at(line + 1.5f + 1.15f * (float)i, .5f * (from + to), kToLeft);
            const float hx = .5f * (to - from) - .1f;
            pewRow(k.w, f, -hx, hx, kBench * 1.5f);
            for (float x : { -.6f, .2f, .75f }) if (k.g.chance(.6f)) k.spot(f, x * hx, .02f, FolkAct::Sit, TowerUse::Meet, "public").group = 1601;
        }
    }
    for (float u : { h.u0 + 4.0f, h.u0 + 10.0f, h.u0 + 17.0f, h.u1 - 3.5f }) pendant(k.w.h, k.w.h.at(u, k.top - .03f, mid), .42f, .42f, Light::Globe, 150);
    k.lamp(h.u0 + 7.5f, 2.6f, h.v0 + 1.8f, 90, 9);

    int nth = 0;
    for (int w = 0; w < 4; ++w) for (const Bay& c : corliss::beside(k, r, w, w & 1 ? 5.4f : 7.0f, a, b)) {
        const int kind = nth++ % 6, way = across(w);
        static const char* const name[] = { "Deposition room", "Jury room", "Deposition room", "Witness room", "Film and tape", "Deposition room" };
        RoomLook q = l.room; q.zone = TowerZone::Visitors;
        const int o = slot(k, r, c, q, name[kind]);
        k.door(o, way, doorAt(k, r, c), glazed(name[kind]));
        if (kind == 1) {
            meetingRoom(k, o, way, kOak * 1.6f, kOak * 1.2f, true);
            const Face f = k.wall(o, (way + 3) & 3);
            k.act(f, .5f * f.len, .8f, TowerAct::Knock, "Listen to what the jury is saying", 90, .8f);
        } else if (kind == 3) waitingRoom(k, o, way, l.cloth * 1.8f);
        else if (kind == 4) {
            const Face f = k.wall(o, w);
            buffet(k.w, shifted(f, 0, .8f), .4f, f.len - .4f, .76f, .75f, K::Wood, kSlate * 2, kSlate * 1.6f, 4);
            for (float x = 1.0f; x < f.len - .8f; x += .85f) monitorOn(k.w, f, x, .95f, .62f, .35f, (int)(x * 3) % 6);
            const Face s = turnedBack(shifted(f, .5f * f.len, 1.35f));
            deskChair(k.w, s, kSlate * 1.5f);
            TowerSpot& p = k.spot(s, 0, 0, FolkAct::SitType, TowerUse::Work, "film editor"); p.table = .76f; p.from = 10; p.to = 20;
            if (deepOf(k, o, w) > 8) {                          // chairs for those who will have to look at it all afternoon
                for (int i = 0; i < 12; ++i) {
                    const Face row = turnedBack(shifted(f, .5f * f.len - 1.05f + .7f * (float)(i % 4), 3.6f + 1.15f * (float)(i / 4)));
                    chair(k.part(row), row, Seat::Shell, l.cloth * 2.2f);
                    if (i % 3 == 0) k.spot(row, 0, 0, FolkAct::Sit, TowerUse::Meet, "watching the witness");
                }
                const int in = onGlass(k, o, way + 1) ? 3 : 1;
                const Face cans = k.wall(o, (way + in) & 3);
                rack(k, cans, 1.5f, cans.len - 1.8f, 2.0f, .45f, 0);
            }
            k.act(f, .5f * f.len - .9f, 1.2f, TowerAct::Computer, "Run the witness back and forth", 930, .8f);
            k.spots(o, 2.6f, 50);
        } else deposition(k, o, l);
    }
    const Inner in = innerRooms(k, r, l.plain, "Robes", "Pantry");
    if (in.left >= 0) {
        k.door(in.left, 3, k.cv, glazed("ROBES"));
        const Face f = k.wall(in.left, 1), g = k.wall(in.left, 0);
        rail(k.w, shifted(f, 0, .6f), .4f, f.len - .4f, 16, 77);
        mirrorOn(k.w, g, .5f * g.len - .6f, .5f * g.len + .6f, .3f, 2.1f, kGold);
        bench(k.w, k.wall(in.left, 2), .5f * g.len - 1.3f, .5f * g.len + 1.3f, kOak, false);
        k.troughs(in.left, 3.2f, 65);
    }
    if (in.right >= 0) { k.door(in.right, 1, k.cv, glazed("PANTRY")); kitchenette(k, in.right, 1, kWalnut * 1.8f); }
    endRing(k, r, false);
}

// -------------------------------------------------------------- the great case ---
// The bridge that fell, at one to a hundred, as every witness has to be shown it.
void bridgeModel(Storey& k, const Face& f) {
    table(k, f, 2.6f, .75f, kOak * 1.4f, .82f);
    NyPart& q = k.part(f);
    Mesh &m = q.of(K::Metal), &c = q.of(K::Plaster);
    crate(c, f, -2.5f, 2.5f, .82f, .83f, -.62f, .62f, Vec3(.12f, .22f, .27f), 0);
    for (float x : { -2.5f, 1.9f }) crate(c, f, x, x + .6f, .83f, .98f, -.62f, .62f, Vec3(.24f, .27f, .16f), 0);
    const Vec3 steel(.36f, .13f, .08f), road = kSlate * 2.5f;
    for (float x : { -1.05f, 1.05f }) for (float d : { -.13f, .13f }) beam(m, f.at(x, .83f, d), f.at(x, 1.58f, .6f * d), .022f, steel);
    for (float x : { -1.05f, 1.05f }) beam(m, f.at(x, 1.35f, -.12f), f.at(x, 1.35f, .12f), .014f, steel);
    for (float d : { -.12f, .12f }) {
        for (float s : { -1.0f, 1.0f }) beam(m, f.at(s * 1.05f, 1.57f, .6f * d), f.at(s * 2.2f, 1.0f, d), .008f, kSlate);
        for (int i = 0; i < 9; ++i) {                          // the main cable, and its hangers
            const float t0 = -1.0f + .222f * (float)i, t1 = t0 + .222f, y0 = 1.12f + .45f * t0 * t0, y1 = 1.12f + .45f * t1 * t1;
            if (i == 5 || i == 6) continue;
            beam(m, f.at(1.05f * t0, y0, d), f.at(1.05f * t1, y1, d), .008f, kSlate);
            if (i < 5) beam(m, f.at(1.05f * t0, y0, d), f.at(1.05f * t0, 1.02f, d), .004f, kSlate);
        }
    }
    crate(m, f, -2.3f, .12f, 1.0f, 1.02f, -.14f, .14f, road, 0);
    crate(m, f, .85f, 2.3f, 1.0f, 1.02f, -.14f, .14f, road, 0);
    block(m, f.at(.34f, .92f, .02f), f.r * .24f - kUp * .09f, kUp * .009f + f.r * .003f, f.n * .14f, road);          // the span that went
    block(m, f.at(.68f, .85f, .10f), f.r * .16f + f.n * .06f, kUp * .01f, f.n * .12f - f.r * .045f, road);
    k.act(f, .4f, 1.1f, TowerAct::Brief, "Find out which rivet it was", 25, 1.1f);
    k.spot(f, -1.0f, 1.1f, FolkAct::OnHips, TowerUse::Work, "engineer for the defence", true);
}
void timeline(Storey& k, const Face& f, float x0, float x1) {   // the day it happened, minute by minute
    NyPart& q = k.part(shifted(f, .5f * (x0 + x1)));
    bar(q.of(K::Paper), f, x0, x1, .85f, 2.35f, 0, .03f, kPaper * 1.02f, 0);
    bar(q.of(K::Enamel), f, x0 + .1f, x1 - .1f, 1.58f, 1.60f, .03f, .034f, kRed, 0);
    static const Vec3 card[4] = { { .66f, .60f, .22f }, { .60f, .34f, .34f }, { .34f, .52f, .62f }, { .68f, .67f, .62f } };
    for (int i = 0; i < 22; ++i) {
        const float x = lerpf(x0 + .3f, x1 - .5f, (float)i / 21.0f), w = k.g.in(.18f, .32f), e = k.g.in(.14f, .3f);
        const bool up = i & 1;
        const float y = up ? 1.66f + k.g.in(0, .22f) : 1.50f - e - k.g.in(0, .2f);
        panel(q.of(K::Plaster), f, x - .5f * w, x + .5f * w, y, y + e, .036f, k.g.of(card));
        beam(q.of(K::Enamel), f.at(x, 1.59f, .036f), f.at(x, up ? y : y + e, .036f), .003f, kRed);
    }
    written(q.of(K::Metal), f, .5f * (x0 + x1), 2.21f, .10f, 5.0f, "7 41 TO 8 03 IN THE MORNING", .036f, kSlate);
    k.act(f, .5f * (x0 + x1), .9f, TowerAct::Read, "Follow the twenty-two minutes", 304, 1.3f);
    k.spot(f, .3f * x0 + .7f * x1, 1.1f, FolkAct::ArmsFolded, TowerUse::Work, "partner", true);
}
void girder(Storey& k, const Face& t, bool other) {             // a piece of it on a pallet, bent, with a label
    NyPart& q = k.part(t);
    crate(q.of(K::Wood), t, -.75f, .75f, 0, .14f, -.6f, .6f, kOak * 1.2f, kNoFoot);
    const Vec3 rust(.26f, .11f, .05f);
    const Vec3 x = normalize(t.r + kUp * (other ? .18f : -.12f) + t.n * .2f), z = normalize(cross(x, kUp)), y = cross(z, x), o = t.at(0, .44f, 0);
    Mesh& m = q.of(K::Metal);
    block(m, o, x * .68f, y * .02f, z * .16f, rust); block(m, o + y * .16f, x * .62f, y * .15f, z * .015f, rust * 1.2f); block(m, o + y * .32f, x * .52f, y * .02f, z * .16f, rust);
    for (int p = 0; p < 6; ++p) ball(m, o + y * .345f + x * (-.42f + .16f * (float)p) + z * .08f, Vec3(.026f, .02f, .026f), rust * .8f, 3, 7);
    panel(q.of(K::Plaster), t, -.12f, .12f, .02f, .12f, .605f, kGold * 1.4f);
    k.solid(t, -.75f, .75f, 0, .85f, -.6f, .6f, Surface::Metal);
}
void warFloor(Storey& k, const Looks& l) {
    const Ring r = ringed(k, l.plain, "Corridor");
    beginRing(k, l, false);
    RoomLook big = l.room; big.f.dress.wall = Vec3(.54f, .52f, .46f); big.f.dress.dado = 0;
    const int room = k.room(k.U0, k.U1, k.V0, r.v0 - kPart, big, "War room");
    const Box3 h = k.box(room);
    k.door(room, 2, k.cu - 7.0f, glazed("BRIDGE CASE", true));
    k.door(room, 2, k.cu + 7.0f, glazed("BRIDGE CASE"));
    // Nine months of paper: along the walls, in islands, on the tables.
    for (int side : { 1, 3 }) { const Face f = k.wall(room, side); cartons(k, f, 1.0f, f.len - 1.0f, 2, 6); }
    const float model = h.v0 + .40f * (h.v1 - h.v0);
    bridgeModel(k, k.at(k.cu, model, kToFront));
    pendant(k.w.h, k.w.h.at(k.cu, k.top - .02f, model), .5f, .34f, Light::Dish, 150);
    for (float s : { -1.0f, 1.0f }) {
        const int n = std::max(2, (int)((.5f * (h.u1 - h.u0) - 6.6f) / 5.0f));
        const float half = .5f * (h.v1 - h.v0) - 2.9f;
        for (int i = 0; i < n; ++i) {
            const float u = k.cu + s * (6.2f + 5.0f * (float)i);
            const Face t = k.at(u, h.v0 + 1.3f + half, kToRight);
            table(k, t, half, .55f, kOak * 1.5f);
            const int per = std::max(2, (int)(half * 2 / 1.25f));
            spotsAround(k, t, half, .55f, per, false, Seat::Shell, i & 1 ? kNavy * 2.4f : kOxblood * 2, i & 1 ? FolkAct::SitType : FolkAct::SitRead, TowerUse::Work, "associate");
            for (int p = 0; p < per; ++p) {
                const float x = half * (2 * ((float)p + .5f) / (float)per - 1);
                papers(k.part(t).of(K::Plaster), t, x, .752f, p & 1 ? .25f : -.25f, 6, (uint32_t)(p * 3 + i));
                if (p % 3 == 1) crate(k.part(t).of(K::Paper), t, x + .25f, x + .6f, .752f, .99f, -.2f, .2f, kPaper * .88f, 0);
            }
            if (i + 1 < n) cartons(k, k.at(u + s * 2.5f, h.v0 + 1.6f, kToBack), -.9f, .9f, 1, 3 + i % 3);
            if (!i) k.act(t, 0, 1.05f, TowerAct::Brief, s < 0 ? "Draft the opening speech" : "Look for the missing page", s < 0 ? 26 : 27, 1.0f);
        }
    }
    timeline(k, k.wall(room, 2), k.x(room, 2, k.cu - 5.8f), k.x(room, 2, k.cu + 5.8f));
    lightLines(k, room, 3.6f, 115, Vec3(1.0f, .92f, .80f));
    int nth = 0;
    for (int w = 1; w < 4; ++w) for (const Bay& c : row(k, r, w, w == 2 ? 7.6f : 5.5f)) {
        const int kind = nth++ % 7, way = across(w);
        static const char* const name[] = { "Exhibits", "Witness rehearsal", "Copying", "Night beds", "Experts", "Strategy", "Archive" };
        const int o = slot(k, r, c, kind == 5 ? l.dark : kind == 4 ? l.room : l.plain, name[kind]);
        k.door(o, way, doorAt(k, r, c), kind == 0 ? steelDoor("EXHIBITS", true) : glazed(name[kind]));
        const Box3 e = k.box(o);
        const Face f = k.wall(o, w);
        if (kind == 0) {
            const float d = std::min(2.6f, .5f * deepOf(k, o, w));
            for (int j = 0; j < 2; ++j) girder(k, shifted(f, f.len * (.27f + .46f * (float)j), d), j != 0);
            const Face x = k.wall(o, (way + 1) & 3);
            if (x.len > 9) rack(k, x, 4.0f, x.len - 1.6f, 2.0f, .45f, 0);
            k.act(f, .5f * f.len, d, TowerAct::Brief, "Compare the two broken plates", 28, 1.2f);
            k.troughs(o, 3.0f, 75);
        } else if (kind == 1) deposition(k, o, l);
        else if (kind == 2) copyRoom(k, o, way);
        else if (kind == 3) {
            const int n = std::max(1, (int)((f.len - .6f) / 2.1f));
            for (int j = 0; j < n; ++j) cot(k, shifted(f, .8f + 2.1f * (float)j), "Sleep an hour under a coat", 20 + j);
            const Face x = k.wall(o, (way + 1) & 3);
            if (x.len > 9) for (int j = 0; j < 2; ++j) cot(k, shifted(x, 4.6f + 2.4f * (float)j), "Sleep an hour under a coat", 23 + j);
            k.troughs(o, 3.4f, 45);
        } else if (kind == 5) meetingRoom(k, o, way, kWalnut * 1.8f, l.cloth * 1.6f, true);
        else if (kind == 6) storeRoom(k, o, way, 0);
        else {
            DeskField q; q.what = "expert"; q.from = 9; q.to = 20; q.most = 8; q.wide = 1.5f;
            deskField(k, e.u0 + 1.0f, e.u1 - 1.0f, e.v0 + (way == 0 ? 1.8f : .8f), e.v1 - (way == 2 ? 1.8f : .8f), way & 1 ? kToRight : kToFront, q);
            k.troughs(o, 3.0f, 80);
        }
    }
    const Inner in = innerRooms(k, r, l.plain, "More boxes", "Pantry");
    if (in.left >= 0) { k.door(in.left, 3, k.cv, glazed("BOXES 200 TO 480")); const Face f = k.wall(in.left, 1); cartons(k, f, .2f, f.len - .2f, 3, 6); k.troughs(in.left, 3.2f, 60); }
    if (in.right >= 0) { k.door(in.right, 1, k.cv, glazed("PANTRY")); kitchenette(k, in.right, 1, kOak * 1.6f); }
    endRing(k, r, false);
}

// --------------------------------------------------- records and the print room ---
// Shelves on rails, shut against one another; a wheel turns and somewhere a way opens.
void movingShelves(Storey& k, float u0, float u1, float v0, float v1, int gap) {
    const float open = 1.15f, len = v1 - v0, mid = .5f * (v0 + v1), a = .5f * len;
    const int n = std::max(gap + 1, (int)((u1 - u0 - open) / .82f));
    const float s = (u1 - u0 - open) / (float)n, h = .5f * s - .015f;
    for (float v : { v0 + .25f, mid, v1 - .25f }) flat(k.w.h, k.w.h.thing(.5f * (u0 + u1), v).of(K::Brushed), u0, u1, v - .03f, v + .03f, k.y + .006f, true, kSteel);
    for (int i = 0; i < n; ++i) {
        const Face f = k.at(u0 + s * ((float)i + .5f) + (i >= gap ? open : 0), mid, kToLeft);            // r runs toward the corridor
        NyPart& q = k.part(f);
        Mesh& m = q.of(K::Metal);
        const float in = f.r.z * k.t.plan.in.z + f.r.x * k.t.plan.in.x > 0 ? 1.0f : -1.0f;               // which end of r is the corridor's
        crate(m, f, -a, a, .04f, .14f, -h, h, kSlate * 1.7f, 0);
        crate(m, f, -a, a, 2.16f, 2.20f, -h, h, kSage * 1.4f, 0);
        for (float e : { -a, a - .03f }) crate(m, f, e, e + .03f, .14f, 2.16f, -h, h, kSage * 1.5f, 0);
        crate(m, f, -a, a, .14f, 2.16f, -.01f, .01f, kSage, kNoEnds);
        if (i == gap - 1 || i == gap) {                         // only what the open way shows is worth filling
            const Face g = i == gap ? f : turnedBack(f);
            for (int b = 0; b < 5; ++b) {
                const float y = .16f + .40f * (float)b;
                crate(m, g, -a + .03f, a - .03f, y + .36f, y + .38f, .02f, h, kSage * 1.3f, 0);
                for (float x = -a + .06f; x < a - .1f;) {
                    const float t = k.g.in(.06f, .12f);
                    if (!k.g.chance(.07f)) crate(q.of(K::Plaster), g, x, x + t - .006f, y, y + .30f, .05f, h - .03f, lerp(kBrief, kSage, k.g.f()) * k.g.in(.8f, 1.2f), kNoFoot);
                    x += t;
                }
            }
        }
        const Vec3 out = f.r * in, c = f.at(in * a, 1.15f, 0);
        rod(m, c, c + out * .06f, .02f, .02f, kSteel, 7);
        for (int e = 0; e < 12; ++e) { const float t = TWO_PI * ((float)e + .5f) / 12.0f; const Vec3 d = f.n * std::sin(t) + kUp * std::cos(t); block(m, c + out * .07f + d * .17f, d * .013f, cross(d, out) * .046f, out * .013f, kBlack * 1.6f); }
        for (int e = 0; e < 3; ++e) { const float t = TWO_PI * (float)e / 3.0f; beam(m, c + out * .07f, c + out * .07f + (f.n * std::sin(t) + kUp * std::cos(t)) * .17f, .010f, kChrome); }
        char no[12];
        std::snprintf(no, sizeof no, "%d", 1 + i);
        const Face end{ f.at(in * a, 0, 0), cross(out, kUp), out, 0 };
        print(q.of(K::Paper), end, -.08f, 1.62f, .14f, no, .006f, kPaper);
    }
    const float w0 = .5f * s * (float)gap, w1 = .5f * s * (float)(n - gap);
    k.solid(k.at(u0 + w0, mid, kToFront), -w0, w0, 0, 2.2f, -a, a, Surface::Metal);
    k.solid(k.at(u1 - w1, mid, kToFront), -w1, w1, 0, 2.2f, -a, a, Surface::Metal);
}
void printer(Storey& k, const Face& f, bool act) {
    NyPart& q = k.part(f);
    Mesh& m = q.of(K::Metal);
    crate(m, f, -1.5f, 1.5f, .08f, .62f, -.45f, .45f, kSage * 1.4f, kNoFoot);
    crate(m, f, -.75f, .35f, .62f, 1.42f, -.42f, .42f, kSage * 1.6f, 0);
    for (int i = 0; i < 3; ++i) { const float x = -.56f + .36f * (float)i, y = 1.16f - .12f * (float)(i & 1); rod(m, f.at(x, y, .42f), f.at(x, y, .47f), .15f, .15f, i == 1 ? kBlack * 1.5f : kChrome, 14); }
    crate(q.of(K::Paper), f, -1.42f, -.85f, .62f, 1.02f, -.30f, .30f, kPaper, 0);
    crate(q.of(K::Paper), f, .55f, 1.12f, .66f, .84f, -.30f, .30f, kPaper * .95f, 0);
    for (float d : { -.33f, .33f }) beam(m, f.at(.35f, 1.0f, d), f.at(1.2f, .74f, d), .02f, kSteel);
    bar(q.glow, f, .1f, .2f, 1.33f, 1.38f, .42f, .43f, kNeonGreen * .6f, 0);
    k.solid(f, -1.5f, 1.5f, 0, 1.4f, -.45f, .45f, Surface::Metal);
    k.spot(f, .75f, .95f, FolkAct::Counter, TowerUse::Work, "printer", true).table = .8f;
    if (act) k.act(f, -.4f, .95f, TowerAct::Press, "Start the firm's printing press", 1, .9f);
}
void bindery(Storey& k, int room, int way) {
    const Box3 e = k.box(room);
    for (int j = 0; j < 2; ++j) {
        const Face t = k.at(midU(e), lerpf(e.v0, e.v1, .34f + .32f * (float)j), kToFront);
        const float hx = std::min(1.7f, .5f * (e.u1 - e.u0) - 1.3f);
        table(k, t, hx, .5f, kOak * 1.5f, .9f);
        NyPart& q = k.part(t);
        for (int p = 0; p < 3; ++p) { const float x = -hx + .2f + .5f * (float)p; crate(q.of(K::Hide), t, x, x + .3f, .90f, .96f + .035f * (float)p, -.2f, .22f, p & 1 ? kOxblood * 1.8f : kBaize * 1.6f, 0); }
        k.spot(t, -.4f, .85f, FolkAct::Counter, TowerUse::Work, "bookbinder", true).table = .9f;
        if (!j) continue;
        crate(q.of(K::Metal), t, hx - .75f, hx - .15f, .9f, .98f, -.35f, .35f, kSlate * 2, 0);
        beam(q.of(K::Brushed), t.at(hx - .12f, .98f, -.3f), t.at(hx - .12f, 1.35f, .35f), .025f, kSteel);
        k.act(t, .5f, .9f, TowerAct::Press, "Pull down the guillotine", 2, .9f);
    }
    const Face a = k.wall(room, (way + 1) & 3);
    rack(k, a, 1.4f, a.len - .3f, 2.0f, .45f, 2);
    k.troughs(room, 3.0f, 80);
}
void willsRoom(Storey& k, int room, int way) {                  // deed boxes, black, a gold plate on each
    const Box3 e = k.box(room);
    for (int side : { 1, 3 }) {
        const Face d = k.wall(room, (way + side) & 3);
        const float x0 = side == 1 ? 1.4f : .3f, x1 = d.len - (side == 1 ? .3f : 1.4f);
        for (int s = 0; s < 5; ++s) for (float p = x0; p < x1 - .5f; p += .56f) {
            NyPart& q = k.part(shifted(d, p));
            const float y = .10f + .38f * (float)s;
            bar(q.of(K::Enamel), d, p + .02f, p + .52f, y, y + .33f, .02f, .44f, kBlack * (1.1f + .2f * (float)((s + (int)(p * 7)) % 3)), 0);
            bar(q.of(K::GoldLeaf), d, p + .15f, p + .39f, y + .13f, y + .20f, .44f, .445f, kGold, 0);
            bar(q.of(K::Metal), d, p, p + .56f, y - .03f, y - .005f, 0, .46f, kSage, 0);
        }
        k.solid(d, x0, x1, 0, 2.0f, 0, .46f, Surface::Metal);
    }
    const Face x = k.wall(room, across(way));
    k.act(x, .5f * x.len, 1.0f, TowerAct::Safe, "Open a deed box that is not yours", 31, .9f);
    const Face t = k.at(midU(e), midV(e), way == 0 ? kToFront : way == 2 ? kToBack : way == 1 ? kToRight : kToLeft);
    desk(k.w, t, 1.5f, Desk::Clerk, false);
    const Face seat = shifted(t, 0, -1.22f);
    deskChair(k.w, seat, kOxblood);
    k.spot(seat, 0, 0, FolkAct::SitRead, TowerUse::Work, "keeper of wills").table = .76f;
    k.troughs(room, 3.2f, 70);
}
void recordsFloor(Storey& k, const Looks& l) {
    const Ring r = ringed(k, l.plain, "Corridor");
    beginRing(k, l, false);
    RoomLook big = l.plain; big.f.ground = Ground::Tiles; big.f.fa = Vec3(.27f, .29f, .27f); big.f.grain = .5f;
    const int room = k.room(k.U0, k.U1, k.V0, r.v0 - kPart, big, "Records");
    const Box3 h = k.box(room);
    k.door(room, 2, k.cu - 7.0f, glazed("RECORDS"));
    k.door(room, 2, k.cu + 7.0f, glazed("RECORDS"));
    const float lo = h.v0 + 1.0f, hi = h.v1 - 4.6f, wing = k.cu - 5.2f - h.u0 - 1.0f, one = .5f * (wing - 1.1f);
    movingShelves(k, h.u0 + 1.0f, h.u0 + 1.0f + one, lo, hi, 4);
    movingShelves(k, h.u0 + 2.1f + one, h.u0 + 1.0f + wing, lo, hi, 7);
    movingShelves(k, h.u1 - 1.0f - wing, h.u1 - 2.1f - one, lo, hi, 3);
    movingShelves(k, h.u1 - 1.0f - one, h.u1 - 1.0f, lo, hi, 6);
    k.act(k.at(h.u0 + 4.0f, hi, kToBack), 0, .8f, TowerAct::Sort, "Turn the wheel and find the file", 20, 1.0f);
    // In the middle the clerks, and the counter over which a file leaves and does not come back.
    const Face c = k.at(k.cu, h.v1 - 2.7f, kToBack);
    counter(k.w.h, c, -4.4f, 4.4f, 1.05f, .6f, K::Wood, kOak * 1.4f, kSlate * 1.8f, 10);
    for (float x : { -3.0f, 0.0f, 3.0f }) { TowerSpot& s = k.spot(c, x, -1.0f, FolkAct::Counter, TowerUse::Work, "records clerk"); s.table = 1.05f; s.from = 7; s.to = 20; }
    k.act(c, 1.5f, .75f, TowerAct::Desk, "Sign out somebody else's file", 11, 1.0f);
    DeskField f; f.what = "records clerk"; f.desk = Desk::Steel; f.from = 7; f.to = 20; f.most = 8;
    deskField(k, k.cu - 3.6f, k.cu + 3.6f, h.v0 + .9f, h.v1 - 5.2f, kToBack, f);
    lightLines(k, room, 3.6f, 105, Vec3(1.0f, .95f, .84f));
    int nth = 0;
    for (int w = 1; w < 4; ++w) for (const Bay& b : row(k, r, w, w == 2 ? 10.5f : 10.0f)) {
        const int kind = nth++ % 5, way = across(w);
        static const char* const name[] = { "Bindery", "Print room", "Post room", "Paper store", "Seals and wills" };
        const int o = slot(k, r, b, l.plain, name[kind]);
        k.door(o, way, doorAt(k, r, b), kind == 4 ? steelDoor("WILLS", true) : steelDoor(name[kind]));
        if (kind == 0) bindery(k, o, way);
        else if (kind == 1) {
            const Face x = k.wall(o, w);
            const int n = std::max(1, (int)((deepOf(k, o, w) - 2.8f) / 2.7f));
            for (int j = 0; j < n; ++j) printer(k, shifted(x, .5f * x.len, 1.7f + 2.7f * (float)j), j == 0);
            const Face s = k.wall(o, (way + 1) & 3), t = k.wall(o, (way + 3) & 3);
            cartons(k, s, 1.0f, s.len - 1.6f, 1, 4);
            if (!onGlass(k, o, way + 3)) rack(k, t, 1.6f, t.len - 1.0f, 2.0f, .45f, 0);
            lightLines(k, o, 3.0f, 100, Vec3(1.0f, .95f, .84f));
        } else if (kind == 2) mailRoom(k, o, way);
        else if (kind == 3) storeRoom(k, o, way, 0);
        else willsRoom(k, o, way);
    }
    const Inner in = innerRooms(k, r, l.plain, "Lockers", "Tea");
    if (in.left >= 0) { k.door(in.left, 3, k.cv, steelDoor("LOCKERS")); lockerRoom(k, in.left, 3, kSage * 1.5f); }
    if (in.right >= 0) { k.door(in.right, 1, k.cv, glazed("TEA")); kitchenette(k, in.right, 1, kSage * 1.4f); }
    endRing(k, r, false);
}

// ---------------------------------------------------------------- night typists ---
void dictation(Storey& k, int room, const Looks& l) {           // boxes one talks to a machine in
    const Face w = k.wall(room, 1);
    const int n = std::max(1, (int)((w.len - 2.0f) / 1.5f));
    for (int i = 0; i < n; ++i) {
        const float x = 1.8f + 1.5f * (float)i;
        NyPart& q = k.part(shifted(w, x));
        for (float d : { -.7f, .7f }) { crate(q.of(K::Plaster), w, x + d - .03f, x + d + .03f, 0, 2.1f, 0, 1.25f, l.cloth * 2.2f, kNoFoot); k.solid(w, x + d - .03f, x + d + .03f, 0, 2.1f, 0, 1.25f); }
        bar(q.of(K::Varnished), w, x - .66f, x + .66f, .71f, .75f, 0, .5f, kWalnut * 2, 0);
        k.solid(w, x - .66f, x + .66f, 0, .75f, 0, .5f);
        bar(q.of(K::Metal), w, x - .15f, x + .15f, .75f, .84f, .1f, .32f, kSlate * 2, 0);
        microphone(k.w, shifted(w, x + .35f, .25f, .75f), .18f);
        const Face c = turnedBack(shifted(w, x, .92f));
        chair(q, c, Seat::Slat, kWalnut * 2);
        TowerSpot& p = k.spot(c, 0, 0, FolkAct::SitTalk, TowerUse::Work, "associate"); p.table = .75f; p.from = 17; p.to = 22;
    }
    k.act(w, 1.8f, 1.45f, TowerAct::Record, "Dictate a letter", 5, .8f);
    k.spots(room, 2.4f, 55);
}
void proofReaders(Storey& k, int room) {                        // one reads aloud, commas and all, the other follows
    const Box3 e = k.box(room);
    const bool u = longU(e);
    const float len = 2 * halfLong(e);
    const int n = std::max(1, (int)((len - 2.2f) / 2.0f));
    for (int j = 0; j < n; ++j) {
        const float t = 1.2f + (len - 2.4f) * ((float)j + .5f) / (float)n;
        const Face d = u ? k.at(e.u0 + t, midV(e), kToRight) : k.at(midU(e), e.v0 + t, kToFront);
        table(k, d, .62f, .40f, kOak * 1.6f);
        deskLamp(k.part(d), d.at(.45f, .75f, 0), d.r, kBottle * 1.8f);
        papers(k.part(d).of(K::Plaster), d, 0, .752f, .1f, 4, (uint32_t)j);
        for (float s : { -1.0f, 1.0f }) {
            const Face q{ d.at(0, 0, s * .78f), d.r * -s, d.n * -s, 0 };
            deskChair(k.w, q, kSlate * 1.5f);
            TowerSpot& p = k.spot(q, 0, 0, s > 0 ? FolkAct::SitRead : FolkAct::SitTalk, TowerUse::Work, "proof reader"); p.table = .75f; p.from = 19; p.to = 4; p.group = 1700 + room * 10 + j;
        }
        if (!j) k.act(d, .3f, 1.25f, TowerAct::Read, "Look for the comma that costs a million", 305, .9f);
    }
    k.troughs(room, 3.4f, 55);
}
void bicycle(Storey& k, const Face& x, float c, const Vec3& paint) {
    NyPart& q = k.part(shifted(x, c));
    Mesh& m = q.of(K::Metal);
    for (float d : { -.5f, .5f }) for (int t = 0; t < 16; ++t) {
        const float a = TWO_PI * (float)t / 16.0f, b = TWO_PI * (float)(t + 1) / 16.0f;
        beam(m, x.at(c + d + .33f * std::sin(a), .34f + .33f * std::cos(a), .22f), x.at(c + d + .33f * std::sin(b), .34f + .33f * std::cos(b), .22f), .014f, kBlack);
    }
    const Vec3 hub = x.at(c - .5f, .34f, .22f), foot = x.at(c - .05f, .30f, .22f), seat = x.at(c - .15f, .82f, .22f), head = x.at(c + .36f, .80f, .22f), fork = x.at(c + .5f, .34f, .22f);
    beam(m, hub, foot, .013f, paint); beam(m, hub, seat, .013f, paint); beam(m, foot, seat, .016f, paint); beam(m, foot, head, .016f, paint); beam(m, seat, head, .016f, paint); beam(m, head, fork, .013f, paint);
    beam(m, head, head + kUp * .16f, .012f, kChrome); beam(m, head + kUp * .16f - x.n * .2f, head + kUp * .16f + x.n * .2f, .012f, kChrome); beam(m, seat, seat + kUp * .1f, .012f, kChrome);
    crate(q.of(K::Moulded), shifted(x, c - .18f, .22f), -.12f, .12f, .90f, .95f, -.06f, .06f, kBlack * 1.5f, 0);
    k.solid(x, c - .85f, c + .85f, 0, 1.0f, .02f, .42f, Surface::Metal);
}
void nightFloor(Storey& k, const Looks& l) {
    const Ring r = ringed(k, l.hall, "Corridor");
    beginRing(k, l, false);
    RoomLook big = l.room; big.f.dress.wall = Vec3(.42f, .46f, .50f); big.ambient = .22f; big.blind = Blind::None; big.muffle = .8f;
    const float a = k.pier(0, r.u0 - .5f), b = k.pier(0, r.u1 + .5f);
    const int room = k.room(a + .5f * kPart, b - .5f * kPart, k.V0, r.v0 - kPart, big, "Typing pool");
    const Box3 h = k.box(room);
    k.door(room, 2, k.cu - 6.0f, glazed("WORD PROCESSING"));
    k.door(room, 2, k.cu + 7.0f, glazed("WORD PROCESSING"));
    DeskField f; f.partitions = true; f.cloth = Vec3(.20f, .26f, .32f); f.what = "typist"; f.from = 18.0f; f.to = 5.0f; f.wide = 1.45f; f.chair = kOxblood * 1.5f;
    deskField(k, h.u0 + 1.4f, h.u1 - 1.4f, h.v0 + .9f, h.v1 - 3.6f, kToBack, f);
    // The desk that hands out the work, and the work, in order of who shouts loudest.
    const Face c = k.at(k.cu, h.v1 - 1.7f, kToBack);
    counter(k.w.h, c, -2.6f, 2.6f, 1.02f, .5f, K::Varnished, kWalnut * 1.8f, kSlate * 1.6f, 6);
    TowerSpot& s = k.spot(c, .5f, -.9f, FolkAct::Counter, TowerUse::Work, "night supervisor"); s.table = 1.02f; s.from = 18; s.to = 6;
    for (int i = 0; i < 12; ++i) { const float x = -2.3f + .28f * (float)i; crate(k.part(c).of(K::Paper), c, x, x + .2f, 1.02f, 1.06f + .03f * (float)(i % 4), -.36f, -.10f, i % 3 ? kPaper : Vec3(.60f, .24f, .18f), 0); }
    k.act(c, -.8f, .75f, TowerAct::Write, "Take a page and type it before the partner calls", 5, 1.0f);
    lightLines(k, room, 3.4f, 100, Vec3(1.0f, .88f, .68f));
    for (int side = 0; side < 2; ++side) {
        const float u0 = side ? b + .5f * kPart : k.U0, u1 = side ? k.U1 : a - .5f * kPart;
        if (u1 - u0 < 2.4f) continue;
        const int o = k.room(u0, u1, k.V0, h.v1, side ? l.room : l.plain, side ? "Dictation" : "Night rest");
        k.door(o, side ? 3 : 1, h.v1 - 1.5f, glazed(side ? "DICTATION" : "REST"));
        if (side) { dictation(k, o, l); continue; }
        const Face w = k.wall(o, 3);
        for (int i = 0; i < 3; ++i) if (1.0f + 2.4f * (float)i < w.len - 3.0f) cot(k, shifted(w, 1.0f + 2.4f * (float)i), "Lie down till the next tape", 25 + i);
        const Face x = k.wall(o, 1);                            // and across from them, clear of the door
        for (int i = 0; i < 2; ++i) if (4.2f + 2.4f * (float)i < x.len - 1.0f) cot(k, shifted(x, 4.2f + 2.4f * (float)i), "Lie down till the next tape", 28 + i);
        k.troughs(o, 3.4f, 45);
    }
    int nth = 0;
    for (int w = 1; w < 4; ++w) for (const Bay& e : row(k, r, w, w == 2 ? 7.6f : 5.5f)) {
        const int kind = nth++ % 6, way = across(w);
        static const char* const name[] = { "Messengers", "Proof readers", "Translators", "Fax and telex", "Night canteen", "Proof readers" };
        const int o = slot(k, r, e, kind == 0 || kind == 4 ? l.plain : l.room, name[kind]);
        k.door(o, way, doorAt(k, r, e), glazed(name[kind]));
        const Box3 q = k.box(o);
        const Face x = k.wall(o, w), y = k.wall(o, (way + 1) & 3);
        if (kind == 1 || kind == 5) proofReaders(k, o);
        else if (kind == 0) {
            bench(k.w, y, 1.6f, std::max(2.8f, y.len - .6f), kOak * 1.3f, true);
            TowerSpot& p = k.spot(y, 2.2f, .30f, FolkAct::SitDoze, TowerUse::Work, "messenger"); p.from = 17; p.to = 3;
            bicycle(k, x, .30f * x.len, kNavy * 4);
            if (x.len > 4.4f) bicycle(k, x, .70f * x.len, kRed);
            k.act(x, .5f * x.len, 1.0f, TowerAct::Sort, "Ride a brief across town tonight", 21, 1.0f);
            k.troughs(o, 3.2f, 60);
        } else if (kind == 4) canteen(k, o, way, false);
        else if (kind == 3) {
            buffet(k.w, shifted(x, 0, .7f), .3f, x.len - .3f, .78f, .66f, K::Brushed, kSteel * .7f, kPaper * .8f, 4);
            for (float p = .9f; p < x.len - .7f; p += 1.1f) {
                NyPart& t = k.part(shifted(x, p));
                bar(t.of(K::Plaster), x, p - .28f, p + .28f, .78f, .98f, .12f, .58f, Vec3(.46f, .46f, .42f), 0);
                crate(t.of(K::Paper), x, p - .12f, p + .12f, .98f, 1.12f, .2f, .22f, kPaper, 0);
                bar(t.glow, x, p + .16f, p + .22f, .9f, .92f, .58f, .585f, kNeonGreen * .7f, 0);
            }
            TowerSpot& p = k.spot(x, .4f * x.len, 1.0f, FolkAct::Counter, TowerUse::Work, "telex operator", true); p.table = .78f; p.from = 20; p.to = 6;
            k.act(x, .62f * x.len, 1.05f, TowerAct::Computer, "Read what is coming in from abroad", 931, .8f);
            k.troughs(o, 3.0f, 65);
        } else {
            DeskField t; t.what = "translator"; t.from = 17; t.to = 1; t.most = 8; t.wide = 1.5f;
            deskField(k, q.u0 + 1.2f, q.u1 - 1.2f, q.v0 + (way == 0 ? 1.8f : 1.0f), q.v1 - (way == 2 ? 1.8f : 1.0f), way & 1 ? kToRight : kToFront, t);
            k.troughs(o, 3.0f, 65);
        }
    }
    const Inner in = innerRooms(k, r, l.plain, "Copies", "Coffee");
    if (in.left >= 0) { k.door(in.left, 3, k.cv, glazed("COPIES")); copyRoom(k, in.left, 3); }
    if (in.right >= 0) { k.door(in.right, 1, k.cv, glazed("COFFEE")); kitchenette(k, in.right, 1, kOxblood * 2); }
    endRing(k, r, false);
}

// --------------------------------------------------------- under the roof ---
void partnersRoom(Storey& k, int room) {                        // a round table, so nobody sits at the head of it
    const Box3 h = k.box(room);
    const Face t = k.at(k.cu, h.v0 + .46f * (h.v1 - h.v0), kToFront);
    NyPart& q = k.part(t);
    lathe(q.of(K::Varnished), t.o, { { 2.15f, .69f }, { 2.2f, .72f }, { 2.17f, .755f }, { 0, .755f } }, kWalnut * 2, 32);
    lathe(q.of(K::Varnished), t.o, { { 1.2f, 0 }, { 1.2f, .10f }, { .8f, .16f }, { .8f, .70f } }, kWalnut * 1.4f, 24);
    shrub(k.w, t.at(0, .75f, 0), .42f, .20f, kBrass, Vec3(.56f, .20f, .18f));
    k.solid(t, -1.5f, 1.5f, 0, .76f, -1.5f, 1.5f); k.solid(t, -2.05f, 2.05f, 0, .76f, -.8f, .8f); k.solid(t, -.8f, .8f, 0, .76f, -2.05f, 2.05f);
    for (int i = 0; i < 12; ++i) {
        const float g = TWO_PI * ((float)i + .5f) / 12.0f;
        const Vec3 in = (t.r * std::sin(g) + t.n * std::cos(g)) * -1.0f;
        const Face c{ t.o - in * 2.62f, cross(in, kUp), in, 0 };
        chair(k.part(c), c, Seat::Club, kOxblood * 1.5f);
        TowerSpot& p = k.spot(c, 0, 0, FolkAct::SitTalk, TowerUse::Meet, "senior partner"); p.table = .75f; p.group = 1900;
        crate(q.of(K::Paper), { t.o - in * 1.85f, c.r, c.n, 0 }, -.18f, .18f, .757f, .762f, -.13f, .13f, kPaper, 0);
    }
    pendant(k.w.h, t.o + kUp * (k.top - k.y - .03f), .45f, .8f, Light::Rings, 210);
    k.act(t, 0, 3.25f, TowerAct::Brief, "Vote on who becomes a partner", 29, 1.1f);
    for (int side : { 1, 3 }) {
        const Face f = k.wall(room, side);
        const float x0 = side == 1 ? 2.6f : .3f, x1 = f.len - (side == 1 ? .3f : 2.6f);
        books(k.w.h, f, x0, x1, 0, 6, .38f, .045f, kWalnut * 1.7f);
        k.solid(f, x0, x1, 0, 2.4f, 0, .36f);
        const Face s = shifted(f, .5f * f.len, 1.3f);
        chair(k.part(s), s, Seat::Club, kOxblood * 1.4f); k.spot(s, 0, 0, FolkAct::SitBook, TowerUse::Chat, "senior partner");
        const Vec3 p = k.t.inPlan(s.o);
        k.lamp(p.x, 2.5f, p.z, 70, 8);
    }
    const Face w = k.wall(room, 2);
    painting(k.w.h, w, k.x(room, 2, k.cu + 3.0f), 1.15f, 2.0f, 1.2f, Picture::Portrait, kGold);
    k.act(w, k.x(room, 2, k.cu + 3.0f), .9f, TowerAct::Safe, "Open the panel behind the founders", 33, .9f);
}
void longClock(Storey& k, const Face& f, float x) {
    clockOn(k.w, f, x, 1.95f, .22f);
    NyPart& q = k.part(shifted(f, x));
    crate(q.of(K::Varnished), f, x - .24f, x + .24f, 0, 1.68f, .02f, .30f, kWalnut * 1.6f, kNoFoot);
    rod(q.of(K::Bronze), f.at(x, .55f, .31f), f.at(x, .55f, .33f), .09f, .09f, kBrass, 14); beam(q.of(K::Bronze), f.at(x, .6f, .315f), f.at(x, 1.4f, .315f), .008f, kBrass);
    k.solid(f, x - .24f, x + .24f, 0, 2.2f, 0, .32f);
    k.act(f, x, .95f, TowerAct::Read, "Read the brass plate on the founder's clock", 307, .9f);
}
void seniorFloor(Storey& k, const Looks& l) {
    RoomLook hall = l.dark; hall.blind = Blind::None; hall.zone = TowerZone::Private;
    const Ring r = ringed(k, hall, "Long gallery");
    beginRing(k, l, true);
    RoomLook rich = l.dark; rich.zone = TowerZone::Private;
    const float a = k.pier(0, k.cu - 9.0f), b = k.pier(0, k.cu + 9.0f);
    const int room = k.room(a + .5f * kPart, b - .5f * kPart, k.V0, r.v0 - kPart, rich, "Partners' room");
    k.door(room, 2, k.cu - 5.0f, woodDoor("PARTNERS", true, 1.4f));
    partnersRoom(k, room);
    int nth = 0, who = 0;
    for (int w = 0; w < 4; ++w) for (const Bay& c : corliss::beside(k, r, w, w & 1 ? 11.0f : 8.6f, a, b)) {
        const int kind = nth++, way = across(w);
        if (kind == 2) {                                        // as he left it
            const int o = slot(k, r, c, rich, "Founder's room");
            k.door(o, way, doorAt(k, r, c), woodDoor("MR QUARRIER"));
            partnerOffice(k, o, w, way, l, "guide");
            longClock(k, k.wall(o, way), k.x(o, way, doorAt(k, r, c) + (way & 1 ? 1.4f : 1.8f)));
            continue;
        }
        if (kind == 5) {
            const int o = slot(k, r, c, rich, "Partners' dining room");
            k.door(o, way, doorAt(k, r, c), woodDoor("DINING ROOM", false, 1.3f));
            const Box3 e = k.box(o);
            const Face d = k.at(midU(e), midV(e), longU(e) ? kToFront : kToRight);
            const float hx = clampf(halfLong(e) - 2.1f, 1.0f, 3.2f);
            table(k, d, hx, .62f, kWalnut * 2.1f);
            spotsAround(k, d, hx, .62f, std::max(2, (int)(hx * 2 / .8f)), true, Seat::Slat, kWalnut * 2, FolkAct::SitEat, TowerUse::Lunch, "senior partner");
            for (float x = -hx + .4f; x < hx - .2f; x += .8f) for (float s : { -.38f, .38f }) { plateAt(k.part(d).of(K::Plaster), d.at(x, .752f, s), .13f, Vec3(.48f, .26f, .08f)); glassAt(k.part(d).of(K::Metal), d.at(x + .2f, .752f, .6f * s), .14f, Vec3(.32f, .03f, .04f)); }
            for (int side : { 1, 3 }) corliss::hang(k, o, way + side, 1.2f, 1.5f, .95f, side == 1 ? Picture::Hills : Picture::Harbour, kGold);
            pendant(k.w.h, k.w.h.at(midU(e), k.top - .03f, midV(e)), .45f, .5f, Light::Tiers, 180);
            continue;
        }
        const Suite s = suite(k, r, c, rich, rich, "Antechamber", 6.6f, 20.0f, woodDoor(kPartners[who++ % kPartnerCount]), woodDoor("PRIVATE", k.g.chance(.3f)));
        if (s.inner.empty()) { partnerOffice(k, s.outer, w, way, l, "senior partner"); continue; }
        secretaries(k, s.outer, way, 1);
        for (int o : s.inner) partnerOffice(k, o, w, way, l, "senior partner");
    }
    const Inner in = innerRooms(k, r, rich, "Bar", "Dressing room");
    if (in.left >= 0) {
        k.door(in.left, 3, k.cv, woodDoor("BAR"));
        const Face f = k.wall(in.left, 1);
        BarLook q; q.stools = 4; q.taps = 0; q.body = kWalnut * 1.8f; q.top = kMarble * .4f; q.seat = kOxblood * 1.7f;
        barCounter(k.w, shifted(f, 0, 2.0f), .4f, f.len - 1.4f, q, "barman");
        TowerSpot& p = k.spot(f, .45f * f.len, .95f, FolkAct::Counter, TowerUse::Work, "barman"); p.table = 1.08f; p.from = 16; p.to = 23;
        k.act(f, .45f * f.len, 2.95f, TowerAct::Vend, "Have what won cases are drunk with", 11, 1.1f);
        k.spots(in.left, 2.4f, 60);
    }
    if (in.right >= 0) {
        k.door(in.right, 1, k.cv, woodDoor("DRESSING ROOM"));
        const Face f = k.wall(in.right, 3), g = k.wall(in.right, 0);
        rail(k.w, shifted(f, 0, .5f), .5f, f.len - .6f, 12, 21);
        mirrorOn(k.w, g, .5f * g.len - .7f, .5f * g.len + .7f, .2f, 2.2f, kGold);
        shoeStand(k, k.wall(in.right, 2), .5f * g.len);
        k.spots(in.right, 2.4f, 60);
    }
    endRing(k, r, true);
}

// ---------------------------------------------------------------- the plan ---
void plansOf(const TowerAt&, std::vector<TowerStoreyPlan>& all) {
    const int last = (int)all.size() - 2;
    struct Way { int use; const char* tenant; TowerZone zone; };
    static const Way low[] = {
        { Reception, "RECEPTION", TowerZone::Visitors }, { Conference, "CONFERENCE CENTRE", TowerZone::Visitors }, { Library, "THE LIBRARY", TowerZone::Staff }, { Practice, "TRIALS", TowerZone::Visitors }, { Refectory, "REFECTORY", TowerZone::Visitors },
        { Records, "RECORDS AND PRINTING", TowerZone::Staff }, { WarRoom, "THE BRIDGE CASE", TowerZone::Private }, { Court, "PRACTICE COURT", TowerZone::Visitors }, { Night, "NIGHT TYPING", TowerZone::Staff }, { Practice, "CONTRACTS", TowerZone::Visitors },
        { Plant, "PLANT  NO ENTRY", TowerZone::Staff }, { Practice, "BANKRUPTCIES", TowerZone::Visitors } };
    static const Way high[] = {
        { Doctors, "CONSULTING ROOMS", TowerZone::Visitors }, { Practice, "WILLS AND ESTATES", TowerZone::Visitors }, { Consulate, "CONSULATE OF VALDORRA", TowerZone::Visitors }, { Practice, "PATENTS", TowerZone::Visitors }, { Court, "ARBITRATION", TowerZone::Visitors },
        { Practice, "TAX", TowerZone::Visitors }, { Night, "TRANSLATIONS", TowerZone::Staff }, { Practice, "SHIPPING", TowerZone::Visitors }, { Plant, "PLANT  NO ENTRY", TowerZone::Staff }, { Practice, "MERGERS", TowerZone::Visitors },
        { Doctors, "MORE CONSULTING ROOMS", TowerZone::Visitors }, { Practice, "FAMILIES", TowerZone::Visitors }, { Library, "FOREIGN LAW", TowerZone::Staff }, { Records, "OLD RECORDS", TowerZone::Staff }, { Conference, "SMALL CONFERENCES", TowerZone::Visitors }, { Practice, "PARTNERS", TowerZone::Visitors } };
    int nl = 0, nh = 0;
    for (int i = 1; i <= last; ++i) {
        TowerStoreyPlan& p = all[(size_t)i];
        const Way& w = p.body == 0 ? low[nl++ % (int)(sizeof low / sizeof low[0])] : high[nh++ % (int)(sizeof high / sizeof high[0])];
        p.use = i == last ? (int)Senior : w.use;
        p.zone = i == last ? TowerZone::Private : w.zone;
        std::snprintf(p.tenant, sizeof p.tenant, "%s", i == last ? "QUARRIER  PELL  STURGESS" : w.tenant);
    }
}
void floorOf(Storey& k) {
    const Looks l = looks(k);
    switch (k.plan.use) {
    case Reception:  receptionFloor(k, l); break;
    case Conference: conferenceFloor(k, l); break;
    case Library:    libraryFloor(k, l); break;
    case Court:      courtFloor(k, l); break;
    case WarRoom:    warFloor(k, l); break;
    case Records:    recordsFloor(k, l); break;
    case Night:      nightFloor(k, l); break;
    case Refectory:  refectoryFloor(k, l); break;
    case Doctors:    doctorsFloor(k, l); break;
    case Consulate:  consulateFloor(k, l); break;
    case Plant:      corliss::plantStorey(k, corliss::looks(k)); break;
    case Senior:     seniorFloor(k, l); break;
    default:         practiceFloor(k, l); break;
    }
}

// ---------------------------------------------------------------- the lobby ---
void nameWall(Storey& k, const Face& f, float x0, float x1) {
    NyPart& q = k.part(shifted(f, .5f * (x0 + x1)));
    bar(q.of(K::Stone), f, x0, x1, .25f, 3.05f, 0, .10f, kBlack * 1.5f, 0);
    written(q.of(K::GoldLeaf), f, .5f * (x0 + x1), 2.72f, .19f, x1 - x0 - .4f, "QUARRIER  PELL  AND  STURGESS", .108f, kGold * 1.5f);
    // Everybody who was ever a partner; those who left in disgrace have been polished away.
    const int cols = std::max(2, (int)((x1 - x0) / 1.35f)), rows = 17;
    for (int c = 0; c < cols; ++c) for (int r = 0; r < rows; ++r) {
        if (k.g.chance(.05f)) continue;
        const float x = x0 + .25f + (x1 - x0 - .3f) * (float)c / (float)cols;
        print(q.of(K::GoldLeaf), f, x, 2.48f - .13f * (float)r, .062f, kPartners[(c * rows + r * 5 + 3) % kPartnerCount], .106f, kGold * (r + c * rows < cols * rows * 2 / 3 ? 1.0f : 1.5f));
    }
    k.act(f, .5f * (x0 + x1), 1.1f, TowerAct::Read, "Read the wall of names", 308, 1.4f);
    k.spot(f, .3f * x0 + .7f * x1, 1.5f, FolkAct::Gaze, TowerUse::Gaze, "visitor", true);
}
void justice(Storey& k, const Face& f) {                        // taller than anybody, her blindfold slipped a little
    NyPart& q = k.part(f);
    crate(q.of(K::RedGranite), f, -.62f, .62f, 0, .72f, -.62f, .62f, Vec3(.24f, .085f, .065f) * .6f, kNoFoot);
    crate(q.of(K::Marble), f, -.70f, .70f, .72f, .80f, -.70f, .70f, kMarble * .9f, 0);
    figure(q.of(K::Bronze), f.at(0, .80f, 0), 2.35f, f.n, kBronze * 2.2f, .75f);
    k.solid(f, -.66f, .66f, 0, 2.9f, -.66f, .66f, Surface::Stone);
    k.act(f, 0, 1.25f, TowerAct::Read, "Read what Justice stands on", 309, 1.1f);
    k.spot(f, 1.0f, 1.5f, FolkAct::Gaze, TowerUse::Gaze, "visitor", true);
    written(q.of(K::GoldLeaf), f, 0, .34f, .085f, 1.1f, "HEAR BOTH", .624f, kGold);
}
void stationer(Storey& k, int room) {                           // seals, ribbon, ruled paper, wills by the dozen
    const Face f = k.wall(room, 3);
    const Box3 x = k.box(room);
    const float a = f.len - 13.0f, e = f.len - 1.5f;
    counter(k.w.h, shifted(f, 0, 1.9f), a, e, 1.0f, .55f, K::Varnished, kWalnut * 1.8f, kBaize * 1.6f, 9);
    stock(k.w.h, f, a, e, .4f, 5, .40f, .32f, Goods::Papers, kWalnut * 1.6f);
    TowerSpot& q = k.spot(f, .5f * (a + e), .85f, FolkAct::Counter, TowerUse::Work, "stationer"); q.from = 8; q.to = 18; q.table = 1.0f;
    k.act(f, .5f * (a + e), 2.65f, TowerAct::Vend, "Buy a form for a last will", 12, 1.2f);
    racks(k, x.u0 + 4.4f, x.u1 - 1.6f, x.v0 + 7.0f, x.v1 - 2.6f, false, 2);
    for (float v : { x.v0 + 3.5f, x.v0 + 5.4f }) {
        const Face t = k.at(midU(x) + 1.5f, v, kToFront);
        table(k, t, 1.6f, .42f, kOak * 1.5f, .88f);
        for (int i = 0; i < 6; ++i) { const float p = -1.45f + .5f * (float)i; crate(k.part(t).of(K::Plaster), t, p, p + .35f, .88f, .92f + .03f * (float)(i % 3), -.25f, .22f, i % 3 == 1 ? kOxblood * 1.8f : kPaper, 0); }
    }
    for (float v = x.v0 + 2.5f; v < x.v1 - 1; v += 5.0f) for (float u : { .28f, .74f }) globe(k.w, lerpf(x.u0, x.u1, u), x.y1, v, .18f, 105, .5f);
}
void florist(Storey& k, int room) {
    const Face f = k.wall(room, 1);
    const Box3 x = k.box(room);
    stock(k.w.h, f, 5.0f, f.len - 1.5f, .2f, 3, .55f, .45f, Goods::Flowers, kOak * 1.3f);
    const Face c = k.at(x.u1 - 2.6f, x.v0 + 8.6f, kToLeft);
    counter(k.w.h, c, -1.6f, 1.6f, .98f, .7f, K::Wood, kOak * 1.5f, kSteel, 4);
    TowerSpot& q = k.spot(c, 0, -1.15f, FolkAct::Counter, TowerUse::Work, "florist"); q.from = 7.5f; q.to = 19; q.table = .98f;
    k.act(c, 0, .75f, TowerAct::Vend, "Buy flowers for a widow", 13, 1.1f);
    static const Vec3 petal[6] = { { .62f, .10f, .08f }, { .66f, .60f, .54f }, { .66f, .44f, .06f }, { .56f, .20f, .40f }, { .30f, .18f, .50f }, { .68f, .34f, .30f } };
    for (int i = 0; i < 4; ++i) for (int j = 0; j < 3; ++j) {
        const float u = x.u0 + 2.4f + 2.6f * (float)i, v = x.v0 + 7.4f + 3.6f * (float)j;
        if (u > x.u1 - 4.6f || v > x.v1 - 2.0f) continue;
        const Face t = k.at(u, v, kToFront);
        NyPart& p = k.part(t);
        for (int s = 0; s < 2; ++s) { const float a = .8f - .3f * (float)s; crate(p.of(K::Wood), t, -a, a, .30f * (float)s, .30f * (float)(s + 1), -.7f * a, .7f * a, kOak * (1.2f + .2f * (float)s), kNoFoot); }
        k.solid(t, -.8f, .8f, 0, .6f, -.56f, .56f);
        for (int b = 0; b < 5; ++b) {
            const float bx = -.62f + .31f * (float)b, y = b == 0 || b == 4 ? .30f : .60f;
            lathe(p.of(K::Brushed), t.at(bx, y, 0), { { .09f, 0 }, { .12f, .22f }, { .11f, .22f }, { 0, .18f } }, kSteel * .9f, 9);
            for (int s = 0; s < 7; ++s) { const float a = TWO_PI * (float)s / 7.0f, e = s ? .10f : 0; blob(p.of(K::Plaster), t.at(bx + e * std::sin(a), y + .38f + .05f * (float)(s % 3), e * std::cos(a)), t.r * .05f, kUp * .045f, t.n * .05f, petal[(i * 2 + j + b) % 6], 4, 6); }
            blob(p.of(K::Plaster), t.at(bx, y + .28f, 0), t.r * .11f, kUp * .09f, t.n * .11f, Vec3(.07f, .20f, .06f), 4, 7);
        }
        if (!i && !j) k.act(t, 0, 1.1f, TowerAct::Water, "Water the lilies", 6, 1.0f);
    }
    for (float v = x.v0 + 2.5f; v < x.v1 - 1; v += 5.0f) for (float u : { .28f, .74f }) globe(k.w, lerpf(x.u0, x.u1, u), x.y1, v, .18f, 110, .5f);
}
void groundOf(Storey& k) {
    const Looks l = looks(k);
    GroundLook g;
    g.lobby = look(kMarble * .95f, Ground::Checks, kMarble * .85f, Vec3(.17f, .06f, .045f), TowerZone::Public);
    g.lobby.f.dress.skin = K::Stone; g.lobby.f.grain = .9f; g.lobby.ambient = .38f; g.lobby.muffle = .45f; g.lobby.f.dress.crown = .2f; g.lobby.f.dress.crownOut = .15f;
    g.hall = l.plain; g.back = l.plain;
    g.left = "Law stationer"; g.right = "Flower shop";
    g.leftLook = look(Vec3(.50f, .42f, .30f), Ground::Boards, kOak * 1.2f, kOak * .9f, TowerZone::Public); g.leftLook.f.grain = .15f;
    g.rightLook = look(Vec3(.52f, .57f, .48f), Ground::Tiles, Vec3(.40f, .38f, .34f), kConcrete, TowerZone::Public); g.rightLook.f.grain = .5f;
    g.metal = kBrass * 1.1f;
    const GroundPlan p = groundFloor(k, g, { "Guards", "Post room", "Couriers", "Porters", "Switchboard" });
    Storey::Services s = washrooms(k, l.tiled, g.lobby, l.stair);
    s.look.zone = TowerZone::Public; s.metal = kBrass * 1.2f; s.art = true;
    k.core(s);
    const Box3 b = k.box(p.lobby);
    const float names = k.x(p.lobby, 3, b.v0 + 10.4f);
    nameWall(k, k.wall(p.lobby, 3), names - 4.6f, names + 4.6f);
    guardDesk(k, k.at(k.cu + 5.6f, k.core0 - 3.6f, kToFront), 3.6f, kWalnut * 1.7f, kMarble * .5f, "porter");
    directory(k, k.wall(p.lobby, 2), k.x(p.lobby, 2, k.cu - 4.95f), kBrass * 1.2f);
    alarmPoint(k, k.wall(p.lobby, 2), k.x(p.lobby, 2, k.cu + 9.6f));
    turnstiles(k, k.cu - 4.6f, k.cu - .2f, k.core0 - 1.7f, kBrass);
    justice(k, k.at(k.cu - 6.4f, b.v0 + 8.2f, kToFront));
    for (float u : { 1.0f, 7.0f }) { const Face c = k.at(k.cu + u, b.v0 + 7.0f, kToFront); bench(k.w, shifted(c, 0, -.25f), -1.1f, 1.1f, kWalnut * 1.6f, false); k.spot(c, .4f, .05f, FolkAct::SitPaper, TowerUse::Wait, "visitor"); k.spot(c, -.5f, .05f, FolkAct::SitPhone, TowerUse::Wait, "visitor"); }
    for (float u : { -8.5f, 0.0f, 8.5f }) for (float v : { .3f, .72f }) pendant(k.w.h, k.w.h.at(k.cu + u, b.y1 - .05f, lerpf(b.v0, b.v1, v)), .50f, .36f, Light::Lantern, 170);
    if (p.left >= 0) stationer(k, p.left);
    if (p.right >= 0) florist(k, p.right);
    guardRoom(k, p.back[0], 0);
    mailRoom(k, p.back[1], 0);
    {
        const int o = p.back[2];
        const Face f = k.wall(o, 2), w = k.wall(o, 1);
        cartons(k, f, .4f, f.len - .4f, 2, 5);
        bench(k.w, w, 3.0f, 6.5f, kOak * 1.3f, true);
        TowerSpot& q = k.spot(w, 5.0f, .30f, FolkAct::SitPaper, TowerUse::Work, "courier"); q.from = 8; q.to = 19;
        trolley(k.w, k.at(midU(k.box(o)), midV(k.box(o)), kToFront), kSteel, 2);
        k.act(f, .5f * f.len, 1.3f, TowerAct::Sort, "Carry the boxes up to the war room", 22, 1.1f);
        k.troughs(o, 3.0f, 70);
    }
    lockerRoom(k, p.back[3], 0, kOxblood * 1.8f);
    switchRoom(k, p.back[4], 0);
    if (p.dock >= 0) loadingDock(k, p.dock);
}
}

const KindRule kLawFirm = { quarrier::plansOf, quarrier::groundOf, quarrier::floorOf };

} } // namespace pm::nytower
