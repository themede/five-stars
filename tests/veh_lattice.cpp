// =============================================================================
//  veh_lattice.cpp - lattices of vehicles on a frame, and a truck into a wall.
//
//  Everything on a frame the catalogue has, empty and loaded; the box truck
//  changed in ways it has not (no box, rails three metres longer, a deck); and
//  defs of a handful of parts. Each keeps the laws the car lattices keep
//  (phys_car, PLAN 5.1): the mass, centre and inertia it was asked for, one
//  structure, no beam between masses 20 times apart, no node whose beams all
//  lie in one plane, a second at rest without creeping a millimetre or
//  yielding anywhere, the same a kilometre from the origin; and every part
//  of the def that bends by itself has a group of its own that weighs what
//  the def says.
//
//  Then the box truck meets a rigid wall at 30, 50 and 80 km/h.
//
//  What to expect of it, since nobody publishes the crash pulse of a 7.5 tonne
//  cab-over (SAE 785111 tested one of 7 t and gives only shares; UN R29 tests
//  the cab, not the truck). All from the def's own numbers:
//
//   - The rails are the strongest thing there: two channels 0.22 m deep of
//     500 MPa steel fold at some 1 to 1.5 MN, which is 22-33 g for 4.7 t. The
//     cab adds 0.2 MN, the engine once the wall gets to it another 0.36 (four
//     mounts of 90 kN). So 30 km/h is a peak of 12-40 g, 50 of 18-55 g and
//     80, with the block against the wall, 25-80 g.
//   - Stopping from v at a mean of half that peak takes 0.15-0.35 m, 0.3-0.75
//     and 0.6-1.25 m. The bumper gives a quarter of a metre before the rails'
//     ends, so they come back 0-0.2, 0.05-0.55 and 0.3-1.0 m: never as far as
//     the axle, 0.90 m behind them.
//   - Behind the first axle the rails stay straight: a truck that hit a wall
//     at 50 can be towed on its own wheels. 1 cm off at 30, 2 at 50, 5 at 80.
//   - The cab's face is in the bumper's plane and folds as far as the truck
//     stops less what it slides: 5-45 cm at 30, where UN R29 would still find
//     room for its dummy (over 1.1 of the 1.7 m left), 15-90 at 50, over 40 at
//     80. It stays on the frame at 30 and 50 (R29 again: some mount holds).
//   - The engine stays under the floor of the cab, and under the cab.
//   - Eight bolts of 40 kN hold a box of 1.1 t to 29 g. It sits still to a few
//     centimetres at 30, has crept at 50 (0.5-25 cm), and at 80 is up against
//     the cab (over 4 cm, and no more than the cab leaves it).
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\veh_lattice.cpp
//       src\phys\VehicleLattice.cpp src\phys\CarLattice.cpp src\phys\CarHybrid.cpp src\phys\Static.cpp src\phys\Soft.cpp
//       src\phys\Rigid.cpp src\phys\Collide.cpp src\phys\World.cpp src\phys\Jobs.cpp
//       src\vehicle\VehicleDef.cpp src\vehicle\Chassis.cpp src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp
//       /I src /Fobuild\tobj\ /Fe:build\veh_lattice.exe
// =============================================================================
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include "veh_defs.h"
#include "veh_lattice.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-66s got %.6g\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-66s %.6g\n", what, got);
}

// ------------------------------------------------------------ variations ----
// Weighs a changed def again: mass and centre from what is left on it.
static void weigh(VehicleDef& d) {
    float m = 0.0f;
    Vec3 c;
    for (const PartDef& p : d.parts) { m += p.mass; c += p.center * p.mass; }
    for (int s = 0; s < d.wheelCount(); ++s) { const float w = d.axles[(size_t)s / 2].wheelMass; m += w; c += d.wheelAt(s) * w; }
    d.mass = m;
    d.cg = c / m;
    for (AxleDef& a : d.axles) a.load = 0.0f;
    const std::vector<float> stand = axleLoads(d);
    for (size_t i = 0; i < d.axles.size(); ++i) { d.axles[i].load = stand[i]; d.axles[i].ratedLoad = std::max(d.axles[i].ratedLoad, stand[i]); }
}

