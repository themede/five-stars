// =============================================================================
//  veh_contact.cpp - cars against cars, posts, kerbs, crates and loose wheels.
//
//  What has to hold:
//    * two cars that hit each other keep their momentum and make no energy,
//      whatever their masses, and neither goes through the other;
//    * the lighter one takes the harder blow, by exactly the ratio of masses;
//    * how far the metal goes in is what crash tests measure: a nose at
//      50 km/h, a door, a tail, a nose round a post;
//    * a tyre stops at a wall and climbs a kerb;
//    * a crate and a wheel on the road take and give as much as a car does;
//    * a sleeping car wakes when it is hit and not when it is passed;
//    * the same to the bit on any number of threads, and nothing allocated.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\veh_contact.cpp
//       src\phys\CarHybrid.cpp src\phys\CarLattice.cpp src\phys\Static.cpp src\phys\Soft.cpp
//       src\phys\SoftContact.cpp src\phys\Rigid.cpp src\phys\Collide.cpp src\phys\World.cpp src\phys\Jobs.cpp
//       src\vehicle\Chassis.cpp src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp
//       /I src /Fobuild\tobj\ /Fe:build\veh_contact.exe
// =============================================================================
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include "veh_contact.h"
#include "../src/phys/Hull.h"

using namespace pm;

// ---- counting allocations -------------------------------------------------
static std::atomic<long long> g_allocs{ 0 };
void* operator new(size_t n) {
    g_allocs.fetch_add(1, std::memory_order_relaxed);
    void* p = std::malloc(n ? n : 1);
    if (!p) throw std::bad_alloc();
    return p;
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, size_t) noexcept { std::free(p); }

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-66s %g\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}

static float stored(const SoftBody& b);
static Vec3 momentum(const CarHybrid& h) { return h.latticeAwake() ? h.body.momentum() : h.car.velocity() * h.car.spec.mass; }
// Moving, stored in the metal, spent on it and on what it rubbed against.
// Stored is what the springs hold. elasticEnergy() adds what the solver has
// not put right yet, some h^2 F^2 of it: at the bottom of a crush that reads
// 4-10% more than was brought, into a plain wall as much as into a car, and
// goes away with the sub step (96 of them: 0.4%).
static float energy(const CarHybrid& h) {
    const float ke = h.latticeAwake() ? h.body.kineticEnergy() : 0.5f * h.car.spec.mass * lengthSq(h.car.velocity());
    return ke + stored(h.body) + h.body.plasticWork() + h.body.contactLoss();
}
// What came off it, of the momentum and the energy.
static std::vector<const SoftBody*> pieces(const CarHybrid& h, const CarParts& p) {
    std::vector<const SoftBody*> out;
    for (int i = 0; i < (int)h.def.parts.size(); ++i) {
        const SoftBody* b = p.piece(i);
        if (b && std::find(out.begin(), out.end(), b) == out.end()) out.push_back(b);
    }
    return out;
}
static float stored(const SoftBody& b) {
    float e = 0.0f;
    for (const Beam& bm : b.beams) if (!bm.broken) e += 0.5f * bm.force * bm.force * bm.compliance;
    return e;
}
struct Sum {
    Vec3  p;
    float e = 0.0f;                    // as energy()
    float damped = 0.0f, owed = 0.0f;  // the dampers took; elasticEnergy() beyond what the springs hold
};
static Sum total(const Pileup& s) {
    Sum t;
    for (size_t c = 0; c < s.cars.size(); ++c) {
        const CarHybrid& h = *s.cars[c];
        t.p += momentum(h);
        t.e += energy(h);
        t.damped += h.body.dampingLoss();
        if (h.latticeAwake()) t.owed += h.body.elasticEnergy() - stored(h.body);
        for (const SoftBody* b : pieces(h, *s.parts[c])) {
            t.p += b->momentum();
            t.e += b->kineticEnergy() + stored(*b) + b->plasticWork() + b->contactLoss();
            t.damped += b->dampingLoss();
            t.owed += b->elasticEnergy() - stored(*b);
        }
    }
    return t;
}

// ------------------------------------------------------------ car into car --
struct Crash {
    CarKind kindA = CarKind::Hatchback, kindB = CarKind::Hatchback;
    const char *a = nullptr, *b = nullptr;      // or any vehicle by its name
    Vec3  atA, atB;
    float yawA = 0.0f, yawB = PI, kmhA = 50.0f, kmhB = 50.0f;
    bool  road = false;                // the road takes a hand in it: momentum is measured without
    float edge = 0.0f;                 // ahead: how far behind B's middle, along its own z
    // what came of it
    float dvA = 0.0f, dvB = 0.0f;      // change of speed, km/h
    float drift = 0.0f;                // momentum lost or found in the blow, share of what one brought
    float books = 0.0f;                // energy accounted for at its most, share of what was brought
    float after = 0.0f;                // the same 0.3 s later, with what the solver still owes
    float booked = 0.0f;               // the same with what the dampers took
    float gA = 0.0f, gB = 0.0f;        // peak over 20 ms
    float rebound = 0.0f;              // speed apart over speed together
    float turnA = 0.0f, turnB = 0.0f;  // yaw rate after, rad/s
    float restless = 0.0f;             // both asleep this long after, s; -1: never
    float ahead = 1.0e9f;              // m between the front of A's cabin and that edge, at the least
    Pierced worst;
    Outline frontA, frontB, rearB, sideB;
};

