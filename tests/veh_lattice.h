// =============================================================================
//  veh_lattice.h - a vehicle on a frame driven into a rigid wall, measured from
//  its own rails. Shared by veh_lattice (the checks) and phys_view's scenes.
// =============================================================================
#pragma once
#include <functional>
#include "../src/phys/VehicleLattice.h"
#include "phys_car.h"      // carSpaceNodes

namespace pm {

// Nodes of a part, by its name in the def.
inline std::vector<int> partNodes(const VehicleDef& d, const SoftBody& b, const CarLattice& lat, const char* part) {
    std::vector<int> n;
    const int i = d.part(part), g = i < 0 ? -1 : lat.groupOfPart[(size_t)i];
    for (int k = 0; g >= 0 && k < b.nodeCount(); ++k) if (b.ngroup[(size_t)k] == g) n.push_back(k);
    return n;
}

struct TruckResult {
    float peakG = 0, pulseMs = 0, rebound = 0, energyErr = 0;
    float frameCrush = 0;      // the rails' front end back
    float bow = 0;             // worst rail node behind the first axle off its place
    float cabShort = 0;        // cab: front wall nearer the back wall
    float cabRoom = 0;         // what is left between them, m
    float cabBack = 0;         // cab's back wall moved back over the rails (forward is minus)
    float engineBack = 0, engineUnder = 0;   // block moved back; its top below the cab's floor (minus: through it)
    float boxForward = 0;      // box moved forward over the rails
    int   boxBolts = 0, boxBoltsTorn = 0, cabMounts = 0, cabMountsTorn = 0, engineMounts = 0, engineMountsTorn = 0;
};

// A static scene for a def's lattice: on its wheels at the origin, a wall
// ahead of it, and the box a trailer's front stands on when nothing pulls it.
struct TruckStand {
    SoftBody body;
    CarLattice lat;
    StaticWorld world;
    PhysWorld pw;
    std::vector<Vec3> rest;    // nodes as built
    float wallZ = 0.0f;
    std::vector<float> spring; // N in each wheel's spring; empty: the hub mounts stand in for it

    // The springs as the chassis works them (CarHybrid::applyForces): up into
    // the strut, down on the hub. They share a load out over a bogie; three
    // axles bolted to a frame that bows would leave it all to the last.
    void springs(const VehicleDef& d) {
        const std::vector<float> on = axleLoads(d);
        for (int w = 0; w < lat.wheels; ++w)
            spring.push_back(9.81f * std::max(0.5f * on[(size_t)w / 2] - d.axles[(size_t)w / 2].wheelMass, 0.0f));
    }
    void step() {
        for (size_t w = 0; w < spring.size(); ++w) {
            body.addForce(lat.strut[w], Vec3(0.0f, spring[w], 0.0f));
            for (int h : { lat.hubIn[w], lat.hubOut[w] }) body.addForce(h, Vec3(0.0f, -0.5f * spring[w], 0.0f));
        }
        pw.stepOnce();
    }

