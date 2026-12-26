// =============================================================================
//  FolkPlan.h - where in New York somebody could be, and when they would.
//
//  Made once, from the rooms, the counters and the benches the district's parts
//  hand over: every hall gets places to sit, stand, lean and talk, and ways to walk.
//  Nobody is there yet; Folk.h decides who is, near the eye, hour by hour.
//
//  relief: the surveys read the flat plan of the district. What comes out of them is
//  half and half: spots, buskers and rooms are where they are in the world; the nodes
//  of a FolkPath stay on the plan, their y being height over what is underfoot there,
//  so that whoever walks one takes the ground of his own place, not of the line's.
//  FolkPath::real gives a place on it, or beside it, its height.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "FolkGround.h"
#include "FolkPose.h"
#include "Shops.h"
#include "../world/LandHeight.h"

namespace pm {

struct NyDetail;
class WalkNet;

enum class FolkHall : uint8_t { None = 0, Subway, Tickets, Elevated, Terminal, Lobby, Library, Museum, Church, Court, Market, Eatery, Bar, Shop, Gym, Office, Lounge, Park, Plaza, Street, Count };
enum class FolkJob : uint8_t { Sit = 0, Work, Browse, Look, Stand, Wait, Talk, Busk, Listen, Sport, Pray, Count };

struct FolkSpot {
    Vec3     at;                   // the floor under the feet, or under the hips of somebody who sits
    float    yaw = 0.0f;
    FolkFit  fit;
    FolkJob  job = FolkJob::Stand;
    FolkAct  act[4] = {};          // any of these
    uint8_t  acts = 0;
    uint8_t  role = 0;
    int16_t  hall = 0;
    int      mate = -1;            // the one talked to, a spot too
    int      busker = -1;          // plays, or listens to, this one
    float    busy = 1.0f;          // more or less wanted than the hall's other places
    uint32_t seed = 1;
    FolkSpot& does(FolkAct a) { if (acts < 4) act[acts++] = a; return *this; }
};
struct FolkPath {
    FolkWay way; int hall = 0; float busy = 1.0f; uint32_t seed = 1;
    bool hill = false;             // some of it is on raised ground
    Vec3 real(Vec3 plan) const { if (hill) plan.y += Land::floorAt(plan.x, plan.z); return plan; }
};

// A room, or several that are one; a platform; a square.
struct FolkRoom {
    Vec3        lo, hi;
    float       floor = 0.0f;
    FolkHall    kind = FolkHall::None;
    ShopKind    shop = ShopKind::Count;
    float       from = 0.0f, to = 0.0f;      // open; the same: always
    std::string name;
    float       area = 0.0f;                 // of floor one can get to
    int         spot0 = 0, spots = 0, path0 = 0, paths = 0;
    bool        open(float hour) const { ShopHours h; h.from = from; h.to = to; return h.open(hour); }
};
// Somebody who plays for coins, where CitySound has the music.
struct FolkBusker { Vec3 at; FolkAct act = FolkAct::Sax; float on = 0, off = 0; uint32_t seed = 1; bool playing(double seconds, float hour, float rain, bool under) const; };

struct FolkPlan {
    std::vector<FolkRoom>   rooms;
    std::vector<FolkSpot>   spots;           // a room's lie together
    std::vector<FolkPath>   paths;
    std::vector<FolkBusker> buskers;

    // After the district is whole and before its parts are handed to the renderer,
    // which empties them.
    void survey(const NewYork& city, const NyDetail& detail, const StandTops& tops, uint32_t seed = 0xF01Cu);
    // The pavements instead (FolkStreets.cpp).
    void surveyStreets(const NewYork& city, const StandTops& tops, const WalkNet& walk, uint32_t seed = 0x57EEu);
private:
    void lift();                             // relief: from the plan to the world, once, when a survey is done
};

// How full a hall is at an hour, 0..1: of its places to stand, sit or walk.
float folkCrowd(const FolkRoom& r, FolkJob job, float hour, float rain);
float folkWalkers(const FolkRoom& r, float hour, float rain);
// Which hall a room is; None: a tunnel, a back room, stairs - nobody is put there.
FolkHall folkHallOf(const char* room);

} // namespace pm
