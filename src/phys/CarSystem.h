// =============================================================================
//  CarSystem.h - what plugs into a CarHybrid, and what a crash tells the game.
//
//  A car that crashes is more than its lattice: panels come loose, glass goes,
//  coolant runs out. Each of those is a CarSystem of its own (CarParts,
//  CarGlass, CarMech): it reads the lattice after every outer step, keeps its
//  own state, and says what happened through the one queue the car has
//  (CarHybrid::events). None of them edits CarHybrid, and none knows of the
//  game: sound, particles, the HUD and the crowd read the queue.
//
//  Order in an outer step: every system's beforeStep, the chassis, the
//  lattice, the rigid body read back, then every system's afterStep in the
//  order they were added.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "../core/Math.h"

namespace pm {

class CarHybrid;

enum class CrashEventType : uint8_t {
    Hit,             // the body met something: value = J taken this step
    Scrape,          // its skin slid along something: every tenth of a second at a
                     // place, and when it is over. index = lattice node, dir = the
                     // stretch of the thing it went along (world, m), value = J of
                     // friction since the last of it, point = the middle of it on the skin
    PartLoose,       // a panel off its latch: index = lattice group
    PartOff,         // ... and gone: index = lattice group, value = m/s it left at.
                     // What it carries (a door's window and mirror) goes with it
                     // without an event of its own
    WheelOff,        // index = wheel station, value = m/s it left at
    GlassCracked,    // index = CarLattice::glass (a side's front and rear windows
    GlassBurst,      // may share one: `part` tells them apart)
    LampBroken,      // index = CarLattice::lamps, -1 if the lattice has none for it
    TyreBurst,       // index = 0..3
    AirbagFired,     // index = 0 driver, 1 passenger, 2 left curtain, 3 right
    RadiatorLeak,    // value = litres a second
    OilLeak,
    FuelLeak,
    BrakeLeak,       // index = the wheel whose hose is off, -1 a truck's air tanks
    BatteryDead,
    EngineStalled,   // stopped, may start again
    EngineDead,      // stopped, will not
    DrivelineBroken, // a half shaft: index = wheel station. The gearbox (its
                     // `part`) or the propshaft: -1
    FireStarted,
    FireOut,
    SteeringBroken,  // a tie rod: index = wheel station
    BeltBroken,      // the alternator and the water pump stand still
    AirLost,         // a truck's: its spring brakes are on. value = bar left
};

struct CrashEvent {
    CrashEventType type = CrashEventType::Hit;
    int   index = -1;
    Vec3  point;             // world
    Vec3  dir;               // world, the way it went
    float value = 0.0f;
    int   part = -1;         // index into VehicleDef::parts, for what is a part
};

class CarSystem {
public:
    virtual ~CarSystem() = default;
    // The lattice has just been built (or built again): look up what is needed.
    virtual void attach(CarHybrid& car) = 0;
    // The car is leaving its world (or this system the car): take back whatever
    // was put into the world for it.
    virtual void detach(CarHybrid& car) { (void)car; }
    // Before the chassis reads the driver: a dead engine takes the throttle.
    virtual void beforeStep(CarHybrid& car, float dt) { (void)car; (void)dt; }
    // The step is done and the rigid body read back. Runs asleep or awake.
    virtual void afterStep(CarHybrid& car, float dt) = 0;
    // As it left the factory. The car has already put its lattice, wheels and
    // chassis back.
    virtual void repair(CarHybrid& car) { attach(car); }
    // Flat numbers for a saved game. load() comes after the car's own state is
    // back and starts from an attached system; it returns false on a wrong count.
    virtual void save(std::vector<float>& out) const { (void)out; }
    virtual bool load(CarHybrid& car, const float* in, int count) { (void)car; (void)in; return count == 0; }
};

} // namespace pm
