// =============================================================================
//  TradeSites.h - where in the city there is something to be owned.
//
//  Bodegas and bars are the city's own, picked from the counters that stand there
//  anyway (NyShops). The repair shops are the ones with lifts in them. Carts, news
//  stands, a cab firm's hut and the doors of flats need a piece of pavement, and get
//  one that IncidentGround says is free: a stretch with room to walk past.
//
//  Everything about a site follows from its number and the ground it stands on, so
//  nothing of this is saved. A number stays the same for ever; a new game version may
//  move a stand to the other side of the street, and the business goes with it.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "IncidentsGround.h"
#include "TradeFirm.h"

namespace pm {

struct FlatSite {
    int   id = 0;                                      // 1000 and up
    std::string name;                                  // "Two rooms over the baker's"
    std::string street;
    int   rooms = 2;
    float light = .5f, quiet = .5f;                    // what one looks at in a flat
    Cents price = 0, rent = 0;                         // a week, for an ordinary one of its kind
};
struct TradeSpot {
    TradeSite site;
    FlatSite  flat;                                    // when `isFlat`
    bool  isFlat = false, inside = false, placed = false;
    Vec3  at;                                          // this and the rest in the game, on a hill too: where the player stands to talk business
    float radius = 1.7f;
    Vec3  thing;                                       // the stand, the cart, the hut, the door
    float yaw = 0;                                     // the way it looks: toward the customer
    Vec3  behind;                                      // where whoever serves stands
    Vec3  queue, along;                                // the first in the queue, and the way it grows
    Vec3  road; float roadYaw = 0; bool hasRoad = false;           // the lane at the kerb: a van, a cab
    std::string shop;                                  // the name of the counter, for a bodega or a bar
    int   id() const { return isFlat ? flat.id : site.id; }
    FirmKind kind() const { return isFlat ? FirmKind::Count : site.kind; }
    const std::string& name() const { return isFlat ? flat.name : site.name; }
};

class TradeSites {
public:
    // `ground` is only asked here. Without one (a test) the spots have no place, but all their figures.
    void init(IncidentGround* ground, const NyDetail* detail);
    const std::vector<TradeSpot>& all() const { return m_all; }
    const TradeSpot* find(int id) const;
    const TradeSpot* near_(const Vec3& feet) const;    // the one whose business is done here
    const TradeSpot* shop(const std::string& counter) const;
private:
    void firm(int id, FirmKind k, const char* name, const char* street, float foot, float purse, float offices, float homes, float night, float visitors, const Vec3& near_, IncidentGround* g, const NyDetail* d);
    void flat(int id, const char* name, int rooms, float light, float quiet, float dear, const Vec3& near_, IncidentGround* g);
    std::vector<TradeSpot> m_all;
};

} // namespace pm
