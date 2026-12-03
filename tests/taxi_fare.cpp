// =============================================================================
//  taxi_fare.cpp - will a cab stop, and does the meter tell the truth?
//
//  A hail nobody hears, a driver that takes a three-star fare, a skip that
//  is cheaper than finishing the ride: those are invisible in a screenshot
//  and they are the whole of this module. They are numbers, so they are
//  tested as numbers. The printed ride at the end is the demo.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /c tests\taxi_fare.cpp
//        /Fobuild\tobj\taxi_fare.obj
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /c src\game\Taxi.cpp
//        /Fobuild\tobj\Taxi_mod.obj
//    cl /nologo build\tobj\taxi_fare.obj build\tobj\Taxi_mod.obj
//        /Fe:build\taxi_fare.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include <cstring>
#include "../src/game/Taxi.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-52s %.4f\n", what, got);
}

static TaxiCab cabAt(int id, const Vec3& p, bool free = true, bool wrecked = false) {
    TaxiCab c;
    c.id = id;
    c.pos = p;
    c.yaw = 0.0f;
    c.free = free;
    c.wrecked = wrecked;
    return c;
}

static void directory(Taxi& t) {
    t.addStop("hospital", Vec3(40.0f, 0.0f, 8.0f), 5.0f);
    t.addStop("station",  Vec3(-22.0f, 0.0f, 36.0f), 5.0f);
    t.addStop("docks",    Vec3(6.0f, 0.0f, -42.0f), 5.0f);
}

static void runDrive(Taxi& t, TaxiCab& cab, float seconds, float dt = 1.0f / 30.0f) {
    const int n = (int)std::ceil(seconds / dt);
    for (int i = 0; i < n; ++i)
        t.drive(dt, cab.pos, cab.yaw);
}

// ---------------------------------------------------------------------------
static void testRefuse() {
    std::printf("[a cab that will not stop]\n");
    Taxi t;
    directory(t);
    TaxiCab none[1] = { cabAt(1, Vec3(80.0f, 0, 0)) };
    check(t.hail(Vec3(0, 0, 0), none, 1, -1, 0, 40.0f) == TaxiRefuse::NoCab,
          "a cab past hail range is no cab", 1.0);
    check(t.phase() == TaxiPhase::Refused, "and the phase says so",
          (double)t.phase());

    t.reset();
    TaxiCab here[1] = { cabAt(1, Vec3(4.0f, 0, 2.0f)) };
    const TaxiRefuse hot = t.hail(Vec3(0, 0, 0), here, 1, -1, 4, 40.0f);
    check(hot == TaxiRefuse::TooHot, "four stars is too hot", (double)hot);
    const TaxiRefuse broke = t.hail(Vec3(0, 0, 0), here, 1, -1, 0, 1.00f);
    check(broke == TaxiRefuse::Broke, "a dollar will not cover the flag", (double)broke);

    TaxiCab busy[1] = { cabAt(2, Vec3(3.0f, 0, 1.0f), false) };
    t.reset();
    check(t.hail(Vec3(0, 0, 0), busy, 1, -1, 0, 40.0f) == TaxiRefuse::NoCab,
          "an occupied cab is not hailed", 1.0);

    TaxiCab wreck[1] = { cabAt(3, Vec3(3.0f, 0, 1.0f), true, true) };
    t.reset();
    check(t.hail(Vec3(0, 0, 0), wreck, 1, -1, 0, 40.0f) == TaxiRefuse::NoCab,
          "a wreck is not hailed", 1.0);
}

// ---------------------------------------------------------------------------
static void testNoDest() {
    std::printf("[nowhere to go]\n");
    Taxi t;
    t.addStop("here", Vec3(1.0f, 0, 1.0f), 5.0f);
    TaxiCab c[1] = { cabAt(1, Vec3(3, 0, 0)) };
    check(t.hail(Vec3(0, 0, 0), c, 1, -1, 0, 40.0f) == TaxiRefuse::NoDest,
          "a stop on this kerb is not a ride", (double)t.refuse());
}

