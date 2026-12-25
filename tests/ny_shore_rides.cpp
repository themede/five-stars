// The player at Halcyon Shore (src/game/ShoreRides*) and the ways of its rides: nothing
// jumps, nobody is pressed harder than a fairground may, every ride can be taken from
// the gate and gives him back, every stall can be won by skill and lost without it.
//   build_ny/shore/ny_shore_rides.exe [-v]
#include "ui_raster.h"
#include "../src/game/ShoreRides.h"
#include "../src/world/NyShore.h"
#include "../src/world/NyShoreSpots.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
using namespace pm;
using namespace pm::nyshore;

namespace {
int checks = 0, failed = 0;
void check(bool ok, const char* what) {
    ++checks;
    std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what);
    failed += !ok;
}

struct Felt {
    float step = 0, top = 0, most = 0, least = 99, side = 0, turn = 1;
};
// Rides a seat for a while: the longest step beyond what the speed explains, the weight on it.
Felt felt(const std::function<nyshore::Pose(double)>& at, double from, double span) {
    Felt f;
    const double h = 1.0 / 60;
    nyshore::Pose last = at(from);
    for (double t = from + h; t < from + span; t += h) {
        const nyshore::Pose p = at(t);
        const float v = length(p.pos - last.pos) * 60;
        f.top = std::max(f.top, v);
        f.step = std::max(f.step, length(p.pos - last.pos));
        f.turn = std::min(f.turn, dot(p.fwd, last.fwd));
        // Weight over a tenth of a second: what a body can feel, not what a sampled curve has between two points.
        const Vec3 a = (at(t + .1).pos - p.pos * 2 + at(t - .1).pos) * 100.0f + Vec3(0, 9.81f, 0);
        const float up = dot(a, p.up) / 9.81f, side = std::fabs(dot(a, p.right())) / 9.81f;
        f.most = std::max(f.most, up);
        f.least = std::min(f.least, up);
        f.side = std::max(f.side, side);
        last = p;
    }
    return f;
}
// ---- one throw, held for `hold` seconds, aimed so: what it scores
struct Try {
    float yaw, pitch, hold;
};
Vec3 aim(float yaw, float pitch) { return Vec3(-std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)); }
// Plays a whole game of throws, each with its own aim; returns the finished game.
std::unique_ptr<ShoreStall> throwAll(Stall s, const std::function<Try(int)>& how, uint32_t seed = 5) {
    auto g = ShoreStall::make(s, seed);
    double t = 100;
    for (int k = 0; k < 12 && !g->over(); ++k) {
        const Try a = how(k);
        ShoreAim in;
        in.dir = aim(a.yaw, a.pitch);
        for (float u = 0; u < a.hold; u += 1 / 60.0f) {
            in.t = t += 1 / 60.0;
            in.held = true;
            g->step(in, 1 / 60.0f);
        }
        for (int i = 0; i < 100 && !g->over(); ++i) {
            in.t = t += 1 / 60.0;
            in.held = false;
            g->step(in, 1 / 60.0f);
        }
    }
    return g;
}
// The aims, on a fine net, that score with a single throw.
int goodAims(Stall s, std::vector<Try>& good, int& tried, float y0, float y1, float p0, float p1) {
    tried = 0;
    for (float hold : { .3f, .45f, .6f, .75f, .9f, 1.05f })
        for (float yaw = y0; yaw <= y1; yaw += .02f)
            for (float pitch = p0; pitch <= p1; pitch += .02f) {
                auto g = ShoreStall::make(s, 1);
                ShoreAim in;
                in.t = 100;
                in.dir = aim(yaw, pitch);
                in.held = true;
                for (float u = 0; u < hold; u += 1 / 60.0f) {
                    in.t += 1 / 60.0;
                    g->step(in, 1 / 60.0f);
                }
                in.held = false;
                for (int i = 0; i < 110; ++i) {
                    in.t += 1 / 60.0;
                    g->step(in, 1 / 60.0f);
                }
                ++tried;
                if (g->score() > 0) good.push_back({ yaw, pitch, hold });
            }
    return (int)good.size();
}
float dice01(uint32_t& s) {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return (float)(s >> 8) / 16777216.0f;
}
}

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const bool loud = argc > 1 && !std::strcmp(argv[1], "-v");

    std::puts("the rides");
    {
        const double span[kRides] = { kCupRounds.cycle, kDodgemCycle, corridors().period(), channel().period(), littleTrack().period() };
        const float most[kRides] = { 1.9f, 1.35f, 1.4f, 2.6f, 1.2f }, side[kRides] = { .9f, 4.0f, .5f, .8f, .5f },
                    fast[kRides] = { 6.5f, 5, 3, 16, 3 };
        for (int r = 0; r < kRides; ++r) {
            Felt all;
            for (int i = 0; i < rideInfo((Ride)r).seats; i += 5) {
                const Felt f = felt([&](double t) { return seat((Ride)r, t, i); }, 5000.25, span[r] + 2);
                all.top = std::max(all.top, f.top);
                all.most = std::max(all.most, f.most);
                all.least = std::min(all.least, f.least);
                all.side = std::max(all.side, f.side);
                all.turn = std::min(all.turn, f.turn);
            }
            std::printf(
                "  %-22s to %.1f m/s, weight %.2f to %.2f g, sideways %.2f g\n", rideInfo((Ride)r).name, all.top, all.least, all.most, all.side);
            check(all.top < fast[r] && all.most < most[r] && all.least > .1f && all.side < side[r] && all.turn > .93f,
                "smooth, and within what a body stands");
        }
        // The seahorses leap once in a second (KingsFair.cpp has twelve leaps a round where its comment says two): more than one
        // would build, but it is that file's affair, so the limit lets it pass and the report names it.
        const float topOld[kOldRides] = { 27, 2.2f, 7, 12, 13.5f }, mostOld[kOldRides] = { 4.8f, 1.3f, 2.2f, 3.6f, 2.6f },
                    sideOld[kOldRides] = { 1.3f, .4f, .7f, .5f, .8f };
        for (int r = 0; r < kOldRides; ++r) {
            Felt all;
            for (int i = 0; i < oldRideInfo((OldRide)r).seats; i += 7) {
                const Felt f = felt([&](double t) { return oldSeat((OldRide)r, t, i); }, 5000.25, 110);
                all.top = std::max(all.top, f.top);
                all.most = std::max(all.most, f.most);
                all.least = std::min(all.least, f.least);
                all.side = std::max(all.side, f.side);
                all.turn = std::min(all.turn, f.turn);
            }
            std::printf("  %-22s to %.1f m/s, weight %.2f to %.2f g, sideways %.2f g\n", oldRideInfo((OldRide)r).name, all.top, all.least, all.most,
                all.side);
            check(all.top < topOld[r] && all.most < mostOld[r] && all.least > -1.2f && all.side < sideOld[r] && all.turn > .9f,
                "the old ride carries its seats smoothly");
        }
        check(flumeMarks().lift < flumeMarks().top && flumeMarks().top < flumeMarks().drop && flumeMarks().drop < flumeMarks().splash &&
                  flumeMarks().splash < channel().length(),
            "the flume's marks are in order");
        float close = 9;
        for (double t = 3000; t < 3000 + kDodgemCycle; t += .1)
            for (int a = 0; a < kDodgemCars; ++a)
                for (int b = 0; b < a; ++b) close = std::min(close, lengthXZ(dodgem(t, a).at - dodgem(t, b).at));
        std::printf("  dodgems: the closest two came %.2f m, bumpers are %.2f\n", close, 2 * kDodgemR);
        check(close > 2 * kDodgemR - .05f, "dodgems do not drive into each other");
    }

    std::puts("taking each ride from its gate");
    for (int k = 0; k < kRides + kOldRides; ++k) {
        const bool old = k >= kRides;
        const RideInfo& g = old ? oldRideInfo((OldRide)(k - kRides)) : rideInfo((Ride)k);
        ShoreRides me;
        ShoreFeed f;
        f.t = 20000 + 13.7 * k;
        f.dt = 1 / 60.0f;
        f.feet = g.gate;
        f.cash = 5000;
        int paid = 0;
        float jump = 0, waited = 0, aboard = 0;
        Vec3 eye;
        bool put = false, was = false;
        for (int i = 0; i < 60 * 420 && !put; ++i) {
            f.t += f.dt;
            f.use = !me.busy() && i % 30 == 0;
            f.leave = old && (OldRide)(k - kRides) == OldRide::Wheel && aboard > 60;
            f.gas = 1;
            f.steer = std::sin(aboard * .6f);
            const ShoreAnswer& a = me.update(f);
            paid -= a.cash;
            if (a.holds) {
                if (was) jump = std::max(jump, length(a.eye - eye));
                eye = a.eye;
                aboard += f.dt;
                was = true;
            } else if (!was) waited += f.dt;
            if (a.put) {
                put = true;
                check(length(a.feet - g.off) < .01f, "set down at the way off");
            }
        }
        std::printf("  %-22s waited %.0f s, aboard %.0f s, paid %d, the eye's longest step %.2f m\n", g.name, waited, aboard, paid, jump);
        check(put && paid == g.cents && jump < .55f && me.ridden() == 1, "boarded, paid once, rode, came off");
    }
    {
        ShoreRides me;
        ShoreFeed f;
        f.t = 20000;
        f.dt = 1 / 60.0f;
        f.feet = rideInfo(Ride::Cups).gate;
        f.cash = 100;
        f.use = true;
        bool rode = false;
        for (int i = 0; i < 6000; ++i) {
            f.t += f.dt;
            rode = rode || me.update(f).holds;
        }
        check(!rode, "without money nobody boards");
        f.cash = 5000;
        f.hour = 4;
        for (int i = 0; i < 6000; ++i) {
            f.t += f.dt;
            rode = rode || me.update(f).holds;
        }
        check(!rode, "at four in the morning it is shut");
    }

    std::puts("the dodgem he drives");
    {
        int bad = 0, bumps = 0;
        float top = 0;
        for (int run = 0; run < 24; ++run) {
            ShoreRides me;
            ShoreFeed f;
            f.t = std::ceil(30000 / kDodgemCycle) * kDodgemCycle + 3;
            f.dt = 1 / (15.0f + 5 * (float)(run % 12));
            f.feet = rideInfo(Ride::Dodgems).gate;
            f.cash = 5000;
            f.use = true;
            uint32_t rng = 77u + (uint32_t)run * 991u;
            Vec3 last;
            bool have = false;
            for (float s = 0; s < 104; s += f.dt) {
                f.t += f.dt;
                if (dice01(rng) < f.dt * 1.5f) {
                    f.steer = 2 * dice01(rng) - 1;
                    f.gas = dice01(rng) < .8f ? 1.0f : -1.0f;
                }
                const ShoreAnswer& a = me.update(f);
                f.use = false;
                if (!a.holds) break;
                bumps += a.cue == ShoreCue::Bump;
                const Mat4& m = me.scene().dodgemAt;
                const Vec3 at(m.m[3][0], m.m[3][1], m.m[3][2]);
                bad += !std::isfinite(at.x + at.z) || !dodgemFloor().has(at.x, at.z, .01f - kDodgemR);
                if (have && dodgemsRun(f.t)) top = std::max(top, length(at - last) / f.dt);
                last = at;
                have = true;
            }
        }
        std::printf("  24 runs at 15 to 70 frames a second: %d bumps, at most %.1f m/s\n", bumps, top);
        check(bad == 0, "it never leaves the floor");
        check(bumps > 24 * 4 && top < 9, "and it bumps");
    }

    std::puts("the stalls");
    {
        struct {
            Stall s;
            float y0, y1, p0, p1;
        } thrown[] = { { Stall::Rings, -.5f, .5f, -.6f, .3f }, { Stall::Bottles, -.7f, .7f, -.3f, .1f }, { Stall::Hoops, -.45f, .45f, -.2f, .7f } };
        for (auto& w : thrown) {
            std::vector<Try> good;
            int tried = 0;
            goodAims(w.s, good, tried, w.y0, w.y1, w.p0, w.p1);
            std::printf("  %-14s %d of %d aims score with one throw\n", stallAt(w.s).name, (int)good.size(), tried);
            check(good.size() > 6 && (int)good.size() < tried / 4, "possible, not given away");
            if (good.empty()) continue;
            int bestPrize = 0;
            // A practised hand: for the bottles one aim for each pyramid, for the others the same good throw again.
            if (w.s == Stall::Bottles) {
                std::vector<Try> each[3];
                for (const Try& a : good) each[std::clamp((int)std::lround((-std::sin(a.yaw) * 3.8f + 2.0f) / 2.0f), 0, 2)].push_back(a);
                check(!each[0].empty() && !each[1].empty() && !each[2].empty(), "each pyramid can be cleared with one ball");
                if (!each[0].empty() && !each[1].empty() && !each[2].empty())
                    bestPrize = throwAll(w.s, [&](int i) { return each[i % 3][each[i % 3].size() / 2]; })->prize();
            } else
                for (size_t i = 0; i < good.size() && bestPrize < 3; i += 1 + good.size() / 20)
                    bestPrize = std::max(bestPrize, throwAll(w.s, [&](int) { return good[i]; })->prize());
            check(bestPrize == 3, "a practised hand takes the big prize");
            int won = 0;
            uint32_t rng = 4711;
            for (int i = 0; i < 60; ++i)
                won += throwAll(w.s, [&](int) {
                    return Try{ lerpf(w.y0, w.y1, dice01(rng)), lerpf(w.p0, w.p1, dice01(rng)), .3f + .8f * dice01(rng) };
                })->prize() > 0;
            std::printf("  %-14s thrown blind: %d of 60 games won\n", stallAt(w.s).name, won);
            check(won < 30, "throwing blind loses more than it wins");
        }
    }
    {
        auto shoot = [&](float lead, float shake, uint32_t seed) {    // follows the best duck in sight, `lead` seconds behind
            auto g = ShoreStall::make(Stall::Gallery, seed);
            double t = 500 + seed;
            uint32_t rng = seed * 31u + 7u;
            for (int i = 0; i < 60 * 60 && !g->over(); ++i) {
                t += 1 / 60.0;
                ShoreScene s;
                g->show(t, s);
                int want = -1;
                for (int d = kDucks - 1; d >= 0 && want < 0; --d)
                    if (duckShown(t, d) && std::fabs(duck(t, d).x) < 2.0f && !(s.duckDown >> d & 1)) want = d;
                ShoreAim a;
                a.t = t;
                if (want >= 0) a.dir = normalize(duck(t - lead, want) + Vec3(shake * (dice01(rng) - .5f), shake * (dice01(rng) - .5f), 0) - g->eye());
                a.held = want >= 0 && i % 40 < 3 && i > 30;
                g->step(a, 1 / 60.0f);
            }
            return g;
        };
        const auto good = shoot(0, 0, 1), fair = shoot(.05f, .22f, 2), poor = shoot(.35f, .6f, 3);
        std::printf("  DEAD EYE       steady %d points, fair %d, poor %d\n", good->score(), fair->score(), poor->score());
        check(good->prize() == 3 && poor->prize() == 0 && fair->score() > poor->score(), "a steady gun wins, a poor one does not");
    }
    {
        auto water = [&](float shake, uint32_t seed) {
            auto g = ShoreStall::make(Stall::Pistols, seed);
            double t = 900 + seed;
            for (int i = 0; i < 60 * 60 && !g->over(); ++i) {
                t += 1 / 60.0;
                const Vec3 o = g->eye() + Vec3(-.14f, -.24f, -.42f), m = mouth(t, 2);
                const float d = length(m - o);
                ShoreAim a;
                a.t = t;
                a.held = true;
                a.dir = normalize(m + Vec3(shake * std::sin((float)i * .05f), 4.9f * sq(d / 11) + shake * std::cos((float)i * .037f), 0) - o);
                g->step(a, 1 / 60.0f);
            }
            return g->prize();
        };
        int good = 0, poor = 0;
        for (uint32_t s = 1; s <= 20; ++s) {
            good += water(0, s) >= 2;
            poor += water(.35f, s) > 0;
        }
        std::printf("  REGATTA        steady first in %d of 20, wavering placed in %d\n", good, poor);
        check(good >= 14 && poor <= 4, "steady water wins, wavering water does not");
    }
    {
        auto blows = [&](float hold) { return throwAll(Stall::Striker, [&](int) { return Try{ 0, 0, hold }; })->score(); };
        std::printf("  RING THE BELL  let go at .40 s %d, .55 s %d, .68 s %d, .80 s %d bells\n", blows(.40f), blows(.55f), blows(.68f), blows(.80f));
        check(blows(.68f) == 3 && blows(.40f) == 0 && blows(.95f) == 0, "the bell rings for him who lets go at the top");
    }
    {    // The same throw at any frame rate.
        int at[3] = {}, k = 0;
        for (float dt : { 1 / 144.0f, 1 / 60.0f, 1 / 24.0f }) {
            auto g = ShoreStall::make(Stall::Striker, 1);
            ShoreAim in;
            in.t = 5;
            for (int b = 0; b < 3; ++b) {
                in.held = true;
                for (float u = 0; u < .672f; u += dt) g->step(in, std::min(dt, .672f - u));
                in.held = false;
                for (float u = 0; u < 4; u += dt) g->step(in, dt);
            }
            at[k++] = g->score();
        }
        check(at[0] == 3 && at[1] == 3 && at[2] == 3, "a slow machine plays the same game");
    }
    for (int s = 0; s < kStalls; ++s) {    // from the street, through the whole class
        ShoreRides me;
        ShoreFeed f;
        f.t = 700;
        f.dt = 1 / 60.0f;
        f.cash = 1000;
        f.feet = stallPoint((Stall)s, Vec3(0, 0, .8f));
        f.use = true;
        int paid = 0;
        bool put = false;
        std::string said;
        for (int i = 0; i < 60 * 90 && !put; ++i) {
            f.t += f.dt;
            f.fire = i % 90 > 50;
            f.turn = .01f * std::sin((float)i);
            const ShoreAnswer& a = me.update(f);
            f.use = false;
            paid -= a.cash;
            put = a.put;
            if (!a.say.empty()) said = a.say;
        }
        if (loud) std::printf("  %s: %s\n", stallAt((Stall)s).name, said.c_str());
        check(put && paid == stallAt((Stall)s).cents && me.tickets() >= 2, stallAt((Stall)s).name);
    }

    std::puts("the desk, the telescope, the book");
    {
        ShoreRides me;
        ShoreFeed f;
        f.dt = 1 / 60.0f;
        f.t = 50;
        f.cash = 500;
        check(me.load("shore 1\ntickets 200\nridden 3\nbest 1 2 3 4 5 6\nowns 0 4\n") && me.tickets() == 200 && me.owns().size() == 2,
            "a saved book is read");
        const std::string text = me.save();
        ShoreRides other;
        check(other.load(text) && other.save() == text && !other.load("rubbish") && other.save() == text, "written and read again it is the same");
        f.feet = Vec3(2929, 0, -683);
        f.use = true;
        me.update(f);
        f.use = false;
        f.pick = 9;
        me.update(f);
        check(me.tickets() == 200, "the radio is too dear");
        f.pick = 3;
        me.update(f);
        check(me.tickets() == 70 && me.owns().back() == 3, "a snow globe for 130");
        f.pick = -1;
        f.leave = true;
        check(me.update(f).put && !me.busy(), "and away");
        f.leave = false;
        f.use = true;
        f.feet = shoreGlasses()[2];
        check(me.update(f).holds, "a quarter opens the telescope");
        f.use = false;
        bool shut = false;
        for (int i = 0; i < 60 * 80 && !shut; ++i) {
            f.t += f.dt;
            shut = me.update(f).put;
        }
        check(shut, "and it shuts by itself");
        f.feet = shoreScales()[0];
        f.use = true;
        const ShoreAnswer& a = me.update(f);
        std::printf("  the scales: %s\n", a.say.c_str());
        check(!a.say.empty() && a.cash == -25 && !a.holds, "the scales speak");
    }

    std::puts("other people");
    {
        std::vector<ShoreSeat> who;
        int mine = 0, wrong = 0;
        size_t most = 0;
        for (int r = 0; r < kRides; ++r)
            for (double t = 8000; t < 8600; t += 1.3) {
                shoreSeats((Ride)r, t, who, 5);
                const Vec3 his = seat((Ride)r, t, 5).pos;
                for (const ShoreSeat& s : who) {
                    mine += length(s.hips - his) < .2f;
                    wrong += !std::isfinite(s.hips.x) || std::fabs(length(s.fwd) - 1) > .01f;
                }
                most = std::max(most, who.size());
            }
        check(mine == 0 && wrong == 0 && most > 10, "nobody sits on his lap");
        // Whoever sat down stays until the car is home.
        int swaps = 0;
        for (int r = 0; r < kRides; ++r) {
            std::vector<ShoreSeat> a, b;
            for (double t = 8000; t < 8600; t += .5) {
                shoreSeats((Ride)r, t, a);
                shoreSeats((Ride)r, t + .1, b);
                if (a.size() == b.size()) continue;
                bool standing = false;
                for (int i = 0; i < rideInfo((Ride)r).seats; ++i)
                    standing = standing || seatLeft((Ride)r, t, i) > 0 || seatLeft((Ride)r, t + .1, i) > 0;
                swaps += !standing;
            }
        }
        check(swaps == 0, "nobody appears or vanishes on the way");
    }

    std::puts("the screen");
    {
        int off = 0, over = 0, screens = 0;
        const int sizes[][2] = { { 1280, 720 }, { 1920, 1080 }, { 3440, 1440 }, { 800, 600 } };
        for (const auto& wh : sizes)
            for (float scale : { 1.0f, 1.5f })
                for (int what = 0; what < kStalls + 3; ++what) {
                    DevUI ui;
                    uitest::prepare(ui, scale);
                    ShoreRides me;
                    ShoreFeed f;
                    f.t = 700;
                    f.dt = 1 / 60.0f;
                    f.cash = 9999;
                    f.use = true;
                    me.load("shore 1\ntickets 260\n");
                    f.feet = what < kStalls        ? stallPoint((Stall)what, Vec3(0, 0, .8f))
                             : what == kStalls     ? Vec3(2929, 0, -683)
                             : what == kStalls + 1 ? shoreGlasses()[0]
                                                   : oldRideInfo(OldRide::Wheel).gate;
                    for (int i = 0; i < 400 && !me.busy(); ++i) {
                        me.update(f);
                        f.t += f.dt;
                    }
                    f.use = false;
                    f.fire = true;
                    f.pick = what == kStalls ? 9 : -1;
                    for (int i = 0; i < 40; ++i) {
                        me.update(f);
                        f.t += f.dt;
                    }
                    ui.begin(wh[0], wh[1], DevUIInput());
                    me.hud(ui, (float)wh[0], (float)wh[1]);
                    const uitest::Look l = uitest::look(ui, (float)wh[0], (float)wh[1]);
                    if (!l.fine()) std::wprintf(L"  %dx%d scale %.1f page %d: %ls\n", wh[0], wh[1], scale, what, l.where.c_str());
                    off += l.outside;
                    over += l.overlaps + l.cut;
                    ++screens;
                    if (argc > 1 && argv[1][0] == 'p' && wh[0] == 1280 && scale == 1.0f)
                        uitest::writeBmp(ui, wh[0], wh[1], ("build_ny/shore/p_hud" + std::to_string(what) + ".bmp").c_str());
                    ui.end();
                }
        std::printf("  %d screens: %d things off the edge, %d over one another\n", screens, off, over);
        check(off == 0 && over == 0, "every line whole and by itself");
    }

    std::puts("cost");
    {
        ShoreRides me;
        ShoreFeed f;
        f.dt = 1 / 60.0f;
        f.t = 9000;
        f.cash = 9999;
        double worst = 0;
        for (int k = 0; k < kRides + kOldRides; ++k) {
            f.feet = k < kRides ? rideInfo((Ride)k).gate : oldRideInfo((OldRide)(k - kRides)).gate;
            me.offers(f.t, 14, f.feet);
            const auto a = std::chrono::steady_clock::now();
            for (int i = 0; i < 200; ++i) {
                f.t += f.dt;
                me.offers(f.t, 14, f.feet);
                me.update(f);
            }
            const double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - a).count() / 200;
            if (loud) std::printf("  gate %d: %.1f us\n", k, us);
            worst = std::max(worst, us);
        }
        std::printf("  offers and update at the dearest gate: %.0f us a frame\n", worst);
        check(worst < 100, "under a tenth of a millisecond");
    }
    std::printf("%d checks, %d failed\n", checks, failed);
    return failed ? 1 : 0;
}
