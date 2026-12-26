// See NyTowerRooms.h: offices, meetings, copies, coffee, water.
#include "NyTowerRooms.h"
#include <cmath>
#include <cstdio>

namespace pm { namespace nytower {
using namespace nymesh;
using namespace towercore;

namespace {
int left(int wall) { return (wall + 3) & 3; }            // to the left and right of who looks at the wall from inside
int right(int wall) { return (wall + 1) & 3; }
float clearOfDoor(const Storey& k, int room, int way) { return deepOf(k, room, way) - 1.25f; }
}

// ------------------------------------------------------------------ pieces ---
int spotsAround(Storey& k, const Face& f, float hx, float hz, int perSide, bool heads, Seat seat, const Vec3& cloth, FolkAct act, TowerUse use, const char* what) {
    // A number for the table: the same every time, and not its neighbour's.
    const Vec3 mid = k.t.inPlan(f.o);
    const int group = 1 + (int)(mid.x * 10) * 1000 + (int)(mid.z * 10);
    int n = 0;
    auto one = [&](const Face& h) {
        chair(k.part(h), h, seat, cloth);
        TowerSpot& s = k.spot(h, 0, 0, act, use, what);
        s.table = .75f; s.tableAt = .42f; s.group = group;
        ++n;
    };
    for (float s : { -1.0f, 1.0f })
        for (int i = 0; i < perSide; ++i) one({ f.at(hx * (2 * ((float)i + .5f) / (float)perSide - 1), 0, s * (hz + .26f)), f.r * -s, f.n * -s, 0 });
    if (heads) for (float s : { -1.0f, 1.0f }) one({ f.at(s * (hx + .30f), 0, 0), f.n * s, f.r * -s, 0 });
    return n;
}
void lowTable(Storey& k, float u, float v, float hu, float hv, const Vec3& col) {
    const Face f = k.at(u, v, kToFront);
    NyPart& q = k.part(f);
    crate(q.of(K::Wood), f, -hu, hu, .38f, .42f, -hv, hv, col, 0);
    for (float a : { -hu + .06f, hu - .06f }) for (float b : { -hv + .06f, hv - .06f }) beam(q.of(K::Wood), f.at(a, 0, b), f.at(a, .38f, b), .022f, col * .8f);
    papers(q.of(K::Plaster), f, 0, .42f, 0, 3, (uint32_t)(std::fabs(u) * 31 + std::fabs(v) * 17) + 3u);
    k.solid(f, -hu, hu, 0, .42f, -hv, hv);
}
void coffeePot(Storey& k, const Face& f, float x, float high, float d) {
    NyPart& q = k.part(shifted(f, x));
    Mesh& m = q.of(K::Metal);
    bar(m, f, x - .13f, x + .13f, high, high + .05f, d - .13f, d + .13f, kBlack, 0);
    bar(m, f, x - .13f, x + .13f, high + .05f, high + .36f, d - .13f, d - .03f, kBlack * 1.4f, 0);
    bar(m, f, x - .13f, x + .13f, high + .28f, high + .36f, d - .03f, d + .12f, kBlack * 1.4f, 0);
    lathe(m, f.at(x, high + .06f, d + .05f), { { .06f, 0 }, { .075f, .05f }, { .05f, .13f }, { .055f, .15f }, { 0, .15f } }, Vec3(.09f, .045f, .02f), 9);
    for (int i = 0; i < 4; ++i) mugAt(q.of(K::Paper), f.at(x + .24f + .10f * (float)(i % 2), high, d - .06f + .11f * (float)(i / 2)), i % 3 ? kPaper : kNavy * 2.0f);
}
void copier(Storey& k, const Face& f, float x) {
    NyPart& q = k.part(shifted(f, x));
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    bar(p, f, x - .48f, x + .48f, .06f, .92f, .04f, .66f, Vec3(.50f, .50f, .47f), kNoFoot);
    bar(m, f, x - .44f, x + .44f, 0, .06f, .08f, .62f, kBlack, kNoTop);
    for (int i = 0; i < 3; ++i) bar(p, f, x - .40f, x + .20f, .12f + .19f * (float)i, .28f + .19f * (float)i, .66f, .68f, Vec3(.58f, .58f, .55f), 0);
    bar(p, f, x - .46f, x + .22f, .92f, .98f, .06f, .62f, Vec3(.40f, .41f, .40f), 0);
    bar(p, f, x + .48f, x + .80f, .62f, .65f, .14f, .56f, Vec3(.46f, .46f, .43f), 0);
    papers(p, f, x + .64f, .65f, .35f, 5, 77);
    bar(q.glow, f, x + .27f, x + .44f, .93f, .945f, .44f, .58f, Vec3(.10f, .45f, .22f), 0);
    k.solid(f, x - .5f, x + .5f, 0, .98f, 0, .68f, Surface::Metal);
    k.act(f, x, 1.05f, TowerAct::Copier, "Use the copier", 0, .8f);
    k.spot(f, x, 1.0f, FolkAct::Counter, TowerUse::Copy, "somebody copying", true).table = .95f;
}
void vending(Storey& k, const Face& f, float x, int kind) {
    NyPart& q = k.part(shifted(f, x));
    Mesh& m = q.of(K::Metal);
    const Vec3 body = kind ? kNavy * 1.8f : kRed;
    bar(m, f, x - .46f, x + .46f, 0, 1.86f, .03f, .78f, body, kNoFoot);
    bar(q.glow, f, x - .40f, x + .22f, .62f, 1.70f, .78f, .785f, kind ? Vec3(.40f, .55f, .60f) : Vec3(.62f, .52f, .40f), 0);
    static const Vec3 pack[6] = { { .52f, .05f, .03f }, { .06f, .28f, .10f }, { .60f, .42f, .06f }, { .05f, .14f, .42f }, { .62f, .30f, .05f }, { .50f, .50f, .48f } };
    for (int r = 0; r < 5; ++r) for (int c = 0; c < 5; ++c)
        bar(q.of(K::Plaster), f, x - .38f + .12f * (float)c, x - .29f + .12f * (float)c, .68f + .20f * (float)r, .82f + .20f * (float)r, .786f, .80f, pack[(r * 7 + c * 3 + kind) % 6], 0);
    bar(m, f, x + .27f, x + .40f, 1.05f, 1.30f, .78f, .80f, kSteel, 0);
    bar(m, f, x - .34f, x + .16f, .22f, .42f, .78f, .79f, kBlack, 0);
    k.solid(f, x - .46f, x + .46f, 0, 1.86f, 0, .8f, Surface::Metal);
    k.act(f, x, 1.2f, TowerAct::Vend, kind ? "Buy a cold drink" : "Buy something to eat", kind, .8f);
}
void rack(Storey& k, const Face& f, float x0, float x1, float high, float deep, int kind, const Vec3& metal) {
    const int bays = std::max(1, (int)std::lround((x1 - x0) / 1.25f)), shelves = std::max(2, (int)std::lround(high / .46f));
    const float w = (x1 - x0) / (float)bays;
    Dice g((uint32_t)(std::fabs(f.o.x) * 37 + std::fabs(f.o.z) * 53 + x0 * 11) + 19u);
    for (int i = 0; i < bays; ++i) {
        const float a = x0 + w * (float)i, b = a + w;
        NyPart& q = k.part(shifted(f, a));
        Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
        for (float x : { a + .02f, b - .02f }) if (x < b - .1f || i == bays - 1) for (float d : { .03f, deep - .02f }) beam(m, f.at(x, 0, d), f.at(x, high, d), .018f, metal);
        for (int s = 0; s < shelves; ++s) {
            const float y = .10f + (high - .14f) * (float)s / (float)shelves, room = (high - .14f) / (float)shelves - .06f;
            crate(m, f, a, b, y, y + .02f, .01f, deep, metal * .9f, 0);
            float x = a + .05f;
            while (x < b - .16f) {
                switch (kind) {
                case 1: {                                                        // folded linen
                    const float t = std::min(.36f, b - .05f - x);
                    const int n = 2 + g.n(4);
                    for (int c = 0; c < n && .055f * (float)(c + 1) < room; ++c) crate(p, f, x, x + t, y + .02f + .055f * (float)c, y + .068f + .055f * (float)c, .04f, deep - .03f, g.chance(.8f) ? kLinen : Vec3(.36f, .44f, .50f), kNoFoot);
                    x += t + .05f;
                    break;
                }
                case 2: {                                                        // files, upright
                    const float t = g.in(.05f, .085f);
                    if (!g.chance(.08f)) crate(p, f, x, x + t - .006f, y + .02f, y + .02f + std::min(room, .31f), .05f, deep - .05f, lerp(kCard, kSage, g.f()) * g.in(.7f, 1.1f), kNoFoot);
                    x += t;
                    break;
                }
                case 3: {                                                        // bottles, buckets, paper in rolls
                    const float t = g.in(.11f, .24f);
                    static const Vec3 c[4] = { { .52f, .10f, .05f }, { .06f, .22f, .40f }, { .52f, .50f, .10f }, { .60f, .60f, .57f } };
                    lathe(p, f.at(x + .5f * t, y + .02f, .5f * deep), { { .42f * t, 0 }, { .44f * t, .7f * std::min(room, 1.6f * t) }, { .14f * t, .9f * std::min(room, 1.6f * t) }, { 0, std::min(room, 1.6f * t) } }, g.of(c), 7);
                    x += t + .03f;
                    break;
                }
                default: {
                    const float t = std::min(g.in(.24f, .46f), b - .04f - x);
                    if (g.chance(.86f)) {
                        const float h = room * g.in(.55f, .95f), d = deep * g.in(.7f, .92f);
                        crate(p, f, x, x + t - .02f, y + .02f, y + .02f + h, deep - d, deep - .02f, kCard * g.in(.7f, 1.15f), kNoFoot);
                        panel(p, f, x + .3f * t, x + .7f * t, y + .02f + .3f * h, y + .02f + .6f * h, deep - .018f, kPaper);
                    }
                    x += t;
                }
                }
            }
        }
    }
    k.solid(f, x0, x1, 0, high, 0, deep, Surface::ThinMetal);
}
void racks(Storey& k, float u0, float u1, float v0, float v1, bool alongU, int kind) {
    const float wide = alongU ? v1 - v0 : u1 - u0, len = alongU ? u1 - u0 : v1 - v0, one = 1.0f, way = 1.15f;
    if (len < 1.2f) return;
    const int n = (int)((wide + way) / (one + way));
    const float gap = n > 1 ? (wide - one * (float)n) / (float)(n - 1) : 0;
    for (int i = 0; i < n; ++i) {
        const float c = (n > 1 ? .5f * one + (one + gap) * (float)i : .5f * wide);
        for (float s : { 0.0f, 1.0f }) {
            const Face f = alongU ? k.at(.5f * (u0 + u1), v0 + c, s > 0 ? kToFront : kToBack) : k.at(u0 + c, .5f * (v0 + v1), s > 0 ? kToRight : kToLeft);
            rack(k, f, -.5f * len, .5f * len, 2.05f, .48f, kind);
        }
    }
}

// ----------------------------------------------------------------- offices ---
void privateOffice(Storey& k, int room, int sun, int way, const OfficeLook& l) {
    const float wide = wideOf(k, room, sun), deep = deepOf(k, room, sun);
    const Face f = k.wall(room, sun);
    Dice& g = k.g;
    const bool facesDoor = way == across(sun);
    const float half = clampf(.5f * (wide - 1.9f), .60f, l.desk == Desk::Boss ? .98f : .78f);
    if (deep < 2.7f || wide < 2.3f) {                           // a closet with a desk against its wall
        const Face s = k.wall(room, across(way));
        const Face d = turnedBack(shifted(s, .5f * s.len, .82f));
        desk(k.w, turnedBack(d), std::min(1.2f, s.len - .3f), Desk::Steel, l.screen);
        return;
    }
    // The desk stands off the window, whoever works there has the light behind and sees the door.
    const float front = std::min(2.35f, deep - 1.35f), side = facesDoor && k.g.chance(.5f) ? -1.0f : 1.0f;
    const float x = .5f * wide + side * std::max(0.0f, .5f * wide - half - .85f) * .5f;
    const Face d = shifted(f, x, front);
    if (l.rug && wide > 3.2f && deep > 3.8f) {
        const Vec3 a = k.t.inPlan(f.at(.5f * wide - .38f * wide, 0, .7f)), b = k.t.inPlan(f.at(.5f * wide + .38f * wide, 0, std::min(deep - .6f, front + 1.6f)));
        rug(k.w, std::min(a.x, b.x), std::max(a.x, b.x), std::min(a.z, b.z), std::max(a.z, b.z), k.y + .006f, l.cloth, kGold * .8f);
    }
    desk(k.w, d, 2 * half, l.desk, l.screen);
    const float back = l.desk == Desk::Boss ? 1.42f : 1.22f;
    const Face seat = shifted(d, 0, -back);
    deskChair(k.w, seat, l.chair);
    TowerSpot& s = k.spot(seat, 0, 0, l.screen ? FolkAct::SitType : FolkAct::SitRead, TowerUse::Work, l.what);
    s.table = .76f; s.tableAt = .40f; s.seat = .48f; s.from = l.from; s.to = l.to;
    if (l.screen) k.act(turnedBack(d), 0, back + .12f, TowerAct::Computer, "Use the computer", g.n(1000), .75f);
    else k.act(turnedBack(d), 0, back + .12f, TowerAct::Read, "Look through the papers", g.n(1000), .75f);
    // Who comes to see them.
    if (deep - front > 1.7f)
        for (float e : { -.42f, .42f }) if (half > .7f || e < 0) {
            const Face c = turnedBack(shifted(d, half > .7f ? e : 0.0f, .62f));
            chair(k.part(c), c, l.desk == Desk::Boss ? Seat::Club : Seat::Slat, l.desk == Desk::Boss ? l.chair : l.wood);
            k.spot(c, 0, 0, FolkAct::SitTalk, TowerUse::Wait, "visitor");
        }
    bool seated = false;
    // Against the walls that have neither the windows nor the door.
    for (int w : { left(sun), right(sun) }) {
        if (w == way || onGlass(k, room, w)) continue;
        const Face o = k.wall(room, w);
        const float a = w == right(sun) ? o.len - front + .1f : .25f, b = w == right(sun) ? o.len - .25f : front - .1f;
        // x of the part beside the desk; the rest of the wall is nearer the door.
        const float fa = w == right(sun) ? 1.35f : front + .1f, fb = w == right(sun) ? o.len - front - .1f : o.len - 1.35f;
        const float gap = w == right(sun) ? x - half : wide - x - half;
        const bool clear = gap > (l.books ? 1.10f : 1.40f);
        if (l.books && b - a > .9f && clear) books(k.w.h, o, a, b, 0, 5, .36f, .035f, l.wood);
        else if (b - a > .6f && wide > 3.0f && clear) cabinets(k.w, o, a, std::min(3, (int)((b - a) / .47f)), kSage * 1.3f);
        if (fb - fa > .9f && wide > 3.1f) {
            if (l.sofa && fb - fa > 1.7f && gap > .5f && wide > 3.9f && !seated) {
                seated = true;
                sofa(k.w, shifted(o, .5f * (fa + fb), .48f), std::min(1.9f, fb - fa), l.chair * 1.4f);
                k.spot(shifted(o, .5f * (fa + fb), .48f), .35f, .10f, FolkAct::SitCrossed, TowerUse::Wait, "visitor");
                painting(k.w.h, o, .5f * (fa + fb), 1.35f, .9f, .6f, (Picture)g.n(8), kGold);
            } else painting(k.w.h, o, .5f * (fa + fb), 1.35f, .6f, .5f, (Picture)g.n(8), l.wood);
        }
    }
    if (g.chance(.5f)) shrub(k.w, f.at(x > .5f * wide ? .38f : wide - .38f, 0, .42f), 1.0f, .24f, kSlate, kLeafCol);
    bin(k.w, shifted(d, half + .2f, -.55f), kIron * 2);
    const Box3& b = k.box(room);
    if (l.desk == Desk::Boss) k.spots(room, 1.9f, 60);
    else if (l.screen) k.troughs(room, 2.6f, 75, b.u1 - b.u0 > b.v1 - b.v0);
    else dish(k.w, .5f * (b.u0 + b.u1), b.y1, .5f * (b.v0 + b.v1), 110, kWhitewash, .45f);
}

int deskField(Storey& k, float u0, float u1, float v0, float v1, float turn, const DeskField& l) {
    const bool alongU = std::fabs(std::cos(turn)) > .7f;                          // desks stand side by side along u
    const float across_ = alongU ? u1 - u0 : v1 - v0, deep = alongU ? v1 - v0 : u1 - u0, dd = l.desk == Desk::Boss ? .95f : .78f;
    const float pair = 2 * l.wide + .06f;
    const int cols = std::max(across_ >= pair ? 1 : 0, (int)((across_ + l.aisle) / (pair + l.aisle)));
    const int rows = (int)((deep + .05f) / (dd + l.between));
    if (cols < 1 || rows < 1) return 0;
    const float cg = cols > 1 ? (across_ - pair * (float)cols) / (float)(cols - 1) : 0, rowStep = rows > 1 ? (deep - dd - l.between) / (float)(rows - 1) : 0;
    int n = 0;
    for (int r = 0; r < rows; ++r) for (int c = 0; c < cols; ++c) for (int e = 0; e < 2; ++e) {
        if (n >= l.most) return n;
        const float a = (cols > 1 ? (pair + cg) * (float)c : .5f * (across_ - pair)) + .5f * l.wide + (l.wide + .06f) * (float)e;
        const float b = rows > 1 ? rowStep * (float)r : .5f * (deep - dd - l.between);
        // The visitor's side of a desk is the side it looks to.
        const float s = alongU ? (std::cos(turn) > 0 ? 1.0f : -1.0f) : (std::sin(turn) > 0 ? -1.0f : 1.0f);
        const float at_ = s > 0 ? b : deep - b;
        const Face f = alongU ? k.at(u0 + a, v0 + at_, turn) : k.at(u0 + at_, v0 + a, turn);
        desk(k.w, f, l.wide, l.desk, l.screen);
        if (l.partitions) {                                                    // a screen in cloth on the front and between two
            NyPart& q = k.part(f);
            const float h = .5f * l.wide;
            crate(q.of(K::Plaster), f, -h - .03f, h + .03f, .10f, 1.18f, .04f, .08f, l.cloth, 0);
            if (e == 0) crate(q.of(K::Plaster), f, (alongU ? 1.0f : 1.0f) * (h + .01f), h + .05f, .10f, 1.18f, -dd - .05f, .04f, l.cloth, 0);
            k.solid(f, -h, h, 0, 1.18f, .03f, .09f, Surface::Wood);
        }
        const Face seat = shifted(f, 0, -dd - .42f);
        deskChair(k.w, seat, l.chair);
        TowerSpot& p = k.spot(seat, 0, 0, l.screen ? FolkAct::SitType : FolkAct::SitTable, TowerUse::Work, l.what);
        p.table = .76f; p.tableAt = .40f; p.seat = .48f; p.from = l.from + .5f * (float)(n % 3) - .5f; p.to = l.to + .5f * (float)(n % 4);
        if (n % 5 == 2) k.act(turnedBack(f), 0, dd + .55f, l.screen ? TowerAct::Computer : TowerAct::Read, l.screen ? "Use the computer" : "Look through the papers", k.g.n(1000), .7f);
        ++n;
    }
    return n;
}

void meetingRoom(Storey& k, int room, int way, const Vec3& wood, const Vec3& cloth, bool screen) {
    const Box3 b = k.box(room);
    const bool longU = b.u1 - b.u0 > b.v1 - b.v0;
    const float len = longU ? b.u1 - b.u0 : b.v1 - b.v0, wide = longU ? b.v1 - b.v0 : b.u1 - b.u0;
    const float hz = clampf(.5f * (wide - 2.9f), .42f, .80f), hx = std::max(.8f, .5f * len - 1.55f);
    const Face f = k.at(.5f * (b.u0 + b.u1), .5f * (b.v0 + b.v1), longU ? kToFront : kToRight);
    NyPart& q = k.part(f);
    const int legs = std::max(2, (int)(hx / 1.1f));
    crate(q.of(K::Wood), f, -hx, hx, .71f, .755f, -hz, hz, wood, 0);
    for (int i = 0; i < legs; ++i) crate(q.of(K::Wood), f, lerpf(-hx + .4f, hx - .4f, (float)i / (float)std::max(1, legs - 1)) - .05f, lerpf(-hx + .4f, hx - .4f, (float)i / (float)std::max(1, legs - 1)) + .05f, 0, .71f, -.6f * hz, .6f * hz, wood * .7f, kNoFoot);
    k.solid(f, -hx, hx, 0, .755f, -hz, hz);
    const int per = std::max(1, (int)(2 * hx / .78f));
    spotsAround(k, f, hx, hz, per, len > 2 * hx + 2.6f, Seat::Club, cloth, FolkAct::SitTalk, TowerUse::Meet, "at the meeting");
    for (int i = 0; i < per; i += 2) papers(q.of(K::Plaster), f, hx * (2 * ((float)i + .5f) / (float)per - 1), .756f, (i & 2 ? .5f : -.5f) * hz, 3, (uint32_t)(i * 7 + k.n));
    lathe(q.of(K::Brushed), f.at(0, .755f, 0), { { .07f, 0 }, { .09f, .12f }, { .05f, .20f }, { .06f, .23f }, { 0, .23f } }, kSteel, 10);
    // Something to look at on the far short wall from the door.
    int w = longU ? 1 : 2;
    if (w == way || onGlass(k, room, w)) w = across(w);
    if (w == way || onGlass(k, room, w)) for (int i = 0; i < 4; ++i) if (i != way && !onGlass(k, room, i)) w = i;
    const Face s = k.wall(room, w);
    if (screen) {
        bar(k.part(s).of(K::Brushed), s, .5f * s.len - .95f, .5f * s.len + .95f, 1.0f, 2.1f, 0, .04f, kSteel, 0);
        panel(k.part(s).of(K::Plaster), s, .5f * s.len - .91f, .5f * s.len + .91f, 1.04f, 2.06f, .045f, Vec3(.74f, .75f, .74f));
        Dice g((uint32_t)(k.n * 31 + room));
        Mesh& m = k.part(s).of(K::Plaster);
        float y = 1.2f;
        for (int i = 0; i < 9; ++i) {                                          // a line that ought to go up
            const float x = .5f * s.len - .78f + .17f * (float)i, z = clampf(y + g.in(-.10f, .16f), 1.12f, 1.95f);
            block(m, s.at(x + .085f, .5f * (y + z) - 0.0f, .05f), (s.r * .17f + kUp * (z - y)) * .5f, kUp * .012f, s.n * .002f, i & 1 ? kRed : kNavy * 2.0f);
            y = z;
        }
        k.spot(s, .5f * s.len + 1.15f, .55f, FolkAct::Talk, TowerUse::Meet, "at the board");
        k.act(s, .5f * s.len, .8f, TowerAct::Read, "Read the board", 200 + k.n, 1.0f);
    } else painting(k.w.h, s, .5f * s.len, 1.2f, 1.3f, .85f, Picture::Harbour, kGold);
    k.spots(room, 1.7f, 70);
}

// ------------------------------------------------------------ small rooms ---
void copyRoom(Storey& k, int room, int way) {
    const Face f = k.wall(room, across(way));
    copier(k, f, .85f);
    if (f.len > 3.0f) rack(k, f, 1.9f, f.len - .1f, 1.9f, .42f, 0);
    const Face s = k.wall(room, right(way));
    if (s.len > 2.6f) { bar(k.part(s).of(K::Wood), s, 1.3f, s.len - .8f, .88f, .92f, 0, .5f, kWhitewash, 0); k.solid(s, 1.3f, s.len - .8f, 0, .92f, 0, .5f); papers(k.part(s).of(K::Plaster), s, .5f * (s.len + .5f), .92f, .25f, 6, 5); }
    k.troughs(room, 2.6f, 70);
}
void kitchenette(Storey& k, int room, int way, const Vec3& doors) {
    const int far_ = across(way);
    const Face f = k.wall(room, far_);
    const float a = .1f, b = f.len - .85f;
    buffet(k.w, shifted(f, 0, .62f), a, b, .92f, .60f, K::Wood, doors, kSlate * 2.0f, std::max(2, (int)((b - a) / .6f)));
    NyPart& q = k.part(shifted(f, .5f * f.len));
    Mesh& m = q.of(K::Metal);
    bar(q.of(K::Wood), f, a, b, 1.48f, 2.12f, 0, .34f, doors * 1.1f, 0);
    for (float x = a + .6f; x < b - .1f; x += .6f) bar(m, f, x - .006f, x + .006f, 1.50f, 2.10f, .34f, .345f, doors * .4f, 0);
    // A sink, the pot, a machine for toast; the refrigerator at the end.
    const float sx = lerpf(a, b, .3f);
    bar(m, f, sx - .26f, sx + .26f, .921f, .928f, .12f, .52f, kSteel * .5f, 0);
    rod(m, f.at(sx, .92f, .10f), f.at(sx, 1.20f, .10f), .014f, .014f, kChrome, 6);
    rod(m, f.at(sx, 1.20f, .10f), f.at(sx, 1.16f, .28f), .012f, .012f, kChrome, 6);
    coffeePot(k, f, lerpf(a, b, .72f), .92f, .26f);
    bar(q.of(K::Plaster), f, f.len - .78f, f.len - .10f, .04f, 1.72f, .04f, .70f, kWhitewash, kNoFoot);
    bar(m, f, f.len - .72f, f.len - .70f, .9f, 1.35f, .70f, .74f, kChrome, 0);
    k.solid(f, f.len - .78f, f.len - .10f, 0, 1.72f, 0, .7f, Surface::Metal);
    k.act(f, lerpf(a, b, .72f), 1.0f, TowerAct::Coffee, "Pour a coffee", 0, .7f);
    k.act(f, sx, 1.0f, TowerAct::Wash, "Drink a glass of water", 1, .6f);
    TowerSpot& c = k.spot(f, lerpf(a, b, .72f), .98f, FolkAct::Counter, TowerUse::Coffee, "making coffee", true);
    c.table = .92f;
    const float deep = deepOf(k, room, way);
    if (deep > 3.4f && f.len > 2.8f) {
        const Face t = shifted(f, .42f * f.len, std::min(deep - 1.5f, 2.15f));
        roundTable(k.part(t), t.o, .42f, kPaper, false);
        k.solid(t, -.36f, .36f, 0, .75f, -.36f, .36f);
        spotsAround(k, t, .42f, .42f, 1, true, Seat::Shell, kRed * .8f, FolkAct::SitDrink, TowerUse::Coffee, "on a break");
    }
    k.troughs(room, 2.8f, 65);
}
void washroom(Storey& k, int room, int way, bool men) {
    // Stalls along the wall farthest from the door, basins on a wall beside it.
    const int side = across(way);
    const Face f = k.wall(room, side);
    const Vec3 doors = men ? kSage * 1.4f : Vec3(.44f, .30f, .30f);
    const int n = std::max(1, std::min(4, (int)((f.len - .1f) / .95f)));
    stall(k.w, f, .5f * (f.len - .95f * (float)n), n, .95f, doors);
    int s = right(way);
    const Face g = k.wall(room, s);
    // The door stands in one corner of its wall: the basins hang on the side wall at the other end.
    const float deep = g.len;
    const float x0 = 1.90f, x1 = deep - .42f;                    // x runs from the stalls to the door
    const int b = std::max(1, (int)((x1 - x0) / .72f) + 1);
    for (int i = 0; i < b; ++i) {
        const float x = b > 1 ? lerpf(x0, x1, (float)i / (float)(b - 1)) : .5f * (x0 + x1);
        basin(k.w, g, x, true);
        if (i == 0) {
            k.act(g, x, .85f, TowerAct::Wash, "Wash your hands", 0, .6f);
            k.spot(g, x, .72f, FolkAct::Counter, TowerUse::Wash, "washing", true).table = .85f;
        }
    }
    const Box3& r = k.box(room);
    tubes(k.w, .5f * (r.u0 + r.u1), r.y1, .5f * (r.v0 + r.v1), 1.2f, r.u1 - r.u0 > r.v1 - r.v0, 80);
}
Storey::Services washrooms(Storey& k, const RoomLook& tiled, const RoomLook& lobby, const RoomLook& stair) {
    Storey::Services s;
    s.look = tiled; s.lobby = lobby; s.stair = stair;
    s.look.zone = k.plan.zone;
    s.a = "Men"; s.b = "Women";
    s.first = [&k](int r) { washroom(k, r, 0, true); };
    s.second = [&k](int r) { washroom(k, r, 2, false); };
    return s;
}
void bathroom(Storey& k, int room, int way, const Vec3& tile) {
    const Face f = k.wall(room, across(way));
    if (f.len > 1.75f) bathtub(k.w, f, .5f * f.len - .83f, .5f * f.len + .83f);
    else shower(k.w, f, .5f * f.len);
    const Face s = k.wall(room, right(way)), o = k.wall(room, left(way));
    const float free_ = s.len - 1.05f;
    basin(k.w, s, clampf(free_ * .5f, .3f, s.len - .3f), true);
    toilet(k.w, o, clampf(o.len - free_ * .45f, .3f, o.len - .3f));
    (void)tile;
    k.act(s, clampf(free_ * .5f, .3f, s.len - .3f), .8f, TowerAct::Wash, "Wash your face", 0, .55f);
    k.act(f, .5f * f.len, 1.15f, TowerAct::Bath, f.len > 1.75f ? "Take a bath" : "Take a shower", 0, .6f);
    const Box3& b = k.box(room);
    globe(k.w, .5f * (b.u0 + b.u1), b.y1, .5f * (b.v0 + b.v1), .12f, 60, .12f);
}
void storeRoom(Storey& k, int room, int way, int kind) {
    const Box3 b = k.box(room);
    const Face f = k.wall(room, across(way));
    if (kind != 3 && clearOfDoor(k, room, way) > 3.4f) {                     // a deep one: rows one walks between
        const float m = 1.25f, e = .1f;
        racks(k, b.u0 + (way == 3 ? m : e), b.u1 - (way == 1 ? m : e), b.v0 + (way == 0 ? m : e), b.v1 - (way == 2 ? m : e), (way & 1) != 0, kind);
    } else {
        rack(k, f, .06f, f.len - .06f, 2.1f, .5f, kind);
        const Face s = k.wall(room, right(way));
        if (s.len > 2.6f) rack(k, s, .55f, s.len - 1.3f, 2.1f, .42f, kind);
    }
    if (kind == 3) {                                            // where the cleaners start their round
        const Face s = k.wall(room, left(way));
        NyPart& q = k.part(s);
        const float x = std::max(1.3f, s.len - 1.0f);
        lathe(q.of(K::Brushed), s.at(x, 0, .35f), { { .14f, 0 }, { .17f, .30f }, { .15f, .30f }, { 0, .06f } }, kSteel, 10);
        rod(q.of(K::Wood), s.at(x, .1f, .33f), s.at(x + .12f, 1.45f, .06f), .013f, .013f, kOak, 6);
        k.spot(s, x - .5f, .7f, FolkAct::Sweep, TowerUse::Clean, "cleaner");
    }
    k.troughs(room, 3.0f, 60);
}

void chessBoard(NyPart& q, const Face& f, float y) {
    Mesh& m = q.of(K::Wood);
    crate(m, f, -.20f, .20f, y, y + .02f, -.20f, .20f, kWalnut, 0);
    for (int i = 0; i < 8; ++i) for (int j = 0; j < 8; ++j) if ((i + j) & 1) bar(m, turnedBack(f), -.18f + .045f * (float)i, -.135f + .045f * (float)i, y + .02f, y + .022f, -.18f + .045f * (float)j, -.135f + .045f * (float)j, kCream, 0);
    for (int i = 0; i < 9; ++i) {                            // a game stopped in the middle
        const float x = -.157f + .045f * (float)((i * 5) % 8), d = -.157f + .045f * (float)((i * 3 + i / 4) % 8);
        lathe(m, f.at(x, y + .022f, d), { { .015f, 0 }, { .007f, .02f }, { .012f, .04f }, { 0, .055f } }, i & 1 ? kBlack * 1.5f : Vec3(.70f, .68f, .62f), 6);
    }
}

} } // namespace pm::nytower
