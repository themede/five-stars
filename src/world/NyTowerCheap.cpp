// NyTowerCheap.cpp - the Hotel Tarrant: rooms by the night, the week, and in some cases
// the last nineteen years. A cage in the lobby, one tub to a corridor, a mission on the
// third floor that asks nobody anything, two floors of cots, and between the rooms that
// change hands daily the ones that never do: a painter, a man who mends radios, another
// who keeps birds. One floor is shut because of the roof of the one above.
#include "NyTowerHotel.h"
#include <cmath>
#include <cstdio>

namespace pm { namespace nytower {
using namespace nymesh;
using namespace towercore;

namespace {
enum Use { House = 1, Mission, Dorm, Lived, Rooms, Weekly, Leaks, Attic };
const Vec3 kDrab(.44f, .40f, .30f), kPea(.34f, .40f, .28f), kLino(.30f, .22f, .15f), kStain(.24f, .17f, .09f);

const char* tenantOf(int use) {
    switch (use) {
    case House: return "MANAGER  LAUNDRY";
    case Mission: return "THE OPEN HAND MISSION";
    case Dorm: return "BEDS BY THE NIGHT";
    case Lived: return "PERMANENT GUESTS";
    case Weekly: return "ROOMS BY THE WEEK";
    case Leaks: return "CLOSED";
    case Attic: return "STORES  ROOF";
    default: return "ROOMS";
    }
}
void plansOf(const TowerAt&, std::vector<TowerStoreyPlan>& all) {
    const int last = (int)all.size() - 2;
    for (int i = 1; i <= last; ++i) {
        TowerStoreyPlan& p = all[(size_t)i];
        p.use = i == 1 ? House : i == 2 ? Mission : i <= 4 ? Dorm : i == last ? Attic : i == 17 ? Leaks : i == 5 || i == 8 || i == 12 || i == 19 ? Lived : i % 5 == 0 || i == 11 ? Weekly : Rooms;
        p.zone = p.use == Mission ? TowerZone::Public : p.use == House || p.use == Leaks || p.use == Attic ? TowerZone::Staff : TowerZone::Visitors;
        std::snprintf(p.tenant, sizeof p.tenant, "%s", tenantOf(p.use));
    }
}

struct Looks { RoomLook hall, wet, stair, bare; };
Looks looksOf(const Storey& k) {
    static const Vec3 hue[4] = { { .42f, .40f, .28f }, { .34f, .40f, .30f }, { .46f, .36f, .26f }, { .36f, .37f, .36f } };
    Looks l;
    l.hall = look(hue[k.n % 4], Ground::Plain, kLino, kLino * .7f, TowerZone::Visitors);
    l.hall.f.dress.dado = 1.25f; l.hall.f.dress.dadoCol = hue[k.n % 4] * .55f; l.hall.ambient = .2f; l.hall.muffle = .8f;
    l.wet = look(kWhitewash * .8f, Ground::Checks, kTileWhite * .7f, kSlate * 1.5f, TowerZone::Visitors);
    l.wet.f.dress.dado = 1.3f; l.wet.f.dress.dadoCol = kTileWhite * .8f; l.wet.f.dress.dadoSkin = K::Stone; l.wet.f.grain = .4f;
    l.stair = look(kDrab * .9f, Ground::Plain, kConcrete * .7f, kConcrete * .6f, TowerZone::Visitors);
    l.bare = look(kWhitewash * .75f, Ground::Plain, kConcrete * .8f, kConcrete * .7f, TowerZone::Staff);
    return l;
}
// No two were ever papered in the same year.
RoomLook papered(Storey& k, bool lived) {
    static const Vec3 all[7] = { { .50f, .42f, .30f }, { .42f, .46f, .36f }, { .50f, .36f, .32f }, { .36f, .42f, .46f }, { .54f, .48f, .28f }, { .44f, .38f, .44f }, { .48f, .46f, .40f } };
    RoomLook r = look(all[k.g.n(7)] * k.g.in(.8f, 1.0f), k.g.chance(.5f) ? Ground::Boards : Ground::Plain, kLino * k.g.in(.9f, 1.4f), kLino * .8f, TowerZone::Private);
    r.f.grain = .14f; r.f.dress.crown = 0; r.ambient = .24f;
    r.blind = k.g.chance(lived ? .7f : .35f) ? Blind::Net : k.g.chance(.6f) ? Blind::Roller : Blind::Paper;
    r.cloth = lived ? all[k.g.n(7)] * 1.3f : kStain * 2.2f;
    r.frame = kDrab;
    return r;
}

// ----------------------------------------------------------------- pieces ---
struct Stretch { float a, b; };
Stretch stretch(const Unit& u, int room, int wall, float d0, float d1) {        // between two depths, in the wall's own x
    const float p = u.along(room, wall, d0), q = u.along(room, wall, d1);
    return { std::min(p, q), std::max(p, q) };
}
void pigeonholes(Storey& k, const Face& f, float x) {
    NyPart& q = k.part(shifted(f, x));
    panel(q.of(K::Varnished), f, x - .8f, x + .8f, 1.0f, 1.9f, .01f, kWalnut * .6f);
    for (int i = 0; i <= 8; ++i) bar(q.of(K::Wood), f, x - .81f + .2f * (float)i, x - .79f + .2f * (float)i, 1.0f, 1.9f, 0, .2f, kOak, 0);
    for (int i = 0; i <= 5; ++i) bar(q.of(K::Wood), f, x - .81f, x + .81f, .99f + .18f * (float)i, 1.01f + .18f * (float)i, 0, .2f, kOak, 0);
    for (int i = 0; i < 40; ++i) if ((i * 7) % 5 < 2) bar(q.of(K::Paper), f, x - .77f + .2f * (float)(i % 8), x - .63f + .2f * (float)(i % 8), 1.01f + .18f * (float)(i / 8), 1.04f + .18f * (float)(i / 8), .02f, .17f, i % 3 ? kPaper : Vec3(.46f, .56f, .66f), 0);
}
void bucket(Storey& k, const Vec3& o, bool drip) {           // and what falls into it
    NyPart& q = k.w.h.things.at(o);
    lathe(q.of(K::Metal), o, { { .11f, 0 }, { .15f, .27f }, { .16f, .28f }, { .145f, .27f }, { .13f, .16f }, { 0, .16f } }, k.g.chance(.6f) ? kSteel * .8f : kRed * .6f, 12);
    lathe(q.of(K::Plaster), o, { { .34f, .004f }, { .22f, .007f }, { 0, .008f } }, kStain * .9f, 11);
    if (!drip) return;
    for (int i = 0; i < 4; ++i) ball(q.of(K::Metal), o + kUp * (.45f + .62f * (float)i), Vec3(.009f, .018f, .009f), Vec3(.55f, .60f, .62f), 3, 5);
}
void stain(Storey& k, const Face& f, float x, float y, float r) {      // brown at the edge, as they are
    for (int i = 0; i < 3; ++i) {
        const float a = r * (1 - .25f * (float)i);
        Mesh& m = k.part(shifted(f, x)).of(K::Plaster);
        const Vec3 c = f.at(x, y, .004f + .002f * (float)i);
        for (int j = 0; j < 14; ++j) {
            auto rim = [&](int z) { const float t = TWO_PI * (float)(z % 14) / 14.0f, w = a * (1 + .22f * std::sin(3 * t + x) + .1f * std::sin(7 * t)); return c + f.r * (w * std::cos(t)) + kUp * (.7f * w * std::sin(t)); };
            tri(m, f.n, c, rim(j), rim(j + 1), lerp(kStain * 1.5f, kStain * 2.4f, .5f * (float)i));
        }
    }
}
void bareBulb(Storey& k, float u, float v, float topY, float power) {
    const Vec3 o = k.w.h.at(u, topY, v);
    NyPart& q = k.w.h.things.at(o);
    rod(q.of(K::Enamel), o - kUp * .55f, o, .006f, .006f, kBlack, 4);
    ball(q.glow, o - kUp * .60f, Vec3(.035f, .045f, .035f), kWarm, 4, 7);
    k.lamp(u, topY - k.y - .7f, v, power, 7);
}
void hotPlate(Storey& k, const Face& f, float x) {           // forbidden by a notice in every room
    NyPart& q = k.part(shifted(f, x));
    crate(q.of(K::SignBoard), f, x - .42f, x + .42f, 0, .86f, .02f, .48f, kWhitewash * .8f, kNoFoot);
    crate(q.of(K::Wood), f, x - .44f, x + .44f, .86f, .89f, .01f, .50f, kStain * 2, 0);
    crate(q.of(K::Metal), f, x - .30f, x + .10f, .89f, .95f, .12f, .40f, kPaper, 0);
    rod(q.of(K::Ironwork), f.at(x - .10f, .95f, .26f), f.at(x - .10f, .965f, .26f), .09f, .09f, kIron, 10);
    lathe(q.of(K::Enamel), f.at(x - .10f, .965f, .26f), { { .09f, 0 }, { .09f, .13f }, { .10f, .135f }, { .085f, .13f }, { 0, .10f } }, kNavy * 2.5f, 11);
    for (int i = 0; i < 3; ++i) lathe(q.of(K::Metal), f.at(x + .20f + .09f * (float)(i % 2), .89f, .16f + .11f * (float)i), { { .037f, 0 }, { .037f, .11f }, { 0, .11f } }, i == 1 ? kRed : i ? kGold : kBottle * 1.5f, 9);
    k.solid(f, x - .44f, x + .44f, 0, .89f, 0, .50f);
    crate(q.of(K::SignBoard), f, x - .42f, x + .42f, 1.45f, 1.95f, .01f, .28f, kWhitewash * .8f, 0);
}
void set(Storey& k, const Face& f, float x, float d, float y, bool on) {        // a television with ears
    NyPart& q = k.part(shifted(f, x, d));
    crate(q.of(K::Varnished), f, x - .31f, x + .31f, y, y + .46f, d - .22f, d + .20f, kWalnut * 1.3f, 0);
    bar(on ? q.glow : q.of(K::Enamel), f, x - .25f, x + .13f, y + .07f, y + .39f, d + .20f, d + .215f, on ? Vec3(.32f, .44f, .62f) : kBlack * 1.6f, 0);
    for (float z : { .13f, .25f }) rod(q.of(K::Chrome), f.at(x + .22f, y + z, d + .20f), f.at(x + .22f, y + z, d + .225f), .025f, .025f, kChrome, 8);
    for (float e : { -.22f, .22f }) beam(q.of(K::Chrome), f.at(x, y + .46f, d), f.at(x + e, y + .92f, d - .05f), .005f, kChrome);
    if (on) { const Vec3 p = k.t.inPlan(f.at(x, 0, d + .8f)); k.lamp(p.x, y + .3f, p.z, 22, 4, Vec3(.5f, .65f, 1.0f)); }
}
void chairAt(Storey& k, const Face& c, const Vec3& wood) { chair(k.part(c), c, Seat::Slat, wood); }

// ---------------------------------------------------- one corridor, the core ---
void halls(Storey& k, const Ring& r) {
    for (int o : { r.front, r.back, r.left, r.right }) {
        if (o < 0) continue;
        const Box3 b = k.box(o);
        const bool alongU = b.u1 - b.u0 > b.v1 - b.v0;
        const float len = alongU ? b.u1 - b.u0 : b.v1 - b.v0;
        const int n = std::max(1, (int)(len / 4.2f));
        const int dead = k.g.n(n + 2);                       // one that nobody has changed
        for (int i = 0; i < n; ++i) {
            const float t = ((float)i + .5f) / (float)n, u = alongU ? lerpf(b.u0, b.u1, t) : .5f * (b.u0 + b.u1), v = alongU ? .5f * (b.v0 + b.v1) : lerpf(b.v0, b.v1, t);
            if (i == dead) { rod(k.part(o).of(K::Enamel), k.w.h.at(u, b.y1 - .3f, v), k.w.h.at(u, b.y1, v), .006f, .006f, kBlack, 4); continue; }
            dish(k.w, u, b.y1, v, 48, kIron * 1.6f, .32f);
        }
        if (!alongU) continue;
        const float c = .5f * (b.v0 + b.v1);
        flat(k.w.h, k.part(o).of(K::Moulded), b.u0 + .3f, b.u1 - .3f, c - .42f, c + .42f, k.y + .006f, true, kRed * .32f);
        const int w = o == r.front ? 2 : 0;
        const Face f = k.wall(o, w);
        alarmPoint(k, f, k.x(o, w, k.cu + (o == r.front ? 4.4f : -5.2f)));
        TowerSpot& s = k.spot(k.at(k.cu + 3, c, kToRight), 0, 0, FolkAct::Sweep, TowerUse::Clean, "cleaner"); s.from = 21; s.to = 5;
    }
}
void coreOf(Storey& k, const Looks& l) {
    Storey::Services s;
    s.look = l.wet; s.lobby = l.hall; s.stair = l.stair; s.metal = kSteel * .8f; s.a = "BATH"; s.b = "MEN  WOMEN"; s.doors = TowerDoorLook::Timber; s.zone = TowerZone::Visitors;
    s.first = [&k](int o) {
        bathroom(k, o, 0, kTileWhite * .8f);
        const Face f = k.wall(o, 3);
        bill(k.w, f, .5f * f.len, 1.45f, .3f, .4f, 6u);
    };
    s.second = [&k](int o) { washroom(k, o, 2, true); };
    k.core(s);
}
DoorSpec keyed(int number, bool locked, char (&text)[24]) {
    DoorSpec d = grand::numbered(number, locked, text);
    d.look = TowerDoorLook::Timber; d.casing = kDrab * .6f; d.wide = .85f;
    return d;
}
// The door of a unit, and somebody's knuckles on it.
void entry(Storey& k, const Ring& r, const Unit& u, int room, int number, bool locked, bool answered, float gate) {
    char text[24];
    k.door(room, u.way, u.A(gate), keyed(number, locked, text));
    int hall = u.sun == 0 ? r.front : u.sun == 2 ? r.back : u.sun == 1 ? r.right : r.left;
    if (hall < 0) hall = u.A(gate) < k.cv ? r.front : r.back;
    knockAt(k, hall, u.sun, u.A(gate), number, answered);
}
float towardDoor(const Unit& u, int room, int wall, float a, float b) { return u.along(room, wall, b) > u.along(room, wall, a) ? 1.0f : -1.0f; }

// What the wider rooms hold besides: a wardrobe and a chest by the corridor, a table to
// put a hat on. Nothing of it matches. `from`: how far along that wall the door is over.
void oddments(Storey& k, const Unit& u, int room, float from, float to, bool table, int number) {
    static const Vec3 wood[4] = { kOak * .8f, kWalnut * 1.2f, kDrab * .8f, kWhitewash * .7f };
    const Face way = k.wall(room, u.way);
    if (to - from > 1.2f) wardrobe(k, way, u.along(room, u.way, to - 1.1f), u.along(room, u.way, to), wood[number % 4], number % 3 == 0, (uint32_t)number);
    if (to - from > 2.6f) dresser(k, way, u.along(room, u.way, to - 1.9f), 1.0f, wood[(number + 1) % 4], number % 2 == 0);
    if (!table) return;
    const Face t = u.at(.42f * u.wide(), .52f * u.deep, u.sun);
    teaTable(k, t, .36f, wood[(number + 2) % 4], number % 3 == 1);
    for (float s : { -1.0f, 1.0f }) if (s > 0 || number % 2) chairAt(k, Face{ t.at(s * .72f, 0, 0), t.n * s, t.r * -s, 0 }, wood[(number + (s > 0)) % 4]);
    bottleAt(k.part(t).of(K::Metal), t.at(.1f, .745f, .08f), .24f, number % 2 ? kBottle * 2 : Vec3(.40f, .22f, .06f));
    mugAt(k.part(t).of(K::Paper), t.at(-.1f, .745f, -.05f), kPaper);
}

// ------------------------------------------------------------- a small room ---
// Two metres and a window: a bed, a basin, a hook. The wider ones have a chair as well.
enum class Who { Nobody, Asleep, Awake, Gone };
void smallRoom(Storey& k, const Ring& r, const Bay& b, int number, bool mirrored, bool weekly) {
    const Unit u = unitOf(k, r, b, mirrored);
    const float W = u.wide(), D = u.deep;
    const int kind = k.g.n(10);
    const Who who = kind < 3 ? Who::Nobody : kind < 6 ? Who::Asleep : kind < 8 ? Who::Awake : Who::Gone;
    const int o = u.room(0, W, 0, D, papered(k, weekly), weekly ? "Room by the week" : "Room");
    entry(k, r, u, o, number, who == Who::Gone || (who == Who::Asleep && number % 2), who == Who::Asleep || who == Who::Awake, u.gate);
    const Face sun = k.wall(o, u.sun), h = k.wall(o, u.hither), y = k.wall(o, u.yonder);
    const bool two = weekly && W > 4.2f;                     // a family of three pays for two beds
    const float half = two ? .82f : .43f, bx = W - half - .08f;
    const Face head = shifted(sun, u.along(o, u.sun, bx));
    static const Vec3 blanket[5] = { { .24f, .26f, .22f }, { .36f, .16f, .12f }, { .14f, .18f, .30f }, { .40f, .34f, .20f }, { .30f, .30f, .32f } };
    const Vec3 cloth = blanket[k.g.n(5)];
    bed(k.w, head, two ? Bed::Hotel : Bed::Cot, cloth);
    const float side = towardDoor(u, o, u.sun, bx, bx - 1);
    k.act(sun, u.along(o, u.sun, bx - half - .35f), 1.2f, TowerAct::Bed, weekly ? "Lie down for an hour" : "Sleep in this bed", number, .7f);
    if (who == Who::Asleep) {
        const float from = k.g.chance(.4f) ? 7.0f : 22.0f;   // night work, and there is a lot of it
        sleeper(k, sun, u.along(o, u.sun, bx), side, half, two ? .66f : .48f, from < 8 ? "night worker" : "lodger", from, from + (from < 8 ? 8.0f : -15.0f));
    }
    // The basin near the door, a glass over it, a pipe that knocks.
    const float bd = std::min(2.05f, D - 2.0f);
    basin(k.w, h, u.along(o, u.hither, bd), true);
    rod(k.part(h).of(K::Metal), h.at(u.along(o, u.hither, bd + .42f), 0, .05f), h.at(u.along(o, u.hither, bd + .42f), k.box(o).y1 - k.y, .05f), .02f, .02f, kDrab * .8f, 6);
    k.act(h, u.along(o, u.hither, bd), .75f, TowerAct::Wash, "Wash at the basin", 0, .6f);
    const float px = u.pierX(.55f);
    radiator(k, sun, u.along(o, u.sun, clampf(px, .5f, W - 2 * half - .7f)), .55f, kDrab * .9f);
    NyPart& q = k.part(shifted(y, u.along(o, u.yonder, 1.0f)));
    for (int i = 0; i < 3; ++i) {                            // hooks for a wardrobe
        const float x = u.along(o, u.yonder, .7f + .25f * (float)i);
        rod(q.of(K::Bronze), y.at(x, 1.72f, 0), y.at(x, 1.70f, .07f), .008f, .008f, kBrass * .7f, 5);
        if (who != Who::Nobody && i != 1) curtain(q.of(K::Velvet), y, x - .14f, x + .14f, .82f + .2f * (float)(i / 2), 1.71f, .05f, .025f, .1f, i ? kNavy * 2 : kStain * 2.2f);
    }
    const Vec3 mid = planAt(u, .5f * W, .52f * D);
    bareBulb(k, mid.x, mid.z, k.box(o).y1, 52);
    if (k.g.chance(.35f)) stain(k, y, u.along(o, u.yonder, 1.9f), 2.2f, .3f);
    if (W > 2.8f || D > 7) {
        const float cx = clampf(W - 2 * half - .95f, .5f, W - 1.4f);
        const Face c = u.at(cx, D - .95f, u.yonder);
        if (cx + .5f < W - 2 * half) {
            chairAt(k, c, kOak * .8f);
            if (who == Who::Awake) { TowerSpot& s = k.spot(c, 0, 0, number % 3 ? FolkAct::SitPaper : FolkAct::SitDrink, TowerUse::Home, "lodger"); s.from = 8; s.to = 22; }
        }
        if (who != Who::Nobody) suitcase(k, y, u.along(o, u.yonder, 1.9f), .28f, kLeather * 1.2f, number % 4 == 0);
    } else if (who == Who::Awake) { TowerSpot& s = sleeper(k, sun, u.along(o, u.sun, bx), side, half, .48f, "lodger", 8, 22); s.act = number % 2 ? FolkAct::SitDoze : FolkAct::Sit; s.use = TowerUse::Home; }
    if (who == Who::Nobody && number % 3 == 0) k.act(y, u.along(o, u.yonder, 1.0f), .7f, TowerAct::Read, "Read what is scratched in the wall", 1420 + number % 29, .6f);
    if (!weekly) { if (W > 3.8f) oddments(k, u, o, u.gate + .75f, W - .25f, W > 5.5f, number); return; }
    if (W < 3.6f) return;

    // By the week: a ring to cook on, a table, and signs that there are three of them.
    const Stretch w = stretch(u, o, u.way, std::min(u.gate + .75f, W - 1.9f), W - .3f);
    if (w.b - w.a > .95f && D > 4.6f) {
        hotPlate(k, k.wall(o, u.way), .5f * (w.a + w.b));
        if (who == Who::Awake) { TowerSpot& s = k.spot(k.wall(o, u.way), .5f * (w.a + w.b), .85f, FolkAct::Cook, TowerUse::Home, "mother", true); s.from = 17; s.to = 19; s.table = .89f; }
        k.act(k.wall(o, u.way), .5f * (w.a + w.b), .9f, TowerAct::Cook, "Stir the soup on the ring", 14, .6f);
    }
    for (int i = 0; i < 4; ++i) {                            // drawn by somebody of about five
        const float x = u.along(o, u.hither, bd + .95f + .26f * (float)i);
        if (bd + 1.1f + .26f * (float)i > D - .4f) break;
        bar(k.part(shifted(h, x)).of(K::Paper), h, x - .10f, x + .10f, .95f + .1f * (float)(i % 2), 1.22f + .1f * (float)(i % 2), .002f, .006f, i % 2 ? kPaper : Vec3(.44f, .60f, .74f), 0);
        rod(k.part(shifted(h, x)).of(K::Moulded), h.at(x, 1.12f + .1f * (float)(i % 2), .006f), h.at(x, 1.12f + .1f * (float)(i % 2), .009f), .045f, .045f, i % 2 ? kRed : kGold, 9);
    }
}

// ------------------------------------------------------ those who have stayed ---
struct Life { const char *who, *visit; };
void livedRoom(Storey& k, const Ring& r, const Bay& b, int number, bool mirrored, int life) {
    static const Life lives[9] = {
        { "painter", "Look at what he is painting" }, { "radio mender", "Ask if he can mend a radio" }, { "bird keeper", "Whistle to the birds" },
        { "retired boxer", "Ask him about the ninth round" }, { "seamstress", "Bring her a button" }, { "collector of newspapers", "Squeeze in for a talk" },
        { "fortune teller", "Have your cards read" }, { "saxophonist", "Listen for a while" }, { "stamp clerk", "Look at his stamps" } };
    const Unit u = unitOf(k, r, b, mirrored);
    const float W = u.wide(), D = u.deep;
    const int o = u.room(0, W, 0, D, papered(k, true), "Permanent guest");
    entry(k, r, u, o, number, false, true, u.gate);
    const Face sun = k.wall(o, u.sun), h = k.wall(o, u.hither), y = k.wall(o, u.yonder), way = k.wall(o, u.way);
    const float bx = W - .52f;
    bed(k.w, shifted(sun, u.along(o, u.sun, bx)), Bed::Cot, k.g.chance(.5f) ? Vec3(.40f, .22f, .16f) : Vec3(.20f, .28f, .36f));
    sleeper(k, sun, u.along(o, u.sun, bx), towardDoor(u, o, u.sun, bx, bx - 1), .43f, .48f, lives[life].who, 23, 7);
    const float bd = std::min(1.75f, D - 2.2f);
    basin(k.w, h, u.along(o, u.hither, bd), true);
    k.act(h, u.along(o, u.hither, bd), .75f, TowerAct::Wash, "Wash at the basin", 0, .6f);
    radiator(k, sun, u.along(o, u.sun, clampf(u.pierX(.9f), .6f, W - 1.7f)), .7f, kDrab * .9f);
    const Vec3 mid = planAt(u, .5f * W, .5f * D);
    bareBulb(k, mid.x, mid.z, k.box(o).y1, 62);
    rugIn(u, .28f * W, W - 1.3f, .38f * D, D - .8f, life % 2 ? kNavy * 1.6f : kRed * .5f, kGold * .5f);
    // Everything he does is against the wall across from the door's side; in the shallow
    // rooms at the ends of the house, beside the door.
    const bool shallow = D < 4.7f;
    const Face& f = shallow ? way : y;
    const Stretch z = shallow ? stretch(u, o, u.way, std::min(u.gate + .9f, W - 2.4f), W - .25f) : stretch(u, o, u.yonder, .35f, D - 2.25f);
    const float c = .5f * (z.a + z.b), wide = z.b - z.a;
    NyPart& q = k.part(shifted(f, c, .4f));
    Mesh &wood = q.of(K::Wood), &metal = q.of(K::Metal), &soft = q.of(K::Plaster);
    auto home = [&](float x, float d, FolkAct act, bool back) -> TowerSpot& { TowerSpot& s = k.spot(f, x, d, act, TowerUse::Home, lives[life].who, back); s.from = 9; s.to = 22; return s; };
    float reach = 1.0f;
    switch (life) {
    case 0: {                                                // the same roof, eleven times, in eleven lights
        const int n = (int)(wide / .62f);
        for (int i = 0; i < n; ++i) painting(k.w.h, f, z.a + .31f + .62f * (float)i, i % 2 ? 1.72f : 1.60f, .50f, .36f, (Picture)((i * 3 + number) % 8), kOak * 1.4f);
        for (int i = 0; i < 4; ++i) { const float x = z.a + .3f + .05f * (float)i; block(soft, f.at(x, .36f, .10f + .05f * (float)i), f.r * .28f, kUp * .34f, f.n * .012f, i == 3 ? Vec3(.56f, .42f, .22f) : kLinen); }
        const Face e = shifted(f, c + .25f, .55f);
        for (float x : { -.32f, .32f }) beam(wood, e.at(x, 0, .10f), e.at(.2f * x, 1.75f, -.12f), .018f, kOak * 1.3f);
        beam(wood, e.at(0, 0, -.42f), e.at(0, 1.6f, -.12f), .018f, kOak * 1.3f);
        crate(wood, e, -.36f, .36f, .78f, .81f, -.06f, .06f, kOak * 1.3f, 0);
        painting(k.w.h, Face{ e.at(0, 0, .02f), e.r, e.n, 0 }, 0, .82f, .72f, .56f, Picture::Harbour, kLinen);
        k.solid(e, -.36f, .36f, 0, 1.6f, -.42f, .12f);
        for (int i = 0; i < 9; ++i) lathe(soft, f.at(c + k.g.in(-.7f, .7f), .002f, 1.0f + k.g.in(-.3f, .3f)), { { .03f, .010f }, { 0, .011f } }, i % 3 == 0 ? kRed : i % 3 == 1 ? kNavy * 4 : kGold, 7);
        home(c + .1f, 1.35f, FolkAct::Counter, true).table = 1.1f;
        reach = 1.6f;
        break;
    }
    case 1: {                                                // forty sets, of which six play, all at once
        buffet(k.w, shifted(f, 0, .62f), z.a, z.b, .78f, .60f, K::Wood, kOak * .8f, kOak * 1.2f, 3);
        for (int s = 0; s < 3; ++s) {
            const float yy = s ? 1.12f + .42f * (float)(s - 1) : .78f, dd = s ? .02f : .03f;
            if (s) crate(wood, f, z.a, z.b, yy - .03f, yy, 0, .28f, kOak, 0);
            float x = z.a + .05f;
            while (x < z.b - .3f) {
                const float w = k.g.in(.22f, .42f), hh = k.g.in(.18f, .32f);
                if (x + w > z.b || (s == 0 && std::fabs(x + .5f * w - c) < .5f)) { x += .2f; continue; }
                const Vec3 col = k.g.chance(.5f) ? kWalnut * k.g.in(1.1f, 1.9f) : k.g.chance(.5f) ? kCream * .9f : kBottle * 1.4f;
                crate(wood, f, x, x + w, yy, yy + hh, dd, dd + .20f, col, 0);
                bar(soft, f, x + .02f, x + .55f * w, yy + .03f, yy + hh - .03f, dd + .20f, dd + .205f, kStain * 1.7f, 0);
                bar(k.g.chance(.2f) ? q.glow : metal, f, x + .6f * w, x + .93f * w, yy + .55f * hh, yy + .8f * hh, dd + .20f, dd + .206f, kGold, 0);
                rod(metal, f.at(x + .76f * w, yy + .28f * hh, dd + .20f), f.at(x + .76f * w, yy + .28f * hh, dd + .225f), .022f, .022f, kChrome, 7);
                x += w + .03f;
            }
        }
        crate(metal, f, c - .22f, c + .22f, .78f, .82f, .14f, .46f, kSteel, 0);        // one with its insides out
        for (int i = 0; i < 6; ++i) lathe(i % 2 ? q.glow : metal, f.at(c - .16f + .064f * (float)i, .82f, .24f + .06f * (float)(i % 3)), { { .014f, 0 }, { .016f, .05f }, { 0, .08f } }, i % 2 ? kWarm * .6f : kSteel, 7);
        const Face s = turnedBack(shifted(f, c, 1.0f));
        chairAt(k, s, kOak);
        TowerSpot& p = k.spot(s, 0, 0, FolkAct::SitTable, TowerUse::Home, lives[life].who); p.table = .80f; p.tableAt = .35f; p.from = 8; p.to = 23;
        reach = 1.55f;
        break;
    }
    case 2: {                                                // finches, and one crow that came by itself
        const int n = std::max(2, (int)(wide / .62f));
        crate(wood, f, z.a, z.b, .72f, .75f, .02f, .48f, kOak, 0);
        for (float x : { z.a + .05f, z.b - .05f }) crate(wood, f, x - .03f, x + .03f, 0, .72f, .05f, .45f, kOak * .9f, kNoFoot);
        k.solid(f, z.a, z.b, 0, 1.3f, 0, .48f);
        for (int i = 0; i < n; ++i) for (int s = 0; s < 2; ++s) {
            const float x = z.a + wide * ((float)i + .5f) / (float)n, y0 = s ? 1.38f : .75f, hw = .24f, hh = .46f;
            crate(metal, f, x - hw, x + hw, y0, y0 + .03f, .06f, .42f, s ? kGold * .7f : kSage, 0);
            crate(metal, f, x - hw, x + hw, y0 + hh, y0 + hh + .015f, .06f, .42f, s ? kGold * .7f : kSage, 0);
            for (int j = 0; j <= 10; ++j) for (float d : { .06f, .42f }) rod(metal, f.at(x - hw + .048f * (float)j, y0, d), f.at(x - hw + .048f * (float)j, y0 + hh, d), .0035f, .0035f, kSteel, 3);
            rod(wood, f.at(x - hw, y0 + .22f, .24f), f.at(x + hw, y0 + .22f, .24f), .007f, .007f, kOak, 5);
            for (int j = 0; j < 2; ++j) {
                const Vec3 p = f.at(x - .10f + .2f * (float)j, y0 + .265f, .24f), col = (i + s) % 4 == 3 ? kBlack * 1.4f : j ? kGold : Vec3(.30f, .46f, .20f);
                ball(soft, p, Vec3(.032f, .036f, .032f), col, 4, 7); ball(soft, p + f.n * .02f + kUp * .04f, Vec3(.022f, .022f, .022f), col * 1.1f, 4, 6);
                beam(soft, p - kUp * .01f - f.n * .02f, p - kUp * .05f - f.n * .07f, .009f, col * .7f);
                rod(metal, p + f.n * .04f + kUp * .04f, p + f.n * .055f + kUp * .038f, .005f, .001f, Vec3(.70f, .34f, .06f), 4);
            }
        }
        sack(k.w, shifted(h, 0), u.along(o, u.hither, std::min(bd + 1.1f, D - .5f)), .25f, .22f, kLinen * .8f, "SEED");
        home(c, 1.0f, FolkAct::Shelf, true);
        reach = 1.1f;
        break;
    }
    case 3: {                                                // gloves on a nail, himself at twenty-four on the wall
        for (int i = 0; i < (int)(wide / .45f); ++i) painting(k.w.h, f, z.a + .24f + .45f * (float)i, 1.35f + .42f * (float)(i % 2), .32f, .40f, Picture::Portrait, kBlack * 1.5f);
        for (float e : { -.07f, .08f }) { ball(soft, f.at(c + e, 1.10f, .10f), Vec3(.08f, .11f, .07f), kRed * .7f, 5, 9); rod(soft, f.at(c + e, 1.18f, .09f), f.at(c + .1f * e, 1.34f, .02f), .004f, .004f, kLinen, 3); }
        crate(wood, f, z.a, z.b, .84f, .87f, 0, .26f, kWalnut * 1.4f, 0);
        for (int i = 0; i < 4; ++i) lathe(metal, f.at(z.a + .2f + .28f * (float)i, .87f, .13f), { { .05f, 0 }, { .015f, .05f }, { .05f, .12f }, { .055f, .2f }, { 0, .15f } }, kGold, 10);
        const Face s = u.at(.45f * W, D - 1.35f, u.yonder);
        armchair(k, s, kStain * 2.3f);
        TowerSpot& p = k.spot(s, 0, 0, FolkAct::SitDoze, TowerUse::Home, lives[life].who); p.from = 9; p.to = 22;
        k.act(f, z.b - .4f, .7f, TowerAct::Exercise, "Try on his gloves", 11, .6f);
        reach = .95f;
        break;
    }
    case 4: {
        crate(wood, f, c - .55f, c + .55f, .72f, .76f, .05f, .55f, kOak * 1.2f, 0);
        for (float x : { -.45f, .45f }) for (float d : { .1f, .5f }) beam(metal, f.at(c + x, 0, d), f.at(c + .85f * x, .72f, d), .014f, kIron * 2);
        crate(metal, f, c - .10f, c + .28f, 1.0f, 1.07f, .24f, .34f, kBlack * 1.5f, 0); crate(metal, f, c + .20f, c + .28f, .76f, 1.02f, .24f, .34f, kBlack * 1.5f, 0); crate(metal, f, c - .10f, c - .04f, .80f, 1.02f, .26f, .32f, kBlack * 1.5f, 0);
        k.solid(f, c - .55f, c + .55f, 0, .8f, .05f, .55f);
        rail(k.w, shifted(h, 0, .3f), std::min(u.along(o, u.hither, bd + .7f), u.along(o, u.hither, D - .35f)), std::max(u.along(o, u.hither, bd + .7f), u.along(o, u.hither, D - .35f)), 7, (uint32_t)number);
        const Face s = turnedBack(shifted(f, c, .98f));
        chairAt(k, s, kOak);
        TowerSpot& p = k.spot(s, 0, 0, FolkAct::SitTable, TowerUse::Home, lives[life].who); p.table = .76f; p.tableAt = .3f; p.from = 8; p.to = 21;
        k.act(f, c + .72f, .85f, TowerAct::Sew, "Sew a seam for her", 6, .6f);
        for (int i = 0; i < 6; ++i) rod(soft, f.at(z.a + .1f + .09f * (float)i, 1.52f, .03f), f.at(z.a + .1f + .09f * (float)i, 1.52f, .10f), .022f, .022f, i % 3 == 0 ? kRed : i % 3 == 1 ? kGold : kNavy * 4, 8);
        reach = 1.5f;
        break;
    }
    case 5: {                                                // since 1938, in order
        for (int i = 0; i < (int)(wide / .40f); ++i) {
            const float x = z.a + .2f + .40f * (float)i, hh = k.g.in(.7f, 1.9f);
            for (float yy = 0; yy < hh; yy += .16f) block(soft, f.at(x + k.g.in(-.015f, .015f), yy + .08f, .19f), f.r * .175f, kUp * .076f, f.n * .15f, kPaper * k.g.in(.62f, .92f));
            k.solid(f, x - .19f, x + .19f, 0, hh, 0, .36f);
        }
        const Face s = u.at(.42f * W, D - 1.3f, u.yonder);
        armchair(k, s, kPea);
        TowerSpot& p = k.spot(s, 0, 0, FolkAct::SitPaper, TowerUse::Home, lives[life].who); p.from = 7; p.to = 23;
        k.act(f, z.a + .4f, .85f, TowerAct::Read, "Pull out a paper from before the war", 660, .6f);
        reach = .95f;
        break;
    }
    case 6: {
        const Face t = u.at(.42f * W, .56f * D, u.yonder);
        teaTable(k, t, .36f, kNavy * 2.2f, true);
        ball(q.glow, t.at(0, .86f, 0), Vec3(.09f, .09f, .09f), Vec3(.35f, .45f, .70f), 6, 12);
        for (float e : { -1.0f, 1.0f }) {
            const Face s{ t.at(e * .72f, 0, 0), t.n * e, t.r * -e, 0 };
            chairAt(k, s, kWalnut);
            if (e > 0) { TowerSpot& p = k.spot(s, 0, 0, FolkAct::SitTable, TowerUse::Home, lives[life].who); p.table = .74f; p.from = 11; p.to = 23; }
        }
        curtain(soft, f, z.a, z.b, .1f, k.box(o).y1 - k.y - .05f, .03f, .05f, .22f, Vec3(.26f, .08f, .24f));
        reach = .8f;
        break;
    }
    case 7: {
        const Face s = u.at(.45f * W, D - 1.3f, u.yonder);
        chairAt(k, s, kOak);
        TowerSpot& p = k.spot(shifted(s, 0, .55f), 0, 0, FolkAct::Sax, TowerUse::Home, lives[life].who); p.from = 13; p.to = 18;
        saxophone(k.w, shifted(f, z.a + .4f, .3f));
        for (int i = 0; i < 3; ++i) bill(k.w, f, z.a + .3f + .55f * (float)i, 1.25f, .42f, .6f, (uint32_t)(number + i));
        crate(wood, f, c - .1f, c + .5f, 0, .62f, .05f, .45f, kWalnut * 1.4f, kNoFoot);          // the gramophone and its horn
        rod(metal, f.at(c + .2f, .64f, .25f), f.at(c + .2f, .65f, .25f), .15f, .15f, kBlack, 16);
        lathe(metal, f.at(c + .2f, .72f, .12f), { { .02f, 0 }, { .04f, .14f }, { .10f, .28f }, { .22f, .38f } }, kBrass, 12);
        k.solid(f, c - .1f, c + .5f, 0, .65f, .05f, .45f);
        break;
    }
    default: {
        const Stretch zz{ z.a + .1f, z.b - .1f };
        books(k.w.h, f, zz.a, zz.b, .9f, 3, .30f, .03f, kOak);
        k.solid(f, z.a, z.b, 0, .78f, .05f, .55f);
        crate(wood, f, z.a, z.b, .74f, .78f, .02f, .55f, kOak * 1.2f, 0);
        for (int i = 0; i < 24; ++i) bar(soft, turnedBack(f), -c - .4f + .10f * (float)(i % 8), -c - .335f + .10f * (float)(i % 8), .782f, .786f, -.48f + .12f * (float)(i / 8), -.40f + .12f * (float)(i / 8), i % 4 == 0 ? kRed : i % 4 == 1 ? kNavy * 4 : i % 4 == 2 ? kBottle * 2 : kGold, 0);
        const Face s = turnedBack(shifted(f, c, .98f));
        chairAt(k, s, kOak);
        TowerSpot& p = k.spot(s, 0, 0, FolkAct::SitTable, TowerUse::Home, lives[life].who); p.table = .78f; p.tableAt = .3f; p.from = 17; p.to = 23;
        reach = 1.5f;
    }
    }
    if (!shallow) oddments(k, u, o, u.gate + .75f, W - .25f, W > 6 && life != 6, number);
    k.act(f, clampf(c - .55f, z.a + .2f, z.b), reach, TowerAct::Visit, lives[life].visit, number, .8f);
}

// ------------------------------------------------------- the floors of rooms ---
void roomFloor(Storey& k, const Ring& r, int use) {
    static const std::vector<int> cuts[4] = { { 1, 1, 2 }, { 1 }, { 2, 1, 1, 1 }, { 1, 2 } }, pairs[2] = { { 2 }, { 2, 3 } };
    int no = (k.n + 1) * 100, i = 0;
    for (int w = 0; w < 4; ++w) {
        std::vector<Bay> all;
        if (w & 1) all = k.bays(w, 5.0f, r.v0, r.v1);
        else {
            float a = k.pier(w, r.u0 + 1.9f), z = k.pier(w, r.u1 - 1.9f);
            if (a < r.u0 + 1.5f) a = k.pier(w, a + 2.2f);     // enough of the corridor for its door
            if (z > r.u1 - 1.5f) z = k.pier(w, z - 2.2f);
            all.push_back({ k.U0, a - .5f * kPart, w, -1, 0 });
            for (const Bay& b : byPanes(k, w, a, z, use == Rooms ? cuts[(k.n + w) % 4] : pairs[(k.n + w / 2) % 2])) all.push_back(b);
            all.push_back({ z + .5f * kPart, k.U1, w, -1, 0 });
        }
        for (size_t j = 0; j < all.size(); ++j, ++i) {
            const bool m = w & 1 ? all[j].a > k.cv : j == 0 || (j + 1 < all.size() && (j & 1));
            ++no;
            if (use == Lived || (use != Rooms && i % 7 == 3) || (use == Rooms && i % 11 == 4 && all[j].b - all[j].a > 3.6f)) livedRoom(k, r, all[j], no, m, (i + k.n * 2) % 9);
            else smallRoom(k, r, all[j], no, m, use == Weekly);
        }
    }
}

// ----------------------------------------------------------------- the dorms ---
void bunks(Storey& k, const Face& f, float a, float b, bool day, int from) {
    const int n = std::max(1, (int)((b - a) / 1.55f));
    for (int i = 0; i < n; ++i) {
        const float x = lerpf(a, b, ((float)i + .5f) / (float)n);
        bed(k.w, shifted(f, x), (i + from) % 3 == 2 ? Bed::Cot : Bed::Bunk, i % 2 ? kSage : kStain * 2.1f);
        if ((i * 7 + from) % 5 < 3) sleeper(k, f, x, 1.0f, .43f, .5f, "lodger", day ? 8.0f : 21.0f, day ? 16.0f : 6.5f);
        if ((i + from) % 3 == 0) sack(k.w, f, x + .72f, 1.7f, .17f, kNavy * 1.8f);
    }
    k.act(f, lerpf(a, b, 1.5f / (float)n) + .78f, 1.0f, TowerAct::Bed, "Take the empty cot", (k.n + 1) * 100 + 90, .7f);
}
void dormFloor(Storey& k, const Looks& l, const Ring& r) {
    RoomLook ward = l.bare; ward.zone = TowerZone::Visitors; ward.f.dress.wall = k.n & 1 ? kPea * 1.3f : kDrab * 1.2f; ward.f.dress.dado = 1.3f; ward.f.dress.dadoCol = k.n & 1 ? kPea * .7f : kStain * 1.6f; ward.f.fa = kLino; ward.f.ground = Ground::Boards; ward.f.grain = .16f; ward.blind = Blind::Roller; ward.cloth = kStain * 2.4f;
    const grand::Three a = grand::three(k, r, 0, ward, ward, "Night clerk", "Dormitory A", "Lockers"), b = grand::three(k, r, 2, ward, l.wet, "Showers", "Dormitory B", "Delousing");
    for (int s = 0; s < 2; ++s) {
        const int o = s ? b.big : a.big, sun = s ? 2 : 0, way = across(sun);
        const Box3 q = k.box(o);
        DoorSpec d = grand::titled(s ? "DORMITORY B" : "DORMITORY A", TowerDoorLook::Ward, 1.2f);
        const float at = s ? q.u1 - 1.6f : q.u0 + 1.6f;
        k.door(o, way, at, d);
        const Face f = k.wall(o, sun), g = k.wall(o, way);
        bunks(k, f, .4f, f.len - .4f, s != 0, s);
        const float x0 = k.x(o, way, s ? q.u0 + .4f : q.u1 - .4f), x1 = k.x(o, way, s ? q.u1 - 3.0f : q.u0 + 3.0f);
        bunks(k, g, std::min(x0, x1), std::max(x0, x1), s != 0, s + 1);
        const float v = .5f * (q.v0 + q.v1);
        for (int i = 0; i < 2; ++i) {                        // a table down the middle, screwed to the floor
            TableLook t; t.hx = 1.2f; t.hz = .34f; t.perSide = 3; t.top = kOak * .9f; t.chair = kOak * .8f; t.who = "lodger";
            if (k.n & 1) dinnerTable(k.w, k.at(lerpf(q.u0, q.u1, i ? .72f : .34f), v, kToFront), t);
            else { lockers(k.w, k.at(lerpf(q.u0, q.u1, i ? .70f : .36f), v, kToFront), -1.4f, 8, kSage * 1.2f, 1.7f); lockers(k.w, k.at(lerpf(q.u0, q.u1, i ? .70f : .36f), v, kToBack), -1.4f, 8, kSage * 1.2f, 1.7f); }
        }
        for (int i = 0; i < 4; ++i) dish(k.w, lerpf(q.u0, q.u1, ((float)i + .5f) / 4.0f), q.y1, v, i == 1 ? 40.0f : 75.0f, kIron * 1.5f, .4f);
        signOver(k.w, g, k.x(o, way, at), 2.35f, .11f, "NO SMOKING IN BED", kPaper, kRed * .8f);
    }
    {
        const Box3 q = k.box(a.left);                        // a dollar, a towel, a number
        const Face c = k.at(.5f * (q.u0 + q.u1), q.v0 + 4.6f, kToBack);
        guichet(k.w, c, -.5f * (q.u1 - q.u0) + 1.0f, .5f * (q.u1 - q.u0) - .05f, 2, kDrab * .8f, kIron * 1.6f, kStain * 1.5f, 2.3f);
        TowerSpot& s = k.spot(c, .7f, -1.05f, FolkAct::Till, TowerUse::Post, "night clerk"); s.table = 1.08f; s.from = 0; s.to = 24;
        k.act(c, .7f, .75f, TowerAct::Desk, "Pay for a cot", 21, .9f);
        rack(k, k.wall(a.left, 0), .8f, k.wall(a.left, 0).len - 2.6f, 1.9f, .4f, 1);
        dish(k.w, .5f * (q.u0 + q.u1), q.y1, q.v0 + 2.4f, 65, kIron, .4f); dish(k.w, .5f * (q.u0 + q.u1), q.y1, q.v1 - 1.8f, 65, kIron, .4f);
    }
    lockerRoom(k, a.right, 2, kPea * 1.3f);
    {
        const Face f = k.wall(b.left, 2), g = k.wall(b.left, 3);
        for (int i = 0; i < 4; ++i) shower(k.w, f, .8f + (f.len - 1.6f) * (float)i / 3.0f);
        for (int i = 0; i < 4; ++i) basin(k.w, g, 1.6f + 1.1f * (float)i, true);
        TowerSpot& s = k.spot(g, 2.7f, .7f, FolkAct::Wipe, TowerUse::Wash, "lodger", true); s.from = 6; s.to = 9;
        k.act(f, .8f, .9f, TowerAct::Bath, "Stand under the cold shower", 0, .7f);
        k.troughs(b.left, 3.4f, 70);
    }
    {                                                        // where coats are cooked
        const Face f = k.wall(b.right, 1);
        NyPart& q = k.part(shifted(f, 4));
        crate(q.of(K::Metal), f, 2.6f, 5.4f, .1f, 2.1f, .1f, 1.5f, kSage * .9f, 0);
        rod(q.of(K::Brushed), f.at(4, 1.1f, 1.5f), f.at(4, 1.1f, 1.58f), .70f, .66f, kSteel * .8f, 20);
        gauge(q, f, 3.0f, 1.75f, 1.5f, .1f); gauge(q, f, 5.0f, 1.75f, 1.5f, .1f);
        rod(q.of(K::Ironwork), f.at(3.2f, 2.1f, .8f), f.at(3.2f, k.top - k.y, .8f), .09f, .09f, kIron * 2, 9);
        k.solid(f, 2.6f, 5.4f, 0, 2.1f, 0, 1.55f, Surface::Metal);
        rail(k.w, shifted(k.wall(b.right, 2), 0, .4f), .5f, k.wall(b.right, 2).len - 2.2f, 16, 7u);
        TowerSpot& s = k.spot(f, 4.6f, 2.0f, FolkAct::OnHips, TowerUse::Work, "attendant", true); s.from = 17; s.to = 24;
        k.act(f, 3.4f, 2.0f, TowerAct::Read, "Read the notice about lice", 631, .8f);
        k.troughs(b.right, 3.4f, 65);
    }
    const int day_ = grand::endRoom(k, r, 1, ward, "Day room"), mend = grand::endRoom(k, r, 3, ward, "Mending");
    {
        const Face f = k.wall(day_, 1);
        const Box3 q = k.box(day_);
        set(k, k.wall(day_, 0), 2.8f, .32f, 1.3f, true);
        crate(k.part(day_).of(K::Wood), k.wall(day_, 0), 2.4f, 3.2f, 1.26f, 1.30f, 0, .6f, kOak, 0);
        for (int i = 0; i < 3; ++i) for (int j = 0; j < 4; ++j) { const Face c = k.at(q.u0 + 1.3f + .85f * (float)j, q.v0 + 2.8f + 1.1f * (float)i, kToFront); chairAt(k, c, kOak * .8f); if ((i + j * 3) % 4 < 2) { TowerSpot& s = k.spot(c, 0, 0, (i + j) % 3 ? FolkAct::Sit : FolkAct::SitDoze, TowerUse::Chat, "lodger"); s.from = 10; s.to = 23; } }
        radiator(k, f, f.len * .3f, 1.0f, kDrab);
        coinPhone(k, k.wall(day_, 2), 1.0f, "Call somebody from the day room", 2);
        dish(k.w, .5f * (q.u0 + q.u1), q.y1, k.cv - 2.6f, 60, kIron, .4f); dish(k.w, .5f * (q.u0 + q.u1), q.y1, k.cv + 2.6f, 60, kIron, .4f);
    }
    {
        const Face f = k.wall(mend, 3);
        const Box3 q = k.box(mend);
        buffet(k.w, shifted(f, 0, .75f), 1.2f, 5.6f, .80f, .70f, K::Wood, kDrab, kOak, 4);
        for (int i = 0; i < 7; ++i) for (float e : { -.06f, .06f }) { const float x = 1.6f + .6f * (float)i; crate(k.part(shifted(f, 3)).of(K::Hide), f, x + e - .045f, x + e + .045f, .80f, .87f, .25f, .52f, kLeather * (.7f + .2f * (float)(i % 3)), 0); crate(k.part(shifted(f, 3)).of(K::Hide), f, x + e - .04f, x + e + .04f, .87f, 1.0f, .25f, .36f, kLeather * (.7f + .2f * (float)(i % 3)), 0); }
        TowerSpot& s = k.spot(f, 3.0f, 1.1f, FolkAct::Counter, TowerUse::Work, "cobbler", true); s.from = 9; s.to = 18; s.table = .82f;
        k.act(f, 4.2f, 1.15f, TowerAct::Shoes, "Have your heels nailed back on", 2, .8f);
        rail(k.w, shifted(k.wall(mend, 2), 0, .5f), .6f, k.wall(mend, 2).len - .6f, 14, 23u);
        dish(k.w, .5f * (q.u0 + q.u1), q.y1, k.cv - 2.6f, 65, kIron, .4f); dish(k.w, .5f * (q.u0 + q.u1), q.y1, k.cv + 2.6f, 65, kIron, .4f);
    }
}

// --------------------------------------------------------------- the mission ---
void missionFloor(Storey& k, const Ring& r) {
    RoomLook hall = look(Vec3(.56f, .54f, .44f), Ground::Checks, kDrab, kSlate * 1.4f, TowerZone::Public);
    hall.f.dress.dado = 1.2f; hall.f.dress.dadoCol = kPea; hall.f.grain = .5f; hall.blind = Blind::Net; hall.cloth = kLinen;
    RoomLook chapel = hall; chapel.f.ground = Ground::Boards; chapel.f.fa = kOak; chapel.f.fb = kOak * .8f; chapel.f.grain = .15f; chapel.f.dress.wall = kCream * .8f; chapel.f.dress.dadoCol = kWalnut * 1.3f; chapel.ambient = .24f;
    const grand::Three a = grand::three(k, r, 0, hall, hall, "Soup kitchen", "Dining hall", "Clothes for all"), b = grand::three(k, r, 2, chapel, hall, "Mission office", "Chapel", "Doctor, Tuesdays");
    {
        const Box3 q = k.box(a.big);
        k.door(a.big, 2, q.u0 + 1.6f, grand::titled("DINING HALL", TowerDoorLook::Ward, 1.3f));
        k.opening(a.big, 3, q.v0 + 1.4f, q.v0 + 5.4f, 2.2f, kDrab * .6f);           // the counter stands in it, on the kitchen's side
        for (int i = 0; i < 3; ++i) for (int j = 0; j < 2; ++j) {
            TableLook t; t.hx = 1.7f; t.hz = .36f; t.perSide = 5; t.top = kPaper * .8f; t.chair = kOak * .8f; t.laid = true; t.who = "at the mission's table";
            dinnerTable(k.w, k.at(q.u0 + 5.8f + 4.9f * (float)i, q.v0 + 2.1f + 3.3f * (float)j, kToFront), t);
        }
        signOver(k.w, k.wall(a.big, 2), k.x(a.big, 2, k.cu + 2), 2.05f, .20f, "EAT FIRST  ASK LATER", kPea * .8f, kPaper);
        for (int i = 0; i < 4; ++i) { TowerSpot& s = k.spot(k.at(q.u0 + 1.55f + .05f * (float)(i % 2), q.v0 + 2.2f + .75f * (float)i, i ? kToFront : kToLeft), 0, 0, i % 2 ? FolkAct::Pockets : FolkAct::Wait, TowerUse::Wait, "in the soup line"); s.from = 11; s.to = 20; }
        k.troughs(a.big, 4, 80);
    }
    {
        const Box3 q = k.box(a.left);
        const Face c = k.at(q.u1 - .30f, q.v0 + 3.4f, kToRight);
        buffet(k.w, c, -2.0f, 1.0f, .95f, .60f, K::Brushed, kSteel, kSteel * 1.1f, 4);
        for (float x : { -1.5f, -.7f, .1f }) { lathe(k.part(c).of(K::Metal), c.at(x, .95f, -.30f), { { .20f, 0 }, { .20f, .32f }, { .21f, .33f }, { .19f, .32f }, { 0, .26f } }, kSteel, 14); rod(k.part(c).of(K::Metal), c.at(x + .1f, 1.2f, -.3f), c.at(x + .22f, 1.42f, -.2f), .008f, .008f, kChrome, 5); }
        TowerSpot& s = k.spot(c, -.7f, -.95f, FolkAct::Counter, TowerUse::Work, "volunteer"); s.from = 11; s.to = 20; s.table = .95f;
        k.act(Face{ c.o, c.r, c.n, 0 }, .1f, .85f, TowerAct::Vend, "Take a bowl of soup", 17, .9f);
        range(k, shifted(k.wall(a.left, 3), 0, .82f), 3.2f, 6.4f, true);
        TowerSpot& z = k.spot(k.wall(a.left, 3), 4.6f, 1.4f, FolkAct::Cook, TowerUse::Work, "cook", true); z.from = 8; z.to = 19; z.table = .9f;
        k.act(k.wall(a.left, 3), 5.6f, 1.4f, TowerAct::Cook, "Stir soup for two hundred", 12, .8f);
        for (int i = 0; i < 3; ++i) sack(k.w, k.wall(a.left, 0), 1.0f + .7f * (float)i, .4f, .26f, kLinen * .8f, "BEANS");
        k.troughs(a.left, 3, 75);
    }
    {
        for (int i = 0; i < 2; ++i) { const Box3 q = k.box(a.right); rail(k.w, k.at(.5f * (q.u0 + q.u1) + .4f, q.v0 + 2.2f + 2.6f * (float)i, kToFront), -2.4f, 2.4f, 22, (uint32_t)(40 + i)); }
        rack(k, k.wall(a.right, 1), 1.0f, 6.0f, 1.9f, .4f, 1);
        TowerSpot& s = k.spot(k.at(k.box(a.right).u0 + 2.0f, k.box(a.right).v1 - 1.9f, kToBack), 0, 0, FolkAct::Bags, TowerUse::Work, "volunteer"); s.from = 10; s.to = 17;
        k.act(k.wall(a.right, 1), 3.5f, .95f, TowerAct::Sort, "Sort coats by size", 13, .9f);
        k.troughs(a.right, 3, 70);
    }
    {
        const Box3 q = k.box(b.big);
        const float v = .5f * (q.v0 + q.v1);
        k.door(b.big, 0, q.u0 + 1.4f, grand::titled("CHAPEL", TowerDoorLook::Timber, 1.3f));
        const Face f = k.at(q.u1 - 2.6f, v, kToLeft);
        for (int i = 0; i < 6; ++i) for (float s : { -1.0f, 1.0f }) {
            const Face p = turnedBack(shifted(f, 0, 2.4f + 1.35f * (float)i));
            const float x0 = s < 0 ? -3.3f : .60f;
            pewRow(k.w, p, x0, x0 + 2.7f, kOak * .9f);
            if ((i * 3 + (s > 0)) % 4 < 2) { TowerSpot& z = k.spot(p, x0 + .8f, .26f, (i & 1) ? FolkAct::SitDoze : FolkAct::Sit, TowerUse::Meet, "in the pews"); z.from = 8; z.to = 21; }
        }
        NyPart& o = k.part(f);
        crate(o.of(K::Varnished), f, -.34f, .34f, 0, 1.12f, -.45f, 0, kWalnut * 1.5f);
        block(o.of(K::Varnished), f.at(0, 1.16f, -.22f), f.r * .38f, kUp * .02f, f.n * .26f + kUp * .08f, kWalnut * 1.8f);
        k.solid(f, -.34f, .34f, 0, 1.15f, -.45f, 0);
        TowerSpot& z = k.spot(f, 0, -.8f, FolkAct::Talk, TowerUse::Work, "preacher"); z.from = 18; z.to = 21;
        // An open hand, painted by somebody who had never been shown how.
        const Face w = k.wall(b.big, 1);
        const float x = .5f * w.len;
        panel(k.part(w).of(K::Moulded), w, x - 1.5f, x + 1.5f, .9f, 2.7f, .012f, kNavy * 2.4f);
        Mesh& h = k.part(w).of(K::Plaster);
        blob(h, w.at(x, 1.45f, .02f), w.r * .30f, kUp * .34f, w.n * .02f, Vec3(.66f, .52f, .34f), 6, 12);
        static const float dx[5] = { -.42f, -.20f, 0.0f, .18f, .34f }, hi[5] = { 1.72f, 2.18f, 2.30f, 2.22f, 2.02f };
        for (int i = 0; i < 5; ++i) beam(h, w.at(x + .55f * dx[i], i ? 1.68f : 1.45f, .02f), w.at(x + dx[i], hi[i], .02f), .045f, Vec3(.66f, .52f, .34f));
        for (int i = 0; i < 14; ++i) { const float t = PI * ((float)i + .5f) / 14.0f; beam(k.part(w).glow, w.at(x + .95f * std::cos(t), 1.55f + .75f * std::sin(t), .02f), w.at(x + 1.15f * std::cos(t), 1.55f + .92f * std::sin(t), .02f), .010f, kGold); }
        const Face p = k.at(q.u1 - 1.3f, q.v1 - 1.5f, kToLeft);
        piano(k.w, p, false);
        k.act(turnedBack(p), 0, .75f, TowerAct::Piano, "Play a hymn, or not a hymn", 7, .9f);
        k.spots(b.big, 4, 75);
    }
    { OfficeLook q; q.desk = Desk::Steel; q.what = "mission sister"; q.books = true; q.from = 8; q.to = 20; privateOffice(k, b.left, 2, 0, q); }
    {
        const Face f = k.wall(b.right, 1), g = k.wall(b.right, 2);
        bed(k.w, shifted(g, 1.4f), Bed::Ward, kLinen);
        desk(k.w, turnedBack(shifted(f, 3.6f, .95f)), 1.3f, Desk::Steel, false);
        cabinets(k.w, k.wall(b.right, 0), .6f, 3, kWhitewash);
        TowerSpot& s = k.spot(shifted(g, 2.7f, 1.2f), 0, 0, FolkAct::Stand, TowerUse::Work, "doctor", false); s.from = 10; s.to = 16;
        k.act(g, 2.35f, 1.7f, TowerAct::Treat, "Let the doctor look at it", 3, .8f);
        k.troughs(b.right, 3, 80);
    }
    const int wait_ = grand::endRoom(k, r, 1, hall, "Letters home"), shave = grand::endRoom(k, r, 3, hall, "Shave and haircut");
    {
        const Face f = k.wall(wait_, 1);
        for (int i = 0; i < 4; ++i) { TowerSpot& s = k.spot(turnedBack(shifted(f, 1.4f + 2.3f * (float)i, 1.02f)), 0, 0, FolkAct::SitRead, TowerUse::Chat, "writing home"); s.table = .76f; s.from = 10; s.to = 20; const Face c = turnedBack(shifted(f, 1.4f + 2.3f * (float)i, 1.02f)); chairAt(k, c, kOak); }
        buffet(k.w, shifted(f, 0, .62f), .4f, f.len - .4f, .76f, .58f, K::Wood, kOak * .8f, kOak * 1.2f, 6);
        for (int i = 0; i < 6; ++i) papers(k.part(shifted(f, .5f * f.len)).of(K::Plaster), f, 1.2f + 1.5f * (float)i, .762f, .3f, 2, (uint32_t)i);
        k.act(k.wall(wait_, 0), 2.6f, .8f, TowerAct::Read, "Read letters nobody came for", 632, .9f);
        pigeonholes(k, k.wall(wait_, 0), 2.6f);
        k.troughs(wait_, 3, 70);
    }
    grand::barberChairs(k, k.wall(shave, 2), 2, kLeather * 1.2f, "barber, unpaid", "Have a shave for nothing", 14);
    k.troughs(shave, 3, 75);
}

// ----------------------------------------------------------- the manager's own ---
void houseFloor(Storey& k, const Looks& l, const Ring& r) {
    RoomLook own = papered(k, true), work = l.bare;
    own.f.dress.wall = Vec3(.50f, .38f, .30f); own.f.dress.crown = .1f; own.f.dress.crownOut = .08f; own.f.ground = Ground::Carpet; own.f.fa = kBottle * .7f; own.f.fb = kBlack; own.blind = Blind::Net; own.cloth = kLinen;
    RoomLook kit = own; kit.f.ground = Ground::Checks; kit.f.fa = kTileWhite * .8f; kit.f.fb = kRed * .5f; kit.f.dress.wall = kCream * .85f; kit.f.grain = .4f;
    const grand::Three a = grand::three(k, r, 0, own, kit, "Manager's kitchen", "Manager's parlour", "Manager's bedroom"), b = grand::three(k, r, 2, work, work, "Boiled linen", "Laundry", "Repairs");
    char text[24];
    std::snprintf(text, sizeof text, "MANAGER  RING ONCE");
    DoorSpec front = grand::titled(text, TowerDoorLook::Flat);
    k.door(a.big, 2, k.cu - 3.0f, front);
    k.act(k.wall(r.front, 0), k.x(r.front, 0, k.cu - 3.0f + .75f), .6f, TowerAct::Bell, "Ring once", 201, .7f);
    DoorSpec in; in.casing = kWalnut * 1.4f;
    k.door(a.left, 1, k.box(a.left).v0 + 5.4f, in);
    k.door(a.right, 3, k.box(a.right).v0 + 5.4f, in);
    {
        const Box3 q = k.box(a.big);
        const Face w = k.wall(a.big, 0), back = k.wall(a.big, 2);
        rug(k.w, k.cu - 4.6f, k.cu + 1.4f, q.v0 + 1.6f, q.v0 + 5.4f, k.y, kRed * .5f, kGold * .6f);
        const Face s = k.at(k.cu - 1.6f, q.v0 + 5.2f, kToFront);
        sofa(k.w, s, 2.2f, kPea * 1.2f);
        for (float x : { -.6f, .6f }) { TowerSpot& z = k.spot(s, x, .1f, x < 0 ? FolkAct::SitDoze : FolkAct::Sit, TowerUse::Home, x < 0 ? "manager's husband" : "manager's mother"); z.from = 18; z.to = 23; }
        const float tx = k.x(a.big, 0, k.pier(0, k.cu - 1.6f));
        crate(k.part(shifted(w, tx)).of(K::Varnished), w, tx - .5f, tx + .5f, .1f, .55f, .10f, .55f, kWalnut * 1.4f, 0);
        k.solid(w, tx - .5f, tx + .5f, 0, .6f, .05f, .55f);
        set(k, w, tx, .32f, .55f, true);
        TableLook t; t.hx = .8f; t.hz = .45f; t.perSide = 2; t.top = kWalnut * 1.5f; t.chair = kWalnut * 1.5f; t.laid = true; t.who = "family supper";
        dinnerTable(k.w, k.at(k.cu + 5.6f, q.v0 + 3.0f, kToFront), t);
        dresser(k, back, k.x(a.big, 2, k.cu + 5.8f), 1.5f, kWalnut * 1.4f, true);
        for (int i = 0; i < 6; ++i) painting(k.w.h, back, k.x(a.big, 2, k.cu + 2.0f - .55f * (float)i), 1.45f + .2f * (float)(i % 2), .36f, .28f, Picture::Portrait, kGold);
        writingDesk(k, back, k.x(a.big, 2, k.cu - 6.8f), kWalnut * 1.4f, "manager", 9, 13);
        k.act(back, k.x(a.big, 2, k.cu - 5.9f), .8f, TowerAct::Read, "Look in the book of who owes", 633, .7f);
        // Her mother's piano, and under it the whole of the boy's railway.
        const Face p = k.at(q.u0 + 1.2f, q.v0 + 2.6f, kToRight);
        piano(k.w, p, false);
        k.act(turnedBack(p), 0, .75f, TowerAct::Piano, "Play something for her mother", 8, .9f);
        books(k.w.h, k.wall(a.big, 1), .5f, 2.4f, 0, 5, .34f, .035f, kWalnut * 1.4f);
        const Vec3 m = k.w.h.at(k.cu - 6.2f, k.y, q.v0 + 5.6f);
        NyPart& rails = k.w.h.things.at(m);
        for (int i = 0; i < 26; ++i) {
            auto on = [&](float t, float rr) { return m + k.t.plan.r * (1.15f * rr * std::cos(t)) + k.t.plan.in * (.75f * rr * std::sin(t)) + kUp * .02f; };
            const float t0 = TWO_PI * (float)i / 26.0f, t1 = TWO_PI * (float)(i + 1) / 26.0f;
            for (float rr : { .95f, 1.03f }) beam(rails.of(K::Brushed), on(t0, rr), on(t1, rr), .005f, kSteel);
            beam(rails.of(K::Varnished), on(t0, .92f) - kUp * .008f, on(t0, 1.06f) - kUp * .008f, .008f, kWalnut);
            if (i < 5) block(rails.of(K::Enamel), on(.5f * (t0 + t1), .99f) + kUp * .05f, normalize(on(t1, 1) - on(t0, 1)) * .10f, kUp * .04f, normalize(cross(on(t1, 1) - on(t0, 1), kUp)) * .035f, i == 4 ? kBlack * 1.5f : i % 2 ? kRed : kBottle * 1.4f);
        }
        for (int i = 0; i < 2; ++i) { const Face c = k.at(k.cu - 3.6f + 4.0f * (float)i, q.v0 + 3.0f, i ? kToLeft : kToRight); armchair(k, c, i ? kStain * 2.2f : kRed * .6f); }
        for (float u : { -5.0f, 0.0f, 5.0f }) downlight(k.w, k.cu + u, q.y1, q.v0 + 3.6f, 70);
    }
    {
        const Face f = k.wall(a.left, 3);
        range(k, shifted(f, 0, .82f), 1.4f, 2.6f, false);
        buffet(k.w, shifted(f, 0, .64f), 2.7f, 5.6f, .90f, .62f, K::Wood, kSage, kPaper, 4);
        crate(k.part(shifted(f, 6.2f)).of(K::Metal), f, 5.75f, 6.5f, .05f, 1.65f, .05f, .72f, kPaper, 0);
        k.solid(f, 5.75f, 6.5f, 0, 1.65f, 0, .72f, Surface::Metal);
        TowerSpot& s = k.spot(f, 2.0f, 1.4f, FolkAct::Cook, TowerUse::Home, "manager", true); s.from = 17; s.to = 18.5f; s.table = .9f;
        k.act(f, 6.1f, 1.15f, TowerAct::Vend, "Look in the icebox", 18, .7f);
        const Face c = k.at(k.box(a.left).u0 + 3.6f, k.box(a.left).v0 + 1.8f, kToRight);
        teaTable(k, c, .42f, kRed * .9f, true);
        for (float e : { -1.0f, 1.0f }) { const Face h{ c.at(0, 0, e * .8f), c.r * -e, c.n * -e, 0 }; chairAt(k, h, kPaper * .8f); }
        k.troughs(a.left, 3.6f, 70);
    }
    {
        const Face f = k.wall(a.right, 1), g = k.wall(a.right, 2);
        bed(k.w, shifted(f, 2.2f), Bed::Hotel, kRed * .6f);
        nightTable(k, f, 3.4f, kWalnut * 1.4f, kLinen, true);
        sleeper(k, f, 2.2f, 1, .82f, .66f, "manager", 23.5f, 6);
        rug(k.w, k.box(a.right).u0 + .4f, k.box(a.right).u1 - .3f, k.box(a.right).v0 + .3f, k.box(a.right).v1 - 1.3f, k.y, kBottle * .8f, kRed * .5f);
        wardrobe(k, g, g.len - 2.3f, g.len - .5f, kWalnut * 1.3f, false, 5u);
        k.act(g, g.len - 1.4f, 1.0f, TowerAct::Safe, "Feel along the top of the wardrobe", 190, .7f);
        dresser(k, f, 5.6f, 1.2f, kWalnut * 1.3f, true);
        k.spots(a.right, 3.4f, 55);
    }
    {                                                        // two machines, and lines from wall to wall
        const Box3 q = k.box(b.big);
        k.door(b.big, 0, k.cu - 3.0f, grand::titled("LAUNDRY", TowerDoorLook::Steel));
        const Face f = k.wall(b.big, 2);
        for (int i = 0; i < 4; ++i) {
            const Face c = shifted(f, 1.4f + 1.15f * (float)i, .75f);
            crate(k.part(c).of(K::Metal), c, -.40f, .40f, 0, .95f, -.70f, 0, kPaper * .9f, kNoFoot);
            rod(k.part(c).of(K::Brushed), c.at(0, .5f, 0), c.at(0, .5f, .04f), .24f, .22f, kSteel, 16);
            rod(k.part(c).of(K::Moulded), c.at(0, .5f, .041f), c.at(0, .5f, .045f), .18f, .18f, i == 2 ? kRed * .5f : kSlate, 14);
            k.solid(c, -.40f, .40f, 0, .95f, -.70f, .05f, Surface::Metal);
        }
        for (float x : { 6.6f, 8.0f }) { const Face c = shifted(f, x, .8f); crate(k.part(c).of(K::Stone), c, -.62f, .62f, .30f, .90f, -.70f, 0, kConcrete * 1.1f, kNoFoot); crate(k.part(c).of(K::Ironwork), c, -.52f, .52f, .86f, .905f, -.60f, -.10f, Vec3(.26f, .32f, .33f), 0); for (float e : { -.5f, .5f }) beam(k.part(c).of(K::Ironwork), c.at(e, 0, -.35f), c.at(e, .3f, -.35f), .03f, kIron); k.solid(c, -.62f, .62f, 0, .9f, -.70f, 0, Surface::Stone); }
        k.act(f, 6.6f, 1.45f, TowerAct::Wash, "Scrub a sheet for a quarter", 15, .8f);
        TowerSpot& s = k.spot(f, 8.0f, 1.4f, FolkAct::Wipe, TowerUse::Work, "laundress", true); s.from = 7; s.to = 16; s.table = .85f;
        for (int i = 0; i < 3; ++i) {
            const float v = q.v0 + 2.6f + 1.3f * (float)i;
            NyPart& p = k.w.h.things.at(k.w.h.at(k.cu + 4, k.y, v));
            rod(p.of(K::Metal), k.w.h.at(q.u0, k.y + 2.3f, v), k.w.h.at(q.u1, k.y + 2.3f, v), .006f, .006f, kLinen, 4);
            const Face c = k.at(k.cu + 4.4f, v, kToFront);
            for (int j = 0; j < 3; ++j) curtain(k.part(c).of(K::Linen), c, -3.6f + 2.4f * (float)j, -1.6f + 2.4f * (float)j, 1.05f, 2.3f, 0, .05f, .45f, (i + j) % 3 == 1 ? Vec3(.44f, .50f, .52f) : kLinen * .9f, true);
        }
        const Face t = k.at(k.cu - 5.0f, q.v0 + 4.2f, kToFront);    // what is dry gets folded; what is folded gets counted
        buffet(k.w, shifted(t, 0, .5f), -2.4f, 2.4f, .86f, 1.0f, K::Wood, kDrab * .8f, kPaper * .9f, 4);
        for (int j = 0; j < 7; ++j) for (int h = 0; h < 2 + (j * 3) % 5; ++h) crate(k.part(t).of(K::Linen), t, -2.2f + .62f * (float)j, -1.7f + .62f * (float)j, .86f + .05f * (float)h, .905f + .05f * (float)h, -.24f, .24f, j % 3 == 1 ? Vec3(.44f, .50f, .52f) : kLinen * .9f, kNoFoot);
        TowerSpot& fold = k.spot(t, .6f, .95f, FolkAct::Counter, TowerUse::Work, "chambermaid", true); fold.from = 8; fold.to = 15; fold.table = .88f;
        for (int j = 0; j < 4; ++j) basket(k, f, 10.2f + 1.3f * (float)j, .7f + .3f * (float)(j % 2), j % 2 ? kLinen : Vec3(.44f, .50f, .52f));
        k.troughs(b.big, 4, 75);
    }
    storeRoom(k, b.left, 0, 1);
    {
        const Face f = k.wall(b.right, 1);
        buffet(k.w, shifted(f, 0, .8f), 1.4f, 6.4f, .90f, .75f, K::Wood, kOak * .7f, kOak, 5);
        for (int i = 0; i < 4; ++i) { const Face t = shifted(f, 2.0f + 1.0f * (float)i, .4f, .9f); lathe(k.part(t).of(K::Chrome), t.o, { { .03f, 0 }, { .03f, .12f }, { .06f, .14f }, { .06f, .18f }, { 0, .18f } }, i % 2 ? kBrass : kChrome, 9); rod(k.part(t).of(K::Chrome), t.at(0, .13f, 0), t.at(.16f, .10f, .05f), .016f, .014f, kChrome, 6); }
        for (int i = 0; i < 3; ++i) toilet(k.w, k.wall(b.right, 2), 1.2f + .9f * (float)i);
        TowerSpot& s = k.spot(f, 3.4f, 1.2f, FolkAct::Counter, TowerUse::Work, "handyman", true); s.from = 8; s.to = 18; s.table = .9f;
        k.troughs(b.right, 3.4f, 75);
    }
    const int off = grand::endRoom(k, r, 1, work, "Rent office"), trunks = grand::endRoom(k, r, 3, work, "Held for rent");
    { OfficeLook q; q.desk = Desk::Steel; q.what = "bookkeeper"; q.sofa = true; q.from = 9; q.to = 17; privateOffice(k, off, 1, 3, q); }
    k.act(k.wall(off, 0), 1.4f, .8f, TowerAct::Safe, "Try the tin box", 191, .7f);
    {                                                        // what was left behind instead of money
        const Face f = k.wall(trunks, 3);
        rack(k, f, .8f, f.len - .8f, 2.0f, .5f, 0);
        for (int i = 0; i < 5; ++i) suitcase(k, k.wall(trunks, 0), .8f + .8f * (float)i, .3f, i % 2 ? kLeather * 1.3f : kNavy * 2, i == 3);
        doubleBass(k.w, shifted(k.wall(trunks, 2), 1.0f, .5f));
        k.act(f, 5.0f, 1.0f, TowerAct::Read, "Go through a dead man's suitcase", 634, .9f);
        k.troughs(trunks, 3, 60);
    }
}

// --------------------------------------------------------- where the rain is ---
void leakFloor(Storey& k, const Ring& r) {
    int i = 0, no = (k.n + 1) * 100;
    for (int w = 0; w < 4; ++w) for (const Bay& b : w & 1 ? k.bays(w, 5.0f, r.v0, r.v1) : row(k, r, w, 4.5f)) {
        const Unit u = unitOf(k, r, b, (i & 1) != 0);
        const float W = u.wide(), D = u.deep;
        RoomLook q = papered(k, false); q.blind = i % 3 ? Blind::None : Blind::Paper; q.zone = TowerZone::Staff; q.ambient = .3f; q.bare = i % 4 == 1; q.f.dress.wall = q.f.dress.wall * .75f;
        const int o = u.room(0, W, 0, D, q, "Closed room");
        const int kind = i++ % 6;
        ++no;
        char text[24];
        k.door(o, u.way, u.A(u.gate), keyed(no, kind == 5, text));
        const Face y = k.wall(o, u.yonder), h = k.wall(o, u.hither), sun = k.wall(o, u.sun);
        for (int j = 0; j < 3; ++j) stain(k, j % 2 ? y : h, u.along(o, j % 2 ? u.yonder : u.hither, 1.2f + .8f * (float)j), 2.3f - .3f * (float)j, .34f + .1f * (float)(j % 2));
        const int n = 1 + k.g.n(3);
        for (int j = 0; j < n; ++j) { const Vec3 p = planAt(u, clampf(1.5f + .9f * (float)j, .5f, W - .5f), clampf(D - 1.0f - 1.1f * (float)(j % 2), 1.6f, D)); bucket(k, k.w.h.at(p.x, k.y, p.z), true); }
        for (int j = 0; j < 5; ++j) {                        // plaster that has come down
            const Vec3 p = planAt(u, k.g.in(.3f, W - .3f), k.g.in(1.6f, D - .3f));
            block(k.w.h.things.at(k.w.h.at(p.x, k.y, p.z)).of(K::Plaster), k.w.h.at(p.x, k.y + .02f, p.z), k.t.plan.r * k.g.in(.05f, .14f), kUp * .015f, k.t.plan.in * k.g.in(.04f, .12f), kWhitewash * .8f);
        }
        if (kind == 0 || kind == 3) {                        // a bed that was not worth carrying down
            bed(k.w, shifted(sun, u.along(o, u.sun, W - .6f)), Bed::Cot, kStain * 1.8f);
            if (kind == 3) { TowerSpot& s = sleeper(k, sun, u.along(o, u.sun, W - .6f), towardDoor(u, o, u.sun, W - .6f, W - 1.6f), .43f, .48f, "somebody who should not be here", 20, 9); s.use = TowerUse::Bed; k.act(sun, u.along(o, u.sun, W - 1.35f), 1.6f, TowerAct::Visit, "Say you will not tell anybody", no, .7f); }
        } else if (kind == 1) {
            basin(k.w, h, u.along(o, u.hither, 1.8f), false);
            k.act(h, u.along(o, u.hither, 1.8f), .8f, TowerAct::Wash, "Try the tap", 16, .6f);
        } else if (kind == 2) {                              // all the other mattresses, in here, on end
            for (int j = 0; j < 5; ++j) { const float x = u.along(o, u.yonder, D - .4f); block(k.part(shifted(y, x)).of(K::Linen), y.at(.5f * (u.along(o, u.yonder, 1.6f) + u.along(o, u.yonder, D - .3f)), .95f, .16f + .15f * (float)j), y.r * .45f, kUp * .94f + y.n * .05f, y.n * .06f, j % 2 ? kLinen * .75f : Vec3(.44f, .46f, .50f)); }
            k.solid(y, .5f * (u.along(o, u.yonder, 1.6f) + u.along(o, u.yonder, D - .3f)) - .5f, .5f * (u.along(o, u.yonder, 1.6f) + u.along(o, u.yonder, D - .3f)) + .5f, 0, 1.8f, 0, .9f);
        } else if (kind == 4) {
            const Stretch z = stretch(u, o, u.yonder, 1.0f, D - .6f);
            bill(k.w, y, .5f * (z.a + z.b), 1.3f, .4f, .55f, 12u);
            k.act(y, .5f * (z.a + z.b), .8f, TowerAct::Read, "Read the inspector's paper", 635, .7f);
        }
        if (i % 3 == 0) { const Vec3 p = planAt(u, .5f * W, .5f * D); bareBulb(k, p.x, p.z, k.box(o).y1, 40); }
        else { const Vec3 p = planAt(u, .5f * W, .6f * D); k.lamp(p.x, 2.2f, p.z, 14, 5, Vec3(.55f, .65f, .85f)); }
    }
    for (int hall : { r.front, r.back }) {
        const Box3 b = k.box(hall);
        for (int j = 0; j < 4; ++j) bucket(k, k.w.h.at(lerpf(b.u0 + 1, b.u1 - 1, ((float)j + .5f) / 4.0f), k.y, b.v0 + (j % 2 ? .35f : 1.5f)), j != 2);
        TowerSpot& s = k.spot(k.at(k.cu + 5.5f, .5f * (b.v0 + b.v1), kToRight), 0, 0, FolkAct::Gaze, TowerUse::Patrol, "handyman"); s.from = 9; s.to = 17;
    }
    const Face f = k.wall(r.front, 0);
    k.act(f, k.x(r.front, 0, k.cu + 6.5f), .7f, TowerAct::Water, "Empty the buckets", 3, .9f);
}

// ------------------------------------------------------------- under the roof ---
void atticFloor(Storey& k, const Ring& r) {
    int i = 0;
    for (int w = 0; w < 4; ++w) for (const Bay& b : w & 1 ? k.bays(w, 5.0f, r.v0, r.v1) : row(k, r, w, 6.0f)) {
        static const char* const names[] = { "Pigeon man's store", "Drying room", "Guitar room", "Roof club", "Darkroom", "Paint and tar", "Old sign", "Aerial man" };
        const Unit u = unitOf(k, r, b, (i & 1) != 0);
        const float W = u.wide(), D = u.deep;
        RoomLook q = papered(k, false); q.zone = TowerZone::Visitors; q.f.ground = Ground::Boards; q.blind = Blind::None; q.bare = i % 2 == 0;
        const int kind = i++ % 8, o = u.room(0, W, 0, D, q, names[kind]);
        k.door(o, u.way, u.A(u.gate), grand::titled(names[kind], TowerDoorLook::Timber, .85f));
        const Face y = k.wall(o, u.yonder), h = k.wall(o, u.hither), sun = k.wall(o, u.sun);
        const Stretch z = stretch(u, o, u.yonder, .5f, D - .5f);
        const float c = .5f * (z.a + z.b);
        const Vec3 mid = planAt(u, .5f * W, .5f * D);
        bareBulb(k, mid.x, mid.z, k.box(o).y1, 65);
        auto who = [&](TowerSpot& s, float from, float to) { s.from = from; s.to = to; };
        switch (kind) {
        case 0:                                              // grain, rings, a cup won in a race
            rack(k, y, z.a, z.b, 1.9f, .4f, 0);
            for (int j = 0; j < 4; ++j) sack(k.w, h, u.along(o, u.hither, 1.9f + .62f * (float)j), .3f, .25f, kLinen * .8f, "CORN");
            who(k.spot(y, c, .95f, FolkAct::Shelf, TowerUse::Chat, "pigeon keeper", true), 6, 19);
            k.act(y, c + .5f, .95f, TowerAct::Read, "Look at the rings of lost birds", 636, .8f);
            break;
        case 1:
            for (int j = 0; j < 3; ++j) {
                const Face f = u.at(.5f * W + .3f, 1.9f + 1.1f * (float)j, u.sun);
                rod(k.part(f).of(K::Metal), f.at(-.5f * W + .5f, 2.25f, 0), f.at(.5f * W - .5f, 2.25f, 0), .006f, .006f, kLinen, 4);
                for (int x = 0; x < (int)((W - 2.0f) / 1.1f); ++x) curtain(k.part(f).of(K::Linen), f, -.5f * W + .9f + 1.1f * (float)x, -.5f * W + 1.75f + 1.1f * (float)x, x % 2 ? 1.3f : 1.0f, 2.25f, 0, .04f, .3f, x % 3 == 0 ? kLinen * .9f : x % 3 == 1 ? kNavy * 3 : Vec3(.50f, .30f, .26f), true);
            }
            who(k.spot(u.at(.5f * W, 1.3f, u.way), 0, 0, FolkAct::Bags, TowerUse::Chat, "tenant with washing"), 9, 17);
            break;
        case 2: {
            const Face s = u.at(.5f * W, D - 1.2f, u.way);
            crate(k.part(s).of(K::Wood), s, -.25f, .25f, 0, .45f, -.18f, .18f, kOak);
            k.solid(s, -.25f, .25f, 0, .45f, -.18f, .18f);
            who(k.spot(shifted(s, .6f, .3f), 0, 0, FolkAct::Guitar, TowerUse::Chat, "guitar player"), 16, 24);
            for (float e : { -1.1f, 1.1f }) if (std::fabs(e) < .5f * W - .5f) { const Face t = turnedBack(shifted(s, e, 1.5f)); chairAt(k, t, kOak * .8f); who(k.spot(t, 0, 0, FolkAct::SitDrink, TowerUse::Chat, "friend"), 18, 24); }
            speaker(k.w, y, z.b - .5f, 0, .6f, .9f, .4f, 2);
            k.solid(y, z.b - .8f, z.b - .2f, 0, .9f, 0, .4f);
            break;
        }
        case 3: {                                            // everyone with a reason to go up there
            const Face t = u.at(.5f * W + .2f, .5f * D + .2f, u.sun);
            teaTable(k, t, .48f, kOak * .9f, false);
            for (int s = 0; s < 4; ++s) { const Face e = turnedBack(shifted(u.at(.5f * W + .2f, .5f * D + .2f, s), 0, .84f)); chairAt(k, e, s % 2 ? kPaper * .7f : kOak * .8f); TowerSpot& p = k.spot(e, 0, 0, s % 2 ? FolkAct::SitTable : FolkAct::SitDrink, TowerUse::Chat, "roof club"); p.table = .74f; p.group = 910; who(p, 17, 1); }
            for (int j = 0; j < 5; ++j) bottleAt(k.part(t).of(K::Metal), t.at(-.2f + .1f * (float)j, .745f, .12f - .07f * (float)(j % 3)), .22f, j % 2 ? kBottle * 2 : Vec3(.40f, .22f, .06f));
            k.act(h, u.along(o, u.hither, 1.6f), .7f, TowerAct::Read, "Read the rules of the roof", 637, .7f);
            bill(k.w, h, u.along(o, u.hither, 1.6f), 1.3f, .4f, .55f, 31u);
            break;
        }
        case 4: {                                            // red light, wet paper on a string
            // Black felt over every window: across the sun's side, and along the wall yonder where a corner has windows too.
            const Stretch felt = stretch(u, o, u.sun, .15f, W - .15f), side = stretch(u, o, u.yonder, .15f, D - .15f);
            Mesh& dark = k.part(shifted(sun, .5f * (felt.a + felt.b))).of(K::Plaster);
            const float high = k.box(o).y1 - k.y - .12f;
            curtain(dark, sun, felt.a, felt.b, .5f, high, .03f, .02f, .30f, kBlack * 1.2f);
            curtain(dark, y, side.a, side.b, .5f, high, .03f, .02f, .30f, kBlack * 1.2f);
            buffet(k.w, shifted(y, 0, .65f), z.a, z.b, .88f, .62f, K::Wood, kDrab * .7f, kSlate, 3);
            NyPart& p = k.part(shifted(y, c));
            for (int j = 0; j < 3; ++j) { const float x = lerpf(z.a + .35f, z.b - .35f, .5f * (float)j); crate(p.of(K::Plaster), y, x - .2f, x + .2f, .88f, .93f, .15f, .48f, j == 1 ? kPaper : kSteel, 0); bar(p.of(K::Metal), y, x - .17f, x + .17f, .93f, .934f, .18f, .45f, Vec3(.18f, .06f, .05f), 0); }
            rod(p.of(K::Metal), y.at(z.a, 1.75f, .3f), y.at(z.b, 1.75f, .3f), .004f, .004f, kLinen, 3);
            for (int j = 0; j < 7; ++j) block(p.of(K::Paper), y.at(lerpf(z.a + .2f, z.b - .2f, (float)j / 6.0f), 1.62f, .3f), y.r * .10f, kUp * .12f, y.n * .003f, j % 2 ? kPaper * .7f : kSlate * 2);
            ball(p.glow, y.at(c, 2.1f, .15f), Vec3(.05f, .06f, .05f), Vec3(1.0f, .08f, .04f), 4, 8);
            const Vec3 e = k.t.inPlan(y.at(c, 0, .7f)); k.lamp(e.x, 2.0f, e.z, 60, 5, Vec3(1.0f, .10f, .05f));
            who(k.spot(y, c, 1.05f, FolkAct::Counter, TowerUse::Chat, "photographer", true), 19, 2);
            k.act(y, c + .6f, 1.1f, TowerAct::Read, "Look at what is drying", 638, .7f);
            break;
        }
        case 5:
            for (int j = 0; j < 6; ++j) { const Vec3 p = y.at(lerpf(z.a + .3f, z.b - .3f, (float)j / 5.0f), 0, .3f); lathe(k.part(shifted(y, c)).of(K::Metal), p, { { .16f, 0 }, { .16f, .36f }, { .17f, .37f }, { 0, .36f } }, j % 3 == 0 ? kBlack * 1.6f : j % 3 == 1 ? kSteel * .7f : kRed * .6f, 11); }
            k.solid(y, z.a, z.b, 0, .4f, .1f, .5f);
            crates(k.w, h, u.along(o, u.hither, D - 1.1f), .4f, 2, 3, kOak, 5);
            break;
        case 6: {                                            // letters taken down when half of them went dark
            static const char* const letter[] = { "T", "A", "R", "R" };
            for (int j = 0; j < 4 && .9f + .9f * (float)j < z.b - z.a; ++j) neon(k.part(shifted(y, c)), y, z.a + .55f + .9f * (float)j, .15f, 1.0f, letter[j], .15f + .05f * (float)(j % 2), j == 2 ? kRed * 1.3f : Vec3(.20f, .08f, .07f), .12f);
            k.act(y, c, .9f, TowerAct::Breaker, "See if the old sign still lights", 10, .8f);
            break;
        }
        default: {
            rack(k, y, z.a, z.b, 1.8f, .4f, 0);
            for (int j = 0; j < 4; ++j) { const Face f = shifted(sun, .5f + .3f * (float)j, .2f); rod(k.part(f).of(K::Metal), f.o, f.at(.1f, 2.4f, -.1f), .012f, .012f, kSteel, 5); for (int a = 0; a < 4; ++a) rod(k.part(f).of(K::Metal), f.at(-.2f + .1f, 1.5f + .22f * (float)a, 0), f.at(.3f, 1.5f + .22f * (float)a, 0), .006f, .006f, kChrome, 4); }
            who(k.spot(y, c, .95f, FolkAct::Shelf, TowerUse::Work, "aerial man", true), 10, 18);
        }
        }
    }
}

// ------------------------------------------------------------- the ground floor ---
void groundOf(Storey& k) {
    const Looks l = looksOf(k);
    GroundLook g;
    g.lobbyWide = 24;
    g.lobby = look(Vec3(.36f, .34f, .24f), Ground::Checks, kDrab * 1.1f, kSlate, TowerZone::Public);
    g.lobby.f.dress.dado = 1.5f; g.lobby.f.dress.dadoCol = kWalnut; g.lobby.f.dress.dadoSkin = K::Varnished; g.lobby.f.grain = .35f; g.lobby.ambient = .24f;
    g.hall = l.bare; g.back = l.bare;
    g.left = "Lunch counter"; g.right = "Residents' parlour";
    g.leftLook = look(kTileWhite * .8f, Ground::Checks, kRed * .5f, kTileWhite * .7f, TowerZone::Public); g.leftLook.f.dress.dado = 1.2f; g.leftLook.f.dress.dadoCol = kRed * .55f; g.leftLook.f.grain = .4f;
    g.rightLook = look(Vec3(.42f, .36f, .24f), Ground::Carpet, kPea * .6f, kStain, TowerZone::Public); g.rightLook.f.dress.dado = 1.0f; g.rightLook.f.dress.dadoCol = kWalnut;
    g.metal = kIron * 2.0f;
    const GroundPlan p = groundFloor(k, g, { "Card room", "Boiler", "Baggage", "Linen" });
    Storey::Services s = washrooms(k, l.wet, g.lobby, l.stair);
    s.look.zone = TowerZone::Public;
    k.core(s);

    const Box3 b = k.box(p.lobby);
    const Face east = k.wall(p.lobby, 1), west = k.wall(p.lobby, 3), back = k.wall(p.lobby, 2);
    {                                                        // the cage, and a man in it since eleven last night
        const float x = k.x(p.lobby, 1, b.v0 + 7.6f), a = x - 2.0f, z = x + 2.0f;
        const Face c = shifted(east, 0, 2.3f);
        guichet(k.w, c, a, z, 2, kWalnut * 1.2f, kIron * 1.8f, kStain * 1.6f, 2.45f);
        NyPart& q = k.part(shifted(c, z));
        for (int j = 0; j < 12; ++j) rod(q.of(K::Ironwork), east.at(a, 0, .15f + .185f * (float)j), east.at(a, 2.45f, .15f + .185f * (float)j), .010f, .010f, kIron * 1.8f, 5);
        crate(q.of(K::Ironwork), east, a - .02f, a + .02f, 2.42f, 2.47f, 0, 2.3f, kIron * 1.8f, 0);
        k.solid(east, a - .03f, a + .03f, 0, 2.45f, 0, 2.3f, Surface::ThinMetal);
        keyRack(k, east, a + .3f, z - .5f, 1.0f, 6, kWalnut * 1.4f);
        TowerSpot& w = k.spot(c, x - .7f, -1.0f, FolkAct::Till, TowerUse::Post, "desk clerk"); w.table = 1.08f; w.from = 0; w.to = 24;
        k.act(c, x - .7f, .8f, TowerAct::Desk, "Take a room, cash first", 20, 1.0f);
        signOver(k.w, east, x, 2.5f, .14f, "CASH  NO CREDIT", kPaper, kRed);
        clockOn(k.w, east, x + 1.7f, 2.3f, .18f);
        bareBulb(k, b.u1 - 1.2f, b.v0 + 7.6f, b.y1, 60);
    }
    radiator(k, west, k.x(p.lobby, 3, b.v0 + 7.4f), 1.5f, kDrab);
    for (int i = 0; i < 3; ++i) {                            // three armchairs round the radiator, never empty
        const Face c = k.at(b.u0 + 1.7f, b.v0 + 6.0f + 1.25f * (float)i, kToLeft);
        armchair(k, c, i == 1 ? kPea : kLeather * 1.1f);
        TowerSpot& w = k.spot(c, 0, 0, i == 1 ? FolkAct::SitDoze : FolkAct::SitPaper, TowerUse::Chat, "permanent guest"); w.from = 9; w.to = 23;
    }
    coinPhone(k, back, k.x(p.lobby, 2, b.u0 + 1.4f), "Use the coin telephone", 2);
    vending(k, back, k.x(p.lobby, 2, b.u1 - 1.3f), 1);
    bill(k.w, back, k.x(p.lobby, 2, b.u0 + 2.4f), 1.3f, .5f, .7f, 77u);
    board(k.w, west, k.x(p.lobby, 3, b.v0 + 9.6f), 1.2f, .9f, .8f, false);
    k.act(west, k.x(p.lobby, 3, b.v0 + 9.6f), .8f, TowerAct::Read, "Read the notices", 639, .8f);
    column(k.part(p.lobby).of(K::Stone), k.w.h.at(k.cu - 4.6f, k.y, b.v0 + 5.6f), b.y1 - k.y, .26f, Capital::Leaves, kDrab * 1.3f, 12);
    column(k.part(p.lobby).of(K::Stone), k.w.h.at(k.cu + 4.6f, k.y, b.v0 + 5.6f), b.y1 - k.y, .26f, Capital::Leaves, kDrab * 1.3f, 12);
    for (float u : { -4.6f, 4.6f }) k.w.s.solid(k.cu + u - .27f, k.cu + u + .27f, k.y, b.y1, b.v0 + 5.33f, b.v0 + 5.87f);
    shrub(k.w, k.w.h.at(k.cu + 5.6f, k.y, b.v0 + 5.6f), 1.2f, .26f, kDrab, kLeafCol * .7f);
    for (int i = 0; i < 6; ++i) { const bool on = i != 4; if (on) dish(k.w, lerpf(b.u0, b.u1, ((float)(i % 3) + .5f) / 3.0f), b.y1, b.v0 + (i < 3 ? 3.0f : 7.8f), 80, kIron * 1.4f, .4f); }
    neon(k.part(k.wall(p.lobby, 0)), k.wall(p.lobby, 0), k.x(p.lobby, 0, b.u1 - 2.6f), 2.75f, .22f, "TARRANT", .08f, kNeonPink);
    {                                                        // it was a grand hotel for eleven years, and this stood in it
        const Vec3 o = k.w.h.at(k.cu, k.y, b.v0 + 5.2f);
        NyPart& q = k.w.h.things.at(o);
        lathe(q.of(K::Varnished), o, { { .98f, 0 }, { .98f, .12f } }, kWalnut, 18);
        lathe(q.of(K::Moulded), o, { { 1.02f, .12f }, { 1.08f, .30f }, { 1.02f, .44f }, { .48f, .46f }, { .40f, .95f }, { .30f, 1.0f }, { 0, 1.0f } }, kRed * .5f, 18);
        k.w.s.out.solid(o + kUp * .23f, Vec3(.80f, .23f, .80f));
        k.w.s.out.solid(o + kUp * .5f, Vec3(.30f, .5f, .30f));
        shrub(k.w, o + kUp * 1.0f, 1.0f, .22f, kDrab, kLeafCol * .7f);
        for (int i = 0; i < 4; ++i) { TowerSpot& s2 = k.spot(k.at(k.cu, b.v0 + 5.2f, HALF_PI * (float)i), 0, .72f, i % 2 ? FolkAct::Sit : FolkAct::SitPhone, TowerUse::Wait, i == 1 ? "waiting for a room" : "lodger"); s2.from = 7; s2.to = 1; }
        rug(k.w, k.cu - 2.4f, k.cu + 2.4f, b.v0 + .5f, b.v0 + 3.4f, k.y, kStain, kRed * .4f);
        const Face pair = k.at(b.u0 + 4.6f, b.v0 + 2.2f, kToRight);
        for (float e : { -1.2f, 1.2f }) { bench(k.w, shifted(pair, e, -.25f), -.95f, .95f, kWalnut, true); TowerSpot& s2 = k.spot(pair, e, .05f, e < 0 ? FolkAct::SitDoze : FolkAct::Sit, TowerUse::Wait, "lodger"); s2.from = 6; s2.to = 24; }
        suitcase(k, pair, 0, .3f, kLeather * 1.2f, false);
    }
    TowerSpot& m = k.spot(k.at(k.cu + 4.1f, b.v0 + 6.6f, kToFront), 0, 0, FolkAct::Lean, TowerUse::Wait, "waiting for somebody"); m.from = 18; m.to = 3;

    if (p.left >= 0) {                                       // eggs at any hour
        const Box3 q = k.box(p.left);
        const Face w = k.wall(p.left, 3);
        const float x0 = std::min(k.x(p.left, 3, q.v0 + 5.6f), k.x(p.left, 3, q.v1 - 1.8f)), x1 = std::max(k.x(p.left, 3, q.v0 + 5.6f), k.x(p.left, 3, q.v1 - 1.8f));
        BarLook c; c.high = 1.0f; c.stools = 9; c.taps = 0; c.back = false; c.body = kRed * .55f; c.top = kPaper; c.seat = kRed * .7f;
        barCounter(k.w, shifted(w, 0, 2.3f), x0, x1, c, "counterman");
        range(k, shifted(w, 0, .82f), x0 + .4f, x0 + 2.8f, true);
        buffet(k.w, shifted(w, 0, .6f), x0 + 3.0f, x1 - .3f, .92f, .56f, K::Brushed, kSteel, kSteel, 5);
        coffeePot(k, w, x0 + 4.2f, .92f, .3f);
        for (int i = 0; i < 3; ++i) lathe(k.part(shifted(w, x0 + 6)).of(K::Plaster), w.at(x0 + 5.4f + .5f * (float)i, .92f, .3f), { { .15f, 0 }, { .15f, .02f }, { .12f, .02f }, { .12f, .09f }, { 0, .10f } }, i % 2 ? Vec3(.56f, .34f, .12f) : Vec3(.50f, .12f, .10f), 12);
        TowerSpot& s1 = k.spot(w, x0 + 1.6f, 1.25f, FolkAct::Cook, TowerUse::Work, "counterman", true); s1.from = 0; s1.to = 24; s1.table = .9f;
        k.act(w, .5f * (x0 + x1), 3.2f, TowerAct::Vend, "Order the ninety cent supper", 16, 1.4f);
        for (int i = 0; i < 9; i += 2) { TowerSpot& e = k.spot(w, lerpf(x0, x1, ((float)i + .5f) / 9.0f), 2.72f, i % 4 ? FolkAct::SitStool : FolkAct::SitEat, TowerUse::Lunch, "at the counter", true); e.seat = .74f; e.table = 1.0f; e.from = 6; e.to = 2; }
        signOver(k.w, w, .5f * (x0 + x1) + 1, 2.3f, .16f, "EGGS  HASH  PIE", kPaper, kRed, true);
        for (int i = 0; i < 4; ++i) pendant(k.w.h, k.w.h.at(q.u0 + 2.9f, q.y1, lerpf(q.v0 + 2, q.v1 - 1.5f, (float)i / 3.0f)), .8f, .3f, Light::Lantern, 75);
    }
    if (p.right >= 0) {
        const Box3 q = k.box(p.right);
        const Face w = k.wall(p.right, 1), e = k.wall(p.right, 2);
        const float tx = .5f * e.len;
        crate(k.part(shifted(e, tx)).of(K::Varnished), e, tx - .5f, tx + .5f, 0, .75f, .05f, .55f, kWalnut * 1.2f);
        k.solid(e, tx - .5f, tx + .5f, 0, .75f, 0, .55f);
        set(k, e, tx, .32f, .75f, true);
        for (int i = 0; i < 3; ++i) for (int j = 0; j < 2; ++j) { const Face c = k.at(lerpf(q.u0, q.u1, j ? .72f : .34f), q.v1 - 3.0f - 1.6f * (float)i, kToBack); armchair(k, c, (i + j) % 3 ? kStain * 2.2f : kPea * 1.1f); if ((i + j) % 2 == 0) { TowerSpot& t = k.spot(c, 0, 0, i == 2 ? FolkAct::SitDoze : FolkAct::Sit, TowerUse::Chat, "permanent guest"); t.from = 12; t.to = 24; } }
        const Face t = k.at(q.u1 - 1.4f, q.v0 + 7.4f, kToLeft);
        teaTable(k, t, .36f, kWalnut, false);
        for (float s2 : { -1.0f, 1.0f }) { const Face c{ t.at(s2 * .72f, 0, 0), t.n * s2, t.r * -s2, 0 }; chairAt(k, c, kWalnut * 1.2f); TowerSpot& z = k.spot(c, 0, 0, FolkAct::SitTable, TowerUse::Chat, "checkers player"); z.table = .74f; z.group = 900; z.from = 10; z.to = 22; }
        for (int i = 0; i < 12; ++i) lathe(k.part(t).of(K::SignBoard), t.at(-.14f + .055f * (float)((i * 5) % 6), .742f, -.14f + .055f * (float)((i * 7) % 6)), { { .02f, 0 }, { .02f, .010f }, { 0, .010f } }, i % 2 ? kBlack : kRed, 7);
        radiator(k, w, k.x(p.right, 1, q.v0 + 4.0f), 1.1f, kDrab);
        for (int i = 0; i < 4; ++i) painting(k.w.h, w, k.x(p.right, 1, q.v0 + 6.0f + 2.4f * (float)i), 1.45f, .9f, .6f, (Picture)(2 * i), kGold * .7f);
        rug(k.w, q.u0 + .7f, q.u1 - .7f, q.v1 - 7.4f, q.v1 - 1.2f, k.y, kRed * .4f, kStain * 1.6f);
        const Face f = k.at(q.u0 + 1.1f, q.v0 + 9.4f, kToRight);
        books(k.w.h, k.wall(p.right, 3), k.x(p.right, 3, q.v0 + 9.4f) - .8f, k.x(p.right, 3, q.v0 + 9.4f) + .8f, 0, 4, .34f, .035f, kOak);
        k.act(turnedBack(f), 0, 0, TowerAct::Read, "Borrow a book with no end", 640, .7f);
        for (int i = 0; i < 4; ++i) dish(k.w, .5f * (q.u0 + q.u1), q.y1, lerpf(q.v0 + 2, q.v1 - 2, (float)i / 3.0f), 62, kIron, .4f);
    }
    {                                                        // it has been the same game since Thursday
        const int o = p.back[0];
        const Box3 q = k.box(o);
        const float u = .5f * (q.u0 + q.u1), v = .5f * (q.v0 + q.v1) + .5f;
        const Face t = k.at(u, v, kToFront);
        NyPart& z = k.part(t);
        lathe(z.of(K::Varnished), t.o, { { .30f, 0 }, { .09f, .08f }, { .09f, .68f }, { .92f, .70f }, { .95f, .75f }, { .90f, .755f } }, kWalnut * 1.3f, 20);
        lathe(z.of(K::Plaster), t.at(0, .752f, 0), { { .90f, 0 }, { 0, .001f } }, kPea * .7f, 20);
        k.solid(t, -.7f, .7f, 0, .76f, -.7f, .7f);
        for (int i = 0; i < 6; ++i) {
            const float a = TWO_PI * (float)i / 6.0f;
            const Vec3 d = t.r * std::sin(a) + t.n * std::cos(a);
            const Face c{ t.o + d * 1.22f, cross(d * -1.0f, kUp), d * -1.0f, 0 };
            chairAt(k, c, kOak * .8f);
            if (i == 2) { k.act(turnedBack(Face{ t.o, c.r, c.n, 0 }), 0, 1.7f, TowerAct::Trade, "Sit in for a hand", 20, .8f); continue; }
            TowerSpot& s2 = k.spot(c, 0, 0, i % 3 ? FolkAct::SitTable : FolkAct::SitDrink, TowerUse::Meet, "card player"); s2.table = .755f; s2.tableAt = .4f; s2.group = 905; s2.from = 20; s2.to = 7;
            for (int j = 0; j < 4; ++j) lathe(z.of(K::Linen), t.o + d * .55f + cross(d, kUp) * (.05f * (float)j - .08f) + kUp * .754f, { { .02f, 0 }, { .02f, .006f * (float)(1 + (i * 3 + j * 5) % 7) }, { 0, .006f * (float)(1 + (i * 3 + j * 5) % 7) } }, j % 3 == 0 ? kRed : j % 3 == 1 ? kLinen : kNavy * 3, 7);
        }
        for (int i = 0; i < 9; ++i) block(z.of(K::Paper), t.at(k.g.in(-.3f, .3f), .757f, k.g.in(-.25f, .25f)), t.r * .032f, kUp * .001f, t.n * .044f, i % 3 ? kPaper : kRed);
        rod(z.of(K::Enamel), t.at(0, 1.75f, 0), t.at(0, q.y1 - k.y, 0), .008f, .008f, kBlack, 4);
        lathe(z.of(K::Metal), t.at(0, 1.62f, 0), { { .34f, 0 }, { .26f, .10f }, { .05f, .17f }, { 0, .18f } }, kBottle * 1.5f, 14);
        ball(z.glow, t.at(0, 1.66f, 0), Vec3(.06f, .06f, .06f), kWarm, 4, 7);
        k.lamp(u, 1.5f, v, 95, 7);
        crates(k.w, k.wall(o, 2), 1.4f, .4f, 3, 3, kOak * .8f, 3);
        TowerSpot& w = k.spot(k.at(q.u0 + 2.2f, q.v0 + .9f, kToFront), 0, 0, FolkAct::ArmsFolded, TowerUse::Post, "lookout"); w.from = 20; w.to = 7;
    }
    plantRoom(k, p.back[1], 0);
    {                                                        // behind wire, behind a padlock
        const int o = p.back[2];
        const Box3 q = k.box(o);
        const Face f = k.at(.5f * (q.u0 + q.u1), q.v0 + 2.6f, kToFront);
        const float half = .5f * (q.u1 - q.u0);
        NyPart& z = k.part(f);
        for (float x = -half + .1f; x < half - 1.2f; x += .16f) rod(z.of(K::Brushed), f.at(x, 0, 0), f.at(x, 2.3f, 0), .006f, .006f, kSteel * .8f, 4);
        for (float y : { .05f, 1.15f, 2.3f }) rod(z.of(K::Brushed), f.at(-half, y, 0), f.at(half - 1.2f, y, 0), .016f, .016f, kSteel * .8f, 5);
        k.solid(f, -half, half - 1.2f, 0, 2.3f, -.03f, .03f, Surface::ThinMetal);
        rack(k, k.wall(o, 2), .5f, k.wall(o, 2).len - .5f, 2.0f, .5f, 0);
        for (int i = 0; i < 5; ++i) suitcase(k, k.wall(o, 3), std::min(k.x(o, 3, q.v0 + 4.0f), k.x(o, 3, q.v1 - 1.2f)) + .8f * (float)i, .35f, i % 2 ? kLeather * 1.3f : kPea, false);
        TowerSpot& w = k.spot(f, .3f, .7f, FolkAct::Lean, TowerUse::Work, "porter"); w.from = 7; w.to = 22;
        k.act(k.wall(o, 2), 2.0f, 1.0f, TowerAct::Sort, "Find the bag for ticket 88", 12, .9f);
        k.troughs(o, 3, 65);
    }
    storeRoom(k, p.back[3], 0, 1);
    TowerSpot& sweep = k.spot(k.at(k.cu + 3, .5f * (k.box(p.hall).v0 + k.box(p.hall).v1), kToRight), 0, 0, FolkAct::Sweep, TowerUse::Clean, "cleaner"); sweep.from = 22; sweep.to = 6;
}
void floorOf(Storey& k) {
    const Looks l = looksOf(k);
    const Ring r = ringed(k, l.hall, "Corridor");
    coreOf(k, l);
    halls(k, r);
    switch (k.plan.use) {
    case House:   houseFloor(k, l, r); break;
    case Mission: missionFloor(k, r); break;
    case Dorm:    dormFloor(k, l, r); break;
    case Leaks:   leakFloor(k, r); break;
    case Attic:   atticFloor(k, r); break;
    default:      roomFloor(k, r, k.plan.use); break;
    }
}
}

const KindRule kCheapHotel = { plansOf, groundOf, floorOf };

} } // namespace pm::nytower
