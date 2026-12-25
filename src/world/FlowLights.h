// =============================================================================
//  FlowLights.h - traffic lights that know what they are doing.
//
//  RoadNet's own lights are one clock with every junction somewhere in it. A town works
//  otherwise: all junctions of a district share a cycle, so that a green can be handed
//  along an avenue and a car that keeps the speed meets the next one green too; how the
//  cycle is shared out follows who has been waiting; whoever turns left gets an arrow at
//  the end when he could not find a gap; people get a few seconds' start, and at the
//  busiest corners a turn of their own in which every car stands.
//
//  Each junction decides its NEXT cycle as the present one begins. Whoever asks how long
//  a light will last is therefore told the truth, people on a crossing above all.
//
//      lights.init(net);  net.setPlan(&lights);
//      lights.setHour(h);                       // night, morning, day and evening differ
//      lights.sense(node, axis, ...);           // what stands there; see FlowSense
//      net.updateSignals(dt);                   // steps it
//
//  One cycle of a junction whose first road is f and whose second is o:
//    [start for people] f green | f yellow | [arrow for f's left turns, yellow] | red for all |
//    [start for people] o green | o yellow | [arrow for o's left turns, yellow] | red for all | [people alone]
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "Roads.h"

namespace pm {

enum class FlowPattern : uint8_t {
    Wave = 0,          // the common cycle, in step with the neighbours
    Hand,              // an officer in the middle: whoever has the longer queue goes, and nobody keeps step
    Dark               // no current: nobody has a light, everybody stops and takes turns
};

struct FlowLightsConfig {
    float yellow = 2.4f, allRed = 1.5f;
    float cycle[4] = { 44.0f, 52.0f, 52.0f, 52.0f };      // night, morning, day, evening
    float leastGreen = 8.0f;
    float arrow = 4.5f;                  // at least, for left turns
    float arrowMost = 7.5f;
    float start = 1.5f;                  // people's, before the cars beside them
    float alone = 15.0f;                 // ... and their own turn, where they have one
    float walk = 1.35f;                  // m/s, for how long a green has to be for those who cross the other road
    float shift = 4.0f;                  // seconds a cycle may be stretched or cut to get back into step
};

class FlowLights : public SignalPlan {
public:
    FlowLightsConfig cfg;

    void init(const RoadNet& net);
    void setHour(float hour);
    void step(float dt) override;

    Light light(int node, int link, int turn) const override;
    float left(int node, int link, int turn) const override;
    float redFor(int node, int link) const override;

    // ---- what the junction has seen since it last decided. axis: RoadNet::axisOf.
    // queue: cars that stood at red in its longest lane; lefts: that wanted left and did not get over;
    // people: somebody waits to walk across that road.
    void sense(int node, int axis, float queue, float lefts, bool people);

    // ---- what changes the pattern
    void setPattern(int node, FlowPattern p);
    FlowPattern pattern(int node) const { return node < 0 || node >= (int)m_nodes.size() ? FlowPattern::Wave : (FlowPattern)m_nodes[(size_t)node].pattern; }
    void setAlone(int node, bool on) { if (node >= 0 && node < (int)m_nodes.size()) m_nodes[(size_t)node].alone = on; }
    bool alone(int node) const { return node >= 0 && node < (int)m_nodes.size() && m_nodes[(size_t)node].alone; }

    // ---- for whoever draws or measures
    bool  arrow(int node, int link) const;                   // the left arrow is lit, and the main light is not green
    bool  peopleOnly(int node) const;                        // everybody on foot, nobody else
    int   axisUp(int node) const;                            // which road has green now; -1 none
    float cycle() const { return cfg.cycle[m_plan]; }
    int   plan() const { return m_plan; }
    float offset(int node) const { return m_nodes[(size_t)node].offset[m_plan]; }
    double clock() const { return m_clock; }
    // How well one direction runs: of the cars that leave `node` on green, the share that meets green at the next.
    float carried(int way) const;

private:
    // One cycle, as moments. [axis]: when it goes green, yellow, red, when its arrow ends its green, and is over.
    struct Turn { double go[2] = {}, warn[2] = {}, stop[2] = {}, bend[2] = {}, over[2] = {}, end = 0; };
    struct Node {
        Turn   now, next;
        float  offset[4] = {};
        float  need[2] = {};             // seconds of green people need to walk over the OTHER road
        float  share[2] = { 1, 1 };      // what it carries by nature: lanes and speed
        float  queue[2] = {}, lefts[2] = {};
        bool   people[2] = {};
        uint8_t first = 1, pattern = 0;
        bool   lit = false, alone = false, left[2] = {};        // left: somebody may turn left from that road
        double was[2] = { 0, 0 };        // when each last turned red
    };
    void  decide(Node& n, double from, float target, Turn& out) const;
    void  weave(int plan);
    void  nominal(const Node& n, float cycle, float g0[2], float g1[2]) const;
    const Turn& turn(const Node& n) const { return n.now; }

    const RoadNet* m_net = nullptr;
    std::vector<Node> m_nodes;
    std::vector<uint8_t> m_axis;                             // of a link
    double m_clock = 0;
    int    m_plan = 2;
};

} // namespace pm
