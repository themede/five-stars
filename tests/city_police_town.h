// city_police_town.h - the district as the police find it, for their tests.
#pragma once
#include "city_events_town.h"
#include "../src/game/CityPoliceGround.h"
#include "../src/world/Sidewalks.h"
#include <cstdio>

namespace pm {
struct PoliceTown : Town {
    WalkNet walk;
    PoliceGround ground;
    void build(bool own = true) { Town::build(); walk.build(net); if (own) ground.init(city, net, walk, &d); }
};
inline int g_failed = 0, g_checks = 0;
inline void check(bool ok, const char* what, double got = -1e9) {
    if (got > -1e8) std::printf("  %s  %-74s %.3f\n", ok ? "ok  " : "FAIL", what, got); else std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what);
    ++g_checks; g_failed += !ok;
}
inline int verdict() { std::printf("%d checks, %d failed\n", g_checks, g_failed); return g_failed ? 1 : 0; }
} // namespace pm
