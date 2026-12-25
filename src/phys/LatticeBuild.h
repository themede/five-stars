// =============================================================================
//  LatticeBuild.h - what the lattice generators are written with: nodes, beams,
//  panels and stops by name, and masses that come out right.
//
//  Shared by CarLattice.cpp (unibody cars) and VehicleLattice.cpp (everything
//  built on a frame); nobody else needs it.
// =============================================================================
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>
#include "CarLattice.h"

namespace pm {

// Beam damping in a car stops at 0.5 m/s of closing speed (Soft.h): enough
// to settle the body on its wheels, nothing to speak of in a crash.
constexpr float kCarDampCap = 0.5f;
// Sub steps a car asks for (Soft.h): its crash loads need them.
constexpr int kCarSubsteps = 12;
// What is left of a bay crushed solid: a folded box column bottoms out at a
// fifth to a quarter of its length.
constexpr float kFolded = 0.22f;
constexpr float kFrame = 4.0e7f, kBrace = 2.0e7f, kSkin = 1.0e7f;

struct NodeDef {
    Vec3 p;
    float w;          // fitted node: share weight; fixed node: kg
    bool fit;
    int g;
    uint32_t f;
    float r;
    float span = 2.5f;   // a fitted node stays within [share/span, share*span]
    bool leaf = false;   // of a part that carries nothing: it keeps its weight, what holds it gives way
};

struct TriDef { int a, b, c, g; uint8_t mat; };
struct FoldDef { int p, a, b, c; float gap, yield; int g; float press = 0.0f, kg = 0.0f; };

struct Build {
    CarLattice& lat;
    std::vector<NodeDef> nodes;
    std::vector<BeamSpec> beams;
    std::vector<TriDef> tris;
    std::vector<FoldDef> folds;
    float fs = 1.0f;          // structure strength scale: the car's mass over the hatch's

    explicit Build(CarLattice& l) : lat(l) {}

    int group(const char* name, const char* kind) {
        lat.groups.push_back({ name, kind });
        return (int)lat.groups.size() - 1;
    }
    int node(const Vec3& p, float w, bool fit, int g, uint32_t f = NodeSurface, float r = 0.03f, float span = 2.5f) {
        nodes.push_back({ p, w, fit, g, f, r, span });
        return (int)nodes.size() - 1;
    }
    float len(int a, int b) const { return length(nodes[(size_t)b].p - nodes[(size_t)a].p); }
    int beam(int a, int b, BeamKind k, float stiff, float yc, int g, float brk = 0.0f,
             float harden = 0.3f, float damp = 400.0f) {
        if (a < 0 || b < 0 || a == b) return -1;
        BeamSpec s;
        s.a = a; s.b = b; s.kind = k; s.k = stiff; s.c = damp;
        s.yieldC = yc; s.yieldT = yc * 1.5f; s.harden = harden; s.breakStrain = brk; s.group = g;
        beams.push_back(s);
        return (int)beams.size() - 1;
    }
    // Pushes back only once a has closed on b along the car to `gap`: what
    // keeps a crushed front end from passing through the engine, and the
    // engine through the bulkhead, without holding them together. The pair
    // may sit apart across the car (an engine corner and the middle of the
    // bulkhead), so the limit is the distance they would have with only the
    // gap left along Z, not the gap itself, which they would never reach.
    int stop(int a, int b, float gap, int g) {
        if (a < 0 || b < 0) return -1;
        const float L = len(a, b);
        const float dz = std::fabs(nodes[(size_t)b].p.z - nodes[(size_t)a].p.z);
        const float touch = std::sqrt(std::max(L * L - dz * dz + gap * gap, gap * gap));
        BeamSpec s;
        s.a = a; s.b = b; s.kind = BeamKind::Limit; s.k = 3.0e7f; s.c = 30.0f;
        s.lmin = clampf(touch / std::max(L, 1.0e-3f), 0.02f, 0.98f);
        s.lmax = 1000.0f;
        s.group = g;
        beams.push_back(s);
        return (int)beams.size() - 1;
    }
    int support(int a, int b, int g) {
        if (a < 0 || b < 0) return -1;
        BeamSpec s;
        s.a = a; s.b = b; s.kind = BeamKind::Support; s.k = 1.0e7f; s.c = 30.0f; s.group = g;
        beams.push_back(s);
        return (int)beams.size() - 1;
    }
    void tri(int a, int b, int c, int g, uint8_t mat) {
        if (a < 0 || b < 0 || c < 0 || a == b || b == c || a == c) return;
        tris.push_back({ a, b, c, g, mat });
    }
    void quad(int a, int b, int c, int e, int g, uint8_t mat) { tri(a, b, c, g, mat); tri(a, c, e, g, mat); }

