// =============================================================================
//  Ground.h - what the feet and the tyres are standing on.
//
//  The weapon module already has a Surface table for bullets. Walking and
//  driving used to ignore it: weather traction is a single number for the
//  whole map (ice, slush), and the ground itself was always "dirt" even on
//  the asphalt and the beach. That is why a sprint on sand felt like a
//  sprint on tarmac, a parked car sat level on a sloped shore, and a round
//  that hit the road reported dirt.
//
//  This is the missing query. One sample at (x, z) says which Surface it is,
//  what that Surface means for a foot or a tyre, and which way the ground
//  actually faces. Height alone made a car sit pitched on the beach and then
//  stay there: the springs had four different lengths but still pushed
//  straight up, so gravity never got a downhill component. The normal is
//  the same height field, differenced, and it is what the chassis and the
//  walk controller read. Ice still comes from Weather::traction(); the two
//  multiply.
//
//  Units: metres, 0..1 fractions. Same left-handed coords as the rest.
// =============================================================================
#pragma once
#include <vector>
#include "../weapon/WeaponTypes.h"

namespace pm {

class Water;
class RoadNet;
class WalkNet;

// What a contact patch actually feels. Numbers, not names: a gait, a tyre
// model and an audio mix can all read the same struct without agreeing on
// what "sand" looks like.
struct GroundFeel {
    Surface surface   = Surface::Dirt;
    float   traction  = 1.00f;   // 1 = dry tarmac. Multiplies weather grip.
    float   sink      = 0.00f;   // metres a foot or a tyre sinks in
    float   stepMul   = 1.00f;   // stride height: sand wants a higher step
    float   slip      = 0.00f;   // 0..1, how little a plant is a weld
    float   roll      = 1.00f;   // rolling-resistance multiplier for tyres
    float   loudness  = 1.00f;   // 0..1, for footsteps / tyre roar later
    float   stiffness = 1.00f;   // 1 = concrete punch, 0 = sand swallows it
};

struct GroundSample {
    GroundFeel feel;
    float      height = 0.0f;    // walkable height here (the sea bed, or 0)
    Vec3       normal = Vec3(0, 1, 0);  // outward, from the same height field
};

// The feel of a Surface, on its own, dry and level. Weather and wetness are
// layered on by whoever owns those numbers - this table does not know ice.
inline GroundFeel groundFeel(Surface s) {
    GroundFeel f;
    f.surface = s;
    switch (s) {
    case Surface::Concrete:
        f.traction = 1.00f; f.sink = 0.000f; f.stepMul = 1.00f;
        f.slip = 0.00f; f.roll = 1.00f; f.loudness = 1.00f; f.stiffness = 1.00f;
        break;
    case Surface::Stone:
        f.traction = 0.96f; f.sink = 0.000f; f.stepMul = 1.00f;
        f.slip = 0.02f; f.roll = 1.05f; f.loudness = 0.92f; f.stiffness = 0.95f;
        break;
    case Surface::Dirt:
        f.traction = 0.90f; f.sink = 0.008f; f.stepMul = 1.06f;
        f.slip = 0.06f; f.roll = 1.35f; f.loudness = 0.70f; f.stiffness = 0.72f;
        break;
    case Surface::Grass:
        f.traction = 0.84f; f.sink = 0.012f; f.stepMul = 1.10f;
        f.slip = 0.08f; f.roll = 1.55f; f.loudness = 0.45f; f.stiffness = 0.60f;
        break;
    case Surface::Sand:
        f.traction = 0.66f; f.sink = 0.048f; f.stepMul = 1.38f;
        f.slip = 0.22f; f.roll = 3.60f; f.loudness = 0.38f; f.stiffness = 0.32f;
        break;
    case Surface::Wood:
        f.traction = 0.88f; f.sink = 0.000f; f.stepMul = 1.00f;
        f.slip = 0.04f; f.roll = 1.10f; f.loudness = 0.80f; f.stiffness = 0.78f;
        break;
    case Surface::Metal:
    case Surface::ThinMetal:
        f.traction = 0.72f; f.sink = 0.000f; f.stepMul = 1.00f;
        f.slip = 0.10f; f.roll = 0.85f; f.loudness = 1.15f; f.stiffness = 1.10f;
        break;
    case Surface::Water:
        f.traction = 0.38f; f.sink = 0.080f; f.stepMul = 1.55f;
        f.slip = 0.45f; f.roll = 8.00f; f.loudness = 0.55f; f.stiffness = 0.18f;
        break;
    case Surface::Glass:
        f.traction = 0.55f; f.sink = 0.000f; f.stepMul = 1.00f;
        f.slip = 0.28f; f.roll = 0.90f; f.loudness = 0.85f; f.stiffness = 0.90f;
        break;
    case Surface::Foliage:
        f.traction = 0.78f; f.sink = 0.020f; f.stepMul = 1.18f;
        f.slip = 0.12f; f.roll = 2.10f; f.loudness = 0.30f; f.stiffness = 0.40f;
        break;
    case Surface::Flesh:
        f.traction = 0.50f; f.sink = 0.030f; f.stepMul = 1.10f;
        f.slip = 0.20f; f.roll = 2.40f; f.loudness = 0.25f; f.stiffness = 0.25f;
        break;
    default:
        f.traction = 0.88f; f.sink = 0.006f; f.stepMul = 1.04f;
        f.slip = 0.05f; f.roll = 1.25f; f.loudness = 0.75f; f.stiffness = 0.80f;
        break;
    }
    return f;
}

inline float combinedTraction(float weatherT, const GroundFeel& f) {
    return clampf(weatherT * f.traction, 0.05f, 1.20f);
}

// ---------------------------------------------------------------------------
class Ground {
public:
    void setWater(const Water* w)     { m_water = w; }
    void setWalk(const WalkNet* w)    { m_walk = w; }
    void setRoads(const RoadNet* r)   { m_roads = r; }

