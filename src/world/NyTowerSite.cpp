// NyTowerSite.cpp - One Larch Place, from the hoarding up to where the walls stop. Below, a
// flat that is finished to the last cushion, because somebody has to buy the rest; over it the
// offices of those who build, then painters, plasterers, studs, blocks, and last the bare
// slab behind its glass. What is higher has no walls: NyTowerSiteWork.cpp.
#include "NyTowerSite.h"
#include <cstdio>

namespace pm { namespace nytower { namespace wing {
using namespace nymesh;
using namespace towercore;

namespace {
enum Use { Show = 1, Offices, Fitting, Paint, Plasterers, Studs, Blocks, Glaziers, Frame };

void plansOf(const TowerAt&, std::vector<TowerStoreyPlan>& all) {
    const int last = (int)all.size() - 2;
    for (int i = 1; i <= last; ++i) {
        TowerStoreyPlan& p = all[(size_t)i];
        const bool open = i > last - kSiteOpen;
        p.use = open ? Frame : i == 1 ? Show : i == 2 ? Offices : i == 3 ? Fitting : i <= 5 ? Paint : i <= 7 ? Plasterers : i <= 10 ? Studs : i <= 13 ? Blocks : Glaziers;
        static const char* const who[10] = { "", "LARCH PLACE  SHOW FLAT", "SITE ENGINEERS", "FITTERS", "PAINTERS", "PLASTERERS", "PARTITIONS", "BLOCKLAYERS", "GLAZIERS", "STEEL  HARD HATS ONLY" };
        p.zone = p.use == Show ? TowerZone::Public : TowerZone::Staff;
        std::snprintf(p.tenant, sizeof p.tenant, "%s", who[p.use]);
    }
}

struct Raw { RoomLook bare, plaster, board, block, painted; };                // walls at every stage
Raw raw(const Storey& k) {
    Raw r;
    r.bare = look(kConcrete * 1.1f, Ground::Plain, kConcrete * 1.05f, kConcrete); r.bare.f.dress.skin = K::Pavement; r.bare.bare = true; r.bare.muffle = .25f; r.bare.ambient = .32f;
    r.block = r.bare; r.block.f.dress.wall = kBlock * 1.1f;
    r.board = r.bare; r.board.f.dress.skin = K::Plaster; r.board.f.dress.wall = kBoard;
    r.plaster = r.bare; r.plaster.bare = false; r.plaster.f.dress.skin = K::Plaster; r.plaster.f.dress.wall = k.n & 1 ? kRawPlaster : kRawPlaster * 1.12f; r.plaster.f.ceiling = kRawPlaster * 1.15f;
    r.painted = r.plaster; r.painted.f.dress.wall = kWhitewash * .95f; r.painted.f.ceiling = kWhitewash;
    return r;
}
DoorSpec hole() { DoorSpec d; d.look = TowerDoorLook::Timber; d.wide = 1.0f; d.leaf = false; d.casing = kPly; return d; }
// Light on a cable along the longer side of a room.
void cagedLight(const Den& d, int lamps = 2) {
    Storey& k = d.k;
    const Box3& b = k.box(d.room);
    const float y = b.y1 - .32f, u = .5f * (b.u0 + b.u1), v = .5f * (b.v0 + b.v1);
    if (b.u1 - b.u0 > b.v1 - b.v0) bulbs(k, k.w.h.at(b.u0 + .2f, y, v), k.w.h.at(b.u1 - .2f, y, v), lamps);
    else bulbs(k, k.w.h.at(u, y, b.v0 + .2f), k.w.h.at(u, y, b.v1 - .2f), lamps);
}

// --------------------------------------------------------------- the trades ---
void paint(const Den& d) {
    Storey& k = d.k;
    const Side g = d.shut(), o_ = d.other();
    static const Vec3 shades[6] = { { .44f, .52f, .46f }, { .58f, .50f, .36f }, { .38f, .46f, .58f }, { .60f, .42f, .36f }, { .56f, .56f, .50f }, { .34f, .40f, .30f } };
    const Vec3 col = shades[k.g.n(6)];
    // A wall done as far as the roller has come, a sheet on the floor under it.
    const Run w = d.run(d.shut(), .02f, d.deep - .02f);
    Mesh& p = k.part(shifted(w.f, w.mid())).of(K::Plaster);
    const float edge = lerpf(w.a, w.b, k.g.in(.45f, .75f)), up = k.ceiling(d.room) - .02f;
    panel(p, w.f, w.a, edge, .02f, up, .006f, col);
    for (int i = 0; i < 9; ++i) { const float y = lerpf(.05f, up - .3f, (float)i / 8.0f); panel(p, w.f, edge, edge + k.g.in(.05f, .5f), y, y + .27f, .006f, col); }
    const Box3 b = k.box(d.room);
    const float s = d.off(g, 1.2f), at_ = .5f * d.deep;
    const Vec3 c(d.u(s, at_), k.y + .008f, d.v(s, at_));
    const float hu = d.way & 1 ? .42f * d.deep : 1.0f, hv = d.way & 1 ? 1.0f : .42f * d.deep;
    flat(k.w.h, k.part(d.room).of(K::Linen), std::max(b.u0, c.x - hu), std::min(b.u1, c.x + hu), std::max(b.v0, c.z - hv), std::min(b.v1, c.z + hv), c.y, true, kLinen * .85f);
    trestle(k, d.at(d.off(g, .75f), .5f * d.deep + .6f, Side::Lo), std::min(2.2f, d.deep - 2.6f));
    ladder(k, d.at(d.off(o_, .7f), d.deep - .9f, Side::Hi), 1.8f);
    for (int i = 0; i < 4; ++i) {                              // tins, one of them open with the brush across it
        const Vec3 o = d.at(d.off(g, 2.1f - .3f * (float)(i % 3)), d.deep - .5f - .3f * (float)(i / 3), Side::Door).o;
        Mesh& m = k.w.h.things.at(o).of(K::Metal);
        rod(m, o, o + kUp * .22f, .11f, .11f, kSteel, 11); rod(m, o + kUp * .22f, o + kUp * .226f, .095f, .095f, i % 2 ? col : kSteel * 1.1f, 11); rod(m, o + kUp * .05f, o + kUp * .16f, .112f, .112f, i % 2 ? kPaper : col, 11);
    }
    hand(k, w.f, edge, 1.35f, FolkAct::Wipe, "painter").table = 1.3f;
    k.act(w.f, w.a + .4f + .5f * (edge - w.a), 1.35f, TowerAct::Rivet, "Roll a wall, paid by the yard", 3, .9f);
    cagedLight(d);
}
void plasterer(const Den& d) {
    Storey& k = d.k;
    boards(k, d.at(.5f * d.wide, d.deep - 1.0f, Side::Door), 2.4f, 1.2f, 8 + k.g.n(16), kBoard);
    const Run w = d.run(d.shut(), .02f, d.deep - .02f);
    Mesh& p = k.part(shifted(w.f, w.mid())).of(K::Plaster);
    // Wet where it has just been put on; the board and its joints show where it has not.
    const float cut = lerpf(w.a, w.b, k.g.in(.35f, .65f)), up = k.ceiling(d.room) - .02f;
    panel(p, w.f, w.a, cut, .02f, up, .006f, kBoard);
    for (float x = w.a + 1.2f; x < cut; x += 1.2f) { panel(p, w.f, x - .04f, x + .04f, .02f, up, .008f, kPaper); for (float y = .25f; y < up; y += .35f) rod(p, w.f.at(x - .08f, y, .006f), w.f.at(x - .08f, y, .010f), .012f, .012f, kSteel, 5); }
    panel(p, w.f, cut, std::min(w.b, cut + 1.7f), .02f, up, .006f, kRawPlaster * .72f);
    const Side o_ = d.other();
    trestle(k, d.at(d.off(d.shut(), .85f), clampf(d.shut() == Side::Hi ? 2.4f : .52f * d.deep, 1.8f, d.deep - 2.9f), Side::Lo), 1.6f);
    for (int i = 0; i < 3; ++i) bucket(k, d.at(d.off(o_, .45f + .45f * (float)i), 1.7f, Side::Hi).o, i ? kBlack * 2 : kSafety, kRawPlaster * .8f);
    const Vec3 tub = d.at(d.off(o_, .6f), 2.5f, Side::Hi).o;                       // the tub he mixes in, the paddle still standing in it
    lathe(k.w.h.things.at(tub).of(K::Enamel), tub, { { .30f, 0 }, { .36f, .36f }, { .34f, .36f }, { .33f, .24f }, { 0, .27f } }, kBlack * 2, 12);
    beam(k.w.h.things.at(tub).of(K::Brushed), tub + Vec3(.04f, .2f, 0), tub + Vec3(.18f, 1.2f, .05f), .014f, kSteel);
    k.solid(d.at(d.off(o_, .6f), 2.5f, Side::Hi), -.34f, .34f, 0, .4f, -.34f, .34f);
    sacks(k, d.at(d.off(o_, .62f), d.deep - 1.1f, Side::Hi), 1.2f, 4, kPaper * .85f);
    hand(k, w.f, std::min(w.b - .5f, cut + .8f), 1.55f, FolkAct::Wipe, "plasterer").table = 1.3f;
    cagedLight(d);
}
void carpenter(const Den& d) {
    Storey& k = d.k;
    const Run hi = d.run(d.shut(), d.past(d.shut(), 1.4f), d.deep - .8f), lo = d.run(d.other(), 1.9f, d.deep - .6f);
    leaning(k, hi.f, hi.a + .5f, .82f, 2.03f, 6, kOak * 1.2f, true);
    if (hi.len() > 2.4f) leaning(k, hi.f, hi.a + 1.6f, .82f, 2.03f, 3, kPly * 1.3f, true);
    const Face t = d.at(.5f * d.wide, .55f * d.deep, Side::Door);
    Mesh& m = k.part(t).of(K::Wood);
    crate(m, t, -1.0f, 1.0f, .78f, .86f, -.32f, .32f, kOak, 0); for (float x : { -.85f, .85f }) for (float s : { -.24f, .24f }) crate(m, t, x - .05f, x + .05f, 0, .78f, s - .05f, s + .05f, kPly, kNoFoot);
    crate(m, t, -.6f, .9f, .86f, .90f, -.10f, .12f, kPly * 1.4f, 0); crate(k.part(t).of(K::Ironwork), t, -.8f, -.55f, .86f, .96f, .02f, .10f, kIron * 3, 0);
    for (int i = 0; i < 16; ++i) block(m, t.at(k.g.in(-1.2f, 1.2f), .012f, k.g.in(.2f, .9f)), t.r * .05f + t.n * k.g.in(-.03f, .03f), kUp * .006f, t.n * .015f, kPly * 1.6f);
    k.solid(t, -1.0f, 1.0f, 0, .88f, -.32f, .32f);
    hand(k, t, -.1f, .62f, FolkAct::Counter, "joiner").table = .86f;
    // Skirting along the wall as far as it is nailed, the rest in a bundle.
    crate(m, shifted(lo.f, 0), lo.a, lo.a + .6f * lo.len(), .01f, .15f, 0, .02f, kPaper, 0);
    for (int i = 0; i < 5; ++i) crate(k.part(shifted(lo.f, lo.mid())).of(K::Softwood), lo.f, lo.a, lo.b - .2f * (float)i, .02f + .025f * (float)i, .042f + .025f * (float)i, .12f, .26f, kPly * (1.2f + .06f * (float)i), 0);
    k.solid(lo.f, lo.a, lo.b, 0, .15f, 0, .28f);
    cagedLight(d);
}
void electrician(const Den& d) {
    Storey& k = d.k;
    drumOf(k, d.at(.8f, d.deep - .9f, Side::Door), .42f, kRed * .8f); if (d.wide > 4.0f) drumOf(k, d.at(2.1f, d.deep - .8f, Side::Door), .30f, kNavy * 2.5f);
    const Run w = d.run(d.shut(), d.past(d.shut(), .6f), d.deep - .6f);
    NyPart& q = k.part(shifted(w.f, w.mid()));
    Mesh& m = q.of(K::Metal);
    const float x = w.mid();
    bar(m, w.f, x - .34f, x + .34f, 1.05f, 1.85f, 0, .09f, kSteel, 0); panel(m, w.f, x - .30f, x + .30f, 1.09f, 1.81f, .092f, kSlate);
    for (int i = 0; i < 12; ++i) { bar(m, w.f, x - .24f + .09f * (float)(i % 6), x - .18f + .09f * (float)(i % 6), i < 6 ? 1.50f : 1.22f, i < 6 ? 1.62f : 1.34f, .092f, .12f, i % 5 ? kBlack : kRed, 0); }
    static const Vec3 wire[4] = { { .60f, .06f, .04f }, { .06f, .20f, .50f }, { .10f, .36f, .12f }, { .58f, .46f, .06f } };
    for (int i = 0; i < 10; ++i) { const float a = x - .28f + .06f * (float)i; cable(m, w.f.at(a, 1.86f, .05f), w.f.at(a + k.g.in(-1.2f, 1.2f), k.ceiling(d.room) - .05f, .03f), k.g.in(.05f, .35f), .008f, wire[i % 4]); }
    for (float t : { .18f, .82f }) { const float a = lerpf(w.a, w.b, t); bar(m, w.f, a - .05f, a + .05f, .38f, .48f, 0, .02f, kSteel, 0); for (int i = 0; i < 3; ++i) cable(m, w.f.at(a, .43f, .02f), w.f.at(a + .06f * (float)(i - 1), .18f, .12f), -.03f, .005f, wire[i]); }
    for (int i = 0; i < 4; ++i) { const Vec3 o = d.at(d.wide * (.3f + .15f * (float)i), d.deep * (.35f + .12f * (float)(i % 3)), Side::Door).at(0, k.ceiling(d.room), 0); cable(m, o, o + Vec3(.12f, -k.g.in(.5f, 1.0f), .06f), .08f, .008f, wire[i]); }
    ladder(k, d.at(d.wide * .55f, .56f * d.deep, Side::Lo), 2.0f);
    hand(k, w.f, x, .62f, FolkAct::Counter, "electrician").table = 1.3f;
    k.act(w.f, x - .5f, .62f, TowerAct::Breaker, "Try the switches of this storey", 40 + k.n, .8f);
    cagedLight(d);
}
void plumber(const Den& d) {
    Storey& k = d.k;
    const Run w = d.run(Side::Back, .3f, d.wide - .3f), hi = d.run(d.shut(), d.past(d.shut(), 1.0f), d.deep - .8f);
    for (int i = 0; i < 3; ++i) pipeRun(k.w, { hi.f.at(hi.a, .35f + .14f * (float)i, .06f), hi.f.at(hi.b, .35f + .14f * (float)i, .06f) }, .018f, i == 1 ? kSteel : kCopper);
    for (int i = 0; i < 3 && 1.0f + 1.1f * (float)i < hi.len(); ++i) { const float x = hi.a + .8f + 1.1f * (float)i; pipeRun(k.w, { hi.f.at(x, .49f, .06f), hi.f.at(x, 1.2f, .06f) }, .014f, kCopper); }
    bathtub(k.w, w.f, w.b - 1.75f, w.b - .05f);
    toilet(k.w, shifted(d.wall(Side::Lo), d.on(Side::Lo, std::min(d.deep - .8f, 3.2f)), 0), 0);
    Mesh& m = k.part(d.room).of(K::Metal);
    const Face b = d.at(.5f * d.wide, 2.3f, Side::Hi);
    for (int i = 0; i < 9; ++i) rod(m, b.at(-1.3f, .05f + .07f * (float)(i / 4), -.15f + .08f * (float)(i % 4)), b.at(1.3f, .05f + .07f * (float)(i / 4), -.15f + .08f * (float)(i % 4)), .03f, .03f, i % 3 ? kCopper : kSteel, 7);
    k.solid(b, -1.3f, 1.3f, 0, .18f, -.2f, .2f, Surface::Metal);
    toolbox(k, d.at(.75f, d.deep - .6f, Side::Door), kSafety);
    hand(k, hi.f, hi.mid(), .7f, FolkAct::Kneel, "plumber");
    cagedLight(d);
}
void ceilingMan(const Den& d) {                                 // half the grid is up, a third of the tiles are in
    Storey& k = d.k;
    const Box3 b = k.box(d.room);
    Mesh &m = k.part(d.room).of(K::Metal), &p = k.part(d.room).of(K::Plaster);
    const float y = b.y1 - .38f;
    for (float u = b.u0 + .3f; u < b.u1; u += .6f) beam(m, k.w.h.at(u, y, b.v0), k.w.h.at(u, y, lerpf(b.v0, b.v1, .62f)), .012f, kPaper);
    for (float v = b.v0 + .3f; v < lerpf(b.v0, b.v1, .62f); v += .6f) {
        beam(m, k.w.h.at(b.u0, y, v), k.w.h.at(b.u1, y, v), .012f, kPaper);
        for (float u = b.u0 + .3f; u + .6f < b.u1; u += .6f) if (v + .6f < lerpf(b.v0, b.v1, .62f) && k.g.chance(.45f)) flat(k.w.h, p, u + .02f, u + .58f, v + .02f, v + .58f, y - .004f, false, kWhitewash);
    }
    scaffold(k, d.at(.5f * d.wide, .45f * d.deep, Side::Hi), 1.7f, 1.1f);
    boards(k, d.at(d.wide - .8f, d.deep - .8f, Side::Door), .62f, .62f, 26, kPaper);
    hand(k, d.at(.5f * d.wide, .45f * d.deep, Side::Door), .2f, 1.35f, FolkAct::Gaze, "ceiling fixer");
    cagedLight(d);
}
void carpetLayer(const Den& d) {
    Storey& k = d.k;
    const Vec3 col = k.g.chance(.5f) ? Vec3(.16f, .22f, .30f) : Vec3(.34f, .16f, .12f);
    const float edge = .55f * d.deep;
    const Box3 b = k.box(d.room);
    Mesh& p = k.part(d.room).of(K::Plaster);
    const Vec3 a(d.u(.02f, d.deep - .02f), 0, d.v(.02f, d.deep - .02f)), c(d.u(d.wide - .02f, d.deep - edge), 0, d.v(d.wide - .02f, d.deep - edge));
    flat(k.w.h, p, std::min(a.x, c.x), std::max(a.x, c.x), std::min(a.z, c.z), std::max(a.z, c.z), k.y + .012f, true, col);
    const Face r = d.at(.5f * d.wide, d.deep - edge - .15f, Side::Door);
    rod(p, r.at(-.5f * d.wide + 1.15f, .17f, 0), r.at(.5f * d.wide - .15f, .17f, 0), .17f, .17f, col * .9f, 14);
    k.solid(r, -.5f * d.wide + 1.15f, .5f * d.wide - .15f, 0, .33f, -.16f, .16f, Surface::Default);
    const Run w = d.run(d.shut(), d.deep - edge + .2f, d.deep - .3f);
    for (int i = 0; i < 3; ++i) { const float x = w.a + .25f + .42f * (float)i; if (x > w.b - .2f) break; rod(k.part(shifted(w.f, x)).of(K::Plaster), w.f.at(x, .01f, .30f), w.f.at(x, 2.2f, .19f), .15f, .15f, i & 1 ? col : kSage, 12); k.solid(w.f, x - .16f, x + .16f, 0, 2.2f, .02f, .45f, Surface::Default); }
    hand(k, d.at(.35f * d.wide, d.deep - 1.7f, Side::Door), 0, 0, FolkAct::Kneel, "carpet layer", false);
    (void)b;
    cagedLight(d);
}
void kitchenFitter(const Den& d) {
    Storey& k = d.k;
    const Run w = d.run(d.shut(), d.past(d.shut(), .8f), d.deep - .3f), hi = d.run(d.other(), d.past(d.other(), 1.0f), d.deep - 1.4f);      // wall cupboards want a wall
    const int n = std::max(2, (int)(w.len() / .6f));
    NyPart& q = k.part(shifted(w.f, w.mid()));
    for (int i = 0; i < n; ++i) {                               // carcases: some have their doors on, some a worktop
        const float a = w.a + .6f * (float)i, b = a + .59f;
        Mesh& m = q.of(K::Wood);
        for (float x : { a, b - .02f }) bar(m, w.f, x, x + .02f, .10f, .86f, .02f, .56f, kPaper, 0);
        bar(m, w.f, a, b, .10f, .12f, .02f, .56f, kPaper, 0); bar(m, w.f, a, b, .46f, .48f, .02f, .50f, kPaper, 0); panel(m, w.f, a, b, .10f, .86f, .025f, kPaper * .8f);
        if (i < n / 2) bar(m, w.f, a + .005f, b - .005f, .12f, .85f, .56f, .58f, kSage * 1.4f, 0);
        if (i % 3) { for (float x : { a, b - .02f }) bar(m, w.f, x, x + .02f, 1.45f, 2.1f, 0, .32f, kPaper, 0); bar(m, w.f, a, b, 1.45f, 1.47f, 0, .32f, kPaper, 0); bar(m, w.f, a, b, 2.08f, 2.10f, 0, .32f, kPaper, 0); }
    }
    bar(q.of(K::Stone), w.f, w.a, w.a + .6f * (float)(n / 2), .87f, .91f, 0, .62f, kSlate, 0);
    k.solid(w.f, w.a, w.b, 0, .9f, 0, .6f);
    parcels(k.w, hi.f, hi.a, hi.b, .7f, 1.5f, (uint32_t)(k.n * 7 + d.room));
    hand(k, w.f, lerpf(w.a, w.b, .7f), 1.0f, FolkAct::Kneel, "kitchen fitter");
    cagedLight(d);
}
using Trade = void (*)(const Den&);
void work(const Den& d, Trade t, unsigned lies) {                // the trade, and what the others have left in its way
    t(d);
    const Box3& b = d.k.box(d.room);
    const float u = d.u(.85f, .6f), v = d.v(.85f, .6f);
    scatter(d.k, square(b.u0 + .85f, b.u1 - .85f, b.v0 + .85f, b.v1 - .85f), 3.3f, lies, { square(u - 1.4f, u + 1.4f, v - 1.4f, v + 1.4f) });
}

// ------------------------------------------------- storeys with rooms in them ---
void tradesFloor(Storey& k, const Raw& w) {
    static const Trade fitting[6] = { carpetLayer, kitchenFitter, ceilingMan, electrician, carpenter, plumber }, painting[6] = { paint, paint, carpenter, paint, electrician, paint }, wet[6] = { plasterer, plasterer, electrician, plasterer, plumber, plasterer };
    static const char* const name[3] = { "Unfinished flat", "Being painted", "Being plastered" };
    const int sort = k.plan.use == Fitting ? 0 : k.plan.use == Paint ? 1 : 2;
    static const unsigned lies[3] = { kBoards | kPlanks | kSaws | kTools | kSkips, kPlanks | kSaws | kTools | kSkips, kBoards | kSacks | kBarrows | kSkips | kPlanks };
    const Trade* list = sort == 0 ? fitting : sort == 1 ? painting : wet;
    const RoomLook &l = sort == 2 ? w.plaster : w.painted, &h = sort == 2 ? w.board : w.plaster;
    const Ring r = ringed(k, h, "Corridor");
    Storey::Services s;
    s.look = s.lobby = s.stair = h;
    s.a = "Paint store"; s.b = "Tools"; s.metal = kPly;
    s.first = [&k](int room) { storeRoom(k, room, 0, 3); }; s.second = [&k](int room) { storeRoom(k, room, 2, 0); };
    k.core(s);
    int n = k.n;
    for (int wall : { 0, 2 }) {
        const Ends e = endsOf(k, r, wall);
        const float D = depthOf(k, r, wall);
        for (bool low : { true, false }) work(corner(k, r, wall, low, l, name[sort], hole()), list[n++ % 6], lies[sort]);
        for (const Bay& b : k.bays(wall, 7.6f, e.a, e.b)) {
            const Den d(k, k.roomOn(b, wall == 0 ? k.V0 + D : k.V1 - D, l, name[sort]), across(wall));
            d.door(.85f, hole());
            work(d, list[n++ % 6], lies[sort]);
        }
    }
    for (int wall : { 1, 3 }) work(sideRoom(k, r, wall, l, name[sort], hole()), list[n++ % 6], lies[sort]);
    const Inner in = innerRooms(k, r, w.board, "Store", "Bin room");
    if (in.left >= 0) { k.door(in.left, 3, k.cv, hole()); storeRoom(k, in.left, 3, 0); }
    if (in.right >= 0) {
        k.door(in.right, 1, k.cv, hole());
        const Den d(k, in.right, 1);
        heap(k, d.at(.5f * d.wide, d.deep - 1.7f, Side::Door).o, 1.2f, .9f, kBlock * 1.2f); barrow(k, d.at(d.wide - .9f, 1.9f, Side::Back));
        cagedLight(d, 1);
    }
    for (int hall : { r.front, r.back }) {
        const Box3& b = k.box(hall);
        const float v = hall == r.front ? b.v0 + .3f : b.v1 - .3f;
        bulbs(k, k.w.h.at(b.u0 + .5f, b.y1 - .30f, v), k.w.h.at(b.u1 - .5f, b.y1 - .30f, v), 5);
        hand(k, k.at(k.cu - 11.0f, .5f * (b.v0 + b.v1), kToRight), 0, 0, hall == r.front ? FolkAct::Bags : FolkAct::Sweep, hall == r.front ? "labourer" : "sweeper", false);
    }
    for (int hall : { r.left, r.right }) { const Box3& b = k.box(hall); k.lamp(.5f * (b.u0 + b.u1), 2.5f, .5f * (b.v0 + b.v1), 45, 6); }
    k.act(k.wall(r.front, 2), k.x(r.front, 2, k.cu - 10.2f), .6f, TowerAct::Read, sort == 0 ? "Read the list of what is wrong" : sort == 1 ? "Read which colour goes where" : "Read what the plasterer wrote on the wall", 1120 + k.n, .8f);
    written(k.part(shifted(k.wall(r.front, 2), k.x(r.front, 2, k.cu - 10.2f))).of(K::Plaster), k.wall(r.front, 2), k.x(r.front, 2, k.cu - 10.2f), 1.5f, .14f, 1.6f, sort == 0 ? "SNAGS: 41" : sort == 1 ? "NO SMOKING" : "WET", .01f, kRed);
}

// ------------------------------------------------------ storeys without rooms ---
void studWall(Storey& k, const Face& f, float len, float up, float gapAt, bool wool) {     // tracks, studs, one door left; the boards come later
    NyPart& q = k.part(f);
    Mesh& m = q.of(K::Metal);
    const float a = .5f * len, g = .55f;
    auto piece = [&](float x0, float x1) {
        if (x1 - x0 < .1f) return;
        crate(m, f, x0, x1, 0, .04f, -.045f, .045f, kSteel, kNoFoot); crate(m, f, x0, x1, up - .04f, up, -.045f, .045f, kSteel, 0);
        const int n = std::max(1, (int)std::lround((x1 - x0) / .6f));
        for (int i = 0; i <= n; ++i) {
            const float x = lerpf(x0 + .02f, x1 - .02f, (float)i / (float)n);
            crate(m, f, x - .004f, x + .004f, .04f, up - .04f, -.042f, .042f, kSteel * 1.1f, kNoFoot | kNoTop);
            for (float d : { -.042f, .038f }) crate(m, f, x - .004f, x + .032f, .04f, up - .04f, d, d + .004f, kSteel * 1.05f, kNoFoot | kNoTop);
            if (wool && i < n && (i * 5 + (int)(len * 3)) % 3 == 0) crate(q.of(K::Plaster), f, x + .04f, x + .56f, .05f, up * (i % 2 ? .96f : .55f), -.035f, .035f, Vec3(.62f, .52f, .20f), 0);
        }
        for (float y : { 1.1f, 2.1f }) crate(m, f, x0, x1, y, y + .03f, -.02f, .02f, kSteel * .9f, 0);
        k.solid(f, x0, x1, 0, up, -.05f, .05f, Surface::ThinMetal);
    };
    if (gapAt < -a || gapAt > a) { piece(-a, a); return; }
    piece(-a, gapAt - g); piece(gapAt + g, a);
    crate(m, f, gapAt - g, gapAt + g, 2.12f, 2.16f, -.045f, .045f, kSteel, 0);
}
void looseWires(Storey& k, float u, float v, float up) {
    static const Vec3 wire[4] = { { .60f, .06f, .04f }, { .06f, .20f, .50f }, { .10f, .36f, .12f }, { .58f, .46f, .06f } };
    Mesh& m = k.w.h.form(u, v).of(K::Metal);
    const Vec3 o = k.w.h.at(u, k.y + up, v);
    for (int i = 0; i < 5; ++i) cable(m, o + Vec3(.03f * (float)i, 0, 0), o + Vec3(k.g.in(-.25f, .25f), -k.g.in(.5f, 1.3f), k.g.in(-.25f, .25f)), .06f, .007f, wire[i % 4]);
}
Storey::Services rawCore(Storey& k, const RoomLook& l) {
    Storey::Services s;
    s.look = s.lobby = s.stair = l;
    s.look.bare = s.lobby.bare = s.stair.bare = false; s.a = "Tools"; s.b = "Materials"; s.metal = kPly;
    s.first = [&k](int room) { storeRoom(k, room, 0, 0); }; s.second = [&k](int room) { storeRoom(k, room, 2, 3); };
    return s;
}
void litter(Storey& k, unsigned lies) {                       // all round the core, a corridor's width from it
    const float in = 1.0f, core_ = 2.3f;
    const Box3 parts[4] = { square(k.U0 + in, k.U1 - in, k.V0 + in, k.core0 - core_), square(k.U0 + in, k.U1 - in, k.core1 + core_, k.V1 - in), square(k.U0 + in, k.cu - kHalfU - core_, k.core0 - core_, k.core1 + core_), square(k.cu + kHalfU + core_, k.U1 - in, k.core0 - core_, k.core1 + core_) };
    for (const Box3& p : parts) { scatter(k, p, 3.5f, lies); stains(k, p, 8); }
}
void ringOfLight(Storey& k) {
    const float y = k.top - .55f, a = k.core0 - .9f, b = k.core1 + .9f;
    bulbs(k, k.w.h.at(k.U0 + 2, y, a), k.w.h.at(k.U1 - 2, y, a), 5); bulbs(k, k.w.h.at(k.U0 + 2, y, b), k.w.h.at(k.U1 - 2, y, b), 5);
    for (float v : { .5f * (k.V0 + k.core0), .5f * (k.V1 + k.core1) }) bulbs(k, k.w.h.at(k.U0 + 2, y, v), k.w.h.at(k.U1 - 2, y, v), 5);
}
void studsFloor(Storey& k, const Raw& w) {
    deck(k, w.bare, "Partitions going up");
    k.core(rawCore(k, w.block));
    const float up = k.top - k.y - .02f, deep = 6.2f;
    int n = k.n;
    for (int wall : { 0, 2 }) {
        const float v0 = wall == 0 ? k.V0 : k.V1, in = wall == 0 ? 1.0f : -1.0f, line = v0 + in * deep;
        const std::vector<Bay> rooms = k.bays(wall, 6.7f);
        for (size_t i = 0; i < rooms.size(); ++i) {
            const Bay& b = rooms[i];
            const float mid = .5f * (b.a + b.b), len = b.b - b.a;
            studWall(k, k.at(mid, line, kToFront), len, up, wall == 0 ? -.5f * len + 1.0f : -.5f * len + 1.0f, n % 3 != 1);       // every flat's front with its door
            if (i) studWall(k, k.at(b.a - .5f * kPart, v0 + in * .5f * deep, kToRight), deep - .3f, up, i % 3 == 2 ? .8f : 99.0f, n % 2 == 0);
            // What waits inside: boards, wool in bales, wire, a man on a ladder.
            const float u = mid + .4f, v = v0 + in * 2.2f;
            switch (n % 5) {
            case 0: boards(k, k.at(u, v, kToFront), 2.4f, 1.2f, 20, kBoard); break;
            case 1: for (int j = 0; j < 5; ++j) { const Face f = k.at(u - .7f + 1.25f * (float)(j % 2), v + in * -.2f, kToFront); crate(k.part(f).of(K::Plaster), f, -.58f, .58f, .02f + .44f * (float)(j / 2), .44f + .44f * (float)(j / 2), -.4f, .4f, Vec3(.62f, .52f, .20f) * k.g.in(.9f, 1.05f), 0); if (j < 2) k.solid(f, -.58f, .58f, 0, 1.2f, -.4f, .4f, Surface::Default); } break;
            case 2: ladder(k, k.at(u, v, kToRight), 2.0f); hand(k, k.at(u, v, kToRight), 0, .85f, FolkAct::Counter, "electrician"); drumOf(k, k.at(u + 1.4f, v - in * .8f, kToFront), .38f, kRed * .7f); break;
            case 3: { const Face f = k.at(u, v, kToFront); Mesh& m = k.part(f).of(K::Metal); for (int j = 0; j < 14; ++j) crate(m, f, -1.5f, 1.5f, .10f + .045f * (float)(j / 5), .14f + .045f * (float)(j / 5), -.28f + .11f * (float)(j % 5), -.19f + .11f * (float)(j % 5), kSteel * k.g.in(.9f, 1.15f), 0); for (float x : { -1.1f, 1.1f }) crate(k.part(f).of(K::Wood), f, x - .05f, x + .05f, 0, .10f, -.32f, .32f, kPly, kNoFoot); k.solid(f, -1.5f, 1.5f, 0, .24f, -.3f, .3f, Surface::Metal); break; }
            default: scaffold(k, k.at(u, v, kToFront), 1.8f, 1.2f); hand(k, k.at(u, v, kToFront), .3f, .80f, FolkAct::Shelf, "partition fixer");
            }
            looseWires(k, mid - 1.6f, v0 + in * 4.3f, up - .25f); if (n % 2) looseWires(k, mid + 1.9f, line - in * 1.3f, up - .25f);
            ++n;
        }
        hand(k, k.at(k.cu + 4.0f, line + in * .06f, wall == 0 ? kToBack : kToFront), 0, .55f, FolkAct::Counter, "partition fixer");
    }
    // Beside the core, where the lifts empty themselves.
    for (int side = 0; side < 2; ++side) {
        const float u = side ? .5f * (k.cu + kHalfU + k.U1) : .5f * (k.U0 + k.cu - kHalfU);
        boards(k, k.at(u - 1.0f, k.cv, kToRight), 2.4f, 1.2f, side ? 26 : 9, kBoard); boards(k, k.at(u + 1.4f, k.cv, kToRight), 2.4f, 1.2f, side ? 5 : 18, k.n & 1 ? kSage * 1.8f : kBoard);
        if (side) { planTable(k, k.at(u + 4.4f, k.cv, kToRight), (uint32_t)k.n); k.act(k.at(u + 4.4f, k.cv, kToRight), 0, .8f, TowerAct::Read, "Find the bathroom on the drawing", 1130 + k.n, .9f); hand(k, k.at(u + 4.4f, k.cv, kToRight), -.7f, .8f, FolkAct::Paper, "charge hand"); }
        else { const Face f = k.at(u - 4.2f, k.cv, kToRight); toolbox(k, f, kNavy * 2.4f); k.act(f, 0, .8f, TowerAct::Rivet, "Screw boards to the studs, by the board", 4, .9f); hand(k, f, .8f, .75f, FolkAct::Cup, "labourer"); }
    }
    litter(k, kBoards | kPlanks | kTools | kSkips | kSaws);
    ringOfLight(k);
}
void blocksFloor(Storey& k, const Raw& w) {
    deck(k, w.block, "Blockwork");
    k.core(rawCore(k, w.block));
    const float up = k.top - k.y - .5f;
    int n = k.n * 3;
    for (int wall : { 0, 2 }) {
        const float v0 = wall == 0 ? k.V0 : k.V1, in = wall == 0 ? 1.0f : -1.0f;
        const std::vector<Bay> rooms = k.bays(wall, 8.8f);
        for (size_t i = 0; i < rooms.size(); ++i) {
            const Bay& b = rooms[i];
            const float mid = .5f * (b.a + b.b), high = n % 4 == 0 ? .8f : n % 4 == 1 ? up : n % 4 == 2 ? 1.6f : 2.2f;
            if (i) blockWall(k, k.at(b.a - .5f * kPart, v0 + in * 3.3f, kToRight), 6.0f, high, n % 4 != 1);
            blockWall(k, k.at(mid + 1.2f, v0 + in * 6.6f, kToFront), b.b - b.a - 2.6f, n % 3 == 0 ? 1.2f : 2.0f, n % 2 == 0);
            // The line he builds to, his board of mortar, his blocks within reach.
            const Face f = k.at(mid + 1.2f, v0 + in * 6.6f - in * .12f, wall == 0 ? kToFront : kToBack);
            beam(k.part(f).of(K::Moulded), f.at(-2.0f, .9f, .02f), f.at(2.0f, .9f, .02f), .003f, kRed);
            blockPallet(k, k.at(mid + 1.4f, v0 + in * 2.6f, kToFront), 2 + n % 4);
            if (n % 2) blockPallet(k, k.at(mid - 1.6f, v0 + in * 2.2f, kToRight), 5);
            const Face m = k.at(mid - .3f, v0 + in * 4.9f, kToFront);
            crate(k.part(m).of(K::Wood), m, -.34f, .34f, .20f, .24f, -.34f, .34f, kPly, 0); for (float x : { -.2f, .2f }) crate(k.part(m).of(K::Pavement), m, x - .08f, x + .08f, 0, .20f, -.2f, .2f, kBlock, kNoFoot);
            blob(k.part(m).of(K::Pavement), m.at(0, .25f, 0), m.r * .24f, kUp * .15f, m.n * .22f, kBlock * 1.5f, 5, 9); k.solid(m, -.34f, .34f, 0, .3f, -.34f, .34f);
            if (n % 2 == 0) hand(k, f, .5f, .75f, FolkAct::Counter, "blocklayer").table = 1.2f;
            ++n;
        }
    }
    for (int side = 0; side < 2; ++side) {
        const float u = side ? .5f * (k.cu + kHalfU + k.U1) : .5f * (k.U0 + k.cu - kHalfU);
        if (side) { mixer(k, k.at(u, k.cv - 1.0f, kToFront), k.n & 1 ? kSafety : kSiteYellow); heap(k, k.w.h.at(u + 2.4f, k.y, k.cv), 1.1f, .7f, Vec3(.46f, .38f, .24f)); sacks(k, k.at(u - 2.2f, k.cv, kToRight), 1.6f, 5, kPaper * .8f); hand(k, k.at(u, k.cv - 1.0f, kToFront), -.1f, 1.0f, FolkAct::Counter, "mixer man"); barrow(k, k.at(u + .6f, k.cv + 1.9f, kToRight)); }
        else { blockPallet(k, k.at(u - 1.5f, k.cv - .9f, kToFront), 5); blockPallet(k, k.at(u - 1.5f, k.cv + .9f, kToFront), 5); blockPallet(k, k.at(u + .4f, k.cv, kToFront), 4); const Face f = k.at(u + 2.6f, k.cv, kToRight); toolbox(k, f, kRed); k.act(f, 0, .8f, TowerAct::Rivet, "Carry blocks at so much a hundred", 5, .9f); }
    }
    const Face q = k.at(k.cu + 7.2f, k.core0, kToFront);
    written(k.part(q).of(K::Paper), q, 0, 1.55f, .15f, 2.2f, "1 METRE UP", .01f, kPaper); beam(k.part(q).of(K::Paper), q.at(-1.3f, 1.4f, .01f), q.at(1.3f, 1.4f, .01f), .006f, kPaper);
    k.act(q, 0, .6f, TowerAct::Read, "Read the chalk on the core", 1140 + k.n, .8f);
    litter(k, kPallets | kSacks | kBarrows | kPlanks | kSkips);
    ringOfLight(k);
}
void lunchTable(Storey& k, float u) {                            // a door on two trestles, buckets for chairs
    const Face f = k.at(u, k.cv, kToFront);
    Mesh& m = k.part(f).of(K::Wood);
    for (float x : { -.8f, .8f }) for (float s : { -1.0f, 1.0f }) beam(m, f.at(x, 0, s * .34f), f.at(x, .72f, s * .08f), .026f, kPly);
    crate(m, f, -1.02f, 1.02f, .72f, .76f, -.41f, .41f, kOak * 1.2f, 0);
    k.solid(f, -1.02f, 1.02f, 0, .76f, -.40f, .40f);
    for (float x : { -.6f, .15f, .7f }) mugAt(k.part(f).of(K::Paper), f.at(x, .76f, .12f), x < 0 ? kPaper : kMint);
    for (float s : { -1.0f, 1.0f }) for (float x : { -.55f, .55f }) {
        const Face h{ f.at(x, 0, s * .80f), f.r * -s, f.n * -s, 0 };
        lathe(k.part(h).of(K::Brushed), h.o, { { .17f, 0 }, { .17f, .42f }, { .15f, .44f }, { 0, .44f } }, x < 0 ? kSafety : kSteel, 11);
        TowerSpot& p = k.spot(h, 0, 0, s > 0 ? FolkAct::SitEat : FolkAct::SitTalk, TowerUse::Lunch, "glazier"); p.seat = .44f; p.table = .76f; p.from = 11.8f; p.to = 13;
    }
    coffeePot(k, f, -.1f, .76f, 8);
    k.act(sideways(f, 1.02f, 0, 1), 0, .55f, TowerAct::Coffee, "Have a cup from the glaziers' flask", 8, .8f);
}
void glaziersFloor(Storey& k, const Raw& w) {
    deck(k, w.bare, "Behind the new glass");
    k.core(rawCore(k, w.bare));
    const float up = k.top - k.y;
    for (int wall : { 0, 2 }) {
        const float v0 = wall == 0 ? k.V0 : k.V1, in = wall == 0 ? 1.0f : -1.0f;
        for (int i = 0; i < 4; ++i) {                          // panes on their stands, standing nearly upright
            const Face f = k.at(lerpf(k.U0 + 6.0f, k.U1 - 6.0f, (float)i / 3.0f), v0 + in * 3.6f, wall == 0 ? kToFront : kToBack);
            NyPart& q = k.part(f);
            for (float x : { -1.0f, 1.0f }) { crate(q.of(K::Softwood), f, x - .05f, x + .05f, 0, .12f, -.75f, .75f, kPly, kNoFoot); for (float s : { -1.0f, 1.0f }) beam(q.of(K::Softwood), f.at(x, .1f, s * .62f), f.at(x, 1.9f, s * .06f), .045f, kPly); }
            for (float s : { -1.0f, 1.0f }) for (int j = 0; j < 2 + (i + (s > 0)) % 4; ++j) { const float d = s * (.50f - .0f + .05f * (float)j); block(q.of(K::Metal), f.at(0, 1.10f, d - s * .16f), f.r * 1.05f, kUp * .97f - f.n * (s * .26f), f.n * .006f, Vec3(.22f, .34f, .36f)); }
            k.solid(f, -1.1f, 1.1f, 0, 2.05f, -.78f, .78f, Surface::Glass);
            if (i % 2 == 0) { hand(k, f, -1.4f, 1.5f, FolkAct::OnHips, "glazier"); }
        }
        const Face g = k.at(k.cu + 8.6f, v0 + in * .0f, wall == 0 ? kToBack : kToFront);
        ladder(k, shifted(g, 0, .75f), 1.9f); hand(k, g, .9f, .50f, FolkAct::Wipe, "glazier").table = 1.4f;
        k.act(g, -1.0f, .65f, TowerAct::Wash, "Clean the putty off the glass", 6, .8f);
        // Props still hold up what was cast last month.
        for (int i = 0; i < 10; ++i) prop(k, lerpf(k.U0 + 3.0f, k.U1 - 3.0f, (float)i / 9.0f), v0 + in * 7.6f, up - .22f);
        for (int i = 0; i < 9; ++i) beamAlong(k.w, lerpf(k.U0 + 3.0f, k.U1 - 3.0f, (float)i / 9.0f), v0 + in * 7.6f, lerpf(k.U0 + 3.0f, k.U1 - 3.0f, (float)(i + 1) / 9.0f), v0 + in * 7.6f, k.top - .02f, .12f, .18f, K::Softwood, kPly);
        boards(k, k.at(k.cu - 6.5f, v0 + in * 9.6f, kToFront), 2.6f, 1.0f, k.n & 1 ? 12 : 22, kPly * 1.1f);
    }
    for (int side = 0; side < 2; ++side) {
        const float u = side ? .5f * (k.cu + kHalfU + k.U1) : .5f * (k.U0 + k.cu - kHalfU);
        if (side) { for (int i = 0; i < 2; ++i) crates(k.w, k.at(u - 1.2f + 1.9f * (float)i, k.cv, kToFront), 0, 0, 2, 2 + i, kPly, (uint32_t)(k.n + i)); heap(k, k.w.h.at(u + 2.6f, k.y, k.cv - .6f), .9f, .5f, kBlock * 1.1f); barrow(k, k.at(u + 3.9f, k.cv + 1.2f, kToBack)); }
        else { lunchTable(k, u); }
    }
    litter(k, kPlanks | kBoards | kSaws | kSkips | kTools);
    ringOfLight(k);
}

// ------------------------------------------------ the flat one is shown, and sold ---
void model(Storey& k, const Face& f) {                          // the tower as it will be, lit from inside, trees of wire round it
    NyPart& q = k.part(f);
    crate(q.of(K::Wood), f, -1.3f, 1.3f, 0, .72f, -.95f, .95f, kWalnut * 1.4f, kNoFoot); crate(q.of(K::Plaster), f, -1.24f, 1.24f, .72f, .74f, -.89f, .89f, Vec3(.40f, .42f, .40f), 0);
    k.solid(f, -1.3f, 1.3f, 0, 1.0f, -.95f, .95f);
    const float w = .42f, d = .30f;
    for (int i = 0; i < 22; ++i) { const float s = i < 6 ? 1.12f : 1.0f, y = .74f + .062f * (float)i; crate(q.of(K::Paper), f, -w * s, w * s, y, y + .022f, -d * s, d * s, kPaper, 0); crate(q.glow, f, -w * s + .015f, w * s - .015f, y + .022f, y + .062f, -d * s + .015f, d * s - .015f, i % 5 == 3 ? kSlate : kWarm * .35f, 0); }
    k.solid(f, -w, w, .7f, 2.15f, -d, d);
    for (int i = 0; i < 12; ++i) { const float x = -1.1f + .2f * (float)i, z = i & 1 ? .72f : -.72f; beam(q.of(K::Metal), f.at(x, .74f, z), f.at(x, .82f, z), .006f, kWalnut); ball(q.of(K::Plaster), f.at(x, .86f, z), Vec3(.05f, .06f, .05f), kSage, 4, 7); }
    for (float x : { -.95f, .85f }) crate(q.of(K::Paper), f, x - .18f, x + .18f, .74f, .74f + (x < 0 ? .34f : .22f), -.45f, .45f, kPaper * .8f, 0);
    k.act(f, .8f, 1.35f, TowerAct::Read, "Find your window in the model", 1100, 1.2f);
}
void sample(Storey& k, const Face& f, float a, float b, bool stone) {          // squares of everything one may have, screwed to a board
    NyPart& q = k.part(shifted(f, .5f * (a + b)));
    static const Vec3 cols[8] = { { .62f, .60f, .54f }, { .12f, .12f, .13f }, { .40f, .16f, .10f }, { .16f, .28f, .22f }, { .46f, .32f, .18f }, { .26f, .15f, .08f }, { .60f, .50f, .34f }, { .30f, .34f, .40f } };
    bar(q.of(K::Varnished), f, a, b, .55f, 2.25f, 0, .03f, kWalnut, 0);
    const int n = std::max(2, (int)((b - a) / .36f));
    for (int j = 0; j < 4; ++j) for (int i = 0; i < n; ++i) { const float x = lerpf(a + .05f, b - .05f, (float)i / (float)n); bar(q.of(stone ? K::Stone : j & 1 ? K::Wood : K::Plaster), f, x + .01f, x + (b - a - .1f) / (float)n - .01f, .62f + .40f * (float)j, .98f + .40f * (float)j, .03f, .045f, cols[(size_t)((i * 3 + j * 5) % 8)], 0); }
    k.act(f, .5f * (a + b), .7f, TowerAct::Read, stone ? "Feel the marble" : "Choose a colour you will regret", stone ? 1102 : 1103, .9f);
}
void showFloor(Storey& k) {
    RoomLook gal = look(kPaper, Ground::Carpet, Vec3(.22f, .24f, .26f), Vec3(), TowerZone::Public);
    gal.f.dress.crown = .12f; gal.f.dress.crownOut = .08f; gal.blind = Blind::Drapes; gal.cloth = Vec3(.42f, .38f, .30f); gal.ambient = .36f;
    RoomLook home = look(kCream, Ground::Boards, kOak * 1.2f, kOak * .95f, TowerZone::Public);
    home.f.grain = .16f; home.f.dress.crown = .10f; home.f.dress.crownOut = .07f; home.blind = Blind::Net; home.cloth = kLinen;
    RoomLook tiled = look(kTileWhite, Ground::Checks, kTileWhite, kBlack * 2.0f, TowerZone::Public); tiled.f.grain = .3f;
    RoomLook work = gal; work.zone = TowerZone::Staff;
    const Ring r = ringed(k, gal, "Gallery");
    Storey::Services s = washrooms(k, tiled, gal, gal);
    s.metal = kBrass; s.doors = TowerDoorLook::Flat;
    k.core(s);
    DoorSpec d; d.look = TowerDoorLook::Glazed; d.casing = kWalnut;
    DoorSpec in; in.look = TowerDoorLook::Flat; in.casing = kPaper;
    const Ends e = endsOf(k, r, 0);
    {
        const Den h(k, stretch(k, 0, e.a, e.b, 0, depthOf(k, r, 0), gal, "Sales gallery"), 2);
        d.wide = 1.6f; d.label = "THIS WAY"; h.door(.2f * h.wide, d); h.door(.8f * h.wide, d); d.wide = .95f;
        model(k, h.at(.5f * h.wide, .55f * h.deep, Side::Door));
        reception(k, h.at(.5f * h.wide, 2.9f, Side::Back), 3.0f, kWalnut * 1.4f, kPaper, "Ask what the top floor costs", "saleswoman");
        for (float t : { .2f, .8f }) {
            const Face f = h.at(t * h.wide, h.deep - 2.0f, Side::Back), g = h.at(t * h.wide, h.deep - 4.8f, Side::Back);
            (void)f;
            sofa(k.w, { g.o, g.r, g.n, 0 }, 2.2f, Vec3(.36f, .30f, .20f)); lowTable(k, h.u(t * h.wide, h.deep - 3.2f), h.v(t * h.wide, h.deep - 3.2f), .5f, .3f, kWalnut * 1.4f);
            TowerSpot& p = k.spot(g, .4f, .1f, FolkAct::SitPaper, TowerUse::Wait, "somebody who might buy"); p.from = 11; p.to = 18;
        }
        const Run a = h.run(Side::Lo, 1.0f, 4.4f), b = h.run(Side::Hi, 1.0f, 4.4f);
        sample(k, a.f, a.a, a.b, true); sample(k, b.f, b.a, b.b, false);
        TowerSpot& q = k.spot(h.at(.5f * h.wide - 2.0f, .55f * h.deep, Side::Hi), 0, 0, FolkAct::Talk, TowerUse::Work, "salesman"); q.from = 10; q.to = 18;
        TowerSpot& v = k.spot(h.at(.5f * h.wide, .55f * h.deep + 1.45f, Side::Door), 0, 0, FolkAct::Gaze, TowerUse::Gaze, "somebody who might buy"); v.from = 11; v.to = 17;
        palm(k.w.h, h.u(.35f * h.wide, h.deep - .7f), k.y, h.v(.35f * h.wide, h.deep - .7f), 2.1f, kPaper); palm(k.w.h, h.u(.65f * h.wide, h.deep - .7f), k.y, h.v(.65f * h.wide, h.deep - .7f), 2.1f, kPaper);
        k.spots(h.room, 2.6f, 80);
    }
    // The show flat goes round the corner of the house: sitting room, kitchen, bedroom, bath.
    in.label = "SHOW FLAT";
    {
        const Den h = corner(k, r, 0, true, home, "Show flat: sitting room", in);
        const float mid = .5f * h.deep + .6f;
        const Face f = h.at(h.wide - 1.0f, mid, Side::Lo);
        sofa(k.w, f, 2.4f, Vec3(.20f, .30f, .34f)); { const Box3 b = k.box(h.room); rug(k.w, h.u(h.wide - 2.5f, mid) - 1.3f, h.u(h.wide - 2.5f, mid) + 1.3f, std::max(b.v0, h.v(h.wide - 2.5f, mid) - 1.6f), std::min(b.v1, h.v(h.wide - 2.5f, mid) + 1.6f), k.y + .004f, Vec3(.46f, .40f, .30f), Vec3(.20f, .30f, .34f)); }
        lowTable(k, h.u(h.wide - 2.6f, mid), h.v(h.wide - 2.6f, mid), .32f, .55f, kWalnut * 1.4f);
        for (float z : { -.9f, .9f }) { const Face c = h.at(h.wide - 4.1f, mid + z, Side::Hi); if (h.wide < 6.2f) break; chair(k.part(c), c, Seat::Club, Vec3(.50f, .30f, .12f)); k.solid(c, -.4f, .4f, 0, .46f, -.42f, .38f); }
        books(k.w.h, h.wall(Side::Back), h.run(Side::Back, .5f, 1.9f).a, h.run(Side::Back, .5f, 1.9f).b, 0, 5, .36f, .035f, kPaper);
        painting(k.w.h, h.wall(h.shut()), h.on(h.shut(), mid), 1.35f, 1.9f, 1.1f, Picture::Strokes, kPaper);
        {   // Laid for six who have not been asked yet.
            const Face t = h.at(h.off(h.other(), 7.8f), h.deep - 2.4f, Side::Door);
            NyPart& q = k.part(t);
            crate(q.of(K::Varnished), t, -1.3f, 1.3f, .71f, .75f, -.5f, .5f, kWalnut * 1.6f, 0); for (float x : { -1.1f, 1.1f }) for (float z : { -.4f, .4f }) crate(q.of(K::Varnished), t, x - .03f, x + .03f, 0, .71f, z - .03f, z + .03f, kWalnut * 1.4f, kNoFoot);
            k.solid(t, -1.3f, 1.3f, 0, .75f, -.5f, .5f);
            for (float x : { -.8f, 0.0f, .8f }) for (float z : { -1.0f, 1.0f }) {
                const Face c{ t.at(x, 0, z * .82f), t.r * -z, t.n * -z, 0 };
                chair(k.part(c), c, Seat::Slat, kWalnut * 1.4f); k.solid(c, -.22f, .22f, 0, .46f, -.22f, .22f);
                rod(q.of(K::Plaster), t.at(x, .75f, z * .30f), t.at(x, .76f, z * .30f), .13f, .13f, kPaper, 13); beam(q.of(K::Metal), t.at(x + .18f, .755f, z * .36f), t.at(x + .18f, .755f, z * .20f), .006f, kSteel);
            }
            lathe(q.of(K::Plaster), t.at(0, .75f, 0), { { .14f, 0 }, { .24f, .09f }, { .22f, .09f }, { 0, .03f } }, kSage * 1.4f, 13);
            for (int i = 0; i < 5; ++i) ball(q.of(K::Moulded), t.at(.09f * std::cos(1.3f * (float)i), .84f, .09f * std::sin(1.3f * (float)i)), Vec3(.045f, .045f, .045f), i % 2 ? kSafety : kSage * 1.8f, 5, 8);
            const Run w = h.run(Side::Door, 2.6f, std::min(h.wide - 1.2f, 6.2f));                     // a sideboard, a mirror over it
            bar(k.part(shifted(w.f, w.mid())).of(K::Varnished), w.f, w.a, w.b, .12f, .82f, .02f, .48f, kWalnut * 1.5f, 0); k.solid(w.f, w.a, w.b, 0, .82f, 0, .48f);
            for (float x = w.a + .9f; x < w.b - .3f; x += .9f) bar(k.part(shifted(w.f, w.mid())).of(K::SignBoard), w.f, x - .004f, x + .004f, .15f, .79f, .48f, .484f, kBlack, 0);
            deskLamp(k.part(shifted(w.f, w.mid())), w.f.at(w.a + .4f, .82f, .25f), w.f.r, kPaper);
            palm(k.w.h, h.u(h.off(h.other(), .7f), h.deep - .7f), k.y, h.v(h.off(h.other(), .7f), h.deep - .7f), 2.0f, kPaper);
        }
        k.act(f, 0, 1.0f, TowerAct::Visit, "Sit down as if it were yours", 1104, .9f);
        TowerSpot& p = k.spot(h.at(1.4f, h.deep - 2.4f, Side::Hi), 0, 0, FolkAct::Gaze, TowerUse::Gaze, "somebody who might buy"); p.from = 11; p.to = 17;
        k.spots(h.room, 2.4f, 80);
    }
    {
        const Den h = corner(k, r, 0, false, home, "Show flat: kitchen", in);
        kitchenette(k, h.room, h.way, Vec3(.30f, .40f, .36f));
    }
    in.label = "BEDROOM";
    {
        const Den h = corner(k, r, 2, true, home, "Show flat: bedroom", in);
        const Face f = h.hang(h.shut(), .55f * h.deep);
        bed(k.w, f, Bed::Hotel, Vec3(.24f, .32f, .38f));
        for (float x : { -1.25f, 1.25f }) { crate(k.part(f).of(K::Varnished), f, x - .24f, x + .24f, 0, .52f, .04f, .44f, kWalnut * 1.4f, kNoFoot); k.solid(f, x - .24f, x + .24f, 0, .52f, 0, .44f); deskLamp(k.part(f), f.at(x, .52f, .2f), f.r, kPaper); }
        painting(k.w.h, f, 0, 1.45f, 1.4f, .7f, Picture::Fields, kPaper);
        {   // By the windows: a chair to be lazy in, a glass to look into.
            const Face c = h.at(h.off(h.other(), 1.7f), h.deep - 2.2f, h.shut()); chair(k.part(c), c, Seat::Club, Vec3(.40f, .20f, .18f)); k.solid(c, -.4f, .4f, 0, .46f, -.42f, .38f);
            lowTable(k, h.u(h.off(h.other(), 1.7f), h.deep - 3.4f), h.v(h.off(h.other(), 1.7f), h.deep - 3.4f), .3f, .3f, kWalnut * 1.4f);
            const Face t = h.at(h.off(h.other(), 1.0f), .42f * h.deep, h.shut());
            crate(k.part(t).of(K::Varnished), t, -.75f, .75f, .66f, .74f, -.26f, .26f, kWalnut * 1.5f, 0); for (float x : { -.7f, .7f }) crate(k.part(t).of(K::Varnished), t, x - .03f, x + .03f, 0, .66f, -.24f, .24f, kWalnut * 1.4f, kNoFoot);
            crate(k.part(t).of(K::Brushed), t, -.40f, .40f, .80f, 1.55f, -.22f, -.20f, kSteel * 1.2f, 0); k.solid(t, -.75f, .75f, 0, .8f, -.26f, .26f);
            const Face p = shifted(t, 0, .62f); chair(k.part(p), p, Seat::Stool, Vec3(.40f, .20f, .18f)); k.solid(p, -.2f, .2f, 0, .46f, -.2f, .2f);
            const float ru = h.u(h.off(h.shut(), 1.6f), .55f * h.deep), rv = h.v(h.off(h.shut(), 1.6f), .55f * h.deep);
            rug(k.w, ru - 1.4f, ru + 1.4f, rv - 1.7f, rv + 1.7f, k.y + .004f, Vec3(.40f, .36f, .30f), Vec3(.24f, .32f, .38f));
        }
        const Run w = h.run(Side::Door, 2.2f, h.wide - 1.2f);
        bar(k.part(shifted(w.f, w.mid())).of(K::Wood), w.f, w.a, w.b, 0, 2.3f, 0, .58f, kPaper, kNoFoot); for (float x = w.a + .6f; x < w.b - .2f; x += .6f) bar(k.part(shifted(w.f, w.mid())).of(K::Wood), w.f, x - .006f, x + .006f, .05f, 2.25f, .58f, .586f, kSlate, 0);
        k.solid(w.f, w.a, w.b, 0, 2.3f, 0, .58f);
        k.spots(h.room, 2.4f, 65);
    }
    in.label = "BATHROOM";
    { const Den h = corner(k, r, 2, false, tiled, "Show flat: bathroom", in); bathroom(k, h.room, h.way, kTileWhite);
      const Run w = h.run(Side::Back, .8f, h.wide - .8f); sample(k, w.f, w.a, w.b, true); }
    // Behind the lifts, where it is signed: and one office floor, furnished, with nobody in it yet.
    const Ends g = endsOf(k, r, 2);
    const std::vector<Bay> rooms = k.bays(2, 10.0f, g.a, g.b);
    for (size_t i = 0; i < rooms.size(); ++i) {
        const Den h(k, k.roomOn(rooms[i], k.V1 - depthOf(k, r, 2), i == 0 ? gal : work, i == 0 ? "Show office" : i == 1 ? "Contracts" : "Mortgages"), 0);
        d.label = i == 0 ? "SHOW OFFICE" : i == 1 ? "CONTRACTS" : "MORTGAGES"; h.door(1.0f, d);
        const Box3 b = k.box(h.room);
        if (i == 0) {
            DeskField q; q.what = "somebody trying the chairs"; q.from = 13; q.to = 13.6f; q.partitions = true; q.cloth = Vec3(.44f, .40f, .32f); q.desk = Desk::Clerk;
            deskField(k, b.u0 + 1.0f, b.u1 - 1.0f, b.v0 + 2.4f, b.v1 - .8f, kToFront, q); k.troughs(h.room, 3.0f, 80);
            k.act(h.at(.5f * h.wide, 1.6f, Side::Back), 0, 0, TowerAct::Desk, "Ask who is to work here", 1105, 1.0f);
        } else {
            for (int j = 0; j < 2; ++j) { const Face t = h.at(.5f * h.wide, 4.0f + 5.0f * (float)j, Side::Door); if (4.0f + 5.0f * (float)j > h.deep - 1.6f) break; desk(k.w, t, 1.8f, Desk::Boss, false); deskChair(k.w, shifted(t, 0, -1.42f), kLeather); TowerSpot& p = k.spot(shifted(t, 0, -1.42f), 0, 0, FolkAct::SitTalk, TowerUse::Work, i == 1 ? "solicitor" : "lender"); p.table = .76f; p.seat = .48f; p.from = 10; p.to = 17;
                for (float x : { -.45f, .45f }) { const Face c{ t.at(x, 0, .95f), t.r * -1.0f, t.n * -1.0f, 0 }; chair(k.part(c), c, Seat::Shell, Vec3(.36f, .30f, .20f)); if (x < 0) { TowerSpot& v = k.spot(c, 0, 0, FolkAct::SitTalk, TowerUse::Wait, "buyer"); v.from = 11; v.to = 16; } } }
            const Run w = h.run(Side::Hi, .6f, h.deep - .8f); cabinets(k.w, w.f, w.a, std::max(1, (int)(w.len() / .47f)), kPaper * .8f);
            k.spots(h.room, 2.6f, 75);
        }
    }
    { const Den h = sideRoom(k, r, 1, work, "Children's corner", d); waitingRoom(k, h.room, h.way, Vec3(.50f, .30f, .12f)); }
    { const Den h = sideRoom(k, r, 3, work, "Film of the tower", d);
      monitorOn(k.w, h.wall(Side::Back), h.on(Side::Back, .5f * h.wide), .9f, 2.4f, .06f, 4);
      for (int i = 0; i < 2; ++i) { const Face f = h.at(.5f * h.wide, h.deep - 3.0f - 1.2f * (float)i, Side::Back); if (h.deep - 3.0f - 1.2f * (float)i < 1.6f) break; bench(k.w, f, -1.8f, 1.8f, kWalnut * 1.4f, false); if (!i) { TowerSpot& p = k.spot(f, .5f, 0, FolkAct::Sit, TowerUse::Wait, "somebody who might buy"); p.from = 11; p.to = 17; } }
      k.spots(h.room, 2.6f, 45); }
    const Inner n = innerRooms(k, r, work, "Brochures", "Cushions");
    if (n.left >= 0) { k.door(n.left, 3, k.cv, d); storeRoom(k, n.left, 3, 2); }
    if (n.right >= 0) { k.door(n.right, 1, k.cv, d); storeRoom(k, n.right, 1, 1); }
    HallLook h; h.pictures = true; dressHalls(k, r, h);
}

// ------------------------------------------------- those who draw it and count it ---
void drawingBoard(Storey& k, const Face& f, const char* who) {
    NyPart& q = k.part(f);
    for (float x : { -.55f, .55f }) { beam(q.of(K::Softwood), f.at(x, 0, -.35f), f.at(x, .95f, .05f), .026f, kPly); beam(q.of(K::Softwood), f.at(x, 0, .30f), f.at(x, .80f, -.05f), .026f, kPly); }
    block(q.of(K::Softwood), f.at(0, 1.02f, 0), f.r * .78f, kUp * .20f - f.n * .46f, f.n * .008f + kUp * .018f, kPly * 1.3f);
    block(q.of(K::Paper), f.at(0, 1.045f, .01f), f.r * .64f, kUp * .165f - f.n * .38f, f.n * .001f + kUp * .002f, kPaper);
    for (int i = 0; i < 6; ++i) { const float t = -.7f + .28f * (float)i; beam(q.of(K::Plaster), f.at(-.5f, 1.052f + .165f * t, .012f - .38f * t), f.at(.5f - .1f * (float)(i % 3), 1.052f + .165f * t, .012f - .38f * t), .002f, kSlate); }
    beam(q.of(K::Wood), f.at(-.72f, 1.02f, .10f), f.at(.72f, 1.02f, .10f), .012f, kOak * 1.5f);
    k.solid(f, -.78f, .78f, 0, 1.15f, -.45f, .45f);
    const Face s{ f.at(0, 0, .85f), f.r * -1.0f, f.n * -1.0f, 0 };
    chair(k.part(s), s, Seat::Stool, kPly);
    TowerSpot& p = k.spot(s, 0, 0, FolkAct::SitStool, TowerUse::Work, who); p.seat = .74f; p.table = .95f; p.from = 8; p.to = 18;
}
void officesFloor(Storey& k, const Raw& w) {
    RoomLook l = look(kWhitewash, Ground::Tiles, Vec3(.40f, .38f, .34f), Vec3()); l.f.grain = .9f; l.blind = Blind::Venetian; l.cloth = kPaper; l.f.dress.crown = 0;
    RoomLook hall = l; hall.f.dress.dado = 1.1f; hall.f.dress.dadoCol = kPly; hall.f.dress.dadoSkin = K::Softwood;      // plywood, so that barrows do no harm
    RoomLook tiled = look(kTileWhite, Ground::Plain, kSlate, kSlate); tiled.f.dress.skin = K::Stone;
    const Ring r = ringed(k, hall, "Corridor");
    k.core(washrooms(k, tiled, hall, w.bare));
    DoorSpec d; d.look = TowerDoorLook::Timber; d.casing = kPly;
    int n = 0;
    auto one = [&](const Den& h, int kind) {
        const Box3 b = k.box(h.room);
        switch (kind) {
        case 0: {                                              // boards, rolls, a shelf of models that were not chosen
            const int across_ = std::max(1, (int)((h.wide - 1.6f) / 2.3f));
            for (int j = 0; j < 4; ++j) for (int i = 0; i < across_; ++i) { const float at_ = h.deep - 1.7f - 2.5f * (float)j; if (at_ < 2.4f) break; drawingBoard(k, h.at(1.5f + 2.3f * (float)i, at_, Side::Door), j % 2 ? "draughtsman" : "architect"); }
            const Run p = h.run(h.shut(), h.past(h.shut(), 1.0f), h.deep - 1.0f); board(k.w, p.f, p.mid(), 1.0f, std::min(3.4f, p.len()), 1.1f, false); k.act(p.f, p.mid(), .8f, TowerAct::Read, "Read the drawing of the storey you stand on", 1106, 1.0f);
            k.troughs(h.room, 3.0f, 85); break; }
        case 1: { DeskField q; q.what = "quantity surveyor"; q.most = 10; q.from = 8; q.to = 17; deskField(k, b.u0 + 1.0f, b.u1 - 1.4f, b.v0 + 1.9f, b.v1 - 1.9f, h.way == 2 ? kToBack : kToFront, q); const Run p = h.run(h.shut(), h.past(h.shut(), .6f), h.deep - .8f); cabinets(k.w, p.f, p.a, std::max(1, (int)(p.len() / .47f)), kSage * 1.3f); k.troughs(h.room, 3.0f, 80); break; }
        case 2: meetingRoom(k, h.room, h.way, kPly, kSafety * .8f); break;
        case 3: {                                              // first aid, and the rules
            const Run p = h.run(Side::Hi, 1.0f, h.deep - 1.0f); lockers(k.w, p.f, p.a, 3, kRed); const Face f = h.hang(Side::Back, .55f * h.wide); bed(k.w, f, Bed::Cot, kRed * .7f);
            const Face q = h.wall(Side::Lo); written(k.part(shifted(q, h.on(Side::Lo, 2.6f))).of(K::Plaster), q, h.on(Side::Lo, 2.6f), 1.7f, .20f, 2.6f, "41 DAYS WITHOUT", .01f, kRed); written(k.part(shifted(q, h.on(Side::Lo, 2.6f))).of(K::Plaster), q, h.on(Side::Lo, 2.6f), 1.4f, .20f, 2.6f, "AN ACCIDENT", .01f, kRed);
            const Face o = h.at(.5f * h.wide, 2.9f, Side::Door); desk(k.w, o, 1.3f, Desk::Steel, false); deskChair(k.w, shifted(o, 0, -1.22f), kSlate); TowerSpot& s = k.spot(shifted(o, 0, -1.22f), 0, 0, FolkAct::SitTable, TowerUse::Work, "site nurse"); s.table = .76f; s.seat = .48f; s.from = 7; s.to = 16;
            k.act(o, 0, .8f, TowerAct::Treat, "Have the splinter taken out", 15, .9f); k.troughs(h.room, 3.0f, 75); break; }
        case 4: { OfficeLook o; o.desk = Desk::Boss; o.sofa = o.books = true; o.what = "site manager"; o.from = 7; o.to = 18; privateOffice(k, h.room, across(h.way), h.way, o); break; }
        case 5: kitchenette(k, h.room, h.way, kPly * 1.2f); break;
        case 6: copyRoom(k, h.room, h.way); break;
        case 7: lockerRoom(k, h.room, h.way, kSafety * .8f); break;
        default: {                                             // pieces of the house to look at: a corner of the glass wall, a beam's end, bricks
            for (int i = 0; i < 3; ++i) {
                const float s = .5f * h.wide + (i - 1) * std::min(2.6f, .3f * h.wide), at_ = .55f * h.deep;
                const Face f = h.at(s, at_, Side::Door);
                NyPart& q = k.part(f);
                crate(q.of(K::Wood), f, -.6f, .6f, 0, .35f, -.4f, .4f, kPaper, kNoFoot); k.solid(f, -.6f, .6f, 0, 1.7f, -.4f, .4f);
                if (i == 0) { for (float x : { -.5f, 0.0f, .5f }) crate(q.of(K::Brushed), f, x - .035f, x + .035f, .35f, 1.7f, -.07f, .07f, kSteel, kNoFoot); for (float x : { -.25f, .25f }) crate(q.of(K::Brushed), f, x - .21f, x + .21f, .40f, 1.65f, -.008f, .008f, Vec3(.18f, .30f, .34f), 0); }
                else if (i == 1) blockWall(k, shifted(f, 0, 0, .35f), 1.0f, 1.2f, true);
                else { crate(q.of(K::Metal), f, -.5f, .5f, .35f, .39f, -.2f, .2f, kRust * 1.6f, 0); crate(q.of(K::Metal), f, -.5f, .5f, .39f, .85f, -.02f, .02f, kRust * 1.4f, 0); crate(q.of(K::Metal), f, -.5f, .5f, .85f, .89f, -.2f, .2f, kRust * 1.6f, 0); }
                if (i == 2) k.act(f, 0, .8f, TowerAct::Read, "Read what the beam will carry", 1107, .9f);
            }
            const Run p = h.run(h.shut(), h.past(h.shut(), 1.0f), h.deep - 1.0f); sample(k, p.f, p.a, std::min(p.b, p.a + 3.4f), true); k.spots(h.room, 2.6f, 80); } }
    };
    static const char* const names[9] = { "Architects", "Surveyors", "Site meetings", "First aid", "Site manager", "Tea", "Prints", "Lockers", "Samples" };
    static const int order[12] = { 0, 4, 1, 8, 2, 7, 5, 0, 3, 6, 1, 2 };
    auto next = [&] { const int kind = order[n++ % 12]; d.label = names[kind]; return kind; };
    for (int wall : { 0, 2 }) {
        const Ends e = endsOf(k, r, wall);
        { const int q = next(); one(corner(k, r, wall, true, l, names[q], d), q); }
        for (const Bay& b : k.bays(wall, 9.0f, e.a, e.b)) {
            const int q = next();
            const Den h(k, k.roomOn(b, wall == 0 ? k.V0 + depthOf(k, r, 0) : k.V1 - depthOf(k, r, 2), l, names[q]), across(wall));
            h.door(.90f, d);
            one(h, q);
        }
        { const int q = next(); one(corner(k, r, wall, false, l, names[q], d), q); }
    }
    for (int wall : { 1, 3 }) { const int q = wall == 1 ? 7 : 3; d.label = names[q]; one(sideRoom(k, r, wall, l, names[q], d), q); }
    const Inner in = innerRooms(k, r, w.board, "Old drawings", "Instruments");
    d.label = "STORE";
    if (in.left >= 0) { k.door(in.left, 3, k.cv, d); storeRoom(k, in.left, 3, 2); }
    if (in.right >= 0) { k.door(in.right, 1, k.cv, d); storeRoom(k, in.right, 1, 0); }
    HallLook h; h.metal = kSteel; dressHalls(k, r, h);
}

void floorOf(Storey& k) {
    const Raw w = raw(k);
    switch (k.plan.use) {
    case Show:     showFloor(k); break;
    case Offices:  officesFloor(k, w); break;
    case Studs:    studsFloor(k, w); break;
    case Blocks:   blocksFloor(k, w); break;
    case Glaziers: glaziersFloor(k, w); break;
    case Frame:    openFloor(k); return;
    default:       tradesFloor(k, w); break;
    }
    mastOutside(k);
}

// -------------------------------------------------------------- behind the gate ---
void meshFence(Storey& k, const Face& f, float a, float b, float high) {      // chain link between posts
    NyPart& q = k.part(shifted(f, .5f * (a + b)));
    Mesh& m = q.of(K::Metal);
    const int n = std::max(1, (int)std::lround((b - a) / 1.6f));
    for (int i = 0; i <= n; ++i) rod(m, f.at(lerpf(a, b, (float)i / (float)n), 0, 0), f.at(lerpf(a, b, (float)i / (float)n), high, 0), .025f, .025f, kSteel, 6);
    beam(m, f.at(a, high, 0), f.at(b, high, 0), .02f, kSteel); beam(m, f.at(a, .06f, 0), f.at(b, .06f, 0), .012f, kSteel);
    const float h = high - .06f;
    for (float x = a - h; x < b; x += .16f) for (float s : { 0.0f, 1.0f }) {   // wires both ways, cut at the ends of the frame
        const float x0 = std::max(a, x), x1 = std::min(b, x + h);
        if (x1 - x0 < .02f) continue;
        const float y0 = .06f + (x0 - x), y1 = .06f + (x1 - x);
        beam(m, f.at(x0, s > 0 ? high + .06f - y0 : y0, 0), f.at(x1, s > 0 ? high + .06f - y1 : y1, 0), .0035f, kSteel * .9f);
    }
    k.solid(f, a, b, 0, high, -.03f, .03f, Surface::ThinMetal);
}
void groundOf(Storey& k) {
    const Raw w = raw(k);
    GroundLook g;
    g.lobby = w.block; g.lobby.zone = TowerZone::Staff; g.lobby.ambient = .36f;
    g.hall = w.bare; g.back = w.bare;
    g.left = "Site office"; g.right = "Tools and canteen";
    g.leftLook = w.painted; g.leftLook.f.ground = Ground::Boards; g.leftLook.f.fa = kPly * .95f; g.leftLook.f.fb = kPly * .85f; g.leftLook.f.grain = .6f;
    g.rightLook = w.bare; g.metal = kPly;
    const GroundPlan p = groundFloor(k, g, { "Drying room", "Cement", "Pipes", "Site switchboard" });
    k.core(rawCore(k, w.block));
    const Box3 b = k.box(p.lobby);
    {   // Through the turnstile, past the man with the list; behind it the yard has moved indoors.
        const float v = b.v0 + 5.0f;
        turnstiles(k, k.cu - 3.4f, k.cu + 3.4f, v, kSiteYellow);
        meshFence(k, k.at(.5f * (b.u0 + k.cu - 3.4f), v, kToFront), -.5f * (k.cu - 3.4f - b.u0) + .05f, .5f * (k.cu - 3.4f - b.u0) - .1f, 2.1f);
        meshFence(k, k.at(.5f * (b.u1 + k.cu + 3.4f), v, kToFront), -.5f * (b.u1 - k.cu - 3.4f) + .1f, .5f * (b.u1 - k.cu - 3.4f) - .05f, 2.1f);
        guardDesk(k, k.at(k.cu + 6.8f, b.v0 + 3.1f, kToLeft), 2.4f, kPly, kSlate, "gateman");
        const Face l = k.wall(p.lobby, 3), r = k.wall(p.lobby, 1);
        const float x = k.x(p.lobby, 3, b.v0 + 1.4f), y = k.x(p.lobby, 1, b.v0 + 6.8f);
        (void)r; (void)y;
        for (int i = 0; i < 6; ++i) { const float a = x - .7f + .28f * (float)i; ball(k.part(shifted(l, x)).of(K::Plaster), l.at(a, 1.75f, .13f), Vec3(.11f, .09f, .13f), i % 3 ? kSiteYellow : kPaper, 5, 9); rod(k.part(shifted(l, x)).of(K::Metal), l.at(a, 1.70f, 0), l.at(a, 1.70f, .13f), .012f, .012f, kSteel, 5); }
        board(k.w, l, k.x(p.lobby, 3, b.v0 + 6.9f), 1.0f, 2.2f, 1.2f, true); k.act(l, k.x(p.lobby, 3, b.v0 + 6.9f), .8f, TowerAct::Read, "Read the rules of the site", 1108, 1.0f);
        written(k.part(shifted(l, k.x(p.lobby, 3, b.v0 + 6.9f))).of(K::Moulded), l, k.x(p.lobby, 3, b.v0 + 6.9f), 2.35f, .22f, 2.4f, "HARD HATS", .01f, kRed);
        mixer(k, k.at(b.u0 + 3.2f, b.v0 + 11.0f, kToRight), kSafety); mixer(k, k.at(b.u0 + 3.2f, b.v0 + 13.4f, kToRight), kSiteYellow);
        heap(k, k.w.h.at(b.u0 + 6.4f, k.y, b.v0 + 12.2f), 1.5f, .95f, Vec3(.50f, .41f, .26f)); heap(k, k.w.h.at(b.u0 + 9.2f, k.y, b.v0 + 9.2f), 1.1f, .7f, kBlock * 1.2f);
        hand(k, k.at(b.u0 + 3.2f, b.v0 + 11.0f, kToRight), .1f, 1.0f, FolkAct::Counter, "mixer man"); hand(k, k.at(b.u0 + 6.4f, b.v0 + 10.2f, kToBack), 0, 0, FolkAct::Sweep, "labourer", false);
        barrow(k, k.at(b.u0 + 5.2f, b.v0 + 8.2f, kToRight)); barrow(k, k.at(b.u0 + 5.2f, b.v0 + 7.2f, kToRight));
        blockPallet(k, k.at(b.u1 - 2.2f, b.v0 + 8.4f, kToFront), 5); blockPallet(k, k.at(b.u1 - 2.2f, b.v0 + 9.8f, kToFront), 3); boards(k, k.at(b.u1 - 5.2f, b.v0 + 8.6f, kToFront), 2.4f, 1.2f, 22, kPly);
        // The hoist: a cage in a frame, its gate up, a bell on a string.
        const Face h = k.at(b.u1 - 3.2f, b.v0 + 14.4f, kToFront);
        NyPart& q = k.part(h);
        Mesh& m = q.of(K::Metal);
        const float up = k.top - k.y;
        for (float u : { -1.35f, 1.35f }) for (float d : { -1.2f, 1.0f }) { beam(m, h.at(u, 0, d), h.at(u, up, d), .05f, kSiteYellow); }
        for (float e : { -1.0f, 1.0f }) for (int i = 0; i < 3; ++i) beam(m, h.at(e * 1.35f, up * (float)i / 3.0f, i & 1 ? 1.0f : -1.2f), h.at(e * 1.35f, up * (float)(i + 1) / 3.0f, i & 1 ? -1.2f : 1.0f), .025f, kSiteYellow);
        crate(q.of(K::Softwood), h, -1.25f, 1.25f, 0, .10f, -1.1f, .95f, kPly, kNoFoot); k.solid(h, -1.25f, 1.25f, 0, .10f, -1.1f, .95f);
        for (int i = 0; i < 12; ++i) for (float e : { -1.25f, 1.25f }) beam(m, h.at(e, .1f, -1.1f + .185f * (float)i), h.at(e, 1.9f, -1.1f + .185f * (float)i), .008f, kSteel);
        for (int i = 0; i < 14; ++i) beam(m, h.at(-1.25f + .19f * (float)i, .1f, -1.1f), h.at(-1.25f + .19f * (float)i, 1.9f, -1.1f), .008f, kSteel);
        k.solid(h, -1.4f, -1.2f, 0, 2.0f, -1.2f, 1.0f, Surface::ThinMetal); k.solid(h, 1.2f, 1.4f, 0, 2.0f, -1.2f, 1.0f, Surface::ThinMetal); k.solid(h, -1.3f, 1.3f, 0, 2.0f, -1.2f, -1.08f, Surface::ThinMetal);
        crate(m, h, -1.3f, 1.3f, 2.35f, 2.85f, .92f, .98f, kSiteYellow, 0); written(q.of(K::Moulded), h, 0, 2.48f, .24f, 2.3f, "HOIST  12 MEN", .99f, kBlack);
        k.act(h, 0, -.2f, TowerAct::Hoist, "Ride the hoist to the steel", 0, 1.2f); hand(k, h, 1.9f, 1.4f, FolkAct::Call, "hoist man", false);
        for (float d : { 2.6f, 7.4f, 11.0f, 15.6f }) bulbs(k, k.w.h.at(b.u0 + .3f, b.y1 - .5f, b.v0 + d), k.w.h.at(b.u1 - .3f, b.y1 - .5f, b.v0 + d), 3);
    }
    scatter(k, square(b.u0 + 1.0f, b.u1 - 1.0f, b.v0 + 6.4f, b.v1 - 1.6f), 3.4f, kPlanks | kSaws | kSkips | kSacks | kBoards, { square(k.cu - 3.0f, k.cu + 3.0f, b.v0, b.v1), square(b.u1 - 5.2f, b.u1, b.v0 + 12.6f, b.v1) });
    stains(k, square(b.u0, b.u1, b.v0 + 6.0f, b.v1), 14);
    if (p.left >= 0) {   // plans on every wall, telephones, somebody shouting at a lorry
        const Den d(k, p.left, 0);
        const Run lo = d.run(Side::Lo, 1.6f, d.deep - 1.2f);
        for (int i = 0; i < 4; ++i) {
            const float x = lerpf(lo.a + 1.4f, lo.b - 1.4f, (float)i / 3.0f);
            Mesh& m = k.part(shifted(lo.f, x)).of(K::Plaster);
            panel(m, lo.f, x - 1.2f, x + 1.2f, 1.0f, 2.5f, .012f, i & 1 ? kPaper : Vec3(.10f, .20f, .44f));
            const Vec3 ink = i & 1 ? kSlate : kPaper;
            if (i & 1) for (int j = 0; j < 9; ++j) { const float a = x - 1.1f + .2f * (float)j; panel(m, lo.f, a, a + .3f + .07f * (float)(j * 3 % 5), 2.32f - .13f * (float)j, 2.40f - .13f * (float)j, .015f, j % 3 ? kNavy * 3.0f : kRed); }       // bars creeping to the right: when all this was to be ready
            else { for (int j = 0; j <= 11; ++j) beam(m, lo.f.at(x - .45f, 1.1f + .115f * (float)j, .015f), lo.f.at(x + .45f, 1.1f + .115f * (float)j, .015f), .003f, ink); for (float e : { -.45f, -.15f, .15f, .45f }) beam(m, lo.f.at(x + e, 1.1f, .015f), lo.f.at(x + e, 2.37f, .015f), .004f, ink); }
        }
        k.act(lo.f, lerpf(lo.a + 1.4f, lo.b - 1.4f, 1.0f / 3.0f), .85f, TowerAct::Read, "Read when it was to be finished", 1109, 1.0f);
        for (int i = 0; i < 6; ++i) { const Face t = d.at((i % 2 ? .70f : .32f) * d.wide, 3.6f + 4.0f * (float)(i / 2), Side::Door); planTable(k, t, 21u + (uint32_t)i); if (i % 3 == 0) hand(k, t, -.4f, .85f, FolkAct::Paper, i ? "engineer" : "site agent"); if (i % 3 == 2) { hand(k, t, .1f, .85f, FolkAct::Counter, "engineer"); hand(k, t, .6f, -.85f, FolkAct::Talk, "foreman", false); } }
        const Box3 r = k.box(p.left);
        DeskField q; q.what = "site clerk"; q.from = 7; q.to = 16.5f; q.most = 6;
        deskField(k, r.u0 + 1.2f, r.u1 - 1.6f, r.v0 + 16.4f, r.v1 - 1.9f, kToFront, q);
        const Run hi = d.run(Side::Hi, 12.0f, d.deep - 3.0f); cabinets(k.w, hi.f, hi.a, 4, kSage * 1.2f);
        k.troughs(p.left, 3.6f, 85);
    }
    if (p.right >= 0) {
        const Den d(k, p.right, 0);
        const Box3 r = k.box(p.right);
        // The cage: everything with a plug on it, behind wire, signed for.
        const float v = r.v0 + 9.6f, u = r.u0 + 6.2f, m0 = .5f * (u + r.u1), half = .5f * (r.u1 - u);
        meshFence(k, k.at(m0, v, kToFront), -half + .05f, half - 1.3f, 2.4f);                                       // the gate is what is left at the right
        meshFence(k, k.at(u, .5f * (v + r.v0 + 17.4f), kToLeft), -.5f * (r.v0 + 17.4f - v), .5f * (r.v0 + 17.4f - v), 2.4f);
        meshFence(k, k.at(m0, r.v0 + 17.4f, kToFront), -half, half, 2.4f);
        rack(k, k.wall(p.right, 1), std::min(k.x(p.right, 1, v + 1.6f), k.x(p.right, 1, v + 7.2f)), std::max(k.x(p.right, 1, v + 1.6f), k.x(p.right, 1, v + 7.2f)), 2.0f, .5f, 0);
        rack(k, k.at(m0 - .6f, r.v0 + 17.3f, kToFront), -half + 1.0f, half - 1.2f, 2.0f, .5f, 3);
        const Face c = k.at(m0 - 1.0f, v + 2.3f, kToFront);
        buffet(k.w, c, -1.6f, 1.6f, .95f, .55f, K::Softwood, kPly, kPly * 1.2f, 3); hand(k, c, 0, -.95f, FolkAct::Counter, "storeman", false).table = .95f;
        for (int i = 0; i < 4; ++i) { const float x = -1.2f + .75f * (float)i; Mesh& m = k.part(c).of(K::Metal); crate(m, c, x - .16f, x + .10f, .95f, 1.10f, -.36f, -.20f, i & 1 ? kSiteYellow : kNavy * 2.5f, 0); rod(m, c.at(x + .10f, 1.03f, -.28f), c.at(x + .32f, 1.03f, -.28f), .018f, .008f, kSteel, 6); }
        k.act(c, .3f, .75f, TowerAct::Rivet, "Sign for a hammer and work a shift", 1, 1.0f);
        signOver(k.w, k.at(m0, v, kToFront), 0, 2.45f, .22f, "TOOLS", kSiteYellow, kBlack);
        // Before it, a hut with its stove; what they eat, they eat standing up or on a bench.
        hut(k, k.at(r.u0 + 8.6f, r.v0 + 4.2f, kToBack), 9.0f, 3.4f, Vec3(.12f, .32f, .22f), "CANTEEN");
        const Face t = k.at(r.u0 + 8.0f, r.v0 + 2.2f, kToBack);
        buffet(k.w, shifted(t, 0, -.45f), -3.2f, 3.2f, .92f, .5f, K::Softwood, kPly * 1.1f, kSlate, 6); coffeePot(k, shifted(t, 0, -.7f), 1.2f, .92f, 7);
        k.act(t, 1.2f, .55f, TowerAct::Coffee, "Get tea in a tin mug", 7, .8f); hand(k, t, -1.4f, .55f, FolkAct::Cup, "labourer");
        for (int i = 0; i < 2; ++i) { const Face f = k.at(r.u0 + 4.6f + 5.4f * (float)i, r.v0 + 6.9f, kToBack); bench(k.w, f, -1.6f, 1.6f, kPly, false); for (float x : { -.8f, .7f }) { TowerSpot& s = k.spot(f, x, 0, i ? FolkAct::SitEat : FolkAct::SitPaper, TowerUse::Lunch, "labourer"); s.from = 11.5f; s.to = 13; } }
        // Behind the cage: drums and lengths of everything.
        for (int i = 0; i < 3; ++i) drumOf(k, k.at(r.u0 + 4.6f + 3.4f * (float)i, r.v1 - 3.4f, kToFront), .62f - .1f * (float)i, i & 1 ? kNavy * 2.4f : kRed * .7f);
        for (float e : { 1.0f, 5.6f, 8.6f, 13.6f, 20.0f }) bulbs(k, k.w.h.at(r.u0 + .4f, r.y1 - .5f, r.v0 + e), k.w.h.at(r.u1 - .4f, r.y1 - .5f, r.v0 + e), 2);
        scatter(k, square(r.u0 + 1.0f, r.u1 - 1.0f, r.v0 + 18.4f, r.v1 - 1.0f), 3.4f, kPlanks | kDrums | kBoards | kSkips);
        stains(k, r, 12);
        (void)d;
    }
    lockerRoom(k, p.back[0], 0, kNavy * 2.0f);
    {   const Den d(k, p.back[1], 0);
        for (int i = 0; i < 6; ++i) { const float s = 2.8f + 3.2f * (float)(i % 3), at_ = d.deep - 1.4f - 3.2f * (float)(i / 3); if (s > d.wide - 1.2f) continue; sacks(k, d.at(s, at_, Side::Door), 2.0f, 3 + (i * 5) % 6, i % 2 ? kPaper * .8f : Vec3(.42f, .38f, .30f)); }
        hand(k, d.at(2.8f, d.deep - 1.4f, Side::Door), .2f, .95f, FolkAct::Bags, "labourer"); cagedLight(d); }
    {   const Den d(k, p.back[2], 0);
        const Box3 q = k.box(d.room);
        racks(k, q.u0 + 1.8f, q.u1 - .1f, q.v0 + 2.0f, q.v1 - .3f, false, 0); cagedLight(d); }
    switchRoom(k, p.back[3], 0);
    if (p.dock >= 0) loadingDock(k, p.dock);
}
}
}

const KindRule kSite = { wing::plansOf, wing::groundOf, wing::floorOf };

} } // namespace pm::nytower
