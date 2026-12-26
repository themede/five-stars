// =============================================================================
//  Minimap.h - a map of what is around the body, not a second camera.
//
//  The world already has the graph the cars drive on and the positions of
//  everything that moves. What it did not have is a place that answers "where
//  am I, which way am I facing, and what is about to arrive from the left"
//  without swinging the boom. A title-bar readout cannot do that: a number
//  does not show a junction, and a compass does not show a wreck in the next
//  lane.
//
//  So this is a projection, not a renderer. World XZ becomes a disc of a few
//  dozen metres, either north-up or locked to the view so "ahead" is always
//  the top of the disc. Roads are clipped to that disc. Marks are culled
//  against it. A coarse fog of cells remembers where the body has already
//  been, so a street you have not walked yet stays dark - the map is what
//  you know, not a god view of the whole grid.
//
//  Nothing here owns a GPU resource. Drawing goes through DevUI's free
//  primitives so the overlay pass that already exists is the only one.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "../core/Math.h"
#include "../render/DevUI.h"
#include "CityMap.h"

namespace pm {

class RoadNet;
class Traffic;

enum class MapMarkKind : uint8_t {
    You = 0,
    Car,        // the player's parked / driven car
    Traffic,
    Person,
    Wreck,
    Cop,        // a wanted unit - always drawn, like You
    Player      // somebody else who is playing here
};

struct MapMark {
    Vec3        pos;
    float       yaw = 0.0f;
    MapMarkKind kind = MapMarkKind::Person;
};

struct MinimapSettings {
    float range     = 72.0f;    // metres from the origin to the rim
    float revealR   = 22.0f;    // how far a visit lights the fog
    float cell      = 8.0f;     // fog cell, metres
    bool  rotate    = true;     // true: view yaw is "up"; false: world +Z is up
    bool  fog       = true;     // false: a district with a printed map hides nothing
    bool  classes   = false;    // draw roads by what they are, at their own width
};

class Minimap {
public:
    MinimapSettings settings;

    void setRoads(const RoadNet* n) { m_roads = n; }
    const RoadNet* roads() const { return m_roads; }
    // Land, blocks, parks and houses, as the big map has them. Not owned.
    void setGround(const std::vector<MapArea>* all) { m_ground = all; m_nearAt = Vec3(1e9f, 0, 0); }

    // Where the disc is centred and which way "up" is when rotate is on.
    void setView(const Vec3& origin, float yaw);

    const Vec3& origin() const { return m_origin; }
    float yaw() const { return m_yaw; }

    // World XZ -> pixels inside a disc of diameter `size` at (sx, sy).
    // False when the point is outside the range (plus a small rim).
    bool worldToMap(const Vec3& world, float sx, float sy, float size,
                    float& mx, float& my) const;

    // Same mapping as worldToMap, but in disc units: (0,0) is the centre,
    // +Y is up the disc, length 1 is the rim.
    bool worldToDisc(const Vec3& world, float& dx, float& dy) const;

    void clearMarks();
    void addMark(const MapMark& m);
    void addMark(MapMarkKind kind, const Vec3& pos, float yaw = 0.0f);
    int  markCount() const { return (int)m_marks.size(); }
    const MapMark& mark(int i) const { return m_marks[i]; }

    // How many marks of this kind sit inside the current range.
    int  marksInRange(MapMarkKind kind) const;

    // Stamp a disc of fog cells around `pos`. The map only draws roads and
    // marks that sit in a revealed cell - except You and Car, which are
    // always drawn so you cannot lose yourself.
    void reveal(const Vec3& pos, float radius);
    bool revealed(const Vec3& pos) const;
    int  revealedCells() const;

    // Road segments that survive the disc clip, in world space. Rebuilt when
    // the view or the graph changes.
    // `cls` is a RoadClass; `half` its half width in metres.
    struct RoadSeg { Vec3 a, b; int cls = 0; float half = 0.0f; };
    int  gatherRoads(std::vector<RoadSeg>& out) const;

    // The way to the marker, in world space, and the marker itself. Not owned;
    // null for none. A marker off the disc sits on its rim, in its direction.
    void setRoute(const std::vector<Vec3>* route, const Vec3* marker) { m_route = route; m_marker = marker; }

    // Convenience: pull every traffic car as a Traffic or Wreck mark.
    void addTraffic(const Traffic& traffic);

    void draw(DevUI& ui, float x, float y, float size) const;

private:
    static const int kFogN = 96;            // 96 * 8 m = 768 m across

    int  cellIndex(float x, float z) const;
    void rebuildCache() const;   // used by MinimapDraw.cpp: roads and ground near by, a little past the frame
    int  gather(std::vector<RoadSeg>& out, float past) const;
    mutable std::vector<const MapArea*> m_near;
    mutable Vec3  m_nearAt = Vec3(1e9f, 0, 0);
    mutable float m_nearRange = 0.0f;
    const std::vector<MapArea>* m_ground = nullptr;
    bool clipToDisc(Vec3 a, Vec3 b, Vec3& oa, Vec3& ob) const;

    const RoadNet* m_roads = nullptr;
    const std::vector<Vec3>* m_route = nullptr;
    const Vec3* m_marker = nullptr;
    Vec3  m_origin;
    float m_yaw = 0.0f;
    std::vector<MapMark> m_marks;

    uint8_t m_fog[kFogN * kFogN] = {};

    mutable std::vector<RoadSeg> m_cachedRoads;
};

} // namespace pm
