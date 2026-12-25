// =============================================================================
//  phys_skin.cpp - the car drawn by its lattice (docs/physics/PLAN.md 3.6, Ф6).
//
//  The bind: every CarKind's lofted body (shell, chrome, bumpers, bonnet,
//  doors, windows, lamps) bound to the lattice built to it, every vertex to
//  the four nearest nodes of its own part; what it costs, how far it reaches.
//
//  Then what the skin does with the lattice moving under it:
//    * the whole car turned and moved - every vertex must go exactly where the
//      same turn takes it, normals too;
//    * a front door swung 60 degrees on its hinges - the door's skin goes with
//      it as one piece, the shell beside it does not move;
//    * the car bent like a banana (6 m radius) - the skin against the same
//      bend done to the mesh itself;
//    * the car built to its drawn body into a wall at 30, 60 and 100 km/h -
//      the crash still inside phys_car's bands, and the skin of the crushed
//      car: how far its edges stretched, and what skinning it costs a frame.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /DUNICODE /D_UNICODE tests\phys_skin.cpp
//       src\game\CarSkin.cpp src\game\CarBody.cpp src\damage\VehicleDamage.cpp src\damage\Deform.cpp
//       src\render\Renderer.cpp src\render\RtEffects.cpp src\gpu\RayScene.cpp src\render\ShaderUtil.cpp src\render\PostFX.cpp src\render\IBL.cpp
//       src\render\Textures.cpp src\render\SSAO.cpp src\render\Shadows.cpp src\render\Png.cpp
//       src\render\Jpeg.cpp src\gpu\Gfx.cpp src\gpu\Vk.cpp /I "%VULKAN_SDK%\Include"
//       src\phys\SkinBind.cpp src\phys\CarLattice.cpp src\phys\CarHybrid.cpp src\phys\Static.cpp
//       src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp src\phys\World.cpp src\phys\Jobs.cpp
//       src\vehicle\Chassis.cpp src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp
//       /Fobuild\tobj\ /Fe:build\phys_skin.exe /link user32.lib gdi32.lib
// =============================================================================
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include "../src/game/CarSkin.h"
#include "../src/damage/VehicleDamage.h"
#include "phys_car.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-74s %g\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}

static const char* kKindName[] = { "Hatchback", "HotHatch", "Sports", "Muscle", "Rally", "Van", "EV" };

static double msSince(std::chrono::high_resolution_clock::time_point t0) {
    return std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now() - t0).count();
}

static float angleDeg(const Vec3& a, const Vec3& b) {
    return std::acos(clampf(dot(normalizeSafe(a, Vec3(0, 1, 0)), normalizeSafe(b, Vec3(0, 1, 0))), -1.0f, 1.0f)) *
           180.0f / PI;
}

// A hatchback's lattice built to its lofted body, with the rig and the parts.
struct Skinned {
    CarDims dims;
    SoftBody b;
    CarLattice lat;
    SkinRig rig;
    std::vector<SkinPart> parts;
};

static void makeSkinned(CarKind kind, Skinned& s) {
    s.dims = skinnedCarDims(kind);
    buildCarLattice(s.dims, s.b, s.lat);
    buildSkinRig(s.b, s.b.x, s.rig);
    buildSkinParts(kind, s.b, s.lat, s.rig, s.parts);
}

// The rig turned to nodes `x`, from rest, as frames go by (each warm starts
// from the last).
static void settleRig(SkinRig& rig, const std::vector<Vec3>& x, int frames) {
    for (int f = 0; f < frames; ++f) updateSkinRig(rig, x);
}

