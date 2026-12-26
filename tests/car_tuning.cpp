// =============================================================================
//  car_tuning.cpp - every step of every part, on every car of the game.
//
//  Drives them. A step must make its own indicator better by enough to be worth
//  the money, must not spoil the others by more than it is allowed to, and all
//  of it together must still be a car: no spin with one key held, no number that
//  is not one. Then a car is given its parts while it drives: gear, revs and
//  speed stay.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\car_tuning.cpp
//        src\vehicle\CarTuning.cpp src\vehicle\Chassis.cpp src\vehicle\VehicleDef.cpp
//        src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp
//        /I src /Fobuild\tobj\ /Fe:build\car_tuning.exe
//    -table prints what every car is and what it becomes; -part <i> <n> takes
//    every n-th car from i on.
// =============================================================================
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>
#include <vector>
#include "../src/vehicle/CarTuning.h"
#include "../src/game/DriveInput.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const std::string& what, double got) {
    if (!ok) { ++g_fail; std::printf("  FAIL  %-60s %g\n", what.c_str(), got); }
}
static bool sane(const CarSheet& s) {
    const float v[] = { s.hp, s.shift, s.final_, s.sprint, s.stop, s.top, s.grip, s.roll, s.mass, s.slide };
    for (float x : v) if (!std::isfinite(x) || x < 0.0f) return false;
    return s.sprint > 0.5f && s.stop > 5.0f && s.top > 50.0f && s.grip > 0.2f;
}