static void run(const char* name, Crash& c) {
    std::printf("[%s]\n", name);
    Pileup s;
    s.go();
    CarHybrid& a = c.a ? s.add(c.a, c.atA, c.yawA, c.kmhA) : s.add(c.kindA, c.atA, c.yawA, c.kmhA);
    CarHybrid& b = c.b ? s.add(c.b, c.atB, c.yawB, c.kmhB) : s.add(c.kindB, c.atB, c.yawB, c.kmhB);
    InCar ia, ib;
    ia.factory(a); ib.factory(b);
    float hit = -1.0f, e0 = 0.0f;
    Vec3 p0, va, vb;
    std::vector<Vec3> ga, gb;
    c.restless = -1.0f;
    for (int i = 0; i < 240 * 20; ++i) {
        const Vec3 wasA = a.car.velocity(), wasB = b.car.velocity();
        const Sum was = total(s);
        s.step();
        if (hit < 0.0f) {
            if (!a.latticeAwake() && !b.latticeAwake()) continue;
            hit = s.t; va = wasA; vb = wasB; p0 = was.p; e0 = was.e;
        }
        const float t = s.t - hit;
        const Sum now = total(s);
        if (t < 0.12f) c.drift = std::max(c.drift, length(now.p - p0));
        if (t < 0.3f) {
            c.books = std::max(c.books, now.e / e0);
            c.after = (now.e + now.owed) / e0;
            c.booked = (now.e + now.owed + now.damped) / e0;
            ga.push_back(a.car.velocity()); gb.push_back(b.car.velocity());
            const size_t n = ga.size();
            if (n > 5) {
                c.gA = std::max(c.gA, length(ga[n - 1] - ga[n - 6]) * 48.0f / 9.81f);
                c.gB = std::max(c.gB, length(gb[n - 1] - gb[n - 6]) * 48.0f / 9.81f);
            }
        }
        if (i % 3 == 0 && t < 1.0f) { const Pierced p = pierced(a.body, b.body); if (p.deepest > c.worst.deepest) c.worst = p; }
        if (t < 1.0f) {
            const Vec3 way = a.car.forward();
            float cabin = -1.0e9f;
            for (int k : a.lat.cabin) cabin = std::max(cabin, dot(a.body.pos(k), way));
            const Vec3 mark = b.car.position() + b.car.forward() * c.edge;
            c.ahead = std::min(c.ahead, dot(mark, way) - cabin);
        }
        if (std::fabs(t - 0.2f) < 0.5f * s.pw.stepDt) {
            c.dvA = length(a.car.velocity() - va) * 3.6f;
            c.dvB = length(b.car.velocity() - vb) * 3.6f;
            c.turnA = a.car.angularVel().y; c.turnB = b.car.angularVel().y;
            const Vec3 in = normalizeSafe(va - vb, Vec3(0, 0, 1));
            c.rebound = -dot(a.car.velocity() - b.car.velocity(), in) / dot(va - vb, in);
        }
        // Whoever sits in them brakes: in neutral the one pushed from behind
        // would roll for a minute.
        if (t > 0.5f) a.input.brake = b.input.brake = 1.0f;
        if (t > 1.0f && !a.latticeAwake() && !b.latticeAwake()) { c.restless = t; break; }
    }
    c.drift /= std::max(a.car.spec.mass * length(va), b.car.spec.mass * length(vb));
    std::vector<Vec3> na, nb;
    ia.now(a, na); ib.now(b, nb);
    c.frontA = crush(a.body, ia.rest, na, 2, 1.0f, 0.44f, -0.8f, 0.8f);
    c.frontB = crush(b.body, ib.rest, nb, 2, 1.0f, 0.44f, -0.8f, 0.8f);
    c.rearB  = crush(b.body, ib.rest, nb, 2, -1.0f, 0.44f, -0.8f, 0.8f);
    c.sideB  = crush(b.body, ib.rest, nb, 0, -1.0f, 0.5f, -1.2f, 1.2f);
    std::printf("        speed changed by %.1f and %.1f km/h, peak %.1f and %.1f g, parted at %.2f of the speed they met, turning %.2f and %.2f rad/s, torn %d and %d\n",
                c.dvA, c.dvB, c.gA, c.gB, c.rebound, c.turnA, c.turnB, a.body.brokenBeams(), b.body.brokenBeams());
    if (!c.road) check(c.drift < 0.03f, "momentum kept through the blow (3%), %", 100.0f * c.drift);
    check(c.books < 1.01f, "no energy made at any moment (1%), %", 100.0f * c.books);
    check(c.after < 1.01f, "nor when it is over, with all the solver owes (1%), %", 100.0f * c.after);
    // Up to a quarter of it is gone by then: the dampers in every beam took it.
    // Their own count is on the high side - within a pass a stiff frame's nodes
    // go to and fro, which nets to nothing and is counted, 0.2% a step in a wreck
    // that only rolls - so it caps what may be missing and proves no more.
    if (!c.road) check(c.booked > 0.9f, "what is gone the dampers took, all but a tenth, %", 100.0f * c.booked);
    check(c.worst.deepest < 0.03f, "neither through the other (the skin's thickness, 3 cm), m", c.worst.deepest);
}

static void rest(const Crash& c) { check(c.restless > 0.0f, "both come to rest and sleep, s", c.restless); }
static float in(const Outline& o) { return o.in[deepest(o)]; }

