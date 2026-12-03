// =============================================================================
//  phys_car.cpp - a car's lattice, and the car driven into a wall.
//
//  Stage F4 of docs/physics/PLAN.md. Every CarKind gets a lattice from its
//  ChassisSpec, and each one is checked the way the forge will check the
//  ones it writes (PLAN 5.1): mass, centre of mass and inertia against the
//  chassis, one connected structure, no beam under 2 cm, surface nodes 2-5 cm,
//  no beam joining two masses more than 20 times apart, a second on its
//  wheels without a node moving a millimetre or a beam giving way, and the
//  `phys_car` text read back to the same body.
//
//  Then the hatchback goes straight into a rigid wall at 30, 60 and 100 km/h
//  and each crash is judged against what such a crash does to a real car:
//  how far the nose stays crushed, the peak deceleration of the cabin and how
//  long the pulse lasts, what happened to the cabin, the doors, the wheels,
//  the hood and the engine, and whether the energy adds up - what the car
//  had at the start against what is left plus everything that took some.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_car.cpp
//       src\phys\CarLattice.cpp src\phys\CarHybrid.cpp src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp
//       src\phys\Collide.cpp src\phys\World.cpp src\phys\Jobs.cpp
//       src\vehicle\Chassis.cpp src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp
//       /I src /Fobuild\tobj\ /Fe:build\phys_car.exe
// =============================================================================
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include "../src/phys/World.h"
#include "phys_car.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-66s got %.6g\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-66s %.6g\n", what, got);
}

static int findRoot(std::vector<int>& p, int i) {
    while (p[(size_t)i] != i) { p[(size_t)i] = p[(size_t)p[(size_t)i]]; i = p[(size_t)i]; }
    return i;
}

