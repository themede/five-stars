// =============================================================================
//  rain.cpp - does the rain wet the world, or just draw streaks?
//
//  The things that make rain read as rain and nobody can point at from a
//  screenshot are the ones measured here: drops hit the water surface and not
//  the sea bed, a storm soaks the sheet and then the hollows, puddles outlive
//  the shower, a roof cuts the curtain, and +11 C is rain rather than snow.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /Gy tests\rain.cpp
//       src\world\Weather.cpp src\world\Wind.cpp src\world\Water.cpp
//       /Fobuild\tobj\ /link /OPT:REF /OUT:build\rain.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include <vector>
#include "../src/world/Weather.h"
#include "../src/world/Water.h"

// Weather.cpp also contains render/debugDraw. This test never calls them,
// but they still pull Renderer symbols unless we provide stubs.
namespace pm {
void Renderer::drawParticles(const std::vector<ParticleVertex>&) {}
void Renderer::line(const Vec3&, const Vec3&, const Vec3&, float) {}
}

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-54s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-54s %.4f\n", what, got);
}

static float flatGround(void*, float, float) { return 0.0f; }

static float steppedLand(void*, float, float z) {
    return z > 12.0f ? -0.35f : 0.0f;
}

// Half the world is a puddle, half is only damp: x > 0 holds water.
static float halfWet(void*, float x, float) { return x > 0.0f ? 8.0f : 0.1f; }
static float dampOnly(void*, float, float) { return 0.1f; }

static void run(Weather& w, float seconds, float dt, const Vec3& cam, const Vec3& fwd) {
    int n = (int)(seconds / dt);
    for (int i = 0; i < n; ++i) w.update(dt, cam, fwd);
}

static int countKind(const std::vector<ParticleVertex>& v, float kind) {
    int n = 0;
    for (const ParticleVertex& p : v)
        if (std::fabs(p.kind - kind) < 0.1f) ++n;
    return n;
}

