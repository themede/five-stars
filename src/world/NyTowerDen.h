// =============================================================================
//  NyTowerDen.h - rooms written as one sees them from their door. For the newspaper
//  (NyTowerPaper, NyTowerPress) and the studios (NyTowerStudio, NyTowerRecords).
//
//  A Den has x to the right of who comes in and z away from the door, so the same
//  darkroom fits the front, the back and the sides of a tower. A storey is then a list
//  of what lies along each of its walls:
//
//      strip(k, r, 2, l.door, { { 1, "Studio", studio, &l.dark }, { 2, "Props", props, &l.plain } });
//
//  A room keeps 1.2 m free along the wall with its door: the door may be anywhere in it.
// =============================================================================
#pragma once
#include "NyTowerRooms.h"
#include <cctype>
#include <cmath>

namespace pm { namespace nytower {

enum Toward { ToDoor = 0, ToRight, ToFar, ToLeft };

constexpr float kLining = .24f;

struct Den {
    Storey& k;
    int     room, way, sun;                          // the wall with the door, the one with the windows
    float   w, d;                                    // across, and from the door to the far wall
    float   gl = 0, gr = 0;                          // how far the sides stand in front of the windows behind them
    Face    f;                                       // the far wall: x as here, d toward the door

    Den(Storey& storey, int r, int door, int windows = -1, bool lined = false)
        : k(storey), room(r), way(door), sun(windows < 0 ? across(door) : windows), w(0), d(0), f(storey.wall(r, across(door))) {
        if (lined) { gl = windowed(way + 3) ? kLining : 0; gr = windowed(way + 1) ? kLining : 0; f.o = f.o + f.r * gl; f.len -= gl + gr; }
        w = f.len;
        d = wideOf(storey, r, door + 1);
    }
    Face farWall() const { return f; }
    bool windowed(int wall) const {
        const Box3 b = k.box(room);
        switch (wall & 3) { case 0: return b.v0 < k.V0 + .5f; case 1: return b.u1 > k.U1 - .5f; case 2: return b.v1 > k.V1 - .5f; default: return b.u0 < k.U0 + .5f; }
    }
    Face left() const { return shifted(k.wall(room, (way + 3) & 3), 0, gl); }   // x = 0 at the door
    Face right() const { return shifted(k.wall(room, (way + 1) & 3), 0, gr); }  // x = 0 at the far wall
    Face front() const { Face w1 = shifted(k.wall(room, way), gr, 0); w1.len = w; return w1; }   // the door's own; x = 0 on the right
    Vec3 p(float x, float y, float z) const { return f.at(x, y, d - z); }
    Face at(float x, float z, int looks) const {
        const Vec3 n = looks == ToDoor ? f.n : looks == ToRight ? f.r : looks == ToFar ? f.n * -1.0f : f.r * -1.0f;
        return { p(x, 0, z), cross(n, kUp), n, 0 };
    }
    float high() const { return k.ceiling(room); }
    // The rectangle in the plan's coordinates, for what is laid by those.
    Box3 span(float x0, float x1, float z0, float z1) const {
        const Vec3 a = k.t.inPlan(p(x0, 0, z0)), b = k.t.inPlan(p(x1, 0, z1));
        return { std::min(a.x, b.x), std::max(a.x, b.x), k.y, k.y + 3, std::min(a.z, b.z), std::max(a.z, b.z) };
    }
    float turnOf(int looks) const {
        const Vec3 n = at(0, 0, looks).n;
        return std::atan2(dot(n, k.t.plan.r), -dot(n, k.t.plan.in));
    }
    void lamp(float x, float up, float z, float power, float range, const Vec3& col = kWarm) const { k.w.h.lamp(p(x, up, z), power, range, col); }
    void troughs(float step = 3.0f, float power = 75) const { k.troughs(room, step, power, k.box(room).u1 - k.box(room).u0 > k.box(room).v1 - k.box(room).v0); }
    void spots(float step = 2.2f, float power = 70, const Vec3& col = kWarm) const { k.spots(room, step, power, col); }
    void dish(float x, float z, float power, const Vec3& shade, float drop = .7f) const { const Vec3 q = k.t.inPlan(p(x, 0, z)); nyciv::dish(k.w, q.x, k.box(room).y1, q.z, power, shade, drop); }
    void rug(float x0, float x1, float z0, float z1, const Vec3& field, const Vec3& border) const { const Box3 b = span(x0, x1, z0, z1); nyciv::rug(k.w, b.u0, b.u1, b.v0, b.v1, k.y + .012f, field, border); }
    void racks(float x0, float x1, float z0, float z1, bool alongX, int kind) const { const Box3 b = span(x0, x1, z0, z1); nytower::racks(k, b.u0, b.u1, b.v0, b.v1, alongX == ((way & 1) == 0), kind); }
    int  desks(float x0, float x1, float z0, float z1, int looks, const DeskField& l) const { const Box3 b = span(x0, x1, z0, z1); return deskField(k, b.u0, b.u1, b.v0, b.v1, turnOf(looks), l); }
};
using Furnish = std::function<void(const Den&)>;

inline TowerSpot& at(TowerSpot& s, float from, float to, float table = 0) { s.from = from; s.to = to; s.table = table; return s; }

// One room of a row: how wide against its neighbours, its name (the sign on its door too),
// what is in it. A deep one is cut in two, with an outer room towards the corridor, unless
// it is `whole`: made for all the depth there is.
struct Put {
    float           wide = 1;
    const char*     name = "";
    Furnish         make;
    const RoomLook* look = nullptr;
    int             doors = 1;
    bool            locked = false, whole = false;
    bool            lined = false;                   // at a corner: a wall before the side windows, for what hangs on both sides
    int             more = 2;                        // what gathers in it: nothing, along the walls only, in the open as well (Settler)
    int             outer = -1;                      // which outer room; any for work if not said
};
inline Put whole(Put p) { p.whole = true; return p; }
inline Put lined(Put p) { p.lined = true; return p; }
inline Put bare(Put p) { p.more = 0; return p; }
inline Put edges(Put p) { p.more = 1; return p; }
inline Put home(Put p) { p.outer = 4; return p; }

inline DoorSpec signedDoor(const DoorSpec& d, const char* name, bool locked, char (&text)[24]) {
    size_t i = 0;
    for (; name[i] && i < sizeof text - 1; ++i) text[i] = (char)std::toupper((unsigned char)name[i]);
    text[i] = 0;
    DoorSpec q = d;
    q.label = text; q.locked = locked;
    return q;
}

// What one passes through on the way in. There may be a door anywhere in its front and far
// walls and close to the front in its sides. At the end of the tower one side is windows:
// what hangs or stands high goes to the other.
enum Outer { Secretary = 0, Files, Typists, Coats, Closet };
inline void outerRoom(const Den& e, int kind) {
    const bool lit = e.windowed(e.way + 3), dark = !e.windowed(e.way + 1);
    const Face l = lit ? e.right() : e.left(), r = lit ? e.left() : e.right();       // l: the side without windows
    const float a = 1.55f, b = e.d - 1.25f, m = .5f * (a + b);                    // the free part of a side, from the front
    auto onL = [&](float x) { return lit ? e.d - x : x; };
    auto onR = [&](float x) { return lit ? x : e.d - x; };
    const bool high = dark && !lit;                                             // no windows on either side
    if (e.w < 3.6f || b - a < 1.2f) kind = kind == Closet ? Closet : Coats;
    const int files = std::max(1, (int)((b - a) / .47f));
    if (kind == Secretary) {                                                    // somebody to get past
        const Face s = e.at(.5f * e.w, 1.75f, ToDoor);
        desk(e.k.w, s, 1.5f, Desk::Clerk, true);
        deskChair(e.k.w, shifted(s, 0, -1.22f), kLeather);
        TowerSpot& t = e.k.spot(shifted(s, 0, -1.22f), 0, 0, FolkAct::SitType, TowerUse::Work, "secretary");
        t.table = .76f; t.from = 9; t.to = 18;
        for (float x = a + .3f; x < b; x += .66f) {
            const Face c = shifted(l, onL(x), .42f);
            chair(e.k.part(c), c, Seat::Slat, kOak);
            if (x < a + .9f) e.k.spot(c, 0, 0, FolkAct::SitPaper, TowerUse::Wait, "waiting");
        }
        painting(e.k.w.h, l, onL(m), 1.3f, .9f, .65f, (Picture)e.k.g.n(7), kWalnut);
        cabinets(e.k.w, r, std::min(onR(a), onR(b)) + .1f, files, kSage);
    } else if (kind == Files) {                                                 // paper, and a table to look for it on
        cabinets(e.k.w, l, std::min(onL(a), onL(b)), files, kSage);
        cabinets(e.k.w, r, std::min(onR(a), onR(b)), files, kSage);
        const Face t = e.at(.5f * e.w, .5f * e.d, ToDoor);
        const float half = std::min(1.2f, .5f * e.w - 1.7f);
        if (half > .4f) {
            buffet(e.k.w, shifted(t, 0, .35f), -half, half, .92f, .7f, K::Wood, kOak, kOak * 1.2f, 3);
            papers(e.k.part(t).of(K::Plaster), t, -.3f * half, .92f, 0, 6, (uint32_t)e.room);
            at(e.k.spot(t, .2f * half, .72f, FolkAct::Counter, TowerUse::Work, "file clerk", true), 9, 17, .92f);
        }
    } else if (kind == Typists) {                                               // two at machines, side by side
        for (float x : { .30f, .70f }) {
            const Face s = e.at(x * e.w, 1.75f, ToDoor);
            desk(e.k.w, s, 1.3f, Desk::Steel, true);
            deskChair(e.k.w, shifted(s, 0, -1.22f), kSlate);
            TowerSpot& t = e.k.spot(shifted(s, 0, -1.22f), 0, 0, FolkAct::SitType, TowerUse::Work, "typist");
            t.table = .76f; t.from = 9; t.to = 17.5f;
        }
        board(e.k.w, l, onL(m), 1.1f, std::min(1.8f, b - a), .9f, false);
    } else if (kind == Closet) {                                                // at home: a wardrobe, a chest with a glass over it
        const float x0 = std::min(onL(a), onL(b)), x1 = std::max(onL(a), onL(b)), x = onR(m), half = std::min(.8f, .5f * (b - a));
        NyPart& q = e.k.part(shifted(l, .5f * (x0 + x1)));
        const int doors = std::max(2, (int)((x1 - x0) / .55f));
        crate(q.of(K::Wood), l, x0, x1, 0, 2.3f, 0, .56f, kWalnut * 1.5f, kNoFoot);
        for (int i = 0; i < doors; ++i) {
            const float u = lerpf(x0, x1, (float)i / (float)doors), v = lerpf(x0, x1, (float)(i + 1) / (float)doors);
            bar(q.of(K::Wood), l, u + .02f, v - .02f, .10f, 2.22f, .56f, .575f, kWalnut * 1.9f, 0);
            const float h = i & 1 ? u + .07f : v - .07f;
            bar(q.of(K::Metal), l, h - .01f, h + .01f, 1.0f, 1.16f, .575f, .60f, kBrass, 0);
        }
        e.k.solid(l, x0, x1, 0, 2.3f, 0, .58f);
        if (e.w > 2.6f) {
            buffet(e.k.w, shifted(r, 0, .46f), x - half, x + half, .86f, .44f, K::Wood, kWalnut * 1.7f, kWalnut * 2, 3);
            if (high) mirrorOn(e.k.w, r, x - .4f, x + .4f, 1.05f, 2.0f, kGold);
            lathe(e.k.part(shifted(r, x)).of(K::Plaster), r.at(x + .5f * half, .86f, .22f), { { .06f, 0 }, { .10f, .12f }, { .05f, .24f }, { .07f, .28f }, { 0, .26f } }, kSage * 1.4f, 12);
        }
        e.spots(2.2f, 55);
        return;
    } else {                                                                    // a bench, coats, something green
        bench(e.k.w, l, std::min(onL(a), onL(b)), std::max(onL(a), onL(b)), kOak, true);
        e.k.spot(l, onL(m), .32f, FolkAct::SitPhone, TowerUse::Wait, "waiting");
        painting(e.k.w.h, l, onL(m), 1.35f, std::min(1.0f, b - a), .7f, (Picture)e.k.g.n(7), kWalnut);
        if (e.w > 2.6f && high) for (int i = 0; i < 5; ++i) {
            const float x = onR(b) + .2f + (b - a - .4f) * (float)i / 4.0f;
            NyPart& q = e.k.part(shifted(r, x));
            rod(q.of(K::Metal), r.at(x, 1.72f, .02f), r.at(x, 1.75f, .12f), .012f, .012f, kBrass, 5);
            if (i % 2 == 0) block(q.of(K::Plaster), r.at(x, 1.22f, .10f), r.r * .17f, kUp * .46f, r.n * .06f, i ? kNavy * 1.6f : kLeather * 1.5f);
        }
        else if (e.w > 2.6f) for (float t : { a + .3f, b - .3f }) shrub(e.k.w, r.at(onR(t), 0, .45f), 1.3f, .28f, kSlate, kLeafCol);
        if (e.w > 5) { const Vec3 c = e.k.t.inPlan(e.p(.55f * e.w, 0, .5f * e.d)); lowTable(e.k, c.x, c.z, .5f, .35f, kWalnut * 1.6f); }
    }
    e.troughs(3, 60);
}

// ---------------------------------------------------------------- what gathers ---
// These towers are deep and their rooms large: a room with its own things in it is still
// half empty. Where nothing stands and nobody passes, what people bring with them does:
// low shelves, chairs by the wall, a plant, and, in the open, somewhere to sit down.
class Settler {
public:
    Settler(const Den& den, int how) : e(den) {
        const TowerStorey& o = e.k.out;
        for (const auto& s : e.k.w.s.out.solids) if (s.center.y + s.half.y > e.k.y + .03f && s.center.y - s.half.y < e.k.y + 2.0f) keep(s.center, s.half.x, s.half.z);
        for (const TowerSpot& s : o.spots) keep(s.pos, .50f, .50f);
        for (const TowerDo& s : o.dos) keep(s.pos, .60f, .60f);
        if (how > 1) for (int i = 0; i < std::min(6, std::max(2, (int)(e.w * e.d / 48))); ++i) if (!open(i)) break;
        for (const Face& f : { e.left(), e.right(), e.farWall() }) wall(f);
    }
private:
    struct Rect { float x0, x1, z0, z1; };
    const Den&        e;
    std::vector<Rect> m_taken;

