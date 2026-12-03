// =============================================================================
//  Nav.h - how to get from here to there when the graph is not a pavement.
//
//  The town already has two graphs: lanes for cars, kerbs for people. Both
//  are derived from the road builder. A deer that wants the trees behind the
//  shed, a body shoved off the pavement, a player who pointed at the parked
//  car - none of those have an edge to follow. They steer at a point and hope,
//  and hope walks into a crate.
//
//  This is a grid over XZ. Cells are walkable or not. The same boxes the
//  crowd already walks around stamp themselves blocked. A* finds a path.
//  A follower eats that path with a look-ahead so the body does not corner
//  every cell centre. The output is a direction - the same currency
//  Character::update already takes.
//
//  WalkNet stays the town. This is everything that is not a pavement:
//  yards, beaches, the gap between two sheds. Units: metres. Same LH
//  coords as the rest. Height is ignored; a slope is still a walk.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "../core/Math.h"

namespace pm {

struct NavPath {
    std::vector<Vec3> pts;

    void clear() { pts.clear(); }
    int  count() const { return (int)pts.size(); }
    bool empty() const { return pts.empty(); }
    float length() const;
};

class NavGrid {
public:
    // `originMin` is the world XZ of cell (0, 0)'s low corner. `cell` is
    // metres on a side. The grid covers [origin, origin + cell * (nx, nz)).
    void init(const Vec3& originMin, float cell, int nx, int nz);
    void resetWalkable(bool walk = true);

    int   nx() const { return m_nx; }
    int   nz() const { return m_nz; }
    float cell() const { return m_cell; }
    const Vec3& origin() const { return m_origin; }
    int   blocked() const;

    bool inBounds(int ix, int iz) const;
    bool walkable(int ix, int iz) const;
    void setWalkable(int ix, int iz, bool w);

    bool worldToCell(const Vec3& p, int& ix, int& iz) const;
    Vec3 cellCenter(int ix, int iz) const;

    // Block every cell whose square overlaps the XZ AABB, grown by `inflate`.
    // A box wholly outside the grid is ignored - it does not paint the rim.
    void stampBox(const Vec3& center, const Vec3& half, float inflate = 0.0f);
    void stampDisc(const Vec3& center, float radius, float inflate = 0.0f);

    // Same height band a walking body uses: a kerb is not a wall, a roof
    // is not a wall. Then stampBox with `inflate` as the body's radius.
    void stampSolid(const Vec3& center, const Vec3& half, float inflate = 0.35f);

    // Supercover: every cell the segment touches must be open, and a
    // diagonal step may not cut a blocked corner.
    bool lineClear(int ax, int az, int bx, int bz) const;
    bool lineClearWorld(const Vec3& a, const Vec3& b) const;

    // Nearest open cell to `p`. False if none within `maxCells`.
    bool closestWalkable(const Vec3& p, int& ix, int& iz, int maxCells = 8) const;

    // A* on the eight-neighbour grid, then an optional string-pull that
    // drops waypoints still in line of sight. Start and goal stay as the
    // world points they were, not as cell centres. False if either end
    // has no open cell, or the search dies unreached.
    bool findPath(const Vec3& start, const Vec3& goal, NavPath& out,
                  bool smooth = true) const;

private:
    int index(int ix, int iz) const { return ix + iz * m_nx; }
    void smoothPath(NavPath& path) const;

    Vec3  m_origin;
    float m_cell = 1.0f;
    int   m_nx = 0, m_nz = 0;
    std::vector<uint8_t> m_walk;
};

class NavFollow {
public:
    float lookAhead = 2.4f;    // metres along the remaining polyline
    float arriveR   = 0.55f;   // done when this close to the last point
    float waypointR = 0.85f;   // consume a corner once inside this

    void clear();
    void setPath(const NavPath& p);
    const NavPath& path() const { return m_path; }

    // Unit XZ direction to walk, or zero if arrived / no path.
    Vec3 steer(const Vec3& pos);
    bool arrived() const { return m_done; }
    int  waypoint() const { return m_i; }
    float remaining(const Vec3& pos) const;

private:
    Vec3 lookPoint(const Vec3& pos) const;

    NavPath m_path;
    int  m_i = 0;
    bool m_done = true;
};

} // namespace pm
