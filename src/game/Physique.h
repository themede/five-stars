// =============================================================================
//  Physique.h - how tall a person is, what they weigh, and what follows.
//
//  Height and weight are not decoration on top of a body: they are the two
//  numbers the rest of the engine is built out of. A rig is scaled to the
//  height, so stride, stance width and leg reach come out right; the mass is
//  what decides who shoulders whom aside, how hard a punch lands and whether
//  a hit takes the feet away.
//
//  Nothing here is a tuning table. Every derived number comes from one of
//  three pieces of physics:
//
//    * body volume    - a person is water: mass / 1010 kg/m^3, and the width
//                       of the body follows from that volume over that height;
//    * the Froude number - legs are pendulums, so a comfortable speed goes
//                       with sqrt(leg length). Tall people walk faster while
//                       taking the SAME number of steps;
//    * strength scaling - muscle force goes with cross section, so it grows
//                       as lean mass^(2/3) while the weight to be moved grows
//                       as mass^1. Big people are stronger; light people
//                       accelerate harder.
//
//  So you set two numbers, and a 1.55 m / 46 kg person and a 1.96 m / 108 kg
//  one come out different in every system that touches them, consistently.
//
//  AGE AND SEX. A child is not a small adult here either: the scaling laws
//  above would make a five year old stronger for their weight than a grown man
//  and put the hips where an adult has them. So a body can also carry its own
//  measured lengths, lean mass and three factors for what age does to muscle.
//  They are filled by physiqueFor() below and, with the real joints of the
//  person, by makePerson() in Person.h. A Physique that nobody filled in (all
//  the defaults, makePhysique, randomPhysique) is the same adult it always
//  was, bit for bit. Sources: docs/skeleton/person.md.
// =============================================================================
#pragma once
#include <cstdint>
#include "../core/Math.h"

namespace pm {

// The rig, the body mesh and every default in the engine are authored at this
// height - it is the crown of the head in the bind pose, not a round number.
constexpr float kRefHeight = 1.79f;
constexpr float kRefMass   = 73.7f;     // what kRefHeight at BMI 23 weighs
constexpr float kBodyDensity = 1010.0f; // kg/m^3, a person floats, but barely

struct Physique {
    float height = kRefHeight;   // metres, soles to crown
    float mass   = kRefMass;     // kilograms
    // -1 slight .. 0 average .. +1 heavy. Kept because two people of the same
    // height and weight are still not the same shape, and the width of a body
    // is what the crowd actually collides with.
    float build  = 0.0f;

    // ---- who, and what was measured on them ---------------------------------
    // 0 in a length or in lean means "nobody measured": the formula of the
    // reference adult answers instead.
    float age      = 30.0f;      // years
    float female   = 0.0f;       // 0 male .. 1 female
    float leg      = 0.0f;       // hip joint to the floor, m
    float arm      = 0.0f;       // shoulder joint to fingertip, m
    float shoulder = 0.0f;       // height of the shoulder joint, m
    float eye      = 0.0f;       // height of the eyes, m
    float com      = 0.0f;       // height of the centre of mass, standing, m
    float lean     = 0.0f;       // lean mass, kg, on the scale of leanMass()
    float vigour   = 1.0f;       // force of the same lean mass against a man of 30
    float pace     = 1.0f;       // walking speed against what the leg alone says
    float dash     = 1.0f;       // the same for a flat out run

    // ---- shape -------------------------------------------------------------
    // Everything the rig and the collision need, in metres.
    float scale() const { return height / kRefHeight; }
    float bmi()   const { return mass / std::max(sq(height), 0.01f); }
    float volume() const { return mass / kBodyDensity; }

    // The radius the body occupies in the crowd. A person is not a cylinder,
    // so the equivalent cylinder of their own volume is scaled up by a fixed
    // factor to cover shoulders and swinging arms - the factor is fixed, the
    // radius is not, which is the point: a heavy body takes up more room.
    float radius() const {
        const float equiv = std::sqrt(volume() / (PI * std::max(height, 0.5f)));
        return equiv * 2.60f;
    }

    // Centre of mass, metres off the ground when standing. Measured at 0.55 of
    // stature on adults, and it is the pivot every impact lever is taken from.
    float comHeight() const { return com > 0.0f ? com : height * 0.552f; }

    // The lengths the animation asks for. All of them are the bind rig's own
    // proportions taken to this height, so they stay consistent with the bones.
    // A person who has been measured answers with their own.
    float legLength()  const { return leg > 0.0f ? leg : 0.930f * scale(); }   // hip joint height
    float armLength()  const { return arm > 0.0f ? arm : 0.670f * scale(); }   // shoulder to fingertip
    float shoulderHeight() const { return shoulder > 0.0f ? shoulder : 1.450f * scale(); }
    float eyeHeight()  const { return eye > 0.0f ? eye : 1.660f * scale(); }

