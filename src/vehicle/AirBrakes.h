// =============================================================================
//  AirBrakes.h - the air a truck stops with, and what happens without it.
//
//  Air works a truck's brakes twice over. The pedal lets it into the chambers,
//  and it holds back the springs that are the parking brake: a car that loses
//  its fluid does not stop, a truck that loses its air does not go.
//
//  Three tanks, as the rules want them: the front axle's, the rear axles', and
//  the one that holds the springs off. A valve between them shuts at 5.5 bar,
//  so a leak in one leaves the others that much. The compressor turns with the
//  engine; every push on the pedal takes a chamberful out of the tanks.
//
//  It knows no crash. phys/CarMech tells it what has been torn, or a game does
//  that has a truck on its rigid chassis; apply() puts the result into the
//  Vehicle's faults.
// =============================================================================
#pragma once
#include <vector>
#include "Chassis.h"

namespace pm {

class AirBrakes {
public:
    enum Circuit { Front = 0, Rear, Park, Circuits };

    // Tanks full, nothing torn. Only a vehicle whose brakes are worked by air
    // (VehicleDef::brakeDelay) has any of this.
    void init(const Vehicle& car);
    // Every step, before the vehicle's own. `pedal` as the driver has it.
    void update(float dt, const Vehicle& car, float pedal);
    // Brake lines and parking brake of `f` as the air leaves them.
    void apply(ChassisFaults& f) const;

    float pressure(Circuit c) const { return m_bar[c]; }   // bar on the gauge
    void  setPressure(float bar) { for (float& p : m_bar) p = bar; }
    bool  warning() const;               // the lamp and the buzzer
    // 0..1 of the spring brakes' force that is on for want of air.
    float springs() const;

    // A hole in a tank, mm^2 (more adds up).
    void holeTank(Circuit c, float mm2) { m_hole[c] += mm2; }
    // The hose to one wheel's brake. Where the parking brake is, there are two:
    // the one that holds its spring off is always full.
    void tearHose(int wheel) { m_torn[wheel] = true; }
    bool hoseTorn(int wheel) const { return m_torn[wheel]; }

    void save(std::vector<float>& out) const;
    // From what save() wrote; false if that is not it. Moves `in` on.
    bool load(const float*& in, const float* end);

private:
    Circuit circuitOf(int wheel) const { return wheel < 2 ? Front : Rear; }
    float m_bar[Circuits] = {};
    float m_hole[Circuits] = {};
    float m_pedal = 0.0f;                // how far the chambers have been filled
    bool  m_filling = false;             // the governor: on below cut-in, off at cut-out
    int   m_wheels = 0;
    bool  m_torn[kMaxWheels] = {};
    bool  m_spring[kMaxWheels] = {};     // has a spring brake
};

} // namespace pm