static void drop(VehicleDef& d, const std::string& name) {
    const int at = d.part(name.c_str());
    if (at < 0) return;
    std::vector<int> to(d.parts.size(), -1);
    std::vector<PartDef> left;
    for (size_t i = 0; i < d.parts.size(); ++i) {
        PartDef p = d.parts[i];
        if ((int)i == at || (p.parent >= 0 && to[(size_t)p.parent] < 0)) continue;
        if (p.parent >= 0) p.parent = to[(size_t)p.parent];
        to[i] = (int)left.size();
        left.push_back(p);
    }
    d.parts = left;
}

static std::vector<VehicleDef> vehicles() {
    std::vector<VehicleDef> v;
    // With what they are made to carry beside empty: the box truck at its
    // plated 7.5 t, a tipper's load, a full semi-trailer, a bus with 65 people.
    auto both = [&](const VehicleDef& d, float kg) {
        v.push_back(d);
        v.push_back(d);
        v.back().name += "_loaded";
        v.back().cargo = kg;
    };
    both(vehicleDef("pickup"), 700.0f);
    v.push_back(vehicleDef("suv"));
    const VehicleDef truck = vehicleDef("box_truck");
    both(truck, 2800.0f);
    both(vehicleDef("tipper"), 13000.0f);
    v.push_back(vehicleDef("tractor"));
    both(vehicleDef("semi_trailer"), 20000.0f);
    both(vehicleDef("bus"), 4500.0f);

    // What the catalogue has not.
    VehicleDef bare = truck;                  // cab and rails
    bare.name = "no_box";
    drop(bare, "box");
    bare.height = 2.38f;
    weigh(bare);
    v.push_back(bare);

    VehicleDef lng = truck;                   // three metres more between the axles
    lng.name = "long_rails";
    const float cut = -0.9f, more = 3.0f;
    for (PartDef& p : lng.parts) {
        if (p.kind == PartKind::Frame || p.kind == PartKind::CargoBox) {
            p.mass *= (p.half.z + 0.5f * more) / p.half.z;
            p.half.z += 0.5f * more;
            p.center.z -= 0.5f * more;
            for (Vec3& q : p.joint.at) if (q.z < cut) q.z -= more;
        } else if (p.center.z < cut) {
            p.center.z -= more;
            for (Vec3& q : p.joint.at) q.z -= more;
            for (Vec3& q : p.joint.latch) q.z -= more;
        }
    }
    lng.axles.back().z -= more;
    lng.length += more;
    weigh(lng);
    v.push_back(lng);

    VehicleDef deck = bare;                   // a steel deck bolted where the box was
    deck.name = "flat_bed";
    {
        PartDef p = truck.parts[(size_t)truck.part("box")];
        p.name = "bed"; p.kind = PartKind::FlatBed; p.material = PartMaterial::Steel;
        p.center.y = 1.0f; p.half.y = 0.12f; p.mass = 620.0f;
        deck.parts.push_back(p);
    }
    weigh(deck);
    both(deck, 2500.0f);

    // Defs with no more than the few parts a chassis needs: no axle beams, no
    // joints, no bumpers. Not all checkVehicleDef would have.
    for (VehicleDef d : { vehdefs::rigid3(), vehdefs::tractor42(), vehdefs::bus12() }) { weigh(d); d.name = "bare_" + d.name; v.push_back(d); }
    return v;
}

// ------------------------------------------------------------------ laws ----
static int findRoot(std::vector<int>& p, int i) {
    while (p[(size_t)i] != i) { p[(size_t)i] = p[(size_t)p[(size_t)i]]; i = p[(size_t)i]; }
    return i;
}

static bool holds(const Beam& b) { return b.kind != BeamKind::Support && b.kind != BeamKind::Limit; }

