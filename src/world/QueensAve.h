// =============================================================================
//  QueensAve.h - the shops along Meridian Avenue, between the files that build them.
//
//  QueensAve.cpp       which trade is where, its front, its signs, the floors above
//  QueensAveWindow.cpp what lies in the windows and what is carried out on the pavement
//  QueensAveKerb.cpp   what stands along the kerb: newsstands, carts, shelters, benches
// =============================================================================
#pragma once
#include "QueensAveKit.h"

namespace pm { namespace queenspart { namespace ave {
using namespace shopkit;

enum class Goods : int { Saris, Phones, Gold, Travel, Butcher, Fruit, Sweets, Noodles, Brows, Bargains, Pharmacy, Botanica, Tea, Fish, Barber, Cakes,
    Luggage, Hair, Cantina, Music, Shut, Count };

// One shop: a house of the plan, and three sheets to draw on - what is always there, what
// is read from down the avenue, what is seen from its own pavement.
struct Shop {
    const queens::House& house;
    Front  f;
    float  W;                                          // half of the front, inside its neighbours
    Goods  goods;
    const char* name;
    Dice   g;
    Pen    big, mid, fine;
    NyDetail& out;
    float  door = 0;                                   // the middle of the way in
    float  sill = .55f;
    Vec3   paint, letters, frame;
};
// Between x0 and x1 of a front, on the riser at `sill`, behind the frame: 0.28 m deep.
void display(Shop& s, float x0, float x1);
// Carried out in the morning, at most 1.3 m from the wall and clear of the door.
void pavement(Shop& s);
void kerbside(const Here& h, NyDetail& out);
} } } // namespace pm::queenspart::ave
