// =============================================================================
//  NyUnderWays.h - how one gets about in a station: from the street to any door of
//  any train, and out again.
//
//  Nobody drew these ways. A station's floors are looked at a foot's width at a
//  time - is there something to stand on, is there room for a body - and the stairs
//  tie them together; then, for every place worth going to, each spot of floor knows
//  how far it still is. To walk there is to go where the number is smaller. A bench
//  put in the way tomorrow is walked round without a word to anyone.
//
//  Stations joined by passages are one place: from the street to the crosstown under
//  the Terminal is one walk.
// =============================================================================
#pragma once
#include <memory>
#include <vector>
#include "NewYork.h"
#include "NySubway.h"

namespace pm {

struct UnderLink {
    enum Kind : int { Street = 0, Steps, Moving };
    Kind  kind = Steps;
    Vec3  top, foot;                       // on the floor, a stride before the first step and after the last
    float half = 0.5f;                     // of its width, for the middle of a body
    int   cellTop = -1, cellFoot = -1;     // a street stair has no floor of ours above it
    int   goes = 0;                        // a moving one: +1 up, -1 down; 0 both ways
    int   stair = -1;                      // which of nysub::allStairs()
    int   station = -1;                    // a deep one's
    float length() const;
};
// Where trains stand: an edge of a platform.
struct UnderEdge {
    int   station = -1;
    float a = 0, s0 = 0, s1 = 0;           // the edge, in the line's own measure
    int   side = 0;                        // from the track to the platform, +a or -a: nysub::Car::side
    int   firstGoal = 0, goals = 0;        // one to every car's length of it
    int   platform = 0;
};

class UnderWays {
public:
    // Everything joined to this station. Slow, a tenth of a second or two: not on the game's own thread.
    static std::shared_ptr<const UnderWays> build(int station, const std::vector<NewYork::Solid>& solids);
    static int root(int station);          // the station that names the whole of it
    static std::vector<int> joined(int root);

    int  cellAt(const Vec3& p, float reach = 0.8f) const;    // the nearest open one, or -1
    Vec3 middleOf(int cell) const;
    bool open(const Vec3& p) const;        // may a body stand just here
    // Steps still to go, in tenths of a cell; 65535 where there is no way.
    int  left(int goal, int cell) const { return cell < 0 ? 65535 : m_goals[(size_t)goal].far_[(size_t)cell]; }
    // The way to go from here, level and unit; or the stair to take, when that is what comes next.
    Vec3 heading(int goal, const Vec3& p, int& link) const;

    int  goalOfStair(int stair) const;     // -1 when it is not one of ours
    int  goalOfEdge(int edge, float s) const;
    int  goals() const { return (int)m_goals.size(); }

    int  station = -1;
    std::vector<int> stations;
    std::vector<UnderLink> links;
    std::vector<UnderEdge> edges;
    std::vector<Vec3> gates;               // the middle of each row of turnstiles: x, half its length in y, z
    float lo[2] = {}, hi[2] = {};          // the ground it is under

    static constexpr float kCell = 0.35f;
private:
    struct Floor { float y, x0, z0; int nx, nz, first; };
    struct Goal { std::vector<uint16_t> far_; int stair = -1; };
    int  cellOn(const Floor& f, float x, float z) const;
    void lay(const NyRect& r, float y, const std::vector<const NewYork::Solid*>& near_);
    void reachOut(Goal& g, const std::vector<int>& from) const;
    std::vector<Floor> m_floors;
    std::vector<uint8_t> m_open;           // 0 no, 1 yes, 2 yes but beside something
    std::vector<Goal> m_goals;
};

} // namespace pm