// How far out of a single plane a node's beams reach: 0 for a drum skin, the
// sine of the steepest beam to the plane the two most crossed ones span.
static float flattest(const SoftBody& b, int& worst) {
    std::vector<std::vector<Vec3>> dir((size_t)b.nodeCount());
    for (const Beam& m : b.beams)
        if (holds(m)) {
            const Vec3 e = normalize(b.x[m.b] - b.x[m.a]);
            dir[m.a].push_back(e);
            dir[m.b].push_back(e);
        }
    // A panel's point is held out of its plane by its fold.
    std::vector<uint8_t> panel(dir.size(), 0);
    for (const SoftFold& f : b.folds) if (f.press > 0.0f) panel[(size_t)f.p] = 1;
    float least = 1.0f;
    for (size_t i = 0; i < dir.size(); ++i) {
        if (panel[i]) continue;
        Vec3 n;
        for (size_t a = 0; a < dir[i].size(); ++a)
            for (size_t c = a + 1; c < dir[i].size(); ++c) {
                const Vec3 x = cross(dir[i][a], dir[i][c]);
                if (length(x) > length(n)) n = x;
            }
        float off = 0.0f;
        for (const Vec3& e : dir[i]) off = std::max(off, std::fabs(dot(e, normalizeSafe(n, Vec3(0, 1, 0)))));
        if (off < least) { least = off; worst = (int)i; }
    }
    return least;
}

// The body a second on its wheels: worst node against the rest of the lattice
// carried along (carFrame), and what gave way. Averages over a second, as
// phys_car does and for its reasons.
struct RestResult { float drift = 0, ke = 0, yield = 0; std::vector<Vec3> at; bool ok = false; };
static RestResult rest(const VehicleDef& d, const Vec3& off, bool print) {
    RestResult r;
    TruckStand S;
    if (!S.build(d, false, off)) return r;
    SoftBody& b = S.body;
    S.springs(d);
    S.settle();
    for (int i = 0; i < 240; ++i) S.step();
    auto mean = [&]() {
        std::vector<Vec3> m(b.x.size());
        for (int s = 0; s < 240; ++s) { S.step(); for (size_t i = 0; i < m.size(); ++i) m[i] += (b.pos((int)i) - off) / 240.0f; }
        return m;
    };
    const std::vector<Vec3> a = mean(), c = mean();
    std::vector<int> body;
    for (int i = 0; i < b.nodeCount(); ++i) if (S.lat.groups[(size_t)b.ngroup[(size_t)i]].name.rfind("wheel_", 0) != 0) body.push_back(i);
    // The later means in the frame of the earlier ones.
    SoftBody later = b;
    for (size_t i = 0; i < c.size(); ++i) later.x[i] = c[i];
    later.origin = Vec3();
    std::vector<Vec3> now;
    carSpaceNodes(later, body, a, now);
    int worst = 0;
    for (int i : body) { const float e = length(now[(size_t)i] - a[(size_t)i]); if (e > r.drift) { r.drift = e; worst = i; } }
    r.ke = b.kineticEnergy();
    r.yield = b.plasticWork();
    r.at = c;
    r.ok = true;
    if (print && r.drift > 1.0e-3f)
        std::printf("        node %d (%s, %+.2f %+.2f %+.2f) drifts %.4f m\n", worst, S.lat.groups[(size_t)b.ngroup[(size_t)worst]].name.c_str(),
                    S.rest[(size_t)worst].x, S.rest[(size_t)worst].y + d.totalCg().y, S.rest[(size_t)worst].z + d.totalCg().z, r.drift);
    if (print && r.yield > 0.0f)
        for (const Beam& m : b.beams)
            if (m.rest != m.rest0)
                std::printf("        %s beam of %s (%+.2f %+.2f %+.2f to %+.2f %+.2f %+.2f) flowed %.2f mm\n", beamKindName(m.kind), S.lat.groups[(size_t)m.group].name.c_str(),
                            S.rest[m.a].x, S.rest[m.a].y + d.totalCg().y, S.rest[m.a].z + d.totalCg().z, S.rest[m.b].x, S.rest[m.b].y + d.totalCg().y, S.rest[m.b].z + d.totalCg().z, (m.rest - m.rest0) * 1000.0f);
    return r;
}

// What the beams of one kind that hold a part give along `way` before they
// stay bent, against what the def says its points hold together.
static float holdsOfDef(const VehicleDef& d, const SoftBody& b, const CarLattice& lat, size_t part, BeamKind kind, const Vec3& way) {
    const PartJoint& j = d.parts[part].joint;
    const float made = kind == BeamKind::Latch ? j.latchStrength * (float)j.latch.size() : j.strength * (float)j.at.size();
    float f = 0.0f;
    for (const Beam& m : b.beams) {
        if (m.kind != kind || m.group != lat.groupOfPart[part]) continue;
        const float s = dot(normalize(b.x[m.b] - b.x[m.a]), way) * (b.ngroup[m.a] == m.group ? -1.0f : 1.0f);
        f += s > 0.0f ? m.yt * s : -m.yc * s;
    }
    return made > 0.0f ? f / made : 1.0f;
}

