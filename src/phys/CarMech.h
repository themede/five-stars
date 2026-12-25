// =============================================================================
//  CarMech.h - what stops working when which part is crushed.
//
//  A car dies of its parts, not of a number that runs out. The lattice says
//  what became of the room each part sits in and of the distances between
//  them; every part has its own reason to give up on that; and what it was
//  for stops, with whatever follows from that in its own time:
//
//    radiator     its room is squeezed past the air round it: it is holed, the
//                 water runs out, the engine boils and seizes minutes later
//    belt         something reaches the front of the block: alternator and
//                 water pump stand still
//    sump         the subframe comes up into it: the oil runs out and the
//                 bearings go within a minute or so
//    engine       its bay closes round it: done there and then
//    gearbox      the same: nothing it is given comes out of it
//    battery      crushed: no starter; with the belt gone too, no spark. An
//                 electric car's pack cuts itself off
//    fuel tank    squeezed past the air above the fuel: a seam opens. A dry
//                 tank stops the engine
//    half shaft   pulled out of its joint or bent past it; the propshaft too
//    tie rod      torn off or folded: the wheel goes where the road takes it
//    air tanks    a truck's, holed: no brakes but the springs, which come on
//    brake hose   torn off with its corner: that circuit pushes nothing (the
//                 other half of the car still brakes; a truck loses that tank)
//
//  Nothing here is health, and nothing here is a rule about a speed: a wall
//  taken at 30 leaves all of it whole because at 30 the front end folds before
//  it has reached any of it.
//
//  How the room is read. Round every part's box the nearest nodes of the
//  bodywork say how the metal there has been stretched and squeezed: the one
//  linear map that carries them best from where the factory put them to where
//  they are (weighed by distance). Its determinant is what is left of the
//  room, and it carries any point beside them along. So it needs no nodes for
//  the part itself, and it is the same for a car and for a truck.
//
//  It looks only while the lattice is awake. What runs out, runs out asleep.
//  The results go to the chassis (Vehicle::setFaults) and the engine
//  (Engine::setCare); an undamaged car is left alone to the last bit.
// =============================================================================
#pragma once
#include <vector>
#include "CarHybrid.h"
#include "CarSystem.h"
#include "../vehicle/AirBrakes.h"

namespace pm {

enum class MechPart : uint8_t { Radiator = 0, Belt, Sump, Engine, Gearbox, Battery, FuelTank, AirTanks, Count };
enum class MechLink : uint8_t { HalfShaft = 0, TieRod, BrakeHose, Count };   // one a wheel

class CarMech : public CarSystem {
public:
    // ---- asking ------------------------------------------------------------
    bool  has(MechPart p) const { return m_part[(int)p].there; }
    bool  broken(MechPart p) const { return m_part[(int)p].broken; }
    bool  broken(MechLink l, int wheel) const { return m_link[(int)l][wheel]; }
    bool  propshaftBroken() const { return m_prop; }
    // What is left of what it holds, 0..1 of full.
    float coolant() const { return m_water.level; }
    float oil() const     { return m_oil.level; }
    float fuel() const    { return m_fuel.level; }
    // l/s running out now.
    float leaking(MechPart p) const;
    // Where it is now, crushed as it is, world: what steams, drips or burns.
    Vec3  place(const CarHybrid& car, MechPart p) const;
    // Null for brakes with fluid in them.
    const AirBrakes* air() const { return m_hasAir ? &m_air : nullptr; }
    // The worst it has been through, 1 where it gives: for tests and tuning.
    float strain(MechPart p) const { return m_part[(int)p].worst; }
    float strain(MechLink l, int wheel) const { return m_strain[(int)l][wheel]; }
    float strainPropshaft() const { return m_propStrain; }

    // ---- doing -------------------------------------------------------------
    // As the crash does it: a shot radiator, a hose cut by a stone.
    void breakPart(CarHybrid& car, MechPart p);
    void breakLink(CarHybrid& car, MechLink l, int wheel);
    void breakPropshaft(CarHybrid& car);

    void attach(CarHybrid& car) override;
    void detach(CarHybrid& car) override;
    void beforeStep(CarHybrid& car, float dt) override;
    void afterStep(CarHybrid& car, float dt) override;
    void repair(CarHybrid& car) override;
    void save(std::vector<float>& out) const override;
    bool load(CarHybrid& car, const float* in, int count) override;

private:
    // The bodywork round a box: which nodes speak for it, and how much.
    struct Spot {
        Vec3 at, half;                    // body axes, as built
        std::vector<int>   node;
        std::vector<float> w;             // adds up to 1
        std::vector<Vec3>  p;             // the nodes as built, from their middle
        Vec3  mid;
        float inv[3][3];
        Vec3  axis[3], now;               // the map's columns; where the middle is now
        Vec3  to(const Vec3& p0) const { const Vec3 d = p0 - mid; return now + axis[0] * d.x + axis[1] * d.y + axis[2] * d.z; }
        float lost() const;               // of its volume, 0..1
    };
    struct Part {
        bool  there = false, broken = false;
        int   def = -1;                   // index into VehicleDef::parts: what an event names
        float worst = 0.0f;
        Spot  spot;                       // the room it sits in
    };
    struct Fluid {
        float litres = 0.0f, level = 1.0f;
        float hole = 0.0f;                // l/s when full
        void  drain(float dt);
    };

    void aim(const CarHybrid& car, Spot& s, const std::vector<int>& nodes, const Vec3& at, const Vec3& half);
    bool measure(const CarHybrid& car, Spot& s) const;
    void look(CarHybrid& car, float dt);
    void strainPart(CarHybrid& car, MechPart p, float strain);
    void fail(CarHybrid& car, MechPart p);
    void failLink(CarHybrid& car, MechLink l, int wheel);
    void failPropshaft(CarHybrid& car);
    void tell(CarHybrid& car, CrashEventType type, const Vec3& at, int index, float value, int part);
    void run(CarHybrid& car, float dt);   // what runs out, and what that stops
    void apply(CarHybrid& car);
    int  brakeMate(const CarHybrid& car, int wheel) const;

    CarHybrid* m_car = nullptr;
    Part  m_part[(int)MechPart::Count];
    bool  m_link[(int)MechLink::Count][kMaxWheels] = {};
    float m_strain[(int)MechLink::Count][kMaxWheels] = {};
    float m_pull[(int)MechLink::Count][kMaxWheels] = {};      // the strain now, its ringing taken out
    bool  m_prop = false;
    float m_propStrain = 0.0f;
    Fluid m_water, m_oil, m_fuel;
    bool  m_hasAir = false;
    AirBrakes m_air;

    std::vector<int> m_shell;             // the nodes that are bodywork
    Spot  m_block;                        // engine and gearbox, as one lump
    Spot  m_corner[kMaxWheels];           // where the hose, the strut and the tie rod sit
    Spot  m_diff[kMaxWheels / 2];
    bool  m_transaxle[kMaxWheels / 2] = {};   // its half shafts come out of the gearbox
    bool  m_electric = false;
    float m_heatMass = 34.0e3f;
    bool  m_hurt = false;                 // something for apply() to say
    bool  m_told[2] = {};                 // the engine: stopped, dead
};

} // namespace pm
