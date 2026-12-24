// =============================================================================
//  phys_material.cpp - the table of materials is whole, and says what the
//  handbooks say.
//
//  The ranges below are the published ones, not ours: where they are from is
//  in docs/physics/props.md. A pair's friction is a mean of two rows, so it is
//  checked as a pair.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_material.cpp
//       src\phys\PhysMaterial.cpp
// =============================================================================
#include <cstdio>
#include <cstring>
#include "../src/phys/PhysMaterial.h"
#include "../src/phys/PropDef.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-60s %g\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}

struct Range { PhysMat a, b; float lo, hi; };

static void inRange(const char* what, const Range* r, int n, float (*f)(PhysMat, PhysMat)) {
    int in = 0;
    for (int i = 0; i < n; ++i) {
        const float v = f(r[i].a, r[i].b);
        const bool ok = v >= r[i].lo - 1.0e-4f && v <= r[i].hi + 1.0e-4f;
        if (ok) ++in;
        else std::printf("        %s / %s: %.3f, published %.2f to %.2f\n", physMaterial(r[i].a).name,
                         physMaterial(r[i].b).name, v, r[i].lo, r[i].hi);
    }
    check(in == n, what, in);
}

int main() {
    int whole = 0, own = 0, breakable = 0;
    const int n = (int)PhysMat::Count;
    for (int i = 0; i < n; ++i) {
        const PhysMaterial& m = physMaterial((uint8_t)i);
        if (!m.name || m.density <= 0.0f || m.friction <= 0.0f || m.restitution < 0.0f || m.restitution > 1.0f) continue;
        ++whole;
        if (physMaterialIndex(m.name) == i) ++own;
        if (m.style == BreakStyle::None || (m.breakEnergy > 0.0f && m.strength > 0.0f)) ++breakable;
    }
    check(whole == n, "rows filled in, of all the materials", whole);
    check(own == n, "names that find their own row", own);
    check(breakable == n, "what breaks has an energy and a strength", breakable);
    check(physMaterialIndex("unobtainium") == -1, "a name that is not there", physMaterialIndex("unobtainium"));

    int same = 0;
    for (int a = 0; a < n; ++a)
        for (int b = 0; b < n; ++b)
            same += physFriction((PhysMat)a, (PhysMat)b) == physFriction((PhysMat)b, (PhysMat)a) &&
                    physRestitution((PhysMat)a, (PhysMat)b) == physRestitution((PhysMat)b, (PhysMat)a);
    check(same == n * n, "pairs that read the same both ways", same);

    // engineeringtoolbox.com friction table, dry and clean, the sliding figure
    // where both are given; rubber and plastic on concrete and wood from the
    // University of Florida's list.
    const Range mu[] = {
        { PhysMat::Steel, PhysMat::Steel, 0.42f, 0.57f },
        { PhysMat::Aluminium, PhysMat::Steel, 0.42f, 0.61f },
        { PhysMat::Wood, PhysMat::Wood, 0.25f, 0.50f },
        { PhysMat::Wood, PhysMat::Steel, 0.20f, 0.60f },
        { PhysMat::Plank, PhysMat::Concrete, 0.55f, 0.65f },
        { PhysMat::Plank, PhysMat::Brick, 0.55f, 0.65f },
        { PhysMat::Glass, PhysMat::Glass, 0.40f, 1.00f },
        { PhysMat::Rubber, PhysMat::Asphalt, 0.50f, 0.90f },
        { PhysMat::Rubber, PhysMat::Concrete, 0.60f, 0.85f },
        { PhysMat::Rubber, PhysMat::Wood, 0.70f, 0.95f },
        { PhysMat::Rubber, PhysMat::Cardboard, 0.50f, 0.80f },
        { PhysMat::Plastic, PhysMat::Steel, 0.20f, 0.36f },
        { PhysMat::Plastic, PhysMat::Concrete, 0.30f, 0.60f },
        { PhysMat::Plastic, PhysMat::Cardboard, 0.28f, 0.40f },
        { PhysMat::Ice, PhysMat::Steel, 0.02f, 0.05f },
        { PhysMat::Ice, PhysMat::Wood, 0.04f, 0.06f },
        { PhysMat::Ice, PhysMat::Ice, 0.02f, 0.10f },
        { PhysMat::Snow, PhysMat::Wood, 0.04f, 0.20f },
    };
    const int nMu = (int)(sizeof(mu) / sizeof(mu[0]));
    inRange("friction of a pair inside its published range", mu, nMu, physFriction);

    // Balls dropped 92 cm on concrete: hypertextbook.com, 2006.
    const Range e[] = {
        { PhysMat::Steel, PhysMat::Concrete, 0.55f, 0.65f },
        { PhysMat::Glass, PhysMat::Concrete, 0.60f, 0.70f },
        { PhysMat::Wood, PhysMat::Concrete, 0.55f, 0.65f },
        { PhysMat::Plastic, PhysMat::Concrete, 0.60f, 0.75f },
        { PhysMat::Rubber, PhysMat::Concrete, 0.70f, 0.83f },
        { PhysMat::Rubber, PhysMat::Sand, 0.00f, 0.10f },
        { PhysMat::Cloth, PhysMat::Concrete, 0.00f, 0.15f },
    };
    inRange("bounce of a pair inside its published range", e, (int)(sizeof(e) / sizeof(e[0])), physRestitution);

    struct D { PhysMat m; float lo, hi; };
    const D rho[] = {
        { PhysMat::Asphalt, 2300, 2400 }, { PhysMat::Concrete, 2000, 2400 }, { PhysMat::Brick, 1400, 2400 },
        { PhysMat::Stone, 2600, 2800 }, { PhysMat::Ceramic, 2300, 2500 }, { PhysMat::Sand, 1400, 1600 },
        { PhysMat::Dirt, 1200, 2050 }, { PhysMat::Ice, 917, 917 }, { PhysMat::Wood, 600, 900 },
        { PhysMat::Plank, 350, 550 }, { PhysMat::Chipboard, 600, 800 }, { PhysMat::Paper, 700, 1150 },
        { PhysMat::Steel, 7800, 7850 }, { PhysMat::Iron, 7000, 7400 }, { PhysMat::Aluminium, 2700, 2700 },
        { PhysMat::Glass, 2400, 2800 }, { PhysMat::Plastic, 910, 1060 }, { PhysMat::Rubber, 1100, 1200 },
        { PhysMat::Foam, 15, 30 },
    };
    int in = 0;
    for (const D& d : rho) in += physMaterial(d.m).density >= d.lo && physMaterial(d.m).density <= d.hi;
    check(in == (int)(sizeof(rho) / sizeof(rho[0])), "densities inside their published ranges", in);

    std::printf(g_fail ? "\nFAILED (%d failures)\n" : "\nall good (%d failures)\n", g_fail);
    return g_fail ? 1 : 0;
}
