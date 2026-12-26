// NyTowerHotel.cpp - the Aldergate, a thousand keys if one counts the ones that are lost.
// The street sees the lobby, the palm court and the bar. Above them lie the storeys a
// guest only half knows: a dining room and the kitchen behind it, a ballroom, a club, then
// the laundry and the people who work there; over those the baths, and from the eighth
// floor up the bedrooms (NyTowerHotelRooms.cpp). Next to the top somebody is singing.
#include "NyTowerHotel.h"
#include <cmath>
#include <cstdio>

namespace pm { namespace nytower {
using namespace nymesh;
using namespace towercore;

// --------------------------------------------------------- shared with others ---
void laidTable(Storey& k, const Face& f, const Table& l) {
    cloche(k.w, f, l.r, l.cloth, l.chairs, l.wood, l.candle);
    const Vec3 mid = k.t.inPlan(f.o);
    const int group = 1 + (int)(mid.x * 10) * 1000 + (int)(mid.z * 10);
    for (int i = 0; i < l.chairs; ++i) {                     // where cloche() has put the chairs
        const float a = TWO_PI * (float)i / (float)l.chairs + .3f;
        const Vec3 d = f.r * std::sin(a) + f.n * std::cos(a);
        const Face c{ f.o + d * (l.r + .28f), cross(d * -1.0f, kUp), d * -1.0f, 0 };
        TowerSpot& s = k.spot(c, 0, 0, i % 3 ? FolkAct::SitEat : FolkAct::SitDrink, TowerUse::Lunch, l.who);
        s.table = .75f; s.tableAt = .30f; s.group = group; s.from = l.from; s.to = l.to;
    }
}
void range(Storey& k, const Face& f, float x0, float x1, bool hood) {
    buffet(k.w, f, x0, x1, .90f, .78f, K::Metal, kSteelDark * 1.4f, kIron * 1.5f, std::max(2, (int)((x1 - x0) / .8f)));
    NyPart& q = k.part(shifted(f, .5f * (x0 + x1)));
    Mesh& m = q.of(K::Metal);
    const int n = std::max(2, (int)((x1 - x0) / .46f));
    for (int i = 0; i < n; ++i) for (int r = 0; r < 2; ++r) {
        const Vec3 o = f.at(lerpf(x0, x1, ((float)i + .5f) / (float)n), .90f, -.20f - .36f * (float)r);
        lathe(m, o, { { .13f, .0f }, { .13f, .018f }, { .05f, .02f }, { 0, .012f } }, kBlack, 9);
        if ((i * 5 + r * 3) % 4 == 0) lathe(q.glow, o, { { .07f, .019f }, { .05f, .045f } }, Vec3(.15f, .35f, 1.0f), 8);
        if ((i + r) % 3 == 0) continue;
        const float w = .10f + .02f * (float)((i + r) % 3), h = i % 2 ? .22f : .11f;
        lathe(m, o + kUp * .03f, { { w, 0 }, { w, h }, { w + .01f, h + .006f }, { w - .01f, h }, { 0, h - .03f } }, (i + r) % 2 ? kSteel : kCopper * 1.3f + Vec3(.25f, 0, 0), 11);
        beam(m, o + f.n * w + kUp * (.6f * h), o + f.n * (w + .15f) + kUp * (.7f * h), .010f, kIron * 2);
    }
    if (!hood) return;
    crate(m, f, x0 - .05f, x1 + .05f, 2.05f, 2.22f, -.92f, .10f, kSteel, 0);
    crate(m, f, x0 + .4f, x1 - .4f, 2.22f, k.top - k.y, -.70f, -.12f, kSteel * .9f);
    bar(q.glow, f, x0 + .3f, x1 - .3f, 2.045f, 2.05f, -.5f, -.35f, kDay * .7f, 0);
    const float my = .5f * (x0 + x1);
    for (float x = x0 + .3f; x < x1 - .2f; x += .34f) if (std::fabs(x - my) < 20) { rod(m, f.at(x, 1.75f, .08f), f.at(x, 2.05f, .08f), .006f, .006f, kChrome, 4); lathe(m, f.at(x, 1.62f, .08f), { { .03f, 0 }, { .07f, .07f }, { .06f, .07f }, { 0, .02f } }, kChrome, 8); }
}
void billiards(Storey& k, const Face& f, float lampY) {
    NyPart& q = k.part(f);
    Mesh &m = q.of(K::Wood), &c = q.of(K::Plaster);
    const float a = 1.42f, b = .78f;
    crate(m, f, -a, a, .62f, .80f, -b, b, kWalnut * 1.6f, 0);
    crate(c, f, -a + .12f, a - .12f, .80f, .815f, -b + .12f, b - .12f, Vec3(.05f, .28f, .14f), 0);
    for (float e : { -1.0f, 1.0f }) {
        crate(m, f, -a, a, .80f, .855f, e > 0 ? b - .12f : -b, e > 0 ? b : -b + .12f, kWalnut * 1.8f, 0);
        crate(m, f, e > 0 ? a - .12f : -a, e > 0 ? a : -a + .12f, .80f, .855f, -b + .12f, b - .12f, kWalnut * 1.8f, 0);
        for (float x : { -a + .18f, 0.0f, a - .18f }) lathe(m, f.at(x, 0, e * (b - .16f)), { { .06f, 0 }, { .05f, .10f }, { .09f, .45f }, { .07f, .62f } }, kWalnut * 1.4f, 9);
    }
    static const Vec3 col[6] = { { .60f, .05f, .03f }, { .70f, .50f, .05f }, { .05f, .10f, .42f }, { .66f, .64f, .58f }, { .04f, .04f, .04f }, { .05f, .30f, .12f } };
    for (int i = 0; i < 9; ++i) ball(c, f.at(k.g.in(-1.15f, 1.15f), .845f, k.g.in(-.55f, .55f)), Vec3(.029f, .029f, .029f), col[i % 6], 4, 7);
    beam(m, f.at(-.9f, .88f, .30f), f.at(.45f, .87f, .12f), .010f, kOak * 1.6f);
    k.solid(f, -a, a, 0, .855f, -b, b);
    for (float x : { -.75f, .75f }) {
        rod(q.of(K::Bronze), f.at(x, 1.75f, 0), f.at(x, lampY, 0), .008f, .008f, kBrass, 4);
        lathe(q.of(K::Metal), f.at(x, 1.62f, 0), { { .30f, 0 }, { .24f, .10f }, { .05f, .16f }, { 0, .17f } }, kBottle * 1.6f, 12);
        ball(q.glow, f.at(x, 1.66f, 0), Vec3(.06f, .06f, .06f), kWarm, 4, 7);
    }
    const Vec3 p = k.t.inPlan(f.o);
    k.lamp(p.x, 1.55f, p.z, 85, 7);
    k.spot(f, .5f, b + .42f, FolkAct::OnHips, TowerUse::Chat, "billiard player", true);
    k.spot(f, -1.0f, -b - .42f, FolkAct::Stand, TowerUse::Chat, "billiard player");
}

namespace {
using namespace grand;
const char* tenantOf(int use) {
    switch (use) {
    case Dining: return "THE LONG ROOM  DINNER";
    case Ball: return "BALLROOM  ELM ROOM";
    case Club: return "THE MULBERRY CLUB";
    case Laundry: return "LAUNDRY  STAFF ONLY";
    case Staff: return "STAFF";
    case Baths: return "BATHS AND GYMNASIUM";
    case Samples: return "HAT AND GLOVE WEEK";
    case Redone: return "CLOSED FOR PAINTING";
    case Residents: return "RESIDENTS";
    case Cloud: return "THE CLOUD ROOM";
    case President: return "THE ALDERGATE SUITE";
    default: return "GUEST ROOMS";
    }
}
void plansOf(const TowerAt&, std::vector<TowerStoreyPlan>& all) {
    const int last = (int)all.size() - 2;
    for (int i = 1; i <= last; ++i) {
        TowerStoreyPlan& p = all[(size_t)i];
        p.use = i <= 6 ? i : i == last ? President : i == last - 1 ? Cloud : i == 12 ? Samples : i == 16 ? Redone : i == 21 ? Residents : Guests;
        p.zone = p.use == Dining || p.use == Cloud ? TowerZone::Public : p.use == Laundry || p.use == Staff || p.use == Redone ? TowerZone::Staff : p.use == President ? TowerZone::Private : TowerZone::Visitors;
        std::snprintf(p.tenant, sizeof p.tenant, "%s", tenantOf(p.use));
    }
}

}
namespace grand {
DoorSpec titled(const char* label, TowerDoorLook look_, float wide) {
    DoorSpec d;
    d.label = label; d.look = look_; d.wide = wide;
    d.casing = look_ == TowerDoorLook::Steel ? kIron * 2.0f : kWalnut * 1.5f;
    return d;
}
Three three(Storey& k, const Ring& r, int wall, const RoomLook& big, const RoomLook& side, const char* left, const char* mid, const char* right, float share) {
    const float a = k.pier(wall, r.u0 + share), b = k.pier(wall, r.u1 - share), h = .5f * kPart;
    const float v0 = wall ? r.v1 + kPart : k.V0, v1 = wall ? k.V1 : r.v0 - kPart;
    Three t;
    t.left = k.room(k.U0, a - h, v0, v1, side, left);
    t.big = k.room(a + h, b - h, v0, v1, big, mid);
    t.right = k.room(b + h, k.U1, v0, v1, side, right);
    const int way = across(wall);
    const TowerDoorLook d = side.zone == TowerZone::Staff ? TowerDoorLook::Steel : TowerDoorLook::Timber;
    k.door(t.left, way, .5f * (r.u0 + a), titled(left, d));
    k.door(t.right, way, .5f * (r.u1 + b), titled(right, d));
    return t;
}
// The rooms at the two ends of the storey, one each: a door in the middle of the short corridor.
int endRoom(Storey& k, const Ring& r, int wall, const RoomLook& l, const char* name) {
    const int o = wall == 1 ? k.room(r.u1 + kPart, k.U1, r.v0, r.v1, l, name) : k.room(k.U0, r.u0 - kPart, r.v0, r.v1, l, name);
    k.door(o, across(wall), k.cv, titled(name, l.zone == TowerZone::Staff ? TowerDoorLook::Steel : TowerDoorLook::Timber));
    return o;
}
void innerDoors(Storey& k, const Inner& in, const char* left, const char* right, TowerDoorLook look_) {
    if (in.left >= 0) k.door(in.left, 3, k.cv, titled(left, look_));
    if (in.right >= 0) k.door(in.right, 1, k.cv, titled(right, look_));
}
void publicHalls(Storey& k, const Ring& r) {
    HallLook h;
    h.cooler = false; h.notice = false; h.pictures = true; h.metal = kGold;
    dressHalls(k, r, h);
}
Storey::Services washServices(Storey& k, const Looks& l) {
    Storey::Services s = washrooms(k, l.tiled, l.lobby, l.stair);
    s.metal = kBrass; s.art = true;
    return s;
}

// ----------------------------------------------------------------- pieces ---
void bandstand(Storey& k, const Face& f, float a, float deep, const Vec3& front, bool big) {
    // A step up, a grand, drums, a bass; f looks at the dancers from the front edge.
    NyPart& q = k.part(f);
    crate(q.of(K::Wood), f, -a, a, 0, .18f, -deep, 0, front, kNoFoot);
    bar(q.glow, f, -a + .1f, a - .1f, .05f, .08f, 0, .012f, kNeonGold * .6f, 0);
    k.solid(f, -a, a, 0, .18f, -deep, 0);
    const Face up = shifted(f, 0, 0, .18f);
    const Face p = turnedBack(shifted(up, -a + 1.15f, -.5f * deep - .35f));
    piano(k.w, Face{ p.o, f.n, f.r * -1.0f, 0 }, true);
    TowerSpot& s = k.spot(Face{ p.o, f.n, f.r * -1.0f, 0 }, 0, -.45f, FolkAct::SitTable, TowerUse::Work, "pianist", true);
    s.table = .74f; s.from = 19; s.to = 1; s.pos.y = f.o.y + .18f;
    drums(k.w, shifted(up, .35f * a, -deep + .85f), kRed * .8f);
    doubleBass(k.w, shifted(up, .02f * a, -deep + .8f));
    microphone(k.w, shifted(up, .15f * a, -.45f), 1.45f);
    auto on = [&](float x, float d, FolkAct act, const char* what) {
        TowerSpot& z = k.spot(up, x, d, act, TowerUse::Work, what);
        z.from = 19; z.to = 1;
    };
    on(.15f * a, -.85f, FolkAct::Clap, "singer");
    on(.62f * a, -.8f, FolkAct::Sax, "saxophone");
    if (big) { on(.85f * a, -.9f, FolkAct::Violin, "violin"); saxophone(k.w, shifted(up, .85f * a, -deep + .5f)); }
    k.act(Face{ p.o, f.n * -1.0f, f.r, 0 }, 0, .80f, TowerAct::Piano, "Sit in with the band", 4, 1.0f).pos.y = f.o.y + .18f;
    for (float x : { -.7f * a, .1f * a, .8f * a }) spotlight(k.w, f.at(x, k.top - k.y - .12f, 1.6f), up.at(x, .9f, -.9f), x > 0 ? kNeonPink * .7f : kWarm, .8f);
    const Vec3 m = k.t.inPlan(f.at(0, 0, .3f));
    k.lamp(m.x, 2.3f, m.z, 130, 9, Vec3(1.0f, .62f, .42f));
}
void danceFloor(Storey& k, float u0, float u1, float v0, float v1) {
    Mesh& m = k.w.h.form(.5f * (u0 + u1), .5f * (v0 + v1)).of(K::Wood);
    const int nu = std::max(2, (int)((u1 - u0) / .8f)), nv = std::max(2, (int)((v1 - v0) / .8f));
    flat(k.w.h, m, u0 - .15f, u1 + .15f, v0 - .15f, v1 + .15f, k.y + .008f, true, kWalnut * 1.3f);
    for (int i = 0; i < nu; ++i) for (int j = 0; j < nv; ++j)
        flat(k.w.h, m, lerpf(u0, u1, (float)i / (float)nu), lerpf(u0, u1, (float)(i + 1) / (float)nu), lerpf(v0, v1, (float)j / (float)nv), lerpf(v0, v1, (float)(j + 1) / (float)nv), k.y + .013f, true, (i + j) & 1 ? kOak * 1.9f : kOak * 1.45f);
    for (int i = 0; i < 4; ++i) {
        const Face c = k.at(lerpf(u0, u1, .2f + .2f * (float)i), lerpf(v0, v1, i & 1 ? .3f : .7f), kToRight);
        for (float s : { -.28f, .28f }) { TowerSpot& p = k.spot(s < 0 ? c : turnedBack(c), 0, -.28f, FolkAct::Dance, TowerUse::Meet, "dancing"); p.from = 20; p.to = 1; }
    }
}
void barberChairs(Storey& k, const Face& f, int n, const Vec3& cloth, const char* who, const char* order, int id) {
    for (int i = 0; i < n; ++i) {
        const float x = f.len * ((float)i + .5f) / (float)n;
        mirrorOn(k.w, f, x - .5f, x + .5f, 1.0f, 2.0f, kGold);
        NyPart& q = k.part(shifted(f, x, 1.35f));
        bar(k.part(shifted(f, x)).of(K::Marble), f, x - .55f, x + .55f, .82f, .87f, 0, .36f, kMarble, 0);
        for (int j = 0; j < 5; ++j) bottleAt(q.of(K::Metal), f.at(x - .42f + .15f * (float)j, .87f, .12f), .16f + .03f * (float)(j % 3), j & 1 ? Vec3(.10f, .34f, .30f) : Vec3(.50f, .34f, .10f));
        k.solid(f, x - .55f, x + .55f, 0, .87f, 0, .36f);
        const Face c = turnedBack(shifted(f, x, 1.35f));
        chair(q, c, Seat::Club, cloth);
        rod(q.of(K::Chrome), c.o, c.o + kUp * .30f, .20f, .09f, kChrome, 12);
        k.solid(c, -.34f, .34f, 0, .5f, -.34f, .34f, Surface::Metal);
        TowerSpot& s = k.spot(c, 0, 0, FolkAct::Sit, TowerUse::Wait, "in the chair"); s.from = 10; s.to = 18;
        TowerSpot& b = k.spot(f, x + .05f, 2.05f, FolkAct::Barber, TowerUse::Work, who, true); b.from = 9; b.to = 18.5f;
    }
    k.act(f, .5f * f.len / (float)n + .62f, 1.6f, TowerAct::Wash, order, id, .8f);
}

} // namespace grand

namespace {
void lectern(Storey& k, const Face& f, const Vec3& wood) {
    NyPart& q = k.part(f);
    crate(q.of(K::Wood), f, -.28f, .28f, 0, 1.05f, -.40f, 0, wood);
    block(q.of(K::Wood), f.at(0, 1.10f, -.20f), f.r * .32f, kUp * .02f, f.n * .24f + kUp * .07f, wood * 1.2f);
    papers(q.of(K::Plaster), f, 0, 1.15f, -.22f, 1, 3);
    k.solid(f, -.28f, .28f, 0, 1.1f, -.40f, 0);
}
void chairRows(Storey& k, const Face& f, float a, int rows, float aisle, const Vec3& wood, const char* who) {
    // Rows that look toward f's far side: whoever sits there sees what stands at d < 0.
    const int per = std::max(1, (int)((a - .5f * aisle) / .56f));
    for (int r = 0; r < rows; ++r) for (float s : { -1.0f, 1.0f }) for (int i = 0; i < per; ++i) {
        const Face c = turnedBack(shifted(f, s * (.5f * aisle + .28f + .56f * (float)i), .95f * (float)r));
        chair(k.part(c), c, Seat::Slat, wood);
        if ((i * 3 + r * 5) % 4 == 0) k.spot(c, 0, 0, FolkAct::Sit, TowerUse::Meet, who);
    }
}
void florist(Storey& k, int room, int way) {
    const Face f = k.wall(room, across(way)), s = k.wall(room, (way + 1) & 3), o = k.wall(room, (way + 3) & 3);
    stock(k.w.h, f, .4f, f.len - .4f, .2f, 3, .55f, .40f, Goods::Flowers, kWhitewash);
    k.solid(f, .4f, f.len - .4f, 0, 1.8f, 0, .4f);
    const float a = 1.3f, b = std::min(s.len - 1.4f, 6.0f);
    buffet(k.w, shifted(s, 0, .72f), a, b, .92f, .70f, K::Wood, kSage, kSlate * 2, 4);
    NyPart& q = k.part(shifted(s, .5f * (a + b)));
    for (int i = 0; i < 5; ++i) {                            // half made
        const Vec3 c = s.at(lerpf(a + .3f, b - .3f, (float)i / 4.0f), .92f, .30f);
        lathe(q.of(K::Moulded), c, { { .06f, 0 }, { .09f, .10f }, { .06f, .20f }, { .08f, .22f } }, i & 1 ? kTileWhite : kNavy * 3, 9);
        for (int j = 0; j < 6; ++j) { const float t = 1.05f * (float)j; ball(q.of(K::Linen), c + Vec3(.11f * std::sin(t), .30f + .04f * (float)(j % 3), .11f * std::cos(t)), Vec3(.055f, .05f, .055f), j % 2 ? kRed * .9f : kLinen, 3, 6); }
    }
    TowerSpot& p = k.spot(s, .5f * (a + b), 1.1f, FolkAct::Counter, TowerUse::Work, "florist", true); p.from = 6; p.to = 15; p.table = .92f;
    k.act(s, lerpf(a, b, .8f), 1.15f, TowerAct::Water, "Put the roses in water", 1, .8f);
    for (int i = 0; i < 3 && 1.6f + 1.1f * (float)i < o.len - 1.2f; ++i) shrub(k.w, o.at(o.len - 1.2f - 1.1f * (float)i, 0, .45f), 1.2f + .2f * (float)i, .29f, kSlate, kLeafCol);
    k.troughs(room, 3, 75);
}

// ------------------------------------------------------------- the dining room ---
void diningFloor(Storey& k, const Looks& l, const Ring& r) {
    RoomLook fine = look(Vec3(.50f, .42f, .30f), Ground::Figured, Vec3(.20f, .05f, .045f), kGold, TowerZone::Public);
    fine.f.dress.dado = 1.1f; fine.f.dress.dadoCol = kWalnut * 1.6f; fine.f.dress.crown = .16f; fine.f.dress.crownOut = .14f; fine.f.dress.trim = kGold * .9f; fine.blind = Blind::Drapes; fine.cloth = Vec3(.38f, .09f, .06f); fine.frame = kBronze;
    RoomLook kitchen = l.plain; kitchen.f.dress.wall = kTileWhite * .95f; kitchen.f.dress.dado = 1.6f; kitchen.f.dress.dadoCol = kTileWhite; kitchen.f.dress.dadoSkin = K::Stone; kitchen.f.ground = Ground::Checks; kitchen.f.fa = Vec3(.30f, .15f, .11f); kitchen.f.fb = Vec3(.36f, .20f, .15f); kitchen.f.grain = .4f;
    const Three f = three(k, r, 0, fine, fine, "Chop room", "The Long Room", "Oyster bar");
    k.opening(f.big, 2, k.cu - 3.7f, k.cu - 1.1f, 2.55f, kGold);
    k.opening(f.big, 2, k.cu + 9.0f, k.cu + 10.6f, 2.4f, kWalnut * 1.5f);
    const Box3 b = k.box(f.big);
    coffers(k.w.h, k.part(f.big), b, b.y1 - .13f, 12, 4, .20f, .11f, kCream * .95f, kCream * .8f, false);
    // Whoever comes in stands before a desk with a book on it.
    const Face desk_ = k.at(k.cu + .6f, b.v1 - 1.9f, kToBack);
    lectern(k, desk_, kWalnut * 1.6f);
    TowerSpot& m = k.spot(desk_, 0, -.75f, FolkAct::Stand, TowerUse::Work, "head waiter"); m.from = 12; m.to = 24;
    k.act(desk_, 0, .75f, TowerAct::Desk, "Ask for a table", 12, .9f);
    ropeLine(k.w, { k.w.h.at(k.cu - .8f, k.y, b.v1 - 3.1f), k.w.h.at(k.cu + 2.4f, k.y, b.v1 - 3.1f) }, kRed);
    // Round tables by the windows, benches along the wall behind; the way for the trays between.
    const int nu = (int)((b.u1 - b.u0 - 1.2f) / 3.3f);
    for (int i = 0; i < nu; ++i) for (int j = 0; j < 4; ++j) {
        const float u = lerpf(b.u0 + .6f, b.u1 - .6f, ((float)i + .5f) / (float)nu), v = b.v0 + 1.55f + 3.0f * (float)j;
        if (j == 3 && std::fabs(u - k.cu) < 5.0f) continue;
        if (i == nu / 2 && j > 0 && j < 3) continue;         // where the carving trolley and the fish stand
        Table t; t.r = (i + j) % 3 == 0 ? .66f : .52f; t.chairs = (i + j) % 3 == 0 ? 5 : 3; t.wood = kWalnut * 1.7f; t.cloth = kLinen * 1.02f; t.from = 12; t.to = 23;
        laidTable(k, k.at(u, v, kToFront), t);
    }
    {
        const float u = lerpf(b.u0 + .6f, b.u1 - .6f, ((float)(nu / 2) + .5f) / (float)nu);
        for (float s : { kToLeft, kToRight }) aquarium(k.w, k.at(u, b.v0 + 5.6f, s), { -1.4f, 1.4f, .8f, 1.65f, .42f }, 71, Vec3(.10f, .34f, .42f), true);
        const Face c = k.at(u, b.v0 + 8.2f, kToBack);
        trolley(k.w, c, kChrome, 3);
        TowerSpot& w = k.spot(c, 0, .65f, FolkAct::Tray, TowerUse::Work, "waiter", true); w.from = 12; w.to = 23.5f;
    }
    const Face back = k.wall(f.big, 2);
    for (int s = 0; s < 2; ++s) {
        const float a = s ? k.x(f.big, 2, b.u0 + .5f) : k.x(f.big, 2, b.u1 - .5f), c = s ? k.x(f.big, 2, k.cu - 5.0f) : k.x(f.big, 2, k.cu + 11.6f);
        const float x0 = std::min(a, c), x1 = std::max(a, c);
        bankette(k.w, back, x0, x1, kRed * .75f);
        const int n = std::max(1, (int)((x1 - x0) / 1.9f));
        for (int i = 0; i < n; ++i) {                        // a table for two before every length of bench
            const float x = lerpf(x0, x1, ((float)i + .5f) / (float)n);
            const Face t = shifted(back, x, 1.05f);
            teaTable(k, t, .38f, kLinen, true);
            plateAt(k.part(t).of(K::Plaster), t.at(-.05f, .755f, -.14f), .11f, Vec3(.44f, .26f, .10f));
            k.spot(shifted(back, x, .36f), 0, 0, FolkAct::SitEat, TowerUse::Lunch, "dining").table = .75f;
            const Face o = turnedBack(shifted(back, x, 1.72f));
            chair(k.part(o), o, Seat::Slat, kWalnut * 1.7f);
            k.spot(o, 0, 0, FolkAct::SitTalk, TowerUse::Lunch, "dining").table = .75f;
            if (i % 2 == 0) painting(k.w.h, back, x, 1.45f, 1.0f, .66f, (Picture)((i + s) % 8), kGold);
            else sconce(k.w.h, back, x, 1.75f, .5f, Light::Globe);
        }
    }
    for (int i = 0; i < 4; ++i) pendant(k.w.h, k.w.h.at(lerpf(b.u0, b.u1, ((float)i + .5f) / 4.0f), b.y1 - .05f, .5f * (b.v0 + b.v1)), .5f, .5f, Light::Rings, 190);
    {                                                        // the chop room: dark wood, high backs
        const Box3 c = k.box(f.left);
        for (int i = 0; i < 4; ++i) for (int s = 0; s < 2; ++s) {
            const Face t = k.at(s ? c.u1 - 1.5f : c.u0 + 1.5f, c.v0 + 1.6f + 2.55f * (float)i, kToRight);
            NyPart& q = k.part(t);
            crate(q.of(K::Varnished), t, -.42f, .42f, .71f, .755f, -.62f, .62f, kWalnut * 1.8f, 0);
            crate(q.of(K::Varnished), t, -.06f, .06f, 0, .71f, -.4f, .4f, kWalnut, kNoFoot);
            k.solid(t, -.42f, .42f, 0, .755f, -.6f, .6f);
            for (float e : { -1.0f, 1.0f }) {                // two benches face to face across it, a wall of wood behind each
                crate(q.of(K::Varnished), t, e > 0 ? 1.12f : -1.18f, e > 0 ? 1.18f : -1.12f, 0, 1.45f, -.70f, .70f, kWalnut * 1.5f);
                crate(q.of(K::Hide), t, e > 0 ? .68f : -1.12f, e > 0 ? 1.12f : -.68f, .12f, .46f, -.66f, .66f, kLeather * 1.5f);
                k.solid(t, e > 0 ? .70f : -1.18f, e > 0 ? 1.18f : -.70f, 0, .46f, -.7f, .7f);
                for (float d : { -.32f, .32f }) {
                    const Face p{ t.at(e * .84f, 0, d), t.n * e, t.r * -e, 0 };
                    TowerSpot& v = k.spot(p, 0, 0, d > 0 ? FolkAct::SitEat : FolkAct::SitTalk, TowerUse::Lunch, "dining"); v.table = .755f; v.tableAt = .40f;
                }
            }
        }
        const float gx = k.x(f.left, 3, c.v1 - 2.5f);
        range(k, shifted(k.wall(f.left, 3), 0, .82f), gx - 1.35f, gx + 1.35f, true);
        TowerSpot& g = k.spot(k.wall(f.left, 3), gx, 1.35f, FolkAct::Cook, TowerUse::Work, "grill cook", true); g.from = 11; g.to = 23; g.table = .9f;
        k.spots(f.left, 3.0f, 85);
    }
    {                                                        // oysters, standing up or on a stool
        const Face w = k.wall(f.right, 1);
        BarLook q; q.stools = 8; q.taps = 2; q.body = kTileWhite * .9f; q.top = kMarble; q.seat = kNavy * 3; q.back = false;
        barCounter(k.w, shifted(w, 0, 2.0f), 2.0f, w.len - 3.2f, q, "oysterman");
        NyPart& p = k.part(shifted(w, 6, 1.7f));
        for (float x = 2.6f; x < w.len - 4.2f; x += .34f) for (int j = 0; j < 2; ++j) lathe(p.of(K::Stone), w.at(x, 1.08f, 1.56f + .16f * (float)j), { { .05f, 0 }, { .065f, .02f }, { .03f, .012f }, { 0, .012f } }, Vec3(.46f, .46f, .44f), 7);
        buffet(k.w, shifted(w, 0, .6f), 2.0f, w.len - 3.2f, .92f, .56f, K::Brushed, kSteel, kSteel, 5);
        for (float x : { .35f, .65f }) { TowerSpot& s = k.spot(w, x * w.len, 1.0f, FolkAct::Counter, TowerUse::Work, "oysterman"); s.from = 12; s.to = 23; s.table = 1.08f; }
        k.act(w, .5f * w.len, 2.95f, TowerAct::Vend, "Order a dozen oysters", 14, 1.2f);
        signOver(k.w, shifted(w, 0, .34f), .5f * w.len, 2.25f, .24f, "OYSTERS  CLAMS  CHOWDER", kNavy * 2, kPaper, true);
        const Box3 c = k.box(f.right);
        for (int i = 0; i < 3; ++i) { Table t; t.r = .36f; t.chairs = 2; t.candle = false; t.cloth = kNavy * 5; t.from = 12; laidTable(k, k.at(c.u0 + 1.3f, c.v0 + 1.6f + 3.2f * (float)i, kToRight), t); }
        k.spots(f.right, 3.0f, 85);
    }

    // ---- behind it: where it all comes from ----
    const Three q = three(k, r, 2, kitchen, kitchen, "Wash-up", "Kitchen", "Cold rooms");
    k.door(q.big, 0, k.cu - 2.4f, titled("IN", TowerDoorLook::Ward, 1.2f));
    k.door(q.big, 0, k.cu + 9.8f, titled("OUT", TowerDoorLook::Ward, 1.2f));
    const Box3 c = k.box(q.big);
    // The pass runs along the corridor's side; behind it ranges in islands, cold work by the windows.
    const Face pass = k.at(k.cu + 3.6f, c.v0 + 3.0f, kToFront);
    buffet(k.w, pass, -4.4f, 4.4f, .95f, .70f, K::Brushed, kSteel, kSteel * 1.1f, 9);
    NyPart& pp = k.part(pass);
    for (float x = -4.0f; x < 4.0f; x += .55f) plateAt(pp.of(K::Plaster), pass.at(x, .95f, -.3f - .12f * (float)((int)(x * 3) & 1)), .14f, lerp(Vec3(.52f, .22f, .05f), Vec3(.22f, .34f, .07f), k.g.f()));
    for (float x : { -4.3f, 0.0f, 4.3f }) rod(pp.of(K::Chrome), pass.at(x, .95f, -.35f), pass.at(x, 1.5f, -.35f), .02f, .02f, kChrome, 6);
    crate(pp.of(K::Brushed), pass, -4.4f, 4.4f, 1.5f, 1.53f, -.60f, -.10f, kSteel, 0);
    bar(pp.glow, pass, -4.2f, 4.2f, 1.49f, 1.50f, -.38f, -.30f, Vec3(1.0f, .5f, .2f), 0);
    k.act(pass, 2.2f, .75f, TowerAct::Cook, "Carry the plates to table nine", 15, .9f);
    TowerSpot& ch = k.spot(pass, 0, -1.15f, FolkAct::OnHips, TowerUse::Work, "chef"); ch.from = 11; ch.to = 23;
    for (float x : { -2.8f, 2.8f }) { TowerSpot& w = k.spot(pass, x, .75f, FolkAct::Tray, TowerUse::Work, "waiter", true); w.from = 12; w.to = 23.5f; }
    const int isles = 4;
    for (int i = 0; i < isles; ++i) {
        const float u = lerpf(c.u0 + 2.0f, c.u1 - 2.0f, ((float)i + .5f) / (float)isles);
        const Face a = k.at(u, c.v0 + 7.2f, kToFront), z = k.at(u, c.v0 + 8.75f, kToBack);
        range(k, a, -2.6f, 2.6f, true);
        range(k, Face{ z.o, z.r, z.n, 0 }, -2.6f, 2.6f, false);
        for (float x : { -1.4f, 1.3f }) { TowerSpot& s = k.spot(a, x, .55f, FolkAct::Cook, TowerUse::Work, i % 2 ? "sauce cook" : "roast cook", true); s.table = .9f; s.from = 10; s.to = 22.5f; }
        if (i == 1) k.act(a, .2f, .70f, TowerAct::Cook, "Take over the grill", 10, .9f);
        const Face p = k.at(u, c.v0 + 11.4f, kToFront);      // tables to roll and to chop on
        buffet(k.w, shifted(p, 0, .4f), -2.4f, 2.4f, .90f, .80f, K::Brushed, kSteel * .9f, i % 2 ? kMarble : kOak * 1.5f, 4);
        NyPart& o = k.part(p);
        for (int j = 0; j < 7; ++j) ball(o.of(K::Plaster), p.at(-2.0f + .65f * (float)j, .95f, k.g.in(-.2f, .2f)), Vec3(.09f, .055f, .08f), i % 2 ? Vec3(.62f, .52f, .34f) : Vec3(.28f, .40f, .10f), 4, 8);
        TowerSpot& s = k.spot(p, .4f, .95f, FolkAct::Counter, TowerUse::Work, i % 2 ? "pastry cook" : "kitchen hand", true); s.table = .9f; s.from = i % 2 ? 4.0f : 9.0f; s.to = i % 2 ? 13.0f : 21.0f;
        k.lamp(u, 2.5f, c.v0 + 5.6f, 130, 10, kDay);
        k.lamp(u, 2.6f, c.v0 + 13.2f, 110, 10, kDay);
    }
    const Face kw = k.wall(q.big, 2);
    rack(k, kw, 1.0f, .4f * kw.len, 2.0f, .45f, 3);
    buffet(k.w, shifted(kw, 0, .62f), .45f * kw.len, .9f * kw.len, .90f, .60f, K::Brushed, kSteel, kSteel, 8);
    {                                                        // plates in, plates out
        const Face w = k.wall(q.left, 3);
        buffet(k.w, shifted(w, 0, .75f), 1.0f, w.len - 1.0f, .88f, .72f, K::Brushed, kSteel, kSteel * .7f, 6);
        NyPart& o = k.part(shifted(w, .5f * w.len));
        for (float x = 1.6f; x < w.len - 1.6f; x += .8f) for (int j = 0; j < 6 + k.g.n(9); ++j) lathe(o.of(K::Plaster), w.at(x, .88f + .018f * (float)j, .30f), { { .07f, 0 }, { .13f, .014f }, { .06f, .006f } }, kTileWhite, 9);
        crate(o.of(K::Brushed), w, .5f * w.len - .6f, .5f * w.len + .6f, .88f, 1.75f, .10f, .72f, kSteel * 1.1f, kNoFoot);
        for (float x : { .3f, .72f }) { TowerSpot& s = k.spot(w, x * w.len, 1.12f, FolkAct::Wipe, TowerUse::Work, "dishwasher", true); s.from = 12; s.to = 24; s.table = .88f; }
        k.act(w, .5f * w.len, 1.3f, TowerAct::Cook, "Wash the mountain of plates", 11, 1.0f);
        rack(k, k.wall(q.left, 1), 1.0f, k.wall(q.left, 1).len - 2.4f, 1.9f, .45f, 0);
        k.troughs(q.left, 3, 80);
    }
    {
        const Box3 o = k.box(q.right);                       // sides of beef on a rail
        for (int i = 0; i < 2; ++i) {
            const float u = lerpf(o.u0, o.u1, i ? .72f : .38f);
            NyPart& p = k.w.h.things.at(k.w.h.at(u, k.y, .5f * (o.v0 + o.v1)));
            rod(p.of(K::Chrome), k.w.h.at(u, k.y + 2.35f, o.v0 + 2.6f), k.w.h.at(u, k.y + 2.35f, o.v1 - 1.2f), .025f, .025f, kChrome, 7);
            for (int j = 0; j < 7; ++j) {
                const Vec3 a = k.w.h.at(u, k.y + 1.5f, lerpf(o.v0 + 3.2f, o.v1 - 1.8f, (float)j / 6.0f));
                const size_t from = p.of(K::Plaster).verts.size();
                blob(p.of(K::Plaster), a, k.t.plan.r * .16f, kUp * .62f, k.t.plan.in * .24f, j % 3 ? Vec3(.40f, .09f, .07f) : Vec3(.56f, .40f, .30f), 7, 10);
                smooth(p.of(K::Plaster), from, .2f);
                rod(p.of(K::Chrome), a + kUp * .55f, a + kUp * .87f, .010f, .010f, kChrome, 5);
                k.w.s.out.solid(a - kUp * .3f, k.t.plan.half(.16f, 1.0f, .24f), Surface::Flesh);
            }
        }
        rack(k, k.wall(q.right, 1), 1.0f, k.wall(q.right, 1).len - 1.4f, 2.1f, .5f, 0);
        TowerSpot& s = k.spot(k.wall(q.right, 1), 5.0f, 1.0f, FolkAct::Shelf, TowerUse::Work, "butcher", true); s.from = 6; s.to = 14;
        k.troughs(q.right, 3.4f, 70);
    }
    const int bakery = endRoom(k, r, 1, kitchen, "Bakery"), wine = endRoom(k, r, 3, l.rich, "Cellar");
    {
        const Face s = k.wall(bakery, 0);
        range(k, shifted(s, 0, .82f), 1.0f, s.len - .6f, true);
        const Box3 o = k.box(bakery);
        const Face t = k.at(.5f * (o.u0 + o.u1) + .4f, .5f * (o.v0 + o.v1) + .6f, kToLeft);
        buffet(k.w, shifted(t, 0, .5f), -2.4f, 2.4f, .88f, 1.0f, K::Wood, kOak, kOak * 1.6f, 4);
        for (int i = 0; i < 10; ++i) ball(k.part(t).of(K::Plaster), t.at(-2.0f + .42f * (float)i, .93f, .15f - .3f * (float)(i % 2)), Vec3(.15f, .07f, .09f), Vec3(.56f, .36f, .14f), 4, 9);
        for (float x : { -1.2f, 1.2f }) { TowerSpot& p = k.spot(t, x, -.95f, FolkAct::Counter, TowerUse::Work, "baker"); p.from = 2; p.to = 10; p.table = .88f; }
        rack(k, k.wall(bakery, 2), .6f, k.wall(bakery, 2).len - .9f, 2.0f, .45f, 3);
        k.troughs(bakery, 3, 80);
    }
    {
        const Face w = k.wall(wine, 0), s = k.wall(wine, 2);
        for (const Face& a : { w, s }) { stock(k.w.h, a, .8f, a.len - .8f, .15f, 5, .38f, .34f, Goods::Bottles, kWalnut * 1.3f); k.solid(a, .8f, a.len - .8f, 0, 2.1f, 0, .36f); }
        const Box3 o = k.box(wine);
        const Face t = k.at(.5f * (o.u0 + o.u1) - .6f, k.cv, kToFront);
        barrel(k.part(t), t.o, .42f, .98f, kOak * 1.2f, kIron * 2);
        k.solid(t, -.36f, .36f, 0, .98f, -.36f, .36f);
        glassAt(k.part(t).of(K::Metal), t.at(.1f, .98f, 0), .14f, Vec3(.36f, .05f, .05f));
        TowerSpot& p = k.spot(t, .75f, .5f, FolkAct::Cup, TowerUse::Work, "wine waiter"); p.from = 17; p.to = 23.5f;
        k.act(t, -.1f, .85f, TowerAct::Vend, "Taste the red", 19, .8f);
        k.spots(wine, 2.6f, 55);
    }
    const Inner in = innerRooms(k, r, l.plain, "Cloakroom", "China and silver");
    innerDoors(k, in, "CLOAKROOM", "CHINA");
    if (in.left >= 0) {
        const Box3 o = k.box(in.left);
        const Face c_ = k.at(o.u0 + 2.6f, k.cv, kToLeft);
        counter(k.w.h, c_, -2.2f, 2.2f, 1.0f, .5f, K::Varnished, kWalnut * 1.5f, kMarble * .6f, 5);
        for (float v : { -2.2f, 0.0f, 2.2f }) rail(k.w, k.at(o.u0 + 7.0f, k.cv + v, kToFront), -2.6f, 2.6f, 15, (uint32_t)(v * 3 + 50));
        TowerSpot& p = k.spot(c_, 0, -1.0f, FolkAct::Counter, TowerUse::Work, "cloakroom girl"); p.from = 12; p.to = 24; p.table = 1.0f;
        k.act(c_, 0, .75f, TowerAct::Desk, "Leave your coat", 13, .9f);
        k.troughs(in.left, 3, 70);
    }
    if (in.right >= 0) storeRoom(k, in.right, 1, 3);
    publicHalls(k, r);
}

// --------------------------------------------------------------- the ballroom ---
void ballFloor(Storey& k, const Looks& l, const Ring& r) {
    RoomLook gilt = look(Vec3(.60f, .55f, .44f), Ground::Figured, Vec3(.10f, .13f, .22f), kGold, TowerZone::Visitors);
    gilt.f.dress.dado = 1.0f; gilt.f.dress.dadoCol = kCream; gilt.f.dress.crown = .2f; gilt.f.dress.crownOut = .16f; gilt.f.dress.trim = kGold; gilt.blind = Blind::Drapes; gilt.cloth = Vec3(.12f, .18f, .36f); gilt.frame = kGold * .8f;
    const Three f = three(k, r, 0, gilt, gilt, "Bride's room", "Ballroom", "Supper bar");
    k.opening(f.big, 2, k.cu - 3.9f, k.cu - .9f, 2.6f, kGold);
    k.opening(f.big, 2, k.cu + 12.0f, k.cu + 14.0f, 2.5f, kGold);
    const Box3 b = k.box(f.big);
    const float mv = .5f * (b.v0 + b.v1);
    coffers(k.w.h, k.part(f.big), b, b.y1 - .15f, 9, 3, .30f, .13f, kCream, kNavy * 3.5f, true);
    bandstand(k, k.at(b.u0 + 4.2f, mv, kToRight), 5.4f, 4.0f, kNavy * 3, true);
    danceFloor(k, b.u0 + 6.2f, b.u0 + 24.0f, b.v0 + 3.6f, b.v1 - 3.4f);
    for (int i = 0; i < 4; ++i) pendant(k.w.h, k.w.h.at(lerpf(b.u0 + 8, b.u1 - 5, (float)i / 3.0f), b.y1 - .05f, mv), .42f, .62f, i % 2 ? Light::Tiers : Light::Rings, 230);
    // Tables at the far end and in a line under the windows; gilt chairs against the mirrors.
    for (int i = 0; i < 6; ++i) for (int j = 0; j < 4; ++j) {
        const float u = b.u0 + 26.6f + 3.4f * (float)i, v = b.v0 + 2.0f + 3.35f * (float)j;
        if (u > b.u1 - 1.5f || (j == 3 && u > k.cu + 10.0f && u < k.cu + 15.5f)) continue;
        Table t; t.r = .72f; t.chairs = 6; t.cloth = kLinen; t.who = "wedding guest"; t.from = 18; t.to = 24;
        laidTable(k, k.at(u, v, kToFront), t);
    }
    const Face back = k.wall(f.big, 2), win = k.wall(f.big, 0);
    for (float u = b.u0 + 7.0f; u < b.u1 - 1; u += 2.6f) {
        if ((u > k.cu - 5.2f && u < k.cu + .4f) || (u > k.cu + 10.7f && u < k.cu + 15.3f)) continue;
        const float x = k.x(f.big, 2, u);
        mirrorOn(k.w, back, x - .85f, x + .85f, 1.08f, 2.62f, kGold);
        for (float e : { -.5f, .5f }) { const Face c = shifted(back, x + e, .34f); chair(k.part(c), c, Seat::Slat, kGold); if (((int)(u * 3)) % 2) k.spot(c, 0, 0, FolkAct::SitCrossed, TowerUse::Wait, "sitting this one out"); }
    }
    for (float u = b.u0 + 7.4f; u < b.u0 + 25; u += 4.5f) shrub(k.w, win.at(k.x(f.big, 0, k.pier(0, u)), 0, .45f), 1.5f, .30f, kGold * .8f, kLeafCol);
    {                                                        // a dress that takes up half of the room
        const Face w = k.wall(f.left, 3), s = k.wall(f.left, 0);
        dresser(k, w, 3.2f, 1.5f, kCream, true);
        dresser(k, w, 5.4f, 1.5f, kCream, true);
        for (float x : { 3.2f, 5.4f }) { const Face c = turnedBack(shifted(w, x, .95f)); chair(k.part(c), c, Seat::Slat, kGold); TowerSpot& p = k.spot(c, 0, 0, FolkAct::Sit, TowerUse::Meet, x < 4 ? "bride" : "bridesmaid"); p.from = 11; p.to = 14; }
        const Box3 o = k.box(f.left);
        const Face d = k.at(.5f * (o.u0 + o.u1), o.v0 + 6.0f, kToFront);
        NyPart& q = k.part(d);
        lathe(q.of(K::Linen), d.o, { { .95f, .02f }, { .70f, .35f }, { .34f, .85f }, { .16f, 1.05f }, { .19f, 1.28f }, { .20f, 1.42f }, { .06f, 1.50f }, { .05f, 1.56f }, { 0, 1.57f } }, kLinen * 1.08f, 22);
        k.solid(d, -.6f, .6f, 0, 1.5f, -.6f, .6f);
        TowerSpot& p = k.spot(d, .3f, 1.05f, FolkAct::Kneel, TowerUse::Work, "dressmaker", true); p.from = 9; p.to = 14;
        k.act(d, -.35f, 1.15f, TowerAct::Sew, "Take in the bride's dress", 3, .9f);
        sofa(k.w, shifted(k.wall(f.left, 1), 6.5f, .48f), 2.2f, kLinen);
        shrub(k.w, s.at(.6f, 0, .5f), 1.3f, .3f, kGold, kLeafCol);
        k.spots(f.left, 3, 85);
    }
    {
        const Face w = k.wall(f.right, 1);
        BarLook q; q.stools = 6; q.taps = 2; q.body = kNavy * 3; q.top = kMarble; q.seat = kGold;
        barCounter(k.w, shifted(w, 0, 2.15f), 3.0f, w.len - 4.0f, q, "barman");
        TowerSpot& s = k.spot(w, .5f * w.len, 1.0f, FolkAct::Till, TowerUse::Work, "barman"); s.from = 17; s.to = 1; s.table = 1.08f;
        k.act(w, .5f * w.len, 3.1f, TowerAct::Vend, "Have a glass of punch", 10, 1.2f);
        const Box3 o = k.box(f.right);
        const Face c = k.at(o.u0 + 1.5f, o.v0 + 5.5f, kToRight);          // seven tiers and a couple on top
        teaTable(k, c, .60f, kLinen, true);
        for (int i = 0; i < 6; ++i) lathe(k.part(c).of(K::Plaster), c.at(0, .755f + .13f * (float)i, 0), { { .40f - .06f * (float)i, 0 }, { .40f - .06f * (float)i, .11f }, { .36f - .06f * (float)i, .13f }, { 0, .13f } }, i & 1 ? kLinen * 1.08f : kPaper * 1.05f, 18);
        for (float e : { -.025f, .025f }) rod(k.part(c).of(K::Linen), c.at(0, 1.535f, e), c.at(0, 1.64f, e), .02f, .008f, e < 0 ? kBlack : kLinen, 6);
        k.act(c, 0, 1.15f, TowerAct::Vend, "Take a piece of cake", 25, .8f);
        k.spots(f.right, 3, 85);
    }

    // ---- the smaller rooms at the back, each let for something else ----
    int i = 0;
    for (const Bay& e : row(k, r, 2, 11.0f)) {
        const Unit u = unitOf(k, r, e, (i & 1) != 0);
        static const char* const names[] = { "Banquet pantry", "Elm room", "Ash room", "Larch room", "Band room", "Rowan room" };
        const int kind = i++ % 6;
        const bool work = kind == 0;
        const int o = u.room(0, u.wide(), 0, u.deep, work ? l.plain : gilt, names[kind]);
        k.door(o, u.way, u.A(u.gate + .3f), titled(names[kind], work ? TowerDoorLook::Steel : TowerDoorLook::Timber, 1.3f));
        const float W = u.wide(), D = u.deep;
        const Vec3 m = k.t.inPlan(u.at(.5f * W, .5f * D, 0).o);
        if (kind == 1) {                                     // an arch of flowers, a carpet up to it
            const Face a = u.at(.5f * W, D - 1.9f, u.way);
            NyPart& q = k.part(a);
            for (float x : { -.95f, .95f }) rod(q.of(K::Wood), a.at(x, 0, 0), a.at(x, 2.0f, 0), .035f, .035f, kLinen, 7);
            for (int j = 0; j <= 26; ++j) {
                const float t = (float)j / 26.0f, x = t < .33f ? -.95f : t > .67f ? .95f : -.95f + 1.9f * (t - .33f) / .34f, y = t < .33f ? 2.0f * t / .33f : t > .67f ? 2.0f * (1 - t) / .33f : 2.0f + .42f * std::sin(PI * (t - .33f) / .34f);
                ball(q.of(K::Linen), a.at(x, y + .06f, .04f * (float)(j % 3 - 1)), Vec3(.12f, .11f, .12f), j % 3 == 0 ? Vec3(.62f, .34f, .36f) : j % 3 == 1 ? kLinen : Vec3(.26f, .40f, .18f), 4, 7);
            }
            for (float x : { -.95f, .95f }) k.solid(a, x - .12f, x + .12f, 0, 2.0f, -.12f, .12f);
            rugIn(u, .5f * W - .65f, .5f * W + .65f, 2.0f, D - 2.4f, kRed * .7f, kGold * .8f);
            chairRows(k, shifted(a, 0, 2.6f), .5f * W - .9f, std::min(9, (int)((D - 7.0f) / .95f)), 1.7f, kGold, "wedding guest");
            lectern(k, shifted(a, 0, -.35f), kCream);
            k.spot(a, 0, -1.1f, FolkAct::Stand, TowerUse::Meet, "registrar").from = 11;
            k.act(turnedBack(shifted(a, 0, .1f)), 0, -.95f, TowerAct::Read, "Read the vows on the card", 610, .8f);
        } else if (kind == 2) {                              // a society that meets about something
            const Face a = u.at(.5f * W, D - 1.6f, u.way);
            lectern(k, shifted(a, -1.3f, 0), kWalnut * 1.5f);
            k.spot(a, -1.3f, -.75f, FolkAct::Talk, TowerUse::Meet, "lecturer").from = 14;
            crate(k.part(a).of(K::Paper), a, -.6f, 2.0f, .95f, 2.45f, -.35f, -.32f, kPaper * 1.05f, 0);
            for (int j = 0; j < 5; ++j) bar(k.part(a).of(K::Moulded), a, -.3f + .44f * (float)j, .0f + .44f * (float)j, 1.1f, 1.3f + .22f * (float)((j * 2) % 5), -.32f, -.315f, j & 1 ? kRed : kNavy * 3, 0);
            for (float x : { -.5f, 1.9f }) beam(k.part(a).of(K::Brushed), a.at(x, 0, -.34f), a.at(x, .95f, -.34f), .015f, kSteel);
            k.solid(a, -.6f, 2.0f, 0, 2.45f, -.38f, -.30f, Surface::ThinMetal);
            chairRows(k, shifted(a, 0, 2.6f), .5f * W - .9f, std::min(10, (int)((D - 6.4f) / .95f)), 1.2f, kWalnut * 1.8f, "member of a society");
        } else if (kind == 3 || kind == 5) {                 // one long table in a horseshoe, or a dozen round ones
            if (kind == 3) {
                for (int s = 0; s < 3; ++s) {
                    const Face a = s == 2 ? u.at(.5f * W, D - 2.0f, u.way) : u.at(s ? W - 2.3f : 2.3f, .5f * D - .6f, s ? u.hither : u.yonder);
                    const float half = s == 2 ? .5f * W - 1.6f : .5f * D - 3.0f;
                    crate(k.part(a).of(K::Linen), a, -half, half, .10f, .755f, -.40f, .40f, kLinen, kNoFoot);
                    k.solid(a, -half, half, 0, .755f, -.40f, .40f);
                    const int n = std::max(2, (int)(2 * half / .8f));
                    for (int j = 0; j < n; ++j) {
                        const Face c = shifted(a, half * (2 * ((float)j + .5f) / (float)n - 1), -.70f);
                        chair(k.part(c), c, Seat::Slat, kGold);
                        plateAt(k.part(a).of(K::Plaster), c.at(0, .757f, .48f), .12f, Vec3(.46f, .28f, .12f));
                        if (j % 2 == 0) k.spot(c, 0, 0, j % 4 ? FolkAct::SitEat : FolkAct::SitTalk, TowerUse::Meet, "at the banquet").table = .755f;
                    }
                }
            } else for (int j = 0; j < 9; ++j) {
                Table t; t.r = .7f; t.chairs = 6; t.who = "anniversary guest";
                const float x = 1.9f + (W - 3.8f) * (float)(j % 3) / 2.0f;
                if (W < 8.5f && j % 3 == 1) continue;
                laidTable(k, u.at(x, 3.4f + (D - 5.4f) * (float)(j / 3) / 2.0f, u.sun), t);
            }
            pendant(k.w.h, k.w.h.at(m.x, k.box(o).y1, m.z), .5f, .5f, Light::Rings, 170);
        } else if (kind == 4) {                              // cases, stands, a card game that never ends
            const Face a = u.at(.5f * W, .5f * D, u.sun);
            teaTable(k, a, .5f, kOak, false);
            for (int j = 0; j < 4; ++j) { const Face c = turnedBack(shifted(u.at(.5f * W, .5f * D, j), 0, .85f)); chair(k.part(c), c, Seat::Slat, kOak); TowerSpot& p = k.spot(c, 0, 0, FolkAct::SitTable, TowerUse::Chat, "musician"); p.table = .74f; p.from = 16; p.to = 19; }
            doubleBass(k.w, shifted(k.wall(o, u.yonder), .5f * D, .5f));
            for (int j = 0; j < 5; ++j) suitcase(k, k.wall(o, u.hither), .5f * D - 2.0f + .8f * (float)j, .25f, kBlack * 2, false);
            piano(k.w, turnedBack(shifted(k.wall(o, u.sun), .5f * W, .66f)), false);
            lockers(k.w, k.wall(o, u.way), u.along(o, u.way, .6f * W), 5, kNavy * 2.5f);
        } else {
            rack(k, k.wall(o, u.yonder), 2.0f, D - 2.0f, 2.0f, .45f, 0);
            for (int j = 0; j < 3; ++j) trolley(k.w, u.at(.45f * W, 4.0f + 2.4f * (float)j, u.yonder), kSteel, 3);
            const Face h = k.wall(o, u.hither);
            const float x0 = std::min(u.along(o, u.hither, 5.0f), u.along(o, u.hither, D - 1.0f)), x1 = std::max(u.along(o, u.hither, 5.0f), u.along(o, u.hither, D - 1.0f));
            range(k, shifted(h, 0, .82f), x0, std::min(x1, x0 + 4.2f), true);
            TowerSpot& p = k.spot(h, x0 + 2.0f, 1.4f, FolkAct::Cook, TowerUse::Work, "banquet cook", true); p.from = 14; p.to = 23; p.table = .9f;
        }
        if (work) k.troughs(o, 3.2f, 80); else k.spots(o, 3.6f, 95);
    }
    const int cloak = endRoom(k, r, 3, gilt, "Cloakroom"), chairs = endRoom(k, r, 1, l.plain, "Chair store");
    {
        const Box3 o = k.box(cloak);
        const Face c = k.at(o.u1 - 2.4f, k.cv, kToRight);
        counter(k.w.h, c, -3.4f, 3.4f, 1.0f, .5f, K::SignBoard, kCream, kMarble, 7);
        for (float v : { -3.2f, -1.1f, 1.1f, 3.2f }) rail(k.w, k.at(o.u0 + 1.9f, k.cv + v, kToFront), -1.6f, 1.6f, 11, (uint32_t)(v * 7 + 90));
        TowerSpot& p = k.spot(c, 0, -1.0f, FolkAct::Counter, TowerUse::Work, "cloakroom girl"); p.from = 17; p.to = 1; p.table = 1.0f;
        k.act(c, 0, .75f, TowerAct::Desk, "Leave your coat", 13, .9f);
        k.spots(cloak, 2.8f, 75);
    }
    {                                                        // three hundred of them, one on the other
        const Box3 o = k.box(chairs);
        for (int a = 0; a < 5; ++a) for (int j = 0; j < 4; ++j) {
            const Face c = k.at(o.u0 + 2.4f + 1.15f * (float)j, o.v0 + .9f + 2.2f * (float)a, kToLeft);
            for (int z = 0; z < 4; ++z) chair(k.part(c), shifted(c, 0, .03f * (float)z, .23f * (float)z), Seat::Slat, kGold * (.8f + .05f * (float)z));
            k.solid(c, -.24f, .24f, 0, 1.5f, -.28f, .30f);
        }
        k.troughs(chairs, 3.2f, 70);
    }
    const Inner in = innerRooms(k, r, gilt, "Photographer", "Flowers");
    innerDoors(k, in, "PHOTOGRAPHER", "FLOWERS");
    if (in.left >= 0) {
        const Face w = k.wall(in.left, 1);
        panel(k.part(w).of(K::Plaster), w, 1.6f, w.len - 1.6f, .02f, 2.7f, .02f, Vec3(.30f, .36f, .42f));
        const Face s = shifted(w, .5f * w.len, 1.1f);
        sofa(k.w, s, 1.6f, kGold * .8f);
        k.spot(s, -.35f, .1f, FolkAct::Sit, TowerUse::Meet, "bride"); k.spot(s, .35f, .1f, FolkAct::Sit, TowerUse::Meet, "bridegroom");
        const Vec3 c = s.at(.0f, 1.35f, 3.6f);
        for (int j = 0; j < 3; ++j) { const float a = TWO_PI * (float)j / 3.0f; beam(k.part(s).of(K::Wood), c, c + Vec3(.4f * std::sin(a), -1.35f, .4f * std::cos(a)), .018f, kOak); }
        block(k.part(s).of(K::Varnished), c + kUp * .12f, s.r * .13f, kUp * .12f, s.n * .14f, kWalnut * 1.5f);
        k.solid(s, -.3f, .3f, 0, 1.6f, 3.35f, 3.85f);
        k.spot(s, .0f, 4.35f, FolkAct::Photo, TowerUse::Work, "photographer", true);
        for (float x : { -2.4f, 2.4f }) spotlight(k.w, s.at(x, 2.3f, 2.2f), s.at(0, .8f, 0), kDay, 1.0f);
        k.spots(in.left, 3, 80);
    }
    if (in.right >= 0) florist(k, in.right, 1);
    publicHalls(k, r);
}

// ------------------------------------------------------------- the ground floor ---
void fountain(Storey& k, float u, float v) {
    const Vec3 o = k.w.h.at(u, k.y, v);
    NyPart& q = k.w.h.things.at(o);
    Mesh& m = q.of(K::Stone);
    lathe(m, o, { { 1.55f, 0 }, { 1.60f, .08f }, { 1.45f, .14f }, { 1.45f, .40f }, { 1.62f, .46f }, { 1.62f, .52f }, { 1.35f, .52f }, { 1.33f, .38f } }, kMarble, 24);
    lathe(q.of(K::Metal), o, { { 1.34f, .40f }, { 0, .41f } }, Vec3(.10f, .26f, .28f), 24);
    lathe(m, o, { { .26f, .38f }, { .14f, .55f }, { .12f, .95f }, { .30f, 1.08f }, { .72f, 1.20f }, { .74f, 1.25f }, { .60f, 1.22f }, { .10f, 1.16f }, { .08f, 1.55f }, { .24f, 1.66f }, { .25f, 1.70f }, { 0, 1.68f } }, kMarble * 1.05f, 18);
    for (int i = 0; i < 12; ++i) {                           // water over two rims
        const float a = TWO_PI * (float)i / 12.0f;
        const Vec3 d(std::sin(a), 0, std::cos(a));
        rod(q.of(K::Metal), o + d * .74f + kUp * 1.24f, o + d * .92f + kUp * .42f, .012f, .022f, Vec3(.52f, .62f, .66f), 5);
        if (i & 1) rod(q.of(K::Metal), o + d * .25f + kUp * 1.69f, o + d * .42f + kUp * 1.23f, .008f, .014f, Vec3(.52f, .62f, .66f), 5);
    }
    k.w.s.out.solid(o + kUp * .26f, Vec3(1.35f, .26f, 1.35f), Surface::Stone);
    k.lamp(u, .9f, v, 60, 6, Vec3(.55f, .85f, .9f));
}
void birdcage(Storey& k, const Face& f) {                    // the bellboys' trolley: a brass hoop over a red carpet
    NyPart& q = k.part(f);
    Mesh& m = q.of(K::Metal);
    crate(q.of(K::Moulded), f, -.55f, .55f, .20f, .25f, -.30f, .30f, kRed * .8f, 0);
    crate(m, f, -.58f, .58f, .16f, .20f, -.33f, .33f, kBrass, 0);
    for (float x : { -.54f, .54f }) for (float d : { -.28f, .28f }) {
        ball(m, f.at(x * .9f, .08f, d), Vec3(.075f, .08f, .075f), kBlack, 4, 7);
        rod(m, f.at(x, .2f, d), f.at(x, 1.45f, d), .016f, .016f, kBrass, 6);
        for (int i = 0; i < 4; ++i) {                        // bent over to meet the other three
            const float a = HALF_PI * (float)i / 4.0f, b = HALF_PI * (float)(i + 1) / 4.0f;
            rod(m, f.at(x * std::cos(a), 1.45f + .40f * std::sin(a), d * std::cos(a)), f.at(x * std::cos(b), 1.45f + .40f * std::sin(b), d * std::cos(b)), .016f, .016f, kBrass, 6);
        }
    }
    for (int i = 0; i < 3; ++i) crate(q.of(K::Hide), f, -.45f + .30f * (float)i, -.20f + .30f * (float)i, .25f, .70f - .09f * (float)i, -.22f, .20f, i == 1 ? kBottle : kLeather * 1.5f, kNoFoot);
    k.solid(f, -.58f, .58f, 0, 1.4f, -.33f, .33f, Surface::Metal);
}
void palmCourt(Storey& k, int room) {
    const Box3 b = k.box(room);
    const float mu = .5f * (b.u0 + b.u1), mv = b.v0 + .52f * (b.v1 - b.v0);
    fountain(k, mu, mv);
    // Tables in two rings round the water, palms where the rings would meet the walls.
    for (int ring = 0; ring < 2; ++ring) {
        const int n = ring ? 14 : 8;
        for (int i = 0; i < n; ++i) {
            const float a = TWO_PI * ((float)i + .5f) / (float)n, ru = ring ? 7.6f : 4.1f, rv = ring ? 9.2f : 4.7f;
            const float u = mu + ru * std::sin(a), v = mv + rv * std::cos(a);
            if (v < b.v0 + 5.6f && u > b.u1 - 6.0f) continue;                   // the way in from the lobby
            if (v > b.v1 - 4.8f && std::fabs(u - mu) < 3.6f) continue;          // before the music
            Table t; t.r = .42f; t.chairs = i % 2 ? 2 : 3; t.wood = Vec3(.52f, .50f, .42f); t.cloth = i % 3 ? kLinen : Vec3(.44f, .56f, .46f); t.candle = false; t.who = "at tea"; t.from = 11; t.to = 20;
            laidTable(k, k.at(u, v, kToFront), t);
        }
    }
    for (float s : { -1.0f, 1.0f }) for (int i = 0; i < 5; ++i) {
        const float u = mu + s * (.5f * (b.u1 - b.u0) - .55f), v = lerpf(b.v0 + 6.4f, b.v1 - .6f, (float)i / 4.0f);
        palm(k.w.h, u, k.y, v, 1.9f, kBottle * 1.6f);
        k.w.s.out.solid(k.w.h.at(u, k.y + .26f, v), Vec3(.26f, .26f, .26f));
    }
    const Face p = k.at(mu, b.v1 - 2.6f, kToRight);
    piano(k.w, p, true);
    TowerSpot& s = k.spot(p, 0, -.45f, FolkAct::SitTable, TowerUse::Work, "pianist"); s.table = .74f; s.from = 15; s.to = 20;
    k.act(turnedBack(p), 0, .80f, TowerAct::Piano, "Sit down at the piano", 5, 1.0f);
    const Face w = k.wall(room, 3);
    const float x = k.x(room, 3, b.v0 + 3.0f);
    buffet(k.w, shifted(w, 0, .95f), x - 1.6f, x + 1.6f, .95f, .55f, K::SignBoard, kCream * .9f, kMarble, 4);
    NyPart& q = k.part(shifted(w, x));
    for (int i = 0; i < 3; ++i) for (int t = 0; t < 3; ++t) lathe(q.of(K::Plaster), w.at(x - 1.1f + 1.1f * (float)i, .95f + .16f * (float)t, .68f), { { .20f - .05f * (float)t, 0 }, { .20f - .05f * (float)t, .015f }, { .02f, .02f }, { .015f, .15f } }, i & 1 ? kGold : kTileWhite, 12);
    k.act(w, x, 1.65f, TowerAct::Vend, "Take tea and a cake", 11, 1.1f);
    TowerSpot& c = k.spot(k.at(b.u0 + 2.5f, b.v0 + 5.0f, kToRight), 0, 0, FolkAct::Tray, TowerUse::Work, "waiter"); c.from = 11; c.to = 20;
    for (int side = 1; side < 4; side += 2) for (float v = b.v0 + 7.6f; v < b.v1 - 1.5f; v += 4.4f) {       // looking glasses in arches of lattice
        const Face f = k.wall(room, side);
        const float m = k.x(room, side, v);
        mirrorOn(k.w, f, m - .8f, m + .8f, 1.15f, 2.75f, kGold);
        for (int j = 0; j < 7; ++j) for (float e : { -1.0f, 1.0f }) beam(k.part(shifted(f, m)).of(K::SignBoard), f.at(m + e * .95f, 1.1f + .24f * (float)j, .02f), f.at(m + e * 1.35f, 1.34f + .24f * (float)j, .02f), .010f, kBottle * 1.8f);
    }
    for (int i = 0; i < 4; ++i) pendant(k.w.h, k.w.h.at(mu + (i & 1 ? 4.6f : -4.6f), b.y1 - .05f, mv + (i & 2 ? 6.0f : -6.0f)), .7f, .36f, Light::Lantern, 165);
}
void alderBar(Storey& k, int room) {
    const Box3 b = k.box(room);
    const Face w = k.wall(room, 1), o = k.wall(room, 3), f = k.wall(room, 2);
    BarLook q; q.stools = 10; q.taps = 4; q.body = kWalnut * 1.3f; q.top = kGranite; q.seat = kLeather * 1.6f;
    const float a = k.x(room, 1, b.v0 + 3.2f), c = k.x(room, 1, b.v0 + 14.0f), x0 = std::min(a, c), x1 = std::max(a, c);
    barCounter(k.w, shifted(w, 0, 2.4f), x0, x1, q, "barman");
    for (float t : { .28f, .72f }) { TowerSpot& s = k.spot(w, lerpf(x0, x1, t), 1.22f, FolkAct::Counter, TowerUse::Work, "barman"); s.from = 12; s.to = 2; s.table = 1.08f; }
    k.act(w, lerpf(x0, x1, .5f), 3.3f, TowerAct::Vend, "Order an Aldergate", 10, 1.4f);
    for (int i = 0; i < 10; i += 2) { TowerSpot& s = k.spot(w, lerpf(x0, x1, ((float)i + .5f) / 10.0f), 2.82f, FolkAct::SitStool, TowerUse::Lunch, "at the bar", true); s.seat = .74f; s.table = 1.08f; s.from = 16; s.to = 1; }
    for (int i = 0; i < 4; ++i) {                            // booths under small lamps
        const float x = k.x(room, 3, b.v0 + 8.0f + 3.3f * (float)i);
        for (float e : { -1.25f, 1.25f }) {
            NyPart& p = k.part(shifted(o, x));
            const float back = x + e + (e > 0 ? .05f : -.05f);
            crate(p.of(K::Hide), o, x + e - (e > 0 ? .42f : 0), x + e + (e > 0 ? 0 : .42f), .12f, .46f, .05f, 1.35f, kLeather * 1.6f, 0);
            crate(p.of(K::Varnished), o, back - .05f, back + .05f, 0, 1.30f, 0, 1.4f, kWalnut * 1.4f);
            k.solid(o, x + e - (e > 0 ? .42f : .1f), x + e + (e > 0 ? .1f : .42f), 0, .46f, 0, 1.35f);
            const Face s{ o.at(x + e * .80f, 0, .75f), o.n * (e > 0 ? 1.0f : -1.0f), o.r * (e > 0 ? -1.0f : 1.0f), 0 };
            TowerSpot& t = k.spot(s, 0, 0, e > 0 ? FolkAct::SitDrink : FolkAct::SitTalk, TowerUse::Lunch, "in a booth"); t.table = .74f; t.tableAt = .5f; t.from = 17; t.to = 1; t.group = 700 + i;
        }
        crate(k.part(shifted(o, x)).of(K::Varnished), o, x - .42f, x + .42f, .71f, .75f, .10f, 1.25f, kWalnut * 1.9f, 0);
        crate(k.part(shifted(o, x)).of(K::Varnished), o, x - .05f, x + .05f, 0, .71f, .4f, .9f, kWalnut, kNoFoot);
        k.solid(o, x - .42f, x + .42f, 0, .75f, .05f, 1.2f);
        painting(k.w.h, o, x, 1.45f, 1.2f, .75f, i & 1 ? Picture::Harbour : Picture::Portrait, kGold);
    }
    bandstand(k, shifted(f, .5f * f.len, 3.6f), 4.2f, 3.2f, kWalnut * 1.4f, false);
    for (int i = 0; i < 6; ++i) { Table t; t.r = .36f; t.chairs = 2; t.wood = kWalnut * 1.6f; t.cloth = kBottle; t.who = "listening"; t.from = 17; t.to = 1; laidTable(k, k.at(b.u0 + 5.6f + 3.3f * (float)(i % 3), b.v1 - 6.4f - 2.6f * (float)(i / 3), kToBack), t); }
    for (int i = 0; i < 6; ++i) {                            // deep chairs in the middle of the floor, for those who are not listening
        const float u = b.u0 + 6.2f + 4.4f * (float)(i % 2), v = b.v0 + 3.4f + 4.6f * (float)(i / 2);
        const int n = i % 3 == 0 ? 4 : 3;
        teaTable(k, k.at(u, v, kToFront), .36f, kWalnut * 1.6f, false);
        for (int j = 0; j < n; ++j) {
            const Face seat_ = turnedBack(shifted(k.at(u, v, HALF_PI * (float)j + (i & 1 ? .4f : 0.0f)), 0, 1.20f));
            armchair(k, seat_, i % 2 ? kLeather * 1.5f : kBottle * 1.7f);
            if ((i + j) % 3) { TowerSpot& s = k.spot(seat_, 0, 0, j % 2 ? FolkAct::SitTalk : FolkAct::SitDrink, TowerUse::Chat, "in the bar"); s.from = 16; s.to = 1; s.group = 720 + i; }
        }
        glassAt(k.part(k.at(u, v, 0)).of(K::Metal), k.w.h.at(u + .12f, k.y + .745f, v), .10f, Vec3(.46f, .24f, .06f));
    }
    rug(k.w, b.u0 + 4.0f, b.u0 + 12.8f, b.v0 + 1.4f, b.v0 + 14.6f, k.y, kRed * .45f, kGold * .7f);
    k.spots(room, 3.2f, 95);
}
void telephones(Storey& k, int room) {                       // every call in the house goes through six pairs of hands
    const Face f = k.wall(room, 2);
    const int n = std::max(3, (int)((f.len - 1.6f) / .95f));
    for (int i = 0; i < n; ++i) {
        const float x = f.len * .5f + .95f * ((float)i - .5f * (float)(n - 1));
        NyPart& q = k.part(shifted(f, x));
        Mesh& m = q.of(K::Wood);
        bar(m, f, x - .46f, x + .46f, 0, .74f, .10f, .62f, kWalnut * 1.5f, kNoFoot);
        bar(m, f, x - .46f, x + .46f, .74f, 1.75f, .10f, .34f, kWalnut * 1.5f, 0);
        panel(q.of(K::Enamel), f, x - .42f, x + .42f, .84f, 1.70f, .345f, kBlack);
        for (int r = 0; r < 7; ++r) for (int c = 0; c < 9; ++c) {
            const bool lit = (r * 7 + c * 5 + i * 3) % 11 == 0;
            bar(lit ? q.glow : q.of(K::Bronze), f, x - .39f + .09f * (float)c, x - .365f + .09f * (float)c, .92f + .11f * (float)r, .945f + .11f * (float)r, .345f, .355f, lit ? kNeonGold : kBrass, 0);
        }
        for (int c = 0; c < 6; ++c) {                        // cords hang from one hole and end in another
            const Vec3 a = f.at(x - .32f + .125f * (float)c, .76f, .50f), z = f.at(x - .39f + .09f * (float)((c * 5 + i) % 9), .93f + .11f * (float)((c * 3 + i) % 7), .36f), s = (a + z) * .5f - kUp * .10f + f.n * .08f;
            for (int j = 0; j < 2; ++j) rod(q.of(K::Moulded), j ? s : a, j ? z : s, .006f, .006f, c % 2 ? kRed : kBottle * 1.4f, 4);
        }
        k.solid(f, x - .46f, x + .46f, 0, 1.75f, .1f, .62f);
        const Face c = turnedBack(shifted(f, x, 1.05f));
        chair(k.part(c), c, Seat::Slat, kOak);
        if (i != n / 2) { TowerSpot& s = k.spot(c, 0, 0, FolkAct::SitTable, TowerUse::Post, "telephone operator"); s.table = .74f; s.tableAt = .3f; s.from = 0; s.to = 24; }
        else k.act(f, x, 1.45f, TowerAct::Sort, "Connect the calls", 10, .7f);
    }
    clockOn(k.w, f, .5f * f.len, 2.35f, .24f);
    const Box3 b = k.box(room);
    const Face d = k.at(.5f * (b.u0 + b.u1), b.v1 - 4.6f, kToBack);
    desk(k.w, d, 1.5f, Desk::Clerk, false);
    deskChair(k.w, shifted(d, 0, -1.22f), kLeather);
    TowerSpot& s = k.spot(shifted(d, 0, -1.22f), 0, 0, FolkAct::SitRead, TowerUse::Work, "supervisor"); s.table = .76f;
    k.troughs(room, 3, 75);
}
void groundOf(Storey& k) {
    const Looks l = looks(k);
    GroundLook g;
    g.lobby = look(kMarble * .95f, Ground::Checks, kMarble * .85f, kBottle * .9f, TowerZone::Public);
    g.lobby.f.dress.skin = K::Stone; g.lobby.f.grain = .8f; g.lobby.f.dress.crown = .3f; g.lobby.f.dress.crownOut = .24f; g.lobby.f.dress.trim = kGold; g.lobby.ambient = .36f; g.lobby.muffle = .55f;
    g.hall = l.plain; g.back = l.plain;
    g.left = "Palm court"; g.right = "Alder bar";
    g.leftLook = look(Vec3(.52f, .56f, .46f), Ground::Tiles, kMarble * .9f, kMarble * .7f, TowerZone::Public); g.leftLook.f.dress.dado = 1.0f; g.leftLook.f.dress.dadoCol = kCream; g.leftLook.f.dress.crown = .2f; g.leftLook.f.dress.crownOut = .16f; g.leftLook.f.grain = .7f;
    g.rightLook = look(kWalnut * 1.7f, Ground::Carpet, kBottle * .7f, kBlack, TowerZone::Public); g.rightLook.f.dress.skin = K::Wood; g.rightLook.f.dress.crown = .16f; g.rightLook.f.dress.crownOut = .14f; g.rightLook.ambient = .22f; g.rightLook.muffle = .8f;
    g.metal = kBrass; g.art = true;
    const GroundPlan p = groundFloor(k, g, { "Manager", "House detective", "Bellboys", "Telephones", "Baggage", "Flowers" });
    Storey::Services s = washrooms(k, l.tiled, g.lobby, l.stair);
    s.look.zone = TowerZone::Public; s.metal = kBrass; s.art = true;
    k.core(s);

    const Box3 b = k.box(p.lobby);
    const Face back = k.wall(p.lobby, 2), east = k.wall(p.lobby, 1), west = k.wall(p.lobby, 3);
    coffers(k.w.h, k.part(p.lobby), b, b.y1 - .16f, 6, 4, .24f, .14f, kCream * .95f, kBottle * 1.6f, true);
    // The desk with the keys behind it on the right, those who know everything on the left.
    const float ex = k.x(p.lobby, 1, b.v0 + 11.6f), wx = k.x(p.lobby, 3, b.v0 + 10.4f);
    reception(k, shifted(east, ex, 2.35f), 6.4f, kWalnut * 1.5f, kMarble * .5f, "Take a room for the night", "desk clerk");
    k.out.dos.back().id = 10;
    keyRack(k, east, ex - 3.0f, ex + 3.0f, 1.05f, 7, kWalnut * 1.6f);
    for (float x : { -2.0f, 2.0f }) dial(k.part(east).of(K::Bronze), k.part(east).glow, east.at(ex + x, 2.68f, .06f), east.r, east.n, .17f, kBrass);
    signOver(k.w, east, ex, 2.60f, .15f, "RECEPTION", kWalnut, kGold * 1.4f);
    reception(k, shifted(west, wx, 2.1f), 2.4f, kWalnut * 1.5f, kMarble * .5f, "Ask the concierge", "concierge");
    k.out.dos.back().id = 11;
    keyRack(k, west, wx - .7f, wx + .7f, 1.15f, 4, kWalnut * 1.6f);
    signOver(k.w, west, wx, 2.35f, .13f, "CONCIERGE", kWalnut, kGold * 1.4f);
    directory(k, back, k.x(p.lobby, 2, k.cu - 4.95f), kBrass);
    coinPhone(k, back, k.x(p.lobby, 2, k.cu + 5.3f), "Call from the lobby", 1);
    coinPhone(k, back, k.x(p.lobby, 2, k.cu + 6.6f), "Call from the lobby", 1);
    shoeStand(k, west, k.x(p.lobby, 3, b.v0 + 15.8f));
    // Four columns round a carpet, and on the carpet a table for one bowl of flowers.
    const float cv = b.v0 + 8.2f;
    for (float u : { -5.4f, 5.4f }) for (float v : { b.v0 + 5.0f, b.v0 + 12.6f }) {
        column(k.part(p.lobby).of(K::Marble), k.w.h.at(k.cu + u, k.y, v), b.y1 - .14f - k.y, .34f, Capital::Leaves, kMarble * 1.02f, 14);
        k.w.s.solid(k.cu + u - .34f, k.cu + u + .34f, k.y, b.y1, v - .34f, v + .34f);
        const Face e = k.at(k.cu + u, v + .95f, kToBack);
        sofa(k.w, e, 1.7f, kBottle * 1.8f);
        k.spot(e, -.35f, .1f, FolkAct::SitPaper, TowerUse::Wait, "guest"); k.spot(e, .4f, .1f, FolkAct::SitCrossed, TowerUse::Wait, "guest");
    }
    rug(k.w, k.cu - 3.6f, k.cu + 3.6f, cv - 2.6f, cv + 2.6f, k.y, kBottle * .9f, kGold * .8f);
    const Face t = k.at(k.cu, cv, kToFront);
    NyPart& q = k.part(t);
    lathe(q.of(K::Varnished), t.o, { { .42f, 0 }, { .16f, .10f }, { .12f, .60f }, { .60f, .74f }, { .88f, .76f }, { .88f, .80f }, { 0, .80f } }, kWalnut * 1.6f, 20);
    k.solid(t, -.64f, .64f, 0, .8f, -.64f, .64f);
    lathe(q.of(K::Moulded), t.at(0, .80f, 0), { { .12f, 0 }, { .24f, .20f }, { .16f, .42f }, { .22f, .48f } }, kNavy * 3.5f, 14);
    for (int i = 0; i < 26; ++i) {
        const float a = 2.39996f * (float)i, r = .10f + .10f * std::sqrt((float)i), h = 1.72f - .55f * r * r + .05f * (float)(i % 3);
        const Vec3 c = t.at(r * std::sin(a), h, r * std::cos(a));
        beam(q.of(K::Grass), t.at(0, 1.26f, 0), c, .008f, kLeafCol * .8f);
        ball(q.of(K::Linen), c, Vec3(.085f, .075f, .085f), i % 3 == 0 ? kLinen * 1.05f : i % 3 == 1 ? Vec3(.62f, .22f, .26f) : Vec3(.62f, .46f, .14f), 4, 7);
    }
    pendant(k.w.h, k.w.h.at(k.cu, b.y1 - .05f, cv), .5f, .75f, Light::Rings, 260);
    for (float u : { -8.4f, 8.4f }) for (float v : { 5.0f, 13.5f }) pendant(k.w.h, k.w.h.at(k.cu + u, b.y1 - .05f, b.v0 + v), .5f, .34f, Light::Lantern, 150);
    // The bell captain by the doors; his boys, his cages.
    const Face bell = k.at(k.cu - 8.2f, b.v0 + 5.6f, kToRight);
    lectern(k, bell, kWalnut * 1.6f);
    k.spot(bell, 0, -.75f, FolkAct::Stand, TowerUse::Post, "bell captain").to = 24;
    k.out.spots.back().from = 0;
    birdcage(k, k.at(k.cu - 9.8f, b.v0 + 3.4f + 3.9f, kToRight));
    birdcage(k, k.at(k.cu + 9.6f, b.v0 + 6.6f, kToLeft));
    k.act(turnedBack(k.at(k.cu + 9.6f, b.v0 + 6.6f, kToLeft)), 0, .95f, TowerAct::Sort, "Take the bags up for a tip", 1, .9f);
    for (float v : { 7.0f, 8.2f }) { TowerSpot& z = k.spot(k.at(k.cu + 7.6f, b.v0 + v, kToLeft), 0, 0, FolkAct::Wait, TowerUse::Work, "bellboy"); z.from = 6; z.to = 23; }
    TowerSpot& door_ = k.spot(k.at(k.cu + 1.5f, b.v0 + 1.4f, kToBack), 0, 0, FolkAct::Stand, TowerUse::Post, "doorman"); door_.from = 0; door_.to = 24;

    if (p.left >= 0) palmCourt(k, p.left);
    if (p.right >= 0) alderBar(k, p.right);
    {                                                        // the manager keeps a sofa for people who shout
        const int o = p.back[0];
        const Box3 e = k.box(o);
        const Face d = k.at(.5f * (e.u0 + e.u1), e.v1 - 3.4f, kToFront);
        desk(k.w, d, 1.9f, Desk::Boss, true);
        deskChair(k.w, shifted(d, 0, -1.42f), kLeather);
        TowerSpot& m = k.spot(shifted(d, 0, -1.42f), 0, 0, FolkAct::SitRead, TowerUse::Work, "manager"); m.table = .76f; m.from = 8; m.to = 19;
        k.act(turnedBack(d), 0, 1.54f, TowerAct::Computer, "Look at tonight's list", 960, .75f);
        for (float x : { -.6f, .6f }) { const Face v = turnedBack(shifted(d, x, .95f)); armchair(k, v, kLeather * 1.4f); k.spot(v, 0, 0, FolkAct::SitTalk, TowerUse::Wait, "guest with a complaint"); }
        cabinets(k.w, k.wall(o, 3), 2.0f, 8, kWalnut * 1.6f);
        sofa(k.w, shifted(k.wall(o, 1), 8.5f, .48f), 2.2f, kLeather * 1.5f);
        painting(k.w.h, k.wall(o, 1), 8.5f, 1.35f, 1.4f, .9f, Picture::Portrait, kGold);
        const Face w = k.wall(o, 2);
        NyPart& z = k.part(shifted(w, 1.4f));
        bar(z.of(K::Metal), w, .9f, 1.9f, 0, 1.25f, .02f, .75f, kSage * .8f, kNoFoot);
        bar(z.of(K::Metal), w, .97f, 1.83f, .08f, 1.18f, .75f, .78f, kSage, 0);
        dial(z.of(K::Chrome), z.glow, w.at(1.4f, .75f, .80f), w.r, w.n, .09f, kChrome);
        k.solid(w, .9f, 1.9f, 0, 1.25f, 0, .78f, Surface::Metal);
        k.act(w, 1.4f, 1.2f, TowerAct::Safe, "Try the hotel safe", 110, .7f);
        k.troughs(o, 3.2f, 75);
    }
    guardRoom(k, p.back[1], 0);
    {
        const Face f = k.wall(p.back[1], 3);                 // faces the house has reason to remember
        board(k.w, f, .5f * f.len, 1.0f, 2.4f, 1.2f, true);
        k.act(f, .5f * f.len, .9f, TowerAct::Read, "Look at the faces on the board", 611, 1.0f);
    }
    lockerRoom(k, p.back[2], 0, kBottle * 2);
    telephones(k, p.back[3]);
    {
        const int o = p.back[4];
        const Box3 e = k.box(o);
        for (int i = 0; i < 3; ++i) {
            const Face f = k.at(lerpf(e.u0 + 2.2f, e.u1 - .8f, (float)i / 2.0f), .5f * (e.v0 + e.v1) + 1.2f, kToLeft);
            rack(k, f, -5.2f, 5.2f, 2.1f, .60f, 0);
            for (int j = 0; j < 5; ++j) suitcase(k, f, -4.2f + 2.0f * (float)j, .84f, j % 2 ? kLeather * 1.6f : kNavy * 2, false);
        }
        TowerSpot& m = k.spot(k.wall(o, 0), 2.4f, 1.6f, FolkAct::Bags, TowerUse::Work, "baggage man"); m.from = 6; m.to = 22;
        k.act(k.wall(o, 0), 3.6f, .9f, TowerAct::Read, "Read the unclaimed labels", 612, .9f);
        k.troughs(o, 3.2f, 70);
    }
    florist(k, p.back[5], 0);
    if (p.dock >= 0) loadingDock(k, p.dock);
}
void floorOf(Storey& k) {
    const Looks l = looks(k);
    const Ring r = ringed(k, l.hall, "Corridor");
    const int use = k.plan.use;
    if (use == Dining || use == Ball || use == Club || use == Laundry || use == Staff || use == Baths || use == Cloud) k.core(washServices(k, l));
    switch (use) {
    case Dining:    diningFloor(k, l, r); break;
    case Ball:      ballFloor(k, l, r); break;
    case Club:      clubFloor(k, l, r); break;
    case Laundry:   laundryFloor(k, l, r); break;
    case Staff:     staffFloor(k, l, r); break;
    case Baths:     bathsFloor(k, l, r); break;
    case Samples:   samplesFloor(k, l, r); break;
    case Redone:    redoneFloor(k, l, r); break;
    case Residents: residentsFloor(k, l, r); break;
    case Cloud:     cloudFloor(k, l, r); break;
    case President: presidentFloor(k, l, r); break;
    default:        guestFloor(k, l, r); break;
    }
}
}

const KindRule kGrandHotel = { plansOf, groundOf, floorOf };

} } // namespace pm::nytower
