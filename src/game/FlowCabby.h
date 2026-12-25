// =============================================================================
//  FlowCabby.h - whoever drives the cab the player has called.
//
//  Every cab that comes has its own driver, and the driver has a way of being: how much he
//  talks, how he feels about standing still, what he thinks of buses. He says what the ride
//  gives him a reason to say. Something happens (a jam, a siren, a cyclist, rain, an address
//  he likes) and if he is of a mind to he remarks on it, once; with nothing happening he tells a story
//  in pieces, and stops when he has to brake. A passenger can answer or let it be; one who
//  never answers is left in peace.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "../core/Math.h"
#include "CityEvents.h"

namespace pm {

enum class CabNews : uint8_t {
    Hello = 0, Off, Stuck, Moving, LongRed, Brake, Horn, Jam, OtherWay, Bus, Cyclist, Siren, Crash, Rain, Night, Morning, Halfway, Near, There, Tip, NoTip, Count
};

// What the driver can see of the ride this frame.
struct CabRideView {
    Vec3  pos;
    float yaw = 0.0f, speed = 0.0f, braking = 0.0f;
    bool  hired = false, aboard = false, arrived = false, red = false, siren = false, crash = false, detour = false;
    bool  busAhead = false, cyclist = false;
    float hour = 12.0f, rain = 0.0f, progress = 0.0f, meter = 0.0f;
    const char* where = "";
    uint32_t cab = 1;                                        // another number is another driver
};

struct CabWords { std::string text; float age = 0.0f, lasts = 3.0f; uint32_t id = 0; };

class FlowCabby {
public:
    void init(uint32_t seed);
    void update(const CabRideView& v, float dt);
    void paid(float fare, float given);
    // The passenger says something, or shows that he would rather not hear any more.
    void answer(bool friendly);

    const char* name() const;
    // What is being said now; empty text when nothing is.
    const CabWords& words() const { return m_words; }
    float patience() const { return m_patience; }            // 0: leans on the horn
    bool  horn() const { return m_horn > 0.0f; }
    // Behind the wheel, for whoever draws people. `cg`: height of the chassis origin above the road.
    bool  person(EventPerson& p, float cg) const;
    static Vec3 seat() { return Vec3(-0.37f, -0.30f, -0.12f); }        // of the chassis: x right, z ahead
    long long said[(int)CabNews::Count] = {};

private:
    bool  tell(CabNews what, float chance);
    void  speak(const std::string& text);
    float roll() { m_dice ^= m_dice << 13; m_dice ^= m_dice >> 17; m_dice ^= m_dice << 5; return (float)(m_dice >> 8) / 16777216.0f; }
    uint32_t m_dice = 1, m_cab = 0, m_wordId = 0;
    int      m_who = 0, m_story = -1, m_line = 0;
    float    m_pause = 0.0f, m_quiet = 0.0f, m_still = 0.0f, m_red = 0.0f, m_patience = 1.0f, m_warm = 0.5f, m_horn = 0.0f, m_ride = 0.0f;
    uint32_t m_done = 0;                                     // news already remarked on in this ride
    bool     m_was = false, m_here = false;
    CabRideView m_v;
    CabWords m_words;
};

} // namespace pm
