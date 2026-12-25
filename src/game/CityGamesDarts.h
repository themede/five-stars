// CityGamesDarts.h - 501, double out, against the house or alone.
#pragma once
#include <string>
#include <vector>
#include "CityGamesBall.h"

namespace pm {

struct DartHit { int value = 0, times = 1; int score() const { return value * times; } std::string name() const; };   // T20, D16, 25, BULL, MISS

struct DartsGame {
    static constexpr float kOuter = 0.170f;
    static DartHit at(float x, float y);                           // metres from the bull, seen from the line
    static Vec3    middle(int value, int times);                   // of that bed, for aiming
    static std::string way(int left, int darts);                   // "T20 T19 D12", empty when there is none

    int   left[2] = { 501, 501 };                                  // the player, the house
    bool  mine = true, alone = false, over = false;
    int   strength = 1, winner = 0;
    std::vector<Vec3> stuck;                                       // this visit's
    std::vector<DartHit> hits;
    int   before = 501, visit = 0;                                 // what was left at its start, what it scored
    int   darts = 0, bestVisit = 0, tons = 0, checkout = 0;             // the player's: thrown, best three, 180s, what he checked out with
    float said = 0;
    std::string word;
    std::vector<int> visits[2];

    void  begin(int skill, bool alone_, bool first, uint32_t seed);
    // The hand wanders; holding the breath stills it for a while.
    void  update(float dt, const Vec3& aim, bool steady, GameSounds* out);
    bool  throwing() const { return !over && mine && m_wait <= 0; }
    Vec3  hand() const { return m_hand; }
    float breath() const { return m_breath; }
    void  release(GameSounds* out);                                // the player lets go
    void  land(const Vec3& p, GameSounds* out);

private:
    void  finishVisit(bool bust);
    float roll();
    Vec3  m_hand, m_aim;
    float m_wait = 0, m_breath = 1, m_time = 0, m_push = 0;
    uint32_t m_seed = 1;
    bool  m_clear = false;
};

} // namespace pm
