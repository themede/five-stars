// =============================================================================
//  Person.h - one whole person: where the joints are, what they weigh, and what
//  they can do, all out of the same few numbers.
//
//  BodySpec (BodyPlan.h) says who it is. planFor() makes the joints of it and
//  physiqueFor() the mass and the strength; each is right alone, and used side
//  by side by hand they drift apart: a long legged girl of eight would walk
//  like her joints and weigh like somebody else. makePerson() is the one place
//  that puts them together, so everything that takes a Physique gets the leg,
//  the arm and the eyes this body really has.
//
//      Person p = makePerson(spec);
//      rig.build(p.plan);
//      ctrl.applyPhysique(p.phys);
//
//  This is also where a street full of people comes from (randomPerson), and
//  the sixteen bytes a person is saved and sent as (packSpec).
//
//  Lives apart from Physique.cpp because it needs planFor(): dozens of tests
//  link Physique.cpp without BodyPlan.cpp.
//
//  Sources and measured spread: docs/skeleton/person.md.
//  Units: metres, kilograms, years.
// =============================================================================
#pragma once
#include <cstddef>
#include <cstdint>
#include "../anim/BodyPlan.h"
#include "Physique.h"

namespace pm {

struct Person {
    BodySpec spec;       // canonical: rounded as packSpec stores it, height filled in
    Physique phys;
    BodyPlan plan;
};

// Any spec gives a usable person: what is out of range is clamped. The same
// spec gives the same person, bit for bit, on every machine with this build.
Person makePerson(const BodySpec& who);

// ---------------------------------------------------------------------------
//  Other people.
//
//  Stature, body mass index and how the two go together are the United States
//  as measured (NHANES 2015-2018), for every age from 2 to 85 and both sexes.
//  Proportions (legs, arms, shoulders ...) are in standard deviations already,
//  so they are plain bell curves; long legs come with long arms.
//
//  Grown people only unless asked for: children are never put on a street, in
//  a fight or under a car by a default.
// ---------------------------------------------------------------------------
struct PeopleMix {
    float ageMin = 18.0f, ageMax = 85.0f;     // years
    float female = 0.5f;                      // share of women
    float fadeFrom = 60.0f;                   // everybody below is as likely ...
    float oldest = 0.25f;                     // ... and at 85 this much as likely
    float spread = 1.0f;                      // 0 = everybody typical for their age
};

// Takes exactly ONE step of the caller's random sequence whatever it deals.
BodySpec randomSpec(uint32_t& rng, const PeopleMix& mix = PeopleMix());
Person   randomPerson(uint32_t& rng, const PeopleMix& mix = PeopleMix());

// The population itself, for anybody who wants a percentile: z in standard
// deviations, 0 = the median person of that age and sex.
float populationHeight(float age, float female, float z);
float populationIndex(float age, float female, float z);        // kg/m^2

// ---------------------------------------------------------------------------
//  A person in sixteen bytes, for the save and the net. Little endian whatever
//  the machine:
//
//      0      version, kSpecVersion
//      1..2   age, 0.01 year
//      3..4   height, 0.1 mm; 0 = typical for the age
//      5      female, 1/255
//      6..7   build, 0.0002, signed
//      8..14  legs arms shoulders hips head hands feet, 0.02 SD, signed
//      15     check sum of the fifteen before it
//
//  A later version may only be longer or mean the same bytes differently under
//  another number; a reader refuses a version it does not know.
// ---------------------------------------------------------------------------
constexpr int     kSpecBytes   = 16;
constexpr uint8_t kSpecVersion = 1;

void packSpec(const BodySpec& who, uint8_t out[kSpecBytes]);
// False, and `out` untouched, for anything that is not a whole valid record.
bool unpackSpec(const uint8_t* bytes, size_t count, BodySpec& out);
// The spec as it comes back from the bytes. Two sides that both start from this
// build the same person; makePerson() already does it.
BodySpec canonicalSpec(const BodySpec& who);

// ---------------------------------------------------------------------------
//  The centre of mass out of the joints: every part's share of the mass at the
//  middle of its length, arms hanging. What makePerson() uses to move the
//  centre when somebody is longer in the leg than usual.
// ---------------------------------------------------------------------------
float comOfPlan(const BodyPlan& plan, const SegmentShares& shares);

} // namespace pm
