// =============================================================================
//  water_swim.cpp - does the sea behave like a sea, and can a body get into it,
//  swim, dive and come back out?
//
//  The parts that are easy to look at and impossible to judge by eye are the
//  ones measured here: whether the wave spectrum matches the wind that built it,
//  whether the shallows really do shoal, refract and break, whether a floating
//  body settles where Archimedes says it should, and whether the whole
//  wade -> swim -> dive -> surface -> stand up cycle survives being run at a
//  different frame rate.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\water_swim.cpp src\world\Water.cpp
//       src\game\Swimmer.cpp src\game\Character.cpp src\anim\Swim.cpp
//       src\anim\Skeleton.cpp /Fobuild\tobj\ /Fe:build\water_swim.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/world/Water.h"
#include "../src/game/Swimmer.h"
#include "../src/anim/Swim.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-52s %.4f\n", what, got);
}
static bool finite3(const Vec3& v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

// The sea the game builds: shore across +Z at 26 m, and a beach that drops away
// from it. Everything below is measured against this one basin.
static Shore gameShore() {
    Shore s;
    s.normal = Vec3(0, 0, 1);
    s.distance = 26.0f;
    return s;
}

int main() {
    // ======================================================== the spectrum ====
    std::printf("[the sea state is the wind's, not a slider]\n");
    {
        Water w;
        w.settings.windSpeed = 6.0f;
        w.init(0x5EA1u);
        // Pierson-Moskowitz, fully developed: Hs = 0.21 U^2 / g.
        const float want = 0.21f * 36.0f / 9.81f;
        check(std::fabs(w.significantHeight() - want) < 0.05f * want,
              "significant height matches the 6 m/s wind, m", w.significantHeight());

        Water calm, gale;
        calm.settings.windSpeed = 3.0f;  calm.init(0x5EA2u);
        gale.settings.windSpeed = 14.0f; gale.init(0x5EA3u);
        check(gale.significantHeight() > calm.significantHeight() * 4.0f,
              "a gale builds a far bigger sea than a breeze, m", gale.significantHeight());
        // More wind is also LONGER waves, not just taller ones.
        const float lCalm = TWO_PI / calm.waves()[0].k;
        const float lGale = TWO_PI / gale.waves()[0].k;
        check(lGale > lCalm * 3.0f, "and a much longer one, m", lGale);

        float sumSteep = 0.0f;
        for (int i = 0; i < w.waveCount(); ++i)
            sumSteep += w.waves()[i].steep * w.waves()[i].k * w.waves()[i].amp;
        check(sumSteep <= 1.0f, "the chop never folds the surface over itself", sumSteep);
    }

    // ============================================================ the basin ===
    std::printf("\n[the beach]\n");
    Water sea;
    sea.settings.windSpeed = 6.0f;
    sea.init(0x5EA0FFu);
    sea.setShore(gameShore());
    {
        check(sea.bedHeight(0.0f, 0.0f) == 0.0f, "the land is flat at the origin, m",
              sea.bedHeight(0.0f, 0.0f));
        check(std::fabs(sea.bedHeight(0.0f, 26.0f)) < 1e-4f,
              "and the bed meets it exactly at the shore line, m", sea.bedHeight(0.0f, 26.0f));

        float prev = 0.0f;
        bool monotone = true;
        for (float z = 26.0f; z < 120.0f; z += 2.0f) {
            const float y = sea.bedHeight(0.0f, z);
            if (y > prev + 1e-3f) monotone = false;
            prev = y;
        }
        check(monotone, "and it only ever gets deeper going out, m", prev);
        check(sea.stillDepth(0.0f, 200.0f) > 10.0f, "deep water is deep, m",
              sea.stillDepth(0.0f, 200.0f));

        // The whole point of the beach: you can walk out to chest deep.
        float wadeTo = 0.0f;
        for (float z = 26.0f; z < 80.0f; z += 0.1f)
            if (sea.stillDepth(0.0f, z) < 1.42f) wadeTo = z - 26.0f;
        check(wadeTo > 4.0f && wadeTo < 20.0f, "and wade several metres before swimming, m",
              wadeTo);
    }

    // ==================================================== the wave surface ====
    std::printf("\n[the surface answers for the column you ask about]\n");
    {
        // One wave, so the answer can be worked out by hand: take a point on the
        // parametric surface, displace it, and ask the engine how high the water
        // is over where it LANDED. That inversion is what a floating body needs.
        Water one;
        one.settings.waveCount = 1;
        one.settings.windSpeed = 8.0f;
        one.init(0xAAAAu);
        // A hundred metre wave is not in deep water over a thirteen metre bed,
        // so this check gets an ocean trench: here the deep water form IS the
        // answer, and any difference is the inversion's own error.
        Shore deep = gameShore();
        deep.maxDepth = 600.0f;
        deep.slopeLen = 12.0f;
        one.setShore(deep);

        const GerstnerWave& w = one.waves()[0];
        float worst = 0.0f;
        for (int i = 0; i < 8; ++i) {
            const float px = -20.0f + 6.0f * (float)i, pz = 160.0f;   // deep water
            const float theta = w.k * (w.dirX * px + w.dirZ * pz) + w.phase;
            const float q = w.steep * w.amp * std::cos(theta);
            const float qx = px + w.dirX * q, qz = pz + w.dirZ * q;
            const float want = one.level() + w.amp * std::sin(theta);
            worst = std::max(worst, std::fabs(one.heightAt(qx, qz) - want));
        }
        check(worst < 0.01f, "the Gerstner inversion lands within a centimetre, m", worst);

        const WaterSample s = one.sample(0.0f, 160.0f);
        check(std::fabs(length(s.normal) - 1.0f) < 1e-3f, "the normal is a unit vector",
              length(s.normal));
        check(finite3(s.velocity) && length(s.velocity) < 8.0f,
              "and the orbital velocity is a sane number, m/s", length(s.velocity));
    }

    std::printf("\n[shallow water does what shallow water does]\n");
    {
        // Sweep a wave period and take the extremes, offshore and in the shallows.
        auto swing = [&](float z) {
            float lo = 1e9f, hi = -1e9f, foam = 0.0f;
            Water t;
            t.settings.windSpeed = 6.0f;
            t.init(0x5EA0FFu);
            t.setShore(gameShore());
            for (int i = 0; i < 400; ++i) {
                t.update(1.0f / 40.0f, Vec3(0, 2, 0));
                const WaterSample s = t.sample(0.0f, z);
                lo = std::min(lo, s.height); hi = std::max(hi, s.height);
                foam = std::max(foam, s.foam);
            }
            return Vec3(hi - lo, foam, t.stillDepth(0.0f, z));
        };
        const Vec3 deep = swing(220.0f);
        const Vec3 shallow = swing(34.0f);

        check(shallow.z < 3.0f && deep.z > 9.0f, "the two test columns are deep and shallow, m",
              shallow.z);
        // Breaking: a wave cannot be taller than about 0.78 of the water it is in.
        check(shallow.x <= 0.78f * shallow.z + 0.35f,
              "a shallow wave is limited by the depth it is in, m", shallow.x);
        check(shallow.y > 0.3f, "and it foams on the way in", shallow.y);
        check(deep.y < shallow.y, "far more than deep water does", deep.y);
    }

    // ========================================================== floating =====
    std::printf("\n[a body floats where Archimedes puts it]\n");
    Character hero;
    hero.init(Vec3(0.0f, 0.0f, 0.0f), 0.0f);
    Swimmer swim;
    swim.init(&sea);
    {
        // Drop the body in deep water and leave it alone.
        hero.init(Vec3(0.0f, 0.0f, 120.0f), 0.0f);
        SwimInput in;
        const float dt = 1.0f / 120.0f;
        for (int i = 0; i < 1200; ++i) {
            sea.update(dt, Vec3(0, 2, 120));
            swim.update(dt, hero, in);
            hero.update(Vec3(), 1, dt);
        }
        const SwimState& s = swim.state();
        check(s.phase == SwimPhase::Surface, "it ends up at the surface, not the bottom",
              (double)(int)s.phase);
        check(s.depth < 0.0f, "with the head clear of the water, m", -s.depth);
        check(std::fabs(s.centre.y - s.surfaceY) < 1.2f, "riding the surface, not the bed, m",
              s.centre.y - s.surfaceY);

        // Archimedes, on a body that is not swimming: a passive one, with the
        // water engine's own buoyancy. A person is 985 kg/m^3 against sea water
        // at 1025, so 96% of them ends up under - which is exactly why floating
        // means "face just clear of the water" and nothing more.
        const float mass = 78.0f, vol = 78.0f / 985.0f, half = 0.86f;
        Vec3 p(0.0f, 4.0f, 120.0f), v;
        for (int i = 0; i < 4000; ++i) {
            const Vec3 a = sea.buoyancyAccel(p, v, mass, vol, half, 0.55f);
            v += a * (1.0f / 200.0f);
            p += v * (1.0f / 200.0f);
        }
        const float frac = sea.submergedFraction(p, half);
        const float wantFrac = 985.0f / sea.settings.density;
        check(std::fabs(frac - wantFrac) < 0.05f,
              "a passive body settles at the density ratio", frac);
        check(std::fabs(v.y) < 0.6f, "and stays there, bobbing with the swell, m/s", v.y);
    }

    // ============================================== wade, swim, dive, out ====
    std::printf("\n[into the water and back out]\n");
    {
        Water w;
        w.settings.windSpeed = 5.0f;
        w.init(0x5EA0FFu);
        w.setShore(gameShore());

        Character body;
        body.init(Vec3(0.0f, 0.0f, 18.0f), 0.0f);      // on the sand, facing the sea
        Swimmer sw;
        sw.init(&w);

        const float dt = 1.0f / 120.0f;
        const Vec3 out(0, 0, 1);
        SwimInput in;

        bool sawWading = false, sawSwimming = false;
        for (int i = 0; i < 2400; ++i) {                // 20 s walking out
            in.moveDir = out;
            w.update(dt, body.state().pos);
            sw.update(dt, body, in);
            body.update(out, 1, dt);
            if (sw.phase() == SwimPhase::Wading) sawWading = true;
            if (sw.swimming()) sawSwimming = true;
        }
        check(sawWading, "the body wades in before it swims", sawWading ? 1.0 : 0.0);
        check(sawSwimming, "and then its feet leave the bottom", sawSwimming ? 1.0 : 0.0);
        check(body.wet() > 0.90f, "and the soles are soaked", body.wet());
        check(sw.state().centre.y > w.level() - 1.0f, "swimming at the surface, m",
              sw.state().centre.y);
        check(body.floating(), "the controller has handed the height over",
              body.floating() ? 1.0 : 0.0);

        // ---- dive ----
        const float surfaceY = sw.state().centre.y;
        in.dive = true;
        for (int i = 0; i < 600; ++i) {                 // 5 s going down
            w.update(dt, body.state().pos);
            sw.update(dt, body, in);
            body.update(out, 1, dt);
        }
        check(sw.state().underwater, "holding dive puts the head under",
              sw.state().underwater ? 1.0 : 0.0);
        check(sw.state().centre.y < surfaceY - 0.6f, "and the body well below where it was, m",
              surfaceY - sw.state().centre.y);
        check(sw.breath() < 0.9f, "air is being spent down there", sw.breath());
        const float deepest = sw.state().centre.y;

        // ---- up again ----
        in.dive = false;
        in.ascend = true;
        for (int i = 0; i < 900; ++i) {
            w.update(dt, body.state().pos);
            sw.update(dt, body, in);
            body.update(out, 1, dt);
        }
        check(!sw.state().underwater, "a kick brings the head back up",
              sw.state().underwater ? 1.0 : 0.0);
        check(sw.state().centre.y > deepest + 0.5f, "from the depth it had reached, m",
              sw.state().centre.y - deepest);
        check(sw.breath() > 0.9f, "and the breath comes back", sw.breath());

        // ---- out of the water ----
        in.ascend = false;
        const Vec3 land(0, 0, -1);
        bool stoodUp = false;
        float exitProne = 0.0f, exitSpeed = 0.0f;
        for (int i = 0; i < 4800; ++i) {                // 40 s swimming home
            in.moveDir = land;
            w.update(dt, body.state().pos);
            sw.update(dt, body, in);
            body.update(land, 1, dt);
            Swimmer::Exit left;
            if (sw.consumeStoodUp(&left)) {
                stoodUp = true;
                exitProne = left.prone;
                exitSpeed = left.speed;
            }
        }
        check(sw.phase() == SwimPhase::Dry, "it walks back out onto dry sand",
              (double)(int)sw.phase());
        check(!body.floating() && std::fabs(body.state().pos.y) < 0.01f,
              "standing on the ground again, m", body.state().pos.y);
        check(stoodUp, "standing up out of a swim is an event", stoodUp ? 1.0 : 0.0);
        check(exitProne > 0.15f || exitSpeed > 0.20f,
              "and the body still had a swim left in it",
              exitProne + exitSpeed);
    }

    // =============================================================== air =====
    std::printf("\n[running out of air]\n");
    {
        Water w;
        w.init(0x5EA0FFu);
        w.setShore(gameShore());
        Character body;
        body.init(Vec3(0.0f, 0.0f, 90.0f), 0.0f);
        Swimmer sw;
        sw.cfg.breathHold = 6.0f;                      // a short fuse, for the test
        sw.init(&w);

        // The dive key is held down for the whole test and never released: the
        // body has to take itself up anyway, breathe, and only then go back
        // down - which is the cycle a real breath hold dive is.
        const float dt = 1.0f / 120.0f;
        SwimInput in;
        in.dive = true;
        float lowest = 1.0f, recovered = 0.0f;
        bool panicked = false, surfaced = false;
        for (int i = 0; i < 3000; ++i) {               // 25 s holding the dive down
            w.update(dt, body.state().pos);
            sw.update(dt, body, in);
            body.update(Vec3(), 1, dt);
            lowest = std::min(lowest, sw.breath());
            if (sw.state().panicking) panicked = true;
            if (panicked && !sw.state().underwater) surfaced = true;
            if (surfaced) recovered = std::max(recovered, sw.breath());
        }
        check(lowest < 0.2f, "the air really does run out", lowest);
        check(panicked, "and the body stops obeying the dive key", panicked ? 1.0 : 0.0);
        check(surfaced, "it surfaces on its own", surfaced ? 1.0 : 0.0);
        check(recovered > 0.30f, "and gets its breath back up there", recovered);
    }

    // ================================================== frame rate honesty ===
    std::printf("\n[the same swim at 30 and 120 fps]\n");
    {
        auto run = [](float dt) {
            Water w;
            w.settings.windSpeed = 5.0f;
            w.init(0x5EA0FFu);
            w.setShore(gameShore());
            Character body;
            body.init(Vec3(0.0f, 0.0f, 20.0f), 0.0f);
            Swimmer sw;
            sw.init(&w);
            SwimInput in;
            in.moveDir = Vec3(0, 0, 1);
            for (int i = 0; i < (int)(18.0f / dt); ++i) {
                w.update(dt, body.state().pos);
                sw.update(dt, body, in);
                body.update(in.moveDir, 1, dt);
            }
            return body.state().pos;
        };
        const Vec3 fast = run(1.0f / 120.0f);
        const Vec3 slow = run(1.0f / 30.0f);
        check(finite3(fast) && finite3(slow), "both runs stay finite", fast.z);
        check(std::fabs(fast.z - slow.z) < 0.9f, "and end up in the same place, m",
              std::fabs(fast.z - slow.z));
    }

    // ============================================================= the pose ==
    std::printf("\n[the swimming pose]\n");
    {
        HumanRig rig;
        rig.build();
        Pose pose;
        pose.init(rig.skel);
        SwimPose sp;
        sp.init(&rig);

        SwimState s;
        s.phase = SwimPhase::Surface;
        s.centre = Vec3(0.0f, -0.3f, 100.0f);
        s.centreHeight = 0.95f;
        s.yaw = 0.0f;
        s.prone = 1.0f;
        s.effort = 0.8f;
        s.speed = 1.4f;

        const float dt = 1.0f / 120.0f;
        for (int i = 0; i < 200; ++i) { s.stroke = wrap01(s.stroke + dt * 0.5f);
                                        sp.update(s, dt, pose); }

        const Vec3 head = pose.worldPos[rig.head];
        const Vec3 pelvis = pose.worldPos[rig.pelvis];
        const Vec3 foot = pose.worldPos[rig.foot[0]];
        check(finite3(head) && finite3(foot), "no NaNs anywhere in it", head.y);
        // Prone: the body lies along its heading, head forward, feet behind.
        check(head.z > pelvis.z + 0.2f, "prone, the head leads the hips, m", head.z - pelvis.z);
        check(foot.z < pelvis.z - 0.2f, "and the feet trail them, m", pelvis.z - foot.z);
        check(std::fabs(head.y - foot.y) < 0.6f, "the body is horizontal, m",
              std::fabs(head.y - foot.y));
        check(std::fabs(head.y - s.centre.y) < 0.55f, "at about the centre's height, m",
              std::fabs(head.y - s.centre.y));

        // The arms actually go round: sample the hand over a full cycle.
        float lo = 1e9f, hi = -1e9f;
        for (int i = 0; i <= 60; ++i) {
            s.stroke = (float)i / 60.0f;
            sp.update(s, dt, pose);
            const Vec3 h = pose.worldPos[rig.hand[1]];
            lo = std::min(lo, h.z); hi = std::max(hi, h.z);
        }
        check(hi - lo > 0.9f, "the stroke sweeps the hand past the body, m", hi - lo);

        // Treading water: the same solver, upright, head clear of the surface.
        s.prone = 0.0f;
        s.speed = 0.0f;
        for (int i = 0; i < 200; ++i) sp.update(s, dt, pose);
        const Vec3 headUp = pose.worldPos[rig.head];
        const Vec3 footUp = pose.worldPos[rig.foot[0]];
        check(headUp.y > footUp.y + 1.0f, "treading water, the body stands up, m",
              headUp.y - footUp.y);
        check(headUp.y > s.centre.y + 0.4f, "with the head above the centre of volume, m",
              headUp.y - s.centre.y);
    }

    // ======================================================== the leftover ====
    // Orbital motion averages to zero. Without Stokes a swell only rocks a
    // body; with it the body goes somewhere, and in the surf the same flux
    // has to come back as an undertow.
    std::printf("\n[the swell actually takes you somewhere]\n");
    {
        auto make = [](float wind) {
            Water w;
            w.settings.windSpeed = wind;
            w.settings.currentSpeed = 0.0f;
            w.init(0x51CEu);
            Shore deep = gameShore();
            deep.maxDepth = 600.0f;
            deep.slopeLen = 12.0f;
            w.setShore(deep);
            return w;
        };

        Water breeze = make(4.0f);
        Water gale = make(12.0f);
        const Vec3 tB = breeze.transport(0.0f, 180.0f);
        const Vec3 tG = gale.transport(0.0f, 180.0f);
        check(lengthXZ(tB) > 0.008f, "a breeze has a leftover drift, m/s", lengthXZ(tB));
        check(lengthXZ(tG) > lengthXZ(tB) * 2.0f, "a gale carries you much further, m/s",
              lengthXZ(tG));
        check(std::fabs(tB.y) < 1e-6f && std::fabs(tG.y) < 1e-6f,
              "the leftover is horizontal", tG.y);

        Vec3 waveDir;
        for (int i = 0; i < gale.waveCount(); ++i) {
            waveDir.x += gale.waves()[i].dirX * gale.waves()[i].amp;
            waveDir.z += gale.waves()[i].dirZ * gale.waves()[i].amp;
        }
        waveDir = normalizeSafe(waveDir, Vec3(0, 0, 1));
        check(dot(normalizeSafe(tG, waveDir), waveDir) > 0.70f,
              "and it points the way the waves are going",
              dot(normalizeSafe(tG, waveDir), waveDir));

        check(length(breeze.transport(0.0f, 0.0f)) < 1e-6f,
              "there is no drift on dry sand, m/s",
              length(breeze.transport(0.0f, 0.0f)));
    }

    std::printf("\n[the surf sends the flux back]\n");
    {
        Water w;
        w.settings.windSpeed = 8.0f;
        w.settings.currentSpeed = 0.0f;
        w.init(0x51CFu);
        w.setShore(gameShore());
        const Vec3 N = w.shore().normal;
        const float deepN = dot(w.transport(0.0f, 200.0f), N);
        const float surfN = dot(w.transport(0.0f, 32.0f), N);
        check(std::fabs(deepN) > 0.008f, "deep water still has a leftover, m/s", deepN);
        check(std::fabs(surfN) < std::fabs(deepN) * 0.70f || surfN * deepN < 0.0f,
              "the surf has cancelled or reversed the shore-normal leftover, m/s",
              surfN);
    }

    std::printf("\n[a passive float goes with the leftover]\n");
    {
        Water w;
        w.settings.windSpeed = 9.0f;
        w.settings.currentSpeed = 0.0f;
        w.init(0x51D0u);
        Shore deep = gameShore();
        deep.maxDepth = 600.0f;
        deep.slopeLen = 12.0f;
        w.setShore(deep);

        const float mass = 78.0f, vol = 78.0f / 985.0f, half = 0.86f;
        Vec3 p(0.0f, 0.0f, 180.0f), v;
        const Vec3 start = p;
        const float dt = 1.0f / 120.0f;
        for (int i = 0; i < 3600; ++i) {
            w.update(dt, p);
            const Vec3 a = w.buoyancyAccel(p, v, mass, vol, half, 0.55f);
            v += a * dt;
            p += v * dt;
        }
        const float drift = lengthXZ(p - start);
        check(drift > 0.35f, "thirty seconds of swell moves a body, m", drift);
        const Vec3 t = w.transport(start.x, start.z);
        check(dot(p - start, t) > 0.0f, "the way the leftover said it would",
              dot(p - start, t));
    }

    // A hop over deep water is air, not a swim. The basin under the body
    // is not the body being in it. Hitting the surface inherits the fall.
    std::printf("\n[air over water is not a swim]\n");
    {
        Water w;
        w.settings.windSpeed = 4.0f;
        w.init(0x5EA0FFu);
        w.setShore(gameShore());

        Character body;
        body.init(Vec3(0.0f, 0.0f, 120.0f), 0.0f);
        Swimmer sw;
        sw.init(&w);
        SwimInput in;
        const float dt = 1.0f / 120.0f;
        w.update(dt, body.state().pos);

        body.setFloating(true, 2.40f);
        body.setLiftVel(-4.20f);
        body.update(Vec3(), 1, dt);
        sw.update(dt, body, in);
        check(!sw.swimming(), "two metres up, still dry", sw.swimming() ? 1.0 : 0.0);
        check(std::fabs(body.state().pos.y - 2.40f) < 0.05f,
              "and the hop still owns the height, m", body.state().pos.y);

        const float surface = w.heightAt(0.0f, 120.0f);
        body.setFloating(true, surface - 0.04f);
        body.setLiftVel(-4.20f);
        body.update(Vec3(), 1, dt);
        sw.update(dt, body, in);
        check(sw.swimming(), "feet on the surface, now a swim",
              sw.swimming() ? 1.0 : 0.0);

        const float y0 = sw.state().centre.y;
        for (int i = 0; i < 24; ++i) {
            w.update(dt, body.state().pos);
            sw.update(dt, body, in);
            body.update(Vec3(), 1, dt);
        }
        check(sw.state().centre.y < y0 - 0.18f,
              "the entry speed carried it under, m", y0 - sw.state().centre.y);
    }

    // A crate at or above the surface is dry ground. The column of water
    // under it is the basin, not the body being in it.
    std::printf("\n[a crate lid in the drink is a raft]\n");
    {
        Water w;
        w.settings.windSpeed = 4.0f;
        w.init(0x5EA0FFu);
        w.setShore(gameShore());

        Character body;
        body.init(Vec3(0.0f, 0.80f, 80.0f), 0.0f);
        body.setGroundHeight(0.80f);
        Swimmer sw;
        sw.init(&w);
        SwimInput in;
        const float dt = 1.0f / 120.0f;
        w.update(dt, body.state().pos);
        sw.update(dt, body, in);
        check(!sw.swimming(), "standing on a lid above the water is dry",
              sw.swimming() ? 1.0 : 0.0);
        check(sw.phase() == SwimPhase::Dry, "Dry, not wading the column",
              (double)(int)sw.phase());
        check(std::fabs(body.groundHeight() - 0.80f) < 0.02f,
              "the floor stayed the crate, m", body.groundHeight());

        // Same basin, no lid: leftover groundHeight 0 is the sea bed.
        body.init(Vec3(0.0f, 0.0f, 120.0f), 0.0f);
        body.setGroundHeight(0.0f);
        sw.reset();
        sw.init(&w);
        w.update(dt, body.state().pos);
        sw.update(dt, body, in);
        check(sw.swimming(), "the same water without a lid is a swim",
              sw.swimming() ? 1.0 : 0.0);

        // Climb onto a crate from a swim: the floor appears under the feet.
        const float lid = w.heightAt(0.0f, 120.0f) + 0.35f;
        body.setGroundHeight(lid);
        sw.update(dt, body, in);
        check(!sw.swimming(), "a lid at the surface ends the swim",
              sw.swimming() ? 1.0 : 0.0);
        check(std::fabs(body.groundHeight() - lid) < 0.02f,
              "and the floor is that lid, m", body.groundHeight());
    }

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
