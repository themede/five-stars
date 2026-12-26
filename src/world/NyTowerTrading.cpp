// NyTowerTrading.cpp - Corliss Tower, a bank in glass: the cold lobby and every storey where
// something is dealt in. Shares in long rows along the street, bonds in short ones across it,
// money by night round square forts of screens, metals and grain shouted for in a pit.
#include "NyTowerTrading.h"
#include <cmath>
#include <cstdio>

namespace pm { namespace nytower {
using namespace nymesh;
using namespace towercore;

namespace corliss {
namespace {
// Paper nobody ever issued.
const char* const kPaperNames[] = { "CRLS", "HBGR", "QARR", "OSTW", "NWOL", "FERW", "BRSR", "GLDV", "TWOX", "UMBP", "PLMB", "VSTL", "KRZO", "OCNF", "MOTQ", "SBLM", "TRNL", "WICK", "DUNM", "HALP" };
constexpr int kPaperCount = (int)(sizeof kPaperNames / sizeof kPaperNames[0]);
const Vec3 kUpCol(.10f, .78f, .28f), kDownCol(.90f, .14f, .09f), kAmber(.95f, .58f, .12f), kScreenBlue(.20f, .48f, .90f);
const Vec3 kIce(.74f, .86f, 1.0f);
}

Looks looks(const Storey& k) {
    // Grey and white; the higher, the more wood and the fewer signs.
    Looks l;
    const Vec3 white(.60f, .61f, .61f);
    l.hall = look(white, Ground::Tiles, Vec3(.30f, .31f, .33f), Vec3(.26f, .27f, .29f), k.plan.zone);
    l.hall.f.grain = .8f; l.hall.ambient = .32f;
    l.lobby = look(Vec3(.34f, .36f, .39f), Ground::Tiles, Vec3(.20f, .21f, .23f), kSlate, k.plan.zone);
    l.lobby.f.dress.skin = K::Metal; l.lobby.f.grain = .7f;
    l.stair = look(kWhitewash * .85f, Ground::Plain, kConcrete, kConcrete); l.stair.f.dress.dadoCol = Vec3(.22f, .29f, .35f);
    l.tiled = look(Vec3(.52f, .56f, .58f), Ground::Tiles, kSlate * 1.8f, kSlate * 1.6f); l.tiled.f.grain = .35f; l.tiled.f.dress.dadoCol = kSlate * 2.0f;
    l.floor = look(white * .95f, Ground::Tiles, Vec3(.235f, .245f, .265f), Vec3(.22f, .23f, .25f));
    l.floor.f.grain = .6f; l.floor.ambient = .34f; l.floor.muffle = .55f; l.floor.frame = Vec3(.20f, .21f, .22f); l.floor.f.ceiling = Vec3(.50f, .51f, .52f);
    l.floor.blind = Blind::Roller; l.floor.cloth = Vec3(.42f, .44f, .46f);
    l.office = look(white, Ground::Carpet, Vec3(.12f, .15f, .20f), kNavy); l.office.blind = Blind::Venetian; l.office.cloth = Vec3(.50f, .51f, .52f); l.office.frame = l.floor.frame;
    l.soft = look(Vec3(.52f, .48f, .42f), Ground::Carpet, Vec3(.26f, .22f, .18f), kWalnut, TowerZone::Visitors);
    l.soft.blind = Blind::Drapes; l.soft.cloth = Vec3(.44f, .41f, .36f); l.soft.frame = l.floor.frame; l.soft.muffle = .85f;
    l.plain = look(Vec3(.50f, .51f, .50f), Ground::Plain, kConcrete * .9f, kConcrete); l.plain.frame = l.floor.frame; l.plain.blind = Blind::Roller; l.plain.cloth = Vec3(.40f, .41f, .42f);
    l.rich = look(kWalnut * 1.9f, Ground::Carpet, Vec3(.055f, .10f, .085f), kGold, TowerZone::Private);
    l.rich.f.dress.skin = K::Wood; l.rich.f.dress.crown = .16f; l.rich.f.dress.crownOut = .10f; l.rich.blind = Blind::Drapes; l.rich.cloth = Vec3(.07f, .13f, .11f); l.rich.frame = kBronze; l.rich.muffle = .85f;
    return l;
}
DoorSpec glassDoor(const char* label, bool locked) {
    DoorSpec d;
    d.look = TowerDoorLook::Glass; d.casing = Vec3(.22f, .23f, .25f); d.label = label; d.locked = locked; d.wide = 1.0f;
    return d;
}
DoorSpec steelDoor(const char* label, bool locked) {
    DoorSpec d;
    d.look = TowerDoorLook::Steel; d.casing = kSlate * 2.0f; d.label = label; d.locked = locked;
    return d;
}
DoorSpec woodDoor(const char* label, bool locked, float wide) {
    DoorSpec d;
    d.casing = kWalnut * 1.5f; d.label = label; d.locked = locked; d.wide = wide;
    return d;
}

// ------------------------------------------------------------------ storey ---
void join(Storey& k, int a, int wall, int b) {
    const Box3 p = k.box(a), q = k.box(b);
    const float lo = wall & 1 ? std::max(p.v0, q.v0) : std::max(p.u0, q.u0), hi = wall & 1 ? std::min(p.v1, q.v1) : std::min(p.u1, q.u1);
    k.opening(a, wall, lo, hi, 9.0f, Vec3());
}
Open openStorey(Storey& k, const RoomLook& l, const RoomLook& hall, const char* name) {
    Open o;
    o.front = k.room(k.U0, k.U1, k.V0, k.core0, l, name);
    o.left = k.room(k.U0, k.cu - kHalfU, k.core0, k.core1, l, name);
    o.right = k.room(k.cu + kHalfU, k.U1, k.core0, k.core1, l, name);
    o.hall = k.room(k.U0, k.U1, k.core1, k.core1 + kHall, hall, "Back corridor");
    for (int side : { o.left, o.right }) { join(k, side, 0, o.front); join(k, side, 2, o.hall); }
    o.r.ends = 1; o.r.u0 = k.U0; o.r.u1 = k.U1; o.r.v0 = k.core0 - kHall; o.r.v1 = k.core1 + kHall;
    o.r.front = o.front; o.r.back = o.hall;
    return o;
}
std::vector<Bay> beside(Storey& k, const Ring& r, int wall, float want, float a, float b) {
    if (wall) return row(k, r, wall, want);
    // As in row(): a corner room reaches round the end of the corridor, or it would have no door.
    std::vector<Bay> all;
    auto add = [&](float each, float from, float to) { for (const Bay& c : k.bays(0, each, from, to)) all.push_back(c); };
    const float left = k.pier(0, r.u0 + 2.2f), right = k.pier(0, r.u1 - 2.2f);
    if (a - left < 3.6f) add(1e6f, -1e9f, a); else { add(1e6f, -1e9f, left); add(want, left, a); }
    if (right - b < 3.6f) add(1e6f, b, 1e9f); else { add(want, b, right); add(1e6f, right, 1e9f); }
    return all;
}
void hang(Storey& k, int room, int wall, float y, float wide, float high, Picture p, const Vec3& frame) {
    if (onGlass(k, room, wall)) return;
    const Face f = k.wall(room, wall & 3);
    painting(k.w.h, f, .5f * f.len, y, wide, high, p, frame);
}
void dressOpen(Storey& k, const Open& o) {
    const Face f = k.wall(o.front, 2), b = k.wall(o.hall, 0);
    alarmPoint(k, f, k.x(o.front, 2, k.cu + 4.4f));
    alarmPoint(k, b, k.x(o.hall, 0, k.cu - 5.2f));
    waterCooler(k, f, k.x(o.front, 2, k.cu - 5.3f));
    auto exit = [&](const Face& w, float x) {
        NyPart& q = k.part(shifted(w, x));
        bar(q.of(K::Metal), w, x - .24f, x + .24f, 2.36f, 2.54f, 0, .06f, kPaper, 0);
        letters(q.glow, w, x, 2.40f, .10f, "EXIT", .066f, kNeonGreen * .6f);
    };
    exit(f, k.x(o.front, 2, k.cu + .5f * (kStairA0 + kStairA1)));
    exit(b, k.x(o.hall, 0, k.cu + .5f * (kStairB0 + kStairB1)));
    const Box3 h = k.box(o.hall);
    lightLines(k, o.hall, 2.0f, 75, kIce);
    k.spot(k.at(lerpf(h.u0, h.u1, .22f), .5f * (h.v0 + h.v1), kToRight), 0, 0, FolkAct::Sweep, TowerUse::Clean, "cleaner");
    k.spot(k.at(lerpf(h.u0, h.u1, .8f), .5f * (h.v0 + h.v1), kToLeft), 0, 0, FolkAct::Stand, TowerUse::Patrol, "night guard");
    k.spot(k.at(k.cu + 6.8f, k.core0 - .9f, kToFront), 0, 0, FolkAct::Sweep, TowerUse::Clean, "cleaner");
    k.spot(k.at(k.cu - 9.6f, k.core0 - .9f, kToFront), 0, 0, FolkAct::Stand, TowerUse::Patrol, "night guard");
}
void glassFront(Storey& k, const Ring& r, const Bay& b, int room, const char* label, float where, bool locked) {
    const int way = across(b.wall);
    const float at = doorAt(k, r, b, where);
    float lo = b.a, hi = b.b;
    if (b.wall & 1) { lo = std::max(lo, r.v0); hi = std::min(hi, r.v1); } else { lo = std::max(lo, r.u0); hi = std::min(hi, r.u1); }
    const DoorSpec d = glassDoor(label, locked);
    k.door(room, way, at, d);
    for (int side = 0; side < 2; ++side) {
        const float a = side ? at + .72f : lo + .25f, e = side ? hi - .25f : at - .72f;
        if (e - a > .6f) k.pane(room, way, a, e, .25f, 2.45f, d.casing, std::max(1, (int)std::lround((e - a) / 1.25f)));
    }
}

// ------------------------------------------------------------ light, glass ---
void lightLines(Storey& k, int room, float step, float power, const Vec3& col, bool alongU) {
    const Box3 b = k.box(room);
    const float du = b.u1 - b.u0, dv = b.v1 - b.v0, wide = alongU ? dv : du, len = alongU ? du : dv;
    const int n = std::max(1, (int)std::lround(wide / step)), m = std::max(1, (int)std::lround(len / 5.2f));
    const int every = std::max(1, (int)std::lround(5.6f / step));
    for (int i = 0; i < n; ++i) for (int j = 0; j < m; ++j) {
        const float s = wide * ((float)i + .5f) / (float)n, a = len * (float)j / (float)m + .22f, e = len * (float)(j + 1) / (float)m - .22f, c = .5f * (a + e);
        const float u = alongU ? b.u0 + c : b.u0 + s, v = alongU ? b.v0 + s : b.v0 + c, hu = alongU ? .5f * (e - a) : .05f, hv = alongU ? .05f : .5f * (e - a);
        NyPart& q = k.w.h.thing(u, v);
        flat(k.w.h, q.of(K::Metal), u - hu - .035f, u + hu + .035f, v - hv - .035f, v + hv + .035f, b.y1 - .006f, false, kSlate * 1.5f);
        flat(k.w.h, q.glow, u - hu, u + hu, v - hv, v + hv, b.y1 - .012f, false, col * .85f);
        if (i % every == every / 2 || n <= every / 2) k.lamp(u, b.y1 - k.y - .35f, v, power, clampf(8.0f + power * .045f, 9.0f, 18.0f), col);
    }
}
void glassScreen(Storey& k, const Face& f, float x0, float x1, float high, const Vec3& metal) {
    const int n = std::max(1, (int)std::lround((x1 - x0) / 1.25f));
    NyPart& q = k.part(shifted(f, .5f * (x0 + x1)));
    Mesh& m = q.of(K::Metal);
    for (int i = 0; i <= n; ++i) { const float x = lerpf(x0 + .02f, x1 - .02f, (float)i / (float)n); crate(m, f, x - .02f, x + .02f, 0, high, -.02f, .02f, metal, kNoFoot); }
    crate(m, f, x0, x1, 0, .08f, -.03f, .03f, metal, kNoFoot);
    crate(m, f, x0, x1, high - .05f, high, -.03f, .03f, metal, 0);
    crate(q.of(K::Paper), f, x0 + .04f, x1 - .04f, 1.38f, 1.42f, -.004f, .004f, kPaper, 0);          // so that nobody walks into it
    k.solid(f, x0, x1, 0, high, -.035f, .035f, Surface::Glass);
}
void glassPod(Storey& k, const Face& f, float hx, float hz, const Vec3& metal) {
    glassScreen(k, shifted(f, 0, hz), -hx, hx, 2.35f, metal);
    glassScreen(k, shifted(f, 0, -hz), -hx, hx - 1.15f, 2.35f, metal);
    for (float e : { -1.0f, 1.0f }) {
        const Face s{ f.at(e * hx, 0, 0), f.n * -e, f.r * e, 0 };
        glassScreen(k, s, -hz, hz, 2.35f, metal);
    }
    crate(k.part(f).of(K::Metal), f, -hx, hx, 2.32f, 2.36f, -hz - .03f, -hz + .03f, metal, 0);
}

// What a dealer looks at. Everything is a flat piece of light on a black box.
void quote(Storey& k, const Face& f, float cx, float y, float wide, float high, float d, int kind) {
    NyPart& q = k.part(f);
    Mesh& g = q.glow;
    crate(q.of(K::Enamel), f, cx - .5f * wide, cx + .5f * wide, y, y + high, d - .045f, d, kBlack, 0);
    const float x0 = cx - .5f * wide + .014f, w = wide - .028f, y0 = y + .014f, h = high - .028f, e = d + .004f;
    auto part = [&](float a, float b, float lo, float hi, const Vec3& c, float up) { panel(g, f, x0 + w * a, x0 + w * b, y0 + h * lo, y0 + h * hi, e + up, c); };
    Dice& r = k.g;
    part(0, 1, 0, 1, kind == 3 ? Vec3(.02f, .03f, .08f) : Vec3(.012f, .018f, .022f), 0);
    switch (kind) {
    case 0:                                                    // prices: a name, a bid, how it moves
        part(0, 1, .90f, 1, kScreenBlue * .4f, .002f);
        for (int i = 0; i < 7; ++i) {
            const float v = .78f - .12f * (float)i;
            const Vec3 c = r.chance(.55f) ? kUpCol : kDownCol;
            part(.05f, r.in(.20f, .32f), v, v + .055f, kAmber * .8f, .003f);
            part(.42f, r.in(.55f, .64f), v, v + .055f, c * .8f, .003f);
            if (r.chance(.7f)) part(.72f, r.in(.80f, .95f), v, v + .055f, c * .55f, .003f);
        }
        break;
    case 1: {                                                  // candles
        float at = .5f;
        for (int i = 0; i < 12; ++i) {
            const float to = clampf(at + r.in(-.16f, .17f), .12f, .88f), a = .04f + .078f * (float)i, lo = std::min(at, to), hi = std::max(at, to) + .02f;
            const Vec3 c = to > at ? kUpCol : kDownCol;
            part(a, a + .052f, lo, hi, c * .8f, .003f);
            part(a + .020f, a + .032f, std::max(.03f, lo - .07f), std::min(.97f, hi + .07f), c * .6f, .002f);
            at = to;
        }
        break;
    }
    case 2: {                                                  // one long line
        float at = r.in(.3f, .6f);
        for (int i = 1; i < 4; ++i) part(0, 1, .25f * (float)i, .25f * (float)i + .008f, Vec3(.10f, .12f, .14f), .001f);
        for (int i = 0; i < 15; ++i) {
            const float to = clampf(at + r.in(-.13f, .14f), .08f, .92f), a = .02f + .064f * (float)i;
            const Vec3 p = f.at(x0 + w * (a + .032f), y0 + h * .5f * (at + to), e + .003f), u = f.r * (w * .032f) + kUp * (.5f * h * (to - at));
            facing(g, f.n, p - u - kUp * .004f, p + u - kUp * .004f, p + u + kUp * .004f, p - u + kUp * .004f, kAmber);
            at = to;
        }
        break;
    }
    case 3:                                                    // messages
        for (int i = 0; i < 8; ++i) part(.05f, r.in(.35f, .95f), .86f - .11f * (float)i, .90f - .11f * (float)i, i == 0 ? kAmber : Vec3(.40f, .46f, .55f), .003f);
        break;
    case 4:                                                    // who wants how much at what price
        for (int i = 0; i < 6; ++i) {
            const float v = .84f - .15f * (float)i;
            part(.5f - r.in(.08f, .46f), .49f, v, v + .10f, kScreenBlue * .7f, .003f);
            part(.51f, .5f + r.in(.08f, .46f), v, v + .10f, kDownCol * .7f, .003f);
        }
        break;
    default:                                                   // the whole market in squares
        for (int i = 0; i < 5; ++i) for (int j = 0; j < 4; ++j)
            part(.02f + .195f * (float)i, .20f + .195f * (float)i, .03f + .24f * (float)j, .25f + .24f * (float)j, (r.chance(.6f) ? kUpCol : kDownCol) * r.in(.25f, .8f), .003f);
    }
}
void videoWall(Storey& k, const Face& f, float cx, float y, int cols, int rows, float wide) {
    const float high = .60f * wide;
    for (int c = 0; c < cols; ++c) for (int r = 0; r < rows; ++r) {
        const float x = cx + (wide + .015f) * ((float)c - .5f * (float)(cols - 1));
        quote(k, shifted(f, x), 0, y + (high + .015f) * (float)r, wide, high, .10f, (c * 2 + r * 3 + k.n) % 6);
    }
}
void ticker(Storey& k, const Face& f, float x0, float x1, float y, uint32_t seed) {
    Dice g(seed);
    for (float a = x0; a < x1 - .05f; a += 6.0f) {
        const float b = std::min(a + 6.0f, x1);
        bar(k.part(shifted(f, .5f * (a + b))).of(K::Enamel), f, a, b, y, y + .24f, 0, .06f, kBlack, kNoEnds);
    }
    for (float x = x0 + .12f;;) {
        const char* s = kPaperNames[g.n(kPaperCount)];
        char num[12];
        std::snprintf(num, sizeof num, "%d %02d", 8 + g.n(190), g.n(4) * 25);
        const float a = textWidth(s, .12f) + .07f, w = a + textWidth(num, .12f) + .16f;
        if (x + w > x1 - .06f) break;
        const bool up = g.chance(.55f);
        const Vec3 c = (up ? kUpCol : kDownCol) * .9f;
        NyPart& q = k.part(shifted(f, x));
        print(q.glow, f, x, y + .06f, .12f, s, .064f, kAmber * .9f);
        print(q.glow, f, x + a, y + .06f, .12f, num, .064f, c);
        const float t = x + w - .10f, lo = y + .07f, hi = y + .17f;
        tri(q.glow, f.n, f.at(t, up ? lo : hi, .064f), f.at(t + .10f, up ? lo : hi, .064f), f.at(t + .05f, up ? hi : lo, .064f), c);
        x += w + .16f;
    }
}
void hungBoard(Storey& k, const Face& f, float wide, int rows) {
    NyPart& q = k.part(f);
    const float top = k.top - f.o.y - .16f, foot = top - .17f * (float)rows - .08f, a = .5f * wide;
    crate(q.of(K::Enamel), f, -a, a, foot, top, -.07f, .07f, kBlack, 0);
    for (float x : { -.7f * a, .7f * a }) rod(q.of(K::Brushed), f.at(x, top, 0), f.at(x, top + .16f, 0), .015f, .015f, kSteel, 6);
    const int cols = std::max(1, (int)(wide / 1.02f));
    for (const Face& h : { f, turnedBack(f) })
        for (int r = 0; r < rows; ++r) for (int c = 0; c < cols; ++c) {
            const float x = -a + .06f + (wide - .06f) * (float)c / (float)cols, y = top - .15f - .17f * (float)r;
            char num[12];
            std::snprintf(num, sizeof num, "%d", 100 + k.g.n(8900));
            print(q.glow, h, x, y, .10f, kPaperNames[(r * cols + c + k.n) % kPaperCount], .075f, kAmber * .8f);
            print(q.glow, h, x + .44f, y, .10f, num, .075f, k.g.chance(.55f) ? kUpCol * .9f : kDownCol);
        }
}
void cityClocks(Storey& k, const Face& f, float cx, int n) {
    static const char* const city[] = { "NEW YORK", "LONDON", "ZURICH", "TOKYO", "SYDNEY" };
    for (int i = 0; i < n; ++i) {
        const float x = cx + .78f * ((float)i - .5f * (float)(n - 1));
        clockOn(k.w, f, x, 2.02f, .19f);
        written(k.part(shifted(f, x)).of(K::Metal), f, x, 1.66f, .058f, .66f, city[i % 5], .012f, kSlate);
    }
}

// ------------------------------------------------------------------- desks ---
void tradeBench(Storey& k, const Face& f, int seats, const Dealing& l) {
    Dice& g = k.g;
    const float half = .5f * l.seat * (float)seats, deep = .88f, sw = std::min(.45f, (l.seat - .12f) / (float)l.across);
    crate(k.part(f).of(K::Metal), f, -half, half, .05f, .72f, -.06f, .06f, l.body, kNoFoot);
    for (int side = 0; side < (l.both ? 2 : 1); ++side) {
        const Face h = side ? turnedBack(f) : f;
        for (int i = 0; i < seats; ++i) {
            const float x = -half + l.seat * ((float)i + .5f), e = .5f * l.seat;
            const Face s = shifted(h, x);
            NyPart& q = k.part(s);
            Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
            crate(q.of(K::Wood), s, -e + .005f, e - .005f, .72f, .755f, .06f, deep, l.top, 0);
            crate(m, s, -e, -e + .03f, 0, .72f, .10f, deep - .08f, l.body, kNoFoot);
            if (i == seats - 1) crate(m, s, e - .03f, e, 0, .72f, .10f, deep - .08f, l.body, kNoFoot);
            // The computer under it, screens on two masts over it.
            crate(m, s, e - .30f, e - .10f, .02f, .46f, .18f, .62f, kBlack * 1.5f, 0);
            for (float o : { -.5f, .5f }) beam(m, s.at(o * sw, .755f, .10f), s.at(o * sw, .80f + .31f * (float)l.tiers, .10f), .014f, kSteel * .7f);
            for (int t = 0; t < l.tiers; ++t) for (int c = 0; c < l.across; ++c) {
                if (t && g.chance(.12f)) continue;
                quote(k, s, sw * ((float)c - .5f * (float)(l.across - 1)), .83f + .305f * (float)t, sw - .015f, .285f, .19f, g.n(5));
            }
            crate(p, s, -.23f, .23f, .757f, .778f, .56f, .72f, kSlate * 1.6f, 0);
            // The board of lines with its two receivers.
            const float tx = (i & 1 ? 1.0f : -1.0f) * (e - .22f);
            block(p, s.at(tx, .80f, .46f), s.r * .13f, kUp * .03f - s.n * .012f, s.n * .11f + kUp * .02f, kBlack * 1.3f);
            for (int b = 0; b < 4; ++b) panel(q.glow, { s.at(tx, .838f, .42f), s.r, kUp, 0 }, -.09f + .05f * (float)b, -.06f + .05f * (float)b, 0, .012f, 0, g.chance(.4f) ? kDownCol : kUpCol * .5f);
            for (float o : { -.17f, .17f }) if (g.chance(.8f)) rod(p, s.at(tx + o * .6f, .80f, .58f), s.at(tx + o * .6f, .80f, .74f), .02f, .02f, kBlack, 5);
            if (g.chance(.45f)) mugAt(p, s.at(-tx * .8f, .756f, .60f), g.chance(.5f) ? kPaper : kRed);
            if (g.chance(.5f)) papers(p, s, -tx * .55f, .757f, .74f, 3, (uint32_t)(i * 13 + side * 7 + k.n + 1));
            const float turn = g.in(-.10f, .10f);
            const Face seat = shifted(s, turn, deep + .42f);
            deskChair(k.w, turnedBack(seat), l.chair);
            if (g.chance(.22f)) block(p, seat.at(0, .80f, .28f), s.r * .24f, kUp * .20f, s.n * .02f, g.chance(.5f) ? kNavy * 2 : kSlate * 1.4f);       // a jacket over its back
            const FolkAct what = g.chance(.68f) ? FolkAct::SitType : g.chance(.5f) ? FolkAct::SitPhone : FolkAct::SitTalk;
            TowerSpot& o = k.spot(s, turn, deep + .42f, what, TowerUse::Work, l.what, true);
            o.table = .755f; o.tableAt = .40f; o.seat = .48f;
            o.from = l.from + .25f * (float)g.n(4); o.to = l.to + .5f * (float)g.n(4);
            if (l.night && (i + side) % 2 == 0) { o.from = 19.0f; o.to = 5.0f; }
            if ((i + side * 3) % l.every == l.every / 2) k.act(s, 0, deep + .42f, TowerAct::Trade, "Sit down at a dealer's desk", l.id, .8f);
        }
    }
    const float back = l.both ? -deep : -.06f;
    k.solid(f, -half, half, 0, .755f, back, deep, Surface::Wood);
    k.solid(f, -half, half, .755f, .82f + .30f * (float)l.tiers, l.both ? -.20f : -.06f, .20f, Surface::Metal);
}
void coffeeBar(Storey& k, const Face& f, float wide, const Vec3& body) {
    const float a = .5f * wide;
    buffet(k.w, f, -a, a, 1.02f, .62f, K::Wood, body, kSlate * 1.6f, std::max(2, (int)(wide / .7f)));
    coffeePot(k, f, -.6f * a, 1.02f, -.30f);
    coffeePot(k, f, .05f * a, 1.02f, -.30f);
    NyPart& q = k.part(f);
    crate(q.of(K::Brushed), f, .45f * a, a - .1f, 1.02f, 1.05f, -.45f, -.12f, kSteel, 0);
    for (int i = 0; i < 5; ++i) lathe(q.of(K::Plaster), f.at(lerpf(.5f * a, a - .18f, (float)i / 4.0f), 1.05f, -.30f + .06f * (float)(i % 2)), { { .05f, 0 }, { .06f, .02f }, { .03f, .05f }, { 0, .05f } }, Vec3(.50f, .32f, .12f), 7);
    k.act(f, -.5f * a, .62f, TowerAct::Coffee, "Pour a coffee", 1, .8f);
    k.spot(f, -.15f * a, .60f, FolkAct::Counter, TowerUse::Coffee, "fetching coffee", true).table = 1.02f;
    k.spot(f, .6f * a, .75f, FolkAct::Cup, TowerUse::Coffee, "on a break");
}
void sofas(Storey& k, const Face& f, const Vec3& cloth, const Vec3& wood) {
    for (float s : { -1.0f, 1.0f }) {
        const Face h{ f.at(0, 0, s * 1.30f), f.r * -s, f.n * -s, 0 };
        sofa(k.w, h, 1.9f, cloth);
        k.spot(h, -.42f, .10f, s < 0 ? FolkAct::SitTalk : FolkAct::SitPaper, TowerUse::Chat, "on a sofa");
        k.spot(h, .42f, .10f, FolkAct::SitCrossed, TowerUse::Chat, "on a sofa");
    }
    const Vec3 p = k.t.inPlan(f.o);
    const bool alongU = std::fabs(dot(f.r, k.t.plan.r)) > .7f;
    lowTable(k, p.x, p.z, alongU ? .55f : .28f, alongU ? .28f : .55f, wood);
}
void meetingPod(Storey& k, const Face& f, const Vec3& metal, const Vec3& chairs) {
    glassPod(k, f, 1.95f, 1.75f, metal);
    roundTable(k.part(f), f.o, .55f, kPaper, false);
    k.solid(f, -.42f, .42f, 0, .75f, -.42f, .42f);
    spotsAround(k, f, .48f, .48f, 1, true, Seat::Shell, chairs, FolkAct::SitTalk, TowerUse::Meet, "at the meeting");
    quote(k, shifted(f, -.9f, 1.60f), 0, 1.15f, .95f, .58f, 0, 3);
    const Face back = turnedBack(shifted(f, .7f, 1.68f));
    quote(k, back, 0, 1.15f, .95f, .58f, .05f, k.g.n(3));
}
void lectern(Storey& k, const Face& f, const Vec3& wood) {
    NyPart& q = k.part(f);
    crate(q.of(K::Wood), f, -.28f, .28f, 0, 1.02f, -.22f, .16f, wood, kNoFoot);
    block(q.of(K::Wood), f.at(0, 1.08f, -.02f), f.r * .33f, f.n * .24f + kUp * .07f, kUp * .015f - f.n * .004f, wood * 1.2f);
    k.solid(f, -.28f, .28f, 0, 1.1f, -.22f, .2f);
}
void planterBox(Storey& k, const Face& f, float hx, float hz, float high, const Vec3& pot) {
    NyPart& q = k.part(f);
    crate(q.of(K::Stone), f, -hx, hx, 0, high, -hz, hz, pot, kNoFoot);
    crate(q.of(K::Plaster), f, -hx + .06f, hx - .06f, high, high + .01f, -hz + .06f, hz - .06f, Vec3(.06f, .04f, .025f), 0);
    const int n = std::max(1, (int)(hx / .32f));
    for (int i = 0; i < n; ++i) {
        const float x = hx * (2 * ((float)i + .5f) / (float)n - 1), r = k.g.in(.22f, .34f);
        blob(q.of(K::Plaster), f.at(x, high + r * .9f, k.g.in(-.2f, .2f) * hz), f.r * r, kUp * (r * 1.25f), f.n * std::min(r, hz * 1.1f), Vec3(.07f, .19f, .06f) * k.g.in(.7f, 1.3f), 5, 7);
    }
    k.solid(f, -hx, hx, 0, high + .3f, -hz, hz, Surface::Stone);
}

// ------------------------------------------------------- the dealing floors ---
namespace {
constexpr float kRowPitch = 3.85f, kBeforeFirst = 2.35f, kBehindLast = 3.55f;     // from the windows to the first row, from the last one to the core

// Whoever answers for the floor sits on a step behind glass and sees all of it.
void headDealer(Storey& k, const Face& f0, const char* what) {
    const Vec3 metal = kSteel * .5f;
    NyPart& q = k.part(f0);
    crate(q.of(K::Wood), f0, -2.15f, 2.15f, 0, .16f, -1.75f, 1.75f, kSlate * 1.7f, kNoFoot);
    crate(q.glow, f0, -2.16f, 2.16f, .05f, .08f, -1.76f, 1.76f, kScreenBlue * .5f, kNoTop | kNoFoot);
    k.solid(f0, -2.15f, 2.15f, 0, .16f, -1.75f, 1.75f, Surface::Wood);
    const Face f = shifted(f0, 0, 0, .16f);
    glassPod(k, f, 2.0f, 1.65f, metal);
    const Face d = shifted(f, -.25f, 1.05f);
    desk(k.w, d, 1.9f, Desk::Boss, false);
    const Face back = turnedBack(shifted(d, 0, -.30f));
    for (int i = 0; i < 3; ++i) quote(k, back, -.52f + .52f * (float)i, .84f, .50f, .32f, .02f, i * 2);
    const Face seat = shifted(d, 0, -1.40f);
    deskChair(k.w, seat, kLeather);
    TowerSpot& s = k.spot(seat, 0, 0, FolkAct::SitRead, TowerUse::Work, what);
    s.table = .76f; s.tableAt = .42f; s.seat = .48f; s.from = 6.5f; s.to = 18;
    k.act(turnedBack(d), .55f, 1.45f, TowerAct::Knock, "Ask the head dealer for a desk", 20, .9f);
}
// One tile of the raised floor up, and what lies under all of them.
void openTile(Storey& k, float u, float v) {
    const Face f = k.at(u, v, kToFront);
    NyPart& q = k.part(f);
    flat(k.w.h, q.of(K::Moulded), u - .30f, u + .30f, v - .30f, v + .30f, k.y + .004f, true, kBlack);
    for (int i = 0; i < 6; ++i) rod(q.of(K::Moulded), f.at(-.30f, .018f, -.24f + .09f * (float)i), f.at(.30f, .018f, -.20f + .08f * (float)i), .012f, .012f, i % 3 == 0 ? kNavy * 3 : i % 3 == 1 ? kAmber * .5f : kSlate * 2, 5);
    block(q.of(K::Metal), f.at(.52f, .29f, .06f), f.n * .30f, kUp * .28f + f.r * .10f, f.r * .018f - kUp * .006f, Vec3(.30f, .31f, .33f));
    k.solid(f, -.32f, .66f, 0, .58f, -.32f, .36f, Surface::Metal);
    k.spot(f, -.75f, .10f, FolkAct::Kneel, TowerUse::Patrol, "engineer");
}
// Rows of dealers from u0 to u1. One stretch of one row may be left free: its middle comes back.
struct Rows { int rows, blocks, seats; float bu, bv; };
Rows dealRows(Storey& k, float u0, float u1, float v0, float v1, int blocks, int freeRow, int freeBlock, const Dealing& l) {
    Rows r{};
    r.rows = std::max(1, 1 + (int)((v1 - v0) / kRowPitch)); r.blocks = blocks;
    const float aisle = 1.55f, wide = u1 - u0;
    r.seats = std::max(1, (int)(((wide + aisle) / (float)blocks - aisle) / l.seat));
    const float len = l.seat * (float)r.seats, gap = blocks > 1 ? (wide - len * (float)blocks) / (float)(blocks - 1) : 0;
    for (int i = 0; i < r.rows; ++i) for (int b = 0; b < blocks; ++b) {
        const float u = blocks > 1 ? u0 + .5f * len + (len + gap) * (float)b : .5f * (u0 + u1), v = r.rows > 1 ? lerpf(v0, v1, (float)i / (float)(r.rows - 1)) : .5f * (v0 + v1);
        if (i == freeRow && b == freeBlock) { r.bu = u; r.bv = v; continue; }
        tradeBench(k, k.at(u, v, kToFront), r.seats, l);
    }
    return r;
}
// Behind the core: the chiefs, who may shut a door, and the rooms the floor cannot do without.
void behindTheFloor(Storey& k, const Looks& l, const Open& o, int first) {
    int i = first;
    for (const Bay& b : k.bays(2, 10.0f)) {
        const int kind = i++ % 6;
        if (kind == 0 || kind == 3) {
            const Suite s = suite(k, o.r, b, l.office, l.office, kind ? "Sales" : "Risk", 5.2f, 5.0f, glassDoor(kind ? "SALES" : "RISK"), glassDoor("DIRECTOR"));
            const Box3 e = k.box(s.outer);
            DeskField q; q.what = kind ? "salesman" : "clerk"; q.from = 7.5f; q.to = 18; q.most = 16;
            deskField(k, e.u0 + .7f, e.u1 - .7f, e.v0 + 1.9f, e.v1 - 1.1f, kToFront, q);
            lightLines(k, s.outer, 3.0f, 95, kIce);
            for (int in : s.inner) { OfficeLook p; p.desk = Desk::Boss; p.what = "director"; p.from = 7.5f; p.to = 18.5f; p.rug = true; p.books = kind == 3; privateOffice(k, in, 2, 0, p); }
        } else if (kind == 1) {
            const int room = slot(k, o.r, b, l.office, "Morning meeting");
            glassFront(k, o.r, b, room, "MORNING MEETING");
            const Face w = k.wall(room, 2);
            lectern(k, shifted(w, .5f * w.len, 1.3f), kSlate * 2.5f);
            k.spot(w, .5f * w.len, .75f, FolkAct::Talk, TowerUse::Meet, "at the board");
            k.act(w, .5f * w.len + 1.1f, 1.2f, TowerAct::Read, "Read what the house thinks today", 210 + k.n, 1.0f);
            const Box3 e = k.box(room);
            for (int row_ = 0; row_ < 5; ++row_) for (int c = 0; c < (int)((e.u1 - e.u0 - 2.4f) / .72f); ++c) {
                const float v = e.v1 - 4.0f - 1.35f * (float)row_;
                if (v < e.v0 + 2.2f) break;
                const Face s = k.at(e.u0 + 1.5f + .72f * (float)c, v, kToBack);
                chair(k.part(s), s, Seat::Shell, kNavy * 2);
                TowerSpot& p = k.spot(s, 0, 0, FolkAct::SitTalk, TowerUse::Meet, "at the morning meeting");
                p.group = 700 + room;
            }
            videoWall(k, k.wall(room, 1), .5f * k.wall(room, 1).len, 1.15f, 3, 2, .85f);
            lightLines(k, room, 3.0f, 95, kIce);
        } else if (kind == 2) {
            const int room = slot(k, o.r, b, l.soft, "Quiet room");
            k.door(room, 0, doorAt(k, o.r, b), woodDoor("QUIET ROOM"));
            const Box3 e = k.box(room);
            const float c = .5f * (e.u0 + e.u1);
            sofas(k, k.at(c, e.v1 - 3.4f, kToFront), Vec3(.16f, .24f, .26f), kOak);
            sofas(k, k.at(c, e.v0 + 4.4f, kToFront), Vec3(.34f, .16f, .10f), kOak);
            if (e.v1 - e.v0 > 13) planterBox(k, k.at(c, .5f * (e.v0 + e.v1), kToFront), 1.6f, .30f, .45f, kSlate * 2);
            for (int w : { 1, 3 }) hang(k, room, w, 1.2f, 1.7f, 1.0f, w == 1 ? Picture::Fields : Picture::Hills, kSlate);
            k.spots(room, 2.4f, 60);
        } else if (kind == 4) {
            const int room = slot(k, o.r, b, l.plain, "Dealer boards");
            k.door(room, 0, doorAt(k, o.r, b), steelDoor("DEALER BOARDS", true));
            const Box3 e = k.box(room);
            racks(k, e.u0 + .8f, e.u1 - .8f, e.v0 + 1.9f, e.v1 - 1.1f, false, 0);
            k.act(k.wall(room, 0), k.x(room, 0, e.u1 - 1.2f), .9f, TowerAct::Breaker, "Pull the plug on the lines", 3, .8f);
            k.troughs(room, 3.2f, 60);
        } else {
            const int room = slot(k, o.r, b, l.floor, "Canteen");
            glassFront(k, o.r, b, room, "CANTEEN");
            canteen(k, room, 0, false);
            coffeeBar(k, shifted(k.wall(room, 3), 6.0f, 1.55f), 2.4f, Vec3(.40f, .42f, .44f));
        }
    }
}
void floorLights(Storey& k, const Open& o, float power, const Vec3& col) {
    lightLines(k, o.front, 3.4f, power, col);
    for (int side : { o.left, o.right }) lightLines(k, side, 3.5f, power * .85f, col);
}
void tickers(Storey& k, const Open& o) {
    const Face s = k.wall(o.front, 1), t = k.wall(o.front, 3), c = k.wall(o.front, 2);
    ticker(k, s, .05f, s.len - .05f, 2.74f, 31u + (uint32_t)k.n);
    ticker(k, t, .05f, t.len - .05f, 2.74f, 53u + (uint32_t)k.n);
    ticker(k, c, k.x(o.front, 2, k.cu - kHalfU), k.x(o.front, 2, k.cu + kHalfU), 2.74f, 71u + (uint32_t)k.n);
}
// The wall of a core's end, seven metres of it: the market as a whole.
void marketWall(Storey& k, int room, int wall) {
    const Face f = k.wall(room, wall);
    videoWall(k, f, .5f * f.len, .95f, 5, 3, .92f);
    k.spot(f, .5f * f.len, 1.6f, FolkAct::OnHips, TowerUse::Gaze, "dealer", true);
    k.act(f, .5f * f.len - .9f, 1.5f, TowerAct::Read, "See how the market stands", 209, 1.2f);
}
void brokersLounge(Storey& k, int room, bool right) {
    const Box3 b = k.box(room);
    const float mid = .5f * (b.v0 + b.v1), out = right ? -1.0f : 1.0f, edge = right ? b.u1 : b.u0;
    sofas(k, k.at(edge + out * 2.4f, mid, kToRight), Vec3(.30f, .05f, .04f), kWalnut);
    if (b.u1 - b.u0 > 11) coffeeBar(k, k.at(edge + out * 7.2f, mid, right ? kToLeft : kToRight), 3.4f, Vec3(.30f, .32f, .35f));
    if (b.u1 - b.u0 > 15) { const Face t = k.at(edge + out * 11.0f, mid, kToFront); roundTable(k.part(t), t.o, .5f, kPaper, false); k.solid(t, -.4f, .4f, 0, .75f, -.4f, .4f); spotsAround(k, t, .45f, .45f, 1, true, Seat::Shell, kRed, FolkAct::SitDrink, TowerUse::Coffee, "on a break"); }
}

void sharesFloor(Storey& k, const Looks& l) {
    const Open o = openStorey(k, l.floor, l.hall, "Shares floor");
    k.core(washrooms(k, l.tiled, l.lobby, l.stair));
    const Box3 h = k.box(o.front);
    Dealing d; d.id = 0;
    const int blocks = h.u1 - h.u0 > 55 ? 5 : 4;
    const int freeBlock = k.n % 2 ? blocks / 2 : 1;
    const Rows r = dealRows(k, h.u0 + 1.5f, h.u1 - 1.5f, h.v0 + kBeforeFirst, h.v1 - kBehindLast, blocks, 1, freeBlock, d);
    headDealer(k, k.at(r.bu, r.bv, kToFront), "head dealer");
    for (int i = 1; i < blocks; ++i) hungBoard(k, k.at(lerpf(h.u0, h.u1, (float)i / (float)blocks), lerpf(h.v0, h.v1, i & 1 ? .32f : .62f), i & 1 ? kToFront : kToRight), 4.0f, 4);
    tickers(k, o);
    cityClocks(k, k.wall(o.front, 2), k.x(o.front, 2, k.cu + 7.2f), 4);
    marketWall(k, o.left, 1);
    for (float at : { 3.0f, 8.0f }) meetingPod(k, k.at(h.u0 + at, k.cv, kToFront), kSteel * .5f, kNavy * 2);
    brokersLounge(k, o.right, true);
    shoeStand(k, k.wall(o.right, 3), 1.8f);
    openTile(k, k.cu - kHalfU - 4.0f, k.core0 + 1.2f);
    behindTheFloor(k, l, o, 0);
    floorLights(k, o, 130, kIce);
    dressOpen(k, o);
}

// Bonds are older money: short rows across the building, wood on the ends, lamps lit warm.
void bondsFloor(Storey& k, const Looks& l) {
    RoomLook room = l.floor;
    room.f.ground = Ground::Carpet; room.f.fa = Vec3(.15f, .055f, .05f); room.f.dress.wall = Vec3(.52f, .47f, .38f); room.f.dress.dado = 1.0f; room.f.dress.dadoCol = kWalnut * 1.7f; room.muffle = .75f;
    room.f.ceiling = Vec3(.52f, .50f, .46f);
    const Open o = openStorey(k, room, l.hall, "Bond floor");
    k.core(washrooms(k, l.tiled, l.lobby, l.stair));
    const Box3 h = k.box(o.front);
    Dealing d; d.id = 1; d.tiers = 1; d.across = 3; d.seat = 1.65f; d.top = kWalnut * 2.0f; d.body = kWalnut * 1.4f; d.chair = kLeather * 1.3f; d.what = "bond dealer"; d.every = 5;
    const float v0 = h.v0 + 1.0f, v1 = h.v1 - 2.0f, pitch = 4.0f;
    const int seats = std::max(2, (int)((v1 - v0 - 1.5f) / 2 / d.seat));
    const float len = d.seat * (float)seats;
    for (int side = 0; side < 2; ++side) {
        const float from = side ? k.cu + 6.6f : h.u0 + 2.3f, to = side ? h.u1 - 2.3f : k.cu - 6.6f;
        const int n = 1 + (int)((to - from) / pitch);
        for (int i = 0; i < n; ++i) for (int e = 0; e < 2; ++e) {
            const Face f = k.at(lerpf(from, to, n > 1 ? (float)i / (float)(n - 1) : .5f), e ? v1 - .5f * len : v0 + .5f * len, kToRight);
            tradeBench(k, f, seats, d);
            for (float s : { -1.0f, 1.0f }) deskLamp(k.part(f), f.at(s * (.5f * len - .15f), .755f, .3f * s), f.r, kBottle * 1.8f);
        }
    }
    // The middle is kept free: the auction table under the board of rates.
    const Face t = k.at(k.cu, lerpf(h.v0, h.v1, .42f), kToFront);
    NyPart& q = k.part(t);
    crate(q.of(K::Varnished), t, -2.6f, 2.6f, .72f, .78f, -.75f, .75f, kWalnut * 1.8f, 0);
    crate(q.of(K::Varnished), t, -2.2f, 2.2f, 0, .72f, -.5f, .5f, kWalnut * 1.2f, kNoFoot);
    crate(q.of(K::Plaster), t, -2.3f, 2.3f, .78f, .786f, -.55f, .55f, kBottle * 1.6f, 0);
    for (int i = 0; i < 5; ++i) papers(q.of(K::Plaster), t, -2.0f + (float)i, .79f, i & 1 ? .3f : -.3f, 4, (uint32_t)(i + k.n));
    k.solid(t, -2.6f, 2.6f, 0, .78f, -.75f, .75f);
    spotsAround(k, t, 2.4f, .78f, 5, true, Seat::Slat, kWalnut * 1.6f, FolkAct::SitTalk, TowerUse::Meet, "at the auction");
    k.act(t, 0, 1.55f, TowerAct::Trade, "Bid at the auction of bonds", 11, 1.2f);
    hungBoard(k, shifted(t, 0, 0), 5.0f, 5);
    headDealer(k, k.at(k.cu, h.v0 + 2.75f, kToBack), "head of bonds");
    cityClocks(k, k.wall(o.front, 2), k.x(o.front, 2, k.cu + 7.2f), 3);
    ticker(k, k.wall(o.front, 2), k.x(o.front, 2, k.cu - kHalfU), k.x(o.front, 2, k.cu + kHalfU), 2.74f, 17u + (uint32_t)k.n);
    marketWall(k, o.right, 3);
    brokersLounge(k, o.left, false);
    for (float at : { 3.0f, 8.0f }) meetingPod(k, k.at(h.u1 - at, k.cv, kToFront), kWalnut * 1.8f, kLeather * 1.5f);
    behindTheFloor(k, l, o, 2);
    floorLights(k, o, 125, Vec3(1.0f, .88f, .70f));
    dressOpen(k, o);
}

// Currencies never shut. The room is dark, the screens are the light.
void fort(Storey& k, float u, float v, const Dealing& l) {
    const float a = .5f * l.seat * 3.0f;
    Dealing one = l; one.both = false;
    for (int s = 0; s < 4; ++s) tradeBench(k, k.at(u + (s == 1 ? a : s == 3 ? -a : 0), v + (s == 0 ? -a : s == 2 ? a : 0), .5f * PI * (float)s), 3, one);
    // Corners, and a plinth where nobody can go anyway, with a cube of boards over it.
    const Face f = k.at(u, v, kToFront);
    NyPart& q = k.part(f);
    crate(q.of(K::Metal), f, -a + .1f, a - .1f, 0, .90f, -a + .1f, a - .1f, l.body, kNoFoot);
    crate(q.glow, f, -a + .4f, a - .4f, .90f, .91f, -a + .4f, a - .4f, kScreenBlue * .35f, 0);
    k.solid(f, -a, a, 0, .92f, -a, a, Surface::Metal);
    for (float x : { -1.0f, 1.0f }) for (float d : { -1.0f, 1.0f }) {
        crate(q.of(K::Wood), f, x > 0 ? a : -a - .6f, x > 0 ? a + .6f : -a, .72f, .755f, d > 0 ? a : -a - .6f, d > 0 ? a + .6f : -a, l.top, 0);
        k.solid(f, x > 0 ? a : -a - .6f, x > 0 ? a + .6f : -a, 0, .755f, d > 0 ? a : -a - .6f, d > 0 ? a + .6f : -a);
    }
    for (int s = 0; s < 4; ++s) {
        const Face h = shifted(k.at(u, v, .5f * PI * (float)s), 0, .95f);
        for (int c = 0; c < 2; ++c) quote(k, h, -.46f + .92f * (float)c, 1.85f, .90f, .62f, 0, (s + c * 3 + k.n) % 6);
    }
    crate(q.of(K::Enamel), f, -.92f, .92f, 1.80f, k.top - k.y, -.92f, .92f, kBlack * 1.3f, kNoTop);
}
void moneyFloor(Storey& k, const Looks& l) {
    RoomLook room = l.floor;
    room.f.dress.wall = Vec3(.10f, .12f, .16f); room.f.ceiling = Vec3(.07f, .08f, .10f); room.f.fa = Vec3(.09f, .10f, .13f); room.ambient = .18f; room.cloth = Vec3(.07f, .08f, .10f);
    const Open o = openStorey(k, room, l.hall, "Currency floor");
    k.core(washrooms(k, l.tiled, l.lobby, l.stair));
    const Box3 h = k.box(o.front);
    Dealing d; d.id = 2; d.night = true; d.what = "currency dealer"; d.top = Vec3(.14f, .15f, .17f); d.body = Vec3(.08f, .085f, .10f); d.every = 3; d.seat = 1.55f;
    const int n = std::max(2, (int)((h.u1 - h.u0 - .8f) / 9.6f));
    for (int i = 0; i < n; ++i) {
        const float u = lerpf(h.u0 + .4f, h.u1 - .4f, ((float)i + .5f) / (float)n);
        if (i == n / 2) headDealer(k, k.at(u, h.v0 + 4.6f, kToBack), "night chief"); else fort(k, u, h.v0 + 4.75f, d);
    }
    Dealing row_ = d; row_.seat = 1.6f; row_.tiers = 1;
    if (h.v1 - h.v0 > 15.5f) dealRows(k, h.u0 + 2.0f, h.u1 - 2.0f, h.v1 - 4.6f, h.v1 - 4.6f, 5, -1, -1, row_);
    tickers(k, o);
    cityClocks(k, k.wall(o.front, 2), k.x(o.front, 2, k.cu + 7.2f), 5);
    marketWall(k, o.left, 1);
    marketWall(k, o.right, 3);
    // Beds for the night shift would be against the rules; two sofas are not.
    sofas(k, k.at(h.u0 + 3.0f, k.cv, kToRight), Vec3(.10f, .16f, .22f), kSlate * 2);
    sofas(k, k.at(h.u1 - 3.0f, k.cv, kToRight), Vec3(.10f, .16f, .22f), kSlate * 2);
    coffeeBar(k, k.at(h.u0 + 8.5f, k.cv, kToRight), 3.0f, Vec3(.12f, .13f, .16f));
    vending(k, k.wall(o.right, 3), .8f, 0);
    behindTheFloor(k, l, o, 4);
    floorLights(k, o, 70, Vec3(.40f, .58f, 1.0f));
    dressOpen(k, o);
}

// The last floor in the city where one still has to shout.
void pit(Storey& k, float u, float v, float r, const char* what, int id, const Vec3& col) {
    const Face f = k.at(u, v, kToFront);
    NyPart& q = k.part(f);
    Mesh& m = q.of(K::Wood);
    static const float high[5] = { .18f, .36f, .54f, .36f, .18f };              // up from outside, the rim, down to the clerk
    const float wide = .52f;
    for (int i = 0; i < 5; ++i) {
        const float a = r - wide * (float)i, b = a - wide;
        const float y = high[i];
        const Vec3 c = i & 1 ? col : col * .8f;
        auto piece = [&](float x0, float x1, float d0, float d1) { crate(m, f, x0, x1, 0, y, d0, d1, c, kNoFoot); k.solid(f, x0, x1, 0, y, d0, d1); };
        piece(-a, a, b, a); piece(-a, a, -a, -b); piece(-a, -b, -b, b); piece(b, a, -b, b);
        crate(q.of(K::Bronze), f, -a, a, y - .01f, y + .004f, a - .03f, a + .003f, kBrass, 0);
        crate(q.of(K::Bronze), f, -a, a, y - .01f, y + .004f, -a - .003f, -a + .03f, kBrass, 0);
    }
    const float inside = r - 5 * wide;
    flat(k.w.h, q.of(K::Plaster), u - inside, u + inside, v - inside, v + inside, k.y + .006f, true, col * 1.3f);
    // The clerk who writes the prices down, and those who shout them.
    roundTable(q, f.o, .34f, kPaper, false);
    k.solid(f, -.28f, .28f, 0, .75f, -.28f, .28f);
    k.spot(f, 0, .62f, FolkAct::Counter, TowerUse::Work, "pit clerk", true).table = .74f;
    static const FolkAct shout[5] = { FolkAct::Clap, FolkAct::Talk, FolkAct::Call, FolkAct::Photo, FolkAct::OnHips };
    for (int s = 0; s < 4; ++s) {
        const Face h = k.at(u, v, .5f * PI * (float)s);
        for (int ring = 1; ring < 5; ++ring) for (int i = 0; i < (ring == 1 ? 3 : 2); ++i) {
            if (k.g.chance(.15f)) continue;
            const Face g = shifted(h, 0, 0, high[ring]);
            const float span_ = r - wide * ((float)ring + 1.2f);
            TowerSpot& p = k.spot(g, span_ * (ring == 1 ? (float)i - 1.0f : (float)i - .5f) * .8f, r - wide * ((float)ring + .5f), shout[k.g.n(5)], TowerUse::Work, "pit trader", true);
            p.from = 9.0f; p.to = 15.0f;
        }
    }
    k.act(shifted(f, 0, 0, .54f), 0, r - 2.5f * wide, TowerAct::Trade, what, id, 1.3f);
    pendant(k.w.h, k.w.h.at(u, k.top - .02f, v), .30f, .30f, Light::Dish, 170);
}
void goodsFloor(Storey& k, const Looks& l) {
    RoomLook room = l.floor;
    room.f.ground = Ground::Boards; room.f.fa = kOak * .9f; room.f.fb = kOak * .7f; room.f.grain = .14f; room.f.dress.wall = Vec3(.44f, .46f, .40f); room.f.dress.dado = 1.1f; room.f.dress.dadoCol = kOak * 1.2f; room.muffle = .30f;
    const Open o = openStorey(k, room, l.hall, "The exchange");
    k.core(washrooms(k, l.tiled, l.lobby, l.stair));
    const Box3 h = k.box(o.front);
    const float v = h.v0 + .46f * (h.v1 - h.v0 - 1.2f), r = std::min(4.1f, .5f * (h.v1 - h.v0 - 5.2f));
    pit(k, k.cu - 12.0f, v, r, "Bid for metals in the pit", 3, Vec3(.24f, .10f, .05f));
    pit(k, k.cu, v, r, "Bid for wheat in the pit", 4, Vec3(.10f, .15f, .09f));
    pit(k, k.cu + 12.0f, v, r, "Bid for coffee in the pit", 7, Vec3(.13f, .09f, .15f));
    // Slips of paper everywhere: nobody bends down for one before the bell.
    for (int i = 0; i < 260; ++i) {
        const float u = k.g.in(h.u0 + .5f, h.u1 - .5f), w = k.g.in(h.v0 + .5f, h.v1 - .5f);
        if (std::fabs(w - v) < r + .15f && std::fabs(u - k.cu) < 12.0f + r + .15f) continue;
        const float a = k.g.in(0, PI), s = k.g.in(.03f, .055f);
        const Vec3 c = k.w.h.at(u, k.y + .004f, w), x = Vec3(std::sin(a), 0, std::cos(a)), z = Vec3(x.z, 0, -x.x);
        facing(k.w.h.thing(u, w).of(K::Paper), kUp, c - x * s - z * (s * .6f), c + x * s - z * (s * .6f), c + x * s + z * (s * .6f), c - x * s + z * (s * .6f), i % 4 == 0 ? Vec3(.62f, .56f, .26f) : i % 7 == 0 ? Vec3(.58f, .36f, .36f) : kPaper);
    }
    // Telephones of the member houses along both ends, a clerk in each box.
    for (int side : { 1, 3 }) {
        const Face f = k.wall(o.front, side);
        const int n = (int)((f.len - 2.6f) / 1.05f);
        for (int i = 0; i < n; ++i) {
            const float x = 1.3f + (f.len - 2.6f) * ((float)i + .5f) / (float)n;
            NyPart& q = k.part(shifted(f, x));
            for (float e : { -.52f, .52f }) crate(q.of(K::Wood), f, x + e - .02f, x + e + .02f, 0, 2.1f, 0, .75f, kOak * 1.2f, kNoFoot);
            crate(q.of(K::Wood), f, x - .5f, x + .5f, .96f, 1.0f, 0, .48f, kOak * 1.4f, 0);
            for (float e : { -.26f, .02f, .30f }) { bar(q.of(K::Moulded), f, x + e - .07f, x + e + .07f, 1.22f, 1.46f, 0, .07f, kBlack, 0); rod(q.of(K::Moulded), f.at(x + e - .02f, 1.24f, .09f), f.at(x + e - .02f, 1.44f, .09f), .02f, .02f, e > .2f ? kRed : kBlack * 1.6f, 5); }
            papers(q.of(K::Plaster), f, x, 1.0f, .3f, 4, (uint32_t)(i * 3 + side));
            TowerSpot& p = k.spot(f, x, .95f, i & 1 ? FolkAct::Call : FolkAct::Counter, TowerUse::Work, "telephone clerk", true);
            p.table = 1.0f; p.from = 8.5f; p.to = 15.5f;
            if (i == n / 2) k.act(f, x, .95f, TowerAct::Service, "Answer the ringing telephone", 40 + side, .8f);
        }
        k.solid(f, 1.3f, f.len - 1.3f, 0, 2.1f, 0, .48f);
    }
    const Face c = k.wall(o.front, 2);
    for (float u : { k.cu + 7.3f }) { clockOn(k.w, c, k.x(o.front, 2, u), 2.1f, .30f); lathe(k.part(c).of(K::Bronze), c.at(k.x(o.front, 2, u - 1.4f), 1.7f, .22f), { { .02f, 0 }, { .17f, .04f }, { .13f, .20f }, { .04f, .28f }, { 0, .28f } }, kBrass, 14); }
    k.act(c, k.x(o.front, 2, k.cu + 5.9f), .8f, TowerAct::Service, "Ring the opening bell", 44, .8f);
    for (float u : { -18.0f, -6.0f, 6.0f, 18.0f }) if (k.cu + u > h.u0 + 2.2f && k.cu + u < h.u1 - 2.2f) hungBoard(k, k.at(k.cu + u, v, kToRight), std::min(6.0f, h.v1 - h.v0 - 5), 5);
    tickers(k, o);
    // Grading: samples in trays, scales, a smell of coffee.
    for (int side : { o.left, o.right }) {
        const bool right = side == o.right;
        const Box3 b = k.box(side);
        const float mid = .5f * (b.v0 + b.v1);
        for (int i = 0; i < 2; ++i) {
            const Face t = k.at((right ? b.u1 : b.u0) + (right ? -1.0f : 1.0f) * (2.6f + 4.4f * (float)i), mid, kToRight);
            NyPart& q = k.part(t);
            crate(q.of(K::Wood), t, -1.8f, 1.8f, .84f, .90f, -.55f, .55f, kOak * 1.3f, 0);
            for (float x : { -1.6f, 1.6f }) for (float e : { -.42f, .42f }) beam(q.of(K::Wood), t.at(x, 0, e), t.at(x, .84f, e), .04f, kOak);
            for (int s = 0; s < 12; ++s) {
                const float x = -1.5f + .55f * (float)(s % 6), e = s < 6 ? -.27f : .27f;
                static const Vec3 grain[5] = { { .55f, .38f, .12f }, { .16f, .08f, .035f }, { .60f, .50f, .25f }, { .40f, .16f, .05f }, { .62f, .60f, .52f } };
                crate(q.of(K::Varnished), t, x - .2f, x + .2f, .90f, .95f, e - .18f, e + .18f, kWalnut * 1.6f, 0);
                crate(q.of(K::Plaster), t, x - .17f, x + .17f, .95f, .955f, e - .15f, e + .15f, grain[(s + i) % 5], 0);
            }
            lathe(q.of(K::Bronze), t.at(1.65f, .90f, 0), { { .12f, 0 }, { .03f, .04f }, { .03f, .22f }, { .16f, .24f }, { .17f, .27f }, { 0, .25f } }, kBrass, 12);
            k.solid(t, -1.8f, 1.8f, 0, .92f, -.55f, .55f);
            k.spot(t, -.6f, .95f, FolkAct::Counter, TowerUse::Work, "grader", true).table = .9f;
            k.spot(t, .8f, -.95f, FolkAct::Counter, TowerUse::Work, "grader").table = .9f;
            if (i == 0) k.act(t, 0, .95f, TowerAct::Sort, right ? "Grade the coffee samples" : "Weigh the wheat samples", right ? 11 : 10, .9f);
        }
        blackboard(k.w, k.wall(side, right ? 3 : 1), 3.5f, 4.6f, right ? 1 : 2);
    }
    behindTheFloor(k, l, o, 1);
    floorLights(k, o, 115, Vec3(1.0f, .93f, .80f));
    dressOpen(k, o);
}

// ---------------------------------------------- those who think about it ---
void researchFloor(Storey& k, const Looks& l) {
    const Ring r = ringed(k, l.hall, "Corridor");
    k.core(washrooms(k, l.tiled, l.lobby, l.stair));
    RoomLook big = l.office;
    big.f.dress.wall = Vec3(.56f, .57f, .54f);
    const float a = k.pier(0, k.cu - 14.0f), b = k.pier(0, k.cu + 14.0f);
    const int hall = k.room(a + .5f * kPart, b - .5f * kPart, k.V0, r.v0 - kPart, big, "Analysts");
    k.door(hall, 2, k.cu - 5.0f, glassDoor("ANALYSTS"));
    k.door(hall, 2, k.cu + 7.0f, glassDoor("ANALYSTS"));
    k.pane(hall, 2, k.cu - 4.0f, k.cu + 6.0f, .3f, 2.4f, kSteel * .5f, 8);
    const Box3 h = k.box(hall);
    DeskField f; f.partitions = true; f.what = "analyst"; f.from = 8; f.to = 19; f.cloth = k.n & 1 ? Vec3(.16f, .28f, .30f) : Vec3(.36f, .20f, .10f); f.wide = 1.5f;
    deskField(k, h.u0 + 1.3f, h.u1 - 1.3f, h.v0 + .9f, h.v1 - 3.4f, kToBack, f);
    // The long table by the corridor where drafts are laid out and torn up.
    for (float e : { -8.0f, 1.2f }) {
        const Face t = k.at(k.cu + e, h.v1 - 1.75f, kToFront);
        crate(k.part(t).of(K::Wood), t, -1.5f, 1.5f, .86f, .90f, -.40f, .40f, kPaper * .9f, 0);
        crate(k.part(t).of(K::Metal), t, -1.3f, 1.3f, 0, .86f, -.25f, .25f, kSlate * 1.7f, kNoFoot);
        for (int i = 0; i < 6; ++i) papers(k.part(t).of(K::Plaster), t, -1.25f + .5f * (float)i, .90f, i & 1 ? .15f : -.15f, 3, (uint32_t)(i + 40));
        k.solid(t, -1.5f, 1.5f, 0, .9f, -.4f, .4f);
        k.spot(t, .5f, -.75f, FolkAct::Counter, TowerUse::Chat, "analyst").table = .9f;
        if (e < 0) k.act(t, -.4f, .8f, TowerAct::Read, "Read tomorrow's report before anybody", 330 + k.n, 1.0f);
    }
    lightLines(k, hall, 3.2f, 115, kIce);
    static const char* const sector[] = { "RAILWAYS", "STEEL", "SHIPPING", "GRAIN", "CHEMICALS", "UTILITIES", "FILMS", "MOTORS" };
    int n = k.n;
    for (int w = 0; w < 4; ++w)
        for (const Bay& c : w ? row(k, r, w, w == 2 ? 7.0f : 6.0f) : k.bays(0, 8.0f, -1e9f, a)) {
            const int kind = n++ % 5;
            const char* s = sector[n % 8];
            if (kind == 1 && w == 2) {
                const int o = slot(k, r, c, l.soft, "Reports");
                k.door(o, across(w), doorAt(k, r, c), woodDoor("REPORTS"));
                const Box3 e = k.box(o);
                for (int side : { 1, 3 }) books(k.w.h, k.wall(o, side), 1.3f, k.wall(o, side).len - 1.3f, 0, 6, .36f, .045f, kOak);
                const Face t = k.at(.5f * (e.u0 + e.u1), .5f * (e.v0 + e.v1), kToRight);
                const float hx = std::min(2.2f, .5f * (e.v1 - e.v0) - 2.2f);
                crate(k.part(t).of(K::Wood), t, -hx, hx, .71f, .75f, -.45f, .45f, kOak * 1.2f, 0);
                k.solid(t, -hx, hx, 0, .75f, -.45f, .45f);
                spotsAround(k, t, hx, .45f, std::max(1, (int)(hx / .5f)), false, Seat::Slat, kOak, FolkAct::SitRead, TowerUse::Meet, "reading");
                k.act(k.wall(o, 1), .5f * k.wall(o, 1).len, .95f, TowerAct::Read, "Take down an old report", 370 + k.n, 1.0f);
                k.spots(o, 2.4f, 65);
            } else if (kind == 3 && w == 2) {
                // The morning call: one voice, every branch of the bank.
                RoomLook deaf = l.office; deaf.f.dress.wall = Vec3(.13f, .13f, .15f); deaf.muffle = .97f; deaf.f.ceiling = kSlate * 1.5f;
                const int o = slot(k, r, c, deaf, "Morning call");
                k.door(o, across(w), doorAt(k, r, c), steelDoor("ON AIR"));
                const Face t = shifted(k.wall(o, 2), .5f * k.wall(o, 2).len, 3.6f);
                buffet(k.w, t, -1.5f, 1.5f, .78f, .85f, K::Varnished, kWalnut * 1.6f, kSlate * 2, 4);
                for (float x : { -.7f, .7f }) {
                    microphone(k.w, shifted(t, x, -.40f, .78f), .30f);
                    const Face seat = shifted(t, x, -1.25f);
                    deskChair(k.w, seat, kSlate);
                    TowerSpot& p = k.spot(seat, 0, 0, FolkAct::SitTalk, TowerUse::Work, "strategist"); p.table = .78f; p.from = 7; p.to = 9.5f;
                }
                k.act(turnedBack(t), 0, 1.25f, TowerAct::OnAir, "Read the morning call into the microphone", 7, .9f);
                const Face m = k.wall(o, 3);
                for (int i = 0; i < 10; ++i) for (int j = 0; j < 4; ++j) bar(k.part(shifted(m, .8f + .6f * (float)i)).of(K::Plaster), m, .55f + .6f * (float)i, 1.05f + .6f * (float)i, .35f + .6f * (float)j, .85f + .6f * (float)j, 0, (i + j) & 1 ? .10f : .05f, kSlate * 2.0f, 0);
                k.spots(o, 2.6f, 60);
            } else {
                OfficeLook q; q.what = "senior analyst"; q.books = true; q.from = 8; q.to = 19;
                const Suite u = suite(k, r, c, l.office, l.office, s, 4.6f, 3.6f, glassDoor(s), glassDoor("ANALYST"));
                if (u.inner.empty()) { privateOffice(k, u.outer, w, across(w), q); continue; }
                const Box3 e = k.box(u.outer);
                cabinets(k.w, k.wall(u.outer, (across(w) + 3) & 3), 1.6f, std::max(1, (int)((deepOf(k, u.outer, w) - 2.8f) / .47f)), kSteel * .8f);
                const Face t = k.at(.5f * (e.u0 + e.u1) + .4f, .5f * (e.v0 + e.v1), kToRight);
                roundTable(k.part(t), t.o, .5f, kPaper, false);
                k.solid(t, -.42f, .42f, 0, .75f, -.42f, .42f);
                spotsAround(k, t, .45f, .45f, 1, true, Seat::Shell, kSage, FolkAct::SitTalk, TowerUse::Meet, "at the meeting");
                k.troughs(u.outer, 3.0f, 75);
                for (int in : u.inner) privateOffice(k, in, w, across(w), q);
            }
        }
    for (const Bay& c : k.bays(0, 8.0f, b, 1e9f)) {
        const int o = slot(k, r, c, l.soft, "Editors");
        k.door(o, 2, doorAt(k, r, c), glassDoor("EDITORS"));
        const Box3 e = k.box(o);
        DeskField q; q.what = "editor"; q.desk = Desk::Clerk; q.wide = 1.5f;
        deskField(k, e.u0 + .8f, e.u1 - .8f, e.v0 + .8f, e.v1 - 1.8f, kToBack, q);
        lightLines(k, o, 3.2f, 90, kWarm);
    }
    const Inner in = innerRooms(k, r, l.plain, "Print room", "Pantry");
    if (in.left >= 0) { k.door(in.left, 3, k.cv, steelDoor("PRINT ROOM")); copyRoom(k, in.left, 3); }
    if (in.right >= 0) { k.door(in.right, 1, k.cv, glassDoor("PANTRY")); kitchenette(k, in.right, 1, Vec3(.40f, .42f, .44f)); }
    HallLook q; q.metal = kSteel; q.notice = true;
    dressHalls(k, r, q);
}

// Thirty young people a year, of whom six stay.
void schoolFloor(Storey& k, const Looks& l) {
    const Ring r = ringed(k, l.hall, "Corridor");
    k.core(washrooms(k, l.tiled, l.lobby, l.stair));
    RoomLook class_ = l.floor;
    class_.f.dress.wall = Vec3(.50f, .54f, .46f); class_.zone = TowerZone::Visitors;
    int i = 0;
    const float a = k.pier(0, k.cu - 9.0f), b = k.pier(0, k.cu + 9.0f);
    // The mock floor: the same desks as downstairs, the money is not real.
    const int mock = k.room(a + .5f * kPart, b - .5f * kPart, k.V0, r.v0 - kPart, class_, "Practice floor");
    k.door(mock, 2, k.cu - 6.0f, glassDoor("PRACTICE FLOOR"));
    k.door(mock, 2, k.cu + 6.5f, glassDoor("PRACTICE FLOOR"));
    const Box3 h = k.box(mock);
    Dealing d; d.what = "trainee"; d.id = 5; d.tiers = 1; d.across = 2; d.from = 9; d.every = 4; d.chair = kRed * .8f;
    dealRows(k, h.u0 + 1.3f, h.u1 - 1.3f, h.v0 + kBeforeFirst, h.v1 - 3.9f, 2, -1, -1, d);
    ticker(k, k.wall(mock, 1), .1f, k.wall(mock, 1).len - .1f, 2.6f, 5);
    ticker(k, k.wall(mock, 3), .1f, k.wall(mock, 3).len - .1f, 2.6f, 6);
    const Face front = k.wall(mock, 2);
    lectern(k, shifted(front, .5f * front.len, 1.6f), kOak);
    k.spot(front, .5f * front.len, 1.05f, FolkAct::Talk, TowerUse::Work, "instructor");
    lightLines(k, mock, 3.2f, 110, kIce);
    for (int w = 0; w < 4; ++w)
        for (const Bay& c : beside(k, r, w, w & 1 ? 8.0f : 8.8f, a, b)) {
            const int kind = i++ % 4, way = across(w);
            if (kind == 1) {
                const int o = slot(k, r, c, l.office, "Tutor");
                k.door(o, way, doorAt(k, r, c), glassDoor("TUTOR"));
                OfficeLook q; q.what = "instructor"; q.books = true; q.sofa = true;
                privateOffice(k, o, w, way, q);
                continue;
            }
            const int o = slot(k, r, c, class_, kind == 3 ? "Examination room" : "Classroom");
            k.door(o, way, doorAt(k, r, c), glassDoor(kind == 3 ? "EXAMINATIONS" : "CLASSROOM"));
            const Box3 e = k.box(o);
            // The board hangs on the wall to the right of the door, or on the left one where that is glass.
            const int bw = onGlass(k, o, way + 1) ? (way + 3) & 3 : (way + 1) & 3;
            const Face s = k.wall(o, bw);
            const float wide = s.len, deep = deepOf(k, o, bw);
            blackboard(k.w, s, .5f * wide, std::min(4.0f, wide - 1.6f), k.n + i);
            k.spot(s, .5f * wide, .8f, FolkAct::Talk, TowerUse::Work, "instructor");
            k.act(s, .5f * wide - .8f, .9f, TowerAct::Read, "Read the lesson on the board", 410 + i, 1.0f);
            const int cols = std::max(1, (int)((wide - 1.6f) / 1.45f)), rows = std::max(1, (int)((deep - 3.0f) / 1.35f));
            for (int p = 0; p < rows; ++p) for (int q = 0; q < cols; ++q) {
                const Face t = shifted(s, .8f + (wide - 1.6f) * ((float)q + .5f) / (float)cols, 2.35f + 1.35f * (float)p);
                NyPart& m = k.part(t);
                crate(m.of(K::Wood), t, -.36f, .36f, .71f, .74f, -.25f, .25f, kOak * 1.3f, 0);
                for (float x : { -.32f, .32f }) beam(m.of(K::Metal), t.at(x, 0, 0), t.at(x, .71f, 0), .016f, kSlate);
                papers(m.of(K::Plaster), t, 0, .741f, 0, 2, (uint32_t)(p * 7 + q));
                k.solid(t, -.34f, .34f, 0, .74f, -.22f, .22f);
                const Face u = turnedBack(shifted(t, 0, .52f));
                chair(k.part(u), u, Seat::Shell, kNavy * 2.4f);
                TowerSpot& z = k.spot(u, 0, 0, kind == 3 ? FolkAct::SitRead : FolkAct::SitTable, TowerUse::Work, "trainee");
                z.table = .74f; z.tableAt = .28f; z.from = 9; z.to = 16.5f; z.group = 800 + o;
            }
            if (kind == 3) clockOn(k.w, k.wall(o, across(bw)), .5f * wide, 2.2f, .24f);
            lightLines(k, o, 3.0f, 90, kIce, e.u1 - e.u0 > e.v1 - e.v0);
        }
    const Inner in = innerRooms(k, r, class_, "Common room", "Lockers");
    if (in.left >= 0) {
        k.door(in.left, 3, k.cv, glassDoor("COMMON ROOM"));
        const Box3 e = k.box(in.left);
        sofas(k, k.at(e.u1 - 2.2f, k.cv, kToRight), Vec3(.46f, .26f, .06f), kOak);
        vending(k, k.wall(in.left, 0), .8f, 0);
        vending(k, k.wall(in.left, 0), 1.9f, 1);
        k.troughs(in.left, 3.0f, 75);
    }
    if (in.right >= 0) { k.door(in.right, 1, k.cv, steelDoor("LOCKERS")); lockerRoom(k, in.right, 1, kNavy * 3); }
    dressHalls(k, r);
}

// A floor let to four people who left the bank with its best customers.
void fundFloor(Storey& k, const Looks& l) {
    RoomLook white = l.floor;
    white.f.ground = Ground::Boards; white.f.fa = Vec3(.52f, .48f, .42f); white.f.fb = Vec3(.47f, .43f, .37f); white.f.grain = .22f; white.f.dress.wall = kPaper * .98f; white.f.ceiling = kPaper; white.zone = TowerZone::Private; white.ambient = .42f; white.blind = Blind::None;
    const Open o = openStorey(k, white, l.hall, k.plan.tenant[0] == 'T' ? "Tarn and Locke" : "Wicker Point");
    k.core(washrooms(k, l.tiled, l.lobby, l.stair));
    const Box3 h = k.box(o.front);
    const float mid = .46f * (h.v0 + h.v1);
    Dealing d; d.id = 6; d.what = "partner"; d.top = kPaper; d.body = Vec3(.56f, .56f, .54f); d.chair = Vec3(.50f, .30f, .12f); d.across = 3; d.from = 9.5f; d.to = 19; d.every = 4;
    for (float u : { -8.4f, 0.0f, 8.4f }) tradeBench(k, k.at(k.cu + u, mid, kToFront), 4, d);
    hungBoard(k, k.at(k.cu, h.v0 + 1.3f, kToFront), 6.0f, 3);
    for (float u : { -4.2f, 4.2f }) shrub(k.w, k.w.h.at(k.cu + u, k.y, h.v0 + 1.0f), 1.7f, .32f, kPaper * .9f, kLeafCol);
    // What the rent is for: fish, a boat, a table to play on, a view.
    const Face fish = k.wall(o.front, 2);
    aquarium(k.w, fish, { k.x(o.front, 2, k.cu + 5.4f), k.x(o.front, 2, k.cu + 9.0f), .72f, 1.75f, .62f }, 77u + (uint32_t)k.n, Vec3(.05f, .34f, .46f), true);
    k.act(fish, k.x(o.front, 2, k.cu + 7.2f), 1.2f, TowerAct::Water, "Feed the fish", 5, 1.2f);
    const Face p = k.at(h.u0 + 6.0f, mid, kToFront);
    {
        NyPart& q = k.part(p);
        crate(q.of(K::SignBoard), p, -1.37f, 1.37f, .72f, .76f, -.76f, .76f, kBottle * 1.3f, 0);
        crate(q.of(K::Paper), p, -1.37f, 1.37f, .760f, .763f, -.012f, .012f, kPaper, 0);
        crate(q.of(K::Paper), p, -.008f, .008f, .76f, .91f, -.80f, .80f, kPaper, 0);
        for (float x : { -1.0f, 1.0f }) for (float e : { -.55f, .55f }) beam(q.of(K::Brushed), p.at(x, 0, e), p.at(x, .72f, e), .025f, kSteel);
        k.solid(p, -1.37f, 1.37f, 0, .76f, -.76f, .76f);
        k.spot({ p.at(-1.95f, 0, 0), p.n, p.r, 0 }, 0, 0, FolkAct::Box, TowerUse::Chat, "at table tennis");
        k.spot({ p.at(1.95f, 0, 0), p.n * -1.0f, p.r * -1.0f, 0 }, 0, 0, FolkAct::Box, TowerUse::Chat, "at table tennis");
        k.act(p, 0, 1.3f, TowerAct::Exercise, "Play table tennis against a partner", 9, 1.2f);
    }
    {   // a racing shell nobody has rowed since, hung across the end of the room
        const Face b = k.at(h.u1 - 5.5f, mid, kToRight);
        NyPart& q = k.part(b);
        const float half = std::min(5.6f, .5f * (h.v1 - h.v0) - 1.4f);
        const size_t from = q.of(K::Wood).verts.size();
        blob(q.of(K::Wood), b.at(0, 2.50f, 0), b.r * half, kUp * .15f, b.n * .26f, kOak * 1.9f, 6, 20);
        smooth(q.of(K::Wood), from, .3f);
        for (float x : { -.5f, .5f }) beam(q.of(K::Brushed), b.at(x * half, 2.55f, 0), b.at(x * half, k.top - k.y, 0), .008f, kSteel);
        for (int i = 0; i < 4; ++i) beam(q.of(K::Brushed), b.at(-1.5f + (float)i, 2.55f, -.7f), b.at(-1.5f + (float)i, 2.55f, .7f), .012f, kSteel);
    }
    sofas(k, k.at(h.u1 - 5.5f, mid, kToRight), kPaper * .8f, Vec3(.50f, .42f, .30f));
    for (float u : { h.u0 + 12.5f, h.u1 - 11.5f }) { const Face s = k.at(u, h.v0 + 1.2f, kToFront); planterBox(k, s, 1.4f, .35f, .5f, kPaper * .9f); }
    rug(k.w, h.u1 - 7.9f, h.u1 - 3.1f, mid - 2.0f, mid + 2.0f, k.y + .004f, Vec3(.10f, .20f, .28f), kPaper * .8f);
    painting(k.w.h, k.wall(o.left, 1), 3.5f, .8f, 2.4f, 1.7f, Picture::Discs, kSlate);
    painting(k.w.h, k.wall(o.right, 3), 3.5f, .8f, 2.4f, 1.7f, Picture::Fields, kSlate);
    for (float at : { 3.2f, 8.2f }) if (k.box(o.left).u1 - h.u0 > at + 2.4f) meetingPod(k, k.at(h.u0 + at, k.cv, kToFront), kPaper * .8f, Vec3(.50f, .30f, .12f));
    coffeeBar(k, k.at(h.u1 - 4.0f, k.cv, kToLeft), 3.4f, kPaper * .85f);
    if (h.u1 - (k.cu + kHalfU) > 12) { const Face g = k.at(h.u1 - 9.5f, k.cv, kToRight); rug(k.w, h.u1 - 11.5f, h.u1 - 7.5f, k.cv - 1.8f, k.cv + 1.8f, k.y + .004f, Vec3(.10f, .20f, .28f), kPaper * .8f); piano(k.w, g, true); k.act(turnedBack(g), 0, 1.3f, TowerAct::Piano, "Play the partners' piano", 1, 1.2f); }
    int i = 0;
    for (const Bay& c : k.bays(2, 9.0f)) {
        const int kind = i++ % 4;
        const int room = slot(k, o.r, c, kind == 2 ? l.plain : white, kind == 0 ? "Partner" : kind == 1 ? "Board" : kind == 2 ? "Models" : "Guest room");
        if (kind == 2) { k.door(room, 0, doorAt(k, o.r, c), steelDoor("MODELS", true)); switchRoom(k, room, 0); const Box3 e = k.box(room); DeskField q; q.what = "mathematician"; q.from = 11; q.to = 21; deskField(k, e.u0 + 1, e.u1 - 1, e.v0 + 1.8f, e.v1 - 3.0f, kToFront, q); continue; }
        glassFront(k, o.r, c, room, kind == 0 ? "PARTNER" : kind == 1 ? "BOARD" : "GUESTS");
        if (kind == 0) { OfficeLook q; q.desk = Desk::Boss; q.sofa = q.rug = true; q.what = "partner"; q.cloth = Vec3(.12f, .20f, .26f); privateOffice(k, room, 2, 0, q); lightLines(k, room, 4.0f, 80, kWarm); }
        else if (kind == 1) meetingRoom(k, room, 0, kPaper * .9f, Vec3(.50f, .30f, .12f));
        else waitingRoom(k, room, 0, Vec3(.50f, .30f, .12f));
    }
    lightLines(k, o.front, 4.6f, 130, Vec3(1.0f, .95f, .86f));
    for (int side : { o.left, o.right }) lightLines(k, side, 3.5f, 105, Vec3(1.0f, .95f, .86f));
    dressOpen(k, o);
}

// ---------------------------------------------------------------- the plan ---
void plansOf(const TowerAt&, std::vector<TowerStoreyPlan>& all) {
    const int last = (int)all.size() - 2;
    // What lies where: the wide storeys below for whatever wants room, the narrow ones for people with doors.
    struct Way { int use; const char* tenant; TowerZone zone; };
    static const Way low[] = {
        { Vault, "CORLISS SAFE DEPOSIT", TowerZone::Visitors }, { Shares, "SHARES FLOOR", TowerZone::Visitors }, { Bonds, "BOND FLOOR", TowerZone::Visitors }, { Money, "CURRENCIES  DAY AND NIGHT", TowerZone::Staff },
        { Goods_, "THE CORLISS EXCHANGE", TowerZone::Visitors }, { Settle, "SETTLEMENTS", TowerZone::Staff }, { Machines, "COMPUTER ROOM  NO ENTRY", TowerZone::Shut }, { Shares, "SHARES FLOOR  FOREIGN", TowerZone::Visitors },
        { Settle, "CUSTODY AND TRANSFERS", TowerZone::Staff }, { Research, "CORLISS RESEARCH", TowerZone::Visitors }, { Bonds, "TOWN AND STATE LOANS", TowerZone::Visitors }, { Plant, "PLANT  NO ENTRY", TowerZone::Staff } };
    static const Way high[] = {
        { Sky, "THE LEDGE  RESTAURANT", TowerZone::Public }, { Gym, "CORLISS ATHLETIC", TowerZone::Visitors }, { Research, "CORLISS RESEARCH", TowerZone::Visitors }, { Watch, "COMPLIANCE", TowerZone::Staff },
        { School, "CORLISS SCHOOL OF DEALING", TowerZone::Visitors }, { Fund, "TARN AND LOCKE", TowerZone::Private }, { Shares, "SMALL ORDERS", TowerZone::Visitors }, { Clients, "PRIVATE CLIENTS", TowerZone::Visitors },
        { Settle, "PENSIONS", TowerZone::Staff }, { Plant, "PLANT  NO ENTRY", TowerZone::Staff }, { Fund, "WICKER POINT CAPITAL", TowerZone::Private }, { Research, "ECONOMISTS", TowerZone::Visitors },
        { Machines, "COMPUTER ROOM  NO ENTRY", TowerZone::Shut }, { Clients, "CORLISS TRUST", TowerZone::Visitors }, { Bonds, "TOWN AND STATE LOANS", TowerZone::Visitors }, { Watch, "INTERNAL AUDIT", TowerZone::Staff },
        { Shares, "SHARES FLOOR  FOREIGN", TowerZone::Visitors }, { Settle, "CUSTODY AND TRANSFERS", TowerZone::Staff }, { Research, "STATISTICS", TowerZone::Visitors }, { Money, "THE NIGHT DESK", TowerZone::Staff }, { Sky, "THE LANTERN  RESTAURANT", TowerZone::Public } };
    int nl = 0, nh = 0;
    for (int i = 1; i <= last; ++i) {
        TowerStoreyPlan& p = all[(size_t)i];
        const Way& w = p.body == 0 ? low[nl++ % (int)(sizeof low / sizeof low[0])] : high[nh++ % (int)(sizeof high / sizeof high[0])];
        p.use = i == last ? (int)Top : w.use;
        p.zone = i == last ? TowerZone::Private : w.zone;
        std::snprintf(p.tenant, sizeof p.tenant, "%s", i == last ? "THE CHAIRMAN" : w.tenant);
    }
}

void floorOf(Storey& k) {
    const Looks l = looks(k);
    switch (k.plan.use) {
    case Vault:    vaultStorey(k, l); break;
    case Bonds:    bondsFloor(k, l); break;
    case Money:    moneyFloor(k, l); break;
    case Goods_:   goodsFloor(k, l); break;
    case Research: researchFloor(k, l); break;
    case Settle:   settleStorey(k, l); break;
    case Machines: machineStorey(k, l); break;
    case Plant:    plantStorey(k, l); break;
    case Sky:      skyStorey(k, l); break;
    case Clients:  clientStorey(k, l); break;
    case Gym:      gymStorey(k, l); break;
    case Watch:    watchStorey(k, l); break;
    case School:   schoolFloor(k, l); break;
    case Fund:     fundFloor(k, l); break;
    case Top:      topStorey(k, l); break;
    default:       sharesFloor(k, l); break;
    }
}

// ---------------------------------------------------------------- the lobby ---
// Three blocks of polished steel balanced on one another, in a pool of black stone.
void artPiece(Storey& k, float u, float v) {
    const Face f = k.at(u, v, kToFront);
    NyPart& q = k.part(f);
    Mesh &m = q.of(K::Metal), &s = q.of(K::Stone);
    lathe(s, f.o, { { 1.75f, 0 }, { 1.75f, .34f }, { 1.62f, .36f }, { 1.58f, .30f }, { 0, .30f } }, kBlack * 1.6f, 28);
    lathe(m, f.o, { { 0, .315f }, { 1.57f, .315f } }, Vec3(.10f, .13f, .16f), 28);                // water
    float y = .30f;
    static const float turn[4] = { .35f, -.45f, .75f, -.15f }, lean[4] = { .16f, -.20f, .12f, -.28f }, size[4] = { .62f, .50f, .40f, .30f };
    for (int i = 0; i < 4; ++i) {
        const float c = std::cos(turn[i]), n = std::sin(turn[i]), h = size[i];
        const Vec3 x = f.r * c + f.n * n, z = f.n * c - f.r * n, up = normalize(kUp + x * lean[i]), a = normalize(x - up * dot(x, up));
        if (y + 1.7f * h > k.top - k.y - .1f) break;
        block(m, f.at(.10f * (float)(i % 2 ? 1 : -1), y + h * .86f, 0), a * (h * .55f), up * (h * .80f), z * (h * .45f), lerp(kChrome, Vec3(.30f, .36f, .42f), .3f * (float)i));
        y += 1.62f * h;
    }
    k.solid(f, -1.55f, 1.55f, 0, 2.4f, -1.55f, 1.55f, Surface::Metal);
    k.act(f, 0, 2.15f, TowerAct::Read, "Read what the sculpture is supposed to be", 201, 1.2f);
    k.spot(f, .8f, 2.2f, FolkAct::ArmsFolded, TowerUse::Gaze, "visitor", true);
    for (float e : { -2.4f, 2.4f }) k.lamp(u + e, k.top - k.y - .3f, v - 1.2f, 150, 10, kIce);
}
void tellersHall(Storey& k, int room) {
    const Box3 b = k.box(room);
    const Face f = k.wall(room, 3);
    // Windows along the outer wall, desks of those who open accounts, a rope for the queue.
    const float a = 5.2f, e = f.len - 2.0f;
    guichet(k.w, shifted(f, 0, 2.9f), a, e, std::max(3, (int)((e - a) / 1.9f)), Vec3(.30f, .32f, .35f), kSteel, kMarble * .7f, 2.3f);
    const int n = std::max(3, (int)((e - a) / 1.9f));
    for (int i = 0; i < n; ++i) {
        const float x = lerpf(a, e, ((float)i + .5f) / (float)n);
        TowerSpot& s = k.spot(f, x, 1.72f, FolkAct::Till, TowerUse::Work, "teller");
        s.table = 1.08f; s.from = 9; s.to = 16;
        if (i % 2) k.spot(f, x, 3.65f, FolkAct::Wait, TowerUse::Wait, "customer", true);
    }
    k.act(f, lerpf(a, e, .5f / (float)n), 3.6f, TowerAct::Desk, "Ask the teller about your account", 5, 1.0f);
    stock(k.w.h, f, a, e, .5f, 3, .42f, .32f, Goods::Papers, kSlate * 2);
    ropeLine(k.w, { f.at(a + 1.0f, 0, 5.0f), f.at(a + 3.6f, 0, 5.0f), f.at(a + 6.2f, 0, 5.0f) }, kNavy * 2);
    for (int i = 0; i < 3; ++i) {
        const float v = b.v0 + 7.5f + 3.6f * (float)i;
        if (v > b.v1 - 1.5f) break;
        const Face d = k.at(b.u1 - 3.2f, v, kToLeft);
        desk(k.w, d, 1.6f, Desk::Clerk, true);
        const Face s = shifted(d, 0, -1.22f);
        deskChair(k.w, s, kSlate * 1.5f);
        TowerSpot& p = k.spot(s, 0, 0, FolkAct::SitType, TowerUse::Work, "bank clerk"); p.table = .76f; p.from = 9; p.to = 16.5f;
        const Face c = turnedBack(shifted(d, 0, .62f));
        chair(k.part(c), c, Seat::Shell, kNavy * 2);
        k.spot(c, 0, 0, FolkAct::SitTalk, TowerUse::Wait, "customer");
    }
    signOver(k.w, k.wall(room, 2), .5f * (b.u1 - b.u0), 2.6f, .22f, "CORLISS BANK", kNavy, kPaper, true);
    lightLines(k, room, 3.4f, 120, kIce, false);
    {   // the machine that is a teller at night
        const Face w = k.wall(room, 2);
        const float x = .84f * w.len;
        NyPart& q = k.part(shifted(w, x));
        bar(q.of(K::Enamel), w, x - .42f, x + .42f, 0, 2.0f, 0, .30f, kNavy * 2.2f, kNoFoot);
        bar(q.of(K::Brushed), w, x - .34f, x + .34f, .92f, .98f, .30f, .52f, kSteel, 0);
        bar(q.of(K::Enamel), w, x - .16f, x + .16f, .70f, .76f, .30f, .32f, kBlack, 0);
        quote(k, shifted(w, x), 0, 1.12f, .44f, .34f, .345f, 3);
        k.solid(w, x - .42f, x + .42f, 0, 2.0f, 0, .32f, Surface::Metal);
        k.act(w, x, .95f, TowerAct::Vend, "Take money out of the machine", 6, .8f);
        k.spot(w, x + .1f, 1.0f, FolkAct::Till, TowerUse::Wait, "customer", true).table = .95f;
    }
}
void coffeeHouse(Storey& k, int room) {
    const Box3 b = k.box(room);
    const Face f = k.wall(room, 1);
    BarLook c;
    c.stools = 7; c.taps = 0; c.body = kOak * 1.3f; c.top = kSlate * 1.5f; c.seat = kSlate * 1.6f;
    const float x0 = f.len - 10.5f, x1 = f.len - 1.6f;
    barCounter(k.w, shifted(f, 0, 2.05f), x0, x1, c, "at the counter");
    coffeePot(k, shifted(f, 0, 2.05f), x0 + 1.2f, 1.08f, -.30f);
    for (float t : { .3f, .7f }) { TowerSpot& s = k.spot(f, lerpf(x0, x1, t), .95f, FolkAct::Counter, TowerUse::Work, "counterman"); s.from = 6; s.to = 18; s.table = 1.08f; }
    k.act(f, lerpf(x0, x1, .5f), 3.0f, TowerAct::Vend, "Order coffee standing up", 5, 1.3f);
    for (float v = b.v0 + 5.8f; v < b.v1 - 1.5f; v += 2.4f) for (float u : { b.u0 + 1.7f, b.u0 + 5.2f, b.u0 + 8.6f }) {
        if (u > b.u1 - 5.2f && v > b.v0 + b.v1 - x1 - 3) continue;
        const Face t = k.at(u, v, kToFront);
        roundTable(k.part(t), t.o, .40f, kPaper, false);
        k.solid(t, -.33f, .33f, 0, .75f, -.33f, .33f);
        spotsAround(k, t, .38f, .40f, 1, false, Seat::Slat, kOak * 1.2f, k.g.chance(.5f) ? FolkAct::SitDrink : FolkAct::SitPaper, TowerUse::Coffee, "over coffee");
    }
    signOver(k.w, f, .5f * (x0 + x1), 2.75f, .17f, "FRESH AT THE BELL", kOak * .7f, kWarm, true);
    for (float v = b.v0 + 2.5f; v < b.v1 - 1; v += 4.2f) for (float u : { .25f, .7f }) dish(k.w, lerpf(b.u0, b.u1, u), b.y1, v, 100, kBlack * 1.4f, .7f);
}

void groundOf(Storey& k) {
    const Looks l = looks(k);
    GroundLook g;
    g.lobby = look(Vec3(.47f, .49f, .51f), Ground::Tiles, Vec3(.30f, .31f, .33f), kSlate, TowerZone::Public);
    g.lobby.f.dress.skin = K::Stone; g.lobby.f.grain = 1.1f; g.lobby.ambient = .38f; g.lobby.muffle = .35f; g.lobby.f.ceiling = Vec3(.56f, .57f, .58f);
    g.hall = l.plain; g.back = l.plain;
    g.left = "Corliss Bank"; g.right = "Coffee house";
    g.leftLook = g.lobby; g.leftLook.f.dress.wall = Vec3(.54f, .55f, .55f); g.leftLook.f.fa = Vec3(.36f, .37f, .38f);
    g.rightLook = look(Vec3(.40f, .33f, .25f), Ground::Boards, kOak * 1.2f, kOak * .9f, TowerZone::Public); g.rightLook.f.grain = .16f;
    g.metal = kSteel * .8f;
    const GroundPlan p = groundFloor(k, g, { "Guards", "Mail room", "Couriers", "Lockers", "Switchboard" });
    Storey::Services s = washrooms(k, l.tiled, g.lobby, l.stair);
    s.look.zone = TowerZone::Public; s.metal = kSteel * .8f;
    k.core(s);
    const Box3 b = k.box(p.lobby);
    // Nobody passes to the lifts without the gates; the desk stands before them.
    const float line = k.core0 - 2.6f;
    turnstiles(k, k.cu - 5.6f, k.cu + .8f, line, kSteel * .7f);
    glassScreen(k, k.at(0, line, kToFront), b.u0 + .05f, k.cu - 5.75f, 1.15f, kSteel * .6f);
    glassScreen(k, k.at(0, line, kToFront), k.cu + .95f, k.cu + 8.0f, 1.15f, kSteel * .6f);
    turnstiles(k, k.cu + 8.15f, k.cu + 11.4f, line, kSteel * .7f);
    if (b.u1 - .05f > k.cu + 11.6f) glassScreen(k, k.at(0, line, kToFront), k.cu + 11.55f, b.u1 - .05f, 1.15f, kSteel * .6f);
    for (float u : { k.cu - 6.4f, k.cu + 1.8f, k.cu + 7.4f }) { TowerSpot& q = k.spot(k.at(u, line - .7f, kToFront), 0, 0, FolkAct::ArmsFolded, TowerUse::Post, "guard"); q.from = 0; q.to = 24; }
    guardDesk(k, k.at(k.cu - 8.4f, line - 3.4f, kToFront), 4.0f, Vec3(.22f, .23f, .25f), kMarble * .8f);
    directory(k, k.wall(p.lobby, 2), k.x(p.lobby, 2, k.cu - 4.95f), kSteel * .8f);
    artPiece(k, k.cu + 5.2f, b.v0 + 7.8f);
    for (int side : { 1, 3 }) {
        const Face w = k.wall(p.lobby, side);
        const float a = k.x(p.lobby, side, side == 1 ? b.v0 + 6.4f : line - .8f), e = k.x(p.lobby, side, side == 1 ? line - .8f : b.v0 + 6.4f);
        ticker(k, w, std::min(a, e), std::max(a, e), 2.55f, 11u + (uint32_t)side);
        const Face c = shifted(w, .5f * (a + e), .02f);
        bench(k.w, c, -1.6f, 1.6f, kSlate * 2, false);
        k.spot(c, -.7f, .30f, FolkAct::SitPaper, TowerUse::Wait, "visitor");
        k.spot(c, .7f, .30f, FolkAct::SitPhone, TowerUse::Wait, "visitor");
    }
    // One line of light, as the year went.
    {
        const Face w = k.wall(p.lobby, 2);
        NyPart& q = k.part(w);
        const float x0 = k.x(p.lobby, 2, k.cu + 3.4f), x1 = k.x(p.lobby, 2, k.cu + 9.1f);
        float y = 1.45f;
        for (int i = 0; i < 26; ++i) {
            const float a = lerpf(x0, x1, (float)i / 26.0f), c = lerpf(x0, x1, (float)(i + 1) / 26.0f), z = clampf(y + k.g.in(-.16f, .19f), 1.0f, 2.7f);
            beam(q.glow, w.at(a, y, .05f), w.at(c, z, .05f), .014f, kIce);
            y = z;
        }
        alarmPoint(k, w, k.x(p.lobby, 2, k.cu + 9.9f));
    }
    lightLines(k, p.lobby, 3.0f, 150, kIce);
    if (p.left >= 0) tellersHall(k, p.left);
    if (p.right >= 0) coffeeHouse(k, p.right);
    guardRoom(k, p.back[0], 0);
    mailRoom(k, p.back[1], 0);
    {   // boys with bags between two houses that both want it by noon
        const Face f = k.wall(p.back[2], 1), w = k.wall(p.back[2], 3);
        bench(k.w, f, 2.0f, 6.0f, kOak, true);
        for (float x : { 2.6f, 3.6f, 4.8f }) { TowerSpot& q = k.spot(f, x, .30f, FolkAct::Sit, TowerUse::Work, "courier"); q.from = 8; q.to = 18; }
        rack(k, w, 2.0f, std::min(8.0f, w.len - 1.5f), 1.9f, .45f, 2);
        k.act(w, 4.5f, 1.1f, TowerAct::Sort, "Carry certificates across the street", 2, 1.1f);
        k.troughs(p.back[2], 3.0f, 70);
    }
    lockerRoom(k, p.back[3], 0, kSteel * .7f);
    switchRoom(k, p.back[4], 0);
    if (p.dock >= 0) loadingDock(k, p.dock);
}
}
} // namespace corliss

const KindRule kTrading = { corliss::plansOf, corliss::groundOf, corliss::floorOf };

} } // namespace pm::nytower
