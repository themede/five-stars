// NyTowerRoof.cpp - the top of a tower: where stair B comes out, the lifts' machines in
// their house, the tank, fans, the window cleaners' cradle on its rails, a parapet.
#include "NyTowerRooms.h"
#include <cmath>

namespace pm { namespace nytower {
using namespace nymesh;
using namespace towercore;

namespace {
// Hung over the edge on two arms: what the window cleaners stand in.
void cradleOn(Storey& k, const Face& f, float x) {
    NyPart& q = k.part(shifted(f, x));
    Mesh& m = q.of(K::Metal);
    for (float e : { -1.3f, 1.3f }) {
        crate(m, f, x + e - .35f, x + e + .35f, 0, .22f, .9f, 2.3f, kIron * 2.2f, kNoFoot);
        crate(m, f, x + e - .28f, x + e + .28f, .22f, .62f, 1.7f, 2.25f, kConcrete, 0);
        beam(m, f.at(x + e, 1.35f, 2.1f), f.at(x + e, 1.75f, -.75f), .055f, kGold);
        beam(m, f.at(x + e, .22f, 1.2f), f.at(x + e, 1.52f, 1.0f), .05f, kGold);
        rod(m, f.at(x + e, 1.75f, -.72f), f.at(x + e, -.2f, -.72f), .010f, .010f, kSteel, 5);
        k.solid(f, x + e - .35f, x + e + .35f, 0, .62f, .9f, 2.3f, Surface::Metal);
    }
    k.act(f, x, .75f, TowerAct::Cradle, "Climb into the window cleaners' cradle", k.index, 1.0f);
}
void tank(Storey& k, float u, float v) {
    const Face f = k.at(u, v, kToFront);
    NyPart& q = k.part(f);
    Mesh &m = q.of(K::Metal), &w = q.of(K::Wood);
    const float r = 1.75f, foot = 2.3f;
    for (float a : { -1.15f, 1.15f }) for (float b : { -1.15f, 1.15f }) { beam(m, f.at(a, 0, b), f.at(a, foot, b), .07f, kIron * 1.6f); k.solid(f, a - .09f, a + .09f, 0, foot, b - .09f, b + .09f, Surface::Metal); }
    for (float b : { -1.15f, 1.15f }) { beam(m, f.at(-1.15f, .3f, b), f.at(1.15f, foot - .2f, b), .03f, kIron * 1.6f); beam(m, f.at(1.15f, .3f, b), f.at(-1.15f, foot - .2f, b), .03f, kIron * 1.6f); }
    crate(m, f, -1.5f, 1.5f, foot - .1f, foot, -1.5f, 1.5f, kIron * 1.6f, 0);
    lathe(w, f.at(0, foot, 0), { { r, 0 }, { r * .97f, 3.1f }, { r * 1.06f, 3.12f }, { .05f, 4.3f }, { 0, 4.3f } }, Vec3(.20f, .13f, .08f), 20);
    for (int i = 0; i < 6; ++i) lathe(m, f.at(0, foot + .25f + .5f * (float)i, 0), { { r * 1.005f, 0 }, { r * 1.012f, .03f }, { r * 1.005f, .06f } }, kIron * 1.4f, 20);
    pipeRun(k.w, { f.at(.3f, foot - .1f, 0), f.at(.3f, 0, 0) }, .06f, kSteel);
    k.solid(f, -r, r, foot - .1f, foot + 4.0f, -r, r);
}
void fanUnit(Storey& k, float u, float v, float turn) {
    const Face f = k.at(u, v, turn);
    NyPart& q = k.part(f);
    Mesh& m = q.of(K::Metal);
    crate(m, f, -1.0f, 1.0f, .12f, 1.35f, -.7f, .7f, kSteel * .8f, kNoFoot);
    for (float a : { -.9f, .9f }) crate(m, f, a - .06f, a + .06f, 0, .12f, -.65f, .65f, kIron * 2, kNoFoot);
    for (float a : { -.5f, .5f }) {
        lathe(m, f.at(a, 1.35f, 0), { { .40f, 0 }, { .42f, .14f }, { .38f, .14f }, { .37f, .02f }, { 0, .02f } }, kSteel * .6f, 14);
        for (int i = 0; i < 4; ++i) { const float t = .4f + PI * .5f * (float)i; block(m, f.at(a, 1.44f, 0) + (f.r * std::cos(t) + f.n * std::sin(t)) * .18f, (f.r * std::cos(t) + f.n * std::sin(t)) * .17f, kUp * .008f, (f.n * std::cos(t) - f.r * std::sin(t)) * .06f, kBlack); }
    }
    for (float y = .28f; y < 1.2f; y += .12f) bar(m, f, -.9f, .9f, y, y + .03f, .70f, .72f, kSteel * .5f, 0);
    k.solid(f, -1.0f, 1.0f, 0, 1.4f, -.7f, .7f, Surface::Metal);
}
}

void roofStorey(Storey& k) {
    RoomLook st = look(kConcrete * 1.2f, Ground::Plain, kConcrete * .8f, kConcrete, TowerZone::Shut);
    st.f.dress.dadoCol = kSage * 1.1f;
    Storey::Services s;
    s.stair = st; s.look = st; s.lobby = st;
    k.core(s);
    // The house over the core: the stair's head and, behind a wall, the lifts' machines.
    const float u0 = k.cu - kHalfU, u1 = k.cu + kHalfU, v0 = k.core0, v1 = k.core1, high = 2.9f;
    RoomLook in = st;
    in.bare = true;
    const int machines = k.room(u0 + .3f, k.cu + kStairB0 - .2f, v0 + .3f, v1 - .3f, in, "Lift machines");
    DoorSpec d;
    d.look = TowerDoorLook::Steel; d.casing = kIron * 2; d.label = "MACHINES"; d.locked = false;
    k.door(machines, 2, k.cu + 3.5f, d);
    for (int i = 0; i < kCars; ++i) {
        const Vec3 c = towerCar(k.t, i, k.y);
        const Vec3 p = k.t.inPlan(c);
        const Face f = k.at(p.x, p.z, kToFront);
        NyPart& q = k.part(f);
        Mesh& m = q.of(K::Metal);
        crate(q.of(K::BoardConcrete), f, -.62f, .62f, 0, .22f, -.62f, .62f, kConcrete, kNoFoot);
        rod(m, f.at(-.12f, .72f, 0), f.at(.12f, .72f, 0), .46f, .46f, kSage * 1.5f, 20);
        rod(m, f.at(.12f, .72f, 0), f.at(.60f, .72f, 0), .22f, .22f, kSlate * 2, 12);
        k.solid(f, -.6f, .6f, 0, 1.15f, -.6f, .6f, Surface::Metal);
    }
    k.act(k.wall(machines, 0), 2.2f, .7f, TowerAct::Read, "Read the lift engineer's card", 320, .9f);
    k.spot(k.wall(machines, 0), 3.0f, .7f, FolkAct::OnHips, TowerUse::Patrol, "engineer");
    k.troughs(machines, 4.0f, 70);
    // Outside.
    NyPart& q = k.w.h.form(k.cu, k.cv);
    Mesh& wall = q.of(k.t.skin == NySkin::Metal ? K::Stone : k.t.skin);
    const Vec3 col = k.t.skin == NySkin::Metal ? kConcrete : k.t.tint;
    for (int i = 0; i < 4; ++i) {
        const Face f = k.t.plan.wall(i, u0, u1, v0, v1);
        std::vector<Gap> gaps;
        if (i == 2) for (float c : { k.cu + .5f * (kStairB0 + kStairB1), k.cu + 3.5f }) { const float x = u1 - c, h = i == 2 && c > k.cu + 5 ? .5f : .475f; gaps.push_back({ x - h, x + h, k.y, k.y + 2.15f }); }
        holed(wall, f, 0, f.len, k.y, k.y + high + .35f, gaps, 0, col);
    }
    flat(k.w.h, q.of(K::Stone), u0, u1, v0, v1, k.y + high + .35f, true, kRoof);
    k.w.s.solid(u0, u0 + .3f, k.y, k.y + high + .35f, v0, v1);
    k.w.s.solid(u0, u1, k.y, k.y + high + .35f, v0, v0 + .2f);
    k.w.s.solid(k.cu + kStairB0 - .2f, k.cu + kStairB0, k.y, k.y + high, v0, v1);
    k.w.s.solid(u1 - .2f, u1, k.y, k.y + high + .35f, v0, v1);
    k.w.s.solid(u0, u1, k.y + high, k.y + high + .35f, v0, v1);
    {                                                             // the back wall, less two doors
        const float a = k.cu + 3.5f, b = k.cu + .5f * (kStairB0 + kStairB1);
        const float cut[6] = { u0, a - .475f, a + .475f, b - .5f, b + .5f, u1 };
        for (int i = 0; i < 6; i += 2) k.w.s.solid(cut[i], cut[i + 1], k.y, k.y + high, v1 - (i == 4 ? .2f : .3f), v1);
        for (float c : { a, b }) k.w.s.solid(c - .5f, c + .5f, k.y + 2.15f, k.y + high, v1 - .3f, v1);
    }
    DoorSpec e = d;
    (void)e;
    {
        TowerDoor o;                                              // the stair's own door to the open
        const float c = k.cu + .5f * (kStairB0 + kStairB1);
        o.wide = 1.0f; o.look = TowerDoorLook::Steel; o.zone = TowerZone::Shut;
        o.hinge = k.w.h.at(c + .5f, k.y, v1 - .05f); o.along = k.t.plan.dir(-1, 0, 0); o.into = k.t.plan.dir(0, 0, 1);
        std::snprintf(o.label, sizeof o.label, "ROOF");
        k.out.doors.push_back(o);
    }
    k.w.h.lamp(k.w.h.at(k.cu + kStairB0 + 1.3f, k.y + 2.6f, v1 + .4f), 90, 9, kWarm);
    // The deck: a tank, fans, the cradle, somewhere to stand and look.
    const float du = k.U1 - k.U0, dv = k.V1 - k.V0;
    tank(k, k.U0 + std::min(4.2f, .16f * du), k.V0 + std::min(4.0f, .5f * (v0 - k.V0)));
    const int fans = du > 40 ? 4 : 1;
    for (int i = 0; i < fans; ++i) fanUnit(k, k.cu + (fans > 1 ? -9.0f + 6.0f * (float)i : 3.0f), .5f * (k.V0 + v0) + (dv > 30 ? 1.2f : 0.0f), kToFront);
    const TowerBody& b = k.t.bodies.back();
    const Face edge = inner(k.t.plan, { b.u0, b.u1, k.y, k.y + 3, b.v0, b.v1 }, 2);
    Face floor_ = edge; floor_.o.y = k.y;
    cradleOn(k, floor_, .5f * floor_.len + 4.0f);
    // A parapet: two courses, a rail over it.
    for (int i = 0; i < 4; ++i) {
        Face f = inner(k.t.plan, { b.u0, b.u1, k.y, k.y + 3, b.v0, b.v1 }, i);
        f.o.y = k.y;
        NyPart& p = k.w.h.form(i == 1 ? b.u1 - 1 : i == 3 ? b.u0 + 1 : k.cu, i == 0 ? b.v0 + 1 : i == 2 ? b.v1 - 1 : k.cv);
        crate(p.of(K::BoardConcrete), f, 0, f.len, 0, .82f, 0, .28f, kConcrete * 1.1f, kNoFoot);
        crate(p.of(K::Stone), f, 0, f.len, .82f, .90f, -.04f, .34f, kLimeDark, 0);
        k.solid(f, 0, f.len, 0, 1.12f, 0, .30f, Surface::Stone);
        railing(k.w.h, f.at(.14f, .90f, .14f), f.at(f.len - .14f, .90f, .14f), .34f, nya::Rail::Iron, false);
        const Face o = f;
        k.spot(o, .35f * f.len, .75f, FolkAct::Lean, TowerUse::Smoke, "up for air", true);
        k.act(o, .62f * f.len, .8f, TowerAct::Telescope, "Look out over the city", i, 1.0f);
    }
}

} } // namespace pm::nytower
