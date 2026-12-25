#include "Fitness.h"
#include "BodyMass.h"
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <type_traits>
#include <utility>

namespace pm {

// ===========================================================================
//  Numbers. Where each comes from: docs/anatomy/fitness.md, "Numbers".
// ===========================================================================
namespace {

constexpr int G = kMuscleGroups;

// --- what a body is made of, kg per m^2 of height, man and woman ---
constexpr double kMuscleH2[2] = { 10.30, 8.10 };         // muscle .5 of FigureShape: ordinary and fit
constexpr double kFrameH2[2]  = { 8.61, 7.70 };         // bone, organs, skin, blood
constexpr double kFatRefH2[2] = { 3.45, 5.00 };         // fat of the same person
constexpr double kEssentialH2[2] = { 0.65, 1.60 };      // fat nobody can burn
constexpr double kFatHolds = 0.18;                      // water and protein in the tissue round a kilogram of fat
constexpr double kShare[2][G] = {                       // of all muscle: neck .. calves
    { .025, .065, .050, .160, .060, .040, .120, .110, .290, .080 },
    { .022, .056, .042, .150, .048, .033, .125, .120, .315, .089 } };
constexpr double kAtZero = 0.68, kPerUnit = 0.64;       // muscle of the shape -> times the ordinary
constexpr double kUntrained = 1.15;                     // most muscle of people of the street, over the ordinary under the same weight
constexpr double kLeast = 0.42, kMost = 1.96;            // the same scale: limits of a living body

// --- energy, kcal ---
constexpr double kFatKcal = 9440, kLeanKcal = 1816;     // held by a kilogram
constexpr double kFatCost = 179, kLeanCost = 229;       // work of laying it down
constexpr double kRest0 = 300, kRestLean = 22, kRestFat = 3.1;    // a day
constexpr double kTef = 0.10;                           // of what is eaten goes into eating it
constexpr double kThrift = 0.08;                        // rest goes down that much with no fuel, up when full
constexpr double kDefend = 0.60, kDefendMost = 0.16;    // ... and by the fat lost or gained lately, over the mass
constexpr double kFuelPerMuscle = 62;                   // glycogen at the most
constexpr double kGutHour = 13, kFatMostH2 = 45;       // digested in an hour by a kilogram of him; nobody eats on past that much fat
constexpr double kStomachMax = 2500, kDayWork = 0.42;   // ordinary day, kcal per kg and hour above rest
constexpr double kForbes = 4.0;                         // kg of muscle that go with a kg of fat, times the fat

// --- how fast, days ---
constexpr double kDigestDays = 2.0 / 24, kFuelDays = 1.5, kRefillDays = 0.6, kProteinDays = 3, kTrainDays = 10, kSoreDays = 1.5, kMoveDays = 1.2;
constexpr double kGrowDays = 985, kRegainDays = 90, kFadeDays = 365, kIdleDays = 90, kHeartDays = 21, kUsualDays = 1100;

// --- training ---
constexpr double kSleepMost = 40, kSoreMost = 50, kProteinMost = 650;     // hours, sets, grams a day: more changes nothing
constexpr double kCourseGrows = 4, kCourseMost = 120;   // chosen so that ten weeks give a beginner about 6 kg (Bhasin 1996: 6.1)
constexpr double kOwedDays = 140, kPaidDays = 90;       // of courses to owe all; to pay all back
constexpr double kCrashForce = 0.25, kCrashBreath = 0.35, kCrashMelts = 8;
constexpr double kSkill = 0.18;                         // more force from the same muscle, trained
constexpr double kSetsScale = 7, kSoreSets = 25;        // sets a week for 63% of the most; how soon a session tires
constexpr double kBearing[G] = { .8, .6, .7, 1.1, .6, .5, 1.2, 1.2, 1.15, 1.3 };    // how much of the own weight it carries
constexpr double kGrows[G] = { 1, 1.1, 1.1, 1.05, 1.1, 1, .95, 1, .97, .85 };       // how far training takes it, against the rest
constexpr double kPerFatH2 = 0.025;                     // more muscle per kg/m^2 of fat carried
constexpr double kInBed[G] = { .95, .88, .88, .80, .88, .92, .80, .70, .71, .54 };  // what is left after months in bed
constexpr double kHeartBed = 0.5, kHeartMost = 0.40, kHeartWork = 0.2;

double sat(double x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
double mix(double a, double b, double t) { return a + (b - a) * t; }
double bound(double x, double lo, double hi) { return x < lo ? lo : x > hi ? hi : x; }
float sound(float v, float otherwise) { return std::isfinite(v) ? v : otherwise; }
float mixf(float a, float b, float t) { return a + (b - a) * t; }
double by(const double (&v)[2], double female) { return mix(v[0], v[1], female); }

// Muscle that age leaves with the same life.
double ageMuscle(double age) {
    const double at[7] = { 35, 50, 60, 70, 80, 90, 91 }, v[7] = { 1, .95, .89, .82, .73, .64, .64 };
    if (age <= at[0]) return 1;
    int i = 0;
    while (i < 5 && age > at[i + 1]) ++i;
    return mix(v[i], v[i + 1], sat((age - at[i]) / (at[i + 1] - at[i])));
}

// Share of fat of somebody of whom only the index is known. bodyFatShare() is a
// straight line and makes the old and the heavy too fat (women over 70: 47%, 42
// by DXA). Gallagher 2000 bends; DXA reads a point and a half more. Children keep the line.
double usualFatShare(float age, float female, float bmi) {
    const double man = 1 - sat(female), i = std::max((double)bmi, 12.0);
    const double grown = 0.01 * (66.0 - 848 / i + 0.079 * age - 16.4 * man + 0.05 * man * age + 39.0 * man / i);
    return mix(bodyFatShare(age, female, bmi), bound(grown, 0.04, 0.60), sat((age - 16) / 4));
}

// A child has less lean body for its height than a grown person.
double childScale(float age, float female) {
    if (age >= 20.0f) return 1;
    const auto leanIndex = [female](float a) {
        const float i = bodyMassIndexFor(a, female, 0.0f);
        return (double)(i * (1.0f - bodyFatShare(a, female, i)));
    };
    return leanIndex(age) / leanIndex(20.0f);
}

// What a body of this height, sex and age is measured against.
struct Frame {
    double h2, bones, essential, fatRef, age, growing, keeps, ref[G], all = 0;
    explicit Frame(const FitBody& b) {
        const double f = sat(b.female), a = b.age(), k = childScale((float)a, (float)f);
        h2 = (double)b.height * b.height;
        age = a;
        growing = a < 18 ? 1 : 0;
        keeps = ageMuscle(a);
        bones = by(kFrameH2, f) * h2 * k;
        essential = by(kEssentialH2, f) * h2 * k;
        fatRef = by(kFatRefH2, f) * h2 * k;
        for (int g = 0; g < G; ++g) all += ref[g] = by(kMuscleH2, f) * h2 * k * mix(kShare[0][g], kShare[1][g], f);
    }
    // A heavy body trains the legs that carry it.
    double load(int g, double fat) const { return bound(1 + kPerFatH2 * kBearing[g] * (fat - fatRef) / h2, 0.8, 1.7); }
    double ordinary(const FitBody& b, int g) const { return b.nature[g] * keeps * load(g, b.fat); }
};

double sumOf(const double (&v)[G]) { double s = 0; for (double x : v) s += x; return s; }
double massIn(const FitBody& b, const Frame& f) { return f.bones + (1 + kFatHolds) * b.fat + sumOf(b.muscle); }
double restIn(const FitBody& b, const Frame& f) {
    const double lean = f.bones + kFatHolds * b.fat + sumOf(b.muscle);
    return (kRest0 + kRestLean * lean + kRestFat * b.fat) * (1 - 0.007 * std::max(f.age - 60, 0.0)) *
           (1 + kDefend * bound((b.fat - b.usualFat) / massIn(b, f), -kDefendMost, kDefendMost));
}
// What still goes down.
double roomIn(const FitBody& b) { return b.fat > kFatMostH2 * b.height * b.height ? 0 : std::max(kStomachMax - b.stomach, 0.0); }
double thrift(double full) { return 1 + kThrift * (2 * full - 1); }
double fuelMax(const FitBody& b) { return kFuelPerMuscle * std::max(sumOf(b.muscle), 1.0); }
double trained(double setsAWeek) { return 1 - std::exp(-setsAWeek / kSetsScale); }

// ---------------------------------------------------------------------------
//  Ten minutes of a body.
// ---------------------------------------------------------------------------
constexpr double kStepDays = kFitStep / kDay;
double gone(double days) { return 1 - std::exp(-kStepDays / days); }

void step(FitBody& b, const FitRules& rules, FitLedger& book) {
    static const double digest = gone(kDigestDays), settle = gone(kFuelDays), refill = gone(kRefillDays), protein = gone(kProteinDays), forget = gone(kTrainDays),
                        heal = gone(kSoreDays), habit = gone(kMoveDays);
    const double pace = std::isfinite(rules.pace) ? bound(rules.pace, 0, 100) : 1;
    const Frame f(b);
    FitBody::Pending& n = b.now;
    const double hours = kFitStep / 3600, mass = massIn(b, f);

    // --- the day: digestion, sleep, habits ---
    const double part0 = b.stomach > 0 ? std::min(digest, kGutHour * mass * hours / b.stomach) : 0;
    const double in = b.stomach * part0, gram = b.stomachProtein * part0;
    b.stomach -= in;
    b.stomachProtein -= gram;
    b.protein = std::min(b.protein + (gram / kStepDays - b.protein) * protein, kProteinMost);
    const double asleep = sat(n.sleep / kFitStep);
    // Seven and a half hours keep even; the more is owed, the deeper the sleep.
    b.sleepDebt = bound(b.sleepDebt + hours * (0.5 * (1 - asleep) - asleep * (1.1 + 0.03 * b.sleepDebt)), 0, kSleepMost);
    b.move += (n.work / hours - b.move) * habit;
    b.cardio += (n.cardio / hours - b.cardio) * habit;
    const double use = std::sqrt(sat(b.move / 0.35));

    // --- energy at hand ---
    const double full = b.fuel / fuelMax(b);
    const double rest = restIn(b, f) * kStepDays * thrift(full);
    b.usualFat += (b.fat - b.usualFat) * (1 - std::exp(-kStepDays * pace / kUsualDays));
    const double out = kTef * in + rest + n.work * mass;
    b.fuel += in - out;
    book.spent += out;
    book.stored += -in;                                    // left the stomach; comes back below as fuel, fat and muscle
    double kept = in - out;                                // what this step puts into fuel and tissue

    // --- muscle: what training and habit ask for ---
    const double feed = sat(full / 0.4), meat = 0.6 + 0.4 * sat((b.protein / mass - 0.5) / 1.1);
    const double rested = 1 - 0.3 * sat((b.sleepDebt - 12) / 24), old = mix(1, 0.5, sat((f.age - 40) / 40));
    const double regain = 1 - std::exp(-kStepDays * pace / kRegainDays), helped = b.course > 0 ? 1.0 : 0.0, crash = crashOf(b),
                 grow = 1 - std::exp(-kStepDays * pace * (1 + (kCourseGrows - 1) * helped) / kGrowDays);
    const double ceiling = helped > 0 ? std::max(b.ceiling, kHelpedCeiling) : b.ceiling;
    const double fade = 1 - std::exp(-kStepDays * pace * mix((1 + sat((f.age - 40) / 40)) / kIdleDays, 1 / kFadeDays, use));    // the old lose it faster in bed
    double hold[G], room[G];
    for (int g = 0; g < G; ++g) {
        const double sets = n.sets[g] > 0 ? n.sets[g] * std::exp(-b.sore[g] / kSoreSets) : 0;
        b.train[g] += -b.train[g] * forget + sets * 7 / kTrainDays;
        b.sore[g] = std::min(b.sore[g] - b.sore[g] * heal + n.sets[g], kSoreMost);
        const double did = b.train[g] > 1e-9 ? trained(b.train[g]) : 0, r = b.muscle[g] / f.ref[g];
        const double usual = f.ordinary(b, g), top = std::max(ceiling * kGrows[g] * f.keeps, usual);
        const double base = usual * mix(kInBed[g], 1, use), aim = bound(base + (top - base) * did, kLeast, kMost);
        hold[g] = 1 - 0.75 * did * meat;
        room[g] = r < std::max(top, usual) ? 1 : 0;
        if (f.growing > 0) continue;
        double d = 0;
        if (r < aim) {
            const double gate = feed * meat * rested * old * (1 - crash);
            d = (std::max(base - r, 0.0) * regain +
                 (aim - std::max(r, base)) * grow) * gate;
        } else {
            d = (aim - r) * std::min(r > top ? fade * (1 + kCrashMelts * crash) : fade, 1.0);
        }
        d *= f.ref[g];
        b.muscle[g] += d;
        if (pace > 0) {                                    // the clock's energy pays for the clock's share
            const double real = d / pace;
            b.fuel -= real * kLeanKcal + std::max(real, 0.0) * kLeanCost;
            const double cost = std::max(real, 0.0) * kLeanCost;
            book.spent += cost;
            kept -= cost;
        }
    }

    // --- what is over or missing goes to fat and muscle ---
    const double top = fuelMax(b);
    // What is missing is fetched sooner than what is over is put away: on a diet
    // the blood stays full and the fat goes.
    double flow = b.fuel - 0.5 * top;
    flow *= flow < 0 ? refill : settle;
    flow = std::max(flow, b.fuel - top);
    flow = std::min(flow, b.fuel);
    b.fuel -= flow;
    if (f.growing > 0) {
        book.spent += flow;                                // growing up, or less running about
        kept -= flow;
    } else if (flow > 0) {
        double part[G], sum = 0;
        for (int g = 0; g < G; ++g) sum += part[g] = room[g] * b.muscle[g] * kBearing[g];
        const double q = sum > 0 ? kForbes / std::max(b.fat, 1.0) : 0;
        const double dF = flow / (kFatKcal + kFatHolds * kLeanKcal + kFatCost + q * (kLeanKcal + kLeanCost)), dM = q * dF;
        b.fat += dF * pace;
        if (sum > 0) for (int g = 0; g < G; ++g) b.muscle[g] += dM * pace * part[g] / sum;
        const double cost = dF * kFatCost + dM * kLeanCost;
        book.spent += cost;
        kept -= cost;
    } else if (flow < 0) {
        // Deep hunger, with no fuel left, takes twice the muscle.
        const double empty = 1 - sat(full / 0.15);
        double part[G], sum = 0;
        for (int g = 0; g < G; ++g) sum += part[g] = std::max(b.muscle[g] - kLeast * f.ref[g], 0.0) * hold[g];
        const double q = kForbes * (1 + empty) / std::max(b.fat, 0.5) * sum / std::max(sumOf(b.muscle), 1.0);
        const double perFat = kFatKcal + kFatHolds * kLeanKcal, scale = std::max(pace, 1e-6);
        double dF = std::min(-flow / (perFat + q * kLeanKcal), std::max(b.fat - f.essential, 0.0) / scale);
        double dM = std::min((-flow - dF * perFat) / kLeanKcal, sum / scale);
        const double missing = std::max(-flow - dF * perFat - dM * kLeanKcal, 0.0);
        if (pace > 0) {
            b.fat -= dF * pace;
            if (sum > 0) for (int g = 0; g < G; ++g) b.muscle[g] -= dM * pace * part[g] / sum;
        }
        book.unmet += missing;
        kept += missing;
    }
    for (int g = 0; g < G; ++g) b.muscle[g] = bound(b.muscle[g], kLeast * f.ref[g], kMost * f.ref[g]);
    book.stored += kept;

    // --- the heart ---
    const double heartAim = mix(kHeartBed, 1, use) + kHeartMost * (1 - std::exp(-b.cardio / kHeartWork));
    b.heart += (heartAim - b.heart) * (1 - std::exp(-kStepDays * pace / kHeartDays));

    // --- a course, and the bill ---
    const double days = kStepDays * pace;
    if (b.course > 0) {
        b.owed = std::min(b.owed + std::min(days, b.course) / kOwedDays, 1.0);
        b.course = b.course - days > 1e-6 ? b.course - days : 0.0;     // the sum of the steps is not exact
    } else {
        b.owed = std::max(b.owed - days / kPaidDays, 0.0);
    }

    ++b.steps;
    n = FitBody::Pending();
}

} // namespace

// ===========================================================================
//  Living.
// ===========================================================================
float eat(FitBody& b, const Meal& m, FitLedger* book) {
    if (!(m.kcal > 0) || !std::isfinite(m.kcal)) return 0;
    const double share = sat(roomIn(b) / m.kcal);
    b.stomach += m.kcal * share;
    b.stomachProtein += std::isfinite(m.protein) ? bound(m.protein, 0, 0.25 * m.kcal) * share : 0;
    if (book) { book->eaten += m.kcal * share; book->stored += m.kcal * share; }
    return (float)share;
}

void beyondNature(FitBody& b, bool on) { b.ceiling = on ? std::max(b.ceiling, kHelpedCeiling) : kNaturalCeiling; }

bool takeCourse(FitBody& b, float days) {
    if (!(days > 0) || !std::isfinite(days) || b.age() < 18 || b.course >= kCourseMost - 1) return false;
    b.course = std::min(b.course + days, kCourseMost);
    return true;
}

void live(FitBody& b, double seconds, const Living& l, const FitRules& rules, FitLedger* book) {
    if (!(seconds > 0) || !std::isfinite(seconds)) return;
    seconds = std::min(seconds, 100 * 365.25 * kDay);
    const auto rate = [](float v, double most) { return std::isfinite(v) ? bound(v, 0, most) : 0.0; };
    const double work = rate(l.work, 25), cardio = std::min(rate(l.cardio, 25), work), sleep = rate(l.sleep, 1);
    const double kcal = rate(l.kcal, 4000), protein = rate(l.protein, 300);
    FitLedger none;
    FitLedger& bk = book ? *book : none;
    while (seconds > 0) {
        const double left = kFitStep - b.now.seconds;
        const bool whole = seconds >= left - 1e-6;         // a rounding error is not a step of its own
        const double t = whole ? std::max(left, 0.0) : seconds, h = t / 3600;
        b.now.seconds += t;
        b.now.work += work * h;
        b.now.cardio += cardio * h;
        b.now.sleep += sleep * t;
        for (int g = 0; g < G; ++g) b.now.sets[g] += rate(l.sets[g], 60) * h;
        if (kcal > 0) {
            const double down = std::min(kcal * h, roomIn(b));
            b.stomach += down;
            b.stomachProtein += protein * down / kcal;
            bk.eaten += down;
            bk.stored += down;
        }
        if (whole) step(b, rules, bk);
        seconds -= whole ? std::max(t, 1e-6) : t;
    }
}

namespace {
struct Pace2 { double v, met; };
// Compendium 2011: walking 2 to 4 mph, running 5 to 14 mph, on the level.
const Pace2 kOnFoot[] = { { 0, 1.3 }, { 0.3, 2.0 }, { 0.894, 2.8 }, { 1.34, 3.5 }, { 1.565, 4.3 }, { 1.79, 5.0 }, { 2.235, 8.3 }, { 2.68, 9.8 },
                          { 3.13, 11.0 }, { 3.58, 11.8 }, { 4.02, 12.8 }, { 4.47, 14.5 }, { 4.92, 16.0 }, { 5.36, 19.0 }, { 6.26, 23.0 } };
constexpr int kOnFootRows = (int)(sizeof(kOnFoot) / sizeof(kOnFoot[0]));

Living working(double met) {
    Living l;
    l.work = (float)std::max(met - 1, 0.0);
    l.cardio = l.work * (float)sat((l.work - 3.5) / 2);
    return l;
}
void trains(Living& l, std::initializer_list<std::pair<MuscleGroup, float>> sets, float k) {
    for (const auto& s : sets) l.sets[s.first] = s.second * k;
}
} // namespace

Living moving(float speed) {
    const double v = std::isfinite(speed) ? bound(speed, 0, 6.26) : 0;
    int i = 0;
    while (i < kOnFootRows - 2 && v > kOnFoot[i + 1].v) ++i;
    Living l = working(mix(kOnFoot[i].met, kOnFoot[i + 1].met, sat((v - kOnFoot[i].v) / (kOnFoot[i + 1].v - kOnFoot[i].v))));
    // Running is a little training for the legs; walking is ordinary life.
    trains(l, { { kGluteMuscles, .27f }, { kThighMuscles, .33f }, { kCalfMuscles, .5f }, { kCoreMuscles, .1f } }, (float)sat((v - 1.8) / 1.2));
    return l;
}

Living lifting(uint32_t groups, float effort) {
    const float e = saturate(effort);
    Living l = working(mix(3.5, 6.0, e));
    int n = 0;
    for (int g = 0; g < G; ++g) n += (groups >> g) & 1u;
    // 16 hard sets an hour, most of them for more than one muscle.
    for (int g = 0; g < G; ++g) if ((groups >> g) & 1u) l.sets[g] = std::min(16.0f * 1.5f * e / (float)n, 12.0f * e);
    return l;
}

Living doing(Act a, float effort) {
    const float e = std::isfinite(effort) ? saturate(effort) : 0.5f;
    Living l;
    switch (a) {
        case Act::Lie:    return working(1.0);
        case Act::Sleep:  l = working(1.0); l.sleep = 1; return l;
        case Act::Sit:    return working(1.3);
        case Act::Stand:  return working(mix(1.3, 1.8, e));
        case Act::Walk:   return moving(lerpf(0.9f, 1.79f, e));
        case Act::Run:    return moving(lerpf(2.2f, 5.4f, e));
        case Act::Swim:   l = working(mix(5.8, 9.8, e));
                          trains(l, { { kShoulderMuscles, 1.5f }, { kBackMuscles, 1.5f }, { kChestMuscles, 1.f }, { kUpperArmMuscles, 1.f }, { kCoreMuscles, .6f } }, 0.5f + e);
                          return l;
        case Act::Climb:  l = working(mix(5.8, 7.5, e));
                          trains(l, { { kForearmMuscles, 4.f }, { kBackMuscles, 3.f }, { kUpperArmMuscles, 2.f }, { kShoulderMuscles, 1.5f }, { kCoreMuscles, 1.5f } }, 0.5f + e);
                          return l;
        case Act::Stairs: l = working(mix(4.0, 8.8, e));
                          trains(l, { { kGluteMuscles, 2.f }, { kThighMuscles, 2.f }, { kCalfMuscles, 1.5f } }, 0.5f + e);
                          return l;
        case Act::Fight:  l = working(mix(7.8, 12.8, e));
                          trains(l, { { kShoulderMuscles, 1.5f }, { kUpperArmMuscles, 1.f }, { kCoreMuscles, 1.5f }, { kNeckMuscles, .5f }, { kCalfMuscles, .5f } }, 0.5f + e);
                          return l;
        case Act::Lift:   return lifting(kWholeBody, e);
        case Act::Carry:  l = working(mix(4.0, 8.0, e));
                          trains(l, { { kBackMuscles, 1.5f }, { kForearmMuscles, 2.f }, { kCoreMuscles, 1.f }, { kGluteMuscles, 1.f }, { kThighMuscles, 1.f } }, 0.5f + e);
                          return l;
        default:          return l;
    }
}

Living routine(const FitBody& b, const Routine& r) {
    Living l;
    const float day = clampf(r.day, 0, 2);
    float work = (float)kDayWork * std::min(day, 1.0f) + 0.40f * std::max(day - 1.0f, 0.0f);
    const float run = std::max(r.cardio, 0.0f) / 168.0f, runWork = 8.8f;
    // A session tires as it goes: what the sets are worth is their mean over it.
    const float each = std::max(r.sets, 0.0f) / std::max(r.sessions, 1.0f);
    const float worth = each > 0.01f ? (float)((1 - std::exp(-each / kSoreSets)) * kSoreSets) / each : 1.0f;
    int n = 0;
    for (int g = 0; g < G; ++g) if ((r.groups >> g) & 1u) { l.sets[g] = std::max(r.sets, 0.0f) * worth / 168.0f; ++n; }
    const float gym = std::max(r.sets, 0.0f) * (float)n / (16.0f * 1.5f) / 168.0f;      // share of the week spent there
    work += run * runWork + gym * 4.5f;
    l.work = work;
    l.cardio = run * runWork;
    l.sleep = clampf(r.sleep, 0, 24) / 24.0f;
    const double kcal = r.kcal > 0 ? r.kcal : keepKcal(b, work) + r.surplus;
    l.kcal = (float)std::max(kcal, 0.0) / 24.0f;
    l.protein = std::min(std::max(r.protein, 0.0f) * (float)massOf(b) / 24.0f, 0.1f * l.kcal);
    return l;
}

Meal foodOf(Food f) {
    static const Meal menu[(int)Food::Count] = {
        { 95, 0.5f }, { 5, 0.3f }, { 140, 0 }, { 155, 1.6f }, { 250, 3 }, { 300, 11 }, { 550, 25 }, { 380, 4 }, { 285, 12 }, { 180, 5 },
        { 450, 22 }, { 550, 45 }, { 600, 60 }, { 160, 30 }, { 800, 40 } };
    return (int)f < (int)Food::Count ? menu[(int)f] : Meal();
}

// ===========================================================================
//  Reading.
// ===========================================================================
double massOf(const FitBody& b) { return massIn(b, Frame(b)); }
double leanOf(const FitBody& b) { return massOf(b) - b.fat; }
double muscleOf(const FitBody& b) { return sumOf(b.muscle); }
double fatShare(const FitBody& b) { return b.fat / massOf(b); }
double energyIn(const FitBody& b) { return kFatKcal * b.fat + kLeanKcal * (kFatHolds * b.fat + sumOf(b.muscle)) + b.fuel + b.stomach; }
double restingKcal(const FitBody& b) { return restIn(b, Frame(b)) * thrift(b.fuel / fuelMax(b)); }
double keepKcal(const FitBody& b, float work) { return (restIn(b, Frame(b)) + std::max(work, 0.0f) * 24.0 * massOf(b)) / (1 - kTef); }

float hungerOf(const FitBody& b) {
    // An empty stomach .4, no fuel .3 more; the rest, or less of it, by what
    // the body has lost or put on against what it is used to.
    const Frame f(b);
    const double full = b.fuel / fuelMax(b), used = std::max(b.usualFat, 0.6 * f.fatRef);
    double usual = 0;
    for (int g = 0; g < G; ++g) usual += f.ordinary(b, g) * f.ref[g];
    const double more = (used - b.fat) / used;              // fat put on takes hunger away, but not from an empty blood
    const double lost = (more < 0 ? std::max(more, -0.3) * sat(2 * full) : std::min(more, 1.0)) + 1.5 * bound(1 - sumOf(b.muscle) / usual, 0, 0.5);
    return (float)sat(0.40 * (1 - sat(b.stomach / 500)) + 0.30 * bound(1 - 2 * full, -1, 1) + std::min(lost, 0.6));
}
double forceOf(const FitBody& b) {
    // With nothing in the blood the lean feel it more: a body lighter by hunger is not a faster one.
    const Frame f(b);
    const double left = b.fat / f.essential - 1, thin = bound(1 - b.fat / std::max(b.usualFat, 0.6 * f.fatRef), 0, 1);
    return mix(0.90 - 0.45 * thin, 1, sat(b.fuel / fuelMax(b) / 0.25)) * mix(0.65, 1, sat(left / 0.6)) * (1 - kCrashForce * crashOf(b));
}
double skillOf(const FitBody& b) {
    // Whoever trains gets stronger long before he gets bigger.
    double did = 0;
    for (double t : b.train) did += (t > 0 ? trained(t) : 0) / G;
    return 1 + kSkill * did;
}
float tiredOf(const FitBody& b) {
    double sore = 0;
    for (double s : b.sore) sore += sat(s / 20) / G;
    return (float)sat(sat((b.sleepDebt - 6) / 30) + 0.4 * sore + 0.4 * (1 - sat(b.fuel / fuelMax(b) / 0.2)));
}
float staminaOf(const FitBody& b) {
    // The heart feeds an ordinary body; muscle put on by lifting asks for more
    // oxygen than it brings.
    const Frame f(b);
    const double m = sumOf(b.muscle), fed = f.bones + kFatHolds * b.fat + std::min(m, f.all) + 0.35 * std::max(m - f.all, 0.0);
    const double years = 1 - 0.01 * std::max(f.age - 30, 0.0);
    return (float)(b.heart * fed / massIn(b, f) / 0.85 * years * mix(1, 0.93, sat(b.female)) * forceOf(b) * (1 - kCrashBreath * crashOf(b)) / (1 - kCrashForce * crashOf(b)));
}
bool wastingAway(const FitBody& b) { return b.fuel < 0.01 * fuelMax(b) && b.fat <= Frame(b).essential * 1.02; }

// ===========================================================================
//  Kilograms <-> picture <-> numbers.
// ===========================================================================
FigureShape shapeOf(const FitBody& b) {
    const Frame f(b);
    FigureShape s;
    for (int g = 0; g < G; ++g) s.muscle[g] = clampf((float)((b.muscle[g] / f.ref[g] - kAtZero) / kPerUnit), 0, kMaxMuscle);
    // fatShareOf() rises all the way: halving finds where it says what we weigh.
    const float share = (float)(b.fat / massIn(b, f)), fem = saturate(b.female);
    float lo = 0, hi = kMaxFat;
    for (int i = 0; i < 24; ++i) {
        const float mid = 0.5f * (lo + hi);
        (fatShareOf(mid, fem) < share ? lo : hi) = mid;
    }
    s.fat = 0.5f * (lo + hi);
    s.fatPlace = b.fatPlace;
    return s;
}

float shapeStep(const FigureShape& a, const FigureShape& b) {
    float d = std::max(std::fabs(a.fat - b.fat), 0.5f * std::fabs(a.fatPlace - b.fatPlace));
    for (int g = 0; g < G; ++g) d = std::max(d, std::fabs(a.muscle[g] - b.muscle[g]));
    return d;
}

namespace {

FitBody someone(const BodySpec& c) {                       // c is canonical, with its height
    FitBody b;
    b.height = c.height;
    b.female = c.female;
    b.bornAge = c.age;
    return b;
}

// Everything that makes the kilograms stay as they are.
void atRest(FitBody& b, double native = 1.0) {              // up to `native` times the ordinary is theirs without training
    const Frame f(b);
    double most = kLeast;
    for (int g = 0; g < G; ++g) most = std::max(most, b.muscle[g] / f.ref[g]);
    for (int g = 0; g < G; ++g) {
        const double r = b.muscle[g] / f.ref[g], usual = f.keeps * f.load(g, b.fat);
        b.nature[g] = (float)std::min(r / usual, native);
        const double base = f.ordinary(b, g);
        b.ceiling = std::max(b.ceiling, (float)((base + (r - base) / 0.93) / (f.keeps * kGrows[g])));
    }
    for (int g = 0; g < G; ++g) {
        const double r = b.muscle[g] / f.ref[g], base = f.ordinary(b, g), top = std::max((double)b.ceiling * kGrows[g] * f.keeps, base);
        b.train[g] = r > base + 1e-6 ? -kSetsScale * std::log(1 - bound((r - base) / (top - base), 0, 0.95)) : 0;
    }
    b.fuel = 0.5 * fuelMax(b);
    b.protein = 1.2 * massIn(b, f);
    b.move = kDayWork;
    b.usualFat = b.fat;
}

BodySpec whole(const BodySpec& who) {
    BodySpec s = canonicalSpec(who);
    if (s.height <= 0.0f) { s.height = typicalHeight(s.age, s.female); s = canonicalSpec(s); }
    return s;
}

} // namespace

// Fat and muscle, kg, of somebody of whom only the weight is known.
static void madeOf(const Physique& p, const Frame& f, double& fat, double& muscle) {
    fat = std::max((double)p.mass * usualFatShare(p.age, p.female, p.bmi()), 1.6 * f.essential);      // thin, not starving
    muscle = p.mass - f.bones - (1 + kFatHolds) * fat;
    if (muscle < 1.02 * kLeast * f.all) {                  // the line of the survey left too little: hold the mass
        muscle = 1.02 * kLeast * f.all;
        fat = std::max((p.mass - f.bones - muscle) / (1 + kFatHolds), f.essential);
    }
    for (int i = 0; i < 6 && !(f.growing > 0); ++i) {      // what no life without training builds is fat after all
        double most = 0;
        for (int g = 0; g < G; ++g) most += kUntrained * f.keeps * f.ref[g] * f.load(g, fat);
        if (muscle <= most) break;
        fat = (p.mass - f.bones - most) / (1 + kFatHolds);
        muscle = most;
    }
    muscle = p.mass - f.bones - (1 + kFatHolds) * fat;
}

FitBody fitFromShape(const BodySpec& who, const FigureShape& shape) {
    FitBody b = someone(whole(who));
    const Frame f(b);
    const FigureShape usual;                               // for a number that is not a number
    b.fatPlace = clampf(sound(shape.fatPlace, 0), -1, 1);
    for (int g = 0; g < G; ++g) b.muscle[g] = f.ref[g] * (kAtZero + kPerUnit * clampf(sound(shape.muscle[g], usual.muscle[g]), 0, kMaxMuscle));
    const double share = fatShareOf(sound(shape.fat, usual.fat), b.female);
    b.fat = share * (f.bones + sumOf(b.muscle)) / (1 - (1 + kFatHolds) * share);
    atRest(b);
    return b;
}

FitBody fitFromSpec(const BodySpec& who) {
    const Physique p = makePerson(who).phys;
    FitBody b = someone(whole(who));
    b.height = p.height;
    const Frame f(b);
    double m = 0, sum = 0;
    madeOf(p, f, b.fat, m);
    for (int g = 0; g < G; ++g) sum += b.muscle[g] = f.ref[g] * f.load(g, b.fat);
    for (double& x : b.muscle) x *= m / sum;
    b.fatPlace = lerpf(-0.3f, 0.4f, saturate(b.female) * (1.0f - 0.7f * saturate((p.age - 45.0f) / 15.0f)));
    atRest(b, 1.5);
    return b;
}

BodySpec specOf(const FitBody& b, const BodySpec& who) {
    BodySpec s = who;
    s.age = b.age();
    s.height = b.height;
    s.female = b.female;
    s.bmi = 0;
    s.build = buildForIndex(clampf(s.age, kPlanMinAge, kPlanMaxAge), saturate(s.female), (float)(massOf(b) / ((double)b.height * b.height)));
    return s;
}

Person personOf(const FitBody& b, const BodySpec& who) {
    Person r = makePerson(specOf(b, who));
    Physique& p = r.phys;
    // What the formulas of Physique took this weight to be made of.
    const Frame f(b);
    const double fat0 = (double)p.mass * bodyFatShare(p.age, p.female, p.bmi()), lean0 = p.mass - fat0;
    // Its strength was measured on people of this age: on the muscle they have, not on what that line leaves them.
    double usualFat = 0, muscle0 = 1;
    madeOf(p, f, usualFat, muscle0);
    const double mass = massIn(b, f), lean = mass - b.fat, muscle = sumOf(b.muscle);
    p.lean *= (float)(lean / lean0);
    p.mass = (float)mass;
    // Force goes with the cross section of the MUSCLE; strengthPerKg() counts
    // all that is lean, so vigour carries the difference.
    const float force = (float)forceOf(b);
    p.vigour *= (float)std::pow(muscle / lean / (muscle0 / lean0), 0.667) * force * (float)skillOf(b);
    // A belly lies low and a chest high: what this figure adds to the usual centre.
    FitBody same = b;
    same.fat = f.fatRef;
    for (int g = 0; g < G; ++g) same.muscle[g] = f.ref[g];
    p.com += bodyMassOf(b, r.plan).com.y - bodyMassOf(same, r.plan).com.y;
    // More to carry on the same legs: slower. Physique has no such rule of its own.
    const Physique usual = physiqueFor(p.age, p.female, p.height, 0.0f);
    const float k = p.strengthPerKg() / usual.strengthPerKg();
    p.dash *= clampf(std::pow(k, 0.45f), 0.4f, 1.12f) * mixf(0.8f, 1.0f, force);
    p.pace *= clampf(std::pow(k, 0.20f), 0.6f, 1.0f);
    return r;
}

// ===========================================================================
//  Other people.
// ===========================================================================
namespace {

struct Dice {
    uint64_t s;
    explicit Dice(uint32_t seed) : s(seed * 0xD1342543DE82EF95ull + 0x2545F4914F6CDD1Dull) {}
    float one() {
        s += 0x9E3779B97F4A7C15ull;
        uint64_t z = s;
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        z ^= z >> 31;
        return (float)(z >> 40) / 16777216.0f;
    }
    float bell() { return one() + one() + one() + one() - 2.0f; }       // -2 .. 2, spread .58
};

struct Kind { float ageMin, ageMax, women, taller, shoulders, heart; };
const Kind kKinds[(int)Figure::Count] = {
    { 18, 75, .50f, 0, 0, 1.00f },          // Ordinary
    { 18, 75, .50f, 0, 0, 1.00f },          // Thin
    { 18, 75, .45f, 0, 0, 1.35f },          // Runner
    { 18, 65, .40f, .02f, .4f, 1.20f },     // Athlete
    { 22, 62, .15f, 0, .7f, 1.00f },        // Bodybuilder
    { 25, 55, .05f, .08f, .8f, 1.00f },     // Strongman
    { 25, 75, .50f, 0, 0, 1.00f },          // Stout
    { 25, 70, .50f, 0, 0, 1.00f } };        // Obese

// The figures are drawn of the young. The same life at 75 has less muscle and the same fat.
void age(FitBody& b) {
    const Frame f(b);
    for (int g = 0; g < G; ++g) b.muscle[g] = std::max(b.muscle[g] * f.keeps, 1.02 * kLeast * f.ref[g]);
    b.ceiling = kNaturalCeiling;
    atRest(b);
}

FitPerson deal(Figure f, uint32_t seed, float women, const PeopleMix& mix) {
    const Kind& k = kKinds[(int)f];
    Dice d(seed);
    PeopleMix m = mix;
    m.female = women;
    m.ageMin = std::max(mix.ageMin, k.ageMin);             // randomFit() asks only where the two meet
    m.ageMax = std::max(std::min(mix.ageMax, k.ageMax), m.ageMin);
    uint32_t rng = seed;
    BodySpec s = randomSpec(rng, m);
    s.height = clampf(s.height + k.taller, 1.40f, 2.15f);
    s.shoulders = clampf(s.shoulders + k.shoulders, -2.5f, 2.5f);

    FitPerson p;
    p.figure = f;
    FigureShape b = figureShape(f);
    const float all = 0.10f * d.bell();
    for (float& x : b.muscle) x = clampf(x + all + 0.06f * d.bell(), 0, kMaxMuscle);
    b.fat = clampf(b.fat * (1.0f + 0.20f * d.bell()), 0, kMaxFat);
    b.fatPlace = clampf(b.fatPlace + lerpf(-0.3f, 0.4f, s.female) + 0.4f * d.bell(), -1, 1);
    p.body = fitFromShape(s, b);
    age(p.body);
    heartOf(p.body, f);
    p.shape = shapeOf(p.body);
    p.who = personOf(p.body, s);
    return p;
}

} // namespace

void heartOf(FitBody& b, Figure f) {
    b.heart = f < Figure::Count ? kKinds[(int)f].heart : 1;
    b.cardio = -kHeartWork * std::log(1 - bound((b.heart - 1) / kHeartMost, 0, 0.95));
}

FitPerson figurePerson(Figure f, uint32_t seed, float female) {
    if ((int)f >= (int)Figure::Count) f = Figure::Ordinary;
    return deal(f, seed, female < 0 ? kKinds[(int)f].women : saturate(female), PeopleMix());
}

float placeShare(Place p, Figure f) {
    //                                            -    thin  runner athl. bodyb. strong stout obese
    static const float t[(int)Place::Count][(int)Figure::Count] = {
        /* Street  */ { 0, .015f, .020f, .040f, .004f, .003f, 0, 0 },
        /* Gym     */ { 0, .050f, .060f, .360f, .160f, .040f, .050f, 0 },
        /* IronGym */ { 0, .010f, 0, .280f, .450f, .180f, 0, 0 },
        /* Park    */ { 0, .030f, .350f, .120f, .005f, 0, 0, 0 },
        /* Beach   */ { 0, .040f, .040f, .200f, .040f, .005f, 0, 0 },
        /* Diner   */ { 0, .010f, 0, .010f, .002f, .010f, .200f, .120f },
        /* Docks   */ { 0, .010f, 0, .180f, .010f, .070f, .080f, 0 } };
    if ((int)p >= (int)Place::Count || (int)f >= (int)Figure::Count) return 0;
    if (f != Figure::Ordinary) return t[(int)p][(int)f];
    float rest = 1;
    for (float x : t[(int)p]) rest -= x;
    return rest;
}

FitPerson randomFit(uint32_t& rng, Place place, float special, const PeopleMix& mix) {
    const BodySpec plain = randomSpec(rng, mix);
    Dice d(rng);
    float roll = d.one();
    const float k = saturate(special);
    for (int i = 1; i < (int)Figure::Count; ++i) {
        const float share = k * placeShare(place, (Figure)i);
        const Kind& kind = kKinds[i];
        if (roll < share) {
            if (mix.ageMin > kind.ageMax || mix.ageMax < kind.ageMin) break;      // no such people of that age: an ordinary one
            // Half women in the mix: as usual for the figure. None or all: none or all.
            const float women = mix.female < 0.5f ? 2.0f * mix.female * kind.women : lerpf(kind.women, 1.0f, saturate(2.0f * mix.female - 1.0f));
            return deal((Figure)i, rng ^ 0xA5C35A3Cu, women, mix);               // not the numbers the next one is made of
        }
        roll -= share;
    }
    FitPerson p;
    p.who = makePerson(plain);                             // exactly as the game deals them today
    p.body = fitFromSpec(plain);
    p.shape = shapeOf(p.body);
    if (k > 0) p.who = personOf(p.body, plain);            // beside figures the same rules for all; else as the game deals them
    return p;
}

Figure nearestFigure(const FigureShape& s) {
    int best = 0;
    float least = 1e9f;
    for (int i = 0; i < (int)Figure::Count; ++i) {
        const FigureShape f = figureShape((Figure)i);
        float d = 4.0f * sq(f.fat - s.fat);                // fat is seen first
        for (int g = 0; g < G; ++g) d += (float)(2 * kShare[0][g] + 0.1) * 0.7f * sq(f.muscle[g] - s.muscle[g]);
        if (d < least) { least = d; best = i; }
    }
    return (Figure)best;
}

// ===========================================================================
//  Bytes.
// ===========================================================================
namespace {

uint16_t sumOfBytes(const uint8_t* p, int n) {             // CRC-16, polynomial 0x1021
    uint16_t c = 0xFFFF;
    for (int i = 0; i < n; ++i) {
        c = (uint16_t)(c ^ (p[i] << 8));
        for (int k = 0; k < 8; ++k) c = (uint16_t)((c & 0x8000) ? (c << 1) ^ 0x1021 : c << 1);
    }
    return c;
}

struct Writer {
    uint8_t* p;
    void bytes(uint32_t v, int n) { for (int i = 0; i < n; ++i) *p++ = (uint8_t)(v >> (8 * i)); }
    void num(double v, double unit, int n) {
        const double most = n == 1 ? 255.0 : 65535.0;
        bytes((uint32_t)std::llround(std::isfinite(v) ? bound(v / unit, 0, most) : 0.0), n);
    }
};
struct Reader {
    const uint8_t* p;
    uint32_t bytes(int n) { uint32_t v = 0; for (int i = 0; i < n; ++i) v |= (uint32_t)*p++ << (8 * i); return v; }
    double num(double unit, int n) { return bytes(n) * unit; }
};

// One list for both ways, so they cannot drift apart.
template <class F> void fields(F&& io, FitBody& b) {
    io(b.height, 1e-4, 2); io(b.female, 1.0 / 255, 1); io(b.bornAge, 0.01, 2); io(b.ceiling, 0.0001, 2);
    for (float& x : b.nature) io(x, 0.008, 1);
    io(b.fat, 0.004, 2); io(b.usualFat, 0.004, 2);
    for (double& x : b.muscle) io(x, 0.0006, 2);
    for (double& x : b.train) io(x, 0.2, 1);
    for (double& x : b.sore) io(x, 0.2, 1);
    io(b.fuel, 0.1, 2); io(b.stomach, 0.1, 2); io(b.stomachProtein, 0.01, 2); io(b.protein, 0.01, 2); io(b.sleepDebt, 0.25, 1);
    io(b.move, 0.0005, 2); io(b.cardio, 0.0005, 2); io(b.heart, 0.0001, 2);
    io(b.now.seconds, 0.01, 2); io(b.now.work, 0.0001, 2); io(b.now.cardio, 0.0001, 2); io(b.now.sleep, 0.01, 2);
    for (double& x : b.now.sets) io(x, 0.05, 1);
    io(b.course, 0.5, 1); io(b.owed, 1.0 / 255, 1);        // zeros in a save from before there were courses
}

} // namespace

void packFit(const FitBody& body, uint8_t out[kFitBytes]) {
    FitBody b = body;
    b.stomach = std::min(b.stomach, kStomachMax);
    Writer w{ out };
    w.bytes(kFitVersion, 1);
    w.bytes((uint8_t)(int8_t)std::lround(clampf(b.fatPlace, -1, 1) * 100.0f), 1);
    w.bytes(b.steps, 4);
    fields([&w](auto& v, double unit, int n) { w.num((double)v, unit, n); }, b);
    while (w.p < out + kFitBytes - 2) w.bytes(0, 1);
    w.bytes(sumOfBytes(out, kFitBytes - 2), 2);
}

bool unpackFit(const uint8_t* in, size_t count, FitBody& out) {
    if (!in || count < (size_t)kFitBytes || in[0] != kFitVersion) return false;
    if ((in[kFitBytes - 2] | in[kFitBytes - 1] << 8) != sumOfBytes(in, kFitBytes - 2)) return false;
    FitBody b;
    Reader r{ in + 1 };
    b.fatPlace = (float)(int8_t)r.bytes(1) * 0.01f;
    b.steps = r.bytes(4);
    fields([&r](auto& v, double unit, int n) { v = (std::decay_t<decltype(v)>)r.num(unit, n); }, b);
    // The sum is right and the numbers are not: written by something else.
    if (std::fabs(b.fatPlace) > 1.001f || b.height < kPlanMinHeight - 0.001f || b.height > kPlanMaxHeight + 0.001f ||
        b.bornAge < kPlanMinAge - 0.01f || b.bornAge > kPlanMaxAge + 0.01f || b.steps > 5300000u) return false;
    if (b.now.seconds > kFitStep || b.now.sleep > b.now.seconds + 0.02 || b.stomach > kStomachMax + 0.1) return false;
    const Frame f(b);
    if (b.fat < 0.9 * f.essential || b.heart < 0.3 || b.heart > 1.8 || b.ceiling < 1 || b.ceiling > 4) return false;
    for (int g = 0; g < G; ++g)
        if (b.muscle[g] < 0.98 * kLeast * f.ref[g] || b.muscle[g] > 1.02 * kMost * f.ref[g]) return false;
    out = b;
    return true;
}

void packShape(const FigureShape& s, uint8_t out[kShapeBytes]) {
    Writer w{ out };
    w.bytes(kShapeVersion, 1);
    for (float m : s.muscle) w.num(m, kMaxMuscle / 250.0, 1);
    w.num(s.fat, kMaxFat / 250.0, 1);
    w.bytes((uint8_t)(int8_t)std::lround(clampf(s.fatPlace, -1, 1) * 100.0f), 1);
    w.bytes(sumOfBytes(out, kShapeBytes - 1) & 255u, 1);
}

bool unpackShape(const uint8_t* in, size_t count, FigureShape& out) {
    if (!in || count < (size_t)kShapeBytes || in[0] != kShapeVersion || in[kShapeBytes - 1] != (sumOfBytes(in, kShapeBytes - 1) & 255u)) return false;
    FigureShape s;
    for (int g = 0; g < G; ++g) { if (in[1 + g] > 250) return false; s.muscle[g] = in[1 + g] * kMaxMuscle / 250.0f; }
    if (in[1 + G] > 250) return false;
    s.fat = in[1 + G] * kMaxFat / 250.0f;
    const int place = (int8_t)in[2 + G];
    if (place < -100 || place > 100) return false;
    s.fatPlace = (float)place * 0.01f;
    out = s;
    return true;
}

} // namespace pm