static void carIntoCar() {
    // Two of a kind head on at 50 is each into a wall at 50: a compact's nose
    // gives 40-65 cm there and it comes back at 0.05-0.2 of its speed.
    Crash full;
    full.atA = Vec3(0, 0, -4); full.atB = Vec3(0, 0, 4);
    run("two hatchbacks head on, 50 km/h each, full width", full);
    rest(full);
    check(full.dvA > 50.0f && full.dvA < 62.0f, "each loses its 50 km/h and is thrown back a little (50-62)", full.dvA);
    check(std::fabs(full.dvA - full.dvB) < 0.05f * full.dvA, "both the same (5%), km/h apart", std::fabs(full.dvA - full.dvB));
    check(in(full.frontA) > 0.40f && in(full.frontA) < 0.65f, "nose in (0.40-0.65 m)", in(full.frontA));
    check(in(full.frontB) > 0.40f && in(full.frontB) < 0.65f, "and the other's (0.40-0.65 m)", in(full.frontB));

    Crash part;
    part.atA = Vec3(0, 0, -4); part.atB = Vec3(-1.08f, 0, 4);
    run("the same, 40% of the width", part);
    rest(part);
    // Less metal takes the same energy: deeper than full width on the side
    // that was hit, hardly touched on the other, and both spin the same way.
    const float hitSide = in(part.frontA);
    const float farSide = std::min(part.frontA.in[6], part.frontA.in[Outline::N - 7]);
    check(hitSide > in(full.frontA) && hitSide < 0.90f, "the corner hit goes in further than full width (to 0.90 m)", hitSide);
    check(farSide < 0.5f * hitSide, "the corner that was not, under half as far, m", farSide);
    check(part.turnA * part.turnB > 0.0f && std::fabs(part.turnA) > 0.5f, "both turn, the same way, rad/s", part.turnA);

    Crash side;
    side.atA = Vec3(-5, 0, -0.2f); side.yawA = 0.5f * PI; side.yawB = 0.0f; side.kmhB = 0.0f;
    run("a nose at 50 km/h into the doors of a standing car", side);
    rest(side);
    check(in(side.sideB) > 0.15f && in(side.sideB) < 0.35f, "the door pushed in (0.15-0.35 m)", in(side.sideB));
    check(in(side.frontA) < in(full.frontA), "the nose less than head on: the door is softer, m", in(side.frontA));

    Crash tail;
    tail.atA = Vec3(0, 0, -7); tail.yawB = 0.0f; tail.kmhB = 0.0f;
    run("a nose at 50 km/h into the tail of a standing car", tail);
    // Equal masses: each changes by half of it and what they part at.
    check(tail.dvB > 24.0f && tail.dvB < 33.0f, "the struck car thrown to half the speed and a little (24-33 km/h)", tail.dvB);
    check(in(tail.rearB) > 0.15f && in(tail.rearB) < 0.50f, "tail in (0.15-0.50 m)", in(tail.rearB));
    rest(tail);
    check(tail.rebound < 0.20f, "they part at under 0.2 of the speed they met", tail.rebound);

    Crash uneven;
    uneven.kindB = CarKind::Van;
    uneven.atA = Vec3(0, 0, -4); uneven.atB = Vec3(0, 0, 4.4f);
    run("a hatchback of 1350 kg and a van of 2100 kg head on, 50 km/h each", uneven);
    rest(uneven);
    check(std::fabs(uneven.dvA / uneven.dvB - 2100.0f / 1350.0f) < 0.05f * 2100.0f / 1350.0f, "speeds change as the masses, 1.56 (5%)", uneven.dvA / uneven.dvB);
    check(uneven.gA > 1.3f * uneven.gB, "the light one takes the harder blow, times (over 1.3)", uneven.gA / uneven.gB);
}

// ------------------------------------------------- on frames: trucks, a bus --
// The same blow with no road to push against: whatever the two do to each other,
// what they have together stays, and nothing is spent but in them. On the road a
// lorry's tyres hold it sideways with four tonnes and scrub, and that is not the
// contact's doing.
static float keptInTheAir(const Crash& c, float& booked) {
    Pileup s;
    s.world.setGround(-100.0f);
    s.go();
    s.pw.gravity = Vec3();
    CarHybrid& a = s.add(c.a, c.atA, c.yawA, c.kmhA);
    CarHybrid& b = s.add(c.b, c.atB, c.yawB, c.kmhB);
    Sum was;
    do { was = total(s); s.step(); } while (!a.latticeAwake() && !b.latticeAwake() && s.t < 2.0f);
    const float one = std::max(a.car.spec.mass * c.kmhA, b.car.spec.mass * c.kmhB) / 3.6f;
    float drift = 0.0f;
    for (int i = 0; i < 96; ++i) {
        s.step();
        const Sum now = total(s);
        drift = std::max(drift, length(now.p - was.p));
        booked = (now.e + now.owed + now.damped) / was.e;
    }
    return drift / one;
}

static void trucks() {
    Vec3 carLo, carHi, vanLo, vanHi, busLo, busHi;
    reach("hatch", carLo, carHi);
    reach("box_truck", vanLo, vanHi);
    reach("bus", busLo, busHi);
    const float gap = 1.5f;
    auto common = [](const Crash& c) {
        rest(c);
        float booked = 0.0f;
        const float air = keptInTheAir(c, booked);
        check(air < 0.03f, "momentum kept with no road under them (3%), %", 100.0f * air);
        // Looser than between cars: head on 14% is in no book, and as much with
        // 24, 48 and 96 sub steps, so it is not the solver's. Not explained yet.
        check(booked > 0.8f, "... and what is gone the dampers took, all but a fifth, %", 100.0f * booked);
    };

    Crash head;
    head.road = true;
    head.a = "hatch"; head.b = "box_truck";
    head.atB = Vec3(0, 0, carHi.z + vanHi.z + gap);
    run("a hatchback and a box truck of 4.7 t head on, 50 km/h each", head);
    common(head);
    // Together they go on at 28 km/h the truck's way: the car loses 78 and what
    // it is thrown back with, a fifth of the 100 they met at.
    check(head.dvA > 74.0f && head.dvA < 98.0f, "the car is turned round (74-98 km/h)", head.dvA);

    Crash into;
    into.road = true;
    into.a = "box_truck"; into.b = "hatch"; into.yawA = 0.5f * PI; into.yawB = 0.0f; into.kmhB = 0.0f;
    into.atA = Vec3(carLo.x - vanHi.z - gap, 0, 0);
    run("the truck at 50 km/h into the car's doors", into);
    common(into);
    check(into.dvB > 36.0f && into.dvB < 50.0f, "the car carried off at 36-50 km/h", into.dvB);

    Crash under;
    under.road = true;
    under.a = "hatch"; under.b = "box_truck"; under.yawA = 0.5f * PI; under.yawB = 0.0f; under.kmhB = 0.0f;
    under.atA = Vec3(vanLo.x - carHi.z - gap, 0, 0.0f);
    run("the car at 50 km/h into the truck's side", under);
    common(under);
    check(under.ahead > 0.0f, "its cabin stays this side of the truck's middle, m", under.ahead);

    // FMVSS 223/224 and UN R58: at 56 km/h full width the bar holds and nothing
    // of the lorry reaches the windscreen.
    Crash bar;
    bar.road = true;
    bar.a = "hatch"; bar.b = "box_truck"; bar.yawB = 0.0f; bar.kmhA = 56.0f; bar.kmhB = 0.0f;
    bar.atA = Vec3(0, 0, vanLo.z - carHi.z - gap);
    bar.edge = vanLo.z;
    run("the car at 56 km/h under the truck's rear bar", bar);
    common(bar);
    check(bar.ahead > 0.0f, "the truck's tail does not reach its cabin, m short", bar.ahead);

    Crash tail;
    tail.road = true;
    tail.a = "bus"; tail.b = "hatch"; tail.yawB = 0.0f; tail.kmhB = 0.0f;
    tail.atA = Vec3(0, 0, carLo.z - busHi.z - gap);
    run("a bus of 12 t at 50 km/h into the tail of a standing car", tail);
    common(tail);
    check(tail.dvB > 43.0f && tail.dvB < 60.0f, "the car leaves at the bus's speed and a little (43-60 km/h)", tail.dvB);
}