static bool isPane(PartKind k) { return k == PartKind::Windscreen || k == PartKind::RearWindow || k == PartKind::SideWindow; }

static void testLaws(const char* only) {
    std::printf("[a lattice for every vehicle on a frame]\n");
    for (const VehicleDef& d : vehicles()) {
        if (only && d.name != only) continue;
        const std::vector<std::string> bad = d.name.rfind("bare_", 0) == 0 ? std::vector<std::string>() : checkVehicleDef(d);
        for (const std::string& s : bad) std::printf("        %s\n", s.c_str());
        SoftBody b;
        CarLattice lat;
        const bool built = bad.empty() && buildVehicleLattice(d, b, lat);
        std::printf("      %s\n", d.name.c_str());
        check(built, "a def that passes, and a lattice for it", (double)bad.size());
        if (!built) continue;
        float m;
        Vec3 cg, I;
        latticeMass(b, m, cg, I);
        const Vec3 T = vehicleInertia(d);
        Vec3 pc;
        for (const PartDef& q : d.parts) pc += q.center * q.mass / d.totalMass();
        for (int s = 0; s < d.wheelCount(); ++s) pc += d.wheelAt(s) * (d.axles[(size_t)s / 2].wheelMass / d.totalMass());
        if (d.cargo > 0.0f) pc += d.cargoCentre() * (d.cargo / d.totalMass());
        if (length(pc - d.totalCg()) > 0.05f)
            std::printf("        the def's own parts balance at y %.2f z %+.2f, the def says %.2f %+.2f\n", pc.y, pc.z, d.totalCg().y, d.totalCg().z);
        std::printf("        %d nodes %d beams %d folds %d tris, %d groups; %.0f kg, inertia %.0f %.0f %.0f (def %.0f %.0f %.0f)\n", b.nodeCount(), b.beamCount(),
                    (int)b.folds.size(), (int)b.tris.size(), (int)lat.groups.size(), m, I.x, I.y, I.z, T.x, T.y, T.z);
        check(std::fabs(m / d.totalMass() - 1.0f) < 0.01f, "mass against the def, share", m / d.totalMass() - 1.0f);
        check(length(cg) < 0.01f, "centre of mass off the def's, m", length(cg));
        const float eI = std::max(std::fabs(I.x / T.x - 1), std::max(std::fabs(I.y / T.y - 1), std::fabs(I.z / T.z - 1)));
        check(eI < 0.05f, "worst inertia against the def, share", eI);
        std::vector<int> p((size_t)b.nodeCount());
        for (int i = 0; i < b.nodeCount(); ++i) p[(size_t)i] = i;
        for (const Beam& bm : b.beams) if (holds(bm)) p[(size_t)findRoot(p, bm.a)] = findRoot(p, bm.b);
        // A panel's point hangs on its fold, not on beams.
        for (const SoftFold& f : b.folds) if (f.press > 0.0f) p[(size_t)findRoot(p, f.p)] = findRoot(p, f.a);
        int loose = 0;
        for (int i = 0; i < b.nodeCount(); ++i) loose += findRoot(p, i) != findRoot(p, 0);
        check(loose == 0, "nodes not joined to the rest", loose);
        float ratio = 0.0f, shortest = 1e9f;
        const Beam* wr = nullptr;
        for (const Beam& bm : b.beams) {
            shortest = std::min(shortest, bm.rest0);
            const float q = std::max(b.nmass[bm.a], b.nmass[bm.b]) / std::min(b.nmass[bm.a], b.nmass[bm.b]);
            if (q > ratio) { ratio = q; wr = &bm; }
        }
        if (ratio > 20.0f)
            std::printf("        %.2f kg of %s and %.2f kg of %s\n", b.nmass[wr->a], lat.groups[(size_t)b.ngroup[wr->a]].name.c_str(), b.nmass[wr->b], lat.groups[(size_t)b.ngroup[wr->b]].name.c_str());
        check(ratio <= 20.0f, "worst mass ratio across a beam", ratio);
        check(shortest >= 0.02f, "shortest beam, m", shortest);
        int flat = 0;
        const float off = flattest(b, flat);
        if (off < 0.1f) std::printf("        node %d of %s\n", flat, lat.groups[(size_t)b.ngroup[(size_t)flat]].name.c_str());
        check(off >= 0.1f, "flattest node: its beams out of one plane, sine", off);
        // Every part that bends has its group, and it weighs what it should.
        // Shares move a little to meet the centre and the inertias; the parts
        // without nodes are on their holders.
        int missing = 0;
        float worstPart = 0.0f;
        std::string who;
        std::vector<float> want(d.parts.size(), 0.0f), got(d.parts.size(), 0.0f);
        for (size_t i = 0; i < d.parts.size(); ++i) {
            const PartKind k = d.parts[i].kind;
            const bool own = k == PartKind::Frame || k == PartKind::Cabin || k == PartKind::CargoBox || k == PartKind::FlatBed || k == PartKind::Engine ||
                             k == PartKind::Gearbox || k == PartKind::Radiator || k == PartKind::Battery || k == PartKind::FuelTank || k == PartKind::Door ||
                             k == PartKind::RollDoor || k == PartKind::BumperFront || k == PartKind::UnderrunBar || k == PartKind::Windscreen || k == PartKind::SideWindow ||
                             k == PartKind::Axle || k == PartKind::LandingGear || k == PartKind::FifthWheel || k == PartKind::Fender || k == PartKind::FrontEnd ||
                             k == PartKind::SlideDoor || k == PartKind::Hood || k == PartKind::Tailgate || k == PartKind::BumperRear || k == PartKind::RearWindow;
            if (own && lat.groupOfPart[i] < 0) { ++missing; std::printf("        %s has no group\n", d.parts[i].name.c_str()); }
            int at = (int)i;
            while (at > 0 && (lat.groupOfPart[(size_t)at] < 0 || isPane(d.parts[(size_t)at].kind))) at = d.parts[(size_t)at].parent;
            want[(size_t)at] += d.parts[i].mass;
            for (int n = 0; n < b.nodeCount(); ++n) if (b.ngroup[(size_t)n] == lat.groupOfPart[i]) got[i] += b.nmass[(size_t)n];
        }
        if (d.cargo > 0.0f) want[(size_t)d.cargoPart()] += d.cargo;
        for (size_t i = 0; i < d.parts.size(); ++i)
            if (want[i] > 0.0f && std::fabs(got[i] / want[i] - 1.0f) > worstPart) { worstPart = std::fabs(got[i] / want[i] - 1.0f); who = d.parts[i].name; }
        check(missing == 0, "parts that should have nodes and have none", missing);
        std::printf("        furthest from its weight: %s; fit off by", who.c_str());
        for (float e : lat.fitMissEach) std::printf(" %.4f", e);
        std::printf("\n");
        check(worstPart < 0.35f, "a part's nodes against its weight in the def, worst share", worstPart);
        float off1 = 0.0f;
        for (size_t i = 0; i < d.parts.size(); ++i) {
            if (d.parts[i].kind != PartKind::Door || d.parts[i].side == 0 || d.parts[i].half.x > d.parts[i].half.z || lat.groupOfPart[i] < 0) continue;
            for (BeamKind k : { BeamKind::Latch, BeamKind::Hinge }) {
                const float h = holdsOfDef(d, b, lat, i, k, Vec3((float)d.parts[i].side, 0, 0));
                if (std::fabs(h - 1.0f) > 0.3f) std::printf("        %s: its %ss hold %.2f of the def's\n", d.parts[i].name.c_str(), beamKindName(k), h);
                off1 = std::max(off1, std::fabs(h - 1.0f));
            }
        }
        check(off1 < 0.3f, "side doors' latches and hinges pulled outward against the def (30%), worst share off", off1);
        int hubs = 0;
        for (int s = 0; s < lat.wheels; ++s) {
            int mounts = 0;
            for (const Beam& bm : b.beams)
                mounts += bm.kind == BeamKind::Mount && (b.ngroup[bm.a] == lat.wheelGroup[s]) != (b.ngroup[bm.b] == lat.wheelGroup[s]);
            hubs += lat.hubIn[s] >= 0 && lat.hubOut[s] >= 0 && lat.strut[s] >= 0 && mounts == 6;
        }
        check(lat.wheels == d.wheelCount() && hubs == lat.wheels, "wheel stations with two hubs, a strut and six mounts", hubs);
        const RestResult r = rest(d, Vec3(), true);
        check(r.drift < 1.0e-3f, "a second at rest: worst node drift, m", r.drift);
        check(r.yield == 0.0f, "given way at rest, J", r.yield);
        const RestResult f = rest(d, Vec3(1000.0f, 0.0f, -1000.0f), false);
        float apart = 0.0f;
        for (size_t i = 0; i < f.at.size() && i < r.at.size(); ++i) apart = std::max(apart, length(f.at[i] - r.at[i]));
        check(f.ok && apart < 1.0e-3f, "1 km from the origin: worst node against at it, m", apart);
        check(f.ke < 0.05f * d.totalMass() / 1350.0f, "1 km from the origin: still moving, J", f.ke);
    }
}

