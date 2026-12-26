// =============================================================================
//  Fitness.h - how eating, moving, training and time change a body.
//
//  A person is kept in kilograms: fat, and muscle for each MuscleGroup. Food
//  goes in as kilocalories, living takes them out, and what is left over or
//  missing is paid in fat and muscle. Everything else is read off those
//  kilograms: the picture (FigureShape), the joints and the thickness of today's
//  body (BodySpec) and what the body can do (Physique, by its own formulas).
//
//      FitBody me = fitFromSpec(heroSpec);
//      eat(me, foodOf(Food::Burger));                        // when it happens
//      live(me, dt * clockSpeed, moving(speed));             // every frame
//      live(me, 8 * 3600, doing(Act::Sleep));                // or a night
//      live(me, 30 * kDay, routine(me, Routine()));          // or a month
//      FigureShape s = shapeOf(me);  Person p = personOf(me, heroSpec);
//
//  TIME. `seconds` are seconds of the game's clock. Inputs are only collected
//  until ten minutes of body time are full, and then the body takes one step of
//  that fixed size. So a frame, a night and a month in one call walk through the
//  very same steps: the length of a frame cannot change the result.
//  FitRules::pace is the one factor for a game that is faster than life: how many
//  days of growing and shrinking one day of the clock stands for. Meals, sleep
//  and hunger stay on the clock.
//
//  Grown people. Under 18 a child is hungry and tired like anybody, but its fat
//  and muscle stay where BodySpec put them: growing up is not training.
//
//  Sources of every number and the wiring: docs/anatomy/fitness.md.
//  Units: kilograms, metres, years, kilocalories, seconds; hours where it says so.
// =============================================================================
#pragma once
#include <cstddef>
#include <cstdint>
#include "../anim/BodyShape.h"
#include "Person.h"

namespace pm {

// Most muscle training can build, over the ordinary: by nature, and with help.
constexpr float kNaturalCeiling = 1.62f, kHelpedCeiling = 2.0f;
constexpr double kDay = 86400.0, kFitStep = 600.0;      // seconds of the clock

// ---------------------------------------------------------------------------
//  One body. Plain data, copy it freely. Start from fitFromSpec() or
//  fitFromShape(): a FitBody nobody filled in has no muscle.
// ---------------------------------------------------------------------------
struct FitBody {
    // --- who it is: does not change by living ---
    float height = kRefHeight, female = 0.0f, bornAge = 30.0f;   // age when `steps` was 0
    float fatPlace = 0.0f;                  // FigureShape::fatPlace
    float ceiling = kNaturalCeiling;        // most muscle training can build, over the ordinary
    float nature[kMuscleGroups] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };   // what ordinary life keeps, the same scale

    // --- kilograms ---
    double fat = 11.0;
    double muscle[kMuscleGroups] = {};      // both sides together

    // --- days ---
    double train[kMuscleGroups] = {};       // hard sets a week, as the muscle remembers them
    double sore[kMuscleGroups] = {};        // sets it has not recovered from
    double fuel = 0;                        // kcal at hand (glycogen); half full = eating what is spent
    double stomach = 0, stomachProtein = 0; // kcal and grams not digested yet
    double protein = 0;                     // grams a day, lately
    double sleepDebt = 0;                   // hours
    double move = 0, cardio = 0;            // kcal per kg and hour above rest, lately; the part that trains the heart
    double usualFat = 11.0;                 // what the body is used to and defends, kg
    double heart = 1;                       // oxygen it can bring, 1 = ordinary
    double course = 0;                      // days of the body a course still works, see takeCourse()
    double owed = 0;                        // 0 .. 1: what the body has to pay when it ends
    uint32_t steps = 0;                     // of kFitStep, lived so far

    // --- the step that is not full yet ---
    struct Pending { double seconds = 0, work = 0, cardio = 0, sleep = 0, sets[kMuscleGroups] = {}; } now;

    float age() const { return bornAge + (float)(steps * (kFitStep / (365.25 * kDay))); }
};

// The game runs at this one (the user, 25 December 2026); 1 is life, for tests.
constexpr float kGamePace = 10.0f;
struct FitRules {
    float pace = 1.0f;       // days of body change in one day of the clock, 1 = life, up to 100
};

