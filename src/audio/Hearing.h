// =============================================================================
//  Hearing.h - how much of a bang arrives at an ear.
//
//  Every system already knew how LOUD it was at the source: a rifle carries
//  so many metres, thunder has a 0..1 clap, a crash has joules. None of them
//  knew whether a wall sat between the bang and the listener. This is that
//  missing number - a 0..1 occlusion so a pigeon behind a shed does not lift
//  with the ones in the open.
//
//  Distance is left to the caller (Wildlife already has a species hearing
//  range). This module answers "is the path open?", not "how far?".
//
//  Units: metres. Same LH coords as the rest of the engine.
// =============================================================================
#pragma once
#include "../core/Math.h"

namespace pm {

// An axis-aligned wall, hedge or building. Absorb 0 is glass, 1 is a berm.
struct HearWall {
    Vec3  center, half;
    float absorb = 0.84f;
};

// 1 = line of sight, 0 = inaudible. Each wall the segment crosses multiplies
// what is left by (1 - absorb). A source and a listener inside the SAME box
// are treated as sharing a room, so that box is skipped - otherwise every
// indoor bang would mute itself.
float hearOcclusion(const Vec3& source, const Vec3& ear,
                    const HearWall* walls, int count);

} // namespace pm