// ----------------------------------------------------------------- crash ----
static void testCrash() {
    std::printf("[the box truck into a rigid wall]\n");
    const VehicleDef d = vehicleDef("box_truck");
    const TruckResult a = truckCrash(d, 30.0f, true), b = truckCrash(d, 50.0f, true), c = truckCrash(d, 80.0f, true);
    auto in = [](float v, float lo, float hi) { return v >= lo && v <= hi; };
    check(in(a.peakG, 12, 40), "30 km/h: frame's peak (12-40 g), g", a.peakG);
    check(in(b.peakG, 18, 55), "50 km/h: frame's peak (18-55 g), g", b.peakG);
    check(in(c.peakG, 25, 80), "80 km/h: frame's peak (25-80 g), g", c.peakG);
    check(in(a.pulseMs, 40, 130) && in(b.pulseMs, 45, 140) && in(c.pulseMs, 50, 160), "pulse (40-160 ms), 50 km/h, ms", b.pulseMs);
    check(in(a.frameCrush, 0.0f, 0.20f), "30 km/h: rails' front end in (0-20 cm), m", a.frameCrush);
    check(in(b.frameCrush, 0.05f, 0.55f), "50 km/h: rails' front end in (5-55 cm), m", b.frameCrush);
    check(in(c.frameCrush, 0.30f, 0.90f), "80 km/h: rails' front end in (30-90 cm, short of the axle), m", c.frameCrush);
    check(a.bow < 0.01f, "30 km/h: rails behind the axle out of true (1 cm), m", a.bow);
    check(b.bow < 0.02f, "50 km/h: rails behind the axle out of true (2 cm), m", b.bow);
    check(c.bow < 0.05f, "80 km/h: rails behind the axle out of true (5 cm), m", c.bow);
    check(in(a.cabShort, 0.05f, 0.45f), "30 km/h: cab folded (5-45 cm), m", a.cabShort);
    check(a.cabRoom > 1.1f, "30 km/h: room left in the cab (over 1.1 m), m", a.cabRoom);
    check(in(b.cabShort, 0.15f, 0.90f), "50 km/h: cab folded (15-90 cm), m", b.cabShort);
    check(c.cabShort > 0.40f && c.cabShort > b.cabShort, "80 km/h: cab folded (over 40 cm), m", c.cabShort);
    check(a.cabMountsTorn < a.cabMounts && b.cabMountsTorn < b.cabMounts, "50 km/h: the cab is still on the frame, mount beams torn", b.cabMountsTorn);
    check(std::min(a.engineUnder, std::min(b.engineUnder, c.engineUnder)) > -0.02f, "engine under the cab's floor at all three, least, m", std::min(a.engineUnder, std::min(b.engineUnder, c.engineUnder)));
    check(c.engineBack > 0.05f, "80 km/h: engine driven back (over 5 cm), m", c.engineBack);
    check(std::fabs(a.boxForward) < 0.05f, "30 km/h: box shifted (under 5 cm), m", a.boxForward);
    check(in(b.boxForward, 0.005f, 0.25f), "50 km/h: box shifted (0.5-25 cm), m", b.boxForward);
    check(c.boxForward > 0.04f, "80 km/h: box shifted (over 4 cm), m", c.boxForward);
    float worst = 0.0f;
    for (const TruckResult* r : { &a, &b, &c }) worst = std::max(worst, std::max(r->energyErr, -4.0f * r->energyErr));
    check(worst < 0.20f, "game step: none made (over 5%), under a fifth lost, share", worst);
    float fine = 0.0f;
    for (float kmh : { 30.0f, 50.0f, 80.0f }) {
        const float e = truckCrash(d, kmh, false, 384, 0.15f).energyErr;
        std::printf("        %3.0f km/h on 384 sub steps, first 150 ms: energy unaccounted %.1f%%\n", kmh, e * 100.0f);
        fine = std::max(fine, std::fabs(e));
    }
    check(fine < 0.05f, "energy unaccounted on fine steps, share of the start", fine);
}

