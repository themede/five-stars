// =============================================================================
//  TowerLifts.h - the six lifts of a tower.
//
//  A car goes where it has been told: by whoever stands in it (go) or on a landing
//  (call). It takes the stops of one direction in order before it turns, as real ones
//  do. Doors open when it stands and the storey behind them is there to be seen;
//  they do not close on somebody. A car can stick between two floors, or stand dark.
// =============================================================================
#pragma once
#include <functional>
#include <vector>
#include "../world/NyTowerStorey.h"

namespace pm {

enum class LiftState : uint8_t { Idle = 0, Moving, Opening, Open, Closing, Stuck, Dead };

struct LiftCar {
    LiftState state = LiftState::Idle;
    float y = 0, v = 0, door = 0;            // the car's floor, its speed, its doors: 0 shut, 1 open
    int   at = 0, to = -1, way = 0;          // the storey it stands at or last passed; where it goes; up +1, down -1
    float wait = 0;                          // seconds the doors have stood, or it has been stuck
    int   aboard = 0;                        // people in it, for its weight and for the doors
    float jolt = 0;                          // a shudder, dying away
    bool  slow = false;                      // brought to a landing by hand
    std::vector<uint8_t> told;               // stops wanted, by storey: bit 1 from inside, 2 from a landing
};

class TowerLifts {
public:
    void reset(int tower, uint32_t seed);
    int  tower() const { return m_tower; }
    // `ready(n)`: may doors open onto storey n; `blocked(car)`: somebody stands in the doorway.
    void update(float dt, const std::function<bool(int)>& ready, const std::function<bool(int)>& blocked);
    void go(int car, int storey);
    // A button on a landing. The car that will be there soonest takes it. Returns which.
    int  call(int storey, int way);
    bool called(int storey) const;
    void hold(int car) { m_cars[(size_t)car].wait = 0; }
    void close(int car) { m_cars[(size_t)car].wait = 99; }
    void stick(int car);                     // between floors, if it is moving; else where it stands
    void release(int car);                   // the engineer has come: slowly to the nearest landing
    bool pry(int car);                       // by hand, near a landing only
    // The current off, or a fire: every car to the ground floor and dark, or dark where it is.
    void power(bool on);
    void recall();
    bool powered() const { return m_power; }
    const LiftCar& car(int i) const { return m_cars[(size_t)i]; }
    LiftCar&       car(int i) { return m_cars[(size_t)i]; }
    // The car open at a storey, -1: none. And whichever has this point of the world in it.
    int  openAt(int storey) const;
    int  carOf(const Vec3& p) const;
    Vec3 middle(int car) const { return towerCar(towers()[(size_t)m_tower], car, m_cars[(size_t)car].y); }
    float landing(int storey) const { return m_levels[(size_t)storey]; }
    int  storeys() const { return (int)m_levels.size(); }
private:
    void choose(LiftCar& c);
    int  nearest(float y) const;
    int  m_tower = -1;
    bool m_power = true, m_recalled = false;
    std::vector<float> m_levels;             // the floors a lift stops at: not the roof
    LiftCar m_cars[towercore::kCars];
};

} // namespace pm
