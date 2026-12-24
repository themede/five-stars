// =============================================================================
//  JobsTune.h - every number that decides what work is worth and how long it may
//  take. Nothing else in Jobs*.cpp or JobBoard*.cpp carries a balance constant.
//
//  Pay is built from the job itself: so much for turning up, so much a kilometre,
//  so much for each minute an ordinary hand needs. That is what keeps the kinds
//  level with each other. tests/jobs_play.cpp plays them all and measures dollars a
//  minute; the band it holds them to is kBandLow..kBandHigh.
//
//  Units: metres, seconds, whole dollars.
// =============================================================================
#pragma once

namespace pm {
namespace jobtune {

// ---- pay, in the order of JobKind ------------------------------------------
struct Rate {
    float base;                 // for turning up
    float perKm;
    float perMinute;            // of the time an ordinary hand takes
    float bonus;                // the most that doing it well adds, as a share
};
constexpr Rate kRate[] = {
    {  4.0f,  3.0f, 14.0f, 0.35f },     // Cab: each fare; the bonus is the tip
    {  6.0f, 10.0f, 13.0f, 0.40f },     // Courier
    { 12.0f,  3.5f, 14.0f, 0.30f },     // Parcels
    { 10.0f,  2.5f, 15.0f, 0.25f },     // Bus
    {  8.0f,  9.0f, 12.0f, 0.40f },     // Papers
    { 14.0f,  5.0f, 15.0f, 0.25f },     // Tow
    { 10.0f,  5.0f, 14.0f, 0.50f },     // Guide
    { 10.0f,  4.0f, 14.0f, 0.45f },     // Photo
    { 12.0f,  3.0f, 14.0f, 0.50f },     // Race: the winner's purse
    { 10.0f,  2.0f, 12.0f, 0.60f },     // TimeTrial: gold
    {  8.0f, 10.0f, 13.0f, 0.35f },     // Harbour
    { 25.0f,  0.0f,  0.0f, 0.00f },     // Finds: each one
    {  0.0f,  0.0f,  0.0f, 0.00f },     // Cards: what the table pays
};
constexpr float kLevelPay  = 0.05f;      // more for each level above the first
constexpr float kRainPay   = 0.12f;      // for being out in it, on foot
constexpr float kBandLow   = 14.0f, kBandHigh = 34.0f;       // dollars a minute, measured

// ---- how long an ordinary hand takes ----------------------------------------
constexpr float kOfLimit   = 0.92f;      // of the speed limit
constexpr float kPullAway  = 6.0f;       // lost starting and stopping
constexpr float kLightWait = 5.2f;       // lost at a signalled junction, on average
constexpr float kTurnCost  = 3.0f;       // lost in a corner
constexpr float kWalkPace  = 1.45f;      // a walk
constexpr float kFootPace  = 2.70f;      // a jog, with the kerbs in it
constexpr float kKerbWait  = 1.2f;       // at each corner, on foot
constexpr float kBusPace   = 1.10f;      // a bus against a car
constexpr float kLevelHaste = 0.022f;    // each level takes this much off the slack
constexpr float kLeastSlack = 1.22f;     // and it never goes below this
// The time given: expect * slack + spare.
struct Slack { float times, spare; };
constexpr Slack kSlack[] = {
    { 1.55f, 25.0f }, { 1.60f, 25.0f }, { 1.50f, 40.0f }, { 0.00f,  0.0f }, { 1.55f, 25.0f }, { 1.55f, 35.0f },
    { 1.60f, 30.0f }, { 1.60f, 40.0f }, { 1.60f, 15.0f }, { 1.12f,  0.0f }, { 1.55f, 20.0f }, { 0.00f,  0.0f }, { 0.0f, 0.0f } };

// ---- getting there ----------------------------------------------------------
constexpr float kKerbReach = 9.0f;       // a vehicle counts as pulled up this near
constexpr float kHandReach = 2.8f;       // and a person as standing there
constexpr float kStill     = 1.3f;       // m/s; slower is stopped
constexpr float kStorey    = 3.5f;       // higher or lower than this is another road

// ---- cab --------------------------------------------------------------------
constexpr int   kFares = 2, kFaresMost = 5;
constexpr float kBoarding = 2.5f;
constexpr float kCrashMood = 0.22f, kCrashMoodPerMs = 0.030f;       // off the mood for a bump
constexpr float kRoughAccel = 5.2f, kRoughMood = 0.10f;             // m/s^2 they mind; per second over it
constexpr float kNervousSpeed = 15.5f;   // m/s in a street, for the nervous
constexpr float kLateMood = 1.0f / 40.0f;                           // a second, once late
constexpr int   kStrikes = 2;            // fares lost before the dispatcher calls you in
constexpr float kSightPass = 60.0f;      // near enough to have seen it from the window

// ---- parcels, bus, tow --------------------------------------------------------
constexpr float kHandover = 13.0f;       // out of the van, to the door and back
constexpr float kVanNear  = 45.0f;       // how far from the van a parcel is carried
constexpr float kParcelBreak = 4.0f;     // m/s lost that breaks one
constexpr float kExpressPay = 9.0f;
constexpr int   kBusSeats = 44;
constexpr float kBoardEach = 0.35f, kAlightEach = 0.25f, kDoors = 2.5f;
constexpr float kBusEarly = 6.0f, kBusPunctual = 25.0f, kBusLost = 200.0f;     // seconds off the timetable
constexpr float kBusSpare = 14.0f;       // written into the timetable at each stop
constexpr int   kBusMissed = 3;
constexpr float kHookTime = 4.0f;
constexpr float kTowSpeed = 23.0f, kTowCorner = 4.2f;               // what the strap takes
constexpr float kTowDamage = 0.13f, kTowDamagePerMs = 0.03f;
constexpr int   kTowDrops = 3;

// ---- on foot ------------------------------------------------------------------
constexpr float kHandOver = 1.5f;        // seconds at the door
constexpr float kNotOnFoot = 12.0f;      // seconds at a wheel before the customer objects
constexpr int   kKnocks = 3;             // a fragile thing stands two
constexpr float kThrowReach = 11.0f, kThrowCone = 34.0f;            // metres, degrees each side at a walk
constexpr float kThrowConePerMs = 3.2f;  // degrees lost for each m/s
constexpr float kPapersEnough = 0.70f;
constexpr float kHeavySpeed = 4.2f, kHeavyGrip = 0.30f;             // m/s with a crate; grip lost a second

// ---- the tour and the pictures --------------------------------------------------
constexpr float kGroupPace = 1.95f, kGroupNear = 14.0f, kGroupLost = 32.0f;
constexpr float kGroupPatience = 12.0f;  // seconds out of sight before one goes home
constexpr float kShowTime = 3.0f, kAskTime = 14.0f;
constexpr int   kFilm = 3;               // frames for each picture
constexpr float kShotFair = 0.45f;       // less than this is not a picture

// ---- the road -------------------------------------------------------------------
constexpr float kGateReach = 20.0f;
constexpr float kOffLine = 60.0f, kOffLineTime = 8.0f;
constexpr float kRaceHurry = 1.12f, kRaceCorner = 4.6f;             // a rival against the limit, and m/s^2 in the bends
constexpr float kRivalBest = 1.00f, kRivalWorst = 1.38f;            // times that pace takes
constexpr float kRivalLevel = 0.012f;    // each level brings the field nearer
constexpr float kPurse[3] = { 1.0f, 0.55f, 0.30f };                 // of the winner's
constexpr float kGold = 0.86f, kSilver = 0.95f, kBronze = 1.16f;    // of an ordinary hand's time
constexpr float kMedalPay[3] = { 1.6f, 1.25f, 1.0f };
constexpr int   kEntry = 10, kEntryLevel = 5;

// ---- found things, and the table ------------------------------------------------
constexpr int   kFindCount = 40;
constexpr float kFindReach = 1.8f, kFindLead = 45.0f;
constexpr int   kFindSet = 10, kFindSetPay = 100;
constexpr int   kStakes[] = { 5, 10, 20, 50 };
constexpr int   kPotMost = 5000;          // an answer that would take the pot past this is closed
constexpr float kTableReach = 12.0f;

// ---- career ---------------------------------------------------------------------
constexpr int   kLevels = 10;
constexpr int   kLevelAt[kLevels] = { 0, 3, 7, 12, 18, 26, 35, 46, 58, 72 };       // experience
constexpr int   kUnlock[] = { 0, 0, 0, 30, 0, 12, 20, 8, 60, 40, 0, 0, 5 };        // reputation
constexpr float kRepGood = 5.0f, kRepBad = 4.0f, kRepQuit = 2.0f;

} // namespace jobtune
} // namespace pm