// ------------------------------------------------------------------ bind --
static void testBind() {
    std::printf("[the bind, every CarKind: its lattice built to its drawn body]\n");
    double worstMs = 0.0;
    int unbound = 0, foreign = 0;
    for (int k = 0; k < (int)CarKind::Count; ++k) {
        const CarKind kind = (CarKind)k;
        Skinned s;
        s.dims = skinnedCarDims(kind);
        buildCarLattice(s.dims, s.b, s.lat);
        const auto t0 = std::chrono::high_resolution_clock::now();
        buildSkinRig(s.b, s.b.x, s.rig);
        buildSkinParts(kind, s.b, s.lat, s.rig, s.parts);
        const double ms = msSince(t0);
        int verts = 0;
        double reach = 0.0;
        float worst = 0.0f;
        std::string wide;
        for (const SkinPart& p : s.parts) {
            verts += (int)p.binds.size();
            reach += p.meanReach * p.binds.size();
            worst = std::max(worst, p.worstReach);
            if (p.meanReach > 0.15f) wide += " " + p.name;
            // Its own part's nodes, or the body's for a part that has none
            // (the glass: its triangles are on the body's nodes).
            const bool own = skinNodes(s.b, p.groups).size() >= 4;
            const int body = s.lat.groupOf("body");
            for (const SkinBind& sb : p.binds) {
                const float sum = sb.w[0] + sb.w[1] + sb.w[2] + sb.w[3];
                if (std::fabs(sum - 1.0f) > 1.0e-4f) ++unbound;
                for (int j = 0; j < 4; ++j) {
                    if (sb.w[j] <= 0.0f) continue;
                    const int g = s.b.ngroup[sb.n[j]];
                    const bool mine = own ? std::find(p.groups.begin(), p.groups.end(), g) != p.groups.end() : g == body;
                    if (!mine) ++foreign;
                }
            }
        }
        const float mean = (float)(reach / std::max(verts, 1));
        std::printf("        %-9s %3d nodes, %2d parts, %4d vertices, bound in %.1f ms: nearest node %.0f mm away on"
                    " average, %.0f mm at worst%s%s\n",
                    kKindName[k], s.b.nodeCount(), (int)s.parts.size(), verts, ms, 1000.0f * mean, 1000.0f * worst,
                    wide.empty() ? "" : "; over 15 cm on average:", wide.c_str());
        worstMs = std::max(worstMs, ms);
    }
    check(worstMs < 10.0, "bind time per car, worst kind (under 10 ms), ms", worstMs);
    check(unbound == 0, "vertices whose weights do not add up to one", unbound);
    check(foreign == 0, "vertices carried by a node of another part (a door by the body...)", foreign);
}

// ----------------------------------------------------------------- rigid --
static void testRigid() {
    std::printf("[the whole car turned 37 degrees about a slanted axis and moved]\n");
    Skinned s;
    makeSkinned(CarKind::Hatchback, s);
    const Quat q = Quat::axisAngle(Vec3(0.3f, 1.0f, 0.2f), 0.65f);
    const Vec3 t(1.2f, -0.4f, 3.1f);
    std::vector<Vec3> x(s.rig.rest.size());
    for (size_t i = 0; i < x.size(); ++i) x[i] = rotate(q, s.rig.rest[i]) + t;
    settleRig(s.rig, x, 3);
    float worstP = 0.0f, worstN = 0.0f;
    std::vector<SimpleVertex> out;
    for (const SkinPart& p : s.parts) {
        skinPart(p, s.rig, out);
        for (size_t i = 0; i < out.size(); ++i) {
            worstP = std::max(worstP, length(out[i].pos - (rotate(q, p.mesh.verts[i].pos) + t)));
            worstN = std::max(worstN, angleDeg(out[i].nrm, rotate(q, p.mesh.verts[i].nrm)));
        }
    }
    std::printf("        worst vertex off the turned mesh %.4f mm, worst normal %.4f degrees\n", 1000.0f * worstP, worstN);
    check(worstP < 1.0e-4f, "worst vertex off where the turn takes it (under 0.1 mm), m", worstP);
    check(worstN < 0.1f, "worst normal off the turned normal (under 0.1 degree), degrees", worstN);
}

