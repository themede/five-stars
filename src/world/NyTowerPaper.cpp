// NyTowerPaper.cpp - The Ledgerman: a morning paper and the house it built with a good
// year's money. Presses over the street, one great newsroom that is never empty, desks for
// everything that is not news above it; then twenty floors let to whoever lives by paper,
// and on top the man who owns the lot. The making of it is NyTowerPress.cpp.
#include "NyTowerPaper.h"
#include <cstdio>

namespace pm { namespace nytower {
using namespace nymesh;

namespace {
enum Use { Presses = 1, Composing, Canteen, SmallAds, CityRoom, Features, Sport, Pictures, Art, Morgue, Letters, Plant, PressClub, Agencies, Magazine, School, Circulation, Vacant, Leaders, Editor, Owner };

const char* const kMagazines[] = { "THE GARDENER ON THE ROOF", "BOATS AND BRIDGES", "THE MODERN STAIR", "HARMONY WEEKLY", "THE AMATEUR BAKER", "PIGEON FANCY", "LAMPLIGHT STORIES", "THE HAT TRADE" };
const char* const kAgencies[] = { "NORTHERN CABLES", "THE WEATHER BUREAU", "PELL  LITERARY AGENT", "SWIFT CLIPPINGS", "OCEAN WIRE", "TRUTHFUL PORTRAITS", "MARGIN AND SON  LIBEL", "THE RACING DESK", "FOUR CORNERS PRESS",
    "DUNMORE CRIME LETTERS", "PATENT STORIES", "THE LAMP SYNDICATE", "BALTIC NEWS", "A. FINCH  GHOST WRITER", "UPTOWN GOSSIP", "HARBOUR TIMES  BUREAU", "JOKES BY THE YARD", "SILVER PRINTS" };
constexpr int kAgencyCount = (int)(sizeof kAgencies / sizeof kAgencies[0]);

void plansOf(const TowerAt&, std::vector<TowerStoreyPlan>& all) {
    const int last = (int)all.size() - 2;
    static const struct { int use; const char* name; TowerZone zone; } house[] = {
        { Presses, "THE LEDGERMAN  PRESS HALL", TowerZone::Staff }, { Composing, "COMPOSING ROOM", TowerZone::Staff }, { Canteen, "CANTEEN  ALWAYS OPEN", TowerZone::Visitors }, { SmallAds, "SMALL ADVERTISEMENTS", TowerZone::Visitors },
        { CityRoom, "THE CITY ROOM", TowerZone::Visitors }, { Features, "FEATURES", TowerZone::Visitors }, { Sport, "SPORT", TowerZone::Visitors }, { Pictures, "PICTURES", TowerZone::Staff }, { Art, "ART AND PUZZLES", TowerZone::Staff },
        { Morgue, "THE MORGUE  CLIPPINGS", TowerZone::Visitors }, { Letters, "LETTERS TO THE EDITOR", TowerZone::Visitors }, { Circulation, "CIRCULATION", TowerZone::Visitors }, { Plant, "PLANT  NO ENTRY", TowerZone::Staff } };
    const int own = (int)(sizeof house / sizeof house[0]);
    int m = 0;
    for (int i = 1; i <= last; ++i) {
        TowerStoreyPlan& p = all[(size_t)i];
        const char* t = "PRESS AGENCIES";
        p.use = Agencies; p.zone = TowerZone::Visitors;
        if (i <= own) { p.use = house[i - 1].use; t = house[i - 1].name; p.zone = house[i - 1].zone; }
        else if (i == last) { p.use = Owner; t = "C. A. LEDGERMAN  PRIVATE"; p.zone = TowerZone::Private; }
        else if (i == last - 1) { p.use = Editor; t = "THE EDITOR IN CHIEF"; p.zone = TowerZone::Private; }
        else if (i == last - 2) { p.use = Leaders; t = "LEADER WRITERS"; p.zone = TowerZone::Staff; }
        else if (i == 21) { p.use = PressClub; t = "THE INKWELL  PRESS CLUB"; p.zone = TowerZone::Public; }
        else if (i == 27) { p.use = Vacant; t = "TO LET"; }
        else if (i == 17 || i == 29) { p.use = School; t = i == 17 ? "MISS PRYOR  SHORTHAND" : "SCHOOL OF REPORTING"; }
        else if (i % 3 == 2) { p.use = Magazine; t = kMagazines[m++ % 8]; }
        std::snprintf(p.tenant, sizeof p.tenant, "%s", t);
    }
}

PaperLooks looks(const Storey& k) {
    const bool let = k.plan.use >= PressClub && k.plan.use != Circulation;
    const Vec3 paint = let ? lerp(Vec3(.58f, .52f, .42f), Vec3(.46f, .50f, .48f), (float)(k.n % 5) / 4.0f) : Vec3(.56f, .57f, .46f);
    PaperLooks l;
    l.hall = look(paint, Ground::Checks, Vec3(.46f, .44f, .37f), kInkGreen * 1.1f, k.plan.zone);
    l.hall.f.dress.dado = 1.15f; l.hall.f.dress.dadoCol = kInkGreen * 1.6f; l.hall.f.grain = .5f;
    l.lobby = l.hall; l.lobby.f.dress.dado = 0; l.lobby.f.dress.wall = kInkGreen * 2.4f; l.lobby.f.dress.skin = K::Stone;
    l.stair = look(kInstitute, Ground::Plain, kSlate, kSlate); l.stair.f.dress.dadoCol = kInkGreen * 1.7f;
    l.tiled = look(kTileWhite * .92f, Ground::Checks, kTileWhite * .8f, kInkGreen * 1.4f); l.tiled.f.grain = .2f; l.tiled.f.dress.dadoCol = kInkGreen * 2;
    l.news = look(paint * 1.08f, Ground::Tiles, Vec3(.30f, .22f, .15f), Vec3(.26f, .19f, .13f)); l.news.f.grain = .3f; l.news.blind = Blind::Venetian; l.news.cloth = Vec3(.52f, .49f, .38f); l.news.frame = kInkGreen * 1.6f;
    l.office = look(paint, Ground::Boards, kOak * 1.05f, kOak * .75f); l.office.f.grain = .12f; l.office.f.dress.dado = .95f; l.office.f.dress.dadoCol = kWalnut * 1.5f; l.office.blind = Blind::Venetian; l.office.cloth = l.news.cloth; l.office.frame = l.news.frame;
    l.works = look(Vec3(.50f, .50f, .44f), Ground::Plain, kConcrete * .62f, kConcrete); l.works.bare = true; l.works.f.dress.dado = 1.3f; l.works.f.dress.dadoSkin = K::Plaster; l.works.f.dress.dadoCol = kInkGreen * 1.4f; l.works.frame = l.news.frame;
    l.plain = look(kInstitute * .92f, Ground::Plain, kConcrete * .9f, kConcrete); l.plain.blind = Blind::Paper; l.plain.frame = l.news.frame;
    l.dark = look(Vec3(.11f, .11f, .12f), Ground::Plain, Vec3(.13f, .13f, .14f), kInk); l.dark.f.ceiling = kInk * 1.6f; l.dark.ambient = .06f; l.dark.blind = Blind::Drapes; l.dark.cloth = kInk; l.dark.frame = kInk;
    l.rich = look(kWalnut * 1.5f, Ground::Carpet, kInkGreen * .9f, kGold, TowerZone::Private); l.rich.f.dress.skin = K::Varnished; l.rich.f.dress.crown = .2f; l.rich.f.dress.crownOut = .15f; l.rich.blind = Blind::Drapes; l.rich.cloth = kInkGreen * 1.4f; l.rich.frame = kBronze;
    l.home = look(Vec3(.60f, .55f, .44f), Ground::Boards, kWalnut * 1.9f, kWalnut * 1.4f, TowerZone::Private); l.home.f.grain = .16f; l.home.f.dress.crown = .2f; l.home.f.dress.crownOut = .14f; l.home.blind = Blind::Drapes; l.home.cloth = Vec3(.36f, .10f, .06f); l.home.frame = kBronze;
    l.door.look = TowerDoorLook::Glazed; l.door.casing = kWalnut * 1.25f;
    l.steel.look = TowerDoorLook::Steel; l.steel.casing = kInkGreen * 1.7f;
    l.fine.casing = kWalnut * 1.4f;
    return l;
}
Furnish officeFor(const char* what, bool boss, bool screen = true, float from = 10, float to = 18.5f) {
    OfficeLook o;
    o.desk = boss ? Desk::Boss : Desk::Clerk; o.rug = o.sofa = boss; o.books = true; o.screen = screen; o.what = what; o.from = from; o.to = to; o.cloth = kInkGreen * 1.2f;
    return office(o);
}

// ------------------------------------------------------------ the newsroom ---
// Desks head to head with a ridge of trays between them: `n` on a side.
void island(const Den& e, float x, float z, int n, const char* what, float from, float to) {
    for (int i = 0; i < n; ++i) for (int s = 0; s < 2; ++s) {
        const Face f = e.at(x + 1.44f * ((float)i - .5f * (float)(n - 1)), z, s ? ToFar : ToDoor);
        const bool screen = e.k.g.chance(.45f);
        workplace(e.k, f, Desk::Steel, screen, what, from + (float)((i + s) % 3), to + (float)((i + s) % 3), 1.38f, i & 1 ? kSlate : Vec3(.30f, .14f, .06f));
        if (!screen) typewriter(e.k, turnedBack(f), .02f, .765f, .46f);
    }
    const Face m = e.at(x, z, ToDoor);
    NyPart& q = e.k.part(m);
    const float a = .72f * (float)n;
    crate(q.of(K::Wood), m, -a, a, .76f, .98f, -.035f, .035f, kInkGreen * 1.5f, 0);
    for (int i = 0; i < 2 * n; ++i) {
        const float t = -a + .4f + .7f * (float)i;
        crate(q.of(K::Metal), m, t - .15f, t + .15f, .98f, 1.0f, -.12f, .12f, kSteelDark * 2, 0);
        crate(q.of(K::Paper), m, t - .13f, t + .13f, 1.0f, 1.01f + .05f * e.k.g.f(), -.10f, .10f, kPaper * e.k.g.in(.85f, 1.05f), 0);
    }
}
// The horseshoe: those who cut and head the stories sit round it, whoever deals them out
// sits in the bend. Open toward the door.
void horseshoe(const Den& e, float x, float z) {
    const Face f = e.at(x, z, ToFar);
    NyPart& q = e.k.part(f);
    Mesh &w = q.of(K::Wood), &p = q.of(K::Plaster), &m = q.of(K::Metal);
    const float r0 = 1.55f, r1 = 2.35f;
    const int n = 14;
    auto ring = [&](float t, float r, float y) { const float a = lerpf(-.62f * PI, .62f * PI, t); return f.at(r * std::sin(a), y, r * std::cos(a)); };
    for (int i = 0; i < n; ++i) {
        const float t0 = (float)i / (float)n, t1 = (float)(i + 1) / (float)n;
        facing(p, kUp, ring(t0, r0, .76f), ring(t0, r1, .76f), ring(t1, r1, .76f), ring(t1, r0, .76f), kInkGreen * 1.3f);
        for (float s : { 1.0f, -1.0f }) {
            const float r = s > 0 ? r1 : r0;
            const Vec3 out = (ring(.5f * (t0 + t1), 1, 0) - f.o) * s;
            facing(w, out, ring(t0, r, .69f), ring(t1, r, .69f), ring(t1, r, .765f), ring(t0, r, .765f), kOak * 1.2f);
            facing(w, out, ring(t0, r - s * .10f, 0), ring(t1, r - s * .10f, 0), ring(t1, r - s * .10f, .69f), ring(t0, r - s * .10f, .69f), kWalnut * 1.4f);
        }
        const Vec3 c = ring(.5f * (t0 + t1), .5f * (r0 + r1), 0);
        e.k.w.s.out.solid(c + kUp * .38f, Vec3(.40f, .38f, .40f), Surface::Wood);
        if (i % 2 == 0) { const Vec3 s = ring(.5f * (t0 + t1), 1.72f, .76f); rod(m, s, s + kUp * .16f, .045f, .004f, kSteel, 6); }      // the spike for what is not printed
    }
    for (float t : { 0.0f, 1.0f }) { const Vec3 a = ring(t, r0, 0), b = ring(t, r1, 0), out = normalize(cross(kUp, b - a)) * (t > 0 ? -1.0f : 1.0f); facing(w, out, a, b, b + kUp * .76f, a + kUp * .76f, kWalnut * 1.4f); }
    for (int i = 0; i < 7; ++i) {
        const float t = ((float)i + .5f) / 7.0f;
        const Vec3 o = ring(t, r1 + .42f, 0), in = normalize(f.o - o), r = cross(in, kUp);
        const Face s{ o, r, in, 0 };
        deskChair(e.k.w, s, kLeather);
        TowerSpot& h = e.k.spot(s, 0, 0, i % 3 == 1 ? FolkAct::SitType : FolkAct::SitTable, TowerUse::Work, "sub editor");
        h.table = .76f; h.seat = .48f; h.from = 16; h.to = 1;
        const Face desk_{ ring(t, 2.05f, 0), r * -1.0f, in * -1.0f, 0 };
        papers(p, desk_, .16f, .762f, -.05f, 5, (uint32_t)(i * 13 + 7));
        if (i % 2) typewriter(e.k, desk_, -.10f, .765f, .0f); else deskLamp(q, desk_.at(-.2f, .76f, -.12f), r, kBottle * 1.7f);
    }
    const Face slot = shifted(f, 0, .35f);
    deskChair(e.k.w, slot, kLeather);
    TowerSpot& h = e.k.spot(slot, 0, 0, FolkAct::SitTable, TowerUse::Work, "night editor");
    h.table = .76f; h.seat = .48f; h.tableAt = .85f; h.from = 17; h.to = 2;
    e.dish(x, z, 120, kInkGreen, .85f);
}
void worldClocks(Storey& k, const Face& f, float cx, float y) {
    static const char* const town[6] = { "HERE", "LONDON", "CAIRO", "BOMBAY", "TOKYO", "VALPARAISO" };
    for (int i = 0; i < 6; ++i) {
        const float x = cx + 1.35f * ((float)i - 2.5f);
        clockOn(k.w, f, x, y, .21f);
        written(k.part(shifted(f, x)).of(K::Plaster), f, x, y - .36f, .085f, 1.1f, town[i], .02f, kInk * 2);
    }
}
// A desk with nobody at it, a machine, a sheet of paper: the player's.
void emptyDesk(const Den& e, const Face& f, const char* order, int story) {
    desk(e.k.w, f, 1.4f, Desk::Clerk, false);
    deskChair(e.k.w, shifted(f, 0, -1.22f), kLeather);
    typewriter(e.k, turnedBack(f), 0, .765f, .46f);
    e.k.act(turnedBack(f), 0, 1.30f, TowerAct::Write, order, story, .8f);
}
void wireBank(const Den& e, const Face& f, float a, float b, int id) {
    const int n = std::max(1, (int)((b - a) / .92f));
    for (int i = 0; i < n; ++i) teleprinter(e.k, f, lerpf(a, b, ((float)i + .5f) / (float)n));
    e.k.act(f, lerpf(a, b, .3f), 1.05f, TowerAct::Read, "Read what comes over the wire", id, .9f);
    at(e.k.spot(f, lerpf(a, b, .75f), 1.0f, FolkAct::Paper, TowerUse::Work, "copy runner", true), 12, 24);
}
void cityRoom(const Den& e) {
    const float c = .5f * e.w;
    const bool deep = e.d > 14;
    horseshoe(e, c, deep ? 6.2f : 5.4f);
    // Two fields of islands, wide ways between; the day's reporters left, the night's right.
    for (float s : { -1.0f, 1.0f }) for (int i = 0; 10.2f + 5.9f * (float)i < c; ++i) for (int j = 0; j < (deep ? 2 : 1); ++j)
        island(e, c + s * (7.0f + 5.9f * (float)i), deep ? 5.6f + 5.0f * (float)j : .5f * e.d + .8f, 3, "reporter", s < 0 ? 9.0f : 15.0f, s < 0 ? 18.0f : 24.0f);
    const Face w = e.front(), f = e.farWall();
    worldClocks(e.k, w, .5f * w.len, 2.55f);
    proofs(e.k, w, .5f * w.len - 4.2f, .5f * w.len + 4.2f, 1.0f, (uint32_t)e.k.n);
    e.k.act(w, .5f * w.len + 2, .85f, TowerAct::Read, "Read tomorrow's front page", 1, 1.2f);
    e.k.spot(w, .5f * w.len - 2.2f, .9f, FolkAct::ArmsFolded, TowerUse::Meet, "city editor", true);
    e.k.spot(w, .5f * w.len - 1.3f, .9f, FolkAct::Talk, TowerUse::Meet, "sub editor", true);
    emptyDesk(e, e.at(c - 1.7f, e.d - 2.4f, ToDoor), "Write a story for the city page", kStoryCity);
    workplace(e.k, e.at(c + .1f, e.d - 2.4f, ToDoor), Desk::Clerk, true, "rewrite man", 18, 3);
    workplace(e.k, e.at(c + 1.9f, e.d - 2.4f, ToDoor), Desk::Clerk, true, "rewrite man", 14, 23);
    wireBank(e, e.right(), .8f, std::min(6.4f, e.d - 5.5f), 2);
    cabinets(e.k.w, e.left(), 4.6f, std::min(9, (int)((e.d - 6.5f) / .47f)), kInkGreen * 2);
    for (int i = 0; i < 6; ++i) bench(e.k.w, f, e.w * ((float)i + .5f) / 6.0f - .9f, e.w * ((float)i + .5f) / 6.0f + .9f, kOak, false);
    for (float t : { .09f, .91f }) e.k.spot(f, t * e.w, .3f, FolkAct::SitDrink, TowerUse::Coffee, "reporter");
    // Brass pipes under the ceiling carry the copy down to the men with the hot metal.
    const float y = e.high() - .22f;
    pipeRun(e.k.w, { e.p(.4f, y, 4.0f), e.p(e.w - .4f, y, 4.0f) }, .045f, kBrass * 1.2f);
    for (float s : { -1.9f, 1.9f }) { pipeRun(e.k.w, { e.p(c + s, y, 4.0f), e.p(c + s, y, 2.2f), e.p(c + s, y, .12f), e.p(c + s, .9f, .12f) }, .045f, kBrass * 1.2f); }
    e.k.act(w, .5f * w.len - 1.9f, .6f, TowerAct::Sort, "Send copy down the pipe", 4, .8f);
    e.troughs(3.3f, 90);
}
void telephones(const Den& e) {                                 // boxes of wood with a door's width between a man and the next man's scoop
    const Face f = e.farWall();
    const int n = std::max(2, (int)((f.len - .1f) / 1.05f));
    const float s = f.len / (float)n;
    for (int i = 0; i < n; ++i) {
        const float x = s * ((float)i + .5f);
        NyPart& q = e.k.part(shifted(f, x));
        Mesh &w = q.of(K::Wood), &m = q.of(K::Metal);
        if (i) { crate(w, f, x - .5f * s - .02f, x - .5f * s + .02f, 0, 2.1f, 0, 1.05f, kWalnut * 1.4f, kNoFoot); e.k.solid(f, x - .5f * s - .02f, x - .5f * s + .02f, 0, 2.1f, 0, 1.05f); }
        crate(w, f, x - .5f * s, x + .5f * s, 2.06f, 2.12f, 0, 1.05f, kWalnut * 1.2f, 0);
        bar(w, f, x - .34f, x + .34f, 1.02f, 1.06f, 0, .32f, kOak, 0);
        bar(m, f, x - .12f, x + .12f, 1.22f, 1.58f, 0, .12f, kInk * 2, 0);
        rod(m, f.at(x, 1.46f, .12f), f.at(x, 1.46f, .14f), .07f, .07f, kChrome, 12);
        rod(q.of(K::Plaster), f.at(x - .19f, 1.24f, .07f), f.at(x - .19f, 1.48f, .07f), .024f, .024f, kInk, 6);
        papers(q.of(K::Plaster), f, x + .12f, 1.06f, .18f, 2, (uint32_t)(i + 5));
        if (i % 2 == 0) at(e.k.spot(f, x, .62f, FolkAct::Call, TowerUse::Work, "reporter", true), 10.0f + (float)i, 20.0f + (float)i);
        else if (i == 1) e.k.act(f, x, .65f, TowerAct::Service, "Ring somebody who knows", 50, .6f);
    }
    const Face o = e.right();
    if (o.len > 4) bench(e.k.w, o, 1.6f, o.len - 1.5f, kOak, true);
    e.troughs(2.8f, 70);
}
void foreignDesk(const Den& e) {
    const Face s = e.left();
    const float c = .5f * s.len + .3f, a = std::min(2.0f, .5f * s.len - 1.2f);
    NyPart& q = e.k.part(shifted(s, c));
    Mesh& p = q.of(K::Plaster);
    crate(q.of(K::Varnished), s, c - a, c + a, .85f, .85f + 1.1f * a, 0, .025f, kWalnut, 0);
    panel(p, s, c - a + .04f, c + a - .04f, .89f, .81f + 1.1f * a, .028f, Vec3(.20f, .36f, .46f));
    // The continents as a man in a hurry would cut them out of card.
    static const float land[13][4] = { { .04f, .55f, .22f, .86f }, { .12f, .44f, .22f, .56f }, { .22f, .12f, .32f, .46f }, { .26f, .28f, .37f, .42f }, { .33f, .84f, .42f, .95f }, { .45f, .60f, .56f, .84f }, { .46f, .24f, .60f, .56f }, { .56f, .56f, .88f, .90f },
        { .62f, .42f, .70f, .58f }, { .74f, .42f, .81f, .58f }, { .80f, .14f, .93f, .32f }, { .86f, .60f, .92f, .74f }, { .78f, .34f, .90f, .40f } };
    const float w = 2 * a - .08f, h = 1.1f * a - .08f;
    for (int i = 0; i < 13; ++i) { const float* b = land[i]; panel(p, s, c - a + .04f + w * b[0], c - a + .04f + w * b[2], .89f + h * b[1], .89f + h * b[3], .031f + .0007f * (float)i, lerp(Vec3(.52f, .46f, .28f), Vec3(.34f, .44f, .24f), (float)(i % 4) / 3.0f)); }
    for (int i = 0; i < 9; ++i) ball(p, s.at(c - a + w * e.k.g.in(.08f, .92f), .9f + h * e.k.g.in(.3f, .85f), .05f), Vec3(.018f, .018f, .018f), i % 3 ? kRed : kGold, 3, 6);       // where we have somebody
    e.k.act(s, c, .85f, TowerAct::Read, "See where the paper has somebody", 3, 1.1f);
    for (float x : { .36f, .76f }) if (e.w > 4.8f || x < .5f) workplace(e.k, e.at(x * e.w + .4f, .68f * e.d, ToDoor), Desk::Clerk, x < .5f, "foreign editor", x < .5f ? 9.0f : 20.0f, x < .5f ? 18.0f : 5.0f);
    if (e.right().len > 4) teleprinter(e.k, e.right(), 1.0f);
    e.troughs(3, 80);
}
void sleepers(const Den& e) {                                   // two cots for those whose story breaks at three
    const Face f = e.farWall();
    for (float x : { .28f, .74f }) if (e.w > 3.2f || x < .5f) {
        const Face b = shifted(f, x * f.len);
        bed(e.k.w, b, Bed::Cot, kInkGreen * 1.8f);
        TowerSpot& s = e.k.spot(b, x < .5f ? .78f : -.78f, 1.1f, FolkAct::SitDoze, TowerUse::Bed, "reporter"); s.from = 2; s.to = 9;
    }
    lockers(e.k.w, e.right(), std::min(2.4f, e.d - 2.6f), std::max(1, std::min(6, (int)((e.d - 3.8f) / .36f))), kInkGreen * 2);
    e.spots(3, 40);
}
void copyRunners(const Den& e) {
    const Face s = e.left();
    bench(e.k.w, s, 1.4f, s.len - .5f, kOak, true);
    for (int i = 0; i < 3; ++i) at(e.k.spot(s, 1.9f + (s.len - 3.0f) * (float)i / 2.0f, .32f, i == 1 ? FolkAct::SitDoze : FolkAct::SitPaper, TowerUse::Work, "copy runner"), 12.0f + 2 * (float)i, 21.0f + 2 * (float)i);
    // Where the pipes end: six brass mouths, a basket under each.
    const Face o = e.right();
    for (int i = 0; i < 6; ++i) {
        const float x = .6f + .62f * (float)i;
        if (x > o.len - 1.5f) break;
        NyPart& q = e.k.part(shifted(o, x));
        rod(q.of(K::Bronze), o.at(x, 1.35f, .16f), o.at(x, e.high() - .02f, .16f), .055f, .055f, kBrass * 1.2f, 9);
        lathe(q.of(K::Bronze), o.at(x, 1.24f, .16f), { { .09f, 0 }, { .06f, .12f } }, kBrass, 10);
        bar(q.of(K::Metal), o, x - .24f, x + .24f, .72f, .92f, .02f, .40f, kSteelDark * 1.8f, 0);
        rod(q.of(K::Wood), o.at(x - .08f, .96f, .2f), o.at(x + .10f, .96f, .26f), .035f, .035f, i & 1 ? kRed : kWalnut, 8);
    }
    e.k.solid(o, .3f, std::min(4.0f, o.len - 1.2f), 0, .92f, 0, .42f, Surface::Metal);
    e.k.act(o, 1.5f, .85f, TowerAct::Sort, "Run the copy to the right desk", 5, .9f);
    e.troughs(3, 60);
}
void cityFloor(Storey& k, const PaperLooks& l, const Ring& r) {
    frontHall(k, r, l.door, { 1, "The city room", cityRoom, &l.news }, { 1, "City editor", officeFor("city editor", true, false, 11, 21), &l.office }, { 1, "Night desk", officeFor("night desk", false, true, 20, 5), &l.office }, false);
    strip(k, r, 1, l.door, { { 1, "Telephones", telephones, &l.office } });
    strip(k, r, 2, l.door, { lined({ 1, "Foreign desk", foreignDesk, &l.news }), { .8f, "Interviews", waiting(kLeather * 1.4f, nullptr), &l.office }, { 1.3f, "Conference", [](const Den& e) {
        meetingRoom(e.k, e.room, e.way, kOak, kLeather, false); proofs(e.k, e.left(), 1.4f, e.d - .6f, 1.0f, 71); }, &l.office }, { .9f, "Courts and police", foreignDesk, &l.news }, { .8f, "Couches", sleepers, &l.office }, { 1, "City hall desk", [](const Den& e) {
        island(e, .5f * e.w, .5f * e.d + .4f, std::min(3, (int)((e.w - 1.8f) / 1.44f)), "reporter", 9, 18); board(e.k.w, e.left(), .5f * e.d, 1.05f, std::min(3.0f, e.d - 2.4f), 1.0f, true); e.troughs(3, 80); }, &l.news } });
    strip(k, r, 3, l.door, { { 1, "Telephones", telephones, &l.office }, { .8f, "Coffee", pantry(kInkGreen * 2), &l.plain } });
    inside(k, r, l.door, { 1, "Wire room", [](const Den& e) { wireBank(e, e.left(), 1.4f, e.d - .5f, 6); wireBank(e, e.right(), .5f, e.d - 1.4f, 7); e.troughs(3, 70); }, &l.plain }, { 1, "Runners", copyRunners, &l.plain });
}

// ---------------------------------------------------------------- features ---
void featureDesks(const Den& e) {
    const int n = std::max(2, (int)((e.w - 3) / 6.4f));
    const bool deep = e.d > 11.4f;
    const float gap = (e.w - 6.8f) / (float)(n - 1);
    for (int i = 0; i < n; ++i) for (int j = 0; j < (deep ? 2 : 1); ++j) if (!j || i != n / 2) island(e, 3.4f + gap * (float)i, deep ? 4.7f + 4.5f * (float)j : .58f * e.d, 2, "feature writer", 9.5f, 18);
    const Face w = e.front(), f = e.farWall();
    // Covers of the Sunday part, framed: a year of them.
    for (int i = 0; i < 9; ++i) {
        const float x = .5f * w.len + 1.05f * ((float)i - 4.0f);
        painting(e.k.w.h, w, x, 1.15f, .74f, 1.0f, (Picture)((i * 3 + e.k.n) % 7), kWalnut * 2);
    }
    e.k.act(w, .5f * w.len, .9f, TowerAct::Read, "Look over a year of Sundays", 8, 1.2f);
    emptyDesk(e, e.at(.5f * e.w, e.d - 1.75f, ToDoor), "Write a column about nothing much", kStoryFeature);
    for (float t : { (3.4f + .5f * gap) / e.w, 1 - (3.4f + .5f * gap) / e.w }) { sofa(e.k.w, shifted(f, t * e.w, .48f), 2.0f, Vec3(.42f, .22f, .10f)); for (float o : { -.5f, .5f }) e.k.spot(shifted(f, t * e.w, .48f), o, .1f, o < 0 ? FolkAct::SitBook : FolkAct::SitTalk, TowerUse::Chat, "feature writer"); shrub(e.k.w, f.at(t * e.w + 1.4f, 0, .4f), 1.3f, .26f, kSlate, kLeafCol); }
    e.troughs(3.2f, 85);
}
void testKitchen(const Den& e) {                                // the recipe page is cooked before it is printed, most weeks
    const Face f = e.farWall(), t = e.at(.5f * e.w, .52f * e.d, ToDoor);
    const float a = std::min(1.7f, .5f * e.w - 1.0f);
    buffet(e.k.w, shifted(f, 0, .68f), .2f, f.len - .2f, .92f, .66f, K::Wood, Vec3(.62f, .56f, .38f), kTileWhite, std::max(3, (int)(f.len / .7f)));
    NyPart& q = e.k.part(shifted(f, .5f * f.len));
    Mesh& m = q.of(K::Metal);
    const float sx = .5f * f.len;
    bar(m, f, sx - .38f, sx + .38f, .05f, .925f, .68f, .71f, kTileWhite, 0);                     // the range, its door and four rings
    bar(m, f, sx - .28f, sx + .28f, .25f, .60f, .71f, .72f, kInk * 2, 0);
    for (float x : { -.18f, .18f }) for (float d : { .24f, .50f }) { rod(m, f.at(sx + x, .92f, d), f.at(sx + x, .94f, d), .10f, .10f, kInk * 2, 12); if (x < 0) lathe(m, f.at(sx + x, .94f, d), { { .11f, 0 }, { .12f, .13f }, { .11f, .13f }, { .10f, .10f }, { 0, .10f } }, d < .3f ? kCopper * 1.4f : kRed, 12); }
    e.k.act(f, sx, 1.05f, TowerAct::Cook, "Cook this week's recipe", 10, .8f);
    at(e.k.spot(f, sx + 1.0f > f.len - .5f ? sx - .9f : sx + 1.0f, 1.0f, FolkAct::Cook, TowerUse::Work, "food writer", true), 10, 17, .92f);
    buffet(e.k.w, shifted(t, 0, .45f), -a, a, .92f, .9f, K::Wood, kSage * 1.2f, kMarble, 4);
    NyPart& s = e.k.part(t);
    for (int i = 0; i < 5; ++i) plateAt(s.of(K::Plaster), t.at(-a + .35f + (2 * a - .7f) * (float)i / 4.0f, .92f, i & 1 ? .15f : -.12f), .12f, i % 2 ? Vec3(.52f, .24f, .06f) : Vec3(.24f, .36f, .08f));
    for (float x : { -.5f, .5f }) e.k.spot(t, x * a, .85f, FolkAct::Cup, TowerUse::Lunch, "tasting", true).table = .92f;
    if (e.left().len > 4) books(e.k.w.h, e.left(), 1.6f, e.d - 1.5f, 0, 5, .36f, .05f, kOak);
    e.spots(2.1f, 80);
}
void fashion(const Den& e) {
    const Face s = e.left(), o = e.right();
    for (float d : { .55f }) { rail(e.k.w, shifted(s, .5f * e.d + .3f, d), -.5f * e.d + 1.8f, .5f * e.d - .9f, (int)(e.d * 1.6f), (uint32_t)e.k.n); }
    mirrorOn(e.k.w, o, .5f * o.len - .9f, .5f * o.len + .6f, .25f, 2.2f, kGold);
    const Face c = e.at(.58f * e.w, .60f * e.d, ToDoor);
    // A form with half a coat on it.
    lathe(e.k.part(c).of(K::Metal), c.o, { { .22f, 0 }, { .20f, .03f }, { .02f, .05f }, { .02f, .80f } }, kInk * 2, 10);
    lathe(e.k.part(c).of(K::Plaster), c.at(0, .78f, 0), { { .16f, 0 }, { .19f, .10f }, { .13f, .28f }, { .19f, .50f }, { .15f, .62f }, { .05f, .67f }, { .045f, .74f }, { 0, .75f } }, Vec3(.50f, .10f, .16f), 14);
    e.k.solid(c, -.2f, .2f, 0, 1.5f, -.2f, .2f);
    at(e.k.spot(c, .1f, .65f, FolkAct::Kneel, TowerUse::Work, "fashion editor", true), 10, 18);
    const Face f = e.farWall();
    for (int i = 0; i < 10; ++i) { const float x = .5f + .3f * (float)i; if (x > f.len - .3f) break; for (float d : { .14f, .30f }) block(e.k.part(shifted(f, x)).of(K::Moulded), f.at(x + (d > .2f ? .10f : .0f), .05f, d), f.r * .035f, kUp * .045f, f.n * .11f, i % 3 ? kInk * 3 : kRed); }
    e.k.act(o, .5f * o.len - .15f, .8f, TowerAct::Read, "Try on a hat", 9, .8f);
    e.spots(2.1f, 80);
}
void bookReviews(const Den& e) {
    const Face s = e.left(), o = e.right();
    books(e.k.w.h, s, 1.4f, s.len - .2f, 0, 7, .34f, .05f, kOak);
    if (o.len > 3) books(e.k.w.h, o, .2f, o.len - 1.5f, 0, 7, .34f, .05f, kOak);
    // What has not been read yet stands about in towers.
    static const Vec3 cover[5] = { { .50f, .10f, .06f }, { .06f, .16f, .34f }, { .56f, .42f, .10f }, { .10f, .28f, .16f }, { .60f, .57f, .48f } };
    for (int i = 0; i < 7; ++i) {
        const Vec3 at_ = e.p(e.k.g.in(.9f, e.w - .9f), 0, e.d - e.k.g.in(.25f, .6f));
        const int n = 6 + e.k.g.n(14);
        const Face b{ at_, e.f.r, e.f.n, 0 };
        for (int j = 0; j < n; ++j) crate(e.k.part(b).of(K::Plaster), b, -.11f + e.k.g.in(-.02f, .02f), .11f + e.k.g.in(-.02f, .02f), .04f * (float)j, .038f + .04f * (float)j, -.15f, .15f, e.k.g.of(cover), 0);
        e.k.solid(b, -.12f, .12f, 0, .04f * (float)n, -.16f, .16f);
    }
    workplace(e.k, e.at(.5f * e.w, .56f * e.d, ToDoor), Desk::Boss, false, "book critic", 11, 18);
    e.k.act(s, std::min(2.6f, .5f * s.len), .9f, TowerAct::Read, "Take down a book", 11, .9f);
    e.spots(2.2f, 65);
}
void stars(const Den& e) {                                      // the horoscope: a cloth, a lamp, last year's columns to copy from
    const Face t = e.at(.5f * e.w, .56f * e.d, ToDoor);
    cloche(e.k.w, t, .55f, Vec3(.14f, .06f, .24f), 0, kOak, false);
    ball(e.k.part(t).glow, t.at(0, .92f, 0), Vec3(.13f, .13f, .13f), Vec3(.35f, .42f, .60f), 8, 12);
    lathe(e.k.part(t).of(K::GoldLeaf), t.at(0, .755f, 0), { { .09f, 0 }, { .06f, .06f } }, kGold, 10);
    for (int s = 0; s < 2; ++s) { const Face c = s ? shifted(t, 0, .95f) : turnedBack(shifted(t, 0, -.95f)); const Face in{ c.o, c.r * -1.0f, c.n * -1.0f, 0 }; chair(e.k.part(c), in, Seat::Slat, kWalnut); TowerSpot& p = e.k.spot(in, 0, 0, FolkAct::SitTalk, s ? TowerUse::Wait : TowerUse::Work, s ? "visitor" : "astrologer"); p.table = .75f; p.from = 13; p.to = 19; }
    const Face f = e.sun == across(e.way) ? e.left() : e.farWall();
    const float c = .5f * f.len + .2f;
    NyPart& q = e.k.part(shifted(f, c));
    panel(q.of(K::Plaster), f, c - 1.1f, c + 1.1f, .8f, 2.5f, .02f, Vec3(.03f, .04f, .12f));
    for (int i = 0; i < 40; ++i) { const float x = c + e.k.g.in(-1.05f, 1.05f), y = e.k.g.in(.85f, 2.45f), z = e.k.g.in(.008f, .022f); panel(q.of(K::Plaster), f, x - z, x + z, y - z, y + z, .024f, kGold * 1.6f); }
    for (int i = 0; i < 24; ++i) { const float a = TWO_PI * (float)i / 24.0f, b = a + TWO_PI / 24.0f; for (float rr : { .55f, .78f }) beam(q.of(K::Plaster), f.at(c + rr * std::sin(a), 1.65f + rr * std::cos(a), .024f), f.at(c + rr * std::sin(b), 1.65f + rr * std::cos(b), .024f), .005f, kGold); if (i % 2 == 0) beam(q.of(K::Plaster), f.at(c + .55f * std::sin(a), 1.65f + .55f * std::cos(a), .024f), f.at(c + .78f * std::sin(a), 1.65f + .78f * std::cos(a), .024f), .004f, kGold); }
    e.k.act(f, c, .85f, TowerAct::Read, "Ask what the stars say", 12, .9f);
    e.dish(.5f * e.w, .56f * e.d, 70, Vec3(.30f, .10f, .34f), .9f);
}
void travelDesk(const Den& e) {
    const Face s = e.left(), o = e.right();
    for (int i = 0; i < 4; ++i) { const float x = 1.6f + 1.1f * (float)i; if (x > s.len - .5f) break; bill(e.k.w, s, x, 1.0f, .8f, 1.15f, (uint32_t)(i * 3 + e.k.n)); }
    workplace(e.k, e.at(.5f * e.w, .6f * e.d, ToDoor), Desk::Clerk, true, "travel writer", 10, 17);
    // Suitcases that have been everywhere but here.
    NyPart& q = e.k.part(shifted(o, .8f));
    static const Vec3 hide[4] = { { .24f, .11f, .04f }, { .10f, .16f, .14f }, { .36f, .24f, .10f }, { .16f, .05f, .05f } };
    for (int i = 0; i < 4; ++i) { const float y = .21f * (float)i, a = .38f - .04f * (float)i; bar(q.of(K::Plaster), o, .8f - a, .8f + a, y, y + .20f, .10f, .58f, hide[i], 0); for (float x : { -.6f * a, .6f * a }) bar(q.of(K::Bronze), o, .8f + x - .025f, .8f + x + .025f, y + .07f, y + .13f, .58f, .595f, kBrass, 0); }
    e.k.solid(o, .42f, 1.18f, 0, .84f, .08f, .6f);
    terrestrial(e.k.w, shifted(e.farWall(), e.w - .75f, .7f), .45f, .32f);
    e.k.solid(shifted(e.farWall(), e.w - .75f, .7f), -.3f, .3f, 0, 1.1f, -.3f, .3f);
    e.spots(2.3f, 70);
}
void featuresFloor(Storey& k, const PaperLooks& l, const Ring& r) {
    frontHall(k, r, l.door, { 1, "Features", featureDesks, &l.news }, { 1, "Features editor", officeFor("features editor", true), &l.office }, lined({ 1, "Fashion", fashion, &l.office }), false);
    strip(k, r, 1, l.door, { edges({ 1, "The food page", testKitchen, &l.news }) });
    strip(k, r, 2, l.door, { lined({ 1, "Books", bookReviews, &l.office }), { 1, "The stars", stars, &l.rich }, { 1, "Travel", travelDesk, &l.office }, { 1, "Theatre", bookReviews, &l.office }, { 1, "Gardens", officeFor("garden writer", false), &l.office }, { 1, "Sunday", meeting(kOak * 1.2f, kRed * .7f, true), &l.office } });
    strip(k, r, 3, l.door, { { 1, "Hats and coats", fashion, &l.office }, { 1, "Etiquette", officeFor("etiquette", false, false), &l.office } });
    inside(k, r, l.door, { 1, "Coffee", pantry(Vec3(.52f, .40f, .22f)), &l.plain }, { 1, "Post", plain(mailRoom), &l.plain });
}

// ------------------------------------------------------------------- sport ---
void sportDesk(const Den& e) {
    const int n = std::max(2, (int)((e.w - 4) / 6.6f));
    for (int i = 0; i < n; ++i) for (int j = 0; j < (e.d > 11.4f ? 2 : 1); ++j) if (i != n / 2) island(e, 3.6f + (e.w - 7.2f) * (float)i / (float)(n - 1), e.d > 11.4f ? 4.7f + 4.5f * (float)j : .56f * e.d, 2, "sports writer", 12, 22);
    // The board: results chalked as they are telephoned in, from a ladder on a rail.
    const Face w = e.front();
    const float c = .5f * w.len, a = 4.6f;
    NyPart& q = e.k.part(shifted(w, c));
    Mesh& p = q.of(K::Plaster);
    crate(q.of(K::Wood), w, c - a - .06f, c + a + .06f, .84f, 2.66f, 0, .03f, kOak, 0);
    panel(p, w, c - a, c + a, .9f, 2.6f, .034f, Vec3(.03f, .06f, .05f));
    static const char* const side[12] = { "HARBOUR", "NORTH SIDE", "TUGMEN", "THE MILLS", "UPTOWN", "RED HOOKS", "LANTERNS", "ISLANDERS", "BRICKLAYERS", "FERRYMEN", "PARK ROW", "THE GIANTS OF QUEENS" };
    const Vec3 chalk(.62f, .63f, .58f);
    for (int i = 0; i < 12; ++i) {
        const float x = c - a + .2f + 3.05f * (float)(i % 3), y = 2.28f - .40f * (float)(i / 3);
        print(p, w, x, y, .11f, std::string(side[i]).substr(0, 12), .038f, chalk);
        for (int s = 0; s < 2; ++s) { char t[4]; std::snprintf(t, sizeof t, "%d", e.k.g.n(10)); print(p, w, x + 1.9f + .35f * (float)s, y, .13f, t, .038f, s ? chalk : kGold * 1.6f); }
        panel(p, w, x, x + 2.7f, y - .09f, y - .085f, .036f, chalk * .5f);
    }
    e.k.act(w, c + 1.5f, .9f, TowerAct::Read, "Look up the results", 13, 1.3f);
    at(e.k.spot(w, c - 2.2f, .8f, FolkAct::Counter, TowerUse::Work, "scorekeeper", true), 13, 23, 1.2f);
    emptyDesk(e, e.at(.5f * e.w, .62f * e.d, ToDoor), "Write up last night's fight", kStorySport);
    wireBank(e, e.right(), .8f, std::min(4.5f, e.d - 5), 14);
    // Silver behind glass between the windows' ends.
    const Face l = e.left();
    const float x0 = 4.8f, x1 = std::min(8.4f, l.len - .8f);
    if (x1 - x0 > 1.2f) {
        NyPart& g = e.k.part(shifted(l, .5f * (x0 + x1)));
        bar(g.of(K::Varnished), l, x0, x1, 0, .8f, 0, .5f, kWalnut * 1.4f, kNoFoot); bar(g.of(K::Varnished), l, x0, x1, 2.1f, 2.2f, 0, .5f, kWalnut * 1.4f, 0);
        for (int i = 0; i < (int)((x1 - x0) / .42f); ++i) { const float x = x0 + .3f + .42f * (float)i, h = .24f + .07f * (float)((i * 3) % 4); for (float y : { .8f, 1.45f }) { lathe(g.of(K::Metal), l.at(x, y, .25f), { { .07f, 0 }, { .06f, .04f }, { .015f, .07f }, { .02f, .4f * h }, { .09f, .7f * h }, { .11f, h }, { .09f, h }, { 0, .8f * h } }, i & 1 ? kGold * 1.4f : kChrome, 11); } }
        bar(g.of(K::Varnished), l, x0, x1, 1.42f, 1.45f, .02f, .46f, kWalnut, 0);
        e.k.solid(l, x0, x1, 0, 2.2f, 0, .5f, Surface::Glass);
    }
    e.troughs(3.2f, 85);
}
void ring_(const Den& e) {                                      // the boxing man keeps his hand in: a bag, a mat, weights
    const Face c = e.at(.5f * e.w, .58f * e.d, ToDoor);
    NyPart& q = e.k.part(c);
    crate(q.of(K::Plaster), c, -1.4f, 1.4f, 0, .04f, -1.2f, 1.2f, Vec3(.10f, .20f, .30f), kNoFoot);
    rod(q.of(K::Chrome), c.at(0, 1.72f, 0), c.at(0, e.high(), 0), .012f, .012f, kChrome, 5);
    lathe(q.of(K::Hide), c.at(0, .72f, 0), { { 0, 0 }, { .17f, .04f }, { .185f, .25f }, { .18f, .85f }, { .14f, .98f }, { 0, 1.0f } }, kLeather * 1.4f, 14);
    e.k.solid(c, -.18f, .18f, .6f, 1.75f, -.18f, .18f, Surface::Default);
    e.k.act(c, 0, .75f, TowerAct::Exercise, "Hit the bag", 0, .8f);
    at(e.k.spot(c, .9f, .55f, FolkAct::Box, TowerUse::Work, "boxing writer", true), 12, 15);
    const Face s = e.right();
    if (s.len > 3.4f) { wallBars(e.k.w, s, .6f, 2.2f); }
    for (int i = 0; i < 5; ++i) bill(e.k.w, e.left(), 1.7f + .95f * (float)i > e.d - .5f ? e.d - .6f : 1.7f + .95f * (float)i, 1.0f, .74f, 1.1f, (uint32_t)(i + 31));
    e.troughs(3, 75);
}
void wagers(const Den& e) {                                     // the racing room: a radio, a form guide on every flat thing
    const Face t = e.at(.5f * e.w, .5f * e.d + .3f, ToDoor);
    roundTable(e.k.part(t), t.o, .75f, kOak, false);
    e.k.solid(t, -.6f, .6f, 0, .75f, -.6f, .6f);
    spotsAround(e.k, t, .75f, .75f, 1, true, Seat::Slat, kOak, FolkAct::SitPaper, TowerUse::Work, "racing tipster");
    NyPart& q = e.k.part(t);
    crate(q.of(K::Varnished), t, -.24f, .24f, .76f, 1.10f, -.13f, .13f, kWalnut * 1.8f, 0);
    rod(q.glow, t.at(0, .97f, .13f), t.at(0, .97f, .136f), .08f, .08f, kWarm * .5f, 12);
    for (float x : { -.14f, .14f }) rod(q.of(K::Bronze), t.at(x, .83f, .13f), t.at(x, .83f, .155f), .025f, .025f, kBrass, 8);
    papers(q.of(K::Plaster), t, .3f, .762f, .35f, 6, 4); papers(q.of(K::Plaster), t, -.35f, .762f, -.3f, 6, 9);
    const Face s = e.left();
    blackboard(e.k.w, s, .5f * s.len + .2f, std::min(2.6f, s.len - 2.6f), 1);
    e.k.act(s, .5f * s.len + .2f, .85f, TowerAct::Read, "Study the runners at Aldermoor", 15, 1.0f);
    e.dish(.5f * e.w, .5f * e.d + .3f, 90, kInkGreen, .8f);
}
void sportFloor(Storey& k, const PaperLooks& l, const Ring& r) {
    frontHall(k, r, l.door, { 1, "Sports desk", sportDesk, &l.news }, { 1, "Sports editor", officeFor("sports editor", true, false, 12, 22), &l.office }, lined({ 1, "The ring", ring_, &l.news }), false);
    strip(k, r, 1, l.door, { { 1, "Racing", wagers, &l.office } });
    strip(k, r, 2, l.door, { { 1, "Baseball", officeFor("baseball writer", false), &l.office }, { 1, "Telephones", telephones, &l.office }, { 1.2f, "Conference", meeting(kOak, kLeather, true), &l.office }, { 1, "Rowing and chess", wagers, &l.office }, { 1, "Records", store(2), &l.plain } });
    strip(k, r, 3, l.door, { { 1, "Showers and lockers", changing(kInkGreen * 2), &l.plain }, { 1, "Golf", officeFor("golf writer", false, false), &l.office } });
    inside(k, r, l.door, { 1, "Coffee", pantry(kInkGreen * 2), &l.plain }, { 1, "Wire room", [](const Den& e) { wireBank(e, e.left(), 1.4f, e.d - .5f, 16); wireBank(e, e.right(), .5f, e.d - 1.4f, 17); e.troughs(3, 70); }, &l.plain });
}

// ---------------------------------------------- money, letters, lorries, soup ---
void adHall(const Den& e) {                                     // forty voices taking down lost dogs at so much a word
    DeskField q;
    q.partitions = true; q.what = "telephone clerk"; q.from = 8; q.to = 18; q.cloth = kInkGreen * 1.7f; q.most = 66; q.between = 1.6f;
    e.desks(1.6f, e.w - 1.6f, 5.6f, e.d - .7f, ToDoor, q);
    const Face c = e.at(.5f * e.w, 3.2f, ToDoor);
    guichet(e.k.w, c, -3.6f, 3.6f, 4, kOak, kBrass, kInkGreen, 2.2f);
    for (int i = 0; i < 4; ++i) { const float x = -2.7f + 1.8f * (float)i; at(e.k.spot(c, x, -1.0f, FolkAct::Counter, TowerUse::Work, "small ads clerk"), 8.5f, 18, 1.08f); if (i != 1) e.k.spot(c, x, .75f, i & 1 ? FolkAct::Wait : FolkAct::Bags, TowerUse::Wait, "customer", true); }
    e.k.act(c, -.9f, .8f, TowerAct::Write, "Put in a small advertisement", kStoryAd, .9f);
    const Face w = e.front();
    signOver(e.k.w, w, .5f * w.len, 2.5f, .17f, "LOST  FOUND  WANTED  TO LET", kInkGreen, kPaper);
    for (float s : { -4.6f, 4.0f }) board(e.k.w, w, .5f * w.len + s, 1.0f, 2.2f, 1.1f, false);
    e.k.act(w, .5f * w.len + 4.0f, .8f, TowerAct::Read, "Read the lost and found", 18, 1.0f);
    e.troughs(3.2f, 90);
}
void adSamples(const Den& e) {                                  // what a page costs, and what it looks like once it is paid for
    const Face s = e.left(), o = e.right();
    static const char* const slogan[4] = { "SOAP THAT FLOATS", "HATS FOR HEADS", "THE QUIET TYRE", "TEA AT LAST" };
    for (int i = 0; i < 4; ++i) {
        const float x = 1.9f + 1.25f * (float)i;
        if (x > s.len - .6f) break;
        Mesh& p = e.k.part(shifted(s, x)).of(K::Plaster);
        crate(e.k.part(shifted(s, x)).of(K::Varnished), s, x - .55f, x + .55f, .9f, 2.3f, 0, .025f, kWalnut, 0);
        static const Vec3 ground_[4] = { { .10f, .28f, .42f }, { .58f, .40f, .10f }, { .40f, .07f, .05f }, { .12f, .26f, .14f } };
        panel(p, s, x - .52f, x + .52f, .93f, 2.27f, .028f, ground_[i]);
        rod(p, s.at(x, 1.72f, .03f), s.at(x, 1.72f, .035f), .34f, .34f, kPaper, 20);
        panel(p, s, x - .14f, x + .14f, 1.56f, 1.88f, .038f, ground_[(i + 1) % 4]);
        written(p, s, x, 1.08f, .13f, .92f, slogan[i], .032f, kPaper);
    }
    if (o.len > 3.6f) { sofa(e.k.w, shifted(o, .5f * o.len - .2f, .48f), 1.9f, kLeather * 1.4f); for (float x : { -.4f, .4f }) e.k.spot(shifted(o, .5f * o.len - .2f, .48f), x, .1f, FolkAct::SitTalk, TowerUse::Meet, "client"); }
    workplace(e.k, e.at(.5f * e.w, .68f * e.d, ToDoor), Desk::Boss, true, "advertising man", 9, 17);
    e.spots(2.2f, 80);
}
void coins(const Den& e) {                                      // the newsboys' pennies: counted by weight behind bars
    const Face c = e.at(.5f * e.w, 2.5f, ToDoor);
    const float a = .5f * e.w - .1f;
    guichet(e.k.w, c, -a, a - 1.1f, std::max(2, (int)(e.w / 1.8f)), kOak, kSteel, kSlate, 2.35f);
    const Face f = e.farWall();
    buffet(e.k.w, shifted(f, 0, .72f), .2f, f.len - 1.5f, .86f, .66f, K::Brushed, kSage, kSteel, 3);
    NyPart& q = e.k.part(shifted(f, .5f * f.len));
    for (int i = 0; i < 9; ++i) for (int j = 0; j < 3; ++j) { const float x = .5f + (f.len - 2.4f) * (float)i / 8.0f, h = .04f + .03f * (float)((i * 5 + j * 3) % 5); rod(q.of(K::Chrome), f.at(x, .86f, .2f + .14f * (float)j), f.at(x, .86f + h, .2f + .14f * (float)j), .025f, .025f, j ? kCopper * 1.6f : kChrome, 8); }
    crate(q.of(K::Metal), f, f.len - 1.15f, f.len - .15f, 0, 1.5f, .06f, .85f, kInkGreen * 1.2f, 0);
    rod(q.of(K::Chrome), f.at(f.len - .65f, .85f, .85f), f.at(f.len - .65f, .85f, .93f), .11f, .11f, kChrome, 14);
    e.k.solid(f, f.len - 1.15f, f.len - .15f, 0, 1.5f, 0, .88f, Surface::Metal);
    e.k.act(f, f.len - .65f, 1.25f, TowerAct::Safe, "Try the paper's safe", 2, .8f);
    for (float x : { .3f, .6f }) at(e.k.spot(f, x * f.len, 1.0f, FolkAct::Till, TowerUse::Work, "cashier", true), 5, 13, .86f);
    e.troughs(3, 75);
}
void adFloor(Storey& k, const PaperLooks& l, const Ring& r) {
    RoomLook open = l.news; open.zone = TowerZone::Public;
    frontHall(k, r, l.door, { 1, "Small advertisements", adHall, &open }, { 1, "Advertising manager", officeFor("advertising manager", true, true, 9, 17.5f), &l.office }, lined({ 1, "Sample pages", adSamples, &l.office }), false);
    strip(k, r, 1, l.door, { { 1, "Cashier", coins, &l.plain, 1, true } });
    strip(k, r, 2, l.door, { lined({ 1, "Department stores", adSamples, &l.office }), { 1, "Soap and tea", adSamples, &l.office }, { 1.2f, "Meeting", meeting(kWalnut * 1.6f, kLeather, true), &l.office }, { 1, "Slogans", officeFor("writer of slogans", false), &l.office }, { 1, "Motor cars", adSamples, &l.office }, { 1, "Accounts", [](const Den& e) { DeskField q; q.what = "bookkeeper"; e.desks(.8f, e.w - .8f, 1.8f, e.d - .6f, ToDoor, q); e.troughs(3, 80); }, &l.news } });
    strip(k, r, 3, l.door, { { 1, "Births and deaths", officeFor("notices clerk", false), &l.office }, { 1, "Box numbers", plain(mailRoom), &l.plain } });
    inside(k, r, l.door, { 1, "Coffee", pantry(kInkGreen * 2), &l.plain }, { 1, "Copies", plain(copyRoom), &l.plain });
}
void routes(const Den& e) {                                     // the city on a table, a flag for every stand
    const Face t = e.at(.5f * e.w, .58f * e.d, ToDoor);
    NyPart& q = e.k.part(t);
    Mesh &w = q.of(K::Wood), &p = q.of(K::Plaster);
    const float a = std::min(4.2f, .5f * e.w - 3), b = 1.35f;
    crate(w, t, -a, a, .10f, .84f, -b + .1f, b - .1f, kWalnut * 1.4f, 0);
    crate(w, t, -a - .06f, a + .06f, .84f, .90f, -b - .06f, b + .06f, kOak, 0);
    crate(p, t, -a, a, .90f, .905f, -b, b, Vec3(.18f, .34f, .44f), 0);
    static const float isle[4][4] = { { -.92f, -.35f, .80f, .28f }, { -.95f, .52f, .10f, .95f }, { .25f, .55f, .95f, .95f }, { -.60f, -.95f, .55f, -.60f } };
    for (int i = 0; i < 4; ++i) crate(p, t, isle[i][0] * a, isle[i][2] * a, .905f, .925f, isle[i][1] * b, isle[i][3] * b, i ? Vec3(.46f, .43f, .32f) : Vec3(.54f, .50f, .38f), 0);
    for (int i = 0; i < 22; ++i) { const float x = lerpf(-.88f, .76f, (float)i / 21.0f) * a; crate(p, t, x, x + .02f, .925f, .927f, -.33f * b, .26f * b, kPaper, 0); }
    for (int i = 0; i < 5; ++i) { const float d = lerpf(-.28f, .20f, (float)i / 4.0f) * b; crate(p, t, -.90f * a, .78f * a, .925f, .928f, d, d + .02f, kPaper, 0); }
    for (int i = 0; i < 46; ++i) {
        const int s = i < 28 ? 0 : 1 + i % 3;
        const Vec3 o = t.at(a * lerpf(isle[s][0], isle[s][2], e.k.g.in(.05f, .95f)), .925f, b * lerpf(isle[s][1], isle[s][3], e.k.g.in(.1f, .9f)));
        beam(q.of(K::Chrome), o, o + kUp * .16f, .003f, kChrome);
        for (float v : { 1.0f, -1.0f }) tri(p, t.n * v, o + kUp * .16f, o + kUp * .11f, o + kUp * .135f + t.r * .06f, i % 4 == 0 ? kGold : i % 4 == 1 ? kInkGreen * 2 : kRed);
    }
    e.k.solid(t, -a, a, 0, .92f, -b, b);
    for (float x : { -.7f, 0.0f, .6f }) at(e.k.spot(t, x * a, b + .42f, FolkAct::Counter, TowerUse::Work, "route manager", true), 4, 13, .9f);
    e.k.act(turnedBack(t), .3f * a, b + .5f, TowerAct::Sort, "Move the flags where the papers sell", 6, 1.2f);
    for (float x : { .11f, .25f, .75f, .89f }) if (e.w > 34 || x < .2f || x > .8f) { const Face d = e.at(x * e.w, e.d - 2.2f, ToDoor); workplace(e.k, d, Desk::Steel, true, "circulation clerk", 6, 15); const Face d2 = e.at(x * e.w, e.d - 5.0f, ToDoor); workplace(e.k, d2, Desk::Steel, true, "circulation clerk", 7, 16); }
    const Face v = e.front();
    NyPart& g = e.k.part(shifted(v, .5f * v.len));
    // The curve everybody in the house knows by heart.
    crate(g.of(K::Varnished), v, .5f * v.len - 3.2f, .5f * v.len + 3.2f, 1.0f, 2.4f, 0, .025f, kWalnut, 0);
    panel(g.of(K::Paper), v, .5f * v.len - 3.15f, .5f * v.len + 3.15f, 1.05f, 2.35f, .028f, kPaper);
    float y = 1.4f;
    for (int i = 0; i < 24; ++i) { const float x = .5f * v.len - 3.0f + .25f * (float)i, z = clampf(y + e.k.g.in(-.09f, .12f), 1.15f, 2.25f); beam(g.of(K::Moulded), v.at(x, y, .032f), v.at(x + .25f, z, .032f), .010f, kRed); if (i % 4 == 0) panel(g.of(K::Moulded), v, x, x + .006f, 1.1f, 2.3f, .030f, kSlate * 3); y = z; }
    e.k.act(v, .5f * v.len, .85f, TowerAct::Read, "See how many were sold", 19, 1.1f);
    e.troughs(3.2f, 85);
    Settler(e, 2);
}
void complaints(const Den& e) {                                 // it did not come, it came wet, the dog has it
    waitingRoom(e.k, e.room, e.way, kLeather * 1.4f, "Complain about the paper boy", false);
}
void circulationFloor(Storey& k, const PaperLooks& l, const Ring& r) {
    frontHall(k, r, l.door, { 1, "Routes", routes, &l.news }, { 1, "Circulation manager", officeFor("circulation manager", true, true, 5, 14), &l.office }, lined({ 1, "Complaints", complaints, &l.office }), false);
    strip(k, r, 1, l.door, { { 1, "Coin room", coins, &l.plain, 1, true } });
    strip(k, r, 2, l.door, { { 1, "News stands", officeFor("inspector of stands", false), &l.office }, { 1, "Paper boys", changing(kRed * .8f), &l.plain }, { 1.2f, "Subscriptions", [](const Den& e) { DeskField q; q.what = "subscriptions clerk"; q.partitions = true; q.cloth = kRed * .6f; e.desks(.8f, e.w - .8f, 1.8f, e.d - .6f, ToDoor, q); e.troughs(3, 80); }, &l.news }, { 1, "Lorries", officeFor("transport clerk", false, true, 1, 10), &l.office }, { 1, "Posters", store(0), &l.plain } });
    strip(k, r, 3, l.door, { { 1, "Post", plain(mailRoom), &l.plain } });
    inside(k, r, l.door, { 1, "Coffee", pantry(kInkGreen * 2), &l.plain }, { 1, "Copies", plain(copyRoom), &l.plain });
}
void lettersHall(const Den& e) {                                // sacks in at one end, two dozen a day in print at the other
    const int n = std::max(2, (int)((e.w - 4) / 5.4f));
    const int rows = e.d > 11.4f ? 2 : 1;
    for (int i = 0; i < n * rows; ++i) {
        const Face t = e.at(3.4f + (e.w - 6.8f) * (float)(i % n) / (float)(n - 1), rows > 1 ? 4.3f + 3.7f * (float)(i / n) : .55f * e.d, ToDoor);
        NyPart& q = e.k.part(t);
        crate(q.of(K::Wood), t, -1.5f, 1.5f, .72f, .76f, -.6f, .6f, kOak, 0);
        for (float x : { -1.4f, 1.4f }) for (float d : { -.5f, .5f }) beam(q.of(K::Wood), t.at(x, 0, d), t.at(x, .72f, d), .035f, kOak * .8f);
        // Heaps that spread: the good, the angry, and those in green ink.
        for (int h = 0; h < 3; ++h) for (int j = 0; j < 11; ++j) {
            const float a = e.k.g.in(0, TWO_PI), rr = e.k.g.in(0, .26f), y = .77f + .10f * (1 - rr / .26f) + .004f * (float)j;
            const Vec3 c = t.at(-.95f + .95f * (float)h + rr * std::sin(a), y, rr * std::cos(a)), x = t.r * std::cos(a * 3) + t.n * std::sin(a * 3), z = cross(x, kUp);
            block(q.of(K::Paper), c, x * .11f, kUp * .004f, z * .065f, h == 2 ? Vec3(.44f, .58f, .42f) : h ? Vec3(.66f, .54f, .44f) : kPaper);
        }
        e.k.solid(t, -1.45f, 1.45f, 0, .78f, -.55f, .55f);
        spotsAround(e.k, t, 1.2f, .60f, 2, false, Seat::Slat, kOak, FolkAct::SitRead, TowerUse::Work, "reader of letters");
        if (i % 2 == 0 && i < n) e.k.act(t, 1.75f, .3f, TowerAct::Sort, "Sort the angry from the kind", 7 + i, .8f);
    }
    const Face s = e.right(), w = e.front();
    for (int i = 0; i < 6; ++i) sack(e.k.w, s, 1.0f + .55f * (float)i, .45f + .1f * (float)(i % 2), .27f, kCard * (i & 1 ? 1.1f : .95f), i % 3 == 0 ? "MAIL" : nullptr);
    board(e.k.w, w, .5f * w.len, 1.0f, 5.0f, 1.3f, false);
    e.k.act(w, .5f * w.len, .85f, TowerAct::Read, "Read the best letters of the year", 40, 1.2f);
    emptyDesk(e, e.at(.5f * e.w, e.d - 1.75f, ToDoor), "Answer a letter in the paper's name", kStoryLetter);
    e.troughs(3.2f, 85);
}
void sorrows(const Den& e) {                                    // Aunt Augusta answers: three of her, one with a beard
    const Face t = e.at(.42f * e.w, .62f * e.d, ToDoor);
    workplace(e.k, t, Desk::Clerk, false, "Aunt Augusta", 10, 17);
    typewriter(e.k, turnedBack(t), 0, .765f, .46f);
    const Face o = e.right();
    if (o.len > 3.6f) { const Face s = shifted(o, .45f * o.len, .48f); sofa(e.k.w, s, 1.7f, Vec3(.46f, .20f, .22f)); e.k.spot(s, 0, .1f, FolkAct::SitRead, TowerUse::Work, "Aunt Augusta"); }
    lathe(e.k.part(t).of(K::Plaster), t.at(-.45f, .77f, -.18f), { { .05f, 0 }, { .08f, .08f }, { .05f, .18f }, { 0, .16f } }, Vec3(.20f, .34f, .46f), 10);
    for (int i = 0; i < 7; ++i) { const Vec3 h = t.at(-.45f + .07f * std::sin((float)i), 1.12f + .03f * (float)(i % 3), -.18f + .07f * std::cos((float)i)); beam(e.k.part(t).of(K::Plaster), t.at(-.45f, .93f, -.18f), h, .004f, kLeafCol * .5f); ball(e.k.part(t).of(K::Plaster), h, Vec3(.035f, .03f, .035f), i & 1 ? Vec3(.62f, .12f, .16f) : Vec3(.66f, .50f, .14f), 4, 7); }
    e.k.act(t, 0, .7f, TowerAct::Knock, "Ask Aunt Augusta what to do", 60, .8f);
    e.spots(2.2f, 65);
}
void lettersFloor(Storey& k, const PaperLooks& l, const Ring& r) {
    frontHall(k, r, l.door, { 1, "Letters", lettersHall, &l.news }, { 1, "Letters editor", officeFor("letters editor", true, false), &l.office }, lined({ 1, "Aunt Augusta", sorrows, &l.office }), false);
    strip(k, r, 1, l.door, { { 1, "Competitions", [](const Den& e) { crates(e.k.w, e.farWall(), .7f, .5f, 2, 3, kCard, 4); DeskField q; q.what = "judge of competitions"; q.most = 4; e.desks(1.8f, e.w - .6f, 1.9f, e.d - .5f, ToDoor, q); e.troughs(3, 75); }, &l.news } });
    strip(k, r, 2, l.door, { { 1, "Green ink", store(2), &l.plain }, { 1, "Legal readers", officeFor("lawyer", false), &l.office }, { 1.2f, "Meeting", meeting(kOak, kSage, true), &l.office }, { 1, "Corrections", officeFor("writer of corrections", false, false), &l.office }, { 1, "Visitors", waiting(kSage * 1.2f, "Bring a letter in person"), &l.office } });
    strip(k, r, 3, l.door, { { 1, "Children's page", sorrows, &l.office }, { 1, "Poems", officeFor("poetry editor", false, false), &l.office } });
    inside(k, r, l.door, { 1, "Coffee", pantry(kInkGreen * 2), &l.plain }, { 1, "Post", plain(mailRoom), &l.plain });
}
void billiards(const Den& e) {
    const bool longX = e.w > e.d;
    const Face t = e.at(.5f * e.w, .5f * e.d + .35f, longX ? ToDoor : ToRight);
    NyPart& q = e.k.part(t);
    Mesh &w = q.of(K::Wood), &p = q.of(K::Plaster);
    crate(w, t, -1.38f, 1.38f, .62f, .80f, -.75f, .75f, kWalnut * 1.6f, 0);
    crate(p, t, -1.27f, 1.27f, .80f, .805f, -.64f, .64f, Vec3(.05f, .28f, .14f), 0);
    for (float d : { -.70f, .70f }) crate(w, t, -1.38f, 1.38f, .80f, .85f, d - .05f, d + .05f, kWalnut * 1.8f, 0);
    for (float x : { -1.33f, 1.33f }) crate(w, t, x - .05f, x + .05f, .80f, .85f, -.65f, .65f, kWalnut * 1.8f, 0);
    for (float x : { -1.2f, 1.2f }) for (float d : { -.58f, .58f }) lathe(w, t.at(x, 0, d), { { .06f, 0 }, { .09f, .1f }, { .06f, .3f }, { .10f, .62f } }, kWalnut * 1.4f, 9);
    static const Vec3 ball_[6] = { { .60f, .05f, .03f }, { .62f, .60f, .52f }, { .60f, .42f, .05f }, { .05f, .12f, .40f }, { .06f, .26f, .10f }, { .03f, .03f, .03f } };
    for (int i = 0; i < 9; ++i) ball(p, t.at(e.k.g.in(-1.1f, 1.1f), .834f, e.k.g.in(-.5f, .5f)), Vec3(.029f, .029f, .029f), ball_[i % 6], 5, 8);
    rod(w, t.at(-.9f, .87f, .72f), t.at(.4f, .845f, .1f), .014f, .006f, kOak * 1.6f, 6);
    e.k.solid(t, -1.38f, 1.38f, 0, .85f, -.75f, .75f);
    e.k.spot(t, .5f, 1.15f, FolkAct::Lean, TowerUse::Chat, "playing billiards"); e.k.spot(t, -.7f, 1.05f, FolkAct::ArmsFolded, TowerUse::Chat, "playing billiards", true);
    const Vec3 c = e.k.t.inPlan(t.o);
    for (float s : { -.6f, .6f }) { const Vec3 o = e.k.t.inPlan(t.at(s, 0, 0)); nyciv::dish(e.k.w, o.x, e.k.box(e.room).y1, o.z, 65, kInkGreen, 1.0f); }
    (void)c;
    const Face s = e.left();
    if (s.len > 3) for (int i = 0; i < 5; ++i) rod(e.k.part(shifted(s, 2)).of(K::Wood), s.at(1.7f + .12f * (float)i, .12f, .06f), s.at(1.7f + .12f * (float)i, 1.55f, .04f), .014f, .006f, kOak * 1.6f, 5);
}
void soupHall(const Den& e) { canteen(e.k, e.room, e.way, true); }
void canteenFloor(Storey& k, const PaperLooks& l, const Ring& r) {
    RoomLook eat = l.news; eat.f.ground = Ground::Checks; eat.f.fa = Vec3(.50f, .48f, .40f); eat.f.fb = Vec3(.34f, .12f, .06f); eat.f.grain = .5f; eat.f.dress.dado = 1.0f; eat.f.dress.dadoCol = kRed * .55f; eat.zone = TowerZone::Visitors;
    strip(k, r, 0, l.door, { lined(edges({ 1.5f, "Billiards", billiards, &l.office })), bare({ 4, "The canteen", soupHall, &eat, 2 }), { 1.6f, "Reading room", [](const Den& e) {
        for (float x : { .3f, .7f }) for (float z : { .42f, .75f }) { const Face c = e.at(x * e.w, z * e.d, x < .5f ? ToRight : ToLeft); chair(e.k.part(c), c, Seat::Club, kLeather * 1.3f); e.k.spot(c, 0, .05f, z < .5f ? FolkAct::SitPaper : FolkAct::SitDoze, TowerUse::Coffee, "off duty"); e.k.solid(c, -.4f, .4f, 0, .45f, -.4f, .35f); }
        books(e.k.w.h, e.right(), .6f, e.d - 1.6f, 0, 5, .36f, .05f, kOak); lowTable(e.k, e.k.t.inPlan(e.p(.5f * e.w, 0, .6f * e.d)).x, e.k.t.inPlan(e.p(.5f * e.w, 0, .6f * e.d)).z, .5f, .35f, kWalnut); e.spots(2.4f, 60); }, &l.office } });
    strip(k, r, 1, l.door, { edges({ 1, "Kitchen", testKitchen, &l.plain }) });
    strip(k, r, 2, l.door, { { 1, "Doctor", [](const Den& e) { bed(e.k.w, shifted(e.farWall(), .8f), Bed::Ward, kSage); cabinets(e.k.w, e.right(), .4f, 2, kTileWhite); workplace(e.k, e.at(.62f * e.w, .55f * e.d, ToDoor), Desk::Steel, false, "nurse", 8, 20);
        e.k.act(shifted(e.farWall(), .8f), .95f, 1.4f, TowerAct::Treat, "Have your ink burns seen to", 0, .8f); e.troughs(3, 75); }, &l.tiled }, { 1, "Barber", [](const Den& e) {
        const Face s = e.left(); const int n = std::max(1, (int)((s.len - 2.4f) / 1.7f));
        for (int i = 0; i < n; ++i) { const float x = 2.0f + 1.7f * (float)i; mirrorOn(e.k.w, s, x - .5f, x + .5f, 1.0f, 2.1f, kWalnut); const Face c = turnedBack(shifted(s, x, 1.3f)); const Face in{ c.o, c.r * -1.0f, c.n * -1.0f, 0 }; chair(e.k.part(c), turnedBack(in), Seat::Club, kRed * .8f); e.k.solid(c, -.35f, .35f, 0, .5f, -.35f, .35f);
            e.k.spot(turnedBack(in), 0, 0, FolkAct::Sit, TowerUse::Wait, "in the barber's chair"); if (!i) at(e.k.spot(s, x + .1f, 2.0f, FolkAct::Barber, TowerUse::Work, "barber", true), 9, 19); }
        bench(e.k.w, e.right(), .8f, e.d - 1.6f, kOak, true); e.spots(2.2f, 80); }, &l.news }, { 1, "Union", meeting(kOak, kRed * .7f, false), &l.office }, { 1, "Darts", wagers, &l.office }, { 1, "Lost umbrellas", store(0), &l.plain }, { 1, "Cooks", changing(kSage * 1.5f), &l.plain } });
    strip(k, r, 3, l.door, { { 1, "Couches", sleepers, &l.office }, { 1, "Chapel of the printers", wagers, &l.office } });
    inside(k, r, l.door, { 1, "Cold store", store(3), &l.plain }, { 1, "Dry store", store(0), &l.plain });
}

// --------------------------------------------------------- let to others ---
void agencyFloor(Storey& k, const PaperLooks& l, const Ring& r) {
    int a = (k.n * 5) % kAgencyCount;
    static const Furnish kinds[] = { foreignDesk, officeFor("agent", true), bookReviews, telephones, travelDesk, sorrows, [](const Den& e) {
        island(e, .5f * e.w, .56f * e.d, std::max(1, std::min(3, (int)((e.w - 1.6f) / 1.44f))), "agency man", 9, 18); cabinets(e.k.w, e.left(), 1.5f, std::max(1, std::min(6, (int)((e.d - 2.2f) / .47f))), kInkGreen * 2); e.troughs(3, 80); },
        [](const Den& e) { wireBank(e, e.right(), .5f, std::min(4.2f, e.d - 1.4f), 41); workplace(e.k, e.at(.42f * e.w, .62f * e.d, ToDoor), Desk::Clerk, true, "wire man", 12, 22); e.troughs(3, 75); } };
    for (int w = 0; w < 4; ++w) {
        std::vector<Put> row_;
        const int n = w & 1 ? 1 + k.g.n(2) : 5 + k.g.n(2);
        for (int i = 0; i < n; ++i) row_.push_back({ k.g.in(.85f, 1.3f), kAgencies[a++ % kAgencyCount], kinds[(size_t)k.g.n(8)], k.g.chance(.6f) ? &l.office : &l.news, 1, k.g.chance(.15f) });
        strip(k, r, w, l.door, row_);
    }
    inside(k, r, l.door, { 1, "Coffee", pantry(kSage), &l.plain }, { 1, k.n & 1 ? "Copies" : "Stores", k.n & 1 ? plain(copyRoom) : store(2), &l.plain });
}
// A magazine: covers down the wall, one long table where the next number lies page by page.
void magazineHall(const Den& e) {
    const Face t = e.at(.5f * e.w, .40f * e.d, ToDoor), w = e.front();
    const float a = std::min(6.0f, .5f * e.w - 3);
    static const Vec3 tint[4] = { { .42f, .14f, .08f }, { .10f, .28f, .34f }, { .46f, .34f, .10f }, { .20f, .30f, .16f } };
    const Vec3 own = tint[e.k.n % 4];
    buffet(e.k.w, shifted(t, 0, .6f), -a, a, .92f, 1.2f, K::Wood, own, kPaper, 9);
    Mesh& p = e.k.part(t).of(K::Plaster);
    for (int i = 0; i < 12; ++i) {
        const Face page{ t.at(-a + .5f + (2 * a - 1) * (float)i / 11.0f, .925f, .36f), t.r, kUp, 0 };       // lying: "up" the page is away from the door
        const Face flat_{ page.o, t.r, kUp, 0 };
        (void)flat_;
        for (int s = 0; s < 2; ++s) { const Vec3 o = page.o + t.r * (.23f * (float)s - .115f) - t.n * .36f; block(p, o, t.r * .108f, kUp * .001f, t.n * .15f, kPaper * 1.05f); block(p, o + t.n * (s ? -.05f : .03f) + kUp * .002f, t.r * .085f, kUp * .001f, t.n * (s ? .07f : .09f), (i + s) % 3 ? own * 1.6f : kSlate * 2.5f); }
    }
    for (float x : { -.7f, .1f, .75f }) at(e.k.spot(t, x * a, 1.02f, FolkAct::Counter, TowerUse::Work, "editor", true), 10, 18, .92f);
    e.k.act(turnedBack(t), .4f * a, 1.05f, TowerAct::Write, "Fill the hole on page nine", kStoryMagazine, 1.0f);
    const int n = std::max(2, (int)((e.w - 4) / 5.2f));
    for (int i = 0; i < n; ++i) if (e.d > 10) island(e, 3.2f + (e.w - 6.4f) * (float)i / (float)(n - 1), .76f * e.d, 2, "magazine writer", 9.5f, 17.5f);
    for (int i = 0; i < 11; ++i) {
        const float x = .5f * w.len + .98f * ((float)i - 5);
        NyPart& q = e.k.part(shifted(w, x));
        bar(q.of(K::Wood), w, x - .40f, x + .40f, 1.05f, 2.1f, 0, .03f, kInk * 2, 0);
        panel(q.of(K::Plaster), w, x - .37f, x + .37f, 1.08f, 2.07f, .033f, tint[(i + e.k.n) % 4] * 1.2f);
        written(q.of(K::Paper), w, x, 1.90f, .10f, .66f, e.k.plan.tenant, .036f, kPaper);
        const int kind = (i * 5 + e.k.n) % 3;
        if (kind == 0) rod(q.of(K::Plaster), w.at(x, 1.5f, .034f), w.at(x, 1.5f, .038f), .24f, .24f, tint[(i + e.k.n + 2) % 4] * 1.6f, 18);
        else if (kind == 1) for (int j = 0; j < 4; ++j) panel(q.of(K::Plaster), w, x - .28f + .15f * (float)j, x - .17f + .15f * (float)j, 1.2f, 1.36f + .12f * (float)((j * 3 + i) % 4), .037f, tint[(i + j) % 4] * 1.7f);
        else tri(q.of(K::Plaster), w.n, w.at(x - .28f, 1.2f, .037f), w.at(x + .28f, 1.2f, .037f), w.at(x + .06f, 1.78f, .037f), tint[(i + e.k.n + 1) % 4] * 1.7f);
    }
    e.k.act(w, .5f * w.len + 2, .85f, TowerAct::Read, "Look at the covers", 42, 1.2f);
    e.troughs(3.2f, 85);
}
void magazineFloor(Storey& k, const PaperLooks& l, const Ring& r) {
    frontHall(k, r, l.door, { 1, "Editorial", magazineHall, &l.news }, { 1, "Editor", officeFor("editor", true), &l.office }, { 1, "Art", [](const Den& e) { drawingBoard(e.k, e.at(.35f * e.w, e.d - 1.5f, ToDoor), "illustrator", e.k.n); if (e.w > 6) drawingBoard(e.k, e.at(.7f * e.w, e.d - 1.5f, ToDoor), "illustrator", e.k.n + 1); e.troughs(3, 80); }, &l.news }, k.n & 1);
    // What the magazine is about has a room of its own at the side.
    static const struct { const char* name; Furnish make; } about[4] = { { "The kitchen", testKitchen }, { "Wardrobe", fashion }, { "Library", bookReviews }, { "Trials and tests", ring_ } };
    const auto& s = about[(k.n / 3) % 4];
    strip(k, r, 1, l.door, { { 1, s.name, s.make, &l.news } });
    strip(k, r, 2, l.door, { { 1, "Subscriptions", officeFor("subscriptions clerk", false), &l.office }, { 1.2f, "Meeting", meeting(kOak * 1.2f, kSage, true), &l.office }, { 1, "Letters", sorrows, &l.office }, { 1, "Advertising", adSamples, &l.office }, { 1, "Back numbers", store(2), &l.plain } });
    strip(k, r, 3, l.door, { { 1, "Reception", waiting(Vec3(.34f, .22f, .10f), "Ask for the editor"), &l.office } });
    inside(k, r, l.door, { 1, "Coffee", pantry(kOak), &l.plain }, { 1, "Copies", plain(copyRoom), &l.plain });
}
void classroom(const Den& e) {                                  // thirty machines and one voice: again, from the margin
    const bool side = e.sun != across(e.way);
    const Face b = side ? e.farWall() : e.left();
    blackboard(e.k.w, b, .5f * b.len + .2f, std::min(3.2f, b.len - 2.4f), e.k.n % 3);
    const int nx = std::max(1, (int)((e.w - 3.2f) / 1.55f)), nz = std::max(1, (int)((e.d - 2.4f) / 1.5f));
    for (int i = 0; i < nx; ++i) for (int j = 0; j < nz; ++j) {
        const Face t = side ? e.at(1.2f + (e.w - 2.4f) * ((float)i + .5f) / (float)nx, 1.6f + (e.d - 4.0f) * ((float)j + .5f) / (float)nz, ToDoor) : e.at(3.0f + (e.w - 3.6f) * ((float)i + .5f) / (float)nx, 1.6f + (e.d - 2.2f) * ((float)j + .5f) / (float)nz, ToRight);
        if (i * j > 24) continue;
        NyPart& q = e.k.part(t);
        crate(q.of(K::Wood), t, -.42f, .42f, .70f, .735f, -.26f, .26f, kOak * 1.1f, 0);
        for (float x : { -.37f, .37f }) for (float d : { -.2f, .2f }) beam(q.of(K::Metal), t.at(x, 0, d), t.at(x, .70f, d), .016f, kInk * 3);
        typewriter(e.k, t, 0, .735f, .06f);
        e.k.solid(t, -.42f, .42f, 0, .74f, -.26f, .26f);
        const Face s = shifted(t, 0, .60f);
        chair(e.k.part(s), turnedBack(s), Seat::Slat, kOak);
        TowerSpot& h = e.k.spot(s, 0, 0, FolkAct::SitType, TowerUse::Work, "pupil", true); h.table = .735f; h.from = 9.5f; h.to = 15;
        if (i == nx / 2 && j == nz / 2) e.k.act(t, .75f, .55f, TowerAct::Write, "Type as fast as you can", kStoryCity + 24, .8f);
    }
    at(e.k.spot(b, .5f * b.len - .9f, .75f, FolkAct::Talk, TowerUse::Work, "teacher"), 9, 16);
    clockOn(e.k.w, b, .5f * b.len + .2f, 2.55f, .2f);
    e.troughs(3, 85);
}
void schoolFloor(Storey& k, const PaperLooks& l, const Ring& r) {
    strip(k, r, 0, l.door, { { 1, "Principal", officeFor("principal", true, false, 9, 16), &l.office }, edges({ 1.7f, "Beginners", classroom, &l.news }), edges({ 1.7f, "Speed", classroom, &l.news }), { 1, "Languages", [](const Den& e) { travelDesk(e); }, &l.news } });
    strip(k, r, 1, l.door, { edges({ 1, "Examinations", classroom, &l.news }) });
    strip(k, r, 2, l.door, { lined(edges({ 1, "Shorthand", classroom, &l.news })), edges({ 1.4f, "Dictation", classroom, &l.news }), { 1, "Library", bookReviews, &l.office }, { 1.2f, "Interviewing", [](const Den& e) {
        // Two chairs under a lamp and a row of critics.
        for (int s = 0; s < 2; ++s) { const Face c = e.at(.5f * e.w + (s ? .8f : -.8f), e.d - 1.6f, s ? ToLeft : ToRight); chair(e.k.part(c), c, Seat::Club, kLeather * 1.3f); e.k.solid(c, -.36f, .36f, 0, .45f, -.36f, .36f); e.k.spot(c, 0, .05f, FolkAct::SitTalk, TowerUse::Meet, s ? "pretending to be the mayor" : "pupil"); }
        for (int i = 0; i < std::max(2, (int)((e.w - 1.6f) / .8f)); ++i) { const Face c = e.at(1.0f + .8f * (float)i, .45f * e.d, ToFar); chair(e.k.part(c), c, Seat::Slat, kOak); e.k.spot(c, 0, 0, i & 1 ? FolkAct::SitBook : FolkAct::Sit, TowerUse::Meet, "pupil"); }
        e.dish(.5f * e.w, e.d - 1.6f, 90, kInkGreen, .6f); e.spots(3, 50); }, &l.office } });
    strip(k, r, 3, l.door, { { 1, "Reception", waiting(kSage, "Ask about the evening class"), &l.office } });
    inside(k, r, l.door, { 1, "Tea", pantry(kSage), &l.plain }, { 1, "Coats", changing(kOak), &l.plain });
}
// ---- the Inkwell: every paper in town drinks here, and nobody quotes anybody
void inkwell(const Den& e) {
    BarLook b;
    b.stools = 9; b.body = kWalnut * 1.4f; b.top = kInk * 1.6f; b.seat = kInkGreen * 1.6f;
    const Face f = e.right();
    const float len = std::min(e.d - 4.4f, 9.0f);
    barCounter(e.k.w, shifted(f, 0, 2.1f), .7f, .7f + len, b, "at the bar");
    for (float t : { .3f, .7f }) at(e.k.spot(f, .7f + t * len, .95f, FolkAct::Counter, TowerUse::Work, "barman"), t < .5f ? 11.0f : 17.0f, t < .5f ? 19.0f : 2.0f, 1.08f);
    for (int i = 0; i < 9; ++i) { TowerSpot& s = e.k.spot(shifted(f, 0, 2.1f), .7f + len * ((float)i + .5f) / 9.0f, .42f, FolkAct::SitStool, TowerUse::Lunch, "off the record", true); s.seat = .74f; s.table = 1.08f; }
    e.k.act(shifted(f, 0, 2.1f), .7f + .5f * len + .5f, 1.0f, TowerAct::Vend, "Order the usual", 8, 1.2f);
    // Booths under the windows, round tables in the room, a stage the size of a door for the piano.
    const int nb = std::max(2, (int)((e.w - 8) / 3.1f));
    const Face v = e.farWall();
    for (int i = 0; i < nb; ++i) {
        const float x = 1.9f + 3.1f * (float)i;
        const Face t = e.at(x, e.d - 1.0f, ToRight);
        crate(e.k.part(t).of(K::Varnished), t, -.62f, .62f, .71f, .75f, -.38f, .38f, kWalnut * 1.8f, 0);
        rod(e.k.part(t).of(K::Bronze), t.o, t.at(0, .71f, 0), .04f, .04f, kBrass, 8);
        e.k.solid(t, -.60f, .60f, 0, .75f, -.36f, .36f);
        for (float s : { -1.0f, 1.0f }) { const Face c = s > 0 ? turnedBack(shifted(t, 0, 1.08f)) : shifted(t, 0, -1.08f); bankette(e.k.w, c, -.62f, .62f, kInkGreen * 1.5f, 1.15f); for (float o : { -.3f, .3f }) { TowerSpot& p = e.k.spot(c, o, .42f, o < 0 ? FolkAct::SitDrink : FolkAct::SitTalk, TowerUse::Lunch, "off the record"); p.table = .75f; p.seat = .48f; } }
    }
    (void)v;
    const int across_ = std::max(3, (int)((e.w - 11.5f) / 4.4f));
    for (int i = 0; i < across_ * (e.d > 11.4f ? 3 : 2); ++i) {
        const Face t = e.at(4.2f + (e.w - 12.5f) * (float)(i % across_) / (float)(across_ - 1), 3.6f + 2.6f * (float)(i / across_), ToDoor);
        roundTable(e.k.part(t), t.o, .48f, kWalnut * 1.8f, false);
        e.k.solid(t, -.38f, .38f, 0, .75f, -.38f, .38f);
        spotsAround(e.k, t, .48f, .48f, 1, i & 1, Seat::Slat, kWalnut * 1.8f, i & 1 ? FolkAct::SitDrink : FolkAct::SitTalk, TowerUse::Lunch, "off the record");
        mugAt(e.k.part(t).of(K::Plaster), t.at(.15f, .76f, .1f), kGold);
    }
    const Face p = e.at(1.7f, 5.0f, ToRight);
    piano(e.k.w, turnedBack(p), false);
    e.k.act(p, 0, .85f, TowerAct::Piano, "Sit down at the piano", 1, .9f);
    const Face w = e.front();
    for (int i = 0; i < 9; ++i) painting(e.k.w.h, w, .5f * w.len + .95f * ((float)i - 4), 1.25f + .1f * (float)(i % 2), .6f, .7f, Picture::Portrait, kWalnut);
    e.k.act(w, .5f * w.len, .85f, TowerAct::Read, "Look at those who died owing", 43, 1.0f);
    named(e.k.part(shifted(w, .5f * w.len)).of(K::Plaster), w, .5f * w.len, 2.3f, .26f, 6, "NOBODY SAID THAT", .02f, kGold);
    for (int i = 0; i < 4; ++i) { const Vec3 c = e.k.t.inPlan(e.p(e.w * ((float)i + .5f) / 4.0f, 0, .5f * e.d)); globe(e.k.w, c.x, e.k.box(e.room).y1, c.z, .17f, 85, .45f); }
}
void clubFloor(Storey& k, const PaperLooks& l, const Ring& r) {
    RoomLook pub = l.rich; pub.zone = TowerZone::Public; pub.f.ground = Ground::Boards; pub.f.fa = kWalnut * 1.8f; pub.f.fb = kWalnut * 1.3f; pub.f.grain = .13f;
    frontHall(k, r, l.fine, { 1, "The Inkwell", inkwell, &pub }, lined(edges({ 1, "Billiards", billiards, &pub })), { 1, "The snug", [](const Den& e) {
        for (float z : { .3f, .72f }) for (float s : { .25f, .75f }) { const Face c = e.at(s * e.w, z * e.d, s < .5f ? ToRight : ToLeft); chair(e.k.part(c), c, Seat::Club, kLeather * 1.3f); e.k.solid(c, -.38f, .38f, 0, .45f, -.38f, .38f); e.k.spot(c, 0, .05f, s < .5f ? FolkAct::SitDrink : FolkAct::SitPaper, TowerUse::Coffee, "member"); }
        painting(e.k.w.h, e.right(), .5f * e.d, 1.2f, 1.2f, .8f, Picture::Harbour, kGold); e.spots(2.2f, 50); }, &pub }, false);
    strip(k, r, 1, l.fine, { { 1, "Cards", wagers, &pub } });
    strip(k, r, 2, l.fine, { { 1, "Secretary", officeFor("club secretary", false, false), &l.office }, { 1.7f, "Dinner of the guild", [](const Den& e) {
        const Face t = e.at(.5f * e.w, .55f * e.d, e.w > e.d ? ToDoor : ToRight); const float a = .5f * std::max(e.w, e.d) - 1.9f;
        crate(e.k.part(t).of(K::Linen), t, -a, a, .74f, .755f, -.65f, .65f, kLinen, 0); crate(e.k.part(t).of(K::Linen), t, -a, a, .40f, .74f, -.65f, .65f, kLinen * .92f, 0); e.k.solid(t, -a, a, 0, .755f, -.6f, .6f);
        const int n = (int)(2 * a / .7f); spotsAround(e.k, t, a, .65f, n, true, Seat::Slat, kWalnut * 1.6f, FolkAct::SitEat, TowerUse::Lunch, "dining");
        for (int i = 0; i < n; ++i) for (float d : { -.42f, .42f }) { const float x = a * (2 * ((float)i + .5f) / (float)n - 1); plateAt(e.k.part(t).of(K::Plaster), t.at(x, .756f, d), .12f, i % 3 ? Vec3(.42f, .20f, .06f) : Vec3(.20f, .30f, .08f)); glassAt(e.k.part(t).of(K::Metal), t.at(x + .18f, .756f, d * .7f), .14f, Vec3(.34f, .04f, .05f)); }
        e.spots(2.0f, 75); }, &pub }, { 1, "Library", bookReviews, &l.rich }, { 1.2f, "Lectures", meeting(kWalnut * 1.6f, kInkGreen * 1.6f, true), &pub }, { 1, "Kitchen", testKitchen, &l.plain } });
    strip(k, r, 3, l.fine, { { 1, "Bedrooms", sleepers, &l.office }, { 1, "Cloaks", store(1), &l.plain } });
    inside(k, r, l.fine, { 1, "Cellar", store(3), &l.plain }, { 1, "Lockers", changing(kWalnut * 1.6f), &l.plain });
}
void vacantFloor(Storey& k, const PaperLooks& l, const Ring& r) {
    // Somebody ran a paper of his own from here for eleven weeks.
    RoomLook e_ = l.plain; e_.f.dress.wall = kInstitute * .7f; e_.f.ground = Ground::Boards; e_.f.fa = kOak * .55f; e_.f.fb = kOak * .4f; e_.f.grain = .14f;
    const Furnish left = [](const Den& e) {
        for (int i = 0; i < 3; ++i) proofPile(e.k, e.right(), std::min(e.d - 1.6f, 1.0f + .7f * (float)i), .5f, 3 + e.k.g.n(6));
        const Face f = e.at(.5f * e.w, .55f * e.d, ToDoor);
        desk(e.k.w, f, 1.4f, Desk::Steel, false); if (e.k.g.chance(.5f)) typewriter(e.k, turnedBack(f), 0, .765f, .4f);
        e.k.act(f, 0, .8f, TowerAct::Read, "Read the paper that failed", 400 + e.room, .9f);
        if (e.d > 6) { crates(e.k.w, e.farWall(), .8f, .5f, 2, 2, kCard, (uint32_t)e.room); e.k.spot(e.at(.3f * e.w, .3f * e.d, ToFar), 0, 0, FolkAct::Stand, TowerUse::Patrol, "night guard"); }
        e.dish(.5f * e.w, .5f * e.d, 70, kIron, .6f); };
    strip(k, r, 0, l.door, { bare(whole({ 1, "To let", left, &e_ })), bare(whole({ 2.4f, "To let", left, &e_, 2 })), bare(whole({ 1.2f, "To let", left, &e_ })) });
    strip(k, r, 1, l.door, { bare(whole({ 1, "To let", left, &e_ })) }); strip(k, r, 3, l.door, { bare(whole({ 1, "To let", left, &e_ })) });
    strip(k, r, 2, l.door, { bare(whole({ 1, "To let", left, &e_ })), bare(whole({ 1.4f, "To let", left, &e_ })), bare(whole({ 1, "To let", left, &e_ })) });
}
void plantFloor(Storey& k, const PaperLooks& l, const Ring& r) {
    const Furnish machines = plain(plantRoom);
    strip(k, r, 0, l.steel, { bare({ 1, "Boilers", machines, &l.works }), bare({ 1.6f, "Air for the presses", machines, &l.works }), bare({ 1.2f, "Pumps", machines, &l.works }), { 1, "Engineers", [](const Den& e) { canteen(e.k, e.room, e.way, false); }, &l.plain } });
    strip(k, r, 1, l.steel, { { 1, "Switchboard", plain(switchRoom), &l.works, 1, true } });
    strip(k, r, 2, l.steel, { bare({ 1, "Water", machines, &l.works }), bare({ 1.3f, "Compressors for the pipes", machines, &l.works }), { 1, "Stores", store(0), &l.works }, bare({ 1, "Fans", machines, &l.works }) });
    strip(k, r, 3, l.steel, { { 1, "Lift relays", plain(switchRoom), &l.works, 1, true } });
}

// ------------------------------------------------------------------ the top ---
void leaderFloor(Storey& k, const PaperLooks& l, const Ring& r) {
    const Furnish library = [](const Den& e) {
        const Face w = e.front(), f = e.farWall();
        for (float s : { -1.0f, 1.0f }) books(e.k.w.h, w, .5f * w.len + (s < 0 ? -5.8f : .5f), .5f * w.len + (s < 0 ? -.5f : 5.8f), 0, 7, .36f, .045f, kWalnut * 1.4f);
        books(e.k.w.h, e.left(), 4.4f, e.d - .5f, 0, 7, .36f, .045f, kWalnut * 1.4f); books(e.k.w.h, e.right(), .5f, e.d - 4.4f, 0, 7, .36f, .045f, kWalnut * 1.4f);
        // One table as long as an argument.
        const Face t = e.at(.5f * e.w, .52f * e.d, ToDoor);
        const float a = std::min(4.6f, .5f * e.w - 5);
        crate(e.k.part(t).of(K::Varnished), t, -a, a, .71f, .76f, -.8f, .8f, kWalnut * 1.7f, 0);
        for (float x : { -.8f, 0.0f, .8f }) crate(e.k.part(t).of(K::Varnished), t, x * a - .1f, x * a + .1f, 0, .71f, -.55f, .55f, kWalnut * 1.3f, kNoFoot);
        e.k.solid(t, -a, a, 0, .76f, -.8f, .8f);
        spotsAround(e.k, t, a, .8f, (int)(2 * a / .95f), true, Seat::Club, kInkGreen * 1.5f, FolkAct::SitTalk, TowerUse::Meet, "leader writer");
        for (int i = 0; i < 4; ++i) deskLamp(e.k.part(t), t.at(a * (-.75f + .5f * (float)i), .76f, 0), t.r, kBottle * 1.8f);
        e.k.act(turnedBack(t), 0, 1.65f, TowerAct::Write, "Say what the paper thinks", kStoryLeader, 1.0f);
        for (float x : { .16f, .84f }) { const Face g = e.at(x * e.w, e.d - 2.0f, ToDoor); roundTable(e.k.part(g), g.o, .40f, kWalnut * 1.8f, false); e.k.solid(g, -.3f, .3f, 0, .75f, -.3f, .3f); spotsAround(e.k, g, .40f, .40f, 1, false, Seat::Club, kLeather * 1.2f, x < .5f ? FolkAct::SitDrink : FolkAct::SitTable, TowerUse::Coffee, "playing chess");
            for (int i = 0; i < 16; ++i) crate(e.k.part(g).of(K::Varnished), g, -.16f + .08f * (float)(i % 4), -.08f + .08f * (float)(i % 4), .76f, .765f, -.16f + .08f * (float)(i / 4), -.08f + .08f * (float)(i / 4), (i + i / 4) & 1 ? kWalnut : kLinen * .8f, 0);
            for (int i = 0; i < 7; ++i) lathe(e.k.part(g).of(K::Wood), g.at(-.12f + .08f * (float)(i % 4), .765f, i < 4 ? -.12f : .12f), { { .018f, 0 }, { .008f, .02f }, { .010f, .045f }, { 0, .06f } }, i < 4 ? kLinen : kInk, 7); }
        Settler(e, 2);
        (void)f;
        for (float x : { .2f, .5f, .8f }) { const Vec3 c = e.k.t.inPlan(e.p(x * e.w, 0, .5f * e.d)); globe(e.k.w, c.x, e.k.box(e.room).y1, c.z, .18f, 95, .4f); } };
    frontHall(k, r, l.fine, { 1, "The library", library, &l.rich }, { 1, "Chief leader writer", officeFor("leader writer", true, false), &l.rich }, lined({ 1, "Quotations", bookReviews, &l.rich }), false);
    strip(k, r, 1, l.fine, { { 1, "Foreign affairs", officeFor("leader writer", true, false), &l.office } });
    strip(k, r, 2, l.fine, { { 1, "Finance", officeFor("leader writer", true, false), &l.office }, { 1, "The third leader", officeFor("leader writer", false, false), &l.office }, { 1.3f, "Conference", meeting(kWalnut * 1.6f, kLeather, false), &l.rich }, { 1, "Weather and morals", officeFor("leader writer", false, false), &l.office }, { 1, "The law", officeFor("lawyer", true, false), &l.office }, { 1, "Typists", [](const Den& e) {
        DeskField q; q.what = "typist"; q.screen = false; q.desk = Desk::Clerk; q.most = 6; e.desks(.8f, e.w - .8f, 1.9f, e.d - .6f, ToDoor, q); e.troughs(3, 75); }, &l.office } });
    strip(k, r, 3, l.fine, { { 1, "Waiting", waiting(kLeather * 1.4f, "Ask to be heard"), &l.office } });
    inside(k, r, l.fine, { 1, "Pantry", pantry(kWalnut * 1.5f), &l.plain }, { 1, "Old leaders", store(2), &l.plain });
}
void editorsRoom(const Den& e) {                                // the desk every reporter has stood before once
    const Face d = e.at(.62f * e.w, e.d - 2.6f, ToDoor), f = e.farWall(), w = e.front();
    e.rug(.62f * e.w - 3, .62f * e.w + 3, e.d - 5.8f, e.d - .8f, kInkGreen * 1.3f, kGold * .8f);
    workplace(e.k, d, Desk::Boss, false, "editor in chief", 11, 22, 2.4f);
    for (float x : { -.8f, .8f }) { const Face c = turnedBack(shifted(d, x, .95f)); chair(e.k.part(c), c, Seat::Club, kLeather); e.k.solid(c, -.38f, .38f, 0, .45f, -.38f, .38f); e.k.spot(c, 0, .05f, FolkAct::SitTalk, TowerUse::Wait, x < 0 ? "reporter" : "lawyer"); }
    e.k.act(turnedBack(d), .2f, 1.55f, TowerAct::Write, "Order tomorrow's front page", kStoryLeader + 20, .8f);
    e.k.act(d, 0, .8f, TowerAct::Knock, "Ask for a better story", 61, .7f);
    // At the other end the pages of the night lie on a slope, and a sofa for hard talk.
    const Face t = e.at(.22f * e.w, .55f * e.d, ToDoor);
    sofa(e.k.w, shifted(e.right(), .5f * e.d - 1.2f, .48f), 2.4f, kLeather * 1.3f);
    for (float x : { -.7f, .7f }) e.k.spot(shifted(e.right(), .5f * e.d - 1.2f, .48f), x, .1f, FolkAct::SitCrossed, TowerUse::Meet, "visitor");
    NyPart& q = e.k.part(t);
    crate(q.of(K::Varnished), t, -1.2f, 1.2f, .10f, .90f, -.40f, .40f, kWalnut * 1.5f, 0);
    const Vec3 up = normalize(kUp * .45f - t.n), out = normalize(kUp + t.n * .45f);
    block(q.of(K::Varnished), t.at(0, 1.06f, -.02f), t.r * 1.25f, up * .46f, out * .02f, kWalnut * 1.8f);
    for (int i = 0; i < 4; ++i) { const Face s{ t.at(-.9f + .6f * (float)i, 1.06f, -.02f) + out * .022f - up * .36f, t.r, out, 0 }; const Vec3 c = s.o + up * .36f; block(q.of(K::Plaster), c, t.r * .25f, up * .36f, out * .001f, kNewsprint); block(q.of(K::Plaster), c + up * .26f + out * .002f, t.r * .22f, up * .045f, out * .001f, kInk); block(q.of(K::Plaster), c + up * .02f + out * .002f, t.r * .22f, up * .14f, out * .001f, kSlate * (1.6f + .6f * (float)(i % 3))); block(q.of(K::Plaster), c - up * .22f + out * .002f, t.r * .22f, up * .07f, out * .001f, kNewsprint * .62f); }
    e.k.solid(t, -1.25f, 1.25f, 0, 1.1f, -.45f, .45f);
    at(e.k.spot(t, .4f, .85f, FolkAct::Counter, TowerUse::Meet, "night editor", true), 18, 24, 1.0f);
    for (int i = 0; i < 5; ++i) frontPage(e.k.part(shifted(w, .5f * w.len)).of(K::Plaster), w, .5f * w.len + 1.05f * ((float)i - 2), 1.05f, .8f, .03f, i == 0 ? "WAR IS OVER" : i == 1 ? "MAN ON THE MOON" : i == 2 ? "BRIDGE OPENS" : i == 3 ? "THE GREAT SNOW" : "LIGHTS OUT", (uint32_t)i + 900u);
    e.k.act(w, .5f * w.len, .85f, TowerAct::Read, "Read the great front pages", 44, 1.1f);
    if (e.w > 18) {                                                         // the round table: six people, one front page
        const Face m = e.at(.40f * e.w, .5f * e.d, ToDoor);
        roundTable(e.k.part(m), m.o, 1.0f, kWalnut * 1.6f, false);
        e.k.solid(m, -.8f, .8f, 0, .75f, -.8f, .8f);
        spotsAround(e.k, m, .95f, .95f, 2, true, Seat::Slat, kWalnut * 1.6f, FolkAct::SitTalk, TowerUse::Meet, "head of a desk");
        for (int i = 0; i < 4; ++i) papers(e.k.part(m).of(K::Plaster), m, -.45f + .3f * (float)i, .762f, i & 1 ? .4f : -.4f, 5, (uint32_t)(i + 60));
        e.dish(.40f * e.w, .5f * e.d, 90, kInkGreen, .9f);
        books(e.k.w.h, e.left(), 2.0f, e.d - 2.2f, 0, 7, .34f, .05f, kWalnut * 1.4f);
        sofa(e.k.w, shifted(f, .22f * e.w, .55f), 2.4f, kLeather * 1.3f);
        e.k.spot(shifted(f, .22f * e.w, .55f), .5f, .1f, FolkAct::SitPaper, TowerUse::Wait, "foreign correspondent");
        for (float x : { .30f, .92f }) shrub(e.k.w, f.at(x * e.w, 0, .5f), 1.6f, .36f, kBrass, kLeafCol);
    }
    terrestrial(e.k.w, shifted(f, .9f, .9f), .5f, .42f);
    e.k.solid(shifted(f, .9f, .9f), -.4f, .4f, 0, 1.4f, -.4f, .4f);
    e.spots(2.4f, 75);
}
void editorFloor(Storey& k, const PaperLooks& l, const Ring& r) {
    strip(k, r, 0, l.fine, { { 1, "Secretaries", [](const Den& e) { waitingRoom(e.k, e.room, e.way, kLeather * 1.4f, "Ask to see the editor", false); }, &l.rich }, { 2.4f, "The editor in chief", editorsRoom, &l.rich, 2 }, { 1.2f, "Conference", [](const Den& e) { meetingRoom(e.k, e.room, e.way, kWalnut * 1.6f, kInkGreen * 1.5f, false); }, &l.rich } });
    strip(k, r, 1, l.fine, { { 1, "Deputy editor", officeFor("deputy editor", true, false, 12, 23), &l.rich } });
    strip(k, r, 2, l.fine, { { 1, "Managing editor", officeFor("managing editor", true), &l.office }, { 1, "Lawyers", officeFor("lawyer", true, false), &l.office }, { 1.4f, "Private dining", [](const Den& e) {
        const Face t = e.at(.5f * e.w, .55f * e.d, ToDoor); cloche(e.k.w, t, 1.0f, kLinen, 8, kWalnut * 1.6f, true); for (int i = 0; i < 6; ++i) { const float a = TWO_PI * ((float)i + .5f) / 6.0f; const Vec3 n = t.r * std::sin(a) + t.n * std::cos(a); const Face s{ t.o + n * 1.3f, cross(n * -1.0f, kUp), n * -1.0f, 0 }; e.k.spot(s, 0, .0f, FolkAct::SitEat, TowerUse::Lunch, "guest of the editor").table = .75f; }
        painting(e.k.w.h, e.left(), .5f * e.d, 1.2f, 1.4f, .9f, Picture::Harbour, kGold); e.spots(2, 70); }, &l.rich }, { 1, "Diary", officeFor("diary secretary", false), &l.office }, { 1, "Accounts", officeFor("treasurer", true), &l.office } });
    strip(k, r, 3, l.fine, { { 1, "Museum", [](const Den& e) {                                  // the hand press it all began with
        const Face f = e.at(.5f * e.w, .55f * e.d, ToDoor); NyPart& q = e.k.part(f); Mesh &w = q.of(K::Wood), &m = q.of(K::Metal);
        crate(w, f, -.9f, .9f, 0, .12f, -.55f, .55f, kWalnut, kNoFoot);
        for (float x : { -.55f, .55f }) crate(w, f, x - .09f, x + .09f, .12f, 2.2f, -.12f, .12f, kOak * .9f, 0);
        crate(w, f, -.7f, .7f, 2.05f, 2.3f, -.14f, .14f, kOak * .9f, 0); crate(w, f, -.55f, .55f, 1.35f, 1.5f, -.12f, .12f, kOak * .8f, 0);
        rod(m, f.at(0, 1.18f, 0), f.at(0, 2.1f, 0), .06f, .06f, kIron * 3, 12); rod(m, f.at(0, 1.62f, 0), f.at(.45f, 1.62f, .75f), .022f, .018f, kIron * 3, 7);
        crate(w, f, -.40f, .40f, 1.08f, 1.18f, -.30f, .30f, kOak, 0); crate(w, f, -.45f, .45f, .74f, .86f, -.5f, 1.1f, kOak, 0); crate(m, f, -.36f, .36f, .86f, .89f, .4f, 1.0f, kZinc, 0); crate(q.of(K::Plaster), f, -.3f, .3f, .892f, .895f, .45f, .95f, kNewsprint, 0);
        for (float d : { -.4f, 1.0f }) crate(w, f, -.4f, .4f, .12f, .74f, d - .04f, d + .04f, kOak * .8f, 0);
        e.k.solid(f, -.9f, .9f, 0, 2.2f, -.55f, 1.12f); ropeLine(e.k.w, { f.at(-1.3f, 0, 1.45f), f.at(0, 0, 1.45f), f.at(1.3f, 0, 1.45f) }, kInkGreen * 1.6f);
        e.k.act(f, .3f, 2.05f, TowerAct::Read, "Look at the first press", 45, 1.0f); e.spots(2, 80); }, &l.rich } });
    inside(k, r, l.fine, { 1, "Pantry", pantry(kWalnut * 1.5f), &l.plain }, { 1, "Letters not answered", store(2), &l.plain });
}

// ---- C. A. Ledgerman at home, over it all
void drawingRoom(const Den& e) {
    const float c = .5f * e.w;
    e.rug(c - 4.2f, c + 4.2f, 3.0f, e.d - 2.0f, Vec3(.30f, .08f, .05f), kGold * .8f);
    // Two circles of company: round the fire on the door's side, round the view at the glass.
    const Face w = e.front();
    NyPart& q = e.k.part(shifted(w, .5f * w.len));
    Mesh& s = q.of(K::Stone);
    const float m = .5f * w.len;
    for (float x : { -.85f, .85f }) bar(s, w, m + x - .17f, m + x + .17f, 0, 1.1f, 0, .34f, kMarble, kNoFoot);
    bar(s, w, m - 1.15f, m + 1.15f, 1.1f, 1.22f, 0, .44f, kMarble * 1.05f, 0); bar(s, w, m - .68f, m + .68f, .78f, 1.1f, 0, .30f, kMarble * .92f, 0);
    panel(q.of(K::Plaster), w, m - .68f, m + .68f, 0, .78f, .02f, kInk); bar(s, w, m - 1.2f, m + 1.2f, 0, .05f, 0, .75f, kGranite, kNoFoot);
    for (int i = 0; i < 4; ++i) rod(q.of(K::Varnished), w.at(m - .4f + .05f * (float)i, .13f + .07f * (float)(i / 2), .16f + .06f * (float)(i % 2)), w.at(m + .38f - .04f * (float)i, .13f + .07f * (float)(i / 2), .14f + .08f * (float)(i % 2)), .045f, .04f, kWalnut, 7);
    for (int i = 0; i < 7; ++i) { const float x = m - .3f + .1f * (float)i; for (float v : { 1.0f, -1.0f }) tri(q.glow, w.n * v, w.at(x - .06f, .20f, .2f), w.at(x + .06f, .20f, .2f), w.at(x + .02f, .40f + .07f * (float)((i * 3) % 4), .2f), Vec3(1.0f, .42f, .10f)); }
    e.k.solid(w, m - 1.15f, m + 1.15f, 0, 1.2f, 0, .44f, Surface::Stone);
    e.lamp(c, .6f, 1.1f, 80, 8, Vec3(1.0f, .55f, .22f));
    painting(e.k.w.h, w, m, 1.45f, 1.5f, 1.1f, Picture::Portrait, kGold);
    e.k.act(w, m + .9f, .95f, TowerAct::Safe, "Look behind the old man's portrait", 3, .8f);
    for (float x : { -1.9f, 1.9f }) { const Face o = e.at(c + x, 2.9f, x < 0 ? ToRight : ToLeft); sofa(e.k.w, o, 2.1f, kInkGreen * 1.7f); for (float t : { -.5f, .5f }) e.k.spot(o, t, .1f, t < 0 ? FolkAct::SitTalk : FolkAct::SitDrink, TowerUse::Home, "guest of the owner"); }
    const Vec3 lt = e.k.t.inPlan(e.p(c, 0, 2.9f)); lowTable(e.k, lt.x, lt.z, .55f, .4f, kWalnut * 1.6f);
    const Face pn = e.at(c - .30f * e.w, e.d - 3.2f, ToFar);
    piano(e.k.w, pn, true);
    e.k.act(turnedBack(pn), 0, .95f, TowerAct::Piano, "Sit down at the grand piano", 2, .9f);
    const Face v = e.at(c + .30f * e.w, e.d - 1.3f, ToDoor);       // brass, on three legs, for watching other people's papers being read
    NyPart& t = e.k.part(v);
    for (int i = 0; i < 3; ++i) { const float a = TWO_PI * (float)i / 3.0f; beam(t.of(K::Varnished), v.at(0, 1.25f, 0), v.at(.42f * std::sin(a), 0, .42f * std::cos(a)), .02f, kWalnut * 1.6f); }
    rod(t.of(K::Bronze), v.at(0, 1.22f, .45f), v.at(0, 1.52f, -.55f), .04f, .06f, kBrass * 1.2f, 12);
    e.k.solid(v, -.25f, .25f, 0, 1.4f, -.3f, .3f, Surface::ThinMetal);
    e.k.act(v, 0, .85f, TowerAct::Telescope, "Look through the telescope", 1, .8f);
    for (float x : { -1.3f, 0.0f, 1.3f }) { const Face o = e.at(c + x, e.d - 2.3f, ToFar); chair(e.k.part(o), o, Seat::Club, Vec3(.42f, .30f, .14f)); e.k.solid(o, -.36f, .36f, 0, .45f, -.36f, .36f); if (x < .5f) e.k.spot(o, 0, .05f, x < 0 ? FolkAct::SitPaper : FolkAct::SitDrink, TowerUse::Home, x < 0 ? "the owner" : "guest of the owner"); }
    if (e.w > 22) for (float half : { -1.0f, 1.0f }) {                         // books at one end, a table for cards at the other
        const Face w2 = half < 0 ? e.left() : e.right();
        books(e.k.w.h, w2, 2.2f, w2.len - 2.2f, 0, 7, .34f, .05f, kWalnut * 1.6f);
        const Face t2 = e.at(c + half * .36f * e.w, 4.4f, ToDoor);
        roundTable(e.k.part(t2), t2.o, .6f, kWalnut * 1.6f, false);
        e.k.solid(t2, -.5f, .5f, 0, .75f, -.5f, .5f);
        spotsAround(e.k, t2, .6f, .6f, 1, true, Seat::Slat, kWalnut * 1.6f, half < 0 ? FolkAct::SitBook : FolkAct::SitTalk, TowerUse::Home, "guest of the owner");
        e.rug(c + half * .36f * e.w - 1.9f, c + half * .36f * e.w + 1.9f, 2.7f, 6.1f, kInkGreen * 1.5f, kGold * .8f);
        e.dish(c + half * .36f * e.w, 4.4f, 70, kInkGreen, .9f);
    }
    for (float x : { .7f, e.w - .7f }) { const Vec3 g = e.k.t.inPlan(e.p(x, 0, e.d - .8f)); palm(e.k.w.h, g.x, e.k.y, g.z, 2.0f, kGold * .8f); }
    for (float x : { -.27f, .27f }) pendant(e.k.w.h, e.k.w.h.at(e.k.t.inPlan(e.p(c + x * e.w, 0, .55f * e.d)).x, e.k.box(e.room).y1, e.k.t.inPlan(e.p(c, 0, .55f * e.d)).z), .55f, .45f, Light::Tiers, 120);
    e.spots(3.4f, 55);
}
void bedroom(const Den& e) {
    const bool side = e.sun == across(e.way);
    const Face b = side ? e.left() : e.farWall();
    const float x = side ? std::min(b.len - 1.4f, .5f * b.len + .6f) : .5f * b.len;
    const Face h = shifted(b, x);
    bed(e.k.w, h, Bed::Hotel, Vec3(.24f, .06f, .05f));
    for (float s : { -1.12f, 1.12f }) { if (x + s < .4f || x + s > b.len - .3f) continue; bar(e.k.part(h).of(K::Varnished), h, s - .22f, s + .22f, 0, .55f, .04f, .44f, kWalnut * 1.6f, kNoFoot); deskLamp(e.k.part(h), h.at(s, .55f, .22f), h.r, kGold * .8f); e.k.solid(h, s - .22f, s + .22f, 0, .55f, 0, .44f); }
    TowerSpot& p = e.k.spot(h, -1.12f, 1.2f, FolkAct::Sit, TowerUse::Bed, e.w * e.d > 60 ? "the owner" : "guest of the owner"); p.from = 23; p.to = 7;
    e.k.act(h, 1.15f, 1.3f, TowerAct::Bed, "Sleep in a bed that is not yours", 1, .8f);
    const Face o = side ? e.right() : e.left();
    if (o.len > 3.6f) { const float a = side ? .5f : 1.5f, c = std::min(a + 2.4f, o.len - (side ? 1.4f : .4f)); buffet(e.k.w, shifted(o, 0, .55f), a, c, .82f, .5f, K::Varnished, kWalnut * 1.7f, kWalnut * 1.3f, 4); mirrorOn(e.k.w, o, .5f * (a + c) - .5f, .5f * (a + c) + .5f, .95f, 2.0f, kGold); }
    e.rug(.25f * e.w, .8f * e.w, .3f * e.d, .75f * e.d, Vec3(.14f, .16f, .20f), kGold * .7f);
    e.spots(2.6f, 50);
}
void bathOf(const Den& e) { bathroom(e.k, e.room, e.way, kMarble); }
void ownerFloor(Storey& k, const PaperLooks& l, const Ring& r) {
    RoomLook wet = l.tiled; wet.zone = TowerZone::Private; wet.f.dress.wall = kMarble; wet.f.dress.skin = K::Marble;
    const Furnish study = [](const Den& e) {
        books(e.k.w.h, e.left(), 1.4f, e.d - .3f, 0, 7, .36f, .045f, kWalnut * 1.4f);
        const Face d = e.at(.6f * e.w, e.d - 2.5f, ToDoor); workplace(e.k, d, Desk::Boss, false, "the owner", 9, 12, 2.2f);
        const Face o = e.right(); teleprinter(e.k, o, .8f); frontPage(e.k.part(shifted(o, 2.4f)).of(K::Plaster), o, 2.4f, .95f, .8f, .02f, "NUMBER ONE", 1); e.k.act(o, 2.4f, .8f, TowerAct::Read, "Read the first number", 46, .8f); e.spots(2.3f, 65); };
    const Furnish dining = [](const Den& e) {
        const bool lx = e.w > e.d; const Face t = e.at(.5f * e.w, .54f * e.d, lx ? ToDoor : ToRight); const float a = clampf(.5f * (lx ? e.w : e.d) - 1.7f, .9f, 2.2f);
        crate(e.k.part(t).of(K::Varnished), t, -a, a, .71f, .76f, -.55f, .55f, kWalnut * 1.9f, 0); for (float x : { -.6f * a, .6f * a }) lathe(e.k.part(t).of(K::Varnished), t.at(x, 0, 0), { { .3f, 0 }, { .1f, .1f }, { .08f, .5f }, { .16f, .71f } }, kWalnut * 1.5f, 10); e.k.solid(t, -a, a, 0, .76f, -.5f, .5f);
        spotsAround(e.k, t, a, .55f, std::max(2, (int)(2 * a / .75f)), true, Seat::Slat, kWalnut * 1.8f, FolkAct::SitEat, TowerUse::Home, "guest of the owner");
        for (float x : { -.4f, .4f }) { lathe(e.k.part(t).of(K::GoldLeaf), t.at(x * a, .76f, 0), { { .06f, 0 }, { .015f, .03f }, { .015f, .26f }, { .03f, .28f } }, kGold, 8); ball(e.k.part(t).glow, t.at(x * a, 1.10f, 0), Vec3(.012f, .03f, .012f), kWarm, 4, 6); }
        painting(e.k.w.h, e.left(), .5f * e.d + .2f, 1.2f, 1.4f, .9f, Picture::Fields, kGold);
        const Vec3 g = e.k.t.inPlan(t.o); pendant(e.k.w.h, e.k.w.h.at(g.x, e.k.box(e.room).y1, g.z), .75f, .40f, Light::Tiers, 120); };
    const Furnish gallery = [](const Den& e) {
        for (const Face& s : { e.left(), e.right() }) for (int i = 0; i < (int)((s.len - 1.6f) / 1.7f); ++i) painting(e.k.w.h, s, 1.7f + 1.7f * (float)i > s.len - .7f ? s.len - .8f : 1.7f + 1.7f * (float)i, 1.05f, 1.2f, 1.1f, (Picture)e.k.g.n(7), kGold);
        const Face c = e.at(.5f * e.w, .55f * e.d, ToRight); bench(e.k.w, c, -.9f, .9f, kWalnut * 1.6f, false); e.k.spot(c, 0, .3f, FolkAct::Sit, TowerUse::Gaze, "guest of the owner"); e.k.act(e.left(), 1.7f, .9f, TowerAct::Read, "Guess which one is the copy", 47, 1.0f); e.spots(2.0f, 70); };
    strip(k, r, 0, l.fine, { home(lined({ 1, "Study", study, &l.rich, 1, true })), edges({ 2.6f, "Drawing room", drawingRoom, &l.home, 2 }), home(lined({ 1, "Dining room", dining, &l.home })) });
    strip(k, r, 1, l.fine, { edges({ 1, "Kitchen", testKitchen, &l.home }) });
    strip(k, r, 2, l.fine, { home(lined({ 1.3f, "The owner's bedroom", bedroom, &l.home, 1, true })), home(bare({ .6f, "Bath", bathOf, &wet })), home({ 1, "Dressing room", fashion, &l.home }), home({ 1, "Guest room", bedroom, &l.home }), home(bare({ .6f, "Guest bath", bathOf, &wet })), whole({ 1, "Winter garden", [](const Den& e) {
        for (int i = 0; i < 9; ++i) { const float x = i < 5 ? .7f + (e.w - 1.4f) * (float)i / 4.0f : i & 1 ? .6f : e.w - .6f, z = i < 5 ? e.d - .7f : e.d - 1.7f - 1.1f * (float)((i - 5) / 2); if (z < 1.6f) continue; const Vec3 g = e.k.t.inPlan(e.p(x, 0, z)); if (i % 3 == 0) palm(e.k.w.h, g.x, e.k.y, g.z, 2.1f, kCopper); else shrub(e.k.w, e.p(x, 0, z), 1.2f + .1f * (float)(i % 4), .32f, kCopper, kLeafCol); }
        e.k.act(e.at(.7f, e.d - .7f, ToDoor), .3f, 1.0f, TowerAct::Water, "Water the owner's oranges", 1, 1.0f); const Face c = e.at(.5f * e.w, .5f * e.d, ToDoor); chair(e.k.part(c), c, Seat::Club, kLinen * .8f); e.k.solid(c, -.36f, .36f, 0, .45f, -.36f, .36f); e.k.spot(c, 0, .05f, FolkAct::SitBook, TowerUse::Home, "the owner's sister"); e.spots(2.2f, 70); }, &l.home }) });
    strip(k, r, 3, l.fine, { { 1, "Pictures", gallery, &l.home } });
    inside(k, r, l.fine, { 1, "Servants", changing(kWalnut * 1.6f), &l.plain }, { 1, "Wine", store(3), &l.plain });
}

// ------------------------------------------------------------ the way in ---
void groundOf(Storey& k) {
    const PaperLooks l = looks(k);
    GroundLook g;
    g.lobby = look(kInkGreen * 1.9f, Ground::Checks, kMarble * .85f, kInkGreen * 1.2f, TowerZone::Public);
    g.lobby.f.dress.skin = K::Stone; g.lobby.f.dress.dado = 1.3f; g.lobby.f.dress.dadoSkin = K::Stone; g.lobby.f.dress.dadoCol = kBlack * 1.8f; g.lobby.f.grain = .8f; g.lobby.f.dress.crown = .26f; g.lobby.f.dress.crownOut = .2f; g.lobby.f.dress.trim = kGold; g.lobby.ambient = .34f; g.lobby.muffle = .5f;
    g.hall = l.plain; g.hall.zone = TowerZone::Staff; g.back = l.plain;
    g.left = "Small ads"; g.right = "The Late Edition";
    g.leftLook = l.office; g.leftLook.zone = TowerZone::Public;
    g.rightLook = l.news; g.rightLook.zone = TowerZone::Public; g.rightLook.f.ground = Ground::Checks; g.rightLook.f.fa = Vec3(.52f, .50f, .42f); g.rightLook.f.fb = kInkGreen; g.rightLook.f.grain = .4f;
    g.metal = kGold * .9f; g.art = true;
    const GroundPlan p = groundFloor(k, g, { "Guards", "Mail room", "Paper boys", "Switchboard" });
    Storey::Services s = washrooms(k, l.tiled, l.lobby, l.stair);
    s.look.zone = TowerZone::Public; s.metal = kGold * .9f; s.art = true;
    k.core(s);
    const Box3 b = k.box(p.lobby);
    // The world, two metres across, in a well of black glass; where the wind blows is on the wall behind.
    const float gu = k.cu, gv = b.v0 + 6.6f;
    const Face c = k.at(gu, gv, kToFront);
    NyPart& q = k.part(c);
    lathe(q.of(K::Stone), c.o, { { 1.55f, 0 }, { 1.55f, .34f }, { 1.45f, .42f }, { 1.25f, .42f }, { 1.20f, .30f }, { 0, .30f } }, kBlack * 1.6f, 28);
    lathe(q.of(K::GoldLeaf), c.at(0, .42f, 0), { { 1.47f, 0 }, { 1.50f, .02f }, { 1.38f, .04f } }, kGold, 28);
    terrestrial(k.w, c, .30f, .98f);
    k.lamp(gu - 1.0f, .55f, gv, 45, 5); k.lamp(gu + 1.0f, .55f, gv, 45, 5);
    k.w.s.out.solid(c.o + kUp * .9f, Vec3(1.15f, .9f, 1.15f), Surface::Metal);
    for (float e : { -1.0f, 1.0f }) { k.w.s.out.solid(c.o + c.r * (e * 1.3f) + kUp * .21f, Vec3(.25f, .21f, .25f)); k.w.s.out.solid(c.o + c.n * (e * 1.3f) + kUp * .21f, Vec3(.25f, .21f, .25f)); }
    k.act(c, 0, 2.0f, TowerAct::Read, "Turn the world", 48, 1.1f);
    k.spot(c, -1.5f, 1.6f, FolkAct::Gaze, TowerUse::Gaze, "visitor", true); k.spot(turnedBack(c), .6f, 2.0f, FolkAct::Photo, TowerUse::Gaze, "visitor", true);
    const Face back = k.wall(p.lobby, 2), side = k.wall(p.lobby, 3), other = k.wall(p.lobby, 1);
    guardDesk(k, k.at(k.cu + 7.2f, k.core0 - 3.2f, kToFront), 3.0f, kWalnut * 1.4f, kBlack * 1.6f);
    directory(k, back, k.x(p.lobby, 2, k.cu - 4.95f), kGold * .9f);
    turnstiles(k, k.cu - 4.6f, k.cu - .2f, k.core0 - 1.6f, kGold * .8f);
    worldClocks(k, other, .5f * other.len + 1.4f, 2.75f);
    // The first page of every tenth year, and the motto in gold where nobody can miss it.
    for (int i = 0; i < 5; ++i) { static const char* const h[5] = { "GAS LAMPS LIT", "THE SEA IN OUR STREETS", "PEACE", "THE TOWER STANDS", "ALL TRAINS RUN" }; const float x = k.x(p.lobby, 3, b.v0 + 7.0f) + 1.35f * (float)i; if (x > side.len - .6f) break; bar(k.part(shifted(side, x)).of(K::Metal), side, x - .52f, x + .52f, .98f, 2.42f, 0, .03f, kGold, 0); frontPage(k.part(shifted(side, x)).of(K::Plaster), side, x, 1.03f, .94f, .034f, h[i], (uint32_t)i * 7u + 3u); }
    k.act(side, k.x(p.lobby, 3, b.v0 + 9.6f), .95f, TowerAct::Read, "Read the pages on the wall", 49, 1.3f);
    named(k.part(shifted(back, .5f * back.len)).of(K::GoldLeaf), back, k.x(p.lobby, 2, k.cu + 5.2f), 2.95f, .30f, 6.6f, "SAY WHAT YOU SAW", .02f, kGold * 1.3f);
    coffers(k.w.h, k.w.h.form(.5f * (b.u0 + b.u1), .5f * (b.v0 + b.v1)), b, b.y1 - .16f, 7, 4, .20f, .14f, kInkGreen * 2.6f, kGold * .8f, true);
    for (float u : { -8.5f, 8.5f }) pendant(k.w.h, k.w.h.at(k.cu + u, b.y1 - .05f, b.v0 + .5f * (b.v1 - b.v0)), .6f, .42f, Light::Lantern, 210);
    pendant(k.w.h, k.w.h.at(k.cu, b.y1 - .05f, b.v0 + 11.6f), .5f, .40f, Light::Lantern, 170);
    for (float u : { -5.4f, 5.4f }) { const Face e = k.at(k.cu + u, b.v0 + 4.6f, kToFront); bench(k.w, shifted(e, 0, -.25f), -.9f, .9f, kWalnut, false); k.spot(e, .3f, .05f, FolkAct::SitPaper, TowerUse::Wait, "visitor"); }
    if (p.left >= 0) {                                          // small ads over the counter, a slope along the wall to write them on
        const Den e(k, p.left, 1, 0);
        const Face f = e.farWall();
        const float len = std::min(f.len - 6.0f, 12.0f), x0 = 3.0f;
        guichet(k.w, shifted(f, 0, 2.2f), x0, x0 + len, 6, kWalnut * 1.5f, kGold, kBlack * 1.6f, 2.3f);
        for (int i = 0; i < 6; ++i) { const float x = x0 + len * ((float)i + .5f) / 6.0f; if (i % 3 != 2) at(k.spot(f, x, 1.15f, i & 1 ? FolkAct::Till : FolkAct::Counter, TowerUse::Work, "small ads clerk"), 8, 19, 1.08f); if (i & 1) k.spot(shifted(f, 0, 2.2f), x, .75f, FolkAct::Wait, TowerUse::Wait, "customer", true); }
        k.act(shifted(f, 0, 2.2f), x0 + .42f * len, .8f, TowerAct::Write, "Put in a small advertisement", kStoryAd, 1.0f);
        cabinets(k.w, f, x0 + .3f, (int)(len / .47f) - 2, kInkGreen * 2);
        for (int i = 0; i < 3; ++i) {
            const Face t = e.at(4.6f + 5.4f * (float)i, .36f * e.d, ToDoor);
            crate(k.part(t).of(K::Varnished), t, -1.3f, 1.3f, 1.0f, 1.04f, -.3f, .3f, kWalnut * 1.7f, 0); for (float x : { -1.1f, 1.1f }) crate(k.part(t).of(K::Varnished), t, x - .05f, x + .05f, 0, 1.0f, -.22f, .22f, kWalnut * 1.3f, kNoFoot);
            papers(k.part(t).of(K::Plaster), t, -.5f, 1.04f, 0, 4, (uint32_t)i + 80u); deskLamp(k.part(t), t.at(.4f, 1.04f, 0), t.r, kBottle * 1.7f); k.solid(t, -1.3f, 1.3f, 0, 1.04f, -.3f, .3f);
            k.spot(t, -.4f, .72f, FolkAct::Counter, TowerUse::Wait, "customer", true).table = 1.04f;
        }
        signOver(k.w, f, x0 + .5f * len, 2.75f, .22f, "TEN WORDS A DOLLAR", kInkGreen, kGold * 1.4f);
        k.spots(p.left, 2.8f, 95);
        Settler(e, 2);
    }
    if (p.right >= 0) {                                         // a counter where the night shift has breakfast at six in the evening
        const Den e(k, p.right, 3, 0);
        const Face f = e.farWall();
        BarLook o; o.stools = 10; o.taps = 0; o.body = kInkGreen * 1.6f; o.top = kMarble * .7f; o.seat = kRed;
        const float x0 = f.len - 14.0f;
        barCounter(k.w, shifted(f, 0, 2.1f), std::max(1.2f, x0), f.len - 2.6f, o, "at the counter");
        for (float t : { .3f, .7f }) at(k.spot(f, lerpf(std::max(1.2f, x0), f.len - 2.6f, t), .95f, FolkAct::Cook, TowerUse::Work, "counterman"), t < .5f ? 5.0f : 14.0f, t < .5f ? 14.0f : 1.0f, 1.08f);
        k.act(shifted(f, 0, 2.1f), .5f * f.len, 1.0f, TowerAct::Vend, "Order eggs and coffee", 5, 1.4f);
        const int along_ = std::max(2, (int)((e.w - 5.0f) / 3.2f));
        for (int i = 0; i < 24; ++i) {
            const float z = 3.4f + 3.0f * (float)(i / along_);
            const Face t = e.at(3.8f + 3.2f * (float)(i % along_), z, ToDoor);
            if (z > e.d - 5.0f && i >= along_) break;
            roundTable(k.part(t), t.o, .42f, kPaper, false); k.solid(t, -.34f, .34f, 0, .75f, -.34f, .34f);
            spotsAround(k, t, .42f, .42f, 1, i & 1, Seat::Slat, kInkGreen * 1.8f, i % 3 ? FolkAct::SitEat : FolkAct::SitDrink, TowerUse::Lunch, "at breakfast");
        }
        k.spots(p.right, 2.8f, 95);
        Settler(e, 1);
    }
    newsstand(k, other, .8f, 3.8f);
    guardRoom(k, p.back[0], 0); mailRoom(k, p.back[1], 0); lockerRoom(k, p.back[2], 0, kRed * .7f); switchRoom(k, p.back[3], 0);
    if (p.dock >= 0) loadingDock(k, p.dock);
}

void floorOf(Storey& k) {
    const PaperLooks l = looks(k);
    const Ring r = ringed(k, l.hall, "Corridor");
    Storey::Services s = washrooms(k, l.tiled, l.lobby, l.stair);
    s.metal = kBrass * 1.2f; s.art = true;
    k.core(s);
    switch (k.plan.use) {
    case Presses:     pressFloor(k, l, r); break;
    case Composing:   composingFloor(k, l, r); break;
    case Canteen:     canteenFloor(k, l, r); break;
    case SmallAds:    adFloor(k, l, r); break;
    case CityRoom:    cityFloor(k, l, r); break;
    case Features:    featuresFloor(k, l, r); break;
    case Sport:       sportFloor(k, l, r); break;
    case Pictures:    pictureFloor(k, l, r); break;
    case Art:         artFloor(k, l, r); break;
    case Morgue:      morgueFloor(k, l, r); break;
    case Letters:     lettersFloor(k, l, r); break;
    case Circulation: circulationFloor(k, l, r); break;
    case Plant:       plantFloor(k, l, r); break;
    case PressClub:   clubFloor(k, l, r); break;
    case Magazine:    magazineFloor(k, l, r); break;
    case School:      schoolFloor(k, l, r); break;
    case Vacant:      vacantFloor(k, l, r); break;
    case Leaders:     leaderFloor(k, l, r); break;
    case Editor:      editorFloor(k, l, r); break;
    case Owner:       ownerFloor(k, l, r); break;
    default:          agencyFloor(k, l, r); break;
    }
    HallLook h;
    h.pictures = k.plan.use >= Leaders; h.notice = !h.pictures;
    dressHalls(k, r, h);
}
}

const KindRule kNewspaper = { plansOf, groundOf, floorOf };

} } // namespace pm::nytower
