// =============================================================================
//  UnderTrouble.h - what goes wrong below, and what is said about it.
//
//  A train is a function of time; trouble is a change of the clock it goes by
//  (nysub::setHolds). It is decided a minute or so before it happens and never
//  taken back, so the trains, the boards and the people on the platforms all know
//  the same thing. What belongs to a day - the shut stair, the moving stair that is
//  being mended, the express that does not run on a Sunday - comes from its number.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "../world/NySubway.h"

namespace pm {

enum class UnderIll : uint8_t { Signals = 0, Sick, Doors, Dog, WorkTrain, Power, Water, Count };

class UnderTrouble {
public:
    struct Event { UnderIll ill; int service; double at, stand; int near_; };          // near_: the station it is told of
    // Once a frame. `rain` 0..1, as it falls now.
    void update(double seconds, float dt, float hour, int day, bool weekend, float rain);
    int  watched = -1;                                    // a service somebody rides or sees: it does not vanish before his eyes

    const std::vector<Event>& events() const { return m_events; }
    const Event* now(int service, double seconds) const;   // what that service stands still for
    bool  dark(int service, double seconds) const;         // no current: only the battery lamps in the cars
    // Water between the rails, metres over the bed; the low stations first.
    float water(int station) const;
    static int shutStair(int day, int station);            // which of nysub::allStairs(), or -1
    float flood() const { return m_flood; }

    void make(UnderIll ill, int service, double at, double stand);       // for tests and for pictures
private:
    std::vector<Event> m_events;
    std::vector<std::vector<nysub::Hold>> m_holds;
    std::vector<double> m_next;
    float m_flood = 0.0f;
    int   m_day = -1;
    bool  m_express = true;
};

// The loudspeaker. `clear` 0..1: how much of it anyone understands; what is lost is
// lost for everybody alike, so two who stand side by side cannot help each other.
std::string underGarble(const std::string& text, float clear, uint32_t seed);
struct UnderWords {
    // Of a train that comes in, of one that does not, of the day in general.
    static std::string arriving(int train, int bound, uint32_t seed);
    static std::string late(const UnderTrouble::Event& e, uint32_t seed);
    static std::string idle(int station, int day, bool weekend, float flood, uint32_t seed);
    // In the car, from the conductor.
    static std::string leaving(int train, int next, uint32_t seed);
    static std::string coming(int train, int station, uint32_t seed);
    static std::string stuck(const UnderTrouble::Event& e, uint32_t seed);
};

} // namespace pm