// ------------------------------------------------------------ every kind ----
static void testKinds() {
    std::printf("[a lattice for every car]\n");
    float worstMass = 0, worstCg = 0, worstI = 0, worstDrift = 0, worstRatio = 0, shortest = 1e9f;
    int disconnected = 0, badRadius = 0, yielded = 0, roundTrip = 0;
    for (int ki = 0; ki < (int)CarKind::Count; ++ki) {
        const CarKind kind = (CarKind)ki;
        const CarDims d = carDimsOf(kind);
        SoftBody b;
        CarLattice lat;
        buildCarLattice(d, b, lat);
        float m;
        Vec3 cg, I;
        latticeMass(b, m, cg, I);
        const Vec3 T = d.chassisInertia();
        const float eI = std::max(std::fabs(I.x / T.x - 1), std::max(std::fabs(I.y / T.y - 1), std::fabs(I.z / T.z - 1)));
        std::printf("        %-9s %3d nodes %4d beams %3d tris  %6.1f kg  cg (%+.3f %+.3f %+.3f)  I %4.0f %4.0f %3.0f"
                    " (chassis %4.0f %4.0f %3.0f)\n",
                    carName(kind), b.nodeCount(), b.beamCount(), (int)b.tris.size(), m, cg.x, cg.y, cg.z, I.x, I.y,
                    I.z, T.x, T.y, T.z);
        worstMass = std::max(worstMass, std::fabs(m / d.mass - 1.0f));
        worstCg = std::max(worstCg, length(cg));
        worstI = std::max(worstI, eI);
        // one structure
        std::vector<int> p((size_t)b.nodeCount());
        for (int i = 0; i < b.nodeCount(); ++i) p[(size_t)i] = i;
        for (const Beam& bm : b.beams) p[(size_t)findRoot(p, bm.a)] = findRoot(p, bm.b);
        for (int i = 0; i < b.nodeCount(); ++i) if (findRoot(p, i) != findRoot(p, 0)) ++disconnected;
        float kindRatio = 0.0f;
        int ra = 0, rb = 0;
        for (const Beam& bm : b.beams) {
            shortest = std::min(shortest, bm.rest0);
            const float ma = b.nmass[bm.a], mb = b.nmass[bm.b];
            if (std::max(ma, mb) / std::min(ma, mb) > kindRatio) { kindRatio = std::max(ma, mb) / std::min(ma, mb); ra = bm.a; rb = bm.b; }
        }
        worstRatio = std::max(worstRatio, kindRatio);
        if (kindRatio > 20.0f)
            std::printf("        %s: masses %.2f kg (%s, y %+.2f z %+.2f) and %.2f kg (%s, y %+.2f z %+.2f) share a beam\n", carName(kind),
                        b.nmass[(size_t)ra], lat.groups[(size_t)b.ngroup[(size_t)ra]].name.c_str(), b.x[(size_t)ra].y, b.x[(size_t)ra].z,
                        b.nmass[(size_t)rb], lat.groups[(size_t)b.ngroup[(size_t)rb]].name.c_str(), b.x[(size_t)rb].y, b.x[(size_t)rb].z);
        if (lat.fitMiss > 0.01f)
            std::printf("        %s: masses miss the chassis by %.1f%% (mass %.1f, centre %.1f %.1f, pitch %.1f, yaw %.1f, roll %.1f)\n",
                        carName(kind), lat.fitMiss * 100.0f, lat.fitMissEach[0] * 100.0f, lat.fitMissEach[1] * 100.0f,
                        lat.fitMissEach[2] * 100.0f, lat.fitMissEach[3] * 100.0f, lat.fitMissEach[4] * 100.0f,
                        lat.fitMissEach[5] * 100.0f);
        for (int i = 0; i < b.nodeCount(); ++i)
            if ((b.flags[(size_t)i] & NodeSurface) && !(b.flags[(size_t)i] & NodeHub) &&
                (b.radius[(size_t)i] < 0.02f || b.radius[(size_t)i] > 0.05f)) ++badRadius;
        // a second on its wheels
        {
            StaticWorld world;
            world.setGround(0.0f);
            world.build();
            PhysWorld pw;
            pw.init(&world, 0);
            SoftBody car;
            CarLattice l2;
            buildCarLattice(d, car, l2);
            car.transform(Quat::identity(), Vec3(0.0f, d.cgHeight, 0.0f));
            car.canSleep = false;
            pw.add(&car);
            // Built in the air: a second to land on its wheels, then where
            // each node is on average over one second against the next. The
            // drop leaves the nose bobbing a millimetre or two at 7 Hz, which
            // beam damping (it grows with frequency) takes seconds to settle;
            // the averages see through that to anything that creeps.
            for (int i = 0; i < 240; ++i) pw.stepOnce();
            auto meanOver = [&](int steps) {
                std::vector<Vec3> m(car.x.size());
                for (int s = 0; s < steps; ++s) {
                    pw.stepOnce();
                    for (size_t i = 0; i < m.size(); ++i) m[i] += car.x[i];
                }
                for (Vec3& p : m) p = p / (float)steps;
                return m;
            };
            const std::vector<Vec3> settled = meanOver(240);
            const std::vector<Vec3> later = meanOver(240);
            // Measured from where the car as a whole went: its wheels roll
            // freely (the tyres are the chassis's business, F5), so a car
            // nudged while settling glides off without anything bending.
            // Nor does it count the body rocking on its wheels as a whole:
            // the lattice's wheel mounts are its springs, and the shock
            // absorbers are the chassis's (F5), so the body bobs on them at
            // a few hertz for seconds. What is left of the body after its
            // best small turn about its own centre is the lattice changing
            // shape. The wheels' nodes are left out of all of it.
            std::vector<char> body(car.x.size(), 0);
            float bodyMass = 0.0f;
            for (size_t i = 0; i < car.x.size(); ++i) {
                body[i] = l2.groups[(size_t)car.ngroup[i]].name.rfind("wheel_", 0) != 0 && !(car.flags[i] & NodeHub);
                if (body[i]) bodyMass += car.nmass[i];
            }
            Vec3 glide, c0;
            for (size_t i = 0; i < car.x.size(); ++i)
                if (body[i]) { glide += (later[i] - settled[i]) * car.nmass[i]; c0 += settled[i] * car.nmass[i]; }
            glide = glide / bodyMass;
            c0 = c0 / bodyMass;
            double J[3][3] = {}, rhs[3] = {};
            for (size_t i = 0; i < car.x.size(); ++i) {
                if (!body[i]) continue;
                const Vec3 r = settled[i] - c0, dd = later[i] - settled[i] - glide;
                const double mi = car.nmass[i], rr[3] = { r.x, r.y, r.z };
                const Vec3 tq = cross(r, dd);
                const double t3[3] = { tq.x, tq.y, tq.z };
                for (int a = 0; a < 3; ++a) {
                    rhs[a] += mi * t3[a];
                    for (int b2 = 0; b2 < 3; ++b2) J[a][b2] += mi * ((a == b2 ? (double)lengthSq(r) : 0.0) - rr[a] * rr[b2]);
                }
            }
            auto det3 = [](const double M[3][3]) {
                return M[0][0] * (M[1][1] * M[2][2] - M[1][2] * M[2][1]) - M[0][1] * (M[1][0] * M[2][2] - M[1][2] * M[2][0]) +
                       M[0][2] * (M[1][0] * M[2][1] - M[1][1] * M[2][0]);
            };
            double turn[3] = {};
            const double D = det3(J);
            for (int col = 0; col < 3 && std::fabs(D) > 1e-12; ++col) {
                double M[3][3];
                for (int a = 0; a < 3; ++a) for (int b2 = 0; b2 < 3; ++b2) M[a][b2] = b2 == col ? rhs[a] : J[a][b2];
                turn[col] = det3(M) / D;
            }
            const Vec3 om((float)turn[0], (float)turn[1], (float)turn[2]);
            float drift = 0.0f;
            int worstNode = 0;
            for (size_t i = 0; i < car.x.size(); ++i) {
                if (!body[i]) continue;
                const float e = length(later[i] - settled[i] - glide - cross(om, settled[i] - c0));
                if (e > drift) { drift = e; worstNode = (int)i; }
            }
            if (length(glide) > 1.0e-3f) std::printf("        %s: glides %.4f m on its free wheels\n", carName(kind), length(glide));
            if (drift > 1.0e-3f)
                std::printf("        %s: node %d (%s, x %+.2f y %+.2f z %+.2f) drifts %.4f m at rest\n", carName(kind), worstNode,
                            l2.groups[(size_t)car.ngroup[(size_t)worstNode]].name.c_str(), settled[(size_t)worstNode].x,
                            settled[(size_t)worstNode].y - d.cgHeight, settled[(size_t)worstNode].z, drift);
            worstDrift = std::max(worstDrift, drift);
            if (car.plasticWork() > 0.0f) {
                ++yielded;
                std::printf("        %s: %.3f J of yield at rest:", carName(kind), car.plasticWork());
                for (int gi = 0; gi < car.groupCount() && gi < (int)l2.groups.size(); ++gi)
                    if (car.group(gi).plasticWork > 0.0f) std::printf(" %s %.3f J", l2.groups[(size_t)gi].name.c_str(), car.group(gi).plasticWork);
                std::printf("\n");
                for (const Beam& bm : car.beams)
                    if (bm.rest != bm.rest0)
                        std::printf("          %s beam %d-%d (%s, y %+.2f z %+.2f to y %+.2f z %+.2f) flowed %.2f mm\n", beamKindName(bm.kind), bm.a, bm.b,
                                    l2.groups[(size_t)bm.group].name.c_str(), settled[bm.a].y - d.cgHeight, settled[bm.a].z,
                                    settled[bm.b].y - d.cgHeight, settled[bm.b].z, (bm.rest - bm.rest0) * 1000.0f);
            }
            pw.shutdown();
        }
        // the text and back
        {
            const std::string text = writePhysCar(b, lat, d);
            SoftBody r;
            CarLattice rl;
            std::string err;
            bool same = readPhysCar(text, r, rl, err);
            if (!same) std::printf("        %s: read failed: %s\n", carName(kind), err.c_str());
            same = same && r.nodeCount() == b.nodeCount() && r.beamCount() == b.beamCount() && r.tris.size() == b.tris.size() &&
                   rl.bulkhead == lat.bulkhead && rl.engine == lat.engine && rl.hood == lat.hood &&
                   rl.hubOut[2] == lat.hubOut[2] && rl.hinges.size() == lat.hinges.size();
            for (int i = 0; same && i < b.nodeCount(); ++i)
                same = length(r.x[(size_t)i] - b.x[(size_t)i]) < 1.0e-4f && std::fabs(r.nmass[(size_t)i] - b.nmass[(size_t)i]) < 1.0e-3f;
            for (int i = 0; same && i < b.beamCount(); ++i)
                same = r.beams[(size_t)i].kind == b.beams[(size_t)i].kind &&
                       std::fabs(r.beams[(size_t)i].yc - b.beams[(size_t)i].yc) <= 1.0e-4f * b.beams[(size_t)i].yc + 1.0f;
            if (same && writePhysCar(r, rl, d) != text) {
                const std::string t2 = writePhysCar(r, rl, d);
                size_t at = 0;
                while (at < text.size() && at < t2.size() && text[at] == t2[at]) ++at;
                const size_t ls = text.rfind('\n', at);
                if (ki == 0) std::printf("        text differs at: %.80s\n        read back:       %.80s\n",
                                         text.c_str() + ls + 1, t2.c_str() + ls + 1);
                same = false;
            }
            if (!same) { ++roundTrip; if (ki == 0) std::printf("        round trip differs (hatch)\n"); }
        }
    }
    check(worstMass < 0.01f, "worst mass against the chassis, share", worstMass);
    check(worstCg < 0.01f, "worst centre of mass off the chassis's, m", worstCg);
    check(worstI < 0.05f, "worst inertia against the chassis, share", worstI);
    check(disconnected == 0, "nodes not joined to the rest", disconnected);
    check(shortest >= 0.02f, "shortest beam, m", shortest);
    check(badRadius == 0, "surface nodes outside 2-5 cm (wheels apart)", badRadius);
    check(worstRatio <= 20.0f, "worst mass ratio across a beam", worstRatio);
    check(worstDrift < 1.0e-3f, "a second on its wheels: worst node drift, m", worstDrift);
    check(yielded == 0, "lattices with a beam that gave way at rest", yielded);
    check(roundTrip == 0, "lattices not read back the same from phys_car text", roundTrip);
}

