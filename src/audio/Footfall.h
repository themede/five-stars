// =============================================================================
//  Footfall.h - how far a planted foot carries, and how hard it startles.
//
//  Locomotion already emits a Footstep on every landing (side, surface,
//  strength, loudness). Nothing consumed it. Thunder, crashes and shots all
//  go through Wildlife::startle; a sprint on concrete was silent to every
//  pigeon in the square. This is the missing number: one plant -> a radius
//  and a strength the hearing path already understands.
//
//  Soft ground swallows the plant (sand, grass). Hard ground throws it
//  further (concrete, metal). A stroll is almost nothing; a sprint is a clap.
//  Distance falloff is left to Wildlife, same as every other bang.
//
//  Units: metres, 0..1 fractions.
// =============================================================================
#pragma once
#include "../world/Ground.h"

namespace pm {

struct Footfall {
    Vec3    pos;
    Surface surface  = Surface::Dirt;
    float   radius   = 0.0f;    // metres the plant carries
    float   strength = 0.0f;    // 0..1, what Wildlife::startle reads
    float   loudness = 0.0f;    // 0..1 mix (surface * gait)
};

// `strength` is the gait's 0..1 plant (walk ~0.5, sprint ~1).
// `plantLoudness` is what Locomotion already packed: feel.loudness * strength.
// Pass 0 and the surface table is used on its own.
inline Footfall makeFootfall(const Vec3& pos, Surface surface,
                             float strength, float plantLoudness = 0.0f) {
    const GroundFeel feel = groundFeel(surface);
    const float gait = saturate(strength);
    const float loud = saturate(plantLoudness > 1.0e-4f
                                ? plantLoudness
                                : feel.loudness * gait);

    Footfall f;
    f.pos = pos;
    f.surface = surface;
    f.loudness = loud;

    // A walk on dirt is a few metres. A sprint on metal is a shout.
    // Stiffness is the punch of the landing: sand eats it, concrete throws it.
    const float carry = lerpf(4.0f, 20.0f, loud) * lerpf(0.55f, 1.05f, feel.stiffness);
    f.radius = carry;

    // Animals do not flee a stroll. They notice a jog on hard ground and
    // they jump at a sprint. Soft ground never quite gets there.
    f.strength = saturate(loud * lerpf(0.35f, 0.70f, feel.stiffness));
    return f;
}

// A plant that is worth handing to Wildlife::startle. Walks on grass fail it;
// a run on stone passes.
inline bool footfallHeard(const Footfall& f, float minStrength = 0.16f) {
    return f.strength >= minStrength && f.radius > 0.5f;
}

} // namespace pm
