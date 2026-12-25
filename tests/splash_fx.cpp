// =============================================================================
//  splash_fx.cpp - the water a tyre or a shoe throws: does it fall as water
//  does, is it as much as was thrown, and does it stay within its budget?
//  Also what the mix makes of it: a step in a puddle, the hiss of a tyre.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /Gy /I%VULKAN_SDK%\Include tests\splash_fx.cpp
//       src\world\SplashFx.cpp src\audio\Mix.cpp src\audio\Hearing.cpp
//       /Fobuild\tobj_fx\ /link /OPT:REF /OUT:build\splash_fx.exe
// =============================================================================
#include <cmath>
#include <cstdio>
#include "../src/world/SplashFx.h"
#include "../src/audio/Mix.h"

namespace pm { void Renderer::drawParticles(const std::vector<ParticleVertex>&) {} }
using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-58s %.5f\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}

static WaterHit tyre(float litres, float speed = 14.0f) {
    WaterHit h;
    h.vel = Vec3(0, 0, speed); h.width = 0.21f; h.depth = 9.0f; h.litres = litres;
    h.kind = WaterHitKind::Tyre;
    return h;
}

int main() {
    const std::vector<WaterHit> none;
    const Vec3 eye(6, 1.5f, 0);

    std::printf("\n-- as much as was thrown -----------------------------------\n");
    for (float litres : { 0.004f, 0.08f, 1.5f }) {
        SplashFx fx; fx.init();
        fx.update(1 / 60.0f, { tyre(litres) }, eye);
        check(std::fabs(fx.litresInAir() - litres) < litres * 1e-4, "the parcels hold the litres of the hit", fx.litresInAir());
        for (int i = 0; i < 300; ++i) fx.update(1 / 60.0f, none, eye);
        check(fx.parcels().empty(), "all of it has come down", (double)fx.parcels().size());
        check(std::fabs(fx.litresLanded() - fx.litresThrown()) < litres * 1e-3, "and none was lost on the way", fx.litresLanded());
    }

    std::printf("\n-- it falls ------------------------------------------------\n");
    for (float hz : { 15.0f, 60.0f, 144.0f }) {
        SplashFx fx; fx.init();
        WaterHit h = tyre(0.2f, 6.0f);
        h.pos = Vec3(0, 40, 0);                         // high up: nothing lands
        fx.update(1 / hz, { h }, h.pos + Vec3(3, 0, 0));
        // The heaviest parcel barely feels the air over a third of a second.
        std::vector<WaterParcel> before = fx.parcels();
        const int n = (int)std::lround(hz / 3.0f);
        for (int i = 0; i < n; ++i) fx.update(1 / hz, none, h.pos);
        double worst = 0.0; int seen = 0;
        const float t = (float)n / hz;
        for (const WaterParcel& a : before) {
            if (a.mist || a.drag > 0.12f) continue;
            for (const WaterParcel& b : fx.parcels()) {
                if (b.rnd != a.rnd) continue;
                const float y = a.pos.y + a.vel.y * t - 0.5f * 9.81f * t * t;
                worst = std::max(worst, (double)std::fabs(b.pos.y - y)); ++seen;
            }
        }
        check(seen > 5 && worst < 0.07, "heavy water keeps to y = vt - gt2/2 at any frame rate", worst);
    }
    {
        SplashFx fx; fx.init();
        fx.update(1 / 60.0f, { tyre(0.3f) }, eye);
        float top = 0, wide = 0, left = 0, right = 0;
        for (int i = 0; i < 120; ++i) {
            fx.update(1 / 60.0f, none, eye);
            for (const WaterParcel& p : fx.parcels()) {
                top = std::max(top, p.pos.y);
                left = std::min(left, p.pos.x); right = std::max(right, p.pos.x);
            }
        }
        wide = right - left;
        check(top > 0.15f && top < 1.6f, "a tyre's fan at 50 km/h stays low", top);
        check(left < -1.0f && right > 1.0f, "and goes to both sides", wide);
        check(wide > top * 2.0f, "wider than it is high", wide / top);
    }
    {
        SplashFx fx; fx.init();
        WaterHit h = tyre(0.05f); h.kind = WaterHitKind::Foot; h.vel = Vec3(0, -4.0f, 2.5f); h.width = 0.12f;
        fx.update(1 / 60.0f, { h }, eye);
        float top = 0, far1 = 0;
        for (int i = 0; i < 120; ++i) {
            fx.update(1 / 60.0f, none, eye);
            for (const WaterParcel& p : fx.parcels()) { top = std::max(top, p.pos.y); far1 = std::max(far1, lengthXZ(p.pos)); }
        }
        check(top > 0.08f && top < 0.7f, "a shoe splashes to the shin, not the chest", top);
        check(far1 < 2.0f, "and within a stride", far1);
    }

    std::printf("\n-- budget --------------------------------------------------\n");
    {
        SplashFx fx; fx.init();
        std::vector<WaterHit> many(64, tyre(0.4f, 25.0f));
        size_t most = 0, said = 0;
        for (int i = 0; i < 240; ++i) {
            fx.update(1 / 60.0f, many, eye);
            most = std::max(most, fx.parcels().size()); said = std::max(said, fx.landings().size());
        }
        check(most <= (size_t)fx.settings.maxParcels, "never more parcels than the cap", (double)most);
        check(said <= (size_t)fx.settings.maxLandings, "nor landings", (double)said);
        const double off = fx.litresThrown() - fx.litresLanded() - fx.litresInAir();
        check(std::fabs(off) < fx.litresThrown() * 1e-3, "and the balance still holds", off);
        fx.clear();
        fx.update(1 / 60.0f, { tyre(1.0f) }, Vec3(500, 0, 0));
        check(fx.parcels().empty(), "nothing is thrown out of sight", (double)fx.parcels().size());
    }

    std::printf("\n-- heard ---------------------------------------------------\n");
    {
        AudioMix step; step.setEar(Vec3(0, 1.6f, 0));
        step.splash(Vec3(1, 0, 0), 0.05f, 4.0f); step.update(1 / 60.0f);
        AudioMix fall; fall.setEar(Vec3(0, 1.6f, 0));
        fall.splash(Vec3(1, 0, 0), 3.0f, 4.0f); fall.update(1 / 60.0f);
        check(step.bus(MixBus::Splash) > 0.02f, "a step in a puddle is heard", step.bus(MixBus::Splash));
        check(fall.bus(MixBus::Splash) > step.bus(MixBus::Splash) * 1.3f, "a fall is louder", fall.bus(MixBus::Splash));
        float at[2] = {};
        const float hz[2] = { 30.0f, 120.0f };
        for (int k = 0; k < 2; ++k) {
            AudioMix m; m.setEar(Vec3(0, 1.6f, 0));
            for (int i = 0; i < (int)hz[k]; ++i) {
                m.beginHiss(); m.hiss(Vec3(3, 0, 0), 12.0f / hz[k], 14.0f); m.endHiss(1 / hz[k]); m.update(1 / hz[k]);
            }
            at[k] = m.bus(MixBus::Splash);
            for (int i = 0; i < (int)(hz[k] * 1.5f); ++i) { m.beginHiss(); m.endHiss(1 / hz[k]); m.update(1 / hz[k]); }
            check(m.bus(MixBus::Splash) < 0.01f, "the hiss dies when the puddle ends", m.bus(MixBus::Splash));
        }
        check(at[0] > 0.1f, "a tyre in a puddle hisses", at[0]);
        check(std::fabs(at[0] - at[1]) < 0.02f, "as loud at 30 fps as at 120", at[0] - at[1]);
    }

    std::printf("\n%d failed\n", g_fail);
    return g_fail ? 1 : 0;
}
