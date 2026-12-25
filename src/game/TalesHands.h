// =============================================================================
//  TalesHands.h - small work for the hands: five little games on three keys and
//  the use key. Pure rules; TalesScreen.cpp draws them.
//
//      Echo     hear a phrase of three notes, give it back; it grows by one
//      Valves   three valves, each moves all three gauges; bring them to the marks
//      Lock     three wheels and a number that somebody has to know
//      Needle   it swings; press when it is in the mark, which gets narrower
//      Steady   it sinks by itself; keep it between the lines for long enough
//
//  Echo, Needle and Steady can go wrong too often. Valves and Lock only take time.
// =============================================================================
#pragma once
#include <string>
#include "Jobs.h"

namespace pm {

enum class TaleHandKind : int { Echo = 0, Valves, Lock, Needle, Steady, Count };

struct TaleHandView {
    bool  on = false;
    TaleHandKind kind = TaleHandKind::Echo;
    int   lit = -1;                        // Echo: the note that sounds now
    bool  mine = false;                    // Echo: the player's turn
    int   gauge[3] = {}, want[3] = {};     // Valves 0..4; Lock 0..9 in gauge
    float needle = 0.0f, lo = 0.0f, hi = 1.0f;      // Needle, Steady: 0..1
    float held = 0.0f;                     // Steady: share of the time done
    int   round = 0, rounds = 1, slips = 0, most = 4;
    std::string hint;
};

class TaleHands {
public:
    static constexpr int kSlips = 4;
    void begin(TaleHandKind kind, int rounds, const std::string& code, float seconds, uint32_t seed);
    // `key` 0..2 or -1; `use`: the use key went down.
    void update(float dt, int key, bool use);
    const TaleHandView& view() const { return m; }
    bool done() const { return m_done; }
    bool spoiled() const { return m.slips >= m.most; }
    // For the test's hands: the next note asked for, the turns each valve still needs.
    int  nextNote() const { return m.mine && m_at < (int)m_tune.size() ? m_tune[(size_t)m_at] : -1; }
    static int turn(int valve, int gauge);           // how far it moves that gauge, of five
private:
    void phrase();
    void slip() { ++m.slips; m_wait = 0.8f; }
    TaleHandView m;
    JobRand m_rng{ 1 };
    std::string m_tune, m_code;                      // notes 0..2
    int   m_at = 0;
    float m_wait = 0.0f, m_time = 0.0f, m_speed = 0.0f, m_seconds = 12.0f, m_out = 0.0f;
    bool  m_done = false;
};

} // namespace pm
