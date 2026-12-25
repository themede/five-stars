// =============================================================================
//  FlowNarrow.h - one lane for two directions.
//
//  A side street has one lane each way. A lorry in the second row, two cars that have run
//  into each other, a hole with a fence round it, and one of the lanes is gone. People
//  settle that among themselves: whoever comes the free way holds back a little before
//  the narrow place, a few from the other side go by on the wrong side of the road, then
//  it is the others' turn. Nobody waits for the lorry.
//
//  A place is found from what stands there, or is put there by whoever digs or sweeps up
//  glass (hold). The cars' part is in Traffic: order.around, how far beside their lane they
//  drive, and order.stop, where they wait.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "../world/Roads.h"

namespace pm {

class Traffic;
struct TrafficObstacle;

struct FlowPlace {
    int   link = -1, dir = 0;            // the lane that is blocked
    float s0 = 0.0f, s1 = 0.0f;          // along it
    float side = 0.0f;                   // how far to the left of its middle one has to drive to get by
    float age = 0.0f, quiet = 0.0f;      // seconds it has been there, and since it was last seen
    float turnFor = 0.0f;                // the present turn has lasted so long
    int   turn = 1;                      // 0: those who go round; 1: those whose lane is free
    int   went = 0;                      // how many have used it
    int   id = 0;                        // who holds it: 0 found by itself
    int   waits[2] = { 0, 0 };
    bool  works = false;                 // a man with a board stands there and the turns are longer
};

class FlowNarrow {
public:
    void init(const RoadNet& net);
    // After the pilot, before Traffic::update.
    void update(Traffic& t, const std::vector<TrafficObstacle>* others, const Vec3& eye, float dt);

    // Something that shuts a lane for a while. `id` is the caller's own, not 0.
    void hold(int id, int link, int dir, float s0, float s1, float side, bool works = false);
    void release(int id);

    const std::vector<FlowPlace>& places() const { return m_places; }
    struct Counts { long long places = 0, round = 0, turns = 0; float longest = 0.0f; } counts;

    static constexpr float kBefore = 13.0f;                  // where those who go round wait: room to steer out
    static constexpr float kAfter = 9.0f;                    // ... and to steer back

private:
    void find(const Traffic& t, const std::vector<TrafficObstacle>* others, const Vec3& eye);
    void note(int link, int dir, float s0, float s1, float side);
    const RoadNet* m_net = nullptr;
    std::vector<FlowPlace> m_places;
    std::vector<int> m_near;
    struct Stood { int id; Vec3 at; float since; bool seen; };
    std::vector<Stood> m_stood;
    std::vector<uint32_t> m_round;                           // ids of those on the wrong side now
    float m_clock = 0.0f;
};

} // namespace pm
