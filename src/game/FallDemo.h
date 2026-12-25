// =============================================================================
//  FallDemo.h - for `-falldemo <kind>[,<kind>...]`: the same falls every time, to
//  be filmed. Several are done one after another, each for `-falllong` seconds.
//
//  He starts so far back that the fall itself happens at the spawn point, where
//  the camera goes with him: `-fallcam x,y,z,tx,ty,tz`, metres from him, z the way
//  he goes. Pictures only.
//
//      1 2 3   trips at a walk, a jog, a sprint
//      4 5 6 7 a hard shove from behind, the front, the left, the right
//      8       the legs swept from the side
//      9       slips on something wet at a jog
//     10       trips at a walk on his way down the red steps
//     11       shoved in the chest on his way up them
//     12       trips over the first of them at a jog
//     13 14    shoved from behind and from the front at a walk
//     15       hit hard, as a car would, from the left
//     16 17    trips at a jog into a wall; shoved down next to it
//     18       shoved from behind, a movement key held from then on
//     19       shoved from behind, and from the side as he lies there
//     20       shoved from the front with nothing left: he is dead
//     21       thirty people shoved over at once in front of him
//     22       one of them, and once more as he lies there
//     23       a hard shove from the front once he has died and come back
//  Kinds 21 and 22 write falldemo.txt: who the parts have, and what it costs.
//  `-fallpush <m/s>` is how hard the shoves are, `-fallseed <n>` starts him
//  that many hundredths of a second later: another foot in front.
// =============================================================================
#pragma once
#include <cstdlib>
#include <string>
#include <vector>
#include "../anim/Knockdown.h"
#include "Character.h"

namespace pm {

struct FallDemo {
    int   kind = 0;
    float push = 3.4f, late = 0.0f, lasts = 5.0f;
    std::vector<int> all;
    size_t at = 0;
    void read(const std::string& list) {
        for (size_t i = 0; i < list.size(); i = std::min(list.find(',', i), list.size()) + 1)
            all.push_back(std::atoi(list.c_str() + i));
        if (all.empty()) all.push_back(1);
        kind = all[0];
    }
    // The next of the list, or false.
    bool next() { if (at + 1 >= all.size()) return false; kind = all[++at]; return true; }
    static constexpr float kAt = 1.8f;           // s, when it happens
    bool  steps() const { return kind >= 10 && kind <= 12; }

    int gait() const { return kind == 3 ? 2 : kind == 2 || kind == 9 || kind == 12 || kind == 16 ? 1 : 0; }
    bool moving() const { return kind <= 3 || (kind >= 9 && kind <= 14) || kind == 16; }
    // Where he starts, metres back along his way.
    float back() const {
        const float v = gait() == 2 ? 6.0f : gait() == 1 ? 3.2f : 1.35f;
        return moving() ? v * (kAt - 0.60f - late) : 0.0f;
    }
    // 16 and 17 need a wall: its foot and the way into it, from wallDemoSpot().
    Vec3 wallFoot, wallWay;
    bool wall = false;
    bool byWall() const { return kind == 16 || kind == 17; }
    // 21, 22: people in rows in front of him.
    static constexpr float kAgain = 3.6f;        // s, the second shove
    int people() const { return kind == 21 ? 30 : kind == 22 ? 1 : 0; }
    Vec3 place(int i, const Vec3& spawn, const Vec3& fwd) const {
        return spawn + fwd * (2.5f + 1.2f * (float)(i / 6)) + Vec3(fwd.z, 0, -fwd.x) * (kind == 22 ? 0.0f : 1.2f * ((float)(i % 6) - 2.5f));
    }
    // The foot of the red steps of Times Square, or half way up them.
    Vec3 start(const Vec3& spawn, const Vec3& fwd) const {
        if (kind == 10) return Vec3(-15.0f, 0.0f, 7.2f);
        if (kind == 11) return Vec3(-15.0f, 0.0f, 2.6f);
        if (kind == 12) return Vec3(-15.0f, 0.0f, -3.55f);
        if (byWall() && wall) return wallFoot - wallWay * (back() + (kind == 16 ? 1.1f : 0.75f));
        return spawn - fwd * back();
    }
    Vec3 way(const Vec3& fwd) const {
        return byWall() && wall ? wallWay : kind == 10 ? Vec3(0, 0, -1) : steps() ? Vec3(0, 0, 1) : fwd;
    }
    Vec3 move(float t, const Vec3& fwd) const {
        if (kind == 18) return t > kAt ? fwd : Vec3();
        return moving() && t > 0.35f + late && t < kAt ? way(fwd) : Vec3();
    }
    // Nobody walks into the picture: put away whoever is close.
    static constexpr float kAlone = 9.0f;
    void strike(Knockdown& fall, Character& body, const Vec3& fwd) const {
        const Vec3 f = way(fwd), right(f.z, 0, -f.x);
        const float chest = 0.72f * body.physique().height;
        switch (kind) {
        case 1: case 2: case 3: case 10: case 12: case 16: fall.trip(body, 0.8f); break;
        case 9:  fall.slip(body, 0.9f); break;
        case 4: case 13: case 18: case 19: fall.knock(body, f * push, chest); break;
        case 5: case 14: case 11: case 20: case 23: fall.knock(body, f * -push, chest); break;
        case 6:  fall.knock(body, right * push, chest); break;
        case 7:  fall.knock(body, right * -push, chest); break;
        case 8:  fall.hit(body, right * (push * body.mass()), 0.18f); break;
        case 15: fall.knock(body, right * 7.0f, 0.45f); break;
        case 17: fall.knock(body, f * push, chest); break;
        default: break;
        }
    }
};

} // namespace pm