// ---------------------------------------------------------------------------
static void testHailAndBoard() {
    std::printf("[wave, they come, you sit]\n");
    Taxi t;
    directory(t);
    TaxiCab c[1] = { cabAt(7, Vec3(16.0f, 0, 4.0f)) };
    const Vec3 wave(0, 0, 0);
    const TaxiRefuse ok = t.hail(wave, c, 1, t.findStop("hospital"), 0, 80.0f);
    check(ok == TaxiRefuse::None, "a free cab in range stops", (double)ok);
    check(t.phase() == TaxiPhase::Hailing, "first they come to you",
          (double)t.phase());
    check(t.cabId() == 7, "the hired id is the cab we waved at", (double)t.cabId());
    check(std::strcmp(t.destName(), "hospital") == 0, "hospital is the dest", 1.0);

    runDrive(t, c[0], 4.0f);
    check(t.phase() == TaxiPhase::Boarding, "then they wait at the wave",
          (double)t.phase());
    check(t.desiredSpeed() < 0.01f, "and they hold still for the door",
          t.desiredSpeed());
    check(lengthXZ(c[0].pos - wave) <= t.cfg.stopRadius + 0.05f,
          "parked inside the stop radius, m", lengthXZ(c[0].pos - wave));

    check(!t.board(Vec3(20.0f, 0, 0)), "sitting from across the street fails", 0.0);
    check(t.board(wave), "sitting at the cab works", 1.0);
    check(t.phase() == TaxiPhase::Riding, "the meter is live", (double)t.phase());
    check(t.seated(), "seated is the ride", 1.0);
    check(std::fabs(t.meter() - t.cfg.flagDrop) < 1.0e-4f,
          "the flag is on the glass, $", t.meter());
}

// ---------------------------------------------------------------------------
static void testMeterAndArrive() {
    std::printf("[the meter is distance and time]\n");
    Taxi t;
    directory(t);
    TaxiCab c[1] = { cabAt(1, Vec3(2.0f, 0, 1.0f)) };
    t.hail(Vec3(0, 0, 0), c, 1, t.findStop("hospital"), 0, 80.0f);
    runDrive(t, c[0], 2.0f);
    t.board(Vec3(0, 0, 0));

    const float before = t.meter();
    runDrive(t, c[0], 0.5f);
    check(t.meter() > before, "rolling raises the meter, $", t.meter() - before);
    check(t.travelled() > 1.0f, "and the odometer moved, m", t.travelled());

    // A jam: same pose, wheels not turning. Waiting is dearer than rolling.
    const float jammed = t.meter();
    t.update(2.0f, c[0].pos, false);
    const float waitAdd = t.meter() - jammed;
    check(waitAdd > t.cfg.perSecWait * 1.8f,
          "two seconds in a jam is waiting money, $", waitAdd);

    runDrive(t, c[0], 8.0f);
    check(t.phase() == TaxiPhase::Arrived, "the hospital kerb ends the ride",
          (double)t.phase());
    check(t.progress() > 0.95f, "progress is the trip, not a guess", t.progress());
    check(t.meter() > t.cfg.flagDrop, "the fare is more than the flag, $", t.meter());

    float cash = 3.00f;
    check(!t.pay(cash), "three dollars is not enough", cash);
    cash = 80.0f;
    const float fare = t.meter();
    check(t.pay(cash), "eighty covers it", fare);
    check(std::fabs(cash - (80.0f - fare)) < 1.0e-3f, "cash is the fare lighter, $", cash);
    check(t.phase() == TaxiPhase::Idle, "paid closes the contract", (double)t.phase());
    check(std::fabs(t.lastFare() - fare) < 1.0e-4f, "last fare remembers it, $", t.lastFare());
}

// ---------------------------------------------------------------------------
static void testSkip() {
    std::printf("[skip-journey is the warp]\n");
    Taxi t;
    directory(t);
    TaxiCab c[1] = { cabAt(1, Vec3(2.0f, 0, 0)) };
    t.hail(Vec3(0, 0, 0), c, 1, t.findStop("docks"), 0, 200.0f);
    runDrive(t, c[0], 2.0f);
    t.board(Vec3(0, 0, 0));
    runDrive(t, c[0], 0.4f);

    const float rideOn = t.meter();
    const float skipAt = t.skipFare();
    check(skipAt > rideOn, "skip costs more than sitting here, $", skipAt - rideOn);

    float poor = skipAt - 0.50f;
    Vec3 at;
    check(!t.skip(poor, at), "short of the surcharge stays put", poor);
    check(t.phase() == TaxiPhase::Riding, "and the ride is still live",
          (double)t.phase());

    float cash = 200.0f;
    check(t.skip(cash, at), "the warp takes the surcharge", skipAt);
    check(std::fabs(at.z - (-42.0f)) < 0.01f, "you appear at the docks, z", at.z);
    check(t.phase() == TaxiPhase::Idle, "skip closes the fare", (double)t.phase());
    check(cash < 200.0f - rideOn, "and it was dearer than the meter so far, $",
          200.0f - cash);
}

