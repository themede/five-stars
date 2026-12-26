// =============================================================================
//  NyTowerWing.h - a room written down from its door. For the hospital and the
//  building site, whose rooms lie on all four sides of the core.
//
//  s runs along the wall with the door, from the end the door is at; d goes from that
//  wall into the room. The same words then furnish a room on the avenue and one on the
//  yard, and what is said to stand clear of the door does so in both.
// =============================================================================
#pragma once
#include "NyTowerRooms.h"
#include <cmath>

namespace pm { namespace nytower { namespace wing {        // a name of its own: the newspaper has a Den too

enum class Side { Door, Back, Lo, Hi };                      // Lo: the wall beside the door, Hi: the one far from it
struct Run { Face f; float a, b; float mid() const { return .5f * (a + b); } float len() const { return b - a; } };

struct Den {
    Storey& k;
    int   room, way;
    bool  flip;                                              // the door is at the end with the larger plan coordinate
    float wide, deep;
    Den(Storey& s, int r, int w, bool flip_ = false) : k(s), room(r), way(w), flip(flip_), wide(wideOf(s, r, w)), deep(deepOf(s, r, w)) {}

    int wallAt(Side s) const {
        if (s == Side::Door) return way;
        if (s == Side::Back) return across(way);
        const bool low = (s == Side::Lo) != flip;
        return way & 1 ? (low ? 0 : 2) : (low ? 3 : 1);
    }
    float along(float s) const { const Box3& b = k.box(room); const float lo = way & 1 ? b.v0 : b.u0, hi = way & 1 ? b.v1 : b.u1; return flip ? hi - s : lo + s; }
    float into(float d) const { const Box3& b = k.box(room); return way == 0 ? b.v0 + d : way == 1 ? b.u1 - d : way == 2 ? b.v1 - d : b.u0 + d; }
    float u(float s, float d) const { return way & 1 ? into(d) : along(s); }
    float v(float s, float d) const { return way & 1 ? along(s) : into(d); }
    // On a wall: c counts along s for the door's wall and the one across, along d for the other two.
    float on(Side side, float c) const { return k.x(room, wallAt(side), side == Side::Door || side == Side::Back ? along(c) : into(c)); }
    Face wall(Side side) const { return k.wall(room, wallAt(side)); }
    Face hang(Side side, float c) const { return nyciv::shifted(wall(side), on(side, c)); }
    Run  run(Side side, float a, float b) const { const float p = on(side, a), q = on(side, b); return { wall(side), std::min(p, q), std::max(p, q) }; }
    // Standing free, looking to one of the walls.
    Face at(float s, float d, Side looks) const {
        static const float turn[4] = { kToFront, kToRight, kToBack, kToLeft };
        return k.at(u(s, d), v(s, d), turn[wallAt(looks)]);
    }
    // Windows fill an outer wall: what is tall or hangs goes to the one of the two side walls that has none.
    bool window(Side s) const { const Box3& b = k.box(room); const int w = wallAt(s); return w == 0 ? b.v0 < k.V0 + .1f : w == 1 ? b.u1 > k.U1 - .1f : w == 2 ? b.v1 > k.V1 - .1f : b.u0 < k.U0 + .1f; }
    Side shut() const { return window(Side::Hi) && !window(Side::Lo) ? Side::Lo : Side::Hi; }
    Side other() const { return shut() == Side::Hi ? Side::Lo : Side::Hi; }
    float off(Side side, float c) const { return side == Side::Lo ? c : wide - c; }            // s at c metres from one of those two
    float past(Side side, float c) const { return side == Side::Lo ? std::max(c, 1.95f) : c; }  // and d where the door's leaf does not swing
    void door(float s, const DoorSpec& d) const { k.door(room, way, along(s), d); }
    // Which way along x of a face lies the wall named.
    float toward(const Face& f, Side side) const { return dot(f.r, wall(side).n) < 0 ? 1.0f : -1.0f; }
};
// Standing at (x, d) of a face and looking along its x: s = 1 to the right, -1 to the left.
inline Face sideways(const Face& f, float x, float d, float s) { return { f.at(x, 0, d), f.n * -s, f.r * s, 0 }; }

// The rooms at the ends of the front or the back reach round the end of the corridor: they are
// cut at these two piers, and what lies between is the middle.
struct Ends { float a, b; };
inline Ends endsOf(const Storey& k, const Ring& r, int wall) { return { k.pier(wall, r.u0 + 3.4f), k.pier(wall, r.u1 - 3.4f) }; }
inline float depthOf(const Storey& k, const Ring& r, int wall) {                       // from the windows to the corridor
    return wall == 0 ? r.v0 - kPart - k.V0 : wall == 2 ? k.V1 - r.v1 - kPart : wall == 1 ? k.U1 - r.u1 - kPart : r.u0 - kPart - k.U0;
}
// From one pier to another, `from` to `to` metres in from the windows; front and back only.
inline int stretch(Storey& k, int wall, float a, float b, float from, float to, const RoomLook& l, const char* name) {
    const float u0 = a > k.U0 + .3f ? a + .5f * kPart : k.U0, u1 = b < k.U1 - .3f ? b - .5f * kPart : k.U1;
    return wall == 0 ? k.room(u0, u1, k.V0 + from, k.V0 + to, l, name) : k.room(u0, u1, k.V1 - to, k.V1 - from, l, name);
}
inline Den corner(Storey& k, const Ring& r, int wall, bool low, const RoomLook& l, const char* name, const DoorSpec& d) {
    const Ends e = endsOf(k, r, wall);
    const int room = low ? stretch(k, wall, k.U0, e.a, 0, depthOf(k, r, wall), l, name) : stretch(k, wall, e.b, k.U1, 0, depthOf(k, r, wall), l, name);
    const Den n(k, room, across(wall), low);
    n.door(.80f, d);
    return n;
}
// The room on a side of the tower, whole.
inline Den sideRoom(Storey& k, const Ring& r, int wall, const RoomLook& l, const char* name, const DoorSpec& d) {
    const int room = wall == 1 ? k.room(r.u1 + kPart, k.U1, r.v0, r.v1, l, name) : k.room(k.U0, r.u0 - kPart, r.v0, r.v1, l, name);
    const Den n(k, room, across(wall));
    n.door(.85f, d);
    return n;
}

// A strip of small rooms between a hall and the corridor, doors to the hall. kind 0 is a way through.
struct Cell { const char* name; float wide; int kind; };
struct Celled { std::vector<Den> rooms; std::vector<int> kinds; };
inline Celled cells(Storey& k, int wall, float a, float b, float from, float to, const std::vector<Cell>& list, const RoomLook& l, const RoomLook& through, DoorSpec d) {
    constexpr float kThrough = 1.9f;
    float share = 0, fixed = 0;
    for (const Cell& c : list) (c.kind ? share : fixed) += c.kind ? c.wide : kThrough;
    const float u0 = a > k.U0 + .3f ? a : k.U0 - .5f * kPart, u1 = b < k.U1 - .3f ? b : k.U1 + .5f * kPart, each = (u1 - u0 - fixed) / std::max(.1f, share);
    Celled all;
    float at = u0;
    for (const Cell& c : list) {
        const float end = at + (c.kind ? c.wide * each : kThrough), v0 = wall == 0 ? k.V0 + from : k.V1 - to, v1 = wall == 0 ? k.V0 + to : k.V1 - from;
        const int o = k.room(at + .5f * kPart, end - .5f * kPart, v0, v1, c.kind ? l : through, c.kind ? c.name : "Passage");
        if (c.kind) {
            const Den n(k, o, wall);
            d.label = c.name;
            n.door(.80f, d);
            all.rooms.push_back(n); all.kinds.push_back(c.kind);
        } else for (int w : { 0, 2 }) k.opening(o, w, at + .5f * kPart + .1f, end - .5f * kPart - .1f, 2.5f, kSteel);
        at = end;
    }
    return all;
}

// A ring with a square section round `axis`: a scanner, a drum's door, a reel of cable.
inline void annulus(Mesh& m, const Vec3& c, const Vec3& axis, float r0, float r1, float half, const Vec3& col, int n = 16) {
    const Vec3 x = normalizeSafe(cross(std::fabs(axis.y) > .9f ? Vec3(1, 0, 0) : kUp, axis), Vec3(1, 0, 0)), y = cross(axis, x);
    auto out = [&](int i) { const float t = TWO_PI * (float)i / (float)n; return x * std::cos(t) + y * std::sin(t); };
    for (int i = 0; i < n; ++i) {
        const Vec3 a = out(i), b = out(i + 1), h = axis * half;
        for (float s : { -1.0f, 1.0f }) sheet(m, axis * s, c + a * r0 + h * s, c + b * r0 + h * s, c + b * r1 + h * s, c + a * r1 + h * s, col);
        sheet(m, a + b, c + a * r1 - h, c + b * r1 - h, c + b * r1 + h, c + a * r1 + h, col * .95f);
        if (r0 > .01f) sheet(m, (a + b) * -1.0f, c + a * r0 - h, c + b * r0 - h, c + b * r0 + h, c + a * r0 + h, col * .8f);
    }
}

} } } // namespace pm::nytower::wing