// ------------------------------------------------------------------ door --
static void testDoor() {
    std::printf("[the front left door swung open 60 degrees on its hinges]\n");
    Skinned s;
    makeSkinned(CarKind::Hatchback, s);
    const int g = s.lat.groupOf("door_fl");
    const CarLattice::Hinge* h = nullptr;
    for (const CarLattice::Hinge& hh : s.lat.hinges)
        if (hh.group == g) h = &hh;
    if (!h) { check(false, "the front left door has hinges", 0); return; }
    const Vec3 a = s.rig.rest[(size_t)h->a], axis = normalize(s.rig.rest[(size_t)h->b] - a);
    // Outward: the door's rear edge goes out to the left (-x).
    Quat q = Quat::axisAngle(axis, 1.0472f);
    Vec3 rearEdge;
    for (int i : skinNodes(s.b, { g })) rearEdge = s.rig.rest[(size_t)i];
    if (rotate(q, rearEdge - a).x > (rearEdge - a).x) q = Quat::axisAngle(axis, -1.0472f);
    std::vector<Vec3> x = s.rig.rest;
    for (int i : skinNodes(s.b, { g })) x[(size_t)i] = a + rotate(q, s.rig.rest[(size_t)i] - a);
    settleRig(s.rig, x, 3);
    float doorOff = 0.0f, shellMoved = 0.0f, doorN = 0.0f;
    std::vector<SimpleVertex> out;
    for (const SkinPart& p : s.parts) {
        const bool door = p.kind == SkinPartKind::Panel && p.index == PanelDoorL;
        const bool shell = p.kind == SkinPartKind::Shell;
        if (!door && !shell) continue;
        skinPart(p, s.rig, out);
        for (size_t i = 0; i < out.size(); ++i) {
            const Vec3 p0 = p.mesh.verts[i].pos;
            if (door) {
                doorOff = std::max(doorOff, length(out[i].pos - (a + rotate(q, p0 - a))));
                doorN = std::max(doorN, angleDeg(out[i].nrm, rotate(q, p.mesh.verts[i].nrm)));
            } else {
                shellMoved = std::max(shellMoved, length(out[i].pos - p0));
            }
        }
    }
    std::printf("        door skin off the swung door %.3f mm (normals %.3f degrees); shell moved %.3f mm\n",
                1000.0f * doorOff, doorN, 1000.0f * shellMoved);
    check(doorOff < 1.0e-3f, "door skin: worst vertex off the swung door (under 1 mm), m", doorOff);
    check(shellMoved < 1.0e-4f, "shell beside the door: worst vertex moved (under 0.1 mm), m", shellMoved);
}

// ------------------------------------------------------------------ bend --
static void testBend() {
    std::printf("[the car bent like a banana, 6 m radius, about its centre]\n");
    Skinned s;
    makeSkinned(CarKind::Hatchback, s);
    const float R = 6.0f;
    auto bend = [&](const Vec3& p) {
        const float th = p.z / R;
        return Vec3(p.x, (R + p.y) * std::cos(th) - R, (R + p.y) * std::sin(th));
    };
    std::vector<Vec3> x(s.rig.rest.size());
    for (size_t i = 0; i < x.size(); ++i) x[i] = bend(s.rig.rest[i]);
    settleRig(s.rig, x, 3);
    double sum = 0.0;
    float worst = 0.0f, travel = 0.0f;
    int n = 0;
    std::string worstPart;
    std::vector<float> errs;
    std::vector<SimpleVertex> out;
    for (const SkinPart& p : s.parts) {
        skinPart(p, s.rig, out);
        for (size_t i = 0; i < out.size(); ++i) {
            const Vec3 want = bend(p.mesh.verts[i].pos);
            const float e = length(out[i].pos - want);
            travel = std::max(travel, length(want - p.mesh.verts[i].pos));
            sum += e;
            ++n;
            if (e > worst) { worst = e; worstPart = p.name; }
            errs.push_back(e);
        }
    }
    const float mean = (float)(sum / std::max(n, 1));
    std::sort(errs.begin(), errs.end());
    const float p99 = errs.empty() ? 0.0f : errs[errs.size() * 99 / 100];
    // A node turns its vertices with it, straight: a vertex far from its
    // nodes misses a bend by about d^2 / 2R (half a metre: 2 cm).
    std::printf("        the ends move %.0f mm; skin off the bent mesh %.2f mm on average, 99%% under %.1f mm,"
                " %.1f mm at worst (%s)\n",
                1000.0f * travel, 1000.0f * mean, 1000.0f * p99, 1000.0f * worst, worstPart.c_str());
    check(mean < 0.005f, "bent: mean vertex off the bent mesh (under 5 mm, 1% of the ends' travel), m", mean);
    check(p99 < 0.025f, "bent: 99% of vertices off the bent mesh by under 25 mm, m", p99);
}

