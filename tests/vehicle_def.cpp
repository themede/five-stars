// =============================================================================
//  vehicle_def.cpp - the skeletons: every def in the catalogue can be built.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\vehicle_def.cpp
//       src\vehicle\VehicleDef.cpp src\vehicle\Chassis.cpp src\vehicle\Locators.cpp
//       src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp
//       /I src /Fobuild\tobj\ /Fe:build\vehicle_def.exe
// =============================================================================
#include <cmath>
#include <cstdio>
#include "../src/vehicle/VehicleDef.h"
#include "../src/vehicle/Chassis.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-66s %g\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}

int main() {
    std::printf("every def in the catalogue\n");
    for (const std::string& n : vehicleNames()) {
        const VehicleDef d = vehicleDef(n);
        const std::vector<std::string> bad = checkVehicleDef(d);
        for (const std::string& b : bad) std::printf("        %s\n", b.c_str());
        // Where the parts put the weight, against the centre the def claims.
        Vec3 c;
        float m = 0.0f;
        for (const PartDef& p : d.parts) { c += p.center * p.mass; m += p.mass; }
        for (int w = 0; w < d.wheelCount(); ++w) { const float k = d.axles[(size_t)(w / 2)].wheelMass; c += d.wheelAt(w) * k; m += k; }
        c = c / m;
        std::printf("        %-10s %-7s %5.0f kg  %d axles  %2d parts  %2d slots  root %4.0f kg  weight at y %.2f z %+.2f, cg %.2f %+.2f\n",
                    d.name.c_str(), vehicleClassName(d.cls), d.mass, (int)d.axles.size(), (int)d.parts.size(),
                    (int)vehicleSlots(d).size(), d.parts.empty() ? 0.0f : d.parts[0].mass, c.y, c.z, d.cg.y, d.cg.z);
        check(bad.empty(), (n + ": builds").c_str(), (double)bad.size());
    }
    std::printf("the cars' defs stand where their chassis do\n");
    double worst = 0.0;
    for (int k = 0; k < (int)CarKind::Count; ++k) {
        const VehicleDef d = vehicleDefOf((CarKind)k);
        Vehicle v;
        v.init((CarKind)k);
        for (int w = 0; w < 4; ++w) worst = std::fmax(worst, length(d.toBody(d.wheelAt(w)) - v.wheelRestLocal(w)));
    }
    check(worst < 1.0e-4, "wheels against Vehicle::wheelRestLocal, worst, m", worst);
    std::printf(g_fail ? "\nFAILED (%d failures)\n" : "\nall good (%d failures)\n", g_fail);
    return g_fail ? 1 : 0;
}
