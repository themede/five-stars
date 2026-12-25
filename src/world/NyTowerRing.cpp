// See NyTowerRooms.h: corridors, the rows of rooms along the windows, the ground floor.
#include "NyTowerRooms.h"
#include <cmath>

namespace pm { namespace nytower {
using namespace nymesh;
using namespace towercore;

Ring ringed(Storey& k, const RoomLook& hall, const char* name, float side) {
    Ring r;
    const float free_ = std::min(k.cu - kHalfU - k.U0, k.U1 - k.cu - kHalfU) - kPart;       // from the core to the windows at its ends
    r.ends = free_ - kHall - side;
    if (r.ends < 3.2f) r.ends = free_ - kHall > 3.4f ? 0.0f : -1.0f;                          // too thin for a room: none
    r.front = k.corridors(hall, name, r.ends);
    r.back = r.front + 1;
    const float a = kHalfU + (r.ends >= 0 ? r.ends + kHall : 0);
    r.u0 = k.cu - a; r.u1 = k.cu + a; r.v0 = k.core0 - kHall; r.v1 = k.core1 + kHall;
    if (r.ends >= 0) { r.left = r.front + 2; r.right = r.front + 3; }
    return r;
}

std::vector<Bay> row(const Storey& k, const Ring& r, int s, float want) {
    if (s & 1) return k.bays(s, want, r.v0, r.v1);
    // The rooms at the corners reach round the end of the corridor to have a door on it.
    const float a = k.pier(s, r.u0 + 2.2f), b = k.pier(s, r.u1 - 2.2f);
    std::vector<Bay> all;
    auto add = [&](const std::vector<Bay>& some) { all.insert(all.end(), some.begin(), some.end()); };
    if (b - a < 2.4f) return k.bays(s, want);
    add(k.bays(s, 1e6f, -1e9f, a));
    add(k.bays(s, want, a, b));
    add(k.bays(s, 1e6f, b, 1e9f));
    return all;
}
int slot(Storey& k, const Ring& r, const Bay& b, const RoomLook& l, const char* name, float deep) {
    float in = 0;
    switch (b.wall) {
    case 0:  in = r.v0 - kPart; if (deep > 0) in = std::min(in, k.V0 + deep); break;
    case 2:  in = r.v1 + kPart; if (deep > 0) in = std::max(in, k.V1 - deep); break;
    case 1:  in = r.u1 + kPart; if (deep > 0) in = std::max(in, k.U1 - deep); break;
    default: in = r.u0 - kPart; if (deep > 0) in = std::min(in, k.U0 + deep); break;
    }
    Bay q = b;
    if (b.wall & 1) {                                          // between the rows, not into them
        q.a = std::max(q.a, r.v0); q.b = std::min(q.b, r.v1);
        if (std::fabs(b.a - r.v0) < 1.3f) q.a = r.v0;
        if (std::fabs(b.b - r.v1) < 1.3f) q.b = r.v1;
    }
    return k.roomOn(q, in, l, name);
}
float doorAt(const Storey& k, const Ring& r, const Bay& b, float where) {
    float lo = b.a, hi = b.b;
    if (b.wall & 1) {
        if (r.ends < 0) {                                      // only the ends of the two corridors reach it
            const bool front = b.a < r.v0 + kHall - 1.2f;
            lo = front ? r.v0 : r.v1 - kHall; hi = lo + kHall;
            return .5f * (lo + hi);
        }
        lo = std::max(lo, r.v0); hi = std::min(hi, r.v1);
    } else { lo = std::max(lo, r.u0); hi = std::min(hi, r.u1); }
    (void)k;
    return clampf(lerpf(lo, hi, where), lo + .72f, std::max(lo + .72f, hi - .72f));
}
Suite suite(Storey& k, const Ring& r, const Bay& b, const RoomLook& outer, const RoomLook& in_, const char* name, float pd, float want, const DoorSpec& door, const DoorSpec& through) {
    Suite s;
    const bool lengthwise = (b.wall & 1) == 0;
    const float deep = b.wall == 0 ? r.v0 - kPart - k.V0 : b.wall == 2 ? k.V1 - r.v1 - kPart : b.wall == 1 ? k.U1 - r.u1 - kPart : r.u0 - kPart - k.U0;
    if (deep < pd + 2.6f) {
        s.outer = slot(k, r, b, outer, name);
        k.door(s.outer, across(b.wall), doorAt(k, r, b), door);
        return s;
    }
    const float cut = deep - pd - .5f * kPart;
    // The outer room, `cut` deep from the corridor.
    Bay q = b;
    if (!lengthwise) { q.a = std::max(q.a, r.v0); q.b = std::min(q.b, r.v1); }
    switch (b.wall) {
    case 0:  s.outer = k.room(q.a, q.b, r.v0 - kPart - cut, r.v0 - kPart, outer, name); break;
    case 2:  s.outer = k.room(q.a, q.b, r.v1 + kPart, r.v1 + kPart + cut, outer, name); break;
    case 1:  s.outer = k.room(r.u1 + kPart, r.u1 + kPart + cut, q.a, q.b, outer, name); break;
    default: s.outer = k.room(r.u0 - kPart - cut, r.u0 - kPart, q.a, q.b, outer, name); break;
    }
    k.door(s.outer, across(b.wall), doorAt(k, r, b), door);
    std::vector<Bay> parts = k.bays(b.wall, want, q.a, q.b);
    if (!parts.empty()) { parts.front().a = q.a; parts.back().b = q.b; }
    for (const Bay& p : parts) {
        const float in = pd - .5f * kPart;
        const int o = k.roomOn(p, b.wall == 0 ? k.V0 + in : b.wall == 2 ? k.V1 - in : b.wall == 1 ? k.U1 - in : k.U0 + in, in_, "Office");
        const float w = p.b - p.a;
        k.door(o, across(b.wall), p.a + .72f, through);
        if (w > 2.9f) k.pane(o, across(b.wall), p.a + 1.5f, p.b - .25f, 1.0f, 2.2f, through.casing, std::max(1, (int)((w - 1.75f) / .8f)));
        s.inner.push_back(o);
    }
    return s;
}
Inner innerRooms(Storey& k, const Ring& r, const RoomLook& l, const char* left, const char* right) {
    Inner i;
    if (r.ends < 3.0f) return i;
    i.left = k.room(r.u0 + kHall + kPart, k.cu - kHalfU, k.core0 + kPart, k.core1 - kPart, l, left);
    i.right = k.room(k.cu + kHalfU, r.u1 - kHall - kPart, k.core0 + kPart, k.core1 - kPart, l, right);
    return i;
}

// ------------------------------------------------------------- ground floor ---
void streetFront(Storey& k, int room, const Vec3& frame) {
    const Box3 b = k.box(room);
    for (const TowerFront& q : towerFront(k.t)) {
        if (q.a < b.u0 + .02f || q.b > b.u1 - .02f) continue;
        if (q.door) {
            DoorSpec d;
            d.look = TowerDoorLook::Glass; d.wide = q.b - q.a; d.high = q.y1; d.casing = frame;
            k.door(room, 0, .5f * (q.a + q.b), d);
        } else k.pane(room, 0, q.a, q.b, q.y0, q.y1, frame, std::max(1, (int)std::lround((q.b - q.a) / 1.6f)));
    }
}
// The nearest pier of the street front: where a wall between two rooms meets it.
static float frontPier(const TowerAt& t, float u) {
    const std::vector<TowerFront> all = towerFront(t);
    float best = u, gap = 1e9f;
    for (size_t i = 0; i + 1 < all.size(); ++i) {
        const float c = .5f * (all[i].b + all[i + 1].a);
        if (all[i + 1].a - all[i].b > .5f && std::fabs(c - u) < gap) { gap = std::fabs(c - u); best = c; }
    }
    return best;
}
GroundPlan groundFloor(Storey& k, const GroundLook& l, const std::vector<const char*>& backRooms) {
    GroundPlan g;
    const float mid = .5f * k.t.plan.w;
    float a = frontPier(k.t, mid - .5f * l.lobbyWide), b = frontPier(k.t, mid + .5f * l.lobbyWide);
    a = std::min(a, k.cu - kHalfU - .2f); b = std::max(b, k.cu + kHalfU + .2f);
    a = std::min(a, frontPier(k.t, a)); b = std::max(b, frontPier(k.t, b));
    const bool sides = a - k.U0 > 3.0f && k.U1 - b > 3.0f;
    if (!sides) { a = k.U0 - .5f * kPart; b = k.U1 + .5f * kPart; }
    g.lobby = k.room(a + .5f * kPart, b - .5f * kPart, k.V0, k.core0, l.lobby, "Lobby");
    streetFront(k, g.lobby, l.metal);
    const float hall0 = k.core1, hall1 = k.core1 + kHall;
    if (sides) {
        g.left = k.room(k.U0, a - .5f * kPart, k.V0, hall0 - kPart, l.leftLook, l.left);
        g.right = k.room(b + .5f * kPart, k.U1, k.V0, hall0 - kPart, l.rightLook, l.right);
        for (int r : { g.left, g.right }) streetFront(k, r, l.metal);
        k.opening(g.left, 1, k.V0 + 2.2f, k.V0 + 4.6f, 2.6f, l.metal);
        k.opening(g.right, 3, k.V0 + 2.2f, k.V0 + 4.6f, 2.6f, l.metal);
    }
    g.hall = k.room(k.U0, k.U1, hall0, hall1, l.hall, "Back hall");
    // Behind it: the dock on the right when there is a side door, the others in order from the left.
    const float back0 = hall1 + kPart;
    float end = k.U1;
    float v0 = 0, v1 = 0;
    DoorSpec d;
    d.look = TowerDoorLook::Steel; d.casing = kIron * 2.0f;
    if (towerSideDoor(k.t, v0, v1)) {
        g.dock = k.room(k.U1 - 11.0f, k.U1, back0, k.V1, l.back, "Loading dock");
        end = k.U1 - 11.0f - kPart;
        k.opening(g.dock, 1, v0, v1, kSideDoorHigh, kIron * 2.0f);
        d.wide = 1.3f; d.label = "DOCK";
        k.door(g.dock, 0, k.U1 - 8.5f, d);
        d.wide = .95f;
    }
    const int n = (int)backRooms.size();
    for (int i = 0; i < n; ++i) {
        const float x0 = lerpf(k.U0, end, (float)i / (float)n) + (i ? .5f * kPart : 0), x1 = lerpf(k.U0, end, (float)(i + 1) / (float)n) - (i + 1 < n ? .5f * kPart : 0);
        const int r = k.room(x0, x1, back0, k.V1, l.back, backRooms[(size_t)i]);
        d.label = backRooms[(size_t)i];
        k.door(r, 0, x0 + 1.0f, d);
        g.back.push_back(r);
    }
    // Two house fronts' worth of corridor needs a few lights.
    for (float u = k.U0 + 3; u < k.U1 - 1; u += 6.0f) tubes(k.w, u, k.box(g.hall).y1, .5f * (hall0 + hall1), 1.3f, true, 60);
    return g;
}

// ---------------------------------------------------------------- corridors ---
void alarmPoint(Storey& k, const Face& f, float x) {
    NyPart& q = k.part(f);
    Mesh& m = q.of(K::Metal);
    bar(m, f, x - .07f, x + .07f, 1.32f, 1.50f, 0, .05f, kRed, 0);
    bar(m, f, x - .045f, x + .045f, 1.38f, 1.41f, .05f, .065f, kPaper, 0);
    written(m, f, x, 1.44f, .026f, .11f, "FIRE", .052f, kPaper);
    extinguisher(k.w, f, x + .42f);
    k.act(f, x, .55f, TowerAct::AlarmPull, "Pull the fire alarm", 0, .55f);
    k.act(f, x + .42f, .60f, TowerAct::Extinguisher, "Take the extinguisher", 0, .5f);
}
void waterCooler(Storey& k, const Face& f, float x) {
    NyPart& q = k.part(shifted(f, x));
    Mesh& m = q.of(K::Metal);
    bar(m, f, x - .16f, x + .16f, 0, .98f, .02f, .34f, kPaper, kNoFoot);
    lathe(m, f.at(x, .98f, .18f), { { .06f, 0 }, { .13f, .06f }, { .135f, .34f }, { .05f, .40f }, { 0, .40f } }, Vec3(.32f, .50f, .62f), 12);
    for (float e : { -.05f, .05f }) bar(m, f, x + e - .012f, x + e + .012f, .82f, .86f, .34f, .38f, e < 0 ? kNavy * 3.0f : kRed, 0);
    k.solid(f, x - .16f, x + .16f, 0, 1.3f, 0, .36f, Surface::Metal);
    k.act(f, x, .75f, TowerAct::Wash, "Drink from the cooler", 1, .8f);
    k.spot(f, x + .45f, .55f, FolkAct::Cup, TowerUse::Chat, "somebody at the cooler");
    k.spot(f, x - .50f, .70f, FolkAct::Talk, TowerUse::Chat, "somebody at the cooler");
}

void dressHalls(Storey& k, const Ring& r, const HallLook& l) {
    const Box3 a = k.box(r.front), b = k.box(r.back);
    for (int hall : { r.front, r.back }) {
        const Box3& h = k.box(hall);
        const float len = h.u1 - h.u0;
        const int n = std::max(2, (int)std::lround(len / 4.6f));
        if (l.lights) for (int i = 0; i < n; ++i) globe(k.w, h.u0 + len * ((float)i + .5f) / (float)n, h.y1, .5f * (h.v0 + h.v1), .13f, i % 2 == 0 ? 62.0f : 0.0f, .16f);
        // On the core's side, between the doors that are always in the same places.
        const int in = hall == r.front ? 2 : 0;
        const Face f = k.wall(hall, in);
        const float ex = k.x(hall, in, k.cu + (hall == r.front ? 4.4f : -5.2f));
        alarmPoint(k, f, ex);
        if (l.notice) board(k.w, f, k.x(hall, in, k.cu + (hall == r.front ? 7.6f : 3.6f)), 1.05f, 1.1f, .75f, false);
        if (l.cooler && hall == r.front) waterCooler(k, f, k.x(hall, in, k.cu - 5.3f));
        if (l.pictures) painting(k.w.h, f, k.x(hall, in, k.cu + (hall == r.front ? 5.8f : -7.3f)), 1.25f, .7f, .55f, k.n & 1 ? Picture::Harbour : Picture::Hills, l.metal);
        // Which way is out.
        NyPart& q = k.part(f);
        const float sx = k.x(hall, in, k.cu + (hall == r.front ? -.5f * (-kStairA0 - kStairA1) : .5f * (kStairB0 + kStairB1)));
        bar(q.of(K::Metal), f, sx - .24f, sx + .24f, 2.36f, 2.54f, 0, .06f, kPaper, 0);
        letters(q.glow, f, sx, 2.40f, .10f, "EXIT", .066f, kNeonRed * .7f);
        k.spot(k.at(h.u0 + .3f * len, .5f * (h.v0 + h.v1), kToRight), 0, 0, FolkAct::Sweep, TowerUse::Clean, "cleaner");
        k.spot(k.at(h.u0 + .7f * len, .5f * (h.v0 + h.v1), kToLeft), 0, 0, FolkAct::Stand, TowerUse::Patrol, "night guard");
    }
    for (int side : { r.left, r.right }) if (side >= 0) {
        const Box3& h = k.box(side);
        globe(k.w, .5f * (h.u0 + h.u1), h.y1, .5f * (h.v0 + h.v1), .13f, 55, .16f);
    }
    (void)a; (void)b;
}

} } // namespace pm::nytower
