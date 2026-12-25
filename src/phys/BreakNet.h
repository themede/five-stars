// =============================================================================
//  BreakNet.h - which nail takes how much.
//
//  Pull at a board of a fence and the pull goes through its nails into the
//  rails, along them to the posts and into the ground, and how it divides on
//  the way is decided by what is stiff and what is soft. So the pieces of a
//  thing are taken as rigid blocks and what joins them as short springs - along
//  the joint, across it, and against bending and twisting - and the whole
//  net is solved at once, exactly, for where every block goes under the load.
//  From that comes what each joint carries.
//
//  Blocks are given nearest to the load first: the matrix is then a narrow band
//  round its diagonal, and forty blocks cost a fraction of a millisecond.
//  In doubles: a mortar joint is ten million times stiffer than a hinge.
// =============================================================================
#pragma once
#include <vector>
#include "../core/Math.h"

namespace pm {

// Two blocks and the spring between them. b = -1: held by something that does
// not move.
struct NetLink {
    int   a = -1, b = -1;
    Vec3  ra, rb;                           // from each block's centre of mass to the joint
    Vec3  n = Vec3(0, 1, 0);                // which way it faces, from b into a
    float kn = 0.0f, kt = 0.0f;             // N/m along n and across it
    float kb = 0.0f, kw = 0.0f;             // N m/rad bent and twisted
};

// What a link carries, on block a: `pull` > 0 is tension.
struct NetForce {
    Vec3  f, m;                             // N and N m, on a at the joint
    float pull = 0.0f, shear = 0.0f, bend = 0.0f, twist = 0.0f;
};

class BreakNet {
public:
    // Sets the matrix up and factors it. `hold`: a block fixed where it is, for
    // a thing nothing else holds, whose loads must then add up to nothing;
    // -1 = none. `rest`: six to a block, N/m and N m/rad, what holds each to
    // where it is by itself - its own mass, when there is no time to move it.
    void build(int blocks, const NetLink* links, int count, int hold = -1, const double* rest = nullptr);
    // Loads in, where the blocks go out: per block three forces and three
    // moments about its centre, then three shifts and three turns.
    void solve(std::vector<double>& x) const;
    NetForce force(const NetLink& l, const std::vector<double>& x) const;
    int  size() const { return m_n; }

private:
    double*       row(int i) { return m_a.data() + m_at[(size_t)i] - m_first[(size_t)i]; }
    const double* row(int i) const { return m_a.data() + m_at[(size_t)i] - m_first[(size_t)i]; }
    int m_n = 0;                            // equations
    std::vector<int>    m_first;            // by row: its first column that is not nothing
    std::vector<size_t> m_at;               // by row: where that is kept
    std::vector<double> m_a;                // the rows up to the diagonal, one after another
    std::vector<double> m_inv;              // 1 / the diagonal
};

} // namespace pm
