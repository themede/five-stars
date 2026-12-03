// =============================================================================
//  garage.cpp - does the car you left come back with the same dents?
//
//  A safehouse garage is a cupboard, not a shop. These checks are numbers:
//  a hanging nose is not a store, a full bay refuses, a snapshot keeps the
//  wreck, and you have to leave before the next press counts.
//
//  Build (from the repo root, inside a VS x64 developer prompt):
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\garage.cpp ^
//         src\game\Garage.cpp /Fobuild\tobj\gar_ /Fe:build\garage.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/game/Garage.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.3f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-52s %.3f\n", what, got);
}

static GarageCar seated(const SafeGarage& g, int kind, float wreck, int paint) {
    GarageCar c;
    c.pos   = g.booth().center;
    c.yaw   = g.booth().yaw;
    c.speed = 0.15f;
    c.halfL = 2.0f;
    c.halfW = 0.85f;
    c.kind  = kind;
    c.wreck = wreck;
    c.paint = paint;
    return c;
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    GarageBooth bay;
    bay.center = Vec3(0.0f, 1.3f, 0.0f);
    bay.half   = Vec3(3.2f, 1.5f, 5.2f);
    bay.yaw    = 0.0f;

    std::printf("[empty bay]\n");
    SafeGarage g;
    g.cfg.slots = 3;
    g.reset();
    g.setBooth(bay);
    Vec3 outside(40.0f, 0.5f, 0.0f);
    g.sense(1.0f / 60.0f, nullptr, outside, true);
    check(g.phase() == GaragePhase::Idle, "outside is idle", (double)g.phase());
    check(g.filled() == 0, "nothing stored", (double)g.filled());
    check(!g.canTake() && !g.canStore(), "no action on the street", 0.0);

    std::printf("[a hanging nose]\n");
    GarageCar nose = seated(g, 1, 0.4f, 2);
    nose.pos.z = 4.0f;
    g.sense(1.0f / 60.0f, &nose, nose.pos, false);
    check(g.carInside(nose), "centre is in", nose.pos.z);
    check(!g.carFullyInside(nose), "a corner is still out", nose.pos.z);
    check(g.deny() == GarageDeny::NotSeated, "store is not seated",
          (double)g.deny());
    check(!g.store(nose), "so store fails", 0.0);

    std::printf("[too fast]\n");
    GarageCar hot = seated(g, 1, 0.2f, 0);
    hot.speed = 9.0f;
    g.sense(1.0f / 60.0f, &hot, hot.pos, false);
    check(g.deny() == GarageDeny::TooFast, "rolling through is too fast",
          hot.speed);
    check(!g.canStore(), "and is not ready", 0.0);

    std::printf("[store and remember]\n");
    SafeGarage shop;
    shop.cfg.slots = 3;
    shop.reset();
    shop.setBooth(bay);
    GarageCar sports = seated(shop, 2, 0.62f, 5);
    shop.sense(1.0f / 60.0f, &sports, sports.pos, false);
    check(shop.canStore(), "a seated wreck can store", 1.0);
    check(shop.store(sports), "store takes it", 1.0);
    check(shop.filled() == 1, "one slot filled", (double)shop.filled());
    check(shop.phase() == GaragePhase::Busy, "the bay is busy after a store",
          (double)shop.phase());
    check(!shop.store(sports), "a second press in the same visit fails", 0.0);

    GarageCar ghost = sports;
    ghost.pos = Vec3(50.0f, 0.5f, 0.0f);
    shop.sense(1.0f / 60.0f, &ghost, ghost.pos, true);
    check(shop.phase() == GaragePhase::Idle, "leaving frees the bay",
          (double)shop.phase());
    check(shop.filled() == 1, "the car is still in the cupboard",
          (double)shop.filled());
    check(std::fabs(shop.slot(0).wreck - 0.62f) < 0.001f,
          "the wreck number survived", shop.slot(0).wreck);
    check(shop.slot(0).kind == 2 && shop.slot(0).paint == 5,
          "kind and paint survived", (double)shop.slot(0).kind);

    std::printf("[take it back]\n");
    Vec3 pad = shop.booth().center;
    shop.sense(1.0f / 60.0f, nullptr, pad, true);
    check(shop.canTake(), "on foot in the bay, you can take", 1.0);
    GarageCar back;
    check(shop.takeLast(back), "take returns the snapshot", 1.0);
    check(back.kind == 2 && back.paint == 5, "same car", (double)back.kind);
    check(std::fabs(back.wreck - 0.62f) < 0.001f, "same dents", back.wreck);
    check(shop.filled() == 0, "the cupboard is empty again",
          (double)shop.filled());
    check(shop.phase() == GaragePhase::Busy, "take also holds the bay",
          (double)shop.phase());

    std::printf("[three cars, then full]\n");
    SafeGarage lot;
    lot.cfg.slots = 3;
    lot.reset();
    lot.setBooth(bay);
    for (int i = 0; i < 3; ++i) {
        GarageCar c = seated(lot, i, 0.10f * (float)(i + 1), i);
        lot.sense(1.0f / 60.0f, &c, c.pos, false);
        check(lot.store(c), "store another", (double)i);
        c.pos = Vec3(40.0f, 0.5f, (float)i);
        lot.sense(1.0f / 60.0f, &c, c.pos, true);
    }
    check(lot.filled() == 3, "three stored", (double)lot.filled());
    GarageCar extra = seated(lot, 9, 0.1f, 0);
    lot.sense(1.0f / 60.0f, &extra, extra.pos, false);
    check(lot.deny() == GarageDeny::Full, "a fourth is full",
          (double)lot.deny());
    check(!lot.store(extra), "and store refuses", 0.0);

    std::printf("[last in, first out]\n");
    lot.sense(1.0f / 60.0f, nullptr, pad, true);
    GarageCar last;
    check(lot.takeLast(last), "pop the last one", 1.0);
    check(last.kind == 2, "that was the third car stored", (double)last.kind);
    last.pos = Vec3(40, 0, 0);
    lot.sense(1.0f / 60.0f, nullptr, last.pos, true);
    lot.sense(1.0f / 60.0f, nullptr, pad, true);
    check(lot.takeLast(last) && last.kind == 1, "then the second",
          (double)last.kind);

    std::printf("[take from a seat is refused]\n");
    SafeGarage seat;
    seat.cfg.slots = 2;
    seat.reset();
    seat.setBooth(bay);
    GarageCar one = seated(seat, 4, 0.2f, 1);
    seat.sense(1.0f / 60.0f, &one, one.pos, false);
    seat.store(one);
    one.pos = Vec3(40, 0, 0);
    seat.sense(1.0f / 60.0f, &one, one.pos, true);
    GarageCar still = seated(seat, 0, 0.0f, 0);
    seat.sense(1.0f / 60.0f, &still, still.pos, false);
    GarageCar dummy;
    check(!seat.takeLast(dummy), "cannot take while seated", 0.0);
    check(seat.deny() == GarageDeny::NeedFoot, "deny is need foot",
          (double)seat.deny());

    std::printf("[demo] sports in, hatchback in, sports back out\n");
    SafeGarage demo;
    demo.cfg.slots = 3;
    demo.reset();
    demo.setBooth(bay);
    GarageCar a = seated(demo, 2, 0.55f, 3);
    demo.sense(1.0f / 60.0f, &a, a.pos, false);
    demo.store(a);
    std::printf("  stored kind %d  wreck %.0f%%  paint %d  slots %d/%d\n",
                a.kind, a.wreck * 100.0f, a.paint, demo.filled(), demo.capacity());
    a.pos = Vec3(30, 0, 0);
    demo.sense(1.0f / 60.0f, &a, a.pos, true);
    GarageCar b = seated(demo, 0, 0.10f, 1);
    demo.sense(1.0f / 60.0f, &b, b.pos, false);
    demo.store(b);
    std::printf("  stored kind %d  wreck %.0f%%  slots %d/%d\n",
                b.kind, b.wreck * 100.0f, demo.filled(), demo.capacity());
    b.pos = Vec3(30, 0, 0);
    demo.sense(1.0f / 60.0f, nullptr, b.pos, true);
    demo.sense(1.0f / 60.0f, nullptr, pad, true);
    GarageCar out;
    demo.takeLast(out);
    std::printf("  took   kind %d  wreck %.0f%%  paint %d  left %d\n",
                out.kind, out.wreck * 100.0f, out.paint, demo.filled());
    check(out.kind == 0 && std::fabs(out.wreck - 0.10f) < 0.001f,
          "last-in hatchback comes out first", (double)out.kind);

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
