// =============================================================================
//  CityServiceRider.h - a LaneRider that may leave the middle of its lane.
//
//  LaneRider follows the kerb lane's centre, stops at lights and never changes
//  lanes: right for a bus. A lorry that turns left, a cyclist by the kerb, a fire
//  engine between two queues are somewhere beside that line. So the line is taken
//  from the LaneRider as it is and carries a second number at every point: how far
//  to the right of it this driver goes. The whole of it is known in advance -
//  offsets are only ever rewritten in front of the bumper - so where this one will
//  be in five seconds is read off, not guessed, and nothing can jump.
//
//      drive()    a route, as ways of the net; the offsets are laid for its turns
//      detour()   round something, or over to the kerb to stop
//      limit()    no faster than this now; LaneRider's own limits stay
//      update()   on it goes; pos(), yaw() are the body's
//
//  ServiceRoads is the net as these drivers see it: who may use what, and the way
//  from here to there that suits a long vehicle or a bicycle.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "LaneRider.h"

namespace pm {

class Decks;

// What a driver asks of a road.
struct ServiceManners {
    float half = 2.3f, wide = 0.95f, high = 1.7f;
    float tail = 2.3f;                   // from the middle back to the very end, trailer and all
    float accel = 1.8f, brake = 2.6f, corner = 2.2f, hurry = 0.92f;
    float top = 30.0f;                   // m/s, whatever the limit is
    float gap = 2.2f;
    float side = 0.0f;                   // to the right of the lane's middle, as far as the lane allows
    bool  fast = true;                   // highways
    bool  narrow = true;                 // streets of one lane each way
    bool  inner = false;                 // keeps to the inner lane: long, and turns wide
    float left = 5.0f, right = 2.0f;     // seconds a turn is worth
    float bus = 0.0f;                    // ... and a road with a bus line on it
};

class ServiceRoads {
public:
    // `decks` may be null: then nothing is over the roads.
    void build(const RoadNet& net, const Decks* decks);
    void banBus(const Vec3& at, const Vec3& way);        // a bus comes by here, this way
    bool open(int way, const ServiceManners& m) const;
    bool leads(int way, const ServiceManners& m) const { return !m_stub[m.narrow][(size_t)way]; }      // on to the rest of the city
    bool hasBus(int way) const { return m_bus[(size_t)way] != 0; }
    float headroom(int way) const { return m_high[(size_t)way / 2]; }
    // The way (link * 2 + direction) under a point for somebody facing `f`, or -1.
    int  wayAt(const Vec3& p, const Vec3& f) const;
    // From a place on one way to a place on another. False: not for this driver.
    bool find(const ServiceManners& m, int from, float s0, int to, float s1, std::vector<int>& ways);
    // The kerb lane's middle, `s` metres in from the junction behind.
    Vec3 spot(int way, float s) const;
    Vec3 dir(int way, float s) const;
    float length(int way) const;                         // of the lane
    const RoadNet& net() const { return *m_net; }
    static float sideOf(const RoadNet& net, int way, const ServiceManners& m);

private:
    const RoadNet* m_net = nullptr;
    std::vector<std::vector<int>> m_leaving;
    void findStubs(const ServiceManners& m, std::vector<uint8_t>& stub) const;
    std::vector<uint8_t> m_bus, m_shut, m_stub[2];
    std::vector<float> m_high, m_best;
    std::vector<int> m_back;
};

struct ServiceCross {                    // a junction on the way, in metres along it
    int   node = -1, wayIn = -1, wayOut = -1;
    float in = 0.0f, out = 0.0f;
    int   turn = 0;                      // -1 left, 1 right
    bool  merge = false;                 // from a ramp into what is on the highway
};

class ServiceRider {
public:
    LaneRider ride;
    float sideways = 4.5f;               // m/s2 it leans on its tyres in a bend

    bool place(const RoadNet& net, const Vec3& p, const ServiceManners& m);
    // Along `ways` to `s1` metres into the last. `between`: a siren's way of going,
    // between the lanes. `kerb`: how far to the right to end up standing.
    bool drive(const CityMap& map, const ServiceRoads& roads, const std::vector<int>& ways, float s1,
               const ServiceManners& m, bool between = false, float kerb = 0.0f);
    // Off to `off` from the path over `ramp` metres from `a`, and back over as much at `b`.
    void detour(float a, float b, float off, float ramp, bool comeBack = true);

    void limit(float v) { m_most = std::min(m_most, std::max(v, 0.0f)); }
    void update(float dt);

    const Vec3& pos() const { return m_pos; }
    float yaw() const { return m_yaw; }
    float pitch() const { return m_pitch; }
    float speed() const { return m_speed; }           // of the body: beside the line it is not quite LaneRider's
    float bend() const { return m_bend; }                // 1/m, to the right
    float steer(float base) const;
    Vec3  forward() const { return Vec3(std::sin(m_yaw), 0, std::cos(m_yaw)); }

    // ---- the way ahead ---------------------------------------------------
    float s() const { return ride.gone() - m_from - m_back; }     // of the body's middle, along it
    // A step backwards, for room to pull out; made good again on the way on.
    void  back() { m_away = true; }
    float backed() const { return m_back; }
    float axle() const { return m_axle; }
    float behind() const;                // how much of the line there is behind its start
    float end() const { return m_end; }
    float left() const { return ride.left(); }
    bool  empty() const { return m_p.size() < 4; }
    Vec3  at(float s) const;
    Vec3  dirAt(float s) const;
    float offAt(float s) const;
    Vec3  baseAt(float s) const;
    const std::vector<ServiceCross>& crosses() const { return m_cross; }
    int   next = 0;                                      // the first one not yet entered
    int   wayNow() const;
    // Straight, clear of junctions: a new route may be laid from here.
    bool  settled() const;
    // Where along the way a body, seen from above, first gets in it: metres along to its
    // near end, or 1e9. From `a` to `b`, for something `wide` either side of the line.
    float meets(const Vec3& p, const Vec3& fwd, float half, float halfWide, float a, float b, float wide) const;

    struct Change { float a, b, from, to; bool clear; };       // a move across a lane line
    std::vector<Change> changes;
    // Make it `by` metres later. False when a junction or the end comes first.
    bool postpone(Change& c, float by);
    bool defer(Change& c);               // past the next junction

    static constexpr float kStep = 1.5f;

private:
    int  index(float s) const { return (int)std::floor(s / kStep) + m_behind; }
    void lay(size_t from);
    void relay(size_t from);

    std::vector<Vec3>  m_base, m_right, m_p, m_f;
    std::vector<float> m_off;
    std::vector<ServiceCross> m_cross;
    int   m_behind = 0;
    float m_from = 0.0f, m_end = 0.0f, m_most = 99.0f, m_back = 0.0f, m_rev = 0.0f;
    bool  m_away = false;
    float m_axle = 1.4f, m_half = 2.3f, m_speed = 0.0f;
    Vec3  m_pos, m_slip;                 // where it is, and how far that still is from the new line
    float m_yaw = 0.0f, m_pitch = 0.0f, m_bend = 0.0f;
};

} // namespace pm