    bool build(const VehicleDef& d, bool wall, const Vec3& off = Vec3(), int substeps = 0) {
        if (!buildVehicleLattice(d, body, lat)) return false;
        if (substeps > 0) body.substeps = substeps;
        rest = body.x;
        body.transform(Quat::identity(), off + Vec3(0.0f, d.totalCg().y, 0.0f));
        body.canSleep = false;
        float front = -1e9f;
        for (int i = 0; i < body.nodeCount(); ++i) front = std::max(front, body.x[(size_t)i].z + body.radius[(size_t)i]);
        wallZ = front + 0.01f;
        world.setGround(0.0f);
        if (wall) world.addBox(Vec3(0.0f, 2.5f, wallZ + 0.5f), Vec3(5.0f, 2.5f, 0.5f));
        // Landing legs: ahead of the axles only a coupling would hold it up.
        if (d.totalCg().z > d.axles[0].z) {
            const Vec3 r = rest[(size_t)lat.rails[0]] + d.totalCg();
            world.addBox(off + Vec3(0.0f, 0.5f * (r.y - 0.045f), r.z - d.totalCg().z - 0.6f), Vec3(0.8f, 0.5f * (r.y - 0.045f), 0.4f));
        }
        world.build();
        pw.init(&world, 0);
        pw.add(&body);
        return true;
    }
    // Onto its wheels. The shock absorbers are the chassis's, so somebody has
    // to stand in for them or it bobs for seconds.
    void settle(int steps = 240) {
        for (int i = 0; i < steps; ++i) {
            step();
            for (Vec3& v : body.v) v = v * 0.96f;
        }
    }
    ~TruckStand() { pw.shutdown(); }
};

inline TruckResult truckCrash(const VehicleDef& d, float kmh, bool print, int substeps = 0, float seconds = 0.6f,
                              const std::function<void(TruckStand&, float)>& onStep = {}) {
    TruckResult r;
    TruckStand S;
    if (!S.build(d, true, Vec3(), substeps)) return r;
    SoftBody& b = S.body;
    const CarLattice& lat = S.lat;
    S.settle();
    std::vector<int> stiff;                  // rails from the first axle back
    const float zAx = d.axles[0].z - d.totalCg().z;
    for (int n : lat.rails) if (S.rest[(size_t)n].z < zAx) stiff.push_back(n);
    const std::vector<int> cab = partNodes(d, b, lat, "cab"), box = partNodes(d, b, lat, "box"), eng = lat.engine;
    std::vector<int> wallF, wallR;
    float cf = -1e9f, cr = 1e9f;
    for (int n : cab) { cf = std::max(cf, S.rest[(size_t)n].z); cr = std::min(cr, S.rest[(size_t)n].z); }
    for (int n : cab) { if (S.rest[(size_t)n].z > cf - 0.02f) wallF.push_back(n); if (S.rest[(size_t)n].z < cr + 0.02f) wallR.push_back(n); }
    auto speed = [&](const std::vector<int>& of) { double s = 0, m = 0; for (int i : of) { s += b.nmass[(size_t)i] * b.v[(size_t)i].z; m += b.nmass[(size_t)i]; } return (float)(s / std::max(m, 1e-9)); };
    auto potential = [&]() { double e = 0; for (int i = 0; i < b.nodeCount(); ++i) e += b.nmass[(size_t)i] * 9.81 * b.pos(i).y; return (float)e; };

    b.setVelocity(Vec3(0.0f, 0.0f, kmh / 3.6f));
    const float ke0 = b.kineticEnergy(), e0 = ke0 + potential() + b.elasticEnergy(), pl0 = b.plasticWork(), ct0 = b.contactLoss();
    std::vector<float> vf, vc;
    for (int s = 0; s < (int)(seconds / S.pw.stepDt); ++s) {
        S.pw.stepOnce();
        if (onStep) onStep(S, (float)(s + 1) * S.pw.stepDt);
        vf.push_back(speed(stiff));
        vc.push_back(b.momentum().z / b.mass());
    }
    const float dt = S.pw.stepDt, g = 9.81f;
    int first = -1, last = -1;
    for (size_t i = 2; i + 2 < vf.size(); ++i) {
        r.peakG = std::max(r.peakG, -(vf[i + 2] + vf[i + 1] - vf[i - 1] - vf[i - 2]) / (6.0f * dt * g));
        if (-(vc[i + 1] - vc[i - 1]) / (2.0f * dt * g) > 2.0f) { if (first < 0) first = (int)i; last = (int)i; }
    }
    r.pulseMs = first >= 0 ? (float)(last - first + 1) * dt * 1000.0f : 0.0f;
    r.rebound = -vc.back();
    r.energyErr = (e0 - (b.kineticEnergy() + potential() + b.elasticEnergy() + b.plasticWork() - pl0 + b.contactLoss() - ct0)) / ke0;

    // What stayed bent, not what still swings: brought to rest first.
    S.settle(120);
    std::vector<Vec3> now;
    carSpaceNodes(b, stiff, S.rest, now);
    auto moved = [&](const std::vector<int>& of) { Vec3 m; for (int i : of) m += now[(size_t)i] - S.rest[(size_t)i]; return of.empty() ? m : m / (float)of.size(); };
    r.frameCrush = -moved({ lat.rails[0], lat.rails[1], lat.rails[2], lat.rails[3] }).z;
    int bowNode = -1;
    for (int n : stiff) { const float e = length(now[(size_t)n] - S.rest[(size_t)n]); if (e > r.bow) { r.bow = e; bowNode = n; } }
    if (!cab.empty()) {
        r.cabShort = moved(wallR).z - moved(wallF).z;
        r.cabRoom = cf - cr - r.cabShort;
        r.cabBack = -moved(wallR).z;
    }
    if (!eng.empty()) {
        r.engineBack = -moved(eng).z;
        // The floor that stood over it, where each corner is now: between the
        // stations either side of it along the cab's middle. Ahead of the
        // engine the floor is lower, and folds up against its face.
        r.engineUnder = 1e9f;
        for (int e : eng) {
            const Vec3 E = now[(size_t)e];
            for (size_t k = 1; k + 3 < lat.cabin.size(); k += 3) {
                const int i = lat.cabin[k], j = lat.cabin[k + 3];
                if (std::min(S.rest[(size_t)i].y, S.rest[(size_t)j].y) < S.rest[(size_t)e].y) continue;
                const Vec3 &f = now[(size_t)i], &q = now[(size_t)j];
                const float t = (E.z - f.z) / (q.z - f.z);
                if (t >= 0.0f && t <= 1.0f) r.engineUnder = std::min(r.engineUnder, lerpf(f.y, q.y, t) - E.y);
            }
        }
    }
    r.boxForward = moved(box).z;
    auto joints = [&](const char* part, int& all, int& torn) {
        const int i = d.part(part), gr = i < 0 ? -1 : lat.groupOfPart[(size_t)i];
        for (const Beam& bm : b.beams) if (gr >= 0 && bm.group == gr && bm.kind == BeamKind::Mount) { ++all; torn += bm.broken ? 1 : 0; }
    };
    joints("box", r.boxBolts, r.boxBoltsTorn);
    joints("cab", r.cabMounts, r.cabMountsTorn);
    joints("engine", r.engineMounts, r.engineMountsTorn);
    if (print) {
        std::printf("        %3.0f km/h: %.0f kJ in, plastic %.0f, contacts %.0f; frame peak %.1f g, pulse %.0f ms, rebound %.1f m/s, unaccounted %.1f%%\n",
                    kmh, ke0 / 1000.0f, (b.plasticWork() - pl0) / 1000.0f, (b.contactLoss() - ct0) / 1000.0f, r.peakG, r.pulseMs, r.rebound, r.energyErr * 100.0f);
        std::printf("                  plastic by part:");
        for (int gi = 0; gi < b.groupCount() && gi < (int)lat.groups.size(); ++gi)
            if (b.group(gi).plasticWork > 1000.0f) std::printf(" %s %.0f", lat.groups[(size_t)gi].name.c_str(), b.group(gi).plasticWork / 1000.0f);
        std::printf(" kJ; torn %d\n", b.brokenBeams());
        std::printf("                  rails' front in %.3f m, bow behind the axle %.3f m (z %+.2f); cab shorter by %.3f m (%.2f left), its back wall %+.3f m back, mounts torn %d of %d;"
                    " engine %+.3f m back, %.3f m under the cab floor, mounts torn %d of %d; box %+.3f m forward, bolts torn %d of %d\n",
                    r.frameCrush, r.bow, S.rest[(size_t)bowNode].z + d.totalCg().z, r.cabShort, r.cabRoom, r.cabBack, r.cabMountsTorn, r.cabMounts, r.engineBack, r.engineUnder,
                    r.engineMountsTorn, r.engineMounts, r.boxForward, r.boxBoltsTorn, r.boxBolts);
    }
    return r;
}

} // namespace pm
