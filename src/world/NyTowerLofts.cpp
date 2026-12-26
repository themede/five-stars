// NyTowerLofts.cpp - NEEDLE TRADES HALL: a house where a coat can be cut on the third
// floor, sewn on the fourth, pressed on the fifth and sold on the tenth. Who rents what,
// the goods entrance and the lunch counter below, and one designer who never goes home.
#include "NyTowerLofts.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm { namespace nytower { namespace homes {
using namespace nymesh;
using namespace towercore;

namespace {
enum Use { Trimmings = 1, Cutting, Sewing, Pressing, Furs, Hats, Patterns, Showrooms, Union, Dance, Vacant, Loft };
struct Tenant { int use; const char* name; };
// From the first storey up.
const Tenant kWho[20] = {
    { Trimmings, "ORMOND & PELL BUTTONS" }, { Cutting, "HARBECK CUTTING ROOMS" }, { Sewing, "DOVE SHIRTWAISTS" }, { Pressing, "BRIGHT & LOWE PRESSERS" },
    { Furs, "KASIMIR FURS" }, { Sewing, "LINDQVIST COATS" }, { Cutting, "TOLLIVER CLOAKS" }, { Hats, "PIPPIN & DAUGHTERS HATS" },
    { Showrooms, "MAISON ARDELLE" }, { Union, "NEEDLE WORKERS LOCAL 14" }, { Sewing, "SILVER THIMBLE GOWNS" }, { Dance, "RADKO SCHOOL OF DANCE" },
    { Vacant, "TO LET" }, { Patterns, "MERRIDEW PATTERNS" }, { Showrooms, "HOUSE OF TANSY" }, { Hats, "BRIM & CROWN" },
    { Sewing, "FOUR SISTERS LINGERIE" }, { Pressing, "NIGHTINGALE FINISHERS" }, { Patterns, "OSTRAVA DRAFTING" }, { Loft, "AUREL VANE" },
};
void plansOf(const TowerAt&, std::vector<TowerStoreyPlan>& all) {
    const int last = (int)all.size() - 2;
    for (int i = 1; i <= last; ++i) {
        const Tenant& t = i == last ? kWho[19] : kWho[(i - 1) % 19];
        TowerStoreyPlan& p = all[(size_t)i];
        p.use = t.use;
        p.zone = t.use == Loft ? TowerZone::Private : t.use == Vacant ? TowerZone::Shut : t.use == Trimmings || t.use == Showrooms || t.use == Union || t.use == Dance ? TowerZone::Public : TowerZone::Staff;
        if (p.zone == TowerZone::Shut) p.zone = TowerZone::Visitors;           // nobody minds who looks at an empty storey
        std::snprintf(p.tenant, sizeof p.tenant, "%s", t.name);
    }
}

// Whitewash over brick, boards black with oil, pipes; or the same made elegant.
enum Look { Rough, Clean, Rich, Cold, Hall_, Dark };
RoomLook lookOf(int l) {
    RoomLook r;
    switch (l) {
    case Clean: r = look(kWhitewash * .95f, Ground::Boards, kOak * 1.1f, kOak * .85f, TowerZone::Staff); r.f.dress.dado = 1.1f; r.f.dress.dadoSkin = K::Plaster; r.f.dress.dadoCol = kSage * 1.1f; r.blind = Blind::Roller; r.cloth = kLinen * .9f; break;
    case Rich:  r = look(Vec3(.60f, .53f, .46f), Ground::Carpet, Vec3(.26f, .22f, .26f), Vec3(.24f, .20f, .24f), TowerZone::Visitors); r.f.dress.crown = .18f; r.f.dress.crownOut = .14f; r.f.dress.dado = .9f; r.f.dress.dadoCol = kWhitewash; r.blind = Blind::Drapes; r.cloth = Vec3(.44f, .34f, .30f); r.frame = kBronze * 1.4f; break;
    case Cold:  r = look(Vec3(.50f, .56f, .58f), Ground::Plain, kSteel * .7f, kSteel * .7f, TowerZone::Private); r.f.dress.dado = 1.6f; r.f.dress.dadoSkin = K::Metal; r.f.dress.dadoCol = kSteel; r.blind = Blind::Paper; r.muffle = .9f; break;
    case Hall_: r = look(Vec3(.50f, .48f, .40f), Ground::Boards, kOak * .8f, kOak * .65f, TowerZone::Public); r.f.dress.dado = 1.3f; r.f.dress.dadoSkin = K::Plaster; r.f.dress.dadoCol = kBrick * .8f; break;
    case Dark:  r = look(kSlate * 2.2f, Ground::Boards, kOak * .7f, kOak * .6f, TowerZone::Visitors); r.blind = Blind::Drapes; r.cloth = kSlate * 1.6f; r.frame = kSlate; r.f.ceiling = kSlate * 1.5f; break;
    default:    r = look(kWhitewash * .82f, Ground::Boards, kOak * .75f, kOak * .55f, TowerZone::Staff); r.f.dress.dado = 1.0f; r.f.dress.dadoSkin = K::Plaster; r.f.dress.dadoCol = kInstitute * .7f; r.bare = true; r.f.dress.skirt = .06f; break;
    }
    r.f.grain = .14f;
    if (r.f.ground == Ground::Plain || r.f.ground == Ground::Carpet) r.f.grain = .8f;
    return r;
}

// ------------------------------------------------------ rooms round the core ---
struct Part_ { const char* name; float share; int look; Fill fill; bool locked = false; };
struct Storey_ { std::vector<Part_> front, back; Part_ left, right; };         // the ends beside the core: left, right

Storey_ layoutOf(int use, int n) {
    const Part_ wash{ "Washroom", 1, Clean, nullptr };
    const auto boss = [](const char* s) { return Part_{ s, 1, Clean, foreman }; };
    switch (use) {
    case Trimmings: return { { { "Counter", .62f, Clean, trimmingsShop }, { "Ribbon room", .38f, Clean, threadStore } }, { { "Button store", .55f, Rough, buttonStore }, { "Mail orders", .45f, Rough, packing } }, wash, boss("Bookkeeper") };
    case Cutting:   return { { { "Cutting room", 1, Rough, cuttingRoom } }, { { "Cloth store", .5f, Rough, clothStore }, { "Marking room", .5f, Rough, patternRoom } }, wash, boss("Foreman") };
    case Sewing:    return n % 2 ? Storey_{ { { "Sewing room", 1, Rough, sewingRoom } }, { { "Finishing", .5f, Rough, finishing }, { "Second machine room", .5f, Rough, sewingRoom } }, wash, boss("Forewoman") }
                                 : Storey_{ { { "Lining room", .35f, Rough, finishing }, { "Sewing room", .65f, Rough, sewingRoom } }, { { "Machine room", .68f, Rough, sewingRoom }, { "Thread store", .32f, Rough, threadStore } }, wash, boss("Pay office") };
    case Pressing:  return { { { "Pressing room", .68f, Rough, pressingRoom }, { "Finishing", .32f, Rough, finishing } }, { { "Packing", .42f, Rough, packing }, { "Steam presses", .58f, Rough, pressingRoom } }, wash, boss("Counting room") };
    case Furs:      return { { { "Salon", .56f, Rich, furSalon }, { "Workshop", .44f, Clean, furWorkshop } }, { { "Cold vault", .5f, Cold, coldVault, true }, { "Nailing room", .5f, Rough, furWorkshop } }, wash, boss("Kasimir") };
    case Hats:      return { { { "Hat shop", .42f, Rich, hatShop }, { "Trimming room", .58f, Clean, hatTrimming } }, { { "Blocking room", .66f, Rough, hatBlocking }, { "Boxes", .34f, Rough, packing } }, wash, boss("Office") };
    case Patterns:  return { { { "Pattern room", .55f, Clean, patternRoom }, { "Drawing room", .45f, Clean, draughting } }, { { "Paper and card", .4f, Rough, clothStore }, { "Grading room", .6f, Clean, patternRoom } }, wash, boss("Office") };
    case Showrooms: return { { { "Showroom", 1, n % 2 ? Rich : Dark, showroom } }, { { "Models' room", .42f, Clean, fittingRoom }, { "Samples", .58f, Rich, sampleRoom } }, wash, boss("Press desk") };
    case Union:     return { { { "Meeting hall", .70f, Hall_, unionHall }, { "Organizers", .30f, Hall_, unionOffice } }, { { "Dues", .5f, Hall_, duesWindow }, { "Records", .5f, Hall_, unionOffice } }, wash, boss("Secretary") };
    case Dance:     return { { { "Great studio", 1, Clean, danceStudio } }, { { "Ballroom steps", .5f, Clean, smallStudio }, { "Studio two", .5f, Clean, danceStudio } }, { "Changing room", 1, Clean, changingRoom }, wash };
    default:        return { { { "Empty loft", 1, Rough, vacant } }, { { "Empty loft, back", .6f, Rough, vacant }, { "Empty office", .4f, Rough, vacant } }, wash, { "Empty store", 1, Rough, vacant } };
    }
}
bool publicStorey(int use) { return use == Trimmings || use == Showrooms || use == Union || use == Dance; }

struct Made { int room; Fill fill; const char* name; std::vector<Cell::Way> ways; };

// Where strangers may walk in: the shop, the school, the union; not the stock behind them.
RoomLook zoned(const Storey& k, const Part_& p) {
    RoomLook r = lookOf(p.look);
    if (k.plan.use == Dance || k.plan.use == Vacant || p.fill == trimmingsShop) r.zone = k.plan.zone;
    return r;
}

// A row of rooms from one end of the house to the other: a door each to the corridor, and
// one from each to the next.
void rowOf(Storey& k, bool back, const std::vector<Part_>& parts, std::vector<Made>& all) {
    const Frame f(k, false, back);
    const float W = k.U1 - k.U0, h = .5f * kPart, lo = f.end() + .75f, hi = W - Frame(k, true, back).end() - .75f;        // where the corridor lies behind
    float sum = 0;
    const size_t first = all.size();
    std::vector<float> edges{ 0 };
    for (const Part_& p : parts) { sum += p.share; edges.push_back(sum > .99f ? W : f.X(sum * W)); }
    for (size_t i = 0; i < parts.size(); ++i) {
        const float a = edges[i] + (i ? h : 0), b = edges[i + 1] - (i + 1 < parts.size() ? h : 0);
        const Cell c = f.cell(Part::Work, a, b, 0, f.deep(), parts[i].name);
        all.push_back({ k.room(c.u0, c.u1, c.v0, c.v1, zoned(k, parts[i]), parts[i].name), parts[i].fill, parts[i].name, {} });

    }

    for (size_t i = 0; i < parts.size(); ++i) {
        Made& m = all[first + i];
        DoorSpec d;
        d.wide = 1.15f; d.look = parts[i].look == Rich || parts[i].look == Dark ? TowerDoorLook::Glass : parts[i].look == Cold || parts[i].look == Rough ? TowerDoorLook::Steel : TowerDoorLook::Glazed;
        d.label = parts[i].name; d.locked = parts[i].locked; d.casing = parts[i].look == Rich ? kGold * .8f : kIron * 2.2f;
        const float a = std::max(lo, edges[i] + .8f), b = std::min(hi, edges[i + 1] - .8f), at = f.u(lerpf(a, b, i & 1 ? .75f : .28f));
        k.door(m.room, f.wall(2), at, d);
        m.ways.push_back({ f.wall(2), at, d.wide, true });
        if (b - a > 11) {                                             // a long room has another way out
            const float e = f.u(lerpf(a, b, .85f));
            k.door(m.room, f.wall(2), e, d);
            m.ways.push_back({ f.wall(2), e, d.wide, true });
        }
        if (i == 0 || parts[i].locked || parts[i - 1].locked) continue;
        DoorSpec t;
        t.look = TowerDoorLook::Timber; t.casing = kIron * 2.2f; t.label = parts[i].name;
        const float v = f.v(f.deep() - 1.0f);
        k.door(m.room, 3, v, t);
        m.ways.push_back({ 3, v, t.wide, true });
        all[first + i - 1].ways.push_back({ 1, v, t.wide, false });
    }
}
void endOf(Storey& k, bool right, const Part_& p, std::vector<Made>& all, int& wash, int& washWay) {
    const Frame f(k, right, false);
    const Cell c = f.cell(Part::Work, 0, f.end() - kPart, f.hall0(), f.all() - f.hall0(), p.name);
    const int room = k.room(c.u0, c.u1, c.v0, c.v1, lookOf(p.look), p.name);
    DoorSpec d;
    d.label = p.name; d.look = TowerDoorLook::Glazed; d.casing = kIron * 2.2f;
    const float v = f.v(.5f * (f.hall0() + f.hall1()));
    k.door(room, f.wall(1), v, d);
    if (!p.fill) { wash = room; washWay = f.wall(1); return; }
    all.push_back({ room, p.fill, p.name, { { f.wall(1), v, d.wide, true } } });
}

// ------------------------------------------------------------------ the core ---
void hoist(Storey& k, int room) {
    const Face f = k.wall(room, 1);
    NyPart& q = k.part(shifted(f, 1.5f));
    Mesh& m = q.of(K::Metal);
    for (int i = 0; i < 11; ++i) beam(m, f.at(.75f + .15f * (float)i, .04f, .05f), f.at(.75f + .15f * (float)i, 2.15f, .05f), .010f, kIron * 2.4f);      // the gate of the goods lift
    for (float y : { .06f, 1.1f, 2.15f }) beam(m, f.at(.7f, y, .06f), f.at(2.3f, y, .06f), .016f, kIron * 2.4f);
    panel(m, f, .7f, 2.3f, 0, 2.2f, .01f, kBlack);
    written(m, f, 1.5f, 2.28f, .12f, 1.5f, "GOODS LIFT", .012f, kRed);
    for (int i = 0; i < 2; ++i) boltOf(q, f.at(2.55f + .2f * (float)i, .06f, .2f), f.at(2.5f + .2f * (float)i, 1.55f, .08f), .08f, clothTone(k.n + i));
    const Face b = k.wall(room, 2);
    for (int i = 0; i < 2; ++i) if (b.len > 3.4f) sack(k.w, b, b.len - .9f - .7f * (float)i, .4f, .30f, kCard, i ? "RAGS" : "LINT");
    trolley(k.w, shifted(b, .9f, .45f), kSteel, 2);
    hoursOf(k.spot(f, 1.5f, .95f, FolkAct::Bags, TowerUse::Work, "goods porter", true), 7, 17);
    tubes(k.w, k.cu + 3.9f, k.box(room).y1, .5f * (k.box(room).v0 + k.box(room).v1), 1.2f, true, 50);
}
Storey::Services services(Storey& k, const RoomLook& hall) {
    Storey::Services s;
    s.look = lookOf(Rough); s.look.bare = false; s.look.f.ground = Ground::Plain; s.look.f.fa = s.look.f.fb = kConcrete; s.look.zone = k.plan.zone;
    s.lobby = hall; s.stair = look(kInstitute * .9f, Ground::Plain, kSlate, kSlate); s.metal = kSage * .8f;
    s.a = "Goods lift"; s.b = "Fuses and mops";
    s.first = [&k](int r) { hoist(k, r); };
    s.second = [&k](int r) { storeRoom(k, r, 2, 3); };
    return s;
}
RoomLook hallLook(const Storey& k) {
    RoomLook l;
    if (k.plan.use == Showrooms || k.plan.use == Loft) { l = lookOf(Rich); l.blind = Blind::None; }
    else {
        static const Vec3 paint[3] = { { .48f, .50f, .42f }, { .54f, .46f, .36f }, { .44f, .48f, .52f } };
        l = look(paint[k.n % 3], Ground::Plain, kConcrete * .8f, kConcrete * .8f, TowerZone::Public);
        l.f.dress.dado = 1.25f; l.f.dress.dadoSkin = K::Plaster; l.f.dress.dadoCol = paint[k.n % 3] * .55f;
    }
    l.zone = k.plan.zone == TowerZone::Private ? TowerZone::Visitors : k.plan.zone;
    return l;
}

// ------------------------------------------------------------- the last storey ---
// He cuts at the window, shows at the back, sleeps beside the core and eats when he
// remembers. One storey, hardly a door in it.
void designersLoft(Storey& k, int front) {
    const Frame f(k, false, false), b(k, false, true);
    const float W = k.U1 - k.U0, h = .5f * kPart, D = f.deep(), c = f.X(.58f * W), e = b.X(.36f * W), g = b.X(.66f * W);
    Flat flat_;
    auto put = [&](const Frame& at, Part part, float x0, float x1, float z0, float z1, const char* name = nullptr) { flat_.cells.push_back(at.cell(part, x0, x1, z0, z1, name)); };
    put(f, Part::Work, 0, c - h, 0, D, "Atelier");
    put(f, Part::Work, c + h, W, 0, D, "Living loft");
    flat_.open.push_back({ 0, 1 });
    Flat rear;
    rear.cells.push_back(b.cell(Part::Work, e + h, g - h, 0, D, "Dressing gallery"));
    rear.cells.push_back(b.cell(Part::Bedroom, 0, e - h, 0, D, "Bedroom"));
    rear.cells.push_back(b.cell(Part::Kitchen, g + h, W, 0, D, "Kitchen"));
    rear.open.push_back({ 0, 2 });
    Taste t;
    t.fine = true; t.wood = kBlack * 1.6f; t.cloth = Vec3(.40f, .08f, .10f); t.cloth2 = Vec3(.14f, .14f, .16f); t.field = kBlack * 1.8f; t.border = kPaper; t.blanket = Vec3(.40f, .08f, .10f); t.picture = Picture::Strokes; t.chairs = Seat::Shell; t.doors = kSlate;
    t.room = lookOf(Rough); t.room.zone = TowerZone::Private; t.room.f.dress.wall = kWhitewash; t.room.f.dress.dado = 0; t.room.blind = Blind::Roller; t.room.cloth = kLinen;
    t.wet = t.room; t.wet.f.ground = Ground::Checks; t.wet.f.fa = kTileWhite * .8f; t.wet.f.fb = kBlack * 1.5f; t.wet.f.grain = .4f;
    t.bath = t.wet; t.bath.bare = false;
    DoorSpec d, in;
    d.look = TowerDoorLook::Steel; d.locked = true; d.label = "A. VANE"; d.wide = 1.1f; in.casing = kIron * 2;
    std::snprintf(flat_.no, sizeof flat_.no, "%d", k.n + 1);
    flat_.id = k.n * 10; rear.id = k.n * 10 + 1;
    flat_.wall = 2; flat_.at = k.cu - 5.2f; rear.wall = 0; rear.at = k.cu + 2.4f - .8f;
    const LookOf l = [&](const Cell& q) { return q.part == Part::Kitchen ? t.wet : t.room; };
    settle(k, flat_, front, l, d, in);
    settle(k, rear, front + 1, l, d, in);
    int washing = -1, way = 0;
    std::vector<Made> ends;
    endOf(k, true, { "Washroom", 1, Clean, nullptr }, ends, washing, way);
    endOf(k, false, { "Archive", 1, Rough, threadStore }, ends, washing, way);
    washroom(k, washing, way, true);
    for (const Made& m : ends) { Fit q(k, m.room); for (const Cell::Way& w : m.ways) q.way(w.wall, w.at, w.wide, w.leaf); m.fill(q); }

    People p; p.a = "designer"; p.b = "designer's friend"; p.up = 10.5f; p.away = 12; p.home = 12; p.supper = 21.5f; p.bed = 26.5f; p.stays = true;
    furnish(k, flat_, t, p, [&](Fit& at, const Cell& q) {
        if (q.name == std::string("Living loft")) { livingOf(at, t, p, true, false, false); return; }
        const float half = std::min(2.2f, .5f * (at.b.u1 - at.b.u0) - 1.6f);
        if (const Fit::Put s = at.stand(half, .70f, .95f, kToFront, .5f, .55f)) {
            NyPart& o = k.part(s.f);
            crate(o.of(K::Wood), s.f, -half, half, .86f, .92f, -.70f, .70f, kOak * 1.3f, 0);
            for (float x : { -half + .1f, half - .1f }) for (float z : { -.6f, .6f }) crate(o.of(K::Ironwork), s.f, x - .03f, x + .03f, 0, .86f, z - .03f, z + .03f, kIron * 2, kNoFoot);
            crate(o.of(K::Plaster), s.f, -.8f * half, .3f * half, .921f, .93f, -.7f, .7f, Vec3(.40f, .08f, .10f), 0);
            curtain(o.of(K::Plaster), s.f, -.8f * half, .3f * half, .25f, .925f, .71f, .05f, .2f, Vec3(.40f, .08f, .10f), true);
            papers(o.of(K::Plaster), s.f, .6f * half, .922f, 0, 7, 9);
            k.solid(s.f, -half, half, 0, .92f, -.70f, .74f);
            TowerSpot& w = k.spot(s.f, 0, 1.2f, FolkAct::Barber, TowerUse::Home, "designer", true); w.table = .92f; hoursOf(w, 12, 19);
            k.act(s.f, .7f * half, 1.2f, TowerAct::Sew, "Finish the red dress for him", 12, .9f);
        }
        for (int i = 0; i < 5; ++i) if (const Fit::Put s = at.stand(.25f, .25f, .35f, kToFront, .1f + .2f * (float)i, .1f)) { if (i % 2) dressForm(k, s.f.o, clothTone(i), i % 3); else mannequin(k, s.f.o, .5f * (float)i, i ? Vec3(.40f, .08f, .10f) : kBlack * 2, 1 + i % 2); }
        if (const Fit::Put s = at.any(1, 1.08f, .56f, .95f, .5f, .9f)) { sewingTable(k, s.f, Vec3(.40f, .08f, .10f)); const Face c2 = turnedBack(shifted(s.f, 0, .92f)); chair(k.part(c2), c2, Seat::Stool, kBlack * 2); }
        for (int i = 0; i < 2; ++i) if (const Fit::Put s = at.any(2 + i, 1.8f, .55f, .7f, .85f, 1.8f)) coatRail(k, shifted(s.f, 0, .27f), .85f, (uint32_t)(61 + i));
        k.troughs(at.room, 2.8f, 70);
    });
    furnish(k, rear, t, p, [&](Fit& at, const Cell& q) {
        if (q.part != Part::Work) return;
        if (const Fit::Put s = at.any(3, 1.9f, .12f, .9f, .5f, 2.2f)) for (float x : { -.6f, 0.0f, .6f }) mirrorOn(k.w, shifted(s.f, x), -.29f, .29f, .1f, 2.15f, kBlack);
        if (const Fit::Put s = at.stand(.5f, .5f, .8f)) { rod(k.part(s.f).of(K::Plaster), s.f.o, s.f.o + kUp * .20f, .48f, .48f, kRed * .7f, 22); k.solid(s.f, -.42f, .42f, 0, .2f, -.42f, .42f); mannequin(k, s.f.o + kUp * .20f, kToBack, kPaper, 1); k.act(s.f, 0, 1.0f, TowerAct::Read, "Look at the dress nobody has seen yet", 766, 1.0f); }
        for (int i = 0; i < 2; ++i) if (const Fit::Put s = at.any(1 + i, 1.7f, .55f, .7f, .2f, 1.8f)) coatRail(k, shifted(s.f, 0, .27f), .8f, (uint32_t)(71 + i));
        k.spots(at.room, 2.4f, 60);
    });
}

void floorOf(Storey& k) {
    const RoomLook hall = hallLook(k);
    const int front = k.corridors(hall, "Corridor", -1);
    k.core(services(k, hall));
    LandingLook d;
    d.metal = kSteel; d.carpet = k.plan.use == Showrooms || k.plan.use == Loft; d.runner = kSlate * 2;
    landing(k, front, false, d);
    landing(k, front + 1, true, d);
    // Who is on this storey, across from the lifts.
    const Face w = k.wall(front, 0);
    const float x = k.x(front, 0, k.cu - 2.4f);
    if (k.plan.use == Loft) { designersLoft(k, front); return; }
    std::vector<Made> all;
    const Storey_ s = layoutOf(k.plan.use, k.n);
    int wash = -1, way = 0;
    rowOf(k, false, s.front, all);
    rowOf(k, true, s.back, all);
    endOf(k, false, s.left, all, wash, way);
    endOf(k, true, s.right, all, wash, way);
    bool clear = true;
    for (const Made& m : all) for (const Cell::Way& q : m.ways) clear = clear && !(q.wall == 2 && std::fabs(q.at - (k.cu - 2.4f)) < 1.6f && k.box(m.room).v0 < k.cv);
    signOver(k.w, w, clear ? x : x - 2.2f, clear ? 1.55f : 2.45f, .13f, k.plan.tenant, publicStorey(k.plan.use) ? kNavy : kIron * 2, publicStorey(k.plan.use) ? kGold * 1.4f : kPaper);
    for (const Made& m : all) {
        Fit f(k, m.room);
        for (const Cell::Way& q : m.ways) f.way(q.wall, q.at, q.wide, q.leaf);
        convector(k, m.room);
        if (f.area() > 3) m.fill(f);
    }
    if (wash >= 0) washroom(k, wash, way, k.n % 2 == 0);
}

// ---------------------------------------------------------------- downstairs ---
void lunchCounter(Storey& k, int room, float at) {
    Fit f(k, room);
    f.way(3, at, 2.4f, false);
    BarLook b;
    b.high = .98f; b.body = kChrome * .8f; b.top = kRed * .8f; b.seat = kRed; b.stools = 6; b.taps = 0;
    const Fit::Put q = f.any(1, std::min(7.0f, f.len(1) - 1.4f), 2.45f, 1.0f, .45f, 2.0f);
    if (q) {
        const float h = .5f * q.f.len;
        barCounter(k.w, shifted(q.f, 0, 1.75f), -h, h, b, "counterman");
        for (int i = 0; i < 5; ++i) { const float x = lerpf(-h + .4f, h - .4f, (float)i / 4.0f); mugAt(k.part(q.f).of(K::Plaster), q.f.at(x, .98f, 1.62f), kPaper); if (i & 1) plateAt(k.part(q.f).of(K::Plaster), q.f.at(x + .22f, .985f, 1.55f), .11f, Vec3(.46f, .28f, .10f)); }
        const Face w = shifted(q.f, 0, .05f);                         // the urn, pies under glass, and what there is today
        board(k.w, shifted(w, -.9f), 0, 1.75f, 1.6f, .75f, false);
        written(k.part(w).of(K::Metal), w, .95f, 2.05f, .26f, 1.7f, "LUNCH", .06f, kRed);
        crate(k.part(w).of(K::Metal), w, -h + .1f, h - .1f, .86f, .90f, 0, .45f, kChrome, 0);
        crate(k.part(w).of(K::Metal), w, -h + .1f, h - .1f, 0, .86f, .02f, .42f, kChrome * .7f, kNoFoot);
        lathe(k.part(w).of(K::Metal), w.at(-.3f, .90f, .22f), { { .15f, 0 }, { .16f, .05f }, { .15f, .42f }, { .06f, .50f }, { 0, .52f } }, kChrome, 14);
        for (int i = 0; i < 3; ++i) { lathe(k.part(w).of(K::Metal), w.at(.35f + .4f * (float)i, .90f, .22f), { { .08f, 0 }, { .02f, .02f }, { .02f, .10f }, { .16f, .11f }, { 0, .115f } }, kChrome, 12); lathe(k.part(w).of(K::Plaster), w.at(.35f + .4f * (float)i, 1.015f, .22f), { { .13f, 0 }, { .14f, .035f }, { 0, .06f } }, Vec3(.50f, .30f, .11f), 12); }
        k.solid(w, -h + .1f, h - .1f, 0, .9f, 0, .45f);
        TowerSpot& c = k.spot(q.f, 0, .85f, FolkAct::Cook, TowerUse::Work, "counterman"); hoursOf(c, 6.5f, 18);
        k.act(q.f, .5f, 2.75f, TowerAct::Cook, "Help out behind the lunch counter", 3, 1.0f);
        k.act(q.f, -.8f, 2.75f, TowerAct::Coffee, "Coffee and a roll", 1, 1.0f);
    }
    for (int i = 0; i < 2; ++i) if (const Fit::Put s = f.stand(.95f, .95f, .25f, kToFront, .35f, i ? .8f : .3f)) {
        roundTable(k.part(s.f), s.f.o, .42f, kChrome, false);
        k.solid(s.f, -.36f, .36f, 0, .76f, -.36f, .36f);
        for (int c = 0; c < 4; ++c) { const float a = HALF_PI * (float)c; const Vec3 d = s.f.r * std::sin(a) + s.f.n * std::cos(a); const Face o{ s.f.o + d * .70f, cross(d, kUp) * -1.0f, -d, 0 }; chair(k.part(o), o, Seat::Shell, kRed); TowerSpot& w = k.spot(o, 0, 0, c & 1 ? FolkAct::SitEat : FolkAct::SitTalk, TowerUse::Lunch, c & 1 ? "cutter" : "seamstress"); w.table = .76f; hoursOf(w, 12, 13.2f); }
    }
    k.spots(room, 2.6f, 65);
}
// Bolts in, coats out: a scale, hand trucks, somebody shouting.
void goodsEntrance(Storey& k, int room, float at) {
    Fit f(k, room);
    f.way(1, at, 2.4f, false);
    f.way(0, f.u(.5f), 2.0f, false);
    for (int i = 0; i < 2; ++i) if (const Fit::Put q = f.any(3 - i, 2.4f, .85f, .9f, i ? .3f : .6f, 1.9f)) {
        if (i) parcels(k.w, q.f, -1.1f, 1.1f, .8f, 1.7f, 31); else for (int c = 0; c < 14; ++c) boltOf(k.part(q.f), q.f.at(-1.1f + .24f * (float)(c % 7) + .1f * (float)(c / 7), .10f + .17f * (float)(c / 7), .05f), q.f.at(-1.1f + .24f * (float)(c % 7) + .1f * (float)(c / 7), .10f + .17f * (float)(c / 7), .80f), .085f, clothTone(c));
        if (!i) k.solid(q.f, -1.2f, 1.2f, 0, .40f, 0, .82f);
    }
    if (const Fit::Put q = f.any(3, .9f, .9f, .8f, .1f, .9f)) {                   // the scale
        NyPart& o = k.part(q.f);
        crate(o.of(K::Ironwork), q.f, -.40f, .40f, 0, .12f, .06f, .86f, kIron * 2, kNoFoot);
        crate(o.of(K::Ironwork), q.f, -.06f, .06f, .12f, 1.35f, .06f, .16f, kIron * 2, 0);
        gauge(o, shifted(q.f, 0, .17f), 0, 1.35f, 0, .18f);
        k.solid(q.f, -.40f, .40f, 0, .3f, .04f, .86f);
        k.act(q.f, 0, 1.2f, TowerAct::Sort, "Weigh the bolts as they come in", 7, .9f);
    }
    for (float t : { .35f, .7f }) if (const Fit::Put q = f.stand(.55f, .42f, .5f, kToRight, .55f, t)) trolley(k.w, q.f, kSteel, 2);
    if (const Fit::Put q = f.floor(.5f, .5f, kToFront)) hoursOf(k.spot(q.f, 0, 0, FolkAct::Bags, TowerUse::Work, "goods porter"), 6.5f, 17);
    if (const Fit::Put q = f.floor(.5f, .8f, kToFront)) hoursOf(k.spot(q.f, 0, 0, FolkAct::Paper, TowerUse::Work, "receiving clerk"), 7, 17);
    clockOn(k.w, k.wall(room, 2), .5f * k.wall(room, 2).len, 2.4f, .22f);
    k.troughs(room, 3.2f, 75, false);
}
void groundOf(Storey& k) {
    GroundLook g;
    g.lobby = look(Vec3(.46f, .42f, .33f), Ground::Tiles, Vec3(.36f, .20f, .14f), Vec3(.30f, .17f, .12f), TowerZone::Public);
    g.lobby.f.grain = .3f; g.lobby.f.dress.dado = 1.9f; g.lobby.f.dress.dadoSkin = K::Stone; g.lobby.f.dress.dadoCol = Vec3(.42f, .34f, .22f);
    g.hall = lookOf(Rough); g.back = lookOf(Rough); g.back.bare = false; g.hall.bare = false;
    g.left = "Goods entrance"; g.right = "Lunch counter";
    g.leftLook = lookOf(Rough); g.leftLook.zone = TowerZone::Public;
    g.rightLook = look(kCream, Ground::Checks, kTileWhite * .85f, kBlack * 2, TowerZone::Public); g.rightLook.f.grain = .35f; g.rightLook.f.dress.dado = 1.2f; g.rightLook.f.dress.dadoSkin = K::Metal; g.rightLook.f.dress.dadoCol = kChrome;
    g.metal = kIron * 2.4f;
    g.lobbyWide = 19.0f;
    const GroundPlan p = groundFloor(k, g, { "Parcels", "Lockers", "Boilers", "Switchboard" });
    Storey::Services s = services(k, g.lobby);
    s.look.zone = TowerZone::Staff;
    k.core(s);
    const Box3 b = k.box(p.lobby);
    directory(k, k.wall(p.lobby, 2), k.x(p.lobby, 2, k.cu - 5.1f), kSteel);
    guardDesk(k, k.at(k.cu + 5.2f, b.v1 - 2.3f, kToFront), 2.2f, kOak, kSlate * 2, "starter");
    Fit f(k, p.lobby);
    f.way(0, .5f * k.t.plan.w, 2.6f, false);
    f.way(2, k.cu - 2.4f, 2.8f, false); f.way(2, k.cu + 2.4f, 1.0f); f.way(2, k.cu - 7.75f, 1.0f);
    f.keep({ k.cu + 3.6f, b.v1 - 4.0f, k.cu + 6.8f, b.v1 }); f.keep({ k.cu - 6.4f, b.v1 - 1.6f, k.cu - 3.9f, b.v1 });
    if (p.left >= 0) { f.way(3, k.V0 + 3.4f, 2.4f, false); f.way(1, k.V0 + 3.4f, 2.4f, false); }
    if (const Fit::Put q = f.wall(3, 1.5f, .4f, .8f, .9f, 1.9f)) {                 // work wanted, work offered
        board(k.w, q.f, 0, .95f, 1.4f, 1.1f, true);
        k.act(q.f, 0, .95f, TowerAct::Read, "Read who is looking for hands", 767, 1.0f);
        hoursOf(k.spot(q.f, .4f, .85f, FolkAct::Gaze, TowerUse::Gaze, "out of work", true), 7, 11);
    }
    if (const Fit::Put q = f.wall(1, 2.0f, .5f, .7f, .9f, .9f)) { bench(k.w, q.f, -.95f, .95f, kOak, true); hoursOf(k.spot(q.f, .3f, .28f, FolkAct::SitPaper, TowerUse::Wait, "salesman"), 9, 16); }
    for (float t : { .3f, .7f }) if (const Fit::Put q = f.stand(.34f, .34f, .7f, kToFront, t, .35f)) {   // two of what the house makes
        crate(k.part(q.f).of(K::Stone), q.f, -.32f, .32f, 0, .30f, -.32f, .32f, kLimeDark, kNoFoot);
        k.solid(q.f, -.32f, .32f, 0, .3f, -.32f, .32f);
        mannequin(k, q.f.at(0, .30f, 0), kToFront, t < .5f ? clothTone(1) : clothTone(0), t < .5f ? 0 : 1);
    }
    // What is always on its way through: rails of this week's coats, waiting for the lift or for the van.
    for (int i = 0; i < 3; ++i) if (const Fit::Put q = f.stand(.95f, .36f, .75f, kToFront, .15f + .35f * (float)i, i & 1 ? .75f : .55f)) {
        coatRail(k, q.f, .85f, (uint32_t)(i * 71 + 5));
        k.solid(q.f, -.88f, .88f, 0, 1.7f, -.26f, .26f);
        if (i != 1) hoursOf(k.spot(q.f, -.2f, -.62f, i ? FolkAct::Shelf : FolkAct::Wait, TowerUse::Work, i ? "checker of the rails" : "push boy", false), 8, 17);
    }
    for (float u : { -5.5f, 0.0f, 5.5f }) dish(k.w, k.cu + u, b.y1, .5f * (b.v0 + b.v1), 110, kBottle * 2, 1.0f);
    for (int i = 0; i < 3; ++i) hoursOf(k.spot(k.at(k.cu - 3.2f + .8f * (float)i, b.v1 - 1.3f - .3f * (float)(i & 1), kToBack), 0, 0, i & 1 ? FolkAct::Bags : FolkAct::Wait, TowerUse::Wait, "waiting for the lift"), 7, 9);
    if (p.left >= 0) { goodsEntrance(k, p.left, k.V0 + 3.4f); lunchCounter(k, p.right, k.V0 + 3.4f); }
    mailRoom(k, p.back[0], 0);
    lockerRoom(k, p.back[1], 0, kSage);
    plantRoom(k, p.back[2], 0);
    switchRoom(k, p.back[3], 0);
}
}

} // namespace homes

const KindRule kLofts = { homes::plansOf, homes::groundOf, homes::floorOf };

} } // namespace pm::nytower
