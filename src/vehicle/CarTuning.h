// =============================================================================
//  CarTuning.h - better parts for a car, and what they do.
//
//  Six parts, three steps each: engine, gearbox, brakes, tyres, suspension,
//  weight. A step changes the numbers the physics runs on and nothing that is
//  seen. Every part has one indicator of its own (horse power, the time of a
//  gear change, metres to a stop, g in a corner, degrees of roll, kilograms),
//  and a step always makes that one better: tests/car_tuning.cpp drives all the
//  cars of the game through all the steps.
//
//  What a step is worth depends on the car. A turbo gains more than an engine
//  that breathes by itself, a car that is already mad gains less than a van, a
//  lorry's tyres never become a sports car's, an electric car has one gear and
//  gets a shorter one.
//
//  The sheet is not worked out by a formula: a car with those numbers is driven,
//  by the same keys the player has, up to speed, to a stop and round a corner.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include "Chassis.h"

namespace pm {

enum class TunePart : uint8_t { Engine = 0, Gearbox, Brakes, Tyres, Suspension, Weight, Count };
constexpr int kTuneParts = (int)TunePart::Count;
constexpr int kTuneSteps = 3;

struct CarTune {
    uint8_t level[kTuneParts] = {};
    int  at(TunePart p) const { return level[(int)p]; }
    void set(TunePart p, int l) { level[(int)p] = (uint8_t)(l < 0 ? 0 : l > kTuneSteps ? kTuneSteps : l); }
    bool stock() const { for (uint8_t l : level) if (l) return false; return true; }
    bool operator==(const CarTune& o) const { for (int i = 0; i < kTuneParts; ++i) if (level[i] != o.level[i]) return false; return true; }
    bool operator!=(const CarTune& o) const { return !(*this == o); }
    std::string text() const;                 // "1 0 3 0 0 2"
    bool read(const char* text);              // false, and stock, for anything else
};

// What is in the car, and what has been bought for it: a step stays bought, and
// is taken out and put back for nothing.
struct CarParts {
    CarTune on, owned;
    std::string text() const { return on.text() + "  " + owned.text(); }
    bool read(const char* text);              // the twelve digits; anything else is a car without parts
};

const char* tunePartName(TunePart p);
// What is bought: "Bigger turbo". Step 0 is what the car came with.
const char* tuneStepName(const CarSetup& stock, TunePart p, int step);
int         tunePrice(const CarSetup& stock, TunePart p, int step);

CarSetup tunedSetup(const CarSetup& stock, const CarTune& t);

// What a tester writes down.
struct CarSheet {
    float hp = 0;
    float shift = 0;          // s without drive in a gear change; 0: one gear
    float final_ = 0;         // that one gear and the axle, to one
    float from = 100;         // km/h of the two below: 60 for what does not get to 100
    float sprint = 0;         // s up to it
    float stop = 0;           // m down from it
    float top = 0;            // km/h
    float grip = 0;           // g held in a corner
    float roll = 0;           // degrees of lean in it
    float mass = 0;           // kg
    float hold = 0;           // g the tyres hold in a straight line
    bool  lorry = false;
    float slide = 0;          // degrees the tail was out at most: not shown, for the test
};
CarSheet carSheet(const CarSetup& s, float from = 0.0f);      // from 0: finds out itself. ~15 ms

// The one number a part is there for, and how it is written.
struct TuneGauge {
    const char* name;
    const char* unit;
    float value;
    int   digits;
    bool  lessIsBetter;
};
TuneGauge tuneGauge(const CarSheet& s, TunePart p);

} // namespace pm