// ---------------------------------------------------------------- crash ----
struct CrashResult {
    float crush = 0, peakG = 0, pulseMs = 0, energyErr = 0, intrusion = 0, aperture = 0, hubBack = 0,
          hoodRise = 0, engineGap = 0, engineGap0 = 0, rebound = 0;
};

// substeps: 0 for the car's own (the game's); seconds: how long after the
// touch it runs and when the energy is read.
static CrashResult crash(float kmh, bool print, int substeps = 0, float seconds = 0.6f) {
    const CarDims d = carDimsOf(CarKind::Hatchback);
    SoftBody car;
    CarLattice lat;
    buildCarLattice(d, car, lat);
    if (substeps > 0) car.substeps = substeps;
    car.transform(Quat::identity(), Vec3(0.0f, d.cgHeight, 0.0f));
    car.canSleep = false;
    float front = -1e9f;
    for (int i = 0; i < car.nodeCount(); ++i) front = std::max(front, car.x[(size_t)i].z + car.radius[(size_t)i]);
    const float wallZ = front + 0.01f;
    StaticWorld world;
    world.setGround(0.0f);
    world.addBox(Vec3(0.0f, 1.5f, wallZ + 0.5f), Vec3(4.0f, 1.5f, 0.5f));
    world.build();
    PhysWorld pw;
    pw.init(&world, 0);
    pw.add(&car);
    for (int i = 0; i < 120; ++i) pw.stepOnce();     // settle on its wheels

    const float g = 9.81f;
    auto potential = [&]() { double e = 0; for (int i = 0; i < car.nodeCount(); ++i) e += car.nmass[(size_t)i] * g * car.pos(i).y; return (float)e; };
    auto cabinV = [&]() { double s = 0, m = 0; for (int i : lat.cabin) { s += car.nmass[(size_t)i] * car.v[(size_t)i].z; m += car.nmass[(size_t)i]; } return (float)(s / m); };
    // Lengths are measured in the car, from the foot of the B pillars along
    // the cabin floor (which stays straight), so a car pitching over its
    // nose does not read as crush.
    auto pillarB = [&]() { return (car.x[(size_t)lat.pillarB[0]] + car.x[(size_t)lat.pillarB[1]]) * 0.5f; };
    auto forward = [&]() {
        Vec3 a, b;
        for (int k = 0; k < 3; ++k) { a += car.x[(size_t)lat.cabin[(size_t)k]]; b += car.x[(size_t)lat.cabin[lat.cabin.size() - 1 - (size_t)k]]; }
        return normalize(a - b);
    };
    auto ahead = [&](int node) { return dot(car.x[(size_t)node] - pillarB(), forward()); };
    auto by = [&]() { return pillarB().y; };
    auto noseAhead = [&]() {
        const Vec3 b = pillarB(), f = forward();
        float z = -1e9f;
        for (int i = 0; i < car.nodeCount(); ++i)
            if (!(car.flags[(size_t)i] & NodeHub)) z = std::max(z, dot(car.x[(size_t)i] - b, f) + car.radius[(size_t)i]);
        return z;
    };
    auto apertureShape = [&](int dk, float* out) {
        int k = 0;
        for (int a = 0; a < 4; ++a)
            for (int b = a + 1; b < 4; ++b)
                out[k++] = length(car.x[(size_t)lat.aperture[dk][b]] - car.x[(size_t)lat.aperture[dk][a]]);
    };
    // How far the back of the block is from the bulkhead, along the car
    // (the stops close at 3 cm).
    auto engineGap = [&]() {
        float gmin = 1e9f;
        for (int c = 0; c < 4; ++c) gmin = std::min(gmin, ahead(lat.engine[(size_t)c]) - ahead(lat.bulkhead));
        return gmin;
    };
    const float v0 = kmh / 3.6f;
    car.setVelocity(Vec3(0.0f, 0.0f, v0));
    const float nose0 = noseAhead();
    const float bulk0 = ahead(lat.bulkhead);
    const float hubF0 = 0.5f * (ahead(lat.hubOut[0]) + ahead(lat.hubOut[1]));
    std::vector<float> hood0;
    for (int i : lat.hood) hood0.push_back(car.x[(size_t)i].y - by());
    float ap0[2][6];
    apertureShape(0, ap0[0]);
    apertureShape(1, ap0[1]);
    const float ke0 = car.kineticEnergy();
    const float e0 = ke0 + potential() + car.elasticEnergy();
    const float pl0 = car.plasticWork(), ct0 = car.contactLoss();
    CrashResult res;
    res.engineGap0 = engineGap();
    res.engineGap = res.engineGap0;

    std::vector<float> vz, vcar;
    auto carV = [&]() { return car.momentum().z / car.mass(); };
    float hoodRise = 0.0f;
    const int steps = (int)(seconds / pw.stepDt);
    for (int s = 0; s < steps; ++s) {
        pw.stepOnce();
        vz.push_back(cabinV());
        vcar.push_back(carV());
        res.engineGap = std::min(res.engineGap, engineGap());
        for (size_t k = 0; k < lat.hood.size(); ++k)
            hoodRise = std::max(hoodRise, car.x[(size_t)lat.hood[k]].y - by() - hood0[k]);
    }
    // Deceleration of the cabin, averaged over three outer steps (12.5 ms).
    const float dt = pw.stepDt;
    std::vector<float> acc(vz.size(), 0.0f);
    for (size_t i = 1; i + 1 < vz.size(); ++i) acc[i] = -(vz[i + 1] - vz[i - 1]) / (2.0f * dt) / g;
    float peak = 0.0f;
    for (size_t i = 1; i + 1 < acc.size(); ++i) peak = std::max(peak, (acc[i - 1] + acc[i] + acc[i + 1]) / 3.0f);
    // The pulse is the whole car's: from the first outer step it slows at
    // over 2 g to the last, by its momentum. The cabin floor rings on after
    // the car has left the wall, and read on the floor that ringing made
    // the pulse three times as long as the push of the wall.
    int first = -1, last = -1;
    for (size_t i = 1; i + 1 < vcar.size(); ++i) {
        const float a = -(vcar[i + 1] - vcar[i - 1]) / (2.0f * dt) / g;
        if (a > 2.0f) { if (first < 0) first = (int)i; last = (int)i; }
    }
    res.peakG = peak;
    res.pulseMs = first >= 0 ? (float)(last - first + 1) * dt * 1000.0f : 0.0f;
    res.rebound = -vz.back();
    res.crush = nose0 - noseAhead();
    res.intrusion = bulk0 - ahead(lat.bulkhead);
    res.hubBack = hubF0 - 0.5f * (ahead(lat.hubOut[0]) + ahead(lat.hubOut[1]));
    res.hoodRise = hoodRise;
    float ap[2][6];
    apertureShape(0, ap[0]);
    apertureShape(1, ap[1]);
    for (int dk = 0; dk < 2; ++dk)
        for (int k = 0; k < 6; ++k) res.aperture = std::max(res.aperture, std::fabs(ap[dk][k] - ap0[dk][k]));
    const float plastic = car.plasticWork() - pl0, contact = car.contactLoss() - ct0;
    const float now = car.kineticEnergy() + potential() + car.elasticEnergy();
    // PLAN F4: what it had = plastic + elastic + friction (and the push of
    // impact) + what is left. Beam damping is not on that list: it has to be
    // small enough to hide inside the 5%. (The solver's own count of it reads
    // the beams halfway through a pass and is several times too high, so it
    // is not printed.) At the game's 12 sub steps the projection itself
    // takes energy too, as implicit integration does: a stiff beam that lets
    // go between two sub steps hands back less than it was given. That share
    // goes with the step (100 km/h: 12% at 12 sub steps, 8% at 24, 6% at 96,
    // 4% at 384), so the books are checked on fine steps and the game step
    // only for not making energy and not losing too much.
    res.energyErr = (e0 - (now + plastic + contact)) / ke0;
    if (print) {
        std::printf("        %3.0f km/h: %.0f kJ in; plastic %.1f kJ, contacts and friction %.1f kJ,"
                    " left moving %.1f kJ, elastic %.2f kJ\n",
                    kmh, ke0 / 1000.0f, plastic / 1000.0f, contact / 1000.0f, car.kineticEnergy() / 1000.0f,
                    car.elasticEnergy() / 1000.0f);
        std::printf("                 plastic by group:");
        for (int gi = 0; gi < car.groupCount() && gi < (int)lat.groups.size(); ++gi)
            if (car.group(gi).plasticWork > 50.0f)
                std::printf(" %s %.1f kJ", lat.groups[(size_t)gi].name.c_str(), car.group(gi).plasticWork / 1000.0f);
        std::printf(";  beams torn %d\n", car.brokenBeams());
        std::printf("                 crush %.3f m, peak %.1f g, pulse %.0f ms, rebound %.2f m/s, bulkhead in %.3f m,"
                    " door opening %.1f mm, front wheels back %.3f m, hood up %.3f m, engine to bulkhead %.3f -> %.3f m,"
                    " energy unaccounted %.1f%%\n",
                    res.crush, res.peakG, res.pulseMs, res.rebound, res.intrusion, res.aperture * 1000.0f, res.hubBack,
                    res.hoodRise, res.engineGap0, res.engineGap, res.energyErr * 100.0f);
    }
    pw.shutdown();
    return res;
}