// ----------------------------------------------------------------- crash --
static void testCrash() {
    std::printf("[the hatchback built to its drawn body, into a wall]\n");
    const CarDims d = skinnedCarDims(CarKind::Hatchback);
    CrashKeep keep60;
    const CrashResult a = crashCar(d, 30.0f, true);
    const CrashResult b = crashCar(d, 60.0f, true, 0, 0.6f, &keep60);
    const CrashResult c = crashCar(d, 100.0f, true);
    check(a.crush >= 0.08f && a.crush <= 0.20f, "30 km/h: nose left crushed (8-20 cm), m", a.crush);
    check(a.peakG >= 15.0f && a.peakG <= 35.0f, "30 km/h: peak cabin deceleration (15-35 g), g", a.peakG);
    check(a.pulseMs >= 60.0f && a.pulseMs <= 120.0f, "30 km/h: pulse (60-120 ms), ms", a.pulseMs);
    check(a.intrusion < 0.01f, "30 km/h: bulkhead pushed in under 1 cm, m", a.intrusion);
    check(b.crush >= 0.40f && b.crush <= 0.70f, "60 km/h: nose left crushed (40-70 cm), m", b.crush);
    check(b.peakG >= 30.0f && b.peakG <= 60.0f, "60 km/h: peak cabin deceleration (30-60 g), g", b.peakG);
    check(b.pulseMs >= 70.0f && b.pulseMs <= 120.0f, "60 km/h: pulse (70-120 ms), ms", b.pulseMs);
    check(b.hoodRise > 0.03f, "60 km/h: hood folded up (rises over 3 cm), m", b.hoodRise);
    check(c.crush >= 0.85f && c.crush <= 1.30f, "100 km/h: nose left crushed (85-130 cm), m", c.crush);
    check(c.peakG >= 45.0f && c.peakG <= 90.0f, "100 km/h: peak cabin deceleration (45-90 g), g", c.peakG);
    check(c.pulseMs >= 70.0f && c.pulseMs <= 120.0f, "100 km/h: pulse (70-120 ms), ms", c.pulseMs);
    check(c.intrusion >= 0.10f && c.intrusion <= 0.40f, "100 km/h: cabin pushed in (10-40 cm), m", c.intrusion);

    // The skin of the car the 60 km/h crash left.
    SkinRig rig;
    buildSkinRig(keep60.car, keep60.rest, rig);
    std::vector<SkinPart> parts;
    buildSkinParts(CarKind::Hatchback, keep60.car, keep60.lat, rig, parts);
    std::vector<Vec3> x;
    carSpaceNodes(keep60.car, keep60.lat.cabin, keep60.rest, x);
    settleRig(rig, x, 1);
    // A frame's work, from the turns the last frame left (warm).
    std::vector<SimpleVertex> out;
    const int reps = 20;
    const auto t0 = std::chrono::high_resolution_clock::now();
    for (int r = 0; r < reps; ++r) {
        updateSkinRig(rig, x);
        for (const SkinPart& p : parts) skinPart(p, rig, out);
    }
    const double ms = msSince(t0) / reps;
    // Edges: how far each stretched or shrank, and where vertices went.
    int edges = 0, torn = 0, bad = 0;
    float moved = 0.0f, longest = 0.0f;
    for (const SkinPart& p : parts) {
        skinPart(p, rig, out);
        for (size_t i = 0; i < out.size(); ++i) {
            if (!std::isfinite(out[i].pos.x + out[i].pos.y + out[i].pos.z)) ++bad;
            moved = std::max(moved, length(out[i].pos - p.mesh.verts[i].pos));
        }
        for (size_t t = 0; t + 2 < p.mesh.idx.size(); t += 3)
            for (int e = 0; e < 3; ++e) {
                const uint32_t i0 = p.mesh.idx[t + (size_t)e], i1 = p.mesh.idx[t + (size_t)(e + 1) % 3];
                const float l0 = length(p.mesh.verts[i1].pos - p.mesh.verts[i0].pos);
                if (l0 < 1.0e-4f) continue;
                const float r = length(out[i1].pos - out[i0].pos) / l0;
                ++edges;
                if (r > 2.5f || r < 0.25f) ++torn;
                longest = std::max(longest, r);
            }
    }
    std::printf("        60 km/h, crushed %.0f cm: skin moved up to %.0f cm; %d of %d edges stretched past 2.5x or"
                " shrunk under a quarter (longest %.1fx); a frame's skinning %.3f ms\n",
                100.0f * b.crush, 100.0f * moved, torn, edges, longest, ms);
    check(bad == 0, "60 km/h: skinned vertices that are not numbers", bad);
    check(moved > 0.30f, "60 km/h: the skin went with the crush (some vertex over 30 cm), m", moved);
    check((float)torn / (float)std::max(edges, 1) < 0.01f, "60 km/h: edges past 2.5x or under 0.25x (under 1%), share",
          (float)torn / (float)std::max(edges, 1));
    check(ms < 0.5, "a frame's skinning of a crushed car, CPU (under 0.5 ms), ms", ms);
}

int main() {
    testBind();
    testRigid();
    testDoor();
    testBend();
    testCrash();
    std::printf(g_fail ? "\nFAILED (%d failures)\n" : "\nall good (0 failures)\n", g_fail);
    return g_fail ? 1 : 0;
}
