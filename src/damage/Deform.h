// =============================================================================
//  Deform.h - plastic deformation of a panelled body, as a field of dents.
//
//  A crashed car is not a different mesh: it is the same mesh with a handful of
//  craters pushed into it. That is what this stores - up to `kMaxDents` dents,
//  each a point, a direction and a depth in the BODY's own space, with a smooth
//  falloff around it. Any vertex can then ask the field how far it has been
//  pushed, and the answer is continuous, so panels never tear apart at a seam
//  the way per-triangle damage does.
//
//  Two properties matter more than the shape of the falloff:
//
//    * It is plastic. A dent never comes back on its own, and a second hit on
//      the same spot DEEPENS the first one instead of starting a new crater -
//      which is why a wall you keep nudging eventually folds the wing in rather
//      than covering it in identical shallow dimples.
//
//    * It is bounded. Sheet steel folds, it does not flow: past `maxDepth` a
//      panel has run out of metal to give and the rest of the energy has to go
//      somewhere else (into the body's velocity, or into tearing the panel off
//      - both decisions belong to VehicleDamage, not here).
//
//  Nothing in here knows about rendering, cars, or the game. It is a field over
//  a local space; the same class dents a car door, a crash barrier or a bin.
// =============================================================================
#pragma once
#include <cstdint>
#include "../core/Math.h"

namespace pm {

constexpr int kMaxDents = 40;

struct Dent {
    Vec3  center;              // body space
    Vec3  dir = Vec3(0,-1,0);  // unit, the way the metal was pushed
    float depth  = 0.0f;       // metres of travel at the centre
    float radius = 0.35f;      // where the crater fades to nothing
};

// Specific crush energy of a car's outer structure, J per square metre of
// contact per metre of crush. Tuned rather than looked up: what it has to get
// right is that a 10 km/h car park bump leaves a visible crease and a 50 km/h
// hit folds the front of the car, and it does.
constexpr float kCrushEnergy = 90000.0f;

// Below this, steel springs back and nothing is left behind - a bumper doing
// what a bumper is for.
constexpr float kElasticEnergy = 220.0f;

class DentField {
public:
    void clear();

    // Push metal in at `localPoint`, travelling along `localDir`, with `energy`
    // joules spread over a crater of `radius` metres, into a panel that can
    // give at most `maxDepth` metres. Returns the energy the crumple actually
    // absorbed - what is left over is the caller's problem.
    float add(const Vec3& localPoint, const Vec3& localDir, float energy,
              float radius, float maxDepth);

    // Where a vertex at `localPos` has ended up: the sum of every dent that
    // reaches it. Total travel is capped so a deep crater cannot turn a panel
    // inside out.
    Vec3 displace(const Vec3& localPos) const;

    // How badly deformed a spot is, in metres. Panels use it to decide when
    // their hinges have had enough, and glass to decide when the frame has bent
    // far enough to burst the pane.
    float depthAt(const Vec3& localPos) const;

    int   count() const { return m_count; }
    float total() const { return m_total; }     // sum of depths: "how wrecked"
    float worst() const;                        // deepest single dent

    // Bumps on every change. Meshes rebuild off this and nothing else, so a
    // parked, undamaged car costs no vertex work at all.
    uint32_t version() const { return m_version; }

    const Dent& dent(int i) const { return m_dents[i]; }

private:
    int   findMergeable(const Vec3& p, const Vec3& dir, float radius) const;
    int   shallowest() const;

    Dent     m_dents[kMaxDents];
    int      m_count = 0;
    float    m_total = 0.0f;
    uint32_t m_version = 0;
};

// Deterministic hash noise in [-1,1] from a position - the crumple wrinkle that
// keeps a dent from looking like a perfect sphere pressed into butter. Stable
// per vertex, so the wrinkle does not crawl while the mesh is rebuilt.
float crumpleNoise(const Vec3& p);

} // namespace pm