// ------------------------------------------------------------------- posts --
static void posts() {
    std::printf("[a nose at 60 km/h into a post]\n");
    // Real poles put 40-80 cm into a compact's nose at this speed, and the
    // dent is as wide as the pole and what the bumper drags in with it.
    float widest = 0.0f;
    for (float r : { 0.04f, 0.075f, 0.15f }) for (float x : { 0.0f, 0.13f, 0.40f }) {
        Pileup s;
        s.world.addCapsule(Vec3(x, -0.5f, 0), Vec3(x, 6.0f, 0), r);
        s.go();
        CarHybrid& a = s.add(CarKind::Hatchback, Vec3(0, 0, -4), 0.0f, 60.0f);
        InCar c;
        c.factory(a);
        float nose = -9.0f, cabin = -9.0f, deep = 0.0f;
        for (const Vec3& p : c.rest) nose = std::max(nose, p.z);
        for (int i : a.lat.cabin) cabin = std::max(cabin, c.rest[(size_t)i].z);
        std::vector<Vec3> now;
        for (int i = 0; i < 300; ++i) {
            s.step();
            if (!a.latticeAwake()) continue;
            Quat q = a.car.rotation();
            Vec3 m, m0;
            carSpaceNodes(a.body, a.lat.cabin, c.rest, now, &q, &m, &m0);
            deep = std::max(deep, nose - (rotate(conjugate(q), Vec3(x, 0.45f, 0) - m) + m0).z + r);
        }
        c.now(a, now);
        const Outline o = crush(a.body, c.rest, now, 2, 1.0f, 0.44f, -0.8f, 0.8f);
        char what[96];
        std::snprintf(what, sizeof(what), "%2.0f cm post, %2.0f cm off the middle: goes in 0.40-0.80 m", r * 200.0f, x * 100.0f);
        check(deep > 0.40f && deep < 0.80f, what, deep);
        // Beside the engine there is less to stop it, but never into the people.
        if (x > 0.3f) check(deep < nose - cabin, "     and stops short of the cabin, m from it", nose - cabin - deep);
        if (x == 0.0f) widest = std::max(widest, dentWidth(o));
    }
    check(widest < 0.50f, "and the nose folds round it: dent at half its depth (under 0.50 m)", widest);
}

// ---------------------------------------------------------- walls and kerbs --
static void tyres() {
    std::printf("[a tyre against a wall and a kerb]\n");
    for (float kmh : { 60.0f, 100.0f }) {
        Pileup s;
        s.world.addBox(Vec3(0, 1, 5.5f), Vec3(6, 1, 0.5f));
        s.go();
        CarHybrid& a = s.add(CarKind::Hatchback, Vec3(), 0.0f, kmh);
        float drawn = 0.0f;
        for (int i = 0; i < 240; ++i) {
            s.step();
            for (int w = 0; w < 2; ++w) if (!a.wheel(w).lost) drawn = std::max(drawn, a.car.wheel(w).pos.z + a.car.tyreRadius(w) - 5.0f);
        }
        char what[96];
        std::snprintf(what, sizeof(what), "wall at %.0f km/h: the tyre as drawn in it (under 0.03 m)", kmh);
        check(drawn < 0.03f, what, drawn);
    }
    struct Kerb { float high, kmh; bool up; };
    for (const Kerb& k : { Kerb{ 0.12f, 15.0f, true }, Kerb{ 0.12f, 30.0f, true }, Kerb{ 0.25f, 15.0f, false }, Kerb{ 0.25f, 30.0f, false } }) {
        Pileup s;
        s.world.addBox(Vec3(0, k.high * 0.5f - 0.25f, 10), Vec3(20, k.high * 0.5f + 0.25f, 10));
        s.go();
        CarHybrid& a = s.add(CarKind::Hatchback, Vec3(0, 0, -2.6f), 0.0f, k.kmh);
        float load = 0.0f;
        for (int i = 0; i < (int)(240.0f * 7.0f / (k.kmh / 3.6f)); ++i) { s.step(); load = std::max(load, a.car.wheel(0).load); }
        const float gone = a.car.position().z;
        char what[96];
        std::snprintf(what, sizeof(what), "%.0f cm kerb at %.0f km/h: front wheels %s", k.high * 100.0f, k.kmh, k.up ? "on it, m past (over 0)" : "stopped by it, m past (under 0)");
        const float past = gone + a.car.spec.wheelbase * (1.0f - a.car.spec.frontWeight);
        check(k.up ? past > 0.0f : past < 0.0f, what, past);
        if (k.up) check(load > 1.3f * 0.3f * a.car.spec.mass * 9.81f, "     and the blow is felt in the wheel, kN (over 1.3 of its share)", load / 1000.0f);
    }
    // A hub the kerb has stopped is caught up by a car sixty times its weight, on
    // springs: at most that throws it to twice the car's speed, as a bat does a
    // ball. A wheel left at 53 m/s here once, over three times.
    for (const char* n : { "hatch", "sports", "van", "box_truck" }) {
        float most = 0.0f, at = 0.0f;
        int lost = 0;
        for (float kmh : { 40.0f, 60.0f, 80.0f }) for (float x : { 0.0f, 20.0f }) {     // both sides, one side
            Pileup s;
            s.world.addBox(Vec3(x, -0.125f, 18), Vec3(20, 0.375f, 10));
            s.go();
            CarHybrid& a = s.add(n, Vec3(), 0.0f, kmh);
            for (int i = 0; i < 480; ++i) {
                s.step();
                for (int w = 0; w < a.lat.wheels && a.latticeAwake(); ++w) {
                    const int hub = a.lat.hubOut[w];
                    if (hub < 0 || a.body.gone(hub)) continue;
                    const float v = length(a.body.v[(size_t)hub]) * 3.6f / kmh;
                    if (v > most) { most = v; at = kmh; }
                }
                for (int p = 0; p < (int)a.def.parts.size(); ++p)
                    if (const SoftBody* b = s.parts[0]->piece(p)) most = std::max(most, b->maxSpeed() * 3.6f / kmh);
            }
            for (int w = 0; w < a.lat.wheels; ++w) lost += a.wheel(w).lost;
        }
        char what[96];
        std::snprintf(what, sizeof(what), "%s into a 25 cm kerb at 40-80: no wheel thrown (under 2 of its speed)", n);
        check(most < 2.0f, what, most);
        if (lost || most >= 2.0f) std::printf("        worst at %.0f km/h, wheels lost %d\n", at, lost);
    }
}