static void testCrash() {
    std::printf("[the hatchback into a rigid wall]\n");
    const CrashResult a = crash(30.0f, true), b = crash(60.0f, true), c = crash(100.0f, true);
    check(a.crush >= 0.08f && a.crush <= 0.20f, "30 km/h: nose left crushed (8-20 cm), m", a.crush);
    check(a.peakG >= 15.0f && a.peakG <= 35.0f, "30 km/h: peak cabin deceleration (15-35 g), g", a.peakG);
    check(a.pulseMs >= 60.0f && a.pulseMs <= 120.0f, "30 km/h: pulse (60-120 ms), ms", a.pulseMs);
    check(a.intrusion < 0.01f, "30 km/h: cabin whole - bulkhead pushed in under 1 cm, m", a.intrusion);
    check(a.aperture < 0.01f, "30 km/h: door opening out of shape under 1 cm (opens), m", a.aperture);
    check(b.crush >= 0.40f && b.crush <= 0.70f, "60 km/h: nose left crushed (40-70 cm), m", b.crush);
    check(b.peakG >= 30.0f && b.peakG <= 60.0f, "60 km/h: peak cabin deceleration (30-60 g), g", b.peakG);
    check(b.pulseMs >= 70.0f && b.pulseMs <= 120.0f, "60 km/h: pulse (70-120 ms), ms", b.pulseMs);
    check(b.hoodRise > 0.03f, "60 km/h: hood folded up (rises over 3 cm), m", b.hoodRise);
    check(c.crush >= 0.85f && c.crush <= 1.30f, "100 km/h: nose left crushed (85-130 cm), m", c.crush);
    check(c.peakG >= 45.0f && c.peakG <= 90.0f, "100 km/h: peak cabin deceleration (45-90 g), g", c.peakG);
    check(c.pulseMs >= 70.0f && c.pulseMs <= 120.0f, "100 km/h: pulse (70-120 ms), ms", c.pulseMs);
    check(c.engineGap < 0.05f, "100 km/h: engine driven into the bulkhead - closest, m", c.engineGap);
    check(c.intrusion >= 0.10f && c.intrusion <= 0.40f, "100 km/h: cabin pushed in (10-40 cm), m", c.intrusion);
    check(c.hubBack > 0.05f, "100 km/h: front wheels pushed back, m", c.hubBack);
    check(a.crush < b.crush && b.crush < c.crush, "crush grows with speed (60 km/h), m", b.crush);
    // The books, on 384 sub steps and over the 150 ms of the wall, where the
    // projection keeps nearly all it is given.
    float worstFine = 0.0f;
    for (float kmh : { 30.0f, 60.0f, 100.0f }) {
        const float e = crash(kmh, false, 384, 0.15f).energyErr;
        std::printf("        %3.0f km/h on 384 sub steps, first 150 ms: energy unaccounted %.1f%%\n", kmh, e * 100.0f);
        worstFine = std::max(worstFine, std::fabs(e));
    }
    check(worstFine < 0.05f, "energy unaccounted on fine steps, worst of the three, share of the start", worstFine);
    const float lo = std::min(a.energyErr, std::min(b.energyErr, c.energyErr));
    const float hi = std::max(a.energyErr, std::max(b.energyErr, c.energyErr));
    check(lo > -0.05f, "game step: no energy made (unaccounted above -5%), share", lo);
    check(hi < 0.20f, "game step: the projection's own loss under a fifth, share", hi);
}

