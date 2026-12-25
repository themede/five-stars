// KingsInParts.h - the places of KingsIn, the lot each stands on and who builds it.
// For KingsIn*.cpp and their test; the game reads KingsIn.h and KingsInSpots.h.
#pragma once
#include "NyCivicParts.h"

namespace pm { namespace kingsin {

enum class Place : int {
    Bar = 0,
    Bagels,
    Pizza,
    Coffee,
    Records,
    Barber,
    Pawn,
    Hardware,
    Fish,
    Tattoo,
    Pharmacy,    // Larkin Avenue
    Shul,
    Music,
    Parlour,
    Boarding,
    Yards,
    Empty,    // the block of joined yards
    Church,
    Alley,
    Library,
    School,
    Garden,
    Pool,
    Studios,
    Barn,
    Sugar,
    Count
};
using nyciv::Lot;
using nyciv::planOf;
const Lot& lotOf(Place p);
void raise(Place p, NyDetail& out);    // builds it, and joins the boxes that can be joined
inline nya::Plan planOf(Place p) { return planOf(lotOf(p)); }

void bar(const nya::Plan& plan, NyDetail& out);
void bagels(const nya::Plan& plan, NyDetail& out);
void pizzeria(const nya::Plan& plan, NyDetail& out);
void roaster(const nya::Plan& plan, NyDetail& out);
void records(const nya::Plan& plan, NyDetail& out);
void barber(const nya::Plan& plan, NyDetail& out);
void pawnbroker(const nya::Plan& plan, NyDetail& out);
void hardware(const nya::Plan& plan, NyDetail& out);
void fishmonger(const nya::Plan& plan, NyDetail& out);
void tattooist(const nya::Plan& plan, NyDetail& out);
void pharmacy(const nya::Plan& plan, NyDetail& out);
void synagogue(const nya::Plan& plan, NyDetail& out);
void musicHouse(const nya::Plan& plan, NyDetail& out);
void parlourHouse(const nya::Plan& plan, NyDetail& out);
void boardingHouse(const nya::Plan& plan, NyDetail& out);
void yards(const nya::Plan& plan, NyDetail& out);
void emptyLot(const nya::Plan& plan, NyDetail& out);
void church(const nya::Plan& plan, NyDetail& out);
void alley(const nya::Plan& plan, NyDetail& out);
void library(const nya::Plan& plan, NyDetail& out);
void school(const nya::Plan& plan, NyDetail& out);
void gardens(const nya::Plan& plan, NyDetail& out);
void swimmingPool(const nya::Plan& plan, NyDetail& out);
void studios(const nya::Plan& plan, NyDetail& out);
void rooftopFarm(const nya::Plan& raised, NyDetail& out);    // on the studios: a plan whose ground is their roof
void trolleyBarn(const nya::Plan& plan, NyDetail& out);
void sugarWorks(const nya::Plan& plan, NyDetail& out);

}}    // namespace pm::kingsin