// -------------------------------------------------------------- loose things --
struct Thing { const char* name; RigidShapeKind shape; float mass; Vec3 half; float radius; Vec3 at; float carKmh, speed; };

static void loose() {
    std::printf("[a car and what lies on the road]\n");
    const Thing things[] = {
        { "crate of 20 kg", RigidShapeKind::Box, 20.0f, Vec3(0.3f), 0.0f, Vec3(0, 0.3f, 0), 50.0f, 0.0f },
        { "crate of 300 kg", RigidShapeKind::Box, 300.0f, Vec3(0.5f), 0.0f, Vec3(0, 0.5f, 0), 50.0f, 0.0f },
        { "the same at the corner", RigidShapeKind::Box, 300.0f, Vec3(0.5f), 0.0f, Vec3(0.9f, 0.5f, 0), 50.0f, 0.0f },
        { "the 300 kg crate as a hull", RigidShapeKind::Hull, 300.0f, Vec3(0.5f), 0.0f, Vec3(0, 0.5f, 0), 50.0f, 0.0f },
        { "the 300 kg crate of two halves", RigidShapeKind::Compound, 300.0f, Vec3(0.5f), 0.0f, Vec3(0, 0.5f, 0), 50.0f, 0.0f },
        { "block of 1500 kg", RigidShapeKind::Box, 1500.0f, Vec3(0.75f), 0.0f, Vec3(0, 0.75f, 0), 50.0f, 0.0f },
        { "wheel at 90 km/h into a standing car", RigidShapeKind::Wheel, 18.0f, Vec3(0.3f, 0.1f, 0.3f), 0.3f, Vec3(0.3f, 0.9f, 2.0f), 0.0f, -25.0f },
    };
    for (const Thing& d : things) {
        Pileup s;
        s.go();
        CarHybrid& a = s.add(CarKind::Hatchback, Vec3(0, 0, -4), 0.0f, d.carKmh);
        RigidBody r;
        r.shape = d.shape; r.half = d.half; r.radius = d.radius; r.x = d.at;
        if (d.shape == RigidShapeKind::Hull || d.shape == RigidShapeKind::Compound) {
            PropShape p[2];
            const int parts = d.shape == RigidShapeKind::Hull ? 1 : 2;
            for (int k = 0; k < parts; ++k) {
                p[k].half = d.half;
                if (parts == 2) { p[k].half.x *= 0.5f; p[k].c.x = (k ? 0.5f : -0.5f) * d.half.x; }
                else {
                    p[k].kind = PropShapeKind::Hull;
                    for (int c = 0; c < 8; ++c) p[k].points.push_back(Vec3((c & 1) ? d.half.x : -d.half.x, (c & 2) ? d.half.y : -d.half.y, (c & 4) ? d.half.z : -d.half.z));
                }
            }
            ShapeIn in[2];
            for (int k = 0; k < parts; ++k) { in[k].shape = &p[k]; in[k].mass = d.mass / parts; in[k].piece = k; }
            check(makeBody(in, parts, d.at, Quat::identity(), r), "a body made of its shapes", parts);
        } else rigidSetMass(r, d.mass);
        r.v = Vec3(0, 0, d.speed);
        r.friction = 0.6f;
        const int id = s.pw.rigids().addBody(r);
        auto all = [&]() {
            const RigidBody& q = s.pw.rigids().body(id);
            const Vec3 w = rotate(conjugate(q.q), q.w);
            return energy(a) + 0.5f * d.mass * lengthSq(q.v) + 0.5f * (w.x * w.x / q.invI.x + w.y * w.y / q.invI.y + w.z * w.z / q.invI.z);
        };
        float hit = -1.0f, e0 = 0.0f, books = 0.0f, drift = 0.0f, inside = 0.0f;
        Vec3 p0;
        for (int i = 0; i < 288; ++i) {
            // Awake from the start: its own weight strains the metal by more
            // than a thrown wheel brings, and that is not of the blow.
            if (hit < 0.0f && d.carKmh == 0.0f && !a.latticeAwake()) a.wakeNow();
            const Vec3 was = s.pw.rigids().body(id).v, pc = momentum(a);
            const float ew = all();
            s.step();
            const RigidBody& q = s.pw.rigids().body(id);
            if (hit < 0.0f) {
                if (length(q.v - was) < 0.2f) continue;
                hit = s.t; e0 = ew; p0 = pc + was * d.mass;
            }
            books = std::max(books, all() / e0);
            if (s.t - hit < 0.1f) drift = std::max(drift, std::fabs((momentum(a) + q.v * d.mass - p0).z));
            if (d.shape == RigidShapeKind::Wheel) continue;
            const Quat qi = conjugate(q.modelRot());
            const Vec3 mid = q.modelPos();
            for (const SoftEdge& e : a.body.edges) for (int k = 0; k <= 10; ++k) {
                const Vec3 p = rotate(qi, lerp(a.body.pos(e.a), a.body.pos(e.b), (float)k * 0.1f) - mid);
                inside = std::max(inside, std::min(d.half.x - std::fabs(p.x), std::min(d.half.y - std::fabs(p.y), d.half.z - std::fabs(p.z))));
            }
        }
        std::printf("      %s\n", d.name);
        check(hit > 0.0f && books < 1.02f, "  no energy made (2%), %", 100.0f * books);
        // The road takes some through the tyres and under the crate: at most
        // its grip on the two of them for the tenth of a second it is watched.
        const float road = 1.1f * 9.81f * (a.car.spec.mass + d.mass) * 0.1f;
        check(drift < road, "  what one lost the other got, but for the road's grip, share of that", drift / road);
        check(inside < 0.03f, "  the car's metal in it (under 0.03 m)", inside);
    }
}

