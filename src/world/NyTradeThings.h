// =============================================================================
//  NyTradeThings.h - what a small business puts on the pavement.
//
//  Models for src/game/TradeScene: the news stand and its shutter, the cab firm's hut,
//  boards that say a place is to be had, and everything that can be bought for a cart or
//  a counter (TradeFirm.h: Gear) as far as it can be seen from the street. The carts
//  themselves are the street scenes' and the incidents' own.
//
//  A model's origin is on the ground at its middle, +z toward the customer, metres.
//  "Wall": at the foot of a wall, standing out along +z. "Counter": on a counter's top.
// =============================================================================
#pragma once
#include "NyDetail.h"

namespace pm {

enum class TradeThing : int {
    NewsKiosk = 0,                 // 2.6 m along x, 1.3 deep, open to +z; its floor is 0.10 up, its counter 0.95
    KioskShutter,                  // closes its opening
    KioskPapers,                   // the piles and the hanging magazines: there when something is for sale
    MagazineRack, NewsLamp, Heater, SlipMachine,       // the rack on the ground, the others with the kiosk's own origin
    CabHut,                        // 1.9 by 1.6 m, a door and a window to +z, a board on the roof
    CabHutLit,                     // the window and the board after dark
    CabCard,                       // wall: the fares, painted
    LetBoard, SaleBoard,           // a board on two legs: A PITCH TO LET, FOR SALE
    BellPanel,                     // wall: a flat's street door, 1.1 m wide, brass bells beside it
    DoorCard,                      // wall: ROOMS in the fanlight, for a flat that stands empty
    ChalkMenu,                     // a board one falls over
    CoffeeUrn, Griddle, RiceBurner,          // counter
    ChestnutDrum, IceChest,        // beside the cart
    CartCanopy, LampString,        // over the cart: 2.6 m along x
    OpenNeon,                      // wall: in a window
    FruitCrates, FlowerBuckets,    // wall: 2 m along x
    CrateStack, SackStack, KegStack, TyreStack,        // what the van has brought
    HandTruck,
    TapeCross,                     // wall: the city's paper and tape over a door
    CashTin,                       // counter
    RopeQueue,                     // two posts and a rope, 1.6 m along x
    Count
};
constexpr int kTradeThings = (int)TradeThing::Count;
struct TradePiece { TradeThing what = TradeThing::NewsKiosk; Mat4 at; };
// Half of the box one bumps into, and how far its middle is over the ground; zero: nothing.
Vec3 tradeSolid(TradeThing t);

class NyTradeThings : public NyMover {
public:
    NyTradeThings();
    void show(const std::vector<TradePiece>& all) {
        for (NyModel& m : models) m.at.clear();
        for (const TradePiece& p : all) models[(size_t)p.what].at.push_back(p.at);
    }
    void update(double, float, const Vec3&) override {}
};

} // namespace pm
