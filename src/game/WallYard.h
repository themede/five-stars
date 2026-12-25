// =============================================================================
//  WallYard.h - a wall to climb, put where the camera is (`-wallyard`).
//
//      -wallyard <height>[,<deep>[,<wide>[,<ahead>[,<bottom>]]]]
//
//  Metres. One box squarely in front of where the player starts, along whichever
//  axis of the world he looks down most: boxes do not turn. For pictures of
//  climbing: a wall, a container (2.59,6), a fence (2,0.1), a slab with nothing
//  under it (2.2,3,4,1.2,1.9).
// =============================================================================
#pragma once
#include <cmath>
#include <cstdio>
#include <string>
#include "../core/Math.h"

namespace pm {

inline bool wallYard(const std::string& text, const Vec3& from, float yaw, Vec3& center, Vec3& half) {
    float h = 0.0f, deep = 3.0f, wide = 5.0f, ahead = 2.5f, bottom = 0.0f;
    if (sscanf_s(text.c_str(), "%f,%f,%f,%f,%f", &h, &deep, &wide, &ahead, &bottom) < 1 || h <= bottom) return false;
    const Vec3 f(std::sin(yaw), 0, std::cos(yaw));
    const Vec3 d = std::fabs(f.x) > std::fabs(f.z) ? Vec3(signf(f.x), 0, 0) : Vec3(0, 0, signf(f.z));
    half = Vec3(std::fabs(d.x) * deep + std::fabs(d.z) * wide, h - bottom, std::fabs(d.z) * deep + std::fabs(d.x) * wide) * 0.5f;
    center = Vec3(from.x, 0.5f * (h + bottom), from.z) + d * (ahead + 0.5f * deep);
    return true;
}

} // namespace pm
