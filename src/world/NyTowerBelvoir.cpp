// NyTowerBelvoir.cpp - THE BELVOIR: a few people with a great deal of room. Three flats a
// storey below, two above them, one from the twentieth up, and at the top a flat whose
// corner is a garden under glass. Each is somebody's: see Owner.
#include "NyTowerBelvoir.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm { namespace nytower { namespace homes {
using namespace nymesh;
using namespace towercore;

namespace {
enum Use { Club = 1, Three, Pair, Whole, Works, Penthouse };

void plansOf(const TowerAt&, std::vector<TowerStoreyPlan>& all) {
    const int last = (int)all.size() - 2;
    for (int i = 1; i <= last; ++i) {
        TowerStoreyPlan& p = all[(size_t)i];
        p.zone = TowerZone::Private;
        p.use = i == 1 ? Club : i == last ? Penthouse : i == 17 ? Works : p.body == all[1].body ? Three : i < 20 ? Pair : Whole;
        if (p.use == Club) std::snprintf(p.tenant, sizeof p.tenant, "RESIDENTS' CLUB");
        else if (p.use == Three) std::snprintf(p.tenant, sizeof p.tenant, "RESIDENCES %dA %dB %dC", i + 1, i + 1, i + 1);
        else if (p.use == Pair) std::snprintf(p.tenant, sizeof p.tenant, "RESIDENCES %d EAST %d WEST", i + 1, i + 1);
        else if (p.use == Works) std::snprintf(p.tenant, sizeof p.tenant, "RESIDENCE %d  BEING REBUILT", i + 1);
        else if (p.use == Penthouse) std::snprintf(p.tenant, sizeof p.tenant, "THE PENTHOUSE");
        else std::snprintf(p.tenant, sizeof p.tenant, "RESIDENCE %d", i + 1);
    }
}

// ------------------------------------------------------------------- owners ---
Taste tasteOf(Owner who) {
    struct Way { Vec3 wall, carpet, cloth, cloth2, field, border, drapes; Ground ground; Picture picture; };
    static const Way ways[(size_t)Owner::Count] = {
        { { .34f, .12f, .10f }, { .20f, .10f, .07f }, { .14f, .10f, .08f }, { .30f, .20f, .10f }, { .26f, .05f, .04f }, { .42f, .30f, .12f }, { .24f, .06f, .05f }, Ground::Boards, Picture::Portrait },
        { { .58f, .46f, .44f }, { .46f, .34f, .32f }, { .44f, .22f, .24f }, { .40f, .36f, .24f }, { .40f, .18f, .20f }, { .58f, .50f, .38f }, { .50f, .28f, .28f }, Ground::Carpet, Picture::Harbour },
        { { .20f, .26f, .20f }, { .10f, .16f, .11f }, { .16f, .05f, .03f }, { .12f, .08f, .05f }, { .08f, .14f, .09f }, { .40f, .30f, .12f }, { .10f, .16f, .10f }, Ground::Boards, Picture::Chart },
        { { .60f, .58f, .54f }, { .30f, .30f, .32f }, { .09f, .09f, .10f }, { .52f, .50f, .46f }, { .10f, .10f, .12f }, { .56f, .54f, .50f }, { .62f, .60f, .56f }, Ground::Boards, Picture::Bars },
        { { .56f, .56f, .60f }, { .40f, .40f, .44f }, { .40f, .42f, .50f }, { .50f, .46f, .40f }, { .30f, .32f, .40f }, { .54f, .54f, .56f }, { .46f, .48f, .54f }, Ground::Carpet, Picture::Hills },
        { { .66f, .65f, .62f }, { .40f, .32f, .22f }, { .46f, .20f, .06f }, { .10f, .22f, .34f }, { .50f, .36f, .10f }, { .12f, .12f, .14f }, { .60f, .58f, .52f }, Ground::Boards, Picture::Strokes },
        { { .44f, .36f, .22f }, { .26f, .18f, .10f }, { .20f, .13f, .06f }, { .30f, .24f, .12f }, { .30f, .10f, .05f }, { .20f, .14f, .08f }, { .32f, .22f, .10f }, Ground::Boards, Picture::Fields },
        { { .50f, .56f, .58f }, { .22f, .28f, .34f }, { .14f, .20f, .28f }, { .44f, .30f, .16f }, { .10f, .18f, .28f }, { .50f, .46f, .36f }, { .20f, .28f, .36f }, Ground::Carpet, Picture::Discs },
    };
    const Way& w = ways[(size_t)who];
    Taste t;
    t.fine = true;
    t.room = look(w.wall, w.ground, w.ground == Ground::Carpet ? w.carpet : kOak * 1.05f, w.ground == Ground::Carpet ? w.carpet * .9f : kWalnut * 1.8f, TowerZone::Private);
    t.room.f.grain = w.ground == Ground::Carpet ? .8f : .12f;
    t.room.f.dress.crown = .16f; t.room.f.dress.crownOut = .12f; t.room.f.dress.skirt = .18f;
    t.room.f.dress.dado = who == Owner::Banker || who == Owner::Collector ? 1.15f : who == Owner::Painter || who == Owner::Pianist ? 0.0f : .85f;
    t.room.f.dress.dadoCol = who == Owner::Banker || who == Owner::Collector || who == Owner::Explorer ? kWalnut * 1.5f : kWhitewash;
    t.room.blind = who == Owner::Painter ? Blind::None : Blind::Drapes; t.room.cloth = w.drapes; t.room.frame = kBronze * 1.4f; t.room.muffle = .85f;
    t.hall = t.room;
    t.hall.f.ground = Ground::Checks; t.hall.f.fa = kMarble * .95f; t.hall.f.fb = who == Owner::Widow ? Vec3(.40f, .22f, .20f) : kBlack * 1.6f; t.hall.f.grain = .5f;
    t.wet = look(kCream, Ground::Checks, kTileWhite * .9f, kSlate * 2.2f, TowerZone::Private); t.wet.f.grain = .4f; t.wet.blind = Blind::Roller; t.wet.cloth = kLinen; t.wet.frame = kWhitewash;
    t.bath = look(kMarble * .95f, Ground::Tiles, kMarble * .9f, kMarble * .75f, TowerZone::Private); t.bath.f.grain = .4f;
    t.bath.f.dress.dado = 1.5f; t.bath.f.dress.dadoSkin = K::Stone; t.bath.f.dress.dadoCol = (int)who & 1 ? Vec3(.30f, .40f, .36f) : Vec3(.50f, .36f, .32f);
    t.bath.blind = Blind::Net; t.bath.cloth = kLinen; t.bath.frame = kWhitewash;
    t.wood = who == Owner::Pianist ? kBlack * 1.4f : who == Owner::Painter || who == Owner::Doctor ? kOak * 1.2f : kWalnut * 1.4f;
    t.cloth = w.cloth; t.cloth2 = w.cloth2; t.field = w.field; t.border = w.border; t.blanket = w.cloth2 * 1.2f; t.picture = w.picture; t.doors = kWhitewash;
    t.chairs = who == Owner::Pianist || who == Owner::Painter ? Seat::Shell : Seat::Slat;
    t.books = who == Owner::Explorer || who == Owner::Banker ? 2 : 1;
    if (who == Owner::Away) t.room.blind = Blind::Paper;
    return t;
}
People peopleOf(Storey& k, Owner who) {
    People p;
    p.up = k.g.in(7.2f, 8.6f); p.away = 10; p.home = 17; p.supper = k.g.in(19.4f, 20.4f); p.bed = k.g.in(23.0f, 24.2f); p.stays = true;
    p.cook = "cook"; p.guest = k.g.chance(.3f) ? "guest" : nullptr;
    switch (who) {
    case Owner::Collector: p.a = "collector"; break;
    case Owner::Widow:     p.a = "widow"; p.supper = 18.5f; p.bed = 21.8f; break;
    case Owner::Banker:    p.a = "banker"; p.b = "banker's wife"; p.up = 6.4f; p.away = 7.8f; p.home = 18; break;
    case Owner::Pianist:   p.a = "pianist"; p.up = 9.5f; p.bed = 25.5f; break;
    case Owner::Painter:   p.a = "painter"; p.b = "painter's husband"; p.up = 8.8f; break;
    case Owner::Explorer:  p.a = "colonel"; p.up = 5.5f; p.bed = 22.0f; break;
    case Owner::Doctor:    p.a = "doctor"; p.b = "doctor's wife"; p.children = 2; p.up = 6.6f; p.away = 7.6f; p.home = 17.6f; p.supper = 18.8f; break;
    default: break;
    }
    return p;
}
const char* roomOf(Owner who) {
    static const char* const all[(size_t)Owner::Count] = { "Gallery", "Card room", "Library", "Music room", "Music room", "Studio", "Map room", "Library" };
    return all[(size_t)who];
}

// ------------------------------------------------------------ the divisions ---
struct Lines { float D, T, XE, zb, zh, zq, h; };                    // see Frame; zb, zh, zq: piers of the end wall near the corridors' sides
Lines linesOf(const Frame& f) {
    Lines l{};
    l.h = .5f * kPart; l.D = f.deep(); l.T = f.all(); l.XE = f.end();
    l.zb = std::min(l.D, f.Z(l.D) - l.h); l.zh = std::min(f.hall1(), f.Z(f.hall1()) - l.h); l.zq = f.Z(l.T - l.D) + l.h;
    return l;
}
// The end of the house: foyer, a gallery along the core, bedroom, bath and dressing room
// on its windows, the best bedroom in the far corner. Behind the core a hall for those
// who come up the other way. Returns that hall's index.
int privateEnd(const Frame& f, const Lines& l, Flat& r) {
    auto put = [&](Part part, float a, float b, float c, float d, const char* name = nullptr) { r.cells.push_back(f.cell(part, a, b, c, d, name)); return (int)r.cells.size() - 1; };
    const float gx = l.XE - 1.45f, w = gx - kPart, z5 = f.Z(11.77f), z6 = f.Z(14.1f);
    put(Part::Hall, 0, l.XE - kPart, l.zb + kPart, l.zh, "Foyer");
    const int gallery = put(Part::Hall, gx, l.XE, l.zh + kPart, l.zq - kPart, "Passage");
    r.open.push_back({ 0, gallery });
    put(Part::Bedroom, 0, w, l.zh + kPart, z5 - l.h);
    put(Part::Bath, 0, w, z5 + l.h, z6 - l.h);
    put(Part::Work, 0, w, z6 + l.h, l.zq - kPart, "Dressing room");
    put(Part::Bedroom, 0, f.X(3 * f.pitch()) - l.h, l.zq, l.T, "Bedroom");
    return put(Part::Hall, l.XE + kPart, l.XE + kHalfU - 4.2f - kPart, l.T - f.hall1(), l.T - f.hall0(), "Service hall");
}
void frontDoor(const Frame& f, const Lines& l, Flat& r) {
    r.wall = f.wall(1);
    r.at = .5f * (f.v(f.hall0()) + f.v(std::min(l.zh, f.hall1())));
}
// Half a storey: rooms to be seen along the street, xf metres of it, and xb behind.
Flat halfFlat(const Frame& f, float xf, float xb, Owner who, int& service) {
    Flat r;
    const Lines l = linesOf(f);
    const float p = f.pitch(), a = f.X(4 * p), b = f.X(6 * p);
    service = privateEnd(f, l, r);
    auto put = [&](Part part, float x0, float x1, float z0, float z1, const char* name = nullptr) { r.cells.push_back(f.cell(part, x0, x1, z0, z1, name)); return (int)r.cells.size() - 1; };
    const int living = put(Part::Living, 0, a - l.h, 0, l.zb), dining = put(Part::Dining, a + l.h, b - l.h, 0, l.D);
    const int own = put(Part::Work, b + l.h, xf - l.h, 0, l.D, roomOf(who));
    r.open.push_back({ 0, living }); r.open.push_back({ living, dining }); r.open.push_back({ dining, own });
    const float c = f.X(4 * p);
    put(who == Owner::Doctor ? Part::Child : Part::Bedroom, f.X(3 * p) + l.h, c - l.h, l.T - l.D, l.T, who == Owner::Doctor ? nullptr : "Maid's room");
    put(Part::Kitchen, c + l.h, xb - l.h, l.T - l.D, l.T);
    frontDoor(f, l, r);
    return r;
}
// The storey round the core, all of it. `garden`: the corner at the back under glass.
Flat wholeFlat(const Storey& k, Owner who, bool garden, int& service) {
    Flat r;
    const Frame f(k, false, false), e(k, true, false);
    const Lines l = linesOf(f), s = linesOf(e);
    const float p = f.pitch(), W = k.U1 - k.U0, h = l.h;
    auto put = [&](const Frame& at, Part part, float x0, float x1, float z0, float z1, const char* name = nullptr) { r.cells.push_back(at.cell(part, x0, x1, z0, z1, name)); return (int)r.cells.size() - 1; };
    privateEnd(f, l, r);
    const float a = f.X(5 * p), b = f.X(8 * p), c = f.X(10 * p);
    const int living = put(f, Part::Living, 0, a - h, 0, l.zb), dining = put(f, Part::Dining, a + h, b - h, 0, l.D);
    const int study = put(f, Part::Study, b + h, c - h, 0, l.D);
    put(f, Part::Kitchen, c + h, W, 0, s.zb);
    r.open.push_back({ 0, living }); r.open.push_back({ living, dining }); r.open.push_back({ dining, study });
    // Guests off the hall behind the core.
    const float g = f.X(5 * p), m = W - e.X(4 * p);
    put(f, Part::Bedroom, f.X(3 * p) + h, g - h, l.T - l.D, l.T, "Guest room");
    // The other end: those who keep the place going, along a passage of their own.
    const float gx = s.XE - 1.45f, w = gx - kPart, z4 = e.Z(9.4f), z5 = e.Z(11.77f), z6 = e.Z(14.1f);
    service = put(e, Part::Hall, gx, s.XE, s.zb + kPart, s.zq - kPart, "Service passage");
    put(e, Part::Bedroom, 0, w, s.zb + kPart, z4 - h, "Housekeeper");
    put(e, Part::Work, 0, w, z4 + h, z5 - h, "Laundry");
    put(e, Part::Bath, 0, w, z5 + h, z6 - h);
    put(e, Part::Work, 0, w, z6 + h, s.zq - kPart, "Wine store");
    put(e, Part::Work, s.XE + kPart, s.XE + kHalfU - 3.6f - kPart, e.hall0(), e.hall1(), "Pantry");
    const int corner = put(e, Part::Work, 0, e.X(4 * p) - h, s.zq, s.T, garden ? "Winter garden" : who == Owner::Painter ? "Studio" : "Library");
    const int own = put(f, Part::Work, g + h, m - h, l.T - l.D, l.T, garden || who == Owner::Painter ? "Music room" : roomOf(who) == std::string("Library") ? "Card room" : roomOf(who));
    r.open.push_back({ corner, own });
    frontDoor(f, l, r);
    return r;
}
// Below, where the house is deep: two round the corners of the front, and the back for one.
Flat backFlat(const Frame& f, const Frame& e, Owner who) {
    const float W = f.k.U1 - f.k.U0, p = f.pitch(), h = .5f * kPart;
    Flat r = cornerFlat(f, f.X(8 * p), f.all() - f.Z(14.1f), 2);
    Lines s = linesOf(e);
    s.zb = e.Z(4.7f) - h;                                         // two rows of rooms here, not one
    const float x = e.X(5 * p), xa = e.X(2 * p) - h, xc = e.X(3 * p), z1 = s.zb + 1.75f;
    auto put = [&](Part part, float x0, float x1, float z0, float z1_, const char* name = nullptr) { r.cells.push_back(e.cell(part, x0, x1, z0, z1_, name)); return (int)r.cells.size() - 1; };
    // From the living room through a hall for a hundred guests to the bedrooms at the other end.
    r.cells.push_back(f.cell(Part::Work, f.X(8 * p) + h, W - x - h, 0, f.deep(), roomOf(who)));
    const int own = (int)r.cells.size() - 1;
    for (int i = 0; i < own; ++i) if (r.cells[(size_t)i].part == Part::Living) { r.open.push_back({ i, own }); break; }
    put(Part::Hall, xa + kPart, x - h, s.zb + kPart, z1, "Passage");
    put(Part::Bedroom, 0, xc - h, 0, s.zb);
    put(who == Owner::Doctor ? Part::Child : Part::Study, xc + h, x - h, 0, s.zb);
    put(Part::Bath, xa + kPart, xa + kPart + 2.5f, z1 + kPart, s.D);
    put(Part::Work, xa + 2 * kPart + 2.5f, x - h, z1 + kPart, s.D, "Dressing room");
    put(Part::Bedroom, 0, xa, s.zb + kPart, e.Z(11.77f) - h, "Guest room");
    return r;
}

// -------------------------------------------------------------- a storey ---
struct Home { Flat flat; Owner who; int hall; int service = -1; int serviceWall = 0; float serviceAt = 0; Taste t; };

void live(Storey& k, Home& h) {
    if (h.who == Owner::Away) { sheeted(k, h.flat, h.t); return; }
    furnish(k, h.flat, h.t, peopleOf(k, h.who), [&](Fit& at, const Cell& c) {
        if (c.part == Part::Work) grandRoom(at, c.name, h.who, h.t, peopleOf(k, h.who));
        // The banker's is behind a picture by his bed, the collector's in the gallery.
        if (h.who == Owner::Banker && c.part == Part::Bedroom && c.name && std::string(c.name) == "Bedroom") if (const Fit::Put q = at.any(at.door() + 1, .9f, .12f, .7f, .5f, 1.9f)) {
            Mesh& m = k.part(q.f).of(K::Metal);
            bar(m, q.f, -.26f, .26f, 1.20f, 1.72f, 0, .05f, kIron * 1.8f, 0);
            rod(m, q.f.at(.06f, 1.46f, .05f), q.f.at(.06f, 1.46f, .09f), .07f, .06f, kChrome, 12);
            beam(m, q.f.at(-.16f, 1.46f, .07f), q.f.at(-.08f, 1.46f, .07f), .014f, kBrass);
            block(k.part(q.f).of(K::Wood), q.f.at(-.44f, 1.46f, .16f), q.f.n * .15f + q.f.r * -.05f, kUp * .32f, q.f.r * .015f, kGold);      // the picture, swung aside
            k.act(q.f, 0, .75f, TowerAct::Safe, "Try the banker's safe", 0, .8f);
        }
    });
}
void settleAll(Storey& k, std::vector<Home>& all) {
    DoorSpec d, in, back;
    d.look = TowerDoorLook::Flat; d.casing = kWalnut * 1.3f; d.wide = 1.05f; d.locked = true;
    in.casing = kWhitewash;
    back.look = TowerDoorLook::Steel; back.locked = true; back.label = "SERVICE"; back.casing = kWhitewash;
    for (Home& h : all) {
        h.t = tasteOf(h.who);
        const int service = h.service;
        const Cell way = service >= 0 ? h.flat.cells[(size_t)service] : Cell();
        settle(k, h.flat, h.hall, [&](const Cell& c) {
            RoomLook l = c.part == Part::Kitchen ? h.t.wet : c.part == Part::Bath ? h.t.bath : c.part == Part::Hall ? h.t.hall : h.t.room;
            const std::string name = c.name ? c.name : "";
            if (name == "Service hall" || name == "Service passage" || name == "Pantry" || name == "Laundry") l = h.t.wet;
            if (name == "Wine store") l = look(kBrick * .9f, Ground::Tiles, kSlate * 1.6f, kSlate * 1.2f, TowerZone::Private), l.blind = Blind::Paper;
            if (name == "Winter garden") { l = look(kWhitewash, Ground::Checks, kMarble, kBottle * 3.0f, TowerZone::Private); l.f.grain = .5f; l.frame = kWhitewash; l.f.ceiling = Vec3(.50f, .62f, .64f); }
            if (name == "Studio") { l.f.dress.wall = kWhitewash; l.f.dress.dado = 0; l.blind = Blind::None; }
            return l;
        }, d, in);
        if (service < 0) continue;
        for (Cell& c : h.flat.cells) if (c.part == Part::Hall && c.name && std::string(c.name) == way.name) {
            k.door(c.room, h.serviceWall, h.serviceAt, back);
            c.ways.push_back({ h.serviceWall, h.serviceAt, .95f, true });
            break;
        }
    }
    for (Home& h : all) live(k, h);
}

// The landings of the upper storeys end where the flats begin.
int landings(Storey& k, const RoomLook& l) {
    const int front = k.room(k.cu - kHalfU, k.cu + 3.6f, k.frontV() + kPart, k.core0, l, "Landing");
    k.room(k.cu - 4.2f, k.cu + kHalfU, k.core1, k.backV() - kPart, l, "Service landing");
    return front;
}
void dress(Storey& k, int front) {
    LandingLook d;
    d.metal = kGold; d.runner = k.n & 1 ? kBottle * 1.6f : kRed * .5f; d.power = 70;
    landing(k, front, false, d);
    landing(k, front + 1, true, d);
    const Face f = k.wall(front, 0);                              // before the lifts: a table, flowers, something to look into
    const float x = k.x(front, 0, k.cu - 2.4f);
    const Face c = shifted(f, x);
    NyPart& q = k.part(c);
    crate(q.of(K::Varnished), c, -.55f, .55f, .74f, .79f, 0, .34f, kWalnut * 1.5f, 0);
    for (float e : { -.48f, .48f }) beam(q.of(K::Varnished), c.at(e, 0, .28f), c.at(e, .74f, .28f), .028f, kWalnut * 1.5f);
    shrub(k.w, c.at(0, .79f, .17f), .55f, .10f, kNavy * 1.6f, Vec3(.80f, .45f, .45f));
    k.solid(c, -.55f, .55f, 0, .8f, 0, .34f);
    k.act(c, .3f, .75f, TowerAct::Water, "Give the flowers some water", 900 + k.n, .8f);
}

void floorOf(Storey& k) {
    if (k.plan.use == Club) { belvoirClub(k); return; }
    const RoomLook l = belvoirHall();
    std::vector<Home> all;
    const auto who = [&](int i) { return (Owner)((k.n * 3 + i) % (int)Owner::Count); };
    if (k.plan.use == Three) {
        const int front = k.corridors(l, "Corridor", -1);
        k.core(belvoirServices(k));
        const Frame a(k, false, false), b(k, true, false), c(k, false, true), e(k, true, true);
        const float mid = a.X(8.4f * a.pitch()), cut = a.Z(14.1f), right = b.all() - e.Z(11.77f);
        all.push_back({ cornerFlat(a, mid, cut, 3), who(0), front });
        all.push_back({ cornerFlat(b, k.U1 - k.U0 - mid, right, 3), who(1), front });
        all.push_back({ backFlat(c, e, who(2)), who(2), front + 1 });
        dress(k, front);
        for (size_t i = 0; i < all.size(); ++i) { std::snprintf(all[i].flat.no, sizeof all[i].flat.no, "%d%c", k.n + 1, 'A' + (int)i); all[i].flat.id = k.n * 10 + (int)i; }
        settleAll(k, all);
        return;
    }
    const int front = landings(k, l);
    k.core(belvoirServices(k));
    dress(k, front);
    const Frame a(k, false, false), b(k, true, true);
    if (k.plan.use == Pair) {
        const float W = k.U1 - k.U0, xf = a.X(8 * a.pitch()), xb = W - b.X(8 * b.pitch());
        for (int i = 0; i < 2; ++i) {
            const Frame& f = i ? b : a;
            Home h{ Flat(), who(i), front + i };
            h.flat = halfFlat(f, i ? W - xb : xf, i ? W - xf : xb, h.who, h.service);
            h.serviceWall = f.wall(1); h.serviceAt = f.v(f.all() - .5f * (f.hall0() + f.hall1()));
            std::snprintf(h.flat.no, sizeof h.flat.no, "%d%c", k.n + 1, i ? 'E' : 'W');
            h.flat.id = k.n * 10 + i;
            all.push_back(h);
        }
        settleAll(k, all);
        return;
    }
    static const Owner grand[8] = { Owner::Collector, Owner::Doctor, Owner::Pianist, Owner::Explorer, Owner::Away, Owner::Painter, Owner::Banker, Owner::Widow };
    Home h{ Flat(), k.plan.use == Penthouse ? Owner::Pianist : k.plan.use == Works ? Owner::Doctor : grand[k.n & 7], front };
    h.flat = wholeFlat(k, h.who, k.plan.use == Penthouse, h.service);
    h.serviceWall = Frame(k, true, false).wall(1); h.serviceAt = k.V1 - .5f * (a.hall0() + a.hall1());
    std::snprintf(h.flat.no, sizeof h.flat.no, k.plan.use == Penthouse ? "PH" : "%d", k.n + 1);
    h.flat.id = k.n * 10;
    if (k.plan.use == Works) {
        h.t = tasteOf(h.who);
        h.t.room.bare = true; h.t.room.blind = Blind::Paper; h.t.room.f.dress.wall = kConcrete * 1.1f; h.t.room.f.dress.dado = 0; h.t.room.f.dress.crown = 0; h.t.room.f.ground = Ground::Boards;
        DoorSpec d, in;
        d.look = TowerDoorLook::Flat; in.leaf = true;
        settle(k, h.flat, front, [&](const Cell&) { return h.t.room; }, d, in);
        stripped(k, h.flat, h.t);
        return;
    }
    all.push_back(h);
    settleAll(k, all);
}
}

} // namespace homes

const KindRule kGrandFlats = { homes::plansOf, homes::belvoirGround, homes::floorOf };

} } // namespace pm::nytower
