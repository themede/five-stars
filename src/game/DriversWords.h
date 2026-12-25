// =============================================================================
//  DriversWords.h - what is shouted, muttered and sung behind windscreens.
//
//  Sheets, as in ChatterWords.h: the occasion, who may say it (a bit for each kind of
//  driver) and the lines. The same line is not heard twice within a long while. A line
//  of a kind's own goes before one that anybody may say. Plain ASCII.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "Drivers.h"

namespace pm {

enum class DriverOn : uint8_t {
    Asleep = 0,          // the one in front does not see the green
    Blocked,             // somebody stands in the lane for no good reason
    Jam,                 // to the windscreen, after some time in it
    Sing,                // an open road, a good mood
    LetIn, Thanks,
    Siren, Gawp, Lost, Stall, Parked, Dozed,             // caught asleep
    Wave,                // to the player on foot: go on, cross
    InWay, InWayAgain,   // the player on foot stands in front
    Slow,                // the player's car crawls ahead
    Cut,                 // ... or has pushed in
    NearMiss,
    Bumped, BumpedHard,  // by him
    HitHim,              // they have driven into him
    ToHisFace,           // out of the car, only because he stands there
    Concern,             // ... or because something may be the matter with him
    MyCar,               // out of the car, looking at it
    Argue,               // to him, one after the other
    Papers, PaidWell, Refused, Tail, DriveOff, CallLaw, Sorry,
    Other, OtherBack,    // two drivers, about whose fault it was
    Shots, GoneQuiet, Rain, KnowsHim, Count
};
constexpr int kDriverOns = (int)DriverOn::Count;

struct DriverSheet { DriverOn on; uint32_t who; std::vector<const char*> lines; };
namespace driverwho {
constexpr uint32_t bit(DriverKind k) { return 1u << (int)k; }
constexpr uint32_t any = (1u << kDriverKinds) - 1u;
// Those who never raise their voice, whatever has been done to their car. The rest do.
constexpr uint32_t mild = bit(DriverKind::Sunday) | bit(DriverKind::Learner) | bit(DriverKind::Tourist) | bit(DriverKind::NightOwl) | bit(DriverKind::Chauffeur) | bit(DriverKind::Nervous) | bit(DriverKind::OldHand)
    | bit(DriverKind::Weary) | bit(DriverKind::Student) | bit(DriverKind::Music) | bit(DriverKind::Kindly) | bit(DriverKind::Nosy) | bit(DriverKind::Sleepy);
constexpr uint32_t loud = any & ~mild;
}
const std::vector<DriverSheet>& driverSheetsRoad();          // DriversWordsRoad.cpp: among cars
const std::vector<DriverSheet>& driverSheetsPlayer();        // DriversWordsPlayer.cpp: to him, and about the bump
const std::vector<DriverSheet>& driverSheetsKinds();         // DriversWordsKinds.cpp: each kind's own

class DriversWords {
public:
    struct Line { const char* text; DriverOn on; uint32_t who; };
    static const std::vector<Line>& lines();
    // A line for this occasion that nobody has heard for `rest` seconds; -1: there is none.
    static int pick(DriverOn on, DriverKind who, float random, const std::map<uint32_t, double>& said, double now, double rest = 900.0);
};

} // namespace pm