// ---------------------------------------------------------- its own parts --
// A crumpled car's own parts against each other, and what comes off a car
// against it.
static void ownParts() {
    std::printf("[a car's own parts: bonnet and engine, bumper and rails, doors and wings]\n");
    int awake = 0;
    for (const char* n : { "hatch", "sports", "van", "muscle", "ev", "suv", "pickup", "box_truck", "tractor", "bus" }) {
        Vec3 lo, hi;
        reach(n, lo, hi);
        Pileup s;
        s.world.addBox(Vec3(0, 1.5f, hi.z + 1.0f), Vec3(5, 1.5f, 0.5f));
        s.go();
        CarHybrid& a = s.add(n, Vec3(), 0.0f, 60.0f);
        std::set<uint32_t> built;
        piercedSelf(a.body, built, true);
        float slept = -1.0f;
        Pierced p;
        for (int i = 0; i < 240 * 6 && slept < 0.0f; ++i) {
            a.input.brake = i > 200 ? 1.0f : 0.0f;
            s.step();
            if (i == 200) p = piercedSelf(a.body, built, false);
            if (i > 240 && !a.latticeAwake()) slept = s.t;
        }
        // Two skins' thickness. Bonnets went 8 to 11 cm into engines before.
        char what[96];
        std::snprintf(what, sizeof(what), "%s: no part through another by over 6 cm (%d places), m", n, p.count);
        check(p.deepest < 0.06f, what, p.deepest);
        awake += slept < 0.0f;
    }
    check(awake == 0, "and every wreck sleeps within 6 s, those that do not", awake);

    std::printf("[torn off at 30 km/h: it leaves the car, is not thrown, and lies still]\n");
    struct Off { const char *car, *part; };
    for (const Off& o : { Off{ "box_truck", "box" }, Off{ "tipper", "bed" }, Off{ "pickup", "bed" }, Off{ "hatch", "hood" }, Off{ "hatch", "engine" }, Off{ "van", "bumper_f" } }) {
        Pileup s;
        s.go();
        CarHybrid& a = s.add(o.car, Vec3(), 0.0f, 30.0f);
        a.wakeNow();
        s.step();
        const int part = a.def.part(o.part);
        const float bent = a.body.plasticWork();
        s.parts[0]->tearOff(part);
        float up = -1.0f, high = 0.0f, slept = -1.0f;
        for (int i = 0; i < 240 * 12 && slept < 0.0f; ++i) {
            a.input.brake = i > 240 ? 1.0f : 0.0f;
            s.step();
            const SoftBody* b = s.parts[0]->piece(part);
            if (!b) continue;
            Vec3 c;
            float m = 0.0f;
            for (int k = 0; k < b->nodeCount(); ++k) { c += b->pos(k) * b->nmass[(size_t)k]; m += b->nmass[(size_t)k]; }
            if (up < 0.0f) up = c.y / m;
            high = std::max(high, c.y / m);
            if (!b->awake()) slept = s.t;
        }
        const SoftBody* b = s.parts[0]->piece(part);
        char what[96];
        std::snprintf(what, sizeof(what), "%s: its %s rises no more than 10 cm, m", o.car, o.part);
        check(b && high - up < 0.10f, what, high - up);
        check(slept > 0.0f, "     and sleeps (within 12 s), s", slept);
        check(a.body.plasticWork() - bent < 100.0f, "     bending nothing on the way (under 100 J), J", a.body.plasticWork() - bent);
    }

    std::printf("[a bumper torn off a crushed nose, the ends of the rails in it: it falls]\n");
    for (const char* n : { "pickup", "suv", "hatch" }) {
        Vec3 lo, hi;
        reach(n, lo, hi);
        Pileup s;
        s.world.addBox(Vec3(0, 1.5f, hi.z + 1.0f), Vec3(5, 1.5f, 0.5f));
        s.go();
        CarHybrid& a = s.add(n, Vec3(), 0.0f, 50.0f);
        const int part = a.def.part("bumper_f");
        for (int i = 0; i < 240 * 4; ++i) {
            a.input.brake = i > 200 ? 1.0f : 0.0f;
            if (i == 360) { a.wakeNow(); s.parts[0]->tearOff(part); }
            s.step();
        }
        const SoftBody* b = s.parts[0]->piece(part);
        float low = 1.0e9f;
        for (int k = 0; b && k < b->nodeCount(); ++k) low = std::min(low, b->pos(k).y - b->radius[(size_t)k]);
        char what[96];
        std::snprintf(what, sizeof(what), "%s: 2.5 s on it lies on the road, its lowest at (0.05), m", n);
        check(low < 0.05f, what, low);
    }
}

