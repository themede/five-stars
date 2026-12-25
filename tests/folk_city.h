// folk_city.h - the whole district as the game has it when the folk are placed.
#pragma once
#include "../src/game/FolkPlan.h"
#include "../src/world/NyDetail.h"
#include "../src/world/NyParts.h"
#include "../src/world/Roads.h"
#include <chrono>
namespace pm {
struct FolkCity {
    RoadNet roads;
    NewYork city;
    NyDetail detail;
    StandTops tops;
    FolkPlan plan;
    double seconds = 0;
    void build() {
        NewYork::layRoads(roads);
        city.build(roads);
        buildNyParts(city, roads, detail);
        city.addSolids(detail.solids);
        city.addUnder(detail.cuts, detail.vaults);
        city.standTops(tops);
        const auto t = std::chrono::steady_clock::now();
        plan.survey(city, detail, tops);
        seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count();
    }
};
}
