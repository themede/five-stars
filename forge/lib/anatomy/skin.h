// skin.h - fat and skin over the finished Body, and the mesh the game wears.
// Owner: the session "anat-skin". How it works and how to use it: docs/anatomy/skin.md.
//
//   skin::Flesh f(body);            closes the hollows, lays the fat, draws the tape
//   f(p)                            distance at p, in the OPEN pose (skin_fat.inl)
//   skin::GameMesh g = skin::wear(f)   the game's mesh with three levels, weights, unwrap
//   skin::ShapeSet, skin::mixed(set, who)   any person as a mix of a few stored bodies (skin_mix.inl)
//   skin::surface(body)             the same field in the bind pose, for the viewer
#pragma once
#include "anatomy.h"
#include "face.h"
#include "../../../src/anim/Hands.h"
#include <array>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <set>
#include <thread>
#include <unordered_map>
#include <atomic>
namespace anat { namespace skin {
#include "skin_grid.inl"
#include "skin_fat.inl"
#include "skin_cage.inl"
#include "skin_wrap.inl"
#include "skin_unwrap.inl"
#include "skin_mix.inl"
#include "skin_bend.inl"
#include "skin_cost.inl"
// The skin as one field in the bind pose, for looking at a region with the lead's
// viewer. Arm and trunk lie inside each other there, as they do in the game's mesh.
inline Field surface(const Body& b) {
    auto f = std::make_shared<Flesh>(b);
    return [f](const Vec3& q) { const Vec3 p(std::fabs(q.x), q.y, q.z); const Open& o = f->open; float d = 1;
        const Vec3 a = o.armOut(p), l = o.legOut(p); const float sa = o.armShare(a), sl = o.legShare(l);
        if (o.armShare(p) < .5f && p.y > o.H.y - .02f) d = std::min(d, (*f)(p));
        if (sa > .5f) d = std::min(d, (*f)(a));
        if (sl > .5f) d = std::min(d, (*f)(l));
        return d; };
}
}} // namespace anat::skin
