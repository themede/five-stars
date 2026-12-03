// =============================================================================
//  wind_field.cpp - is the wind engine a wind, or just noise with a direction?
//
//  Wind is one of those things everybody can see is wrong and nobody can point
//  at. So the things that make it read as air rather than as jitter are the
//  ones measured here: whether the log profile really is a log, whether the
//  average of all those gusts is still the wind that was asked for, whether a
//  gust ARRIVES - reaching a downwind point later, by exactly the distance
//  over the speed - whether the turbulence conserves volume instead of
//  squeezing particles into corners, whether a wall actually shelters what is
//  behind it and speeds up what is over it, and whether a branch driven by all
//  of that settles where the drag says it should instead of exploding.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\wind_field.cpp src\world\Wind.cpp
//       /Fobuild\tobj\ /Fe:build\wind_field.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include <vector>
#include <string>
#include "../src/world/Wind.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-54s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-54s %.4f\n", what, got);
}
static bool finite3(const Vec3& v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

// The wind every test below starts from unless it says otherwise: a fresh
// breeze out of the south, blowing towards +Z.
static WindParams breeze(float speed = 8.0f, float gust = 0.5f, float turb = 0.5f) {
    WindParams p;
    p.speed = speed;
    p.directionDeg = 0.0f;
    p.gustiness = gust;
    p.turbulence = turb;
    return p;
}

static void run(Wind& w, float seconds, float dt, const Vec3& focus = Vec3(0, 0, 0)) {
    int n = (int)(seconds / dt);
    for (int i = 0; i < n; ++i) w.update(dt, focus);
}

// ============================================================================
//  1. The boundary layer
// ============================================================================
static void testProfile() {
    std::printf("\n-- boundary layer --------------------------------------------\n");
    Wind w;
    w.init(1234u);
    w.settings.roughness = 0.10f;
    w.forceParams(breeze(10.0f, 0.0f, 0.0f));
    run(w, 2.0f, 1.0f / 60.0f);

    // The quoted speed is the speed at the reference height, by definition.
    check(std::fabs(w.speedAt(10.0f) - 10.0f) < 0.05f, "10 m/s at the 10 m reference", w.speedAt(10.0f));

    // A log profile, not a ramp: at head height a third of the speed is gone,
    // and at ankle height most of it is.
    const float h2 = w.speedAt(1.7f), h01 = w.speedAt(0.15f);
    check(h2 > 5.5f && h2 < 8.0f, "head height keeps 55-80% of it", h2);
    check(h01 > 0.5f && h01 < h2 * 0.5f, "ankle height is a fraction of that", h01);
    check(w.speedAt(0.05f) == 0.0f, "nothing below the roughness length", w.speedAt(0.05f));

    // The exact law, checked against ln(h/z0)/ln(10/z0).
    const float want = std::log(2.0f / 0.10f) / std::log(10.0f / 0.10f) * 10.0f;
    check(std::fabs(w.speedAt(2.0f) - want) < 0.05f, "u(h) = u10 ln(h/z0)/ln(10/z0)", w.speedAt(2.0f));

    // Rough ground eats the wind near the floor; open water barely does.
    Wind city, sea;
    city.init(7u); sea.init(7u);
    city.settings.roughness = roughnessLength(Terrain::City);
    sea.settings.roughness  = roughnessLength(Terrain::Water);
    city.forceParams(breeze(10.0f, 0.0f, 0.0f));
    sea.forceParams(breeze(10.0f, 0.0f, 0.0f));
    check(city.speedAt(1.7f) < sea.speedAt(1.7f) * 0.75f, "a city floor is calmer than open water",
          city.speedAt(1.7f) / sea.speedAt(1.7f));
    check(sea.speedAt(1.7f) > 8.0f, "over water it is windy right down to the deck", sea.speedAt(1.7f));
}

// ============================================================================
//  2. The mean of all those gusts is still the wind that was asked for
// ============================================================================
static void testMeanHoldsUp() {
    std::printf("\n-- the long run mean -----------------------------------------\n");
    Wind w;
    w.init(99u);
    w.setTarget(breeze(9.0f, 0.9f, 0.8f));
    w.forceParams(breeze(9.0f, 0.9f, 0.8f));

    const float dt = 1.0f / 60.0f;
    double sum = 0.0, peak = 0.0, low = 1e9;
    int n = 0;
    for (int i = 0; i < 60 * 600; ++i) {          // ten minutes of weather
        w.update(dt, Vec3(0, 0, 0));
        float s = length(w.mean());
        sum += s; peak = std::max(peak, (double)s); low = std::min(low, (double)s);
        ++n;
    }
    const double avg = sum / n;
    check(std::fabs(avg - 9.0) < 1.2, "ten minutes of gusts still average the mean", avg);
    // A gust factor near 1.5 is what a real anemometer reports in gusty air.
    check(peak / avg > 1.25 && peak / avg < 2.2, "peak gust is 1.25-2.2x the mean", peak / avg);
    check(low / avg < 0.8, "and the lulls go as far the other way", low / avg);

    // Calm weather has no gusts at all - the envelope has to collapse with it.
    Wind calm;
    calm.init(99u);
    calm.forceParams(breeze(9.0f, 0.0f, 0.0f));
    run(calm, 30.0f, dt);
    check(std::fabs(length(calm.mean()) - 9.0f) < 0.05f, "gustiness 0 means a dead steady wind",
          length(calm.mean()));
}

// ============================================================================
//  3. Same seed, same weather - and the frame rate is not part of the weather
// ============================================================================
static void testDeterminism() {
    std::printf("\n-- determinism -----------------------------------------------\n");
    Wind a, b;
    a.init(4242u); b.init(4242u);
    a.forceParams(breeze()); b.forceParams(breeze());
    const float dt = 1.0f / 60.0f;
    for (int i = 0; i < 600; ++i) { a.update(dt); b.update(dt); }
    const Vec3 pa = a.velocity(Vec3(3, 1.5f, -7)), pb = b.velocity(Vec3(3, 1.5f, -7));
    check(length(pa - pb) == 0.0f, "two engines on one seed never diverge", length(pa - pb));

    Wind c;
    c.init(4243u);
    c.forceParams(breeze());
    run(c, 10.0f, 1.0f / 60.0f);
    check(length(c.velocity(Vec3(3, 1.5f, -7)) - pa) > 0.01f, "a different seed is a different day",
          length(c.velocity(Vec3(3, 1.5f, -7)) - pa));

    // 30 fps and 240 fps have to agree about what time it is - the gust pattern
    // is carried by an integrated advection, so both see the same air.
    Wind slow, fast;
    slow.init(11u); fast.init(11u);
    slow.setTarget(breeze(12.0f, 0.8f, 0.6f));
    fast.setTarget(breeze(12.0f, 0.8f, 0.6f));
    slow.forceParams(breeze(4.0f, 0.8f, 0.6f));
    fast.forceParams(breeze(4.0f, 0.8f, 0.6f));
    run(slow, 20.0f, 1.0f / 30.0f);
    run(fast, 20.0f, 1.0f / 240.0f);
    const float d = length(slow.mean() - fast.mean());
    check(d < 0.35f, "30 fps and 240 fps see the same wind", d);
    check(std::fabs(slow.time() - fast.time()) < 0.05f, "and the same clock", slow.time() - fast.time());
}

// ============================================================================
//  4. The turbulence conserves volume
//
//  A velocity field with divergence in it is a field that creates and destroys
//  air, and everything carried by it shows that: dust collects in the sinks and
//  thins out over the sources, and it never stops looking wrong. The modes are
//  built perpendicular to their own wavevectors precisely so that this number
//  comes out at zero.
// ============================================================================
static void testDivergenceFree() {
    std::printf("\n-- divergence ------------------------------------------------\n");
    Wind w;
    w.init(5150u);
    // Gusts are a genuinely compressible part of the field (a gust front really
    // does converge), so this measures the part that claims to be solenoidal:
    // the mean profile and the turbulence.
    w.forceParams(breeze(10.0f, 0.0f, 1.0f));
    run(w, 7.0f, 1.0f / 60.0f);

    const float h = 0.05f;
    double divAcc = 0.0, gradAcc = 0.0;
    int n = 0;
    for (int i = 0; i < 400; ++i) {
        Vec3 p(-30.0f + (float)(i % 20) * 3.1f, 1.0f + (float)(i % 7) * 1.7f, -25.0f + (float)(i / 20) * 2.9f);
        Vec3 dx = w.velocityFast(p + Vec3(h, 0, 0)) - w.velocityFast(p - Vec3(h, 0, 0));
        Vec3 dy = w.velocityFast(p + Vec3(0, h, 0)) - w.velocityFast(p - Vec3(0, h, 0));
        Vec3 dz = w.velocityFast(p + Vec3(0, 0, h)) - w.velocityFast(p - Vec3(0, 0, h));
        const float inv = 1.0f / (2.0f * h);
        divAcc += std::fabs((dx.x + dy.y + dz.z) * inv);
        gradAcc += (std::fabs(dx.x) + std::fabs(dy.y) + std::fabs(dz.z) +
                    std::fabs(dx.z) + std::fabs(dz.x)) * inv;
        ++n;
    }
    const double rel = divAcc / std::max(gradAcc, 1e-9);
    check(rel < 0.02, "div(v) is a rounding error next to |grad v|", rel);
}

// ============================================================================
//  5. A gust arrives - it does not switch on everywhere at once
// ============================================================================
static void testGustTravels() {
    std::printf("\n-- gusts travel ----------------------------------------------\n");
    Wind w;
    w.init(777u);
    w.forceParams(breeze(10.0f, 0.9f, 0.3f));

    const float dt = 1.0f / 50.0f;
    const float dist = 40.0f;                    // B is 40 m downwind of A
    const Vec3 A(0, 2, 0), B(0, 2, dist);
    std::vector<float> a, b;
    for (int i = 0; i < 50 * 120; ++i) {
        w.update(dt);
        a.push_back(w.gustAt(A));
        b.push_back(w.gustAt(B));
    }
    // The lag the frozen-turbulence hypothesis predicts: distance over speed.
    const int lag = (int)(dist / 10.0f / dt + 0.5f);

    auto corr = [&](int shift) {
        double sa = 0, sb = 0, saa = 0, sbb = 0, sab = 0;
        int n = 0;
        for (size_t i = 0; i + (size_t)shift < a.size(); ++i) {
            double x = a[i], y = b[i + (size_t)shift];
            sa += x; sb += y; saa += x * x; sbb += y * y; sab += x * y; ++n;
        }
        double ca = saa - sa * sa / n, cb = sbb - sb * sb / n, cab = sab - sa * sb / n;
        return cab / std::sqrt(std::max(ca * cb, 1e-12));
    };

    const double atLag = corr(lag), atZero = corr(0);
    check(atLag > 0.85, "the same gust reaches downwind at distance/speed", atLag);
    check(atLag > atZero + 0.2, "and it is NOT the same gust at the same instant", atZero);

    // Across the wind there is no such relationship: a gust is a lane, not a
    // wall sweeping the whole map.
    Wind w2;
    w2.init(777u);
    w2.forceParams(breeze(10.0f, 0.9f, 0.3f));
    run(w2, 5.0f, dt);
    const float side = std::fabs(w2.gustAt(Vec3(0, 2, 0)) - w2.gustAt(Vec3(70, 2, 0)));
    check(side > 0.02f, "and a point 70 m to the side is in its own weather", side);
}

// ============================================================================
//  6. Turbulence intensity is the intensity that was asked for
// ============================================================================
static void testIntensity() {
    std::printf("\n-- turbulence intensity --------------------------------------\n");
    Wind w;
    w.init(31337u);
    w.forceParams(breeze(10.0f, 0.0f, 1.0f));   // no gusts: measure the eddies alone
    const float dt = 1.0f / 60.0f;
    const Vec3 p(0, 10.0f, 0);                  // at the reference height

    double s = 0, ss = 0;
    int n = 0;
    for (int i = 0; i < 60 * 300; ++i) {
        w.update(dt);
        float cross = w.velocityFast(p).x;      // across the mean flow: mean zero
        s += cross; ss += cross * cross; ++n;
    }
    const double sigma = std::sqrt(ss / n - (s / n) * (s / n));
    const double want = w.settings.turbScale * 10.0;        // intensity * U
    check(sigma > want * 0.5 && sigma < want * 1.6, "sigma_u matches the requested intensity", sigma);

    // Smooth air is smooth: turbulence 0 has to be a flat line.
    Wind calm;
    calm.init(31337u);
    calm.forceParams(breeze(10.0f, 0.0f, 0.0f));
    run(calm, 5.0f, dt);
    check(std::fabs(calm.velocityFast(p).x) < 0.01f, "turbulence 0 leaves nothing across the flow",
          calm.velocityFast(p).x);
}

// ============================================================================
//  7. Obstacles: a wall shelters, a roof accelerates, a hedge leaks
// ============================================================================
static void testObstacles() {
    std::printf("\n-- obstacles -------------------------------------------------\n");
    Wind w;
    w.init(2024u);
    w.forceParams(breeze(10.0f, 0.0f, 0.0f));   // clean flow, so the wake is readable
    run(w, 3.0f, 1.0f / 60.0f);

    // A 4 m wall across the wind, which blows towards +Z.
    w.addObstacle(Vec3(-6, 0, -0.5f), Vec3(6, 4, 0.5f), 0.0f);

    const float freeStream = length(w.velocity(Vec3(40, 1.5f, -40)));
    const float lee   = length(w.velocity(Vec3(0, 1.5f, 3.0f)));
    const float face  = length(w.velocity(Vec3(0, 1.5f, -2.0f)));
    const float far   = length(w.velocity(Vec3(0, 1.5f, 40.0f)));
    const float aside = length(w.velocity(Vec3(25, 1.5f, 3.0f)));

    check(lee < freeStream * 0.35f, "three metres behind the wall it is calm", lee / freeStream);
    check(face < freeStream * 0.95f, "the air piles up on the windward face", face / freeStream);
    check(w.velocity(Vec3(0, 1.5f, -2.0f)).y > 0.3f, "and climbs it", w.velocity(Vec3(0, 1.5f, -2.0f)).y);
    check(far > freeStream * 0.9f, "far downwind the wind is back", far / freeStream);
    check(aside > freeStream * 0.9f, "beside the wall it never left", aside / freeStream);

    // The standing eddy: right against the lee face the air runs backwards.
    check(w.velocity(Vec3(0, 1.0f, 0.9f)).z < 0.0f, "the lee eddy runs the wrong way",
          w.velocity(Vec3(0, 1.0f, 0.9f)).z);

    // Over the crest the streamlines squeeze and the flow speeds UP.
    const float overRoof = length(w.velocity(Vec3(0, 4.5f, 1.0f)));
    const float sameHeightFree = length(w.velocity(Vec3(40, 4.5f, -40)));
    check(overRoof > sameHeightFree * 1.05f, "over the crest it is faster than the free stream",
          overRoof / sameHeightFree);

    check(w.shelterAt(Vec3(0, 1.5f, 3.0f)) > 0.5f, "shelterAt agrees with what the field did",
          w.shelterAt(Vec3(0, 1.5f, 3.0f)));
    check(w.shelterAt(Vec3(0, 1.5f, -40.0f)) == 0.0f, "and upwind there is nothing to shelter from",
          w.shelterAt(Vec3(0, 1.5f, -40.0f)));

    // A hedge is a wall that leaks: it slows the wind without stopping it.
    Wind h;
    h.init(2024u);
    h.forceParams(breeze(10.0f, 0.0f, 0.0f));
    run(h, 3.0f, 1.0f / 60.0f);
    h.addObstacle(Vec3(-6, 0, -0.5f), Vec3(6, 4, 0.5f), 0.55f);
    const float hedgeLee = length(h.velocity(Vec3(0, 1.5f, 3.0f)));
    check(hedgeLee > lee * 1.4f && hedgeLee < freeStream * 0.85f, "a hedge shelters, but only half as well",
          hedgeLee / freeStream);
}

// ============================================================================
//  8. Forces
// ============================================================================
static void testForces() {
    std::printf("\n-- forces ----------------------------------------------------\n");
    Wind w;
    w.init(8u);
    w.forceParams(breeze(10.0f, 0.0f, 0.0f));
    run(w, 3.0f, 1.0f / 60.0f);

    const Vec3 p(0, 10.0f, 0);                  // reference height: exactly 10 m/s
    const Vec3 f1 = w.force(p, 0.7f, 1.2f);     // a standing person

    // 1/2 * 1.225 * 1.2 * 0.7 * 10^2 = 51.5 N - enough to lean into, not enough
    // to knock anyone over, which is exactly right for 10 m/s.
    check(std::fabs(length(f1) - 51.45f) < 1.0f, "drag on a person at 10 m/s is ~51 N", length(f1));
    check(dot(normalize(f1), Vec3(0, 0, 1)) > 0.99f, "and it pushes downwind", dot(normalize(f1), Vec3(0, 0, 1)));

    Wind w2;
    w2.init(8u);
    w2.forceParams(breeze(20.0f, 0.0f, 0.0f));
    run(w2, 3.0f, 1.0f / 60.0f);
    const float f2 = length(w2.force(p, 0.7f, 1.2f));
    check(std::fabs(f2 / length(f1) - 4.0f) < 0.1f, "twice the wind is four times the force", f2 / length(f1));

    // Only the relative wind pushes: something running with the wind at the
    // wind's own speed feels nothing at all.
    const Vec3 rel = w.forceOn(p, Vec3(0, 0, 10.0f), 0.7f, 1.2f);
    check(length(rel) < 0.5f, "running with the wind at its own speed feels nothing", length(rel));
    const Vec3 into = w.forceOn(p, Vec3(0, 0, -10.0f), 0.7f, 1.2f);
    check(length(into) > length(f1) * 3.5f, "running into it doubles the airspeed, quadruples the drag",
          length(into) / length(f1));

    check(std::fabs(w.dynamicPressure(p) - 61.25f) < 1.0f, "dynamic pressure at 10 m/s is 61 Pa",
          w.dynamicPressure(p));
}

// ============================================================================
//  9. The scales the rest of the game reads off
// ============================================================================
static void testScales() {
    std::printf("\n-- scales ----------------------------------------------------\n");
    Wind w;
    w.init(5u);
    w.forceParams(breeze(13.5f, 0.0f, 0.0f));
    run(w, 3.0f, 1.0f / 60.0f);
    check(w.beaufort() > 6.0f && w.beaufort() < 7.0f, "13.5 m/s is a force 6 strong breeze", w.beaufort());
    check(std::string(Wind::beaufortName((int)w.beaufort())) == "Strong breeze", "and it is named that", w.beaufort());

    // Wind chill, against the published table: -5 C at 30 km/h reads about -13.
    Wind c;
    c.init(5u);
    c.forceParams(breeze(30.0f / 3.6f, 0.0f, 0.0f));
    run(c, 3.0f, 1.0f / 60.0f);
    check(std::fabs(c.chill(-5.0f) - (-13.0f)) < 1.5f, "-5 C in a 30 km/h wind feels like -13", c.chill(-5.0f));
    check(c.chill(20.0f) == 20.0f, "above 10 C the index does not apply", c.chill(20.0f));

    Wind still;
    still.init(5u);
    still.forceParams(breeze(0.2f, 0.0f, 0.0f));
    run(still, 3.0f, 1.0f / 60.0f);
    check(still.chill(-5.0f) == -5.0f, "and neither does it in still air", still.chill(-5.0f));
    check(still.loudness(Vec3(0, 2, 0)) < 0.05f, "still air is silent", still.loudness(Vec3(0, 2, 0)));
    check(w.loudness(Vec3(0, 2, 0)) > 0.3f, "a strong breeze is not", w.loudness(Vec3(0, 2, 0)));
}

// ============================================================================
//  10. Sway: what the field does to a branch
// ============================================================================
static void testSway() {
    std::printf("\n-- sway ------------------------------------------------------\n");
    Wind w;
    w.init(600u);
    w.forceParams(breeze(8.0f, 0.0f, 0.0f));
    run(w, 3.0f, 1.0f / 60.0f);

    SwayParams sp;
    sp.freq = 0.9f; sp.damping = 0.5f; sp.response = 0.010f; sp.flutter = 0.0f;
    Sway branch;
    branch.init(sp, 1u);

    const Vec3 at(0, 3.0f, 0);
    const float dt = 1.0f / 60.0f;
    for (int i = 0; i < 60 * 20; ++i) { w.update(dt); branch.update(w, at, dt); }

    // Steady state is the static bend the dynamic pressure holds it at.
    const float q = w.dynamicPressure(at);
    const float want = sp.response * q;
    check(std::fabs(branch.bend() - want) < want * 0.15f + 0.01f, "a steady wind holds a steady bend",
          branch.bend());
    check(dot(branch.axis(), Vec3(0, 0, 1)) > 0.95f, "and it bends downwind", dot(branch.axis(), Vec3(0, 0, 1)));

    // The lean has to tilt the thing the same way, or every tree in the world
    // would be leaning into the gale.
    const Vec3 up = rotate(branch.lean(), Vec3(0, 1, 0));
    check(up.z > 0.05f, "lean() tilts the trunk downwind too", up.z);
    check(up.y > 0.5f, "without turning it upside down", up.y);
    const Vec3 tip = branch.tip(Vec3(0, 0, 0), 4.0f);
    check(std::fabs(length(tip) - 4.0f) < 0.01f, "the tip stays four metres from the base", length(tip));

    // Harder wind, more bend - but never past flat, whatever the storm does.
    Wind gale;
    gale.init(601u);
    gale.forceParams(breeze(45.0f, 1.0f, 1.0f));
    SwayParams whippy = sp;
    whippy.damping = 0.05f; whippy.flutter = 1.0f;
    Sway reed;
    reed.init(whippy, 3u);
    float maxSeen = 0.0f;
    for (int i = 0; i < 60 * 30; ++i) {
        gale.update(dt);
        reed.update(gale, at, dt);
        maxSeen = std::max(maxSeen, reed.bend());
        if (!std::isfinite(reed.bend())) break;
    }
    check(std::isfinite(reed.bend()), "a whippy reed in a hurricane stays finite", reed.bend());
    check(maxSeen <= whippy.maxBend + 1e-4f, "and never bends past flat", maxSeen);
    check(maxSeen > 0.5f, "but it does get laid over", maxSeen);

    // The same thing at 10 fps and at 240 fps has to end up in the same place.
    Sway slowS, fastS;
    slowS.init(sp, 9u); fastS.init(sp, 9u);
    Wind wa, wb;
    wa.init(602u); wb.init(602u);
    wa.forceParams(breeze(8.0f, 0.0f, 0.0f));
    wb.forceParams(breeze(8.0f, 0.0f, 0.0f));
    for (int i = 0; i < 10 * 25; ++i) { wa.update(0.1f); slowS.update(wa, at, 0.1f); }
    for (int i = 0; i < 240 * 25; ++i) { wb.update(1.0f / 240.0f); fastS.update(wb, at, 1.0f / 240.0f); }
    check(std::fabs(slowS.bend() - fastS.bend()) < 0.02f, "10 fps and 240 fps settle together",
          slowS.bend() - fastS.bend());
}

// ============================================================================
//  11. Nothing anywhere is ever NaN
// ============================================================================
static void testSane() {
    std::printf("\n-- sanity ----------------------------------------------------\n");
    Wind w;
    w.init(1u);
    w.settings.roughness = 0.0f;                 // a caller doing something silly
    w.forceParams(breeze(0.0f, 1.0f, 1.0f));
    w.addObstacle(Vec3(0, 0, 0), Vec3(0, 0, 0));         // a degenerate box
    w.addObstacle(Vec3(5, 0, 5), Vec3(-5, 8, -5), 1.0f); // inverted, fully porous
    run(w, 2.0f, 1.0f / 60.0f);

    bool ok = true;
    for (int i = 0; i < 2000; ++i) {
        Vec3 p(-100.0f + (float)(i % 40) * 5.0f, -5.0f + (float)(i % 13) * 4.0f, -100.0f + (float)(i / 40) * 4.0f);
        ok = ok && finite3(w.velocity(p)) && finite3(w.velocityFast(p));
        WindSample s = w.sample(p);
        ok = ok && std::isfinite(s.speed) && std::isfinite(s.gust) && std::isfinite(s.pressure);
    }
    check(ok, "zero wind, zero roughness, junk boxes: all finite", ok ? 1.0 : 0.0);

    // A storm blowing straight up a hill: the field still has to behave when
    // the ground moves under it.
    struct G { static float h(void*, float x, float z) { return std::sin(x * 0.1f) * 3.0f + z * 0.05f; } };
    Wind t;
    t.init(2u);
    t.setGroundHeightFn(&G::h, nullptr);
    t.forceParams(breeze(20.0f, 1.0f, 1.0f));
    run(t, 4.0f, 1.0f / 60.0f);
    bool ok2 = true;
    for (int i = 0; i < 500; ++i) {
        Vec3 p(-50.0f + (float)i * 0.2f, G::h(nullptr, -50.0f + (float)i * 0.2f, 0.0f) + 1.5f, 0.0f);
        ok2 = ok2 && finite3(t.velocity(p)) && length(t.velocity(p)) < 80.0f;
    }
    check(ok2, "over rolling ground the field stays sane", ok2 ? 1.0 : 0.0);
}

int main() {
    std::printf("=== wind field ===\n");
    testProfile();
    testMeanHoldsUp();
    testDeterminism();
    testDivergenceFree();
    testGustTravels();
    testIntensity();
    testObstacles();
    testForces();
    testScales();
    testSway();
    testSane();
    std::printf("\n%s  (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