    static Rect rect(const Vec3& a, const Vec3& b, float more = 0) { return { std::min(a.x, b.x) - more, std::max(a.x, b.x) + more, std::min(a.z, b.z) - more, std::max(a.z, b.z) + more }; }
    static bool meet(const Rect& a, const Rect& b) { return a.x0 < b.x1 && b.x0 < a.x1 && a.z0 < b.z1 && b.z0 < a.z1; }
    void keep(const Vec3& c, float hx, float hz) {
        const Rect r{ c.x - hx, c.x + hx, c.z - hz, c.z + hz };
        if (meet(r, rect(e.p(0, 0, 0), e.p(e.w, 0, e.d), .05f))) m_taken.push_back(r);
    }
    bool clear(const Rect& r) const {
        for (const Rect& t : m_taken) if (meet(t, r)) return false;
        return true;
    }
    // In the middle of the largest hole: a carpet with two chairs on it, or a table to work at.
    bool open(int turn) {
        const float half = 1.45f, way = .80f;
        float best = 1e9f; Vec3 at_{ 0, -1, 0 };
        for (float z = 1.5f + half; z < e.d - half - .5f; z += .4f) for (float x = half + .9f; x < e.w - half - .9f; x += .4f) {
            const float far_ = std::fabs(x - .5f * e.w) + std::fabs(z - .5f * e.d);
            if (far_ < best && clear(rect(e.p(x - half, 0, z - half), e.p(x + half, 0, z + half), way))) { best = far_; at_ = Vec3(x, 0, z); }
        }
        if (at_.y < 0) return false;
        const Face t = e.at(at_.x, at_.z, ToDoor);
        if ((turn + e.room + e.k.n) % 3 == 0) {
            buffet(e.k.w, shifted(t, 0, .45f), -1.0f, 1.0f, .75f, .9f, K::Wood, kOak * .9f, kOak * 1.2f, 2);
            for (int i = 0; i < 3; ++i) papers(e.k.part(t).of(K::Plaster), t, -.6f + .6f * (float)i, .755f, i & 1 ? .15f : -.12f, 4, (uint32_t)(e.room * 5 + i));
            for (float s : { -.5f, .5f }) for (float d : { -1.0f, 1.0f }) {
                const Face c = d > 0 ? turnedBack(shifted(t, s, .82f)) : shifted(t, s, -.82f);
                chair(e.k.part(c), c, Seat::Slat, kOak);
                if (s * d > 0) { TowerSpot& p = e.k.spot(c, 0, 0, d > 0 ? FolkAct::SitRead : FolkAct::SitTalk, TowerUse::Meet, "talking it over"); p.table = .75f; p.from = 10; p.to = 17; }
            }
        } else {
            static const Vec3 cloth[4] = { { .30f, .12f, .06f }, { .12f, .24f, .20f }, { .14f, .20f, .32f }, { .40f, .30f, .14f } };
            const Vec3 c0 = e.k.g.of(cloth);
            e.rug(at_.x - half, at_.x + half, at_.z - 1.1f, at_.z + 1.1f, c0 * 1.1f, kGold * .7f);
            const Vec3 g = e.k.t.inPlan(t.o);
            lowTable(e.k, g.x, g.z, .32f, .32f, kWalnut * 1.6f);
            for (float s : { -1.0f, 1.0f }) {
                const Face c = e.at(at_.x + s * .95f, at_.z, s < 0 ? ToRight : ToLeft);
                chair(e.k.part(c), c, Seat::Club, c0 * 1.3f);
                e.k.solid(c, -.36f, .36f, 0, .45f, -.36f, .36f);
                if (s < 0 || e.k.g.chance(.4f)) { TowerSpot& p = e.k.spot(c, 0, .05f, s < 0 ? FolkAct::SitPaper : FolkAct::SitTalk, TowerUse::Chat, "taking five minutes"); p.from = 11; p.to = 18; }
            }
        }
        m_taken.push_back(rect(e.p(at_.x - half, 0, at_.z - half), e.p(at_.x + half, 0, at_.z + half)));
        return true;
    }
    // None of it is higher than a window sill, so it may stand anywhere.
    void wall(const Face& f) {
        static const float wide[5] = { 1.5f, 1.9f, .7f, 1.4f, 1.8f }, deep[5] = { .36f, .62f, .7f, .50f, .50f };
        for (float x = .35f; x < f.len - .8f; x += .3f) {
            const int kind = e.k.g.n(5);
            const float a = x, b = x + wide[kind];
            if (b > f.len - .2f || !clear(rect(f.at(a - .15f, 0, .06f), f.at(b + .15f, 0, deep[kind] + .85f)))) continue;
            const Vec3 q0 = f.at(a - .2f, 0, 0), q1 = f.at(b + .2f, 0, deep[kind]);
            if (meet(rect(q0, q1), rect(e.p(-1, 0, -1), e.p(e.w + 1, 0, 1.75f)))) continue;           // a door may open there
            const float c = .5f * (a + b);
            NyPart& q = e.k.part(shifted(f, c));
            if (kind == 0) {
                books(e.k.w.h, f, a, b, 0, 2, .36f, .05f, kOak);
                lathe(q.of(K::Plaster), f.at(a + .3f, .80f, .17f), { { .06f, 0 }, { .10f, .09f }, { .05f, .22f }, { .07f, .25f }, { 0, .23f } }, kSage * 1.4f, 11);
            } else if (kind == 1) {
                for (float s : { -.62f, .62f }) { const Face o = shifted(f, c + s, .36f); chair(e.k.part(o), o, Seat::Slat, kWalnut * 1.8f); if (s < 0) { TowerSpot& p = e.k.spot(o, 0, 0, FolkAct::SitPhone, TowerUse::Wait, "waiting"); p.from = 10; p.to = 17; } }
                crate(q.of(K::Wood), f, c - .24f, c + .24f, .46f, .50f, .10f, .54f, kWalnut * 1.8f, 0);
                for (float u : { -.2f, .2f }) for (float d : { .14f, .50f }) beam(q.of(K::Wood), f.at(c + u, 0, d), f.at(c + u, .46f, d), .018f, kWalnut * 1.5f);
                papers(q.of(K::Plaster), f, c, .502f, .32f, 3, (uint32_t)(e.room + (int)(x * 10)));
            } else if (kind == 2) shrub(e.k.w, f.at(c, 0, .36f), e.k.g.in(1.0f, 1.5f), .28f, e.k.g.chance(.5f) ? kSlate : kCopper, kLeafCol);
            else if (kind == 3) {
                buffet(e.k.w, shifted(f, 0, .48f), a, b, .78f, .46f, K::Wood, kSage * .9f, kOak * 1.2f, 3);
                for (int i = 0; i < 2; ++i) crate(q.of(K::Plaster), f, a + .2f + .5f * (float)i, a + .55f + .5f * (float)i, .78f, .92f + .06f * (float)i, .10f, .38f, i ? kCard : kPaper * .8f, 0);
            } else for (int i = 0; i < 3; ++i) {                                // boxes nobody has unpacked
                const float u = a + .32f + .57f * (float)i, h = .30f + .08f * (float)((i * 2 + e.room) % 3);
                crate(q.of(K::Plaster), f, u - .24f, u + .24f, 0, h, .06f, .46f, kCard * (.9f + .1f * (float)(i % 2)), kNoFoot);
                crate(q.of(K::Plaster), f, u - .03f, u + .03f, h, h + .002f, .06f, .46f, kOak * 1.4f, 0);
                if (i == 1) crate(q.of(K::Plaster), f, u - .20f, u + .16f, h, h + .26f, .08f, .40f, kCard, 0);
                e.k.solid(f, u - .24f, u + .24f, 0, h, .06f, .46f);
            }
            m_taken.push_back(rect(q0, q1));
            x = b + e.k.g.in(.5f, 1.8f);
        }
    }
};

// The rooms of a Put on the front or the back of the tower.
struct Cell { int room = -1, outer = -1; };                                     // `outer` is the one at the corridor; the same if it is whole
inline Cell cell(Storey& k, const Ring& r, int wall, float a, float b, const Put& p, const DoorSpec& spec) {
    const float edge = wall ? r.v1 + kPart : r.v0 - kPart, deep = wall ? k.V1 - edge : edge - k.V0;
    Cell c;
    if (p.whole || deep < 11.0f || p.doors > 1) {
        c.room = c.outer = wall ? k.room(a, b, edge, k.V1, *p.look, p.name) : k.room(a, b, k.V0, edge, *p.look, p.name);
        return c;
    }
    const float cut = deep > 14 ? 6.2f : 4.7f;
    RoomLook q = *p.look;
    q.ambient = std::max(q.ambient, .2f);
    c.outer = wall ? k.room(a, b, edge, edge + cut, q, "Outer room") : k.room(a, b, edge - cut, edge, q, "Outer room");
    c.room = wall ? k.room(a, b, edge + cut + kPart, k.V1, *p.look, p.name) : k.room(a, b, k.V0, edge - cut - kPart, *p.look, p.name);
    DoorSpec d = spec;
    d.label = nullptr; d.locked = false;
    k.door(c.room, across(wall), k.g.chance(.5f) ? a + .95f : b - .95f, d);
    return c;
}
inline void furnish(Storey& k, const Cell& c, int wall, const Put& p) {
    const Den e(k, c.room, across(wall), -1, p.lined);
    for (int s = 0; s < 2; ++s) if ((s ? e.gr : e.gl) > 0) {
        const Face w = k.wall(c.room, (e.way + (s ? 1 : 3)) & 3);
        crate(k.part(shifted(w, .5f * w.len)).of(K::Plaster), w, 0, w.len, 0, e.high(), 0, kLining, p.look->f.dress.wall, kNoFoot);
        k.solid(w, 0, w.len, 0, e.high(), 0, kLining);
    }
    p.make(e);
    if (p.more) Settler(e, p.more);
    if (c.outer != c.room) outerRoom(Den(k, c.outer, across(wall)), p.outer < 0 ? k.g.n(4) : p.outer);
}

// Rooms along a whole outer wall, from the windows to the corridor, in the order of the plan.
inline void strip(Storey& k, const Ring& r, int wall, const DoorSpec& spec, const std::vector<Put>& puts) {
    const bool side = (wall & 1) != 0;
    const float lo = side ? r.v0 : k.U0, hi = side ? r.v1 : k.U1;
    // Every room must reach the corridor, which is shorter than the wall.
    const float first = side ? lo + 1.9f : r.u0 + 2.2f, last = side ? hi - 1.9f : r.u1 - 2.2f;
    float all = 0, done = 0, a = lo;
    for (const Put& p : puts) all += p.wide;
    for (size_t i = 0; i < puts.size(); ++i) {
        const Put& p = puts[i];
        done += p.wide;
        const bool end = i + 1 == puts.size();
        float cut = end ? hi : k.pier(wall, clampf(lerpf(lo, hi, done / all), first, last));
        if (!end && cut - a < 1.8f) cut = k.pier(wall, a + 2.6f);
        const Bay b{ i ? a + .5f * kPart : a, end ? cut : cut - .5f * kPart, wall, -1, 0 };
        char text[24];
        const DoorSpec d = signedDoor(spec, p.name, p.locked, text);
        Cell c;
        if (side) c.room = c.outer = slot(k, r, b, *p.look, p.name);
        else c = cell(k, r, wall, b.a, b.b, p, spec);
        for (int n = 0; n < p.doors; ++n) k.door(c.outer, across(wall), doorAt(k, r, b, p.doors > 1 ? .14f + .72f * (float)n / (float)(p.doors - 1) : .3f), d);
        furnish(k, c, wall, p);
        a = cut;
    }
}
// The front as one hall with rooms at its ends. A room at the very end of the tower is
// beyond the corridor: one goes in through the hall. With `glass` one sees from the hall into the rooms next to it.
struct FrontRooms { int hall = -1, left = -1, right = -1; };
inline FrontRooms frontHall(Storey& k, const Ring& r, const DoorSpec& spec, const Put& hall, const Put& left, const Put& right, bool glass) {
    FrontRooms o;
    const float a = k.pier(0, r.u0 - .6f), b = k.pier(0, r.u1 + .6f), v1 = r.v0 - kPart, h = .5f * kPart;
    char text[24];
    o.hall = k.room(a + h, b - h, k.V0, v1, *hall.look, hall.name);
    DoorSpec d = signedDoor(spec, hall.name, hall.locked, text);
    d.wide = std::max(d.wide, 1.5f);
    for (float u : { k.cu - 7.2f, k.cu + 7.4f }) k.door(o.hall, 2, u, d);
    for (int e = 0; e < 2; ++e) {
        const Put& p = e ? right : left;
        const int in = e ? 3 : 1;                                               // the wall towards the hall
        const Cell c = cell(k, r, 0, e ? b + h : k.U0, e ? k.U1 : a - h, p, spec);
        (e ? o.right : o.left) = c.outer;
        k.door(c.outer, in, v1 - .95f, signedDoor(spec, p.name, p.locked, text));
        if (glass) {
            const Box3 m = k.box(c.room);
            k.pane(c.room, in, m.v0 + 1.2f, m.v1 - (c.room == c.outer ? 2.6f : .8f), 1.0f, 2.3f, spec.casing, 4);
        }
        furnish(k, c, 0, p);
    }
    hall.make(Den(k, o.hall, 2));
    return o;
}
// The two rooms without a window beside the core.
inline Inner inside(Storey& k, const Ring& r, const DoorSpec& spec, const Put& left, const Put& right) {
    Inner in;
    if (r.ends < 3.0f) return in;
    in.left = k.room(r.u0 + kHall + kPart, k.cu - towercore::kHalfU, k.core0 + kPart, k.core1 - kPart, *left.look, left.name);
    in.right = k.room(k.cu + towercore::kHalfU, r.u1 - kHall - kPart, k.core0 + kPart, k.core1 - kPart, *right.look, right.name);
    char text[24];
    k.door(in.left, 3, k.cv, signedDoor(spec, left.name, left.locked, text));
    k.door(in.right, 1, k.cv, signedDoor(spec, right.name, right.locked, text));
    left.make(Den(k, in.left, 3));
    right.make(Den(k, in.right, 1));
    return in;
}

// A desk with somebody's place at it. The face is the desk's: who works there looks the same way.
inline Face workplace(Storey& k, const Face& f, Desk kind, bool screen, const char* what, float from = 9, float to = 17.5f, float wide = 1.4f, const Vec3& chair = kLeather) {
    desk(k.w, f, wide, kind, screen);
    const Face seat = shifted(f, 0, kind == Desk::Boss ? -1.42f : -1.22f);
    deskChair(k.w, seat, chair);
    TowerSpot& s = k.spot(seat, 0, 0, FolkAct::SitType, TowerUse::Work, what);
    s.table = .76f; s.tableAt = .40f; s.seat = .48f; s.from = from; s.to = to;
    return seat;
}
// Rooms of NyTowerRooms.h in a list.
inline Furnish office(const OfficeLook& l) { return [l](const Den& e) { privateOffice(e.k, e.room, e.sun, e.way, l); }; }
inline Furnish meeting(const Vec3& wood, const Vec3& cloth, bool screen) { return [=](const Den& e) { meetingRoom(e.k, e.room, e.way, wood, cloth, screen); }; }
inline Furnish store(int kind) { return [kind](const Den& e) { storeRoom(e.k, e.room, e.way, kind); }; }
inline Furnish pantry(const Vec3& doors) { return [doors](const Den& e) { kitchenette(e.k, e.room, e.way, doors); }; }
inline Furnish waiting(const Vec3& cloth, const char* desk) { return [cloth, desk](const Den& e) { waitingRoom(e.k, e.room, e.way, cloth, desk); }; }
inline Furnish changing(const Vec3& col) { return [col](const Den& e) { lockerRoom(e.k, e.room, e.way, col); }; }
inline Furnish plain(void (*make)(Storey&, int, int)) { return [make](const Den& e) { make(e.k, e.room, e.way); }; }

} } // namespace pm::nytower