int main(int argc, char** argv) {
    bool table = false;
    int part = 0, parts = 1;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "-table")) table = true;
        if (!std::strcmp(argv[i], "-part") && i + 2 < argc) { part = std::atoi(argv[i + 1]); parts = std::max(1, std::atoi(argv[i + 2])); }
    }
    static constexpr int N = (int)CarKind::Count, S = 2 + kTuneParts * kTuneSteps;     // stock, each step alone, all
    std::vector<CarSheet> sheet((size_t)(N * S));
    auto tuneOf = [](int i) -> CarTune {
        CarTune t;
        if (i == S - 1) for (int p = 0; p < kTuneParts; ++p) t.level[p] = kTuneSteps;
        else if (i > 0) t.set((TunePart)((i - 1) / kTuneSteps), 1 + (i - 1) % kTuneSteps);
        return t;
    };
    std::atomic<int> next{ 0 };
    std::vector<std::thread> crew;
    for (int w = 0; w < 6; ++w) crew.emplace_back([&] {
        for (int i; (i = next++) < N;) {
            if (i % parts != part) continue;
            const CarSetup stock = carSetup((CarKind)i);
            for (int k = 0; k < S; ++k)
                sheet[(size_t)(i * S + k)] = carSheet(tunedSetup(stock, tuneOf(k)), k ? sheet[(size_t)(i * S)].from : 0.0f);
        }
    });
    for (std::thread& t : crew) t.join();

    // The least a step has to be worth on its own indicator, as a share of it.
    static const float worth[kTuneParts] = { 0.025f, 0.03f, 0.004f, 0.006f, 0.03f, 0.015f };
    for (int i = part; i < N; i += parts) {
        const CarSetup stock = carSetup((CarKind)i);
        const std::string name = carName((CarKind)i);
        const CarSheet* s = &sheet[(size_t)(i * S)];
        if (table) {
            std::printf("%-11s", name.c_str());
            for (int p = 0; p < kTuneParts; ++p) {
                std::printf(" |");
                for (int l = 0; l <= kTuneSteps; ++l) { const TuneGauge g = tuneGauge(s[l ? p * kTuneSteps + l : 0], (TunePart)p); std::printf(" %.*f", g.digits, g.value); }
            }
            const CarSheet& a = s[0]; const CarSheet& b = s[S - 1];
            std::printf(" || 0-%.0f %.1f>%.1f top %.0f>%.0f stop %.1f>%.1f g %.2f>%.2f roll %.1f>%.1f slide %.0f>%.0f $", a.from, a.sprint, b.sprint, a.top, b.top, a.stop, b.stop, a.grip, b.grip, a.roll, b.roll, a.slide, b.slide);
            int all = 0; for (int p = 0; p < kTuneParts; ++p) for (int l = 1; l <= kTuneSteps; ++l) all += tunePrice(stock, (TunePart)p, l);
            std::printf("%d\n", all);
        }
        for (int k = 0; k < S; ++k) check(sane(s[k]), name + ": the sheet is a car's, tune " + tuneOf(k).text(), k);
        for (int p = 0; p < kTuneParts; ++p) {
            int paid = 0;
            for (int l = 1; l <= kTuneSteps; ++l) {
                const CarSheet& now = s[p * kTuneSteps + l];
                const TuneGauge a = tuneGauge(l > 1 ? s[p * kTuneSteps + l - 1] : s[0], (TunePart)p), b = tuneGauge(now, (TunePart)p);
                const float gain = (b.value - a.value) / a.value * (a.lessIsBetter ? -1.0f : 1.0f);
                const std::string what = name + ", " + tunePartName((TunePart)p) + " " + std::to_string(l);
                check(gain > worth[p], what + ": its indicator gets better", gain);
                check(now.sprint < s[0].sprint * 1.035f, what + ": not slower off the line", now.sprint - s[0].sprint);
                check(now.stop < s[0].stop * 1.03f, what + ": stops no later", now.stop - s[0].stop);
                check(now.grip > s[0].grip * 0.97f, what + ": holds the corner no worse", now.grip - s[0].grip);
                check(now.slide < std::max(12.0f, s[0].slide + 4.0f), what + ": no spin with a key held", now.slide);
                const int cost = tunePrice(stock, (TunePart)p, l);
                check(cost > paid, what + ": costs more than the step before", cost);
                check(tuneStepName(stock, (TunePart)p, l)[0] != 0, what + ": has a name", 0);
                paid = cost;
            }
        }
        const CarSheet& all = s[S - 1];
        check(all.sprint < 0.97f * s[0].sprint && all.stop < s[0].stop && (all.grip > s[0].grip || all.lorry) && all.roll < s[0].roll, name + ": all of it is a better car", all.sprint / s[0].sprint);
        check(all.slide < std::max(12.0f, s[0].slide + 4.0f), name + ": all of it does not spin", all.slide);

        // No parts at all is the car as it was, to the bit.
        const CarSetup same = tunedSetup(stock, CarTune());
        check(same.ch.mass == stock.ch.mass && same.ch.tyre.mu == stock.ch.tyre.mu && same.pt.engine.peakTorque == stock.pt.engine.peakTorque && same.ch.absFine == 0.0f, name + ": no parts change nothing", 0);

        // The parts go in while it drives.
        Vehicle c;
        c.init((CarKind)i);
        PlayerDrive h;
        DriveKeys k; k.ahead = true;
        auto step = [&] { CarInput in = h.update(1.0f / 60.0f, k, DriveSticks(), DriveSense::of(c)); autoGear(c, in); c.update(1.0f / 60.0f, in); };
        for (int n = 0; n < 240; ++n) step();
        const float v = c.speed(), rpm = c.pt().engine().rpm();
        const int gear = c.pt().gear();
        c.retune(tunedSetup(stock, tuneOf(S - 1)));
        check(c.speed() == v && c.pt().engine().rpm() == rpm && c.pt().gear() == gear, name + ": parts on the move keep the speed, the revs and the gear", c.pt().engine().rpm() - rpm);
        float jump = 0.0f, y = c.position().y;
        for (int n = 0; n < 120; ++n) { step(); jump = std::max(jump, std::fabs(c.position().y - y)); y = c.position().y; }
        check(c.speed() > v && jump < 0.02f, name + ": ... and it drives on without a hop", jump);
    }

    CarTune t, u;
    check(t.stock() && t.read("1 0 3 0 0 2") && t.at(TunePart::Brakes) == 3 && !t.stock() && u.read(t.text().c_str()) && u == t, "a tune is written and read back", 0);
    check(!u.read("1 0 4 0 0 2") && u.stock() && !u.read("1 0") && !u.read("") && !u.read("1 0 3 0 0 2 1") && !u.read("x"), "nonsense is a car without parts", 0);
    std::printf(g_fail ? "%d FAILED\n" : "all passed\n", g_fail);
    return g_fail != 0;
}
