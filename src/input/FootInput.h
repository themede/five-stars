// =============================================================================
//  FootInput.h - four keys turned into the way a person on foot is told to go.
//
//  Kept away from the window and the loop so a test can press the keys.
//  Everything here is in the view's own frame: x to the right, z ahead.
// =============================================================================
#pragma once
#include <cstdlib>
#include <string>
#include "../core/Math.h"

namespace pm {

struct FootKeys { bool forward = false, back = false, left = false, right = false; };

class FootInput {
public:
    // A finger that goes from one key to the next leaves both up for a few
    // hundredths of a second. To the legs that is an order to stop, and they
    // start on it; so the last order stands for this long, if he is moving.
    float bridge    = 0.050f;    // s
    float bridgeMin = 1.60f;     // m/s, below it a released key is a stop at once
    // Nor do two fingers leave two keys together: what is left between them is
    // not a new order, and he comes to rest facing the way he ran.
    float together  = 0.080f;    // s

    // Unit length, or zero for "stand".
    Vec3 update(const FootKeys& k, float speed, float dt) {
        // Two opposite keys are not a wish to stand either: the second one
        // went down before the first came up. The later press is the wish.
        const float z = m_ahead.update(k.forward, k.back);
        const float x = m_side.update(k.right, k.left);
        if (x != 0.0f || z != 0.0f) {
            const int held = (int)k.forward + (int)k.back + (int)k.left + (int)k.right;
            const Vec3 now = normalize(Vec3(x, 0.0f, z));
            m_since += dt;
            if (held < m_held) { m_before = m_last; m_since = 0.0f; }
            else if (held > m_held) m_since = together;
            m_held = held;
            m_last = now;
            m_up = 0.0f;
            return now;
        }
        if (m_held > 0 && m_since + dt < together) m_last = m_before;
        m_held = 0;
        const bool stands = m_up < bridge && speed > bridgeMin;
        m_up = stands ? m_up + dt : bridge;
        return stands ? m_last : Vec3();
    }
    // Somebody else had the body (a car, a fall, a menu): the old order is void.
    void reset() { m_last = Vec3(); m_up = bridge; m_held = 0; }

private:
    struct Axis {
        bool plus = false, minus = false;
        float later = 0.0f;
        float update(bool p, bool m) {
            if (p && !plus)  later = 1.0f;
            if (m && !minus) later = -1.0f;
            plus = p; minus = m;
            return p && m ? later : p ? 1.0f : m ? -1.0f : 0.0f;
        }
    };
    Axis m_ahead, m_side;
    Vec3 m_last, m_before;
    float m_up = 1.0f, m_since = 1.0f;
    int   m_held = 0;
};

// The same order on the ground, for a view turned to `yaw`.
inline Vec3 footToWorld(const Vec3& local, float yaw) {
    const float s = std::sin(yaw), c = std::cos(yaw);
    return Vec3(local.x * c + local.z * s, 0.0f, local.z * c - local.x * s);
}

// Fingers on a timetable, for pictures of what the keys really do:
// "w2,fwa1.5,l0.5,s2" is W for two seconds, then a sprint with W and A, then
// the view turned left with nothing held, then S. Letters: w a s d the keys,
// f Shift, o Ctrl, c crouch, x aim, j jump, l r the view at 90 degrees a second.
class FootScript {
public:
    explicit FootScript(const std::string& text) : m_text(text) {}
    bool on() const { return m_at < m_text.size(); }
    bool holds(char key) const { return on() && m_text.substr(m_at, m_num - m_at).find(key) != std::string::npos; }
    void step(float dt) {
        if (!on()) return;
        if (m_num == 0) read();
        else if ((m_left -= dt) <= 0.0f) {
            m_at = m_text.find(',', m_at);
            m_at = m_at == std::string::npos ? m_text.size() : m_at + 1;
            read();
        }
    }
private:
    void read() {
        m_num = m_text.find_first_of("0123456789.", m_at);
        if (m_num == std::string::npos) { m_at = m_text.size(); return; }
        m_left = (float)std::atof(m_text.c_str() + m_num);
    }
    std::string m_text;
    size_t m_at = 0, m_num = 0;
    float m_left = 0.0f;
};

} // namespace pm
