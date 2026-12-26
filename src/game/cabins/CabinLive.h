// CabinLive.h - what a car's own cabin tells the game to move and to light.
//
// A cabin in src/game/cabins fills this in next to the geometry it belongs to, in
// body space, and nothing about that car is written anywhere else: CarPlay draws
// the hands, digits, lamps and the lever from it, tests/car_design.cpp looks at
// the same points from the driver's eye.
#pragma once
#include <utility>
#include <vector>
#include "../../core/Math.h"

namespace pm {

struct CabinLive {
    // What a hand, a bar or a number shows.
    enum class Reads {
        Kmh, Mph, Rpm, Coolant,     // coolant in degrees C
        Fuel,                       // 1 full, 0 empty, of `tank` litres
        Boost,                      // 0..1 of the engine's own full boost
        Kilowatts, Horsepower,
        Hour12, Minute,             // of the clock in the game; the hand goes all the way round
        Throttle, Brake,            // 0..1
        Count
    };
    // A hand of CityModel::needle (a unit hand, along +Y, in the XY plane, facing -Z).
    // Its angle goes from `sweepFrom` at `lo` to `sweepTo` at `hi`, radians, and
    // positive turns the tip towards the driver's left: a dial that starts at the
    // lower left and ends at the lower right is +2.3 .. -2.3. Clock hands ignore both.
    struct Hand {
        Vec3  at; Quat rot;
        Reads reads = Reads::Kmh;
        float lo = 0, hi = 1, sweepFrom = 2.3f, sweepTo = -2.3f;
        float length = 1, width = 1;    // of the needle mesh
        Vec3  tint = Vec3(1.f, .04f, .01f);
        bool  far_ = false;             // away from the driver: not checked from his eye
    };
    // Digits of the game's own segment font. One glyph is .039 x .055 m at size 1.
    // Percent is what is left in the tank or the battery, Range the same in kilometres.
    enum class Writes { Kmh, Mph, Gear, Clock, Rpm, Coolant, Percent, Range };
    struct Text {
        Vec3  at; Quat rot;             // the middle of the text
        Writes writes = Writes::Kmh;
        float size = .3f, pitch = .012f;    // pitch: metres from digit to digit
        Vec3  tint = Vec3(1, 1, 1);
        bool  far_ = false;
    };
    // The four lamps every car has. Shown only when lit.
    enum class Tells { Lights, Brake, Abs, Traction };
    struct Lamp { Vec3 at; Quat rot; Tells tells = Tells::Lights; float size = .16f; };
    // A row of lights that fills up: shift lights, a digital rev band.
    struct Bar {
        Vec3  from, to; Quat rot;
        Reads reads = Reads::Rpm;
        float lo = 0, hi = 1, warnAt = 1e9f;
        int   count = 12;
        Vec3  size = Vec3(.004f, .004f, .001f);     // half sizes of one light
        Vec3  tint = Vec3(.3f, .9f, 1.f), warn = Vec3(1.f, .05f, .02f), off = Vec3(.02f, .025f, .03f);
        bool  onWheel = false;          // from, to and rot are in the frame of the rim
    };

    bool on = false;                    // false: the dashboard every car shares
    float tank = 60.f;
    std::vector<Hand> hands;
    std::vector<Text> texts;
    std::vector<Lamp> lamps;
    std::vector<Bar>  bars;
    // CityModel::lever stands at leverAt + leverSlot[gear + 1]; reverse is 0,
    // neutral 1, first 2. An automatic repeats its D for every gear.
    Vec3 leverAt, leverSlot[12];
    // A colour of the cabin that is a material of its own: leather, wood, cloth ...
    // (cityCar::Cover, CarTrim.inl). Everything else keeps the car's usual trim.
    std::vector<std::pair<Vec3, int>> covers;
};

} // namespace pm
