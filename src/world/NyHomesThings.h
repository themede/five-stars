// =============================================================================
//  NyHomesThings.h - what a home can be furnished with: names, prices, measures.
//
//  The catalogue is a list, and an id is a place in it that never changes: saves
//  hold ids, so new things go at the end of the list. What a thing looks like is in
//  NyHomes<Beds, Tables, Lights, Pictures, Pleasures>.cpp; those draw it inside the
//  measures given here, and tests/ny_homes.cpp holds them to that.
// =============================================================================
#pragma once
#include "../core/Math.h"
#include "NyHomesPlan.h"

namespace pm {

enum class HomeSort : int { Beds = 0, Seats, Tables, Storage, Lamps, Rugs, Plants, Pictures, Kitchen, Music, Curios, Trophies, Count };
const char* homeSortName(HomeSort s);

// What it is covered or painted with; each has four looks to choose from.
enum class HomeCoat : int { None = 0, Cloth, Wood, Paint, Leather, Metal, Shade, Pot, Weave, Frame, Count };
struct HomeLook { const char* name; Vec3 a, b; };        // the main colour and what goes with it
constexpr int kHomeLooks = 4;

// What it adds beside comfort, for the few things that do something.
enum class HomeGift : int { None = 0, Sleep, Cooking, Music, Calm, Hiding };
// What has to be done before a trophy stands in the shop's window. Bits of HomesFeed::awards.
enum class HomeAward : int { None = -1, Pool = 0, Chess, Darts, Hoop, Fish, Cab, Parcels, Race, Finds, Story, Count };

struct HomeThing {
    const char* name;
    const char* line;
    HomeSort  sort;
    int       price;               // 0: it is not for sale, it was won
    float     comfort;
    unsigned  slots;               // bits of HomeSlotKind
    float     w, h, d;             // seen from the front
    HomeCoat  coat;
    HomeGift  gift;
    HomeAward award;
    bool fits(const HomeSlot& s) const { return (slots >> (int)s.kind & 1u) && w <= s.w + .001f && h <= s.h + .001f && d <= s.d + .001f; }
    int  looks() const { return coat == HomeCoat::None ? 1 : kHomeLooks; }
};
int              homeThings();
const HomeThing& homeThing(int id);
const HomeLook&  homeLook(HomeCoat c, int look);
inline bool      homeThingValid(int id) { return id >= 0 && id < homeThings(); }
int              homeFind(const char* name);             // -1: no such thing

// A thing in a slot of a home.
struct HomePlaced { HomeKind home = HomeKind::Walkup; int slot = 0, thing = 0, look = 0; };
// Two that cannot stand at once: the tester of a tall bed, and a picture over it.
bool             homeClash(const HomePlaced& a, const HomePlaced& b);

} // namespace pm