// A float a kilometre out holds a position to 0.06 mm, and a lattice at rest
// moves a few hundredths of a millimetre in a sub step: measured from the
// world origin a car there crushed itself standing still. The body keeps its
// own origin (Soft.h), so out there it stands as it does at zero.
static void testFarAway() {
    std::printf("[a kilometre from the origin]\n");
    const CarDims d = carDimsOf(CarKind::Hatchback);
    std::vector<Vec3> at[2];
    float ke[2] = { 0.0f, 0.0f };
    for (int k = 0; k < 2; ++k) {
        const Vec3 off = k ? Vec3(1000.0f, 0.0f, -1000.0f) : Vec3();
        StaticWorld world;
        world.setGround(0.0f);
        world.build();
        PhysWorld pw;
        pw.init(&world, 0);
        SoftBody car;
        CarLattice lat;
        buildCarLattice(d, car, lat);
        car.transform(Quat::identity(), off + Vec3(0.0f, d.cgHeight, 0.0f));
        car.canSleep = false;
        pw.add(&car);
        for (int i = 0; i < 720; ++i) pw.stepOnce();
        for (int i = 0; i < car.nodeCount(); ++i) at[k].push_back(car.pos(i) - off);
        ke[k] = car.kineticEnergy();
        pw.shutdown();
    }
    float worst = 0.0f;
    for (size_t i = 0; i < at[0].size(); ++i) worst = std::max(worst, length(at[1][i] - at[0][i]));
    std::printf("        after 3 s: kinetic energy %.4f J at zero, %.4f J 1 km out\n", ke[0], ke[1]);
    check(worst < 1.0e-3f, "standing 1 km out against at zero, worst node apart after 3 s, m", worst);
    check(ke[1] < 0.05f, "standing 1 km out: kinetic energy left after 3 s, J", ke[1]);
}

int main() {
    testKinds();
    testFarAway();
    testCrash();
    std::printf(g_fail ? "\nFAILED (%d failures)\n" : "\nall good (0 failures)\n", g_fail);
    return g_fail ? 1 : 0;
}