// Where the energy went. Only for tests and the panel; pass nullptr otherwise.
// eaten + unmet == spent + stored, always.
struct FitLedger { double eaten = 0, spent = 0, stored = 0, unmet = 0; };

// ---------------------------------------------------------------------------
//  What the person is doing, as rates. Hold one of these for as long as it lasts.
// ---------------------------------------------------------------------------
struct Living {
    float work = 0.3f;                      // kcal per kg and hour above rest (MET - 1)
    float cardio = 0.0f;                    // the part of it hard enough for the heart
    float sleep = 0.0f;                     // share of the time asleep
    float kcal = 0.0f, protein = 0.0f;      // eaten per HOUR: only for skipped time, else eat()
    float sets[kMuscleGroups] = {};         // hard sets per HOUR
};

enum class Act : uint8_t { Lie, Sleep, Sit, Stand, Walk, Run, Swim, Climb, Stairs, Fight, Lift, Carry, Count };
Living doing(Act a, float effort = 0.5f);   // effort 0 easy .. 1 all out
Living moving(float metresPerSecond);       // on foot: standing, walking or running by the speed

// Lifting for chosen groups: bit g of the mask = MuscleGroup g.
constexpr uint32_t kWholeBody = (1u << kMuscleGroups) - 1;
constexpr uint32_t kPushDay = 1u << kChestMuscles | 1u << kShoulderMuscles | 1u << kUpperArmMuscles;
constexpr uint32_t kPullDay = 1u << kBackMuscles | 1u << kUpperArmMuscles | 1u << kForearmMuscles | 1u << kNeckMuscles;
constexpr uint32_t kLegDay  = 1u << kThighMuscles | 1u << kGluteMuscles | 1u << kCalfMuscles | 1u << kCoreMuscles;
Living lifting(uint32_t groups, float effort = 0.8f);

// Weeks and months as one rate, for time the game skips.
struct Routine {
    float surplus = 0.0f;                   // kcal a day over what keeps the weight now
    float kcal = 0.0f;                      // > 0: this many kcal a day instead
    float protein = 1.2f;                   // g per kg and day
    float sleep = 8.0f;                     // hours a night
    float sets = 0.0f;                      // hard sets a week for every group in `groups`
    float sessions = 2.0f;                  // ... in so many sessions
    uint32_t groups = kWholeBody;
    float cardio = 0.0f;                    // hours of running a week
    float day = 1.0f;                       // the rest of the day: 0 in bed .. 1 ordinary .. 2 on their feet
};
Living routine(const FitBody& b, const Routine& r);

// ---------------------------------------------------------------------------
struct Meal { float kcal = 0, protein = 0; };                  // grams
enum class Food : uint8_t { Apple, Coffee, Soda, Beer, Donut, HotDog, Burger, Fries, PizzaSlice, Salad, Sandwich,
                            ChickenRice, Steak, ProteinShake, Dinner, Count };
Meal foodOf(Food f);

// Eats what still fits and returns the share that did, 0..1.
float eat(FitBody& b, const Meal& m, FitLedger* book = nullptr);
void  live(FitBody& b, double seconds, const Living& doing, const FitRules& rules = FitRules(), FitLedger* book = nullptr);

// Past the natural limit, or back under it: what was built above then fades
// within a year or two, training or not. The player may (the user, 25 December
// 2026); what it costs is for the game to say. Saved with the body.
void beyondNature(FitBody& b, bool on);
// How the player does it (the user, 25 December 2026): a course and the crash after it.
// While it works, trained muscle grows four times as fast and past the natural limit.
// Every day of it is owed: when it ends he is weaker, short of breath, builds nothing,
// and what is over the limit melts. The next course hides that, and the debt grows.
// Days of the BODY: 70 are 7 days of the clock at kGamePace. False under 18 or when
// more would change nothing. The money is the business of who sells it.
constexpr float kCourseDays = 70.0f;
bool takeCourse(FitBody& b, float days = kCourseDays);
inline float crashOf(const FitBody& b) { return b.course > 0 ? 0.0f : (float)b.owed; }   // 0 .. 1, felt now

