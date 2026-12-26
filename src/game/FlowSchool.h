// =============================================================================
//  FlowSchool.h - the yellow bus with its lamps on, and those who get off it.
//
//  While its red lamps flash nobody passes, on either side of the road; that is the law and
//  nearly everybody keeps it. Children come down the step one by one, somebody waits for
//  the small ones on the pavement, and they walk off together. In the morning it is the
//  other way round: they stand in a row with their bags and get on.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "../world/Roads.h"
#include "CityEvents.h"

namespace pm {

class Traffic;
class CityService;

struct FlowSchoolStop {
    int   unit = -1;
    LaneRef lane; float s = 0.0f;
    float clock = 0.0f;
    bool  morning = true, lamps = false;
    struct Child { Vec3 pos, kerb; float yaw = 0.0f, at = 0.0f, travel = 0.0f, speed = 0.0f, size = 0.75f; uint32_t seed = 1; bool aboard = false, grown = false; };
    std::vector<Child> all;
    Vec3  door;
    bool  seen = true;
};

class FlowSchool {
public:
    void init(const RoadNet& net, uint32_t seed) { m_net = &net; m_stops.clear(); m_dice = seed * 374761393u | 1u; counts = Counts(); }
    // After the pilot, like everybody who says stop.
    void update(Traffic& t, const CityService& service, const Vec3& eye, float hour, float dt);
    void scene(EventScene& s) const;
    const std::vector<FlowSchoolStop>& stops() const { return m_stops; }
    struct Counts { long long stops = 0, children = 0, held = 0; } counts;
private:
    float roll() { m_dice ^= m_dice << 13; m_dice ^= m_dice >> 17; m_dice ^= m_dice << 5; return (float)(m_dice >> 8) / 16777216.0f; }
    const RoadNet* m_net = nullptr;
    std::vector<FlowSchoolStop> m_stops;
    uint32_t m_dice = 1;
};

} // namespace pm
