// =============================================================================
//  LaneRider.h - something on wheels that follows the lanes to an address.
//
//  Traffic wanders: it picks a turn at each junction and forgets where it has
//  been. A cab or a bus is going somewhere. This takes a route from the map
//  (CityMap::findPath), makes one smooth line of it with the corners rounded, and
//  moves a point down that line the way a driver would: no faster than the limit
//  or the bend, stopping at red lights and behind whatever is in front.
//
//  It slides along the line like the traffic does; it is not a chassis. Position,
//  heading and slope come out, and somebody else draws it and collides with it.
// =============================================================================
#pragma once
#include <vector>
#include "../core/Math.h"

namespace pm {

class RoadNet;
class CityMap;

struct LaneRiderConfig {
    float hurry   = 0.95f;       // of the speed limit
    float accel   = 1.9f, brake = 2.6f, hardBrake = 7.0f;       // m/s^2
    float corner  = 2.4f;        // sideways m/s^2
    float half    = 2.3f;        // centre to bumper, m
    float width   = 1.9f;
    float gap     = 2.4f;        // left to the one in front when standing
};

class LaneRider {
public:
    LaneRiderConfig cfg;

    // Stand on the lane nearest to `p`, facing its way. False with no road near.
    bool place(const RoadNet& net, const Vec3& p);
    // The nearest point of a kerb lane that a car may stop on: a street or an
    // avenue, clear of the junctions. False when there is none.
    static bool kerb(const RoadNet& net, const Vec3& p, Vec3& at, float& yaw);

    // Set off for `to`. Keeps the speed it has. False when there is no way there.
    bool go(const CityMap& map, const Vec3& to);
    // The same through several addresses in turn, stopping at none of them.
    bool goVia(const CityMap& map, const std::vector<Vec3>& stops);
    void halt() { m_line.clear(); m_stops.clear(); m_s = m_length = 0.0f; }

    // Somebody else on the road, `half` metres long each way. Call for each before
    // update(); they are forgotten after it.
    void watch(const Vec3& at, const Vec3& vel, float half, float halfWide);
    void update(float dt);

    bool  moving() const { return m_v > 0.05f; }
    bool  arrived() const { return m_line.empty() || (m_s > m_length - 0.3f && m_v < 0.1f); }
    float left() const { return m_line.empty() ? 0.0f : std::max(m_length - m_s, 0.0f); }
    float speed() const { return m_v; }
    float gone() const { return m_gone; }                 // metres since place()
    const Vec3& pos() const { return m_pos; }             // y on the road
    float yaw() const { return m_yaw; }
    float pitch() const { return m_pitch; }               // nose up is positive
    bool  braking() const { return m_braking; }
    // -1 left, 1 right, 0 straight: the next corner, when close enough to signal.
    int   blinker() const { return m_blink; }
    bool  heldByLight() const { return m_red; }
    // Where it will be `d` metres further on.
    Vec3  aheadAt(float d) const;

private:
    struct Point { Vec3 p; float s, top; };               // top: how fast it may be taken
    struct Stop  { float s; int node, link; };            // a line to stop at
    struct Bend  { float s; int side; };
    void  build(const CityMap& map, const std::vector<int>& ways, float s0, float s1);
    void  limits();
    Vec3  at(float s, Vec3* dir = nullptr) const;
    size_t index(float s) const;

    const RoadNet* m_net = nullptr;
    std::vector<Point> m_line;
    std::vector<Stop>  m_stops;
    std::vector<Bend>  m_bends;
    float m_length = 0.0f, m_s = 0.0f, m_v = 0.0f, m_gone = 0.0f;
    float m_clear = 1e9f, m_clearV = 0.0f;                // what watch() found
    float m_held = 0.0f, m_squeeze = 0.0f;                // seconds behind something that stands; seconds it still squeezes by
    Vec3  m_pos;
    float m_yaw = 0.0f, m_pitch = 0.0f;
    bool  m_braking = false, m_red = false;
    int   m_blink = 0;
};

} // namespace pm
