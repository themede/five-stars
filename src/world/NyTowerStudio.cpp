// NyTowerStudio.cpp - Beacon Studios: television made at the foot of the tower, with an
// audience brought in from the street, and everything it takes to make it on the floors
// above: scenery, clothes, writers, somebody to sell it. What is only heard is in
// NyTowerRecords.cpp.
#include "NyTowerStudio.h"
#include <cstdio>

namespace pm { namespace nytower {
using namespace nymesh;

namespace {
enum Use { TalkShow = 1, KitchenShow, QuizShow, NewsShow, Scenery, Wardrobe, Commissary, TapeStore, Radio, Writers, Rehearsal, Plant, RecordsA, RecordsB, Label, Agents, Publishers, Voices, Sales, Vacant, Executives, Chairman };

const char* const kShows[] = { "THE LATE LAMP", "WHAT IS COOKING", "TEN DOORS", "THE SIX O CLOCK", "MRS PLUM DECIDES", "HARBOUR PATROL", "THE LODGERS", "DOCTOR AT NIGHT", "SUNDAY BAND STAND", "THE CASE OF THE WEEK" };
const char* const kAgents[] = { "HARRIET BLOOM  TALENT", "COMEDIANS UNITED", "STARLING AND FROST", "ANIMALS FOR FILM", "TWINS AND TRIPLETS", "THE CROWD COMPANY", "OLD FACES INC", "MAGICIANS GUILD", "PETIT  BALLROOM", "STUNTS BY ROLLO", "LULLABY JINGLES", "THE LAUGH LIBRARY" };
const char* const kMusic[] = { "TIN LANE MUSIC", "BLUE STOOP SONGS", "ELEVEN BAR MUSIC", "PARLOR PIANO CO", "THE HUMMABLE TUNE", "MARCHES AND WALTZES", "SECOND VERSE LTD", "UPTOWN ORGAN BOOKS" };

void plansOf(const TowerAt&, std::vector<TowerStoreyPlan>& all) {
    const int last = (int)all.size() - 2;
    static const struct { int use; const char* name; TowerZone zone; } house[] = {
        { TalkShow, "STUDIO ONE  THE LATE LAMP", TowerZone::Visitors }, { KitchenShow, "STUDIO TWO  WHAT IS COOKING", TowerZone::Visitors }, { QuizShow, "STUDIO THREE  TEN DOORS", TowerZone::Visitors }, { NewsShow, "NEWS  STUDIO FOUR", TowerZone::Staff },
        { Scenery, "SCENERY DOCK  PROPS", TowerZone::Staff }, { Wardrobe, "WARDROBE  MAKE UP", TowerZone::Staff }, { Commissary, "THE COMMISSARY", TowerZone::Visitors }, { TapeStore, "MASTER CONTROL  TAPES", TowerZone::Staff }, { Radio, "RADIO BEACON", TowerZone::Visitors },
        { Writers, "WRITERS  QUIET PLEASE", TowerZone::Staff }, { Rehearsal, "REHEARSAL ROOMS", TowerZone::Visitors }, { Plant, "PLANT  NO ENTRY", TowerZone::Staff }, { RecordsB, "BEACON RECORDS  B AND C", TowerZone::Visitors }, { RecordsA, "BEACON RECORDS  STUDIO A", TowerZone::Visitors }, { Label, "BEACON RECORDS  THE LABEL", TowerZone::Visitors } };
    const int own = (int)(sizeof house / sizeof house[0]);
    for (int i = 1; i <= last; ++i) {
        TowerStoreyPlan& p = all[(size_t)i];
        const char* t = "THEATRICAL AGENTS";
        p.use = Agents; p.zone = TowerZone::Visitors;
        if (i <= own) { p.use = house[i - 1].use; t = house[i - 1].name; p.zone = house[i - 1].zone; }
        else if (i == last) { p.use = Chairman; t = "THE CHAIRMAN"; p.zone = TowerZone::Private; }
        else if (i == last - 1) { p.use = Executives; t = "BEACON  EXECUTIVES"; p.zone = TowerZone::Private; }
        else if (i == last - 2) { p.use = Sales; t = "AIR TIME SALES"; }
        else if (i == own + 2) { p.use = Voices; t = "ORSOVA SCHOOL OF VOICE"; }
        else if (i == own + 5) { p.use = Vacant; t = "TO LET"; }
        else if (i % 3 == 1) { p.use = Publishers; t = "MUSIC PUBLISHERS"; }
        std::snprintf(p.tenant, sizeof p.tenant, "%s", t);
    }
}

StudioLooks looks(const Storey& k) {
    StudioLooks l;
    const Vec3 paint = lerp(Vec3(.60f, .55f, .46f), Vec3(.46f, .52f, .54f), (float)(k.n % 4) / 3.0f);
    l.hall = look(paint, Ground::Tiles, Vec3(.20f, .24f, .28f), Vec3(.16f, .19f, .23f), k.plan.zone);
    l.hall.f.grain = .6f; l.hall.f.dress.dado = 1.0f; l.hall.f.dress.dadoCol = kBeaconBlue * 2.2f;
    l.lobby = l.hall; l.lobby.f.dress.dado = 0; l.lobby.f.dress.wall = kBeacon * .85f;
    l.stair = look(kInstitute, Ground::Plain, kSlate, kSlate); l.stair.f.dress.dadoCol = kBeaconBlue * 2.4f;
    l.tiled = look(kTileWhite * .92f, Ground::Checks, kTileWhite * .8f, kBeacon * .8f); l.tiled.f.grain = .2f; l.tiled.f.dress.dadoCol = kBeacon;
    l.stage = look(Vec3(.075f, .077f, .088f), Ground::Plain, Vec3(.10f, .10f, .11f), kStageBlack); l.stage.f.ceiling = kStageBlack; l.stage.ambient = .09f; l.stage.muffle = .85f; l.stage.blind = Blind::Drapes; l.stage.cloth = kStageBlack; l.stage.frame = kStageBlack;
    l.booth = look(Vec3(.22f, .20f, .19f), Ground::Carpet, Vec3(.15f, .12f, .11f), kStageBlack); l.booth.f.ceiling = Vec3(.30f, .29f, .28f); l.booth.ambient = .14f; l.booth.muffle = .9f; l.booth.blind = Blind::Drapes; l.booth.cloth = kBeaconBlue * 1.6f; l.booth.frame = kWalnut;
    l.live = look(Vec3(.50f, .42f, .32f), Ground::Boards, kOak * 1.25f, kOak * .95f); l.live.f.grain = .12f; l.live.muffle = .8f; l.live.blind = Blind::Drapes; l.live.cloth = kBeacon * .7f; l.live.frame = kWalnut * 1.4f;
    l.work = look(paint * 1.05f, Ground::Tiles, Vec3(.32f, .31f, .28f), Vec3(.27f, .26f, .24f)); l.work.f.grain = .4f; l.work.blind = Blind::Venetian; l.work.cloth = kLinen * .8f; l.work.frame = kSlate * 1.5f;
    l.office = look(paint, Ground::Carpet, kBeaconBlue * 2.0f, kBeacon); l.office.f.dress.dado = .9f; l.office.f.dress.dadoCol = kOak * .9f; l.office.blind = Blind::Venetian; l.office.cloth = kLinen * .8f; l.office.frame = kSlate * 1.5f;
    l.plain = look(kInstitute * .92f, Ground::Plain, kConcrete * .85f, kConcrete); l.plain.blind = Blind::Paper; l.plain.frame = kSlate * 1.5f;
    l.rich = look(Vec3(.40f, .31f, .22f), Ground::Carpet, Vec3(.30f, .26f, .20f), kGold, TowerZone::Private); l.rich.f.dress.dado = 1.0f; l.rich.f.dress.dadoCol = kWalnut * 1.7f; l.rich.f.dress.crown = .16f; l.rich.f.dress.crownOut = .12f; l.rich.blind = Blind::Drapes; l.rich.cloth = Vec3(.46f, .36f, .22f); l.rich.frame = kBronze;
    l.green = look(Vec3(.22f, .32f, .25f), Ground::Carpet, Vec3(.13f, .20f, .16f), kBeacon); l.green.blind = Blind::Drapes; l.green.cloth = kBeacon * .7f; l.green.frame = kWalnut * 1.4f;
    l.door.look = TowerDoorLook::Glazed; l.door.casing = kSlate * 1.4f;
    l.heavy.look = TowerDoorLook::Steel; l.heavy.casing = kBeaconBlue * 2.2f;
    l.fine.casing = kWalnut * 1.5f;
    return l;
}
Furnish officeFor(const char* what, bool boss, bool screen = true, float from = 10, float to = 18.5f) {
    OfficeLook o;
    o.desk = boss ? Desk::Boss : Desk::Clerk; o.rug = o.sofa = boss; o.books = !boss; o.screen = screen; o.what = what; o.from = from; o.to = to; o.cloth = kBeacon * .6f;
    return office(o);
}

// ---------------------------------------------------- what stands in a studio ---
// A camera on its column, the ring one steers it by, a man behind it. It looks along the face.
void pedestal(const Den& e, const Face& f, bool live, int id) {
    NyPart& q = e.k.part(f);
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    for (int i = 0; i < 3; ++i) {
        const float a = TWO_PI * (float)i / 3.0f;
        const Vec3 o = f.at(.42f * std::sin(a), .09f, .42f * std::cos(a));
        beam(m, f.at(0, .16f, 0), o, .045f, kSlate * 1.8f);
        rod(p, o - f.r * .03f - kUp * .03f, o + f.r * .03f - kUp * .03f, .06f, .06f, kStageBlack * 1.5f, 9);
    }
    lathe(m, f.at(0, .12f, 0), { { .20f, 0 }, { .18f, .08f }, { .11f, .14f }, { .10f, .70f }, { .07f, .72f }, { .06f, 1.06f } }, kSteel, 14);
    for (int i = 0; i < 16; ++i) {
        const float a = TWO_PI * (float)i / 16.0f, b = TWO_PI * (float)(i + 1) / 16.0f;
        beam(m, f.at(.30f * std::sin(a), .92f, .30f * std::cos(a)), f.at(.30f * std::sin(b), .92f, .30f * std::cos(b)), .014f, kChrome);
        if (i % 4 == 0) beam(m, f.at(0, .92f, 0), f.at(.30f * std::sin(a), .92f, .30f * std::cos(a)), .010f, kChrome);
    }
    crate(m, f, -.15f, .15f, 1.20f, 1.56f, -.34f, .30f, kLinen * .55f, 0);
    crate(m, f, -.16f, .16f, 1.27f, 1.33f, -.345f, .305f, kBeacon, 0);
    rod(m, f.at(0, 1.39f, .30f), f.at(0, 1.39f, .50f), .085f, .10f, kStageBlack * 2, 14);
    rod(p, f.at(0, 1.39f, .501f), f.at(0, 1.39f, .505f), .085f, .085f, Vec3(.05f, .07f, .12f), 14);
    crate(m, f, -.13f, .13f, 1.56f, 1.72f, -.36f, -.10f, kStageBlack * 2, 0);
    panel(q.glow, turnedBack(f), -.10f, .10f, 1.585f, 1.70f, .362f, Vec3(.20f, .28f, .32f));
    crate(q.glow, f, -.03f, .03f, 1.72f, 1.76f, .0f, .06f, live ? kNeonRed : kRed * .3f, 0);
    char t[4]; std::snprintf(t, sizeof t, "%d", id);
    for (float s : { 1.0f, -1.0f }) written(p, Face{ f.at(s * .151f, 0, 0), f.n * -s, f.r * s, 0 }, 0, 1.41f, .10f, .2f, t, .002f, kStageBlack);
    for (float s : { -.17f, .17f }) beam(m, f.at(s, 1.26f, -.30f), f.at(s * 1.4f, 1.10f, -.62f), .012f, kChrome);
    e.k.solid(f, -.30f, .30f, 0, 1.7f, -.34f, .34f, Surface::Metal);
    at(e.k.spot(f, 0, -.72f, FolkAct::Counter, TowerUse::Work, "camera operator"), 9, 23, 1.1f);
}
// Pipes under a black ceiling with lamps hung from them, each turned to a place on the set.
void lightGrid(const Den& e, float x0, float x1, float z0, float z1, const Vec3& toward, int lamps) {
    const float y = 2.90f;
    for (int i = 0; i < 4; ++i) {
        const float z = lerpf(z0, z1, (float)i / 3.0f);
        for (float x = x0; x < x1 - .1f; x += 5.0f) {
            const float b = std::min(x1, x + 5.0f);
            rod(e.k.part(e.at(.5f * (x + b), z, ToDoor)).of(K::Metal), e.p(x, y, z), e.p(b, y, z), .025f, .025f, kSlate * 1.6f, 6);
        }
    }
    for (int i = 0; i < 5; ++i) { const float x = lerpf(x0, x1, ((float)i + .5f) / 5.0f); rod(e.k.part(e.at(x, .5f * (z0 + z1), ToDoor)).of(K::Metal), e.p(x, y + .05f, z0), e.p(x, y + .05f, z1), .025f, .025f, kSlate * 1.4f, 6); }
    static const Vec3 gel[4] = { { .62f, .56f, .44f }, { .60f, .58f, .54f }, { .60f, .40f, .18f }, { .30f, .42f, .62f } };
    for (int i = 0; i < lamps; ++i) {
        const float x = lerpf(x0 + .6f, x1 - .6f, ((float)(i % (lamps / 2)) + .5f) / (float)(lamps / 2)), z = i < lamps / 2 ? lerpf(z0, z1, 1.0f / 3.0f) : z0;
        const Vec3 o = e.p(x, y - .26f, z);
        spotlight(e.k.w, o, toward + e.f.r * (.55f * (x - .5f * (x0 + x1))), gel[i % 4], 1.15f);
    }
}
// Seats rising a step a row towards the door's wall, a way up the middle; `a` is half the width.
void audience(const Den& e, float cx, float front, int rows, float a, const Vec3& cloth) {
    const char* what = "in the audience";
    for (int j = 0; j < rows; ++j) {
        const float z = front - (float)j, h = .19f * (float)j;
        const Face f = e.at(cx, z - .5f, ToFar);
        if (j) {
            NyPart& q = e.k.part(f);
            crate(q.of(K::Wood), f, -a, a, 0, h, -.5f, .5f, kSlate * 1.5f, kNoFoot);
            crate(q.of(K::Plaster), f, -a, a, h, h + .004f, -.5f, .5f, kFelt * .9f, 0);
            crate(q.glow, f, -.60f, .60f, h - .03f, h - .012f, .5f, .504f, kBeacon * .7f, 0);       // the edge of the step, so nobody breaks a neck
            e.k.solid(f, -a, a, 0, h, -.5f, .5f);
        }
        const Face s = shifted(f, 0, -.08f, h);
        for (float o : { -1.0f, 1.0f }) {
            tipSeats(e.k.w, s, o > 0 ? .65f : -a + .06f, o > 0 ? a - .06f : -.65f, cloth, kSlate * 1.6f, false);
            for (float x = 1.0f; x < a - .3f; x += 1.12f) if (e.k.g.chance(.55f)) {
                TowerSpot& t = at(e.k.spot(s, o * x, 0, e.k.g.chance(.3f) ? FolkAct::SitTalk : FolkAct::Sit, TowerUse::Meet, what), 19, 22.5f);
                t.seat = .45f;
            }
        }
    }
    const float back = front - (float)rows;
    if (rows > 2) for (float o : { -a - .04f, a + .04f }) railing(e.k.w.h, e.p(cx + o, .19f, front - 1.9f), e.p(cx + o, .19f * (float)(rows - 1), back + .05f), .95f, nya::Rail::Cable);
    if (back > .12f) { const Face w = e.at(cx, .5f * back, ToFar); crate(e.k.part(w).of(K::Wood), w, -a, a, 0, .19f * (float)(rows - 1), -.5f * back, .5f * back, kSlate * 1.4f, kNoFoot); e.k.solid(w, -a, a, 0, .19f * (float)(rows - 1), -.5f * back, .5f * back); }
}
void flat(const Den& e, const Face& f, float x0, float x1, float high, const Vec3& col, bool braced = true);
// Daylight is no use to a studio: black cloth over all the windows.
void blackout(const Den& e) {
    const Face f = e.farWall();
    const int n = std::max(1, (int)(f.len / 4.5f));
    for (int i = 0; i < n; ++i) {
        const float a = lerpf(.05f, f.len - .05f, (float)i / (float)n), b = lerpf(.05f, f.len - .05f, (float)(i + 1) / (float)n);
        curtain(e.k.part(shifted(f, .5f * (a + b))).of(K::Velvet), f, a, b, .03f, e.high() - .05f, .36f, .05f, .42f, kFelt * .55f);
    }
}
Face turnedToward(const Face& f, const Vec3& to) {
    const Vec3 n = normalize(Vec3(to.x - f.o.x, 0, to.z - f.o.z));
    return { f.o, cross(n, kUp), n, 0 };
}
void lampStand(const Den& e, float x, float z, const Vec3& to) {
    const Face f = e.at(x, z, ToDoor);
    Mesh& m = e.k.part(f).of(K::Metal);
    for (int i = 0; i < 3; ++i) { const float a = TWO_PI * (float)i / 3.0f; beam(m, f.at(0, .55f, 0), f.at(.45f * std::sin(a), .02f, .45f * std::cos(a)), .012f, kSlate * 1.8f); }
    rod(m, f.at(0, .3f, 0), f.at(0, 1.98f, 0), .018f, .014f, kChrome, 7);
    spotlight(e.k.w, f.at(0, 2.05f, 0), to, Vec3(.60f, .54f, .42f), 1.0f);
    e.k.solid(f, -.12f, .12f, 0, 2.0f, -.12f, .12f, Surface::ThinMetal);
}
// The sides of a studio are never empty: a small set of its own for what is wanted for two
// minutes a week, and round it what the crew has put down.
enum Corner { Interview, Forecast, Advert };
void wing(const Den& e, float cx, Corner kind) {
    const Face b = e.at(cx, e.d - 1.5f, ToDoor), m = shifted(b, 0, 1.7f);
    static const Vec3 paint[3] = { { .34f, .20f, .12f }, { .10f, .26f, .38f }, { .58f, .44f, .12f } };
    flat(e, b, -2.6f, 2.6f, 2.55f, paint[kind], false);
    NyPart& q = e.k.part(b);
    Mesh& p = q.of(K::Plaster);
    if (kind == Interview) {
        const Box3 r = e.span(cx - 2.2f, cx + 2.2f, e.d - 4.4f, e.d - 1.7f);
        nyciv::rug(e.k.w, r.u0, r.u1, r.v0, r.v1, e.k.y + .012f, Vec3(.34f, .10f, .07f), kGold * .8f);
        books(e.k.w.h, shifted(b, 0, .04f), -2.3f, -.5f, 0, 6, .36f, .05f, kOak);
        painting(e.k.w.h, shifted(b, 0, .035f), 1.0f, 1.2f, 1.3f, .9f, Picture::Harbour, kGold);
        for (float s : { -1.0f, 1.0f }) {
            const Face c = turnedToward(shifted(m, s * 1.05f, .2f), m.at(0, 0, .5f));
            chair(e.k.part(c), c, Seat::Club, kLeather * 1.5f);
            e.k.solid(c, -.36f, .36f, 0, .45f, -.36f, .36f);
            at(e.k.spot(c, 0, .05f, FolkAct::SitTalk, TowerUse::Meet, s < 0 ? "interviewer" : "guest of the show"), 13, 17);
        }
        const Vec3 g = e.k.t.inPlan(m.at(0, 0, .1f));
        lowTable(e.k, g.x, g.z, .36f, .30f, kWalnut * 1.6f);
        shrub(e.k.w, m.at(2.1f, 0, -1.0f), 1.4f, .3f, kBeacon, kLeafCol);
    } else if (kind == Forecast) {                                          // the coast, rings of pressure, a sun and a cloud on hooks
        panel(p, b, -1.9f, 1.9f, .75f, 2.45f, .034f, Vec3(.14f, .34f, .50f));
        static const float land[5][4] = { { -1.9f, .75f, -.9f, 1.9f }, { -1.9f, 1.9f, -.3f, 2.45f }, { -.9f, 1.3f, -.35f, 1.9f }, { -.3f, 2.1f, .5f, 2.45f }, { -.1f, 1.45f, .7f, 1.62f } };
        for (int i = 0; i < 5; ++i) panel(p, b, land[i][0], land[i][2], land[i][1], land[i][3], .036f + .001f * (float)i, Vec3(.36f, .44f, .22f));
        for (float r : { .22f, .38f, .54f }) for (int i = 0; i < 20; ++i) { const float a = TWO_PI * (float)i / 20.0f, c = a + TWO_PI / 20.0f; beam(p, b.at(1.05f + r * 1.2f * std::sin(a), 1.25f + r * .8f * std::cos(a), .046f), b.at(1.05f + r * 1.2f * std::sin(c), 1.25f + r * .8f * std::cos(c), .046f), .007f, kPaper); }
        rod(p, b.at(-1.3f, 1.35f, .046f), b.at(-1.3f, 1.35f, .06f), .17f, .17f, kGold * 1.6f, 16);
        for (float x : { -.18f, 0.0f, .18f }) rod(p, b.at(-.55f + x, 2.02f, .046f), b.at(-.55f + x, 2.02f, .06f), x == 0 ? .17f : .12f, x == 0 ? .17f : .12f, kPaper, 14);
        e.k.act(b, .3f, .95f, TowerAct::Read, "Point at the rain", 34, .9f);
        at(e.k.spot(b, -1.1f, .85f, FolkAct::Shelf, TowerUse::Work, "weather man", true), 17, 22);
    } else {                                                                // two minutes for whoever pays for the rest
        const Face t = shifted(m, 0, -.2f);
        lathe(e.k.part(t).of(K::Wood), t.o, { { .75f, 0 }, { .75f, .35f }, { .70f, .40f }, { 0, .40f } }, kPaper, 26);
        lathe(e.k.part(t).of(K::GoldLeaf), t.at(0, .40f, 0), { { .71f, 0 }, { .71f, .02f }, { .66f, .02f } }, kGold, 26);
        crate(e.k.part(t).of(K::Plaster), t, -.42f, .42f, .41f, 1.62f, -.18f, .18f, Vec3(.10f, .30f, .62f), 0);
        named(e.k.part(t).of(K::Paper), t, 0, 1.18f, .22f, .74f, "FROTH", .184f, kPaper);
        written(e.k.part(t).of(K::Plaster), t, 0, .98f, .09f, .7f, "WASHES BY ITSELF", .184f, kGold * 1.5f);
        for (int i = 0; i < 9; ++i) ball(e.k.part(t).of(K::Paper), t.at(-.32f + .08f * (float)i, .62f + .07f * (float)((i * 4) % 5), .19f), Vec3(.05f, .05f, .02f), kPaper, 5, 8);
        e.k.solid(t, -.6f, .6f, 0, 1.6f, -.6f, .6f);
        e.k.act(t, 0, 1.15f, TowerAct::OnAir, "Say how white your shirts are", 7, .9f);
        named(p, b, 0, 1.95f, .34f, 4.4f, "BRIGHTER THAN NEW", .034f, kPaper);
    }
    lampStand(e, cx - 3.0f, e.d - 4.5f, m.at(0, .9f, 0)); lampStand(e, cx + 3.0f, e.d - 4.7f, m.at(0, .9f, 0));
    pedestal(e, e.at(cx + .5f, e.d - 6.0f, ToFar), false, 4 + (int)kind);
    e.lamp(cx, 2.5f, e.d - 3.4f, 120, 7, kWarm);
    // What nobody has carried away: cases on castors, a drum of cable, coils.
    for (int i = 0; i < 4; ++i) {
        const Face c = e.at(cx - 3.0f + 1.25f * (float)i, 4.4f + .15f * (float)(i % 2), i & 1 ? ToDoor : ToFar);
        NyPart& g = e.k.part(c);
        if (i == 2) {
            for (float s : { -.26f, .24f }) rod(g.of(K::Wood), c.at(s, .42f, 0), c.at(s + .03f, .42f, 0), .42f, .42f, kOak * 1.2f, 18);
            rod(g.of(K::Plaster), c.at(-.23f, .42f, 0), c.at(.24f, .42f, 0), .30f, .30f, kStageBlack * 1.8f, 14);
            e.k.solid(c, -.28f, .28f, 0, .84f, -.40f, .40f);
        } else {
            const float h = i ? .62f : .95f;
            crate(g.of(K::Plaster), c, -.5f, .5f, .10f, h, -.33f, .33f, i == 3 ? kBeaconBlue * 1.4f : kFelt * .9f, 0);
            for (float y : { .10f, h - .03f }) crate(g.of(K::Chrome), c, -.51f, .51f, y, y + .03f, -.34f, .34f, kChrome, 0);
            for (float x : { -.40f, .40f }) for (float d : { -.25f, .25f }) rod(g.of(K::Metal), c.at(x - .02f, .05f, d), c.at(x + .02f, .05f, d), .05f, .05f, kStageBlack * 2, 8);
            e.k.solid(c, -.5f, .5f, 0, h, -.33f, .33f);
        }
    }
    const Vec3 o = e.p(cx + 2.4f, 0, 5.2f);
    for (int i = 0; i < 3; ++i) lathe(e.k.part(e.at(cx, 5, ToDoor)).of(K::Plaster), o + e.f.r * (.06f * (float)i) + kUp * (.035f * (float)i), { { .34f, 0 }, { .36f, .02f }, { .33f, .035f }, { .24f, .03f }, { .23f, 0 } }, i == 1 ? kBeacon * .7f : kStageBlack * 1.6f, 18);
}
// The room where it is decided which of the pictures goes out: a wall of them, two long desks.
void gallery(const Den& e) {
    const Face m = e.front();                                            // beside the door, which may be at either end; the glass is at one's side
    const float lo = 1.65f, hi = m.len - 1.65f, c = .5f * (lo + hi), a = .5f * (hi - lo);
    NyPart& q = e.k.part(shifted(m, c));
    bar(q.of(K::Metal), m, lo, hi, .80f, 2.62f, 0, .30f, kStageBlack * 1.5f, 0);
    const int cols = std::max(3, (int)(2 * a / .66f));
    for (int r = 0; r < 3; ++r) for (int i = 0; i < cols; ++i) {
        if (r == 1 && std::abs(2 * i - cols + 1) <= 1) continue;        // room for the two large ones
        monitorOn(e.k.w, m, lo + 2 * a * ((float)i + .5f) / (float)cols, .88f + .57f * (float)r, .54f, .302f, (i * 3 + r * 2) % 7 == 0 ? 5 : (i + r * 2) % 5);
    }
    monitorOn(e.k.w, m, c, 1.42f, .66f, .31f, 3);
    clockOn(e.k.w, m, c + .5f * a, 2.78f, .13f);
    e.k.solid(m, lo, hi, 0, 2.6f, 0, .32f);
    for (int j = 0; j < 2; ++j) {
        const float d = 2.05f + 2.9f * (float)j;
        if (d > e.d - 1.6f) break;
        const Face desk_ = shifted(m, c, d);
        mixingDesk(e.k, desk_, std::min(3.4f, 2 * a), j ? 20 : 28);
        for (int i = 0; i < 3; ++i) {
            const Face s = turnedBack(shifted(desk_, (float)(i - 1) * 1.02f, .62f));
            deskChair(e.k.w, s, kSlate);
            static const char* const who[2][3] = { { "vision mixer", "director", "production assistant" }, { "sound mixer", "lighting man", "producer" } };
            at(e.k.spot(s, 0, 0, FolkAct::SitType, TowerUse::Work, who[j][i]), 11, 23, .78f);
        }
        e.k.act(desk_, .5f, .62f, j ? TowerAct::Record : TowerAct::Computer, j ? "Turn the laughter up" : "Cut to camera two", j ? 5 : 70, .7f);
    }
    e.spots(3.2f, 38);
}
void flat(const Den& e, const Face& f, float x0, float x1, float high, const Vec3& col, bool braced) {      // painted canvas, and what holds it up
    NyPart& q = e.k.part(shifted(f, .5f * (x0 + x1)));
    crate(q.of(K::Plaster), f, x0, x1, .02f, high, 0, .03f, col, 0);
    for (float x : { x0 + .04f, x1 - .04f }) crate(q.of(K::Wood), f, x - .035f, x + .035f, .02f, high, -.05f, 0, kOak * 1.3f, 0);
    for (float y : { .08f, .5f * high, high - .06f }) crate(q.of(K::Wood), f, x0, x1, y - .035f, y + .035f, -.05f, 0, kOak * 1.3f, 0);
    if (braced) for (float x = x0 + .5f; x < x1; x += 1.8f) { beam(q.of(K::Wood), f.at(x, .72f * high, -.05f), f.at(x, .03f, -.85f), .02f, kOak * 1.3f); crate(q.of(K::Ironwork), f, x - .10f, x + .10f, 0, .14f, -.95f, -.72f, kIron * 2, kNoFoot); }
    e.k.solid(f, x0, x1, 0, high, -.06f, .04f);
}
void boards(const Den& e, float cx, float z0, float z1, float a, const Vec3& col) {      // the set stands on a low floor of its own
    const Face f = e.at(cx, .5f * (z0 + z1), ToDoor);
    const float h = .5f * (z1 - z0);
    crate(e.k.part(f).of(K::Wood), f, -a, a, 0, .16f, -h, h, col, kNoFoot);
    e.k.solid(f, -a, a, 0, .16f, -h, h);
}

// ------------------------------------------------------------- the shows ---
void nightCity(const Den& e, const Face& f, float a) {            // the view behind the host: better than the real one
    const int n = (int)(2 * a / .5f);
    for (int i = 0; i < n; ++i) {
        const float x = -a + 2 * a * (float)i / (float)n, w = 2 * a / (float)n, h = e.k.g.in(.7f, 2.1f);
        NyPart& q = e.k.part(shifted(f, x));
        panel(q.of(K::Plaster), f, x, x + w * .96f, .3f, .3f + h, .034f, Vec3(.035f, .04f, .07f) * e.k.g.in(.7f, 1.6f));
        for (float y = .42f; y < .2f + h; y += .13f) for (int c = 0; c < 4; ++c) if (e.k.g.chance(.42f)) panel(q.glow, f, x + w * (.1f + .21f * (float)c), x + w * (.22f + .21f * (float)c), y, y + .06f, .037f, kWarm * e.k.g.in(.25f, .8f));
    }
}
void talkShow(const Den& e) {
    const float c = .5f * e.w, z = e.d - 4.4f;
    blackout(e);
    if (e.w > 36) { wing(e, 8.0f, Interview); wing(e, e.w - 8.0f, Advert); }
    boards(e, c, z, e.d - .9f, 5.6f, kWalnut * 1.5f);
    const Face b = e.at(c, e.d - 1.2f, ToDoor);
    flat(e, shifted(b, 0, 0, .0f), -5.2f, 5.2f, 2.75f, Vec3(.05f, .06f, .13f), false);
    nightCity(e, b, 5.0f);
    // The desk, the sofa nobody sits on for the first time without crossing their legs wrong.
    const Face d = shifted(e.at(c - 1.7f, z + 1.6f, ToDoor), 0, 0, .16f), s = shifted(e.at(c + 1.0f, z + 1.9f, ToDoor), 0, 0, .16f);
    NyPart& q = e.k.part(d);
    crate(q.of(K::Varnished), d, -.9f, .9f, 0, .76f, -.35f, .35f, kWalnut * 1.9f, kNoFoot);
    crate(q.of(K::Wood), d, -1.0f, 1.0f, .76f, .81f, -.42f, .42f, kStageBlack * 2, 0);
    for (int i = 0; i < 9; ++i) crate(q.of(K::Bronze), d, -.82f + .2f * (float)i, -.79f + .2f * (float)i, .06f, .70f, .35f, .37f, kBrass, 0);
    mugAt(q.of(K::Plaster), d.at(.5f, .81f, .1f), kBeacon);
    microphone(e.k.w, shifted(d, -.2f, -.1f, .81f), .22f);
    e.k.solid(d, -.95f, .95f, 0, .8f, -.40f, .40f);
    const Face h = shifted(d, 0, -.95f);
    deskChair(e.k.w, h, kLeather);
    TowerSpot& t = at(e.k.spot(h, 0, 0, FolkAct::SitTalk, TowerUse::Work, "host of the show"), 18, 23, .8f);
    t.tableAt = .5f;
    sofa(e.k.w, s, 2.2f, kBeacon);
    for (float x : { -.55f, .55f }) at(e.k.spot(s, x, .1f, x < 0 ? FolkAct::SitTalk : FolkAct::SitCrossed, TowerUse::Meet, "guest of the show"), 19, 23);
    e.k.act(e.at(c - .2f, z + 1.0f, ToDoor), 0, 0, TowerAct::OnAir, "Say good evening to the nation", kShowTalk, .8f);
    // The band has its own corner and its own jokes.
    const Face r = e.at(c + 4.2f, e.d - 2.3f, ToDoor);
    drums(e.k.w, shifted(r, 0, 0, .16f), kRed);
    at(e.k.spot(shifted(r, 0, -.7f, .16f), 0, 0, FolkAct::Sit, TowerUse::Work, "drummer"), 18, 23);
    const Face p = e.at(c + 7.2f, e.d - 3.0f, ToLeft);
    piano(e.k.w, turnedBack(p), true);
    e.k.act(p, 0, .85f, TowerAct::Piano, "Sit in with the band", 1, .8f);
    at(e.k.spot(e.at(c + 6.2f, e.d - 4.6f, ToDoor), 0, 0, FolkAct::Sax, TowerUse::Work, "saxophone player"), 18, 23);
    for (int i = 0; i < 3; ++i) pedestal(e, e.at(c + 3.2f * (float)(i - 1), z - 2.3f - (i == 1 ? .5f : 0), ToFar), i == 0, i + 1);
    audience(e, c, 6.0f, 5, 5.4f, kBeacon * .9f);
    lightGrid(e, c - 6.6f, c + 6.6f, z - 1.8f, e.d - 1.6f, e.p(c, 1.1f, z + 1.6f), 12);
    e.lamp(c - 1.6f, 2.5f, z + .5f, 170, 8, kWarm); e.lamp(c + 1.6f, 2.5f, z + .5f, 170, 8, kWarm); e.lamp(c + 5.6f, 2.5f, z + .6f, 90, 6, Vec3(.6f, .7f, 1.0f)); e.lamp(c, 2.8f, 4.0f, 45, 8, kWarm);
}
void kitchenShow(const Den& e) {
    const float c = .5f * e.w, z = e.d - 4.4f;
    blackout(e);
    if (e.w > 36) { wing(e, 9.5f, Advert); wing(e, e.w - 8.0f, Interview); }
    boards(e, c, z, e.d - .9f, 5.0f, kOak * 1.3f);
    const Face b = shifted(e.at(c, e.d - 1.4f, ToDoor), 0, 0, .16f);
    flat(e, b, -4.6f, 4.6f, 2.55f, Vec3(.62f, .52f, .30f), false);
    // Half a kitchen: a window with a painted garden, cupboards full of nothing, a range that works.
    NyPart& q = e.k.part(b);
    Mesh &p = q.of(K::Plaster), &m = q.of(K::Metal);
    crate(q.of(K::Wood), b, -1.0f, 1.0f, 1.05f, 2.15f, .03f, .07f, kPaper, 0);
    panel(q.glow, b, -.94f, .94f, 1.11f, 2.09f, .072f, Vec3(.34f, .48f, .62f));
    for (int i = 0; i < 9; ++i) { const float x = -.80f + .20f * (float)i, y = 1.24f + .05f * (float)(i % 3); rod(p, b.at(x, y, .073f), b.at(x, y, .076f + .001f * (float)(i % 3)), .13f, .13f, i & 1 ? kLeafCol : kLeafCol * .6f, 11); };
    for (float x : { -.02f, .02f }) crate(q.of(K::Wood), b, x - .015f, x + .015f, 1.11f, 2.09f, .07f, .09f, kPaper, 0);
    for (float s : { -1.0f, 1.0f }) curtain(p, b, s > 0 ? .72f : -1.12f, s > 0 ? 1.12f : -.72f, 1.0f, 2.2f, .12f, .022f, .20f, kRed * 1.1f);
    buffet(e.k.w, shifted(b, 0, .68f), -4.4f, -1.2f, .92f, .62f, K::Wood, Vec3(.30f, .44f, .40f), kPaper, 5);
    buffet(e.k.w, shifted(b, 0, .68f), 1.2f, 3.4f, .92f, .62f, K::Wood, Vec3(.30f, .44f, .40f), kPaper, 3);
    for (float x : { -4.2f, -3.1f, 1.5f, 2.6f }) crate(q.of(K::Wood), b, x, x + .9f, 1.5f, 2.3f, .04f, .36f, Vec3(.30f, .44f, .40f), 0);
    crate(m, b, 3.55f, 4.35f, 0, 1.75f, .05f, .70f, kPaper, kNoFoot);                          // the ice box
    crate(m, b, 3.62f, 3.65f, .9f, 1.4f, .70f, .74f, kChrome, 0);
    e.k.solid(b, 3.55f, 4.35f, 0, 1.75f, 0, .72f);
    const Face t = shifted(e.at(c, z + 1.15f, ToDoor), 0, 0, .16f);
    buffet(e.k.w, shifted(t, 0, .45f), -2.0f, 2.0f, .90f, .9f, K::Wood, kBeacon, kOak * 1.5f, 6);
    NyPart& o = e.k.part(t);
    for (float x : { -1.4f, -1.05f }) for (float d : { -.2f, .15f }) rod(o.of(K::Metal), t.at(x, .90f, d), t.at(x, .915f, d), .12f, .12f, kStageBlack * 1.8f, 14);
    lathe(o.of(K::Metal), t.at(-1.4f, .915f, .15f), { { .13f, 0 }, { .14f, .16f }, { .13f, .16f }, { .12f, .12f }, { 0, .12f } }, kCopper * 1.4f, 14);
    static const Vec3 food[5] = { { .52f, .08f, .04f }, { .56f, .40f, .06f }, { .14f, .32f, .06f }, { .50f, .22f, .05f }, { .60f, .56f, .42f } };
    for (int i = 0; i < 6; ++i) {
        const float x = -.4f + .4f * (float)i;
        if (x > 1.8f) break;
        lathe(o.of(K::Paper), t.at(x, .90f, .05f), { { .05f, 0 }, { .135f, .08f }, { .12f, .08f }, { .09f, .045f }, { 0, .04f } }, i & 1 ? kPaper : Vec3(.20f, .36f, .46f), 13);
        for (int j = 0; j < 4; ++j) ball(o.of(K::Plaster), t.at(x + .05f * std::sin(1.6f * (float)j), .985f, .05f + .05f * std::cos(1.6f * (float)j)), Vec3(.035f, .035f, .035f), food[i % 5], 4, 6);
    }
    at(e.k.spot(t, -.9f, -.85f, FolkAct::Cook, TowerUse::Work, "television cook"), 14, 19, .9f);
    at(e.k.spot(t, .8f, -.85f, FolkAct::Talk, TowerUse::Work, "presenter"), 14, 19);
    e.k.act(t, .1f, -.85f, TowerAct::OnAir, "Finish the sauce on live television", kShowKitchen, .7f);
    e.k.act(b, -2.8f, 1.05f, TowerAct::Cook, "Swap the burnt one for the good one", 20, .8f);
    for (int i = 0; i < 3; ++i) pedestal(e, e.at(c + 3.0f * (float)(i - 1), z - 2.0f - (i == 1 ? .5f : 0), ToFar), i == 1, i + 1);
    // Behind the scenes, in plain sight: the kitchen that really cooks it, at the far left.
    const Face k2 = e.at(2.6f, e.d - 2.2f, ToRight);
    buffet(e.k.w, shifted(k2, 0, .5f), -1.6f, 1.6f, .9f, .9f, K::Metal, kSteel, kChrome, 4);
    for (int i = 0; i < 4; ++i) plateAt(e.k.part(k2).of(K::Plaster), k2.at(-1.2f + .8f * (float)i, .9f, .1f), .14f, food[i]);
    at(e.k.spot(k2, -.6f, -.8f, FolkAct::Cook, TowerUse::Work, "the real cook"), 11, 19, .9f);
    audience(e, c, 6.0f, 5, 5.4f, Vec3(.14f, .34f, .32f));
    lightGrid(e, c - 6.0f, c + 6.0f, z - 1.6f, e.d - 1.6f, e.p(c, 1.1f, z + 1.4f), 12);
    e.lamp(c - 2.2f, 2.5f, z + .3f, 170, 8, kWarm); e.lamp(c + 2.2f, 2.5f, z + .3f, 170, 8, kWarm); e.lamp(2.6f, 2.6f, e.d - 2.2f, 80, 6, kDay); e.lamp(c, 2.8f, 4.0f, 45, 8, kWarm);
}
void quizShow(const Den& e) {
    const float c = .5f * e.w, z = e.d - 4.4f;
    blackout(e);
    if (e.w > 36) { wing(e, 7.5f, Advert); wing(e, e.w - 11.0f, Forecast); }
    boards(e, c, z, e.d - .9f, 6.4f, kBeaconBlue * 1.6f);
    const Face b = shifted(e.at(c, e.d - 1.3f, ToDoor), 0, 0, .16f);
    flat(e, b, -6.2f, 6.2f, 2.6f, Vec3(.24f, .05f, .20f), false);
    // Ten doors, one of them with the car behind it, or a goat.
    for (int i = 0; i < 10; ++i) {
        const float x = -5.4f + 1.2f * (float)i;
        NyPart& q = e.k.part(shifted(b, x));
        crate(q.of(K::Wood), b, x - .46f, x + .46f, 0, 2.05f, .03f, .06f, i & 1 ? kBeacon : Vec3(.06f, .34f, .40f), kNoFoot);
        crate(q.of(K::Wood), b, x - .36f, x + .36f, .15f, .95f, .06f, .075f, kPaper * .9f, 0);
        char t[4]; std::snprintf(t, sizeof t, "%d", i + 1);
        written(q.glow, b, x, 1.28f, .42f, .7f, t, .066f, kWarm);
        ball(q.of(K::GoldLeaf), b.at(x + .38f, 1.05f, .08f), Vec3(.03f, .03f, .03f), kGold, 4, 7);
        for (int j = 0; j < 9; ++j) ball(q.glow, b.at(x - .5f, .1f + .25f * (float)j, .06f), Vec3(.028f, .028f, .02f), (i + j) & 1 ? kNeonGold : kWarm * .5f, 3, 6);
    }
    // Three desks for those who know, one for him who has it written down.
    for (int i = 0; i < 4; ++i) {
        const Face d = shifted(e.at(i < 3 ? c - 3.6f + 1.5f * (float)i : c + 3.2f, z + 1.3f, ToDoor), 0, 0, .16f);
        NyPart& q = e.k.part(d);
        crate(q.of(K::Wood), d, -.5f, .5f, 0, 1.0f, -.25f, .25f, i < 3 ? Vec3(.06f, .34f, .40f) : kGold, kNoFoot);
        crate(q.of(K::Wood), d, -.56f, .56f, 1.0f, 1.05f, -.32f, .30f, kStageBlack * 2, 0);
        if (i < 3) { panel(q.glow, d, -.40f, .40f, .48f, .90f, .252f, Vec3(.10f, .06f, .02f)); char t[8]; std::snprintf(t, sizeof t, "%d", 50 * e.k.g.n(19)); written(q.glow, d, 0, .56f, .26f, .7f, t, .256f, kNeonGold); lathe(q.glow, d.at(.35f, 1.05f, 0), { { .05f, 0 }, { .05f, .04f }, { 0, .07f } }, i == 1 ? kNeonRed : kRed * .4f, 10); }
        else named(q.of(K::Plaster), d, 0, .55f, .16f, .9f, "TEN DOORS", .254f, kStageBlack);
        e.k.solid(d, -.55f, .55f, 0, 1.05f, -.3f, .3f);
        if (i == 1) e.k.act(d, 0, -.7f, TowerAct::OnAir, "Answer for the big money", kShowQuiz, .7f);
        else at(e.k.spot(d, 0, -.68f, i == 3 ? FolkAct::Talk : FolkAct::Counter, i == 3 ? TowerUse::Work : TowerUse::Meet, i == 3 ? "quiz master" : "contestant"), 17, 21, 1.05f);
    }
    for (int i = 0; i < 3; ++i) pedestal(e, e.at(c + 3.6f * (float)(i - 1), z - 2.2f, ToFar), i == 2, i + 1);
    // The prizes, under a cloth and under guard, at one end.
    const Face p = e.at(e.w - 3.6f, e.d - 3.4f, ToLeft);
    NyPart& q = e.k.part(p);
    crate(q.of(K::Wood), p, -2.0f, 2.0f, 0, .15f, -1.3f, 1.3f, kGold * .7f, kNoFoot);
    crate(q.of(K::Metal), p, -1.2f, .4f, .15f, 1.0f, -.9f, -.3f, kPaper, kNoFoot); rod(q.of(K::Metal), p.at(-.8f, .6f, -.3f), p.at(-.8f, .6f, -.28f), .22f, .22f, kChrome, 16); rod(q.of(K::Plaster), p.at(-.8f, .6f, -.279f), p.at(-.8f, .6f, -.275f), .17f, .17f, kBeaconBlue * 2, 16);
    crate(q.of(K::Varnished), p, .7f, 1.7f, .15f, .95f, -.9f, -.4f, kWalnut * 1.8f, kNoFoot); crate(q.glow, p, .82f, 1.38f, .35f, .85f, -.4f, -.39f, Vec3(.16f, .22f, .26f), 0);
    for (int i = 0; i < 4; ++i) crate(q.of(K::Moulded), p, -1.5f + .5f * (float)i, -1.12f + .5f * (float)i, .15f, .45f + .06f * (float)(i % 3), .3f, .65f, i & 1 ? kRed : kGold, kNoFoot);
    e.k.solid(p, -2.0f, 2.0f, 0, .15f, -1.3f, 1.3f); e.k.solid(p, -1.6f, 1.75f, .15f, 1.0f, -.95f, .7f);
    e.k.act(p, 0, 1.6f, TowerAct::Read, "Look what one could win", 30, 1.0f);
    at(e.k.spot(p, 1.7f, 1.6f, FolkAct::ArmsFolded, TowerUse::Post, "guard"), 0, 24);
    audience(e, c, 6.0f, 5, 5.4f, Vec3(.40f, .08f, .30f));
    lightGrid(e, c - 6.8f, c + 6.8f, z - 1.6f, e.d - 1.6f, e.p(c, 1.1f, z + 1.4f), 12);
    e.lamp(c - 2.4f, 2.5f, z + .2f, 170, 8, kWarm); e.lamp(c + 2.8f, 2.5f, z + .2f, 170, 8, Vec3(1.0f, .7f, .9f)); e.lamp(e.w - 3.6f, 2.7f, e.d - 3.4f, 80, 6, kWarm); e.lamp(c, 2.8f, 4.0f, 45, 8, kWarm);
}
void newsShow(const Den& e) {                                       // one desk with a world behind it; the rest of the hall is where the news is made
    const float c = .30f * e.w, z = e.d - 3.9f;
    blackout(e);
    boards(e, c, z, e.d - .9f, 4.4f, kBeaconBlue * 2);
    const Face b = shifted(e.at(c, e.d - 1.3f, ToDoor), 0, 0, .16f), d = shifted(e.at(c, z + 1.2f, ToDoor), 0, 0, .16f);
    flat(e, b, -4.2f, 4.2f, 2.6f, Vec3(.05f, .12f, .24f), false);
    NyPart& q = e.k.part(b);
    for (int i = 0; i < 11; ++i) panel(q.glow, b, -3.9f + .75f * (float)i, -3.885f + .75f * (float)i, .4f, 2.4f, .034f, kBeaconBlue * 2.6f);
    for (int i = 0; i < 6; ++i) panel(q.glow, b, -3.9f, 3.9f, .5f + .36f * (float)i, .512f + .36f * (float)i, .034f, kBeaconBlue * 2.6f);
    static const float land[9][4] = { { -3.4f, 1.6f, -2.1f, 2.3f }, { -2.9f, 1.3f, -2.3f, 1.62f }, { -2.3f, .6f, -1.6f, 1.35f }, { -.5f, 1.7f, .5f, 2.25f }, { -.4f, .75f, .7f, 1.6f }, { .5f, 1.6f, 3.0f, 2.35f }, { 1.3f, 1.2f, 1.8f, 1.62f }, { 2.3f, .7f, 3.2f, 1.1f }, { 3.05f, 1.6f, 3.3f, 1.95f } };
    for (int i = 0; i < 9; ++i) panel(q.of(K::Plaster), b, land[i][0], land[i][2], land[i][1], land[i][3], .036f + .001f * (float)i, Vec3(.30f, .42f, .50f));
    NyPart& o = e.k.part(d);
    crate(o.of(K::Wood), d, -1.5f, 1.5f, 0, .74f, -.10f, .30f, kBeacon, kNoFoot); crate(o.of(K::Wood), d, -1.7f, 1.7f, .74f, .80f, -.42f, .42f, kPaper, 0);
    named(o.of(K::Paper), d, 0, .26f, .24f, 2.6f, "THE SIX O CLOCK", .304f, kPaper);
    for (float x : { -.75f, .75f }) {
        const Face s = shifted(d, x, -.9f);
        deskChair(e.k.w, s, kSlate);
        TowerSpot& t = at(e.k.spot(s, 0, 0, FolkAct::SitTable, TowerUse::Work, "newsreader"), x < 0 ? 16.0f : 21.0f, x < 0 ? 21.0f : 24.0f, .8f);
        t.tableAt = .45f;
        papers(o.of(K::Plaster), d, x, .80f, -.1f, 3, (uint32_t)(x > 0));
        rod(o.of(K::Chrome), d.at(x + .22f, .80f, .1f), d.at(x + .12f, .98f, -.05f), .008f, .008f, kChrome, 5);
    }
    e.k.solid(d, -1.65f, 1.65f, 0, .8f, -.40f, .40f);
    e.k.act(d, 0, -.95f, TowerAct::OnAir, "Read the news as it comes", kShowNews, .7f);
    for (int i = 0; i < 3; ++i) pedestal(e, e.at(c + 2.3f * (float)(i - 1), z - 1.8f, ToFar), i == 1, i + 1);
    lightGrid(e, c - 4.6f, c + 4.6f, z - 1.6f, e.d - 1.6f, e.p(c, 1.1f, z + 1.2f), 8);
    // The writers sit where the camera can find them over the reader's shoulder at midnight.
    const float x0 = .52f * e.w;
    DeskField q2;
    q2.what = "news writer"; q2.from = 10; q2.to = 22; q2.most = 34; q2.wide = 1.5f; q2.cloth = kBeaconBlue * 2;
    e.desks(x0, e.w - 1.6f, 4.4f, e.d - 1.2f, ToDoor, q2);
    const Face w = e.front();
    for (int i = 0; i < 6; ++i) { const float x = .16f * w.len + .78f * (float)i; NyPart& m = e.k.part(shifted(w, x)); bar(m.of(K::Metal), w, x - .36f, x + .36f, 1.55f, 2.2f, 0, .3f, kStageBlack * 1.6f, 0); monitorOn(e.k.w, w, x, 1.62f, .62f, .302f, i % 5); }
    signOver(e.k.w, w, .5f * w.len, 2.45f, .18f, "FIRST  THEN RIGHT  THEN BOTH", kBeaconBlue, kPaper);
    board(e.k.w, w, .5f * w.len, 1.05f, 4.6f, 1.15f, false);
    e.k.act(w, .5f * w.len, .85f, TowerAct::Read, "Read tonight's running order", 31, 1.0f);
    e.k.act(e.at(x0 - 1.1f, 4.0f, ToFar), 0, 0, TowerAct::Write, "Write the last item", 32, .8f);
    e.lamp(c - 1.2f, 2.5f, z + .2f, 170, 8, kDay); e.lamp(c + 1.2f, 2.5f, z + .2f, 170, 8, kDay);
    for (int i = 0; i < 6; ++i) e.lamp(x0 + (e.w - x0) * ((float)(i % 3) + .5f) / 3.0f, 2.8f, i < 3 ? 6.0f : e.d - 3.5f, 95, 8, kDay);
}

// ----------------------------------------- the rooms round a studio ---
void bulbs(const Den& e, const Face& f, float x) {                  // a mirror with lamps all round and a counter of pots
    mirrorOn(e.k.w, f, x - .42f, x + .42f, .98f, 1.95f, kStageBlack * 2);
    NyPart& q = e.k.part(shifted(f, x));
    for (int i = 0; i < 14; ++i) {
        const float s = i < 5 ? -.47f : i < 10 ? .47f : -.30f + .2f * (float)(i - 10), y = i < 10 ? 1.02f + .2f * (float)(i % 5) : 2.0f;
        ball(q.glow, f.at(x + s, y, .05f), Vec3(.035f, .035f, .035f), kWarm * .9f, 4, 7);
    }
    for (int i = 0; i < 6; ++i) lathe(q.of(K::Paper), f.at(x - .36f + .14f * (float)i, .78f, .16f + .05f * (float)(i % 2)), { { .03f, 0 }, { .03f, .05f + .03f * (float)(i % 3) }, { 0, .06f + .03f * (float)(i % 3) } }, i % 3 == 0 ? kRed : i % 3 == 1 ? kGold : kPaper, 8);
}
void makeUp(const Den& e) {
    const Face l = e.left(), r = e.right();
    for (int s = 0; s < (e.w > 3.6f ? 2 : 1); ++s) {
        const Face& f = s ? r : l;
        const float a = s ? .4f : 1.4f, b = s ? f.len - 1.4f : f.len - .4f;
        const int n = std::max(1, (int)((b - a) / 1.25f));
        buffet(e.k.w, shifted(f, 0, .50f), a, b, .78f, .48f, K::Wood, kLinen * .8f, kPaper, 2 * n);
        for (int i = 0; i < n; ++i) {
            const float x = lerpf(a, b, ((float)i + .5f) / (float)n);
            bulbs(e, f, x);
            const Face c = turnedBack(shifted(f, x, 1.10f));
            chair(e.k.part(c), c, Seat::Shell, kBeacon);
            at(e.k.spot(c, 0, 0, FolkAct::Sit, TowerUse::Wait, "being made up"), 12, 22);
            if (i % 2 == 0 && e.w > 4.6f) at(e.k.spot(f, x + .1f, 1.75f, FolkAct::Barber, TowerUse::Work, "make-up artist", true), 11, 22);
        }
        e.lamp(s ? e.w - .7f : .7f, 1.7f, .55f * e.d, 60, 6);
    }
    e.k.act(l, 1.4f + .6f, 1.75f, TowerAct::Service, "Have your nose powdered", 0, .8f);
    e.spots(2.8f, 50);
}
void dressing(const Den& e) {                                       // a star on the door, one mirror, flowers from somebody
    const Face l = e.left(), r = e.right();
    const float x = std::min(2.4f, .55f * l.len + .2f);
    buffet(e.k.w, shifted(l, 0, .50f), x - .8f, x + .8f, .78f, .48f, K::Varnished, kWalnut * 1.8f, kPaper, 3);
    bulbs(e, l, x);
    const Face c = turnedBack(shifted(l, x, 1.05f));
    chair(e.k.part(c), c, Seat::Shell, kRed);
    at(e.k.spot(c, 0, 0, FolkAct::SitRead, TowerUse::Work, "star of the show"), 14, 21, .78f);
    if (r.len > 3.6f) {
        const Face s = shifted(r, .42f * r.len, .48f);
        sofa(e.k.w, s, std::min(2.0f, r.len - 2.0f), Vec3(.40f, .14f, .18f));
        at(e.k.spot(s, .3f, .1f, FolkAct::SitDoze, TowerUse::Wait, "star of the show"), 10, 14);
    }
    const Face f = e.sun == across(e.way) ? l : e.farWall();
    if (e.d > 5.2f || f.o.x != l.o.x) rail(e.k.w, e.at(.5f * e.w, e.d - .55f, ToDoor), -.7f, .7f, 5, (uint32_t)e.room);
    lathe(e.k.part(l).of(K::Plaster), l.at(x + .62f, .78f, .28f), { { .05f, 0 }, { .08f, .09f }, { .05f, .2f }, { 0, .18f } }, kBeaconBlue * 3, 10);
    for (int i = 0; i < 8; ++i) ball(e.k.part(l).of(K::Moulded), l.at(x + .62f + .08f * std::sin((float)i), 1.06f + .04f * (float)(i % 3), .28f + .08f * std::cos((float)i)), Vec3(.04f, .035f, .04f), i % 3 ? kRed * 1.3f : kLeafCol, 4, 7);
    e.k.act(e.front(), std::max(.6f, .5f * e.front().len - 1.2f), .7f, TowerAct::Knock, "Say five minutes", 80 + e.room, .6f);
    e.spots(2.4f, 60);
}
void greenRoom(const Den& e) {                                      // it is not green; well, this one is
    const Face l = e.left(), r = e.right();
    for (const Face* s : { &l, &r }) if (s->len > 4.4f) {
        const Face q = shifted(*s, .5f * s->len + (s == &l ? .4f : -.4f), .48f);
        sofa(e.k.w, q, std::min(2.4f, s->len - 2.6f), s == &l ? kBeacon : Vec3(.16f, .30f, .24f));
        for (float x : { -.55f, .55f }) e.k.spot(q, x, .1f, x < 0 ? FolkAct::SitDrink : FolkAct::SitTalk, TowerUse::Meet, "waiting to go on");
    }
    const Vec3 c = e.k.t.inPlan(e.p(.5f * e.w, 0, .55f * e.d));
    if (e.w > 4.4f) { lowTable(e.k, c.x, c.z, .5f, .35f, kWalnut * 1.6f); }
    const Face f = e.at(.5f * e.w, e.d - .55f, ToDoor);
    buffet(e.k.w, shifted(f, 0, .25f), -.8f, .8f, .92f, .5f, K::Varnished, kWalnut * 1.6f, kPaper, 3);
    for (int i = 0; i < 4; ++i) plateAt(e.k.part(f).of(K::Plaster), f.at(-.55f + .37f * (float)i, .92f, 0), .13f, i & 1 ? Vec3(.54f, .40f, .14f) : Vec3(.44f, .16f, .08f));
    e.k.act(f, .3f, .85f, TowerAct::Coffee, "Take a sandwich for courage", 3, .8f);
    const Face m = shifted(e.front(), .8f);
    monitorOn(e.k.w, m, 0, 1.6f, .7f, .12f, 3); bar(e.k.part(m).of(K::Metal), m, -.38f, .38f, 1.56f, 2.2f, 0, .115f, kStageBlack * 1.6f, 0);
    e.spots(2.2f, 60);
}
void studioFloor(Storey& k, const StudioLooks& l, const Ring& r, const Put& hall, const char* other, const Furnish& prop, const RoomLook& look_) {
    frontHall(k, r, l.heavy, hall, { 1, "Gallery", gallery, &l.booth }, { 1, other, prop, &look_ }, true);
    strip(k, r, 1, l.door, { { 1, "Green room", greenRoom, &l.green } });
    strip(k, r, 2, l.fine, { { 1.2f, "Audience cloaks", waiting(kBeacon, "Ask for a ticket"), &l.work }, { .8f, "Star one", dressing, &l.live }, { .8f, "Star two", dressing, &l.live }, { 1.1f, "Costumes", store(1), &l.plain }, { .8f, "Star three", dressing, &l.live }, { 1.2f, "Production", [](const Den& e) { DeskField q; q.what = "production secretary"; q.from = 9; q.to = 20; e.desks(.8f, e.w - .8f, 1.8f, e.d - .6f, ToDoor, q); e.troughs(3, 80); }, &l.work } });
    strip(k, r, 3, l.door, { { 1, "Crew", [](const Den& e) { canteen(e.k, e.room, e.way, false); }, &l.plain } });
    inside(k, r, l.door, { 1, "Make-up", makeUp, &l.work }, { 1, "Lamps and cables", store(0), &l.plain });
}

// -------------------------------------------------------- scenery, clothes ---
void paintShop(const Den& e) {                                      // a street, a palace and a kitchen, all a hand thick
    const float c = .5f * e.w;
    static const Vec3 col[6] = { { .50f, .22f, .14f }, { .36f, .50f, .60f }, { .58f, .52f, .36f }, { .18f, .32f, .22f }, { .56f, .44f, .46f }, { .20f, .20f, .30f } };
    // Flats leaning in a rack at the left end, waiting for their second series.
    for (int i = 0; i < 9; ++i) {
        const Face f = e.at(1.4f + .42f * (float)i, e.d - 3.2f, ToRight);
        NyPart& q = e.k.part(f);
        crate(q.of(K::Plaster), f, -2.0f, 2.0f, .05f, 2.5f, 0, .025f, col[i % 6], 0);
        for (float x : { -1.95f, 0.0f, 1.95f }) crate(q.of(K::Wood), f, x - .035f, x + .035f, .05f, 2.5f, -.04f, 0, kOak * 1.3f, 0);
        if (i == 8) for (int w = 0; w < 3; ++w) { panel(q.of(K::Paper), f, -1.6f + 1.2f * (float)w, -.8f + 1.2f * (float)w, 1.2f, 2.1f, .028f, kPaper); panel(q.glow, f, -1.53f + 1.2f * (float)w, -.87f + 1.2f * (float)w, 1.27f, 2.03f, .031f, kWarm * .3f); }
    }
    e.k.solid(e.at(3.1f, e.d - 3.2f, ToRight), -2.0f, 2.0f, 0, 2.5f, -1.8f, 1.8f);
    // One being painted: brick, course by course, by a man who used to lay it.
    const Face b = e.at(c, e.d - 2.0f, ToDoor);
    flat(e, b, -3.2f, 3.2f, 2.6f, Vec3(.40f, .36f, .30f));
    Mesh& p = e.k.part(b).of(K::Plaster);
    for (int r = 0; r < 14; ++r) for (int i = 0; i < 15; ++i) {
        const float x = -3.1f + .42f * (float)i + (r & 1 ? .21f : 0);
        if (x > 2.8f || r + i / 2 > 14) continue;
        panel(p, b, x, x + .38f, .10f + .175f * (float)r, .25f + .175f * (float)r, .034f, Vec3(.42f, .15f, .09f) * (.8f + .05f * (float)((r * 5 + i * 3) % 8)));
    }
    for (float x : { -1.6f, 1.2f }) at(e.k.spot(b, x, .75f, x < 0 ? FolkAct::Wipe : FolkAct::Shelf, TowerUse::Work, "scene painter", true), 9, 18, 1.2f);
    e.k.act(b, .1f, .8f, TowerAct::Read, "Look for the join in the bricks", 33, .8f);
    for (int i = 0; i < 6; ++i) lathe(e.k.part(b).of(K::Brushed), b.at(2.0f + .3f * (float)(i % 3), 0, .5f + .3f * (float)(i / 3)), { { .11f, 0 }, { .12f, .24f }, { .11f, .24f }, { .10f, .20f }, { 0, .20f } }, i % 2 ? col[i] : kSteel, 11);
    // A sky is painted lying down, by people in socks.
    if (e.w > 36) {
        const Face s = e.at(c - 9.5f, 7.6f, ToDoor);
        NyPart& q = e.k.part(s);
        for (int i = 0; i < 10; ++i) crate(q.of(K::Plaster), s, -5.0f, 5.0f, 0, .012f, -1.8f + .36f * (float)i, -1.44f + .36f * (float)i, i > 7 ? Vec3(.10f, .24f, .30f) : lerp(Vec3(.20f, .32f, .56f), Vec3(.66f, .46f, .34f), (float)i / 7.0f), 0);
        for (int i = 0; i < 5; ++i) for (int j = 0; j < 3; ++j) lathe(q.of(K::Paper), s.at(-3.8f + 1.8f * (float)i + .34f * (float)j, .012f, -1.1f + .42f * (float)((i * 2) % 3)), { { j == 1 ? .30f : .22f, 0 }, { 0, .004f } }, kPaper, 16);
        for (float x : { -2.6f, 1.9f }) at(e.k.spot(s, x, .55f, FolkAct::Kneel, TowerUse::Work, "scene painter"), 9, 18);
        for (int i = 0; i < 4; ++i) lathe(q.of(K::Metal), s.at(5.4f, 0, -.9f + .5f * (float)i), { { .13f, 0 }, { .14f, .28f }, { .13f, .28f }, { .12f, .22f }, { 0, .22f } }, col[i], 11);
        for (int i = 0; i < 12; ++i) crate(e.k.part(e.at(c + 9.5f, 4.2f, ToDoor)).of(K::Wood), e.at(c + 9.5f, 4.2f, ToDoor), -2.2f, 2.0f + .1f * (float)(i % 3), .06f * (float)(i / 4), .055f + .06f * (float)(i / 4), -.42f + .22f * (float)(i % 4), -.24f + .22f * (float)(i % 4), kOak * (1.1f + .08f * (float)(i % 4)), 0);
        e.k.solid(e.at(c + 9.5f, 4.2f, ToDoor), -2.2f, 2.2f, 0, .18f, -.42f, .42f);
    }
    // Benches with saws toward the door, a staircase that goes nowhere at the right.
    for (float x : { -5.0f, 1.0f }) {
        const Face t = e.at(c + x + 2, 4.2f, ToDoor);
        NyPart& q = e.k.part(t);
        crate(q.of(K::Wood), t, -1.5f, 1.5f, .80f, .88f, -.55f, .55f, kOak, 0);
        for (float u : { -1.35f, 1.35f }) for (float d : { -.45f, .45f }) crate(q.of(K::Wood), t, u - .05f, u + .05f, 0, .80f, d - .05f, d + .05f, kOak * .8f, kNoFoot);
        rod(q.of(K::Chrome), t.at(-.012f, .90f, 0), t.at(.012f, .90f, 0), .20f, .20f, kChrome, 22); crate(q.of(K::Chrome), t, .05f, .16f, .88f, 1.0f, -.12f, .12f, kBeacon, 0);
        for (int i = 0; i < 4; ++i) crate(q.of(K::Wood), t, -1.45f, -.2f, .88f + .04f * (float)i, .915f + .04f * (float)i, -.4f + .06f * (float)i, -.1f + .06f * (float)i, kOak * (1.2f + .1f * (float)(i % 2)), 0);
        e.k.solid(t, -1.5f, 1.5f, 0, .95f, -.55f, .55f);
        at(e.k.spot(t, .6f, .95f, FolkAct::Counter, TowerUse::Work, "carpenter", true), 8, 17, .88f);
    }
    // A palace, ready to go: columns that one man can lift, and the arch between them.
    if (e.w > 36) {
        const Face a = e.at(c + 9.5f, e.d - 3.0f, ToDoor);
        for (int i = 0; i < 4; ++i) {
            const Vec3 o = a.at(-3.0f + 2.0f * (float)i, 0, 0);
            lathe(e.k.part(a).of(K::Paper), o, { { .30f, 0 }, { .30f, .12f }, { .22f, .18f }, { .19f, 2.2f }, { .26f, 2.3f }, { .30f, 2.42f }, { 0, 2.42f } }, kPaper * 1.1f, 18);
            e.k.solid(shifted(a, -3.0f + 2.0f * (float)i), -.24f, .24f, 0, 2.4f, -.24f, .24f, Surface::Wood);
        }
        crate(e.k.part(a).of(K::Paper), a, -3.35f, 3.35f, 2.42f, 2.66f, -.2f, .2f, kPaper, 0);
        crate(e.k.part(a).of(K::Plaster), a, -3.42f, 3.42f, 2.66f, 2.74f, -.27f, .27f, kGold, 0);
    }
    steps(e.k.w, e.at(e.w - 3.4f, e.d - 5.2f, ToFar), 1.6f, 1.28f, .28f, kLinen * .8f, kPaper, 2, nya::Rail::Deco);
    const Face top = e.at(e.w - 3.4f, e.d - 5.2f + 8 * .28f + .5f, ToDoor);
    crate(e.k.part(top).of(K::Wood), top, -.8f, .8f, 0, 1.28f, -.6f, .6f, kLinen * .8f, kNoFoot); e.k.solid(top, -.8f, .8f, 0, 1.28f, -.6f, .6f);
    for (float x : { -.78f, .78f }) railing(e.k.w.h, top.at(x, 1.28f, -.58f), top.at(x, 1.28f, .3f), .95f, nya::Rail::Deco);
    railing(e.k.w.h, top.at(-.78f, 1.28f, -.58f), top.at(.78f, 1.28f, -.58f), .95f, nya::Rail::Deco);
    signOver(e.k.w, e.front(), .5f * e.w, 2.4f, .18f, "MEASURE TWICE  PAINT ONCE", kBeaconBlue, kPaper);
    e.troughs(3.4f, 95);
}
void props(const Den& e) {                                          // forty telephones, nine crowns, a stuffed bear, by number
    const Face l = e.left(), r = e.right();
    stock(e.k.w.h, l, 1.4f, l.len - .4f, .2f, 5, .48f, .45f, Goods::Hats, kOak);
    stock(e.k.w.h, r, .4f, r.len - 1.4f, .2f, 5, .48f, .45f, Goods::Tins, kOak);
    if (e.w > 4.2f) {
        const Face c = e.at(.5f * e.w, .62f * e.d, ToDoor);
        NyPart& q = e.k.part(c);
        Mesh &w = q.of(K::Wood), &p = q.of(K::Plaster);
        // The bear stands on a box and wants its arm back.
        crate(w, c, -.4f, .4f, 0, .2f, -.4f, .4f, kWalnut, kNoFoot);
        const Vec3 fur(.16f, .09f, .05f);
        for (float x : { -.15f, .15f }) rod(p, c.at(x, .2f, 0), c.at(x, .75f, 0), .11f, .14f, fur, 9);
        ball(p, c.at(0, 1.05f, 0), Vec3(.31f, .42f, .27f), fur, 8, 12); ball(p, c.at(0, 1.55f, .06f), Vec3(.17f, .17f, .17f), fur, 7, 10); ball(p, c.at(0, 1.51f, .21f), Vec3(.075f, .065f, .10f), fur * 1.6f, 5, 8);
        for (float x : { -.12f, .12f }) { ball(p, c.at(x, 1.70f, .04f), Vec3(.055f, .055f, .03f), fur, 4, 7); ball(p, c.at(x * .5f, 1.59f, .21f), Vec3(.018f, .018f, .012f), kStageBlack, 3, 5); }
        rod(p, c.at(-.25f, 1.25f, .05f), c.at(-.52f, 1.45f, .30f), .10f, .07f, fur, 8);
        e.k.solid(c, -.4f, .4f, 0, 1.7f, -.4f, .4f);
        e.k.act(c, 0, .8f, TowerAct::Read, "Shake the bear by the paw", 34, .8f);
        written(p, c, 0, .06f, .08f, .7f, "NO 4117", .403f, kPaper);
    }
    at(e.k.spot(l, .5f * l.len + .6f, 1.0f, FolkAct::Shelf, TowerUse::Work, "props master", true), 8, 19, 1.0f);
    e.troughs(3, 70);
}
void sewing(const Den& e) {
    const int n = std::max(2, (int)((e.w - 3) / 2.6f));
    static const Vec3 bolt[5] = { { .50f, .06f, .10f }, { .10f, .20f, .44f }, { .56f, .44f, .12f }, { .12f, .32f, .20f }, { .44f, .30f, .48f } };
    for (int i = 0; i < n; ++i) {
        const Face t = e.at(1.8f + (e.w - 3.6f) * ((float)i + .5f) / (float)n, .60f * e.d, ToDoor), s = turnedBack(shifted(t, 0, .70f));
        NyPart& q = e.k.part(t);
        Mesh &w = q.of(K::Wood), &m = q.of(K::Metal);
        crate(w, t, -.65f, .65f, .72f, .76f, -.35f, .25f, kOak * 1.2f, 0);
        for (float x : { -.55f, .55f }) for (float d : { -.28f, .18f }) beam(m, t.at(x, 0, d), t.at(x, .72f, d), .02f, kStageBlack * 2);
        crate(m, t, -.10f, .32f, .76f, .80f, -.12f, .06f, kStageBlack, 0); crate(m, t, .20f, .30f, .80f, 1.04f, -.10f, .04f, kStageBlack, 0); crate(m, t, -.10f, .30f, .98f, 1.08f, -.09f, .03f, kStageBlack, 0); beam(m, t.at(-.06f, .98f, -.03f), t.at(-.06f, .80f, -.03f), .010f, kChrome); rod(m, t.at(.30f, .97f, -.03f), t.at(.33f, .97f, -.03f), .07f, .07f, kChrome, 12);
        block(q.of(K::Plaster), t.at(-.32f, .775f, .02f), t.r * .28f, kUp * .012f, t.n * .20f, bolt[i % 5]);
        for (float d : { .26f, .30f }) panel(q.of(K::Plaster), t, -.58f, -.06f, .30f, .765f, d, bolt[i % 5] * (d > .28f ? 1.0f : .8f));
        e.k.solid(t, -.65f, .65f, 0, .78f, -.35f, .25f);
        chair(e.k.part(s), s, Seat::Slat, kOak);
        if (i == n / 2) e.k.act(s, 0, 0, TowerAct::Sew, "Take in the king's trousers", 1, .8f);
        else at(e.k.spot(s, 0, 0, FolkAct::SitType, TowerUse::Work, "seamstress"), 9, 18, .77f);
    }
    if (e.d > 11) for (float x : { .28f, .72f }) {                      // where it is cut, standing
        const Face t = e.at(x * e.w, 3.7f, ToDoor);
        buffet(e.k.w, shifted(t, 0, .75f), -2.4f, 2.4f, .90f, 1.5f, K::Wood, kOak, kOak * 1.4f, 6);
        for (int i = 0; i < 4; ++i) block(e.k.part(t).of(K::Plaster), t.at(-1.7f + 1.1f * (float)i, .907f, .1f * (float)(i % 2)), t.r * .46f, kUp * .006f, t.n * (.35f + .1f * (float)(i % 3)), bolt[(i + (x > .5f)) % 5]);
        for (float s : { -1.2f, 1.1f }) at(e.k.spot(t, s, 1.12f, FolkAct::Counter, TowerUse::Work, "cutter", true), 9, 18, .9f);
    }
    // Bolts of cloth on their pegs behind, dummies in what they will wear on Thursday.
    const Face f = e.front();
    for (int i = 0; i < 12; ++i) { const float x = .5f * f.len - 3.6f + .62f * (float)i; for (float y : { 1.1f, 1.55f, 2.0f }) rod(e.k.part(shifted(f, x)).of(K::Plaster), f.at(x - .26f, y, .16f), f.at(x + .26f, y, .16f), .09f, .09f, bolt[(i + (int)(y * 3)) % 5], 10); }
    bar(e.k.part(shifted(f, .5f * f.len)).of(K::Wood), f, .5f * f.len - 3.9f, .5f * f.len + 3.5f, .9f, 2.15f, 0, .06f, kOak, 0);
    for (int i = 0; i < 4; ++i) {
        const Face d = e.at(e.w * (.16f + .22f * (float)i), e.d - 1.2f, ToDoor);
        lathe(e.k.part(d).of(K::Metal), d.o, { { .20f, 0 }, { .18f, .03f }, { .02f, .05f }, { .02f, .85f } }, kStageBlack * 2, 9);
        lathe(e.k.part(d).of(K::Plaster), d.at(0, .30f, 0), { { .46f, 0 }, { .34f, .35f }, { .14f, .72f }, { .20f, 1.0f }, { .15f, 1.12f }, { .05f, 1.17f }, { 0, 1.24f } }, bolt[(i + 1) % 5], 16);
        lathe(e.k.part(d).of(K::GoldLeaf), d.at(0, .30f, 0), { { .47f, 0 }, { .465f, .04f } }, kGold, 16);
        e.k.solid(d, -.35f, .35f, 0, 1.5f, -.35f, .35f);
    }
    at(e.k.spot(e.at(e.w * .38f + .1f, e.d - 1.95f, ToFar), 0, 0, FolkAct::Kneel, TowerUse::Work, "dress designer"), 10, 19);
    e.troughs(3.2f, 90);
}
void clothesHall(const Den& e) {                                    // two hundred years on hangers, by century and chest
    const int rows = std::max(1, (int)((e.w - 1.8f) / 1.5f));
    for (int i = 0; i < rows; ++i) {
        const Face f = e.at(.9f + (e.w - 1.8f) * ((float)i + .5f) / (float)rows, .5f * (e.d + 1.0f), ToRight);
        const float a = .5f * (e.d - 1.0f) - .5f;
        if (a > .7f) rail(e.k.w, f, -a, a, std::min(16, (int)(a * 5)), (uint32_t)(i * 7 + e.k.n));
    }
    e.k.act(e.front(), .35f * e.w, .7f, TowerAct::Read, "Read the labels sewn in the collars", 35 + e.room, .8f);
    e.troughs(3, 65);
}
void wigs(const Den& e) {
    const Face l = e.left(), t = e.at(.6f * e.w, .6f * e.d, ToDoor);
    static const Vec3 hair[5] = { { .05f, .04f, .03f }, { .48f, .34f, .12f }, { .34f, .10f, .03f }, { .60f, .58f, .54f }, { .16f, .08f, .04f } };
    for (int s = 0; s < 3; ++s) {
        NyPart& q = e.k.part(shifted(l, .5f * l.len));
        bar(q.of(K::Wood), l, 1.4f, l.len - .3f, .82f + .5f * (float)s, .85f + .5f * (float)s, 0, .30f, kOak, 0);
        for (float x = 1.65f; x < l.len - .4f; x += .36f) {
            const Vec3 o = l.at(x, .85f + .5f * (float)s, .16f), c = hair[(int)(x * 9 + (float)s * 2) % 5];
            lathe(q.of(K::Linen), o, { { .06f, 0 }, { .05f, .06f }, { .085f, .14f }, { .09f, .22f }, { .05f, .29f }, { 0, .30f } }, kLinen * .9f, 10);
            ball(q.of(K::Plaster), o + kUp * .22f - l.n * .025f, Vec3(.115f, .11f, .105f), c, 6, 9);
            if ((int)(x * 7) % 3 == 0) ball(q.of(K::Plaster), o + kUp * .34f - l.n * .03f, Vec3(.06f, .06f, .06f), c, 4, 7);
        }
    }
    e.k.solid(l, 1.4f, l.len - .3f, .8f, 2.1f, 0, .30f);
    workplace(e.k, t, Desk::Clerk, false, "wig maker", 9, 18);
    bulbs(e, e.right(), .5f * e.right().len);
    e.k.act(e.right(), .5f * e.right().len, .8f, TowerAct::Read, "Try being a redhead", 36, .8f);
    e.spots(2.4f, 70);
}

// --------------------------------------------------------- words and money ---
void writersRoom(const Den& e) {                                    // eleven people, one joke, a wall of cards
    const Face w = e.front(), t = e.at(.5f * e.w, .55f * e.d, ToDoor);
    const float a = std::min(3.2f, .5f * e.w - 3), c = .5f * w.len;
    crate(e.k.part(t).of(K::Wood), t, -a, a, .71f, .76f, -.75f, .75f, kOak * 1.2f, 0);
    for (float x : { -.8f, .8f }) crate(e.k.part(t).of(K::Wood), t, x * a - .08f, x * a + .08f, 0, .71f, -.5f, .5f, kSlate * 1.6f, kNoFoot);
    e.k.solid(t, -a, a, 0, .76f, -.75f, .75f);
    spotsAround(e.k, t, a, .75f, (int)(2 * a / 1.0f), true, Seat::Shell, kBeacon, FolkAct::SitTalk, TowerUse::Work, "gag writer");
    for (int i = 0; i < 9; ++i) { const float x = -a + .4f + (2 * a - .8f) * (float)i / 8.0f, d = i & 1 ? .35f : -.35f; papers(e.k.part(t).of(K::Paper), t, x, .762f, d, 4, (uint32_t)i); if (i % 3 == 0) mugAt(e.k.part(t).of(K::Paper), t.at(x + .25f, .762f, d * .5f), i ? kPaper : kRed); if (i % 4 == 1) crate(e.k.part(t).of(K::Paper), t, x + .1f, x + .4f, .762f, .80f, -.15f, .15f, kCard, 0); }
    // The season on cards: thirteen columns, holes where nobody has thought of anything.
    NyPart& q = e.k.part(shifted(w, c));
    crate(q.of(K::Wood), w, c - 4.4f, c + 4.4f, .85f, 2.55f, 0, .02f, kOak * .9f, 0);
    static const Vec3 card[4] = { { .66f, .62f, .52f }, { .66f, .56f, .24f }, { .40f, .56f, .62f }, { .62f, .38f, .34f } };
    for (int i = 0; i < 13; ++i) {
        const float x = c - 4.1f + .64f * (float)i;
        char n[4]; std::snprintf(n, sizeof n, "%d", i + 1);
        written(q.of(K::Paper), w, x + .24f, 2.38f, .10f, .4f, n, .024f, kPaper);
        for (int r = 0; r < 6; ++r) if (e.k.g.f() > .05f + .06f * (float)i) { const float y = 2.12f - .23f * (float)r; panel(q.of(K::Plaster), w, x, x + .48f, y, y + .18f, .024f, card[e.k.g.n(4)]); for (int s = 0; s < 3; ++s) panel(q.of(K::Plaster), w, x + .04f, x + e.k.g.in(.2f, .43f), y + .04f + .05f * (float)s, y + .052f + .05f * (float)s, .026f, kSlate); }
    }
    e.k.act(w, c + 1.5f, .85f, TowerAct::Write, "Think of an ending", 33, 1.2f);
    at(e.k.spot(w, c - 1.8f, .85f, FolkAct::ArmsFolded, TowerUse::Work, "head writer", true), 11, 21);
    for (const Face& s : { e.left(), e.right() }) { const Face o = shifted(s, .5f * s.len + (s.o.x == e.left().o.x ? 1.2f : -1.6f), .48f); sofa(e.k.w, o, 2.2f, Vec3(.18f, .28f, .30f)); e.k.spot(o, -.4f, .1f, FolkAct::SitDoze, TowerUse::Work, "gag writer"); }
    for (float x : { .15f, .85f }) { const Face d = e.at(x * e.w, e.d - 2.4f, ToDoor); workplace(e.k, d, Desk::Clerk, true, "script typist", 10, 19); }
    e.spots(2.6f, 65);
    Settler(e, 2);
}
void pairOfWriters(const Den& e) {
    for (float s : { -1.0f, 1.0f }) { const Face f = e.at(.5f * e.w, .60f * e.d + s * .02f, s < 0 ? ToDoor : ToFar); workplace(e.k, f, Desk::Steel, s < 0, "script writer", 11, 20); }
    board(e.k.w, e.left(), .5f * e.d + .3f, 1.05f, std::min(2.4f, e.d - 2.4f), 1.0f, true);
    e.spots(2.4f, 65);
}
void agentRoom(const Den& e) {                                      // faces to the ceiling; the best of them is always out
    const Face l = e.left(), r = e.right(), d = e.at(.55f * e.w, .66f * e.d, ToDoor);
    for (int i = 0; i < (int)((l.len - 1.9f) / .5f); ++i) for (int j = 0; j < 3; ++j) {
        const float x = 1.6f + .5f * (float)i, y = 1.02f + .52f * (float)j;
        NyPart& q = e.k.part(shifted(l, x));
        bar(q.of(K::Wood), l, x - .2f, x + .2f, y, y + .47f, 0, .015f, kStageBlack * 2, 0);
        const float s = e.k.g.in(.18f, .42f);
        panel(q.of(K::Plaster), l, x - .18f, x + .18f, y + .02f, y + .45f, .018f, Vec3(s, s, s * .97f));
        const Vec3 skin = Vec3(.52f, .50f, .47f) * e.k.g.in(.5f, 1.1f), hair = Vec3(.05f, .05f, .05f) * e.k.g.in(.6f, 6.0f);
        ball(q.of(K::Plaster), l.at(x, y + .05f, .016f), Vec3(.13f, .10f, .010f), kStageBlack * 2.5f, 4, 10); ball(q.of(K::Plaster), l.at(x, y + .29f, .018f), Vec3(.078f, .10f, .012f), hair, 4, 10); ball(q.of(K::Plaster), l.at(x, y + .255f, .022f), Vec3(.060f, .078f, .014f), skin, 4, 10);
    }
    workplace(e.k, d, Desk::Boss, false, "theatrical agent", 10, 18);
    if (r.len > 3.8f) { for (int i = 0; i < std::min(3, (int)((r.len - 1.8f) / .7f)); ++i) { const Face c = shifted(r, .8f + .7f * (float)i, .45f); chair(e.k.part(c), c, Seat::Slat, kBeacon); e.k.spot(c, 0, 0, i & 1 ? FolkAct::SitBook : FolkAct::Sit, TowerUse::Wait, "actor"); } }
    e.k.act(d, 0, .75f, TowerAct::Knock, "Say you can also dance", 140 + e.room, .8f);
    e.spots(2.3f, 65);
}
void songPlugger(const Den& e) {
    const Face p = e.at(1.25f, .6f * e.d, ToRight), r = e.right(), d = e.at(.68f * e.w, .68f * e.d, ToDoor);
    piano(e.k.w, turnedBack(p), false);
    e.k.act(p, 0, .85f, TowerAct::Piano, "Try the song nobody bought", 20 + e.room, .8f);
    if (e.w > 4) workplace(e.k, d, Desk::Clerk, false, "song publisher", 10, 18);
    stock(e.k.w.h, r, .4f, r.len - 1.4f, .7f, 4, .36f, .30f, Goods::Papers, kOak);
    e.spots(2.3f, 65);
}
void agentFloor(Storey& k, const StudioLooks& l, const Ring& r, bool music) {
    int a = k.n * 3;
    for (int w = 0; w < 4; ++w) {
        std::vector<Put> row;
        const int n = w & 1 ? 1 : w ? 5 : 6;
        for (int i = 0; i < n; ++i) {
            const int kind = k.g.n(6);
            Furnish f = music ? (kind < 3 ? Furnish(songPlugger) : kind == 3 ? pairOfWriters : kind == 4 ? officeFor("song publisher", true) : agentRoom)
                              : (kind < 3 ? Furnish(agentRoom) : kind == 3 ? waiting(kBeacon, "Leave your photograph") : kind == 4 ? officeFor("theatrical agent", true) : Furnish(props));
            row.push_back({ k.g.in(.85f, 1.3f), music ? kMusic[a % 8] : kAgents[a % 12], f, k.g.chance(.5f) ? &l.office : &l.green, 1, k.g.chance(.12f) });
            ++a;
        }
        strip(k, r, w, l.door, row);
    }
    inside(k, r, l.door, { 1, "Coffee", pantry(kSage), &l.plain }, { 1, "Copies", plain(copyRoom), &l.plain });
}
void showPosters(Storey& k, const Face& f, float x0, float x1, uint32_t seed) {
    static const Vec3 ground_[5] = { { .10f, .14f, .30f }, { .52f, .34f, .08f }, { .38f, .07f, .06f }, { .08f, .28f, .28f }, { .26f, .10f, .28f } };
    const int n = std::max(1, (int)((x1 - x0) / 1.35f));
    for (int i = 0; i < n; ++i) {
        const float x = lerpf(x0, x1, ((float)i + .5f) / (float)n);
        const int s = (i + (int)seed) % 10;
        NyPart& q = k.part(shifted(f, x));
        Mesh& p = q.of(K::Plaster);
        bar(q.of(K::Bronze), f, x - .52f, x + .52f, .92f, 2.42f, 0, .04f, kBrass, 0);
        panel(p, f, x - .48f, x + .48f, .96f, 2.38f, .043f, ground_[s % 5]);
        if (s % 3 == 0) { rod(p, f.at(x, 1.72f, .044f), f.at(x, 1.72f, .048f), .32f, .32f, ground_[(s + 1) % 5] * 1.6f, 24); ball(p, f.at(x, 1.42f, .05f), Vec3(.24f, .20f, .012f), kStageBlack, 4, 14); ball(p, f.at(x, 1.76f, .052f), Vec3(.115f, .15f, .014f), Vec3(.52f, .36f, .25f), 5, 14); ball(p, f.at(x, 1.87f, .05f), Vec3(.13f, .08f, .018f), kStageBlack * 1.5f, 4, 12); }
        else if (s % 3 == 1) for (int j = 0; j < 7; ++j) { const float a = -.9f + .3f * (float)j; tri(p, f.n, f.at(x, 1.28f, .046f), f.at(x + .85f * std::sin(a - .07f) * .52f, 1.28f + .95f * std::cos(a - .07f), .046f), f.at(x + .85f * std::sin(a + .07f) * .52f, 1.28f + .95f * std::cos(a + .07f), .046f), ground_[(s + 2) % 5] * 1.7f); }
        else for (int j = 0; j < 3; ++j) { ball(p, f.at(x - .26f + .26f * (float)j, 1.50f + .08f * (float)(j == 1), .05f), Vec3(.13f, .17f, .012f), ground_[(s + j) % 5] * 1.7f, 4, 12); ball(p, f.at(x - .26f + .26f * (float)j, 1.76f + .08f * (float)(j == 1), .05f), Vec3(.08f, .10f, .014f), Vec3(.54f, .38f, .27f), 4, 12); }
        written(p, f, x, 1.06f, .15f, .86f, kShows[s], .056f, kPaper);
        panel(q.glow, f, x - .40f, x + .40f, 2.44f, 2.47f, .06f, kWarm * .8f);
    }
}
void salesHall(const Den& e) {
    DeskField q;
    q.what = "air time salesman"; q.most = 40; q.wide = 1.5f; q.partitions = true; q.cloth = kBeacon * .8f;
    e.desks(1.6f, e.w - 1.6f, 4.6f, e.d - .8f, ToDoor, q);
    // The week in half hours: sold, promised, and Tuesday.
    const Face w = e.front();
    const float c = .5f * w.len;
    NyPart& p = e.k.part(shifted(w, c));
    bar(p.of(K::Varnished), w, c - 3.6f, c + 3.6f, .85f, 2.55f, 0, .025f, kWalnut, 0);
    static const char* const day[7] = { "MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN" };
    for (int i = 0; i < 7; ++i) {
        const float x = c - 3.45f + 1.0f * (float)i;
        written(p.of(K::Paper), w, x + .45f, 2.36f, .12f, .8f, day[i], .03f, kPaper);
        for (int r = 0; r < 10; ++r) panel(p.of(K::Paper), w, x, x + .92f, .92f + .14f * (float)r, 1.045f + .14f * (float)r, .028f, e.k.g.chance(i == 1 ? .2f : .8f) ? (e.k.g.chance(.7f) ? kBeacon : kGold) : kPaper * .8f);
    }
    e.k.act(w, c, .85f, TowerAct::Read, "See what a minute costs", 37, 1.2f);
    e.troughs(3.2f, 85);
}
void screening(const Den& e) {                                      // twenty seats and a beam of light
    const bool deep = e.d >= e.w;
    const Face s = deep ? e.farWall() : e.left();
    const float c = .5f * s.len + (deep ? 0 : .3f), a = std::min(2.2f, .5f * s.len - .9f);
    NyPart& q = e.k.part(shifted(s, c, .9f));
    const Face f = deep ? shifted(s, 0, .3f) : s;
    crate(q.of(K::Plaster), f, c - a - .1f, c + a + .1f, .75f, 2.65f, .02f, .06f, kStageBlack, 0); panel(q.glow, f, c - a, c + a, .85f, 2.55f, .063f, Vec3(.26f, .30f, .34f));
    for (int i = 0; i < 9; ++i) panel(q.glow, f, c - a + 2 * a * (float)i / 9.0f, c - a + 2 * a * (float)(i + 1) / 9.0f, .85f, .95f + .16f * (float)((i * 5) % 7), .066f, Vec3(.05f, .06f, .09f));
    ball(q.glow, f.at(c + .4f * a, 2.1f, .066f), Vec3(.16f, .16f, .004f), Vec3(.60f, .58f, .46f), 4, 16);
    const float deepest = deep ? e.d : e.w;
    for (int j = 0; j < 3; ++j) {
        const float d = 2.9f + 1.05f * (float)j;
        if (d > deepest - 1.6f) break;
        const Face row = turnedBack(shifted(s, c, d));
        const Face looks_{ row.o, row.r, row.n, 0 };
        tipSeats(e.k.w, looks_, -a, a, kRed * .7f, kWalnut, false);
        for (float x = -a + .3f; x < a; x += 1.12f) if (e.k.g.chance(.5f)) { TowerSpot& t = e.k.spot(looks_, x, 0, FolkAct::SitCrossed, TowerUse::Meet, "seeing the first cut"); t.seat = .45f; }
    }
    e.k.act(turnedBack(shifted(s, c, 2.1f)), 0, 0, TowerAct::Computer, "Watch the pilot nobody bought", 72, .9f);
    e.lamp(deep ? .5f * e.w : 1.6f, 1.7f, deep ? e.d - 1.6f : .5f * e.d, 40, 7, Vec3(.6f, .75f, 1.0f));
    e.spots(3, 26);
}
void execOffice(const Den& e) {
    const Face d = e.at(.62f * e.w, e.d - 2.5f, ToDoor), l = e.left();
    workplace(e.k, d, Desk::Boss, false, "vice president", 10, 17, 2.1f);
    e.k.act(d, 0, .8f, TowerAct::Knock, "Pitch a show about lifts", 180 + e.room, .8f);
    // Three sets side by side: ours and both of theirs.
    NyPart& q = e.k.part(shifted(l, .5f * l.len + .5f));
    const float c = .5f * l.len + .5f;
    bar(q.of(K::Varnished), l, c - 1.2f, c + 1.2f, 0, 1.35f, .05f, .5f, kWalnut * 1.7f, kNoFoot);
    for (int i = 0; i < 3; ++i) monitorOn(e.k.w, l, c + .78f * (float)(i - 1), .72f, .64f, .502f, (i * 2 + e.room) % 5);
    e.k.solid(l, c - 1.2f, c + 1.2f, 0, 1.35f, 0, .52f);
    const Face r = shifted(e.right(), .42f * e.right().len, .48f);
    sofa(e.k.w, r, 2.0f, Vec3(.46f, .38f, .26f));
    for (float x : { -.5f, .5f }) e.k.spot(r, x, .1f, x < 0 ? FolkAct::SitTalk : FolkAct::SitCrossed, TowerUse::Meet, "man with an idea");
    e.spots(2.4f, 65);
}
void partyRoom(const Den& e) {                                      // where a show is born and, later, forgiven
    const float c = .5f * e.w;
    BarLook b;
    b.stools = 7; b.body = kBeacon * .8f; b.top = kStageBlack * 2; b.seat = kLinen * .8f;
    const Face f = e.right();
    const float len = std::min(e.d - 5.0f, 6.0f);
    barCounter(e.k.w, shifted(f, 0, 2.1f), .8f, .8f + len, b, "at the bar");
    at(e.k.spot(f, .8f + .5f * len, .95f, FolkAct::Counter, TowerUse::Work, "barman"), 16, 2, 1.08f);
    e.k.act(shifted(f, 0, 2.1f), .8f + .5f * len, 1.0f, TowerAct::Vend, "Take what the stars are having", 11, 1.1f);
    const int groups = e.w > 30 ? 5 : 3;
    for (int i = 0; i < groups; ++i) {
        const float x = c - 1.1f + 5.2f * ((float)i - .5f * (float)(groups - 1));
        if (i % 2 == 0) e.rug(x - 2.2f, x + 2.2f, .55f * e.d - 2.4f, .55f * e.d + 2.4f, Vec3(.40f, .32f, .20f), i % 4 ? kBeacon : kBeaconBlue * 1.6f);
        for (float s : { -1.0f, 1.0f }) { const Face o = e.at(x, .55f * e.d + s * 1.5f, s < 0 ? ToFar : ToDoor); sofa(e.k.w, o, 2.1f, i & 1 ? kBeacon : Vec3(.50f, .44f, .34f)); for (float t : { -.5f, .5f }) e.k.spot(o, t, .1f, t * s < 0 ? FolkAct::SitDrink : FolkAct::SitTalk, TowerUse::Meet, "at the party"); }
        const Vec3 g = e.k.t.inPlan(e.p(x, 0, .55f * e.d));
        lowTable(e.k, g.x, g.z, .5f, .35f, kStageBlack * 2);
    }
    const Face p = e.at(2.2f, e.d - 2.6f, ToRight), w = e.front();
    piano(e.k.w, turnedBack(p), true);
    e.k.act(p, 0, .85f, TowerAct::Piano, "Play until they stop talking", 2, .8f);
    goldDiscs(e.k, w, .5f * w.len - 4.6f, .5f * w.len + 4.6f, 1.35f);
    for (int i = 0; i < 5; ++i) e.k.spot(e.at(c - 5.5f + 2.7f * (float)i, 2.5f + .4f * (float)(i % 2), i & 1 ? ToLeft : ToRight), 0, 0, i & 1 ? FolkAct::Talk : FolkAct::Cup, TowerUse::Meet, "at the party");
    for (float x : { -.28f, 0.0f, .28f }) { const Vec3 g = e.k.t.inPlan(e.p(c + x * e.w, 0, .5f * e.d)); pendant(e.k.w.h, e.k.w.h.at(g.x, e.k.box(e.room).y1, g.z), .55f, .42f, Light::Sputnik, 120); }
}

void sceneryFloor(Storey& k, const StudioLooks& l, const Ring& r) {
    RoomLook shop = l.plain; shop.bare = true; shop.f.dress.dado = 1.2f; shop.f.dress.dadoCol = kBeaconBlue * 2;
    frontHall(k, r, l.heavy, { 1, "Scenery dock", paintShop, &shop }, lined({ 1, "Props", props, &l.plain }), { 1, "Designers", pairOfWriters, &l.work }, false);
    strip(k, r, 1, l.heavy, { { 1, "Timber", store(0), &shop } });
    strip(k, r, 2, l.door, { lined({ 1.1f, "Props A to M", props, &l.plain }), { 1.1f, "Props N to Z", props, &l.plain }, { 1, "Models", pairOfWriters, &l.work }, { 1, "Furniture", store(0), &l.plain }, { 1, "Paint", store(3), &l.plain }, { 1, "Carpenters", changing(kBeacon), &l.plain } });
    strip(k, r, 3, l.heavy, { { 1, "Flowers of silk", props, &l.plain } });
    inside(k, r, l.heavy, { 1, "Lamp store", store(0), &l.plain }, { 1, "Switchboard", plain(switchRoom), &l.plain, 1, true });
}
void wardrobeFloor(Storey& k, const StudioLooks& l, const Ring& r) {
    frontHall(k, r, l.door, { 1, "Sewing room", sewing, &l.work }, { 1, "Fitting", [](const Den& e) { barreMirror(e.k, e.left(), 1.4f, std::min(4.6f, e.d - .5f)); rail(e.k.w, e.at(e.w - .8f, .5f * e.d, ToLeft), -1.2f, 1.2f, 9, 5); const Face c = e.at(.5f * e.w, .5f * e.d, ToLeft); lathe(e.k.part(c).of(K::Wood), c.o, { { .55f, 0 }, { .55f, .16f }, { 0, .16f } }, kOak, 20); e.k.solid(c, -.45f, .45f, 0, .16f, -.45f, .45f); at(e.k.spot(shifted(c, 0, 0, .16f), 0, 0, FolkAct::OnHips, TowerUse::Wait, "being fitted"), 10, 18); at(e.k.spot(c, 0, -.95f, FolkAct::Kneel, TowerUse::Work, "tailor"), 10, 18); e.spots(2.3f, 75); }, &l.live }, { 1, "Costume designer", officeFor("dress designer", true, false), &l.office }, false);
    strip(k, r, 1, l.door, { { 1, "Make-up school", makeUp, &l.work } });
    strip(k, r, 2, l.door, { lined({ 1.1f, "Wigs", wigs, &l.work }), { 1.4f, "Clothes before 1900", clothesHall, &l.plain }, { 1.4f, "Clothes since", clothesHall, &l.plain }, { 1, "Shoes and hats", props, &l.plain }, { 1, "Laundry", store(3), &l.tiled } });
    strip(k, r, 3, l.door, { { 1, "Uniforms", clothesHall, &l.plain } });
    inside(k, r, l.door, { 1, "Make-up", makeUp, &l.work }, { 1, "Jewels of glass", store(2), &l.plain });
}
void commissaryFloor(Storey& k, const StudioLooks& l, const Ring& r) {
    RoomLook eat = l.work; eat.f.ground = Ground::Checks; eat.f.fa = Vec3(.54f, .50f, .42f); eat.f.fb = kBeacon * .7f; eat.f.grain = .5f; eat.zone = TowerZone::Visitors;
    strip(k, r, 0, l.door, { { 1.3f, "Directors' table", [](const Den& e) { const Face t = e.at(.5f * e.w, .55f * e.d, ToDoor); cloche(e.k.w, t, 1.0f, kLinen, 6, kBeacon, true); showPosters(e.k, e.left(), 1.5f, e.d - .5f, 2); e.spots(2.2f, 65); }, &l.rich }, { 4, "The commissary", [](const Den& e) { canteen(e.k, e.room, e.way, true); }, &eat, 2 }, { 1.3f, "Coffee bar", greenRoom, &l.green } });
    strip(k, r, 1, l.door, { { 1, "Extras", waiting(kBeacon, "Ask if they need a crowd"), &l.work } });
    strip(k, r, 2, l.door, { { 1, "Nurse", officeFor("nurse", false, false, 8, 22), &l.tiled }, { 1, "Autographs", plain(mailRoom), &l.work }, { 1.2f, "Tours meet here", waiting(kSage, "Join the tour"), &l.work }, { 1, "Animals", [](const Den& e) {            // kennels for whoever has a scene today
        const Face f = e.left(); for (int i = 0; 2.6f + 1.05f * (float)i < f.len; ++i) for (int j = 0; j < 2; ++j) { const float x = 2.0f + 1.05f * (float)i, y = .05f + 1.0f * (float)j; NyPart& q = e.k.part(shifted(f, x)); for (float s : { -.5f, .47f }) bar(q.of(K::Wood), f, x + s, x + s + .03f, y, y + .95f, 0, .8f, kOak, 0); bar(q.of(K::Wood), f, x - .5f, x + .5f, y + .92f, y + .95f, 0, .8f, kOak, 0); bar(q.of(K::Plaster), f, x - .46f, x + .46f, y, y + .08f, .02f, .76f, Vec3(.56f, .44f, .18f), 0); for (int b = 0; b < 9; ++b) beam(q.of(K::Metal), f.at(x - .44f + .11f * (float)b, y + .06f, .79f), f.at(x - .44f + .11f * (float)b, y + .92f, .79f), .008f, kSteel); if ((i + j) % 2 == 0) { const Vec3 fur = i & 1 ? Vec3(.46f, .30f, .14f) : Vec3(.60f, .56f, .48f); ball(q.of(K::Plaster), f.at(x, y + .20f, .4f), Vec3(.26f, .13f, .15f), fur, 6, 10); ball(q.of(K::Plaster), f.at(x + .26f, y + .26f, .5f), Vec3(.10f, .09f, .10f), fur, 5, 8); ball(q.of(K::Plaster), f.at(x + .29f, y + .23f, .59f), Vec3(.04f, .035f, .05f), fur * .5f, 4, 6); } }
        e.k.solid(f, 1.45f, f.len - .1f, 0, 2.0f, 0, .82f); e.k.act(f, 2.0f, 1.2f, TowerAct::Visit, "Say hello to the wonder dog", 1, .8f); at(e.k.spot(f, 2.9f, 1.25f, FolkAct::Kneel, TowerUse::Work, "animal trainer", true), 9, 18); e.troughs(3, 70); }, &l.plain }, { 1, "Cooks", changing(kBeacon), &l.plain } });
    strip(k, r, 3, l.door, { { 1, "Kitchen store", store(3), &l.plain } });
    inside(k, r, l.door, { 1, "Cold store", store(3), &l.plain }, { 1, "Dry store", store(0), &l.plain });
}
void writersFloor(Storey& k, const StudioLooks& l, const Ring& r) {
    frontHall(k, r, l.door, { 1, "Writers' room", writersRoom, &l.work }, { 1, "Head writer", officeFor("head writer", true, false, 11, 21), &l.office }, { 1, "Producer", officeFor("producer", true, false, 11, 21), &l.office }, false);
    strip(k, r, 1, l.door, { { 1, "Read through", meeting(kOak * 1.2f, kBeacon, false), &l.office } });
    strip(k, r, 2, l.door, { lined({ 1, "The Lodgers", pairOfWriters, &l.work }), { 1, "Harbour Patrol", pairOfWriters, &l.work }, { 1, "Mrs Plum", pairOfWriters, &l.work }, { 1, "Doctor at Night", pairOfWriters, &l.work }, bare({ 1, "Screening", screening, &l.stage }), { 1, "Censor", officeFor("censor", false, false), &l.office } });
    strip(k, r, 3, l.door, { { 1, "Couches", greenRoom, &l.green } });
    inside(k, r, l.door, { 1, "Coffee", pantry(kBeacon), &l.plain }, { 1, "Copies", plain(copyRoom), &l.plain });
}
void salesFloor(Storey& k, const StudioLooks& l, const Ring& r) {
    frontHall(k, r, l.door, { 1, "Air time", salesHall, &l.work }, { 1, "Sales manager", officeFor("sales manager", true), &l.office }, lined(bare({ 1, "Screening", screening, &l.stage })), false);
    strip(k, r, 1, l.door, { { 1, "Sponsors", waiting(kBeacon, "Ask to buy a minute"), &l.green } });
    strip(k, r, 2, l.door, { lined({ 1, "Soap", execOffice, &l.office }), { 1.2f, "Meeting", meeting(kOak * 1.2f, kBeacon, true), &l.office }, { 1, "Viewers counted", pairOfWriters, &l.work }, { 1, "Jingles", songPlugger, &l.live }, { 1, "Contracts", officeFor("contracts man", false), &l.office } });
    strip(k, r, 3, l.door, { { 1, "Accounts", pairOfWriters, &l.work } });
    inside(k, r, l.door, { 1, "Coffee", pantry(kBeacon), &l.plain }, { 1, "Copies", plain(copyRoom), &l.plain });
}
void vacantFloor(Storey& k, const StudioLooks& l, const Ring& r) {      // a school of mime was here; it left without a word
    RoomLook e_ = l.plain; e_.f.dress.wall = kInstitute * .7f; e_.f.ground = Ground::Boards; e_.f.fa = kOak * .6f; e_.f.fb = kOak * .45f; e_.f.grain = .14f;
    const Furnish left = [](const Den& e) {
        const Face l_ = e.left();
        if (l_.len > 4 && e.k.g.chance(.6f)) mirrorOn(e.k.w, l_, 1.5f, 3.0f, .15f, 2.3f, kSteel);
        crates(e.k.w, e.right(), .9f, .55f, 1 + e.k.g.n(2), 1 + e.k.g.n(3), kCard, (uint32_t)e.room);
        const Face c = e.at(.5f * e.w, .55f * e.d, e.k.g.n(4)); chair(e.k.part(c), c, Seat::Slat, kOak); e.k.solid(c, -.2f, .2f, 0, .45f, -.2f, .2f);
        e.k.act(c, 0, .8f, TowerAct::Read, "Read the note on the chair", 400 + e.room, .8f);
        if (e.w * e.d > 60) e.k.spot(e.at(.3f * e.w, .35f * e.d, ToFar), 0, 0, FolkAct::Stand, TowerUse::Patrol, "night guard");
        e.dish(.5f * e.w, .5f * e.d, 65, kIron, .6f); };
    strip(k, r, 0, l.door, { bare(whole({ 1, "To let", left, &e_ })), bare(whole({ 2, "To let", left, &e_, 2 })), bare(whole({ 1.3f, "To let", left, &e_ })) });
    for (int w = 1; w < 4; ++w) { std::vector<Put> row{ bare(whole({ 1, "To let", left, &e_ })) }; if (w == 2) { row.push_back(bare(whole({ 1.4f, "To let", left, &e_ }))); row.push_back(bare(whole({ 1, "To let", left, &e_ }))); } strip(k, r, w, l.door, row); }
}
void plantFloor(Storey& k, const StudioLooks& l, const Ring& r) {
    RoomLook works = l.plain; works.bare = true;
    const Furnish m = plain(plantRoom);
    strip(k, r, 0, l.heavy, { bare({ 1.2f, "Boilers", m, &works }), bare({ 1.8f, "Silent air", m, &works }), { 1, "Current for the lamps", plain(switchRoom), &works, 1, true }, { 1, "Engineers", [](const Den& e) { canteen(e.k, e.room, e.way, false); }, &l.plain } });
    strip(k, r, 1, l.heavy, { bare({ 1, "Pumps", m, &works }) });
    strip(k, r, 2, l.heavy, { bare({ 1, "Water", m, &works }), bare({ 1.4f, "Fans", m, &works }), { 1, "Stores", store(0), &works }, { 1, "Batteries", plain(switchRoom), &works, 1, true } });
    strip(k, r, 3, l.heavy, { bare({ 1, "Aerial cables", m, &works }) });
}
void execFloor(Storey& k, const StudioLooks& l, const Ring& r) {
    strip(k, r, 0, l.fine, { lined({ 1, "Programmes", execOffice, &l.rich }), { 1, "Drama", execOffice, &l.rich }, { 1.5f, "Schedule", [](const Den& e) { meetingRoom(e.k, e.room, e.way, kWalnut * 1.7f, kBeacon, true); showPosters(e.k, e.left(), 1.6f, e.d - .6f, 5); }, &l.rich }, { 1, "Light entertainment", execOffice, &l.rich }, lined({ 1, "News", execOffice, &l.rich }) });
    strip(k, r, 1, l.fine, { bare({ 1, "Screening", screening, &l.stage }) });
    strip(k, r, 2, l.fine, { { 1, "Treasurer", officeFor("treasurer", true), &l.office }, { 1, "Lawyers", officeFor("lawyer", true, false), &l.office }, { 1.2f, "Secretaries", [](const Den& e) { DeskField q; q.what = "secretary"; q.desk = Desk::Clerk; e.desks(.8f, e.w - .8f, 1.8f, e.d - .6f, ToDoor, q); e.troughs(3, 75); }, &l.office }, { 1, "Apologies", officeFor("press officer", false), &l.office }, lined({ 1, "Engineering", execOffice, &l.office }) });
    strip(k, r, 3, l.fine, { { 1, "Waiting", waiting(Vec3(.46f, .38f, .26f), "Say you have an appointment"), &l.rich } });
    inside(k, r, l.fine, { 1, "Pantry", pantry(kWalnut * 1.5f), &l.plain }, { 1, "Copies", plain(copyRoom), &l.plain });
}
void chairmanFloor(Storey& k, const StudioLooks& l, const Ring& r) {
    RoomLook wet = l.tiled; wet.zone = TowerZone::Private; wet.f.dress.wall = kMarble; wet.f.dress.skin = K::Marble;
    frontHall(k, r, l.fine, { 1, "The lantern room", partyRoom, &l.rich }, { 1, "The chairman", [](const Den& e) {
        execOffice(e); const Face w = e.front(); painting(e.k.w.h, w, .75f * w.len, 1.3f, .9f, 1.1f, Picture::Portrait, kGold); e.k.act(w, .75f * w.len, .75f, TowerAct::Safe, "Look behind the founder", 4, .7f); }, &l.rich }, lined({ 1, "Trophies", [](const Den& e) {
        const Face f = e.right(); for (int s = 0; s < 4; ++s) { bar(e.k.part(shifted(f, .5f * f.len)).of(K::Wood), f, .5f, f.len - 1.5f, .5f + .5f * (float)s, .53f + .5f * (float)s, 0, .34f, kWalnut * 1.6f, 0); for (float x = .8f; x < f.len - 1.6f; x += .46f) { const Vec3 o = f.at(x, .53f + .5f * (float)s, .18f); lathe(e.k.part(shifted(f, x)).of(K::Metal), o, { { .07f, 0 }, { .07f, .05f }, { .02f, .06f }, { .03f, .20f }, { .05f, .27f }, { .015f, .33f }, { .04f, .37f }, { 0, .41f } }, (int)(x * 5 + (float)s) % 3 ? kGold * 1.5f : kChrome, 11); } }
        e.k.solid(f, .5f, f.len - 1.5f, .4f, 2.1f, 0, .34f); e.k.act(f, .4f * f.len, .8f, TowerAct::Read, "Read who came second", 38, .9f); goldDiscs(e.k, e.left(), 1.5f, e.d - .5f, 1.3f); e.spots(2.2f, 70); }, &l.rich }), false);
    strip(k, r, 1, l.fine, { bare({ 1, "Private cinema", screening, &l.stage }) });
    strip(k, r, 2, l.fine, { home(lined({ 1.2f, "A room for the night", [](const Den& e) { const Face h = shifted(e.left(), std::min(e.d - 1.3f, .55f * e.d + .4f)); bed(e.k.w, h, Bed::Hotel, kBeacon * .7f); at(e.k.spot(h, 1.15f, 1.2f, FolkAct::Sit, TowerUse::Bed, "the chairman"), 1, 7); e.k.act(h, -1.2f, 1.2f, TowerAct::Bed, "Sleep off the party", 2, .8f); painting(e.k.w.h, e.right(), .5f * e.right().len - .3f, 1.2f, 1.2f, .8f, Picture::Discs, kGold); e.spots(2.4f, 50); }, &l.rich, 1, true })), home({ .7f, "Bath", [](const Den& e) { bathroom(e.k, e.room, e.way, kMarble); }, &wet }), { 1.4f, "Dining room", meeting(kWalnut * 1.8f, kBeacon, false), &l.rich }, { 1, "Kitchen", pantry(kWalnut * 1.5f), &l.plain }, { 1, "Secretary", officeFor("private secretary", false), &l.office } });
    strip(k, r, 3, l.fine, { { 1, "Waiting", waiting(Vec3(.46f, .38f, .26f), "Ask for five minutes"), &l.rich } });
    inside(k, r, l.fine, { 1, "Cloaks", store(1), &l.plain }, { 1, "Wine", store(3), &l.plain });
}

// ------------------------------------------------------------ the way in ---
void groundOf(Storey& k) {
    const StudioLooks l = looks(k);
    GroundLook g;
    g.lobby = look(Vec3(.56f, .50f, .40f), Ground::Checks, Vec3(.50f, .46f, .38f), kBeaconBlue * 2, TowerZone::Public);
    g.lobby.f.grain = 1.0f; g.lobby.f.dress.dado = 1.0f; g.lobby.f.dress.dadoCol = kBeaconBlue * 2; g.lobby.f.dress.dadoSkin = K::Stone; g.lobby.f.dress.crown = .2f; g.lobby.f.dress.crownOut = .16f; g.lobby.f.dress.trim = kBeacon; g.lobby.ambient = .36f; g.lobby.muffle = .45f;
    g.hall = l.plain; g.hall.zone = TowerZone::Staff; g.back = l.plain;
    g.left = "Tickets"; g.right = "The Beacon Shop";
    g.leftLook = l.work; g.leftLook.zone = TowerZone::Public; g.rightLook = l.work; g.rightLook.zone = TowerZone::Public;
    g.metal = kBrass; g.art = true;
    const GroundPlan p = groundFloor(k, g, { "Guards", "Fan mail", "Pages", "Switchboard" });
    Storey::Services s = washrooms(k, l.tiled, l.lobby, l.stair);
    s.look.zone = TowerZone::Public; s.metal = kBrass; s.art = true;
    k.core(s);
    const Box3 b = k.box(p.lobby);
    const Face back = k.wall(p.lobby, 2), side = k.wall(p.lobby, 3), other = k.wall(p.lobby, 1);
    // The beacon itself: a tower of brass with a light on top, turned towards whoever comes in.
    const Face c = k.at(k.cu, b.v0 + 6.2f, kToFront);
    NyPart& q = k.part(c);
    lathe(q.of(K::Stone), c.o, { { 1.1f, 0 }, { 1.1f, .38f }, { .95f, .45f }, { 0, .45f } }, kBeaconBlue * 1.6f, 8);
    for (int i = 0; i < 4; ++i) {
        const float a = HALF_PI * ((float)i + .5f), n = HALF_PI * ((float)i + 1.5f);
        const Vec3 d = c.r * std::sin(a) + c.n * std::cos(a), d2 = c.r * std::sin(n) + c.n * std::cos(n);
        beam(q.of(K::Bronze), c.at(0, .45f, 0) + d * .62f, c.at(0, 2.55f, 0) + d * .16f, .03f, kBrass * 1.2f);
        for (int j = 0; j < 4; ++j) {
            const float y = .5f * (float)j, r0 = .62f - .22f * y, r1 = .62f - .22f * (y + .5f);
            beam(q.of(K::Bronze), c.at(0, .45f + y, 0) + d * r0, c.at(0, .95f + y, 0) + d2 * r1, .014f, kBrass);
            beam(q.of(K::Bronze), c.at(0, .95f + y, 0) + d * r1, c.at(0, .95f + y, 0) + d2 * r1, .014f, kBrass);
        }
    }
    ball(q.glow, c.at(0, 2.72f, 0), Vec3(.20f, .20f, .20f), Vec3(1.0f, .58f, .20f), 9, 14);
    for (int i = 0; i < 3; ++i) for (int j = 0; j < 20; ++j) { const float r0 = .34f + .14f * (float)i, a = TWO_PI * (float)j / 20.0f, n = TWO_PI * (float)(j + 1) / 20.0f; beam(q.glow, c.at(r0 * std::sin(a), 2.72f + r0 * std::cos(a), 0), c.at(r0 * std::sin(n), 2.72f + r0 * std::cos(n), 0), .008f, kBeacon * (1.3f - .3f * (float)i)); }
    k.solid(c, -.85f, .85f, 0, 2.5f, -.85f, .85f, Surface::Metal); k.lamp(k.cu, 2.2f, b.v0 + 6.2f, 110, 9, Vec3(1.0f, .6f, .28f));
    // The queue for tonight: four turns of rope and a page who counts.
    const float qx = b.u0 + 2.2f, qv = b.v0 + 5.0f;
    for (int i = 0; i < 4; ++i) { const float v = qv + 1.25f * (float)i, in = i & 1 ? .9f : 0.0f; std::vector<Vec3> posts; for (int j = 0; j < 4; ++j) posts.push_back(k.at(qx + in + 1.45f * (float)j, v, kToFront).o); ropeLine(k.w, posts, kBeacon); }
    for (int i = 0; i < 11; ++i) { const int row = i / 4; const float u = qx + .9f + 1.15f * (float)(i % 4); at(k.spot(k.at(u, qv + .62f + 1.25f * (float)row, i % 3 ? kToFront : 0), 0, 0, i % 4 == 0 ? FolkAct::Phone : i % 4 == 1 ? FolkAct::Talk : i % 4 == 2 ? FolkAct::Bags : FolkAct::Wait, TowerUse::Wait, "queueing for the show"), 15, 20); }
    signOver(k.w, side, k.x(p.lobby, 3, qv + 2.0f), 2.75f, .2f, "TONIGHT  THE LATE LAMP", kBeaconBlue, kBeacon * 1.6f, true);
    showPosters(k, side, .5f, std::min(side.len - .6f, 8.4f), 0); showPosters(k, other, std::max(3.6f, other.len - 11.0f), other.len - .6f, 5);
    k.act(side, 4.4f, .95f, TowerAct::Read, "Look what is on this season", 39, 1.2f);
    k.spot(other, other.len - 5.0f, 1.0f, FolkAct::Gaze, TowerUse::Gaze, "visitor", true); k.spot(c, -1.7f, 1.5f, FolkAct::Photo, TowerUse::Gaze, "visitor", true);
    guardDesk(k, k.at(k.cu + 6.6f, k.core0 - 3.2f, kToFront), 3.0f, kBeacon, kBeaconBlue * 2);
    directory(k, back, k.x(p.lobby, 2, k.cu - 4.95f), kBrass);
    turnstiles(k, k.cu - 4.6f, k.cu - .2f, k.core0 - 1.6f, kBrass);
    onAir(k, back, k.x(p.lobby, 2, k.cu + 4.2f), 2.75f, true);
    newsstand(k, other, .8f, 3.2f);
    for (float u : { -8.0f, 8.0f }) pendant(k.w.h, k.w.h.at(k.cu + u, b.y1 - .05f, .5f * (b.v0 + b.v1)), .55f, .5f, Light::Sputnik, 200);
    pendant(k.w.h, k.w.h.at(k.cu, b.y1 - .05f, b.v0 + 11.8f), .45f, .4f, Light::Sputnik, 160);
    if (p.left >= 0) {                                              // tickets: free, all gone, try Tuesday
        const Den e(k, p.left, 1, 0);
        const Face f = e.farWall();
        const float len = std::min(f.len - 5.0f, 9.0f), x0 = 2.4f;
        guichet(k.w, shifted(f, 0, 2.2f), x0, x0 + len, 5, kBeacon, kBrass, kBeaconBlue * 2, 2.3f);
        for (int i = 0; i < 5; ++i) { const float x = x0 + len * ((float)i + .5f) / 5.0f; if (i != 2) at(k.spot(f, x, 1.15f, i & 1 ? FolkAct::Till : FolkAct::Counter, TowerUse::Work, "ticket clerk"), 9, 20, 1.08f); if (i & 1) k.spot(shifted(f, 0, 2.2f), x, .75f, FolkAct::Wait, TowerUse::Wait, "after a ticket", true); }
        k.act(shifted(f, 0, 2.2f), x0 + .5f * len, .8f, TowerAct::Desk, "Ask for a seat in the audience", 6, 1.0f);
        for (int i = 0; i < 4; ++i) { const Face o = e.at(3.6f + 3.8f * (float)(i % 2), .22f * e.d + 3.2f * (float)(i / 2), ToFar); bench(k.w, o, -1.2f, 1.2f, kOak, true); k.spot(o, -.5f, .32f, i & 1 ? FolkAct::SitPaper : FolkAct::SitPhone, TowerUse::Wait, "after a ticket"); }
        showPosters(k, e.right(), .6f, std::min(7.6f, e.right().len - 1.4f), 3); k.spots(p.left, 2.8f, 95);
        Settler(e, 2);
    }
    if (p.right >= 0) {                                             // mugs, records, the hat of the late host
        const Den e(k, p.right, 3, 0);
        const Face f = e.farWall();
        for (int i = 0; i < 3; ++i) stock(k.w.h, f, 1.0f + 5.2f * (float)i, std::min(f.len - 1.0f, 5.6f + 5.2f * (float)i), .3f, 5, .44f, .40f, i == 0 ? Goods::Papers : i == 1 ? Goods::Hats : Goods::Tins, kBeacon * .9f);
        for (int i = 0; i < 6; ++i) {
            const Face t = e.at(4.2f + 4.4f * (float)(i % 3), .28f * e.d + 3.6f * (float)(i / 3), ToDoor);
            if (.28f * e.d + 3.6f * (float)(i / 3) > e.d - 2.4f) break;
            buffet(k.w, shifted(t, 0, .5f), -1.1f, 1.1f, .85f, 1.0f, K::Wood, kBeaconBlue * 2, kPaper, 4);
            NyPart& o = k.part(t);
            for (int j = 0; j < 10; ++j) { const Vec3 at_ = t.at(-.9f + .2f * (float)j, .85f, j & 1 ? .2f : -.2f); if (i % 3 == 0) mugAt(o.of(K::Paper), at_, j % 3 ? kBeacon : kPaper); else if (i % 3 == 1) crate(o.of(K::Paper), t, -.98f + .2f * (float)j, -.955f + .2f * (float)j, .85f, 1.16f, -.3f, .02f, j % 3 ? kBeacon : j & 1 ? kBeaconBlue * 3 : kRed, 0); else ball(o.of(K::Paper), at_ + kUp * .08f, Vec3(.08f, .08f, .07f), j & 1 ? kRed : kGold, 5, 8); }
            if (i % 2 == 0) k.spot(t, .3f, .85f, FolkAct::Bags, TowerUse::Gaze, "customer", true);
        }
        const Face d = e.at(2.4f, .72f * e.d, ToRight);
        buffet(k.w, d, -1.4f, 1.4f, 1.0f, .6f, K::Wood, kBeacon, kStageBlack * 2, 4); at(k.spot(d, 0, -1.0f, FolkAct::Till, TowerUse::Work, "shop keeper"), 9, 20, 1.0f);
        k.act(d, .5f, .8f, TowerAct::Vend, "Buy a mug with a lighthouse on it", 12, .9f); k.spots(p.right, 2.8f, 95);
        Settler(e, 1);
    }
    guardRoom(k, p.back[0], 0); mailRoom(k, p.back[1], 0); lockerRoom(k, p.back[2], 0, kBeacon); switchRoom(k, p.back[3], 0);
    if (p.dock >= 0) loadingDock(k, p.dock);
}

void floorOf(Storey& k) {
    const StudioLooks l = looks(k);
    const Ring r = ringed(k, l.hall, "Corridor");
    Storey::Services s = washrooms(k, l.tiled, l.lobby, l.stair);
    s.metal = kBrass;
    k.core(s);
    switch (k.plan.use) {
    case TalkShow:    studioFloor(k, l, r, { 1, "Studio one", talkShow, &l.stage }, "Guests", greenRoom, l.green); break;
    case KitchenShow: studioFloor(k, l, r, { 1, "Studio two", kitchenShow, &l.stage }, "Recipes", pairOfWriters, l.work); break;
    case QuizShow:    studioFloor(k, l, r, { 1, "Studio three", quizShow, &l.stage }, "Questions", officeFor("setter of questions", true, false), l.office); break;
    case NewsShow:    studioFloor(k, l, r, { 1, "News", newsShow, &l.stage }, "News editor", officeFor("news editor", true, true, 10, 22), l.office); break;
    case Scenery:     sceneryFloor(k, l, r); break;
    case Wardrobe:    wardrobeFloor(k, l, r); break;
    case Commissary:  commissaryFloor(k, l, r); break;
    case TapeStore:   tapeFloor(k, l, r); break;
    case Radio:       radioFloor(k, l, r); break;
    case Writers:     writersFloor(k, l, r); break;
    case Rehearsal:   rehearsalFloor(k, l, r); break;
    case Plant:       plantFloor(k, l, r); break;
    case RecordsA:
    case RecordsB:    recordFloor(k, l, r); break;
    case Label:       masteringFloor(k, l, r); break;
    case Publishers:  agentFloor(k, l, r, true); break;
    case Voices:      voiceFloor(k, l, r); break;
    case Sales:       salesFloor(k, l, r); break;
    case Vacant:      vacantFloor(k, l, r); break;
    case Executives:  execFloor(k, l, r); break;
    case Chairman:    chairmanFloor(k, l, r); break;
    default:          agentFloor(k, l, r, false); break;
    }
    HallLook h;
    h.pictures = true; h.notice = k.plan.use < Agents;
    dressHalls(k, r, h);
}
}

const KindRule kStudio = { plansOf, groundOf, floorOf };

} } // namespace pm::nytower
