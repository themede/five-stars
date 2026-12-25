// =============================================================================
//  TowerAlarm.h - the bad days of a tower: a fire on a storey, the current gone, a lift
//  that stands between two floors.
//
//  They come by themselves, seldom; by what the player does (the alarm, the main switch, a
//  pan left on a stove); or by name from a start flag. A fire grows from one thing in a
//  room to the ceiling, the sprinklers hold it, an extinguisher puts it out, and if nobody
//  does the firemen come up the stairs. The bell empties the house and calls the lifts down.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "CityEvents.h"
#include "TowerFolk.h"
#include "TowerLifts.h"
#include "TowerStore.h"

namespace pm {

struct TowerFlame { Vec3 pos; float size = 0, wet = 0; };       // 0..1; how much water has got at it

struct TowerAlarmFeed {
    float  dt = 0, hour = 12;
    double seconds = 0;
    int    day = 0;
    Vec3   player, eye, fwd;
    int    tower = -1, storey = -1, car = -1;
    bool   spray = false;                    // the extinguisher is in his hands and going
    bool   press = false;
};
struct TowerAlarmGive { float health = 0; int thanks = 0; std::vector<std::string> notes; };

class TowerAlarm {
public:
    TowerAlarmGive update(const TowerAlarmFeed& f, TowerStore& store, TowerLifts& lifts, TowerFolk& folk);
    void show(EventScene& out) const;        // smoke, water, the glow, the bell

    void bell(int tower, const std::string& why);
    void fire(int tower, int storey, const Vec3& at);
    void cut(int tower, float seconds);      // the main switch
    void restore();
    void stick(TowerLifts& lifts, int car);
    void quiet() { m_flames.clear(); m_bell = false; m_dark = 0; m_stuck = -1; m_tower = -1; }

    bool ringing(int tower) const { return m_bell && tower == m_tower; }
    bool dark(int tower) const { return m_dark > 0 && tower == m_tower; }
    bool burning() const { return !m_flames.empty(); }
    int  storey() const { return m_storey; }
    int  stuckCar() const { return m_stuck; }
    // What the panel in a stuck car offers, and what came of it: 0 the bell, 1 the doors, 2 the hatch.
    std::string help(int which, TowerLifts& lifts);
    float smoke(const Vec3& p) const;        // 0..1 where somebody breathes
    const std::vector<TowerFlame>& flames() const { return m_flames; }

private:
    void begin(int tower);
    float rnd() { m_rng = m_rng * 1664525u + 1013904223u; return (float)(m_rng >> 8) / 16777216.0f; }
    int   m_tower = -1, m_storey = -1;
    bool  m_bell = false, m_false = false, m_ours = false;     // no fire at all; the player's own doing
    float m_since = 0, m_dark = 0, m_crew = 0, m_quiet = 0;
    std::string m_why;
    std::vector<TowerFlame> m_flames;
    std::vector<Vec3> m_heads;               // sprinklers that have burst
    float m_ceiling = 0;
    int   m_stuck = -1;
    float m_engineer = 0, m_chance = 40, m_cough = 0;
    int   m_pried = 0;
    bool  m_fought = false;
    double m_now = 0;
    Vec3  m_spray, m_aim;
    bool  m_spraying = false;
    uint32_t m_rng = 4241;
};

} // namespace pm