    // What the air sees. Height times the crowd radius, then cut because a
    // person is not a door - rounded, gaps between the arms. Cd lives at
    // the call site; the wind field already has one.
    float dragArea() const { return height * radius() * 1.05f; }

    // ---- what the body can do ---------------------------------------------
    // Lean mass carries the force; fat is carried. Above average build the
    // extra weight is mostly the second kind.
    float leanMass() const { return lean > 0.0f ? lean : mass / (1.0f + 0.45f * std::max(build, 0.0f)); }

    // Muscle force goes as cross section (lean mass^2/3), the body to be moved
    // goes as mass. Normalised so the reference body is exactly 1. Vigour is
    // what cross section does not explain: a child's muscle and an old one's
    // give less for the same mass.
    float strengthPerKg() const {
        const float f = std::pow(leanMass(), 0.667f) / std::max(mass, 1.0f);
        const float ref = std::pow(kRefMass, 0.667f) / kRefMass;
        return f / ref * vigour;
    }

    // Walking is a pendulum swinging about the hip: equal Froude numbers mean
    // equal gaits, and v goes with sqrt(leg length). A tall person is faster
    // at the same effort without hurrying.
    // It holds from four years up; a toddler and a very old person are slower
    // than their legs, and that is pace.
    float speedScale() const { return std::sqrt(legLength() / (0.930f)) * pace; }

    // Running flat out is muscle as well as leg, so it has a factor of its own:
    // a seven year old walks at 0.83 of an adult's speed and sprints at 0.68.
    float sprintScale() const { return std::sqrt(legLength() / (0.930f)) * dash; }

    // Acceleration is force over mass, straight from the strength scaling.
    float accelScale() const { return strengthPerKg(); }

    // Turning has to swing the whole body about its own axis: the same torque
    // through a bigger moment of inertia turns more slowly.
    float turnScale() const { return strengthPerKg() * (kRefHeight / std::max(height, 0.5f)); }

    // A long leg covers more ground per step, so the stride scales with the
    // leg and the cadence stays roughly where it is - which is what actually
    // happens when a tall person and a short one walk together.
    float strideScale() const { return legLength() / 0.930f; }

    // ---- striking ----------------------------------------------------------
    // Only part of the body is behind a punch: the arm alone for a jab, the
    // arm plus the turning torso for a cross. This is the arm's share, the
    // melee layer adds the rest. Measured effective mass of a punch is a few
    // kilos, and it tracks body mass.
    float fistMass() const { return mass * 0.028f; }

    // How far the knuckles reach from the centre of the body.
    float reach() const { return armLength() + 0.16f * scale(); }

    // Being hit: what a given impulse does to this body is impulse / mass, so
    // nothing extra is needed here - but how well it is worn is not just mass.
    // A heavy body planted on wide feet is harder to tip than a light one.
    float stability() const { return mass / kRefMass * (0.85f + 0.15f * (radius() / 0.296f)); }
};

// Reasonable adults. The spread is real: heights are normal about 1.74 with a
// 0.09 spread, weights are a build on top of that rather than an independent
// roll, because a 1.55 m person weighing 95 kg is a different shape, not a
// different number.
Physique randomPhysique(uint32_t& rng);

// Fills in mass from height and build, for a body you want to specify by hand.
// An adult, 1.35 .. 2.10 m.
Physique makePhysique(float height, float build);

// ---------------------------------------------------------------------------
//  Any age. Everything here stands on measured tables (docs/skeleton/person.md)
//  and none of it needs BodyPlan.cpp.
// ---------------------------------------------------------------------------
constexpr float kMinBuild = -1.4f, kMaxBuild = 5.0f;     // body mass index 16 .. 48 on a grown man

// What a build means in kg/m^2. Grown: 23 for a man and 21.7 for a woman at
// build 0, as makePhysique always had it, five units of index per unit of build.
// Under twenty: the same percentile of the growth chart, so a build of 1 is as
// unusual at six as it is at twenty and nobody jumps on a birthday.
float bodyMassIndexFor(float age, float female, float build);
float buildForIndex(float age, float female, float bmi);          // the other way

float bodyFatShare(float age, float female, float bmi);           // 0..1 of the mass
float gripStrength(float age, float female);                      // median, kg

// Shares of the mass, one limb of each pair. A child's head is a quarter of
// them. From 18 up these are the shares BodyTypes.cpp has.
struct SegmentShares {
    float head, trunk;                                            // head with the neck
    float upperArm, forearm, hand, thigh, shin, foot;
    float total() const { return head + trunk + 2.0f * (upperArm + forearm + hand + thigh + shin + foot); }
};
SegmentShares segmentShares(float age);

// A body of any age from four numbers: mass, lean mass, strength, speeds, leg
// and centre of mass typical for them. The other lengths stay the adult's
// shares of the height; when the person's joints are known use makePerson().
// `bmi` is for whoever already knows the index: 0 = what the build means.
Physique physiqueFor(float age, float female, float height, float build, float bmi = 0.0f);

} // namespace pm