// ---------------------------------------------------------------------------
//  Reading a body.
// ---------------------------------------------------------------------------
double massOf(const FitBody& b);            // kg on the scales
double leanOf(const FitBody& b);            // all that is not fat
double muscleOf(const FitBody& b);
double fatShare(const FitBody& b);          // 0..1
double energyIn(const FitBody& b);          // kcal in fat, lean tissue, fuel and stomach
double restingKcal(const FitBody& b);       // a day, lying still
double keepKcal(const FitBody& b, float work = 0.42f);   // eaten a day to stay the same
float  hungerOf(const FitBody& b);          // 0 full .. .4 time to eat .. .7 nothing in the blood .. 1 wasting
double forceOf(const FitBody& b);           // 1, down to .5 without fuel and fat: what hunger takes from the muscle
void   heartOf(FitBody& b, Figure f);       // the heart that goes with a figure, and the running that keeps it: a picture has none
double skillOf(const FitBody& b);           // 1 .. 1.18: what training adds to the force of the same muscle
float  tiredOf(const FitBody& b);           // 0 fresh .. 1 worn out; eight hours of sleep win back 1 to 9 hours of debt
float  staminaOf(const FitBody& b);         // oxygen per kg over a fit man of 30: divide the drain of effort by it
bool   wastingAway(const FitBody& b);       // nothing left to burn: the game should take health

// ---------------------------------------------------------------------------
//  Kilograms <-> the picture <-> the numbers of the game.
// ---------------------------------------------------------------------------
FigureShape shapeOf(const FitBody& b);
// The largest change of any number of the shape: mix a new body when it has
// grown past about .02, not every frame.
float shapeStep(const FigureShape& a, const FigureShape& b);

// A person who lives an ordinary life stays exactly like this. Muscle over the
// ordinary is taken as trained: it goes when the training stops.
FitBody fitFromShape(const BodySpec& who, const FigureShape& shape);
// Everybody the game has already: fat by bodyFatShare() of Physique.h, the rest lean.
FitBody fitFromSpec(const BodySpec& who);

// The same person with the weight and age they have now. Height and proportions stay.
BodySpec specOf(const FitBody& b, const BodySpec& who);
// makePerson() of that, and then: the true mass and lean mass, strength by the
// muscle that is really there, slower on foot the more is carried.
Person personOf(const FitBody& b, const BodySpec& who);

// ---------------------------------------------------------------------------
//  Other people.
// ---------------------------------------------------------------------------
struct FitPerson {
    Figure    figure = Figure::Ordinary;    // Ordinary = one of the population, thin or stout as they come
    FigureShape shape;
    Person    who;
    FitBody   body;                         // may be thrown away: only needed by somebody who will change
};
// One believable person of a kind. `female` < 0: as usual for that figure.
FitPerson figurePerson(Figure f, uint32_t seed, float female = -1.0f);

enum class Place : uint8_t { Street, Gym, IronGym, Park, Beach, Diner, Docks, Count };
float placeShare(Place p, Figure f);        // 0..1; Ordinary = the rest
// Takes ONE step of `rng`, like randomSpec(). Whoever comes out Ordinary has
// exactly the spec randomSpec() would have given: `special` = 0 is today's street.
FitPerson randomFit(uint32_t& rng, Place p = Place::Street, float special = 1.0f, const PeopleMix& mix = PeopleMix());
// The ready figure that looks most like this: what a crowd shares.
Figure nearestFigure(const FigureShape& s);

// ---------------------------------------------------------------------------
//  Bytes, little endian. A reader refuses a version it does not know, a wrong
//  check sum and any number out of range, and leaves `out` alone.
// ---------------------------------------------------------------------------
constexpr int kFitBytes = 104, kShapeBytes = 14;
constexpr uint8_t kFitVersion = 1, kShapeVersion = 1;
void packFit(const FitBody& b, uint8_t out[kFitBytes]);                 // the save: everything
bool unpackFit(const uint8_t* bytes, size_t count, FitBody& out);
void packShape(const FigureShape& s, uint8_t out[kShapeBytes]);           // the net: the picture alone
bool unpackShape(const uint8_t* bytes, size_t count, FigureShape& out);

} // namespace pm
