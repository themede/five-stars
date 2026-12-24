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
//  Every other kind goes through the same three, looser where its shape asks
//  for it; every kind is then hit from behind as UN R153 does it, and drives
//  the corner of its nose into the edge of a wall, which has to leave the nose
//  crushed and not turned up or twisted.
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
        // A panel's point hangs on its fold, not on beams.
        for (const SoftFold& f : b.folds) if (f.press > 0.0f) p[(size_t)findRoot(p, f.p)] = findRoot(p, f.a);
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
            // A file from before beams had a "bar" reads as it did.
            if (same) {
                std::string old = text;
                for (size_t at; (at = old.find(" bar\n")) != std::string::npos;) old.erase(at, 4);
                same = old != text && readPhysCar(old, r, rl, err) && writePhysCar(r, rl, d) == old;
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
static CrashResult crash(float kmh, bool print, int substeps = 0, float seconds = 0.6f) {
    return crashCar(carDimsOf(CarKind::Hatchback), kmh, print, substeps, seconds);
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

// Strength goes with mass here, so every car crushes about as far; what may
// differ is the nose. The mid-engined sports car has 0.65 m of it where the
// others have 1.2 and more, and 100 km/h has to end in that, less the fifth
// that is left as folded metal, and in some 25 cm of footwell: v^2 / (2 x 0.76
// m) is 52 g on average, and a real pulse peaks at about twice its average.
// So it may go up to 105 g where the others may not.
static void testEveryKind() {
    std::printf("[every car into a rigid wall]\n");
    int bad[3] = { 0, 0, 0 };
    float lost = 0.0f;
    for (int ki = 0; ki < (int)CarKind::Count; ++ki) {
        const CarDims d = carDimsOf((CarKind)ki);
        const bool shortNose = d.engine == CarEngine::Mid;
        for (int s = 0; s < 3; ++s) {
            const float kmh = s == 0 ? 30.0f : (s == 1 ? 60.0f : 100.0f);
            const CrashResult r = crashCar(d, kmh, false);
            bool ok;
            if (s == 0) ok = r.crush >= 0.08f && r.crush <= 0.20f && r.peakG >= 15.0f && r.peakG <= 35.0f && r.intrusion < 0.02f && r.aperture < 0.01f;
            else if (s == 1) ok = r.crush >= 0.40f && r.crush <= 0.70f && r.peakG >= 30.0f && r.peakG <= 60.0f && r.pulseMs >= 70.0f && r.pulseMs <= 120.0f && r.intrusion < 0.10f;
            else ok = r.crush >= (shortNose ? 0.55f : 0.85f) && r.crush <= 1.30f && r.peakG >= 45.0f && r.peakG <= (shortNose ? 105.0f : 90.0f) &&
                      r.intrusion >= 0.10f && r.intrusion <= 0.40f && r.hubBack > 0.05f;
            if (!ok) ++bad[s];
            lost = std::max(lost, std::max(r.energyErr, -4.0f * r.energyErr));
            std::printf("        %-9s %3.0f km/h: crush %.2f m, peak %5.1f g, pulse %3.0f ms, cabin in %.3f m, door opening %3.0f mm, wheels back %+.2f m, unaccounted %+.1f%%%s\n",
                        carName((CarKind)ki), kmh, r.crush, r.peakG, r.pulseMs, r.intrusion, r.aperture * 1000.0f, r.hubBack, r.energyErr * 100.0f, ok ? "" : "   <-- out of bounds");
        }
    }
    check(bad[0] == 0, "30 km/h: cars outside 8-20 cm, 15-35 g, cabin whole", bad[0]);
    check(bad[1] == 0, "60 km/h: cars outside 40-70 cm, 30-60 g, 70-120 ms, cabin in < 10 cm", bad[1]);
    check(bad[2] == 0, "100 km/h: cars outside 85-130 cm, 45-90 g, cabin in 10-40 cm", bad[2]);
    check(lost < 0.20f, "energy: none made (over 5%), under a fifth lost to the step, share", lost);
}

// UN R153 annex 3. What it has to leave is a cabin (UN R32 lets a seat move
// 75 mm) and doors that open; how far the tail goes in is from the American
// test at the same speed with a heavier barrier (FMVSS 301 as it was: 1814 kg
// at 48 km/h), where NHTSA measured 14 cm on a big car and 40 on a small one.
static void testRear() {
    std::printf("[every car hit from behind, 1100 kg at 50 km/h]\n");
    int crush = 0, peak = 0, cabin = 0;
    for (int ki = 0; ki < (int)CarKind::Count; ++ki) {
        std::printf("      %s\n", carName((CarKind)ki));
        const RearResult r = rearHit(carDimsOf((CarKind)ki), 50.0f, true);
        if (r.crush < 0.14f || r.crush > 0.45f) ++crush;
        if (r.peakG < 10.0f || r.peakG > 30.0f) ++peak;
        if (r.cabinShort > 0.075f || r.aperture > 0.01f) ++cabin;
    }
    check(crush == 0, "cars whose tail went in less than 14 cm or more than 45", crush);
    check(peak == 0, "cars whose cabin took under 10 g or over 30", peak);
    check(cabin == 0, "cars with a cabin over 75 mm shorter or a door that jams", cabin);
    const RearResult r = rearHit(carDimsOf(CarKind::Hatchback), 48.0f, true, 1814.0f);
    check(r.crush >= 0.30f && r.crush <= 0.50f, "1814 kg at 48 km/h, hatch: tail in (a small sedan: 40 cm), m", r.crush);
}

// The left third of the nose into the edge of a wall at 50 km/h. The rails
// used to go through each other there: the bonnet side ended 14-18 cm behind
// the rail under it and the nose stood toe up at 25-40 degrees, twisted 8-9
// about the car's length. A real rail stays on its line: crushed cars from
// small overlap tests lean and twist, but by a few degrees. A nose may stand
// at one speed and snap over at the next, so the lean is taken over a band.
static void testCorner() {
    std::printf("[a corner of the nose into the edge of a wall, 46 to 56 km/h]\n");
    float lean = 0.0f, twist = 0.0f, crush = 1e9f;
    for (int ki = 0; ki < (int)CarKind::Count; ++ki) for (float kmh = 46.0f; kmh < 57.0f; kmh += 2.0f) {
        const CarDims d = carDimsOf((CarKind)ki);
        SoftBody b;
        CarLattice lat;
        buildCarLattice(d, b, lat);
        const std::vector<Vec3> rest = b.x;
        b.transform(Quat::identity(), Vec3(0.0f, d.cgHeight, 0.0f));
        b.canSleep = false;
        float front = -1e9f;
        for (int i = 0; i < b.nodeCount(); ++i) front = std::max(front, b.x[(size_t)i].z + b.radius[(size_t)i]);
        StaticWorld w;
        w.setGround(0.0f);
        w.addBox(Vec3(-3.225f, 1.0f, front + 0.51f), Vec3(2.775f, 1.0f, 0.5f));
        w.build();
        PhysWorld pw;
        pw.init(&w, 0);
        pw.add(&b);
        for (int i = 0; i < 120; ++i) pw.stepOnce();
        b.setVelocity(Vec3(0.0f, 0.0f, kmh / 3.6f));
        for (int i = 0; i < 120; ++i) pw.stepOnce();
        std::vector<Vec3> now;
        carSpaceNodes(b, lat.cabin, rest, now);
        // The front ring, by where its nodes were built: rails low, the
        // bonnet's sides high.
        int c[4] = { -1, -1, -1, -1 };   // LR RR LU RU
        const float zFront = rest[(size_t)lat.front[0]].z;
        for (int i = 0; i < b.nodeCount(); ++i) {
            const bool right = rest[(size_t)i].x > 0.0f;
            if (std::fabs(rest[(size_t)i].z - zFront) > 0.02f || std::fabs(rest[(size_t)i].x) < 0.1f) continue;
            for (int up = 0; up < 2; ++up) {
                int& best = c[up * 2 + (right ? 1 : 0)];
                const float y = rest[(size_t)i].y * (up ? 1.0f : -1.0f);
                if (best < 0 || y > rest[(size_t)best].y * (up ? 1.0f : -1.0f)) best = i;
            }
        }
        auto moved = [&](int k) { return now[(size_t)c[k]] - rest[(size_t)c[k]]; };
        const float high = rest[(size_t)c[2]].y - rest[(size_t)c[0]].y, wide = rest[(size_t)c[1]].x - rest[(size_t)c[0]].x;
        const float ln = std::atan2(moved(0).z - moved(2).z, high) * RAD2DEG;    // toe up is plus
        const float tw = std::atan2(moved(1).y - moved(0).y, wide) * RAD2DEG;
        const bool mid = kmh == 50.0f;
        if (mid || std::fabs(ln) > 15.0f) std::printf("        %-9s %.0f km/h: rail back %.2f m, bonnet side back %.2f m over %.2f m of height: leans %+.1f deg; twist %+.1f deg\n",
                    carName((CarKind)ki), kmh, -moved(0).z, -moved(2).z, high, ln, tw);
        lean = std::max(lean, std::fabs(ln));
        if (mid) twist = std::max(twist, std::fabs(tw));
        if (mid) crush = std::min(crush, -moved(0).z);
        pw.shutdown();
    }
    check(crush > 0.30f, "least crush of the struck corner (over 30 cm), m", crush);
    check(lean < 15.0f, "worst lean of the struck corner, toe up (under 15), deg", lean);
    check(twist < 6.0f, "worst twist of the nose about the car (under 6), deg", twist);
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
    testEveryKind();
    testRear();
    testCorner();
    std::printf(g_fail ? "\nFAILED (%d failures)\n" : "\nall good (0 failures)\n", g_fail);
    return g_fail ? 1 : 0;
}