int main() {
    const float dt = 1.0f / 60.0f;
    const Vec3 cam(0.0f, 1.7f, 0.0f);
    const Vec3 fwd(0.0f, 0.0f, 1.0f);

    // ======================================================== landing plane ==
    std::printf("\n-- rain lands on water, not the sea bed --------------------\n");
    {
        Water sea;
        sea.init(0x5EA1u);
        Shore s;
        s.distance = 26.0f;
        sea.setShore(s);

        const float landY = Water::precipitationHeight(&sea, 0.0f, 0.0f);
        const float bedLand = Water::groundHeight(&sea, 0.0f, 0.0f);
        check(std::fabs(landY - 0.0f) < 0.01f, "dry land landing is the ground", landY);
        check(std::fabs(bedLand - 0.0f) < 0.01f, "dry land bed is the ground", bedLand);

        const float x = 0.0f, z = 90.0f;
        const float bed = Water::groundHeight(&sea, x, z);
        const float hit = Water::precipitationHeight(&sea, x, z);
        check(bed < -4.0f, "far out the bed is metres down", bed);
        check(std::fabs(hit - sea.level()) < 0.01f, "rain hits still water, not the bed", hit);
        check(hit > bed + 3.0f, "splash plane is well above the floor", hit - bed);
    }

    // ======================================================== rain, not snow =
    std::printf("\n-- a warm rain stays rain ----------------------------------\n");
    {
        Weather w;
        w.init(0x5A1001u, WeatherKind::Rain);
        w.setAutoCycle(false);
        w.setGroundHeightFn(&flatGround, nullptr);
        run(w, 0.6f, dt, cam, fwd);

        check(w.kind() == WeatherKind::Rain, "preset is Rain", (double)w.kind());
        check(w.temperature() > 8.0f, "rain preset is above freezing", w.temperature());
        check(w.current().rain > 0.4f, "rain intensity is up", w.current().rain);
        check(w.current().snow < 0.05f, "no snow fraction at +11 C", w.current().snow);
        check(w.rainRate() > 8.0f && w.rainRate() < 22.0f, "steady rain is ~13 mm/h", w.rainRate());
        check(w.particleCount() > 1500, "the volume is a curtain, not a drizzle",
              (double)w.particleCount());

        std::vector<ParticleVertex> verts;
        w.buildParticleVerts(verts, cam);
        const int rainN = countKind(verts, 0.0f);
        const int snowN = countKind(verts, 1.0f);
        check(rainN > 400, "rain streaks are being drawn", (double)rainN);
        check(snowN == 0, "no snow flakes mixed in", (double)snowN);
    }

    // ======================================================== soak and puddle
    std::printf("\n-- the sheet soaks, then the hollows fill ------------------\n");
    {
        Weather w;
        w.init(0x5A1002u, WeatherKind::Clear);
        w.setAutoCycle(false);
        w.setGroundHeightFn(&flatGround, nullptr);
        w.settings.accumulationSpeed = 80.0f;       // hours in a few seconds
        w.setKind(WeatherKind::Rain, 0.05f);
        run(w, 6.0f, dt, cam, fwd);

        check(w.wetness() > 0.70f, "a few accelerated minutes soak the street", w.wetness());
        check(w.waterFilm() > 0.30f, "standing water is more than a smear", w.waterFilm());
        check(w.puddleDepth() > 0.15f, "hollows held water the sheet shed", w.puddleDepth());
        check(w.traction() < 0.90f, "wet ground costs grip", w.traction());
    }
    {
        Weather w;
        w.init(0x5A1003u, WeatherKind::Storm);
        w.setAutoCycle(false);
        w.setGroundHeightFn(&flatGround, nullptr);
        run(w, dt, dt, cam, fwd);                   // publish the forced pack
        check(w.puddleDepth() > 0.8f, "a storm starts with standing puddles", w.puddleDepth());
        check(w.wetness() > 0.75f, "forced storm is already wet", w.wetness());
        check(w.rainRate() > 25.0f, "storm rain is a downpour", w.rainRate());

        w.settings.accumulationSpeed = 40.0f;
        w.setKind(WeatherKind::Clear, 0.05f);
        run(w, 0.4f, dt, cam, fwd);                 // finish the blend
        const float puddle0 = w.puddleDepth();
        const float film0 = w.waterFilm() - w.puddleDepth();
        run(w, 8.0f, dt, cam, fwd);
        check(w.puddleDepth() < puddle0 || puddle0 < 0.05f,
              "puddles dry once the rain has stopped", w.puddleDepth());
        // Hollows keep water after the sheet has gone.
        if (film0 > 0.05f && puddle0 > 0.2f) {
            const float filmNow = w.waterFilm() - w.puddleDepth();
            check(w.puddleDepth() + 0.02f >= filmNow,
                  "puddles outlast the pavement film", w.puddleDepth() - filmNow);
        }
    }

    // ======================================================== splashes =======
    std::printf("\n-- drops splash where they land ----------------------------\n");
    {
        Weather w;
        w.init(0x5A1004u, WeatherKind::Rain);
        w.setAutoCycle(false);
        w.setGroundHeightFn(&flatGround, nullptr);
        run(w, 2.5f, dt, cam, fwd);

        std::vector<ParticleVertex> verts;
        w.buildParticleVerts(verts, cam);
        const int splashN = countKind(verts, 8.0f);
        check(splashN > 100, "rain on open ground lands everywhere", (double)splashN);
        check(splashN <= w.settings.maxSplash, "landings are capped", (double)splashN);

        float minY = 1.0e9f, maxY = -1.0e9f;
        int used = 0;
        for (const ParticleVertex& p : verts) {
            if (std::fabs(p.kind - 8.0f) > 0.1f) continue;
            minY = std::min(minY, p.pos.y);
            maxY = std::max(maxY, p.pos.y);
            ++used;
        }
        if (used > 0) {
            check(minY > -0.05f && maxY < 0.20f, "landings sit on the ground plane",
                  (double)((minY + maxY) * 0.5));
        }
    }
    {
        Weather w;
        // Rings belong to standing water and to nothing else.
        w.init(0x5A1010u, WeatherKind::Storm);
        w.setAutoCycle(false);
        w.setGroundHeightFn(&flatGround, nullptr);
        w.setWaterDepthFn(&halfWet, nullptr);
        run(w, 2.0f, dt, cam, fwd);
        std::vector<ParticleVertex> verts;
        w.buildParticleVerts(verts, cam);
        int ringsWet = 0, ringsDamp = 0;
        for (const ParticleVertex& p : verts)
            if (std::fabs(p.kind - 4.0f) < 0.1f) { if (p.pos.x > 0.0f) ++ringsWet; else ++ringsDamp; }
        check(ringsWet > 20, "a puddle in rain is full of rings", (double)ringsWet);
        check(ringsDamp == 0, "damp stone has none", (double)ringsDamp);
        float fattest = 0.0f;
        for (const ParticleVertex& p : verts)
            if (p.kind < 0.5f) fattest = std::max(fattest, p.size);
        check(fattest <= 0.0031f, "no drop is drawn wider than a drop", fattest);
    }
    {
        // On a crate: a mist, never a ring. On a cone: nothing hangs in the air.
        Weather w;
        w.init(0x5A1011u, WeatherKind::Storm);
        w.setAutoCycle(false);
        w.setGroundHeightFn(&flatGround, nullptr);
        w.setWaterDepthFn(&dampOnly, nullptr);
        Shelter box[2] = { { Vec3(-1, 0, 2), Vec3(1, 1, 4) }, { Vec3(2.0f, 0, 2.0f), Vec3(2.36f, 0.7f, 2.36f) } };
        w.setLooseShelters(box, 2);
        run(w, 2.0f, dt, cam, fwd);
        std::vector<ParticleVertex> verts;
        int crate = 0, cone = 0, rings = 0;
        // Over two seconds: two square metres of lid can be empty at any instant.
        for (int i = 0; i < 120; ++i) {
            w.update(dt, cam, fwd);
            w.buildParticleVerts(verts, cam);
            for (const ParticleVertex& p : verts) {
                if (std::fabs(p.kind - 4.0f) < 0.1f) ++rings;
                if (std::fabs(p.kind - 8.0f) > 0.1f || p.pos.y < 0.3f) continue;
                if (p.pos.y > 0.9f) crate += p.vel.y > 2.5f && p.vel.y < 3.5f; else ++cone;
            }
        }
        check(crate > 0, "a crate's lid throws a mist", (double)crate);
        check(cone == 0, "nothing lands on the air round a cone", (double)cone);
        check(rings == 0, "and there is no ring on either", (double)rings);
    }
    {
        // An awning: it drips from its lip in the rain and for a while after.
        Weather w;
        w.init(0x5A1012u, WeatherKind::Storm);
        w.setAutoCycle(false);
        w.setGroundHeightFn(&flatGround, nullptr);
        w.addShelter(Vec3(-3, 2.5f, 3), Vec3(3, 2.7f, 5));
        check(w.dripEdges() == 4, "an awning has four lips", (double)w.dripEdges());
        run(w, 25.0f, dt, cam, fwd);
        w.setKind(WeatherKind::Overcast, 0.5f);
        int late = 0, never = 0;
        for (int i = 0; i < 20 * 60; ++i) { w.update(dt, cam, fwd); if (i > 300) late += w.dripCount(); }
        check(late > 0, "it still drips after the rain", (double)late);
        Weather dry;
        dry.init(0x5A1013u, WeatherKind::Clear);
        dry.setAutoCycle(false);
        dry.setGroundHeightFn(&flatGround, nullptr);
        dry.addShelter(Vec3(-3, 2.5f, 3), Vec3(3, 2.7f, 5));
        for (int i = 0; i < 600; ++i) { dry.update(dt, cam, fwd); never += dry.dripCount(); }
        check(never == 0, "on a dry day it never does", (double)never);
        std::vector<ParticleVertex> v;
        dry.buildParticleVerts(v, cam);
        check(countKind(v, 11.0f) == 0, "and there is no far rain", (double)countKind(v, 11.0f));
    }
    {
        Weather w;
        w.init(0x5A1005u, WeatherKind::Rain);
        w.setAutoCycle(false);
        w.setGroundHeightFn(&flatGround, nullptr);
        w.setLandingHeightFn(&steppedLand, nullptr);

        const Vec3 overWater(0.0f, 1.7f, 24.0f);
        run(w, 2.5f, dt, overWater, fwd);

        std::vector<ParticleVertex> verts;
        w.buildParticleVerts(verts, overWater);
        int onWater = 0, onBed = 0, onLand = 0;
        for (const ParticleVertex& p : verts) {
            if (std::fabs(p.kind - 8.0f) > 0.1f) continue;
            if (p.pos.z > 12.0f && p.pos.y < -0.15f && p.pos.y > -0.55f) ++onWater;
            else if (p.pos.z > 12.0f && p.pos.y < -1.0f) ++onBed;
            else if (p.pos.z <= 12.0f && p.pos.y > -0.05f) ++onLand;
        }
        check(onWater > 0, "over the basin, drops land on the water", (double)onWater);
        check(onBed == 0, "none on a sea bed metres below", (double)onBed);
        (void)onLand;
    }

    // ======================================================== roofs ==========
    std::printf("\n-- a roof cuts the rain ------------------------------------\n");
    {
        Weather w;
        w.init(0x5A1006u, WeatherKind::Rain);
        w.setAutoCycle(false);
        w.setGroundHeightFn(&flatGround, nullptr);
        w.addShelter(Vec3(-4.0f, 0.0f, -4.0f), Vec3(4.0f, 3.2f, 4.0f));

        const Vec3 under(0.0f, 1.6f, 0.0f);
        run(w, 1.2f, dt, under, fwd);
        check(w.out().rainLoudness < 0.70f, "under a roof the rain is muffled",
              w.out().rainLoudness);

        std::vector<ParticleVertex> verts;
        w.buildParticleVerts(verts, under);
        int inside = 0, rainN = 0;
        for (const ParticleVertex& p : verts) {
            if (std::fabs(p.kind - 0.0f) > 0.1f) continue;
            ++rainN;
            if (p.pos.x >= -4.0f && p.pos.x <= 4.0f &&
                p.pos.z >= -4.0f && p.pos.z <= 4.0f &&
                p.pos.y < 3.2f)
                ++inside;
        }
        check(rainN > 200, "rain still falls around the building", (double)rainN);
        check(inside < rainN / 8, "almost none of it is under the roof",
              (double)inside);
    }

    // ======================================================== storm vs rain ==
    std::printf("\n-- a storm is denser, a clear sky is dry -------------------\n");
    {
        Weather rain, storm, clear;
        rain.init(0x5A1007u, WeatherKind::Rain);
        storm.init(0x5A1007u, WeatherKind::Storm);
        clear.init(0x5A1007u, WeatherKind::Clear);
        rain.setAutoCycle(false);
        storm.setAutoCycle(false);
        clear.setAutoCycle(false);
        run(rain, 0.5f, dt, cam, fwd);
        run(storm, 0.5f, dt, cam, fwd);
        run(clear, 0.5f, dt, cam, fwd);

        check(storm.particleCount() > rain.particleCount(),
              "storm has more falling drops than rain",
              (double)storm.particleCount());
        check(clear.current().rain < 0.01f, "clear sky is not raining",
              clear.current().rain);
        check(clear.puddleDepth() < 0.05f, "clear starts without puddles",
              clear.puddleDepth());
        check(storm.out().fogEnd < rain.out().fogEnd,
              "storm rain eats more visibility than rain",
              storm.out().fogEnd);
    }

    // ======================================================== landing fallback
    std::printf("\n-- landing falls back to the ground hook -------------------\n");
    {
        Weather w;
        w.init(0x5A1008u, WeatherKind::Rain);
        w.setAutoCycle(false);
        w.setGroundHeightFn(&steppedLand, nullptr);
        const Vec3 over(0.0f, 1.7f, 24.0f);
        run(w, 2.0f, dt, over, fwd);

        std::vector<ParticleVertex> verts;
        w.buildParticleVerts(verts, over);
        int onWater = 0;
        for (const ParticleVertex& p : verts) {
            if (std::fabs(p.kind - 8.0f) > 0.1f) continue;
            if (p.pos.z > 12.0f && p.pos.y < -0.15f && p.pos.y > -0.55f) ++onWater;
        }
        check(onWater > 0, "without a landing fn, ground fn is the splash plane",
              (double)onWater);
    }

    std::printf("\n%d failed\n", g_fail);
    return g_fail ? 1 : 0;
}
