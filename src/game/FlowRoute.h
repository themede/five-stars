// =============================================================================
//  FlowRoute.h - the way through town for somebody who drives it every day.
//
//  CityMap finds a way for the player: the shortest. Two hundred and sixty drivers who all
//  take the shortest way stand in the same street. This one knows what every street has cost
//  lately, from the cars that have gone along it, what turns there are and which are not
//  allowed, that a left turn takes longer than a right one, and which streets are shut.
//  Every driver has an opinion of their own about it, so two neighbours take two ways.
//
//  A WAY is a road in one direction: link * 2 + dir, as CityMap counts them.
// =============================================================================
#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>
#include "../world/Roads.h"

namespace pm {

struct FlowTurn { int to = -1; int8_t turn = 0; bool banned = false; };

// What can follow what. Worked out once.
class FlowRoads {
public:
    void init(const RoadNet& net);
    int  ways() const { return (int)m_first.size() - 1; }
    const FlowTurn* begin(int way) const { return m_turns.data() + m_first[(size_t)way]; }
    const FlowTurn* end(int way) const { return m_turns.data() + m_first[(size_t)way + 1]; }
    const FlowTurn* find(int from, int to) const { for (const FlowTurn* t = begin(from); t != end(from); ++t) if (t->to == to) return t; return nullptr; }
    static int  way(const LaneRef& l) { return l.link * 2 + l.dir; }
    static LaneRef lane(int way, int index = 0) { return { way / 2, way & 1, index }; }
    // No left turn here: off an avenue into a side street, but for one street in three.
    bool banned(int from, int to) const { const FlowTurn* t = find(from, to); return t && t->banned; }
    int  bans() const { return m_bans; }
private:
    std::vector<int> m_first;
    std::vector<FlowTurn> m_turns;
    int m_bans = 0;
};

struct FlowTaste {                       // of one driver
    float left = 30.0f;                  // seconds a left turn is dreaded for, on top
    float turn = 16.0f;                  // ... any turn
    float knows = 1.0f;                  // how much he goes by what the roads are like now: 0 by habit .. 1 with a telephone on the dashboard
    float fast = 1.0f;                   // times a highway's seconds: under 1 likes them
    uint32_t seed = 1;                   // of his opinions about streets
};

class FlowRoute {
public:
    void init(const RoadNet& net, const FlowRoads& roads);

    // A car has taken `seconds` for the whole of that way, the light at its end included.
    void took(int way, float seconds);
    // One stands in it and has for so long: news that does not wait until it is through.
    void stands(int way, float seconds);
    void step(float dt);                 // what is known grows old
    // Seen with his own eyes: something stands in the mouth of it, and will for a while.
    void close(int way, float seconds) { m_until[(size_t)way] = std::max(m_until[(size_t)way], m_clock + seconds); }

    float usual(int way) const { return m_usual[(size_t)way]; }          // seconds, on an ordinary day
    float now(int way) const { return m_now[(size_t)way]; }
    float jam(int way) const { return m_now[(size_t)way] / m_usual[(size_t)way]; }        // 1 as always .. 4 nothing moves

    // From the middle of way `from` to way `to`, both in `out`. False: no way there.
    bool find(int from, int to, const FlowTaste& taste, std::vector<int>& out, float* seconds = nullptr);
    // The same roads as before, as they are now: is there a reason to look again?
    float cost(const std::vector<int>& ways, size_t from, const FlowTaste& taste) const;

    long long searches = 0, looked = 0;
private:
    float price(int way, const FlowTaste& t) const;
    float price(const FlowTurn& t, int from, const FlowTaste& taste) const;

    const RoadNet* m_net = nullptr;
    const FlowRoads* m_roads = nullptr;
    std::vector<float> m_usual, m_now, m_pace;
    std::vector<double> m_until;                             // closed as long as that
    double m_clock = 0.0;
    std::vector<Vec3>  m_end;                                // where each way ends
    // of the search
    struct Open { float f; int way; };
    std::vector<Open>  m_open;
    std::vector<float> m_g;
    std::vector<int>   m_from;
    std::vector<uint32_t> m_seen, m_shut;
    uint32_t m_mark = 0;
    int      m_cool = 0;
};

} // namespace pm