    // A point of the outside between what carries it: the skin's own, dented by
    // what touches it there (SoftFold::press). Its kg come off what carries it
    // once the masses are fitted: the rest of the car is as it was without.
    int panel(const Vec3& p, float kg, int a, int b, int c, int g, float press) {
        const int n = node(p, 1.0e-6f, false, g, NodeSurface, 0.025f, 4.0f);
        nodes[(size_t)n].leaf = true;
        folds.push_back({ n, a, b, c, 0.0f, 2.0f * press, g, press, kg });
        return n;
    }
    // A quad with one such point in its middle.
    void sheet(int a, int b, int c, int e, float kg, int g, float press) {
        const Vec3 mid = (nodes[(size_t)a].p + nodes[(size_t)b].p + nodes[(size_t)c].p + nodes[(size_t)e].p) * 0.25f;
        const int m = panel(mid, kg, a, b, e, g, press), o[4] = { a, b, c, e };
        for (int k = 0; k < 4; ++k) tri(o[k], o[(k + 1) % 4], m, g, 0);
    }

    // Holds node c to a part at `force` newtons whichever way it is pulled or
    // pushed, and lets go after `slip` metres: beams to up to four of the nodes
    // around it, chosen near and yielding so that together, as c is dragged off,
    // they hold that much in every direction, not a multiple of it in some.
    std::vector<int> fasten(int c, const std::vector<int>& to, float force, BeamKind kind, float slip, int g);

    // Yield forces for the beams of one bay, so that together they give way
    // at `force` along the car: each takes its share, divided by how far it
    // leans from the car's axis (a diagonal at 45 degrees must yield at 1.4x
    // its share to push back its share along Z).
    void bay(const std::vector<int>& ids, const std::vector<float>& share, float force) {
        float total = 0.0f;
        for (float s : share) total += s;
        for (size_t k = 0; k < ids.size(); ++k) {
            if (ids[k] < 0) continue;
            BeamSpec& s = beams[(size_t)ids[k]];
            const Vec3 dd = nodes[(size_t)s.b].p - nodes[(size_t)s.a].p;
            const float c = std::max(std::fabs(dd.z) / std::max(length(dd), 1.0e-4f), 0.25f);
            s.yieldC = force * share[k] / total / c;
            s.yieldT = s.yieldC * 1.5f;
        }
    }

    // Shares the weight out so that the whole has its centre and inertias and no
    // node is a twentieth of one it is tied to, which a solver of one pass a
    // sub step cannot hold. Both are conditions on the same masses; met one
    // after the other in turn they settle where both hold, or nearly. With
    // `groups` every group keeps the weight it came with too.
    void share(float total, const Vec3& inertia, bool groups);

    // Fits the masses (fitMasses), then hands everything to the body.
    void finish(SoftBody& out, float total, const Vec3& inertia);
};

// `hang` adds what else is on the car once its body stands, before the masses
// are fitted.
void buildCarLattice(const CarDims& d, SoftBody& out, CarLattice& lat, const std::function<void(Build&)>& hang);

float fitMasses(std::vector<NodeDef>& nodes, float total, const Vec3& target, float* miss);

} // namespace pm
