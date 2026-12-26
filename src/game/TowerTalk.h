// =============================================================================
//  TowerTalk.h - what people in the towers say: to one another over the coffee, and to the
//  player when he speaks to them. What they tell him is true: where a room is, who sits on
//  which floor, when the guard sleeps, one figure of the safe.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "TowerAccess.h"
#include "TowerFolk.h"
#include "TowerStore.h"

namespace pm {

struct TowerTalkFeed {
    float dt = 0, hour = 12;
    int   day = 0;
    Vec3  player;
    float yaw = 0, speed = 0;
    int   tower = -1, storey = -1, car = -1;
    bool  alarm = false, dark = false;
};

class TowerTalk {
public:
    void update(const TowerTalkFeed& f, TowerStore& store, TowerFolk& folk);
    // Somebody before the player who would answer; null: nobody.
    const char* whom() const { return m_near ? m_what : nullptr; }
    // Speak to them. `safe`: the figures of a safe on this storey, null: none.
    void speak(const TowerTalkFeed& f, TowerStore& store, TowerFolk& folk, const TowerAccess& access, const int* safe);

private:
    struct Reply { uint32_t who = 0; float in = 0; std::string text; };
    std::vector<Reply> m_replies;
    std::vector<std::pair<uint32_t, int>> m_spoken;      // to whom he has spoken, and how often: nobody repeats themselves for ever
    uint32_t m_near = 0, m_rng = 991;
    char  m_what[40] = "";
    float m_next = 4;
    int   m_last = -1;
    int   n(int m) { m_rng = m_rng * 1664525u + 1013904223u; return m > 1 ? (int)((m_rng >> 9) % (uint32_t)m) : 0; }
};

} // namespace pm
