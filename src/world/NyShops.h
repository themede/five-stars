// =============================================================================
//  NyShops.h - the shops of New York one can walk into.
//
//  NewYork leaves the ground floor open under every fifth house along an avenue
//  (shopLots). This part gives each a trade, a front with its sign and window, a
//  room full of what is sold there and a room behind that. The counter is an
//  NyPlace: use Shop, id the ShopKind, name the shop's own name, which is all
//  src/game/Shops needs to know its prices.
//
//    NyShopsLook     trades, names, colours      NyShopsFront   walls, windows, signs
//    NyShopsGoods    shelves and what is on them NyShopsFittings counters, chairs, lamps
//    NyShopsFood, NyShopsServe, NyShopsTrade, NyShopsWares: the twenty rooms
//    NyShopsBack     windows seen from the street, back rooms
// =============================================================================
#pragma once
#include "NyDetail.h"

namespace pm {
class RoadNet;
void buildNyShops(const NewYork& city, const RoadNet& net, NyDetail& out);
}
