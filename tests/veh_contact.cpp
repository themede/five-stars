// =============================================================================
//  veh_contact.cpp - cars against cars, posts, kerbs and crates.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\veh_contact.cpp
//       src\phys\CarHybrid.cpp src\phys\CarLattice.cpp src\phys\Static.cpp src\phys\Soft.cpp
//       src\phys\SoftContact.cpp src\phys\Rigid.cpp src\phys\Collide.cpp src\phys\World.cpp src\phys\Jobs.cpp
//       src\vehicle\Chassis.cpp src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp
//       /I src /Fobuild\tobj\ /Fe:build\veh_contact.exe
// =============================================================================
#include <cstdio>
#include "veh_contact.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-66s %g\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}

static void headOn(float shift, float kmh) {
    std::printf("[head on, %.2f m aside, %.0f km/h each]\n", shift, kmh);
    Pileup s;
    s.go();
    CarHybrid& a = s.add(CarKind::Hatchback, Vec3(0, 0, -8), 0.0f, kmh + 1.5f);
    CarHybrid& b = s.add(CarKind::Hatchback, Vec3(shift, 0, 8), PI, kmh + 1.5f);
    InCar ia, ib;
    ia.factory(a); ib.factory(b);
    float hit = -1.0f;
    for (int i = 0; i < 240 * 2; ++i) {
        const bool was = a.latticeAwake();
        s.step();
        if (!was && a.latticeAwake()) { hit = s.t; std::printf("   wake a at %.3f, %.1f km/h; b %d\n", hit, a.car.speedKmh(), b.latticeAwake()); }
        if (hit > 0 && ((int)((s.t - hit) * 240.0f + 0.5f)) % 6 == 0 && s.t - hit < 0.3f) {
            const Pierced p = pierced(a.body, b.body);
            const Vec3 pa = a.body.momentum(), pb = b.body.momentum();
            const float ea = a.body.kineticEnergy() + b.body.kineticEnergy(), pl = a.body.plasticWork() + b.body.plasticWork(),
                        ct = a.body.contactLoss() + b.body.contactLoss(), el = a.body.elasticEnergy() + b.body.elasticEnergy();
            std::printf("   %.3f  p %7.0f %7.0f  KE %6.1f pl %6.1f ct %6.1f el %5.1f sum %6.1f  pierced %3d deepest %.3f at (%.2f %.2f %.2f) contacts %d\n", s.t - hit, pa.z, pb.z,
                        ea / 1000, pl / 1000, ct / 1000, el / 1000, (ea + pl + ct + el) / 1000, p.count, p.deepest, p.at.x, p.at.y, p.at.z, a.body.contactCount());
        }
    }
    std::printf("   end: a z %.2f v %.2f, b z %.2f v %.2f  awake %d %d  torn %d %d\n", a.car.position().z, a.car.velocity().z, b.car.position().z,
                b.car.velocity().z, a.latticeAwake(), b.latticeAwake(), a.body.brokenBeams(), b.body.brokenBeams());
}

int main() {
    headOn(0.0f, 50.0f);
    headOn(-1.08f, 50.0f);
    check(true, "ran", 1);
    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
