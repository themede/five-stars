// =============================================================================
//  phys_car.h - the lattice numbers of each CarKind, from its ChassisSpec.
//  Shared by phys_car (the checks), phys_skin and phys_view's crash scenes;
//  the wall crash phys_car judges is here, so phys_skin can drive the car
//  built to its drawn body through the same one.
// =============================================================================
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <vector>
#include "../src/phys/CarHybrid.h"
#include "../src/phys/Static.h"
#include "../src/phys/World.h"
#include "../src/vehicle/Locators.h"

// The engine's own (CarHybrid builds the game's cars from the same numbers).
inline pm::CarDims carDimsOf(pm::CarKind k) { return pm::carDims(pm::carChassis(k), k); }

namespace pm {

struct CrashResult {
    float crush = 0, peakG = 0, pulseMs = 0, energyErr = 0, intrusion = 0, aperture = 0, hubBack = 0,
          hoodRise = 0, engineGap = 0, engineGap0 = 0, rebound = 0;
};

// What a crash left, for whoever wants to look at it again (phys_skin draws
// the car it left).
struct CrashKeep {
    SoftBody car;
    CarLattice lat;
    std::vector<Vec3> rest;   // the nodes as built, car space
};

// The car of `d` straight into a rigid wall at `kmh` (phys_car's F4 checks).
// substeps: 0 for the car's own (the game's); seconds: how long after the
// touch it runs and when the energy is read. onStep, when given, runs after
// every outer step from the touch on (the parts watch the lattice there).
inline CrashResult crashCar(const CarDims& d, float kmh, bool print, int substeps = 0, float seconds = 0.6f,
                            CrashKeep* keep = nullptr,
                            const std::function<void(SoftBody&, PhysWorld&, float)>& onStep = {}) {
    SoftBody car;
    CarLattice lat;
    buildCarLattice(d, car, lat);
    if (keep) keep->rest = car.x;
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
    // The nose is what stood ahead of the front axle: a door swung open past it
    // is not.
    std::vector<int> nose;
    for (int i = 0; i < car.nodeCount(); ++i)
        if (!(car.flags[(size_t)i] & NodeHub) && car.x[(size_t)i].z > car.x[(size_t)lat.hubOut[0]].z) nose.push_back(i);
    auto noseAhead = [&]() {
        const Vec3 b = pillarB(), f = forward();
        float z = -1e9f;
        for (int i : nose) z = std::max(z, dot(car.x[(size_t)i] - b, f) + car.radius[(size_t)i]);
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
        if (onStep) onStep(car, pw, (float)(s + 1) * pw.stepDt);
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
    if (keep) {
        keep->car = car;
        keep->lat = lat;
    }
    return res;
}


struct RearResult {
    float crush = 0, peakG = 0, pulseMs = 0, cabinShort = 0, aperture = 0, hubForward = 0, energyErr = 0, dv = 0;
};

// The car of `d` standing free, hit square from behind by a rigid impactor of
// `barrier` kg at `kmh`: the rear impact of UN R153 annex 3 (1100 kg of steel,
// 2.5 m wide and 0.8 m high, 175 mm off the road, 50 km/h). Soft bodies meet
// only what stands still, so it is run from the impactor: the car comes at it
// backwards, and whatever slows the impactor in the road's frame pushes every
// node of the car as weight would in this one.
inline RearResult rearHit(const CarDims& d, float kmh, bool print, float barrier = 1100.0f, float seconds = 0.4f) {
    SoftBody car;
    CarLattice lat;
    buildCarLattice(d, car, lat);
    car.transform(Quat::identity(), Vec3(0.0f, d.cgHeight, 0.0f));
    car.canSleep = false;
    float back = 1e9f;
    for (int i = 0; i < car.nodeCount(); ++i) back = std::min(back, car.x[(size_t)i].z - car.radius[(size_t)i]);
    StaticWorld world;
    world.setGround(0.0f);
    world.addBox(Vec3(0.0f, 0.575f, back - 0.51f), Vec3(1.25f, 0.4f, 0.5f));
    world.build();
    PhysWorld pw;
    pw.init(&world, 0);
    pw.add(&car);
    for (int i = 0; i < 120; ++i) pw.stepOnce();

    const float dt = pw.stepDt, g = 9.81f, v0 = kmh / 3.6f;
    auto mid = [&](size_t from) { return (car.x[(size_t)lat.cabin[from]] + car.x[(size_t)lat.cabin[from + 1]] + car.x[(size_t)lat.cabin[from + 2]]) / 3.0f; };
    const size_t last = lat.cabin.size() - 3;
    auto forward = [&]() { return normalize(mid(0) - mid(last)); };
    auto pillarB = [&]() { return (car.x[(size_t)lat.pillarB[0]] + car.x[(size_t)lat.pillarB[1]]) * 0.5f; };
    auto ahead = [&](int node) { return dot(car.x[(size_t)node] - pillarB(), forward()); };
    // The tail at bumper height, which is where such crush is measured.
    std::vector<int> bumper;
    for (int i = 0; i < car.nodeCount(); ++i)
        if (lat.groups[(size_t)car.ngroup[(size_t)i]].name == "bumper_r") bumper.push_back(i);
    auto tail = [&]() {
        float z = 0.0f;
        for (int i : bumper) z += ahead(i) / (float)bumper.size();
        return z;
    };
    auto cabinV = [&]() { double s = 0, m = 0; for (int i : lat.cabin) { s += car.nmass[(size_t)i] * car.v[(size_t)i].z; m += car.nmass[(size_t)i]; } return (float)(s / m); };
    auto shape = [&](float* out) {
        for (int dk = 0; dk < 2; ++dk)
            for (int a = 0, k = 0; a < 4; ++a)
                for (int b = a + 1; b < 4; ++b, ++k)
                    out[dk * 6 + k] = length(car.x[(size_t)lat.aperture[dk][b]] - car.x[(size_t)lat.aperture[dk][a]]);
    };
    const float tail0 = tail(), len0 = length(mid(0) - mid(last));
    const float hub0 = 0.5f * (ahead(lat.hubOut[2]) + ahead(lat.hubOut[3]));
    float ap0[12], ap[12];
    shape(ap0);
    car.setVelocity(Vec3(0.0f, 0.0f, -v0));
    const float reduced = 0.5f * car.mass() * barrier / (car.mass() + barrier) * v0 * v0;
    const float pl0 = car.plasticWork();
    std::vector<float> vz, vcar;
    float vb = v0;                       // the impactor's speed on the road
    for (int s = 0; s < (int)(seconds / dt); ++s) {
        const float ab = -car.contactImpulse().z / (barrier * dt);
        if (s > 0) {
            vb += ab * dt;
            for (int i = 0; i < car.nodeCount(); ++i) car.addForce(i, Vec3(0.0f, 0.0f, -ab * car.nmass[(size_t)i]));
        }
        pw.stepOnce();
        vz.push_back(cabinV() + vb);
        vcar.push_back(car.momentum().z / car.mass() + vb);
    }
    RearResult r;
    int first = -1, end = -1;
    for (size_t i = 2; i + 2 < vz.size(); ++i) {
        r.peakG = std::max(r.peakG, (vz[i + 2] + vz[i + 1] - vz[i - 1] - vz[i - 2]) / (6.0f * dt * g));
        if ((vcar[i + 1] - vcar[i - 1]) / (2.0f * dt * g) > 2.0f) { if (first < 0) first = (int)i; end = (int)i; }
    }
    r.pulseMs = first >= 0 ? (float)(end - first + 1) * dt * 1000.0f : 0.0f;
    r.dv = vcar.back();
    r.crush = tail() - tail0;
    r.cabinShort = len0 - length(mid(0) - mid(last));
    r.hubForward = 0.5f * (ahead(lat.hubOut[2]) + ahead(lat.hubOut[3])) - hub0;
    shape(ap);
    for (int k = 0; k < 12; ++k) r.aperture = std::max(r.aperture, std::fabs(ap[k] - ap0[k]));
    r.energyErr = (reduced - (car.plasticWork() - pl0)) / reduced;
    if (print)
        std::printf("        %.0f kg at %.0f km/h from behind: %.0f kJ to take, plastic %.0f kJ; crush %.3f m, peak %.1f g,"
                    " pulse %.0f ms, driven off at %.1f km/h, cabin shorter by %.0f mm, door opening %.1f mm,"
                    " rear wheels forward %.3f m, beams torn %d\n",
                    barrier, kmh, reduced / 1000.0f, (car.plasticWork() - pl0) / 1000.0f, r.crush, r.peakG, r.pulseMs,
                    r.dv * 3.6f, r.cabinShort * 1000.0f, r.aperture * 1000.0f, r.hubForward, car.brokenBeams());
    pw.shutdown();
    return r;
}

// The car's own axes now: the turn q and centres c (now) and c0 (as built)
// that carry the cabin floor from where it was built to where it is, so a
// node's place in the car is rotate(conjugate(q), pos - c) + c0.
inline void carFrame(const SoftBody& car, const std::vector<int>& cabin, const std::vector<Vec3>& rest, Quat& q,
                     Vec3& c, Vec3& c0) {
    c = Vec3();
    c0 = Vec3();
    for (int i : cabin) { c += car.pos(i); c0 += rest[(size_t)i]; }
    c = c / (float)cabin.size();
    c0 = c0 / (float)cabin.size();
    Vec3 a0, a1, a2;
    for (int i : cabin) {
        const Vec3 p = car.pos(i) - c, r = rest[(size_t)i] - c0;
        a0 += p * r.x; a1 += p * r.y; a2 += p * r.z;
    }
    for (int it = 0; it < 50; ++it) {
        const Vec3 e0 = rotate(q, Vec3(1, 0, 0)), e1 = rotate(q, Vec3(0, 1, 0)), e2 = rotate(q, Vec3(0, 0, 1));
        const Vec3 om = (cross(e0, a0) + cross(e1, a1) + cross(e2, a2)) *
                        (1.0f / (std::fabs(dot(e0, a0) + dot(e1, a1) + dot(e2, a2)) + 1.0e-9f));
        const float wl = length(om);
        if (wl < 1.0e-7f) break;
        q = normalize(Quat::axisAngle(om * (1.0f / wl), wl) * q);
    }
}

// Every node in the car's own space (carFrame).
inline void carSpaceNodes(const SoftBody& car, const std::vector<int>& cabin, const std::vector<Vec3>& rest,
                          std::vector<Vec3>& out, Quat* qOut = nullptr, Vec3* cOut = nullptr, Vec3* c0Out = nullptr) {
    Quat q = qOut ? *qOut : Quat::identity();
    Vec3 c, c0;
    carFrame(car, cabin, rest, q, c, c0);
    out.resize((size_t)car.nodeCount());
    const Quat qi = conjugate(q);
    for (int i = 0; i < car.nodeCount(); ++i) out[(size_t)i] = rotate(qi, car.pos(i) - c) + c0;
    if (qOut) *qOut = q;
    if (cOut) *cOut = c;
    if (c0Out) *c0Out = c0;
}

} // namespace pm