// One vehicle by name, or "crash", while working on it.
// A hatch drawn along a rail at the height of its doors: dents where the rail
// went, and the rest of the car as it was.
static void testScrape() {
    std::printf("[drawn along a rail at 40 km/h]\n");
    SoftBody b;
    CarLattice lat;
    const VehicleDef d = vehicleDef("hatch");
    if (!buildVehicleLattice(d, b, lat)) { check(false, "a lattice for it", 0); return; }
    const std::vector<Vec3> was = b.x;
    b.transform(Quat::identity(), Vec3(0.0f, d.totalCg().y, 0.0f));
    b.canSleep = false;
    float side = 0.0f, nose = 0.0f;
    for (const SoftFold& f : b.folds) if (f.press > 0.0f) side = std::max(side, was[f.p].x);
    for (const Vec3& p : was) nose = std::max(nose, p.z);
    StaticWorld w;
    w.setGround(0.0f);
    w.addCapsule(Vec3(side + 0.03f, 0.76f, nose + 0.2f), Vec3(side + 0.03f, 0.76f, nose + 9.0f), 0.10f);
    w.build();
    PhysWorld pw;
    pw.init(&w, 0);
    pw.add(&b);
    for (int i = 0; i < 120; ++i) pw.stepOnce();
    const float a = 2.0f * DEG2RAD, v = 40.0f / 3.6f;
    b.setVelocity(Vec3(std::sin(a) * v, 0.0f, std::cos(a) * v));
    for (int i = 0; i < 240; ++i) pw.stepOnce();
    std::vector<Vec3> now;                 // back in the car's space, by its cabin
    carSpaceNodes(b, lat.cabin, was, now);
    int dents = 0, far = 0;
    float deep = 0.0f, bent = 0.0f;
    bool sane = true;
    for (const SoftFold& f : b.folds) {
        const float in = std::fabs(f.gap - f.flat);
        if (f.press <= 0.0f || in < 0.015f) continue;
        ++(was[f.p].x > 0.0f ? dents : far);
        deep = std::max(deep, in);
    }
    for (int i = 0; i < b.nodeCount(); ++i) {
        const Vec3 off = now[(size_t)i] - was[(size_t)i];
        sane = sane && length(off) < 10.0f;
        const std::string& k = lat.groups[(size_t)b.ngroup[(size_t)i]].kind;
        if (k == "body" && (was[(size_t)i].x < 0.2f || was[(size_t)i].y > 0.45f)) bent = std::max(bent, length(off));
    }
    check(sane, "every node still somewhere near the car", sane);
    check(dents >= 3, "points of its side dented over 1.5 cm (3 or more)", dents);
    check(deep < 0.20f, "the deepest dent (under 20 cm), m", deep);
    check(far == 0, "points of the other side dented", far);
    check(bent < 0.03f, "the roof and the other side of the body moved (under 3 cm), m", bent);
}

int main(int argc, char** argv) {
    const std::string what = argc > 1 ? argv[1] : "";
    if (what != "crash" && what != "scrape") testLaws(what.empty() ? nullptr : what.c_str());
    if (what.empty() || what == "crash") testCrash();
    if (what.empty() || what == "scrape") testScrape();
    std::printf(g_fail ? "\nFAILED (%d failures)\n" : "\nall good (0 failures)\n", g_fail);
    return g_fail ? 1 : 0;
}
