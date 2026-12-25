// =============================================================================
//  MindsRegulars.h - two hundred people who live here.
//
//  Each has a name, a home, work or none, habits and friends, and every day of the
//  week has its hours. Where somebody is at an hour can be asked for any moment of any
//  day without anybody having walked a step; only when that is near the player does he
//  get legs (Minds), and from then on he is where his legs are.
//
//  So the old man who feeds nobody but reads the racing page is on his bench at half
//  past ten on Tuesday, and on Wednesday, and one may come to know him.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "Minds.h"

namespace pm {

// The kind of life. Each has a timetable for the week and one for Sundays.
enum class MindLife : uint8_t { Desk = 0, Late, Shop, Yard, Cook, Nurse, Porter, Barkeep, Runner, Pensioner, Player, Widow, Dog, Mother, Student, Artist, Broker, Preacher, Night, Idle, Count };

struct MindRegular {
    const char* name = "";
    bool     woman = false;
    int      age = 40;
    MindLife life = MindLife::Desk;
    const char* about = "";                    // one line, for whoever talks to them
    // worked out from the city
    int      home = -1, work = -1;             // places
    int      seat = -1, stall = -1, table = -1, bar = -1;                  // their bench, cart, eatery, bar
    std::vector<int> friends;
    uint32_t seed = 1;
};

// One stay. Between two of them they are on their way.
struct MindStint {
    float from = 0.0f, to = 0.0f;              // hours; `to` may be past 24
    int   place = -1;
    float metres = 0.0f;                       // not a stay but a round: with the dog, for the legs
};
struct MindWhere {
    int   stint = -1;                          // the stay they are at, or are on their way to
    int   from = -1, to = -1;                  // places; the same when they are there
    float gone = 1.0f;                         // of the way
    float left = 0.0f;                         // hours of the stay that remain
    float metres = 0.0f;                       // of a round, if it is one
    bool  there() const { return gone >= 1.0f; }
};

class MindsRegulars {
public:
    void build(const MindsNet& net, const MindsPlaces& places, uint32_t seed);

    const std::vector<MindRegular>& all() const { return m_all; }
    const MindRegular& at(int i) const { return m_all[(size_t)i]; }
    bool  friends(int a, int b) const;
    // The day's stays, in order. The same day gives the same ones.
    void  day(int who, int day, std::vector<MindStint>& out) const;
    MindWhere where(int who, int day, float hour) const;

    // Gives legs to those who are near, and tells those who have some what comes next.
    void  tend(Minds& m, float dt, bool fresh);
    static uint32_t keyOf(int who) { return 0x52000000u + (uint32_t)who; }

private:
    void  lead(Minds& m, MindPerson& p, const MindWhere& w) const;
    const MindsNet* m_net = nullptr;
    const MindsPlaces* m_places = nullptr;
    std::vector<MindRegular> m_all;
    struct Cache { int day = -1, leg = -1; std::vector<MindStint> stints; };
    mutable std::vector<Cache> m_cache;
    std::vector<int> m_done;                   // the stint they have finished with while the clock stood still
    float m_t = 0.0f;
};

} // namespace pm