    // A park lawn. Asphalt and pavement still win on top of it; dirt is
    // what is left outside. Axis-aligned on XZ, y ignored.
    void addLawn(float x0, float z0, float x1, float z1);
    void clearLawns() { m_lawns.clear(); }

    // A stone walk through a lawn. Checked after pavement, before grass.
    void addPath(float x0, float z0, float x1, float z1);
    void clearPaths() { m_paths.clear(); m_treads.clear(); }
    void addTread(const Vec3& center, const Vec3& half) {
        m_treads.push_back({center - half, center + half});
    }

    // The same rectangles, for whoever draws them (world/Terrain).
    struct Area { float x0, z0, x1, z1; };
    const std::vector<Area>& lawns() const { return m_lawns; }
    const std::vector<Area>& paths() const { return m_paths; }

    const Water*   water() const { return m_water; }
    const WalkNet* walk()  const { return m_walk; }
    const RoadNet* roads() const { return m_roads; }

    GroundSample sample(float x, float z) const;
    GroundSample sample(const Vec3& p) const { return sample(p.x, p.z); }

    Surface surfaceAt(float x, float z) const { return sample(x, z).feel.surface; }
    float   heightAt(float x, float z) const;
    Vec3    normalAt(float x, float z) const;
    Vec3    normalAt(const Vec3& p) const { return normalAt(p.x, p.z); }

    // Callbacks for systems that already take a (user, x, z) function:
    // TestWorld ground hits, Vehicle wheel height, debris, weather.
    static float   heightCb(void* user, float x, float z);
    static Surface surfaceCb(void* user, float x, float z);

private:
    bool onAsphalt(float x, float z) const;
    bool onPavement(float x, float z) const;
    bool onLawn(float x, float z) const;
    bool onPath(float x, float z) const;

    const Water*   m_water = nullptr;
    const WalkNet* m_walk  = nullptr;
    const RoadNet* m_roads = nullptr;

    std::vector<Area> m_lawns;
    std::vector<Area> m_paths;
    struct Tread { Vec3 min, max; };
    std::vector<Tread> m_treads;
};

} // namespace pm
