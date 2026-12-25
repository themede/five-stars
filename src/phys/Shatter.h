// =============================================================================
//  Shatter.h - what one piece turns into when it is the piece itself that
//  gives, and not what holds it.
//
//  Every material has its own way of doing it, and none of them is a pile of
//  equal cubes:
//
//    plain glass     cracks run out from the blow like spokes and rings join
//                    them: daggers far out, small stuff round the hole;
//    tempered glass  the whole pane lets go at once into crumbs that fall in
//                    clumps;
//    laminated       the same spokes and rings, and nothing falls: the film
//                    holds the web together;
//    a board         snaps across where it was bent most, tears along the
//                    grain as it goes, and leaves slivers;
//    brick, concrete come apart into chunks, small ones where it was hit.
//
//  The pieces are real shapes: closed solids that fill the whole they came
//  from, so their areas, volumes and masses add up to it. Pure geometry: no
//  bodies and no world in here (that is Break.*), and the same blow with the
//  same seed always gives the same pieces, which is what lets a save remember
//  the blow and not the splinters.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "../core/Math.h"
#include "PhysMaterial.h"
#include "PropDef.h"

namespace pm {

struct Shard {
    std::vector<Vec3> corners;              // of the closed solid, in the axes of the box it came from
    std::vector<std::vector<int>> faces;    // flat loops of corners, wound outwards; a torn end may be hollow (concave)
    std::vector<Vec3> outline;              // pane and board pieces: the front face, a closed loop; empty for a chunk
    float volume = 0.0f;                    // m^3
    float area = 0.0f;                      // m^2 of its front face; 0 for a chunk
    bool  tiny = false;                     // a crumb or a sliver: not worth keeping for long
};

struct ShatterBlow {
    Vec3 at;                                // where, from the middle of the box, in its axes
    Vec3 dir = Vec3(0, 0, 1);               // which way it went
    float energy = 100.0f;                  // J there is to make cracks with
    uint32_t seed = 1;
    int   most = 32;                        // no more pieces than this
    bool  laminated = false;
};

struct Shattered {
    std::vector<Shard> shards;              // empty: it did not break (laminated: see `web`)
    std::vector<Vec3>  web;                 // two ends a crack, on the front face: the picture for a pane that stays
    float newSurface = 0.0f;                // m^2 of fracture, both sides counted once
    float crumb = 0.0f;                     // m, the grain size to draw; 0 = none
};

// `half` is the box, whichever way it lies: the grain runs along its longest
// side and a pane's plane is across its thinnest.
void shatterBox(const Vec3& half, PhysMat mat, const ShatterBlow& blow, Shattered& out);
// The style that applies to a box of this material and these proportions: a
// block of glass is not a pane.
BreakStyle shatterStyle(const Vec3& half, PhysMat mat);

// Triangles to draw, or to weigh: three positions and one normal each.
void shardTriangles(const Shard& s, std::vector<Vec3>& pos, std::vector<Vec3>& nrm);
SolidMass shardMass(const Shard& s, float density);

// The crumbs a clump of tempered glass is made of, to draw instead of it.
// `apart` 0: still in place, a crack's breadth between them; 1: it has landed
// and they lie about.
struct Crumb { Vec3 at; Quat q; Vec3 half; };       // the shard's axes
void shardCrumbs(const Shard& s, float grain, float apart, std::vector<Crumb>& out);

} // namespace pm
