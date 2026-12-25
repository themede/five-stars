// =============================================================================
//  Keys.h - which keys are down, and which went down since the last frame.
//
//  A tap shorter than a frame has gone down and up again by the time anybody
//  looks: on a hitch that was a jump or a shot that never happened. The press
//  is kept until a frame has seen it.
// =============================================================================
#pragma once
#include <cstring>

namespace pm {

class Keys {
public:
    void press(int vk)   { vk &= 0xFF; if (!m_down[vk]) m_hit[vk] = true; m_down[vk] = true; }
    void release(int vk) { m_down[vk & 0xFF] = false; }
    void clear()         { std::memset(m_down, 0, sizeof m_down); std::memset(m_hit, 0, sizeof m_hit); }
    void nextFrame()     { std::memset(m_hit, 0, sizeof m_hit); }

    bool down(int vk)    const { return m_down[vk & 0xFF] || m_hit[vk & 0xFF]; }
    bool pressed(int vk) const { return m_hit[vk & 0xFF]; }

private:
    bool m_down[256] = {};
    bool m_hit[256] = {};
};

} // namespace pm