// ------------------------------------------------------- waking and sleeping --
// Glancing: the car slides on along what it met, and carries the mark of it.
// For gross errors only. A car that meets a barrier at up to 20 degrees and
// is not caught by it leaves along it and upright (that is what EN 1317 asks
// of the barrier); friction of 0.55 on the blow and on the lean that follows
// takes up to half of the speed at 20 degrees.
static void glancing() {
    std::printf("\n-- glancing: a wall, a guard rail, a post, a car, 30 to 100 km/h --\n");
    enum Kind { Wall, Rail, Post, Along, Oncoming };
    const char* names[] = { "wall", "rail", "post", "car", "oncoming car" };
    struct C { Kind kind; float deg, kmh; };      // of a post: deg is cm of overlap
    Vec3 lo, hi;
    reach("hatch", lo, hi);
    // Its side, not its mirror.
    hi.x = 0.5f * vehicleDef("hatch").width;
    lo.x = -hi.x;
    float kept = 1.0f, rise = 0.0f, spin = 0.0f, shortest = 9.0f, most = 0.0f, band = 9.0f;
    bool named = true;
    for (const C& c : { C{ Wall, 5, 30 }, C{ Wall, 10, 60 }, C{ Wall, 20, 60 }, C{ Wall, 20, 100 }, C{ Rail, 5, 60 }, C{ Rail, 10, 100 }, C{ Rail, 20, 60 },
                        C{ Post, 3, 30 }, C{ Post, 5, 60 }, C{ Post, 5, 100 }, C{ Post, 10, 60 }, C{ Post, 10, 100 },
                        C{ Along, 5, 60 }, C{ Along, 10, 100 }, C{ Along, 20, 60 }, C{ Oncoming, 5, 60 }, C{ Oncoming, 5, 100 } }) {
        Pileup s;
        const float an = c.kind == Post ? 0.0f : c.deg * DEG2RAD, over = 0.01f * c.deg;
        const float corner = -lo.x * std::cos(an) + hi.z * std::sin(an);
        const Vec3 at = c.kind == Post ? Vec3() : Vec3(corner + 2.0f * std::sin(an), 0, 0);
        if (c.kind == Wall) s.world.addBox(Vec3(-0.5f, 1.0f, 100.0f), Vec3(0.5f, 1.5f, 200.0f));
        if (c.kind == Rail) {
            s.world.addBox(Vec3(-0.04f, 0.55f, 100.0f), Vec3(0.04f, 0.16f, 200.0f));
            for (int k = -5; k < 40; ++k) s.world.addBox(Vec3(-0.15f, 0.35f, 2.0f * k), Vec3(0.06f, 0.36f, 0.08f));
        }
        if (c.kind == Post) s.world.addCapsule(Vec3(lo.x + over - 0.12f, -0.5f, hi.z + 2.0f), Vec3(lo.x + over - 0.12f, 3.0f, hi.z + 2.0f), 0.12f);
        s.go();
        CarHybrid& a = s.add("hatch", at, -an, c.kmh);
        const float z = (2.0f + hi.z) * std::cos(an);
        if (c.kind == Along) s.add("hatch", Vec3(-hi.x, 0, z + 0.5f), 0.0f, 0.5f * c.kmh);
        if (c.kind == Oncoming) s.add("hatch", Vec3(-hi.x, 0, z + hi.z), PI, 0.0f);
        const Vec3 v0 = a.car.velocity();
        Vec3 v1 = v0;
        float w = 0.0f;
        const float y0 = a.car.position().y;
        // The stripe along the near side, car space, as CrashShell draws a Scrape.
        float hit = -1.0f, up = 0.0f, work = 0.0f, z0 = 9.0f, z1 = -9.0f;
        bool part = false;
        a.events.clear();
        for (int i = 0; i < 720 && (hit < 0.0f || s.t < hit + 1.5f); ++i) {
            s.step();
            if (hit < 0.0f && !a.body.rubs.empty()) hit = s.t;
            up = std::max(up, a.car.position().y - y0);
            // How it goes on is asked after 0.6 s, its marks when it is over.
            if (hit < 0.0f || s.t < hit + 0.6f) { v1 = a.car.velocity(); w = std::fabs(a.car.angularVel().y); }
            for (const CrashEvent& e : a.events)
                if (e.type == CrashEventType::Scrape) {
                    const Quat back = conjugate(a.car.rotation());
                    const Vec3 p = rotate(back, e.point - a.car.position()), d = rotate(back, e.dir);
                    work += e.value;
                    part |= e.part >= 0;
                    if (p.x > -0.55f) continue;
                    const float half = std::min(0.5f * std::fabs(d.z), 0.6f);
                    z0 = std::min(z0, std::max(p.z - half, lo.z));
                    z1 = std::max(z1, std::min(p.z + half, hi.z));
                }
            a.events.clear();
        }
        const float k = length(v1) / length(v0);
        const float lost = 0.5f * a.body.mass() * (lengthSq(v0) - lengthSq(a.car.velocity()));
        std::printf("  %-12s %2.0f %s %3.0f km/h: %2.0f%% of the speed kept, spin %.1f rad/s, up %.2f m; stripe %.1f m, %.0f of %.0f kJ\n",
                    names[c.kind], c.deg, c.kind == Post ? "cm " : "deg", c.kmh, 100.0f * k, w, up, std::max(0.0f, z1 - z0), work / 1e3f, lost / 1e3f);
        kept = std::min(kept, k);
        rise = std::max(rise, up);
        spin = std::max(spin, w);
        most = std::max(most, work / std::max(1.0f, lost));
        named &= part;
        if (c.kind == Post) shortest = std::min(shortest, z1 - z0);
        if ((c.kind == Wall || c.kind == Rail) && c.deg >= 10.0f) band = std::min(band, z1 - z0);
    }
    check(kept > 0.45f, "slides on: least of its speed kept after 0.6 s (0.45)", kept);
    check(spin < 1.0f, "nothing snags and spins it, rad/s (1)", spin);
    check(rise < 0.10f, "nor climbs or hops, m (0.1)", rise);
    check(named, "and is marked every time, on a part that has a name", named ? 1.0 : 0.0);
    check(band > 0.5f * (hi.z - lo.z), "met at 10 degrees and more a wall and a rail mark half its length, m (2.2)", band);
    check(shortest > 0.5f, "a post leaves a stripe and not a dab: over two of its widths, m (0.5)", shortest);
    check(most < 1.0f, "rubbing takes no more than was lost", most);

    // Steeper and faster than this the corner throws the car off the rail, and
    // the front door passes it by a few centimetres.
    float least = 1.0e9f;
    for (float kmh : { 40.0f, 50.0f, 60.0f }) {
        Pileup s;
        s.world.addBox(Vec3(-0.04f, 0.55f, 100.0f), Vec3(0.04f, 0.16f, 200.0f));
        s.go();
        const float an = 10.0f * DEG2RAD;
        CarHybrid& a = s.add("hatch", Vec3(hi.x * std::cos(an) + (hi.z + 2.0f) * std::sin(an), 0, 0), -an, kmh);
        for (int i = 0; i < 480; ++i) s.step();
        float J = 0.0f;
        for (const CrashEvent& e : a.events) if (e.type == CrashEventType::Scrape && e.part == a.def.part("door_fl")) J += e.value;
        least = std::min(least, J);
    }
    check(least > 1000.0f, "a rail at 10 degrees, 40 to 60 km/h, scratches the front door, least J (1000)", least);
}

