// =============================================================================
//  AirDemo.h - a ledge of any height to go off, for pictures of the landing.
//
//    -dropdemo <height>[,<pace>[,<jump>]]
//
//  height in metres; pace -1 a step off it from a stand, 0 walk, 1 jog, 2 sprint;
//  jump 1 leaves with a jump, 2 with a dive (the dive key). He keeps the way on
//  after the landing, then stops. The ledge is a tread: ground, not a wall.
// =============================================================================
#pragma once
#include <cstdio>
#include <string>
#include "../core/Math.h"

namespace pm {

struct AirDemo {
    float height = 0.0f;
    int   pace = 1, leave = 0;

    explicit AirDemo(const std::string& text) {
        float p = 1.0f, j = 0.0f;
        if (sscanf_s(text.c_str(), "%f,%f,%f", &height, &p, &j) < 1) height = 0.0f;
        pace = (int)p; leave = (int)j;
    }
    bool on() const { return height > 0.0f; }
    // Metres he stands behind the edge: enough to be at full pace there.
    float runUp() const { return pace < 0 ? 0.30f : pace == 0 ? 1.8f : pace == 1 ? 4.5f : 8.0f; }
    // The block, with him at `from` going along +Z.
    Vec3 half() const { return Vec3(3.0f, 0.5f * height, 0.5f * (runUp() + 2.0f)); }
    Vec3 centre(const Vec3& from) const {
        return Vec3(from.x, from.y + 0.5f * height, from.z + runUp() - half().z);
    }
    // Where the stick is and whether the key goes down this frame. `along` is how
    // far he has come, `off` the time since he left the ledge (0 = on it).
    Vec3 stick(float t, float along) {
        const bool past = along > runUp();
        if (past && m_left < 0.0f) m_left = t;
        const float goOn = pace < 0 ? 0.0f : 2.2f;
        return t < 0.8f || (m_left >= 0.0f && t - m_left > goOn) ? Vec3() : Vec3(0, 0, 1);
    }
    bool press(float along) {
        const float lead = pace < 0 ? 0.02f : pace == 0 ? 0.25f : pace == 1 ? 0.35f : 0.50f;
        if (leave == 0 || m_pressed || along < runUp() - lead) return false;
        return m_pressed = true;
    }

private:
    float m_left = -1.0f;
    bool  m_pressed = false;
};

} // namespace pm
