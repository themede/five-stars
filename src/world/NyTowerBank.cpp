// NyTowerBank.cpp - Corliss Tower away from the dealing floors: the vault and its boxes,
// the people who move the paper, the computers, the restaurant in the sky, the clients'
// quiet rooms, a gymnasium, those who listen in, and the chairman.
#include "NyTowerTrading.h"
#include <cmath>
#include <cstdio>

namespace pm { namespace nytower { namespace corliss {
using namespace nymesh;
using namespace towercore;

namespace {
const Vec3 kIce(.74f, .86f, 1.0f), kBar(.72f, .50f, .12f);

float midU(const Box3& b) { return .5f * (b.u0 + b.u1); }
float midV(const Box3& b) { return .5f * (b.v0 + b.v1); }

void tableTop(Storey& k, const Face& f, float hx, float hz, float high, const Vec3& top, const Vec3& leg) {
    NyPart& q = k.part(f);
    crate(q.of(K::Wood), f, -hx, hx, high - .045f, high, -hz, hz, top, 0);
    for (float x : { -hx + .08f, hx - .08f }) for (float d : { -hz + .08f, hz - .08f }) beam(q.of(K::Metal), f.at(x, 0, d), f.at(x, high - .04f, d), .026f, leg);
    k.solid(f, -hx, hx, 0, high, -hz, hz);
}
// A table laid for a meal, chairs round it.
void laid(Storey& k, const Face& f, float hx, float hz, int per, bool heads, const Vec3& cloth, Seat seat, const Vec3& chairs, const char* who) {
    NyPart& q = k.part(f);
    Mesh &c = q.of(K::Plaster), &m = q.of(K::Metal);
    crate(c, f, -hx, hx, .72f, .75f, -hz, hz, cloth, 0);
    crate(c, f, -hx - .01f, hx + .01f, .46f, .722f, -hz - .01f, hz + .01f, cloth * .92f, kNoFoot | kNoTop);
    crate(m, f, -.10f, .10f, 0, .5f, -.10f, .10f, kSlate, kNoFoot);
    k.solid(f, -hx + .04f, hx - .04f, 0, .75f, -hz + .04f, hz - .04f);
    static const Vec3 food[4] = { { .46f, .24f, .08f }, { .20f, .34f, .08f }, { .58f, .16f, .06f }, { .66f, .60f, .48f } };
    for (float s : { -1.0f, 1.0f }) for (int i = 0; i < per; ++i) {
        const float x = hx * (2 * ((float)i + .5f) / (float)per - 1);
        plateAt(c, f.at(x, .752f, s * (hz - .18f)), .12f, k.g.of(food));
        glassAt(m, f.at(x + .17f, .752f, s * (hz - .30f)), .14f, k.g.chance(.4f) ? Vec3(.32f, .04f, .05f) : Vec3(.40f, .44f, .44f));
    }
    lathe(m, f.at(0, .752f, 0), { { .04f, 0 }, { .045f, .04f }, { .02f, .05f }, { 0, .05f } }, kBrass, 8);
    lathe(q.glow, f.at(0, .80f, 0), { { .012f, 0 }, { .016f, .02f }, { 0, .06f } }, kWarm * .9f, 6);
    spotsAround(k, f, hx, hz, per, heads, seat, chairs, k.g.chance(.6f) ? FolkAct::SitEat : FolkAct::SitDrink, TowerUse::Lunch, who);
}
// Ranges, a pass, pots: everything a restaurant's kitchen runs on. `way` is the wall with the door.
void kitchen(Storey& k, int room, int way, int id) {
    const Face f = k.wall(room, across(way));
    const Box3 b = k.box(room);
    const float a = .4f, e = f.len - .4f;
    buffet(k.w, shifted(f, 0, .85f), a, e, .90f, .80f, K::Brushed, kSteel, kIron * 2, std::max(3, (int)(f.len / .9f)));
    NyPart& q = k.part(shifted(f, .5f * f.len));
    Mesh& m = q.of(K::Metal);
    for (float x = a + .35f; x < e - .3f; x += .55f) {
        lathe(m, f.at(x, .90f, .30f), { { .15f, 0 }, { .16f, .012f }, { .10f, .014f } }, kBlack * 1.4f, 10);
        if (k.g.chance(.6f)) { const float r = k.g.in(.11f, .17f), h = k.g.in(.10f, .28f); lathe(m, f.at(x, .915f, .30f), { { r, 0 }, { r, h }, { r - .015f, h }, { r - .02f, .6f * h }, { 0, .6f * h } }, k.g.chance(.5f) ? kSteel : kCopper * 1.5f, 11); }
    }
    crate(m, f, a, e, 2.0f, 2.45f, .02f, 1.05f, kSteel * .9f, 0);                   // the hood
    for (float x = a + .6f; x < e; x += 1.6f) flat(k.w.h, q.glow, k.t.inPlan(f.at(x, 0, .5f)).x - .2f, k.t.inPlan(f.at(x, 0, .5f)).x + .2f, k.t.inPlan(f.at(x, 0, .5f)).z - .1f, k.t.inPlan(f.at(x, 0, .5f)).z + .1f, k.y + 1.995f, false, kWarm * .8f);
    const Face t = shifted(f, .5f * f.len, 2.75f);
    const float hx = std::max(.8f, .5f * f.len - 1.3f);
    buffet(k.w, shifted(t, 0, .45f), -hx, hx, .92f, .90f, K::Brushed, kSteel * .9f, kSteel * 1.1f, std::max(2, (int)(hx * 2)));
    NyPart& o = k.part(t);
    for (float x = -hx + .3f; x < hx - .2f; x += .7f) {
        if (k.g.chance(.5f)) plateAt(o.of(K::Plaster), t.at(x, .925f, .1f), .13f, Vec3(.40f, .26f, .08f));
        else crate(o.of(K::Wood), t, x - .16f, x + .16f, .92f, .94f, -.12f, .12f, kOak * 1.5f, 0);
    }
    for (float x : { -.5f, .1f, .6f }) {
        TowerSpot& s = k.spot(f, (.5f + .7f * x) * f.len, 1.45f, FolkAct::Cook, TowerUse::Work, "cook", true);
        s.from = 10; s.to = 23; s.table = .9f;
    }
    k.act(f, .32f * f.len, 1.5f, TowerAct::Cook, "Cook what is on the ticket", id, .9f);
    const Face s = k.wall(room, (way + 1) & 3);
    if (s.len > 6.0f) rack(k, s, 4.4f, s.len - 1.4f, 2.0f, .48f, 3);
    const float deep = deepOf(k, room, way);
    if (deep > 7) for (float x = -hx + .6f; x < hx - .5f; x += 2.6f) {
        const Face p = shifted(t, x + .4f, 2.6f);
        tableTop(k, p, .85f, .40f, .92f, kSteel, kSteel * .8f);
        sack(k.w, p, 0, .75f, .22f, kCard * 1.2f);
        k.spot(p, 0, -.72f, FolkAct::Counter, TowerUse::Work, "kitchen hand").table = .92f;
    }
    lightLines(k, room, 3.0f, 100, Vec3(1.0f, .96f, .88f), b.u1 - b.u0 > b.v1 - b.v0);
}

// ----------------------------------------------------------------- vault ---
// Doors of safe-deposit boxes, small above and large below, each with its two locks.
void boxWall(Storey& k, const Face& f, float x0, float x1, float deep) {
    static const float row_[8] = { .44f, .30f, .30f, .22f, .22f, .15f, .15f, .15f };
    static const float wide[8] = { .60f, .45f, .45f, .30f, .30f, .30f, .22f, .22f };
    for (float a = x0; a < x1 - .05f; a += 3.0f) {
        const float e = std::min(a + 3.0f, x1);
        NyPart& q = k.part(shifted(f, .5f * (a + e)));
        Mesh& m = q.of(K::Metal);
        bar(m, f, a, e, 0, 2.12f, 0, deep, kSteel * .55f, kNoFoot);
        float y = .08f;
        for (int r = 0; r < 8; ++r) {
            const int n = std::max(1, (int)std::lround((e - a) / wide[r]));
            for (int i = 0; i < n; ++i) {
                const float c0 = lerpf(a, e, (float)i / (float)n) + .008f, c1 = lerpf(a, e, (float)(i + 1) / (float)n) - .008f;
                bar(m, f, c0, c1, y + .006f, y + row_[r] - .006f, deep, deep + .012f, kSteel * (.92f + .05f * (float)((i * 3 + r) % 4)), kNoEnds);
                panel(m, f, c1 - .055f, c1 - .035f, y + .5f * row_[r] - .012f, y + .5f * row_[r] + .012f, deep + .015f, kBrass);
            }
            y += row_[r];
        }
    }
    k.solid(f, x0, x1, 0, 2.12f, 0, deep, Surface::Metal);
}
// The door of the strong room, a metre of steel, standing open beside the hole it fills at night.
void roundDoor(Storey& k, const Face& f, float x) {
    NyPart& q = k.part(shifted(f, x));
    Mesh& m = q.of(K::Metal);
    const float cy = 1.16f, r = 1.46f;
    for (float e : { -1.0f, 1.0f }) bar(m, f, e < 0 ? x - 1.75f : x + .87f, e < 0 ? x - .87f : x + 1.75f, 0, 2.85f, 0, .05f, kSteel * .7f, kNoFoot);
    bar(m, f, x - .87f, x + .87f, 2.28f, 2.85f, 0, .05f, kSteel * .7f, 0);
    for (int i = 0; i < 40; ++i) {
        const float a = TWO_PI * ((float)i + .5f) / 40.0f;
        const Vec3 d = f.r * std::sin(a) + kUp * std::cos(a), c = f.at(x, cy, .10f) + d * r;
        if (c.y - f.o.y < .13f) continue;
        block(m, c, d * .13f, cross(d, f.n) * (r * PI / 40.0f + .012f), f.n * .06f, i % 5 == 0 ? kBrass : kSteel);
    }
    const Vec3 o = f.at(x + 1.62f, 1.22f, 1.42f), ax = f.r;                   // the leaf, its axis along the wall now
    rod(m, o - ax * .20f, o + ax * .16f, 1.14f, 1.14f, kSteel, 40);
    rod(m, o - ax * .30f, o - ax * .20f, .98f, 1.02f, kSteel * .8f, 40);
    rod(m, o - ax * .34f, o - ax * .30f, .62f, .66f, kBrass, 28);
    for (int i = 0; i < 12; ++i) {
        const float a = TWO_PI * (float)i / 12.0f;
        const Vec3 d = f.n * std::sin(a) + kUp * std::cos(a);
        rod(m, o + d * 1.10f - ax * .04f, o + d * 1.20f - ax * .04f, .045f, .045f, kChrome, 8);
        if (i % 2 == 0) beam(m, o + ax * .24f, o + ax * .24f + d * .38f, .018f, kBrass);
    }
    for (int i = 0; i < 20; ++i) { const float a = TWO_PI * ((float)i + .5f) / 20.0f; const Vec3 d = f.n * std::sin(a) + kUp * std::cos(a); block(m, o + ax * .24f + d * .38f, d * .02f, cross(d, ax) * .063f, ax * .02f, kBrass); }
    for (float y : { .55f, 1.9f }) crate(m, f, x + 1.42f, x + 1.70f, y - .16f, y + .16f, .05f, .55f, kSteel * .6f, 0);
    k.solid(f, x + 1.28f, x + 1.92f, 0, 2.4f, .05f, 2.60f, Surface::Metal);
}
void cage(Storey& k, const Face& f, float x0, float x1, float high) {
    NyPart& q = k.part(shifted(f, .5f * (x0 + x1)));
    Mesh& m = q.of(K::Metal);
    for (float x = x0; x < x1 + .01f; x += .14f) crate(m, f, x - .008f, x + .008f, 0, high, -.008f, .008f, kSteel * .7f, kNoFoot | kNoTop);
    for (float y : { .05f, 1.05f, high - .04f }) crate(m, f, x0, x1, y, y + .045f, -.02f, .02f, kSteel * .6f, 0);
    k.solid(f, x0, x1, 0, high, -.03f, .03f, Surface::Metal);
}
void bullion(Storey& k, const Face& f, int wide, int high) {
    NyPart& q = k.part(f);
    crate(q.of(K::Wood), f, -.60f, .60f, 0, .13f, -.45f, .45f, kOak * 1.2f, kNoFoot);
    for (int l = 0; l < high; ++l) for (int i = 0; i < wide; ++i) for (int j = 0; j < 2; ++j) {
        const bool turned = l & 1;
        const float y = .13f + .085f * (float)l, span_ = turned ? .80f : 1.12f, s = -.5f * span_ + span_ * ((float)i + .5f) / (float)wide, o = (j ? .5f : -.5f) * (turned ? .56f : .42f), h = .5f * span_ / (float)wide - .008f;
        if (turned) crate(q.of(K::Metal), f, o - .26f, o + .26f, y, y + .078f, s - h, s + h, kBar, 0);
        else crate(q.of(K::Metal), f, s - h, s + h, y, y + .078f, o - .195f, o + .195f, kBar * 1.1f, 0);
    }
    k.solid(f, -.60f, .60f, 0, .13f + .085f * (float)high, -.45f, .45f, Surface::Metal);
}
// Notes in bundles, on a trolley or a table.
void bundles(Storey& k, const Face& f, float x0, float x1, float y, float d0, float d1, int layers) {
    Mesh& m = k.part(f).of(K::Plaster);
    for (float x = x0; x + .16f < x1; x += .175f) for (float d = d0; d + .075f < d1; d += .085f) {
        const int n = k.g.n(layers + 1);
        if (!n) continue;
        crate(m, f, x, x + .16f, y, y + .035f * (float)n, d, d + .075f, Vec3(.34f, .44f, .33f) * k.g.in(.85f, 1.15f), 0);
        crate(m, f, x + .06f, x + .10f, y, y + .035f * (float)n + .002f, d - .001f, d + .076f, kPaper, 0);
    }
}
}

void vaultStorey(Storey& k, const Looks& l) {
    RoomLook stone = look(kMarble * .82f, Ground::Checks, kMarble * .75f, Vec3(.07f, .10f, .09f), TowerZone::Visitors);
    stone.f.dress.skin = K::Stone; stone.f.grain = .7f; stone.muffle = .5f; stone.ambient = .26f;
    RoomLook steel = look(kSteel * .75f, Ground::Tiles, Vec3(.22f, .23f, .24f), kSlate, TowerZone::Private);
    steel.f.dress.skin = K::Brushed; steel.muffle = .98f; steel.ambient = .16f; steel.f.ceiling = kSteel * .8f;
    const Ring r = ringed(k, stone, "Corridor");
    k.core(washrooms(k, l.tiled, l.lobby, l.stair));
    // The hall before the vault, the vault behind a metre of wall. No windows: neither reaches the front.
    const float hu = 15.0f, v2 = r.v0 - kPart, v1 = v2 - 6.6f;
    const int hall = k.room(k.cu - hu, k.cu + hu, v1, v2, stone, "Safe deposit");
    const int strong = k.room(k.cu - hu, k.cu + hu, k.V0 + 1.2f, v1 - 1.0f, steel, "Strong room");
    k.opening(hall, 2, k.cu - 4.0f, k.cu - .8f, 2.6f, kBronze * 1.6f);
    k.opening(strong, 2, k.cu - .87f, k.cu + .87f, 2.28f, kSteel);
    const Face w = k.wall(hall, 0);
    roundDoor(k, w, k.x(hall, 0, k.cu));
    guardDesk(k, k.at(k.cu + 9.0f, v2 - 2.6f, kToLeft), 3.0f, kWalnut * 1.5f, kMarble * .5f, "custodian");
    k.act(k.at(k.cu + 9.0f, v2 - 2.6f, kToLeft), 0, .85f, TowerAct::Desk, "Ask for your deposit box", 6, 1.0f);
    ropeLine(k.w, { k.w.h.at(k.cu - 3.0f, k.y, v1 + 1.2f), k.w.h.at(k.cu - 3.0f, k.y, v1 + 3.4f) }, kRed);
    TowerSpot& g = k.spot(w, k.x(hall, 0, k.cu + 1.7f), .7f, FolkAct::ArmsFolded, TowerUse::Post, "guard"); g.from = 0; g.to = 24;
    sofas(k, k.at(k.cu - 9.5f, .5f * (v1 + v2), kToRight), kBottle * 1.6f, kWalnut * 1.4f);
    for (float u : { -9.0f, 0.0f, 9.0f }) pendant(k.w.h, k.w.h.at(k.cu + u, k.top - .03f, .5f * (v1 + v2)), .45f, .34f, Light::Globe, 130);
    signOver(k.w, w, k.x(hall, 0, k.cu - 8.0f), 2.35f, .17f, "SAFE  DEPOSIT", kBronze * 1.4f, kGold * 1.4f);
    {
        const Box3 b = k.box(strong);
        const Face back = k.wall(strong, 0), a = k.wall(strong, 1), c = k.wall(strong, 3), f = k.wall(strong, 2);
        boxWall(k, back, .05f, back.len - .05f, .55f);
        boxWall(k, a, .7f, a.len - .1f, .55f);
        boxWall(k, c, .1f, c.len - .7f, .55f);
        boxWall(k, f, .7f, k.x(strong, 2, k.cu - 1.7f), .55f);
        boxWall(k, f, k.x(strong, 2, k.cu + 1.7f), f.len - .7f, .55f);
        const float v = midV(b);
        const float half = std::min(1.9f, .5f * (b.v1 - b.v0) - 1.85f);
        for (float u : { -10.4f, -6.6f, 6.6f, 10.4f }) for (float s : { 0.0f, 1.0f }) boxWall(k, k.at(k.cu + u, v, s > 0 ? kToRight : kToLeft), -half, half, .55f);
        const Face t = k.at(k.cu, v, kToFront);
        tableTop(k, t, 1.7f, .50f, .86f, kBottle * 1.5f, kSteel);
        crate(k.part(t).of(K::Brushed), t, -.7f, -.2f, .86f, .98f, -.16f, .16f, kSteel * .7f, 0);
        k.act(t, 0, 1.0f, TowerAct::Safe, "Open the box somebody forgot to lock", 10, 1.0f);
        k.act(back, k.x(strong, 0, k.cu - 8.5f), 1.05f, TowerAct::Safe, "Try your key in box 1108", 11, .9f);
        lightLines(k, strong, 3.0f, 105, kIce);
    }
    int i = 0;
    for (int s = 0; s < 4; ++s)
        for (const Bay& b : s == 0 ? std::vector<Bay>{ { k.U0, k.cu - hu - .5f, 0, 0, 0 }, { k.cu + hu + .5f, k.U1, 0, 0, 0 } } : row(k, r, s, s == 2 ? 9.0f : 11.0f)) {
            const int way = across(s), kind = i++ % 7;
            static const char* const name[] = { "Viewing booths", "Counting room", "Silver store", "Bullion", "Custodians", "Coin room", "Alarm room" };
            RoomLook q = kind == 3 || kind == 5 ? steel : kind == 1 ? l.plain : kind == 0 ? stone : l.office;
            q.zone = kind == 0 ? TowerZone::Visitors : TowerZone::Private;
            q.f.ground = kind == 1 ? Ground::Plain : q.f.ground;
            const int o = slot(k, r, b, q, name[kind]);
            DoorSpec d = kind == 0 ? woodDoor("PRIVATE BOOTHS") : steelDoor(name[kind], kind == 3 || kind == 5);
            k.door(o, way, doorAt(k, r, b), d);
            const Box3 e = k.box(o);
            const Face f = k.wall(o, s);
            if (kind == 0) {                                   // where one is alone with one's box
                if (e.u1 - e.u0 > 11) for (float at : { .30f, .68f }) {
                    const float v = lerpf(e.v0, e.v1, at);
                    rug(k.w, midU(e) - 2.4f, midU(e) + 2.4f, v - 1.5f, v + 1.5f, k.y + .004f, kBottle * 1.2f, kGold * .6f);
                    sofas(k, k.at(midU(e), v, kToRight), kLeather * 1.4f, kWalnut * 1.6f);
                }
                for (int side : { 1, 3 }) {
                    const Face x = k.wall(o, (way + side) & 3);
                    const int n = std::max(1, (int)((x.len - 2.4f) / 1.5f));
                    for (int j = 0; j < n; ++j) {
                        const float c = (side == 1 ? .9f : 2.3f) + 1.5f * ((float)j);
                        NyPart& p = k.part(shifted(x, c));
                        for (float z : { -.72f, .72f }) { crate(p.of(K::Varnished), x, c + z - .02f, c + z + .02f, 0, 2.1f, 0, 1.5f, kWalnut * 1.6f, kNoFoot); k.solid(x, c + z - .03f, c + z + .03f, 0, 2.1f, 0, 1.5f); }
                        bar(p.of(K::Varnished), x, c - .7f, c + .7f, .72f, .76f, 0, .55f, kWalnut * 1.8f, 0);
                        k.solid(x, c - .7f, c + .7f, 0, .76f, 0, .55f);
                        curtain(p.of(K::Velvet), x, c - .68f, c - .20f, .1f, 2.0f, 1.48f, .04f, .10f, kBottle * 1.7f, true);
                        deskLamp(p, x.at(c + .45f, .76f, .20f), x.r, kBottle * 1.8f);
                        const Face h = turnedBack(shifted(x, c, .92f));
                        chair(p, h, Seat::Slat, kWalnut * 1.8f);
                        k.spot(h, 0, 0, FolkAct::SitRead, TowerUse::Wait, "box holder").table = .76f;
                    }
                }
                k.spots(o, 2.6f, 60);
            } else if (kind == 1) {
                for (int j = 0; j < 3; ++j) {
                    const float v = lerpf(e.v0 + 2.2f, e.v1 - 2.2f, (float)j / 2.0f);
                    const Face t = k.at(midU(e), v, kToFront);
                    const float hx = .5f * (e.u1 - e.u0) - 1.2f;
                    tableTop(k, t, hx, .55f, .80f, kPaper * .9f, kSteel);
                    bundles(k, t, -hx + .15f, hx - .15f, .80f, -.45f, .45f, 4);
                    for (float x : { -.5f, .5f }) {
                        const Face m = shifted(t, x * hx, .10f);
                        crate(k.part(t).of(K::Metal), m, -.17f, .17f, .80f, 1.10f, -.14f, .16f, kSlate * 2.2f, 0);
                        bar(k.part(t).glow, m, -.08f, .08f, 1.02f, 1.07f, .16f, .165f, kNeonGreen * .6f, 0);
                        TowerSpot& p = k.spot(t, x * hx, .92f, FolkAct::Counter, TowerUse::Work, "counting clerk", true); p.table = .8f; p.from = 7; p.to = 15;
                    }
                }
                k.act(k.at(midU(e), e.v0 + 2.2f, kToFront), 0, .95f, TowerAct::Sort, "Count a tray of old notes", 12, .9f);
                lightLines(k, o, 3.0f, 100, kIce);
            } else if (kind == 3) {
                for (int side : { 1, 3 }) {
                    const Face x = k.wall(o, (way + side) & 3);
                    const int n = std::max(1, (int)((x.len - 2.4f) / 1.7f));
                    for (int j = 0; j < n; ++j) bullion(k, shifted(x, (side == 1 ? 1.0f : 2.2f) + 1.7f * (float)j, .62f), 5, 3 + (j * 3 + side) % 6);
                }
                k.act(k.wall(o, (way + 1) & 3), 1.0f, 1.6f, TowerAct::Safe, "Lift a bar of gold", 13, .9f);
                TowerSpot& p = k.spot(f, .5f * f.len, .8f, FolkAct::ArmsFolded, TowerUse::Post, "guard"); p.from = 0; p.to = 24;
                lightLines(k, o, 3.4f, 95, kWarm);
            } else if (kind == 2) {
                rack(k, f, .1f, f.len - .1f, 2.1f, .5f, 0);
                parcels(k.w, k.wall(o, (way + 1) & 3), .8f, std::max(2.0f, deepOf(k, o, s) - 1.8f), .9f, 1.5f, 91);
                const Face x = shifted(k.wall(o, way), 0, 2.6f);
                const float cut = .5f * x.len;
                if (deepOf(k, o, s) > 6) { cage(k, x, cut + .5f, x.len - .05f, 2.3f); cage(k, x, .05f, cut - .5f, 2.3f); }
                k.act(f, .5f * f.len, 1.1f, TowerAct::Read, "Read whose silver this was", 202, .9f);
                k.troughs(o, 3.2f, 65);
            } else if (kind == 4) { OfficeLook p; p.what = "custodian"; p.books = true; p.desk = Desk::Boss; privateOffice(k, o, s, way, p); }
            else if (kind == 5) {
                for (int j = 0; j < 4; ++j) for (int n = 0; n < 3; ++n) sack(k.w, f, .5f + .62f * (float)j, .45f + .55f * (float)n, .25f, kCard * 1.2f, n == 2 ? "25" : nullptr);
                rack(k, k.wall(o, (way + 1) & 3), .4f, std::max(1.8f, deepOf(k, o, s) - 1.6f), 1.5f, .45f, 0);
                const Face t = shifted(k.wall(o, (way + 3) & 3), .55f * deepOf(k, o, s), 1.5f);
                trolley(k.w, t, kSteel, 1);
                k.troughs(o, 3.2f, 65);
            } else guardRoom(k, o, way);
        }
    const Inner in = innerRooms(k, r, l.plain, "Guards", "Cloakroom");
    if (in.left >= 0) { k.door(in.left, 3, k.cv, steelDoor("GUARDS", true)); lockerRoom(k, in.left, 3, kNavy * 2.5f); }
    if (in.right >= 0) { k.door(in.right, 1, k.cv, glassDoor("PANTRY")); kitchenette(k, in.right, 1, kSteel * .8f); }
    HallLook q; q.metal = kBrass; q.pictures = true; q.notice = false;
    dressHalls(k, r, q);
}

// -------------------------------------------------------------- settlements ---
namespace {
// Trays of tickets going past those who check them.
void belt(Storey& k, const Face& f, float half) {
    NyPart& q = k.part(f);
    Mesh& m = q.of(K::Metal);
    crate(m, f, -half, half, .72f, .84f, -.26f, .26f, kSteel * .8f, 0);
    crate(q.of(K::Moulded), f, -half + .02f, half - .02f, .84f, .845f, -.21f, .21f, kRubber * 1.6f, 0);
    for (float x = -half + .3f; x < half; x += 1.6f) for (float d : { -.2f, .2f }) beam(m, f.at(x, 0, d), f.at(x, .72f, d), .025f, kSteel * .6f);
    for (float x = -half + .5f; x < half - .4f; x += k.g.in(.7f, 1.3f)) {
        crate(q.of(K::Moulded), f, x - .19f, x + .19f, .846f, .91f, -.14f, .14f, k.g.chance(.5f) ? Vec3(.50f, .32f, .06f) : kNavy * 3.5f, 0);
        papers(q.of(K::Plaster), f, x, .912f, 0, 3, (uint32_t)(x * 37 + 900));
    }
    k.solid(f, -half, half, 0, .9f, -.26f, .26f, Surface::Metal);
}
// The station of the pneumatic post: brass mouths, tubes away through the ceiling.
void tubePost(Storey& k, const Face& f, float cx, int n) {
    NyPart& q = k.part(shifted(f, cx));
    const float a = .22f * (float)n;
    bar(q.of(K::Wood), f, cx - a - .1f, cx + a + .1f, .85f, .90f, 0, .55f, kOak * 1.3f, 0);
    for (float e : { -a, a }) crate(q.of(K::Wood), f, cx + e - .03f, cx + e + .03f, 0, .85f, .04f, .5f, kOak, kNoFoot);
    for (int i = 0; i < n; ++i) {
        const float x = cx + .44f * ((float)i - .5f * (float)(n - 1));
        rod(q.of(K::Bronze), f.at(x, 1.18f, .20f), f.at(x, k.top - f.o.y - .02f, .20f), .055f, .055f, kBrass, 10);
        lathe(q.of(K::Bronze), f.at(x, 1.10f, .20f), { { .085f, 0 }, { .085f, .09f }, { .055f, .12f } }, kBrass * 1.2f, 11);
        if (i % 2) rod(q.of(K::Moulded), f.at(x - .02f, .935f, .16f), f.at(x + .02f, .935f, .42f), .035f, .035f, i % 3 ? kRed : kNavy * 3, 8);
        k.solid(f, x - .06f, x + .06f, 1.1f, 2.6f, .14f, .26f, Surface::Metal);
    }
    k.solid(f, cx - a - .1f, cx + a + .1f, 0, .9f, 0, .55f);
    k.spot(f, cx - .3f * a, .95f, FolkAct::Shelf, TowerUse::Work, "tube clerk", true).table = .9f;
    k.act(f, cx + .3f * a, .95f, TowerAct::Sort, "Send the tickets down the right tubes", 13, .9f);
}
}
void settleStorey(Storey& k, const Looks& l) {
    const Ring r = ringed(k, l.hall, "Corridor");
    k.core(washrooms(k, l.tiled, l.lobby, l.stair));
    static const Vec3 coat[3] = { { .40f, .47f, .42f }, { .50f, .45f, .34f }, { .42f, .45f, .52f } };
    RoomLook big = l.office;
    big.f.dress.wall = coat[k.n % 3]; big.f.ground = Ground::Tiles; big.f.fa = Vec3(.30f, .30f, .28f); big.f.grain = .4f; big.f.dress.dado = 1.0f; big.f.dress.dadoCol = coat[k.n % 3] * .6f; big.f.dress.dadoSkin = K::Plaster;
    const float a = k.pier(0, r.u0 + 2.4f);
    const int hall = k.room(a + .5f * kPart, k.U1, k.V0, r.v0 - kPart, big, "Settlement hall");
    const Box3 h = k.box(hall);
    k.door(hall, 2, k.cu - 8.0f, glassDoor("SETTLEMENTS"));
    k.door(hall, 2, k.cu + 8.0f, glassDoor("SETTLEMENTS"));
    // Two belts from end to end, desks across them in rows, the supervisor's box in the corner.
    const bool deep = h.v1 - h.v0 > 14;
    DeskField f; f.desk = Desk::Steel; f.what = "settlement clerk"; f.from = 8; f.to = 17; f.screen = true; f.chair = coat[(k.n + 1) % 3] * .5f; f.most = 40;
    const float belt0 = h.v1 - 3.1f, belt1 = h.v0 + 7.6f;
    belt(k, k.at(midU(h), belt0, kToFront), .5f * (h.u1 - h.u0) - 2.6f);
    deskField(k, h.u0 + 1.3f, h.u1 - 1.3f, h.v0 + .8f, deep ? belt1 - .9f : belt0 - 1.2f, kToBack, f);
    if (deep) {
        belt(k, k.at(midU(h), belt1, kToFront), .5f * (h.u1 - h.u0) - 2.6f);
        deskField(k, h.u0 + 1.3f, h.u1 - 1.3f, belt1 + 1.1f, belt0 - 1.0f, kToFront, f);
    }
    for (float u : { -14.0f, -4.0f, 5.0f, 14.0f }) {
        const Face b = k.at(k.cu + u, belt0, kToFront);
        TowerSpot& s = k.spot(b, 0, -.75f, FolkAct::Shelf, TowerUse::Work, "sorter"); s.table = .84f; s.from = 8; s.to = 17;
        if (u > 0 && u < 9) k.act(turnedBack(b), 0, .8f, TowerAct::Sort, "Match the tickets as they come", 14, .9f);
    }
    tubePost(k, k.wall(hall, 3), k.x(hall, 3, h.v1 - 4.8f), 5);
    clockOn(k.w, k.wall(hall, 2), k.x(hall, 2, k.cu), 2.3f, .30f);
    lightLines(k, hall, 3.2f, 115, kIce);
    // The counter where certificates change hands, behind bars.
    {
        const Bay c{ k.U0, a - .5f * kPart, 0, 0, 0 };
        RoomLook q = big; q.zone = TowerZone::Visitors;
        const int o = slot(k, r, c, q, "The cage");
        k.door(o, 2, doorAt(k, r, c, .5f), steelDoor("SECURITIES CAGE"));
        const Box3 e = k.box(o);
        const Face w = k.wall(o, 0);
        const Face line = shifted(w, 0, .5f * (e.v1 - e.v0) + 1.4f);
        guichet(k.w, line, .1f, w.len - 1.1f, std::max(2, (int)(w.len / 2.2f)), kOak * 1.2f, kBrass, kSlate * 2, 2.35f);
        for (float x : { .25f, .65f }) { TowerSpot& s = k.spot(w, x * w.len, .5f * (e.v1 - e.v0) + .25f, FolkAct::Till, TowerUse::Work, "cage clerk"); s.table = 1.08f; s.from = 9; s.to = 15; }
        k.spot(line, .35f * w.len, .75f, FolkAct::Wait, TowerUse::Wait, "messenger", true);
        k.act(line, .6f * w.len, .8f, TowerAct::Sort, "Hand in a bundle of certificates", 15, 1.0f);
        rack(k, w, .2f, w.len - .2f, 2.1f, .5f, 2);
        k.act(k.wall(o, 3), k.x(o, 3, e.v0 + 2.6f), .8f, TowerAct::Safe, "Look what the cage keeps in its drawer", 14, .8f);
        cabinets(k.w, k.wall(o, 3), k.x(o, 3, e.v0 + 3.4f), 2, kSage * 1.4f);
        k.troughs(o, 3.2f, 75);
    }
    int i = k.n;
    for (int s = 1; s < 4; ++s)
        for (const Bay& b : row(k, r, s, s == 2 ? 9.0f : 11.0f)) {
            const int kind = i++ % 6, way = across(s);
            static const char* const name[] = { "Old records", "Machine room", "Dividends", "Disputes", "Post room", "Film readers" };
            const int o = slot(k, r, b, kind == 0 || kind == 1 ? l.plain : big, name[kind]);
            if (kind == 2 || kind == 3) glassFront(k, r, b, o, name[kind]); else k.door(o, way, doorAt(k, r, b), steelDoor(name[kind]));
            const Box3 e = k.box(o);
            const Face w = k.wall(o, s);
            if (kind == 0) storeRoom(k, o, way, 2);
            else if (kind == 1) {                              // printers of statements, each as big as a car
                const int n = std::max(1, (int)((deepOf(k, o, s) - 2.6f) / 2.5f));
                for (int j = 0; j < n; ++j) {
                    const float d = 1.6f + 2.5f * (float)j;
                    const Face m = shifted(w, .5f * w.len, d);
                    NyPart& q = k.part(m);
                    const float half = std::min(1.9f, .5f * w.len - 1.1f);
                    crate(q.of(K::Metal), m, -half, half, .08f, 1.12f, -.45f, .45f, Vec3(.46f, .47f, .44f), kNoFoot);
                    crate(q.of(K::Enamel), m, -half, -.2f, 1.12f, 1.36f, -.40f, .40f, kNavy * 2.5f, 0);
                    crate(q.of(K::Paper), m, .1f, half - .2f, 1.12f, 1.12f + k.g.in(.05f, .35f), -.24f, .24f, kPaper, 0);
                    for (int b_ = 0; b_ < 5; ++b_) bar(q.glow, m, -half + .2f + .12f * (float)b_, -half + .26f + .12f * (float)b_, 1.22f, 1.26f, .40f, .41f, b_ % 2 ? kNeonGreen * .6f : kNeonGold * .6f, 0);
                    k.solid(m, -half, half, 0, 1.3f, -.45f, .45f, Surface::Metal);
                    k.spot(m, .3f * half, .95f, FolkAct::Counter, TowerUse::Work, "machine minder", true).table = 1.1f;
                    if (!j) k.act(m, -.3f * half, .95f, TowerAct::Copier, "Run off the statements", 2, .9f);
                }
                lightLines(k, o, 3.0f, 95, kIce);
            } else if (kind == 4) mailRoom(k, o, way);
            else if (kind == 5) {
                const int bw = (way + 1) & 3;
                const Face x = k.wall(o, bw);
                const int n = std::max(1, (int)((x.len - 2.0f) / 1.3f));
                for (int j = 0; j < n; ++j) {
                    const float c = .8f + 1.3f * (float)j;
                    bar(k.part(shifted(x, c)).of(K::Brushed), x, c - .58f, c + .58f, .70f, .74f, 0, .62f, kSteel, 0);
                    quote(k, shifted(x, c), 0, .82f, .54f, .62f, .34f, 3);
                    crate(k.part(shifted(x, c)).of(K::Metal), x, c - .3f, c + .3f, .74f, .84f, .05f, .5f, kSlate * 2, 0);
                    k.solid(x, c - .58f, c + .58f, 0, 1.3f, 0, .62f);
                    const Face s_ = shifted(x, c, 1.05f);
                    deskChair(k.w, turnedBack(s_), kSlate);
                    TowerSpot& p = k.spot(x, c, 1.05f, FolkAct::SitType, TowerUse::Work, "film reader", true); p.table = .74f; p.from = 9; p.to = 17;
                }
                k.act(x, .8f, 1.05f, TowerAct::Read, "Wind through a reel of old accounts", 203, .8f);
                cabinets(k.w, k.wall(o, (way + 3) & 3), 1.6f, std::max(1, (int)((x.len - 3.0f) / .47f)), kSteel * .8f);
                k.troughs(o, 3.2f, 60);
            } else {
                DeskField q; q.what = kind == 2 ? "dividend clerk" : "complaints clerk"; q.partitions = kind == 3; q.desk = Desk::Steel; q.most = 14;
                deskField(k, e.u0 + (way == 3 ? 1.8f : .8f), e.u1 - (way == 1 ? 1.8f : .8f), e.v0 + (way == 0 ? 1.8f : .7f), e.v1 - (way == 2 ? 1.8f : .7f), way & 1 ? kToRight : kToFront, q);
                lightLines(k, o, 3.0f, 95, kIce);
            }
        }
    const Inner in = innerRooms(k, r, l.plain, "Copies", "Pantry");
    if (in.left >= 0) { k.door(in.left, 3, k.cv, steelDoor("COPIES")); copyRoom(k, in.left, 3); }
    if (in.right >= 0) { k.door(in.right, 1, k.cv, glassDoor("PANTRY")); kitchenette(k, in.right, 1, coat[(k.n + 2) % 3]); }
    dressHalls(k, r);
}

// --------------------------------------------------------------- computers ---
namespace {
void cabinetRow(Storey& k, const Face& f, int n) {
    const float w = .60f, a = .5f * w * (float)n;
    for (int i = 0; i < n; ++i) {
        const float x = -a + w * ((float)i + .5f);
        NyPart& q = k.part(shifted(f, x));
        crate(q.of(K::Enamel), f, x - .5f * w + .004f, x + .5f * w - .004f, 0, 2.05f, -1.0f, 0, kBlack * (1.2f + .15f * (float)(i % 3)), kNoFoot);
        const int kind = k.g.n(4);
        for (int s = 0; s < 7; ++s) {
            const float y = .28f + .24f * (float)s;
            panel(q.of(K::Metal), f, x - .24f, x + .24f, y, y + .20f, .003f, kSlate * (kind == 1 ? 2.4f : 1.6f));
            for (int c = 0; c < 3; ++c) if (k.g.chance(.6f)) { const float e = x - .20f + .06f * (float)c + (kind == 2 ? .2f : 0); panel(q.glow, f, e, e + .018f, y + .08f, y + .10f, .006f, k.g.chance(.8f) ? kNeonGreen * .8f : k.g.chance(.6f) ? kNeonBlue : kNeonGold); }
        }
    }
    k.solid(f, -a, a, 0, 2.05f, -1.0f, 0, Surface::Metal);
}
// Desks in an arc of straight pieces before a wall of screens.
void control(Storey& k, int room, int way) {
    const Face f = k.wall(room, across(way));
    videoWall(k, f, .5f * f.len, .95f, std::max(3, (int)((f.len - 1.0f) / 1.0f)), 3, .96f);
    k.act(f, .5f * f.len, 1.4f, TowerAct::Read, "See whether everything is still running", 204, 1.2f);
    const float deep = deepOf(k, room, way);
    for (int r = 0; r < 2; ++r) {
        const float d = 3.4f + 2.7f * (float)r;
        if (d > deep - 2.0f) break;
        const Face t = turnedBack(shifted(f, .5f * f.len, d - .8f));
        const Face desk_ = shifted(t, 0, -.8f);
        const float half = std::min(3.6f, .5f * f.len - 1.0f);
        NyPart& q = k.part(desk_);
        crate(q.of(K::Metal), desk_, -half, half, .70f, .75f, -.40f, .40f, kSlate * 2.2f, 0);
        crate(q.of(K::Metal), desk_, -half, half, .05f, .70f, -.34f, -.28f, kSlate * 1.5f, kNoFoot);
        k.solid(desk_, -half, half, 0, .75f, -.40f, .40f, Surface::Metal);
        const int n = std::max(1, (int)(half * 2 / 1.7f));
        for (int i = 0; i < n; ++i) {
            const float x = -half + 2 * half * ((float)i + .5f) / (float)n;
            for (float e : { -.30f, .30f }) quote(k, desk_, x + e, .80f, .56f, .36f, -.12f, k.g.n(4));
            crate(q.of(K::Plaster), desk_, x - .22f, x + .22f, .752f, .775f, .10f, .26f, kSlate * 1.4f, 0);
            deskChair(k.w, turnedBack(shifted(desk_, x, .82f)), kBlack * 1.6f);
            TowerSpot& s = k.spot(desk_, x, .82f, FolkAct::SitType, TowerUse::Post, "operator", true);
            s.table = .75f; s.from = i & 1 ? 19.0f : 7.0f; s.to = i & 1 ? 7.0f : 19.0f;
            if (i == n / 2 && !r) k.act(desk_, x, .95f, TowerAct::Computer, "Sit down at the operator's console", 910, .8f);
        }
    }
    k.lamp(k.t.inPlan(f.at(.5f * f.len, 0, deep - 1.5f)).x, 2.5f, k.t.inPlan(f.at(.5f * f.len, 0, deep - 1.5f)).z, 60, 9, Vec3(.6f, .75f, 1.0f));
    k.lamp(k.t.inPlan(f.at(.5f * f.len, 0, 2.0f)).x, 2.3f, k.t.inPlan(f.at(.5f * f.len, 0, 2.0f)).z, 60, 9, Vec3(.5f, .7f, 1.0f));
}
void batteries(Storey& k, int room, int way) {
    for (int side : { 1, 3 }) {
        const Face f = k.wall(room, (way + side) & 3);
        const float a = side == 1 ? .4f : 1.5f, e = f.len - (side == 1 ? 1.5f : .4f);
        NyPart& q = k.part(shifted(f, .5f * (a + e)));
        for (int s = 0; s < 3; ++s) {
            const float y = .12f + .62f * (float)s, d = .75f - .16f * (float)s;
            bar(q.of(K::Ironwork), f, a, e, y - .05f, y, 0, d, kIron * 2.4f, 0);
            for (float x = a + .04f; x + .20f < e; x += .24f) {
                bar(q.of(K::Plaster), f, x, x + .20f, y, y + .34f, .10f, d - .05f, Vec3(.50f, .54f, .56f), kNoFoot);
                bar(q.of(K::Enamel), f, x + .03f, x + .07f, y + .34f, y + .38f, d - .16f, d - .11f, kRed, 0);
                bar(q.of(K::Enamel), f, x + .13f, x + .17f, y + .34f, y + .38f, d - .16f, d - .11f, kNavy * 3, 0);
            }
        }
        k.solid(f, a, e, 0, 1.75f, 0, .75f, Surface::Metal);
    }
    const Face w = k.wall(room, across(way));
    k.act(w, .5f * w.len, .8f, TowerAct::Breaker, "Take the computers off their batteries", 4, .8f);
    bar(k.part(w).of(K::Metal), w, .5f * w.len - .4f, .5f * w.len + .4f, .9f, 1.9f, 0, .22f, kSage * 1.4f, 0);
    bar(k.part(w).of(K::Enamel), w, .5f * w.len - .04f, .5f * w.len + .04f, 1.2f, 1.5f, .22f, .34f, kRed, 0);
    k.troughs(room, 3.2f, 60);
}
}
void machineStorey(Storey& k, const Looks& l) {
    const Ring r = ringed(k, l.hall, "Corridor");
    k.core(washrooms(k, l.tiled, l.lobby, l.stair));
    RoomLook cold = l.floor;
    cold.f.dress.wall = Vec3(.40f, .43f, .47f); cold.f.fa = Vec3(.34f, .35f, .37f); cold.f.grain = .6f; cold.zone = TowerZone::Shut; cold.ambient = .14f; cold.muffle = .3f; cold.blind = Blind::Roller; cold.cloth = Vec3(.30f, .32f, .34f); cold.f.ceiling = Vec3(.16f, .17f, .19f);
    const int hall = k.room(k.U0, k.U1, k.V0, r.v0 - kPart, cold, "Computer room");
    const Box3 h = k.box(hall);
    DoorSpec d = glassDoor("COMPUTER ROOM", true);
    k.door(hall, 2, k.cu - 6.0f, d);
    d.locked = false;
    k.door(hall, 2, k.cu + 9.0f, d);
    k.pane(hall, 2, k.cu - 5.0f, k.cu + 8.0f, .5f, 2.5f, kSteel * .5f, 10);
    // Two rows and the cold aisle between them under one glass roof, doors at both ends left open.
    const float len = h.v1 - h.v0 - 3.6f, mid = h.v0 + 1.7f + .5f * len;
    const int cabs = (int)(len / .60f), pairs = (int)((h.u1 - h.u0 - 1.2f) / 4.5f);
    for (int i = 0; i < pairs; ++i) {
        const float u = lerpf(h.u0 + .8f, h.u1 - .8f, ((float)i + .5f) / (float)pairs);
        const bool cage_ = i == pairs - 1;
        for (float s : { -1.0f, 1.0f }) cabinetRow(k, k.at(u + s * .62f, mid, s > 0 ? kToLeft : kToRight), cage_ && s > 0 ? cabs / 2 : cabs);
        const Face a = k.at(u, mid, kToRight);
        NyPart& q = k.part(a);
        const float half = .3f * (float)cabs;
        crate(q.of(K::Metal), a, -half, half, 2.05f, 2.09f, -.62f, .62f, kSlate * 1.4f, 0);
        for (float o : { -.45f, .45f }) flat(k.w.h, q.glow, u + o - .03f, u + o + .03f, mid - half + .1f, mid + half - .1f, k.y + 2.045f, false, Vec3(.35f, .60f, 1.0f) * .8f);
        for (float x = -half + .3f; x < half; x += .6f) flat(k.w.h, q.of(K::Metal), u - .24f, u + .24f, mid + x - .24f, mid + x + .24f, k.y + .005f, true, kSlate);
        if (i % 2 == 0) k.lamp(u, 1.9f, mid - .25f * len, 75, 8, Vec3(.55f, .75f, 1.0f));
        else k.lamp(u, 1.9f, mid + .25f * len, 75, 8, Vec3(.55f, .75f, 1.0f));
        // Cables in trays under the ceiling.
        for (float o : { -1.1f, 1.1f }) {
            crate(q.of(K::Brushed), a, -half - .8f, half + .8f, 2.42f, 2.46f, o - .16f, o + .16f, kSteel * .5f, 0);
            for (int c = 0; c < 4; ++c) rod(q.of(K::Moulded), a.at(-half - .8f, 2.48f, o - .11f + .07f * (float)c), a.at(half + .8f, 2.48f, o - .10f + .07f * (float)c), .02f, .02f, c == 1 ? kNavy * 3 : c == 2 ? Vec3(.62f, .36f, .04f) : kSlate * 1.8f, 5);
        }
        if (i == 1) k.act(k.at(u - .62f, mid, kToRight), 0, .55f, TowerAct::Computer, "Plug into the machine that knows", 911, .7f);
        if (i == pairs / 2) { k.spot(k.at(u - .62f, mid - 1.5f, kToRight), 0, .55f, FolkAct::Kneel, TowerUse::Work, "computer engineer", true); k.spot(k.at(u - .62f, mid + 2.5f, kToRight), 0, .55f, FolkAct::Counter, TowerUse::Work, "computer engineer", true); }
    }
    const Face c = k.wall(hall, 2);
    for (float u : { k.cu - 17.0f, k.cu + 13.0f }) {            // red bottles that put a fire out, and whoever has not left
        const float x = k.x(hall, 2, u);
        NyPart& q = k.part(shifted(c, x));
        for (int i = 0; i < 5; ++i) lathe(q.of(K::Enamel), c.at(x + .34f * (float)i - .7f, 0, .22f), { { .13f, 0 }, { .14f, .04f }, { .14f, 1.20f }, { .05f, 1.38f }, { .04f, 1.50f }, { 0, 1.5f } }, kRed, 11);
        rod(q.of(K::Brushed), c.at(x - .8f, 1.55f, .22f), c.at(x + .8f, 1.55f, .22f), .03f, .03f, kSteel, 7);
        k.solid(c, x - .85f, x + .85f, 0, 1.5f, 0, .38f, Surface::Metal);
    }
    k.act(c, k.x(hall, 2, k.cu - 14.6f), .8f, TowerAct::Breaker, "Break the glass over the red button", 5, .8f);
    bar(k.part(shifted(c, k.x(hall, 2, k.cu - 14.6f))).of(K::GoldLeaf), c, k.x(hall, 2, k.cu - 14.6f) - .12f, k.x(hall, 2, k.cu - 14.6f) + .12f, 1.25f, 1.5f, 0, .08f, kGold, 0);
    rod(k.part(shifted(c, k.x(hall, 2, k.cu - 14.6f))).of(K::Enamel), c.at(k.x(hall, 2, k.cu - 14.6f), 1.375f, .08f), c.at(k.x(hall, 2, k.cu - 14.6f), 1.375f, .12f), .06f, .06f, kRed, 12);
    int i = 0;
    for (int s = 1; s < 4; ++s)
        for (const Bay& b : row(k, r, s, s == 2 ? 11.0f : 11.0f)) {
            const int kind = i++ % 6, way = across(s);
            static const char* const name[] = { "Cooling", "Control room", "Tape library", "Batteries", "Programmers", "Workshop" };
            RoomLook q = kind == 1 ? cold : kind == 4 ? l.office : l.plain;
            q.zone = TowerZone::Shut; q.bare = kind == 0 || kind == 3;
            if (kind == 1) { q.f.dress.wall = Vec3(.09f, .11f, .15f); q.f.ground = Ground::Carpet; q.f.fa = kSlate; }
            const int o = slot(k, r, b, q, name[kind]);
            if (kind == 1) glassFront(k, r, b, o, "CONTROL ROOM"); else k.door(o, way, doorAt(k, r, b), steelDoor(name[kind]));
            const Box3 e = k.box(o);
            if (kind == 0) plantRoom(k, o, way);
            else if (kind == 1) control(k, o, way);
            else if (kind == 2) {
                racks(k, e.u0 + (way == 3 ? 1.4f : .6f), e.u1 - (way == 1 ? 1.4f : .6f), e.v0 + (way == 0 ? 1.5f : .6f), e.v1 - (way == 2 ? 1.5f : 1.0f), (way & 1) != 0, 2);
                k.act(k.wall(o, way), k.x(o, way, way & 1 ? e.v1 - .8f : e.u1 - .8f), .8f, TowerAct::Computer, "Look up a tape in the catalogue", 912, .8f);
                k.troughs(o, 3.0f, 70);
            } else if (kind == 3) batteries(k, o, way);
            else if (kind == 4) {
                DeskField f; f.what = "programmer"; f.from = 10; f.to = 20; f.wide = 1.5f; f.partitions = true; f.cloth = Vec3(.14f, .30f, .26f);
                deskField(k, e.u0 + 1.1f, e.u1 - 1.1f, e.v0 + 1.9f, e.v1 - .8f, kToFront, f);
                vending(k, k.wall(o, 1), k.wall(o, 1).len - 1.6f, 1);
                lightLines(k, o, 3.2f, 75, kIce);
            } else {
                const Face f = k.wall(o, s);
                buffet(k.w, shifted(f, 0, .75f), .3f, f.len - .3f, .92f, .72f, K::Brushed, kSteel * .7f, kOak * 1.3f, 5);
                for (float x = .8f; x < f.len - .6f; x += 1.3f) { crate(k.part(shifted(f, x)).of(K::Enamel), f, x - .22f, x + .22f, .92f, 1.10f, .15f, .6f, kBlack * 2, 0); quote(k, shifted(f, x + .5f), 0, .96f, .36f, .26f, .25f, 3); }
                k.spot(f, .4f * f.len, 1.1f, FolkAct::Counter, TowerUse::Work, "repair man", true).table = .92f;
                rack(k, k.wall(o, (way + 1) & 3), 1.4f, std::max(2.6f, deepOf(k, o, s) - 1.6f), 2.0f, .45f, 0);
                k.troughs(o, 3.0f, 75);
            }
        }
    const Inner in = innerRooms(k, r, l.plain, "Stores", "Night shift");
    if (in.left >= 0) { k.door(in.left, 3, k.cv, steelDoor("STORES")); storeRoom(k, in.left, 3, 0); }
    if (in.right >= 0) {
        k.door(in.right, 1, k.cv, steelDoor("NIGHT SHIFT"));
        const Box3 e = k.box(in.right);
        for (int j = 0; j < 2; ++j) { const Face f = shifted(k.wall(in.right, 3), 1.6f + 3.2f * (float)j); bed(k.w, f, Bed::Bunk, kNavy * 2.5f); k.act(shifted(f, .85f), 0, 1.0f, TowerAct::Bed, "Lie down between two alarms", 1 + j, .8f); }
        sofas(k, k.at(e.u1 - 2.9f, k.cv - 1.0f, kToRight), kSlate * 2, kOak);
        k.troughs(in.right, 3.2f, 50);
    }
    dressHalls(k, r);
}

void plantStorey(Storey& k, const Looks& l) {
    const Ring r = ringed(k, l.plain, "Corridor");
    k.core(washrooms(k, l.tiled, l.lobby, l.stair));
    RoomLook room = l.plain;
    room.bare = true; room.zone = TowerZone::Staff; room.f.fa = Vec3(.20f, .24f, .22f);
    static const char* const name[] = { "Chillers", "Generators", "Air handling", "Main switchboard", "Pumps", "Engineers", "Lift relays", "Paint and lamps" };
    int i = k.n;
    for (int s = 0; s < 4; ++s)
        for (const Bay& b : row(k, r, s, s & 1 ? 11.0f : 15.0f)) {
            const int kind = i++ % 8, way = across(s);
            const int o = slot(k, r, b, room, name[kind]);
            k.door(o, way, doorAt(k, r, b), steelDoor(name[kind]));
            const Box3 e = k.box(o);
            if (kind == 3 || kind == 6) switchRoom(k, o, way);
            else if (kind == 5) canteen(k, o, way, false);
            else if (kind == 7) storeRoom(k, o, way, 3);
            else if (kind == 1 || kind == 2) {
                const bool longU = e.u1 - e.u0 > e.v1 - e.v0;
                const float len = longU ? e.u1 - e.u0 : e.v1 - e.v0;
                const int n = std::max(1, (int)((len - 2.6f) / 4.8f));
                for (int j = 0; j < n; ++j) {
                    const float c = 1.3f + (len - 2.6f) * ((float)j + .5f) / (float)n;
                    const Face f = longU ? k.at(e.u0 + c, midV(e), kToFront) : k.at(midU(e), e.v0 + c, kToRight);
                    NyPart& q = k.part(f);
                    Mesh& m = q.of(K::Metal);
                    if (kind == 1) {                           // a diesel for the day the street goes dark
                        crate(q.of(K::BoardConcrete), f, -1.9f, 1.9f, 0, .16f, -.65f, .65f, kConcrete, kNoFoot);
                        crate(m, f, -1.7f, .4f, .3f, 1.25f, -.42f, .42f, Vec3(.42f, .30f, .04f), 0);
                        for (int c_ = 0; c_ < 6; ++c_) { crate(m, f, -1.55f + .3f * (float)c_, -1.35f + .3f * (float)c_, 1.25f, 1.46f, -.16f, .16f, kIron * 2.5f, 0); rod(m, f.at(-1.45f + .3f * (float)c_, 1.1f, .42f), f.at(-1.45f + .3f * (float)c_, 1.1f, .52f), .045f, .045f, kIron * 2, 7); }
                        rod(m, f.at(-1.6f, 1.1f, .54f), f.at(.3f, 1.1f, .54f), .06f, .06f, kIron * 3, 8);
                        rod(m, f.at(.3f, 1.1f, .54f), f.at(.3f, e.y1 - k.y - .1f, .54f), .08f, .08f, kSteel * .8f, 9);
                        rod(m, f.at(.4f, .75f, 0), f.at(1.7f, .75f, 0), .44f, .44f, kSage * 1.3f, 18);
                        for (int c_ = 0; c_ < 7; ++c_) crate(m, f, -1.88f, -1.72f, .35f + .12f * (float)c_, .42f + .12f * (float)c_, -.4f, .4f, kSlate, 0);
                        gauge(q, shifted(f, 0, .43f), -.6f, .8f, 0, .07f);
                        k.solid(f, -1.9f, 1.9f, 0, 1.4f, -.65f, .65f, Surface::Metal);
                        if (!j) k.act(f, 1.0f, 1.05f, TowerAct::Breaker, "Start the diesel", 6, .9f);
                    } else {                                   // a box of fans one could live in
                        crate(m, f, -1.9f, 1.9f, .12f, 2.05f, -.80f, .80f, kSteel * .85f, kNoFoot);
                        for (int c_ = 0; c_ < 3; ++c_) {
                            const float x = -1.25f + 1.25f * (float)c_;
                            bar(m, f, x - .5f, x + .5f, .3f, 1.85f, .80f, .83f, kSteel, 0);
                            bar(m, f, x + .34f, x + .40f, 1.0f, 1.18f, .83f, .88f, kBlack, 0);
                            rod(m, f.at(x, 1.35f, .83f), f.at(x, 1.35f, .845f), .15f, .15f, kSlate * 1.4f, 14);
                        }
                        crate(m, f, -.5f, .5f, 2.05f, e.y1 - k.y - .05f, -.5f, .5f, kSteel * .7f, kNoTop | kNoFoot);
                        k.solid(f, -1.9f, 1.9f, 0, 2.6f, -.80f, .80f, Surface::Metal);
                    }
                }
                k.spot(k.wall(o, s), .5f, .6f, FolkAct::OnHips, TowerUse::Patrol, "engineer");
                k.troughs(o, 3.4f, 70);
            } else plantRoom(k, o, way);
        }
    const Inner in = innerRooms(k, r, l.plain, "Oil store", "Lockers");
    if (in.left >= 0) { k.door(in.left, 3, k.cv, steelDoor("OIL STORE")); storeRoom(k, in.left, 3, 3); }
    if (in.right >= 0) { k.door(in.right, 1, k.cv, steelDoor("LOCKERS")); lockerRoom(k, in.right, 1, kSage * 1.3f); }
    dressHalls(k, r);
}

// --------------------------------------------------------------- sky lobby ---
void skyStorey(Storey& k, const Looks& l) {
    RoomLook room = look(Vec3(.36f, .26f, .17f), Ground::Boards, kOak * 1.3f, kOak * .95f, TowerZone::Public);
    room.f.dress.skin = K::Wood; room.f.grain = .18f; room.f.ceiling = Vec3(.20f, .16f, .12f); room.ambient = .30f; room.muffle = .6f; room.frame = kBronze;
    const Open o = openStorey(k, room, l.hall, "The Ledge");
    Storey::Services s = washrooms(k, l.tiled, l.lobby, l.stair);
    s.metal = kBronze * 1.6f;
    k.core(s);
    const Box3 h = k.box(o.front);
    // By the glass, for two; behind them for more; the bar is an island everybody comes to.
    const int n = std::max(4, (int)((h.u1 - h.u0 - 3.0f) / 2.6f));
    for (int i = 0; i < n; ++i) {
        const float u = h.u0 + 1.5f + (h.u1 - h.u0 - 3.0f) * ((float)i + .5f) / (float)n;
        laid(k, k.at(u, h.v0 + 1.05f, kToRight), .42f, .42f, 1, false, kLinen, Seat::Slat, kWalnut * 1.8f, "dining");
    }
    const float bar_ = h.v0 + 5.9f;
    for (int side = 0; side < 2; ++side) {
        const float from = side ? k.cu + 6.6f : h.u0 + 1.8f, to = side ? h.u1 - 1.8f : k.cu - 6.6f;
        const int c = std::max(1, (int)((to - from) / 3.6f)), rows = h.v1 - h.v0 > 16 ? 3 : 2;
        for (int i = 0; i < c; ++i) for (int j = 0; j < rows; ++j)
            laid(k, k.at(lerpf(from, to, ((float)i + .5f) / (float)c), h.v0 + 4.2f + 3.1f * (float)j, kToFront), j == 1 ? 1.0f : .75f, .45f, j == 1 ? 3 : 2, false, kLinen, Seat::Slat, kWalnut * 1.8f, "dining");
        planterBox(k, k.at(side ? k.cu + 5.2f : k.cu - 5.2f, h.v0 + 5.4f, kToRight), 2.4f, .30f, .85f, kBronze * 1.5f);
    }
    BarLook b; b.stools = 6; b.taps = 3; b.back = false; b.body = kWalnut * 1.8f; b.top = kMarble * .55f; b.seat = kLeather * 1.6f;
    const Face f = k.at(k.cu, bar_ - 1.4f, kToFront);
    barCounter(k.w, f, -3.3f, 3.3f, b, "bartender");
    const Face back = k.at(k.cu, bar_ + .9f, kToFront);
    buffet(k.w, turnedBack(shifted(back, 0, -.5f)), -3.3f, 3.3f, .95f, .45f, K::Varnished, kWalnut * 1.7f, kMarble * .55f, 8);
    stock(k.w.h, back, -3.0f, 3.0f, .97f, 2, .42f, .30f, Goods::Bottles, kWalnut * 2);
    k.solid(back, -3.0f, 3.0f, .95f, 1.95f, 0, .32f);
    for (int i = 0; i < 2; ++i) panel(k.part(back).glow, back, -2.9f, 2.9f, 1.0f + .42f * (float)i, 1.03f + .42f * (float)i, .035f, kWarm * .8f);
    for (float x : { -1.5f, 1.5f }) { TowerSpot& q = k.spot(f, x, -1.1f, FolkAct::Counter, TowerUse::Work, "bartender"); q.table = 1.08f; q.from = 11; q.to = 1; }
    for (float x : { -2.2f, .5f, 2.4f }) k.spot(f, x + .27f, .42f, FolkAct::SitStool, TowerUse::Lunch, "at the bar", true).seat = .74f;
    k.act(f, 1.2f, .95f, TowerAct::Vend, "Order something with an olive in it", 7, 1.2f);
    for (float x : { -2.4f, -.8f, .8f, 2.4f }) pendant(k.w.h, k.w.h.at(k.cu + x, k.top - .03f, bar_ - 1.5f), .75f, .16f, Light::Dish, std::fabs(x) < 1 ? 95.0f : 0.0f);
    for (int i = 0; i < 6; ++i) for (int j = 0; j < 2; ++j) {
        const float u = lerpf(h.u0, h.u1, ((float)i + .5f) / 6.0f), v = lerpf(h.v0, h.v1, j ? .72f : .22f);
        if (std::fabs(u - k.cu) < 4 && !j) continue;
        pendant(k.w.h, k.w.h.at(u, k.top - .03f, v), .50f, .34f, Light::Globe, 105);
    }
    // The head waiter stands where the lifts open.
    const Face m = k.at(k.cu - 4.6f, k.core0 - 1.9f, kToRight);
    lectern(k, m, kWalnut * 1.8f);
    TowerSpot& w = k.spot(m, 0, -.6f, FolkAct::Stand, TowerUse::Work, "head waiter"); w.from = 11; w.to = 24;
    k.act(m, 0, .75f, TowerAct::Desk, "Ask for a table by the window", 7, .9f);
    for (float u : { h.u0 + 3.0f, h.u1 - 3.0f }) k.spot(k.at(u + (u < k.cu ? 6.0f : -6.0f), h.v0 + 2.6f, kToFront), 0, 0, FolkAct::Tray, TowerUse::Work, "waiter").from = 11;
    for (int side : { o.left, o.right }) {
        const Box3 e = k.box(side);
        const bool right = side == o.right;
        const float out = right ? -1.0f : 1.0f, edge = right ? e.u1 : e.u0;
        const Face g = k.wall(side, right ? 1 : 3);
        for (float t : { .28f, .74f }) {                       // a telescope on a post, a coin a minute
            NyPart& q = k.part(shifted(g, t * g.len, .7f));
            lathe(q.of(K::Metal), g.at(t * g.len, 0, .55f), { { .20f, 0 }, { .18f, .05f }, { .05f, .10f }, { .045f, 1.12f }, { .07f, 1.2f }, { 0, 1.2f } }, kSage * 1.4f, 11);
            rod(q.of(K::Brushed), g.at(t * g.len, 1.32f, .85f), g.at(t * g.len, 1.26f, .15f), .075f, .10f, kSteel, 12);
            k.solid(g, t * g.len - .14f, t * g.len + .14f, 0, 1.3f, .40f, .70f, Surface::Metal);
            k.act(g, t * g.len, 1.12f, TowerAct::Telescope, "Look over the city for a coin", right ? 1 : 0, .8f);
        }
        k.spot(g, .5f * g.len, .6f, FolkAct::Photo, TowerUse::Gaze, "visitor", true);
        sofas(k, k.at(edge + out * 4.6f, k.cv, kToRight), right ? Vec3(.10f, .20f, .22f) : Vec3(.36f, .13f, .07f), kWalnut * 1.6f);
        if (right) { const Face p = k.at(edge + out * 9.3f, k.cv, kToLeft); piano(k.w, p, true); k.act(turnedBack(p), 0, 1.3f, TowerAct::Piano, "Sit down at the restaurant's piano", 2, 1.2f); TowerSpot& q = k.spot(turnedBack(p), 1.2f, 1.5f, FolkAct::Sax, TowerUse::Work, "musician", true); q.from = 19; q.to = 24; }
        else coffeeBar(k, k.at(edge + out * 9.0f, k.cv, kToLeft), 3.2f, kWalnut * 1.7f);
        for (int i = 0; i < 2; ++i) pendant(k.w.h, k.w.h.at(edge + out * (4.6f + 5.0f * (float)i), k.top - .03f, k.cv), .45f, .30f, Light::Globe, 100);
    }
    int i = 0;
    for (const Bay& c : k.bays(2, 9.5f)) {
        const int kind = i++ % 5;
        static const char* const name[] = { "Kitchen", "Private dining", "Cellar", "Private dining", "Staff and linen" };
        RoomLook q = kind == 0 ? l.tiled : kind == 1 || kind == 3 ? l.rich : l.plain;
        q.zone = kind == 1 || kind == 3 ? TowerZone::Visitors : TowerZone::Staff; q.f.ceiling = kWhitewash;
        const int p = slot(k, o.r, c, q, name[kind]);
        k.door(p, 0, doorAt(k, o.r, c), kind & 1 ? woodDoor("PRIVATE DINING") : steelDoor(name[kind]));
        const Box3 e = k.box(p);
        if (kind == 0) kitchen(k, p, 0, 1);
        else if (kind == 2) { racks(k, e.u0 + .8f, e.u1 - .8f, e.v0 + 1.7f, e.v1 - 1.0f, false, 3); k.troughs(p, 3.2f, 50); k.act(k.wall(p, 0), k.x(p, 0, e.u1 - 1.0f), .8f, TowerAct::Read, "Read the label of the oldest bottle", 205, .8f); }
        else if (kind == 4) { lockerRoom(k, p, 0, kSteel * .8f); rack(k, k.wall(p, 2), .5f, k.wall(p, 2).len - .5f, 2.0f, .45f, 1); }
        else {
            laid(k, k.at(midU(e), midV(e), kToRight), std::min(2.8f, .5f * (e.v1 - e.v0) - 1.9f), .60f, 5, true, kLinen, Seat::Slat, kWalnut * 2, "at the dinner");
            hang(k, p, 1, 1.15f, 1.9f, 1.1f, kind == 1 ? Picture::Harbour : Picture::Hills, kGold);
            buffet(k.w, shifted(k.wall(p, 3), 0, .5f), 2.6f, k.wall(p, 3).len - 1.6f, .92f, .48f, K::Varnished, kWalnut * 1.7f, kMarble * .5f, 5);
            pendant(k.w.h, k.w.h.at(midU(e), k.top - .03f, midV(e)), .55f, .42f, Light::Lantern, 150);
        }
    }
    dressOpen(k, o);
}

// ----------------------------------------------------------------- clients ---
void clientStorey(Storey& k, const Looks& l) {
    const bool trust = k.n % 2 == 0;
    RoomLook hall = trust ? l.rich : l.soft;
    hall.zone = TowerZone::Visitors; hall.blind = Blind::None;
    const Ring r = ringed(k, hall, "Gallery");
    Storey::Services s = washrooms(k, l.tiled, hall, l.stair);
    s.metal = kBronze * 1.5f; s.art = trust;
    k.core(s);
    RoomLook soft = trust ? l.rich : l.soft;
    soft.zone = TowerZone::Visitors;
    const Vec3 cloth = trust ? Vec3(.24f, .06f, .05f) : Vec3(.14f, .22f, .26f);
    const float a = k.pier(0, k.cu - 9.5f), b = k.pier(0, k.cu + 9.5f);
    const int salon = k.room(a + .5f * kPart, b - .5f * kPart, k.V0, r.v0 - kPart, soft, "Reception");
    k.opening(salon, 2, k.cu - 4.4f, k.cu - .4f, 2.6f, trust ? kWalnut * 1.5f : kSteel * .5f);
    const Box3 h = k.box(salon);
    reception(k, k.at(k.cu + 5.6f, h.v1 - 3.4f, kToLeft), 3.2f, kWalnut * 1.8f, kMarble * .6f, "Say who is expecting you", "hostess");
    rug(k.w, h.u0 + 1.8f, k.cu - 1.6f, h.v0 + 1.2f, h.v0 + 7.0f, k.y + .004f, cloth * .8f, kGold * .7f);
    sofas(k, k.at(.5f * (h.u0 + k.cu) + .1f, h.v0 + 4.1f, kToRight), cloth * 1.3f, kWalnut * 1.6f);
    rug(k.w, k.cu + 1.6f, h.u1 - 1.8f, h.v0 + 1.2f, h.v0 + 7.0f, k.y + .004f, cloth * .8f, kGold * .7f);
    sofas(k, k.at(.5f * (h.u1 + k.cu) - .1f, h.v0 + 4.1f, kToFront), cloth * 1.3f, kWalnut * 1.6f);
    {   // a hearth with a fire that is only light
        const Face f = k.wall(salon, 3);
        const float x = k.x(salon, 3, h.v0 + 7.8f);
        NyPart& q = k.part(shifted(f, x));
        Mesh& m = q.of(K::Stone);
        for (float e : { -.85f, .85f }) bar(m, f, x + e - .18f, x + e + .18f, 0, 1.05f, 0, .30f, kMarble, kNoFoot);
        bar(m, f, x - 1.12f, x + 1.12f, 1.05f, 1.24f, 0, .38f, kMarble, 0);
        bar(q.of(K::Moulded), f, x - .67f, x + .67f, 0, 1.05f, 0, .04f, kBlack, kNoFoot);
        for (int i = 0; i < 7; ++i) { const float e = -.42f + .14f * (float)i; tri(q.glow, f.n, f.at(x + e - .09f, .12f, .14f + .02f * (float)(i % 3)), f.at(x + e + .09f, .12f, .14f + .02f * (float)(i % 3)), f.at(x + e + .03f, .34f + .13f * (float)((i * 5) % 4), .14f), i & 1 ? Vec3(1.0f, .45f, .08f) : Vec3(1.0f, .65f, .20f)); }
        for (int i = 0; i < 3; ++i) rod(q.of(K::Varnished), f.at(x - .45f + .1f * (float)i, .08f + .07f * (float)(i % 2), .12f + .06f * (float)i), f.at(x + .42f - .1f * (float)i, .09f, .18f), .045f, .04f, kWalnut, 7);
        k.solid(f, x - 1.05f, x + 1.05f, 0, 1.24f, 0, .32f, Surface::Stone);
        painting(k.w.h, f, x, 1.45f, 1.3f, .85f, Picture::Portrait, kGold);
        k.lamp(k.t.inPlan(f.at(x, 0, .7f)).x, .7f, k.t.inPlan(f.at(x, 0, .7f)).z, 45, 7, Vec3(1.0f, .55f, .2f));
        k.act(f, x, .95f, TowerAct::Safe, "Look behind the founder", 15, .8f);
    }
    for (float u : { h.u0 + .6f, h.u1 - .6f }) shrub(k.w, k.w.h.at(u, k.y, h.v0 + .6f), 1.6f, .32f, kBronze, kLeafCol);
    for (float u : { -5.0f, 5.0f }) pendant(k.w.h, k.w.h.at(k.cu + u, k.top - .03f, h.v0 + 4.2f), .5f, .5f, trust ? Light::Tiers : Light::Globe, 170);
    k.spots(salon, 3.6f, 60);
    static const char* const wood[] = { "THE OAK ROOM", "THE ELM ROOM", "THE LARCH ROOM", "THE HOLLY ROOM", "THE ROWAN ROOM", "THE BEECH ROOM", "THE ALDER ROOM" };
    int i = trust ? 3 : 0, room = 0;
    for (int w = 0; w < 4; ++w)
        for (const Bay& c : beside(k, r, w, w & 1 ? 6.0f : 7.4f, a, b)) {
            const int kind = i++ % 6, way = across(w);
            if (kind == 2) {
                OfficeLook q; q.desk = Desk::Boss; q.rug = q.sofa = q.books = true; q.screen = !trust; q.what = "private banker"; q.cloth = cloth; q.wood = kWalnut * 1.5f;
                const Suite u = suite(k, r, c, soft, soft, "Private banker", 5.4f, 5.0f, woodDoor("PRIVATE BANKER"), woodDoor("PRIVATE"));
                if (u.inner.empty()) privateOffice(k, u.outer, w, way, q);
                else { waitingRoom(k, u.outer, way, cloth * 1.4f, nullptr, true); for (int in : u.inner) privateOffice(k, in, w, way, q); }
                continue;
            }
            RoomLook q = soft;
            static const Vec3 tone[4] = { { .34f, .40f, .36f }, { .46f, .40f, .32f }, { .30f, .34f, .42f }, { .42f, .30f, .26f } };
            if (!trust) q.f.dress.wall = tone[room % 4];
            const char* name = kind == 5 ? "Dining room" : "Meeting room";
            const int o = slot(k, r, c, q, name);
            k.door(o, way, doorAt(k, r, c), woodDoor(kind == 5 ? "DINING" : wood[room++ % 7]));
            const Box3 e = k.box(o);
            const bool longU = e.u1 - e.u0 > e.v1 - e.v0;
            if (kind == 5) {
                laid(k, k.at(midU(e), midV(e), longU ? kToFront : kToRight), std::min(2.2f, .5f * std::max(e.u1 - e.u0, e.v1 - e.v0) - 1.8f), .58f, 3, true, kLinen, Seat::Slat, kWalnut * 2, "at lunch with the bank");
                for (int side : { 1, 3 }) hang(k, o, way + side, 1.2f, 1.2f, .85f, Picture::Hills, kGold);
                pendant(k.w.h, k.w.h.at(midU(e), k.top - .03f, midV(e)), .5f, .42f, Light::Lantern, 140);
            } else if (kind == 3) {                            // two chairs and a sofa: here it is said quietly
                sofas(k, k.at(midU(e), midV(e), longU ? kToFront : kToRight), cloth * 1.4f, kWalnut * 1.6f);
                for (int side : { 1, 3 }) hang(k, o, way + side, 1.2f, 1.3f, .9f, (Picture)k.g.n(8), kGold);
                books(k.w.h, k.wall(o, w == 0 || w == 2 ? 1 : 0), .3f, 1.9f, 0, 5, .38f, .04f, kWalnut * 1.4f);
                k.spots(o, 2.2f, 65);
            } else meetingRoom(k, o, way, kWalnut * (1.4f + .2f * (float)(room % 3)), cloth * 1.2f, kind == 1);
        }
    const Inner in = innerRooms(k, r, soft, "Pantry", "Cloakroom");
    if (in.left >= 0) { k.door(in.left, 3, k.cv, woodDoor("PANTRY")); kitchenette(k, in.left, 3, kWalnut * 1.7f); }
    if (in.right >= 0) {
        k.door(in.right, 1, k.cv, woodDoor("CLOAKS"));
        const Face f = k.wall(in.right, 3);
        rail(k.w, shifted(f, 0, .5f), .5f, f.len - .5f, 16, 41);
        rail(k.w, shifted(f, 0, 1.9f), .5f, f.len - 1.9f, 12, 42);
        counter(k.w.h, shifted(f, 0, 3.6f), .1f, f.len - 1.2f, 1.0f, .5f, K::Varnished, kWalnut * 1.8f, kMarble * .5f, 4);
        TowerSpot& p = k.spot(f, .4f * f.len, 2.75f, FolkAct::Counter, TowerUse::Work, "cloakroom girl"); p.table = 1.0f; p.from = 9; p.to = 20;
        k.act(f, .4f * f.len, 4.35f, TowerAct::Desk, "Leave your coat", 8, 1.0f);
        k.spots(in.right, 2.4f, 60);
    }
    HallLook q; q.metal = kGold; q.pictures = true; q.notice = false; q.lights = true;
    dressHalls(k, r, q);
}

// --------------------------------------------------------------- gymnasium ---
namespace {
void treadmill(Storey& k, const Face& f) {
    NyPart& q = k.part(f);
    Mesh& m = q.of(K::Metal);
    crate(m, f, -.40f, .40f, 0, .17f, -1.70f, 0, kSlate * 1.6f, kNoFoot);
    crate(q.of(K::Moulded), f, -.27f, .27f, .17f, .175f, -1.66f, -.10f, kRubber, 0);
    for (float x : { -.36f, .36f }) { beam(m, f.at(x, .15f, -.12f), f.at(x, 1.18f, -.06f), .035f, kSteel); beam(m, f.at(x, .95f, -.10f), f.at(x, .95f, -.70f), .022f, kSteel); }
    block(m, f.at(0, 1.24f, -.06f), f.r * .40f, kUp * .13f - f.n * .05f, f.n * .035f, kBlack * 1.5f);
    const Face p = turnedBack(shifted(f, 0, -.12f));
    quote(k, p, 0, 1.18f, .34f, .20f, .03f, 2);
    k.solid(f, -.40f, .40f, 0, .17f, -1.70f, 0, Surface::Metal);
    k.solid(f, -.40f, .40f, .17f, 1.35f, -.14f, 0, Surface::Metal);
}
void bicycle(Storey& k, const Face& f, const Vec3& col) {
    NyPart& q = k.part(f);
    Mesh& m = q.of(K::Metal);
    for (float d : { -1.05f, -.12f }) crate(m, f, -.26f, .26f, 0, .06f, d - .04f, d + .04f, kSlate, kNoFoot);
    beam(m, f.at(0, .06f, -.12f), f.at(0, .06f, -1.05f), .035f, col);
    rod(m, f.at(-.04f, .36f, -.34f), f.at(.04f, .36f, -.34f), .26f, .26f, kChrome, 18);
    beam(m, f.at(0, .36f, -.34f), f.at(0, 1.06f, -.24f), .03f, col); beam(m, f.at(0, .10f, -.62f), f.at(0, .92f, -.86f), .03f, col); beam(m, f.at(0, .42f, -.36f), f.at(0, .46f, -.74f), .03f, col);
    beam(m, f.at(-.24f, 1.08f, -.26f), f.at(.24f, 1.08f, -.26f), .018f, kBlack);
    crate(q.of(K::Moulded), f, -.12f, .12f, .92f, .99f, -1.0f, -.74f, kBlack * 1.4f, 0);
    k.solid(f, -.26f, .26f, 0, 1.0f, -1.08f, -.05f, Surface::Metal);
}
void benchPress(Storey& k, const Face& f) {
    NyPart& q = k.part(f);
    Mesh& m = q.of(K::Metal);
    crate(q.of(K::Moulded), f, -.15f, .15f, .38f, .46f, -.65f, .65f, kRed * .8f, 0);
    for (float d : { -.5f, .5f }) crate(m, f, -.18f, .18f, 0, .38f, d - .04f, d + .04f, kSlate * 1.6f, kNoFoot);
    for (float x : { -.48f, .48f }) beam(m, f.at(x, 0, -.55f), f.at(x, 1.05f, -.55f), .035f, kSlate * 1.6f);
    rod(m, f.at(-1.05f, 1.08f, -.53f), f.at(1.05f, 1.08f, -.53f), .015f, .015f, kChrome, 7);
    for (float x : { -1.0f, -.92f, .84f, .92f }) rod(m, f.at(x, 1.08f, -.53f), f.at(x + .06f, 1.08f, -.53f), .21f, .21f, kBlack * 1.3f, 16);
    k.solid(f, -.5f, .5f, 0, .46f, -.65f, .65f);
    k.solid(f, -1.05f, 1.05f, .46f, 1.2f, -.72f, -.36f, Surface::Metal);
}
void dumbbells(Storey& k, const Face& f, float x0, float x1) {
    NyPart& q = k.part(shifted(f, .5f * (x0 + x1)));
    Mesh& m = q.of(K::Metal);
    for (int s = 0; s < 3; ++s) {
        const float y = .28f + .34f * (float)s, d = .52f - .13f * (float)s;
        bar(m, f, x0, x1, y - .03f, y, d - .26f, d, kSlate * 1.7f, 0);
        for (float x = x0 + .16f; x < x1 - .1f; x += .30f) {
            const float r = .05f + .035f * (x - x0) / (x1 - x0) + .01f * (float)(2 - s);
            rod(m, f.at(x, y + r, d - .24f), f.at(x, y + r, d - .02f), .014f, .014f, kChrome, 6);
            for (float e : { -.24f, -.08f }) rod(m, f.at(x, y + r, d + e), f.at(x, y + r, d + e + .06f), r, r, kBlack * 1.4f, 10);
        }
    }
    for (float x : { x0 + .03f, x1 - .03f }) beam(m, f.at(x, 0, .2f), f.at(x, 1.15f, .16f), .03f, kSlate * 1.7f);
    k.solid(f, x0, x1, 0, 1.15f, 0, .55f, Surface::Metal);
}
void ring_(Storey& k, float u, float v) {
    const Face f = k.at(u, v, kToFront);
    NyPart& q = k.part(f);
    Mesh &m = q.of(K::Metal), &c = q.of(K::Plaster);
    const float a = 2.45f, y = .40f;
    crate(c, f, -a, a, 0, y, -a, a, kNavy * 2, kNoFoot);
    crate(c, f, -a + .05f, a - .05f, y, y + .006f, -a + .05f, a - .05f, Vec3(.55f, .54f, .50f), 0);
    k.solid(f, -a, a, 0, y, -a, a);
    for (float x : { -1.0f, 1.0f }) for (float d : { -1.0f, 1.0f }) {
        rod(m, f.at(x * (a - .15f), y, d * (a - .15f)), f.at(x * (a - .15f), y + 1.32f, d * (a - .15f)), .05f, .05f, x * d > 0 ? kRed : kNavy * 3, 10);
        k.solid(f, x * (a - .15f) - .07f, x * (a - .15f) + .07f, y, y + 1.3f, d * (a - .15f) - .07f, d * (a - .15f) + .07f, Surface::Metal);
    }
    for (int s = 0; s < 4; ++s) {
        const Face h = k.at(u, v, .5f * PI * (float)s);
        const float end = s == 0 ? -.6f : a - .15f;                                // the ropes are tied back where one climbs in
        for (int i = 0; i < 3; ++i) rod(c, h.at(-a + .15f, y + .45f + .38f * (float)i, a - .15f), h.at(end, y + .45f + .38f * (float)i, a - .15f), .018f, .018f, i == 1 ? kPaper : kRed, 6);
        k.solid(h, -a + .15f, end, y, y + 1.25f, a - .20f, a - .10f, Surface::ThinMetal);
    }
    // One step up to it, where the ropes are open.
    crate(q.of(K::Wood), f, .1f, 1.9f, 0, .20f, a, a + .45f, kOak * 1.2f, kNoFoot);
    k.solid(f, .1f, 1.9f, 0, .20f, a, a + .45f);
    const Face up = shifted(f, 0, 0, y);
    k.spot({ up.at(-.55f, 0, -.3f), up.n, up.r, 0 }, 0, 0, FolkAct::Box, TowerUse::Chat, "sparring");
    k.spot({ up.at(.75f, 0, -.3f), up.n * -1.0f, up.r * -1.0f, 0 }, 0, 0, FolkAct::Box, TowerUse::Chat, "sparring");
    k.act(up, .9f, 1.2f, TowerAct::Exercise, "Spar with a man from bonds", 4, 1.2f);
}
void changing(Storey& k, int room, int way, const Vec3& col) {
    lockerRoom(k, room, way, col);
    const Face f = k.wall(room, across(way));
    for (int i = 0; i < std::max(2, (int)((f.len - .6f) / 1.05f)); ++i) {
        const float x = .8f + 1.05f * (float)i;
        if (x > f.len - .5f) break;
        shower(k.w, f, x);
        bar(k.part(shifted(f, x)).of(K::Brushed), f, x + .50f, x + .53f, .15f, 2.0f, 0, .85f, kSteel * .8f, 0);
        k.solid(f, x + .49f, x + .54f, 0, 2.0f, 0, .85f, Surface::Glass);
    }
    k.act(f, .8f, .9f, TowerAct::Bath, "Take a shower", 2, .7f);
}
}
void gymStorey(Storey& k, const Looks& l) {
    RoomLook room = l.floor;
    room.f.ground = Ground::Tiles; room.f.fa = Vec3(.10f, .11f, .12f); room.f.grain = 1.0f; room.f.dress.wall = Vec3(.52f, .53f, .50f); room.zone = TowerZone::Visitors; room.blind = Blind::None;
    const Open o = openStorey(k, room, l.hall, "Gymnasium");
    k.core(washrooms(k, l.tiled, l.lobby, l.stair));
    const Box3 h = k.box(o.front);
    // Along the glass: everybody runs toward the river and gets no nearer.
    const int n = (int)((h.u1 - h.u0 - 2.0f) / 1.35f);
    for (int i = 0; i < n; ++i) {
        const float u = h.u0 + 1.0f + (h.u1 - h.u0 - 2.0f) * ((float)i + .5f) / (float)n;
        const Face f = k.at(u, h.v0 + .35f, kToFront);
        if (i % 9 == 8) continue;
        if (i / 9 % 2 == 0) {
            treadmill(k, f);
            if (i % 3 == 1) k.spot(shifted(f, 0, 0, .17f), 0, -.8f, FolkAct::Stretch, TowerUse::Chat, "on the treadmill");
            if (i % 9 == 4) k.act(turnedBack(shifted(f, 0, 0, .17f)), 0, .85f, TowerAct::Exercise, "Run on the treadmill", 0, .8f);
        } else {
            bicycle(k, f, i & 1 ? kRed : kNavy * 3);
            if (i % 9 == 4) k.act(turnedBack(f), 0, 1.35f, TowerAct::Exercise, "Ride the bicycle that goes nowhere", 3, .9f);
        }
    }
    ring_(k, k.cu, h.v0 + 5.6f);
    for (float s : { -1.0f, 1.0f }) {
        const float u = k.cu + s * 5.6f;
        for (int i = 0; i < 2; ++i) {                          // bags on chains
            const Face f = k.at(u, h.v0 + 4.0f + 2.6f * (float)i, kToFront);
            NyPart& q = k.part(f);
            rod(q.of(K::Hide), f.at(0, .55f, 0), f.at(0, 1.75f, 0), .17f, .17f, i ? kLeather * 1.6f : kSlate * 1.8f, 14);
            rod(q.of(K::Brushed), f.at(0, 1.75f, 0), f.at(0, k.top - k.y - .02f, 0), .012f, .012f, kSteel, 5);
            k.solid(f, -.17f, .17f, .5f, 1.8f, -.17f, .17f);
            if (s < 0 && !i) k.act(f, 0, .85f, TowerAct::Exercise, "Hit the bag", 2, .8f); else k.spot(f, 0, .8f, FolkAct::Box, TowerUse::Chat, "at the bag", true);
        }
        // Benches with bars, mats before a wall of mirrors.
        for (int i = 0; i < 3; ++i) {
            const Face f = k.at(k.cu + s * (10.0f + 3.4f * (float)i), h.v0 + 5.4f, kToFront);
            benchPress(k, f);
            if (i == 1) k.act(f, 0, 1.0f, TowerAct::Exercise, "Press what is on the bar", 1, .9f);
            k.spot(f, .8f, .5f, FolkAct::Stretch, TowerUse::Chat, "between two sets");
        }
        for (int i = 0; i < 4; ++i) {
            const float c = k.cu + s * (9.6f + 2.5f * (float)i), v = h.v1 - 3.2f;
            crate(k.w.h.thing(c, v).of(K::Moulded), k.at(c, v, kToFront), -.9f, .9f, .001f, .035f, -.45f, .45f, i & 1 ? kNavy * 3 : Vec3(.10f, .30f, .26f), kNoFoot);
            if (i & 1) k.spot(k.at(c, v, kToRight), 0, 0, FolkAct::Stretch, TowerUse::Chat, "on the mat");
        }
    }
    for (int side : { o.left, o.right }) {
        const bool right = side == o.right;
        const Face f = k.wall(side, right ? 3 : 1);
        mirrorOn(k.w, f, .3f, f.len - .3f, .5f, 2.4f, kSteel);
        dumbbells(k, f, .8f, f.len - .8f);
        k.spot(f, .5f * f.len, 1.3f, FolkAct::Stretch, TowerUse::Chat, "before the mirror", true);
        k.act(f, .3f * f.len, 1.0f, TowerAct::Exercise, "Lift the dumbbells", 5, .9f);
        const Box3 e = k.box(side);
        if (right) coffeeBar(k, k.at(e.u1 - 3.2f, k.cv, kToLeft), 3.2f, Vec3(.20f, .34f, .26f));
        else wallBars(k.w, k.wall(side, 3), 1.2f, k.wall(side, 3).len - 1.2f);
    }
    int i = 0;
    for (const Bay& c : k.bays(2, 10.0f)) {
        const int kind = i++ % 5;
        static const char* const name[] = { "Men's lockers", "Studio", "Steam and massage", "Office and nurse", "Ladies' lockers" };
        RoomLook q = kind == 0 || kind == 4 || kind == 2 ? l.tiled : l.floor;
        q.zone = TowerZone::Visitors; q.blind = Blind::Roller; q.cloth = kPaper * .8f;
        if (kind == 1) { q.f.ground = Ground::Boards; q.f.fa = kOak * 1.7f; q.f.fb = kOak * 1.5f; q.f.grain = .12f; }
        const int p = slot(k, o.r, c, q, name[kind]);
        k.door(p, 0, doorAt(k, o.r, c), kind == 1 ? glassDoor("STUDIO") : steelDoor(kind == 0 ? "MEN" : kind == 4 ? "LADIES" : kind == 2 ? "STEAM" : "NURSE"));
        const Box3 e = k.box(p);
        if (kind == 0 || kind == 4) changing(k, p, 0, kind ? Vec3(.42f, .26f, .28f) : kNavy * 3);
        else if (kind == 1) {
            const Face f = k.wall(p, 1);
            mirrorOn(k.w, f, .5f, f.len - .5f, .1f, 2.3f, kSteel);
            rod(k.part(f).of(K::Wood), f.at(.6f, 1.05f, .22f), f.at(f.len - .6f, 1.05f, .22f), .022f, .022f, kOak * 1.6f, 8);
            for (int j = 0; j < 6; ++j) k.spot(shifted(f, 0, 0), 1.5f + (f.len - 3.0f) * ((float)(j % 3)) / 2.0f, 1.7f + 1.8f * (float)(j / 3), j & 1 ? FolkAct::Stretch : FolkAct::Dance, TowerUse::Meet, "in the class", true).group = 900 + p;
            k.act(f, .5f * f.len, 1.0f, TowerAct::Exercise, "Join the class at the bar", 6, 1.0f);
            lightLines(k, p, 3.0f, 100, kWarm);
        } else if (kind == 2) {
            for (int j = 0; j < 4; ++j) {
                const Face t = k.at(lerpf(e.u0, e.u1, .28f + .44f * (float)(j & 1)), e.v1 - 2.0f - 3.0f * (float)(j / 2), kToRight);
                tableTop(k, t, .95f, .36f, .74f, kPaper, kSteel);
                if (!(j & 1)) { TowerSpot& s = k.spot(t, 0, .75f, FolkAct::Counter, TowerUse::Work, "masseur", true); s.table = .74f; s.from = 10; s.to = 20; }
                curtain(k.part(t).of(K::Velvet), { t.at(0, 0, -.75f), t.r, t.n, 0 }, -.95f, .95f, .12f, 2.1f, 0, .04f, .10f, kNavy * 3.5f, true);
            }
            {   // the cold plunge, for afterwards
                const Face tub = k.wall(p, 1);
                const float x0 = tub.len - 5.4f, x1 = tub.len - 2.6f;
                NyPart& t = k.part(shifted(tub, x0 + 1.4f));
                bar(t.of(K::Marble), tub, x0, x1, 0, .72f, 1.75f, 1.95f, kMarble * .9f, kNoFoot);
                for (float x : { x0, x1 - .2f }) bar(t.of(K::Marble), tub, x, x + .2f, 0, .72f, 0, 1.75f, kMarble * .9f, kNoFoot);
                bar(t.of(K::Metal), tub, x0 + .2f, x1 - .2f, .5f, .58f, 0, 1.75f, Vec3(.10f, .34f, .40f), 0);
                k.solid(tub, x0, x1, 0, .72f, 0, 1.95f, Surface::Stone);
            }
            const Face w = k.wall(p, 3);                       // two steps of warm wood, a stove with stones on it
            bar(k.part(w).of(K::Wood), w, 2.4f, 5.6f, 0, .45f, 0, 1.1f, kOak * 1.6f, kNoFoot);
            bar(k.part(w).of(K::Wood), w, 2.4f, 5.6f, .45f, .90f, 0, .52f, kOak * 1.5f, 0);
            k.solid(w, 2.4f, 5.6f, 0, .45f, 0, 1.1f); k.solid(w, 2.4f, 5.6f, .45f, .9f, 0, .52f);
            k.spot(w, 3.2f, .85f, FolkAct::Sit, TowerUse::Chat, "in the steam"); k.spot(w, 4.6f, .85f, FolkAct::SitDoze, TowerUse::Chat, "in the steam");
            k.act(w, 4.0f, 1.45f, TowerAct::Bath, "Sit in the steam", 3, .9f);
            k.spots(p, 2.6f, 55, Vec3(1.0f, .7f, .45f));
        } else { OfficeLook f; f.what = "nurse"; privateOffice(k, p, 2, 0, f); bed(k.w, shifted(k.wall(p, 3), 5.0f), Bed::Ward, kSage); k.act(k.wall(p, 3), 6.4f, .9f, TowerAct::Treat, "Have your knee looked at", 1, .9f); }
    }
    lightLines(k, o.front, 3.6f, 130, kIce);
    for (int side : { o.left, o.right }) lightLines(k, side, 3.5f, 110, kIce);
    dressOpen(k, o);
}

// -------------------------------------------------------------- compliance ---
// They hear every telephone in the house.
void watchStorey(Storey& k, const Looks& l) {
    RoomLook dim = l.office;
    dim.f.dress.wall = Vec3(.30f, .31f, .30f); dim.f.fa = Vec3(.10f, .11f, .10f); dim.blind = Blind::Venetian; dim.cloth = Vec3(.34f, .34f, .32f); dim.f.ceiling = Vec3(.42f, .42f, .40f); dim.ambient = .22f;
    const Ring r = ringed(k, l.hall, "Corridor");
    k.core(washrooms(k, l.tiled, l.lobby, l.stair));
    const float a = k.pier(0, k.cu - 10.0f), b = k.pier(0, k.cu + 10.0f);
    const int ear = k.room(a + .5f * kPart, b - .5f * kPart, k.V0, r.v0 - kPart, dim, "Listening room");
    k.door(ear, 2, k.cu - 6.5f, steelDoor("NO ADMITTANCE", true));
    k.door(ear, 2, k.cu + 6.5f, steelDoor("NO ADMITTANCE"));
    const Box3 h = k.box(ear);
    const int rows = std::max(2, (int)((h.v1 - h.v0 - 3.6f) / 2.6f));
    for (int j = 0; j < rows; ++j) for (float s : { -1.0f, 1.0f }) {
        const Face t = k.at(k.cu + s * 4.8f, h.v0 + 1.4f + 2.6f * (float)j, kToFront);
        NyPart& q = k.part(t);
        crate(q.of(K::Metal), t, -3.6f, 3.6f, .70f, .74f, -.40f, .40f, kSlate * 2.2f, 0);
        crate(q.of(K::Metal), t, -3.6f, 3.6f, .05f, .70f, .30f, .36f, kSlate * 1.6f, kNoFoot);
        k.solid(t, -3.6f, 3.6f, 0, .74f, -.40f, .40f, Surface::Metal);
        for (int i = 0; i < 4; ++i) {
            const Face c = turnedBack(shifted(t, -2.7f + 1.8f * (float)i, .20f));
            crate(q.of(K::Metal), c, -.40f, .40f, .74f, 1.24f, -.12f, .10f, Vec3(.32f, .33f, .32f), 0);
            for (float x : { -.18f, .18f }) {                  // a reel turning on either side
                rod(q.of(K::Chrome), c.at(x, 1.05f, .10f), c.at(x, 1.05f, .125f), .15f, .15f, kChrome, 18);
                rod(q.of(K::Hide), c.at(x, 1.05f, .125f), c.at(x, 1.05f, .13f), .10f, .10f, kLeather * .8f, 16);
                rod(q.of(K::Brushed), c.at(x, 1.05f, .13f), c.at(x, 1.05f, .15f), .035f, .035f, kSteel, 10);
            }
            for (int m = 0; m < 5; ++m) bar(q.glow, c, -.16f + .07f * (float)m, -.13f + .07f * (float)m, .80f, .80f + .02f + .014f * (float)k.g.n(6), .10f, .105f, m > 3 ? kNeonRed * .8f : kNeonGreen * .7f, 0);
            const Face seat = shifted(c, 0, 1.0f);
            deskChair(k.w, turnedBack(seat), kBlack * 1.5f);
            TowerSpot& p = k.spot(c, 0, 1.0f, i % 3 == 1 ? FolkAct::SitRead : FolkAct::SitType, TowerUse::Work, "listener", true); p.table = .74f; p.from = 8; p.to = 19;
            if (i == 1 && j == 1) k.act(c, 0, 1.0f, TowerAct::Computer, s < 0 ? "Put on the headphones" : "Play back a call from the bond floor", s < 0 ? 920 : 921, .8f);
        }
    }
    lightLines(k, ear, 4.0f, 70, Vec3(1.0f, .86f, .62f));
    int i = 0;
    for (int w = 0; w < 4; ++w)
        for (const Bay& c : beside(k, r, w, w & 1 ? 5.5f : 7.4f, a, b)) {
            const int kind = i++ % 6, way = across(w);
            if (kind == 1 || kind == 4) {
                OfficeLook q; q.what = kind == 1 ? "auditor" : "compliance officer"; q.books = kind == 4; q.screen = true;
                const Suite u = suite(k, r, c, dim, dim, kind == 1 ? "Audit" : "Compliance", 4.8f, 3.7f, glassDoor(kind == 1 ? "AUDIT" : "COMPLIANCE"), glassDoor("OFFICER"));
                if (u.inner.empty()) { privateOffice(k, u.outer, w, way, q); continue; }
                const Box3 e = k.box(u.outer);
                cabinets(k.w, k.wall(u.outer, (way + 1) & 3), 1.5f, std::max(1, (int)((deepOf(k, u.outer, w) - 1.8f) / .47f)), kSage * 1.2f);
                const Face t = k.at(midU(e), midV(e), kToRight);
                tableTop(k, t, .9f, .42f, .74f, kOak * 1.2f, kSlate);
                for (int p = 0; p < 5; ++p) papers(k.part(t).of(K::Plaster), t, -.7f + .35f * (float)p, .742f, p & 1 ? .15f : -.15f, 5, (uint32_t)(p + i));
                k.act(t, 0, .85f, TowerAct::Read, "Leaf through what they have on everybody", 260 + i, .9f);
                k.spot(t, .3f, -.75f, FolkAct::Counter, TowerUse::Work, "auditor").table = .74f;
                k.troughs(u.outer, 3.0f, 70);
                for (int in : u.inner) privateOffice(k, in, w, way, q);
                continue;
            }
            static const char* const name[] = { "Interview", "", "The case wall", "Files", "", "Shredding" };
            const int o = slot(k, r, c, kind == 0 ? dim : kind == 2 ? l.office : l.plain, name[kind]);
            k.door(o, way, doorAt(k, r, c), kind == 2 ? glassDoor("ENQUIRIES") : steelDoor(kind == 0 ? "INTERVIEW" : name[kind], kind == 3));
            const Box3 e = k.box(o);
            const Face f = k.wall(o, w);
            if (kind == 0) {                                   // a table, a lamp, three chairs, and one more behind the glass
                // In the deep rooms two at a time, a screen between them so that neither hears what the other admits.
                const bool two = !(w & 1) && e.v1 - e.v0 > 9;
                for (float at : two ? std::vector<float>{ .26f, .74f } : std::vector<float>{ .5f }) {
                    const Face t = k.at(midU(e), lerpf(e.v0, e.v1, at), kToRight);
                    tableTop(k, t, .8f, .42f, .74f, kSlate * 2, kSteel);
                    spotsAround(k, t, .7f, .42f, 1, true, Seat::Slat, kSlate * 2, FolkAct::SitTalk, TowerUse::Meet, "at the interview");
                    lathe(k.part(t).of(K::Enamel), t.at(.3f, .74f, 0), { { .07f, 0 }, { .06f, .03f }, { 0, .03f } }, kBlack, 9);
                    dish(k.w, midU(e), e.y1, lerpf(e.v0, e.v1, at), 130, kBlack * 1.5f, .9f);
                    if (at < .6f) k.act(t, 0, .85f, TowerAct::Brief, "Say what you know about the bond floor", 80 + i, .9f);
                }
                if (two) {
                    const Face s = k.at(midU(e), midV(e), kToFront);
                    const float half = .5f * (e.u1 - e.u0) - 1.3f;
                    crate(k.part(s).of(K::Plaster), s, -half, half, .06f, 2.05f, -.05f, .05f, kSlate * 2.2f, kNoFoot);
                    k.solid(s, -half, half, 0, 2.05f, -.05f, .05f);
                    for (float d : { -.32f, .32f }) for (int j = 0; j < 3; ++j) { const Face p{ s.at(-.7f + .7f * (float)j, 0, d), d > 0 ? s.r : s.r * -1.0f, d > 0 ? s.n : s.n * -1.0f, 0 }; chair(k.part(p), p, Seat::Shell, kNavy * 2); if (j == 1) k.spot(p, 0, 0, FolkAct::Sit, TowerUse::Wait, "waiting to be asked"); }
                }
                const int mw = onGlass(k, o, way + 1) ? (way + 3) & 3 : (way + 1) & 3;
                const Face m = k.wall(o, mw);
                const float mx = m.len * (two ? .27f : .5f);
                mirrorOn(k.w, m, mx - 1.0f, mx + 1.0f, 1.0f, 1.9f, kBlack);
            } else if (kind == 2) {
                for (int side : { 1, 3 }) if (!onGlass(k, o, way + side)) { const Face x = k.wall(o, (way + side) & 3); board(k.w, x, .5f * x.len, .75f, std::min(3.6f, x.len - 2.6f), 1.6f, true); }
                const Face x = k.wall(o, onGlass(k, o, way + 1) ? (way + 3) & 3 : (way + 1) & 3);
                k.act(x, .5f * x.len, 1.0f, TowerAct::Read, "Follow the red string", 206, 1.2f);
                k.spot(x, .5f * x.len + .8f, 1.1f, FolkAct::ArmsFolded, TowerUse::Work, "investigator", true);
                const Face t = k.at(midU(e), midV(e), way & 1 ? kToFront : kToRight);
                tableTop(k, t, 1.1f, .5f, .74f, kOak * 1.2f, kSlate);
                crate(k.part(t).of(K::Paper), t, -.9f, -.5f, .74f, 1.02f, -.2f, .15f, kCard, 0);
                spotsAround(k, t, 1.0f, .5f, 2, false, Seat::Shell, kNavy * 2, FolkAct::SitRead, TowerUse::Work, "investigator");
                lightLines(k, o, 3.0f, 85, kIce);
            } else if (kind == 3) storeRoom(k, o, way, 2);
            else {
                copier(k, f, 1.0f);
                NyPart& q = k.part(shifted(f, 2.6f));
                bar(q.of(K::Metal), f, 2.1f, 3.1f, .05f, 1.15f, .05f, .75f, kSage * 1.3f, kNoFoot);
                bar(q.of(K::Enamel), f, 2.25f, 2.95f, 1.15f, 1.20f, .15f, .55f, kBlack, 0);
                k.solid(f, 2.1f, 3.1f, 0, 1.2f, 0, .75f, Surface::Metal);
                for (int s = 0; s < 6; ++s) sack(k.w, f, std::min(f.len - .4f, 3.7f + .5f * (float)(s % 3)), .4f + .55f * (float)(s / 3), .27f, kPaper * .9f);
                k.act(f, 2.6f, 1.2f, TowerAct::Copier, "Feed the shredder", 3, .8f);
                k.troughs(o, 3.0f, 70);
            }
        }
    const Inner in = innerRooms(k, r, l.plain, "Tapes", "Pantry");
    if (in.left >= 0) { k.door(in.left, 3, k.cv, steelDoor("TAPES", true)); storeRoom(k, in.left, 3, 2); }
    if (in.right >= 0) { k.door(in.right, 1, k.cv, glassDoor("PANTRY")); kitchenette(k, in.right, 1, kSlate * 2.4f); }
    dressHalls(k, r);
}

// ------------------------------------------------------------ the chairman ---
void topStorey(Storey& k, const Looks& l) {
    RoomLook hall = l.rich;
    hall.blind = Blind::None; hall.f.ground = Ground::Checks; hall.f.fa = kMarble * .8f; hall.f.fb = Vec3(.08f, .12f, .10f); hall.f.grain = .6f;
    const Ring r = ringed(k, hall, "Gallery");
    Storey::Services s = washrooms(k, l.tiled, hall, l.stair);
    s.metal = kGold; s.art = true;
    k.core(s);
    const Vec3 green(.05f, .13f, .10f);
    const float a = k.pier(0, k.cu - 8.0f), b = k.pier(0, k.cu + 8.0f);
    const int big = k.room(a + .5f * kPart, b - .5f * kPart, k.V0, r.v0 - kPart, l.rich, "Board room");
    k.door(big, 2, k.cu - 5.5f, woodDoor("BOARD ROOM", true, 1.4f));
    const Box3 h = k.box(big);
    {   // an oval of straight pieces round an open middle: thirteen chairs and nobody at a corner
        const Face f = k.at(k.cu, h.v0 + .44f * (h.v1 - h.v0), kToFront);
        NyPart& q = k.part(f);
        Mesh& m = q.of(K::Wood);
        const float ru = 4.6f, rv = std::min(2.4f, .5f * (h.v1 - h.v0) - 2.6f);
        const int n = 14;
        for (int i = 0; i < n; ++i) {
            const float t0 = TWO_PI * (float)i / (float)n, t1 = TWO_PI * (float)(i + 1) / (float)n, tm = .5f * (t0 + t1);
            auto at = [&](float t, float g, float y) { return f.at((ru + g) * std::sin(t), y, (rv + g) * std::cos(t)); };
            facing(m, kUp, at(t0, 0, .75f), at(t1, 0, .75f), at(t1, -.95f, .75f), at(t0, -.95f, .75f), kWalnut * 1.9f);
            facing(m, at(tm, 1, 0) - f.o, at(t0, 0, .69f), at(t1, 0, .69f), at(t1, 0, .75f), at(t0, 0, .75f), kWalnut * 1.5f);
            facing(m, f.o - at(tm, 1, 0), at(t0, -.95f, .30f), at(t1, -.95f, .30f), at(t1, -.95f, .75f), at(t0, -.95f, .75f), kWalnut * 1.3f);
            facing(m, at(tm, 1, 0) - f.o, at(t0, -.45f, 0), at(t1, -.45f, 0), at(t1, -.45f, .70f), at(t0, -.45f, .70f), kWalnut * 1.2f);
            const Vec3 p = at(tm, .40f, 0), in = normalize(f.at(0, 0, 0) - p);
            const Face c{ p, cross(in, kUp), in, 0 };
            chair(q, c, Seat::Club, kLeather * 1.3f);
            TowerSpot& o = k.spot(c, 0, 0, FolkAct::SitTalk, TowerUse::Meet, "director"); o.table = .75f; o.tableAt = .42f; o.group = 1300;
            crate(q.of(K::Plaster), { at(tm, -.35f, 0), c.r, c.n, 0 }, -.20f, .20f, .752f, .756f, -.14f, .14f, green * 1.6f, 0);
            glassAt(q.of(K::Metal), at(tm, -.62f, .752f), .11f, Vec3(.42f, .46f, .46f));
        }
        k.solid(f, -ru + .9f, ru - .9f, 0, .75f, -rv + .1f, rv - .1f);
        k.solid(f, -ru + .15f, ru - .15f, 0, .75f, -.6f * rv, .6f * rv);
        const Face w = k.wall(big, 1);
        painting(k.w.h, w, .5f * w.len, 1.0f, 1.3f, 1.6f, Picture::Portrait, kGold);
        const Face v = k.wall(big, 3);
        painting(k.w.h, v, .5f * v.len, 1.1f, 2.4f, 1.3f, Picture::Harbour, kGold);
        k.act(w, .5f * w.len, .95f, TowerAct::Safe, "Swing the founder aside", 16, .9f);
        k.act(k.wall(big, 2), k.x(big, 2, k.cu + 1.5f), .9f, TowerAct::Read, "Read the minutes nobody signed", 207, .9f);
        buffet(k.w, shifted(k.wall(big, 2), 0, .45f), k.x(big, 2, k.cu + 2.6f), k.x(big, 2, k.cu + 6.5f), .90f, .43f, K::Varnished, kWalnut * 1.8f, kMarble * .5f, 5);
        for (float u : { -3.4f, 3.4f }) pendant(k.w.h, k.w.h.at(k.cu + u, k.top - .03f, h.v0 + .44f * (h.v1 - h.v0)), .45f, .55f, Light::Tiers, 190);
        k.spots(big, 3.4f, 50);
    }
    int i = 0;
    for (int w = 0; w < 4; ++w)
        for (const Bay& c : beside(k, r, w, w & 1 ? 11.0f : 8.8f, a, b)) {
            const int kind = i++, way = across(w);
            if (kind == 0 || kind == 3) {                      // the corner: a room to wait in, and the man himself
                const Suite u = suite(k, r, c, l.rich, l.rich, kind ? "Vice chairman" : "The chairman", 7.2f, 20.0f, woodDoor(kind ? "VICE CHAIRMAN" : "THE CHAIRMAN"), woodDoor("PRIVATE", kind == 0));
                OfficeLook q; q.desk = Desk::Boss; q.rug = q.sofa = q.books = true; q.screen = false; q.what = kind ? "vice chairman" : "chairman"; q.from = 9.5f; q.to = 16; q.cloth = green; q.wood = kWalnut * 1.6f;
                if (u.inner.empty()) { privateOffice(k, u.outer, w, way, q); continue; }
                const Box3 e = k.box(u.outer);
                const Face d = k.at(midU(e) + .9f, e.v1 - 2.2f, kToBack);
                if (e.v1 - e.v0 > 4.4f && w == 0) {
                    const Face t = shifted(d, .6f, -.2f);
                    desk(k.w, t, 1.6f, Desk::Boss, true);
                    deskChair(k.w, shifted(t, 0, -1.40f), kLeather);
                    TowerSpot& p = k.spot(shifted(t, 0, -1.40f), 0, 0, FolkAct::SitType, TowerUse::Work, "secretary"); p.table = .76f;
                    k.act(t, 0, .7f, TowerAct::Knock, "Ask whether he is in", 21, .9f);
                }
                k.spots(u.outer, 2.2f, 65);
                for (int in : u.inner) {
                    privateOffice(k, in, w, way, q);
                    const Face g = k.wall(in, (way + 1) & 3);
                    terrestrial(k.w, shifted(g, 1.0f, .8f), 0, .34f);
                    if (!kind) k.act(k.wall(in, w), .7f, .8f, TowerAct::Telescope, "Look where the chairman looks", 3, .8f);
                }
            } else if (kind == 1) {
                const int o = slot(k, r, c, l.rich, "Private dining room");
                k.door(o, way, doorAt(k, r, c), woodDoor("DINING ROOM", false, 1.3f));
                const Box3 e = k.box(o);
                laid(k, k.at(midU(e), midV(e) - .3f, w & 1 ? kToRight : kToRight), std::min(3.2f, .5f * (e.v1 - e.v0) - 2.2f), .65f, 5, true, kLinen, Seat::Slat, kWalnut * 2.2f, "at the chairman's table");
                for (int side : { 1, 3 }) hang(k, o, way + side, 1.2f, 1.5f, 1.0f, side == 1 ? Picture::Hills : Picture::Fields, kGold);
                pendant(k.w.h, k.w.h.at(midU(e), k.top - .03f, midV(e)), .5f, .55f, Light::Tiers, 190);
                TowerSpot& p = k.spot(k.wall(o, way), k.x(o, way, w & 1 ? e.v1 - .9f : e.u1 - .9f), .6f, FolkAct::Tray, TowerUse::Work, "butler"); p.from = 11; p.to = 22;
            } else if (kind == 2) {
                RoomLook q = l.tiled; q.zone = TowerZone::Staff;
                const int o = slot(k, r, c, q, "Chairman's kitchen");
                k.door(o, way, doorAt(k, r, c), steelDoor("KITCHEN"));
                kitchen(k, o, way, 2);
            } else if (kind == 4 || kind == 7) {
                // Where he sleeps when the market does not.
                const Bay in = c;
                const int o = slot(k, r, in, l.rich, "The chairman's rest");
                k.door(o, way, doorAt(k, r, c), woodDoor("NO CALLS", true));
                const Face f = k.wall(o, (way + 1) & 3), g = k.wall(o, (way + 3) & 3);
                const Face d = shifted(f, .42f * f.len);
                bed(k.w, d, Bed::Hotel, green * 1.8f);
                TowerSpot& p = k.spot(d, .1f, 1.0f, FolkAct::SitDoze, TowerUse::Home, "chairman"); p.from = 13; p.to = 15; p.pos = d.at(1.25f, 0, 1.0f); p.act = FolkAct::Stand;
                k.act(d, -1.25f, 1.2f, TowerAct::Bed, "Lie down on the chairman's bed", 9, .9f);
                books(k.w.h, g, .4f * g.len, .4f * g.len + 3.0f, 0, 6, .36f, .036f, kWalnut * 1.6f);
                const Face t = k.wall(o, w);
                shrub(k.w, t.at(.5f, 0, .5f), 1.5f, .3f, kBronze, kLeafCol);
                bankette(k.w, t, 1.2f, t.len - .6f, green * 1.8f, .8f);
                if (!(w & 1)) {                                // and where he pretends to read
                    const float v = w ? k.box(o).v0 + 3.4f : k.box(o).v1 - 3.4f;
                    rug(k.w, midU(k.box(o)) - 2.4f, midU(k.box(o)) + 2.4f, v - 1.5f, v + 1.5f, k.y + .004f, green * 1.5f, kGold * .7f);
                    sofas(k, k.at(midU(k.box(o)), v, kToRight), kLeather * 1.5f, kWalnut * 1.6f);
                }
                k.spots(o, 2.8f, 60);
            } else if (kind == 5) {                            // the bank's own history, under glass
                const int o = slot(k, r, c, l.rich, "Museum of the bank");
                k.door(o, way, doorAt(k, r, c), woodDoor("MUSEUM"));
                const Box3 e = k.box(o);
                const int n = std::max(1, (int)((e.v1 - e.v0 - 3.2f) / 2.6f));
                for (int j = 0; j < n; ++j) for (float x : { .3f, .7f }) {
                    const Face t = k.at(lerpf(e.u0, e.u1, x), e.v0 + 2.6f + 2.6f * (float)j, kToFront);
                    NyPart& q = k.part(t);
                    crate(q.of(K::Varnished), t, -.7f, .7f, 0, .86f, -.38f, .38f, kWalnut * 1.7f, kNoFoot);
                    crate(q.of(K::Plaster), t, -.66f, .66f, .86f, .87f, -.34f, .34f, green * 1.8f, 0);
                    for (float u : { -.68f, .68f }) for (float d : { -.36f, .36f }) beam(q.of(K::GoldLeaf), t.at(u, .86f, d), t.at(u, 1.22f, d), .012f, kGold);
                    for (float d : { -.36f, .36f }) beam(q.of(K::GoldLeaf), t.at(-.68f, 1.22f, d), t.at(.68f, 1.22f, d), .012f, kGold);
                    if ((j + (x > .5f)) % 3 == 0) bullion(k, shifted(t, 0, 0, .87f), 3, 1);
                    else if ((j + (x > .5f)) % 3 == 1) { papers(q.of(K::Plaster), t, -.3f, .872f, 0, 4, 8); papers(q.of(K::Plaster), t, .3f, .872f, .05f, 3, 9); }
                    else lathe(q.of(K::Bronze), t.at(0, .87f, 0), { { .12f, 0 }, { .12f, .03f }, { .03f, .05f }, { .03f, .14f }, { .10f, .22f }, { .02f, .30f }, { 0, .30f } }, kBrass * 1.3f, 14);
                    k.solid(t, -.7f, .7f, 0, 1.24f, -.38f, .38f);
                    k.spot(t, .2f, .8f, FolkAct::Gaze, TowerUse::Gaze, "visitor", true);
                }
                k.act(k.at(lerpf(e.u0, e.u1, .3f), e.v0 + 2.6f, kToFront), 0, .85f, TowerAct::Read, "Read how the bank began", 208, 1.0f);
                for (int side : { 1, 3 }) if (!onGlass(k, o, side)) { const Face f = k.wall(o, side); for (int j = 0; j < 3; ++j) painting(k.w.h, f, f.len * (.25f + .25f * (float)j), 1.35f, .7f, .85f, Picture::Portrait, kGold); }
                k.spots(o, 2.4f, 75);
            } else {
                const Suite u = suite(k, r, c, l.rich, l.rich, "Director", 5.8f, 6.0f, woodDoor("DIRECTOR"), woodDoor("PRIVATE"));
                OfficeLook q; q.desk = Desk::Boss; q.rug = q.sofa = true; q.books = kind & 1; q.screen = false; q.what = "director"; q.from = 10; q.to = 16; q.cloth = green;
                if (u.inner.empty()) { privateOffice(k, u.outer, w, way, q); continue; }
                waitingRoom(k, u.outer, way, green * 2.2f, nullptr, true);
                for (int in : u.inner) privateOffice(k, in, w, way, q);
            }
        }
    const Inner in = innerRooms(k, r, l.rich, "Humidor", "Barber");
    if (in.left >= 0) {
        k.door(in.left, 3, k.cv, woodDoor("SMOKING ROOM"));
        const Box3 e = k.box(in.left);
        sofas(k, k.at(midU(e) + .4f, k.cv, kToRight), kLeather * 1.6f, kWalnut * 1.6f);
        stock(k.w.h, k.wall(in.left, 1), .5f, 6.0f, .3f, 5, .36f, .30f, Goods::Boxes, kWalnut * 1.5f);
        k.act(k.wall(in.left, 1), 3.2f, 1.0f, TowerAct::Vend, "Take one of the chairman's cigars", 8, 1.0f);
        k.spots(in.left, 2.6f, 55);
    }
    if (in.right >= 0) {
        k.door(in.right, 1, k.cv, woodDoor("BARBER"));
        const Face f = k.wall(in.right, 3);
        mirrorOn(k.w, f, 1.4f, 5.2f, .95f, 2.1f, kGold);
        buffet(k.w, shifted(f, 0, .38f), 1.4f, 5.2f, .86f, .36f, K::Varnished, kWalnut * 1.8f, kMarble * .7f, 4);
        for (float x : { 2.3f, 4.3f }) {
            const Face c = turnedBack(shifted(f, x, 1.55f));
            chair(k.part(c), c, Seat::Club, kLeather * 1.5f);
            k.spot(c, 0, 0, FolkAct::Sit, TowerUse::Wait, "in the barber's chair");
        }
        TowerSpot& p = k.spot(f, 2.4f, 2.25f, FolkAct::Barber, TowerUse::Work, "barber", true); p.from = 8; p.to = 14;
        shoeStand(k, k.wall(in.right, 0), 3.0f);
        k.spots(in.right, 2.4f, 70);
    }
    HallLook q; q.metal = kGold; q.pictures = true; q.notice = false;
    dressHalls(k, r, q);
}

} } } // namespace pm::nytower::corliss