static void waking() {
    std::printf("[a parked car asleep]\n");
    struct Case { const char* what; float x, kmh; bool wakes; };
    for (const Case& c : { Case{ "hit at 15 km/h it wakes", 0.0f, 15.0f, true }, Case{ "passed at 50 km/h, 0.3 m off, it sleeps on", 2.1f, 50.0f, false },
                           Case{ "passed at 120 km/h, 0.3 m off, it sleeps on", 2.1f, 120.0f, false } }) {
        Pileup s;
        s.go();
        CarHybrid& parked = s.add(CarKind::Hatchback, Vec3(), 0.0f, 0.0f);
        for (int i = 0; i < 240; ++i) s.step();
        s.add(CarKind::Hatchback, Vec3(c.x, 0, -9), 0.0f, c.kmh);
        const int was = parked.wakes;
        for (int i = 0; i < (int)(240.0f * 18.0f / (c.kmh / 3.6f)); ++i) s.step();
        check((parked.wakes > was) == c.wakes, c.what, parked.wakes - was);
        if (c.wakes) check(length(parked.car.position() - Vec3(0, parked.car.position().y, 0)) > 0.05f, "  and is pushed along, m", length(parked.car.position()));
    }
}

// ------------------------------------------- the same on any number of threads --
static uint64_t digest(const Pileup& s) {
    uint64_t h = 1469598103934665603ull;
    auto eat = [&](const Vec3& v) { uint32_t u[3]; std::memcpy(u, &v, sizeof(u)); for (uint32_t k : u) h = (h ^ k) * 1099511628211ull; };
    for (const auto& c : s.cars) {
        for (int i = 0; i < c->body.nodeCount(); ++i) { eat(c->body.pos(i)); eat(c->body.v[(size_t)i]); }
        eat(c->car.position()); eat(c->car.velocity());
    }
    for (int i = 0; i < s.pw.rigids().bodyCount(); ++i) eat(s.pw.rigids().body(i).x);
    return h;
}

static void threads() {
    std::printf("[nine cars and a crate in three crashes]\n");
    uint64_t one = 0;
    bool same = true;
    for (int workers : { 0, 1, 3, 7 }) {
        Pileup s;
        s.go(workers);
        for (int k = 0; k < 3; ++k) {
            const float x = 12.0f * (float)k;
            s.add(CarKind::Hatchback, Vec3(x, 0, -4), 0.0f, 50.0f);
            s.add(CarKind::Van, Vec3(x - 0.3f * (float)k, 0, 4), PI, 45.0f);
            s.add(CarKind::Sports, Vec3(x + 5.0f, 0, 0.5f), -0.5f * PI, 50.0f);
        }
        RigidBody r;
        r.half = Vec3(0.4f); r.x = Vec3(0.2f, 0.4f, 0);
        rigidSetMass(r, 60.0f);
        s.pw.rigids().addBody(r);
        for (int i = 0; i < 360; ++i) s.step();
        const uint64_t d = digest(s);
        if (workers == 0) one = d;
        same &= d == one;
    }
    check(same, "on 1, 2, 4 and 8 threads the same to the bit", same);
}

// -------------------------------------------------------------- what it costs --
static void cost() {
    std::printf("[what two crashing cars cost]\n");
    const int frames = 24;
    struct Setup { const char* name; Vec3 a; float yaw; Vec3 b; float yawB, kmhB; };
    float top = 0.0f;
    long long allocs = 0, byParts = 0;
    for (const Setup& c : { Setup{ "head on", Vec3(0, 0, -4), 0.0f, Vec3(0, 0, 4), PI, 50.0f }, Setup{ "40% offset", Vec3(0, 0, -4), 0.0f, Vec3(-1.08f, 0, 4), PI, 50.0f },
                            Setup{ "into the side", Vec3(-5, 0, -0.2f), 0.5f * PI, Vec3(), 0.0f, 0.0f } }) {
        std::vector<float> best((size_t)frames, 1.0e9f);
        // The last without its parts: tearing a piece off makes a body, and that
        // is theirs to do. The contact itself may not allocate.
        for (int rep = 0; rep < 6; ++rep) {
            const bool bare = rep == 5;
            Pileup s;
            s.go();
            s.add(CarKind::Hatchback, c.a, c.yaw, 50.0f);
            CarHybrid& b = s.add(CarKind::Hatchback, c.b, c.yawB, c.kmhB);
            if (bare) for (size_t i = 0; i < s.cars.size(); ++i) s.cars[i]->removeSystem(s.parts[i].get());
            for (int i = 0; i < 480 && !b.latticeAwake(); ++i) s.step();
            for (int f = 0; f < frames; ++f) {
                // The first frame is the two meeting: that is what is warm after it.
                const long long was = g_allocs.load();
                const auto t0 = std::chrono::steady_clock::now();
                for (int k = 0; k < 4; ++k) s.step();
                if (!bare) best[(size_t)f] = std::min(best[(size_t)f], std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count());
                if (f > 0) (bare ? allocs : byParts) += g_allocs.load() - was;
            }
        }
        float worst = 0.0f, mean = 0.0f;
        for (float m : best) { worst = std::max(worst, m); mean += m / (float)frames; }
        std::printf("        %-14s worst frame %.2f ms, mean %.2f\n", c.name, worst, mean);
        top = std::max(top, worst);
    }
    check(top < 1.5f, "worst 60 Hz frame of two crashing cars, one core, ms (under 1.5)", top);
    std::printf("        with their parts on, allocated in a crash: %.0f times\n", (double)byParts / 15.0);
    check(allocs == 0, "and nothing allocated by the contact once they have met", (double)allocs);
}

int main() {
    carIntoCar();
    trucks();
    posts();
    tyres();
    loose();
    ownParts();
    glancing();
    waking();
    threads();
    cost();
    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
