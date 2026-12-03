// ao.h - ambient occlusion per vertex, ray traced on the CPU against a BVH of
// every piece. Groups decide who shadows whom: a sleeve should not darken the
// trouser it never touches in the bind pose, so each piece only sees the groups
// its `sees(group)` returns. Radius is per piece, so a rifle part and a coat
// get occlusion at their own scale.
#pragma once
#include "shape.h"

struct Bvh {
    struct Tri { Vec3 a, e1, e2; int group; };
    struct Node { Vec3 lo, hi; int l, r, s, n; };
    std::vector<Tri> tr; std::vector<int> ti; std::vector<Node> nodes;
    void build(const std::vector<Piece>& pieces);
    // distance to the first hit of a triangle whose group & mask != 0, or tmax
    float trace(const Vec3& o, const Vec3& d, float tmax, int mask) const;
private:
    int buildNode(int s, int n);
};

struct AoOptions {
    std::function<int(int group)> sees;          // groups a piece of `group` is occluded by; null: all
    std::function<float(const Piece&)> radius;   // ray length; null: .16 m
    int rays = 96;                               // 96 (final), 32 or 16 (drafts)
};
// Writes Vtx::ao for every vertex of every piece in PCS.
void bakeAO(const AoOptions& o);
