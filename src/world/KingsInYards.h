// KingsInYards.h - what the two halves of the joined yards (KingsInYards.cpp and
// KingsInYardsNorth.cpp) share: a table of gardens, and a few things that stand in more
// than one of them.
#pragma once
#include "KingsInKit.h"

namespace pm { namespace kingsin {
struct Yard { float u0, u1, v0, v1; void (*make)(House& w, const Yard& y); };
extern const Yard kSouth[7], kNorth[7];
void backs(House& w);                                                       // the backs of the houses all round: steps, doors, porches, drainpipes
void tyre(House& w, float u, float y, float v, float r);                    // lying
void motorcycle(House& w, const Face& f, const Vec3& paint, bool bare);     // looks along +d
void cat(House& w, const Vec3& at, const Vec3& col, bool along = false);          // asleep; its length along v if `along`
void lampPost(House& w, const Face& f);
void popcorn(House& w, const Face& f);
} } // namespace pm::kingsin
