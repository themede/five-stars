// =============================================================================
//  NySigns.h - the walls of New York talk: a name over every shop, neon, marquees,
//  letters on roofs, old paint and new on blind walls, screens.
//
//  buildNySigns goes last of all the parts: it reads what stands in `out` already
//  and hangs nothing into it. After it, makeNySigns() gives what moves or is only
//  worth drawing close by, and nySignScreens() where CityScreens hang.
//
//    NySignsKit     lettering, tube, paint     NySignsFront/Goods   one shop front
//    NySignsTrade   who keeps shop where       NySignsBlades/Sky    over the pavement, on roofs
//    NySignsSpace   what is in the way         NySignsWalls/Mural   on bricks
//    NySignsPlace, NySignsHigh, NySignsLit     the rules: fronts, walls and roofs, screens
//    NySignsMover   goods, windows, running bulbs, hands of clocks
// =============================================================================
#pragma once
#include <memory>
#include <vector>
#include "NyDetail.h"

namespace pm {
struct CityScreenPanel;

struct NySignCount {
    int fronts = 0, names = 0, windows = 0, awnings = 0, goods = 0, boards = 0, blades = 0, marquees = 0, clocks = 0, poles = 0, roofs = 0,
        ghosts = 0, murals = 0, bills = 0,
        banners = 0, toLet = 0, menus = 0, blinkers = 0, screens = 0, lamps = 0, trades = 0, differentNames = 0, refused = 0;
};
// `share` 0..1 of what is only trimming: thick letters, lamps over boards, lettered
// awnings. At 0 the signs take a sixth less memory and every shop still has its name.
NySignCount buildNySigns(const NewYork& city, NyDetail& out, float share = 1);
std::unique_ptr<NyMover> makeNySigns();
const std::vector<CityScreenPanel>& nySignScreens();

} // namespace pm
