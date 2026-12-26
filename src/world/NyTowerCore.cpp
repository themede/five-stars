// NyTowerCore.cpp - what goes through a tower from the street to the roof: two stairs,
// six lift shafts with a lobby between them, two rooms beside. See NyTowerKit.h.
//
// A flight belongs to the storey it starts from, a landing to the storey it lies on. The
// steps are thin underneath, so that whoever climbs the flight below keeps his head.
#include "NyTowerKit.h"
#include <cmath>
#include <cstdio>

namespace pm {
Vec3 towerCore(const TowerAt& t) {
    if (t.bodies.empty()) return Vec3(.5f * t.plan.w, 0, .5f * t.plan.deep);
    const TowerBody& b = t.bodies.back();
    return Vec3(.5f * (b.u0 + b.u1), 0, .5f * (b.v0 + b.v1));
}
Vec3 towerCar(const TowerAt& t, int car, float y, float* looks) {
    using namespace towercore;
    const Vec3 c = towerCore(t);
    const bool left = car < 3;
    if (looks) *looks = left ? 1.0f : -1.0f;
    return t.plan.at(c.x + (left ? .5f * (kShaftL0 + kShaftL1) : .5f * (kShaftR0 + kShaftR1)), y, c.z + (float)(car % 3 - 1) * kShaftStep);
}

namespace nytower {
using namespace nymesh;
using namespace towercore;
namespace {
const Vec3 kShaftCol(.23f, .23f, .22f);
}

int Storey::core(const Services& s) {
    const bool ground = n == 0, roof = n == t.storeys();
    const float full = top + kTowerSlab;                        // wells go up into the next storey
    auto wellRoom = [&](float a, float b, float v0, float v1, const RoomLook& l, const char* name) {
        const int r = place({ cu + a, cu + b, y, top, cv + v0, cv + v1 }, l, name, true);
        carve({ cu + a, cu + b, ground ? y : y - kTowerSlab, full, cv + v0, cv + v1 });
        return r;
    };
    RoomLook st = s.stair;
    st.zone = TowerZone::Visitors;
    const int a = wellRoom(kStairA0, kStairA1, -kInV, kInV, st, "Stair A"), b = wellRoom(kStairB0, kStairB1, -kInV, kInV, st, "Stair B");
    DoorSpec d;
    d.look = TowerDoorLook::Steel; d.wide = 1.0f; d.casing = kIron * 2.0f;
    if (!roof) {
        d.label = "STAIR A";
        door(a, 0, cu + .5f * (kStairA0 + kStairA1), d);
        d.label = "STAIR B";
        door(b, 2, cu + .5f * (kStairB0 + kStairB1), d);
    }
    stairs(st);
    // The lift lobby runs through the core from one corridor to the other.
    int lobby = -1;
    if (!roof) {
        RoomLook l = s.lobby;
        l.zone = plan.zone == TowerZone::Shut ? TowerZone::Shut : plan.zone;
        lobby = room(cu + kLobby0, cu + kLobby1, core0, core1, l, "Lifts");
        spots(lobby, 1.9f, 75);
        opening(lobby, 0, cu + kLobby0 + .12f, cu + kLobby1 - .12f, 2.62f, s.metal);
        opening(lobby, 2, cu + kLobby0 + .12f, cu + kLobby1 - .12f, 2.62f, s.metal);
        for (int side = 0; side < 2; ++side)
            for (int i = -1; i <= 1; ++i) {
                const float v = cv + (float)i * kShaftStep;
                const float u0 = side ? cu + kLobby1 : cu + kShaftL1, u1 = side ? cu + kShaftR0 : cu + kLobby0;
                m_holes.push_back({ { u0, u1, y, y + kDoorHigh, v - .5f * kDoorWide, v + .5f * kDoorWide }, false, s.metal, false, true, 0 });
            }
        shafts(s);
        RoomLook r = s.look;
        const int one = room(cu + kServe0, cu + kServe1, cv - kInV, cv - .1f, r, s.a), two = room(cu + kServe0, cu + kServe1, cv + .1f, cv + kInV, r, s.b);
        DoorSpec q;
        q.look = s.doors; q.wide = .92f; q.casing = s.look.f.dress.dadoCol; q.label = s.a;
        door(one, 0, cu + kServe0 + .75f, q);
        q.label = s.b;
        door(two, 2, cu + kServe0 + .75f, q);
        if (s.first) s.first(one);
        if (s.second) s.second(two);
    } else
        for (int i = 0; i < 6; ++i) {
            const float v = cv + (float)(i % 3 - 1) * kShaftStep;
            (void)v;                                             // the machines stand over the shafts: NyTowerRoof.cpp
        }
    return lobby;
}

void Storey::shafts(const Services& s) {
    NyPart& q = well.h.form(cu, cv);
    Mesh &m = q.of(K::Plaster), &iron = q.of(K::Metal);
    for (int i = 0; i < kCars; ++i) {
        const bool left = i < 3;
        const float u0 = cu + (left ? kShaftL0 : kShaftR0), u1 = cu + (left ? kShaftL1 : kShaftR1), v0 = cv + (float)(i % 3 - 1) * kShaftStep - .5f * kShaftWide, v1 = v0 + kShaftWide;
        carve({ u0, u1, n == 0 ? y : y - kTowerSlab, top + kTowerSlab, v0, v1 });
        const float lo = n == 0 ? y : y - kTowerSlab, hi = top;
        const Box3 b{ u0, u1, lo, hi, v0, v1 };
        for (int k = 0; k < 4; ++k) {
            const Face f = inner(t.plan, b, k);
            const bool front = k == (left ? 1 : 3);
            const Gap way{ .5f * (kShaftWide - kDoorWide), .5f * (kShaftWide + kDoorWide), y, y + kDoorHigh };
            holed(m, f, 0, f.len, lo, hi, front ? std::vector<Gap>{ way } : std::vector<Gap>{}, 0, kShaftCol * (front ? .9f : 1.0f));
        }
        for (float v : { v0 + .04f, v1 - .04f }) beam(iron, well.h.at(.5f * (u0 + u1), lo, v), well.h.at(.5f * (u0 + u1), hi, v), .03f, kSteel * .7f);
        // Over the doors: a frame, the number of the car, a call button beside every other door.
        const float at_ = left ? cu + kLobby0 : cu + kLobby1;
        const Box3 lob{ cu + kLobby0, cu + kLobby1, y, top, core0, core1 };
        const Face f = inner(t.plan, lob, left ? 3 : 1);
        const float mid = along(lob, left ? 3 : 1, cv + (float)(i % 3 - 1) * kShaftStep);
        (void)at_;
        NyPart& o = part(f);
        Mesh& metal = o.of(K::Metal);
        if (s.art) {                                           // the good old towers: a stepped head and a fan of rays
            for (int k = 0; k < 3; ++k) bar(metal, f, mid - .62f + .12f * (float)k, mid + .62f - .12f * (float)k, y + kDoorHigh + .07f + .07f * (float)k, y + kDoorHigh + .14f + .07f * (float)k, 0, .06f - .012f * (float)k, s.metal * (1.0f + .12f * (float)k), 0);
            for (int k = 0; k < 5; ++k) {
                const float a = PI * (.2f + .15f * (float)k);
                const Vec3 dir = f.r * std::cos(a) + kUp * std::sin(a);
                block(metal, f.at(mid, y + kDoorHigh + .30f, .02f) + dir * .20f, dir * .13f, cross(dir, f.n) * .012f, f.n * .010f, s.metal * 1.2f);
            }
        } else bar(metal, f, mid - .30f, mid + .30f, y + kDoorHigh + .13f, y + kDoorHigh + .33f, 0, .035f, kBlack * 1.5f, 0);
        if (i % 3 != 2) {
            const float x_ = mid + .5f * kShaftStep;
            bar(metal, f, x_ - .06f, x_ + .06f, y + .98f, y + 1.28f, 0, .02f, s.metal, 0);
            for (float h : { 1.06f, 1.20f }) rod(o.glow, f.at(x_, y + h - f.o.y, .02f), f.at(x_, y + h - f.o.y, .032f), .026f, .026f, kWarm * .6f, 8);
        }
    }
}

// Both wells: A's door is to the front, B's to the back.
void Storey::stairs(const RoomLook& l) {
    const int last = t.storeys();
    for (int which = 0; which < 2; ++which) {
        const float u0 = cu + (which ? kStairB0 : kStairA0), u1 = cu + (which ? kStairB1 : kStairA1), um = .5f * (u0 + u1), half = .5f * (u1 - u0) - .09f;
        const float s = which ? -1.0f : 1.0f;                   // the way the first flight climbs, along v
        const float v0 = cv - s * kInV, v1 = cv + s * kInV;     // the door's end, the half landing's end
        const bool goesUp = which ? n < last : n < last - 1, comes = n > 0 && (which || n < last);
        const float yb = n == 0 ? y : y - kTowerSlab, hi = n == last ? y + 2.9f : top + (goesUp ? kTowerSlab : 0);
        if (which == 0 && n == last) continue;
        const Vec3 tread = kSlate * 1.9f, riser = kSlate * 2.6f, wallCol = l.f.dress.wall, low = l.f.dress.dadoCol;
        NyPart& q = well.h.form(um, cv);
        Mesh &m = q.of(K::Stone), &pl = q.of(K::Plaster);
        const Box3 b{ u0, u1, yb, hi, cv - kInV, cv + kInV };
        const int doorWall = which ? 2 : 0;
        for (int k = 0; k < 4; ++k) {
            const Face f = inner(t.plan, b, k);
            std::vector<Gap> gaps;
            if (k == doorWall) { const float c = along(b, k, um); gaps.push_back({ c - .5f, c + .5f, y, y + 2.15f }); }
            const float line = y + 1.25f;
            holed(pl, f, 0, f.len, yb, y, gaps, 0, kConcrete);
            holed(pl, f, 0, f.len, y, line, gaps, 0, low);
            holed(pl, f, 0, f.len, line, hi, gaps, 0, wallCol);
        }
        if (!goesUp) flat(well.h, pl, u0, u1, cv - kInV, cv + kInV, hi, false, kWhitewash);
        // The landing at this floor.
        const float la = std::min(v0, v0 + s * kLand), lb = std::max(v0, v0 + s * kLand);
        if (n > 0) well.s.solid(u0, u1, y - .20f, y, la, lb);
        flat(well.h, m, u0, u1, la, lb, y, true, tread);
        if (n > 0) {
            flat(well.h, pl, u0, u1, la, lb, y - .20f, false, kConcrete);
            const Vec3 e = t.plan.dir(0, 0, s);
            facing(m, e, well.h.at(u0, y - .20f, v0 + s * kLand), well.h.at(u1, y - .20f, v0 + s * kLand), well.h.at(u1, y, v0 + s * kLand), well.h.at(u0, y, v0 + s * kLand), riser);
        } else flat(well.h, m, u0, u1, cv - kInV, cv + kInV, y + .001f, true, tread * .9f);
        if (!goesUp && comes) {                                  // nothing climbs from here: a rail across the hole of the flight that is not there
            railing(well.h, well.h.at(u0 + .03f, y, v0 + s * (kLand - .05f)), well.h.at(um, y, v0 + s * (kLand - .05f)), 1.0f, nya::Rail::Iron);
        }
        if (goesUp) {
            const float H = plan.high, ym = y + .5f * H;
            const int steps_ = (int)std::ceil(.5f * H / .176f);
            const float run = 2 * kInV - kLand - kHalfLand, tr = run / (float)(steps_ - 1), rise = .5f * H / (float)steps_;
            for (int f = 0; f < 2; ++f) {
                const float a = f ? um + .09f : u0, c = a + half, foot = f ? ym : y;
                const float from = f ? v1 - s * kHalfLand : v0 + s * kLand, dir = f ? -s : s;
                const Vec3 back = t.plan.dir(0, 0, -dir);
                for (int i = 0; i < steps_; ++i) {
                    const float p = from + dir * tr * (float)i, e = p + dir * tr, h1 = foot + rise * (float)(i + 1), h0 = h1 - rise;
                    // The last tread of a flight is the landing it arrives at.
                    if (i < steps_ - 1) {
                        flat(well.h, m, a, c, std::min(p, e), std::max(p, e), h1, true, tread);
                        well.s.solid(a, c, h1 - rise - .16f, h1, std::min(p, e), std::max(p, e));
                    }
                    facing(m, back, well.h.at(a, h0, p), well.h.at(c, h0, p), well.h.at(c, h1, p), well.h.at(a, h1, p), riser);
                    bar(q.of(K::Bronze), { well.h.at(a, 0, p), t.plan.r, back, half }, 0, half, h1 - .025f, h1 + .003f, 0, .014f, kBrass * .7f, 0);
                }
                // Underneath: one slope, and the string along the open side.
                const float e1 = from + dir * tr * (float)(steps_ - 1), y0_ = foot - .16f, y1_ = foot + rise * (float)(steps_ - 1) - .16f;
                const Vec3 A = well.h.at(a, y0_, from), B = well.h.at(c, y0_, from), C = well.h.at(c, y1_, e1), D = well.h.at(a, y1_, e1);
                Vec3 under = cross(B - A, D - A);
                if (under.y > 0) under = -under;
                facing(pl, normalize(under), A, B, C, D, kConcrete);
                const float open = f ? a : c;
                facing(pl, t.plan.dir(f ? -1.0f : 1.0f, 0, 0), well.h.at(open, y0_, from), well.h.at(open, y1_, e1), well.h.at(open, y1_ + .16f + rise, e1), well.h.at(open, y0_ + .16f + rise, from), kSlate * 1.6f);
            }
            const float ha = std::min(v1, v1 - s * kHalfLand), hb = std::max(v1, v1 - s * kHalfLand);
            well.s.solid(u0, u1, ym - .20f, ym, ha, hb);
            flat(well.h, m, u0, u1, ha, hb, ym, true, tread);
            flat(well.h, pl, u0, u1, ha, hb, ym - .20f, false, kConcrete);
            const Vec3 e = t.plan.dir(0, 0, -s);
            facing(m, e, well.h.at(u0, ym - .20f, v1 - s * kHalfLand), well.h.at(u1, ym - .20f, v1 - s * kHalfLand), well.h.at(u1, ym, v1 - s * kHalfLand), well.h.at(u0, ym, v1 - s * kHalfLand), riser);
            railing(well.h, well.h.at(um, y + .16f, v0 + s * kLand), well.h.at(um, ym, v1 - s * kHalfLand), .92f, nya::Rail::Iron);
            railing(well.h, well.h.at(um, ym + .16f, v1 - s * (kHalfLand + .04f)), well.h.at(um, y + H, v0 + s * (kLand + .02f)), .92f, nya::Rail::Iron);
            well.h.lamp(well.h.at(um, ym + 1.55f, v1 - s * .35f), 34, 7, kCool);
            NyPart& glow_ = well.h.thing(um, v1);
            const Face k = inner(t.plan, b, which ? 0 : 2);
            bar(glow_.glow, k, .5f * k.len - .30f, .5f * k.len + .30f, ym + 2.0f, ym + 2.12f, 0, .05f, kCool * .8f);
        }
        // What floor this is, as large as a hand can paint it.
        if (n < last) {
            const Face f = inner(t.plan, b, which ? 3 : 1);
            char text[8];
            if (n == 0) std::snprintf(text, sizeof text, "G"); else std::snprintf(text, sizeof text, "%d", n + 1);
            print(q.of(K::Enamel), f, along(b, which ? 3 : 1, v0 + s * .95f) - .22f, y + 1.45f, .46f, text, .012f, kRed * .8f);
            well.h.lamp(well.h.at(um, y + 2.35f, v0 + s * .8f), 30, 6.5f, kCool);
        }
        well.h.room({ u0, u1, yb, hi, cv - kInV, cv + kInV }, .16f, .9f, which ? "Stair B" : "Stair A");
    }
}

} } // namespace pm::nytower