// ---------------------------------------------------------------------------
static void testCancelAndBusy() {
    std::printf("[wave them off, do not hail twice]\n");
    Taxi t;
    directory(t);
    TaxiCab c[1] = { cabAt(1, Vec3(10.0f, 0, 0)) };
    t.hail(Vec3(0, 0, 0), c, 1, -1, 0, 50.0f);
    t.cancel();
    check(t.phase() == TaxiPhase::Idle, "cancel before sitting is free",
          (double)t.phase());
    check(t.cabId() < 0, "and no cab is held", (double)t.cabId());

    t.hail(Vec3(0, 0, 0), c, 1, -1, 0, 50.0f);
    check(t.hail(Vec3(0, 0, 0), c, 1, -1, 0, 50.0f) == TaxiRefuse::Busy,
          "a second wave during a fare is busy", 1.0);
    check(t.phase() == TaxiPhase::Hailing, "busy does not drop the first cab",
          (double)t.phase());
}

// ---------------------------------------------------------------------------
static void testCycleAndWaypoints() {
    std::printf("[a new dest, a bent route]\n");
    Taxi t;
    directory(t);
    TaxiCab c[1] = { cabAt(1, Vec3(3.0f, 0, 1.0f)) };
    t.hail(Vec3(0, 0, 0), c, 1, t.findStop("hospital"), 0, 50.0f);
    check(t.cycleDest(1, Vec3(0, 0, 0)), "the directory turns", 1.0);
    check(t.destIndex() != t.findStop("hospital"), "and it left the hospital",
          (double)t.destIndex());

    runDrive(t, c[0], 2.0f);
    t.board(Vec3(0, 0, 0));
    const Vec3 via[2] = { Vec3(8.0f, 0, 12.0f), Vec3(18.0f, 0, 10.0f) };
    t.setWaypoints(via, 2);
    check(t.remain() > lengthXZ(t.destPos() - c[0].pos) - 0.01f,
          "waypoints make the remain the long way, m", t.remain());
}

// ---------------------------------------------------------------------------
static void testQuoteStarsTwo() {
    std::printf("[two stars still stop]\n");
    Taxi t;
    directory(t);
    TaxiCab c[1] = { cabAt(1, Vec3(4.0f, 0, 0)) };
    const TaxiRefuse two = t.hail(Vec3(0, 0, 0), c, 1, -1, 2, 40.0f);
    check(two == TaxiRefuse::None, "two stars is still a ride", (double)two);
    check(t.phase() == TaxiPhase::Hailing, "and they are coming", (double)t.phase());
    check(t.quote() > t.cfg.flagDrop, "the quote is flag plus the hop, $", t.quote());
}

// ---------------------------------------------------------------------------
static void demoRide() {
    std::printf("\n[demo ride]\n");
    Taxi t;
    directory(t);
    TaxiCab cab = cabAt(1, Vec3(12.0f, 0, 3.0f));
    float cash = 240.0f;
    const Vec3 wave(0, 0, 0);
    TaxiRefuse r = t.hail(wave, &cab, 1, t.findStop("hospital"), 0, cash);
    std::printf("  waved  dest=%s  refuse=%s  cash=$%.2f\n",
                t.destName(), taxiRefuseName(r), cash);

    int frames = 0;
    while (t.phase() == TaxiPhase::Hailing && frames < 400) {
        t.drive(1.0f / 30.0f, cab.pos, cab.yaw);
        ++frames;
    }
    std::printf("  approached in %.2f s  phase=%s  cab=(%.1f, %.1f)\n",
                frames / 30.0f, taxiPhaseName(t.phase()), cab.pos.x, cab.pos.z);

    if (!t.board(wave)) {
        std::printf("  FAIL  could not board\n");
        ++g_fail;
        return;
    }
    std::printf("  boarded  meter=$%.2f  quote was $%.2f\n", t.meter(), t.quote());

    frames = 0;
    while (t.phase() == TaxiPhase::Riding && frames < 1200) {
        t.drive(1.0f / 30.0f, cab.pos, cab.yaw);
        ++frames;
    }
    std::printf("  arrived %s in %.2f s  meter=$%.2f  travelled=%.1f m\n",
                t.destName(), frames / 30.0f, t.meter(), t.travelled());
    std::printf("  prompt: %s\n", t.prompt());

    const float fare = t.meter();
    if (!t.pay(cash)) {
        std::printf("  FAIL  could not pay $%.2f from $%.2f\n", fare, cash);
        ++g_fail;
        return;
    }
    std::printf("  paid $%.2f  pocket $%.2f  phase=%s\n",
                fare, cash, taxiPhaseName(t.phase()));
}

int main() {
    testRefuse();
    testNoDest();
    testHailAndBoard();
    testMeterAndArrive();
    testSkip();
    testCancelAndBusy();
    testCycleAndWaypoints();
    testQuoteStarsTwo();
    demoRide();

    if (g_fail) {
        std::printf("\n%d FAILED\n", g_fail);
        return 1;
    }
    std::printf("\nall taxi checks passed\n");
    return 0;
}
