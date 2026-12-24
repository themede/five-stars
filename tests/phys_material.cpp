// =============================================================================
//  phys_material.cpp - the table of materials is whole and makes sense.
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
    check(physFriction(PhysMat::Rubber, PhysMat::Asphalt) == physFriction(PhysMat::Asphalt, PhysMat::Rubber),
          "friction is the same both ways", physFriction(PhysMat::Rubber, PhysMat::Asphalt));
    check(physFriction(PhysMat::Rubber, PhysMat::Ice) < 0.25f, "rubber on ice slides", physFriction(PhysMat::Rubber, PhysMat::Ice));
    std::printf(g_fail ? "\nFAILED (%d failures)\n" : "\nall good (%d failures)\n", g_fail);
    return g_fail ? 1 : 0;
}
