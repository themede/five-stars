// =============================================================================
//  TowerFolk.h - who is in a tower just now.
//
//  Every desk, bed and post of a storey is somebody's, with hours of their own. Whoever
//  ought to be there when the storey is made is put there; from then on they come up in
//  the lifts, go about, have a coffee, meet, eat, go home, and others come to clean and to
//  walk the rounds. They use the same lifts and the same doors as the player. Only storeys
//  that are there have people: a storey made again later has the same ones, where the hour
//  wants them.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "CityEvents.h"
#include "TowerLifts.h"
#include "TowerStore.h"

namespace pm {

enum class TowerDoing : uint8_t {
    There = 0,         // at a place, doing what is done there
    Thinking,          // wants a way somewhere: one is found a frame
    Walking,
    Calling,           // before the lifts
    Boarding, Riding,
    Sent,              // told by somebody else (TowerAccess) to stand where they are
};
struct TowerOne {
    uint32_t    id = 0, seed = 1;
    int         tower = 0, storey = 0;
    int         own = -1;                    // their own place on that storey
    int         spot = -1;                   // where they are, or are going to
    int         last = -1;                   // where they were before: not the same again
    const char* what = "";
    const char* member = nullptr;            // whose clothes (TownsfolkCast.cpp)
    TowerUse    kind = TowerUse::Work;
    TowerDoing  doing = TowerDoing::There;
    Vec3        pos, goal;
    float       yaw = 0, speed = 0, pace = 1.25f, travel = 0, settle = 1;
    float       left = 0;                    // seconds they stay
    float       stuck = 0;
    std::vector<Vec3> way;
    size_t      leg = 0;
    int         car = -1, slot = 0, to = -1; // in the lift; the storey they want, -1: this one
    bool        leaving = false, hurry = false, gone = false;
    bool        kept = false;                // somebody else decides what they do
    std::string says;
    float       sayLeft = 0, sayNext = 0;
};
struct TowerWord { std::string text; Vec3 head; float left = 0; uint32_t id = 0; };

struct TowerFolkFeed {
    float dt = 0, hour = 12;
    int   day = 0;
    Vec3  player;
    int   tower = -1, storey = -1, car = -1; // the player's
    bool  alarm = false, dark = false;       // everybody out; no current
    bool  shut = false;                      // the lifts are not to be used
};

class TowerFolk {
public:
    void update(const TowerFolkFeed& f, TowerStore& store, TowerLifts& lifts);
    void show(const Vec3& eye, std::vector<EventPerson>& out) const;
    void words(const Vec3& ear, std::vector<TowerWord>& out) const;
    void clear() { m_all.clear(); m_floors.clear(); }

    const std::vector<TowerOne>& all() const { return m_all; }
    TowerOne* find(uint32_t id);
    // The nearest of a use on a storey (kind < 0: any), awake and not already busy with the player.
    TowerOne* nearest(int tower, int storey, const Vec3& p, float reach, int kind = -1);
    void say(TowerOne& o, const std::string& text, float seconds = 3.2f);
    // Take one out of his day, walk him somewhere, let him go again.
    void hold(TowerOne& o, bool on);
    void send(TowerOne& o, const Vec3& to, float pace);
    bool arrived(const TowerOne& o) const { return o.doing == TowerDoing::Sent; }
    // Somebody new, from the lift or the stairs: a guard who has been called, a waiter.
    TowerOne* summon(TowerStore& store, int tower, int storey, const char* what, const char* member, TowerUse kind);
    int  count(int tower, int storey) const;

private:
    struct Floor { uint32_t id = 0; int tower = 0, number = 0; std::vector<uint8_t> taken; std::vector<int8_t> here; float look = 0, meet = 40; bool alive = false; };
    Floor* floor(int tower, int number);
    void fill(Floor& f, const TowerFloor& s, float hour, int day);
    void clock(Floor& f, const TowerFloor& s, const TowerFolkFeed& in);          // who ought to come, who to go
    void arrive(Floor& f, const TowerFloor& s, int own, TowerLifts& lifts, const TowerFolkFeed& in);
    void next(TowerOne& o, Floor& f, const TowerFloor& s, const TowerFolkFeed& in);
    void leave(TowerOne& o, const TowerFloor& s, const TowerFolkFeed& in);
    void go(TowerOne& o, const Vec3& to) { o.goal = to; o.doing = TowerDoing::Thinking; }
    void walk(TowerOne& o, TowerFloor& s, const TowerFolkFeed& in);
    void lift(TowerOne& o, const TowerFloor* s, TowerLifts& lifts, const TowerFolkFeed& in);
    void free(TowerOne& o);
    void claim(const TowerOne& o);                           // their own place: whoever else sits in it gets up
    TowerOne& make(const TowerFloor& s, int spot, TowerUse kind);
    std::vector<TowerOne> m_all;
    std::vector<Floor>    m_floors;
    uint32_t m_next = 1, m_rng = 77;
    float    rnd() { m_rng = m_rng * 1664525u + 1013904223u; return (float)(m_rng >> 8) / 16777216.0f; }
    TowerLifts* m_lifts = nullptr;
    TowerStore* m_spotsOf = nullptr;         // where the places are looked up, for show()
};

// Whether an hour lies between two, over midnight too.
inline bool towerHours(float h, float from, float to) { return from <= to ? h >= from && h < to : h >= from || h < to; }
// Clothes for a word like "surgeon"; null: anybody's.
const char* towerDress(const char* what, uint32_t seed);

} // namespace pm
