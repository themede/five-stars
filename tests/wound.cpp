// =============================================================================
//  wound.cpp - does a neck bleed faster than a hand?
//
//  Health in main.cpp is a float that climbs back on its own. These checks
//  are the ones a screenshot cannot fail: capacity tracks mass, a femoral
//  cut outruns a scrape, a bandage actually changes the litres, and a
//  blunt hit shocks without draining the bag.
//
//  Build (from the repo root, inside a VS x64 developer prompt).
//  The two Wound.cpp names collide on a case-insensitive /Fo, so the
//  objects are named explicitly:
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /c tests\wound.cpp ^
//         /Fobuild\tobj\wound_test.obj
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /c src\damage\Wound.cpp ^
//         /Fobuild\tobj\Wound_mod.obj
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /c src\game\Physique.cpp ^
//         /Fobuild\tobj\Physique_w.obj
//      cl /nologo build\tobj\wound_test.obj build\tobj\Wound_mod.obj ^
//         build\tobj\Physique_w.obj /Fe:build\wound.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/damage/Wound.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-52s %.4f\n", what, got);
}

static void run(BodyWounds& w, float seconds, float dt = 1.0f / 30.0f) {
    const int n = (int)std::ceil(seconds / dt);
    for (int i = 0; i < n; ++i) w.update(dt);
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    const Physique adult = makePhysique(1.79f, 0.0f);
    const Physique light = makePhysique(1.55f, -0.2f);
    const Physique heavy = makePhysique(1.90f,  0.5f);

    std::printf("[capacity]\n");
    {
        BodyWounds a, b;
        a.init(adult);
        b.init(heavy);
        check(a.capacityL() > 4.6f && a.capacityL() < 5.8f,
              "reference body holds about 5 L", a.capacityL());
        check(b.capacityL() > a.capacityL() + 0.4f,
              "a heavier body holds more, L", b.capacityL() - a.capacityL());
        check(std::fabs(a.bloodL() - a.capacityL()) < 1.0e-4f,
              "fresh is full", a.bloodL());
        check(a.alive() && a.conscious(), "and upright",
              a.conscious() ? 1.0 : 0.0);
        check(a.speedMul() > 0.95f, "legs are fresh", a.speedMul());
    }

    std::printf("[neck vs hand]\n");
    {
        BodyWounds neck, hand;
        neck.init(adult);
        hand.init(adult);
        neck.hit(HitZone::Neck, WoundKind::Cut, 220.0f);
        hand.hit(HitZone::Hand, WoundKind::Cut, 220.0f);
        check(neck.bleedLpm() > hand.bleedLpm() * 4.0f,
              "same cut, neck bleeds much more, L/min",
              neck.bleedLpm() / std::max(hand.bleedLpm(), 1.0e-4f));
        run(neck, 20.0f);
        run(hand, 20.0f);
        check(neck.bloodL() < hand.bloodL() - 0.15f,
              "20 s later the neck is emptier, L",
              hand.bloodL() - neck.bloodL());
    }

    std::printf("[pack]\n");
    {
        BodyWounds open, wrapped;
        open.init(adult);
        wrapped.init(adult);
        open.hit(HitZone::Leg, WoundKind::Stab, 300.0f);
        wrapped.hit(HitZone::Leg, WoundKind::Stab, 300.0f);
        const float before = wrapped.bleedLpm();
        wrapped.pack(0);
        check(wrapped.bleedLpm() < before * 0.08f,
              "a packed femoral almost stops, L/min", wrapped.bleedLpm());
        run(open, 25.0f);
        run(wrapped, 25.0f);
        check(wrapped.bloodL() > open.bloodL() + 0.20f,
              "the bandage saved litres", wrapped.bloodL() - open.bloodL());
        check(open.bleedLpm() > 0.10f, "the open one is still a hose", open.bleedLpm());
    }

    std::printf("[blunt shock]\n");
    {
        BodyWounds w;
        w.init(adult);
        const float lost = w.hitBlunt(HitZone::Head, 240.0f);
        check(lost < 0.03f, "a punch does not open a tap, L", lost);
        check(w.bleedLpm() < 0.05f, "and it barely drips, L/min", w.bleedLpm());
        check(w.shock() > 0.15f, "but the head feels it", w.shock());
        check(w.pain() > 0.10f, "and it hurts", w.pain());
    }

    std::printf("[bullet cavity]\n");
    {
        BodyWounds nine, rifle;
        nine.init(adult);
        rifle.init(adult);
        const float a = nine.hitBullet(HitZone::Body, 500.0f);
        const float b = rifle.hitBullet(HitZone::Body, 1800.0f);
        check(b > a + 0.02f, "a rifle takes more in the cavity, L", b - a);
        check(rifle.bleedLpm() > nine.bleedLpm(),
              "and then bleeds faster, L/min", rifle.bleedLpm());
    }

    std::printf("[stack]\n");
    {
        BodyWounds w;
        w.init(adult);
        w.hit(HitZone::Arm, WoundKind::Cut, 180.0f);
        const float one = w.bleedLpm();
        w.hit(HitZone::Leg, WoundKind::Cut, 180.0f);
        check(w.count() == 2, "two wounds are two wounds", (double)w.count());
        check(w.bleedLpm() > one * 1.4f, "bleeds add", w.bleedLpm() / std::max(one, 1.0e-4f));
        check(w.packAll() == 2, "medkit wraps both", 2.0);
        check(w.bleedLpm() < one * 0.15f, "and the hose closes", w.bleedLpm());
    }

    std::printf("[legs vs hands]\n");
    {
        BodyWounds legs, hands;
        legs.init(adult);
        hands.init(adult);
        legs.hit(HitZone::Leg, WoundKind::Cut, 200.0f);
        hands.hit(HitZone::Hand, WoundKind::Cut, 200.0f);
        check(legs.speedMul() < hands.speedMul() - 0.04f,
              "a bad leg costs the stride more",
              hands.speedMul() - legs.speedMul());
        check(hands.fineMul() < legs.fineMul() - 0.04f,
              "a bad hand costs the fingers more",
              legs.fineMul() - hands.fineMul());
    }

    std::printf("[exsanguination]\n");
    {
        BodyWounds w;
        w.init(light);
        w.hit(HitZone::Neck, WoundKind::Stab, 400.0f);
        w.hit(HitZone::Neck, WoundKind::Cut, 400.0f);
        run(w, 90.0f);
        check(!w.alive() || w.blood01() < 0.55f,
              "an open neck empties a light body, blood01", w.blood01());
        check(!w.conscious(), "and they are not upright",
              w.conscious() ? 1.0 : 0.0);
        check(w.speedMul() < 0.55f, "the legs have nothing left", w.speedMul());
    }

    std::printf("[limp]\n");
    {
        BodyWounds L, R, empty;
        L.init(adult);
        R.init(adult);
        empty.init(adult);
        L.hit(HitZone::Leg, WoundKind::Cut, 240.0f, -1);
        R.hit(HitZone::Leg, WoundKind::Cut, 240.0f,  1);
        check(L.limp() > 0.20f, "a femoral is a limp", L.limp());
        check(L.limpSide() == 0, "left wound, left plant", (double)L.limpSide());
        check(R.limpSide() == 1, "right wound, right plant", (double)R.limpSide());
        check(empty.limp() < 0.04f, "fresh legs do not limp", empty.limp());
        check(empty.limpSide() < 0, "and they have no side", (double)empty.limpSide());
        L.pack(0);
        check(L.limp() < 0.55f, "a bandage eases the limp", L.limp());
    }

    std::printf("[reset]\n");
    {
        BodyWounds w;
        w.init(adult);
        w.hitBullet(HitZone::Body, 900.0f);
        run(w, 5.0f);
        check(w.count() == 1 && w.bloodL() < w.capacityL(),
              "it moved before reset", w.bloodL());
        w.reset();
        check(w.count() == 0, "reset clears wounds", (double)w.count());
        check(std::fabs(w.bloodL() - w.capacityL()) < 1.0e-4f,
              "and fills the bag", w.bloodL());
        check(w.shock() < 1.0e-4f, "and the shock", w.shock());
    }

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
