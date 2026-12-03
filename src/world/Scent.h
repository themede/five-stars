// =============================================================================
//  Scent.h - how a smell travels, and how a nose reads it.
//
//  Hearing answers "does this bang reach the ear?". Sight, such as it is, is
//  still just a radius. Smell is the sense that actually lives in the air:
//  a body leaves a trail, the wind carries it, the rain washes it, wet ground
//  holds it, and a nose samples what is left.
//
//  Three things:
//
//    1. A TRAIL of puffs. Each planted foot, each drop of blood, each idling
//       exhaust writes a cloud. Age, rain and heat eat it; wind advects it;
//       diffusion grows the radius. The field is a list, not a grid, so a
//       dog working a two-minute-old track is reading the same deposits the
//       emitter wrote, not a blurry texture.
//
//    2. A SAMPLE. Given a nose (position, facing, range, acuity) the field
//       returns intensity, a gradient, the dominant kind, and how old the
//       strongest nearby puff is. A dog does not smell "0.4". It smells a
//       direction and an age.
//
//    3. A TRACKER. Following a plume is not "walk toward the gradient". When
//       the wind has stretched the trail, the useful move is UPWIND once you
//       are in the plume; when you lose it, you quarter across the last
//       heading instead of spinning. That is what ScentTracker is.
//
//  The rest of the game only ever asks questions:
//      emit()     - a foot planted, a wound, a running engine
//      update()   - age, drift, wash. Call once a frame with the weather.
//      sample()   - what this nose reads here
//      follow()   - the walk direction a tracker would take
//
//  Nothing here draws, and nothing here knows what a dog IS. Acuity 1 is a
//  working dog, 0.18 a person, 0.06 a bird: the species table feeds the
//  number, this module does the air.
//
//  Units: metres, seconds, 0..1 intensity, m/s wind. Same LH coords.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "../core/Math.h"

namespace pm {

enum class ScentKind : int {
    Person = 0,   // sweat / skin, the trail a dog works
    Blood,        // heavier, sticks, lasts
    Food,         // strong, short
    Animal,       // another body, same physics as a person, different label
    Exhaust,      // light, wind-carried, dies fast
    Smoke,        // light, rises, short-medium
    Count
};

const char* scentKindName(ScentKind k);

// How this kind of smell behaves in the air. Numbers, not names: a tracker
// and a debug readout can share them without agreeing on what "blood" is.
struct ScentKindInfo {
    float halfLife = 28.0f;   // seconds to half strength, still dry air
    float drift    = 0.72f;   // 0..1, how much of the wind it rides
    float rise     = 0.04f;   // m/s buoyancy (smoke is a lot more)
    float spread   = 0.18f;   // m/s the cloud radius grows
    float holdWet  = 1.40f;   // extra lifetime on wet ground, as a multiplier
    float weight   = 1.00f;   // 1 = typical; heavier sinks and resists wind
};

ScentKindInfo scentInfo(ScentKind k);

// What the weather does to a trail. The scent field does not own Weather or
// Wind: it is handed the numbers they already publish.
struct ScentWeather {
    float rain        = 0.0f;     // 0..1, washes puffs
    float wetness     = 0.0f;     // 0..1, wet ground holds a trail
    Vec3  wind;                   // m/s at nose height
    float temperature = 20.0f;    // C: heat thins a smell and lifts it
};

// A nose. Range and acuity are species numbers; everything else is pose.
struct ScentNose {
    Vec3  pos;
    Vec3  fwd = Vec3(0, 0, 1);    // facing, for "which way is stronger"
    float range  = 18.0f;         // metres this nose will work
    float acuity = 1.0f;          // 1 = dog, ~0.18 person, ~0.06 bird
};

// What a nose reads at one point, this frame.
struct ScentSample {
    float     intensity = 0.0f;   // 0..1 at the nose
    Vec3      gradient;           // world direction of increasing smell
    Vec3      upwind;             // -wind, unit or zero
    ScentKind kind = ScentKind::Person;
    float     age  = 1.0e9f;      // seconds, the strongest nearby puff
    int       puff = -1;          // index into the field, or -1
    float     ahead = 0.0f;       // intensity a step along fwd
    float     left  = 0.0f;       // ... and to the sides, for quartering
    float     right = 0.0f;
};

struct ScentPuff {
    Vec3      pos;
    float     age      = 0.0f;
    float     strength = 1.0f;    // 0..1 at birth, then decaying
    float     radius   = 0.55f;   // metres the cloud has already spread
    ScentKind kind     = ScentKind::Person;
};

// Half-life after rain, wetness and temperature have had their say.
// Exposed so a test can measure the wash without running the field.
float scentHalfLife(ScentKind k, const ScentWeather& wx);

// Contribution of one puff at a point, acuity 1, no range cap.
float scentFalloff(float distance, float radius, float strength);

// Typical acuities, so callers do not invent their own scale.
inline float scentAcuityDog()    { return 1.00f; }
inline float scentAcuityPerson() { return 0.18f; }
inline float scentAcuityBird()   { return 0.06f; }

// ---------------------------------------------------------------------------
class ScentField {
public:
    void clear();

    // A body just planted a foot, bled, or an engine idled.
    // Returns the index of the puff, or -1 if the emit was too weak to keep.
    int  emit(const Vec3& pos, ScentKind kind, float strength, float radius = 0.55f);

    // A stride: emit at `cur` only if the feet actually moved. Standing still
    // still leaves a weaker mark, so a hidden body is not invisible to a nose.
    int  emitStep(const Vec3& prev, const Vec3& cur,
                  ScentKind kind, float strength, float radius = 0.55f);

    // Age, spread, advect, wash. Call once a frame.
    void update(float dt, const ScentWeather& wx);

    ScentSample sample(const ScentNose& nose) const;
    // Same, but only one kind (a dog tracking a person ignores exhaust).
    ScentSample sampleKind(const ScentNose& nose, ScentKind kind) const;

    int count() const { return (int)m_puffs.size(); }
    const ScentPuff& at(int i) const { return m_puffs[(size_t)i]; }

    int   maxPuffs = 256;
    float maxAge   = 120.0f;     // hard cap, even for blood in still dry air

private:
    ScentSample sampleFilter(const ScentNose& nose, const ScentKind* only) const;
    float       puffAt(const ScentPuff& p, const Vec3& at, float acuity, float range) const;
    void        dropWeakest();

    std::vector<ScentPuff> m_puffs;
};

// ---------------------------------------------------------------------------
//  Following a trail. Intensity alone is not a heading: a stretched plume
//  wants an upwind walk once you are in it, and a lost trail wants a weave
//  across the last heading, not a spin in place.
// ---------------------------------------------------------------------------
struct ScentTracker {
    ScentSample last;
    Vec3  heading = Vec3(0, 0, 1);
    float lost    = 1.0e6f;      // seconds since a useful smell
    float weave   = 0.0f;        // phase of the quartering weave
    float peak    = 0.0f;        // strongest intensity seen on this trail

    void reset();
    // `wind` is m/s at the nose. Returns the walk direction (XZ, unit or 0).
    Vec3 update(const ScentSample& s, const Vec3& wind, float dt);

    // A miss this frame is not a lost trail: lost is the clock, peak is
    // whether we ever had something to work.
    bool hasTrail() const { return peak > 0.018f && lost < 5.0f; }
    bool working()  const { return last.intensity > 0.06f; }
};

// The walk direction one sample implies, without tracker state. Useful in
// tests and for a one-shot query. Blends gradient toward the deposits with
// upwind once the nose is in a stretched plume.
Vec3 scentFollow(const ScentSample& s, const Vec3& wind);

} // namespace pm
