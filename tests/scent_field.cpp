// =============================================================================
//  scent_field.cpp - is a smell a field, or just a radius with a name?
//
//  The rest of the game already knew how loud a bang was and how far an
//  animal could "see". Nobody knew whether a trail was still there. Everything
//  measured here is a number, not a screenshot:
//
//    * a fresh print is strong at the feet and gone fifty metres away;
//    * rain eats a trail and wet ground holds one;
//    * the wind carries a puff DOWNWIND, so a nose behind the walker smells
//      more than a nose upwind, after a few seconds;
//    * blood outlasts exhaust;
//    * a dog works a trail a person cannot;
//    * a kind filter ignores the wrong smell;
//    * the gradient points at the deposit;
//    * once the nose is in a stretched plume, follow() turns UPWIND;
//    * a tracker that loses the smell weaves instead of spinning;
//    * the list stays bounded.
//
//  Build (from the repo root, inside a VS x64 developer prompt):
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\scent_field.cpp ^
//         src\world\Scent.cpp /Fobuild\tobj\ /Fe:build\scent_field.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/world/Scent.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-54s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-54s %.4f\n", what, got);
}

static bool finite3(const Vec3& v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

static ScentWeather stillAir() {
    ScentWeather w;
    w.rain = 0.0f;
    w.wetness = 0.0f;
    w.wind = Vec3();
    w.temperature = 16.0f;
    return w;
}

static void tick(ScentField& f, const ScentWeather& wx, float seconds, float dt = 1.0f / 60.0f) {
    const int n = (int)std::lround(seconds / dt);
    for (int i = 0; i < n; ++i) f.update(dt, wx);
}

static ScentNose noseAt(const Vec3& p, float acuity, float range = 22.0f) {
    ScentNose n;
    n.pos = p;
    n.fwd = Vec3(0, 0, 1);
    n.range = range;
    n.acuity = acuity;
    return n;
}

// ---------------------------------------------------------------------------
static void testFalloff() {
    std::printf("[falloff]\n");
    const float peak = scentFalloff(0.0f, 0.6f, 1.0f);
    const float near = scentFalloff(0.6f, 0.6f, 1.0f);
    const float far  = scentFalloff(50.0f, 0.6f, 1.0f);
    check(peak > 0.95f, "at the puff is nearly 1", peak);
    check(near < peak * 0.85f && near > 0.20f, "one radius off is weaker, not gone", near);
    check(far < 0.02f, "fifty metres is silence", far);
    check(scentFalloff(1.0f, 0.5f, 0.0f) == 0.0f, "zero strength is zero",
          scentFalloff(1.0f, 0.5f, 0.0f));
}

// ---------------------------------------------------------------------------
static void testEmitAndSample() {
    std::printf("[a fresh print]\n");
    ScentField f;
    f.emit(Vec3(0, 0.05f, 0), ScentKind::Person, 1.0f, 0.55f);
    const float at = f.sample(noseAt(Vec3(0, 0.2f, 0), 1.0f)).intensity;
    const float away = f.sample(noseAt(Vec3(40, 0.2f, 0), 1.0f)).intensity;
    check(f.count() == 1, "one emit is one puff", (double)f.count());
    check(at > 0.55f, "dog on the print smells it", at);
    check(away < 0.03f, "forty metres is empty", away);

    check(f.emit(Vec3(1, 0, 0), ScentKind::Person, 0.0f) < 0,
          "a zero emit is refused", (double)f.emit(Vec3(2, 0, 0), ScentKind::Person, 0.0f));
}

// ---------------------------------------------------------------------------
static void testRainWashes() {
    std::printf("[rain washes, wet ground holds]\n");
    const float dry = scentHalfLife(ScentKind::Person, stillAir());
    ScentWeather rain = stillAir();
    rain.rain = 1.0f;
    const float wetSky = scentHalfLife(ScentKind::Person, rain);
    ScentWeather mud = stillAir();
    mud.wetness = 1.0f;
    const float held = scentHalfLife(ScentKind::Person, mud);
    check(dry > 20.0f && dry < 50.0f, "still dry air is tens of seconds", dry);
    check(wetSky < dry * 0.30f, "a downpour cuts life to under a third", wetSky);
    check(held > dry * 1.40f, "wet ground holds a trail longer", held);

    ScentField a, b;
    a.emit(Vec3(), ScentKind::Person, 1.0f);
    b.emit(Vec3(), ScentKind::Person, 1.0f);
    tick(a, stillAir(), 8.0f);
    tick(b, rain, 8.0f);
    const float dryStr = a.count() ? a.at(0).strength : 0.0f;
    const float rainStr = b.count() ? b.at(0).strength : 0.0f;
    const float dryLeft = a.sample(noseAt(Vec3(0, 0.2f, 0), 1.0f)).intensity;
    check(rainStr < dryStr * 0.40f, "8 s of rain leaves less strength than dry air", rainStr);
    check(dryLeft > 0.15f, "and the dry trail is still there", dryLeft);
    check(dryStr > 0.50f, "dry strength is still most of what was written", dryStr);
}

// ---------------------------------------------------------------------------
static void testWindCarries() {
    std::printf("[wind carries a puff downwind]\n");
    ScentField f;
    f.emit(Vec3(0, 0.1f, 0), ScentKind::Person, 1.0f, 0.5f);
    ScentWeather wx = stillAir();
    wx.wind = Vec3(0, 0, 5.0f);           // 5 m/s toward +Z
    tick(f, wx, 2.0f);

    const float up   = f.sample(noseAt(Vec3(0, 0.2f, -3.0f), 1.0f)).intensity;
    const float down = f.sample(noseAt(Vec3(0, 0.2f,  6.0f), 1.0f)).intensity;
    const float here = f.sample(noseAt(Vec3(0, 0.2f,  0.0f), 1.0f)).intensity;
    check(f.count() == 1, "the puff is still one puff", (double)f.count());
    check(f.at(0).pos.z > 2.0f, "it has travelled several metres downwind", f.at(0).pos.z);
    check(down > up * 2.0f, "downwind nose is louder than upwind", down);
    check(down > here, "and louder than the empty print it left", down);
}

// ---------------------------------------------------------------------------
static void testBloodOutlastsExhaust() {
    std::printf("[blood outlasts exhaust]\n");
    ScentField blood, exhaust;
    blood.emit(Vec3(), ScentKind::Blood, 1.0f);
    exhaust.emit(Vec3(), ScentKind::Exhaust, 1.0f);
    tick(blood, stillAir(), 20.0f);
    tick(exhaust, stillAir(), 20.0f);
    const float b = blood.sample(noseAt(Vec3(0, 0.15f, 0), 1.0f)).intensity;
    const float e = exhaust.sample(noseAt(Vec3(0, 0.15f, 0), 1.0f)).intensity;
    check(b > e * 2.5f, "after 20 s blood is still the stronger smell", b);
    check(e < 0.20f, "exhaust has mostly gone", e);
    check(scentHalfLife(ScentKind::Blood, stillAir()) >
          scentHalfLife(ScentKind::Exhaust, stillAir()) * 3.0f,
          "and the half-lives say the same",
          scentHalfLife(ScentKind::Blood, stillAir()));
}

// ---------------------------------------------------------------------------
static void testAcuity() {
    std::printf("[a dog works a trail a person cannot]\n");
    ScentField f;
    f.emit(Vec3(0, 0.05f, 0), ScentKind::Person, 0.55f, 0.7f);
    tick(f, stillAir(), 4.0f);
    const Vec3 side(2.4f, 0.3f, 0.4f);
    const float dog = f.sample(noseAt(side, scentAcuityDog())).intensity;
    const float man = f.sample(noseAt(side, scentAcuityPerson())).intensity;
    const float bird = f.sample(noseAt(side, scentAcuityBird())).intensity;
    check(dog > man * 2.0f, "dog is at least twice the person", dog);
    check(man > bird, "person still beats a bird", man);
    check(bird < 0.08f, "a bird at 2.4 m barely has it", bird);
}

// ---------------------------------------------------------------------------
static void testKindFilter() {
    std::printf("[kind filter]\n");
    ScentField f;
    f.emit(Vec3(0, 0.05f, 0), ScentKind::Person, 1.0f);
    f.emit(Vec3(0.2f, 0.05f, 0), ScentKind::Exhaust, 1.0f);
    const ScentNose n = noseAt(Vec3(0, 0.2f, 0), 1.0f);
    const ScentSample all = f.sample(n);
    const ScentSample person = f.sampleKind(n, ScentKind::Person);
    const ScentSample blood = f.sampleKind(n, ScentKind::Blood);
    check(all.intensity > person.intensity, "both smells together are more", all.intensity);
    check(person.kind == ScentKind::Person, "person filter names the person",
          (double)(int)person.kind);
    check(blood.intensity < 0.02f, "no blood was emitted", blood.intensity);
    check(person.intensity > 0.40f, "the person trail is still there", person.intensity);
}

// ---------------------------------------------------------------------------
static void testGradient() {
    std::printf("[gradient points at the deposit]\n");
    ScentField f;
    f.emit(Vec3(4, 0.1f, 0), ScentKind::Person, 1.0f, 0.8f);
    ScentSample s = f.sample(noseAt(Vec3(0, 0.2f, 0), 1.0f));
    check(finite3(s.gradient), "gradient is finite", length(s.gradient));
    check(s.gradient.x > 0.80f, "and points +X toward the puff", s.gradient.x);
    check(std::fabs(s.gradient.z) < 0.35f, "not off to the side", s.gradient.z);
    check(s.puff == 0, "it names the puff", (double)s.puff);
}

// ---------------------------------------------------------------------------
static void testFollowTurnsUpwind() {
    std::printf("[in a stretched plume, follow turns upwind]\n");
    ScentSample s;
    s.intensity = 0.55f;
    s.gradient = Vec3(0, 0, 1);          // deposits sit downwind
    const Vec3 wind(0, 0, 6.0f);         // blowing toward +Z
    const Vec3 dir = scentFollow(s, wind);
    check(finite3(dir), "follow is finite", length(dir));
    check(dir.z < -0.35f, "and has an upwind component (-Z)", dir.z);
    check(std::fabs(dir.x) < 0.40f, "without wandering off axis", dir.x);

    ScentSample faint;
    faint.intensity = 0.02f;
    faint.gradient = Vec3(0, 0, 1);
    const Vec3 hunt = scentFollow(faint, wind);
    check(hunt.z > 0.70f, "a faint smell still walks the gradient", hunt.z);
}

// ---------------------------------------------------------------------------
static void testTrackerWeavesWhenLost() {
    std::printf("[a lost tracker weaves, then gives up]\n");
    ScentTracker t;
    t.heading = Vec3(0, 0, 1);
    ScentSample hot;
    hot.intensity = 0.40f;
    hot.gradient = Vec3(0, 0, 1);
    const Vec3 on = t.update(hot, Vec3(), 1.0f / 60.0f);
    check(t.hasTrail(), "a hot sample is a trail", t.last.intensity);
    check(lengthXZ(on) > 0.9f, "and it walks", lengthXZ(on));

    ScentSample cold;
    Vec3 first = t.update(cold, Vec3(), 1.0f / 60.0f);
    Vec3 leftish, rightish;
    int left = 0, right = 0;
    for (int i = 0; i < 180; ++i) {
        Vec3 d = t.update(cold, Vec3(), 1.0f / 60.0f);
        if (d.x < -0.15f) ++left;
        if (d.x >  0.15f) ++right;
        if (i == 20) leftish = d;
        if (i == 80) rightish = d;
    }
    check(left > 8 && right > 8, "the weave uses both sides", (double)(left + right));
    check(t.hasTrail(), "3 s later it is still working the last heading", t.lost);
    (void)first; (void)leftish; (void)rightish;

    for (int i = 0; i < 200; ++i) t.update(cold, Vec3(), 1.0f / 60.0f);
    const Vec3 gone = t.update(cold, Vec3(), 1.0f / 60.0f);
    check(!t.hasTrail(), "after 5 s it gives the trail up", t.lost);
    check(lengthXZ(gone) < 0.05f, "and stops walking", lengthXZ(gone));
}

// ---------------------------------------------------------------------------
static void testBounded() {
    std::printf("[the list stays bounded]\n");
    ScentField f;
    f.maxPuffs = 32;
    for (int i = 0; i < 200; ++i)
        f.emit(Vec3((float)(i % 17), 0.05f, (float)(i / 17)), ScentKind::Person, 1.0f);
    check(f.count() <= 32, "200 emits stay at maxPuffs", (double)f.count());
    check(f.count() >= 30, "and it kept a full set", (double)f.count());

    ScentWeather wx = stillAir();
    wx.temperature = 38.0f;
    tick(f, wx, 200.0f);
    check(f.count() == 0, "heat and time clear the lot", (double)f.count());
}

// ---------------------------------------------------------------------------
static void testEmitStep() {
    std::printf("[a stride writes, a standstill leaks]\n");
    ScentField walk, hide;
    const int a = walk.emitStep(Vec3(0, 0, 0), Vec3(0, 0, 0.80f), ScentKind::Person, 1.0f);
    const int b = hide.emitStep(Vec3(0, 0, 0), Vec3(0, 0, 0.01f), ScentKind::Person, 1.0f);
    check(a >= 0 && b >= 0, "both writes land", (double)(a + b + 2));
    const float stepped = walk.at(0).strength;
    const float stood   = hide.at(0).strength;
    check(stepped > stood * 2.0f, "a stride is much stronger than a standstill", stepped);
    check(stood > 0.15f && stood < 0.40f, "and a standstill is still a leak", stood);
}

// ---------------------------------------------------------------------------
static void testSmokeRises() {
    std::printf("[smoke rises, blood does not]\n");
    ScentField smoke, blood;
    smoke.emit(Vec3(0, 0.1f, 0), ScentKind::Smoke, 1.0f);
    blood.emit(Vec3(0, 0.1f, 0), ScentKind::Blood, 1.0f);
    tick(smoke, stillAir(), 3.0f);
    tick(blood, stillAir(), 3.0f);
    check(smoke.at(0).pos.y > 1.0f, "smoke has gone up a metre", smoke.at(0).pos.y);
    check(blood.at(0).pos.y < 0.15f, "blood is still on the ground", blood.at(0).pos.y);
}

// ---------------------------------------------------------------------------
static void testEmptyAndNames() {
    std::printf("[empty field, names]\n");
    ScentField f;
    const ScentSample s = f.sample(noseAt(Vec3(1, 1, 1), 1.0f));
    check(s.intensity == 0.0f, "empty field is silent", s.intensity);
    check(s.puff < 0, "and names no puff", (double)s.puff);
    check(scentKindName(ScentKind::Person)[0] == 'p', "person name", 1.0);
    check(scentKindName(ScentKind::Blood)[0] == 'b', "blood name", 1.0);
    f.update(0.0f, stillAir());
    check(f.count() == 0, "dt 0 is a no-op", (double)f.count());
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    testFalloff();
    testEmitAndSample();
    testRainWashes();
    testWindCarries();
    testBloodOutlastsExhaust();
    testAcuity();
    testKindFilter();
    testGradient();
    testFollowTurnsUpwind();
    testTrackerWeavesWhenLost();
    testBounded();
    testEmitStep();
    testSmokeRises();
    testEmptyAndNames();
    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
