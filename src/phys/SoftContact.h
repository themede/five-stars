// =============================================================================
//  SoftContact.h - the skin of a soft body against everything but its own nodes'
//  contact with the world (that is SoftBody::solveWorld).
//
//  Nodes alone are not a surface. A car's are 13 to 50 cm apart: a post slips
//  between two of them, and two noses meeting node against gap pass through
//  each other. So what touches here is the skin, the triangles between the
//  nodes:
//
//    soft against soft    a node of one on a triangle of the other, both ways
//                         round, and an edge of one across an edge of the other
//    skin against statics a post's axis, or a box's edge, on a triangle
//    a carried tyre       (SoftTyre) as a cylinder against statics, other
//                         cars' nodes and triangles and their tyres
//    soft against rigid   nodes on the shape, the shape's edges on triangles
//
//  Everything is solved inside the sub steps, between the beams and the
//  world, at the level of positions like the beams are: what the two sides
//  travelled into each other this sub step is undone in full, shared by their
//  masses, so a push on one is the same push on the other and momentum stays
//  what it was. Depth older than that comes out at maxDepenetration and gives
//  no speed. Friction holds against this sub step's slide.
//
//  Which side of a triangle a thing is on. Sheet metal has no inside: a
//  bonnet folds over and shows its back. So a pair near each other remembers
//  the side the thing was on while it was still clear of the triangle and
//  keeps to it until it is clear again, or has gone round a free edge.
//  Nothing here needs to know which way a triangle is wound.
//
//  Two bodies that are in each other when they first meet did not collide: one
//  has just been cut out of the other. What overlaps deeply then passes until it
//  has been clear once; what only shares some of the skin's thickness stays as
//  near as it was built and is not shoved off: a centimetre and a half of
//  shoving is five kilojoules of bent rail.
//
//  Who meets whom is PhysWorld's business: it asks closing() before it wakes a
//  sleeper, and keeps a pair for every two things near each other. Pairs live
//  as long as the two stay near, one island works on one pair, and a warmed-up
//  step allocates nothing.
// =============================================================================
#pragma once
#include <cstdint>
#include <memory>
#include <vector>
#include "../core/Math.h"
#include "Rigid.h"
#include "Soft.h"
#include "Static.h"

namespace pm {

class SoftContacts {
public:
    // ---- before the islands are solved, one thread -------------------------
    void clear();
    void begin();                                  // a new outer step: no pair is asked for yet
    void end();                                    // pairs nobody asked for are let go
    int  pairOf(SoftBody* a, SoftBody* b);         // what two bodies near each other share
    int  pairOf(SoftBody* a, int rigidGroup);
    // Is any part of one moving into the other, closely enough to touch within
    // about two outer steps? What wakes a sleeper: a car driving past
    // half a metre away does not.
    bool closing(const SoftBody& a, const SoftBody& b, float dt);
    bool closing(const SoftBody& a, const RigidSet& rs, int group, float dt);
    // A tyre moving into something standing that it cannot climb. `cand`: the
    // shapes near the body.
    static bool tyreClosing(const SoftBody& b, const StaticWorld& world, const std::vector<int>& cand, float dt);

    // ---- one island, one thread --------------------------------------------
    // After beginStep: what could touch this outer step.
    void beginPair(int pair, RigidSet& rs, float dt);
    // A body's own parts, where its `panels` says so and once something of it is
    // bent or torn: until then they are where they were built.
    void selfOf(SoftBody& b);                       // with pairOf, one thread
    void beginSelf(SoftBody& b, float dt);
    void solveSelf(SoftBody& b, float h);
    static void beginSkin(SoftBody& b, const StaticWorld& world, float dt);
    // Every sub step, after the beams.
    void solvePair(int pair, RigidSet& rs, float h);
    static void solveSkin(SoftBody& b, const StaticWorld& world, float h);

    // What a pair remembers and nothing else tells: what overlapped when the two
    // came apart. A saved game without it finds a door still in its opening and
    // takes that for a birth. load() returns where it stopped reading, null if
    // that is not such a record.
    void save(const SoftBody* a, const SoftBody* b, std::vector<float>& out) const;
    const float* load(SoftBody* a, SoftBody* b, const float* in, const float* end);

    // The smaller of the two hangs on the bigger by an edge: whatever groups of
    // it are by the piece let it go, as those it was cut off round do.
    void unhook(const SoftBody* a, const SoftBody* b);

    // How many candidates a pair carries (tests, the cost).
    int  candidates(int pair) const;
    int  pairCount() const { return (int)m_pairs.size(); }

    // A wheel climbs a step up to this share of its radius (the chassis' springs
    // do it, CarTyres.h); anything higher stops it.
    static constexpr float kClimb = 0.65f;

private:
    // Two indices, high and low half. thin: how much of the skin's thickness, in
    // kThin, was already used up when the two first met; given back as they part.
    struct Near  { uint32_t key; int8_t side; uint8_t thin = 0; };
    struct NearB { uint64_t key; int8_t side; };        // ... of a body, a piece of it, a side of that (kDisc: a wheel), a triangle
    struct NodeBody { int body; uint16_t part, node; };
    struct Box { Vec3 lo, hi; };
    struct Pair {
        SoftBody* a = nullptr;
        SoftBody* b = nullptr;                          // null: against a rigid group
        int  group = -1;
        bool asked = false;
        bool born = false;                              // made this step
        std::vector<int> inside;                        // rigid bodies that began in a's skin and are not out yet
        // Groups of the bigger one the smaller was cut off round: a bumper is a
        // box with the ends of the rails in it, and hung on them in the air.
        // They let it go until it is off them. Key: the group; side: 1.
        std::vector<Near> through;
        std::vector<uint8_t> rubs;                  // a body with itself: groups pressed in the last step
        std::vector<Near> onTri[2], onTriWas;           // [0]: a's nodes on b's triangles
        std::vector<Near> edge, edgeWas;                // a's edges across b's
        std::vector<Near> tyreNode[2], tyreNodeWas, tyreTri[2], tyreTyre;   // [0]: a's tyres
        std::vector<NodeBody> onBody;
        std::vector<NearB> bodyTri, bodyTriWas;
        std::vector<NearB> bodyTyre;                    // a tyre, a piece, a body
        std::vector<Box> box[2], triBox[2];             // scratch: where things get to this step
        std::vector<uint16_t> nodes, edgesB;
        std::vector<Box> edgeBoxB;
        std::vector<uint8_t> flatB;       // of edgesB: a seam of a flat stretch
    };
    Pair* find(SoftBody* a, SoftBody* b, int group, int& index);
    // A wheel set free starts inside the arch it was in, and passes through
    // the car until it is out of it.
    static bool stillInside(Pair& P, const SoftBody& a, const RigidBody& rb, int bi);

    static void letOut(Pair& P);

    std::vector<std::unique_ptr<Pair>> m_pairs;
};

} // namespace pm
